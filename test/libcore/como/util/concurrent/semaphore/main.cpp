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
#include "como.core.IInteger.h"
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <string>

using namespace como;
using como::IObject;
using como::core::IInteger;
using como::core::IID_IThread;
using como::core::IThread;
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
            // The wait that may be ended, which is what java's own two cases
            // put in the queue (their InterruptedLockRunnable calls acquire()).
            mSemaphore->AcquireInterruptibly();
            return NOERROR;
        }

    private:
        ISemaphore* mSemaphore;
    };

    for (Integer fair = 0; fair < 2; fair++) {
        AutoPtr<ISemaphore> semaphore = (0 == fair)
                ? NewSemaphore(0) : NewFairSemaphore(0);
        ASSERT_TRUE(nullptr != semaphore.Get());

        Boolean waiting = true;
        Integer length = -1;
        EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
        EXPECT_FALSE(waiting) << "fair " << fair << ": nobody waits yet";
        EXPECT_EQ(NOERROR, semaphore->GetQueueLength(length));
        EXPECT_EQ(0, length) << "fair " << fair;

        AutoPtr<Waiter> first = new Waiter(semaphore);
        ASSERT_EQ(NOERROR, first->Constructor());
        ASSERT_EQ(NOERROR, first->Start());

        // Given a moment to get as far as waiting, and asked again until it has.
        for (Integer i = 0; i < 200 && !waiting; i++) {
            EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
            if (!waiting) {
                Thread::Sleep(10, 0);
            }
        }
        EXPECT_TRUE(waiting) << "fair " << fair;
        EXPECT_EQ(NOERROR, semaphore->GetQueueLength(length));
        EXPECT_EQ(1, length) << "fair " << fair;

        // A second one waits behind the first, and both are counted.
        AutoPtr<Waiter> second = new Waiter(semaphore);
        ASSERT_EQ(NOERROR, second->Constructor());
        ASSERT_EQ(NOERROR, second->Start());
        for (Integer i = 0; i < 200 && length < 2; i++) {
            Thread::Sleep(10, 0);
            EXPECT_EQ(NOERROR, semaphore->GetQueueLength(length));
        }
        EXPECT_EQ(2, length) << "fair " << fair << ": both are counted";

        // An interrupt takes one of them out of the count without a permit
        // going anywhere - java's testHasQueuedThreads and testGetQueueLength
        // ask exactly this, of a fair one and an unfair one alike.
        ASSERT_EQ(NOERROR, first->Interrupt());
        ASSERT_EQ(NOERROR, first->Join(10000));
        for (Integer i = 0; i < 200 && length > 1; i++) {
            Thread::Sleep(10, 0);
            EXPECT_EQ(NOERROR, semaphore->GetQueueLength(length));
        }
        EXPECT_EQ(1, length) << "fair " << fair << ": one left the count";
        EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
        EXPECT_TRUE(waiting) << "fair " << fair << ": one still waits";

        // What is handed back goes to the one that is left, and then nobody
        // waits; given until that has happened, so that joining it does not
        // have to wait for a thread that has already gone.
        EXPECT_EQ(NOERROR, semaphore->Release());
        ASSERT_EQ(NOERROR, second->Join(10000));

        for (Integer i = 0; i < 300 && waiting; i++) {
            Thread::Sleep(10, 0);
            EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
        }
        EXPECT_EQ(NOERROR, semaphore->HasQueuedThreads(waiting));
        EXPECT_FALSE(waiting) << "fair " << fair;
        EXPECT_EQ(NOERROR, semaphore->GetQueueLength(length));
        EXPECT_EQ(0, length) << "fair " << fair;
    }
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


//--------------------------------------------------------------------------
// What a JDK answered, asked of this one
//
// Every row of the table below was run on a JDK on this machine first
// (/home/xilong/hd8t/tmp/jprobe/Sem38.java -> sem38.txt): a row is a number of
// calls separated by ';', and what every one of them answered. '-' is a call
// that answers nothing, a name beginning with '!' is what java raised there.
//
//   n:P / f:P  make one holding P permits / a fair one holding P
//   a / a:N    Acquire / Acquire(N)        t / t:N  TryAcquire / TryAcquire(N)
//   w:N,MS     TryAcquire(N, MS milliseconds)
//   r / r:N    Release / Release(N)        dr       DrainPermits
//   rd:N       ReducePermits(N)
//   av / fa / q / ql
//              AvailablePermits / IsFair / HasQueuedThreads / GetQueueLength
//
// Android's own java/util/concurrent/Semaphore.java carries no
// "Android-changed" mark, so this machine's JDK stands in for it.
//--------------------------------------------------------------------------

