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
 * What is asked of a queue that waits: CArrayBlockingQueue and
 * CLinkedBlockingQueue, the counterparts of
 * java.util.concurrent.ArrayBlockingQueue and LinkedBlockingQueue.
 *
 * The two of them are served by one implementation, so what is asked here is
 * asked of both, and the two places they differ are asked of each: how much
 * they hold when they are told nothing, and that only the array one can be
 * made fair.
 *
 * What the numbers in the waiting cases are was read off a JDK on this
 * machine first where java says something about them.
 */
#include "como.util.concurrent.CArrayBlockingQueue.h"
#include "como.util.concurrent.CLinkedBlockingQueue.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.CArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IList.h"
#include <como/core/Thread.h>
#include "como.util.IQueue.h"
#include "como.util.IIterator.h"
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.core.IThread.h"
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
#include <chrono>
#include <vector>

using namespace como;
using como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IID_IThread;
using como::core::IThread;
using como::core::Thread;
using como::core::CInteger;
using como::core::IInteger;
using como::util::concurrent::CArrayBlockingQueue;
using como::util::concurrent::CLinkedBlockingQueue;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::IBlockingQueue;
using como::util::concurrent::ITimeUnit;
using como::util::ICollection;
using como::util::IIterator;
using como::util::IID_IList;
using como::util::IQueue;
using como::util::CArrayList;
using como::util::IList;
using como::util::IIterator;
using como::util::IList;
using como::core::IID_IInteger;
using como::util::concurrent::IID_IBlockingQueue;
using como::util::concurrent::IID_ITimeUnit;

static AutoPtr<IBlockingQueue> NewArrayQueue(
    /* [in] */ Integer capacity,
    /* [in] */ Boolean fair = false)
{
    AutoPtr<IBlockingQueue> queue;
    CArrayBlockingQueue::New(capacity, fair,
            IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<IBlockingQueue> NewLinkedQueue(
    /* [in] */ Integer capacity = IInteger::MAX_VALUE)
{
    AutoPtr<IBlockingQueue> queue;
    if (IInteger::MAX_VALUE == capacity) {
        CLinkedBlockingQueue::New(
                IID_IBlockingQueue, (IInterface**)&queue);
    }
    else {
        CLinkedBlockingQueue::New(capacity,
                IID_IBlockingQueue, (IInterface**)&queue);
    }
    return queue;
}

static AutoPtr<ITimeUnit> NewMilliseconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&unit);
    return unit;
}

/**
 * A thing to put in a queue: an Integer in a wrapper class, so that what
 * comes out can be asked what it is.
 */
static AutoPtr<IInterface> NewIntegerObject(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> obj;
    CInteger::New(value, IID_IInteger, (IInterface**)&obj);
    return obj;
}

static Integer ValueOf(
    /* [in] */ IInterface* obj)
{
    Integer value = -1;
    if (nullptr != obj) {
        IInteger::Probe(obj)->GetValue(value);
    }
    return value;
}

//-------------------------------------------------------------------------

/**
 * What is asked of one the moment it is made, and what is refused at its
 * making: room that is not positive is a queue nothing could ever go into.
 */
TEST(BlockingQueueTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IBlockingQueue> queue = NewArrayQueue(3);
    ASSERT_NE(nullptr, queue.Get());

    Integer size = -1;
    Integer room = -1;
    Boolean empty = false;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, queue->RemainingCapacity(room));
    EXPECT_EQ(3, room);
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(head));
    EXPECT_TRUE(nullptr == head.Get());
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Peek(head));
    EXPECT_TRUE(nullptr == head.Get());

    // A linked one that was told nothing holds as much as an Integer can
    // count.
    AutoPtr<IBlockingQueue> linked = NewLinkedQueue();
    ASSERT_NE(nullptr, linked.Get());
    EXPECT_EQ(NOERROR, linked->RemainingCapacity(room));
    EXPECT_EQ(IInteger::MAX_VALUE, room);

    // Room for none is refused by both.
    AutoPtr<IBlockingQueue> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CArrayBlockingQueue::New(0, IID_IBlockingQueue, (IInterface**)&none));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CLinkedBlockingQueue::New(-1, IID_IBlockingQueue, (IInterface**)&none));
}

/**
 * What goes in comes out, in the order it went in.
 */
