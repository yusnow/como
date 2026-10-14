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

    // Nor can one be made by a thread that does not hold the write lock.
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, write->NewCondition(none));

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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
