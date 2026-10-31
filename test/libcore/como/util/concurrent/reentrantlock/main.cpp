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

#include <atomic>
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


//--------------------------------------------------------------------------
// What java.util.concurrent.locks.ReentrantLock and Condition answer to one
// thread that asks everything there is to ask, and the same questions asked
// of this lock below.
//
//   n   make one that is not fair       nf  make one that is fair
//   l   Lock()          li  LockInterruptibly()    u  Unlock()   t  TryLock()
//   w:MS       TryLock(MS, unit)              hc  GetHoldCount()
//   hb         IsHeldByCurrentThread()        if  IsFair()
//   il         IsLocked()                     hq  HasQueuedThreads()
//   ql         GetQueueLength()
//   c   NewCondition()                        a   Await()
//   at:MS      Await(MS, unit)                s   Signal()   sa  SignalAll()
//   hw  HasWaiters(cond)                      wq  GetWaitQueueLength(cond)
//   i   interrupt the asking thread           ic  is the interrupt still there
//
// A step that waits for another thread to come along is not in the table -
// one thread asks everything here, and those are asked by the cases below it.
// Neither is Condition::AwaitNanos, whose answer is how much of the time that
// was given was left over: a number no two runs agree on.
//--------------------------------------------------------------------------

/** The name java would have called it, so that the two tables read alike. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION) {
        return String("IllegalMonitorStateException");
    }
    if (ec == como::core::E_INTERRUPTED_EXCEPTION) {
        return String("InterruptedException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String::Format("%d", ec);
}

static void AppendOutcome(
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

static void AppendAnswer(
    /* [in] */ String& out,
    /* [in] */ Boolean b)
{
    out += (b ? String("true,") : String("false,"));
}

static void AppendAnswer(
    /* [in] */ String& out,
    /* [in] */ Integer n)
{
    out += String::Format("%d", n) + String(",");
}

static Long MillisecondsIn(
    /* [in] */ const String& step)
{
    return (Long)atoll(step.Substring(step.IndexOf(":") + 1,
            step.GetLength()).string());
}