TEST(BlockingQueueTest, WhatGoesInComesOutInThatOrder)
{
    AutoPtr<IBlockingQueue> queue = NewArrayQueue(4);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);

    for (Integer i = 0; i < 4; i++) {
        Boolean changed = false;
        EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(i), &changed));
        EXPECT_TRUE(changed);
    }

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, asQueue->Peek(head));
    EXPECT_EQ(0, ValueOf(head)) << "peek looks at the head without taking it";

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(4, size);

    for (Integer i = 0; i < 4; i++) {
        head = nullptr;
        EXPECT_EQ(NOERROR, asQueue->Poll(head));
        EXPECT_EQ(i, ValueOf(head));
    }

    head = nullptr;
    EXPECT_EQ(NOERROR, asQueue->Poll(head));
    EXPECT_TRUE(nullptr == head.Get()) << "nothing left to take";
}

/**
 * A queue that is full takes no more without waiting, and says so: Offer
 * answers false where Add is refused, which is what java does (Add is the
 * one that raises IllegalStateException).
 */
TEST(BlockingQueueTest, AQueueThatIsFullTakesNoMoreWithoutWaiting)
{
    AutoPtr<IBlockingQueue> queue = NewArrayQueue(2);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(0), &changed));
    EXPECT_TRUE(changed);
    changed = false;
    EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(1), &changed));
    EXPECT_TRUE(changed);

    Integer room = -1;
    EXPECT_EQ(NOERROR, queue->RemainingCapacity(room));
    EXPECT_EQ(0, room);

    changed = true;
    EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(2), &changed));
    EXPECT_FALSE(changed);

    // Making it take one in against its will is refused.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
            ICollection::Probe(queue)->Add(NewIntegerObject(3)));

    // Nothing was put in by what was refused.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(2, size);
}

/**
 * Putting in waits for there to be room, and taking out waits for there to
 * be something: the two things that make a queue one that waits.
 */
TEST(BlockingQueueTest, PuttingInWaitsForRoomAndTakingOutWaitsForSomething)
{
    AutoPtr<IBlockingQueue> queue = NewArrayQueue(1);
    ASSERT_NE(nullptr, queue.Get());

    static IBlockingQueue* sQueue;
    static AutoPtr<IInterface> sTaken;
    static Long sWaited;
    sQueue = queue;
    sTaken = nullptr;
    sWaited = -1;

    // Puts three in where there is room for one, so that two of them wait.
    class Putter
        : public Thread
    {
    public:
        ECode Run() override
        {
            for (Integer i = 0; i < 3; i++) {
                ECode ec = sQueue->Put(NewIntegerObject(i));
                if (FAILED(ec)) {
                    return ec;
                }
            }
            return NOERROR;
        }
    };

    AutoPtr<Putter> putter = new Putter();
    putter->Constructor();
    ASSERT_EQ(NOERROR, putter->Start());

    // What it is waiting for: this thread takes them out, one at a time.
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    for (Integer i = 0; i < 3; i++) {
        AutoPtr<IInterface> head;
        std::chrono::steady_clock::time_point before =
                std::chrono::steady_clock::now();
        while (nullptr == head &&
                std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - before).count() < 10000) {
            EXPECT_EQ(NOERROR, asQueue->Poll(head));
            if (nullptr == head) {
                Thread::Sleep(5, 0);
            }
        }
        ASSERT_NE(nullptr, head.Get());
        EXPECT_EQ(i, ValueOf(head)) << "the order they went in";
    }

    ASSERT_EQ(NOERROR, putter->Join(10000));

    // Now the other way round: taking out waits for something to be put in.
    class Taker
        : public Thread
    {
    public:
        ECode Run() override
        {
            std::chrono::steady_clock::time_point before =
                    std::chrono::steady_clock::now();
            ECode ec = sQueue->Take(sTaken);
            sWaited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - before).count();
            return ec;
        }
    };

    AutoPtr<Taker> taker = new Taker();
    taker->Constructor();
    ASSERT_EQ(NOERROR, taker->Start());

    Thread::Sleep(200, 0);
    EXPECT_EQ(NOERROR, queue->Put(NewIntegerObject(99)));
    ASSERT_EQ(NOERROR, taker->Join(10000));

    EXPECT_EQ(99, ValueOf(sTaken));
    EXPECT_GE(sWaited, 150) << "waited for the 200 ms";
    EXPECT_LT(sWaited, 5000);
}

/**
 * Asking for no longer than a stretch of time: what runs out is answered as
 * not having happened, and a time that is not positive is asked once, there
 * and then, which is what java does.
 */
