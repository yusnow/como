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
 * What is asked of a pair of locks over the same thing: CReentrantReadWriteLock,
 * the counterpart of java.util.concurrent.locks.ReentrantReadWriteLock.
 *
 * Any number of threads may hold the one that is read with at once, and nobody
 * may hold either of the two while the one that is written with is held. A
 * thread that holds the one that is written with may also take the one that is
 * read — going down — but not the other way about: going up would be a thread
 * waiting for itself, and java lets no thread do it.
 *
 * What java answers was read off a JDK on this machine first, as it was for the
 * rest of this package: what a thread that only reads is answered when it asks
 * for the write lock (false, and false again after waiting), what the two hold
 * counts answer while another thread holds the read lock (zero), what letting
 * go of a lock this thread does not hold is answered with
 * (IllegalMonitorStateException), and what making a condition on the read lock
 * is answered with (UnsupportedOperationException).
 */
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.locks.CReentrantReadWriteLock.h"
#include "como.util.concurrent.locks.ICondition.h"
#include "como.util.concurrent.locks.ILock.h"
#include "como.util.concurrent.locks.IReadWriteLock.h"

#include <como/core/Thread.h>
#include <comosp.h>

#include <atomic>
#include <test/gtest.h>

#include <deque>
#include <mutex>
#include <vector>

using namespace como;
using namespace std;

using como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
using como::core::Thread;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::ITimeUnit;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::locks::CReentrantReadWriteLock;
using como::util::concurrent::locks::ICondition;
using como::util::concurrent::locks::ILock;
using como::util::concurrent::locks::IID_ILock;
using como::util::concurrent::locks::IID_IReadWriteLock;
using como::util::concurrent::locks::IReadWriteLock;

static AutoPtr<IReadWriteLock> NewPair()
{
    AutoPtr<IReadWriteLock> pair;
    CReentrantReadWriteLock::New(IID_IReadWriteLock, (IInterface**)&pair);
    return pair;
}

static AutoPtr<IReadWriteLock> NewPair(
    /* [in] */ Boolean fair)
{
    AutoPtr<IReadWriteLock> pair;
    CReentrantReadWriteLock::New(fair, IID_IReadWriteLock,
            (IInterface**)&pair);
    return pair;
}

static AutoPtr<ITimeUnit> Milliseconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&unit);
    return unit;
}

//-------------------------------------------------------------------------

/**
 * What is asked of one the moment it is made: it answers a lock for reading
 * and a lock for writing, the very same two every time, and nothing is held.
 */
TEST(ReentrantReadWriteLockTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<ILock> read;
    EXPECT_EQ(NOERROR, pair->ReadLock(read));
    ASSERT_TRUE(nullptr != read.Get());

    AutoPtr<ILock> write;
    EXPECT_EQ(NOERROR, pair->WriteLock(write));
    ASSERT_TRUE(nullptr != write.Get());

    // The very same two every time, the way java answers the same one.
    AutoPtr<ILock> again;
    EXPECT_EQ(NOERROR, pair->ReadLock(again));
    EXPECT_TRUE(read.Get() == again.Get());

    Boolean fair = true;
    EXPECT_EQ(NOERROR, pair->IsFair(fair));
    EXPECT_FALSE(fair);

    Integer count = -1;
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(0, count);
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(count));
    EXPECT_EQ(0, count);
    EXPECT_EQ(NOERROR, pair->GetWriteHoldCount(count));
    EXPECT_EQ(0, count);

    Boolean locked = true;
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(locked));
    EXPECT_FALSE(locked);
    EXPECT_EQ(NOERROR, pair->IsWriteLockedByCurrentThread(locked));
    EXPECT_FALSE(locked);

    Boolean waiting = true;
    EXPECT_EQ(NOERROR, pair->HasQueuedThreads(waiting));
    EXPECT_FALSE(waiting);
    EXPECT_EQ(NOERROR, pair->GetQueueLength(count));
    EXPECT_EQ(0, count);

    // A fair one says it is fair.
    AutoPtr<IReadWriteLock> fairPair = NewPair(true);
    ASSERT_TRUE(nullptr != fairPair.Get());
    fair = false;
    EXPECT_EQ(NOERROR, fairPair->IsFair(fair));
    EXPECT_TRUE(fair);
}

/**
 * Any number of threads may read at once, and while they do nobody may write:
 * what java answers when a thread asks for the write lock while another reads is
 * false, and false again after it has waited for it.
 */
TEST(ReentrantReadWriteLockTest, NobodyWritesWhileAnyThreadReads)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));

    // Reading more than once is reading more than once, and every thread's
    // holds are counted together.
    EXPECT_EQ(NOERROR, read->Lock());
    EXPECT_EQ(NOERROR, read->Lock());

    Integer count = -1;
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(2, count);
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(count));
    EXPECT_EQ(2, count);

    // Nobody may write while this thread reads, not even this thread: what is
    // asked for without waiting is answered false, and so is what is waited
    // for, which is what a JDK on this machine answers.
    Boolean taken = true;
    EXPECT_EQ(NOERROR, write->TryLock(&taken));
    EXPECT_FALSE(taken);

    AutoPtr<ITimeUnit> millis = Milliseconds();
    ASSERT_TRUE(nullptr != millis.Get());
    taken = true;
    EXPECT_EQ(NOERROR, write->TryLock(50, millis, &taken));
    EXPECT_FALSE(taken);

    Boolean locked = false;
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(locked));
    EXPECT_FALSE(locked);

    EXPECT_EQ(NOERROR, read->Unlock());
    EXPECT_EQ(NOERROR, read->Unlock());

    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(0, count);

    taken = false;
    EXPECT_EQ(NOERROR, write->TryLock(&taken));
    EXPECT_TRUE(taken);
    EXPECT_EQ(NOERROR, write->Unlock());
}

/**
 * While one thread writes, nobody may read and nobody else may write. What the
 * pair answers about who holds it is counted for the thread that asks.
 */
TEST(ReentrantReadWriteLockTest, NobodyReadsWhileOneThreadWrites)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));

    ASSERT_EQ(NOERROR, write->Lock());
    // Taking it again is taking it again.
    ASSERT_EQ(NOERROR, write->Lock());

    Integer count = -1;
    EXPECT_EQ(NOERROR, pair->GetWriteHoldCount(count));
    EXPECT_EQ(2, count);

    Boolean locked = false;
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(locked));
    EXPECT_TRUE(locked);
    EXPECT_EQ(NOERROR, pair->IsWriteLockedByCurrentThread(locked));
    EXPECT_TRUE(locked);
    EXPECT_EQ(NOERROR, write->IsHeldByCurrentThread(locked));
    EXPECT_TRUE(locked);
    EXPECT_EQ(NOERROR, write->GetHoldCount(count));
    EXPECT_EQ(2, count);

    // Nobody else may take either lock while this one writes, including this
    // thread's taking the read lock ahead of others: that is going down.
    Boolean taken = true;
    EXPECT_EQ(NOERROR, write->TryLock(&taken));
    EXPECT_TRUE(taken) << "the thread that writes may take it again";
    EXPECT_EQ(NOERROR, write->Unlock());

    AutoPtr<ITimeUnit> millis = Milliseconds();
    ASSERT_TRUE(nullptr != millis.Get());

    // A thread that reads may not take the write lock, going up: it would wait
    // for itself, which is why java answers false rather than waiting.
    EXPECT_EQ(NOERROR, read->TryLock(&taken));
    EXPECT_TRUE(taken) << "going down is allowed";
    taken = true;
    EXPECT_EQ(NOERROR, write->TryLock(&taken));
    EXPECT_TRUE(taken) << "it still holds the write lock";
    EXPECT_EQ(NOERROR, write->Unlock());

    // Letting the write lock go wholly, then asking for it again while still
    // holding the read lock, is going up and is refused.
    EXPECT_EQ(NOERROR, write->Unlock());
    EXPECT_EQ(NOERROR, write->Unlock());
    locked = true;
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(locked));
    EXPECT_FALSE(locked);
    taken = true;
    EXPECT_EQ(NOERROR, write->TryLock(&taken));
    EXPECT_FALSE(taken) << "going up is refused";
    taken = true;
    EXPECT_EQ(NOERROR, write->TryLock(50, millis, &taken));
    EXPECT_FALSE(taken) << "going up is refused even after waiting";

    EXPECT_EQ(NOERROR, read->Unlock());

    // Now that nothing is held, either lock may be taken.
    taken = false;
    EXPECT_EQ(NOERROR, write->TryLock(&taken));
    EXPECT_TRUE(taken);
    EXPECT_EQ(NOERROR, write->Unlock());
}

/**
 * Letting go of what is not held is refused, the way java raises
 * IllegalMonitorStateException, and letting go of one lock does not let go of
 * the other.
 */