/** Asks the lock everything the row asks, and answers the way java did. */
static String AskOfALock(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<ILock> lock;
    AutoPtr<ICondition> cond;
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);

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
            lock = NewLock();
            out += String("-,");
        }
        else if (step.Equals("nf")) {
            lock = NewFairLock();
            out += String("-,");
        }
        else if (step.Equals("l")) {
            ECode ec = lock->Lock();
            AppendOutcome(out, ec);
        }
        else if (step.Equals("li")) {
            ECode ec = lock->LockInterruptibly();
            AppendOutcome(out, ec);
        }
        else if (step.Equals("u")) {
            ECode ec = lock->Unlock();
            AppendOutcome(out, ec);
        }
        else if (step.Equals("t")) {
            Boolean taken = false;
            ECode ec = lock->TryLock(&taken);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, taken);
            }
        }
        else if (step.StartsWith("w:")) {
            Boolean taken = false;
            ECode ec = lock->TryLock(MillisecondsIn(step), millis, &taken);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, taken);
            }
        }
        else if (step.Equals("hc")) {
            Integer count = 0;
            ECode ec = lock->GetHoldCount(count);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, count);
            }
        }
        else if (step.Equals("hb")) {
            Boolean held = false;
            ECode ec = lock->IsHeldByCurrentThread(held);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, held);
            }
        }
        else if (step.Equals("if")) {
            Boolean fair = false;
            ECode ec = lock->IsFair(fair);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, fair);
            }
        }
        else if (step.Equals("il")) {
            Boolean locked = false;
            ECode ec = lock->IsLocked(locked);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, locked);
            }
        }
        else if (step.Equals("hq")) {
            Boolean waiting = false;
            ECode ec = lock->HasQueuedThreads(waiting);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, waiting);
            }
        }
        else if (step.Equals("ql")) {
            Integer length = 0;
            ECode ec = lock->GetQueueLength(length);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, length);
            }
        }
        else if (step.Equals("c")) {
            AutoPtr<ICondition> made;
            ECode ec = lock->NewCondition(made);
            if (SUCCEEDED(ec)) {
                cond = made;
            }
            AppendOutcome(out, ec);
        }
        else if (step.Equals("a")) {
            ECode ec = cond->Await();
            AppendOutcome(out, ec);
        }
        else if (step.Equals("au")) {
            ECode ec = cond->AwaitUninterruptibly();
            AppendOutcome(out, ec);
        }
        else if (step.StartsWith("at:")) {
            Boolean woken = false;
            ECode ec = cond->Await(MillisecondsIn(step), millis, &woken);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, woken);
            }
        }
        else if (step.StartsWith("an:")) {
            Long remaining = 0;
            ECode ec = cond->AwaitNanos(MillisecondsIn(step), remaining);
            AppendOutcome(out, ec);
        }
        else if (step.Equals("s")) {
            ECode ec = cond->Signal();
            AppendOutcome(out, ec);
        }
        else if (step.Equals("sa")) {
            ECode ec = cond->SignalAll();
            AppendOutcome(out, ec);
        }
        else if (step.Equals("hw")) {
            Boolean waiting = false;
            ECode ec = lock->HasWaiters(cond, waiting);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, waiting);
            }
        }
        else if (step.Equals("wq")) {
            Integer length = 0;
            ECode ec = lock->GetWaitQueueLength(cond, length);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendAnswer(out, length);
            }
        }
        else if (step.Equals("i")) {
            AutoPtr<como::core::IThread> self;
            ECode ec = Thread::GetCurrentThread(&self);
            if (SUCCEEDED(ec) && (nullptr != self)) {
                ec = self->Interrupt();
            }
            AppendOutcome(out, ec);
        }
        else if (step.Equals("ic")) {
            AppendAnswer(out, Thread::Interrupted());
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnswered
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnswered JAVA_ANSWERED[] = {
    { "n;if;il;hc;hb;hq;ql", "-,false,false,0,false,false,0," },
    { "nf;if;il;hc;hb;hq;ql", "-,true,false,0,false,false,0," },
    { "n;l;hc;hb;il;u;hc;il", "-,-,1,true,true,-,0,false," },
    { "n;l;l;hc;u;hc;u;hc;il", "-,-,-,2,-,1,-,0,false," },
    { "n;l;l;l;hc;u;u;u;hc", "-,-,-,-,3,-,-,-,0," },
    { "n;u", "-,!IllegalMonitorStateException," },
    { "n;l;u;u", "-,-,-,!IllegalMonitorStateException," },
    { "n;l;u;u;hc", "-,-,-,!IllegalMonitorStateException,0," },
    { "n;t;hc;il;u;hc", "-,true,1,true,-,0," },
    { "n;t;t;hc;u;u;hc", "-,true,true,2,-,-,0," },
    { "n;l;t;hc;u;u;hc", "-,-,true,2,-,-,0," },
    { "n;l;hc;t;hc", "-,-,1,true,2," },
    { "n;w:0;hc;u;hc", "-,true,1,-,0," },
    { "n;w:-5;hc;u;hc", "-,true,1,-,0," },
    { "n;w:50;hc", "-,true,1," },
    { "n;l;w:0;hc", "-,-,true,2," },
    { "n;l;w:50;hc", "-,-,true,2," },
    { "n;l;w:-5;hc", "-,-,true,2," },
    { "n;i;li;il;ic", "-,-,!InterruptedException,false,false," },
    { "n;i;l;hc;ic", "-,-,-,1,true," },
    { "n;i;t;hc;ic", "-,-,true,1,true," },
    { "n;i;w:50;hc;il;ic", "-,-,!InterruptedException,0,false,false," },
    { "n;l;i;li;hc;ic", "-,-,-,!InterruptedException,1,false," },
    { "n;l;i;w:50;hc;ic", "-,-,-,!InterruptedException,1,false," },
    { "n;l;i;t;hc;ic", "-,-,-,true,2,true," },
    { "n;l;l;i;li;hc;ic", "-,-,-,-,!InterruptedException,2,false," },
    { "n;i;u;ic", "-,-,!IllegalMonitorStateException,true," },
    { "n;l;i;u;hc;il;ic", "-,-,-,-,0,false,true," },
    { "n;c;a", "-,-,!IllegalMonitorStateException," },
    { "n;c;au", "-,-,!IllegalMonitorStateException," },
    { "n;c;s", "-,-,!IllegalMonitorStateException," },
    { "n;c;sa", "-,-,!IllegalMonitorStateException," },
    { "n;c;an:1000000", "-,-,!IllegalMonitorStateException," },
    { "n;c;at:50", "-,-,!IllegalMonitorStateException," },
    { "n;l;u;c;a", "-,-,-,-,!IllegalMonitorStateException," },
    { "n;l;c;u;a", "-,-,-,-,!IllegalMonitorStateException," },
    { "n;l;c;at:0;hc", "-,-,-,false,1," },
    { "n;l;c;at:-5;hc", "-,-,-,false,1," },
    { "n;l;l;c;at:50;hc;il;u;u;hc;il", "-,-,-,-,false,2,true,-,-,0,false," },
    { "n;l;c;at:50;hc;u;hc", "-,-,-,false,1,-,0," },
    { "n;l;c;s;hc", "-,-,-,-,1," },
    { "n;l;c;sa;hc", "-,-,-,-,1," },
    { "n;l;c;i;at:50;hc;ic;u;hc", "-,-,-,-,!InterruptedException,1,false,-,0," },
    { "n;l;c;i;an:50000000;hc;ic", "-,-,-,-,!InterruptedException,1,false," },
    { "n;l;l;c;i;at:50;hc;ic;u;u;hc", "-,-,-,-,-,!InterruptedException,2,false,-,-,0," },
    { "n;l;c;hw;wq;u", "-,-,-,false,0,-," },
    { "n;c;hw", "-,-,!IllegalMonitorStateException," },
    { "n;l;c;hw;wq;s;hw;wq;u", "-,-,-,false,0,-,false,0,-," },
    { "n;l;hw", "-,-,!NullPointerException," },
    { "n;l;wq", "-,-,!NullPointerException," },
    { "n;i;w:0;hc;ic", "-,-,!InterruptedException,0,false," },
    { "n;i;w:-5;hc;ic", "-,-,!InterruptedException,0,false," },
    { "n;l;i;w:0;hc;ic", "-,-,-,!InterruptedException,1,false," },
    { "n;c;i;a", "-,-,-,!InterruptedException," },
    { "n;c;i;at:50", "-,-,-,!InterruptedException," },
    { "n;c;i;an:0", "-,-,-,!InterruptedException," },
    { "n;l;c;i;at:0;hc;ic", "-,-,-,-,!InterruptedException,1,false," },
    { "n;l;i;hw;ic", "-,-,-,!NullPointerException,true," },
    { "n;l;c;i;hw;ic", "-,-,-,-,false,true," },
    { "n;i;c;hw", "-,-,-,!IllegalMonitorStateException," },
    { "n;i;li;hc", "-,-,!InterruptedException,0," },
};

/**
 * Every row of the table above, asked of this lock in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.locks.ReentrantLock itself, so a row that
 * disagrees is a place where this lock and that one part company.
 */
TEST(ReentrantLockTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED) / sizeof(JAVA_ANSWERED[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfALock(JAVA_ANSWERED[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED[i].answers))
                << "asked: " << JAVA_ANSWERED[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED[i].answers;
    }
}


/**
 * Whether one certain thread is waiting, asked while a thread of our own is
 * waiting for the lock this thread holds.
 */
TEST(ReentrantLockTest, WhetherAThreadIsWaitingIsAnsweredOfThatThread)
{
    static AutoPtr<ILock> sLock;
    static Boolean sGotIn = false;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sLock->Lock();
            sGotIn = true;
            sLock->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());
    sLock = lock;
    sGotIn = false;

    Boolean queued = true;
    EXPECT_EQ(NOERROR, lock->HasQueuedThreads(queued));
    EXPECT_FALSE(queued) << "nobody has asked for the lock yet";

    EXPECT_EQ(NOERROR, lock->Lock());

    AutoPtr<Waiter> waiter = new Waiter();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    Integer length = 0;
    for (Integer i = 0; i < 500 && length < 1; i++) {
        Thread::Sleep(10, 0);
        EXPECT_EQ(NOERROR, lock->GetQueueLength(length));
    }
    ASSERT_EQ(1, length) << "the thread did not come to wait";

    AutoPtr<como::core::IThread> self;
    ASSERT_EQ(NOERROR, Thread::GetCurrentThread(&self));

    // The thread that waits is answered as waiting; this one, which holds the
    // lock and is not waiting for it, is not.
    EXPECT_EQ(NOERROR, lock->HasQueuedThread(waiter.Get(), queued));
    EXPECT_TRUE(queued);
    EXPECT_EQ(NOERROR, lock->HasQueuedThread(self, queued));
    EXPECT_FALSE(queued);

    // Nothing at all is not a thread anybody can be asked about.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            lock->HasQueuedThread(nullptr, queued));

    EXPECT_EQ(NOERROR, lock->Unlock());
    ASSERT_EQ(NOERROR, waiter->Join(10000));
    EXPECT_TRUE(sGotIn);

    // Having been given the lock, it is not waiting for it any more.
    EXPECT_EQ(NOERROR, lock->HasQueuedThread(waiter.Get(), queued));
    EXPECT_FALSE(queued);
}

/** An interrupt wakes the thread that waits, with the lock taken again. */
TEST(ReentrantLockTest, AnInterruptWakesTheThreadThatWaits)
{
    static AutoPtr<ILock> sLock;
    static AutoPtr<ICondition> sCondition;
    static Boolean sWaiting = false;
    static ECode sAwait = E_FAILED_EXCEPTION;
    static Integer sHeld = 0;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            // Twice, so that what the wait hands back is plain to see: java
            // takes the lock again as many times as it was held before.
            sLock->Lock();
            sLock->Lock();
            sWaiting = true;
            sAwait = sCondition->Await();
            sLock->GetHoldCount(sHeld);
            sLock->Unlock();
            sLock->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_NE(nullptr, condition.Get());

    sLock = lock;
    sCondition = condition;
    sWaiting = false;
    sAwait = E_FAILED_EXCEPTION;
    sHeld = 0;

    AutoPtr<Waiter> waiter = new Waiter();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    for (Integer i = 0; i < 500 && !sWaiting; i++) {
        Thread::Sleep(10, 0);
    }
    ASSERT_TRUE(sWaiting) << "the thread did not come to wait";

    // While it waits, the lock is let go of, so this thread can take it and
    // ask how many wait on the condition.
    EXPECT_EQ(NOERROR, lock->Lock());
    Boolean waiting = false;
    EXPECT_EQ(NOERROR, lock->HasWaiters(condition, waiting));
    EXPECT_TRUE(waiting);
    EXPECT_EQ(NOERROR, lock->Unlock());

    ASSERT_EQ(NOERROR, waiter->Interrupt());
    ASSERT_EQ(NOERROR, waiter->Join(10000));

    // The wait is ended by the interrupt, and the lock is held again as it was
    // held before the wait began.
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, sAwait);
    EXPECT_EQ(2, sHeld);

    Boolean held = true;
    EXPECT_EQ(NOERROR, lock->IsHeldByCurrentThread(held));
    EXPECT_FALSE(held);
}

