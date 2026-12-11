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
#include <como/util/AbstractList.h>
#include "como.core.IComparable.h"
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
#include <mutex>
#include <thread>

using namespace como;
using como::E_UNSUPPORTED_OPERATION_EXCEPTION;
using como::core::CInteger;
using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::IComparable;
using como::core::IID_IComparable;
using como::core::IID_IIterable;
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
using como::util::IID_ICollection;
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
        /**
         * Kept, not merely pointed at: the unit is made on the spot by the
         * caller and dies at the end of that statement, which is well before
         * this thread is set going. Holding it here so that it is still there
         * when Run() asks it how many nanoseconds a millisecond is.
         */
        IBlockingQueue* mQueue;
        AutoPtr<ITimeUnit> mMillis;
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
    /**
     * Where the interrupt lands is not what is asked here: before the wait
     * begins or in the middle of it, both end it, and this queue has no way of
     * being asked whether anybody is waiting in it - so waiting 250 ms and then
     * interrupting is no handshake, and on a loaded machine the thread may not
     * have got as far as its call. What is asked is that the wait ended and did
     * not run away.
     */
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
TEST(PriorityBlockingQueueTest, ADrainIntoItselfIsRefused)
{
    // java refuses a queue poured into itself: what comes out goes straight
    // back in, and the pouring would never end. Every other queue here says
    // the same; this one used to pour for as long as the asker could count.
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(3)));
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(1)));
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(2)));

    Integer number = -1;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            queue->DrainTo(ICollection::Probe(queue.Get()), &number));

    // Nothing was taken out: the refusal stands before any pouring.
    Integer size = -1;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetSize(size));
    EXPECT_EQ(3, size);
}

TEST(PriorityBlockingQueueTest, ADrainThatPoursNothingSaysSo)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(3)));
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(1)));

    AutoPtr<IList> into;
    CArrayList::New(IID_IList, (IInterface**)&into);
    ASSERT_TRUE(nullptr != into.Get());

    // A drain with no room to pour into takes nothing and says so.
    Integer number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(into), 0, &number));
    EXPECT_EQ(0, number);
    Integer size = -1;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetSize(size));
    EXPECT_EQ(2, size);
}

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


//--------------------------------------------------------------------------
// What java.util.concurrent.PriorityBlockingQueue answers to one thread that
// asks everything there is to ask, and the same questions asked of this queue.
//
//   n   make one that holds nothing     nc:V,V  make one holding those
//   ox/ax/pux  put in a thing that cannot say where it comes in the order
//
// What goes in is V, a whole number. Two of them are never the same number,
// because the order of two that come to the same place is nobody's to say.
//
//   a:V Add(V)     o:V Offer(V)    pu:V Put(V)    of:V:MS Offer(V, MS)
//   p   Poll()     pt:MS Poll(MS)  t   Take()
//   k   Peek()     e   Element()   rm  Remove()
//   r:V Remove(V)  c:V Contains(V) cn  Contains(nothing)  rn Remove(nothing)
//   sz  GetSize()  ie  IsEmpty()   rc  RemainingCapacity()
//   ta  ToArray()  it  GetIterator()   ir  one step of the walk, then out
//   dt  DrainTo(a new list)            dtm:N  DrainTo(a new list, N)
//   cl  Clear()    i   interrupt   ic  is it still there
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
        AppendHowMany(out, ValueOf(got));
    }
}

/** The number written after the only colon of a step. */
static Integer NumberIn(
    /* [in] */ const String& step)
{
    return atoi(step.Substring(step.LastIndexOf(":") + 1,
            step.GetLength()).string());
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
        said += String::Format("%d", ValueOf(e));
    }
    out += (0 == said.GetLength()) ? String("~,") : said + String(",");
}

