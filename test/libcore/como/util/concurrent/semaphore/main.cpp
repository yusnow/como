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

#include "como.util.concurrent.CSemaphore.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.ISemaphore.h"
#include "como.util.concurrent.ITimeUnit.h"
#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
#include <chrono>

using namespace como;
using como::core::Thread;
using como::util::concurrent::CSemaphore;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::ISemaphore;
using como::util::concurrent::ITimeUnit;
using como::util::concurrent::IID_ISemaphore;
using como::util::concurrent::IID_ITimeUnit;

//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       SemaphoreTest.java
//
// testConstructor, testConstructor2, testAcquire, testAttempt,
// testRelease, testAcquire_int, testAcquireUninterruptibly,
// testAcquireTimed, testDrainPermits, testHasQueuedThreads,
// testReducePermits, testFairSemaphore and the rest of that class.
//
// Those cases lean on Java machinery COMO does not carry - Interrupted
// exception plumbing, Thread.yield across a live thread pool, serialisation -
// so each is written here as the same question asked of this semaphore, with
// every wait given a stretch of time it may not go past so that a test that
// goes wrong answers instead of hanging.
//--------------------------------------------------------------------------

static AutoPtr<ISemaphore> NewSemaphore(
    /* [in] */ Integer permits)
{
    AutoPtr<ISemaphore> made;
    CSemaphore::New(permits, IID_ISemaphore, (IInterface**)&made);
    return made;
}

static AutoPtr<ISemaphore> NewFairSemaphore(
    /* [in] */ Integer permits)
{
    AutoPtr<ISemaphore> made;
    CSemaphore::New(permits, true, IID_ISemaphore, (IInterface**)&made);
    return made;
}

/** How a semaphore answers when it is made, and what it was made with. */
TEST(SemaphoreTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    {
        AutoPtr<ISemaphore> semaphore = NewSemaphore(3);
        ASSERT_NE(nullptr, semaphore.Get());

        Integer permits = -1;
        EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
        EXPECT_EQ(3, permits);

        Boolean fair = true;
        EXPECT_EQ(NOERROR, semaphore->IsFair(fair));
        EXPECT_FALSE(fair);

        Boolean waiting = true;
        EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
        EXPECT_FALSE(waiting);

        Integer length = -1;
        EXPECT_EQ(NOERROR, semaphore->GetQueueLength(length));
        EXPECT_EQ(0, length);
    }
    {
        AutoPtr<ISemaphore> fair = NewFairSemaphore(0);
        ASSERT_NE(nullptr, fair.Get());
        Boolean isFair = false;
        EXPECT_EQ(NOERROR, fair->IsFair(isFair));
        EXPECT_TRUE(isFair);
    }

    // Fewer than none is allowed, the way java.util.concurrent.Semaphore
    // allows it: such a semaphore owes a permit, and asking for one gets
    // nothing until somebody hands one in.
    AutoPtr<ISemaphore> owing = NewSemaphore(-1);
    ASSERT_NE(nullptr, owing.Get());
    Integer permits = -1;
    EXPECT_EQ(NOERROR, owing->AvailablePermits(permits));
    EXPECT_EQ(-1, permits);

    Boolean taken = true;
    EXPECT_EQ(NOERROR, owing->TryAcquire(&taken));
    EXPECT_FALSE(taken);

    // One handed in takes it to none, and one more to one going.
    EXPECT_EQ(NOERROR, owing->Release());
    EXPECT_EQ(NOERROR, owing->AvailablePermits(permits));
    EXPECT_EQ(0, permits);
    taken = true;
    EXPECT_EQ(NOERROR, owing->TryAcquire(&taken));
    EXPECT_FALSE(taken);

    EXPECT_EQ(NOERROR, owing->Release());
    EXPECT_EQ(NOERROR, owing->AvailablePermits(permits));
    EXPECT_EQ(1, permits);
    taken = false;
    EXPECT_EQ(NOERROR, owing->TryAcquire(&taken));
    EXPECT_TRUE(taken);
    EXPECT_EQ(NOERROR, owing->AvailablePermits(permits));
    EXPECT_EQ(0, permits);
}

/** Taking a permit and handing it back leaves the count where it began. */
TEST(SemaphoreTest, APermitTakenAndHandedBackLeavesTheCountWhereItBegan)
{
    AutoPtr<ISemaphore> semaphore = NewSemaphore(2);
    ASSERT_NE(nullptr, semaphore.Get());

    EXPECT_EQ(NOERROR, semaphore->Acquire());
    Integer permits = -1;
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(1, permits);

    EXPECT_EQ(NOERROR, semaphore->Release());
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(2, permits);

    // More than one at a time, and more than one handed back.
    EXPECT_EQ(NOERROR, semaphore->Acquire(2));
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(0, permits);

    EXPECT_EQ(NOERROR, semaphore->Release(2));
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(2, permits);

    // Taking none of them takes nothing, and handing none back hands nothing.
    EXPECT_EQ(NOERROR, semaphore->Acquire(0));
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(2, permits);
    EXPECT_EQ(NOERROR, semaphore->Release(0));
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(2, permits);

    // A number that is not positive is refused, whichever way it is asked.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, semaphore->Acquire(-1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, semaphore->Release(-1));
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(2, permits);
}

