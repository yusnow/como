//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

/**
 * What is asked of a queue whose elements only come out once their time has
 * come: CDelayQueue, the counterpart of java.util.concurrent.DelayQueue.
 *
 * Every answer here that says what java answers was run on a JDK on this
 * machine first (/home/xilong/hd8t/tmp/jprobe/St8.java), including the two
 * that the description of the call leaves unsaid - Peek answers the one that
 * will come due next even though it has not come due, and what is asked of it
 * as a collection counts what has not come due either - and the one that says
 * an element that has not come due can still be taken out by what it is equal
 * to, and is still handed out by the walk over it.
 *
 * One answer is this library's own and java's the other way round: java's
 * DelayQueue pays no attention to the time or to the way of counting it that
 * Offer is given, because it has no end and never waits, and answers true for
 * a null way of counting as well. This one keeps the contract that
 * IBlockingQueue declares in this library and refuses a null unit, which is
 * written down in the coclass comment rather than left to be found.
 *
 * One answer has no counterpart in java at all: an element that cannot say
 * when it comes due is refused with E_CLASS_CAST_EXCEPTION. In java it is the
 * type parameter that says a DelayQueue holds Delayed, so it cannot even be
 * asked; java raises ClassCastException where a Delayed is expected and
 * something else comes along.
 *
 * The queue is asked for by three faces here, as a caller may: IBlockingQueue
 * for what waits, and IQueue and ICollection for the rest. What it holds is
 * asked for by IDelayed, which the things put in it answer here themselves -
 * java's own test writes a little class of its own to hold a time, and this
 * one does the same.
 */
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IQueue.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.CDelayQueue.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.IDelayed.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <mutex>
#include <thread>
#include <como/core/CoreUtils.h>
#include <como/core/SyncObject.h>
#include <como/core/Thread.h>
#include <comosp.h>
#include <comotypes.h>
#include <test/gtest.h>

#include <chrono>
#include <cstdio>
#include <set>
#include <string>

using namespace como;

using como::core::CoreUtils;
using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::SyncObject;
using como::core::Thread;
using como::IObject;
using como::util::CArrayList;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::IArrayList;
using como::util::ICollection;
using como::util::IID_IArrayList;
using como::util::IID_ICollection;
using como::util::IID_IQueue;
using como::util::IIterator;
using como::util::IQueue;
using como::util::concurrent::CDelayQueue;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::IBlockingQueue;
using como::util::concurrent::IID_IBlockingQueue;
using como::util::concurrent::IID_IDelayed;
using como::util::concurrent::IDelayed;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;

static Long NowNanos()
{
    return (Long)std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
}

static Long MillisecondsSince(
    /* [in] */ std::chrono::steady_clock::time_point since)
{
    return (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - since).count();
}

static AutoPtr<ITimeUnit> NewUnit(
    /* [in] */ Integer unit)
{
    AutoPtr<ITimeUnit> counted;
    CTimeUnit::New(unit, IID_ITimeUnit, (IInterface**)&counted);
    return counted;
}

static AutoPtr<ITimeUnit> NewMilliseconds()
{
    return NewUnit(ITimeUnit::MILLISECONDS);
}

namespace {

/**
 * What is put into the queue: a thing that comes due at a time of its own,
 * the way java's own test writes a little class to hold one.
 */
class MyDelay
    : public SyncObject
    , public IDelayed
{
public:
    MyDelay(
        /* [in] */ const char* name,
        /* [in] */ Long millis)
        : mName(name)
        , mEnd(NowNanos() + millis * 1000000LL)
    {}

    COMO_INTERFACE_DECL();

    ECode GetDelay(
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Long& delay) override
    {
        if (nullptr == unit) {
            return E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<ITimeUnit> nanos = NewUnit(ITimeUnit::NANOSECONDS);
        return unit->Convert(mEnd - NowNanos(), nanos, delay);
    }

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override
    {
        MyDelay* that = (MyDelay*)IDelayed::Probe(other);
        if (nullptr == that) {
            return E_CLASS_CAST_EXCEPTION;
        }
        result = (mEnd < that->mEnd) ? -1 : ((mEnd == that->mEnd) ? 0 : 1);
        return NOERROR;
    }

    /**
     * Puts the time it comes due off until millis from now, which is what
     * java's own test does to ask whether the queue asks again: it does, and
     * what is put off is waited for from then on.
     */
    void PutOff(
        /* [in] */ Long millis)
    {
        mEnd = NowNanos() + millis * 1000000LL;
    }

    String mName;
    Long mEnd;
};

COMO_INTERFACE_IMPL_1(MyDelay, SyncObject, IDelayed);

}  // namespace

static String NameOf(
    /* [in] */ IInterface* obj)
{
    MyDelay* due = (MyDelay*)IDelayed::Probe(obj);
    return (nullptr == due) ? String("<nothing>") : due->mName;
}

static AutoPtr<IInterface> ComingDueIn(
    /* [in] */ const char* name,
    /* [in] */ Long millis)
{
    // It is answered as the face the queue asks of what it holds: MyDelay
    // answers two faces that are both an IInterface, so the one that is
    // meant has to be said.
    AutoPtr<MyDelay> due = new MyDelay(name, millis);
    return static_cast<IDelayed*>(due.Get());
}

static AutoPtr<IBlockingQueue> NewQueue()
{
    AutoPtr<IBlockingQueue> queue;
    CDelayQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<IBlockingQueue> NewQueue(
    /* [in] */ ICollection* c)
{
    AutoPtr<IBlockingQueue> queue;
    CDelayQueue::New(c, IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

static String WhatItSaysItHolds(
    /* [in] */ IInterface* obj)
{
    String desc;
    AutoPtr<IObject> said = IObject::Probe(obj);
    if (nullptr == said) {
        return String("<nothing>");
    }
    said->ToString(desc);
    return desc;
}

namespace {

/** What the threads the cases are built out of work on. */
IBlockingQueue* sWaiting = nullptr;
AutoPtr<IInterface> sGot;
ECode sOutcome = NOERROR;
Boolean sBack = false;

class Taker
    : public Thread
{
public:
    ECode Run() override
    {
        sOutcome = sWaiting->Take(sGot);
        sBack = true;
        return NOERROR;
    }
};

class TimedTaker
    : public Thread
{
public:
    ECode Run() override
    {
        sOutcome = sWaiting->Poll(10000, NewMilliseconds(), sGot);
        sBack = true;
        return NOERROR;
    }
};

}  // namespace

/**
 * What one that holds nothing is asked for: java answers nothing at all for
 * the calls that answer a thing, and NoSuchElementException for the two that
 * answer an error. Take is not asked here at all - it would wait for something
 * to come due, and there is nothing that ever will.
 */
TEST(CDelayQueueTest, WhatIsAskedOfOneThatHoldsNothing)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());
    ASSERT_TRUE(nullptr != asCollection.Get());

    Integer size = -1;
    Boolean empty = false;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, asCollection->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // The ones that answer nothing rather than an error.
    AutoPtr<IInterface> got = ComingDueIn("something", 0);
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, asQueue->Peek(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, queue->Poll(300, NewMilliseconds(), got));
    EXPECT_TRUE(nullptr == got);

    // The ones that answer an error: nothing is there to take out.
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asQueue->Element(got));
    IInterface* taken = ComingDueIn("something", 0);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asQueue->Remove(&taken));