TEST(ReentrantReadWriteLockTest, LettingGoOfWhatIsNotHeldIsRefused)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));

    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, write->Unlock());
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, read->Unlock());

    // Holding one is not holding the other.
    ASSERT_EQ(NOERROR, read->Lock());
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, write->Unlock());
    EXPECT_EQ(NOERROR, read->Unlock());

    ASSERT_EQ(NOERROR, write->Lock());
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, read->Unlock());
    EXPECT_EQ(NOERROR, write->Unlock());

    // Nothing is held afterwards.
    Integer count = -1;
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(0, count);
    Boolean locked = true;
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(locked));
    EXPECT_FALSE(locked);
}

/**
 * What is counted for the thread that asks and what is counted for every thread
 * together: the hold counts are the caller's own, and are zero while another
 * thread is the one that holds the lock.
 */
TEST(ReentrantReadWriteLockTest, WhatIsCountedForTheThreadThatAsks)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));

    AutoPtr<ITimeUnit> millis = Milliseconds();
    ASSERT_TRUE(nullptr != millis.Get());

    // Another thread takes the write lock and holds it while this one asks.
    class Holder
        : public Thread
    {
    public:
        Holder(
            /* [in] */ ILock* write)
            : mWrite(write)
        {}

        ECode Run() override
        {
            mWrite->Lock();
            mHolding = true;
            while (!mTold) {
                Thread::Sleep(1);
            }
            mWrite->Unlock();
            return NOERROR;
        }

        Boolean mHolding = false;

        Boolean mTold = false;

    private:
        ILock* mWrite;
    };

    AutoPtr<Holder> holder = new Holder(write);
    holder->Constructor();
    ASSERT_EQ(NOERROR, holder->Start());

    while (!holder->mHolding) {
        Thread::Sleep(1);
    }

    Integer count = -1;
    EXPECT_EQ(NOERROR, pair->GetWriteHoldCount(count));
    EXPECT_EQ(0, count) << "another thread holds it";

    Boolean locked = false;
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(locked));
    EXPECT_TRUE(locked);
    EXPECT_EQ(NOERROR, pair->IsWriteLockedByCurrentThread(locked));
    EXPECT_FALSE(locked);
    EXPECT_EQ(NOERROR, write->IsHeldByCurrentThread(locked));
    EXPECT_FALSE(locked);

    Boolean taken = true;
    EXPECT_EQ(NOERROR, write->TryLock(&taken));
    EXPECT_FALSE(taken);
    EXPECT_EQ(NOERROR, read->TryLock(&taken));
    EXPECT_FALSE(taken);

    Boolean waiting = false;
    EXPECT_EQ(NOERROR, pair->HasQueuedThreads(waiting));
    EXPECT_FALSE(waiting) << "asking without waiting does not queue";

    holder->mTold = true;
    ASSERT_EQ(NOERROR, holder->Join(10000));

    // What every thread holds together is nothing now.
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(0, count);
}

/**
 * A condition goes with the lock that is written with: waiting on it lets that
 * lock go wholly and takes it again before the wait answers, and what waits is
 * woken by Signal and by SignalAll and by nobody else.
 *
 * Making a condition on the lock that is read with is refused, the way java
 * raises UnsupportedOperationException.
 */
TEST(ReentrantReadWriteLockTest, WhatIsWaitedForOnAConditionOfTheWriteLock)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));

    // The lock that is read with has no condition: more than one thread may
    // hold it, so there is nothing a single one of them could be woken about.
    AutoPtr<ICondition> none;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, read->NewCondition(none));
    EXPECT_TRUE(nullptr == none.Get());

    // A condition is made for the lock, not taken out of it: java's
    // WriteLock.newCondition asks nothing about who holds the lock, and
    // neither does this one. It is the waiting and the waking that ask.
    AutoPtr<ICondition> made;
    EXPECT_EQ(NOERROR, write->NewCondition(made));
    EXPECT_TRUE(nullptr != made.Get());

    ASSERT_EQ(NOERROR, write->Lock());
    AutoPtr<ICondition> cond;
    ASSERT_EQ(NOERROR, write->NewCondition(cond));
    ASSERT_TRUE(nullptr != cond.Get());

    AutoPtr<ITimeUnit> millis = Milliseconds();
    ASSERT_TRUE(nullptr != millis.Get());

    // Waiting for no time at all is no wait and no error, and answers that this
    // thread was not woken.
    Boolean awoken = true;
    EXPECT_EQ(NOERROR, cond->Await(0, millis, &awoken));
    EXPECT_FALSE(awoken);

    // While this thread waits, another may take the write lock: that is what
    // letting it go wholly is for.
    class Waker
        : public Thread
    {
    public:
        Waker(
            /* [in] */ ILock* write,
            /* [in] */ ICondition* cond)
            : mWrite(write)
            , mCond(cond)
        {}

        ECode Run() override
        {
            mWrite->Lock();
            mHolding = true;
            mCond->Signal();
            mWrite->Unlock();
            return NOERROR;
        }

        Boolean mHolding = false;

    private:
        ILock* mWrite;

        ICondition* mCond;
    };

    AutoPtr<Waker> waker = new Waker(write, cond);
    waker->Constructor();
    ASSERT_EQ(NOERROR, waker->Start());

    awoken = false;
    EXPECT_EQ(NOERROR, cond->Await(10000, millis, &awoken));
    EXPECT_TRUE(awoken);

    // The write lock is held again as it was before the wait, whether this
    // thread was woken or not.
    Boolean held = false;
    EXPECT_EQ(NOERROR, write->IsHeldByCurrentThread(held));
    EXPECT_TRUE(held);
    Integer count = -1;
    EXPECT_EQ(NOERROR, write->GetHoldCount(count));
    EXPECT_EQ(1, count);

    ASSERT_EQ(NOERROR, waker->Join(10000));

    // Waiting for a time that runs out answers that this thread was not woken,
    // and the lock is still held afterwards.
    awoken = true;
    EXPECT_EQ(NOERROR, cond->Await(50, millis, &awoken));
    EXPECT_FALSE(awoken);
    EXPECT_EQ(NOERROR, write->IsHeldByCurrentThread(held));
    EXPECT_TRUE(held);

    EXPECT_EQ(NOERROR, write->Unlock());
}

/**
 * Several threads reading at once and one writing: what is read is never seen
 * half changed. This is the whole of what the pair is for — a writer changes
 * two things that belong together, and no reader ever sees one changed without
 * the other.
 */
TEST(ReentrantReadWriteLockTest, WhatIsReadIsNeverSeenHalfChanged)
{
    const Integer READERS = 6;
    const Integer TIMES = 3000;

    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));

    std::mutex guard;
    Integer partOne = 0;
    Integer partTwo = 0;
    Integer halfSeen = 0;

    class Reader
        : public Thread
    {
    public:
        Reader(
            /* [in] */ ILock* read,
            /* [in] */ Integer times,
            /* [in] */ std::mutex* guard,
            /* [in] */ Integer* one,
            /* [in] */ Integer* two,
            /* [in] */ Integer* halfSeen)
            : mRead(read)
            , mTimes(times)
            , mGuard(guard)
            , mOne(one)
            , mTwo(two)
            , mHalfSeen(halfSeen)
        {}

        ECode Run() override
        {
            for (Integer t = 0; t < mTimes; t++) {
                ECode ec = mRead->Lock();
                if (NOERROR != ec) {
                    return ec;
                }
                // What belongs together has to agree, or the write was seen
                // half done.
                if (*mOne != *mTwo) {
                    std::lock_guard<std::mutex> held(*mGuard);
                    (*mHalfSeen)++;
                }
                ec = mRead->Unlock();
                if (NOERROR != ec) {
                    return ec;
                }
            }
            return NOERROR;
        }

    private:
        ILock* mRead;
        Integer mTimes;
        std::mutex* mGuard;
        Integer* mOne;
        Integer* mTwo;
        Integer* mHalfSeen;
    };

    class Writer
        : public Thread
    {
    public:
        Writer(
            /* [in] */ ILock* write,
            /* [in] */ Integer times,
            /* [in] */ Integer* one,
            /* [in] */ Integer* two)
            : mWrite(write)
            , mTimes(times)
            , mOne(one)
            , mTwo(two)
        {}

        ECode Run() override
        {
            for (Integer t = 0; t < mTimes; t++) {
                ECode ec = mWrite->Lock();
                if (NOERROR != ec) {
                    return ec;
                }
                (*mOne)++;
                (*mTwo)++;
                ec = mWrite->Unlock();
                if (NOERROR != ec) {
                    return ec;
                }
            }
            return NOERROR;
        }

    private:
        ILock* mWrite;
        Integer mTimes;
        Integer* mOne;
        Integer* mTwo;
    };

    std::vector<AutoPtr<Thread>> threads;
    for (Integer r = 0; r < READERS; r++) {
        AutoPtr<Reader> reader = new Reader(read, TIMES, &guard, &partOne,
                &partTwo, &halfSeen);
        threads.push_back((Thread*)reader.Get());
        reader->Constructor();
        ASSERT_EQ(NOERROR, reader->Start());
    }

    AutoPtr<Writer> writer = new Writer(write, TIMES, &partOne, &partTwo);
    writer->Constructor();
    ASSERT_EQ(NOERROR, writer->Start());

    ASSERT_EQ(NOERROR, writer->Join(60000));
    for (AutoPtr<Thread>& one : threads) {
        ASSERT_EQ(NOERROR, one->Join(60000));
    }

    EXPECT_EQ(0, halfSeen) << "no reader saw one changed without the other";
    EXPECT_EQ(TIMES, partOne);
    EXPECT_EQ(TIMES, partTwo);
}