/** What java raised there, in java's own words. */
static std::string RefusalOf(
    /* [in] */ ECode ec)
{
    if (como::E_ILLEGAL_ARGUMENT_EXCEPTION == ec) {
        return "IllegalArgumentException";
    }
    if (como::core::E_NULL_POINTER_EXCEPTION == ec) {
        return "NullPointerException";
    }
    if (como::core::E_INTERRUPTED_EXCEPTION == ec) {
        return "InterruptedException";
    }
    char asText[32];
    snprintf(asText, sizeof(asText), "0x%x", (unsigned)ec);
    return asText;
}

static void Append(
    /* [in,out] */ std::string& out,
    /* [in] */ ECode ec,
    /* [in] */ Integer value)
{
    if (NOERROR == ec) {
        out += std::to_string(value);
    }
    else {
        out += "!" + RefusalOf(ec);
    }
    out += ",";
}

static void AppendFlag(
    /* [in,out] */ std::string& out,
    /* [in] */ ECode ec,
    /* [in] */ Boolean value,
    /* [in] */ Boolean asked)
{
    if (NOERROR == ec) {
        out += asked ? (value ? "true" : "false") : "-";
    }
    else {
        out += "!" + RefusalOf(ec);
    }
    out += ",";
}

/** What this one answers to the same calls, in the same shape. */
static std::string AskAsTheTableDoes(
    /* [in] */ const char* spec)
{
    std::string out;
    AutoPtr<ISemaphore> at;
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&unit);
    std::string left(spec);

    while (!left.empty()) {
        std::string op = left;
        size_t stop = left.find(';');
        if (std::string::npos == stop) {
            left.clear();
        }
        else {
            op = left.substr(0, stop);
            left = left.substr(stop + 1);
        }

        Integer got = -1;
        Boolean flag = false;
        ECode ec = NOERROR;

        if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'n')) {
            ec = CSemaphore::New(atoi(op.c_str() + 2), IID_ISemaphore,
                    (IInterface**)&at);
            if (NOERROR == ec) {
                out += "-,";
            }
            else {
                Append(out, ec, 0);
            }
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'f')) {
            ec = CSemaphore::New(atoi(op.c_str() + 2), true, IID_ISemaphore,
                    (IInterface**)&at);
            if (NOERROR == ec) {
                out += "-,";
            }
            else {
                Append(out, ec, 0);
            }
        }
        else if (op == "a") {
            ec = at->Acquire();
            AppendFlag(out, ec, false, false);
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'a')) {
            ec = at->Acquire(atoi(op.c_str() + 2));
            AppendFlag(out, ec, false, false);
        }
        else if (op == "t") {
            flag = false;
            ec = at->TryAcquire(&flag);
            AppendFlag(out, ec, flag, true);
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 't')) {
            flag = false;
            ec = at->TryAcquire(atoi(op.c_str() + 2), &flag);
            AppendFlag(out, ec, flag, true);
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'w')) {
            size_t comma = op.find(',');
            Integer permits = atoi(op.c_str() + 2);
            Long ms = (std::string::npos == comma) ? 0
                    : atoll(op.c_str() + comma + 1);
            flag = false;
            ec = at->TryAcquire(permits, ms, unit, &flag);
            AppendFlag(out, ec, flag, true);
        }
        else if (op == "r") {
            ec = at->Release();
            AppendFlag(out, ec, false, false);
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'r')
                && (op[2] != 'd')) {
            ec = at->Release(atoi(op.c_str() + 2));
            AppendFlag(out, ec, false, false);
        }
        else if (op == "dr") {
            ec = at->DrainPermits(got);
            Append(out, ec, got);
        }
        else if ((op.length() > 3) && (op[2] == ':') && (op[1] == 'd')
                && (op[0] == 'r')) {
            ec = at->ReducePermits(atoi(op.c_str() + 3));
            AppendFlag(out, ec, false, false);
        }
        else if (op == "av") {
            ec = at->AvailablePermits(got);
            Append(out, ec, got);
        }
        else if (op == "fa") {
            flag = false;
            ec = at->IsFair(flag);
            AppendFlag(out, ec, flag, true);
        }
        else if (op == "q") {
            flag = true;
            ec = at->HasQueuedThreads(flag);
            AppendFlag(out, ec, flag, true);
        }
        else if (op == "ql") {
            ec = at->GetQueueLength(got);
            Append(out, ec, got);
        }
        else {
            out += "!UnknownOp,";
        }
    }
    return out;
}

/**
 * What java.util.concurrent.Semaphore answers to one call after another - how
 * many are going, what taking and handing back does, what asking without
 * waiting answers, and what a fair one is apart on - row for row. Every row was
 * asked of a JDK on this machine first.
 */
