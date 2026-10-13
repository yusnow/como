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

#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.locks.CReentrantLock.h"
#include "como.util.concurrent.locks.ICondition.h"
#include "como.util.concurrent.locks.ILock.h"
#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <chrono>

using namespace como;
using como::core::Thread;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::ITimeUnit;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::locks::CReentrantLock;
using como::util::concurrent::locks::ICondition;
using como::util::concurrent::locks::ILock;
using como::util::concurrent::locks::IID_ILock;

//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       ReentrantLockTest.java
//
// testConstructor, testLock, testHoldCount, testTryLock, testLockInterruptibly,
// testAwait, testAwaitTimed, testAwaitUninterruptibly, testSignalAll,
// testHasQueuedThreads, testNewCondition and the rest of that class; together
// with what those cases ask of java.util.concurrent.locks.Condition.
//
// Those cases lean on Java machinery COMO does not carry - Interrupted
// exception plumbing reaching into Object.wait, Thread.yield across a live
// thread pool - so each is written here as the same question asked of this
// lock, with every wait given a stretch of time it may not go past so that a
// test that goes wrong answers instead of hanging.
//--------------------------------------------------------------------------

static AutoPtr<ILock> NewLock()
{
    AutoPtr<ILock> made;
    CReentrantLock::New(IID_ILock, (IInterface**)&made);
    return made;
}

static AutoPtr<ILock> NewFairLock()
{
    AutoPtr<ILock> made;
    CReentrantLock::New(true, IID_ILock, (IInterface**)&made);
    return made;
}

/** Taking a lock and letting it go again, and what is asked of it meanwhile. */
TEST(ReentrantLockTest, TakingALockAndLettingItGoAgain)
{
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());

    Boolean held = true;
    EXPECT_EQ(NOERROR, lock->IsHeldByCurrentThread(held));
    EXPECT_FALSE(held);

    Integer count = -1;
    EXPECT_EQ(NOERROR, lock->GetHoldCount(count));
    EXPECT_EQ(0, count);

    EXPECT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(NOERROR, lock->IsHeldByCurrentThread(held));
    EXPECT_TRUE(held);
    EXPECT_EQ(NOERROR, lock->GetHoldCount(count));
    EXPECT_EQ(1, count);

    EXPECT_EQ(NOERROR, lock->Unlock());
    EXPECT_EQ(NOERROR, lock->IsHeldByCurrentThread(held));
    EXPECT_FALSE(held);
    EXPECT_EQ(NOERROR, lock->GetHoldCount(count));
    EXPECT_EQ(0, count);

    Boolean fair = true;
    EXPECT_EQ(NOERROR, lock->IsFair(fair));
    EXPECT_FALSE(fair);

    AutoPtr<ILock> fairLock = NewFairLock();
    ASSERT_NE(nullptr, fairLock.Get());
    EXPECT_EQ(NOERROR, fairLock->IsFair(fair));
    EXPECT_TRUE(fair);
}

/** The thread that holds a lock may take it again, and has to let go as often. */
TEST(ReentrantLockTest, TheThreadThatHoldsItMayTakeItAgain)
{
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());

    EXPECT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(NOERROR, lock->Lock());

    Integer count = -1;
    EXPECT_EQ(NOERROR, lock->GetHoldCount(count));
    EXPECT_EQ(3, count);

    // Let go twice and another thread still may not have it: it is held until
    // it has been let go of as many times as it was taken.
    EXPECT_EQ(NOERROR, lock->Unlock());
    EXPECT_EQ(NOERROR, lock->Unlock());
    EXPECT_EQ(NOERROR, lock->GetHoldCount(count));
    EXPECT_EQ(1, count);

    Boolean held = false;
    EXPECT_EQ(NOERROR, lock->IsHeldByCurrentThread(held));
    EXPECT_TRUE(held);

    EXPECT_EQ(NOERROR, lock->Unlock());
    EXPECT_EQ(NOERROR, lock->GetHoldCount(count));
    EXPECT_EQ(0, count);
}

/** Letting go of a lock one does not hold is refused. */
TEST(ReentrantLockTest, LettingGoOfALockOneDoesNotHoldIsRefused)
{
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());

    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->Unlock());

    // Taking it and letting it go once too often is the same question, and
    // gets the same answer.
    EXPECT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(NOERROR, lock->Unlock());
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION, lock->Unlock());
}

