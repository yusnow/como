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
 * What is asked of a queue that holds nothing at all: CSynchronousQueue, the
 * counterpart of java.util.concurrent.SynchronousQueue.
 *
 * Nothing in it is ever held, so every question a collection can be asked is
 * answered as of one that is always empty, and the whole of what it does is
 * the meeting of two threads: the one that came to put in and the one that
 * came to take out, neither of which goes on until the other is there.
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
#include "como.util.concurrent.CSynchronousQueue.h"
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
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::IThread;
using como::core::Thread;
using como::util::CArrayList;
using como::util::concurrent::CSynchronousQueue;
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

static AutoPtr<IBlockingQueue> NewQueue(
    /* [in] */ Boolean fair = false)
{
    AutoPtr<IBlockingQueue> queue;
    CSynchronousQueue::New(fair, IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<ITimeUnit> Millis()
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis);
    return millis;
}

/** A thing to hand over: an Integer in a wrapper class. */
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

//-------------------------------------------------------------------------

/**
 * What is asked of one the moment it is made: it is a queue that is empty and
 * stays empty, and every way there is of asking it about what it holds is
 * answered as of one that holds nothing at all - which is what java answers
 * for a SynchronousQueue, whose size is 0, whose peek is null, whose iterator
 * is over before it begins and which has no room in it ever.
 */
TEST(SynchronousQueueTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    Integer size = -1;
    Integer room = -1;
    Boolean empty = false;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(NOERROR, queue->RemainingCapacity(room));
    EXPECT_EQ(0, room) << "there is nowhere in it to put anything";

    AutoPtr<IInterface> head = NewIntegerObject(1);
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Peek(head));
    EXPECT_TRUE(nullptr == head.Get());
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(head));
    EXPECT_TRUE(nullptr == head.Get());

    // Walking it is over before it begins: nothing is handed over, and what
    // the walk itself is asked - to take out what it is standing at - is not
    // something a walk over nothing can do.
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetIterator(it));
    ASSERT_TRUE(nullptr != it.Get());
    Boolean more = true;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
    AutoPtr<IInterface> next = NewIntegerObject(1);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(next));
    // Taking out by way of the walk: this walk never handed anything out, so
    // there is nothing here that taking out could mean. java's empty iterator
    // answers IllegalStateException for that, which is not the same thing as
    // "this is not something it can do" - this used to answer
    // E_UNSUPPORTED_OPERATION_EXCEPTION.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // Nothing is held, so nothing is held that could be taken out of it.
    Boolean changed = true;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->Remove(
            NewIntegerObject(7), &changed));
    EXPECT_FALSE(changed);

    AutoPtr<IList> into;
    CArrayList::New(IID_IList, (IInterface**)&into);
    ASSERT_TRUE(nullptr != into.Get());
    Integer number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(into), &number));
    EXPECT_EQ(0, number);
    number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(into), 5, &number));
    EXPECT_EQ(0, number);
    EXPECT_EQ(NOERROR, ICollection::Probe(into)->GetSize(size));
    EXPECT_EQ(0, size);

    // One made fair answers every one of those the same way: being fair is
    // about who is met by whom, and changes nothing that is answered about
    // what it holds.
    AutoPtr<IBlockingQueue> fair = NewQueue(true);
    ASSERT_TRUE(nullptr != fair.Get());
    EXPECT_EQ(NOERROR, ICollection::Probe(fair)->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, fair->RemainingCapacity(room));
    EXPECT_EQ(0, room);
}

/**
 * What one thread puts in is what another takes out: the two of them meet and
 * the thing goes straight from one to the other, which is the whole of what
 * this queue is for.
 */
TEST(SynchronousQueueTest, WhatOneThreadPutsInIsWhatAnotherTakesOut)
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
            // It waits here: nothing was there to take what it brought until
            // the caller came for it.
            Thread::Sleep(150, 0);
            return mQueue->Put(NewIntegerObject(mValue));
        }

    private:
        IBlockingQueue* mQueue;
        Integer mValue;
    };

    AutoPtr<Putter> putter = new Putter(queue, 42);
    putter->Constructor();
    ASSERT_EQ(NOERROR, putter->Start());

    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, queue->Take(got));
    Long waited = MillisSince(began);

    EXPECT_GE(waited, 100) << "taking waited for the putting to happen";
    EXPECT_LT(waited, 10000) << "the putting did happen";
    EXPECT_EQ(42, ValueOf(got)) << "what was put in is what came out";
    EXPECT_EQ(NOERROR, putter->Join(10000));

    // And it holds nothing: the meeting is over and gone.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Nothing is refused as an element, the way java raises NullPointerException
 * for put(null) and offer(null).
 */
TEST(SynchronousQueueTest, PuttingInNothingIsRefused)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Put(nullptr));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            queue->Offer(nullptr, 10, Millis(), nullptr));

    Boolean changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            IQueue::Probe(queue)->Offer(nullptr, &changed));
    EXPECT_FALSE(changed);
}