/** A wait that may not be interrupted goes on until something signals it. */
TEST(ReentrantLockTest, AWaitThatMayNotBeInterruptedGoesOnUntilItIsSignalled)
{
    static AutoPtr<ILock> sLock;
    static AutoPtr<ICondition> sCondition;
    static Boolean sWaiting = false;
    static Boolean sWoke = false;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sLock->Lock();
            sWaiting = true;
            sCondition->AwaitUninterruptibly();
            sWoke = true;
            sLock->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<ILock> lock = NewLock();
    ASSERT_NE(nullptr, lock.Get());
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_NE(nullptr, condition.Get());

    sLock = lock;
    sCondition = condition;
    sWaiting = false;
    sWoke = false;

    AutoPtr<Waiter> waiter = new Waiter();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    for (Integer i = 0; i < 500 && !sWaiting; i++) {
        Thread::Sleep(10, 0);
    }
    ASSERT_TRUE(sWaiting) << "the thread did not come to wait";

    // An interrupt is not enough: this one is asked to wait until it is woken.
    ASSERT_EQ(NOERROR, waiter->Interrupt());
    Thread::Sleep(200, 0);

    EXPECT_EQ(NOERROR, lock->Lock());
    Boolean waiting = false;
    EXPECT_EQ(NOERROR, lock->HasWaiters(condition, waiting));
    EXPECT_TRUE(waiting) << "an interrupt must not end this wait";
    EXPECT_FALSE(sWoke);
    EXPECT_EQ(NOERROR, condition->Signal());
    EXPECT_EQ(NOERROR, lock->Unlock());

    ASSERT_EQ(NOERROR, waiter->Join(10000));
    EXPECT_TRUE(sWoke);
}


