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
#include "como.util.IIterator.h"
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
#include <thread>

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
using como::util::IIterator;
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


/** What a walk over it hands out, written the way the table writes it. */
static void AppendTheWholeWalk(
    /* [in] */ String& out,
    /* [in] */ IIterator* walk)
{
    String said;
    Boolean has = false;
    while (SUCCEEDED(walk->HasNext(has)) && has) {
        AutoPtr<IInterface> one;
        if (FAILED(walk->Next(one))) {
            break;
        }
        if (said.GetLength() > 0) {
            said += String(" ");
        }
        said += (nullptr == one.Get() ? String("~") : TextOf(one));
    }
    out += (0 == said.GetLength() ? String("~,") : said + String(","));
}


//--------------------------------------------------------------------------
// What java.util.concurrent.ArrayBlockingQueue answers to one thread that asks
// everything there is to ask, and the same questions asked of this queue.
//
//   n:K    make one that holds no more than K      n:K,f  the same, fair
//   n:0    make one that holds no more than none
//
// What goes in is V, a whole number. Nothing at all may not go in: this queue
// refuses it, which is one of the things the table asks about.
//
//   a:V Add(V)      an  Add(nothing)     o:V Offer(V)   on  Offer(nothing)
//   pu:V Put(V)     ac:V,V AddAll(those) acn AddAll(null)   acs AddAll(itself)
//   p   Poll()      pp  Peek()      e  Element()     rm  Remove()
//   pt:N Poll(N ms) tf  Take()
//   c:V Contains(V)     cn Contains(nothing)
//   ro:V Remove(V)      ron Remove(nothing)
//   ca:V,V ContainsAll(those)   ra:V,V RemoveAll(those)   rt:V,V RetainAll(those)
//   cl Clear()     sz GetSize()    ie IsEmpty()    rc RemainingCapacity()
//   it  walk over it    ir  walk one step, then take it out by way of the walk
//   dt  DrainTo(that)   dt:N DrainTo(that, at most N)
//   dtn DrainTo(null)   dts DrainTo(itself)
//   i   interrupt oneself
//
// What is answered: ~ is what "there was none" looks like; true and false are
// themselves; - is what a call answers that gives nothing back; and !Name is
// what a refusal is called in java.
//--------------------------------------------------------------------------

/** The name java gives to what this library answers when it refuses. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::core::E_ILLEGAL_STATE_EXCEPTION) {
        return String("IllegalStateException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::core::E_INTERRUPTED_EXCEPTION) {
        return String("InterruptedException");
    }
    if (ec == como::E_UNSUPPORTED_OPERATION_EXCEPTION) {
        return String("UnsupportedOperationException");
    }
    return String("Refused");
}

/** What a refusal looks like in the table: !Name, */
static void AppendWhatWentWrong(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    out += String("!") + NameOfWhatWentWrong(ec) + String(",");
}

/** What a call that gives nothing back looks like. */
static void AppendNothing(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        AppendWhatWentWrong(out, ec);
    }
    else {
        out += String("-,");
    }
}

static void AppendWhatWasAsked(
    /* [in] */ String& out,
    /* [in] */ ECode ec,
    /* [in] */ Boolean answer)
{
    if (FAILED(ec)) {
        AppendWhatWentWrong(out, ec);
    }
    else {
        out += (answer ? String("true,") : String("false,"));
    }
}

static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer howMany)
{
    out += String::Format("%d", howMany) + String(",");
}

/** What came out: ~ when there was nothing. */
static void AppendWhatCameOut(
    /* [in] */ String& out,
    /* [in] */ IInterface* thing)
{
    out += (nullptr == thing ? String("~,") : TextOf(thing) + String(","));
}

/** What goes in: a box holding the number, as the text of it. */
static AutoPtr<IInterface> ThingIn(
    /* [in] */ const String& step)
{
    Integer colon = step.IndexOf(":");
    Integer second = step.IndexOf(":", colon + 1);
    String text = (second < 0) ? step.Substring(colon + 1, step.GetLength())
                               : step.Substring(colon + 1, second);
    return Box(text.string());
}