/**
 * Asked once there and then, an offer and a poll are answered by whoever is
 * already there and by nobody else: with nobody waiting nothing is handed
 * over, and with somebody waiting it is - which is what java's offer(e) and
 * poll() do, and the reason they are not the same call as put and take.
 */
TEST(SynchronousQueueTest, AskedOnceThereAndThenItIsAnsweredByWhoeverIsThere)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    // Nobody is there: nothing is handed over, and this is answered at once
    // rather than waited for.
    Boolean changed = true;
    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(
            NewIntegerObject(1), &changed));
    EXPECT_FALSE(changed);
    EXPECT_LT(MillisSince(began), 1000) << "it did not wait at all";

    AutoPtr<IInterface> got = NewIntegerObject(0);
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(got));
    EXPECT_TRUE(nullptr == got.Get());

    // Somebody is there to take it: putting in once there and then is met by
    // that thread and the thing is handed over.
    class Taker
        : public Thread
    {
    public:
        Taker(
            /* [in] */ IBlockingQueue* queue,
            /* [out] */ IInterface** got,
            /* [out] */ ECode* answered)
            : mQueue(queue)
            , mGot(got)
            , mAnswered(answered)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> taken;
            *mAnswered = mQueue->Take(taken);
            taken.MoveTo(mGot);
            return NOERROR;
        }

    private:
        IBlockingQueue* mQueue;
        IInterface** mGot;
        ECode* mAnswered;
    };

    AutoPtr<IInterface> taken;
    ECode answered = NOERROR;
    AutoPtr<Taker> taker = new Taker(queue, &taken, &answered);
    taker->Constructor();
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(200, 0);

    changed = false;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(
            NewIntegerObject(2), &changed));
    EXPECT_TRUE(changed) << "there was a thread there to take it";
    EXPECT_EQ(NOERROR, taker->Join(10000));
    EXPECT_EQ(NOERROR, answered);
    EXPECT_EQ(2, ValueOf(taken));

    // And the other way about: one that came to put in is met by a poll.
    class Putter
        : public Thread
    {
    public:
        Putter(
            /* [in] */ IBlockingQueue* queue,
            /* [out] */ ECode* answered)
            : mQueue(queue)
            , mAnswered(answered)
        {}

        ECode Run() override
        {
            *mAnswered = mQueue->Put(NewIntegerObject(3));
            return NOERROR;
        }

    private:
        IBlockingQueue* mQueue;
        ECode* mAnswered;
    };

    ECode putAnswered = NOERROR;
    AutoPtr<Putter> putter = new Putter(queue, &putAnswered);
    putter->Constructor();
    ASSERT_EQ(NOERROR, putter->Start());
    Thread::Sleep(200, 0);

    got = nullptr;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(got));
    EXPECT_TRUE(nullptr != got.Get());
    EXPECT_EQ(3, ValueOf(got));
    EXPECT_EQ(NOERROR, putter->Join(10000));
    EXPECT_EQ(NOERROR, putAnswered);
}

/**
 * A time that runs out is answered and nothing is handed over: the wait ends
 * when the time does, not before, and what is answered is "nobody came"
 * rather than an error - which is what java's offer(e, time, unit) and
 * poll(time, unit) answer with false and null.
 */
TEST(SynchronousQueueTest, ATimeThatRunsOutIsAnsweredAndNothingIsHandedOver)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    Boolean changed = true;
    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Offer(NewIntegerObject(1), 120, millis,
            &changed));
    Long waited = MillisSince(began);
    EXPECT_FALSE(changed);
    EXPECT_GE(waited, 100) << "it waited the time it was given";
    EXPECT_LT(waited, 10000) << "and no longer than that";

    began = std::chrono::steady_clock::now();
    AutoPtr<IInterface> got = NewIntegerObject(0);
    EXPECT_EQ(NOERROR, queue->Poll(120, millis, got));
    waited = MillisSince(began);
    EXPECT_TRUE(nullptr == got.Get());
    EXPECT_GE(waited, 100) << "it waited the time it was given";
    EXPECT_LT(waited, 10000) << "and no longer than that";

    // Nothing was handed over and nothing was kept: it is as empty as it was.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/** Nothing to count the time in is refused, the way this package refuses it. */
TEST(SynchronousQueueTest, NothingToCountTheTimeInIsRefused)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    Boolean changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            queue->Offer(NewIntegerObject(1), 1, nullptr, &changed));
    EXPECT_FALSE(changed);

    AutoPtr<IInterface> got;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Poll(1, nullptr, got));
    EXPECT_TRUE(nullptr == got.Get());

    // A time that is less than nothing is asked once there and then, the way
    // the rest of this package treats it, and not waited for.
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    changed = true;
    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Offer(NewIntegerObject(1), -1, millis,
            &changed));
    EXPECT_FALSE(changed);
    EXPECT_LT(MillisSince(began), 1000) << "it did not wait at all";

    got = NewIntegerObject(0);
    began = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->Poll(-1, millis, got));
    EXPECT_TRUE(nullptr == got.Get());
    EXPECT_LT(MillisSince(began), 1000) << "it did not wait at all";
}