TEST(SemaphoreTest, WhatAJDKAnswersToCallAfterCall)
{
    struct Row
    {
        const char* spec;
        const char* answered;
    };

    static const Row ROWS[] = {
        { "n:0;av", "-,0," },
        { "n:0;fa", "-,false," },
        { "n:0;q", "-,false," },
        { "n:0;ql", "-,0," },
        { "n:1;av", "-,1," },
        { "n:1;fa", "-,false," },
        { "n:1;q", "-,false," },
        { "n:1;ql", "-,0," },
        { "n:3;av", "-,3," },
        { "n:3;fa", "-,false," },
        { "n:3;q", "-,false," },
        { "n:3;ql", "-,0," },
        { "n:-1;av", "-,-1," },
        { "n:-1;fa", "-,false," },
        { "n:-1;q", "-,false," },
        { "n:-1;ql", "-,0," },
        { "n:2147483647;av", "-,2147483647," },
        { "n:2147483647;fa", "-,false," },
        { "n:2147483647;q", "-,false," },
        { "n:2147483647;ql", "-,0," },
        { "f:0;av", "-,0," },
        { "f:0;fa", "-,true," },
        { "f:0;q", "-,false," },
        { "f:0;ql", "-,0," },
        { "f:1;av", "-,1," },
        { "f:1;fa", "-,true," },
        { "f:1;q", "-,false," },
        { "f:1;ql", "-,0," },
        { "f:3;av", "-,3," },
        { "f:3;fa", "-,true," },
        { "f:3;q", "-,false," },
        { "f:3;ql", "-,0," },
        { "n:1;a;av", "-,-,0," },
        { "n:1;a:1;av", "-,-,0," },
        { "n:2;a:2;av", "-,-,0," },
        { "n:1;a:0;av", "-,-,1," },
        { "n:0;a:0;av", "-,-,0," },
        { "n:3;a:2;av", "-,-,1," },
        { "n:3;a:2;a:1;av", "-,-,-,0," },
        { "n:1;t;av", "-,true,0," },
        { "n:1;t;t", "-,true,false," },
        { "n:0;t", "-,false," },
        { "n:0;t:0", "-,true," },
        { "n:1;t:0;av", "-,true,1," },
        { "n:2;t:3;av", "-,false,2," },
        { "n:3;t:3;av", "-,true,0," },
        { "n:3;t:2;t:1;t", "-,true,true,false," },
        { "n:1;t:2", "-,false," },
        { "n:-1;t", "-,false," },
        { "n:-1;t:0", "-,false," },
        { "n:1;a:-1", "-,!IllegalArgumentException," },
        { "n:1;t:-1", "-,!IllegalArgumentException," },
        { "n:0;r;av", "-,-,1," },
        { "n:0;r:5;av", "-,-,5," },
        { "n:0;r:0;av", "-,-,0," },
        { "n:0;r:-1;av", "-,!IllegalArgumentException,0," },
        { "n:-3;r:2;av", "-,-,-1," },
        { "n:2147483646;r:1;av", "-,-,2147483647," },
        { "n:2147483647;r:0;av", "-,-,2147483647," },
        { "n:0;rd:1;av", "-,-,-1," },
        { "n:1;rd:5;av", "-,-,-4," },
        { "n:1;rd:1;av", "-,-,0," },
        { "n:0;rd:0;av", "-,-,0," },
        { "n:0;rd:-1;av", "-,!IllegalArgumentException,0," },
        { "n:-1;rd:2147483647;av", "-,-,-2147483648," },
        { "n:3;dr;av", "-,3,0," },
        { "n:0;dr;av", "-,0,0," },
        { "n:-2;dr;av", "-,-2,0," },
        { "n:3;dr;dr", "-,3,0," },
        { "n:-2;dr;r:2;av", "-,-2,-,2," },
        { "n:1;w:1,0;av", "-,true,0," },
        { "n:0;w:1,0;av", "-,false,0," },
        { "n:0;w:0,0;av", "-,true,0," },
        { "n:2;w:3,0;av", "-,false,2," },
        { "n:0;w:1,50;av", "-,false,0," },
        { "n:0;w:0,1;av", "-,true,0," },
        { "n:1;w:1,50;w:1,0;av", "-,true,false,0," },
        { "n:0;w:-1,0", "-,!IllegalArgumentException," },
        { "n:0;w:1,-5", "-,false," },
        { "f:1;t;av", "-,true,0," },
        { "f:1;t;t", "-,true,false," },
        { "f:2;t;t;t", "-,true,true,false," },
        { "f:0;t", "-,false," },
        { "f:1;a;av", "-,-,0," },
        { "f:1;a:0;av", "-,-,1," },
        { "f:1;r;av", "-,-,2," },
        { "f:1;dr;av", "-,1,0," },
        { "f:1;rd:1;av", "-,-,0," },
        { "f:2;a:2;t", "-,-,false," },
    };

    for (const Row& row : ROWS) {
        EXPECT_EQ(std::string(row.answered), AskAsTheTableDoes(row.spec))
                << row.spec;
    }
}