    // There is no end to it.
    Integer capacity = 0;
    EXPECT_EQ(NOERROR, queue->RemainingCapacity(capacity));
    EXPECT_EQ(2147483647, capacity);

    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, asCollection->GetIterator(walk));
    Boolean has = true;
    EXPECT_EQ(NOERROR, walk->HasNext(has));
    EXPECT_FALSE(has);
    EXPECT_STREQ("[]", WhatItSaysItHolds(queue).string());
}

/**
 * What goes in, and what is asked back of it: what has not come due is in it
 * and is counted, and Peek answers the one that will come due next even though
 * it has not - which is what java's own answers and what its description of
 * Peek says outright. Only taking out waits.
 */
TEST(CDelayQueueTest, WhatGoesInAndWhatIsAskedBack)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("in-a-while", 60000)));
    EXPECT_EQ(NOERROR, asQueue->Offer(ComingDueIn("soon", 100)));
    Boolean changed = false;
    EXPECT_EQ(NOERROR, asQueue->Add(ComingDueIn("now", 0), &changed));
    EXPECT_TRUE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(3, size) << "what has not come due is in it and is counted";

    // The one that will come due next, though it has not come due either.
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Peek(got));
    EXPECT_STREQ("now", NameOf(got).string());

    // Taking out does wait, and what comes out is what has come due.
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("now", NameOf(got).string());
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_TRUE(nullptr == got) << "the next of them has not come due yet";
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);

    // And it comes out once it has.
    EXPECT_EQ(NOERROR, queue->Take(got));
    EXPECT_STREQ("soon", NameOf(got).string());
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * A null handle has no place in it. Being asked whether one is in it, or to
 * take one out by what it is equal to, answers false and is not an error:
 * that is what java's own queue answers.
 */
TEST(CDelayQueueTest, ANullHandleHasNoPlaceInIt)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    IInterface* nothing = nullptr;
    Boolean changed = true;
    AutoPtr<IInterface> got;

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Put(nothing));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->Offer(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->Add(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Offer(nothing, 10, ms, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Offer(ComingDueIn("x", 1), 10, nullptr, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Poll(10, nullptr, got));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->DrainTo(nullptr));

    Boolean result = true;
    EXPECT_EQ(NOERROR, asCollection->Contains(nothing, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, asCollection->Remove(nothing, &changed));
    EXPECT_FALSE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Something that does not say when it comes due has no place in it either.
 * java raises ClassCastException there; in java it is the type parameter that
 * says what a DelayQueue holds, so it cannot even be asked.
 */
TEST(CDelayQueueTest, SomethingThatDoesNotSayWhenItComesDue)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    Boolean changed = true;
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, queue->Put(CoreUtils::Box(String("plain"))));
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, asQueue->Offer(CoreUtils::Box(String("plain")), &changed));
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION,
            queue->Offer(CoreUtils::Box(String("plain")), 10, ms, &changed));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size) << "nothing that was refused went in";

    // Nor does a gathering holding one of them make a queue: java raises the
    // same there, and this one answers it out of the constructor itself.
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    ASSERT_TRUE(nullptr != list.Get());
    EXPECT_EQ(NOERROR, list->Add(ComingDueIn("due", 0)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(String("plain"))));
    AutoPtr<IBlockingQueue> refused = NewQueue(ICollection::Probe(list));
    EXPECT_TRUE(nullptr == refused.Get());

    // The gathering itself being nothing, and one holding a null handle, are
    // refused the same way java refuses them.
    AutoPtr<IBlockingQueue> ofNothing = NewQueue(nullptr);
    EXPECT_TRUE(nullptr == ofNothing.Get());
    AutoPtr<IArrayList> withNothing;
    CArrayList::New(IID_IArrayList, (IInterface**)&withNothing);
    EXPECT_EQ(NOERROR, withNothing->Add(nullptr));
    AutoPtr<IBlockingQueue> ofNull = NewQueue(ICollection::Probe(withNothing));
    EXPECT_TRUE(nullptr == ofNull.Get());

    // One holding only things that come due does.
    AutoPtr<IArrayList> all;
    CArrayList::New(IID_IArrayList, (IInterface**)&all);
    EXPECT_EQ(NOERROR, all->Add(ComingDueIn("one", 0)));
    EXPECT_EQ(NOERROR, all->Add(ComingDueIn("two", 60000)));
    AutoPtr<IBlockingQueue> made = NewQueue(ICollection::Probe(all));
    ASSERT_TRUE(nullptr != made.Get());
    AutoPtr<ICollection> madeAsCollection = ICollection::Probe(made);
    ASSERT_TRUE(nullptr != madeAsCollection.Get());
    EXPECT_EQ(NOERROR, madeAsCollection->GetSize(size));
    EXPECT_EQ(2, size);
}

/**
 * What comes out is what has come due, and it comes out in the order it comes
 * due in - which is the order the elements themselves say by CompareTo, so one
 * that was put in later but comes due sooner is handed out first.
 */
TEST(CDelayQueueTest, ItComesOutWhenItsTimeHasCome)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("third", 400)));
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("first", 100)));
    Thread::Sleep(30);
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("second", 300)));

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_TRUE(nullptr == got) << "nothing has come due yet";

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Take(got));
    EXPECT_STREQ("first", NameOf(got).string());
    EXPECT_GE(MillisecondsSince(before), 60);
    EXPECT_EQ(NOERROR, queue->Take(got));
    EXPECT_STREQ("second", NameOf(got).string());
    EXPECT_EQ(NOERROR, queue->Take(got));
    EXPECT_STREQ("third", NameOf(got).string());

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Waiting with a time: what is taken out waits no longer than it was given,
 * and no longer than it takes the first of them to come due.
 */
TEST(CDelayQueueTest, WaitingWithATime)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    AutoPtr<IInterface> got;

    // It waits for the one that is coming due, and hands it over then.
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("due-in-400", 400)));
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Poll(1000, ms, got));
    Long waitedMs = MillisecondsSince(before);
    EXPECT_STREQ("due-in-400", NameOf(got).string());
    EXPECT_GE(waitedMs, 350);
    EXPECT_LT(waitedMs, 900) << "it did not wait for the time it was given";

    // And no longer than it was given, when it takes longer than that.
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("much-later", 60000)));
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Poll(300, ms, got));
    waitedMs = MillisecondsSince(before);
    EXPECT_TRUE(nullptr == got);
    EXPECT_GE(waitedMs, 250);
    EXPECT_LT(waitedMs, 1000);

    // A time that is not positive is asked once, there and then.
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Poll(0, ms, got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, queue->Poll(-5, ms, got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_LT(MillisecondsSince(before), 250);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size) << "what had not come due is still in it";

    // What goes in answers true for any time at all: there is always room.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, queue->Offer(ComingDueIn("v", 0), 0, ms, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, queue->Offer(ComingDueIn("w", 0), -5, ms, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(3, size);
}