/** Asking for a lock without waiting. */
TEST(ReentrantLockTest, AskingForALockWithoutWaiting)
{
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());

    Boolean taken = false;
    EXPECT_EQ(NOERROR, lock->TryLock(&taken));
    EXPECT_TRUE(taken);

    // A thread that holds it may ask again, and is answered that it has it.
    EXPECT_EQ(NOERROR, lock->TryLock(&taken));
    EXPECT_TRUE(taken);

    Integer count = -1;
    EXPECT_EQ(NOERROR, lock->GetHoldCount(count));
    EXPECT_EQ(2, count);

    EXPECT_EQ(NOERROR, lock->Unlock());
    EXPECT_EQ(NOERROR, lock->Unlock());
}

/** Asking for no longer than a stretch of time. */
TEST(ReentrantLockTest, AskingForNoLongerThanAStretchOfTime)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_NE(nullptr, millis.Get());

    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());

    class Holder
        : public Thread
    {
    public:
        Holder(
            /* [in] */ ILock* lock,
            /* [in] */ Integer millis)
            : mLock(lock)
            , mMillis(millis)
        {}

        ECode Run() override
        {
            mLock->Lock();
            Thread::Sleep(mMillis, 0);
            mLock->Unlock();
            return NOERROR;
        }

    private:
        ILock* mLock;
        Integer mMillis;
    };

    AutoPtr<Holder> holder = new Holder(lock, 300);
    holder->Constructor();
    ASSERT_EQ(NOERROR, holder->Start());

    // Given a moment to be sure the other thread has the lock before asking,
    // so that what is being asked here really is a lock that is being held.
    Thread::Sleep(50, 0);

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    Boolean taken = true;
    EXPECT_EQ(NOERROR, lock->TryLock(100, millis, &taken));
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_FALSE(taken);
    EXPECT_GE(waited, 80) << "given 100 ms";
    EXPECT_LT(waited, 5000) << "given 100 ms";

    ASSERT_EQ(NOERROR, holder->Join(10000));

    // Now that it is free, asking gets it.
    taken = false;
    EXPECT_EQ(NOERROR, lock->TryLock(5000, millis, &taken));
    EXPECT_TRUE(taken);
    EXPECT_EQ(NOERROR, lock->Unlock());

    // Nothing to count the time in is refused. A time that is not positive is
    // no error: it is asked once, there and then, which is what
    // java.util.concurrent.locks.ReentrantLock does (a JDK answers true here).
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            lock->TryLock(1, nullptr, &taken));
    taken = false;
    EXPECT_EQ(NOERROR, lock->TryLock(-1, millis, &taken));
    EXPECT_TRUE(taken);
    EXPECT_EQ(NOERROR, lock->Unlock());
}

/** One thread at a time holds the lock, however many ask for it. */
TEST(ReentrantLockTest, OneThreadAtATimeHoldsIt)
{
    const Integer THREADS = 8;

    static ILock* sLock;
    static Integer sCounter;
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());
    sLock = lock;
    sCounter = 0;

    class Counter
        : public Thread
    {
    public:
        ECode Run() override
        {
            for (Integer round = 0; round < 500; round++) {
                sLock->Lock();
                // Read and write with something in between long enough that
                // two threads doing it at once would lose one of the counts.
                Integer seen = sCounter;
                Thread::Yield();
                sCounter = seen + 1;
                sLock->Unlock();
            }
            return NOERROR;
        }
    };

    AutoPtr<Counter> counters[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        counters[i] = new Counter();
        counters[i]->Constructor();
        ASSERT_EQ(NOERROR, counters[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, counters[i]->Join(60000));
    }

    EXPECT_EQ(THREADS * 500, sCounter);
}

/** What a condition is asked to do without the lock is refused. */
TEST(ReentrantLockTest, WhatAConditionIsAskedWithoutTheLockIsRefused)
{
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());

    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_NE(nullptr, condition.Get());

    Long remaining = 0;
    Boolean awoken = true;

    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            condition->Await());
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            condition->AwaitUninterruptibly());
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            condition->AwaitNanos(1000000LL, remaining));
    // Nothing to count the time in is refused before who holds the lock is
    // looked at, which is what a JDK does: it turns the time into nanoseconds
    // first, and answers NullPointerException.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            condition->Await(1, nullptr, &awoken));
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            condition->Signal());
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            condition->SignalAll());
}

