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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