/**
 * An interrupt ends the wait, and what was being waited for is left in it:
 * that is what java's own answers, and what its Take says it raises.
 */
TEST(CDelayQueueTest, AnInterruptEndsTheWait)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    sWaiting = queue;
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;

    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("much-later", 60000)));
    AutoPtr<Taker> taker = new Taker();
    ASSERT_EQ(NOERROR, taker->Constructor());
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(400);
    EXPECT_FALSE(sBack) << "it waits until that one comes due";

    EXPECT_EQ(NOERROR, taker->Interrupt());
    ASSERT_EQ(NOERROR, taker->Join(10000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_TRUE(nullptr == sGot);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size) << "what was being waited for is still in it";

    // And a wait that was given a time is ended by one the same way.
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;
    AutoPtr<TimedTaker> timed = new TimedTaker();
    ASSERT_EQ(NOERROR, timed->Constructor());
    ASSERT_EQ(NOERROR, timed->Start());
    Thread::Sleep(300);
    EXPECT_EQ(NOERROR, timed->Interrupt());
    ASSERT_EQ(NOERROR, timed->Join(10000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_TRUE(nullptr == sGot);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * A thread that comes for one later: it is given the one that comes due, when
 * it comes due, even though it was put in after the thread began to wait.
 */
TEST(CDelayQueueTest, AThreadThatComesForOneLater)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    sWaiting = queue;
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;

    AutoPtr<Taker> taker = new Taker();
    ASSERT_EQ(NOERROR, taker->Constructor());
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(200);

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("due-in-300", 300)));
    ASSERT_EQ(NOERROR, taker->Join(10000));
    Long waitedMs = MillisecondsSince(before);
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_STREQ("due-in-300", NameOf(sGot).string());
    EXPECT_GE(waitedMs, 200);
    EXPECT_LT(waitedMs, 3000);
}

/**
 * Everything taken out at once, into a collection: what has not come due is
 * not taken, and nothing is waited for.
 */
TEST(CDelayQueueTest, EverythingTakenOutAtOnce)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("now1", 0)));
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("now2", 0)));
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("much-later", 60000)));

    AutoPtr<IArrayList> sink;
    CArrayList::New(IID_IArrayList, (IInterface**)&sink);
    Integer number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(sink), &number));
    EXPECT_EQ(2, number) << "only what has come due is taken";

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Peek(got));
    EXPECT_STREQ("much-later", NameOf(got).string());

    // No more than it was asked to take.
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("now3", 0)));
    AutoPtr<IArrayList> sink2;
    CArrayList::New(IID_IArrayList, (IInterface**)&sink2);
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(sink2), 1, &number));
    EXPECT_EQ(1, number);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);

    // Nothing to take them into, and the queue itself.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->DrainTo(nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            queue->DrainTo(ICollection::Probe(queue)));

    // A number of them that is not positive takes none and is no error.
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(sink2), 0, &number));
    EXPECT_EQ(0, number);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * What is taken out by what it is equal to, and the walk over it: neither
 * waits for it to come due, and both reach what has not come due, which is
 * what java's own answers.
 */
TEST(CDelayQueueTest, TakingOutByWhatItIsEqualToAndTheWalkOverIt)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    AutoPtr<IInterface> one = ComingDueIn("one", 60000);
    AutoPtr<IInterface> two = ComingDueIn("two", 0);
    EXPECT_EQ(NOERROR, queue->Put(one));
    EXPECT_EQ(NOERROR, queue->Put(two));

    Boolean result = false;
    EXPECT_EQ(NOERROR, asCollection->Contains(one, result));
    EXPECT_TRUE(result);
    Boolean changed = false;
    EXPECT_EQ(NOERROR, asCollection->Remove(one, &changed));
    EXPECT_TRUE(changed) << "what has not come due can be taken out too";
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);

    // The walk over it hands out what has not come due as well.
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("three", 60000)));
    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, asCollection->GetIterator(walk));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, walk->Remove())
            << "nothing has been handed out yet";
    std::set<std::string> seen;
    Boolean has = false;
    while (true) {
        EXPECT_EQ(NOERROR, walk->HasNext(has));
        if (!has) {
            break;
        }
        AutoPtr<IInterface> got;
        EXPECT_EQ(NOERROR, walk->Next(got));
        seen.insert(std::string(NameOf(got).string()));
    }
    EXPECT_EQ(2, (Integer)seen.size());
    EXPECT_EQ(1, (Integer)seen.count("two"));
    EXPECT_EQ(1, (Integer)seen.count("three"));

    // What it handed out can be taken out, once.
    AutoPtr<IIterator> taking;
    EXPECT_EQ(NOERROR, asCollection->GetIterator(taking));
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, taking->Next(got));
    EXPECT_EQ(NOERROR, taking->Remove());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, taking->Remove())
            << "what was handed out is taken out once";
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);

    // And everything taken out at once, whether it has come due or not.
    EXPECT_EQ(NOERROR, asCollection->Clear());
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * What is answered as an array: everything in it, whether it has come due or
 * not, which is what java's own answers.
 */