/**
 * A count that would not fit either way is refused, and what is counted is left
 * alone. java.util.concurrent.Semaphore raises an Error there, which is a thing
 * this library has no answer of its own for: what it answers is the same
 * refusal it gives for any other number it will not take.
 */
TEST(SemaphoreTest, WhatIsRefusedWhenTheCountWouldNotFitEitherWay)
{
    // Handing in more than would fit.
    AutoPtr<ISemaphore> full = NewSemaphore(IInteger::MAX_VALUE);
    ASSERT_NE(nullptr, full.Get());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, full->Release());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, full->Release(1));
    Integer permits = -1;
    EXPECT_EQ(NOERROR, full->AvailablePermits(permits));
    EXPECT_EQ(IInteger::MAX_VALUE, permits) << "nothing was handed in";

    // Taking away more than there is to take from one that owes permits: what
    // is left has to stay a number of permits owed. It used to come out the
    // other side as a huge number going, which is no count at all.
    AutoPtr<ISemaphore> owing = NewSemaphore(-2);
    ASSERT_NE(nullptr, owing.Get());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            owing->ReducePermits(IInteger::MAX_VALUE));
    permits = 0;
    EXPECT_EQ(NOERROR, owing->AvailablePermits(permits));
    EXPECT_EQ(-2, permits) << "nothing was taken away";

    // One fewer owed, and the most that can be asked for still fits: it is only
    // what comes after that which does not.
    AutoPtr<ISemaphore> owingOne = NewSemaphore(-1);
    ASSERT_NE(nullptr, owingOne.Get());
    EXPECT_EQ(NOERROR, owingOne->ReducePermits(IInteger::MAX_VALUE));
    permits = 0;
    EXPECT_EQ(NOERROR, owingOne->AvailablePermits(permits));
    EXPECT_EQ(IInteger::MIN_VALUE, permits);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, owingOne->ReducePermits(1));
    permits = 0;
    EXPECT_EQ(NOERROR, owingOne->AvailablePermits(permits));
    EXPECT_EQ(IInteger::MIN_VALUE, permits) << "nothing was taken away";
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/**
 * An interrupt ends every way of waiting for a permit that may be ended: the
 * one that takes one, the one that takes several, and the two that wait no
 * longer than a stretch of time. Nothing is taken by a wait that was ended,
 * which is what java answers by raising InterruptedException out of acquire()
 * and out of both timed tryAcquire() calls (SemaphoreTest.java:
 * testInterruptible_acquire, testInterruptible_acquireN,
 * testInterruptible_tryAcquireTimed, testInterruptible_tryAcquireTimedN).
 */
TEST(SemaphoreTest, AnInterruptEndsEveryKindOfWaitThatMayBeEnded)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_TRUE(nullptr != millis.Get());

    class Waiting
        : public Thread
    {
    public:
        Waiting(
            /* [in] */ ISemaphore* semaphore,
            /* [in] */ ITimeUnit* unit,
            /* [in] */ Integer kind)
            : mSemaphore(semaphore)
            , mUnit(unit)
            , mKind(kind)
        {}

        ECode Run() override
        {
            // Nothing was taken unless the call says so: what is asked below
            // is that a wait ended by an interrupt takes nothing.
            Boolean taken = false;
            switch (mKind) {
                case 0:
                    mAnswered = mSemaphore->AcquireInterruptibly();
                    break;
                case 1:
                    mAnswered = mSemaphore->AcquireInterruptibly(2);
                    break;
                case 2:
                    mAnswered = mSemaphore->TryAcquire(5000, mUnit, &taken);
                    break;
                default:
                    mAnswered = mSemaphore->TryAcquire(2, 5000, mUnit, &taken);
                    break;
            }
            mTaken = taken;
            return NOERROR;
        }

        ECode mAnswered = NOERROR;
        Boolean mTaken = false;

    private:
        ISemaphore* mSemaphore;
        ITimeUnit* mUnit;
        Integer mKind;
    };

    // jsr166 runs each of these twice: once with the fair one and once with
    // the unfair one (testInterruptible_acquire and ..._acquire_fair, ...).
    for (Integer fair = 0; fair < 2; fair++) {
        for (Integer kind = 0; kind < 4; kind++) {
            AutoPtr<ISemaphore> semaphore = (0 == fair)
                    ? NewSemaphore(0) : NewFairSemaphore(0);
            ASSERT_TRUE(nullptr != semaphore.Get());

            AutoPtr<Waiting> waiting = new Waiting(semaphore, millis, kind);
            ASSERT_EQ(NOERROR, waiting->Constructor());
            ASSERT_EQ(NOERROR, waiting->Start());
            Thread::Sleep(200, 0);
            ASSERT_EQ(NOERROR, waiting->Interrupt());
            ASSERT_EQ(NOERROR, waiting->Join(10000))
                    << "fair " << fair << ", kind " << kind
                    << ": the wait was ended by the interrupt";
            EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, waiting->mAnswered)
                    << "fair " << fair << ", kind " << kind;
            EXPECT_FALSE(waiting->mTaken) << "fair " << fair << ", kind " << kind
                    << ": nothing was taken";

            Integer left = -1;
            EXPECT_EQ(NOERROR, semaphore->AvailablePermits(left));
            EXPECT_EQ(0, left) << "fair " << fair << ", kind " << kind
                    << ": no permit went away";
        }
    }
}