TEST(BlockingQueueTest, AskingForNoLongerThanAStretchOfTime)
{
    AutoPtr<IBlockingQueue> queue = NewArrayQueue(1);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    ASSERT_NE(nullptr, millis.Get());

    // Filled up, so that putting in has to wait.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(NewIntegerObject(0), &changed));
    EXPECT_TRUE(changed);

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    changed = true;
    EXPECT_EQ(NOERROR, queue->Offer(NewIntegerObject(1), 300, millis, &changed));
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_FALSE(changed) << "there was no room";
    EXPECT_GE(waited, 250) << "it waited for the whole 300 ms";
    EXPECT_LT(waited, 3000);

    // A time that is not positive is no error and no wait.
    changed = true;
    EXPECT_EQ(NOERROR, queue->Offer(NewIntegerObject(2), -1, millis, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            queue->Offer(NewIntegerObject(2), 1, nullptr, &changed));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            queue->Offer(nullptr, 1, millis, &changed));

    // The same for taking out of a queue that is empty.
    AutoPtr<IBlockingQueue> empty = NewLinkedQueue();
    ASSERT_NE(nullptr, empty.Get());
    AutoPtr<IInterface> head;
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, empty->Poll(300, millis, head));
    waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_TRUE(nullptr == head.Get());
    EXPECT_GE(waited, 250);
    EXPECT_LT(waited, 3000);

    head = nullptr;
    EXPECT_EQ(NOERROR, empty->Poll(-1, millis, head));
    EXPECT_TRUE(nullptr == head.Get());
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            empty->Poll(1, nullptr, head));
}

/**
 * Nothing is refused by every call that takes an element, the way java
 * refuses it: none of these queues holds nothing as one.
 */
TEST(BlockingQueueTest, NothingIsRefusedByEveryCallThatTakesAnElement)
{
    AutoPtr<IBlockingQueue> queue = NewArrayQueue(2);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<ITimeUnit> millis = NewMilliseconds();

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, queue->Put(nullptr));

    Boolean changed = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            IQueue::Probe(queue)->Offer(nullptr, &changed));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            queue->Offer(nullptr, 1, millis, &changed));
}

/**
 * Draining takes out what is there and puts it in the collection, all of it
 * or no more than it was asked for, and nothing is waited for.
 */
TEST(BlockingQueueTest, DrainingTakesWhatIsThereAndNoMore)
{
    AutoPtr<IBlockingQueue> queue = NewArrayQueue(4);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);

    for (Integer i = 0; i < 4; i++) {
        Boolean changed = false;
        EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(i), &changed));
    }

    AutoPtr<IList> into;
    CArrayList::New(IID_IList, (IInterface**)&into);
    ASSERT_NE(nullptr, into.Get());

    Integer number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(into), &number));
    EXPECT_EQ(4, number);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, ICollection::Probe(into)->GetSize(size));
    EXPECT_EQ(4, size);

    // In the order they would have come out.
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> at;
        EXPECT_EQ(NOERROR, into->Get(i, at));
        EXPECT_EQ(i, ValueOf(at));
    }

    // No more than it was asked for.
    for (Integer i = 0; i < 4; i++) {
        Boolean changed = false;
        EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(i), &changed));
    }
    AutoPtr<IList> into2;
    CArrayList::New(IID_IList, (IInterface**)&into2);
    number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(into2), 2, &number));
    EXPECT_EQ(2, number);
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(2, size);

    // Draining into itself is refused, and so is nothing to drain into.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, queue->DrainTo(ICollection::Probe(queue)));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, queue->DrainTo(nullptr));
}

/**
 * Walking over a queue answers what was in it when the walk was asked for:
 * what goes in or comes out afterwards is none of its business, which is what
 * java calls a weakly consistent iterator.
 */
TEST(BlockingQueueTest, WalkingOverItAnswersWhatWasInItWhenItWasAskedFor)
{
    AutoPtr<IBlockingQueue> queue = NewLinkedQueue();
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);

    for (Integer i = 0; i < 3; i++) {
        Boolean changed = false;
        EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(i), &changed));
    }

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue)->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    // What went in after the walk was asked for is not in the walk.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(99), &changed));

    for (Integer i = 0; i < 3; i++) {
        Boolean hasNext = false;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
        EXPECT_TRUE(hasNext);
        AutoPtr<IInterface> next;
        EXPECT_EQ(NOERROR, it->Next(next));
        EXPECT_EQ(i, ValueOf(next));
    }

    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_FALSE(hasNext);

    AutoPtr<IInterface> next;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(next));

    // What the walk handed out last may be taken out by way of the walk, and it
    // is taken out of the queue itself: that is what java.util.concurrent
    // answers when a walk over one of its queues is asked to remove. This used
    // to be answered with E_UNSUPPORTED_OPERATION_EXCEPTION, which is not what
    // java answers.
    EXPECT_EQ(NOERROR, it->Remove());
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(3, size) << "the 2 the walk handed out last is no longer in it";
}

