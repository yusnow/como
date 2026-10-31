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

#ifndef COMO_UTIL_CONCURRENT_LOCKS_REENTRANTLOCK_H_
#define COMO_UTIL_CONCURRENT_LOCKS_REENTRANTLOCK_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.locks.ICondition.h"
#include "como.util.concurrent.locks.ILock.h"

#include "como.core.IThread.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <set>
#include <mutex>
#include <vector>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace locks {

class ReentrantLock;

/**
 * One thread that waits on a condition. Each thread that waits puts one of
 * these of its own into the queue of the condition, and Signal wakes the one
 * at the front of that queue by setting woke: a wake cannot be taken by
 * another thread that happens to be waiting on the same condition, which is
 * what a single counter shared by all of them would let happen.
 */
struct WaitNode
{
    Boolean woke;
};

/**
 * One set of threads that wait on the same lock for the same thing, made by
 * ReentrantLock::NewCondition. What waits here is woken only by Signal or
 * SignalAll on this one, and not by what is woken on another condition of the
 * same lock.
 */
class COM_PUBLIC Condition
    : public SyncObject
    , public ICondition
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ReentrantLock* lock);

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
     * nanos waits for ever), or - when interruptible - until an interrupt
     * comes. Answers through woken whether this thread was woken by Signal or
     * SignalAll rather than by the time running out, and through remaining
     * how much of the time was left, which is not a positive number when it
     * ran out.
     *
     * The lock must be held by the calling thread, which the caller has
     * checked; it is let go of while this thread waits, wholly and not just
     * once, and taken again as many times as it was held before the call, so
     * that what the thread had locked before it waited is still locked when
     * it goes on.
     */
    ECode WaitFor(
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& woken,
        /* [out] */ Long& remaining);

    /** Wakes the thread of one node and takes it out of the queue. */
    void Wake(
        /* [in] */ WaitNode* node);

    ReentrantLock* mLock;

    /** The threads that wait here, in the order they came. */
    std::deque<WaitNode*> mQueue;

    std::condition_variable_any mWoken;

    friend class ReentrantLock;
};

/**
 * A lock that the thread which holds it may take again without putting itself
 * to sleep, the counterpart of
 * java.util.concurrent.locks.ReentrantLock, see libcore/luni
 * java/util/concurrent/locks/ReentrantLock.java.
 *
 * How many times the thread that holds it has taken it is kept, and it has to
 * be let go of as many times before another thread may take it, which is what
 * makes it a lock that can be taken again rather than a plain one: a stretch
 * of work that takes the lock may call into another that takes it too.
 *
 * A fair one hands the lock to the thread that has waited longest; one that is
 * not lets a thread that comes along take it ahead of threads that were
 * waiting, which is quicker and lets a thread starve.
 */
class COM_PUBLIC ReentrantLock
    : public SyncObject
    , public ILock
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ Boolean fair);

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
    /**
     * Takes the lock for the calling thread, waiting no longer than nanos
     * nanoseconds (a negative nanos waits for ever), and letting an interrupt
     * end the wait when interruptible. Answers through taken whether the lock
     * was taken and through remaining how much of the time was left.
     */
    ECode Take(
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Long& remaining,
        /* [out] */ Boolean& taken);

    /**
     * Answers whether the calling thread holds this lock.
     */
    Boolean HeldByCaller();

    /**
     * Lets the calling thread's hold on this lock go wholly, however many
     * times it had taken it, and answers how many times that was, so that
     * another thread may take the lock while this one waits on a condition.
     * The mutex is held by the caller.
     */
    Integer ReleaseWholly();

    /**
     * Takes the lock count times for the calling thread again, the way it was
     * held before ReleaseWholly let it go. The mutex is held by the caller,
     * and it is waited on: another thread may hold the lock now, and this
     * thread has to wait for it to be let go of, the same way it waits in
     * Take.
     */
    void Retake(
        /* [in] */ Integer count,
        /* [in] */ std::unique_lock<std::timed_mutex>& guard);

    /**
     * Answers the condition when it is one this lock made, and refuses when it
     * is not: nothing at all, one that belongs to another lock, or one that
     * this thread does not hold the lock for. The mutex is taken and let go of
     * within the call, so the caller must not hold it.
     */
    ECode ConditionOfThisLock(
        /* [in] */ ICondition* condition,
        /* [out] */ Condition*& ofThisLock);

    /**
     * Takes the calling thread out of mQueuedIds and mQueued. The mutex is held
     * by the caller.
     */
    void TakeOutOfTheQueueOfThoseWhoWait();

    /**
     * Marks the thread that held ticket as gone from the queue of a fair lock:
     * the turn moves on when it was that thread's turn, and the ticket is kept
     * among those to step over when it was not - so that a thread that gives up
     * neither keeps a turn for itself nor takes the turn of the thread in front
     * of it. The mutex is held by the caller.
     */
    void LeaveTheQueue(
        /* [in] */ Long ticket);

    /**
     * The number Thread::GetId answers for the thread that asks, remembered so
     * that asking for it again costs nothing: it does not change while the
     * thread lasts.
     */
    static Long IdOfCaller();

    /**
     * Answers whether the thread that waits on ticket may take the lock now:
     * nobody holds it, and, when this lock is fair, that thread's turn has
     * come.
     */
    Boolean CanTake(
        /* [in] */ Long ticket);

    /**
     * Notes the calling thread as the holder of the lock. The mutex is held.
     */
    void Seize();

    /**
     * Guards everything below it, and nothing else: it is taken and let go of
     * within each call, and is never held while the lock itself is held, so
     * that asking how many threads are waiting does not have to wait for
     * whoever holds the lock. It can be waited for with a deadline, which
     * asking for the lock for no longer than a stretch of time needs.
     */
    std::timed_mutex mMutex;

    /** Woken when the lock is let go of, so that those who wait look again. */
    std::condition_variable_any mFree;

    /** The thread that holds the lock, zero when nobody does. */
    std::atomic<unsigned long> mOwner;

    /**
     * How many times the thread that holds the lock has taken it. Only ever
     * read or written by the thread that holds it, so it needs no lock of its
     * own: no other thread may hold the lock while that one does.
     */
    Integer mHoldCount;

    Boolean mFair;

    /** The number handed to the next thread that waits for a fair lock. */
    Long mNextTicket;

    /** Whose turn it is to take a fair lock. */
    Long mServing;

    /**
     * The tickets of the threads that left the queue before their turn came.
     * A fair lock hands its turns out in the order the numbers were taken, and
     * a thread that goes away before its turn has to be stepped over when the
     * turn comes to where it would have been served - otherwise the turn is
     * kept for a thread that has gone and every thread behind it waits for
     * ever.
     */
    std::set<Long> mDeparted;

    /** How many threads are waiting to take the lock. */
    Integer mQueued;

    /**
     * Which threads those are, by the number Thread::GetId answers, in no
     * order that anybody may lean on. Kept so that HasQueuedThread can be
     * answered; a thread puts its number here when it starts waiting to take
     * the lock and takes it out again when it stops.
     */
    std::vector<Long> mQueuedIds;

    /**
     * The conditions this lock has made, kept so that HasWaiters and
     * GetWaitQueueLength can tell one of this lock's from a condition of
     * another lock's - which java answers IllegalArgumentException over. A
     * condition is held here for as long as it is held anywhere.
     */
    std::vector<AutoPtr<Condition>> mConditions;

    friend class Condition;
};

}  // namespace locks
}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_LOCKS_REENTRANTLOCK_H_