/** Asking without waiting takes nothing when there is nothing going. */
TEST(SemaphoreTest, AskingWithoutWaitingTakesNothingWhenNoneIsGoing)
{
    AutoPtr<ISemaphore> semaphore = NewSemaphore(1);
    ASSERT_NE(nullptr, semaphore.Get());

    Boolean taken = false;
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(&taken));
    EXPECT_TRUE(taken);

    taken = true;
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(&taken));
    EXPECT_FALSE(taken);

    Integer permits = -1;
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(0, permits);

    // More than are going is not taken either, and none of them are.
    taken = true;
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(2, &taken));
    EXPECT_FALSE(taken);
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(0, permits);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            semaphore->TryAcquire(-1, &taken));
}

/** Asking for no longer than a stretch of time. */
TEST(SemaphoreTest, AskingForNoLongerThanAStretchOfTime)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_NE(nullptr, millis.Get());

    AutoPtr<ISemaphore> semaphore = NewSemaphore(0);
    ASSERT_NE(nullptr, semaphore.Get());

    // Nothing is going, so the asking runs out of time; and it does so in
    // something like the time it was given, not at once and not never.
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    Boolean taken = true;
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(200, millis, &taken));
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_FALSE(taken);
    EXPECT_GE(waited, 150) << "given 200 ms";
    EXPECT_LT(waited, 5000) << "given 200 ms";

    // Nothing to count the time in is refused. A time that is not positive is
    // no error and no wait: it is asked once, there and then, which is what
    // java.util.concurrent.Semaphore does (a JDK answers false here, there
    // being nothing going).
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            semaphore->TryAcquire(1, nullptr, &taken));
    taken = true;
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(-1, millis, &taken));
    EXPECT_FALSE(taken);
    taken = true;
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(1, -1, millis, &taken));
    EXPECT_FALSE(taken);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            semaphore->TryAcquire(1, 1, nullptr, &taken));

    // A number of permits that is not positive is refused, whichever way it
    // is asked.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            semaphore->TryAcquire(-1, &taken));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            semaphore->TryAcquire(-1, 1, millis, &taken));

    // A permit that comes along while the asking waits is taken.
    AutoPtr<ISemaphore> one = NewSemaphore(1);
    ASSERT_NE(nullptr, one.Get());
    EXPECT_EQ(NOERROR, one->Acquire());

    class Giver
        : public Thread
    {
    public:
        Giver(
            /* [in] */ ISemaphore* semaphore)
            : mSemaphore(semaphore)
        {}

        ECode Run() override
        {
            Thread::Sleep(100, 0);
            mSemaphore->Release();
            return NOERROR;
        }

    private:
        ISemaphore* mSemaphore;
    };

    AutoPtr<Giver> giver = new Giver(one);
    giver->Constructor();
    ASSERT_EQ(NOERROR, giver->Start());

    taken = false;
    EXPECT_EQ(NOERROR, one->TryAcquire(5000, millis, &taken));
    EXPECT_TRUE(taken);
    EXPECT_EQ(NOERROR, giver->Join(10000));
}

/** Every permit that is going is taken away by DrainPermits. */
TEST(SemaphoreTest, EveryPermitThatIsGoingCanBeTakenAway)
{
    AutoPtr<ISemaphore> semaphore = NewSemaphore(5);
    ASSERT_NE(nullptr, semaphore.Get());

    Integer taken = -1;
    EXPECT_EQ(NOERROR, semaphore->DrainPermits(taken));
    EXPECT_EQ(5, taken);

    Integer permits = -1;
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(0, permits);

    // There is nothing left to drain.
    EXPECT_EQ(NOERROR, semaphore->DrainPermits(taken));
    EXPECT_EQ(0, taken);

    // Taking permits away for good leaves fewer to go round, and a number
    // that is not positive is refused.
    EXPECT_EQ(NOERROR, semaphore->Release(5));
    EXPECT_EQ(NOERROR, semaphore->ReducePermits(3));
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(2, permits);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            semaphore->ReducePermits(-1));
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(2, permits);
}

/** A thread that waits for a permit is counted, and stops being once it has one. */
TEST(SemaphoreTest, AThreadThatWaitsForAPermitIsCounted)
{
    AutoPtr<ISemaphore> semaphore = NewSemaphore(0);
    ASSERT_NE(nullptr, semaphore.Get());

    class Waiter
        : public Thread
    {
    public:
        Waiter(
            /* [in] */ ISemaphore* semaphore)
            : mSemaphore(semaphore)
        {}

        ECode Run() override
        {
            mSemaphore->Acquire();
            return NOERROR;
        }

    private:
        ISemaphore* mSemaphore;
    };

    AutoPtr<Waiter> waiter = new Waiter(semaphore);
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    // Given a moment to get as far as waiting, and asked again until it has.
    Boolean waiting = false;
    Integer length = 0;
    for (Integer i = 0; i < 200 && !waiting; i++) {
        EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
        if (!waiting) {
            Thread::Sleep(10, 0);
        }
    }
    EXPECT_TRUE(waiting);
    EXPECT_EQ(NOERROR, semaphore->GetQueueLength(length));
    EXPECT_EQ(1, length);

    EXPECT_EQ(NOERROR, semaphore->Release());

    // The permit handed in is taken by the thread that waits, which stops
    // being counted; given until that has happened, so that joining it does
    // not have to wait for a thread that has already gone.
    for (Integer i = 0; i < 300 && waiting; i++) {
        Thread::Sleep(10, 0);
        EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
    }
    ASSERT_EQ(NOERROR, waiter->Join(10000));

    EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
    EXPECT_FALSE(waiting);
    EXPECT_EQ(NOERROR, semaphore->GetQueueLength(length));
    EXPECT_EQ(0, length);
}