/** What is asked about a condition that is not this lock's is refused. */
TEST(ReentrantLockTest, WhatIsAskedAboutAConditionOfAnotherLockIsRefused)
{
    AutoPtr<ILock> lock = NewLock();
    AutoPtr<ILock> other = NewLock();
    ASSERT_NE(nullptr, lock.Get());
    ASSERT_NE(nullptr, other.Get());

    AutoPtr<ICondition> mine;
    AutoPtr<ICondition> theirs;
    ASSERT_EQ(NOERROR, lock->NewCondition(mine));
    ASSERT_EQ(NOERROR, other->NewCondition(theirs));
    ASSERT_NE(nullptr, mine.Get());
    ASSERT_NE(nullptr, theirs.Get());

    Boolean waiting = true;
    Integer length = -1;

    // Nothing at all is answered NullPointerException, and it is asked before
    // anything else: before whether this thread holds the lock.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            lock->HasWaiters(nullptr, waiting));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            lock->GetWaitQueueLength(nullptr, length));

    // Not holding the lock: IllegalMonitorStateException, which java asks
    // about the condition first and about who holds the lock only then.
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            lock->HasWaiters(mine, waiting));
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            lock->GetWaitQueueLength(mine, length));

    // Holding the lock, but asking about a condition of another one:
    // IllegalArgumentException, the way java answers it.
    EXPECT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            lock->HasWaiters(theirs, waiting));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            lock->GetWaitQueueLength(theirs, length));

    // One of this lock's, asked while it is held: nobody waits on it.
    EXPECT_EQ(NOERROR, lock->HasWaiters(mine, waiting));
    EXPECT_FALSE(waiting);
    EXPECT_EQ(NOERROR, lock->GetWaitQueueLength(mine, length));
    EXPECT_EQ(0, length);
    EXPECT_EQ(NOERROR, lock->Unlock());
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/**
 * Handing back with SignalAll wakes every kind of waiter on that condition at
 * once: one that waits with no time in it, one that waits with a count of nanos,
 * and one that waits with a stretch of time. java asks the same three in
 * ReentrantLockTest.java (testSignalAll_await, ..._awaitNanos, ..._awaitTimed).
 */
