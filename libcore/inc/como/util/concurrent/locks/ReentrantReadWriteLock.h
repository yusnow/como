//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#ifndef COMO_UTIL_CONCURRENT_LOCKS_REENTRANTREADWRITELOCK_H_
#define COMO_UTIL_CONCURRENT_LOCKS_REENTRANTREADWRITELOCK_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.locks.ICondition.h"
#include "como.util.concurrent.locks.ILock.h"
#include "como.util.concurrent.locks.IReadWriteLock.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <set>
#include <mutex>
#include <vector>
#include <unordered_map>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace locks {

class ReentrantReadWriteLock;

/**
 * One thread that waits for one of the two locks, in the order the threads
 * came. Whether it waits to write or to read is kept, because a thread that
 * only reads is let take the lock ahead of those that were waiting before it,
 * but not ahead of one that waits to write: that one would otherwise be
 * pushed aside for ever by a stream of readers.
 */
struct ReadWriteWaiter
{
    Long mTicket;

    Boolean mWriting;

    /**
     * Who waits, by the number Helpers::IdOfTheThreadThatAsks answers, kept so
     * that ILock::HasQueuedThread can be answered.
     */
    Long mThreadId;
};

/**
 * The lock that is read with, see IReadWriteLock::ReadLock. More than one
 * thread may hold it at once, and it is one and the same lock every time it is
 * asked for.
 *
 * It is not a coclass of its own: it is made by the pair it belongs to and
 * means nothing without it, and it is held on to by whoever asks for it the
 * way any other object handed over is.
 */
class LockForReading
    : public LightRefBase
    , public ILock
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ReentrantReadWriteLock* pair);

    ECode Lock() override;

    ECode LockInterruptibly() override;

    ECode TryLock(
        /* [out] */ Boolean* taken = nullptr) override;

    ECode TryLock(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* taken = nullptr) override;

    ECode Unlock() override;

    ECode NewCondition(
        /* [out] */ AutoPtr<ICondition>& cond) override;

    ECode GetHoldCount(
        /* [out] */ Integer& count) override;

    ECode IsHeldByCurrentThread(
        /* [out] */ Boolean& held) override;

    ECode IsFair(
        /* [out] */ Boolean& fair) override;

    ECode HasQueuedThreads(
        /* [out] */ Boolean& waiting) override;

    ECode GetQueueLength(
        /* [out] */ Integer& length) override;

    ECode IsLocked(
        /* [out] */ Boolean& locked) override;

    ECode HasWaiters(
        /* [in] */ ICondition* condition,
        /* [out] */ Boolean& waiting) override;

    ECode GetWaitQueueLength(
        /* [in] */ ICondition* condition,
        /* [out] */ Integer& length) override;

    ECode HasQueuedThread(
        /* [in] */ como::core::IThread* thread,
        /* [out] */ Boolean& queued) override;

private:
    ReentrantReadWriteLock* mPair;
};

/**
 * The lock that is written with, see IReadWriteLock::WriteLock. One thread
 * holds it at a time, and nobody may hold either of the two while it is held.
 */
class LockForWriting
    : public LightRefBase
    , public ILock
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ReentrantReadWriteLock* pair);

    ECode Lock() override;

    ECode LockInterruptibly() override;

    ECode TryLock(
        /* [out] */ Boolean* taken = nullptr) override;

    ECode TryLock(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* taken = nullptr) override;

    ECode Unlock() override;

    ECode NewCondition(
        /* [out] */ AutoPtr<ICondition>& cond) override;

    ECode GetHoldCount(
        /* [out] */ Integer& count) override;

    ECode IsHeldByCurrentThread(
        /* [out] */ Boolean& held) override;

    ECode IsFair(
        /* [out] */ Boolean& fair) override;

    ECode HasQueuedThreads(
        /* [out] */ Boolean& waiting) override;

    ECode GetQueueLength(
        /* [out] */ Integer& length) override;

    ECode IsLocked(
        /* [out] */ Boolean& locked) override;

    ECode HasWaiters(
        /* [in] */ ICondition* condition,
        /* [out] */ Boolean& waiting) override;

    ECode GetWaitQueueLength(
        /* [in] */ ICondition* condition,
        /* [out] */ Integer& length) override;

    ECode HasQueuedThread(
        /* [in] */ como::core::IThread* thread,
        /* [out] */ Boolean& queued) override;

private:
    ReentrantReadWriteLock* mPair;
};

/**
 * One set of threads that wait on the same condition of the lock that is
 * written with, made by LockForWriting::NewCondition. What waits here is woken only
 * by Signal or SignalAll on this one, and while it waits the write lock is let
 * go of wholly; taking it again afterwards waits its turn like any other
 * taking of it.
 */
class WriteCondition
    : public SyncObject
    , public ICondition
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ReentrantReadWriteLock* pair);

    ECode Await() override;

    ECode AwaitUninterruptibly() override;

    ECode AwaitNanos(
        /* [in] */ Long nanosTimeout,
        /* [out] */ Long& remaining) override;

    ECode Await(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* awoken = nullptr) override;

    ECode Signal() override;

    ECode SignalAll() override;