/**
 * A fair pair hands what is waited for to the thread that waited longest: two
 * threads ask for the write lock in a known order while a third holds it, and
 * it is the one that asked first that takes it.
 */
/**
 * A fair pair hands what is waited for to the thread that waited longest: two
 * threads ask for the write lock in a known order while a third holds it, and it
 * is the one that asked first that takes it.
 *
 * It is asked for ROUNDS times, because a pair that does not keep the turn lets
 * whichever of the two wakes first take it, and which that is may come out the
 * same way by chance in any one round.
 */
TEST(ReentrantReadWriteLockTest, AFairPairHandsItToTheThreadThatWaitedLongest)
{
    const Integer ROUNDS = 40;

    std::deque<Integer> order;

    class Asker
        : public Thread
    {
    public:
        Asker(
            /* [in] */ ILock* write,
            /* [in] */ Integer who,
            /* [in] */ std::mutex* guard,
            /* [in] */ std::deque<Integer>* order)
            : mWrite(write)
            , mWho(who)
            , mGuard(guard)
            , mOrder(order)
        {}

        ECode Run() override
        {
            ECode ec = mWrite->Lock();
            {
                std::lock_guard<std::mutex> held(*mGuard);
                mOrder->push_back(mWho);
            }
            if (NOERROR == ec) {
                mWrite->Unlock();
            }
            return ec;
        }

    private:
        ILock* mWrite;
        Integer mWho;
        std::mutex* mGuard;
        std::deque<Integer>* mOrder;
    };

    Integer wrong = 0;
    std::mutex guard;

    for (Integer round = 0; round < ROUNDS; round++) {
        AutoPtr<IReadWriteLock> pair = NewPair(true);
        ASSERT_TRUE(nullptr != pair.Get());

        AutoPtr<ILock> write;
        ASSERT_EQ(NOERROR, pair->WriteLock(write));
        ASSERT_EQ(NOERROR, write->Lock());

        AutoPtr<Asker> first = new Asker(write, 1, &guard, &order);
        first->Constructor();
        ASSERT_EQ(NOERROR, first->Start());

        Integer queued = 0;
        while (queued < 1) {
            Thread::Sleep(1);
            EXPECT_EQ(NOERROR, pair->GetQueueLength(queued));
        }

        AutoPtr<Asker> second = new Asker(write, 2, &guard, &order);
        second->Constructor();
        ASSERT_EQ(NOERROR, second->Start());

        while (queued < 2) {
            Thread::Sleep(1);
            EXPECT_EQ(NOERROR, pair->GetQueueLength(queued));
        }

        // Both are waiting, the first of them since before the second came.
        Boolean waiting = false;
        EXPECT_EQ(NOERROR, pair->HasQueuedThreads(waiting));
        EXPECT_TRUE(waiting);

        EXPECT_EQ(NOERROR, write->Unlock());

        ASSERT_EQ(NOERROR, first->Join(10000));
        ASSERT_EQ(NOERROR, second->Join(10000));
    }

    // Two of them took it in each round, and every round it was the one that
    // asked first.
    ASSERT_EQ(ROUNDS * 2, (Integer)order.size());
    for (Integer round = 0; round < ROUNDS; round++) {
        if ((1 != order[round * 2]) || (2 != order[round * 2 + 1])) {
            wrong++;
        }
    }
    EXPECT_EQ(0, wrong) << "the one that asked first takes it";
}

/**
 * A thread that only reads does not go ahead of a thread that is already waiting
 * to write. Even a pair that is not fair makes this one exception, or a stream
 * of readers could keep that thread waiting for ever, which is what
 * java.util.concurrent.locks.ReentrantReadWriteLock keeps from happening.
 */
TEST(ReentrantReadWriteLockTest, AReaderDoesNotGoAheadOfAWriterThatIsWaiting)
{
    // One that is not fair: the exception is made even by it.
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());

    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));

    // This thread reads, which is what keeps the writer waiting.
    ASSERT_EQ(NOERROR, read->Lock());

    class Taker
        : public Thread
    {
    public:
        Taker(
            /* [in] */ ILock* lock)
            : mLock(lock)
        {}

        ECode Run() override
        {
            ECode ec = mLock->Lock();
            if (NOERROR == ec) {
                mHeld = true;
                mLock->Unlock();
            }
            return ec;
        }

        Boolean mHeld = false;

    private:
        ILock* mLock;
    };

    AutoPtr<Taker> writer = new Taker(write);
    writer->Constructor();
    ASSERT_EQ(NOERROR, writer->Start());

    Integer queued = 0;
    while (queued < 1) {
        Thread::Sleep(1);
        EXPECT_EQ(NOERROR, pair->GetQueueLength(queued));
    }
    EXPECT_FALSE(writer->mHeld);

    // A thread that only reads comes along while the one that wants to write is
    // still waiting.
    AutoPtr<Taker> reader = new Taker(read);
    reader->Constructor();
    ASSERT_EQ(NOERROR, reader->Start());

    Thread::Sleep(300);
    EXPECT_FALSE(reader->mHeld) << "it waits behind the one that wants to write";
    EXPECT_FALSE(writer->mHeld);

    Integer length = 0;
    EXPECT_EQ(NOERROR, pair->GetQueueLength(length));
    EXPECT_EQ(2, length);

    // Letting go lets the one that wants to write in first, and the one that
    // only reads after it.
    EXPECT_EQ(NOERROR, read->Unlock());

    ASSERT_EQ(NOERROR, writer->Join(10000));
    ASSERT_EQ(NOERROR, reader->Join(10000));
    EXPECT_TRUE(writer->mHeld);
    EXPECT_TRUE(reader->mHeld);
}


