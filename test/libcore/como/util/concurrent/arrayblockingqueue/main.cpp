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
 * What is asked of a queue that waits: BlockingQueue, the counterpart of
 * java.util.concurrent.BlockingQueue, asked through the two coclasses this
 * library makes of it - CArrayBlockingQueue, which holds no more than it was
 * given room for, and CLinkedBlockingQueue, which holds as much as an Integer
 * can count. These are jsr166's BlockingQueueTest, the eighteen methods of the
 * contract that every such queue answers alike; every answer asserted below was
 * run on a JDK on this machine first (/home/xilong/hd8t/tmp/jprobe/St10.java).
 *
 * One answer of this library was not java's and is fixed here, in the two
 * halves everything else stands on, PutIn and TakeOut: an interrupt is asked
 * about **before** anything is done, not only once the call has found that it
 * has to wait. java's take, put and the two calls that are given a time take
 * the lock interruptibly, so a thread that was interrupted before it asked is
 * answered InterruptedException even when there was something to take out or
 * room to put in; this one used to answer the element - or take what was put
 * in - and say nothing about the interrupt at all, because the interrupt was
 * only looked for inside the wait.
 *
 * Asking once (offer and poll without a time) stays as it was: those are not
 * calls that wait, and java does not end them with an interrupt either. So
 * does a wait that is given no time at all - a negative one, or nothing: it is
 * answered there and then, and that was already so (the time is folded into
 * "ask once" before PutIn and TakeOut are reached). That case is kept here as a
 * guard, not as a fix.
 *
 * One thing that is this library's own and is left alone: `ToArray(nullptr)` is
 * answered with `E_POINTER_NULL_EXCEPTION` (the runtime's null code) while the
 * methods of this library answer `como::core::E_NULL_POINTER_EXCEPTION` - two
 * codes for one idea, both long-standing, and not what this batch is about.
 */
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IQueue.h"
#include "como.util.concurrent.CArrayBlockingQueue.h"
#include "como.util.concurrent.CLinkedBlockingQueue.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <como/core/CoreUtils.h>
#include <como/core/Thread.h>
#include <comosp.h>
#include <comotypes.h>
#include <test/gtest.h>

#include <chrono>

using namespace como;

using como::core::CoreUtils;
using como::core::IInteger;
using como::core::IThread;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;
using como::util::CArrayList;
using como::util::ICollection;
using como::util::IArrayList;
using como::util::IID_IArrayList;
using como::util::IID_IQueue;
using como::util::IQueue;
using como::util::concurrent::CArrayBlockingQueue;
using como::util::concurrent::CLinkedBlockingQueue;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::IBlockingQueue;
using como::util::concurrent::IID_IBlockingQueue;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;

static AutoPtr<IInterface> Box(
    /* [in] */ const char* text)
{
    return CoreUtils::Box(String(text));
}

static String TextOf(
    /* [in] */ IInterface* obj)
{
    String desc;
    if (nullptr == obj) {
        return String("<nothing>");
    }
    IObject::Probe(obj)->ToString(desc);
    return desc;
}

static AutoPtr<ITimeUnit> NewUnit(
    /* [in] */ Integer unit)
{
    AutoPtr<ITimeUnit> counted;
    CTimeUnit::New(unit, IID_ITimeUnit, (IInterface**)&counted);   // the New from the generated header
    return counted;
}

static AutoPtr<ITimeUnit> NewMilliseconds()
{
    return NewUnit(ITimeUnit::MILLISECONDS);
}

static AutoPtr<IBlockingQueue> NewQueue(
    /* [in] */ Integer capacity)
{
    AutoPtr<IBlockingQueue> queue;
    CArrayBlockingQueue::New(capacity, IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<IArrayList> NewSink()
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    return list;
}

static Long MillisSince(
    /* [in] */ std::chrono::steady_clock::time_point since)
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - since).count();
}

//-----------------------------------------------------------------------------
// What the waiting threads ask. Each one of them is a thread of this library, so
// it is a thread an interrupt can be asked of; the ones that interrupt
// themselves do it before they ask the queue anything.
//-----------------------------------------------------------------------------

static AutoPtr<IBlockingQueue> sQueue;
static AutoPtr<IInterface> sItem;
static AutoPtr<IInterface> sGot;
static ECode sOutcome = NOERROR;
static Boolean sChanged = false;
static Boolean sBack = false;