TEST(ReentrantLockTest, HandingBackWakesEveryKindOfWaiterOnThatCondition)
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_TRUE(nullptr != millis.Get());

    AutoPtr<ILock> lock = NewLock();
    ASSERT_TRUE(nullptr != lock.Get());
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_TRUE(nullptr != condition.Get());

    class Waiting
        : public Thread
    {
    public:
        Waiting(
            /* [in] */ ILock* lock,
            /* [in] */ ICondition* condition,
            /* [in] */ ITimeUnit* unit,
            /* [in] */ Integer kind)
            : mLock(lock)
            , mCondition(condition)
            , mUnit(unit)
            , mKind(kind)
        {}

        ECode Run() override
        {
            mLock->Lock();
            switch (mKind) {
                case 0:
                    mAnswered = mCondition->Await();
                    break;
                case 1: {
                    Long left = 0;
                    mAnswered = mCondition->AwaitNanos(
                            5000000000LL, left);   // five seconds
                    break;
                }
                default: {
                    // Five SECONDS, not five milliseconds: the first version of
                    // this test passed 5, so the timed wait ran out long before
                    // the signal came and answered "not signalled", which looked
                    // exactly like a bug in the condition.
                    Boolean signalled = false;
                    mAnswered = mCondition->Await(5000, mUnit, &signalled);
                    mSignalled = signalled;
                    break;
                }
            }
            mLock->Unlock();
            return NOERROR;
        }

        ECode mAnswered = NOERROR;
        Boolean mSignalled = false;

    private:
        ILock* mLock;
        ICondition* mCondition;
        ITimeUnit* mUnit;
        Integer mKind;
    };

    const Integer KINDS = 3;
    AutoPtr<Waiting> waiters[KINDS];
    for (Integer kind = 0; kind < KINDS; kind++) {
        waiters[kind] = new Waiting(lock, condition, millis, kind);
        ASSERT_EQ(NOERROR, waiters[kind]->Constructor());
        ASSERT_EQ(NOERROR, waiters[kind]->Start());
    }
    Thread::Sleep(300, 0);

    ASSERT_EQ(NOERROR, lock->Lock());
    ASSERT_EQ(NOERROR, condition->SignalAll());

    // Asked while the lock is held, which is what java requires of
    // getWaitQueueLength(condition).
    Integer length = -1;
    EXPECT_EQ(NOERROR, lock->GetWaitQueueLength(condition, length));
    EXPECT_EQ(0, length) << "nobody is left waiting after the signal";

    ASSERT_EQ(NOERROR, lock->Unlock());

    for (Integer kind = 0; kind < KINDS; kind++) {
        ASSERT_EQ(NOERROR, waiters[kind]->Join(10000))
                << "kind " << kind << " was woken";
        EXPECT_EQ(NOERROR, waiters[kind]->mAnswered) << "kind " << kind;
    }
    EXPECT_TRUE(waiters[2]->mSignalled) << "the timed one was told it was signalled";
}