//--------------------------------------------------------------------------
// What java.util.concurrent.locks.ReentrantReadWriteLock and its two locks
// answer to one thread that asks everything there is to ask, and the same
// questions asked of this pair below.
//
//   p:n   make a pair that is not fair      p:nf  make one that is fair
//   p:if  IsFair()          p:rc  GetReadLockCount()
//   p:wl  IsWriteLocked()   p:wlc IsWriteLockedByCurrentThread()
//   p:rhc GetReadHoldCount()                p:whc GetWriteHoldCount()
//   p:hq  HasQueuedThreads()                p:ql  GetQueueLength()
//   r:    asked of the lock that is read with
//   w:    asked of the lock that is written with
//   l  Lock()   li LockInterruptibly()   u Unlock()   t TryLock()
//   w:MS  TryLock(MS, unit)               c NewCondition()
//   hc GetHoldCount()   hb IsHeldByCurrentThread()   il IsLocked()
//   a Await()           at:MS Await(MS, unit)        s Signal()  sa SignalAll()
//   hw HasWaiters(c)    wq GetWaitQueueLength(c)
//      2 asks about a condition of another pair, n about nothing at all
//   hqt HasQueuedThread(the thread that asks)    hqn HasQueuedThread(nothing)
//   x:n  make a second pair    x:c  a condition of its lock that is written with
//   i  interrupt the asking thread        ic is the interrupt still there
//
// The lock that is written with has no IsLocked / HasWaiters /
// GetWaitQueueLength / HasQueuedThread of its own in java - those are asked of
// the pair, and it is the pair that answered them in the table, which is the
// same thing being asked. The lock that is read with has none of them at all,
// so it is left out of the table and asked by the cases below it instead.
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
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::E_UNSUPPORTED_OPERATION_EXCEPTION) {
        return String("UnsupportedOperationException");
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

/** The milliseconds written after the colon of a step such as w:50. */
static Long MillisecondsIn(
    /* [in] */ const String& step)
{
    return (Long)atoll(step.Substring(step.IndexOf(":") + 1,
            step.GetLength()).string());
}

/** Asks the pair everything the row asks, and answers the way java did. */
static String AskOfAPair(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IReadWriteLock> pair;
    AutoPtr<IReadWriteLock> other;
    AutoPtr<ILock> read;
    AutoPtr<ILock> write;
    AutoPtr<ICondition> cond;
    AutoPtr<ICondition> theirs;
    AutoPtr<ITimeUnit> millis = Milliseconds();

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

        if (step.Equals("p:n") || step.Equals("p:nf")) {
            pair = step.Equals("p:n") ? NewPair() : NewPair(true);
            read = nullptr;
            write = nullptr;
            cond = nullptr;
            out += String("-,");
        }
        else if (step.Equals("p:if")) {
            Boolean fair = false;
            ECode ec = pair->IsFair(fair);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, fair);
            }
        }
        else if (step.Equals("p:rc")) {
            Integer count = 0;
            ECode ec = pair->GetReadLockCount(count);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, count);
            }
        }
        else if (step.Equals("p:wl")) {
            Boolean locked = false;
            ECode ec = pair->IsWriteLocked(locked);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, locked);
            }
        }
        else if (step.Equals("p:wlc")) {
            Boolean locked = false;
            ECode ec = pair->IsWriteLockedByCurrentThread(locked);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, locked);
            }
        }
        else if (step.Equals("p:rhc")) {
            Integer count = 0;
            ECode ec = pair->GetReadHoldCount(count);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, count);
            }
        }
        else if (step.Equals("p:whc")) {
            Integer count = 0;
            ECode ec = pair->GetWriteHoldCount(count);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, count);
            }
        }
        else if (step.Equals("p:hq")) {
            Boolean waiting = false;
            ECode ec = pair->HasQueuedThreads(waiting);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, waiting);
            }
        }
        else if (step.Equals("p:ql")) {
            Integer length = 0;
            ECode ec = pair->GetQueueLength(length);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, length);
            }
        }
        else if (step.StartsWith("r:") || step.StartsWith("w:")) {
            // Which of the two it is asked of: the one that is read with or
            // the one that is written with.
            Boolean ofTheWriteLock = step.StartsWith("w:");
            String what = step.Substring(2, step.GetLength());
            AutoPtr<ILock>& lock = ofTheWriteLock ? write : read;
            if (nullptr == lock) {
                if (ofTheWriteLock) {
                    pair->WriteLock(write);
                }
                else {
                    pair->ReadLock(read);
                }
            }

            if (what.Equals("l")) {
                ECode ec = lock->Lock();
                AppendWhatCameOfIt(out, ec);
            }
            else if (what.Equals("li")) {
                ECode ec = lock->LockInterruptibly();
                AppendWhatCameOfIt(out, ec);
            }
            else if (what.Equals("u")) {
                ECode ec = lock->Unlock();
                AppendWhatCameOfIt(out, ec);
            }
            else if (what.Equals("t")) {
                Boolean taken = false;
                ECode ec = lock->TryLock(&taken);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, taken);
                }
            }
            else if (what.StartsWith("w:")) {
                Boolean taken = false;
                ECode ec = lock->TryLock(MillisecondsIn(what), millis, &taken);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, taken);
                }
            }
            else if (what.Equals("c")) {
                AutoPtr<ICondition> made;
                ECode ec = lock->NewCondition(made);
                if (SUCCEEDED(ec)) {
                    cond = made;
                }
                AppendWhatCameOfIt(out, ec);
            }
            else if (what.Equals("hc")) {
                Integer count = 0;
                ECode ec = lock->GetHoldCount(count);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendHowMany(out, count);
                }
            }
            else if (what.Equals("hb")) {
                Boolean held = false;
                ECode ec = lock->IsHeldByCurrentThread(held);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, held);
                }
            }
            else if (what.Equals("il")) {
                Boolean locked = false;
                ECode ec = lock->IsLocked(locked);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, locked);
                }
            }
            else if (what.Equals("a")) {
                // Nothing at all cannot be waited on, the way java answers
                // NullPointerException when the condition is not there.
                if (nullptr == cond) {
                    AppendWhatCameOfIt(out, como::core::E_NULL_POINTER_EXCEPTION);
                    continue;
                }
                ECode ec = cond->Await();
                AppendWhatCameOfIt(out, ec);
            }
            else if (what.StartsWith("at:")) {
                if (nullptr == cond) {
                    AppendWhatCameOfIt(out, como::core::E_NULL_POINTER_EXCEPTION);
                    continue;
                }
                Boolean woken = false;
                ECode ec = cond->Await(MillisecondsIn(what), millis, &woken);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, woken);
                }
            }
            else if (what.Equals("s")) {
                if (nullptr == cond) {
                    AppendWhatCameOfIt(out, como::core::E_NULL_POINTER_EXCEPTION);
                    continue;
                }
                ECode ec = cond->Signal();
                AppendWhatCameOfIt(out, ec);
            }
            else if (what.Equals("sa")) {
                if (nullptr == cond) {
                    AppendWhatCameOfIt(out, como::core::E_NULL_POINTER_EXCEPTION);
                    continue;
                }
                ECode ec = cond->SignalAll();
                AppendWhatCameOfIt(out, ec);
            }
            else if (what.StartsWith("hw") || what.StartsWith("wq")) {
                Boolean countingWaiters = what.StartsWith("hw");
                AutoPtr<ICondition> ofThisPair = cond;
                if (what.EndsWith("2")) {
                    ofThisPair = theirs;
                }
                else if (what.EndsWith("n")) {
                    ofThisPair = nullptr;
                }
                if (countingWaiters) {
                    Boolean waiting = false;
                    ECode ec = lock->HasWaiters(ofThisPair, waiting);
                    if (FAILED(ec)) {
                        AppendWhatCameOfIt(out, ec);
                    }
                    else {
                        AppendWhatCameOfIt(out, waiting);
                    }
                }
                else {
                    Integer length = 0;
                    ECode ec = lock->GetWaitQueueLength(ofThisPair, length);
                    if (FAILED(ec)) {
                        AppendWhatCameOfIt(out, ec);
                    }
                    else {
                        AppendHowMany(out, length);
                    }
                }
            }
            else if (what.StartsWith("hqt") || what.StartsWith("hqn")) {
                AutoPtr<como::core::IThread> asked;
                if (what.StartsWith("hqt")) {
                    Thread::GetCurrentThread(&asked);
                }
                Boolean queued = false;
                ECode ec = lock->HasQueuedThread(asked, queued);
                if (FAILED(ec)) {
                    AppendWhatCameOfIt(out, ec);
                }
                else {
                    AppendWhatCameOfIt(out, queued);
                }
            }
            else {
                out += String("!UnknownStep,");
            }
        }
        else if (step.Equals("x:n")) {
            other = NewPair();
            out += String("-,");
        }
        else if (step.Equals("x:c")) {
            AutoPtr<ILock> theirWrite;
            if (nullptr != other) {
                other->WriteLock(theirWrite);
            }
            AutoPtr<ICondition> made;
            ECode ec = (nullptr == theirWrite) ?
                    como::core::E_NULL_POINTER_EXCEPTION :
                    theirWrite->NewCondition(made);
            if (SUCCEEDED(ec)) {
                theirs = made;
            }
            AppendWhatCameOfIt(out, ec);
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
            AppendWhatCameOfIt(out, Thread::Interrupted());
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfAPair
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfAPair JAVA_ANSWERED_OF_A_PAIR[] = {
    { "p:n;p:if;p:rc;p:wl;p:wlc;p:rhc;p:whc;p:hq;p:ql", "-,false,0,false,false,0,0,false,0," },
    { "p:nf;p:if;p:rc;p:wl;p:wlc;p:rhc;p:whc", "-,true,0,false,false,0,0," },
    { "p:n;r:l;p:rc;p:rhc;p:wl;p:wlc;r:u;p:rc;p:rhc", "-,-,1,1,false,false,-,0,0," },
    { "p:n;r:l;r:l;p:rc;p:rhc;r:u;p:rc;r:u;p:rc", "-,-,-,2,2,-,1,-,0," },
    { "p:n;r:u", "-,!IllegalMonitorStateException," },
    { "p:n;r:l;r:u;r:u", "-,-,-,!IllegalMonitorStateException," },
    { "p:n;r:t;p:rc;p:rhc;r:u;p:rc", "-,true,1,1,-,0," },
    { "p:n;r:t;r:t;p:rc;r:u;r:u;p:rc", "-,true,true,2,-,-,0," },
    { "p:n;r:w:0;p:rc;r:u;p:rc", "-,true,1,-,0," },
    { "p:n;r:w:-5;p:rc;r:u;p:rc", "-,true,1,-,0," },
    { "p:n;r:w:50;p:rc;p:rhc", "-,true,1,1," },
    { "p:n;w:l;p:wl;p:wlc;p:whc;w:hc;w:hb;w:il;w:u;p:wl;p:whc", "-,-,true,true,1,1,true,true,-,false,0," },
    { "p:n;w:l;w:l;p:whc;w:hc;w:u;p:whc;w:u;p:wl;p:whc", "-,-,-,2,2,-,1,-,false,0," },
    { "p:n;w:u", "-,!IllegalMonitorStateException," },
    { "p:n;w:l;w:u;w:u", "-,-,-,!IllegalMonitorStateException," },
    { "p:n;w:t;p:wl;p:whc;w:hc;w:hb;w:u;p:wl", "-,true,true,1,1,true,-,false," },
    { "p:n;w:t;w:t;p:whc;w:u;w:u;p:wl", "-,true,true,2,-,-,false," },
    { "p:n;w:w:0;p:whc;w:u;p:wl", "-,true,1,-,false," },
    { "p:n;w:w:-5;p:whc;w:u;p:wl", "-,true,1,-,false," },
    { "p:n;w:w:50;p:whc;p:wl", "-,true,1,true," },
    { "p:n;w:hc;w:hb;w:il", "-,0,false,false," },
    { "p:n;w:l;r:l;p:rc;p:rhc;p:whc;r:u;w:u;p:wl;p:rc", "-,-,-,1,1,1,-,-,false,0," },
    { "p:n;w:l;r:t;p:rc;p:rhc;r:u;w:u;p:rc", "-,-,true,1,1,-,-,0," },
    { "p:n;w:l;r:w:0;p:rc;w:u;p:rc", "-,-,true,1,-,1," },
    { "p:n;w:l;w:l;r:l;p:whc;p:rhc;r:u;w:u;w:u;p:wl", "-,-,-,-,2,1,-,-,-,false," },
    { "p:n;r:l;w:t;p:rc;p:wl;p:whc;r:u;p:rc", "-,-,false,1,false,0,-,0," },
    { "p:n;r:l;w:w:0;p:rc;p:wl;r:u;p:rc", "-,-,false,1,false,-,0," },
    { "p:n;r:l;w:w:50;p:rc;p:wl;r:u;p:rc", "-,-,false,1,false,-,0," },
    { "p:n;r:l;i;w:li;p:wl;p:rc;ic;r:u;p:rc", "-,-,-,!InterruptedException,false,1,false,-,0," },
    { "p:n;r:l;w:hc;w:hb;w:il;r:u", "-,-,0,false,false,-," },
    { "p:n;r:c", "-,!UnsupportedOperationException," },
    { "p:n;r:l;r:c", "-,-,!UnsupportedOperationException," },
    { "p:n;w:l;r:c;w:u", "-,-,!UnsupportedOperationException,-," },
    { "p:n;w:c;w:hc", "-,-,0," },
    { "p:n;w:l;w:c;w:hc;w:u", "-,-,-,1,-," },
    { "p:n;w:c;w:a", "-,-,!IllegalMonitorStateException," },
    { "p:n;w:c;w:s", "-,-,!IllegalMonitorStateException," },
    { "p:n;w:c;w:sa", "-,-,!IllegalMonitorStateException," },
    { "p:n;w:c;w:at:50", "-,-,!IllegalMonitorStateException," },
    { "p:n;r:l;w:c;w:a", "-,-,-,!IllegalMonitorStateException," },
    { "p:n;r:l;w:c;w:s;r:u", "-,-,-,!IllegalMonitorStateException,-," },
    { "p:n;r:l;w:c;w:at:50;r:u", "-,-,-,!IllegalMonitorStateException,-," },
    { "p:n;w:l;w:c;w:at:50;p:whc;w:hc;w:hb;w:u;p:wl", "-,-,-,false,1,1,true,-,false," },
    { "p:n;w:l;w:l;w:c;w:at:50;p:whc;w:hc;w:u;w:u;p:wl", "-,-,-,-,false,2,2,-,-,false," },
    { "p:n;w:l;w:c;w:s;w:hw;w:wq;w:u;p:wl", "-,-,-,-,false,0,-,false," },
    { "p:n;w:l;w:c;w:sa;w:hw;w:wq;w:u;p:wl", "-,-,-,-,false,0,-,false," },
    { "p:n;w:l;w:c;w:hw;w:wq;w:u", "-,-,-,false,0,-," },
    { "p:n;w:hw", "-,!NullPointerException," },
    { "p:n;w:wqn", "-,!NullPointerException," },
    { "p:n;w:c;w:hw;w:wq", "-,-,!IllegalMonitorStateException,!IllegalMonitorStateException," },
    { "p:n;r:l;w:c;w:hw;w:wq;r:u", "-,-,-,!IllegalMonitorStateException,!IllegalMonitorStateException,-," },
    { "p:n;x:n;x:c;w:l;w:hw2;w:wq2;w:u", "-,-,-,-,!IllegalArgumentException,!IllegalArgumentException,-," },
    { "p:n;x:n;x:c;w:hw2;w:wq2", "-,-,-,!IllegalArgumentException,!IllegalArgumentException," },
    { "p:n;x:n;w:l;x:c;w:hw2;w:wq2;w:u", "-,-,-,-,!IllegalArgumentException,!IllegalArgumentException,-," },
    { "p:n;w:hqt;w:hqn", "-,false,!NullPointerException," },
    { "p:n;w:l;w:hqt;w:u", "-,-,false,-," },
    { "p:n;r:l;w:hqt;r:u", "-,-,false,-," },
    { "p:n;i;w:li;p:wl;p:whc;ic", "-,-,!InterruptedException,false,0,false," },
    { "p:n;i;r:li;p:rc;p:rhc;ic", "-,-,!InterruptedException,0,0,false," },
    { "p:n;i;w:l;p:whc;ic;w:u;p:wl", "-,-,-,1,true,-,false," },
    { "p:n;i;w:t;p:whc;ic;w:u;p:wl", "-,-,true,1,true,-,false," },
    { "p:n;i;r:t;p:rc;ic;r:u;p:rc", "-,-,true,1,true,-,0," },
    { "p:n;i;w:w:50;p:whc;ic", "-,-,!InterruptedException,0,false," },
    { "p:n;i;r:w:50;p:rc;ic", "-,-,!InterruptedException,0,false," },
    { "p:n;i;w:w:0;p:whc;ic", "-,-,!InterruptedException,0,false," },
    { "p:n;w:l;i;w:li;p:whc;ic;w:u;p:wl", "-,-,-,!InterruptedException,1,false,-,false," },
    { "p:n;r:l;i;r:li;p:rc;ic;r:u;p:rc", "-,-,-,!InterruptedException,1,false,-,0," },
    { "p:n;w:l;i;w:w:0;p:whc;ic;w:u;p:wl", "-,-,-,!InterruptedException,1,false,-,false," },
    { "p:n;i;w:c;w:a", "-,-,-,!InterruptedException," },
    { "p:n;i;w:c;w:at:50", "-,-,-,!InterruptedException," },
    { "p:n;w:l;i;w:c;w:at:50;p:whc;ic;w:u;p:wl", "-,-,-,-,!InterruptedException,1,false,-,false," },
    { "p:n;w:l;w:l;i;w:c;w:at:50;p:whc;ic;w:u;w:u;p:wl", "-,-,-,-,-,!InterruptedException,2,false,-,-,false," },
    { "p:n;w:l;w:c;i;w:hw;ic;w:u", "-,-,-,-,false,true,-," },
    { "p:n;i;w:l;w:c;w:hw;ic;w:u", "-,-,-,-,false,true,-," },
    { "p:n;i;w:l;w:c;w:at:0;p:whc;ic;w:u", "-,-,-,-,!InterruptedException,1,false,-," },
};

/**
 * Every row of the table above, asked of this pair in the order java was asked.
 * The table was printed by a java program that put the very same questions to
 * java.util.concurrent.locks.ReentrantReadWriteLock itself, so a row that
 * disagrees is a place where this pair and that one part company.
 */
TEST(ReentrantReadWriteLockTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_PAIR) /
            sizeof(JAVA_ANSWERED_OF_A_PAIR[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfAPair(JAVA_ANSWERED_OF_A_PAIR[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_PAIR[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_PAIR[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_PAIR[i].answers;
    }
}


/**
 * Whether one certain thread is waiting, asked while a thread of our own is
 * waiting for the lock that is written with.
 */
TEST(ReentrantReadWriteLockTest, WhetherAThreadIsWaitingIsAnsweredOfThatThread)
{
    static AutoPtr<ILock> sWrite;
    static Boolean sGotIn = false;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sWrite->Lock();
            sGotIn = true;
            sWrite->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_NE(nullptr, pair.Get());
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    sWrite = write;
    sGotIn = false;

    Boolean queued = true;
    EXPECT_EQ(NOERROR, pair->HasQueuedThreads(queued));
    EXPECT_FALSE(queued) << "nobody has asked for the lock yet";

    EXPECT_EQ(NOERROR, write->Lock());

    AutoPtr<Waiter> waiter = new Waiter();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    Integer length = 0;
    for (Integer i = 0; i < 500 && length < 1; i++) {
        Thread::Sleep(10, 0);
        EXPECT_EQ(NOERROR, pair->GetQueueLength(length));
    }
    ASSERT_EQ(1, length) << "the thread did not come to wait";

    AutoPtr<como::core::IThread> self;
    ASSERT_EQ(NOERROR, Thread::GetCurrentThread(&self));

    // The thread that waits is answered as waiting; this one, which holds the
    // lock and is not waiting for it, is not.
    EXPECT_EQ(NOERROR, write->HasQueuedThread(waiter.Get(), queued));
    EXPECT_TRUE(queued);
    EXPECT_EQ(NOERROR, write->HasQueuedThread(self, queued));
    EXPECT_FALSE(queued);

    // Nothing at all is not a thread anybody can be asked about.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            write->HasQueuedThread(nullptr, queued));

    EXPECT_EQ(NOERROR, write->Unlock());
    ASSERT_EQ(NOERROR, waiter->Join(10000));
    EXPECT_TRUE(sGotIn);

    // Having been given the lock, it is not waiting for it any more.
    EXPECT_EQ(NOERROR, write->HasQueuedThread(waiter.Get(), queued));
    EXPECT_FALSE(queued);
}

/**
 * A fair pair hands the lock that is written with to the thread that has waited
 * longest for it, which is what it was made fair for.
 */
TEST(ReentrantReadWriteLockTest, AFairOneIsHandedOverInTheOrderItWasAskedFor)
{
    static AutoPtr<ILock> sWrite;
    static Integer sHandedTo[4];
    static Integer sHowMany = 0;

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
            // Enough apart that there is no doubt which of them came first.
            Thread::Sleep(40 * (mWhich + 1), 0);
            sWrite->Lock();
            sHandedTo[sHowMany++] = mWhich;
            sWrite->Unlock();
            return NOERROR;
        }

    private:
        Integer mWhich;
    };

    AutoPtr<IReadWriteLock> pair = NewPair(true);
    ASSERT_NE(nullptr, pair.Get());
    Boolean fair = false;
    ASSERT_EQ(NOERROR, pair->IsFair(fair));
    ASSERT_TRUE(fair);

    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    sWrite = write;
    sHowMany = 0;

    // Held here while every one of them comes to wait for it.
    EXPECT_EQ(NOERROR, write->Lock());

    AutoPtr<Worker> workers[4];
    for (Integer i = 0; i < 4; i++) {
        workers[i] = new Worker(i);
        workers[i]->Constructor();
        ASSERT_EQ(NOERROR, workers[i]->Start());
    }

    Integer length = 0;
    for (Integer i = 0; i < 500 && length < 4; i++) {
        Thread::Sleep(10, 0);
        EXPECT_EQ(NOERROR, pair->GetQueueLength(length));
    }
    ASSERT_EQ(4, length) << "the threads did not come to wait";

    EXPECT_EQ(NOERROR, write->Unlock());

    for (Integer i = 0; i < 4; i++) {
        ASSERT_EQ(NOERROR, workers[i]->Join(10000));
    }
    ASSERT_EQ(4, sHowMany);
    for (Integer i = 0; i < 4; i++) {
        EXPECT_EQ(i, sHandedTo[i]) << "handed to thread " << i << " in turn";
    }
}

/**
 * What the lock that is read with says of itself while threads read with it.
 *
 * java.util.concurrent.locks.ReentrantReadWriteLock.ReadLock asks none of this
 * - it has no isLocked, no getHoldCount, no hasWaiters and no hasQueuedThread,
 * and what it has to say about who reads is asked of the pair instead. So what
 * is answered here is asked against the pair: that the two agree is what this
 * case is for, and it is written here rather than in the table because two
 * threads are needed to hold the lock that is read with at once.
 */
TEST(ReentrantReadWriteLockTest, WhatTheLockThatIsReadWithSaysOfItself)
{
    static AutoPtr<ILock> sRead;
    static Boolean sReading = false;

    class Reader
        : public Thread
    {
    public:
        ECode Run() override
        {
            sRead->Lock();
            sReading = true;
            while (sReading) {
                Thread::Sleep(10, 0);
            }
            sRead->Unlock();
            return NOERROR;
        }
    };

    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_NE(nullptr, pair.Get());
    AutoPtr<ILock> read;
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    sRead = read;
    sReading = false;

    // Nothing is held yet.
    Boolean locked = true;
    Integer count = -1;
    EXPECT_EQ(NOERROR, read->IsLocked(locked));
    EXPECT_FALSE(locked);
    EXPECT_EQ(NOERROR, read->GetHoldCount(count));
    EXPECT_EQ(0, count);

    // This thread reads with it, twice.
    EXPECT_EQ(NOERROR, read->Lock());
    EXPECT_EQ(NOERROR, read->Lock());
    EXPECT_EQ(NOERROR, read->IsLocked(locked));
    EXPECT_TRUE(locked);
    EXPECT_EQ(NOERROR, read->GetHoldCount(count));
    EXPECT_EQ(2, count);
    Integer heldByEveryone = 0;
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(heldByEveryone));
    EXPECT_EQ(2, heldByEveryone);
    Integer heldByThisThread = 0;
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(heldByThisThread));
    EXPECT_EQ(2, heldByThisThread);

    // Another thread reads with it at the same time: what is counted for this
    // thread stays at two, and what is counted for everyone goes to three.
    AutoPtr<Reader> reader = new Reader();
    reader->Constructor();
    ASSERT_EQ(NOERROR, reader->Start());
    for (Integer i = 0; i < 500 && !sReading; i++) {
        Thread::Sleep(10, 0);
    }
    ASSERT_TRUE(sReading) << "the thread did not come to read";

    EXPECT_EQ(NOERROR, read->GetHoldCount(count));
    EXPECT_EQ(2, count);
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(heldByEveryone));
    EXPECT_EQ(3, heldByEveryone);
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(heldByThisThread));
    EXPECT_EQ(2, heldByThisThread);

    // No condition is its: the lock that is read with makes none, so any
    // condition anybody asks about is one of another's.
    AutoPtr<ICondition> cond;
    ASSERT_EQ(NOERROR, write->NewCondition(cond));
    Boolean waiting = false;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            read->HasWaiters(cond, waiting));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            read->GetWaitQueueLength(cond, count));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            read->HasWaiters(nullptr, waiting));

    // Whether a thread waits is answered of this one too: this thread holds
    // the lock, so it is not waiting for it.
    AutoPtr<como::core::IThread> self;
    ASSERT_EQ(NOERROR, Thread::GetCurrentThread(&self));
    Boolean queued = true;
    EXPECT_EQ(NOERROR, read->HasQueuedThread(self, queued));
    EXPECT_FALSE(queued);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            read->HasQueuedThread(nullptr, queued));

    sReading = false;
    ASSERT_EQ(NOERROR, reader->Join(10000));

    EXPECT_EQ(NOERROR, read->Unlock());
    EXPECT_EQ(NOERROR, read->Unlock());
    EXPECT_EQ(NOERROR, read->IsLocked(locked));
    EXPECT_FALSE(locked);

    // While this thread holds it, nobody may write with the other one.
    EXPECT_EQ(NOERROR, read->Lock());
    Boolean taken = true;
    EXPECT_EQ(NOERROR, write->TryLock(&taken));
    EXPECT_FALSE(taken) << "going up is not allowed";
    EXPECT_EQ(NOERROR, read->Unlock());
}