/**
 * The other side of the same question: the waits that may NOT be ended are not
 * ended by an interrupt - the thread waits on until a permit is going, and then
 * takes it, answering normally. java's acquireUninterruptibly() does the same
 * (SemaphoreTest.java: testUninterruptible_acquireUninterruptibly and ..._N).
 */
TEST(SemaphoreTest, AnInterruptDoesNotEndTheWaitThatMayNotBeEnded)
{

    for (Integer kind = 0; kind < 2; kind++) {
        AutoPtr<ISemaphore> semaphore = NewSemaphore(0);
        ASSERT_TRUE(nullptr != semaphore.Get());

        class Waiting
            : public Thread
        {
        public:
            Waiting(
                /* [in] */ ISemaphore* semaphore,
                /* [in] */ Integer kind)
                : mSemaphore(semaphore)
                , mKind(kind)
            {}

            ECode Run() override
            {
                mAnswered = (0 == mKind)
                        ? mSemaphore->Acquire()
                        : mSemaphore->Acquire(2);
                return NOERROR;
            }

            ECode mAnswered = NOERROR;

        private:
            ISemaphore* mSemaphore;
            Integer mKind;
        };

        AutoPtr<Waiting> waiting = new Waiting(semaphore, kind);
        ASSERT_EQ(NOERROR, waiting->Constructor());
        ASSERT_EQ(NOERROR, waiting->Start());
        ASSERT_EQ(NOERROR, waiting->Interrupt());

        /**
         * Still waiting: the interrupt did not end it. Being alive is what is
         * asked - NOT whether Join(200) answers a timeout: java's join(timeout)
         * answers nothing (it is void), and this library's Join(Long) answers
         * NOERROR whether the thread died or the time ran out, which is the same
         * thing. Reading a timeout out of Join is what this test first did
         * wrong, and it looked exactly like a bug in the semaphore.
         */
        Thread::Sleep(200, 0);
        Boolean alive = false;
        EXPECT_EQ(NOERROR, waiting->IsAlive(alive))
                << "kind " << kind;
        EXPECT_TRUE(alive) << "kind " << kind
                << ": an interrupt does not end this wait";

        // And now what it waited for comes.
        ASSERT_EQ(NOERROR, (0 == kind) ? semaphore->Release() : semaphore->Release(2));
        ASSERT_EQ(NOERROR, waiting->Join(10000));
        EXPECT_EQ(NOERROR, waiting->mAnswered)
                << "kind " << kind << ": it took what it waited for";

        Integer left = -1;
        EXPECT_EQ(NOERROR, semaphore->AvailablePermits(left));
        EXPECT_EQ(0, left) << "kind " << kind;
    }
}

/**
 * Every way of taking a permit, in one thread, one after another: what is taken
 * is not there for the next taking, a asking with no time in it is answered at
 * once, and an asking with a stretch of time in it waits out that stretch when
 * there is nothing - which is java.util.concurrent.Semaphore's tryAcquire, the
 * two forms that take several, and both timed forms
 * (SemaphoreTest.java: testReleaseAcquireSameThread_tryAcquire, ..._tryAcquireN,
 * ..._tryAcquireTimed, ..._tryAcquireTimedN, ..._acquireN,
 * ..._acquireUninterruptiblyN).
 */
TEST(SemaphoreTest, WhatIsTakenIsNotThereForTheNextTaking)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_TRUE(nullptr != millis.Get());

    AutoPtr<ISemaphore> semaphore = NewSemaphore(3);
    ASSERT_TRUE(nullptr != semaphore.Get());

    Boolean taken = false;
    Integer left = -1;
    auto since = [](std::chrono::steady_clock::time_point from) {
        return (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - from).count();
    };

    // Three are going: one, then two, and then none.
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(&taken));
    EXPECT_TRUE(taken);
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(2, &taken));
    EXPECT_TRUE(taken) << "two of the three were still going";
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(left));
    EXPECT_EQ(0, left);

    // None are going: asked once, answered no; asked with a stretch of time,
    // answered no once the stretch is over.
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(&taken));
    EXPECT_FALSE(taken);

    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(100, millis, &taken));
    Long waited = since(began);
    EXPECT_FALSE(taken);
    EXPECT_GE(waited, 80) << "the stretch of time was waited out";
    EXPECT_LT(waited, 1000);

    began = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, semaphore->TryAcquire(2, 60, millis, &taken));
    waited = since(began);
    EXPECT_FALSE(taken);
    EXPECT_GE(waited, 40) << "the stretch of time was waited out";
    EXPECT_LT(waited, 1000);

    // Hand three back: the two that take several get them, and the one that
    // takes one finds nothing.
    EXPECT_EQ(NOERROR, semaphore->Release(3));
    EXPECT_EQ(NOERROR, semaphore->Acquire(2));
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(left));
    EXPECT_EQ(1, left);
    EXPECT_EQ(NOERROR, semaphore->Acquire());
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(left));
    EXPECT_EQ(0, left);
}