/**
 * An element that is in there can be taken out of the middle, and one that
 * is not in there cannot: what java.util.concurrent's queues do when asked
 * to remove(Object) and what they answer.
 */
TEST(BlockingQueueTest, AnElementThatIsInThereCanBeTakenOutOfTheMiddle)
{
    AutoPtr<IBlockingQueue> queue = NewArrayQueue(4);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);

    AutoPtr<IInterface> one = NewIntegerObject(1);
    for (Integer i = 0; i < 3; i++) {
        Boolean changed = false;
        EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(i), &changed));
    }

    Boolean result = false;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Contains(one, result));
    EXPECT_TRUE(result);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Remove(one, &changed));
    EXPECT_TRUE(changed);

    result = true;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Contains(one, result));
    EXPECT_FALSE(result);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(2, size);

    // One that is not in there.
    changed = true;
    EXPECT_EQ(NOERROR,
            ICollection::Probe(queue)->Remove(NewIntegerObject(77), &changed));
    EXPECT_FALSE(changed);
}

/**
 * Many threads putting in and taking out at once: everything that goes in
 * comes out exactly once, and nothing is lost or made up. Four putters of
 * fifty each and four takers, over a queue that holds ten.
 */
TEST(BlockingQueueTest, EverythingThatGoesInComesOutExactlyOnce)
{
    const Integer PUTTERS = 4;
    const Integer TAKERS = 4;
    const Integer EACH = 50;
    const Integer ROOM = 10;

    static IBlockingQueue* sQueue;
    static std::atomic<Integer> sSumIn;
    static std::atomic<Integer> sSumOut;
    static std::atomic<Integer> sCountOut;
    sSumIn = 0;
    sSumOut = 0;
    sCountOut = 0;

    AutoPtr<IBlockingQueue> queue = NewArrayQueue(ROOM);
    ASSERT_NE(nullptr, queue.Get());
    sQueue = queue;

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
                Integer value = mWhich * EACH + i;
                ECode ec = sQueue->Put(NewIntegerObject(value));
                if (FAILED(ec)) {
                    return ec;
                }
                sSumIn += value;
            }
            return NOERROR;
        }

    private:
        Integer mWhich;
    };

    class Taker
        : public Thread
    {
    public:
        ECode Run() override
        {
            Integer taken = 0;
            while (taken < EACH) {
                AutoPtr<IInterface> head;
                ECode ec = sQueue->Take(head);
                if (FAILED(ec)) {
                    return ec;
                }
                sSumOut += ValueOf(head);
                sCountOut++;
                taken++;
            }
            return NOERROR;
        }
    };

    AutoPtr<Putter> putters[PUTTERS];
    AutoPtr<Taker> takers[TAKERS];
    for (Integer i = 0; i < PUTTERS; i++) {
        putters[i] = new Putter(i);
        putters[i]->Constructor();
        ASSERT_EQ(NOERROR, putters[i]->Start());
    }
    for (Integer i = 0; i < TAKERS; i++) {
        takers[i] = new Taker();
        takers[i]->Constructor();
        ASSERT_EQ(NOERROR, takers[i]->Start());
    }

    for (Integer i = 0; i < PUTTERS; i++) {
        ASSERT_EQ(NOERROR, putters[i]->Join(30000));
    }
    for (Integer i = 0; i < TAKERS; i++) {
        ASSERT_EQ(NOERROR, takers[i]->Join(30000));
    }

    Integer total = PUTTERS * EACH;
    EXPECT_EQ(total, sCountOut.load());
    EXPECT_EQ(total * (total - 1) / 2, sSumOut.load())
            << "every number from 0 to " << total - 1 << " once";
    EXPECT_EQ(sSumIn.load(), sSumOut.load());

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * A linked one and an array one answer the same things: what differs is only
 * how much they hold when they are told nothing, and that only the array one
 * can be made fair.
 */