TEST(CDelayQueueTest, WhatIsAnsweredAsAnArray)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("now", 0)));
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("much-later", 60000)));

    Array<IInterface*>* objs = nullptr;
    EXPECT_EQ(NOERROR, asCollection->ToArray(&objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_EQ(2, objs->GetLength());
    std::set<std::string> seen;
    for (Integer i = 0; i < objs->GetLength(); i++) {
        seen.insert(std::string(NameOf((*objs)[i]).string()));
    }
    EXPECT_EQ(2, (Integer)seen.size());
    EXPECT_EQ(1, (Integer)seen.count("now"));
    EXPECT_EQ(1, (Integer)seen.count("much-later"));
    delete objs;

    // Asked for by a face they do not answer: the place is left empty, which
    // is what the other collections of this library answer.
    objs = nullptr;
    EXPECT_EQ(NOERROR, asCollection->ToArray(IID_IArrayList, &objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_EQ(2, objs->GetLength());
    EXPECT_TRUE(nullptr == (*objs)[0]);
    delete objs;
}

/**
 * What a gathering of them is asked of it, and whether the time it comes due
 * is asked again: it is, so one whose time has been put off is waited for
 * from then on, which is what java's own asks of what it holds.
 */
TEST(CDelayQueueTest, WhenItComesDueIsAskedAgain)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    AutoPtr<MyDelay> due = new MyDelay("due-in-100", 100);
    EXPECT_EQ(NOERROR, queue->Put(static_cast<IDelayed*>(due.Get())));

    // Before it is put off, it comes out when it comes due.
    AutoPtr<IInterface> got;
    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    EXPECT_EQ(NOERROR, queue->Poll(1000, ms, got));
    EXPECT_STREQ("due-in-100", NameOf(got).string());

    // Put off, and asked again: it is waited for from then on.
    AutoPtr<MyDelay> putOff = new MyDelay("put-off", 100);
    EXPECT_EQ(NOERROR, queue->Put(static_cast<IDelayed*>(putOff.Get())));
    putOff->PutOff(60000);

    EXPECT_EQ(NOERROR, queue->Poll(300, ms, got));
    EXPECT_TRUE(nullptr == got) << "its time was put off, and it was asked again";
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * What a gathering of them is asked of it: whether they are all in it, and the
 * taking out and the keeping of a whole gathering at once, which reach what has
 * not come due as well.
 */
TEST(CDelayQueueTest, WhatAGatheringOfThemIsAskedOfIt)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    AutoPtr<IInterface> one = ComingDueIn("one", 60000);
    AutoPtr<IInterface> two = ComingDueIn("two", 0);
    AutoPtr<IInterface> three = ComingDueIn("three", 60000);
    EXPECT_EQ(NOERROR, queue->Put(one));
    EXPECT_EQ(NOERROR, queue->Put(two));
    EXPECT_EQ(NOERROR, queue->Put(three));

    AutoPtr<IArrayList> some;
    CArrayList::New(IID_IArrayList, (IInterface**)&some);
    EXPECT_EQ(NOERROR, some->Add(one));
    EXPECT_EQ(NOERROR, some->Add(two));
    AutoPtr<IArrayList> other;
    CArrayList::New(IID_IArrayList, (IInterface**)&other);
    EXPECT_EQ(NOERROR, other->Add(one));
    EXPECT_EQ(NOERROR, other->Add(ComingDueIn("elsewhere", 0)));

    Integer size = -1;
    Boolean result = true;
    EXPECT_EQ(NOERROR, asCollection->ContainsAll(ICollection::Probe(some), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, asCollection->ContainsAll(ICollection::Probe(other), result));
    EXPECT_FALSE(result);

    // What has not come due is taken out too.
    EXPECT_EQ(NOERROR, asCollection->RemoveAll(ICollection::Probe(other), &result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, asCollection->RetainAll(ICollection::Probe(some), &result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * The same queue asked for by the face of a queue, and by the face of a
 * gathering: both are this one.
 */
TEST(CDelayQueueTest, TheSameOneAskedForByEitherFace)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());
    ASSERT_TRUE(nullptr != asCollection.Get());

    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("one", 0)));
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("two", 0)));

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Peek(got));
    EXPECT_STREQ("one", NameOf(got).string());
    EXPECT_EQ(NOERROR, queue->Take(got));
    EXPECT_STREQ("one", NameOf(got).string());
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("two", NameOf(got).string());

    // Same object, asked for by either face.
    Boolean same = false;
    EXPECT_EQ(NOERROR, asCollection->Equals(queue, same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, asCollection->Equals(asQueue, same));
    EXPECT_TRUE(same);

    // And what is handed over under one face is handed over under the other.
    sWaiting = queue;
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;
    AutoPtr<Taker> taker = new Taker();
    ASSERT_EQ(NOERROR, taker->Constructor());
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(300);
    EXPECT_EQ(NOERROR, queue->Put(ComingDueIn("handed", 0)));
    ASSERT_EQ(NOERROR, taker->Join(10000));
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_STREQ("handed", NameOf(sGot).string());
}

namespace {

constexpr Integer PUTTERS = 4;
constexpr Integer EACH = 500;

class Putter
    : public Thread
{
public:
    Putter(
        /* [in] */ Integer which)
        : mWhich(which)
    {}

    ECode Run() override
    {
        for (Integer i = 0; i < EACH; i++) {
            char text[32];
            snprintf(text, sizeof(text), "%d-%d", (int)mWhich, (int)i);
            AutoPtr<MyDelay> mine = new MyDelay(text, i % 5);
            AutoPtr<IInterface> due = static_cast<IDelayed*>(mine.Get());
            FAIL_RETURN(sWaiting->Put(due));
        }
        return NOERROR;
    }

private:
    Integer mWhich;
};

}  // namespace

/**
 * Several threads putting in at once: nothing that was put in is lost, and
 * nothing that was put in is handed out twice.
 */
TEST(CDelayQueueTest, SeveralThreadsPuttingInAtOnce)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    sWaiting = queue;

    AutoPtr<Putter> putters[PUTTERS];
    for (Integer t = 0; t < PUTTERS; t++) {
        putters[t] = new Putter(t);
        ASSERT_EQ(NOERROR, putters[t]->Constructor());
    }
    for (Integer t = 0; t < PUTTERS; t++) {
        ASSERT_EQ(NOERROR, putters[t]->Start());
    }

    std::set<std::string> seen;
    Integer taken = 0;
    AutoPtr<IInterface> got;
    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    Integer nothingInARow = 0;
    while (taken < PUTTERS * EACH) {
        EXPECT_EQ(NOERROR, queue->Poll(200, ms, got));
        if (nullptr == got) {
            // Nothing more is ever coming: do not wait for it forever.
            if (++nothingInARow > 50) {
                break;
            }
            continue;
        }
        nothingInARow = 0;
        seen.insert(std::string(NameOf(got).string()));
        taken++;
        got = nullptr;
    }

    for (Integer t = 0; t < PUTTERS; t++) {
        ASSERT_EQ(NOERROR, putters[t]->Join(60000));
    }

    EXPECT_EQ(PUTTERS * EACH, taken);
    EXPECT_EQ(PUTTERS * EACH, (Integer)seen.size())
            << "nothing that was put in may be lost or handed out twice";

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}


//--------------------------------------------------------------------------
// What java.util.concurrent.DelayQueue answers to one thread that asks
// everything there is to ask, and the same questions asked of this queue.
//
//   n   make one that holds nothing     nc:V:D,V:D  make one holding those
//
// What goes in is V, a whole number, coming due in D milliseconds; D may be
// less than nothing, and then it has already come due. Two of them are never
// made to come due at the very same instant, because the order of those is
// nobody's to say.
//
//   a:V:D Add(V)     o:V:D Offer(V)    pu:V:D Put(V)    of:V:D:MS Offer(V, MS)
//   p   Poll()       pt:MS Poll(MS)    t   Take()
//   k   Peek()       e   Element()     rm  Remove()
//   r:V Remove(V)    c:V Contains(V)   cn  Contains(nothing)  rn Remove(nothing)
//   sz  GetSize()    ie  IsEmpty()     rc  RemainingCapacity()
//   ta  ToArray()    it  GetIterator() cl  Clear()
//   dt  DrainTo(a new list)            dtm:N  DrainTo(a new list, N)
//   w:MS let MS go by                  i   interrupt   ic  is it still there
//
// What is answered: the thing that came out is written down; ~ is what "there
// was nothing" looks like; true and false are themselves; - is what a call
// answers that gives nothing back; and !Name is what a refusal is called in
// java.
//--------------------------------------------------------------------------