/**
 * What one thread hands back is taken by threads waiting in every one of the
 * ways that may be waited in: the one that takes several, the one that may not
 * be interrupted, and both of the timed ones
 * (SemaphoreTest.java: testReleaseAcquireDifferentThreads_acquireN,
 * ..._acquireUninterruptiblyN, ..._tryAcquireTimed, ..._tryAcquireTimedN).
 */
TEST(SemaphoreTest, WhatOneThreadHandsBackIsTakenByEveryKindOfWaiter)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_TRUE(nullptr != millis.Get());

    class Waiting
        : public Thread
    {
    public:
        Waiting(
            /* [in] */ ISemaphore* semaphore,
            /* [in] */ ITimeUnit* unit,
            /* [in] */ Integer kind)
            : mSemaphore(semaphore)
            , mUnit(unit)
            , mKind(kind)
        {}

        ECode Run() override
        {
            Boolean taken = false;
            switch (mKind) {
                case 0:
                    mAnswered = mSemaphore->Acquire(2);
                    taken = true;
                    break;
                case 1:
                    mAnswered = mSemaphore->Acquire();
                    taken = true;
                    break;
                case 2:
                    mAnswered = mSemaphore->TryAcquire(5000, mUnit, &taken);
                    break;
                default:
                    mAnswered = mSemaphore->TryAcquire(1, 5000, mUnit, &taken);
                    break;
            }
            mTaken = taken;
            return NOERROR;
        }

        ECode mAnswered = NOERROR;
        Boolean mTaken = false;

    private:
        ISemaphore* mSemaphore;
        ITimeUnit* mUnit;
        Integer mKind;
    };

    // Four waiters of four kinds, woken all at once, on the fair one and on
    // the unfair one (testReleaseAcquireDifferentThreads_* and ..._fair).
    for (Integer fair = 0; fair < 2; fair++) {
        AutoPtr<ISemaphore> semaphore = (0 == fair)
                ? NewSemaphore(0) : NewFairSemaphore(0);
        ASSERT_TRUE(nullptr != semaphore.Get());

        const Integer KINDS = 4;
        AutoPtr<Waiting> waiters[KINDS];
        for (Integer kind = 0; kind < KINDS; kind++) {
            waiters[kind] = new Waiting(semaphore, millis, kind);
            ASSERT_EQ(NOERROR, waiters[kind]->Constructor());
            ASSERT_EQ(NOERROR, waiters[kind]->Start());
        }
        Thread::Sleep(300, 0);

        // Two for the one that takes several, and one for each of the other three.
        EXPECT_EQ(NOERROR, semaphore->Release(5));

        for (Integer kind = 0; kind < KINDS; kind++) {
            ASSERT_EQ(NOERROR, waiters[kind]->Join(10000))
                    << "fair " << fair << ", kind " << kind << " was woken";
            EXPECT_EQ(NOERROR, waiters[kind]->mAnswered)
                    << "fair " << fair << ", kind " << kind;
            EXPECT_TRUE(waiters[kind]->mTaken) << "fair " << fair << ", kind " << kind
                    << ": it took what it waited for";
        }

        Integer left = -1;
        EXPECT_EQ(NOERROR, semaphore->AvailablePermits(left));
        EXPECT_EQ(0, left) << "fair " << fair
                << ": everything that was handed back was taken";
    }
}

/**
 * An interrupt that is standing when the call is made ends a wait that may be
 * ended before it begins - even when there are permits to be had, and even
 * when the call was not going to wait at all. java asks about the interrupt
 * before it looks at how many permits are going (AQS.acquireSharedInterruptibly
 * and tryAcquireSharedNanos), for the fair one and the unfair one alike
 * (SemaphoreTest.java: testInterruptible_acquire, ..._acquireN,
 * ..._tryAcquireTimed, ..._tryAcquireTimedN and their _fair halves). The wait
 * that may not be ended takes the permit and answers normally.
 */