TEST(BlockingQueueTest, BothKindsAnswerTheSameThings)
{
    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    AutoPtr<IBlockingQueue> kinds[2];
    kinds[0] = NewArrayQueue(2);
    kinds[1] = NewLinkedQueue(2);
    AutoPtr<IBlockingQueue> fair;
    CArrayBlockingQueue::New(2, true, IID_IBlockingQueue, (IInterface**)&fair);
    ASSERT_NE(nullptr, fair.Get());

    for (Integer k = 0; k < 2; k++) {
        AutoPtr<IQueue> asQueue = IQueue::Probe(kinds[k]);
        Boolean changed = false;
        EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(k), &changed));
        EXPECT_TRUE(changed);

        AutoPtr<IInterface> head;
        EXPECT_EQ(NOERROR, asQueue->Poll(head));
        EXPECT_EQ(k, ValueOf(head));

        Integer room = -1;
        EXPECT_EQ(NOERROR, kinds[k]->RemainingCapacity(room));
        EXPECT_EQ(2, room);
    }

    // A fair one is asked the same way and answers the same things.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, IQueue::Probe(fair)->Offer(NewIntegerObject(7), &changed));
    EXPECT_TRUE(changed);
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IQueue::Probe(fair)->Poll(head));
    EXPECT_EQ(7, ValueOf(head));
}

/**
 * Putting in without waiting is refused only when there is no room: eight
 * threads putting in at once all get in, because a queue that has room for
 * them is not a queue that is full.
 *
 * It was asked once, there and then, by taking the lock with try_lock - so
 * whoever found another thread holding it was answered "no" although there
 * was room to spare.
 */
class Putter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < 200; i++) {
            Boolean changed = false;
            ECode ec = IQueue::Probe(sQueue)->Offer(
                    NewIntegerObject(i), &changed);
            if (NOERROR != ec) {
                sRefused++;
            }
            else if (!changed) {
                sRefused++;
            }
        }
        return NOERROR;
    }

    static IBlockingQueue* sQueue;
    static std::atomic<Integer> sRefused;
};

IBlockingQueue* Putter::sQueue = nullptr;
std::atomic<Integer> Putter::sRefused(0);

COMO_INTERFACE_IMPL_1(Putter, Thread, IThread);

TEST(BlockingQueueTest, PuttingInWithoutWaitingIsRefusedOnlyWhenThereIsNoRoom)
{
    AutoPtr<IBlockingQueue> queue = NewLinkedQueue(1600);
    ASSERT_NE(nullptr, queue.Get());

    Putter::sQueue = queue;
    Putter::sRefused = 0;

    AutoPtr<Putter> putters[8];
    for (Integer i = 0; i < 8; i++) {
        putters[i] = new Putter();
        putters[i]->Constructor();
        putters[i]->Start();
    }
    for (Integer i = 0; i < 8; i++) {
        putters[i]->Join(10000);
    }

    EXPECT_EQ(0, Putter::sRefused.load());

    Integer size = 0;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(1600, size);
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
        said += String::Format("%d", ValueOf(one));
    }
    out += (0 == said.GetLength() ? String("~,") : said + String(","));
}


//--------------------------------------------------------------------------
// What java.util.concurrent.LinkedBlockingQueue answers to one thread that
// asks everything there is to ask, and the same questions asked of this queue.
//
//   n     make one with room for as much as there is (unbounded)
//   n:K   make one with room for K
//
// What is asked of it is the same either way; how much room is left is the one
// thing that comes out differently, and it is asked of both.
//
//   a:V Add(V)      an  Add(nothing)     o:V Offer(V)   on  Offer(nothing)
//   pu:V Put(V)     ot:V:N Offer(V, N ms)
//   p   Poll()      pp  Peek()      e  Element()     rm  Remove()
//   pt:N Poll(N ms) tf  Take()
//   c:V Contains(V)     cn Contains(nothing)
//   ro:V Remove(V)      ron Remove(nothing)
//   ca:V,V ContainsAll(those)   ra:V,V RemoveAll(those)   rt:V,V RetainAll(those)
//   cl Clear()     sz GetSize()    ie IsEmpty()    rc RemainingCapacity()
//   it  walk over it    ir  take out by way of the walk without walking first
//   irx walk one step, then take that one out by way of the walk
//   ta  pour it into an array
//   dt  DrainTo(that)   dt:N DrainTo(that, at most N)
//   dtn DrainTo(null)   dts DrainTo(itself)
//   ac:V,V AddAll(those)   acn AddAll(null)   acs AddAll(itself)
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

/** What came out: ~ when there was none. */
static void AppendWhatCameOut(
    /* [in] */ String& out,
    /* [in] */ IInterface* thing)
{
    out += (nullptr == thing ? String("~,")
            : String::Format("%d", ValueOf(thing)) + String(","));
}