/**
 * A thread that already reads with the lock may read with it again while
 * another thread waits to write with it.
 *
 * Taking the lock that is read with a second time is not something such a
 * thread may be made to wait for: it cannot let go of what it holds while it
 * waits, and the thread that waits to write is waiting for exactly that - so
 * making the second taking wait is a deadlock, one in which neither of the two
 * ever moves again. java lets it through for that reason, and says so in as
 * many words where it looks: a thread that already holds the lock is not one
 * that has to wait its turn.
 *
 * The same is true of going down - a thread that holds the lock that is
 * written with taking the one that is read with - which is the other half of
 * this case: it too cannot let go of what it holds while it waits.
 */
TEST(ReentrantReadWriteLockTest, WhatOneAlreadyHoldsIsTakenAgainAndNotWaitedFor)
{
    static AutoPtr<ILock> sWrite;

    class WriterThatWaits
        : public Thread
    {
    public:
        ECode Run() override
        {
            ECode ec = sWrite->Lock();
            if (NOERROR != ec) {
                return ec;
            }
            return sWrite->Unlock();
        }
    };

    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_NE(nullptr, pair.Get());
    AutoPtr<ILock> read;
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    ASSERT_EQ(NOERROR, pair->WriteLock(write));

    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_NE(nullptr, millis.Get());

    //---- Reading again while a thread waits to write ---------------------

    ASSERT_EQ(NOERROR, read->Lock());

    sWrite = write;
    AutoPtr<WriterThatWaits> writer = new WriterThatWaits();
    ASSERT_EQ(NOERROR, writer->Constructor());
    ASSERT_EQ(NOERROR, writer->Start());

    // It has to be in the queue before this thread takes the lock again, or
    // there is nothing for the second taking to be made to wait for.
    Boolean waiting = false;
    for (Integer i = 0; i < 2000 && !waiting; i++) {
        Thread::Sleep(5, 0);
        EXPECT_EQ(NOERROR, write->HasQueuedThreads(waiting));
    }
    ASSERT_TRUE(waiting) << "the thread that writes did not come to wait";

    Boolean taken = false;
    EXPECT_EQ(NOERROR, read->TryLock(3000, millis, &taken));
    EXPECT_TRUE(taken) << "a thread that already reads may read again even"
            << " while another waits to write";

    if (taken) {
        EXPECT_EQ(NOERROR, read->Unlock());
    }
    EXPECT_EQ(NOERROR, read->Unlock());
    ASSERT_EQ(NOERROR, writer->Join(30000));

    //---- Going down while a thread waits to write ------------------------

    ASSERT_EQ(NOERROR, write->Lock());

    AutoPtr<WriterThatWaits> another = new WriterThatWaits();
    ASSERT_EQ(NOERROR, another->Constructor());
    ASSERT_EQ(NOERROR, another->Start());

    waiting = false;
    for (Integer i = 0; i < 2000 && !waiting; i++) {
        Thread::Sleep(5, 0);
        EXPECT_EQ(NOERROR, write->HasQueuedThreads(waiting));
    }
    ASSERT_TRUE(waiting) << "the thread that writes did not come to wait";

    taken = false;
    EXPECT_EQ(NOERROR, read->TryLock(3000, millis, &taken));
    EXPECT_TRUE(taken) << "a thread that writes may go down to reading even"
            << " while another waits to write";

    if (taken) {
        EXPECT_EQ(NOERROR, read->Unlock());
    }
    EXPECT_EQ(NOERROR, write->Unlock());
    ASSERT_EQ(NOERROR, another->Join(30000));
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/**
 * A thread that holds the write lock may also take the lock for reading (what
 * java calls downgrading), and what it takes for reading is counted against it:
 * the read count of the pair goes up and its own read hold count goes up with
 * it (ReentrantReadWriteLockTest.java: testReadAfterWriteLock,
 * testReadHoldingWriteLock2, testReadHoldingWriteLock3).
 */
TEST(ReadWriteLockTest, AThreadHoldingTheWriteLockMayAlsoTakeItForReading)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());
    AutoPtr<ILock> write;
    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    ASSERT_EQ(NOERROR, pair->ReadLock(read));

    ASSERT_EQ(NOERROR, write->Lock());
    Integer count = -1;
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(0, count) << "holding it for writing is not holding it for reading";

    ASSERT_EQ(NOERROR, read->Lock());
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(1, count) << "the read taken while writing is counted";

    Integer mine = -1;
    EXPECT_EQ(NOERROR, pair->GetReadHoldCount(mine));
    EXPECT_EQ(1, mine) << "and it is counted against this thread";

    Boolean writing = false;
    EXPECT_EQ(NOERROR, pair->IsWriteLockedByCurrentThread(writing));
    EXPECT_TRUE(writing) << "it still holds the write lock";

    // Letting go of the write and then of the read leaves nothing held.
    EXPECT_EQ(NOERROR, write->Unlock());
    EXPECT_EQ(NOERROR, read->Unlock());
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(0, count);
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(writing));
    EXPECT_FALSE(writing);
}