/** The name java would have called it, so that the two tables read alike. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::core::E_ILLEGAL_STATE_EXCEPTION) {
        return String("IllegalStateException");
    }
    if (ec == como::core::E_INTERRUPTED_EXCEPTION) {
        return String("InterruptedException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    if (ec == como::core::E_CLASS_CAST_EXCEPTION) {
        return String("ClassCastException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    return String::Format("%d", ec);
}

namespace {

/**
 * What is put into the queue: a thing that comes due at a time of its own, and
 * that is equal to another carrying the same number - the way the java probe
 * writes a little class of its own, so that what the two are asked about is the
 * same thing.
 */
class Thing
    : public SyncObject
    , public IDelayed
{
public:
    Thing(
        /* [in] */ Integer value,
        /* [in] */ Long millis)
        : mValue(value)
        , mEnd(NanosByNow() + millis * 1000000LL)
    {}

    COMO_INTERFACE_DECL();

    ECode GetDelay(
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Long& delay) override
    {
        if (nullptr == unit) {
            return E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<ITimeUnit> nanos = NewUnit(ITimeUnit::NANOSECONDS);
        return unit->Convert(mEnd - NanosByNow(), nanos, delay);
    }

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override
    {
        Thing* that = (Thing*)IDelayed::Probe(other);
        if (nullptr == that) {
            return E_CLASS_CAST_EXCEPTION;
        }
        result = (mEnd < that->mEnd) ? -1 : ((mEnd == that->mEnd) ? 0 : 1);
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* other,
        /* [out] */ Boolean& result) override
    {
        Thing* that = (Thing*)IDelayed::Probe(other);
        result = (nullptr != that) && (that->mValue == mValue);
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = mValue;
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& desc) override
    {
        desc = String::Format("%d", mValue);
        return NOERROR;
    }

    Integer mValue;

    Long mEnd;

private:
    static Long NanosByNow()
    {
        return (Long)std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
    }
};

COMO_INTERFACE_IMPL_1(Thing, SyncObject, IDelayed);

}  // namespace

static AutoPtr<IInterface> ThingComingDueIn(
    /* [in] */ Integer value,
    /* [in] */ Long millis)
{
    AutoPtr<Thing> thing = new Thing(value, millis);
    return static_cast<IDelayed*>(thing.Get());
}

/** The number a thing carries, or -1 when there is no thing at all. */
static Integer NumberOf(
    /* [in] */ IInterface* obj)
{
    Thing* thing = (Thing*)IDelayed::Probe(obj);
    return (nullptr == thing) ? -1 : thing->mValue;
}

static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        out += String("!") + NameOfWhatWentWrong(ec);
    }
    else {
        out += String("-");
    }
    out += String(",");
}

static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ Boolean b)
{
    out += (b ? String("true,") : String("false,"));
}

static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer n)
{
    out += String::Format("%d", n) + String(",");
}

/** What came out of the queue: the number it carries, or ~ for nothing at all. */
static void AppendWhatCameOut(
    /* [in] */ String& out,
    /* [in] */ IInterface* got)
{
    if (nullptr == got) {
        out += String("~,");
    }
    else {
        AppendHowMany(out, NumberOf(got));
    }
}

/** The number written after the last colon of a step. */
static Integer NumberIn(
    /* [in] */ const String& step)
{
    return atoi(step.Substring(step.LastIndexOf(":") + 1, step.GetLength()).string());
}

/** A thing named by a step such as o:3:50 or o:3:-1. */
static AutoPtr<IInterface> ThingIn(
    /* [in] */ const String& step)
{
    // The number is between the first colon and the second: a:V:D. The tag may
    // be two letters or three, so the first colon is what says where it begins.
    Integer first = step.IndexOf(":", step.IndexOf(":") + 1);
    Integer value = atoi(step.Substring(step.IndexOf(":") + 1, first).string());
    Long millis = (Long)atoll(
            step.Substring(first + 1, step.GetLength()).string());
    return ThingComingDueIn(value, millis);
}

/** What a walk over the whole queue sees, in the order it is walked. */
static void AppendTheWholeOfIt(
    /* [in] */ String& out,
    /* [in] */ IIterator* it)
{
    String said;
    Boolean next = false;
    while (SUCCEEDED(it->HasNext(next)) && next) {
        AutoPtr<IInterface> e;
        if (FAILED(it->Next(e))) {
            break;
        }
        if (said.GetLength() > 0) {
            said += String(" ");
        }
        said += String::Format("%d", NumberOf(e));
    }
    out += (0 == said.GetLength()) ? String("~,") : said + String(",");
}