/**
 * An interrupt ends the wait that lets it, the way java answers
 * InterruptedException, and leaves the queue as it was: nothing handed over,
 * nothing kept.
 */
TEST(SynchronousQueueTest, AnInterruptThatCameAlreadyEndsTheWaitThatLetsIt)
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
            /* [out] */ ECode* offered,
            /* [out] */ ECode* put)
            : mQueue(queue)
            , mMillis(millis)
            , mTook(took)
            , mOffered(offered)
            , mPut(put)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> got;
            Interrupt();
            *mTook = mQueue->Take(got);

            Interrupt();
            *mOffered = mQueue->Offer(NewIntegerObject(1), 5000, mMillis,
                    nullptr);

            Interrupt();
            *mPut = mQueue->Put(NewIntegerObject(2));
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
        ECode* mOffered;
        ECode* mPut;
    };

    ECode took = NOERROR;
    ECode offered = NOERROR;
    ECode put = NOERROR;
    AutoPtr<SelfInterrupter> thread = new SelfInterrupter(queue, Millis(),
            &took, &offered, &put);
    thread->Constructor();
    ASSERT_EQ(NOERROR, thread->Start());
    ASSERT_EQ(NOERROR, thread->Join(10000))
            << "every wait was ended by the interrupt and none went on for ever";

    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, took);
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, offered);
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, put);

    // Nothing was handed over and nothing was kept: an interrupted thread
    // leaves no trace of itself behind for the next two to run into.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean changed = true;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(
            NewIntegerObject(3), &changed));
    EXPECT_FALSE(changed) << "nobody was left waiting for it";
}

/**
 * An interrupt that comes while it is waiting ends the wait, which is the
 * half of java's InterruptedException that a wait already under way has to
 * answer: the thread is not sitting on a call anything can wake, so it looks
 * up now and then while it waits, and it is gone from the queue the moment it
 * does.
 */
TEST(SynchronousQueueTest, AnInterruptThatComesWhileItIsWaitingEndsTheWait)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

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

    // It is waited on first, so that the interrupt lands on a thread that is
    // already in the call and not on one that has yet to come to it.
    Thread::Sleep(250, 0);
    ASSERT_EQ(NOERROR, taker->Interrupt());

    ASSERT_EQ(NOERROR, taker->Join(10000))
            << "the wait was ended by the interrupt and did not go on for ever";
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, answered);
    /**
     * The same as in APutterThatWasInterruptedLeavesNothingBehind: waiting a
     * stretch of time and then interrupting is no handshake - this queue has no
     * way of being asked whether anybody is waiting in it - so what is asked is
     * that the wait ended and did not run away.
     */
    EXPECT_LT(waited, 5000) << "it did not sit out the whole of the join";

    // Nobody was left waiting: the interrupted thread took itself out.
    Boolean changed = true;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(
            NewIntegerObject(1), &changed));
    EXPECT_FALSE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Several threads at one place hand each other what they brought: every thing
 * put in is taken out exactly once, and nothing is lost or handed over twice
 * however many are meeting at once.
 */