/**
 * While another thread holds the pair for writing, neither lock can be taken:
 * asked once the answer is no, asked with a stretch of time the answer is no
 * once that stretch is over, and a wait that may be interrupted is ended by an
 * interrupt (ReentrantReadWriteLockTest.java: testWriteTryLockWhenLocked,
 * ..._Timeout, ..._Interruptible, testReadTryLockWhenLocked,
 * testReadTryLock_Interruptible, testReadLockInterruptibly_Interruptible).
 */
TEST(ReadWriteLockTest, WhatCannotBeTakenWhileSomebodyElseHoldsItForWriting)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());
    AutoPtr<ILock> write;
    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_TRUE(nullptr != millis.Get());

    class Holding
        : public Thread
    {
    public:
        Holding(
            /* [in] */ ILock* write)
            : mWrite(write)
        {}

        ECode Run() override
        {
            mWrite->Lock();
            Thread::Sleep(1000, 0);
            mWrite->Unlock();
            return NOERROR;
        }

    private:
        ILock* mWrite;
    };

    AutoPtr<Holding> holding = new Holding(write);
    ASSERT_EQ(NOERROR, holding->Constructor());
    ASSERT_EQ(NOERROR, holding->Start());
    Thread::Sleep(150, 0);

    // Asked once: no.
    Boolean got = true;
    EXPECT_EQ(NOERROR, read->TryLock(&got));
    EXPECT_FALSE(got) << "somebody else holds it for writing";
    got = true;
    EXPECT_EQ(NOERROR, write->TryLock(&got));
    EXPECT_FALSE(got);

    // Asked with a stretch of time: no, once that stretch is over.
    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, read->TryLock(200, millis, &got));
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
    EXPECT_FALSE(got);
    EXPECT_GE(waited, 150) << "the stretch of time was waited out";

    // A wait that may be interrupted is ended by an interrupt.
    class Waiting
        : public Thread
    {
    public:
        Waiting(
            /* [in] */ ILock* lock)
            : mLock(lock)
        {}

        ECode Run() override
        {
            mAnswered = mLock->LockInterruptibly();
            return NOERROR;
        }

        ECode mAnswered = NOERROR;

    private:
        ILock* mLock;
    };

    AutoPtr<Waiting> readers[2];
    AutoPtr<ILock> locks[2] = { read, write };
    for (Integer i = 0; i < 2; i++) {
        readers[i] = new Waiting(locks[i]);
        ASSERT_EQ(NOERROR, readers[i]->Constructor());
        ASSERT_EQ(NOERROR, readers[i]->Start());
    }
    Thread::Sleep(150, 0);
    for (Integer i = 0; i < 2; i++) {
        ASSERT_EQ(NOERROR, readers[i]->Interrupt());
        ASSERT_EQ(NOERROR, readers[i]->Join(10000));
        EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, readers[i]->mAnswered)
                << "the " << (0 == i ? "read" : "write") << " wait was ended";
    }

    ASSERT_EQ(NOERROR, holding->Join(10000));
    Integer count = -1;
    EXPECT_EQ(NOERROR, pair->GetReadLockCount(count));
    EXPECT_EQ(0, count) << "nothing was taken by the ones that gave up";
    Boolean writing = true;
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(writing));
    EXPECT_FALSE(writing);
}