/**
 * The length of a wait queue is asked about in three ways that are refused, in
 * java's order: a condition that is null, a condition that is another lock's,
 * and this lock's condition while the lock is not held
 * (ReentrantLockTest.java: testGetWaitQueueLengthNPE, ...IAE, ...IMSE).
 */
TEST(ReentrantLockTest, TheLengthOfAWaitQueueIsRefusedTheWayJavaRefusesIt)
{
    AutoPtr<ILock> lock = NewLock();
    ASSERT_TRUE(nullptr != lock.Get());
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, lock->NewCondition(condition));
    ASSERT_TRUE(nullptr != condition.Get());

    AutoPtr<ILock> other = NewLock();
    ASSERT_TRUE(nullptr != other.Get());
    AutoPtr<ICondition> theirs;
    ASSERT_EQ(NOERROR, other->NewCondition(theirs));
    ASSERT_TRUE(nullptr != theirs.Get());

    Integer length = -1;

    // Null first.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            lock->GetWaitQueueLength(nullptr, length));

    // Then a condition that is not this lock's - and this one is asked before
    // whether the lock is held, which is java's order.
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            lock->GetWaitQueueLength(theirs, length));

    // And this lock's own, with the lock not held.
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            lock->GetWaitQueueLength(condition, length));

    // With the lock held it is answered, and nobody is waiting.
    ASSERT_EQ(NOERROR, lock->Lock());
    EXPECT_EQ(NOERROR, lock->GetWaitQueueLength(condition, length));
    EXPECT_EQ(0, length);
    ASSERT_EQ(NOERROR, lock->Unlock());
}

/**
 * A thread that asks for a fair lock without waiting, and is refused because
 * somebody else holds it, must not take the turn of a thread that is waiting
 * for that lock: java's fair lock hands the turn on to the thread that has
 * waited longest, and an ask that comes and goes without waiting is not one of
 * them. The same shape as the one asked of Semaphore and of the queues.
 */