TEST(SynchronousQueueTest, SeveralThreadsAtOnePlaceHandEachOtherWhatTheyBrought)
{
    const Integer PAIRS = 8;
    const Integer EACH = 200;
    const Integer TOTAL = PAIRS * EACH;

    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    std::vector<std::atomic<Integer>> takings(TOTAL);
    for (Integer i = 0; i < TOTAL; i++) {
        takings[i].store(0);
    }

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
            for (Integer i = 0; i < mHowMany; i++) {
                ECode ec = mQueue->Put(NewIntegerObject(mFirst + i));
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

    class Taker
        : public Thread
    {
    public:
        Taker(
            /* [in] */ IBlockingQueue* queue,
            /* [in] */ std::vector<std::atomic<Integer>>* takings,
            /* [in] */ Integer howMany)
            : mQueue(queue)
            , mTakings(takings)
            , mHowMany(howMany)
        {}

        ECode Run() override
        {
            for (Integer i = 0; i < mHowMany; i++) {
                AutoPtr<IInterface> got;
                ECode ec = mQueue->Take(got);
                if (NOERROR != ec) {
                    return ec;
                }
                Integer value = ValueOf(got);
                if (value < 0 || value >= (Integer)mTakings->size()) {
                    return E_ILLEGAL_ARGUMENT_EXCEPTION;
                }
                (*mTakings)[value]++;
            }
            return NOERROR;
        }

    private:
        IBlockingQueue* mQueue;
        std::vector<std::atomic<Integer>>* mTakings;
        Integer mHowMany;
    };

    std::vector<AutoPtr<Thread>> threads;
    for (Integer p = 0; p < PAIRS; p++) {
        AutoPtr<Putter> putter = new Putter(queue, p * EACH, EACH);
        putter->Constructor();
        threads.push_back((Thread*)putter.Get());
        AutoPtr<Taker> taker = new Taker(queue, &takings, EACH);
        taker->Constructor();
        threads.push_back((Thread*)taker.Get());
    }

    for (AutoPtr<Thread>& one : threads) {
        ASSERT_EQ(NOERROR, one->Start());
    }
    for (AutoPtr<Thread>& one : threads) {
        ASSERT_EQ(NOERROR, one->Join(60000));
    }

    // Every thing that was put in was taken out, once, and nothing else was.
    for (Integer i = 0; i < TOTAL; i++) {
        EXPECT_EQ(1, takings[i].load()) << "value " << i
                << " was handed over once";
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * A fair one meets the thread that waited longest, which is what
 * SynchronousQueue(true) promises: the one that came first is the one that is
 * handed the first thing put in. Nothing is promised about a fair one's
 * opposite, so what is asked of it is only that both are served.
 */
TEST(SynchronousQueueTest, AFairOneMeetsTheThreadThatWaitedLongest)
{
    AutoPtr<IBlockingQueue> fair = NewQueue(true);
    ASSERT_TRUE(nullptr != fair.Get());

    class Taker
        : public Thread
    {
    public:
        Taker(
            /* [in] */ IBlockingQueue* queue,
            /* [out] */ Integer* got)
            : mQueue(queue)
            , mGot(got)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> taken;
            ECode ec = mQueue->Take(taken);
            *mGot = ValueOf(taken);
            return ec;
        }

    private:
        IBlockingQueue* mQueue;
        Integer* mGot;
    };

    Integer gotByFirst = -1;
    Integer gotBySecond = -1;
    AutoPtr<Taker> first = new Taker(fair, &gotByFirst);
    first->Constructor();
    AutoPtr<Taker> second = new Taker(fair, &gotBySecond);
    second->Constructor();

    ASSERT_EQ(NOERROR, first->Start());
    Thread::Sleep(250, 0);
    ASSERT_EQ(NOERROR, second->Start());
    Thread::Sleep(250, 0);

    // The one that has been waiting longer is met by the first thing put in.
    ASSERT_EQ(NOERROR, fair->Put(NewIntegerObject(11)));
    ASSERT_EQ(NOERROR, fair->Put(NewIntegerObject(22)));

    ASSERT_EQ(NOERROR, first->Join(10000));
    ASSERT_EQ(NOERROR, second->Join(10000));

    EXPECT_EQ(11, gotByFirst) << "the thread that waited longest was met first";
    EXPECT_EQ(22, gotBySecond);

    // One that is not fair promises nothing about who is met by whom, so what
    // is asked of it is that both are served and nothing is lost.
    AutoPtr<IBlockingQueue> plain = NewQueue();
    ASSERT_TRUE(nullptr != plain.Get());

    Integer gotByOne = -1;
    Integer gotByOther = -1;
    AutoPtr<Taker> one = new Taker(plain, &gotByOne);
    one->Constructor();
    AutoPtr<Taker> other = new Taker(plain, &gotByOther);
    other->Constructor();
    ASSERT_EQ(NOERROR, one->Start());
    Thread::Sleep(250, 0);
    ASSERT_EQ(NOERROR, other->Start());
    Thread::Sleep(250, 0);

    ASSERT_EQ(NOERROR, plain->Put(NewIntegerObject(33)));
    ASSERT_EQ(NOERROR, plain->Put(NewIntegerObject(44)));
    ASSERT_EQ(NOERROR, one->Join(10000));
    ASSERT_EQ(NOERROR, other->Join(10000));

    EXPECT_TRUE((33 == gotByOne && 44 == gotByOther)
            || (44 == gotByOne && 33 == gotByOther))
            << "both were served and each thing was handed over once";
}

/**
 * Nothing is ever held, whatever happens: after meetings that came off,
 * meetings nobody came to, times that ran out and waits that were ended by an
 * interrupt, what is asked of it as a collection is still answered as of one
 * that is empty.
 */
TEST(SynchronousQueueTest, NothingIsEverHeldWhateverHappens)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    // Meetings that came off.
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
            return mQueue->Put(NewIntegerObject(mValue));
        }

    private:
        IBlockingQueue* mQueue;
        Integer mValue;
    };

    for (Integer i = 0; i < 8; i++) {
        AutoPtr<Putter> putter = new Putter(queue, 100 + i);
        putter->Constructor();
        ASSERT_EQ(NOERROR, putter->Start());
        AutoPtr<IInterface> got;
        ASSERT_EQ(NOERROR, queue->Take(got));
        EXPECT_EQ(100 + i, ValueOf(got));
        ASSERT_EQ(NOERROR, putter->Join(10000));
    }

    // Meetings nobody came to, and times that ran out.
    Boolean changed = true;
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(
            NewIntegerObject(1), &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, queue->Offer(NewIntegerObject(1), 20, millis,
            &changed));
    EXPECT_FALSE(changed);
    AutoPtr<IInterface> got = NewIntegerObject(0);
    EXPECT_EQ(NOERROR, queue->Poll(20, millis, got));
    EXPECT_TRUE(nullptr == got.Get());

    Integer size = -1;
    Integer room = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, queue->RemainingCapacity(room));
    EXPECT_EQ(0, room);

    AutoPtr<IInterface> head = NewIntegerObject(0);
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Peek(head));
    EXPECT_TRUE(nullptr == head.Get());

    AutoPtr<IList> into;
    CArrayList::New(IID_IList, (IInterface**)&into);
    ASSERT_TRUE(nullptr != into.Get());
    Integer number = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(ICollection::Probe(into), &number));
    EXPECT_EQ(0, number);

    // And it still works: a meeting comes off after all of that.
    AutoPtr<Putter> putter = new Putter(queue, 999);
    putter->Constructor();
    ASSERT_EQ(NOERROR, putter->Start());
    got = nullptr;
    ASSERT_EQ(NOERROR, queue->Take(got));
    EXPECT_EQ(999, ValueOf(got));
    EXPECT_EQ(NOERROR, putter->Join(10000));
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
// What java.util.concurrent.SynchronousQueue answers to one thread that asks
// everything there is to ask, and the same questions asked of this queue.
//
//   n   make one       n:f  the same, fair
//
// Nothing at all may not be handed over: this queue refuses it, which is one
// of the things the table asks about.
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
//   dt  DrainTo(that)   dt:N DrainTo(that, at most N)   dtx DrainTo(that)
//                                                       without asking how many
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
static String AskOfAQueueThatHoldsNothing(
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
            Boolean fair = step.EndsWith("f");
            queue = nullptr;
            AppendNothing(out, CSynchronousQueue::New(fair, IID_IBlockingQueue,
                    (IInterface**)&queue));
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
            Integer colon = step.LastIndexOf(":");
            Integer ms = 0;
            for (Integer i = colon + 1; i < step.GetLength(); i++) {
                ms = ms * 10 + (step.GetChar(i) - '0');
            }
            Boolean changed = false;
            ECode ec = queue->Offer(ThingIn(step), ms, Millis(), &changed);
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
            AutoPtr<IInterface> head;
            ECode ec = queue->Poll(minus ? -ms : ms, Millis(), head);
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
        else if (step.Equals("dtx")) {
            // Drained out without being asked how many went: what java's
            // drainTo hands back as its answer is this library's out argument,
            // and a caller that does not care is not a caller that was refused.
            AutoPtr<IList> sink;
            CArrayList::New(IID_IList, (IInterface**)&sink);
            AppendNothing(out, queue->DrainTo(ICollection::Probe(sink.Get())));
        }
        else if (step.Equals("dtn")) {
            Integer drained = -1;
            AppendNothing(out, queue->DrainTo(nullptr, &drained));
        }
        else if (step.Equals("dts")) {
            Integer drained = -1;
            AppendNothing(out, queue->DrainTo(asColl.Get(), &drained));
        }

        // The walk over it, which is over before it begins
        else if (step.Equals("it")) {
            AutoPtr<IIterator> walk;
            ECode ec = asColl->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
                continue;
            }
            AppendTheWholeWalk(out, walk);
        }
        else if (step.Equals("ta")) {
            // What it holds, poured into an array of its own: nothing, for a
            // queue of this kind.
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
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfAQueueThatHoldsNothing
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfAQueueThatHoldsNothing JAVA_ANSWERED_OF_A_QUEUE_THAT_HOLDS_NOTHING[] = {
    { "n;sz;ie;rc;pp;e;p;rm;it", "-,0,true,0,~,!NoSuchElementException,~,!NoSuchElementException,~," },
    { "n:f;sz;ie;rc;pp;it", "-,0,true,0,~,~," },
    { "n;sz;cl;sz;ie", "-,0,-,0,true," },
    { "n;cn;ron;sz", "-,false,false,0," },
    { "n;c:1;ro:1;sz", "-,false,false,0," },
    { "n;ca:;sz", "-,true,0," },
    { "n;ca:1;sz", "-,false,0," },
    { "n;ra:;sz", "-,false,0," },
    { "n;ra:1;sz", "-,false,0," },
    { "n;rt:;sz", "-,false,0," },
    { "n;rt:1;sz", "-,false,0," },
    { "n;ir;sz", "-,!IllegalStateException,0," },
    { "n;ac:;sz", "-,false,0," },
    { "n;acn;sz", "-,!NullPointerException,0," },
    { "n;acs;sz", "-,!IllegalArgumentException,0," },
    { "n;a:1;sz;ie;rc", "-,!IllegalStateException,0,true,0," },
    { "n;o:1;sz;ie;rc", "-,false,0,true,0," },
    { "n;an;sz", "-,!NullPointerException,0," },
    { "n;on;sz", "-,!NullPointerException,0," },
    { "n;ot:1:50;sz;rc", "-,false,0,0," },
    { "n;ot:1:0;sz", "-,false,0," },
    { "n;ot:1:-5;sz", "-,false,0," },
    { "n;ac:1,2;sz;it", "-,!IllegalStateException,0,~," },
    { "n;ac:1;sz", "-,!IllegalStateException,0," },
    { "n;pt:50;sz", "-,~,0," },
    { "n;pt:0;sz", "-,~,0," },
    { "n;pt:-5;sz", "-,~,0," },
    { "n;pp;it;sz", "-,~,~,0," },
    { "n;dt;sz;rc", "-,0,0,0," },
    { "n;dt:0;sz", "-,0,0," },
    { "n;dt:-1;sz", "-,0,0," },
    { "n;dt:9;sz", "-,0,0," },
    { "n;dtn;sz", "-,!NullPointerException,0," },
    { "n;dts;sz", "-,!IllegalArgumentException,0," },
    { "n;i;tf;sz;ie", "-,-,!InterruptedException,0,true," },
    { "n;i;pt:50;sz", "-,-,!InterruptedException,0," },
    { "n;i;pu:1;sz", "-,-,!InterruptedException,0," },
    { "n;i;ot:1:50;sz", "-,-,!InterruptedException,0," },
    { "n;i;p;sz", "-,-,~,0," },
    { "n;i;o:1;sz", "-,-,false,0," },
    { "n;i;a:1;sz", "-,-,!IllegalStateException,0," },
    { "n;i;sz;ie;rc", "-,-,0,true,0," },
    { "n:i;sz", "-,0," },
    { "n:i;rc", "-,0," },
    { "n;ir;ir;sz", "-,!IllegalStateException,!IllegalStateException,0," },
    { "n;ta;sz;it", "-,~,0,~," },
    { "n:f;ta;sz", "-,~,0," },
};

/**
 * Every row of the table above, asked of this queue in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.SynchronousQueue itself, so a row that
 * disagrees is a place where this queue and that one part company.
 */
TEST(SynchronousQueueTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_QUEUE_THAT_HOLDS_NOTHING) /
            sizeof(JAVA_ANSWERED_OF_A_QUEUE_THAT_HOLDS_NOTHING[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfAQueueThatHoldsNothing(
                JAVA_ANSWERED_OF_A_QUEUE_THAT_HOLDS_NOTHING[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_QUEUE_THAT_HOLDS_NOTHING[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_QUEUE_THAT_HOLDS_NOTHING[i].steps
                << " got: " << got.string()
                << " wanted: "
                << JAVA_ANSWERED_OF_A_QUEUE_THAT_HOLDS_NOTHING[i].answers;
    }
}


/**
 * Draining out without asking how many went: java hands that number back as
 * the answer of the call, while here it is an out argument a caller may leave
 * alone - and a caller that leaves it alone was not refused. Nothing is ever
 * held, so nothing is poured out either way. This used to be answered with
 * E_NULL_POINTER_EXCEPTION, which is not what java answers.
 */
TEST(SynchronousQueueTest, DrainingOutWithoutAskingHowManyWentIsNotRefused)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IList> sink;
    CArrayList::New(IID_IList, (IInterface**)&sink);
    AutoPtr<ICollection> into = ICollection::Probe(sink.Get());

    EXPECT_EQ(NOERROR, queue->DrainTo(into));

    Integer drained = -1;
    EXPECT_EQ(NOERROR, queue->DrainTo(into, 5, &drained));
    EXPECT_EQ(0, drained);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetSize(size));
    EXPECT_EQ(0, size);

    // Into itself, which java refuses.
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            queue->DrainTo(ICollection::Probe(queue.Get()), &drained));
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/**
 * The one that was putting in and had its wait ended by an interrupt leaves
 * nothing behind: what it brought is not there for a taker to be handed, and a
 * put and a take after it still meet each other as on any other day.
 *
 * This is the mirror of AnInterruptThatComesWhileItIsWaitingEndsTheWait, which
 * asks the same of a taker (an offer after it is answered false, because nobody
 * is waiting any more). Java's SynchronousQueue takes the node of an interrupted
 * waiter out of its list for the same reason: left in, it would be matched with
 * a later thread, which would be handed a value by a thread that has already
 * given up and gone.
 */
TEST(SynchronousQueueTest, APutterThatWasInterruptedLeavesNothingBehind)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    class Putter
        : public Thread
    {
    public:
        Putter(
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
            *mAnswered = mQueue->Put(NewIntegerObject(7));
            *mWaited = MillisSince(began);
            return NOERROR;
        }

    private:
        IBlockingQueue* mQueue;
        ECode* mAnswered;
        Long* mWaited;
    };

    ECode answered = NOERROR;
    Long waited = -1;
    AutoPtr<Putter> putter = new Putter(queue, &answered, &waited);
    putter->Constructor();
    ASSERT_EQ(NOERROR, putter->Start());

    // Waited on first, so that the interrupt lands on a thread that is already
    // in the call.
    Thread::Sleep(250, 0);
    ASSERT_EQ(NOERROR, putter->Interrupt());
    ASSERT_EQ(NOERROR, putter->Join(10000))
            << "the wait was ended by the interrupt and did not go on for ever";
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, answered);
    /**
     * Where the interrupt lands is not what is asked here: before the wait
     * begins or in the middle of it, both end it (the first is asked of by
     * AnInterruptThatCameAlreadyEndsTheWaitThatLetsIt), and nothing may be left
     * behind either way. Waiting a stretch of time and then interrupting is no
     * handshake: on a loaded machine the thread may not have got as far as its
     * call, which is what this test was first written wrong about.
     */
    EXPECT_LT(waited, 5000) << "it did not sit out the whole of the join";

    // What it brought is not there to be taken: a taker would be handed it by a
    // thread that has already given up.
    AutoPtr<IInterface> got = NewIntegerObject(-1);
    EXPECT_EQ(NOERROR, queue->Poll(50, Millis(), got));
    EXPECT_TRUE(nullptr == got.Get())
            << "the value of an interrupted putter is not handed to anybody";

    // And the place is free: a put and a take after it meet as usual.
    class Taker
        : public Thread
    {
    public:
        Taker(
            /* [in] */ IBlockingQueue* queue)
            : mQueue(queue)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> head;
            mAnswered = mQueue->Take(head);
            mGot = head;
            return NOERROR;
        }

        ECode mAnswered = NOERROR;
        AutoPtr<IInterface> mGot;

    private:
        IBlockingQueue* mQueue;
    };

    AutoPtr<Taker> taker = new Taker(queue);
    taker->Constructor();
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(100, 0);
    EXPECT_EQ(NOERROR, queue->Put(NewIntegerObject(9)));
    ASSERT_EQ(NOERROR, taker->Join(10000));
    EXPECT_EQ(NOERROR, taker->mAnswered);
    EXPECT_EQ(9, ValueOf(taker->mGot));
}