private:
    /**
     * Waits until woken, until nanos nanoseconds have gone by (a negative
     * nanos waits for ever), and no further than an interrupt of this thread
     * when interruptible.
     */
    ECode WaitFor(
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& woken,
        /* [out] */ Long& remaining);

    /** One thread that waits here, in the order it came. */
    struct WaitNode
    {
        Boolean woke;
    };

private:
    ReentrantReadWriteLock* mPair;

    /** The threads that wait here, in the order they came. */
    std::deque<WaitNode*> mQueue;

    friend class LockForWriting;

    std::condition_variable_any mWoken;
};

/**
 * A pair of locks over the same thing — one that any number of threads may
 * hold at once as long as none of them means to change it, and one that a
 * single thread holds to change it — the counterpart of
 * java.util.concurrent.locks.ReentrantReadWriteLock, see libcore/luni
 * java/util/concurrent/locks/ReentrantReadWriteLock.java.
 *
 * Both may be taken again by the thread that holds them, and have to be let go
 * of as many times as they were taken. A thread that holds the one that is
 * written with may also take the one that is read, which is going down; a
 * thread that holds the one that is read may not take the one that is written
 * with, which is going up and would be a thread waiting for itself, so asking
 * for it without waiting is answered as false.
 *
 * One that is fair hands what is waited for to the thread that has waited
 * longest. One that is not lets a thread that comes along take it ahead of
 * threads that were waiting, with one exception that even it makes: a thread
 * that only reads does not push ahead of a thread that is already waiting to
 * write, or a stream of readers could keep that thread waiting for ever.
 */
class COM_PUBLIC ReentrantReadWriteLock
    : public SyncObject
    , public IReadWriteLock
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ Boolean fair);

    ECode ReadLock(
        /* [out] */ AutoPtr<ILock>& lock) override;

    ECode WriteLock(
        /* [out] */ AutoPtr<ILock>& lock) override;

    ECode IsFair(
        /* [out] */ Boolean& fair) override;

    ECode GetReadLockCount(
        /* [out] */ Integer& count) override;

    ECode IsWriteLocked(
        /* [out] */ Boolean& locked) override;

    ECode IsWriteLockedByCurrentThread(
        /* [out] */ Boolean& locked) override;

    ECode GetReadHoldCount(
        /* [out] */ Integer& count) override;

    ECode GetWriteHoldCount(
        /* [out] */ Integer& count) override;

    ECode HasQueuedThreads(
        /* [out] */ Boolean& waiting) override;

    ECode GetQueueLength(
        /* [out] */ Integer& length) override;