TEST(ReentrantLockTest, ARefusedAskDoesNotTakeTheTurnOfAThreadThatWaits)
{
    static ILock* sLock;
    static std::atomic<Boolean> sWaiting{false};
    static std::atomic<Boolean> sAsked{false};
    static std::atomic<Boolean> sGotByWaiter{false};
    static std::atomic<Boolean> sGotByAsker{true};

    AutoPtr<ILock> lock = NewFairLock();
    ASSERT_TRUE(lock != nullptr);
    sLock = lock;
    sWaiting = false;
    sAsked = false;
    sGotByWaiter = false;
    sGotByAsker = true;

    // This thread holds it, so the next one that asks has to wait.
    EXPECT_EQ(NOERROR, lock->Lock());

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sWaiting = true;
            if (NOERROR == sLock->Lock()) {
                sGotByWaiter = true;
                sLock->Unlock();
            }
            return NOERROR;
        }
    };

    class AskOnce
        : public Thread
    {
    public:
        ECode Run() override
        {
            Boolean got = true;
            sLock->TryLock(&got);
            sGotByAsker = got;
            sAsked = true;
            return NOERROR;
        }
    };

    AutoPtr<Waiter> waiter = new Waiter();
    ASSERT_EQ(NOERROR, waiter->Constructor());
    ASSERT_EQ(NOERROR, waiter->Start());

    Integer length = -1;
    for (Integer i = 0;  i < 500;  i++) {
        ASSERT_EQ(NOERROR, lock->GetQueueLength(length));
        if (length >= 1) {
            break;
        }
        Thread::Sleep(10, 0);
    }
    ASSERT_EQ(1, length) << "the thread that waits is not counted";

    // Another thread asks without waiting: it is refused, and its ask must not
    // take the turn of the one that waits.
    AutoPtr<AskOnce> asker = new AskOnce();
    ASSERT_EQ(NOERROR, asker->Constructor());
    ASSERT_EQ(NOERROR, asker->Start());
    for (Integer i = 0;  i < 500 && !sAsked;  i++) {
        Thread::Sleep(10, 0);
    }
    ASSERT_TRUE(sAsked) << "the ask that does not wait never came back";
    EXPECT_FALSE(sGotByAsker) << "a lock held by another thread was taken";

    // Letting go of it has to reach the thread that waited.
    EXPECT_EQ(NOERROR, lock->Unlock());
    ASSERT_EQ(NOERROR, waiter->Join(5000));
    EXPECT_TRUE(sGotByWaiter) << "the thread that waited lost its turn to a refused ask";

    // The same question asked with a stretch of time: an ask that waits its
    // time out goes through the queue of a fair lock, and leaving it must not
    // take the turn of the thread that is still waiting.
    sWaiting = false;
    sAsked = false;
    sGotByWaiter = false;
    sGotByAsker = true;
    EXPECT_EQ(NOERROR, lock->Lock());

    AutoPtr<Waiter> second = new Waiter();
    ASSERT_EQ(NOERROR, second->Constructor());
    ASSERT_EQ(NOERROR, second->Start());
    length = -1;
    for (Integer i = 0;  i < 500;  i++) {
        ASSERT_EQ(NOERROR, lock->GetQueueLength(length));
        if (length >= 1) {
            break;
        }
        Thread::Sleep(10, 0);
    }
    ASSERT_EQ(1, length) << "the second thread that waits is not counted";

    // Asked from another thread: asking from the one that holds it is taking
    // it again, which is a different question.
    class AskTimed
        : public Thread
    {
    public:
        ECode Run() override
        {
            AutoPtr<ITimeUnit> millis;
            CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
            Boolean got = true;
            sLock->TryLock(50, millis, &got);
            sGotByAsker = got;
            sAsked = true;
            return NOERROR;
        }
    };

    AutoPtr<AskTimed> timed = new AskTimed();
    ASSERT_EQ(NOERROR, timed->Constructor());
    ASSERT_EQ(NOERROR, timed->Start());
    for (Integer i = 0;  i < 500 && !sAsked;  i++) {
        Thread::Sleep(10, 0);
    }
    ASSERT_TRUE(sAsked) << "the timed ask never came back";
    EXPECT_FALSE(sGotByAsker) << "a lock held by another thread was taken";

    EXPECT_EQ(NOERROR, lock->Unlock());
    ASSERT_EQ(NOERROR, second->Join(5000));
    EXPECT_TRUE(sGotByWaiter) << "the thread that waited lost its turn to a timed ask that ran out";
}