/** What is handed over: an Integer holding the number of the step. */
static AutoPtr<IInterface> ThingIn(
    /* [in] */ const String& step)
{
    Integer colon = step.IndexOf(":");
    Integer second = step.IndexOf(":", colon + 1);
    String text = (second < 0) ? step.Substring(colon + 1, step.GetLength())
                               : step.Substring(colon + 1, second);
    Integer value = 0;
    for (Integer i = 0; i < text.GetLength(); i++) {
        value = value * 10 + (text.GetChar(i) - '0');
    }
    return NewIntegerObject(value);
}

/** The number of a step that carries one number: N, or -N. */
static Integer NumberIn(
    /* [in] */ const String& step,
    /* [in] */ Integer from)
{
    Integer value = 0;
    Boolean minus = step.Substring(from, step.GetLength()).StartsWith("-");
    for (Integer i = from; i < step.GetLength(); i++) {
        Char c = step.GetChar(i);
        if (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
        }
    }
    return minus ? -value : value;
}

/** A collection holding the numbers of a step, written after the tag: V,V,... */
static AutoPtr<IList> NewListHolding(
    /* [in] */ const String& tail)
{
    AutoPtr<IList> list;
    CArrayList::New(IID_IList, (IInterface**)&list);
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
            Integer value = 0;
            for (Integer i = 0; i < text.GetLength(); i++) {
                value = value * 10 + (text.GetChar(i) - '0');
            }
            list->Add(NewIntegerObject(value), nullptr);
        }
        from = comma + 1;
    }
    return list;
}