private:
    /**
     * Takes one of the two locks for the calling thread, waiting no longer
     * than nanos nanoseconds (a nanos of nothing asks once without waiting,
     * and a negative one waits for ever), and letting an interrupt end the
     * wait when interruptible. Answers through taken whether the lock was
     * taken and through remaining how much of the time was left.
     */
    ECode Take(
        /* [in] */ Boolean writing,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Long& remaining,
        /* [out] */ Boolean& taken);

    /**
     * Asks for one of the two locks once, there and then, and takes it ahead of
     * threads that were waiting for it — on a fair pair as much as on one that
     * is not, which is what java.util.concurrent.locks.ReentrantReadWriteLock
     * does with tryLock and says of itself in
     * java/util/concurrent/locks/ReentrantReadWriteLock.java. Only a fair turn
     * is kept out of its way.
     *
     * Answers through taken whether the lock was taken.
     */
    ECode TakeOnce(
        /* [in] */ Boolean writing,
        /* [out] */ Boolean& taken);

    /**
     * Answers whether the calling thread may take one of the two locks, asking
     * nothing about who is waiting: only whether the other lock is held, and by
     * whom. The mutex is held.
     */
    Boolean CanTakeAheadOfTheQueue(
        /* [in] */ Boolean writing,
        /* [in] */ unsigned long self);

    /**
     * Lets the calling thread's hold on one of the two locks go. A hold taken
     * more than once is let go of once, and only the last of those lets
     * another thread take it.
     *
     * Returns E_ILLEGAL_MONITOR_STATE_EXCEPTION when the calling thread does
     * not hold that one, the way
     * java.util.concurrent.locks.ReentrantReadWriteLock answers by raising
     * IllegalMonitorStateException.
     */
    ECode Release(
        /* [in] */ Boolean writing);

    /**
     * Answers whether the calling thread may take one of the two locks now.
     * The mutex is held.
     */
    Boolean CanTake(
        /* [in] */ Boolean writing,
        /* [in] */ unsigned long self,
        /* [in] */ Long ticket);

    /**
     * Answers whether the calling thread may take the write lock again after a
     * wait on a condition. It is CanTake without counting what this thread
     * itself holds of the read lock: a thread that went down holds the read
     * lock while it waits, and it held it before the wait as well, so
     * counting it would be a thread waiting for itself. The mutex is held.
     */
    Boolean CanTakeAfterAwait(
        /* [in] */ unsigned long self,
        /* [in] */ Long ticket);

    /**
     * Answers whether a thread that wants to write and waits on ticket has to
     * wait for those that came before it. The mutex is held.
     */
    Boolean WriterShouldBlock(
        /* [in] */ Long ticket);

    /**
     * Answers whether a thread that wants to read and waits on ticket has to
     * wait for those that came before it. The mutex is held.
     */
    Boolean ReaderShouldBlock(
        /* [in] */ Long ticket);

    /** Takes this thread out of the queue of those that wait. The mutex is held. */
    void LeaveQueue(
        /* [in] */ Long ticket);

    /**
     * Hands the turn on for the thread that held ticket, or marks the ticket
     * as one to step over when that thread left before its turn came. The
     * mutex is held by the caller.
     */
    void LeaveTheTurn(
        /* [in] */ Long ticket);

    /**
     * Lets the write lock go wholly, however many times this thread had taken
     * it, and answers how many times that was, so that another thread may take
     * it while this one waits on a condition. The mutex is held by the caller.
     */
    Integer ReleaseWriteWholly();

    /**
     * Takes the write lock count times again, the way it was held before
     * ReleaseWriteWholly let it go. The mutex is held by the caller, and it is
     * waited on: another thread may hold it now, and this thread has to wait
     * for it to be let go of, the same way it waits in Take.
     */
    void RetakeWrite(
        /* [in] */ Integer count,
        /* [in] */ std::unique_lock<std::timed_mutex>& guard);

    /** The number handed to the next thread that waits. */
    Long NextTicket();

    /** Answers how many times the calling thread holds the read lock. */
    Integer ReadHoldOfCaller();

    /** Answers whether the calling thread holds the write lock. */
    Boolean WriteHeldByCaller();

    /** Answers whether any thread at all holds the lock that is read with. */
    Boolean ReadHeldByAnybody();

    /** Answers whether any thread at all holds the lock that is written with. */
    Boolean WriteHeldByAnybody();

    /**
     * Answers whether the thread is waiting to take either of the two locks,
     * which is what ILock::HasQueuedThread asks of a view of this pair.
     */
    ECode HasQueuedThread(
        /* [in] */ como::core::IThread* thread,
        /* [out] */ Boolean& queued);

    /**
     * Answers the condition when it is one the lock that is written with made,
     * and refuses when it is not: nothing at all, or one of another pair's.
     * Whether the lock is held is asked last, the way java asks it. The mutex
     * is taken and let go of within the call, so the caller must not hold it.
     */
    ECode ConditionOfThisPair(
        /* [in] */ ICondition* condition,
        /* [out] */ WriteCondition*& ofThisPair);

private:
    /**
     * Guards everything below it, and nothing else: it is taken and let go of
     * within each call, and is never held while either lock is held, so that
     * asking how many threads are waiting does not have to wait for whoever
     * holds a lock. It can be waited for with a deadline, which asking for a
     * lock for no longer than a stretch of time needs.
     */
    std::timed_mutex mMutex;

    /** Woken when a lock is let go of, so that those who wait look again. */
    std::condition_variable_any mFree;

    /** The thread that holds the write lock, zero when nobody does. */
    std::atomic<unsigned long> mWriter;

    /** How many times the thread that holds the write lock has taken it. */
    Integer mWriteHold;

    /** How many times each thread holds the read lock. */
    std::unordered_map<unsigned long, Integer> mReadHolds;

    /**
     * How many times the read lock is held, counting every thread together,
     * which is what GetReadLockCount answers.
     */
    Integer mReadCount;

    Boolean mFair;

    /** The number handed to the next thread that waits. */
    Long mNextTicket;

    /** Whose turn it is to take a lock from a fair pair. */
    Long mServing;

    /** The tickets of the threads that left the queue before their turn came,
     * to be stepped over when the turn gets to where they would have been
     * served. */
    std::set<Long> mDeparted;

    /** The threads that wait, in the order they came. */
    std::deque<ReadWriteWaiter> mQueue;

    /**
     * The conditions the lock that is written with has made, kept so that
     * ILock::HasWaiters and ILock::GetWaitQueueLength can tell one of this
     * pair's from one of another's - which java answers
     * IllegalArgumentException over.
     */
    std::vector<AutoPtr<WriteCondition>> mWriteConditions;

    /**
     * The two locks themselves. They belong to this pair, which holds on to
     * them, so they are never let go of before it is.
     */
    AutoPtr<LockForReading> mReadLock;

    AutoPtr<LockForWriting> mWriteLock;

    friend class LockForReading;
    friend class LockForWriting;
    friend class WriteCondition;
};

}  // namespace locks
}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_LOCKS_REENTRANTREADWRITELOCK_H_