/**
 * An offer made with a stretch of time is answered as soon as somebody comes to
 * take, and nothing may be left waiting afterwards. This is java's
 * testOfferInExecutor put in this library's terms: there the offer runs in a
 * pool of its own and a second task takes, here the taker is a thread and the
 * offer is made from the test itself - what is asked is the same thing, that a
 * timed offer meets a waiter rather than waiting out its time.
 *
 * The offer carries a stretch of two seconds, so there is no handshake to get
 * wrong: if the taker has not arrived yet the offer simply waits for it, and if
 * it has, the offer is answered there and then.
 */
TEST(SynchronousQueueTest, AnOfferThatComesToAThreadTakingIsAnsweredAtOnce)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    // Nobody is taking: an offer with no time in it is answered no.
    Boolean changed = true;
    AutoPtr<IInterface> one = NewIntegerObject(1);
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Offer(one, &changed));
    EXPECT_FALSE(changed) << "there is nobody to hand it to";

    class Taker
        : public Thread
    {
    public:
        Taker(
            /* [in] */ IBlockingQueue* queue)
            : mQueue(queue)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> head;
            mAnswered = mQueue->Take(head);
            mGot = head;
            return NOERROR;
        }

        ECode mAnswered = NOERROR;
        AutoPtr<IInterface> mGot;

    private:
        IBlockingQueue* mQueue;
    };

    AutoPtr<Taker> taker = new Taker(queue);
    ASSERT_EQ(NOERROR, taker->Constructor());
    ASSERT_EQ(NOERROR, taker->Start());

    // The offer waits for the taker, and is answered as soon as one comes.
    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    AutoPtr<IInterface> seven = NewIntegerObject(7);
    EXPECT_EQ(NOERROR, queue->Offer(seven, 2000, Millis(), &changed));
    Long waited = MillisSince(began);
    EXPECT_TRUE(changed) << "the taker came, so it was handed over";
    EXPECT_LT(waited, 1500) << "and it did not sit out the whole stretch";

    ASSERT_EQ(NOERROR, taker->Join(10000));
    EXPECT_EQ(NOERROR, taker->mAnswered);
    EXPECT_EQ(7, ValueOf(taker->mGot));

    // Nothing was left behind, and the queue still holds nothing.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * The same from the other side: a poll made with a stretch of time is answered
 * as soon as somebody comes to hand one over (java's testPollInExecutor).
 */
TEST(SynchronousQueueTest, APollThatComesToAThreadHandingOverIsAnsweredAtOnce)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    // Nobody is handing anything over: a poll with no time in it is answered
    // with nothing.
    AutoPtr<IInterface> got = NewIntegerObject(-1);
    EXPECT_EQ(NOERROR, IQueue::Probe(queue)->Poll(got));
    EXPECT_TRUE(nullptr == got.Get()) << "there is nobody to take from";

    class Putter
        : public Thread
    {
    public:
        Putter(
            /* [in] */ IBlockingQueue* queue)
            : mQueue(queue)
        {}

        ECode Run() override
        {
            mAnswered = mQueue->Put(NewIntegerObject(9));
            return NOERROR;
        }

        ECode mAnswered = NOERROR;

    private:
        IBlockingQueue* mQueue;
    };

    AutoPtr<Putter> putter = new Putter(queue);
    ASSERT_EQ(NOERROR, putter->Constructor());
    ASSERT_EQ(NOERROR, putter->Start());

    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    AutoPtr<IInterface> taken;
    EXPECT_EQ(NOERROR, queue->Poll(2000, Millis(), taken));
    Long waited = MillisSince(began);
    ASSERT_TRUE(nullptr != taken.Get()) << "the putter came, so there was one to take";
    EXPECT_EQ(9, ValueOf(taken));
    EXPECT_LT(waited, 1500) << "and it did not sit out the whole stretch";

    ASSERT_EQ(NOERROR, putter->Join(10000));
    EXPECT_EQ(NOERROR, putter->mAnswered);
}