static void ResetWhatAThreadAsked()
{
    sGot = nullptr;
    sOutcome = NOERROR;
    sChanged = false;
    sBack = false;
}

/**
 * Interrupts the thread that is asking, which is the way a thread of this
 * library is interrupted before it asks the queue anything.
 */
static void InterruptMyself();

namespace {

/**
 * Asks for an element, being given a time that is nothing at all.
 */
class PollForNoTimeAtAll
    : public Thread
{
public:
    ECode Run() override
    {
        sOutcome = sQueue->Poll(NO_TIME, NewMilliseconds(), sGot);
        sBack = true;
        return NOERROR;
    }

    static const Long NO_TIME = -1;
};

/**
 * Asks to put one in, being given a time that is nothing at all.
 */
class OfferForNoTimeAtAll
    : public Thread
{
public:
    ECode Run() override
    {
        sOutcome = sQueue->Offer(sItem, NO_TIME, NewMilliseconds(), &sChanged);
        sBack = true;
        return NOERROR;
    }

    static const Long NO_TIME = -1;
};

/**
 * Asks the queue for something, having interrupted itself first.
 */
class InterruptedTaker
    : public Thread
{
public:
    ECode Run() override
    {
        InterruptMyself();
        sOutcome = sQueue->Take(sGot);
        sBack = true;
        return NOERROR;
    }
};

class InterruptedTimedTaker
    : public Thread
{
public:
    ECode Run() override
    {
        InterruptMyself();
        sOutcome = sQueue->Poll(5000, NewMilliseconds(), sGot);
        sBack = true;
        return NOERROR;
    }
};

class InterruptedPutter
    : public Thread
{
public:
    ECode Run() override
    {
        InterruptMyself();
        sOutcome = sQueue->Put(sItem);
        sBack = true;
        return NOERROR;
    }
};

class InterruptedTimedOfferer
    : public Thread
{
public:
    ECode Run() override
    {
        InterruptMyself();
        sOutcome = sQueue->Offer(sItem, 5000, NewMilliseconds(), &sChanged);
        sBack = true;
        return NOERROR;
    }
};

/**
 * The one that is not interrupted by an interrupt: putting in without asking
 * for a time is not a call that waits, so java does not end it either.
 */
class InterruptedOfferer
    : public Thread
{
public:
    ECode Run() override
    {
        InterruptMyself();
        sOutcome = IQueue::Probe(sQueue)->Offer(sItem, &sChanged);
        sBack = true;
        return NOERROR;
    }
};

/**
 * Waits for what the queue is asked for, and tells how long the wait was.
 */
class TimedTaker
    : public Thread
{
public:
    ECode Run() override
    {
        sOutcome = sQueue->Poll(300, NewMilliseconds(), sGot);
        sBack = true;
        return NOERROR;
    }
};

}  // namespace

static void InterruptMyself()
{
    IThread* me = nullptr;
    Thread::GetCurrentThread(&me);
    if (nullptr != me) {
        me->Interrupt();
    }
}

/**
 * Runs one of them and waits for it to come back, which is the answer that
 * matters when the bug is "it never comes back at all".
 */
static Boolean RanAndCameBack(
    /* [in] */ Thread* thread,
    /* [in] */ Long millis)
{
    if (FAILED(thread->Constructor())) {
        return false;
    }
    if (FAILED(thread->Start())) {
        return false;
    }
    thread->Join(millis);
    return sBack;
}

//-----------------------------------------------------------------------------

/**
 * What is refused outright: nothing is ever held by this queue, so every way of
 * putting it in - and the two timed calls asked without a way of counting the
 * time - are answered with the null error.
 */