TEST(SemaphoreTest, AnInterruptThatIsStandingEndsItBeforeItBegins)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_TRUE(nullptr != millis.Get());

    for (Integer fair = 0; fair < 2; fair++) {
        for (Integer kind = 0; kind < 5; kind++) {
            AutoPtr<ISemaphore> semaphore = (0 == fair)
                    ? NewSemaphore(3) : NewFairSemaphore(3);
            ASSERT_TRUE(nullptr != semaphore.Get());

            class Standing
                : public Thread
            {
            public:
                Standing(
                    /* [in] */ ISemaphore* semaphore,
                    /* [in] */ ITimeUnit* unit,
                    /* [in] */ Integer kind)
                    : mSemaphore(semaphore)
                    , mUnit(unit)
                    , mKind(kind) {}

                ECode Run() override
                {
                    // Standing before the call, not during it.
                    Interrupt();
                    Boolean taken = false;
                    switch (mKind) {
                        case 0:
                            mAnswered = mSemaphore->AcquireInterruptibly();
                            break;
                        case 1:
                            mAnswered = mSemaphore->AcquireInterruptibly(2);
                            break;
                        case 2:
                            mAnswered = mSemaphore->TryAcquire(5000, mUnit, &taken);
                            break;
                        case 3:
                            mAnswered = mSemaphore->TryAcquire(2, 5000, mUnit, &taken);
                            break;
                        default:
                            mAnswered = mSemaphore->TryAcquire(0, mUnit, &taken);
                            break;
                    }
                    mTaken = taken;
                    return NOERROR;
                }

                ECode mAnswered = NOERROR;
                Boolean mTaken = false;

            private:
                ISemaphore* mSemaphore;
                ITimeUnit* mUnit;
                Integer mKind;
            };

            AutoPtr<Standing> thread = new Standing(semaphore, millis, kind);
            ASSERT_EQ(NOERROR, thread->Constructor());
            ASSERT_EQ(NOERROR, thread->Start());
            ASSERT_EQ(NOERROR, thread->Join(10000))
                    << "fair " << fair << ", kind " << kind
                    << ": an interrupt standing before the call does not make it wait";
            EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, thread->mAnswered)
                    << "fair " << fair << ", kind " << kind;
            EXPECT_FALSE(thread->mTaken) << "fair " << fair << ", kind " << kind;

            Integer left = -1;
            EXPECT_EQ(NOERROR, semaphore->AvailablePermits(left));
            EXPECT_EQ(3, left) << "fair " << fair << ", kind " << kind
                    << ": no permit went away";
        }
    }

    // The wait that may not be ended takes what is going, interrupt standing.
    AutoPtr<ISemaphore> semaphore = NewSemaphore(3);
    ASSERT_TRUE(nullptr != semaphore.Get());

    class NotEndable
        : public Thread
    {
    public:
        NotEndable(
            /* [in] */ ISemaphore* semaphore)
            : mSemaphore(semaphore) {}

        ECode Run() override
        {
            Interrupt();
            mAnswered = mSemaphore->Acquire();
            return NOERROR;
        }

        ECode mAnswered = NOERROR;

    private:
        ISemaphore* mSemaphore;
    };

    AutoPtr<NotEndable> thread = new NotEndable(semaphore);
    ASSERT_EQ(NOERROR, thread->Constructor());
    ASSERT_EQ(NOERROR, thread->Start());
    ASSERT_EQ(NOERROR, thread->Join(10000));
    EXPECT_EQ(NOERROR, thread->mAnswered) << "it takes what is going";

    Integer left = -1;
    EXPECT_EQ(NOERROR, semaphore->AvailablePermits(left));
    EXPECT_EQ(2, left);
}

//--------------------------------------------------------------------------
// The two places where java's fairness rules are more than "first come first
// served", carried over from jsr166's SemaphoreTest.testFairLocksFifo:
//
//   * an untimed tryAcquire does not honour fairness - the javadoc of Semaphore
//     says so in as many words ("Note that untimed tryAcquire() invocations do
//     not honor fairness settings"), and jsr166 asks for it;
//   * a timed ask of no time at all *does* honour it, and an ask that fails
//     must not take the turn of a thread that is waiting.
//
// Every wait here is given a stretch of time it may not go past, so that a
// semaphore that has lost its bookkeeping answers instead of hanging.
//--------------------------------------------------------------------------

namespace {

/** Asks for permits and remembers that it got them. */
class Taker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        mGot = false;
        mOutcome = mSemaphore->Acquire(mPermits);
        mGot = (NOERROR == mOutcome);
        return NOERROR;
    }

    AutoPtr<ISemaphore> mSemaphore;
    Integer mPermits = 0;
    ECode mOutcome = NOERROR;
    std::atomic<Boolean> mGot{false};
};

COMO_INTERFACE_IMPL_1(Taker, Thread, IThread);