//---- B191: a hand that met its taker at the deadline was still a hand ----
//
// A taker that asks with a time and a hand that comes to meet it in the very
// moment the taker's time runs out: the hand wrote its thing into the taker's
// keeping and went away answered, and the taker came back from its wait,
// read that its time had run out, and returned without looking at what it
// had been handed. The thing stood in nobody's keeping. Many small rounds of
// hands and takers, each asked to have come out even.

namespace {

constexpr Integer B191_ROUNDS = 40;
constexpr Integer B191_SIDES = 3;
constexpr Integer B191_EACH = 10;

std::atomic<Long> sProduced191(0);
std::atomic<Long> sTaken191(0);
std::atomic<Long> sFailed191(0);

AutoPtr<IBlockingQueue> sQueue191;
AutoPtr<ITimeUnit> sMillis191;

class Hand191
    : public Thread
{
public:
    ECode Run() override
    {
        for (Integer i = 0; i < B191_EACH; i++) {
            AutoPtr<IInterface> thing = NewIntegerObject(i);
            ECode ec;
            if ((i % 2) == 0) {
                ec = sQueue191->Put(thing);
            }
            else {
                Boolean went = false;
                ec = sQueue191->Offer(thing, 100, sMillis191, &went);
                if (SUCCEEDED(ec) && !went) {
                    // Nobody came within the stretch: asked again, for the
                    // hand has nowhere else to put what it brought.
                    ec = sQueue191->Put(thing);
                }
            }
            if (FAILED(ec)) {
                sFailed191++;
                return ec;
            }
            sProduced191++;
        }
        return NOERROR;
    }
};

class Taker191
    : public Thread
{
public:
    ECode Run() override
    {
        const Long expected = (Long)B191_SIDES * B191_EACH;
        while (sTaken191.load() < expected) {
            AutoPtr<IInterface> head;
            ECode ec = sQueue191->Poll(2, sMillis191, head);
            if (FAILED(ec)) {
                sFailed191++;
                return ec;
            }
            if (nullptr == head.Get()) {
                continue;
            }
            sTaken191++;
        }
        return NOERROR;
    }
};

}  // namespace