/** No more threads than there are permits get into the work at once. */
TEST(SemaphoreTest, NoMoreThreadsThanThereArePermitsGetInAtOnce)
{
    const Integer THREADS = 8;
    const Integer PERMITS = 3;

    // How many threads are inside is counted with an atomic: it is asked and
    // answered by more than one thread at a time, and a count that loses an
    // update says more threads are inside than really are.
    static std::atomic<Integer> sInside;
    static std::atomic<Integer> sMostInside;
    static ISemaphore* sGate;
    sInside = 0;
    sMostInside = 0;

    AutoPtr<ISemaphore> gate = NewSemaphore(PERMITS);
    ASSERT_NE(nullptr, gate.Get());
    sGate = gate;

    class Worker
        : public Thread
    {
    public:
        ECode Run() override
        {
            for (Integer round = 0; round < 40; round++) {
                sGate->Acquire();
                Integer seen = ++sInside;
                Integer most = sMostInside.load();
                while (seen > most && !sMostInside.compare_exchange_weak(most, seen)) {
                    // Another thread has been further in than this one has
                    // just been: theirs is the number to keep.
                }
                // Long enough inside that the threads really are inside at
                // the same time: this is the stretch the count is taken of.
                Thread::Sleep(1, 0);
                sInside--;
                sGate->Release();
            }
            return NOERROR;
        }
    };

    AutoPtr<Worker> workers[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        workers[i] = new Worker();
        workers[i]->Constructor();
        ASSERT_EQ(NOERROR, workers[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, workers[i]->Join(60000));
    }

    // Never more than the number of permits at once, and nobody left inside.
    EXPECT_LE(sMostInside, PERMITS);
    EXPECT_GT(sMostInside, 1) << "the threads really did run at the same time";
    EXPECT_EQ(0, sInside);

    Integer permits = -1;
    EXPECT_EQ(NOERROR, gate->AvailablePermits(permits));
    EXPECT_EQ(PERMITS, permits);
}

/**
 * A fair one hands out in the order they were asked for: what
 * java.util.concurrent.Semaphore calls being fair, and the one thing the
 * fair one is for.
 *
 * The threads are asked for one at a time, half a second apart, so that the
 * order they are queued in is not left to how they happen to be scheduled.
 */
TEST(SemaphoreTest, AFairOneLetsThemInInTheOrderTheyAsked)
{
    const Integer THREADS = 4;
    const Integer APART = 500;

    static ISemaphore* sGate;
    static Integer sServed;
    static Integer sOrder[THREADS];
    sServed = 0;
    for (Integer i = 0; i < THREADS; i++) {
        sOrder[i] = -1;
    }

    AutoPtr<ISemaphore> gate = NewFairSemaphore(1);
    ASSERT_NE(nullptr, gate.Get());
    sGate = gate;

    // Held by this thread until all of them are asking, so that what is being
    // asked of the semaphore really is a queue.
    EXPECT_EQ(NOERROR, gate->Acquire());

    class Worker
        : public Thread
    {
    public:
        Worker(
            /* [in] */ Integer which)
            : mWhich(which)
        {}

        ECode Run() override
        {
            Thread::Sleep(APART * (mWhich + 1), 0);
            sGate->Acquire();
            sOrder[sServed++] = mWhich;
            sGate->Release();
            return NOERROR;
        }

    private:
        Integer mWhich;
    };

    AutoPtr<Worker> workers[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        workers[i] = new Worker(i);
        workers[i]->Constructor();
        ASSERT_EQ(NOERROR, workers[i]->Start());
    }

    // Given until every one of them is asking.
    Boolean waiting = false;
    Integer length = 0;
    for (Integer i = 0; i < 500 && length < THREADS; i++) {
        Thread::Sleep(10, 0);
        EXPECT_EQ(NOERROR, gate->GetQueueLength(length));
    }
    EXPECT_EQ(THREADS, length);
    EXPECT_EQ(NOERROR, gate->HasQueuedThreads(waiting));
    EXPECT_TRUE(waiting);

    EXPECT_EQ(NOERROR, gate->Release());

    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, workers[i]->Join(30000));
    }

    for (Integer i = 0; i < THREADS; i++) {
        EXPECT_EQ(i, sOrder[i]) << "the order they were let in, thread " << i;
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