/**
 * The condition the write lock hands out: waiting on it without holding the
 * write lock is refused (IMSE, what java calls IllegalMonitorStateException), a
 * wait with a stretch of time runs out and answers that it was not signalled,
 * and SignalAll wakes a timed waiter and tells it that it was
 * (ReentrantReadWriteLockTest.java: testAwait_IMSE, testAwait_Timeout,
 * testSignalAll_awaitTimed).
 */
TEST(ReadWriteLockTest, TheWriteLockRefusesToWaitAndHandsBackProperly)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, write->NewCondition(condition));
    ASSERT_TRUE(nullptr != condition.Get());
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_TRUE(nullptr != millis.Get());

    // Not holding it: waiting is refused.
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION, condition->Await());

    // Holding it: a wait with a stretch of time runs out and says so.
    ASSERT_EQ(NOERROR, write->Lock());
    Boolean signalled = true;
    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, condition->Await(120, millis, &signalled));
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
    EXPECT_FALSE(signalled) << "nobody signalled";
    EXPECT_GE(waited, 100) << "the stretch of time was waited out";
    ASSERT_EQ(NOERROR, write->Unlock());

    // Handing back wakes a timed waiter, and tells it that it was signalled.
    class Waiting
        : public Thread
    {
    public:
        Waiting(
            /* [in] */ ILock* write,
            /* [in] */ ICondition* condition,
            /* [in] */ ITimeUnit* unit)
            : mWrite(write)
            , mCondition(condition)
            , mUnit(unit)
        {}

        ECode Run() override
        {
            mWrite->Lock();
            Boolean signalled = false;
            mAnswered = mCondition->Await(5000, mUnit, &signalled);
            mSignalled = signalled;
            mWrite->Unlock();
            return NOERROR;
        }

        ECode mAnswered = NOERROR;
        Boolean mSignalled = false;

    private:
        ILock* mWrite;
        ICondition* mCondition;
        ITimeUnit* mUnit;
    };

    AutoPtr<Waiting> waiting = new Waiting(write, condition, millis);
    ASSERT_EQ(NOERROR, waiting->Constructor());
    ASSERT_EQ(NOERROR, waiting->Start());
    Thread::Sleep(300, 0);

    ASSERT_EQ(NOERROR, write->Lock());
    ASSERT_EQ(NOERROR, condition->SignalAll());
    ASSERT_EQ(NOERROR, write->Unlock());
    ASSERT_EQ(NOERROR, waiting->Join(10000));
    EXPECT_EQ(NOERROR, waiting->mAnswered);
    EXPECT_TRUE(waiting->mSignalled) << "it was told it was signalled";
}

/**
 * Two things the write side refuses and two that an interrupt ends: a thread
 * holding the read lock cannot take the write lock (asked once or waiting),
 * a wait for the write lock with a stretch of time is ended by an interrupt,
 * and so is a wait on a condition through either of the timed forms
 * (ReentrantReadWriteLockTest.java: testWriteTryLockWhenReadLocked,
 * testWriteTryLock_Interruptible, testInterruptible_awaitNanos,
 * testInterruptible_awaitTimed).
 */
