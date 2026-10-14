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
 * What is asked of a queue that keeps what it holds in order:
 * CPriorityBlockingQueue, the counterpart of
 * java.util.concurrent.PriorityBlockingQueue.
 *
 * What comes out of it is the least of what is in it, by the order the things
 * themselves say - IComparable::CompareTo, which is what java calls their
 * natural order. It holds as much as it is given, so putting in never waits and
 * only taking out does.
 *
 * What java says about the numbers was read off a JDK on this machine first,
 * as it was for the rest of this package.
 */
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IList.h"
#include "como.util.IIterator.h"
#include "como.util.IQueue.h"
#include "como.util.concurrent.CPriorityBlockingQueue.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
#include <chrono>
#include <vector>

using namespace como;
using como::E_UNSUPPORTED_OPERATION_EXCEPTION;
using como::core::CInteger;
using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::Thread;
using como::util::CArrayList;
using como::util::concurrent::CPriorityBlockingQueue;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::IBlockingQueue;
using como::util::concurrent::IID_IBlockingQueue;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::ICollection;
using como::util::IID_IList;
using como::util::IIterator;
using como::util::IList;
using como::util::IQueue;

static AutoPtr<IBlockingQueue> NewQueue()
{
    AutoPtr<IBlockingQueue> queue;
    CPriorityBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<ITimeUnit> Millis()
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis);
    return millis;
}

/** A thing to hold in a queue: an Integer in a wrapper class. */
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

/** How long it has been since began, in milliseconds. */
static Long MillisSince(
    /* [in] */ std::chrono::steady_clock::time_point began)
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
}

/** A thing that cannot say where it comes in any order. */
static AutoPtr<IInterface> NewThingWithNoOrder()
{
    AutoPtr<IInterface> obj;
    CArrayList::New(IID_IList, (IInterface**)&obj);
    return obj;
}

//-------------------------------------------------------------------------

/**
 * What is asked of one the moment it is made: it is empty, and there is as much
 * room in it as an Integer can count, which is what java answers for one that
 * is unbounded.
 */
TEST(PriorityBlockingQueueTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    Integer size = -1;
    Boolean empty = false;
    Integer room = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(NOERROR, queue->RemainingCapacity(room));
    EXPECT_EQ(IInteger::MAX_VALUE, room);

    AutoPtr<IInterface> head = NewIntegerObject(1);
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Peek(head));
    EXPECT_TRUE(nullptr == head.Get());
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(head));
    EXPECT_TRUE(nullptr == head.Get());

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetIterator(it));
    ASSERT_TRUE(nullptr != it.Get());
    Boolean more = true;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(head));
    // Nothing has been handed over to take out of it yet, which is what java
    // answers with IllegalStateException.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    AutoPtr<IList> into;
    CArrayList::New(IID_IList, (IInterface**)&into);
    ASSERT_TRUE(nullptr != into.Get());
    Integer number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(into), &number));
    EXPECT_EQ(0, number);
}

/**
 * What comes out of it is the least of what is in it, and it goes on coming out
 * least first: that is the whole of what a priority queue is.
 */
TEST(PriorityBlockingQueueTest, WhatComesOutIsTheLeastOfWhatIsInIt)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    const Integer PUT[] = { 5, 1, 3, 2, 4 };
    for (Integer i = 0; i < 5; i++) {
        Boolean changed = false;
        EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(
                NewIntegerObject(PUT[i]), &changed));
        EXPECT_TRUE(changed);
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(5, size);

    // Peek is the least of what is in it, and it leaves what is in it alone.
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Peek(head));
    EXPECT_EQ(1, ValueOf(head));
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Peek(head));
    EXPECT_EQ(1, ValueOf(head));

    const Integer OUT[] = { 1, 2, 3, 4, 5 };
    for (Integer i = 0; i < 5; i++) {
        head = nullptr;
        EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(head));
        EXPECT_EQ(OUT[i], ValueOf(head));
    }

    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);

    // And nothing is there to be taken out any more.
    head = NewIntegerObject(0);
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(head));
    EXPECT_TRUE(nullptr == head.Get());
}

/**
 * Nothing is refused as an element, the way java raises
 * NullPointerException for it.
 */
TEST(PriorityBlockingQueueTest, PuttingInNothingIsRefused)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    Boolean changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            IQueue::Probe(queue)->Offer(nullptr, &changed));
    EXPECT_FALSE(changed);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Put(nullptr));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            queue->Offer(nullptr, 10, Millis(), &changed));
    EXPECT_FALSE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Nothing that cannot say where it comes in the order is let in, the way java
 * raises ClassCastException: it is asked before anything is moved, so what is
 * in it is left as it was.
 */