TEST(ArrayBlockingQueueTest, WhatNothingIsAskedOfIt)
{
    AutoPtr<IBlockingQueue> queue = NewQueue(5);
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    Boolean changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Put(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->Offer(nullptr, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            queue->Offer(nullptr, 1, NewMilliseconds(), &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->Add(nullptr, &changed));

    // A gathering that is nothing, and one that holds nothing.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asCollection->AddAll(nullptr));
    AutoPtr<IArrayList> allNothing = NewSink();
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, allNothing->Add(nullptr));
    }
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            asCollection->AddAll(ICollection::Probe(allNothing)));

    // Asked to be counted without a way of counting the time.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            queue->Offer(Box("e"), 1, nullptr, &changed));
    AutoPtr<IInterface> got = Box("something");
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Poll(1, nullptr, got));

    // And the array to be filled in being nothing. (This one answers the
    // runtime's null code, not the one this library answers: two codes for one
    // idea, both long-standing.)
    EXPECT_EQ(E_POINTER_NULL_EXCEPTION, asCollection->ToArray(nullptr));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * What draining into is refused: a gathering that is nothing, and this queue
 * itself - both are answered before anything is taken out.
 */
TEST(ArrayBlockingQueueTest, WhatDrainingIntoIsRefused)
{
    AutoPtr<IBlockingQueue> queue = NewQueue(5);
    ASSERT_TRUE(nullptr != queue.Get());

    EXPECT_EQ(NOERROR, queue->Put(Box("one")));

    Integer number = -1;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->DrainTo(nullptr, &number));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            queue->DrainTo(ICollection::Probe(queue), &number));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->DrainTo(nullptr, 0, &number));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            queue->DrainTo(ICollection::Probe(queue), 0, &number));

    Integer size = -1;
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size) << "nothing was taken out on the way";
}

/**
 * Draining when the most it may take is not positive: it answers nothing and
 * takes nothing out, whether there was anything in it or not.
 */
TEST(ArrayBlockingQueueTest, WhatDrainingAnswersWhenTheMostIsNotPositive)
{
    AutoPtr<IBlockingQueue> queue = NewQueue(5);
    ASSERT_TRUE(nullptr != queue.Get());

    const Integer NO_ROOM_FOR_ONE[] = { 0, -1, -42, IInteger::MIN_VALUE };
    for (Integer n : NO_ROOM_FOR_ONE) {
        AutoPtr<IArrayList> sink = NewSink();
        Integer number = -1;
        EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(sink), n, &number));
        EXPECT_EQ(0, number);
        Integer sinkSize = -1;
        EXPECT_EQ(NOERROR, ICollection::Probe(sink)->GetSize(sinkSize));
        EXPECT_EQ(0, sinkSize);
    }

    EXPECT_EQ(NOERROR, queue->Put(Box("one")));
    for (Integer n : NO_ROOM_FOR_ONE) {
        AutoPtr<IArrayList> sink = NewSink();
        Integer number = -1;
        EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(sink), n, &number));
        EXPECT_EQ(0, number);
    }

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(head));
    EXPECT_STREQ("one", TextOf(head).string());
}

/**
 * What draining does when it is asked for: everything goes into the gathering,
 * and only as many as it was told to when it was told a number.
 */
TEST(ArrayBlockingQueueTest, WhatDrainingDoes)
{
    AutoPtr<IBlockingQueue> queue = NewQueue(5);
    ASSERT_TRUE(nullptr != queue.Get());

    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, queue->Put(Box("e")));
    }

    AutoPtr<IArrayList> sink = NewSink();
    Integer number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(sink), &number));
    EXPECT_EQ(3, number);
    Integer sinkSize = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(sink)->GetSize(sinkSize));
    EXPECT_EQ(3, sinkSize);

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);

    // And only as many as it was told to.
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, queue->Put(Box("e")));
    }
    AutoPtr<IArrayList> two = NewSink();
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(two), 2, &number));
    EXPECT_EQ(2, number);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * A wait that is given no time at all is no wait: it is answered there and then,
 * with nothing and with false, and the thread that asked is not put down.
 *
 * The threads below are asked with a bound on how long they may be waited for,
 * so "never came back" is a failure of this case rather than a hang of the
 * whole run; what they were waiting for is handed to them afterwards either
 * way.
 */
