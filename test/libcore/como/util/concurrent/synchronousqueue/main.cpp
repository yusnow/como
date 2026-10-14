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
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove());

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
        IBlockingQueue* mQueue;
        ITimeUnit* mMillis;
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
    EXPECT_GE(waited, 200) << "it did wait, and the interrupt ended it";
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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