TEST(PriorityBlockingQueueTest, NothingThatCannotSayWhereItComesIsLetIn)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    // Not even into one that is empty: there would be nothing to ask the order
    // of it against the moment something else goes in.
    Boolean changed = true;
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, IQueue::Probe(queue)->Offer(
            NewThingWithNoOrder(), &changed));
    EXPECT_FALSE(changed);

    // Nor next to things that can say.
    Boolean changedAgain = false;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(
            NewIntegerObject(1), &changedAgain));
    EXPECT_TRUE(changedAgain);
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, IQueue::Probe(queue)->Offer(
            NewThingWithNoOrder(), &changed));
    EXPECT_FALSE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(1, size) << "nothing that was refused went in";

    // And what was let in is still the least of what is in it.
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Peek(head));
    EXPECT_EQ(1, ValueOf(head));
}

/**
 * Taking out waits for something to be there, and putting in never does: it
 * holds as much as it is given.
 */
TEST(PriorityBlockingQueueTest, TakingOutWaitsForSomethingToBeThere)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    class Putter
        : public Thread
    {
    public:
        Putter(
            /* [in] */ IBlockingQueue* queue,
            /* [in] */ Integer value)
            : mQueue(queue)
            , mValue(value)
        {}

        ECode Run() override
        {
            Thread::Sleep(150, 0);
            return mQueue->Put(NewIntegerObject(mValue));
        }

    private:
        IBlockingQueue* mQueue;
        Integer mValue;
    };

    AutoPtr<Putter> putter = new Putter(queue, 7);
    putter->Constructor();
    ASSERT_EQ(NOERROR, putter->Start());

    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Take(head));
    Long waited = MillisSince(began);

    EXPECT_GE(waited, 100) << "it waited for something to be there";
    EXPECT_LT(waited, 10000) << "the putting in did happen";
    EXPECT_EQ(7, ValueOf(head));
    EXPECT_EQ(NOERROR, putter->Join(10000));

    // Putting in never waits, not even for a time that is nothing.
    began = std::chrono::steady_clock::now();
    Boolean changed = false;
    EXPECT_EQ(NOERROR, queue->Offer(NewIntegerObject(8), 0, Millis(),
            &changed));
    EXPECT_TRUE(changed);
    EXPECT_LT(MillisSince(began), 1000) << "there is always room in it";
}

/**
 * A time that runs out is answered with nothing, and a time that is less than
 * nothing is asked once there and then: nothing is handed over either way, and
 * what is answered is not an error.
 */
TEST(PriorityBlockingQueueTest, ATimeThatRunsOutIsAnsweredWithNothing)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    AutoPtr<IInterface> head = NewIntegerObject(0);
    EXPECT_EQ(NOERROR, queue->Poll(120, millis, head));
    Long waited = MillisSince(began);
    EXPECT_TRUE(nullptr == head.Get());
    EXPECT_GE(waited, 100) << "it waited the time it was given";
    EXPECT_LT(waited, 10000) << "and no longer than that";

    began = std::chrono::steady_clock::now();
    head = NewIntegerObject(0);
    EXPECT_EQ(NOERROR, queue->Poll(-1, millis, head));
    EXPECT_TRUE(nullptr == head.Get());
    EXPECT_LT(MillisSince(began), 1000) << "it did not wait at all";

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/** Nothing to count the time in is refused, the way this package refuses it. */
TEST(PriorityBlockingQueueTest, NothingToCountTheTimeInIsRefused)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IInterface> got = NewIntegerObject(0);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Poll(1, nullptr, got));
    EXPECT_TRUE(nullptr == got.Get());

    Boolean changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            queue->Offer(NewIntegerObject(1), 1, nullptr, &changed));
    EXPECT_FALSE(changed);
}

/**
 * An interrupt ends the wait that lets it, the way java answers
 * InterruptedException, whether it came before the wait or while the wait was
 * under way. What is in it is left as it was.
 */