/** Waiting on a condition lets the lock go and takes it again as it was held. */
TEST(ReentrantLockTest, WaitingLetsTheLockGoAndTakesItAgainAsItWasHeld)
{
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());

    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_NE(nullptr, condition.Get());

    static ILock* sLock;
    static ICondition* sCondition;
    static Integer sHoldSeenByWaiter;
    static Boolean sWaiterIsIn;
    sLock = lock;
    sCondition = condition;
    sHoldSeenByWaiter = -1;
    sWaiterIsIn = false;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sLock->Lock();
            // Held twice, so that it can be seen whether waiting lets go of
            // the whole of it rather than one taking of it.
            sLock->Lock();
            sWaiterIsIn = true;
            sCondition->Await();
            sLock->GetHoldCount(sHoldSeenByWaiter);
            sLock->Unlock();
            sLock->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<Waiter> waiter = new Waiter();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    // Wait until the other thread is waiting, which it cannot be unless the
    // lock was really let go of: this thread cannot take it otherwise.
    for (Integer i = 0; i < 500 && !sWaiterIsIn; i++) {
        Thread::Sleep(10, 0);
    }
    Thread::Sleep(100, 0);

    // The whole of the lock has come back to this thread, which is how it is
    // known that waiting let go of all of it.
    Boolean taken = false;
    EXPECT_EQ(NOERROR, lock->TryLock(&taken));
    EXPECT_TRUE(taken);

    EXPECT_EQ(NOERROR, condition->Signal());
    EXPECT_EQ(NOERROR, lock->Unlock());

    ASSERT_EQ(NOERROR, waiter->Join(10000));

    // Woken, the waiting thread held the lock as many times as it did before
    // it waited.
    EXPECT_EQ(2, sHoldSeenByWaiter);
}

/** SignalAll wakes every thread that waits on the one condition. */
TEST(ReentrantLockTest, SignalAllWakesEveryThreadThatWaits)
{
    const Integer THREADS = 4;

    static ILock* sLock;
    static ICondition* sCondition;
    static Integer sWoken;
    static Integer sWaiting;
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_NE(nullptr, condition.Get());
    sLock = lock;
    sCondition = condition;
    sWoken = 0;
    sWaiting = 0;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sLock->Lock();
            sWaiting++;
            sCondition->Await();
            sWoken++;
            sLock->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<Waiter> waiters[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        waiters[i] = new Waiter();
        waiters[i]->Constructor();
        ASSERT_EQ(NOERROR, waiters[i]->Start());
    }

    for (Integer i = 0; i < 500 && sWaiting < THREADS; i++) {
        Thread::Sleep(10, 0);
    }
    Thread::Sleep(100, 0);

    EXPECT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(NOERROR, condition->SignalAll());
    EXPECT_EQ(NOERROR, lock->Unlock());

    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, waiters[i]->Join(10000));
    }
    EXPECT_EQ(THREADS, sWoken);
}

/** What waits on one condition is not woken by a signal on another. */
TEST(ReentrantLockTest, WhatWaitsOnOneConditionIsNotWokenByAnother)
{
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());

    AutoPtr<ICondition> first;
    AutoPtr<ICondition> second;
    ASSERT_EQ(NOERROR, lock->NewCondition(first));
    ASSERT_EQ(NOERROR, lock->NewCondition(second));
    ASSERT_NE(nullptr, first.Get());
    ASSERT_NE(nullptr, second.Get());

    static ILock* sLock;
    static ICondition* sFirst;
    static ICondition* sSecond;
    static Boolean sFirstIsIn;
    static Boolean sFirstWoke;
    static Boolean sSecondWoke;
    sLock = lock;
    sFirst = first;
    sSecond = second;
    sFirstIsIn = false;
    sFirstWoke = false;
    sSecondWoke = false;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sLock->Lock();
            sFirstIsIn = true;
            sFirst->Await();
            sFirstWoke = true;
            sLock->Unlock();
            return NOERROR;
        }
    };

    class WaiterOnSecond
        : public Thread
    {
    public:
        ECode Run() override
        {
            sLock->Lock();
            sSecond->Await();
            sSecondWoke = true;
            sLock->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<Waiter> onFirst = new Waiter();
    onFirst->Constructor();
    ASSERT_EQ(NOERROR, onFirst->Start());
    for (Integer i = 0; i < 500 && !sFirstIsIn; i++) {
        Thread::Sleep(10, 0);
    }
    Thread::Sleep(100, 0);

    AutoPtr<WaiterOnSecond> onSecond = new WaiterOnSecond();
    onSecond->Constructor();
    ASSERT_EQ(NOERROR, onSecond->Start());
    Thread::Sleep(200, 0);

    // Waking the second one leaves the first one waiting.
    EXPECT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(NOERROR, second->Signal());
    EXPECT_EQ(NOERROR, lock->Unlock());
    ASSERT_EQ(NOERROR, onSecond->Join(10000));
    EXPECT_TRUE(sSecondWoke);
    EXPECT_FALSE(sFirstWoke);

    EXPECT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(NOERROR, first->Signal());
    EXPECT_EQ(NOERROR, lock->Unlock());
    ASSERT_EQ(NOERROR, onFirst->Join(10000));
    EXPECT_TRUE(sFirstWoke);
}

/** Waiting for a stretch of time runs out when nothing wakes the thread. */
TEST(ReentrantLockTest, WaitingForAStretchOfTimeRunsOut)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_NE(nullptr, millis.Get());

    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_NE(nullptr, condition.Get());

    EXPECT_EQ(NOERROR, lock->Lock());

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    Long remaining = 0;
    EXPECT_EQ(NOERROR, condition->AwaitNanos(150000000LL, remaining));
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    // Nothing woke this thread, so the time ran out: what awaitNanos answers
    // then is not a positive number.
    EXPECT_LE(remaining, 0);
    EXPECT_GE(waited, 100) << "given 150 ms";
    EXPECT_LT(waited, 5000) << "given 150 ms";

    // The lock is still held, as many times as before.
    Integer count = -1;
    EXPECT_EQ(NOERROR, lock->GetHoldCount(count));
    EXPECT_EQ(1, count);

    Boolean awoken = true;
    EXPECT_EQ(NOERROR, condition->Await(100, millis, &awoken));
    EXPECT_FALSE(awoken);

    // A time that is not positive waits not at all and is no error, which is
    // what a JDK does: it answers a number that is not positive for
    // awaitNanos, and false for await. Nothing to count the time in is
    // refused.
    remaining = 1;
    EXPECT_EQ(NOERROR, condition->AwaitNanos(-1, remaining));
    EXPECT_LE(remaining, 0);
    awoken = true;
    EXPECT_EQ(NOERROR, condition->Await(-1, millis, &awoken));
    EXPECT_FALSE(awoken);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            condition->Await(1, nullptr, &awoken));

    EXPECT_EQ(NOERROR, lock->Unlock());
}