/** Waits until the given thread is counted as waiting, or gives up. */
Boolean WaitUntilQueued(ISemaphore* semaphore, Integer wanted)
{
    for (Integer i = 0;  i < 500;  i++) {
        Integer length = -1;
        if (FAILED(semaphore->GetQueueLength(length))) {
            return false;
        }
        if (length == wanted) {
            return true;
        }
        Thread::Sleep(10, 0);
    }
    return false;
}

} // anonymous namespace

TEST(SemaphoreTest, AFairOneLetsAnUntimedAskInAheadOfAWaiter)
{
    AutoPtr<ISemaphore> semaphore = NewFairSemaphore(1);
    ASSERT_TRUE(semaphore != nullptr);

    // A thread that needs three: one is going, so it waits.
    AutoPtr<Taker> three = new Taker();
    ASSERT_EQ(NOERROR, three->Constructor());
    three->mSemaphore = semaphore;
    three->mPermits = 3;
    ASSERT_EQ(NOERROR, three->Start());
    ASSERT_TRUE(WaitUntilQueued(semaphore, 1)) << "the one that needs three never queued";

    // An ask that does not wait takes what is going, waiter or no waiter:
    // java's own words are that untimed tryAcquire does not honour fairness.
    Boolean taken = false;
    ASSERT_EQ(NOERROR, semaphore->TryAcquire(&taken));
    EXPECT_TRUE(taken) << "the untimed ask did not take the permit that was going";
    Integer permits = -1;
    ASSERT_EQ(NOERROR, semaphore->AvailablePermits(permits));
    EXPECT_EQ(0, permits);

    // The waiter is still waiting, and three handed back let it in.
    ASSERT_EQ(NOERROR, semaphore->Release(3));
    ASSERT_EQ(NOERROR, three->Join(20000));
    EXPECT_TRUE(three->mGot.load()) << "the waiter never got its three";
}

TEST(SemaphoreTest, AFairOneKeepsTheTurnOfAWaiterThroughAnAskThatFails)
{
    AutoPtr<ISemaphore> semaphore = NewFairSemaphore(1);
    ASSERT_TRUE(semaphore != nullptr);

    AutoPtr<Taker> three = new Taker();
    ASSERT_EQ(NOERROR, three->Constructor());
    three->mSemaphore = semaphore;
    three->mPermits = 3;
    ASSERT_EQ(NOERROR, three->Start());
    ASSERT_TRUE(WaitUntilQueued(semaphore, 1)) << "the one that needs three never queued";

    // An ask of no time that cannot be met: two are not going. It is refused,
    // and it must not take the turn of the thread that waits - the turn is
    // what the fair ones keep for each other.
    AutoPtr<ITimeUnit> millis;
    ASSERT_EQ(NOERROR, CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
                                      (IInterface**)&millis));
    Boolean taken = true;
    ASSERT_EQ(NOERROR, semaphore->TryAcquire(2, 0, millis, &taken));
    EXPECT_FALSE(taken);

    // Three handed back have to reach the waiter that was there first.
    ASSERT_EQ(NOERROR, semaphore->Release(2));
    ASSERT_EQ(NOERROR, three->Join(20000));
    EXPECT_TRUE(three->mGot.load()) << "the waiter lost its turn to an ask that failed";
}

// jsr166's testToString: what is written of a semaphore carries how many
// permits are going, and a semaphore that owes permits says so with a negative
// count.
TEST(SemaphoreTest, WhatIsWrittenOfOneIsHowManyPermitsAreGoing)
{
    for (Integer fair = 0;  fair < 2;  fair++) {
        AutoPtr<ISemaphore> semaphore = (0 == fair)
                ? NewSemaphore(0) : NewFairSemaphore(0);
        ASSERT_TRUE(semaphore != nullptr);

        String written;
        ASSERT_EQ(NOERROR, IObject::Probe(semaphore)->ToString(written));
        EXPECT_NE(std::string::npos, std::string(written.string()).find("Permits = 0"))
                << "fair " << fair << ": " << written.string();

        ASSERT_EQ(NOERROR, semaphore->Release());
        ASSERT_EQ(NOERROR, IObject::Probe(semaphore)->ToString(written));
        EXPECT_NE(std::string::npos, std::string(written.string()).find("Permits = 1"))
                << "fair " << fair << ": " << written.string();

        ASSERT_EQ(NOERROR, semaphore->Release(2));
        ASSERT_EQ(NOERROR, IObject::Probe(semaphore)->ToString(written));
        EXPECT_NE(std::string::npos, std::string(written.string()).find("Permits = 3"))
                << "fair " << fair << ": " << written.string();

        // A semaphore that owes permits writes a negative count.
        ASSERT_EQ(NOERROR, semaphore->ReducePermits(5));
        ASSERT_EQ(NOERROR, IObject::Probe(semaphore)->ToString(written));
        EXPECT_NE(std::string::npos, std::string(written.string()).find("Permits = -2"))
                << "fair " << fair << ": " << written.string();
    }
}