TEST(ArrayBlockingQueueTest, WhatAWaitThatIsGivenNoTimeAtAllAnswers)
{
    AutoPtr<IBlockingQueue> queue = NewQueue(5);
    ASSERT_TRUE(nullptr != queue.Get());

    ResetWhatAThreadAsked();
    sQueue = queue;
    AutoPtr<PollForNoTimeAtAll> poller = new PollForNoTimeAtAll();
    EXPECT_TRUE(RanAndCameBack(poller, 3000)) << "it was given no time to wait";
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_TRUE(nullptr == sGot.Get());

    // It is not waiting any more; give it what it was waiting for anyway, so
    // that a run that did wait for ever does not leave a thread behind.
    EXPECT_EQ(NOERROR, queue->Put(Box("late")));
    poller->Join(3000);

    // The same for putting in: a queue with no room in it answers false.
    AutoPtr<IBlockingQueue> full = NewQueue(1);
    ASSERT_TRUE(nullptr != full.Get());
    EXPECT_EQ(NOERROR, full->Put(Box("taken")));

    ResetWhatAThreadAsked();
    sQueue = full;
    sItem = Box("put-in");
    AutoPtr<OfferForNoTimeAtAll> offerer = new OfferForNoTimeAtAll();
    EXPECT_TRUE(RanAndCameBack(offerer, 3000)) << "it was given no time to wait";
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_FALSE(sChanged);

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IQueue::Probe(full)->Poll(head));
    offerer->Join(3000);

    Integer size = -1;
    AutoPtr<ICollection> asCollection = ICollection::Probe(full);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size) << "what it was given no time to put in is not in it";
}

/**
 * What an interrupt ends: the calls that wait are ended by one **before** they
 * get as far as waiting, so a thread that came to them interrupted is answered
 * even when there was something to take out or room to put in - which is what
 * java does, its take and put taking the lock interruptibly. Putting in without
 * asking for a time is not such a call, and is not ended by one.
 */