/** Asks the queue everything the row asks, and answers the way java did. */
static String AskOfAQueueOfThisKind(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IBlockingQueue> queue;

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

        if (step.Equals("n") || step.StartsWith("n:")) {
            queue = nullptr;
            if (step.Equals("n")) {
                AppendNothing(out, CLinkedBlockingQueue::New(IID_IBlockingQueue,
                        (IInterface**)&queue));
            }
            else {
                AppendNothing(out, CLinkedBlockingQueue::New(
                        NumberIn(step, 2), IID_IBlockingQueue,
                        (IInterface**)&queue));
            }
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

        // Handing over
        else if (step.StartsWith("a:") || step.Equals("an")) {
            Boolean changed = false;
            ECode ec = asQueue->Add(step.Equals("an") ? nullptr : ThingIn(step),
                    &changed);
            AppendWhatWasAsked(out, ec, changed);
        }
        else if (step.StartsWith("o:") || step.Equals("on")) {
            Boolean changed = false;
            ECode ec = asQueue->Offer(step.Equals("on") ? nullptr
                    : ThingIn(step), &changed);
            AppendWhatWasAsked(out, ec, changed);
        }
        else if (step.StartsWith("pu:")) {
            AppendNothing(out, queue->Put(ThingIn(step)));
        }
        else if (step.StartsWith("ot:")) {
            Integer ms = NumberIn(step, step.LastIndexOf(":") + 1);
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
            AutoPtr<IInterface> head;
            ECode ec = queue->Poll(NumberIn(step, 3), NewMilliseconds(), head);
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
                && !step.StartsWith("dts") && !step.StartsWith("dtx")) {
            AutoPtr<IList> sink;
            CArrayList::New(IID_IList, (IInterface**)&sink);
            Integer drained = -1;
            ECode ec;
            if (step.GetLength() > 3) {
                ec = queue->DrainTo(ICollection::Probe(sink.Get()),
                        NumberIn(step, 3), &drained);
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
            AppendNothing(out, queue->DrainTo(nullptr, &drained));
        }
        else if (step.Equals("dts")) {
            Integer drained = -1;
            AppendNothing(out, queue->DrainTo(asColl.Get(), &drained));
        }

        // The walk over it
        else if (step.Equals("it")) {
            AutoPtr<IIterator> walk;
            ECode ec = asColl->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            AppendTheWholeWalk(out, walk);
        }
        else if (step.Equals("ir")) {
            // Taking out by way of the walk, without having walked: there is
            // nothing it could mean, and java says so in its own words.
            AutoPtr<IIterator> walk;
            ECode ec = asColl->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            AppendNothing(out, walk->Remove());
        }
        else if (step.Equals("irx")) {
            // Walked one step, then taken that one out by way of the walk:
            // what java answers is the thing that was walked to, and the queue
            // is one shorter for it.
            AutoPtr<IIterator> walk;
            ECode ec = asColl->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            AutoPtr<IInterface> got;
            ec = walk->Next(got);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            ec = walk->Remove();
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            AppendWhatCameOut(out, got);
        }
        else if (step.Equals("ta")) {
            como::Array<IInterface*>* held = nullptr;
            ECode ec = asColl->ToArray(&held);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            como::Array<IInterface*> all;
            if (nullptr != held) {
                all = *held;
                delete held;
            }
            if (all.IsEmpty()) {
                out += String("~,");
                continue;
            }
            String said;
            for (Integer i = 0; i < all.GetLength(); i++) {
                if (said.GetLength() > 0) {
                    said += String(" ");
                }
                said += nullptr == all[i] ? String("~")
                        : String::Format("%d", ValueOf(all[i]));
            }
            out += said + String(",");
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfAQueueOfThisKind
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfAQueueOfThisKind JAVA_ANSWERED_OF_A_QUEUE_OF_THIS_KIND[] = {
    { "n;sz;ie;rc;pp;e;p;rm;it;ta", "-,0,true,2147483647,~,!NoSuchElementException,~,!NoSuchElementException,~,~," },
    { "n:2;sz;ie;rc;pp;it;ta", "-,0,true,2,~,~,~," },
    { "n;a:1;rc;sz", "-,true,2147483646,1," },
    { "n;a:1;a:2;rc;sz", "-,true,true,2147483645,2," },
    { "n:2;a:1;rc;sz", "-,true,1,1," },
    { "n:2;a:1;a:2;rc;sz", "-,true,true,0,2," },
    { "n:4;a:1;a:2;p;rc;sz;it", "-,true,true,1,3,1,2," },
    { "n:0;sz", "!IllegalArgumentException,!NullPointerException," },
    { "n:-1;sz", "!IllegalArgumentException,!NullPointerException," },
    { "n:1;sz;rc", "-,0,1," },
    { "n:2;a:1;a:2;a:3;sz;it;rc", "-,true,true,!IllegalStateException,2,1 2,0," },
    { "n:2;a:1;a:2;o:3;sz;it;rc", "-,true,true,false,2,1 2,0," },
    { "n:2;a:1;a:2;ot:3:50;sz;rc", "-,true,true,false,2,0," },
    { "n:2;a:1;a:2;ot:3:0;sz", "-,true,true,false,2," },
    { "n:2;a:1;a:2;ot:3:-5;sz", "-,true,true,false,2," },
    { "n:2;ac:1,2,3;sz;it", "-,!IllegalStateException,2,1 2," },
    { "n:2;ac:1,2;sz;it", "-,true,2,1 2," },
    { "n;an;sz", "-,!NullPointerException,0," },
    { "n;on;sz", "-,!NullPointerException,0," },
    { "n;ac:;sz", "-,false,0," },
    { "n;acn;sz", "-,!NullPointerException,0," },
    { "n;acs;sz", "-,!IllegalArgumentException,0," },
    { "n;ac:1,2;sz;it;rc", "-,true,2,1 2,2147483645," },
    { "n;pt:50;sz", "-,~,0," },
    { "n;pt:0;sz", "-,~,0," },
    { "n;pt:-5;sz", "-,~,0," },
    { "n;pp;rm;sz", "-,~,!NoSuchElementException,0," },
    { "n;e;sz", "-,!NoSuchElementException,0," },
    { "n;a:1;a:2;p;p;sz;rc;it", "-,true,true,1,2,0,2147483647,~," },
    { "n:2;a:1;a:2;p;a:3;sz;it", "-,true,true,1,true,2,2 3," },
    { "n;a:1;a:2;a:3;p;sz;it;ta", "-,true,true,true,1,2,2 3,2 3," },
    { "n;cn;ron;sz", "-,false,false,0," },
    { "n;a:1;c:1;ro:1;sz;it", "-,true,true,true,0,~," },
    { "n;ca:;sz", "-,true,0," },
    { "n;ca:1;sz", "-,false,0," },
    { "n;ra:;sz", "-,false,0," },
    { "n;ra:1;sz", "-,false,0," },
    { "n;rt:;sz", "-,false,0," },
    { "n;rt:1;sz", "-,false,0," },
    { "n;a:1;a:2;ra:1;sz;it", "-,true,true,true,1,2," },
    { "n;a:1;a:2;rt:1;sz;it", "-,true,true,true,1,1," },
    { "n;a:1;a:2;cl;sz;ie;rc", "-,true,true,-,0,true,2147483647," },
    { "n;a:1;a:2;ir;sz;it;rc", "-,true,true,!IllegalStateException,2,1 2,2147483645," },
    { "n;a:1;a:2;ir;ir;sz;it", "-,true,true,!IllegalStateException,!IllegalStateException,2,1 2," },
    { "n;a:1;ir;ir;sz;it", "-,true,!IllegalStateException,!IllegalStateException,1,1," },
    { "n;ir;sz", "-,!IllegalStateException,0," },
    { "n;a:1;a:1;a:2;ir;sz;it", "-,true,true,true,!IllegalStateException,3,1 1 2," },
    { "n:2;a:1;a:2;ir;rc;sz", "-,true,true,!IllegalStateException,0,2," },
    { "n;a:1;a:2;irx;sz;it;rc", "-,true,true,1,1,2,2147483646," },
    { "n;a:1;a:2;irx;irx;sz;it", "-,true,true,1,2,0,~," },
    { "n;a:1;a:2;irx;irx;irx;sz;it", "-,true,true,1,2,!NoSuchElementException,0,~," },
    { "n:2;a:1;a:2;irx;rc;sz;it", "-,true,true,1,1,1,2," },
    { "n;a:1;a:2;a:3;irx;irx;sz;ta", "-,true,true,true,1,2,1,3," },
    { "n:2;a:1;a:2;irx;a:3;sz;it", "-,true,true,1,true,2,2 3," },
    { "n;irx;sz", "-,!NoSuchElementException,0," },
    { "n;dt;sz;rc", "-,0,0,2147483647," },
    { "n;a:1;a:2;dt;sz;rc;it", "-,true,true,2,0,2147483647,~," },
    { "n;a:1;a:2;dt:1;sz;it", "-,true,true,1,1,2," },
    { "n;a:1;a:2;dt:0;sz;it", "-,true,true,0,2,1 2," },
    { "n;a:1;a:2;dt:-1;sz;it", "-,true,true,0,2,1 2," },
    { "n;dtn;sz", "-,!NullPointerException,0," },
    { "n;dts;sz", "-,!IllegalArgumentException,0," },
    { "n;pu:1;pu:2;sz;it;rc", "-,-,-,2,1 2,2147483645," },
    { "n;ot:1:50;sz;rc", "-,true,1,2147483646," },
    { "n:2147483647;sz;rc;a:1;rc", "-,0,2147483647,true,2147483646," },
    { "n:1;a:1;o:2;sz;rc", "-,true,false,1,0," },
    { "n:1;a:1;rc;sz;ie", "-,true,0,1,false," },
    { "n:2;a:1;a:2;rm;sz;rc", "-,true,true,1,1,1," },
    { "n:2;a:1;a:2;e;sz", "-,true,true,1,2," },
    { "n:2;a:1;a:2;p;p;sz;rc;ie", "-,true,true,1,2,0,2,true," },
    { "n;a:1;a:2;tf;sz;it;rc", "-,true,true,1,1,2,2147483646," },
    { "n:2;a:1;tf;sz;ie;rc", "-,true,1,0,true,2," },
    { "n;i;tf;sz;ie", "-,-,!InterruptedException,0,true," },
    { "n;i;pt:50;sz", "-,-,!InterruptedException,0," },
    { "n:2;a:1;a:2;i;pu:3;sz", "-,true,true,-,!InterruptedException,2," },
    { "n;i;ot:1:50;sz", "-,-,!InterruptedException,0," },
    { "n;i;p;sz", "-,-,~,0," },
    { "n;i;o:1;sz", "-,-,true,1," },
    { "n;i;a:1;sz", "-,-,true,1," },
    { "n;i;sz;ie;rc", "-,-,0,true,2147483647," },
    { "n:1;a:1;i;pu:2;sz", "-,true,-,!InterruptedException,1," },
    { "n:1;a:1;i;ot:2:50;sz", "-,true,-,!InterruptedException,1," },
    { "n:2;a:1;a:2;i;tf;sz", "-,true,true,-,!InterruptedException,2," },
};

/**
 * Every row of the table above, asked of this queue in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.LinkedBlockingQueue itself, so a row that
 * disagrees is a place where this queue and that one part company.
 */
TEST(BlockingQueueTest, WhatJavaAnswersAboutALinkedOne)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_QUEUE_OF_THIS_KIND) /
            sizeof(JAVA_ANSWERED_OF_A_QUEUE_OF_THIS_KIND[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfAQueueOfThisKind(
                JAVA_ANSWERED_OF_A_QUEUE_OF_THIS_KIND[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_QUEUE_OF_THIS_KIND[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_QUEUE_OF_THIS_KIND[i].steps
                << " got: " << got.string()
                << " wanted: "
                << JAVA_ANSWERED_OF_A_QUEUE_OF_THIS_KIND[i].answers;
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