TEST(PriorityBlockingQueueTest, AnInterruptEndsTheWaitThatLetsIt)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    class SelfInterrupter
        : public Thread
    {
    public:
        SelfInterrupter(
            /* [in] */ IBlockingQueue* queue,
            /* [in] */ ITimeUnit* millis,
            /* [out] */ ECode* took,
            /* [out] */ ECode* polled)
            : mQueue(queue)
            , mMillis(millis)
            , mTook(took)
            , mPolled(polled)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> got;
            Interrupt();
            *mTook = mQueue->Take(got);

            Interrupt();
            *mPolled = mQueue->Poll(5000, mMillis, got);
            return NOERROR;
        }

    private:
        IBlockingQueue* mQueue;
        ITimeUnit* mMillis;
        ECode* mTook;
        ECode* mPolled;
    };

    ECode took = NOERROR;
    ECode polled = NOERROR;
    AutoPtr<SelfInterrupter> thread = new SelfInterrupter(queue, Millis(),
            &took, &polled);
    thread->Constructor();
    ASSERT_EQ(NOERROR, thread->Start());
    ASSERT_EQ(NOERROR, thread->Join(10000))
            << "both waits were ended by the interrupt";

    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, took);
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, polled);

    // One that comes while the wait is under way ends it too, and the thread
    // that was waiting is gone from it.
    class Taker
        : public Thread
    {
    public:
        Taker(
            /* [in] */ IBlockingQueue* queue,
            /* [out] */ ECode* answered,
            /* [out] */ Long* waited)
            : mQueue(queue)
            , mAnswered(answered)
            , mWaited(waited)
        {}

        ECode Run() override
        {
            std::chrono::steady_clock::time_point began =
                    std::chrono::steady_clock::now();
            AutoPtr<IInterface> got;
            *mAnswered = mQueue->Take(got);
            *mWaited = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - began).count();
            return NOERROR;
        }

    private:
        IBlockingQueue* mQueue;
        ECode* mAnswered;
        Long* mWaited;
    };

    ECode answered = NOERROR;
    Long waited = -1;
    AutoPtr<Taker> taker = new Taker(queue, &answered, &waited);
    taker->Constructor();
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(250, 0);
    ASSERT_EQ(NOERROR, taker->Interrupt());
    ASSERT_EQ(NOERROR, taker->Join(10000));

    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, answered);
    EXPECT_GE(waited, 200) << "it did wait, and the interrupt ended it";
    EXPECT_LT(waited, 5000) << "it did not sit out the whole of the join";

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Several threads putting in at once lose nothing, and what comes out still
 * comes out least first: the order is kept however many are putting in and
 * taking out at the same time.
 */
TEST(PriorityBlockingQueueTest, SeveralThreadsAtOnceLoseNothingAndKeepTheOrder)
{
    const Integer THREADS = 8;
    const Integer EACH = 200;
    const Integer TOTAL = THREADS * EACH;

    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    class Putter
        : public Thread
    {
    public:
        Putter(
            /* [in] */ IBlockingQueue* queue,
            /* [in] */ Integer first,
            /* [in] */ Integer howMany)
            : mQueue(queue)
            , mFirst(first)
            , mHowMany(howMany)
        {}

        ECode Run() override
        {
            // Put in going down, so that a queue that kept the order things
            // went in would be caught out.
            for (Integer i = 0; i < mHowMany; i++) {
                ECode ec = mQueue->Put(NewIntegerObject(mFirst + mHowMany - i));
                if (NOERROR != ec) {
                    return ec;
                }
            }
            return NOERROR;
        }

    private:
        IBlockingQueue* mQueue;
        Integer mFirst;
        Integer mHowMany;
    };

    std::vector<AutoPtr<Thread>> putters;
    for (Integer t = 0; t < THREADS; t++) {
        AutoPtr<Putter> putter = new Putter(queue, t * EACH, EACH);
        putter->Constructor();
        putters.push_back((Thread*)putter.Get());
        ASSERT_EQ(NOERROR, putter->Start());
    }
    for (AutoPtr<Thread>& one : putters) {
        ASSERT_EQ(NOERROR, one->Join(60000));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    ASSERT_EQ(TOTAL, size);

    Integer before = -1;
    for (Integer i = 0; i < TOTAL; i++) {
        AutoPtr<IInterface> head;
        ASSERT_EQ(NOERROR, queue->Take(head));
        Integer value = ValueOf(head);
        EXPECT_LE(before, value) << "what comes out is never less than what"
                << " came out before it (at " << i << ")";
        before = value;
    }

    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Pouring it into another collection is answered with what was in it, least
 * first, which is the whole of what java promises about draining one of these.
 */
TEST(PriorityBlockingQueueTest, PouringItOutTakesWhatWasInItInOrder)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    const Integer PUT[] = { 9, 4, 7, 1 };
    for (Integer i = 0; i < 4; i++) {
        ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(PUT[i])));
    }

    AutoPtr<IList> into;
    CArrayList::New(IID_IList, (IInterface**)&into);
    ASSERT_TRUE(nullptr != into.Get());

    Integer number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(into), 2, &number));
    EXPECT_EQ(2, number);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(into)->GetSize(size));
    ASSERT_EQ(2, size);
    AutoPtr<IInterface> at;
    EXPECT_EQ(NOERROR, IList::Probe(into)->Get(0, at));
    EXPECT_EQ(1, ValueOf(at));
    EXPECT_EQ(NOERROR, IList::Probe(into)->Get(1, at));
    EXPECT_EQ(4, ValueOf(at));

    // And the rest of it goes on coming out least first.
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Take(head));
    EXPECT_EQ(7, ValueOf(head));
    EXPECT_EQ(NOERROR, queue->Take(head));
    EXPECT_EQ(9, ValueOf(head));

    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);

    // Nothing to pour into is refused, the way java raises
    // NullPointerException for it.
    number = -1;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->DrainTo(nullptr, &number));
    EXPECT_EQ(0, number);
}