TEST(SynchronousQueueTest, AHandThatMetItsTakerAtTheDeadlineWasStillAHand)
{
    sMillis191 = Millis();
    ASSERT_TRUE(nullptr != sMillis191.Get());

    for (Integer round = 0; round < B191_ROUNDS; round++) {
        sQueue191 = NewQueue((round % 2) == 0);
        ASSERT_TRUE(nullptr != sQueue191.Get());
        sProduced191 = 0;
        sTaken191 = 0;
        sFailed191 = 0;

        std::vector<AutoPtr<Thread>> all;
        for (Integer t = 0; t < B191_SIDES; t++) {
            AutoPtr<Hand191> one = new Hand191();
            ASSERT_EQ(NOERROR, one->Constructor());
            all.push_back(one);
        }
        for (Integer t = 0; t < B191_SIDES; t++) {
            AutoPtr<Taker191> one = new Taker191();
            ASSERT_EQ(NOERROR, one->Constructor());
            all.push_back(one);
        }
        for (AutoPtr<Thread>& one : all) {
            ASSERT_EQ(NOERROR, one->Start());
        }
        for (AutoPtr<Thread>& one : all) {
            ASSERT_EQ(NOERROR, one->Join(30000));
        }

        EXPECT_EQ(0L, sFailed191.load()) << "round " << round;
        EXPECT_EQ((Long)B191_SIDES * B191_EACH, sProduced191.load())
                << "round " << round << ": every hand went through";
        EXPECT_EQ(sProduced191.load(), sTaken191.load())
                << "round " << round << ": what the hands gave, the takers took";
    }
}