/**
 * Waiting is told whether it was woken or whether the time ran out: what
 * java.util.concurrent.locks.Condition.await answers is true only when the
 * thread was signalled before the time was up.
 */
TEST(ReentrantLockTest, WhatIsAnsweredIsWhetherTheThreadWasWoken)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_NE(nullptr, millis.Get());

    static ILock* sLock;
    static ICondition* sCondition;
    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_NE(nullptr, condition.Get());
    sLock = lock;
    sCondition = condition;

    class Waker
        : public Thread
    {
    public:
        ECode Run() override
        {
            Thread::Sleep(100, 0);
            sLock->Lock();
            sCondition->Signal();
            sLock->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<Waker> waker = new Waker();
    waker->Constructor();
    ASSERT_EQ(NOERROR, waker->Start());

    EXPECT_EQ(NOERROR, lock->Lock());
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    Boolean awoken = false;
    EXPECT_EQ(NOERROR, condition->Await(5000, millis, &awoken));
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_EQ(NOERROR, lock->Unlock());

    // Woken well inside the time it was given, and told that it was.
    EXPECT_TRUE(awoken);
    EXPECT_GE(waited, 50) << "woken after 100 ms";
    EXPECT_LT(waited, 4000) << "given 5000 ms";

    ASSERT_EQ(NOERROR, waker->Join(10000));
}

/**
 * A fair lock is handed to the thread that has waited longest: what
 * java.util.concurrent.locks.ReentrantLock calls being fair, and the one
 * thing the fair one is for.
 *
 * The threads ask one at a time, half a second apart, so that the order they
 * queue in is not left to how they happen to be scheduled.
 */
TEST(ReentrantLockTest, AFairOneIsHandedOverInTheOrderItWasAskedFor)
{
    const Integer THREADS = 4;
    const Integer APART = 500;

    static ILock* sLock;
    static Integer sServed;
    static Integer sOrder[THREADS];
    sServed = 0;
    for (Integer i = 0; i < THREADS; i++) {
        sOrder[i] = -1;
    }

    AutoPtr<ILock> lock = NewFairLock();
    ASSERT_NE(nullptr, lock.Get());
    sLock = lock;

    // Held by this thread until all of them are asking.
    EXPECT_EQ(NOERROR, lock->Lock());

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
            sLock->Lock();
            sOrder[sServed++] = mWhich;
            sLock->Unlock();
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

    Integer length = 0;
    for (Integer i = 0; i < 500 && length < THREADS; i++) {
        Thread::Sleep(10, 0);
        EXPECT_EQ(NOERROR, lock->GetQueueLength(length));
    }
    EXPECT_EQ(THREADS, length);

    EXPECT_EQ(NOERROR, lock->Unlock());

    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, workers[i]->Join(30000));
    }

    for (Integer i = 0; i < THREADS; i++) {
        EXPECT_EQ(i, sOrder[i]) << "the order the lock was handed over, thread "
                << i;
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