/**
 * Whether it holds a thing, and taking a thing out of it, go by the order and
 * not by whether it is the very same object: a caller holding an Integer in
 * another wrapper still finds what it is looking for, which is what the other
 * sorted collections of this library do with their keys.
 */
TEST(PriorityBlockingQueueTest, WhatIsAskedOfItAsACollectionGoesByTheOrder)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    const Integer PUT[] = { 3, 1, 2 };
    for (Integer i = 0; i < 3; i++) {
        ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(PUT[i])));
    }

    // Another wrapper holding the same number is the same thing as far as the
    // order is concerned.
    Boolean holds = false;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Contains(
            NewIntegerObject(2), holds));
    EXPECT_TRUE(holds);

    holds = true;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Contains(
            NewIntegerObject(9), holds));
    EXPECT_FALSE(holds);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Remove(
            NewIntegerObject(2), &changed));
    EXPECT_TRUE(changed);

    changed = true;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Remove(
            NewIntegerObject(9), &changed));
    EXPECT_FALSE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    ASSERT_EQ(2, size);

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Take(head));
    EXPECT_EQ(1, ValueOf(head));
    EXPECT_EQ(NOERROR, queue->Take(head));
    EXPECT_EQ(3, ValueOf(head));

    // And a walk may take out what it has handed over.
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(6)));
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(5)));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetIterator(it));
    ASSERT_TRUE(nullptr != it.Get());

    Integer seen = 0;
    Boolean more = false;
    while (NOERROR == it->HasNext(more) && more) {
        AutoPtr<IInterface> one;
        ASSERT_EQ(NOERROR, it->Next(one));
        seen++;
    }
    EXPECT_EQ(2, seen);

    // The walk is over its own copy, so taking out of the queue does not
    // shorten it, and what is taken out is gone from the queue.
    head = nullptr;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Peek(head));
    EXPECT_EQ(5, ValueOf(head));
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Remove(
            NewIntegerObject(5), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * One made holding what a collection holds comes out in the order, and nothing
 * is one that is made holding nothing at all, the way java raises
 * NullPointerException for a null collection.
 */
TEST(PriorityBlockingQueueTest, OneMadeHoldingWhatACollectionHolds)
{
    AutoPtr<IBlockingQueue> nothing;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CPriorityBlockingQueue::New(nullptr,
            IID_IBlockingQueue, (IInterface**)&nothing));
    EXPECT_TRUE(nullptr == nothing.Get());

    AutoPtr<IList> held;
    CArrayList::New(IID_IList, (IInterface**)&held);
    ASSERT_TRUE(nullptr != held.Get());

    const Integer PUT[] = { 8, 2, 5 };
    for (Integer i = 0; i < 3; i++) {
        Boolean changed = false;
        ASSERT_EQ(NOERROR, held->Add(NewIntegerObject(PUT[i]), &changed));
    }

    AutoPtr<IBlockingQueue> queue;
    ASSERT_EQ(NOERROR, CPriorityBlockingQueue::New(
            ICollection::Probe(held), IID_IBlockingQueue,
            (IInterface**)&queue));
    ASSERT_TRUE(nullptr != queue.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    ASSERT_EQ(3, size);

    const Integer OUT[] = { 2, 5, 8 };
    for (Integer i = 0; i < 3; i++) {
        AutoPtr<IInterface> head;
        EXPECT_EQ(NOERROR, queue->Take(head));
        EXPECT_EQ(OUT[i], ValueOf(head));
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