/** Asks the queue everything the row asks, and answers the way java did. */
static String AskOfAPriorityQueue(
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
            millis = nullptr;
            out += String("-,");
            continue;
        }
        else if (step.StartsWith("nc:")) {
            AutoPtr<IList> held;
            CArrayList::New(IID_IList, (IInterface**)&held);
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
                Boolean changed = false;
                held->Add(NewIntegerObject(atoi(one.string())), &changed);
            }
            queue = nullptr;
            ECode ec = CPriorityBlockingQueue::New(ICollection::Probe(held),
                    IID_IBlockingQueue, (IInterface**)&queue);
            asQueue = IQueue::Probe(queue);
            asCollection = ICollection::Probe(queue);
            millis = nullptr;
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                out += String("-,");
            }
            continue;
        }

        if (nullptr == millis) {
            millis = Millis();
        }

        if (step.Equals("sz")) {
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
            ECode ec = asQueue->Add(NewIntegerObject(NumberIn(step)), &changed);
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.Equals("an")) {
            Boolean changed = false;
            AppendWhatCameOfIt(out, asQueue->Add(nullptr, &changed));
        }
        else if (step.StartsWith("o:")) {
            Boolean changed = false;
            ECode ec = asQueue->Offer(NewIntegerObject(NumberIn(step)),
                    &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.StartsWith("pu:")) {
            AppendWhatCameOfIt(out, queue->Put(NewIntegerObject(NumberIn(step))));
        }
        else if (step.StartsWith("of:")) {
            // The step carries two numbers: the thing it is given, and how long
            // it may wait. Only the last is the time.
            Boolean changed = false;
            ECode ec = queue->Offer(NewIntegerObject(
                    atoi(step.Substring(3, step.LastIndexOf(":")).string())),
                    NumberIn(step), millis, &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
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
        else if (step.Equals("ox")) {
            Boolean changed = false;
            ECode ec = asQueue->Offer(NewThingWithNoOrder(), &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("ax")) {
            Boolean changed = false;
            AppendWhatCameOfIt(out, asQueue->Add(NewThingWithNoOrder(),
                    &changed));
        }
        else if (step.Equals("pux")) {
            AppendWhatCameOfIt(out, queue->Put(NewThingWithNoOrder()));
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
                    NewIntegerObject(NumberIn(step)), &gone);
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
                    NewIntegerObject(NumberIn(step)), there);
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
                    said += String::Format("%d", ValueOf(all2[i]));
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
        else if (step.Equals("ir")) {
            // One step of the walk, then that one is taken out of the queue by
            // way of the walk itself.
            AutoPtr<IIterator> walk;
            ECode ec = asCollection->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            Boolean next = false;
            ec = walk->HasNext(next);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            if (!next) {
                out += String("~,");
                continue;
            }
            AutoPtr<IInterface> one;
            ec = walk->Next(one);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            AppendHowMany(out, ValueOf(one));
            ec = walk->Remove();
            if (FAILED(ec)) {
                out += String("!") + NameOfWhatWentWrong(ec) + String(",");
            }
        }
        else if (step.Equals("cl")) {
            AppendWhatCameOfIt(out, asCollection->Clear());
        }
        else if (step.Equals("dt") || step.StartsWith("dtm:")) {
            AutoPtr<IList> sink;
            CArrayList::New(IID_IList, (IInterface**)&sink);
            Integer moved = -1;
            ECode ec = step.Equals("dt") ? queue->DrainTo(
                            ICollection::Probe(sink), &moved)
                    : queue->DrainTo(ICollection::Probe(sink),
                            NumberIn(step), &moved);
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
            AutoPtr<como::core::IThread> self;
            Boolean standing = false;
            ECode ec = Thread::GetCurrentThread(&self);
            if (SUCCEEDED(ec) && (nullptr != self)) {
                ec = self->IsInterrupted(standing);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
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
struct WhatJavaAnsweredOfAPriorityQueue
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfAPriorityQueue JAVA_ANSWERED_OF_A_PRIORITY_QUEUE[] = {
    { "n;sz;rc;ie", "-,0,2147483647,true," },
    { "n;p;pt:0;pt:10;k;sz", "-,~,~,~,~,0," },
    { "n;e;rm;ta;it;ir;cl;sz", "-,!NoSuchElementException,!NoSuchElementException,~,~,~,-,0," },
    { "n;r:1;c:1;cn;rn", "-,false,false,false,false," },
    { "n;dt;sz", "-,0,0," },
    { "nc:3,1,2;sz;ta;k;p;ta", "-,3,1 3 2,1,1,2 3," },
    { "nc:1,2;sz;ta", "-,2,1 2," },
    { "nc:5;sz;ta;it", "-,1,5,5," },
    { "nc:2,1;ta;sz", "-,1 2,2," },
    { "nc:1;ta;sz;k", "-,1,1,1," },
    { "nc:1,2,3,4,5;ta", "-,1 2 3 4 5," },
    { "nc:5,4,3,2,1;ta;it;k", "-,1 2 3 5 4,1 2 3 5 4,1," },
    { "nc:3,5,1,4,2;ta;k;p;ta", "-,1 2 3 4 5,1,1,2 4 3 5," },
    { "nc:9,8,7,6,5,4,3,2,1;ta", "-,1 2 3 6 5 4 7 8 9," },
    { "n;o:1;sz;ie;k;p;sz;ie", "-,true,1,false,1,1,0,true," },
    { "n;a:1;sz;ta", "-,-,1,1," },
    { "n;pu:1;sz;ta", "-,-,1,1," },
    { "n;of:1:0;sz;ta", "-,true,1,1," },
    { "n;of:1:10;sz;ta", "-,true,1,1," },
    { "n;o:2;o:1;sz;ta;k;p;ta;k;p;ta;sz", "-,true,true,2,1 2,1,1,2,2,2,~,0," },
    { "n;o:2;o:1;o:3;ta;k;p;ta", "-,true,true,true,1 2 3,1,1,2 3," },
    { "n;o:3;o:1;o:2;ta;it;k", "-,true,true,true,1 3 2,1 3 2,1," },
    { "n;o:3;o:5;o:1;o:4;o:2;ta;it", "-,true,true,true,true,true,1 2 3 5 4,1 2 3 5 4," },
    { "n;o:1;o:2;o:3;o:4;o:5;ta;p;ta;p;ta", "-,true,true,true,true,true,1 2 3 4 5,1,2 4 3 5,2,3 4 5," },
    { "n;o:5;o:4;o:3;o:2;o:1;ta;k", "-,true,true,true,true,true,1 2 4 5 3,1," },
    { "n;o:1;o:2;o:3;o:4;o:5;o:6;o:7;o:8;ta", "-,true,true,true,true,true,true,true,true,1 2 3 4 5 6 7 8," },
    { "n;on;sz", "-,!NullPointerException,0," },
    { "n;an;sz", "-,!NullPointerException,0," },
    { "n;pun;sz", "-,!NullPointerException,0," },
    { "n;ox;sz;ta", "-,!ClassCastException,0,~," },
    { "n;ox;ox;sz", "-,!ClassCastException,!ClassCastException,0," },
    { "n;o:1;ox;sz;ta", "-,true,!ClassCastException,1,1," },
    { "n;ox;o:1;sz;ta", "-,!ClassCastException,true,1,1," },
    { "n;ax;sz;ta", "-,!ClassCastException,0,~," },
    { "n;pux;sz;ta", "-,!ClassCastException,0,~," },
    { "n;o:3;o:1;o:2;c:1;r:1;sz;ta;c:1", "-,true,true,true,true,true,2,2 3,false," },
    { "n;o:3;o:1;o:2;r:3;ta;sz;k", "-,true,true,true,true,1 2,2,1," },
    { "n;o:1;o:2;r:9;sz;ta", "-,true,true,false,2,1 2," },
    { "n;o:1;r:1;ta;sz;ie", "-,true,true,~,0,true," },
    { "n;c:1;r:1", "-,false,false," },
    { "n;o:3;o:1;o:2;dt;sz;ie;ta", "-,true,true,true,3,0,true,~," },
    { "n;o:3;o:1;o:2;dtm:2;sz;ta", "-,true,true,true,2,1,3," },
    { "n;o:3;o:1;o:2;dtm:0;sz;ta", "-,true,true,true,0,3,1 3 2," },
    { "n;dtm:1;sz", "-,0,0," },
    { "n;o:3;o:1;o:2;ta;it;a:9;it;sz", "-,true,true,true,1 3 2,1 3 2,-,1 3 2 9,4," },
    { "n;o:3;o:1;o:2;ir;ta;sz", "-,true,true,true,1,2 3,2," },
    { "n;o:3;o:1;o:2;it;ir;ir;ta;sz", "-,true,true,true,1 3 2,1,2,3,1," },
    { "n;ir", "-,~," },
    { "n;o:3;o:1;o:2;cl;sz;ie;ta;it", "-,true,true,true,-,0,true,~,~," },
    { "n;pt:0;sz", "-,~,0," },
    { "n;pt:10;sz", "-,~,0," },
    { "n;pt:-5;sz", "-,~,0," },
    { "n;o:1;pt:0;sz;pt:10;sz;ie", "-,true,1,0,~,0,true," },
    { "n;o:1;t;sz;ie", "-,true,1,0,true," },
    { "n;o:2;o:1;t;t;sz;ie", "-,true,true,1,2,0,true," },
    { "n;i;t;ic", "-,-,!InterruptedException,false," },
    { "n;i;pt:10;ic", "-,-,!InterruptedException,false," },
    { "n;i;pt:0;ic", "-,-,!InterruptedException,false," },
    { "n;i;p;k;sz;ic", "-,-,~,~,0,true," },
    { "n;o:1;i;t;ic;sz", "-,true,-,!InterruptedException,false,1," },
    { "n;o:1;i;p;ic;ic;sz", "-,true,-,1,true,true,0," },
    { "n;i;o:1;sz;ic;p;ic", "-,-,true,1,true,1,true," },
    { "n;i;rm;ic", "-,-,!NoSuchElementException,true," },
    { "n;i;e;ic", "-,-,!NoSuchElementException,true," },
    { "n;i;dt;sz;ic", "-,-,0,0,true," },
    { "n;i;cl;sz;ic", "-,-,-,0,true," },
    { "n;i;k;sz;ic", "-,-,~,0,true," },
};

/**
 * Every row of the table above, asked of this queue in the order java was asked.
 * The table was printed by a java program that put the very same questions to
 * java.util.concurrent.PriorityBlockingQueue itself, so a row that disagrees is
 * a place where this queue and that one part company.
 */
TEST(PriorityBlockingQueueTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_PRIORITY_QUEUE) /
            sizeof(JAVA_ANSWERED_OF_A_PRIORITY_QUEUE[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfAPriorityQueue(JAVA_ANSWERED_OF_A_PRIORITY_QUEUE[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_PRIORITY_QUEUE[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_PRIORITY_QUEUE[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_PRIORITY_QUEUE[i].answers;
    }
}


/**
 * Waiting for what is not there yet: four threads wait on one queue, and when
 * four things are put in, each of the four is given one. A wake that went
 * astray would leave a thread waiting for ever.
 */
TEST(PriorityBlockingQueueTest, EachOfSeveralThreadsWaitingIsGivenOneOfItsOwn)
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
                return como::core::E_ILLEGAL_STATE_EXCEPTION;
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

    // They are waiting: nothing has been put in, so nobody has been given
    // anything.
    Thread::Sleep(200, 0);
    {
        std::lock_guard<std::mutex> held(sGuard);
        EXPECT_EQ(0, sGot) << "nothing has been put in yet";
    }

    // Four of them: four wakes, and the least of them goes to whoever comes
    // first.
    const Integer PUT[] = { 7, 3, 9, 5 };
    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(PUT[i])));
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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

//---- B201: remove asks equals, not the order -------------------------------
//
// java's PriorityBlockingQueue.remove/contains ask the element's own equals,
// not the order: with a comparator that calls "ab" and "cd" the same,
// remove("cd") answers false and "ab" stays. WhereIs used to ask the order
// instead, and took "ab" out.

namespace {

/** A text element whose order is its length, and whose equals is strict. */
class SameLength201
    : public como::util::AbstractList
    , public IComparable
{
public:
    COMO_INTERFACE_DECL();

    SameLength201(
        /* [in] */ const char* text)
        : mValue(text) {}

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override
    {
        SameLength201* that = (SameLength201*)IComparable::Probe(other);
        if (nullptr == that) {
            return E_CLASS_CAST_EXCEPTION;
        }
        Integer mine = mValue.GetLength();
        Integer theirs = that->mValue.GetLength();
        result = (mine < theirs) ? -1 : ((mine == theirs) ? 0 : 1);
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        SameLength201* that = (SameLength201*)IComparable::Probe(obj);
        if (nullptr == that) {
            result = false;
            return NOERROR;
        }
        // String's == is unreliable (noted in batch B189). Compare with value Equals.
        result = mValue.Equals(that->mValue);
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = mValue.GetLength();
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& desc) override
    {
        desc = mValue;
        return NOERROR;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

private:
    String mValue;
};

COMO_INTERFACE_IMPL_3(SameLength201, como::util::AbstractList, IList,
        IIterable, IComparable);

static AutoPtr<IInterface> NewSameLength201(
    /* [in] */ const char* text)
{
    return static_cast<IInterface*>(static_cast<IComparable*>(
            new SameLength201(text)));
}

}  // namespace

TEST(PriorityBlockingQueueTest, ARemoveAsksEqualsNotTheOrder)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    ASSERT_EQ(NOERROR, queue->Put(NewSameLength201("ab")));

    // The comparator holds "ab" and "cd" as the same order, but equals says
    // they are different: remove("cd") takes nothing out.
    Boolean changed = true;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue.Get())->Remove(NewSameLength201("cd"), &changed));
    EXPECT_FALSE(changed) << "equals, not the order, is what remove asks";

    Integer size = -1;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetSize(size));
    EXPECT_EQ(1, size) << "ab stays";

    // And remove("ab") takes the one that equals the one named.
    EXPECT_EQ(NOERROR, ICollection::Probe(queue.Get())->Remove(NewSameLength201("ab"), &changed));
    EXPECT_TRUE(changed);
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetSize(size));
    EXPECT_EQ(0, size);
}

//---- A drain that is refused leaves what was in it ------------------------
//
// java's drainTo adds each element to the collection before it dequeues it,
// so a collection that refuses the element (a read-only view, for instance)
// is answered by leaving the element in the queue. This one used to take the
// head out first and only then ask the collection; what would not take it was
// lost, and the queue came out one short.

namespace {

/** A collection that will take nothing, the way AbstractCollection refuses. */
class RefusingCollection
    : public como::util::AbstractCollection
{
public:
    COMO_INTERFACE_DECL();

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        it = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(RefusingCollection, como::util::AbstractCollection,
        ICollection, IIterable);

}  // namespace

TEST(PriorityBlockingQueueTest, ADrainThatIsRefusedLeavesWhatWasInIt)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(3)));
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(1)));
    ASSERT_EQ(NOERROR, queue->Put(NewIntegerObject(2)));

    AutoPtr<RefusingCollection> refusing = new RefusingCollection();

    Integer number = -1;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            queue->DrainTo(static_cast<ICollection*>(refusing.Get()), &number));

    // Nothing was taken out: the element the collection would not take is
    // still in the queue and comes out, least first, afterwards.
    Integer size = -1;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetSize(size));
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Take(head));
    EXPECT_EQ(1, ValueOf(head));
    EXPECT_EQ(NOERROR, queue->Take(head));
    EXPECT_EQ(2, ValueOf(head));
    EXPECT_EQ(NOERROR, queue->Take(head));
    EXPECT_EQ(3, ValueOf(head));
}