TEST(ArrayBlockingQueueTest, WhatAnInterruptEnds)
{
    // Taking out, with something in it: it stays in it.
    AutoPtr<IBlockingQueue> queue = NewQueue(5);
    ASSERT_TRUE(nullptr != queue.Get());
    EXPECT_EQ(NOERROR, queue->Put(Box("one")));

    ResetWhatAThreadAsked();
    sQueue = queue;
    AutoPtr<InterruptedTaker> taker = new InterruptedTaker();
    ASSERT_TRUE(RanAndCameBack(taker, 3000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_TRUE(nullptr == sGot.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size) << "what it was interrupted before taking is still in it";

    // Taking out with a time, with something in it: the same.
    ResetWhatAThreadAsked();
    AutoPtr<InterruptedTimedTaker> timedTaker = new InterruptedTimedTaker();
    ASSERT_TRUE(RanAndCameBack(timedTaker, 3000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_TRUE(nullptr == sGot.Get());
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);

    // And with nothing in it, which is the one it was always ended by.
    AutoPtr<IBlockingQueue> empty = NewQueue(5);
    ASSERT_TRUE(nullptr != empty.Get());
    ResetWhatAThreadAsked();
    sQueue = empty;
    AutoPtr<InterruptedTaker> takerOfNothing = new InterruptedTaker();
    ASSERT_TRUE(RanAndCameBack(takerOfNothing, 3000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);

    // Putting in, with room in it: nothing goes in.
    AutoPtr<IBlockingQueue> roomy = NewQueue(5);
    ASSERT_TRUE(nullptr != roomy.Get());
    ResetWhatAThreadAsked();
    sQueue = roomy;
    sItem = Box("put-in");
    AutoPtr<InterruptedPutter> putter = new InterruptedPutter();
    ASSERT_TRUE(RanAndCameBack(putter, 3000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_EQ(NOERROR, ICollection::Probe(roomy)->GetSize(size));
    EXPECT_EQ(0, size);

    ResetWhatAThreadAsked();
    AutoPtr<InterruptedTimedOfferer> timedOfferer = new InterruptedTimedOfferer();
    ASSERT_TRUE(RanAndCameBack(timedOfferer, 3000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_FALSE(sChanged);
    EXPECT_EQ(NOERROR, ICollection::Probe(roomy)->GetSize(size));
    EXPECT_EQ(0, size);

    // Putting in without asking for a time is not a call that waits, so an
    // interrupt does not end it: what was put in is in it.
    ResetWhatAThreadAsked();
    AutoPtr<InterruptedOfferer> offerer = new InterruptedOfferer();
    ASSERT_TRUE(RanAndCameBack(offerer, 3000));
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_TRUE(sChanged);
    EXPECT_EQ(NOERROR, ICollection::Probe(roomy)->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * What a wait that was given a time does: it waits no longer than it was given,
 * and answers nothing when nothing came; once something does come it is answered
 * at once.
 */
TEST(ArrayBlockingQueueTest, WhatAWaitThatIsGivenATimeDoes)
{
    AutoPtr<IBlockingQueue> queue = NewQueue(5);
    ASSERT_TRUE(nullptr != queue.Get());

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    AutoPtr<IInterface> got = Box("something");
    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    EXPECT_EQ(NOERROR, queue->Poll(300, ms, got));
    EXPECT_TRUE(nullptr == got.Get());
    EXPECT_GE(MillisSince(before), 250) << "it waited for the time it was given";

    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Put(Box("one")));
    EXPECT_EQ(NOERROR, queue->Poll(5000, ms, got));
    EXPECT_STREQ("one", TextOf(got).string());
    EXPECT_LT(MillisSince(before), 1000) << "and no longer once it was there";
}

/**
 * What is taken out by what it is equal to, and whether it is held: java's
 * testRemoveElement.
 */
TEST(ArrayBlockingQueueTest, WhatTakingOutByWhatItIsEqualToDoes)
{
    AutoPtr<IBlockingQueue> queue = NewQueue(5);
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    Boolean result = true;
    EXPECT_EQ(NOERROR, asCollection->Contains(Box("99"), result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, asCollection->Remove(Box("99"), &result));
    EXPECT_FALSE(result);

    for (Integer i = 0; i < 4; i++) {
        EXPECT_EQ(NOERROR, queue->Put(CoreUtils::Box(i)));
    }

    AutoPtr<IInterface> one = CoreUtils::Box(1);
    EXPECT_EQ(NOERROR, asCollection->Contains(one, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, asCollection->Remove(one, &result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, asCollection->Contains(one, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, asCollection->Remove(one, &result));
    EXPECT_FALSE(result) << "it is not in it a second time";

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(3, size);

    // What is left is what went in, in the order it went in.
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(head));
    EXPECT_STREQ("0", TextOf(head).string());
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(head));
    EXPECT_STREQ("2", TextOf(head).string());
}

/**
 * How many it holds and how much room is left: one that was given room for two,
 * and one that was given none to speak of - which is what CLinkedBlockingQueue
 * is made as when it is given nothing.
 */
TEST(ArrayBlockingQueueTest, HowManyItHoldsAndHowMuchRoomIsLeft)
{
    AutoPtr<IBlockingQueue> two = NewQueue(2);
    ASSERT_TRUE(nullptr != two.Get());

    Integer room = -1;
    EXPECT_EQ(NOERROR, two->RemainingCapacity(room));
    EXPECT_EQ(2, room);
    Boolean changed = false;
    EXPECT_EQ(NOERROR, IQueue::Probe(two)->Offer(Box("one"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, two->RemainingCapacity(room));
    EXPECT_EQ(1, room);
    EXPECT_EQ(NOERROR, IQueue::Probe(two)->Offer(Box("two"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, two->RemainingCapacity(room));
    EXPECT_EQ(0, room);

    // With no room left, asking once answers false, and Add - the form that
    // fails instead of answering - answers IllegalStateException.
    EXPECT_EQ(NOERROR, IQueue::Probe(two)->Offer(Box("three"), &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, IQueue::Probe(two)->Add(Box("three")));

    // A room that is not positive is refused when it is made.
    AutoPtr<IBlockingQueue> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CArrayBlockingQueue::New(0, IID_IBlockingQueue, (IInterface**)&none));
    EXPECT_TRUE(nullptr == none.Get());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CArrayBlockingQueue::New(-1, IID_IBlockingQueue, (IInterface**)&none));
    EXPECT_TRUE(nullptr == none.Get());

    // One that holds as much as an Integer can count: room is never what stops
    // it, and putting in never waits.
    AutoPtr<IBlockingQueue> endless;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&endless);
    ASSERT_TRUE(nullptr != endless.Get());
    EXPECT_EQ(NOERROR, endless->RemainingCapacity(room));
    EXPECT_GT(room, 0);
    for (Integer i = 0; i < 100; i++) {
        EXPECT_EQ(NOERROR, endless->Put(CoreUtils::Box(i)));
    }
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(endless)->GetSize(size));
    EXPECT_EQ(100, size);
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IQueue::Probe(endless)->Poll(head));
    EXPECT_STREQ("0", TextOf(head).string());
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