TEST(ReadWriteLockTest, WhatTheWriteSideRefusesAndWhatAnInterruptEnds)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());
    AutoPtr<ILock> write;
    AutoPtr<ILock> read;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    ASSERT_EQ(NOERROR, pair->ReadLock(read));
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, write->NewCondition(condition));
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&millis);
    ASSERT_TRUE(nullptr != millis.Get());

    // Holding it for reading, the write lock is out of reach - even asked once.
    ASSERT_EQ(NOERROR, read->Lock());
    Boolean got = true;
    EXPECT_EQ(NOERROR, write->TryLock(&got));
    EXPECT_FALSE(got) << "somebody holds it for reading (it is this thread)";
    ASSERT_EQ(NOERROR, read->Unlock());

    // A wait for the write lock with a stretch of time, ended by an interrupt.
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
            switch (mKind) {
                case 0: {
                    Boolean taken = false;
                    mAnswered = mLock->TryLock(5000, mUnit, &taken);
                    mTaken = taken;
                    break;
                }
                case 1: {
                    // A wait on a condition happens while the lock is held -
                    // java refuses it otherwise (IMSE), and so does this side.
                    mLock->Lock();
                    Long left = 0;
                    mAnswered = mCondition->AwaitNanos(5000000000LL, left);
                    mLock->Unlock();
                    break;
                }
                default: {
                    mLock->Lock();
                    Boolean signalled = false;
                    mAnswered = mCondition->Await(5000, mUnit, &signalled);
                    mLock->Unlock();
                    break;
                }
            }
            return NOERROR;
        }

        ECode mAnswered = NOERROR;
        Boolean mTaken = true;

    private:
        ILock* mLock;
        ICondition* mCondition;
        ITimeUnit* mUnit;
        Integer mKind;
    };

    const Integer KINDS = 3;
    AutoPtr<Waiting> waiters[KINDS];

    // One waits for the write lock, which this thread holds.
    ASSERT_EQ(NOERROR, write->Lock());
    waiters[0] = new Waiting(write, condition, millis, 0);
    ASSERT_EQ(NOERROR, waiters[0]->Constructor());
    ASSERT_EQ(NOERROR, waiters[0]->Start());
    Thread::Sleep(200, 0);
    ASSERT_EQ(NOERROR, waiters[0]->Interrupt());
    ASSERT_EQ(NOERROR, waiters[0]->Join(10000));
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, waiters[0]->mAnswered);
    EXPECT_FALSE(waiters[0]->mTaken) << "nothing was taken by a wait that gave up";
    ASSERT_EQ(NOERROR, write->Unlock());

    // And two wait on its condition - for which they take the lock themselves,
    // so this thread must not be holding it.
    for (Integer kind = 1; kind < KINDS; kind++) {
        waiters[kind] = new Waiting(write, condition, millis, kind);
        ASSERT_EQ(NOERROR, waiters[kind]->Constructor());
        ASSERT_EQ(NOERROR, waiters[kind]->Start());
    }
    Thread::Sleep(300, 0);
    for (Integer kind = 1; kind < KINDS; kind++) {
        ASSERT_EQ(NOERROR, waiters[kind]->Interrupt());
        ASSERT_EQ(NOERROR, waiters[kind]->Join(10000))
                << "kind " << kind << ": the wait was ended";
        EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, waiters[kind]->mAnswered)
                << "kind " << kind;
    }
}

/**
 * What is held of the write lock is let go of wholly while a thread waits on a
 * condition, and comes back as it was when it wakes: held once, then twice, then
 * waiting, then twice again, then nothing. Another thread sees the pair as not
 * held for writing while the first waits
 * (ReentrantReadWriteLockTest.java: testAwaitLockCount).
 */
TEST(ReadWriteLockTest, WhatIsHeldIsLetGoOfWhollyWhileWaitingAndComesBackAsItWas)
{
    AutoPtr<IReadWriteLock> pair = NewPair();
    ASSERT_TRUE(nullptr != pair.Get());
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    AutoPtr<ICondition> condition;
    ASSERT_EQ(NOERROR, write->NewCondition(condition));
    ASSERT_TRUE(nullptr != condition.Get());

    class Waiting
        : public Thread
    {
    public:
        Waiting(
            /* [in] */ ILock* write,
            /* [in] */ ICondition* condition,
            /* [in] */ IReadWriteLock* pair)
            : mWrite(write)
            , mCondition(condition)
            , mPair(pair)
        {}

        ECode Run() override
        {
            mWrite->Lock();
            mPair->GetWriteHoldCount(mHeldOnce);

            mWrite->Lock();
            mPair->GetWriteHoldCount(mHeldTwice);

            mAnswered = mCondition->Await();

            mPair->GetWriteHoldCount(mHeldAfterWake);

            mWrite->Unlock();
            mWrite->Unlock();
            mPair->GetWriteHoldCount(mHeldAtTheEnd);
            return NOERROR;
        }

        Integer mHeldOnce = -1;
        Integer mHeldTwice = -1;
        Integer mHeldAfterWake = -1;
        Integer mHeldAtTheEnd = -1;
        ECode mAnswered = NOERROR;

    private:
        ILock* mWrite;
        ICondition* mCondition;
        IReadWriteLock* mPair;
    };

    AutoPtr<Waiting> waiting = new Waiting(write, condition, pair);
    ASSERT_EQ(NOERROR, waiting->Constructor());
    ASSERT_EQ(NOERROR, waiting->Start());
    Thread::Sleep(300, 0);

    // While it waits, the pair is not held for writing by anybody.
    Boolean writing = true;
    EXPECT_EQ(NOERROR, pair->IsWriteLocked(writing));
    EXPECT_FALSE(writing) << "the wait let go of the write lock wholly";

    ASSERT_EQ(NOERROR, write->Lock());
    ASSERT_EQ(NOERROR, condition->SignalAll());
    ASSERT_EQ(NOERROR, write->Unlock());
    ASSERT_EQ(NOERROR, waiting->Join(10000));

    EXPECT_EQ(NOERROR, waiting->mAnswered);
    EXPECT_EQ(1, waiting->mHeldOnce);
    EXPECT_EQ(2, waiting->mHeldTwice);
    EXPECT_EQ(2, waiting->mHeldAfterWake) << "it came back as it was";
    EXPECT_EQ(0, waiting->mHeldAtTheEnd);
}

/**
 * The same question asked of the fair pair: an ask for the write lock that runs
 * out of time goes through the queue, and leaving it must not take the turn of
 * the thread that is still waiting for it.
 */
TEST(ReentrantReadWriteLockTest, ATimedAskThatRunsOutDoesNotTakeTheTurnOfAWriterThatWaits)
{
    static ILock* sWriteLock;
    static std::atomic<Boolean> sAsked{false};
    static std::atomic<Boolean> sGotByAsker{true};
    static std::atomic<Boolean> sGotByWaiter{false};

    AutoPtr<IReadWriteLock> pair = NewPair(true);
    ASSERT_TRUE(pair != nullptr);
    AutoPtr<ILock> write;
    ASSERT_EQ(NOERROR, pair->WriteLock(write));
    ASSERT_TRUE(write != nullptr);
    sWriteLock = write;
    sAsked = false;
    sGotByAsker = true;
    sGotByWaiter = false;

    // Held by this thread, so the next writer has to wait.
    EXPECT_EQ(NOERROR, write->Lock());

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            if (NOERROR == sWriteLock->Lock()) {
                sGotByWaiter = true;
                sWriteLock->Unlock();
            }
            return NOERROR;
        }
    };

    class AskTimed
        : public Thread
    {
    public:
        ECode Run() override
        {
            Boolean got = true;
            sWriteLock->TryLock(50, Milliseconds(), &got);
            sGotByAsker = got;
            sAsked = true;
            return NOERROR;
        }
    };

    AutoPtr<Waiter> waiter = new Waiter();
    ASSERT_EQ(NOERROR, waiter->Constructor());
    ASSERT_EQ(NOERROR, waiter->Start());

    // Given until it is queued: the count is the pair's own.
    Integer length = -1;
    for (Integer i = 0;  i < 500;  i++) {
        ASSERT_EQ(NOERROR, pair->GetQueueLength(length));
        if (length >= 1) {
            break;
        }
        Thread::Sleep(10, 0);
    }
    ASSERT_EQ(1, length) << "the writer that waits is not counted";

    AutoPtr<AskTimed> timed = new AskTimed();
    ASSERT_EQ(NOERROR, timed->Constructor());
    ASSERT_EQ(NOERROR, timed->Start());
    for (Integer i = 0;  i < 500 && !sAsked;  i++) {
        Thread::Sleep(10, 0);
    }
    ASSERT_TRUE(sAsked) << "the timed ask never came back";
    EXPECT_FALSE(sGotByAsker) << "a write lock held by another thread was taken";

    EXPECT_EQ(NOERROR, write->Unlock());
    ASSERT_EQ(NOERROR, waiter->Join(5000));
    EXPECT_TRUE(sGotByWaiter) << "the writer that waited lost its turn to an ask that ran out";
}