/** Asks the queue everything the row asks, and answers the way java did. */
static String AskOfADelayQueue(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IBlockingQueue> queue;
    AutoPtr<IQueue> asQueue;
    AutoPtr<ICollection> asCollection;
    AutoPtr<ITimeUnit> millis;

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        if (step.Equals("n")) {
            queue = NewQueue();
            asQueue = IQueue::Probe(queue);
            asCollection = ICollection::Probe(queue);
            out += String("-,");
            continue;
        }
        else if (step.StartsWith("nc:")) {
            // Made holding what the collection walks: the things and the times
            // they come due are written after the tag.
            AutoPtr<IInterface> list;
            CArrayList::New(IID_IArrayList, (IInterface**)&list);
            AutoPtr<ICollection> held = ICollection::Probe(list);
            String each = step.Substring(3, step.GetLength());
            Integer at = 0;
            while (at <= each.GetLength()) {
                Integer comma = each.IndexOf(",", at);
                if (comma < 0) {
                    comma = each.GetLength();
                }
                String one = each.Substring(at, comma);
                at = comma + 1;
                if (one.GetLength() == 0) {
                    continue;
                }
                Integer first = one.IndexOf(":");
                Boolean changed = false;
                held->Add(ThingComingDueIn(
                        atoi(one.Substring(0, first).string()),
                        (Long)atoll(one.Substring(first + 1,
                                one.GetLength()).string())), &changed);
            }
            queue = NewQueue(held);
            asQueue = IQueue::Probe(queue);
            asCollection = ICollection::Probe(queue);
            out += String("-,");
            continue;
        }

        if (nullptr == millis) {
            millis = NewMilliseconds();
        }

        if (step.StartsWith("w:")) {
            Thread::Sleep(NumberIn(step), 0);
            out += String("-,");
        }
        else if (step.Equals("sz")) {
            Integer size = -1;
            ECode ec = asCollection->GetSize(size);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, size);
            }
        }
        else if (step.Equals("ie")) {
            Boolean empty = false;
            ECode ec = asCollection->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, empty);
            }
        }
        else if (step.Equals("rc")) {
            Integer room = -1;
            ECode ec = queue->RemainingCapacity(room);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, room);
            }
        }

        // Putting in
        else if (step.StartsWith("a:")) {
            Boolean changed = false;
            ECode ec = asQueue->Add(ThingIn(step), &changed);
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.StartsWith("o:")) {
            Boolean changed = false;
            ECode ec = asQueue->Offer(ThingIn(step), &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.StartsWith("pu:")) {
            AppendWhatCameOfIt(out, queue->Put(ThingIn(step)));
        }
        else if (step.StartsWith("of:")) {
            // The step carries two numbers: the thing it is given, and how long
            // it may wait. Only the last is the time.
            Integer at = step.IndexOf(":", 3);
            AutoPtr<IInterface> thing = ThingComingDueIn(
                    atoi(step.Substring(3, at).string()),
                    (Long)atoll(step.Substring(
                            step.LastIndexOf(":") + 1,
                            step.GetLength()).string()));
            Boolean changed = false;
            ECode ec = queue->Offer(thing, NumberIn(step), millis, &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("an")) {
            Boolean changed = false;
            AppendWhatCameOfIt(out, asQueue->Add(nullptr, &changed));
        }
        else if (step.Equals("on")) {
            Boolean changed = false;
            ECode ec = asQueue->Offer(nullptr, &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("pun")) {
            AppendWhatCameOfIt(out, queue->Put(nullptr));
        }

        // Taking out
        else if (step.Equals("p")) {
            AutoPtr<IInterface> got;
            ECode ec = asQueue->Poll(got);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.StartsWith("pt:")) {
            AutoPtr<IInterface> got;
            ECode ec = queue->Poll(NumberIn(step), millis, got);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.Equals("t")) {
            AutoPtr<IInterface> got;
            ECode ec = queue->Take(got);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.Equals("rm")) {
            AutoPtr<IInterface> got;
            ECode ec = asQueue->Remove(&got);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.StartsWith("r:")) {
            Boolean gone = false;
            ECode ec = asCollection->Remove(
                    ThingComingDueIn(NumberIn(step), 0), &gone);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, gone);
            }
        }
        else if (step.Equals("rn")) {
            Boolean gone = false;
            ECode ec = asCollection->Remove(nullptr, &gone);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, gone);
            }
        }

        // Looking at it without taking anything out
        else if (step.Equals("k")) {
            AutoPtr<IInterface> got;
            ECode ec = asQueue->Peek(got);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.Equals("e")) {
            AutoPtr<IInterface> got;
            ECode ec = asQueue->Element(got);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.StartsWith("c:")) {
            Boolean there = false;
            ECode ec = asCollection->Contains(
                    ThingComingDueIn(NumberIn(step), 0), there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }
        else if (step.Equals("cn")) {
            Boolean there = false;
            ECode ec = asCollection->Contains(nullptr, there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }

        // The whole of it, and a walk over it
        else if (step.Equals("ta")) {
            Array<IInterface*>* held = nullptr;
            ECode ec = asCollection->ToArray(&held);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                Array<IInterface*> all2;
                if (nullptr != held) {
                    all2 = *held;
                    delete held;
                }
                String said;
                for (Integer i = 0; i < all2.GetLength(); i++) {
                    if (said.GetLength() > 0) {
                        said += String(" ");
                    }
                    said += String::Format("%d", NumberOf(all2[i]));
                }
                out += (0 == said.GetLength()) ? String("~,") : said + String(",");
            }
        }
        else if (step.Equals("it")) {
            AutoPtr<IIterator> walk;
            ECode ec = asCollection->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendTheWholeOfIt(out, walk);
            }
        }
        else if (step.Equals("cl")) {
            AppendWhatCameOfIt(out, asCollection->Clear());
        }
        else if (step.Equals("dt") || step.StartsWith("dtm:")) {
            AutoPtr<IInterface> sink;
            CArrayList::New(IID_IArrayList, (IInterface**)&sink);
            AutoPtr<ICollection> into = ICollection::Probe(sink);
            Integer moved = -1;
            ECode ec = step.Equals("dt") ? queue->DrainTo(into, &moved)
                    : queue->DrainTo(into, NumberIn(step), &moved);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, moved);
            }
        }

        else if (step.Equals("i")) {
            AutoPtr<como::core::IThread> self;
            ECode ec = Thread::GetCurrentThread(&self);
            if (SUCCEEDED(ec) && (nullptr != self)) {
                ec = self->Interrupt();
            }
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.Equals("ic")) {
            // Asked without taking the interrupt away: java's isInterrupted
            // leaves it standing, and this table asks it more than once.
            AutoPtr<como::core::IThread> self2;
            Boolean standing = false;
            ECode ec2 = Thread::GetCurrentThread(&self2);
            if (SUCCEEDED(ec2) && (nullptr != self2)) {
                ec2 = self2->IsInterrupted(standing);
            }
            if (FAILED(ec2)) {
                AppendWhatCameOfIt(out, ec2);
            }
            else {
                AppendWhatCameOfIt(out, standing);
            }
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfADelayQueue
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfADelayQueue JAVA_ANSWERED_OF_A_DELAY_QUEUE[] = {
    { "n;sz;rc;ie", "-,0,2147483647,true," },
    { "n;p;pt:0;pt:10;k;sz", "-,~,~,~,~,0," },
    { "n;e;rm;ta;it;cl;sz", "-,!NoSuchElementException,!NoSuchElementException,~,~,-,0," },
    { "n;r:1;c:1;cn;rn;sz", "-,false,false,false,false,0," },
    { "n;dt;sz", "-,0,0," },
    { "nc:1:-1;sz;ta;p;sz", "-,1,1,1,0," },
    { "nc:1:-1,2:-1;sz;ta;p;p;sz;ie", "-,2,1 2,1,2,0,true," },
    { "nc:1:50,2:100;sz;ta;k;p;sz", "-,2,1 2,1,~,2," },
    { "n;o:1:-1;sz;ie;k;p;sz;ie", "-,true,1,false,1,1,0,true," },
    { "n;a:1:-1;sz;ta", "-,-,1,1," },
    { "n;pu:1:-1;sz;ta", "-,-,1,1," },
    { "n;of:1:-1:0;sz;ta", "-,true,1,1," },
    { "n;of:1:-1:10;sz;ta", "-,true,1,1," },
    { "n;o:1:-1;o:2:-1;sz;ta;k;p;ta;k;p;ta;sz", "-,true,true,2,1 2,1,1,2,2,2,~,0," },
    { "n;o:1:50;k;sz;p;k;sz", "-,true,1,1,~,1,1," },
    { "n;o:1:1000;o:2:-1;k;sz;p;ta", "-,true,true,2,2,2,1," },
    { "n;o:1:1000;k;sz;ie;ta;it;c:1", "-,true,1,1,false,1,1,true," },
    { "n;on;sz", "-,!NullPointerException,0," },
    { "n;an;sz", "-,!NullPointerException,0," },
    { "n;pun;sz", "-,!NullPointerException,0," },
    { "n;o:2:1000;o:1:50;o:3:500;ta;k;sz", "-,true,true,true,1 2 3,1,3," },
    { "n;o:3:1000;o:1:50;o:2:500;k;p;ta;k", "-,true,true,true,1,~,1 3 2,1," },
    { "n;o:1:50;o:2:1000;k;sz;w:400;k;p;ta;sz", "-,true,true,1,2,-,1,1,2,1," },
    { "n;o:1:1000;o:2:2000;w:400;k;sz;p;sz;ta", "-,true,true,-,1,2,~,2,1 2," },
    { "n;o:1:1000;o:2:-1;w:400;ta;p;p;sz;ie", "-,true,true,-,2 1,2,~,1,false," },
    { "n;o:1:1000;c:1;r:1;sz;c:1;ta", "-,true,true,true,0,false,~," },
    { "n;o:1:1000;o:2:50;r:1;ta;sz;k", "-,true,true,true,2,1,2," },
    { "n;o:1:-1;o:2:1000;c:2;r:2;ta", "-,true,true,true,true,1," },
    { "n;o:1:-1;r:3;sz;ta", "-,true,false,1,1," },
    { "n;c:1;r:1", "-,false,false," },
    { "n;o:1:-1;o:2:-1;dt;sz;ie;ta", "-,true,true,2,0,true,~," },
    { "n;o:1:1000;dt;sz;ta", "-,true,0,1,1," },
    { "n;o:1:-1;o:2:1000;dt;sz;ta", "-,true,true,1,1,2," },
    { "n;o:1:-1;o:2:-1;o:3:-1;dtm:2;sz;ta", "-,true,true,true,2,1,3," },
    { "n;o:1:-1;dtm:0;sz;ta", "-,true,0,1,1," },
    { "n;o:1:-1;dtm:-1;sz;ta", "-,true,0,1,1," },
    { "n;o:1:-1;o:2:1000;w:400;dt;sz;ta", "-,true,true,-,1,1,2," },
    { "n;pt:0;sz", "-,~,0," },
    { "n;pt:10;sz", "-,~,0," },
    { "n;o:1:50;pt:0;sz;pt:400;sz;ie", "-,true,~,1,1,0,true," },
    { "n;o:1:1000;pt:10;sz;ta", "-,true,~,1,1," },
    { "n;pt:-5;sz", "-,~,0," },
    { "n;o:1:-1;t;sz;ie", "-,true,1,0,true," },
    { "n;o:1:-1;o:2:50;t;ta;pt:400;ta;sz", "-,true,true,1,2,2,~,0," },
    { "n;i;t;ic", "-,-,!InterruptedException,false," },
    { "n;o:1:-1;i;p;ic;ic;p;ic", "-,true,-,1,true,true,~,true," },
    { "n;i;pt:0;ic", "-,-,!InterruptedException,false," },
    { "n;o:1:-1;o:2:1000;i;pt:0;ic;sz", "-,true,true,-,!InterruptedException,false,2," },
    { "n;i;pt:10;ic", "-,-,!InterruptedException,false," },
    { "n;i;p;k;sz;ic", "-,-,~,~,0,true," },
    { "n;i;o:1:-1;sz;ic;p;ic", "-,-,true,1,true,1,true," },
    { "n;i;rm;ic", "-,-,!NoSuchElementException,true," },
    { "n;i;e;ic", "-,-,!NoSuchElementException,true," },
    { "n;o:1:-1;i;t;ic;sz", "-,true,-,!InterruptedException,false,1," },
    { "n;i;dt;sz;ic", "-,-,0,0,true," },
    { "n;i;cl;sz;ic", "-,-,-,0,true," },
    { "n;o:2:1000;o:1:50;o:3:500;ta;it;sz", "-,true,true,true,1 2 3,1 2 3,3," },
    { "n;o:1:50;o:2:1000;o:3:500;o:4:-1;ta;it", "-,true,true,true,true,4 1 3 2,4 1 3 2," },
    { "n;o:1:50;o:2:1000;o:3:500;o:4:-1;p;ta;it", "-,true,true,true,true,4,1 2 3,1 2 3," },
    { "n;o:1:50;o:2:1000;o:3:500;o:4:-1;dt;ta;it", "-,true,true,true,true,1,1 2 3,1 2 3," },
    { "n;o:1:50;o:2:1000;o:3:500;o:4:-1;r:2;ta;it", "-,true,true,true,true,true,4 1 3,4 1 3," },
    { "n;o:1:50;o:2:1000;o:3:500;o:4:-1;cl;sz;ie;ta;it", "-,true,true,true,true,-,0,true,~,~," },
};

/**
 * Every row of the table above, asked of this queue in the order java was asked.
 * The table was printed by a java program that put the very same questions to
 * java.util.concurrent.DelayQueue itself, so a row that disagrees is a place
 * where this queue and that one part company.
 */
TEST(CDelayQueueTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_DELAY_QUEUE) /
            sizeof(JAVA_ANSWERED_OF_A_DELAY_QUEUE[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfADelayQueue(JAVA_ANSWERED_OF_A_DELAY_QUEUE[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_DELAY_QUEUE[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_DELAY_QUEUE[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_DELAY_QUEUE[i].answers;
    }
}


/**
 * Waiting for what is not there yet: four threads wait on one queue, and when
 * four things that have come due go in, each of the four is given one. A wake
 * that went astray would leave a thread waiting for ever.
 */
TEST(CDelayQueueTest, EachOfSeveralThreadsWaitingIsGivenOneOfItsOwn)
{
    const Integer THREADS = 4;

    static IBlockingQueue* sQueue = nullptr;
    static std::mutex sGuard;
    static Integer sGot = 0;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            AutoPtr<IInterface> got;
            FAIL_RETURN(sQueue->Take(got));
            if (nullptr == got) {
                return E_ILLEGAL_STATE_EXCEPTION;
            }
            {
                std::lock_guard<std::mutex> held(sGuard);
                sGot++;
            }
            return NOERROR;
        }
    };

    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    sQueue = queue;
    sGot = 0;

    std::vector<AutoPtr<Thread>> threads;
    for (Integer t = 0; t < THREADS; t++) {
        AutoPtr<Waiter> waiter = new Waiter();
        waiter->Constructor();
        ASSERT_EQ(NOERROR, waiter->Start());
        threads.push_back(waiter);
    }

    // They are waiting: nothing has come due, so nobody has been given
    // anything.
    Thread::Sleep(200, 0);
    {
        std::lock_guard<std::mutex> held(sGuard);
        EXPECT_EQ(0, sGot) << "nothing has come due yet";
    }

    // Four of them, every one of which has come due: four wakes.
    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, queue->Put(ComingDueIn("now", -1)));
    }

    for (Integer i = 0; i < 500; i++) {
        {
            std::lock_guard<std::mutex> held(sGuard);
            if (THREADS == sGot) {
                break;
            }
        }
        Thread::Sleep(10, 0);
    }

    for (Integer t = 0; t < (Integer)threads.size(); t++) {
        ASSERT_EQ(NOERROR, threads[t]->Join(10000));
    }
    EXPECT_EQ(THREADS, sGot) << "each of them was woken and given one";

    // And nothing is left behind for anybody else.
    Integer size = -1;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

namespace {

/** Puts a few already-due ones in while somebody else is draining. */
class PutSomeDueIn
    : public Thread
{
public:
    PutSomeDueIn(
        /* [in] */ ICollection* into,
        /* [in] */ Integer howMany,
        /* [in] */ const char* tag)
        : mInto(into)
        , mHowMany(howMany)
        , mTag(tag) {}

    ECode Run() override
    {
        for (Integer i = 0; i < mHowMany; i++) {
            char text[32];
            snprintf(text, sizeof(text), "%s%d", mTag.string(), (int)i);
            Boolean changed = false;
            FAIL_RETURN(mInto->Add(ComingDueIn(text, -1), &changed));
        }
        return NOERROR;
    }

private:
    ICollection* mInto;
    Integer mHowMany;
    String mTag;
};

}  // namespace

/**
 * Adding a gathering of them: itself is refused, an empty one changes
 * nothing, one holding a null handle is refused, and one holding things that
 * come due goes in whole and comes out by the time it comes due in (java's
 * testAddAll3, testAddAll5 and testAddAllSelf).
 */
TEST(CDelayQueueTest, WhatAddingAGatheringOfThemDoes)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());
    ASSERT_TRUE(nullptr != asQueue.Get());

    Integer size = -1;

    // A queue may not be added to itself.
    Boolean changed = true;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            asCollection->AddAll(asCollection, &changed));
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size) << "nothing was taken in";

    // An empty gathering changes nothing and says so.
    AutoPtr<IArrayList> empty;
    CArrayList::New(IID_IArrayList, (IInterface**)&empty);
    ASSERT_TRUE(nullptr != empty.Get());
    changed = true;
    EXPECT_EQ(NOERROR, asCollection->AddAll(ICollection::Probe(empty), &changed));
    EXPECT_FALSE(changed);

    // One holding a null handle is refused the way java refuses it.
    AutoPtr<IArrayList> withNothing;
    CArrayList::New(IID_IArrayList, (IInterface**)&withNothing);
    ASSERT_TRUE(nullptr != withNothing.Get());
    ASSERT_EQ(NOERROR, withNothing->Add(nullptr));
    changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            asCollection->AddAll(ICollection::Probe(withNothing), &changed));
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size) << "nothing that was refused went in";

    // One holding things that come due goes in whole.
    AutoPtr<IArrayList> all;
    CArrayList::New(IID_IArrayList, (IInterface**)&all);
    ASSERT_TRUE(nullptr != all.Get());
    ASSERT_EQ(NOERROR, all->Add(ComingDueIn("late", -100)));
    ASSERT_EQ(NOERROR, all->Add(ComingDueIn("early", -200)));
    changed = false;
    EXPECT_EQ(NOERROR, asCollection->AddAll(ICollection::Probe(all), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("early", NameOf(got).string())
            << "what comes due first comes out first, whatever went in first";
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("late", NameOf(got).string());
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * A drain that goes on while another thread is still putting in: everything
 * that was standing there when the drain began comes out, in the order it was
 * standing in, and nothing that was put in is lost (java's
 * testDrainToWithActivePut).
 */
TEST(CDelayQueueTest, WhatIsBeingDrainedWhileAnotherThreadIsStillPuttingIn)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    const Integer BEFORE = 3;
    const Integer DURING = 3;
    for (Integer i = 0; i < BEFORE; i++) {
        char text[32];
        snprintf(text, sizeof(text), "a%d", (int)i);
        Boolean changed = false;
        ASSERT_EQ(NOERROR, asCollection->Add(
                ComingDueIn(text, -300 + 10 * i), &changed));
        ASSERT_TRUE(changed);
    }

    AutoPtr<PutSomeDueIn> putter = new PutSomeDueIn(asCollection, DURING, "b");
    ASSERT_EQ(NOERROR, putter->Constructor());
    ASSERT_EQ(NOERROR, putter->Start());

    AutoPtr<IArrayList> sink;
    CArrayList::New(IID_IArrayList, (IInterface**)&sink);
    ASSERT_TRUE(nullptr != sink.Get());
    Integer drained = -1;
    ASSERT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(sink), &drained));
    EXPECT_GE(drained, BEFORE)
            << "everything standing there when the drain began comes out";

    AutoPtr<ICollection> into = ICollection::Probe(sink);
    ASSERT_TRUE(nullptr != into.Get());
    Array<IInterface*>* objs = nullptr;
    ASSERT_EQ(NOERROR, into->ToArray(&objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_GE(objs->GetLength(), BEFORE);
    for (Integer i = 0; i < BEFORE; i++) {
        char text[32];
        snprintf(text, sizeof(text), "a%d", (int)i);
        EXPECT_STREQ(text, NameOf((*objs)[i]).string())
                << "the order it was standing in is the order it comes out in";
    }
    delete objs;

    ASSERT_EQ(NOERROR, putter->Join(10000));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(BEFORE + DURING, size + drained)
            << "nothing that was put in may be lost";
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/**
 * B259: the deadline is not the last word on what stands in the queue. The
 * taker waits out its whole deadline and the thing in the queue comes due at
 * that very instant; java's poll asks what stands in the queue before it
 * gives the deadline the last word, and hands the thing over. What this one
 * answered was "nothing came due" while an overdue thing was left standing
 * in the queue behind it.
 */
TEST(CDelayQueueTest, WhatCameDueAtTheDeadlineItselfIsNotLeftBehind)
{
    const Integer ROUNDS = 60;
    Integer taken = 0;
    Integer answeredNull = 0;

    for (Integer round = 0; round < ROUNDS; round++) {
        static IBlockingQueue* sQueue = nullptr;
        static ECode sAnswer = NOERROR;
        static AutoPtr<IInterface> sGot;

        AutoPtr<IBlockingQueue> queue = NewQueue();
        ASSERT_TRUE(nullptr != queue.Get());
        sQueue = queue;
        sAnswer = -1;
        sGot = nullptr;

        class Taker
            : public Thread
        {
        public:
            ECode Run() override
            {
                sAnswer = sQueue->Poll(200, NewMilliseconds(), sGot);
                return NOERROR;
            }
        };

        AutoPtr<Taker> taker = new Taker();
        taker->Constructor();
        ASSERT_EQ(NOERROR, taker->Start());

        // The thing comes due at the very instant the taker's deadline falls:
        // both clocks read the same two hundred milliseconds.
        ASSERT_EQ(NOERROR, queue->Put(ComingDueIn("edge", 200)));

        ASSERT_EQ(NOERROR, taker->Join(10000));

        if (NOERROR == sAnswer && nullptr != sGot.Get()) {
            taken++;
            continue;
        }

        // The taker gave up: the queue must not be holding a thing that has
        // already come due - whatever stands there now was not due when the
        // taker's deadline fell.
        answeredNull++;
        AutoPtr<IInterface> head;
        ASSERT_EQ(NOERROR, queue->Poll(0, NewMilliseconds(), head));
        if (nullptr != head.Get()) {
            AutoPtr<IDelayed> due = IDelayed::Probe(head);
            ASSERT_TRUE(nullptr != due.Get());
            Long delay = 1;
            ASSERT_EQ(NOERROR, due->GetDelay(NewUnit(ITimeUnit::NANOSECONDS),
                    delay));
            EXPECT_LE(delay, 0)
                    << "round " << round << ": the taker gave up and left a"
                    << " thing that had already come due standing in the queue";
        }
    }

    EXPECT_GT(taken + answeredNull, 0);
}