/** A collection holding the numbers of a step, written after the tag: V,V,... */
static AutoPtr<IArrayList> NewListHolding(
    /* [in] */ const String& tail)
{
    AutoPtr<IArrayList> list = NewSink();
    if (tail.GetLength() == 0) {
        return list;
    }
    Integer from = 0;
    while (from <= tail.GetLength()) {
        Integer comma = tail.IndexOf(",", from);
        if (comma < 0) {
            comma = tail.GetLength();
        }
        String text = tail.Substring(from, comma);
        if (text.GetLength() > 0) {
            list->Add(Box(text.string()), nullptr);
        }
        from = comma + 1;
    }
    return list;
}

/** Asks the queue everything the row asks, and answers the way java did. */
static String AskOfAQueueThatWaits(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IBlockingQueue> queue;
    AutoPtr<IIterator> kept;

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

        if (step.StartsWith("n:")) {
            String spec = step.Substring(2, step.GetLength());
            Integer comma = spec.IndexOf(",");
            String digits = (comma < 0) ? spec : spec.Substring(0, comma);
            Integer capacity = 0;
            for (Integer i = 0; i < digits.GetLength(); i++) {
                Boolean minus = (digits.GetChar(i) == '-' && i == 0);
                if (!minus) {
                    capacity = capacity * 10 + (digits.GetChar(i) - '0');
                }
            }
            if (digits.StartsWith("-")) {
                capacity = -capacity;
            }
            queue = nullptr;
            kept = nullptr;
            ECode ec;
            if (comma >= 0 && spec.Substring(comma + 1, spec.GetLength()).Equals("f")) {
                ec = CArrayBlockingQueue::New(capacity, true, IID_IBlockingQueue,
                        (IInterface**)&queue);
            }
            else {
                ec = CArrayBlockingQueue::New(capacity, IID_IBlockingQueue,
                        (IInterface**)&queue);
            }
            AppendNothing(out, ec);
            continue;
        }

        if (nullptr == queue.Get()) {
            out += String("!NullPointerException,");
            continue;
        }

        AutoPtr<IQueue> asQueue = IQueue::Probe(queue.Get());
        AutoPtr<ICollection> asColl = ICollection::Probe(queue.Get());

        if (step.Equals("i")) {
            AutoPtr<IThread> self;
            Thread::GetCurrentThread(&self);
            self->Interrupt();
            out += String("-,");
        }

        else if (step.Equals("sz")) {
            Integer size = -1;
            ECode ec = asColl->GetSize(size);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowMany(out, size);
            }
        }
        else if (step.Equals("ie")) {
            Boolean empty = false;
            ECode ec = asColl->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                out += (empty ? String("true,") : String("false,"));
            }
        }
        else if (step.Equals("rc")) {
            Integer room = -1;
            ECode ec = queue->RemainingCapacity(room);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowMany(out, room);
            }
        }

        // Putting in
        else if (step.StartsWith("a:") || step.Equals("an")) {
            Boolean changed = false;
            ECode ec = asQueue->Add(step.Equals("an") ? nullptr : ThingIn(step),
                    &changed);
            AppendWhatWasAsked(out, ec, changed);
        }
        else if (step.StartsWith("o:") || step.Equals("on")) {
            Boolean changed = false;
            ECode ec = asQueue->Offer(step.Equals("on") ? nullptr : ThingIn(step),
                    &changed);
            AppendWhatWasAsked(out, ec, changed);
        }
        else if (step.StartsWith("pu:")) {
            AppendNothing(out, queue->Put(ThingIn(step)));
        }
        else if (step.StartsWith("ot:")) {
            Integer colon = step.LastIndexOf(":");
            Integer ms = 0;
            for (Integer i = colon + 1; i < step.GetLength(); i++) {
                ms = ms * 10 + (step.GetChar(i) - '0');
            }
            Boolean changed = false;
            ECode ec = queue->Offer(ThingIn(step), ms, NewMilliseconds(),
                    &changed);
            AppendWhatWasAsked(out, ec, changed);
        }
        else if (step.StartsWith("ac:")) {
            Boolean changed = false;
            ECode ec = asColl->AddAll(
                    ICollection::Probe(NewListHolding(
                            step.Substring(3, step.GetLength())).Get()), &changed);
            AppendWhatWasAsked(out, ec, changed);
        }
        else if (step.Equals("acn")) {
            Boolean changed = false;
            AppendWhatWentWrong(out, asColl->AddAll(nullptr, &changed));
        }
        else if (step.Equals("acs")) {
            Boolean changed = false;
            ECode ec = asColl->AddAll(asColl.Get(), &changed);
            AppendWhatWasAsked(out, ec, changed);
        }

        // Taking out
        else if (step.Equals("p")) {
            AutoPtr<IInterface> head;
            ECode ec = asQueue->Poll(head);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatCameOut(out, head);
            }
        }
        else if (step.Equals("pp")) {
            AutoPtr<IInterface> head;
            ECode ec = asQueue->Peek(head);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatCameOut(out, head);
            }
        }
        else if (step.Equals("e")) {
            AutoPtr<IInterface> head;
            ECode ec = asQueue->Element(head);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatCameOut(out, head);
            }
        }
        else if (step.Equals("rm")) {
            AutoPtr<IInterface> head;
            ECode ec = asQueue->Remove(&head);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatCameOut(out, head);
            }
        }
        else if (step.StartsWith("pt:")) {
            Integer ms = 0;
            Boolean minus = step.Substring(3, step.GetLength()).StartsWith("-");
            for (Integer i = 3; i < step.GetLength(); i++) {
                Char c = step.GetChar(i);
                if (c >= '0' && c <= '9') {
                    ms = ms * 10 + (c - '0');
                }
            }
            if (minus) {
                ms = -ms;
            }
            AutoPtr<IInterface> head;
            ECode ec = queue->Poll(ms, NewMilliseconds(), head);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatCameOut(out, head);
            }
        }
        else if (step.Equals("tf")) {
            AutoPtr<IInterface> head;
            ECode ec = queue->Take(head);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatCameOut(out, head);
            }
        }

        // Asking without changing anything
        else if (step.StartsWith("c:") || step.Equals("cn")) {
            Boolean there = false;
            ECode ec = asColl->Contains(step.Equals("cn") ? nullptr
                    : ThingIn(step), there);
            AppendWhatWasAsked(out, ec, there);
        }
        else if (step.StartsWith("ro:") || step.Equals("ron")) {
            Boolean gone = false;
            ECode ec = asColl->Remove(step.Equals("ron") ? nullptr
                    : ThingIn(step), &gone);
            AppendWhatWasAsked(out, ec, gone);
        }
        else if (step.StartsWith("ca:")) {
            Boolean there = false;
            ECode ec = asColl->ContainsAll(ICollection::Probe(NewListHolding(
                    step.Substring(3, step.GetLength())).Get()), there);
            AppendWhatWasAsked(out, ec, there);
        }
        else if (step.StartsWith("ra:")) {
            Boolean changed = false;
            ECode ec = asColl->RemoveAll(ICollection::Probe(NewListHolding(
                    step.Substring(3, step.GetLength())).Get()), &changed);
            AppendWhatWasAsked(out, ec, changed);
        }
        else if (step.StartsWith("rt:")) {
            Boolean changed = false;
            ECode ec = asColl->RetainAll(ICollection::Probe(NewListHolding(
                    step.Substring(3, step.GetLength())).Get()), &changed);
            AppendWhatWasAsked(out, ec, changed);
        }
        else if (step.Equals("cl")) {
            AppendNothing(out, asColl->Clear());
        }

        // Draining
        else if (step.StartsWith("dt") && !step.StartsWith("dtn")
                && !step.StartsWith("dts")) {
            AutoPtr<IArrayList> sink = NewSink();
            Integer drained = -1;
            ECode ec;
            if (step.GetLength() > 3) {
                Integer most = 0;
                Boolean minus = step.Substring(3, step.GetLength())
                        .StartsWith("-");
                for (Integer i = 3; i < step.GetLength(); i++) {
                    Char c = step.GetChar(i);
                    if (c >= '0' && c <= '9') {
                        most = most * 10 + (c - '0');
                    }
                }
                ec = queue->DrainTo(ICollection::Probe(sink.Get()),
                        minus ? -most : most, &drained);
            }
            else {
                ec = queue->DrainTo(ICollection::Probe(sink.Get()), &drained);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowMany(out, drained);
            }
        }
        else if (step.Equals("dtn")) {
            Integer drained = -1;
            AppendWhatWentWrong(out, queue->DrainTo(nullptr, &drained));
        }
        else if (step.Equals("dts")) {
            Integer drained = -1;
            ECode ec = queue->DrainTo(asColl.Get(), &drained);
            AppendWhatWentWrong(out, ec);
        }

        // A walk over it, and the walk that was kept
        else if (step.Equals("it")) {
            AutoPtr<IIterator> walk;
            ECode ec = asColl->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            AppendTheWholeWalk(out, walk);
        }
        else if (step.Equals("ik")) {
            kept = nullptr;
            AppendNothing(out, asColl->GetIterator(kept));
        }
        else if (step.Equals("iw")) {
            if (nullptr == kept.Get()) {
                out += String("!NullPointerException,");
            }
            else {
                AppendTheWholeWalk(out, kept);
            }
        }
        else if (step.Equals("ir")) {
            // One step of the walk, then that one is taken out by way of the
            // walk itself, which is what java asks of a walk over a queue.
            AutoPtr<IIterator> walk;
            ECode ec = asColl->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            Boolean next = false;
            ec = walk->HasNext(next);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            if (!next) {
                out += String("~,");
                continue;
            }
            AutoPtr<IInterface> one;
            ec = walk->Next(one);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            ec = walk->Remove();
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatCameOut(out, one);
            }
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfAQueueThatWaits
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfAQueueThatWaits JAVA_ANSWERED_OF_A_QUEUE_THAT_WAITS[] = {
    { "n:3;sz;ie;rc;it", "-,0,true,3,~," },
    { "n:1;sz;ie;rc", "-,0,true,1," },
    { "n:0;sz", "!IllegalArgumentException,!NullPointerException," },
    { "n:-1;sz", "!IllegalArgumentException,!NullPointerException," },
    { "n:3,f;sz;rc", "-,0,3," },
    { "n:3;pp;e;p;rm;sz", "-,~,!NoSuchElementException,~,!NoSuchElementException,0," },
    { "n:3;cn;ron;sz", "-,false,false,0," },
    { "n:3;ac:;sz", "-,false,0," },
    { "n:3;ca:;sz", "-,true,0," },
    { "n:3;ir;sz", "-,~,0," },
    { "n:3;cl;sz;rc", "-,-,0,3," },
    { "n:2;a:1;sz;rc;it", "-,true,1,1,1," },
    { "n:2;a:1;a:2;sz;rc;it", "-,true,true,2,0,1 2," },
    { "n:2;a:1;a:2;a:3;sz;rc", "-,true,true,!IllegalStateException,2,0," },
    { "n:2;a:1;a:2;o:3;sz;rc", "-,true,true,false,2,0," },
    { "n:2;a:1;a:2;o:2;sz;rc", "-,true,true,false,2,0," },
    { "n:2;pu:1;pu:2;sz;rc;it", "-,-,-,2,0,1 2," },
    { "n:2;an;sz", "-,!NullPointerException,0," },
    { "n:2;on;sz", "-,!NullPointerException,0," },
    { "n:2;a:1;an;sz", "-,true,!NullPointerException,1," },
    { "n:2;a:1;a:2;ot:3:50;sz;rc", "-,true,true,false,2,0," },
    { "n:2;a:1;ot:2:50;sz;rc", "-,true,true,2,0," },
    { "n:3;a:1;a:2;p;sz;it;rc", "-,true,true,1,1,2,2," },
    { "n:3;a:1;a:2;pp;sz;it", "-,true,true,1,2,1 2," },
    { "n:3;a:1;a:2;e;sz", "-,true,true,1,2," },
    { "n:3;a:1;a:2;rm;sz;it", "-,true,true,1,1,2," },
    { "n:3;a:1;a:2;tf;sz;it", "-,true,true,1,1,2," },
    { "n:3;a:1;pt:50;sz;it", "-,true,1,0,~," },
    { "n:3;pt:50;sz", "-,~,0," },
    { "n:3;pt:0;sz", "-,~,0," },
    { "n:3;pt:-5;sz", "-,~,0," },
    { "n:3;a:1;a:2;ro:1;sz;it;ro:1;sz", "-,true,true,true,1,2,false,1," },
    { "n:3;a:1;a:2;ro:9;sz;it", "-,true,true,false,2,1 2," },
    { "n:3;a:1;a:2;c:1;c:9;sz", "-,true,true,true,false,2," },
    { "n:3;ac:1,2;sz;it;rc", "-,true,2,1 2,1," },
    { "n:3;a:1;ac:2,3;sz;it", "-,true,true,3,1 2 3," },
    { "n:3;a:1;ac:2,3,4;sz;it", "-,true,!IllegalStateException,3,1 2 3," },
    { "n:3;a:1;a:2;ca:1,2;sz", "-,true,true,true,2," },
    { "n:3;a:1;a:2;ca:1,9;sz", "-,true,true,false,2," },
    { "n:3;a:1;a:2;ra:1;sz;it;rc", "-,true,true,true,1,2,2," },
    { "n:3;a:1;a:2;ra:9;sz;it", "-,true,true,false,2,1 2," },
    { "n:3;a:1;a:2;ra:;sz;it", "-,true,true,false,2,1 2," },
    { "n:3;a:1;a:2;rt:1;sz;it", "-,true,true,true,1,1," },
    { "n:3;a:1;a:2;rt:;sz;it", "-,true,true,true,0,~," },
    { "n:3;a:1;a:2;acn;sz", "-,true,true,!NullPointerException,2," },
    { "n:3;a:1;a:2;acs;sz", "-,true,true,!IllegalArgumentException,2," },
    { "n:3;a:1;a:2;dt;sz;rc;it", "-,true,true,2,0,3,~," },
    { "n:3;a:1;a:2;dt:1;sz;it", "-,true,true,1,1,2," },
    { "n:3;a:1;a:2;dt:0;sz;it", "-,true,true,0,2,1 2," },
    { "n:3;a:1;a:2;dt:-1;sz;it", "-,true,true,0,2,1 2," },
    { "n:3;a:1;a:2;dt:9;sz;it", "-,true,true,2,0,~," },
    { "n:3;dt;sz", "-,0,0," },
    { "n:3;a:1;dtn;sz", "-,true,!NullPointerException,1," },
    { "n:3;a:1;dts;sz", "-,true,!IllegalArgumentException,1," },
    { "n:3;a:1;a:2;ir;sz;it;rc", "-,true,true,1,1,2,2," },
    { "n:3;a:1;a:2;a:3;ir;ir;sz;it", "-,true,true,true,1,2,1,3," },
    { "n:3;a:1;a:2;p;ir;sz;it", "-,true,true,1,2,0,~," },
    { "n:3;i;tf;sz", "-,-,!InterruptedException,0," },
    { "n:3;a:1;i;tf;sz;it", "-,true,-,!InterruptedException,1,1," },
    { "n:3;i;pt:50;sz", "-,-,!InterruptedException,0," },
    { "n:2;a:1;a:2;i;pu:3;sz", "-,true,true,-,!InterruptedException,2," },
    { "n:2;a:1;a:2;i;ot:3:50;sz", "-,true,true,-,!InterruptedException,2," },
    { "n:3;a:1;a:1;a:2;ir;sz;it", "-,true,true,true,1,2,1 2," },
    { "n:3;a:1;ir;ir;sz;it", "-,true,1,~,0,~," },
    { "n:3;a:1;a:2;ir;ir;sz;it", "-,true,true,1,2,0,~," },
    { "n:3;a:1;a:2;it;ir;sz;it", "-,true,true,1 2,1,1,2," },
    { "n:3;a:1;a:2;p;p;ir;sz;it", "-,true,true,1,2,~,0,~," },
    { "n:3;a:1;a:2;ro:1;ir;sz;it", "-,true,true,true,2,0,~," },
    { "n:3;a:1;a:1;sz;it;c:1", "-,true,true,2,1 1,true," },
    { "n:3;a:1;a:1;a:2;ro:1;sz;it", "-,true,true,true,true,2,1 2," },
    { "n:3;a:1;a:2;cl;a:3;sz;it;rc", "-,true,true,-,true,1,3,2," },
};

/**
 * Every row of the table above, asked of this queue in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.ArrayBlockingQueue itself, so a row that
 * disagrees is a place where this queue and that one part company.
 */
TEST(ArrayBlockingQueueTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_QUEUE_THAT_WAITS) /
            sizeof(JAVA_ANSWERED_OF_A_QUEUE_THAT_WAITS[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfAQueueThatWaits(
                JAVA_ANSWERED_OF_A_QUEUE_THAT_WAITS[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_QUEUE_THAT_WAITS[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_QUEUE_THAT_WAITS[i].steps
                << " got: " << got.string()
                << " wanted: "
                << JAVA_ANSWERED_OF_A_QUEUE_THAT_WAITS[i].answers;
    }
}


//-----------------------------------------------------------------------------
// What taking out by way of the walk does to a thread that is waiting for room.
// A row of the table can ask whether a thing came out, but not whether the
// thread that was waiting for room was woken for it.
//-----------------------------------------------------------------------------

namespace {

/** Wants to put one in where there is no room, and waits for room. */
class RoomWaiter
    : public Thread
{
public:
    ECode Run() override
    {
        sOutcome = sQueue->Put(sItem);
        sBack = true;
        return NOERROR;
    }
};

}  // namespace

TEST(ArrayBlockingQueueTest, WhatTakingOutByWayOfTheWalkDoesToAThreadThatWaitsForRoom)
{
    AutoPtr<IBlockingQueue> queue = NewQueue(2);
    ASSERT_TRUE(nullptr != queue.Get());
    EXPECT_EQ(NOERROR, queue->Put(Box("1")));
    EXPECT_EQ(NOERROR, queue->Put(Box("2")));

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue.Get());

    // A thread that wants to put a third one in: there is no room, so it waits.
    ResetWhatAThreadAsked();
    sQueue = queue;
    sItem = Box("3");
    AutoPtr<RoomWaiter> waiter = new RoomWaiter();
    ASSERT_EQ(NOERROR, waiter->Constructor());
    ASSERT_EQ(NOERROR, waiter->Start());
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // Taking one out by way of the walk has to be taking one out: the room it
    // makes is room somebody may be waiting for.
    AutoPtr<IIterator> walk;
    ASSERT_EQ(NOERROR, asCollection->GetIterator(walk));
    Boolean has = false;
    ASSERT_EQ(NOERROR, walk->HasNext(has));
    ASSERT_TRUE(has);
    AutoPtr<IInterface> one;
    EXPECT_EQ(NOERROR, walk->Next(one));
    EXPECT_EQ(NOERROR, walk->Remove()) << "a walk over a queue may take out";

    EXPECT_EQ(NOERROR, waiter->Join(5000));
    EXPECT_TRUE(sBack) << "the thread that was waiting for room was woken";
    EXPECT_EQ(NOERROR, sOutcome);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size) << "what the walk took out made room, and it was used";
}

namespace {

/** A fair queue of the size asked for: only the array one can be fair. */
AutoPtr<IBlockingQueue> NewFairQueue(
    /* [in] */ Integer capacity)
{
    AutoPtr<IBlockingQueue> queue;
    CArrayBlockingQueue::New(capacity, true, IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

/** Puts one element in and remembers that it came back. */
class FairPutter
    : public Thread
{
public:
    ECode Run() override
    {
        sBack = false;
        sOutcome = mQueue->Put(mItem);
        sBack = true;
        return NOERROR;
    }

    AutoPtr<IBlockingQueue> mQueue;
    AutoPtr<IInterface> mItem;
};

/** Takes one element out and remembers what it was. */
class FairTaker
    : public Thread
{
public:
    ECode Run() override
    {
        sBack = false;
        sGot = nullptr;
        sOutcome = mQueue->Take(sGot);
        sBack = true;
        return NOERROR;
    }

    AutoPtr<IBlockingQueue> mQueue;
};

}  // namespace

/**
 * A caller that asks for room and is refused, and a caller that asks for an
 * element and is refused, must not take the turn of a thread that is waiting
 * for the same thing. Java's fair queues keep the turns among the waiters; an
 * ask that comes and goes without waiting is not one of them.
 *
 * Both halves are the same shape: a thread is left waiting, an ask that cannot
 * be met is answered "no", and then the one thing the waiter needs is given -
 * and it has to be the waiter that gets it, not a turn kept for a thread that
 * has already gone.
 */
TEST(ArrayBlockingQueueTest, ARefusedAskDoesNotTakeTheTurnOfAThreadThatWaits)
{
    // Putting in: the queue is full, and a thread waits for room.
    {
        AutoPtr<IBlockingQueue> queue = NewFairQueue(1);
        ASSERT_TRUE(queue != nullptr);
        EXPECT_EQ(NOERROR, queue->Put(Box("first")));

        ResetWhatAThreadAsked();
        AutoPtr<FairPutter> putter = new FairPutter();
        ASSERT_EQ(NOERROR, putter->Constructor());
        putter->mQueue = queue;
        putter->mItem = Box("second");
        ASSERT_EQ(NOERROR, putter->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        // An ask for room that does not wait: there is none, and it is refused.
        Boolean changed = true;
        ASSERT_EQ(NOERROR, IQueue::Probe(queue.Get())->Offer(Box("third"), &changed));
        EXPECT_FALSE(changed) << "the queue took an element with no room for it";

        // Now the room is made, and the thread that waited for it goes in.
        AutoPtr<IInterface> taken;
        ASSERT_EQ(NOERROR, queue->Take(taken));
        EXPECT_EQ(NOERROR, putter->Join(5000));
        EXPECT_TRUE(sBack) << "the thread that waited for room lost its turn to a refused ask";
        EXPECT_EQ(NOERROR, sOutcome);

        // What is in it is the waiter's element, and only that one: the ask
        // that was refused did not go in behind its back.
        Integer size = -1;
        ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetSize(size));
        EXPECT_EQ(1, size) << "what was refused went in after all, or the waiter did not";
        AutoPtr<IInterface> head;
        ASSERT_EQ(NOERROR, IQueue::Probe(queue.Get())->Peek(head));
        ASSERT_TRUE(head != nullptr);
        EXPECT_STREQ("second", TextOf(head).string());
    }

    // Taking out: the queue is empty, and a thread waits for an element.
    {
        AutoPtr<IBlockingQueue> queue = NewFairQueue(1);
        ASSERT_TRUE(queue != nullptr);

        ResetWhatAThreadAsked();
        AutoPtr<FairTaker> taker = new FairTaker();
        ASSERT_EQ(NOERROR, taker->Constructor());
        taker->mQueue = queue;
        ASSERT_EQ(NOERROR, taker->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        AutoPtr<IInterface> nothing;
        ASSERT_EQ(NOERROR, IQueue::Probe(queue.Get())->Poll(nothing));
        EXPECT_TRUE(nothing == nullptr) << "an empty queue answered an element";

        ASSERT_EQ(NOERROR, queue->Put(Box("late")));
        EXPECT_EQ(NOERROR, taker->Join(5000));
        EXPECT_TRUE(sBack) << "the thread that waited for an element lost its turn to a refused ask";
        EXPECT_EQ(NOERROR, sOutcome);
        ASSERT_TRUE(sGot != nullptr);
        EXPECT_STREQ("late", TextOf(sGot).string());
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
