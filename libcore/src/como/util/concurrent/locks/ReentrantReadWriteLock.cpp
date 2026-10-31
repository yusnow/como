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

#include "como/util/concurrent/locks/ReentrantReadWriteLock.h"

#include "como/util/concurrent/Helpers.h"

#include "como/core/Thread.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <chrono>
#include <pthread.h>

using como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {
namespace locks {

//=========================================================================
// ReadLock
//=========================================================================

COMO_INTERFACE_IMPL_LIGHT_1(LockForReading, LightRefBase, ILock);

ECode LockForReading::Constructor(
    /* [in] */ ReentrantReadWriteLock* pair)
{
    mPair = pair;
    return NOERROR;
}

ECode LockForReading::Lock()
{
    Boolean taken = false;
    Long remaining = 0;
    return mPair->Take(false, false, -1, remaining, taken);
}

ECode LockForReading::LockInterruptibly()
{
    Boolean taken = false;
    Long remaining = 0;
    return mPair->Take(false, true, -1, remaining, taken);
}

ECode LockForReading::TryLock(
    /* [out] */ Boolean* taken)
{
    Boolean got = false;
    ECode ec = mPair->TakeOnce(false, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode LockForReading::TryLock(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* taken)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    Boolean got = false;
    Long remaining = 0;
    ECode ec = mPair->Take(false, true, nanos > 0 ? nanos : 0, remaining, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode LockForReading::Unlock()
{
    return mPair->Release(false);
}

ECode LockForReading::NewCondition(
    /* [out] */ AutoPtr<ICondition>& cond)
{
    // More than one thread may hold this lock at once, so there is nothing a
    // single one of them could be woken about: java raises
    // UnsupportedOperationException from
    // java.util.concurrent.locks.ReentrantReadWriteLock.ReadLock.newCondition.
    cond = nullptr;
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode LockForReading::GetHoldCount(
    /* [out] */ Integer& count)
{
    count = mPair->ReadHoldOfCaller();
    return NOERROR;
}

ECode LockForReading::IsHeldByCurrentThread(
    /* [out] */ Boolean& held)
{
    held = (mPair->ReadHoldOfCaller() > 0);
    return NOERROR;
}

ECode LockForReading::IsFair(
    /* [out] */ Boolean& fair)
{
    return mPair->IsFair(fair);
}

ECode LockForReading::HasQueuedThreads(
    /* [out] */ Boolean& waiting)
{
    return mPair->HasQueuedThreads(waiting);
}

ECode LockForReading::GetQueueLength(
    /* [out] */ Integer& length)
{
    return mPair->GetQueueLength(length);
}

//=========================================================================
// WriteLock
//=========================================================================

COMO_INTERFACE_IMPL_LIGHT_1(LockForWriting, LightRefBase, ILock);

ECode LockForWriting::Constructor(
    /* [in] */ ReentrantReadWriteLock* pair)
{
    mPair = pair;
    return NOERROR;
}

ECode LockForWriting::Lock()
{
    Boolean taken = false;
    Long remaining = 0;
    return mPair->Take(true, false, -1, remaining, taken);
}

ECode LockForWriting::LockInterruptibly()
{
    Boolean taken = false;
    Long remaining = 0;
    return mPair->Take(true, true, -1, remaining, taken);
}

ECode LockForWriting::TryLock(
    /* [out] */ Boolean* taken)
{
    Boolean got = false;
    ECode ec = mPair->TakeOnce(true, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode LockForWriting::TryLock(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* taken)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    Boolean got = false;
    Long remaining = 0;
    ECode ec = mPair->Take(true, true, nanos > 0 ? nanos : 0, remaining, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode LockForWriting::Unlock()
{
    return mPair->Release(true);
}

ECode LockForReading::IsLocked(
    /* [out] */ Boolean& locked)
{
    locked = mPair->ReadHeldByAnybody();
    return NOERROR;
}

ECode LockForReading::HasWaiters(
    /* [in] */ ICondition* condition,
    /* [out] */ Boolean& waiting)
{
    if (nullptr == condition) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // The lock that is read with makes no conditions at all - see NewCondition,
    // which refuses to make one - so no condition anybody could hand here is
    // one of this lock's, and that is what java answers
    // IllegalArgumentException over.
    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode LockForReading::GetWaitQueueLength(
    /* [in] */ ICondition* condition,
    /* [out] */ Integer& length)
{
    if (nullptr == condition) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // No condition is one of this lock's, see HasWaiters.
    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode LockForReading::HasQueuedThread(
    /* [in] */ como::core::IThread* thread,
    /* [out] */ Boolean& queued)
{
    return mPair->HasQueuedThread(thread, queued);
}

ECode LockForWriting::IsLocked(
    /* [out] */ Boolean& locked)
{
    locked = mPair->WriteHeldByAnybody();
    return NOERROR;
}

ECode LockForWriting::HasWaiters(
    /* [in] */ ICondition* condition,
    /* [out] */ Boolean& waiting)
{
    WriteCondition* mine = nullptr;
    FAIL_RETURN(mPair->ConditionOfThisPair(condition, mine));

    std::unique_lock<std::timed_mutex> guard(mPair->mMutex);
    waiting = !mine->mQueue.empty();
    return NOERROR;
}

ECode LockForWriting::GetWaitQueueLength(
    /* [in] */ ICondition* condition,
    /* [out] */ Integer& length)
{
    WriteCondition* mine = nullptr;
    FAIL_RETURN(mPair->ConditionOfThisPair(condition, mine));

    std::unique_lock<std::timed_mutex> guard(mPair->mMutex);
    length = (Integer)mine->mQueue.size();
    return NOERROR;
}

ECode LockForWriting::HasQueuedThread(
    /* [in] */ como::core::IThread* thread,
    /* [out] */ Boolean& queued)
{
    return mPair->HasQueuedThread(thread, queued);
}

ECode LockForWriting::NewCondition(
    /* [out] */ AutoPtr<ICondition>& cond)
{
    // Whether this thread holds the lock is not asked here, the way
    // java.util.concurrent.locks.ReentrantReadWriteLock.WriteLock.newCondition
    // does not ask it either: a condition is made for a lock, not taken out of
    // it, and it is the waiting and the waking that ask who holds the lock.
    AutoPtr<WriteCondition> made = new WriteCondition();
    if (nullptr == made) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    made->Constructor(mPair);
    {
        std::unique_lock<std::timed_mutex> guard(mPair->mMutex);
        mPair->mWriteConditions.push_back(made);
    }
    cond = made;
    return NOERROR;
}

ECode LockForWriting::GetHoldCount(
    /* [out] */ Integer& count)
{
    return mPair->GetWriteHoldCount(count);
}

ECode LockForWriting::IsHeldByCurrentThread(
    /* [out] */ Boolean& held)
{
    return mPair->IsWriteLockedByCurrentThread(held);
}

ECode LockForWriting::IsFair(
    /* [out] */ Boolean& fair)
{
    return mPair->IsFair(fair);
}

ECode LockForWriting::HasQueuedThreads(
    /* [out] */ Boolean& waiting)
{
    return mPair->HasQueuedThreads(waiting);
}

ECode LockForWriting::GetQueueLength(
    /* [out] */ Integer& length)
{
    return mPair->GetQueueLength(length);
}

//=========================================================================
// WriteCondition
//=========================================================================

COMO_INTERFACE_IMPL_1(WriteCondition, SyncObject, ICondition);

ECode WriteCondition::Constructor(
    /* [in] */ ReentrantReadWriteLock* pair)
{
    mPair = pair;
    return NOERROR;
}

ECode WriteCondition::WaitFor(
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ Boolean& woken,
    /* [out] */ Long& remaining)
{
    woken = false;
    remaining = nanos;

    // An interrupt that came before the wait ends it, the way
    // java.util.concurrent.locks.Condition.await answers by raising
    // InterruptedException: the lock is still held and its hold count is
    // still what it was.
    if (interruptible && Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    std::chrono::steady_clock::time_point deadline;
    Boolean timed = (nanos >= 0);
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    std::unique_lock<std::timed_mutex> guard(mPair->mMutex);

    // The write lock is let go of wholly, and only after the mutex is held:
    // this thread is the one that held it, and letting it go under the mutex
    // is what keeps another thread from taking it in between letting it go and
    // starting to wait, which is the gap a wake-up would fall into.
    Integer held = mPair->ReleaseWriteWholly();

    WaitNode node;
    node.woke = false;
    mQueue.push_back(&node);

    Boolean interrupted = false;
    while (!node.woke) {
        if (interruptible && Thread::Interrupted()) {
            interrupted = true;
            break;
        }
        if (timed || interruptible) {
            // There is no way to wake a thread that waits on a condition
            // variable when it is interrupted, so a wait that can be
            // interrupted looks up now and then. A millisecond is short
            // enough that an interrupt is not sat on, and long enough that
            // waiting costs nothing.
            std::chrono::steady_clock::time_point until = deadline;
            if (interruptible) {
                std::chrono::steady_clock::time_point soon =
                        std::chrono::steady_clock::now()
                        + std::chrono::milliseconds(1);
                if (!timed || soon < until) {
                    until = soon;
                }
            }
            if (std::cv_status::timeout == mWoken.wait_until(guard, until)) {
                // A slice ending is not the wait ending: only the deadline
                // is.
                if (!timed || until < deadline) {
                    continue;
                }

                break;
            }
        }
        else {
            mWoken.wait(guard);
        }
    }

    woken = node.woke;
    for (auto at = mQueue.begin(); at != mQueue.end(); ++at) {
        if (*at == &node) {
            mQueue.erase(at);
            break;
        }
    }

    if (timed) {
        std::chrono::steady_clock::time_point now =
                std::chrono::steady_clock::now();
        remaining = now < deadline
                ? (Long)std::chrono::duration_cast<std::chrono::nanoseconds>(
                        deadline - now).count()
                : 0;
    }

    // The write lock is taken again as it was held before the wait, whether
    // this thread was woken, ran out of time, or was interrupted: what java
    // does before its await answers at all.
    mPair->RetakeWrite(held, guard);

    if (interrupted) {
        return E_INTERRUPTED_EXCEPTION;
    }
    return NOERROR;
}

ECode WriteCondition::Await()
{
    // An interrupt is asked about before anything else, the way
    // java.util.concurrent.locks.Condition.await answers by raising
    // InterruptedException: even before whether this thread holds the lock,
    // which is asked second.
    if (Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    if (!mPair->WriteHeldByCaller()) {
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    Boolean woken = false;
    Long remaining = 0;
    return WaitFor(true, -1, woken, remaining);
}

ECode WriteCondition::AwaitUninterruptibly()
{
    if (!mPair->WriteHeldByCaller()) {
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    Boolean woken = false;
    Long remaining = 0;
    return WaitFor(false, -1, woken, remaining);
}

ECode WriteCondition::AwaitNanos(
    /* [in] */ Long nanosTimeout,
    /* [out] */ Long& remaining)
{
    if (!mPair->WriteHeldByCaller()) {
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    // A time that is not positive waits not at all and is no error, which is
    // what java.util.concurrent.locks.Condition.awaitNanos does: what it
    // answers is not a positive number.
    if (nanosTimeout <= 0) {
        remaining = nanosTimeout;
        return NOERROR;
    }

    Boolean woken = false;
    Long left = 0;
    ECode ec = WaitFor(true, nanosTimeout, woken, left);
    if (SUCCEEDED(ec)) {
        // Woken: how much of the time was left. Not woken: how much of it was
        // spent, as a number that is not positive, which is what
        // java.util.concurrent.locks.Condition.awaitNanos answers when the
        // time ran out.
        remaining = woken ? left : -(nanosTimeout - left);
    }
    return ec;
}

ECode WriteCondition::Await(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* awoken)
{
    // Nothing to count the time in is refused before anything else is looked
    // at, the way java.util.concurrent.locks.Condition.await does: it turns
    // the time into nanoseconds before it asks who holds the lock.
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // An interrupt is asked about before the lock is, and before a time that is
    // not positive is answered: what java raises InterruptedException over.
    if (Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    if (!mPair->WriteHeldByCaller()) {
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    // A time that is not positive waits not at all and is no error, and what
    // is answered is that this thread was not woken.
    if (nanos <= 0) {
        if (nullptr != awoken) {
            *awoken = false;
        }
        return NOERROR;
    }

    Boolean woken = false;
    Long remaining = 0;
    ECode ec = WaitFor(true, nanos, woken, remaining);
    if (nullptr != awoken) {
        *awoken = woken;
    }
    return ec;
}

ECode WriteCondition::Signal()
{
    if (!mPair->WriteHeldByCaller()) {
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    {
        std::unique_lock<std::timed_mutex> guard(mPair->mMutex);
        if (!mQueue.empty()) {
            WaitNode* first = mQueue.front();
            mQueue.pop_front();
            first->woke = true;
        }
    }
    mWoken.notify_all();
    return NOERROR;
}

ECode WriteCondition::SignalAll()
{
    if (!mPair->WriteHeldByCaller()) {
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    {
        std::unique_lock<std::timed_mutex> guard(mPair->mMutex);
        while (!mQueue.empty()) {
            WaitNode* node = mQueue.front();
            mQueue.pop_front();
            node->woke = true;
        }
    }
    mWoken.notify_all();
    return NOERROR;
}

//=========================================================================
// ReentrantReadWriteLock
//=========================================================================

COMO_INTERFACE_IMPL_1(ReentrantReadWriteLock, SyncObject, IReadWriteLock);

ECode ReentrantReadWriteLock::Constructor()
{
    mWriter.store(0);
    mWriteHold = 0;
    mReadCount = 0;
    mFair = false;
    mNextTicket = 0;
    mServing = 0;

    mReadLock = new LockForReading();
    if (nullptr == mReadLock) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mReadLock->Constructor(this);

    mWriteLock = new LockForWriting();
    if (nullptr == mWriteLock) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mWriteLock->Constructor(this);
    return NOERROR;
}

ECode ReentrantReadWriteLock::Constructor(
    /* [in] */ Boolean fair)
{
    FAIL_RETURN(Constructor());
    mFair = fair;
    return NOERROR;
}

Boolean ReentrantReadWriteLock::WriteHeldByCaller()
{
    return mWriter.load(std::memory_order_acquire)
            == (unsigned long)pthread_self();
}

Integer ReentrantReadWriteLock::ReadHoldOfCaller()
{
    unsigned long self = (unsigned long)pthread_self();
    std::unique_lock<std::timed_mutex> guard(mMutex);

    auto at = mReadHolds.find(self);
    return (mReadHolds.end() == at) ? 0 : at->second;
}

Boolean ReentrantReadWriteLock::WriterShouldBlock(
    /* [in] */ Long ticket)
{
    // One that is not fair lets a thread that wants to write take the lock
    // ahead of those that were waiting.
    return mFair ? (mServing != ticket) : false;
}

Boolean ReentrantReadWriteLock::ReaderShouldBlock(
    /* [in] */ Long ticket)
{
    if (mFair) {
        return mServing != ticket;
    }

    // One that is not fair lets a thread that only reads take the lock ahead of
    // those that were waiting, but not ahead of one that waits to write: a
    // stream of readers would otherwise keep that thread waiting for ever,
    // which is the one thing even a pair that is not fair will not do, the way
    // java.util.concurrent.locks.ReentrantReadWriteLock does it.
    return !mQueue.empty() && mQueue.front().mWriting;
}

Boolean ReentrantReadWriteLock::CanTake(
    /* [in] */ Boolean writing,
    /* [in] */ unsigned long self,
    /* [in] */ Long ticket)
{
    unsigned long writer = mWriter.load(std::memory_order_acquire);

    if (writing) {
        // A thread that holds the write lock may take it again, and may take it
        // again while it still holds the read lock from having gone down: it is
        // the one that holds the write lock, so it is not waiting for itself.
        if (writer == self) {
            return true;
        }
        if (0 != writer) {
            return false;
        }

        // Nobody may write while any thread reads. This is also what refuses
        // going up: a thread that holds the read lock and no longer the write
        // lock counts among those that read, so it would wait for itself.
        if (mReadCount > 0) {
            return false;
        }
        return !WriterShouldBlock(ticket);
    }

    // Reading: nobody may read while another thread writes, but the thread
    // that writes may take the read lock as well, which is going down.
    if ((0 != writer) && (writer != self)) {
        return false;
    }

    // What this thread already holds is taken again without waiting, whether
    // the one it holds is the read lock itself or the one that is written
    // with: it cannot let go of what it holds while it waits, and what waits
    // behind it is waiting for it to let go - so making this wait is a
    // deadlock, one that no later taking or letting go can undo. java says
    // the same where it looks at this ("Make sure we're not acquiring read
    // lock reentrantly"), and lets it through for the same reason.
    if ((writer == self) || (mReadHolds.find(self) != mReadHolds.end())) {
        return true;
    }

    return !ReaderShouldBlock(ticket);
}

Boolean ReentrantReadWriteLock::CanTakeAfterAwait(
    /* [in] */ unsigned long self,
    /* [in] */ Long ticket)
{
    if (0 != mWriter.load(std::memory_order_acquire)) {
        return false;
    }

    Integer own = 0;
    auto at = mReadHolds.find(self);
    if (mReadHolds.end() != at) {
        own = at->second;
    }
    if ((mReadCount - own) > 0) {
        return false;
    }
    return !WriterShouldBlock(ticket);
}

void ReentrantReadWriteLock::LeaveQueue(
    /* [in] */ Long ticket)
{
    for (auto at = mQueue.begin(); at != mQueue.end(); ++at) {
        if (at->mTicket == ticket) {
            mQueue.erase(at);
            return;
        }
    }
}

void ReentrantReadWriteLock::LeaveTheTurn(
    /* [in] */ Long ticket)
{
    if (!mFair) {
        return;
    }
    if (mServing == ticket) {
        // It was this thread's turn: hand it on, and on past every thread that
        // left before its own turn came.
        mServing = ticket + 1;
        while (mDeparted.erase(mServing) > 0) {
            mServing++;
        }
    }
    else if (mServing < ticket) {
        // Behind the one whose turn it is: going away leaves a ticket to be
        // stepped over when the turn gets there.
        mDeparted.insert(ticket);
    }
}

Boolean ReentrantReadWriteLock::CanTakeAheadOfTheQueue(
    /* [in] */ Boolean writing,
    /* [in] */ unsigned long self)
{
    unsigned long writer = mWriter.load(std::memory_order_acquire);

    if (writing) {
        if (writer == self) {
            return true;
        }
        return (0 == writer) && (0 == mReadCount);
    }

    // Reading: nobody may read while another thread writes, but the thread that
    // writes may take the read lock as well, which is going down.
    return (0 == writer) || (writer == self);
}

ECode ReentrantReadWriteLock::TakeOnce(
    /* [in] */ Boolean writing,
    /* [out] */ Boolean& taken)
{
    taken = false;

    unsigned long self = (unsigned long)pthread_self();

    std::unique_lock<std::timed_mutex> guard(mMutex, std::defer_lock);
    if (!guard.try_lock()) {
        return NOERROR;
    }

    Boolean got = CanTakeAheadOfTheQueue(writing, self);
    if (got) {
        if (writing) {
            mWriter.store(self, std::memory_order_release);
            mWriteHold++;
        }
        else {
            mReadHolds[self]++;
            mReadCount++;
        }
    }
    taken = got;
    return NOERROR;
}

ECode ReentrantReadWriteLock::Take(
    /* [in] */ Boolean writing,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ Long& remaining,
    /* [out] */ Boolean& taken)
{
    taken = false;
    remaining = nanos;

    unsigned long self = (unsigned long)pthread_self();

    // A nanos of nothing is asking without waiting: the lock is taken if it is
    // free, and the answer comes back at once either way. More than nothing is
    // a deadline, and less than nothing waits for ever.
    Boolean timed = (nanos > 0);
    Boolean once = (0 == nanos);

    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    std::unique_lock<std::timed_mutex> guard(mMutex, std::defer_lock);
    if (once) {
        if (!guard.try_lock()) {
            remaining = 0;
            return NOERROR;
        }
    }
    else if (timed) {
        if (!guard.try_lock_until(deadline)) {
            remaining = 0;
            return NOERROR;
        }
    }
    else {
        guard.lock();
    }

    // An interrupt that came before the wait ends it, the way
    // java.util.concurrent.locks.Lock.lockInterruptibly answers by raising
    // InterruptedException.
    if (interruptible && Thread::Interrupted()) {
        remaining = 0;
        return E_INTERRUPTED_EXCEPTION;
    }

    Long ticket = mNextTicket++;
    ReadWriteWaiter waiter;
    waiter.mTicket = ticket;
    waiter.mWriting = writing;
    waiter.mThreadId = Helpers::IdOfTheThreadThatAsks();
    mQueue.push_back(waiter);

    Boolean interrupted = false;
    while (!CanTake(writing, self, ticket)) {
        if (once) {
            break;
        }
        if (interruptible && Thread::Interrupted()) {
            interrupted = true;
            break;
        }
        if (timed || interruptible) {
            // There is no way to wake a thread that waits on a condition
            // variable when it is interrupted, so a wait that can be
            // interrupted looks up now and then. A millisecond is short enough
            // that an interrupt is not sat on, and long enough that waiting
            // costs nothing.
            std::chrono::steady_clock::time_point until = deadline;
            if (interruptible) {
                std::chrono::steady_clock::time_point soon =
                        std::chrono::steady_clock::now()
                        + std::chrono::milliseconds(1);
                if (!timed || soon < until) {
                    until = soon;
                }
            }
            if (std::cv_status::timeout == mFree.wait_until(guard, until)) {
                // A slice ending is not the wait ending: only the deadline is.
                if (!timed || until < deadline) {
                    continue;
                }
                if (!CanTake(writing, self, ticket)) {
                    break;
                }
            }
        }
        else {
            mFree.wait(guard);
        }
    }

    Boolean got = CanTake(writing, self, ticket);

    // Out of the queue first, then the turn on: the thread that gives up must
    // neither be counted as waiting nor keep a turn for itself.
    LeaveQueue(ticket);
    LeaveTheTurn(ticket);

    if (got) {
        if (writing) {
            mWriter.store(self, std::memory_order_release);
            mWriteHold++;
        }
        else {
            mReadHolds[self]++;
            mReadCount++;
        }
    }

    if (timed) {
        std::chrono::steady_clock::time_point now =
                std::chrono::steady_clock::now();
        remaining = now < deadline
                ? (Long)std::chrono::duration_cast<std::chrono::nanoseconds>(
                        deadline - now).count()
                : 0;
    }

    if (!got && interrupted) {
        return E_INTERRUPTED_EXCEPTION;
    }
    taken = got;
    return NOERROR;
}

ECode ReentrantReadWriteLock::Release(
    /* [in] */ Boolean writing)
{
    unsigned long self = (unsigned long)pthread_self();

    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (writing) {
        if (mWriter.load(std::memory_order_acquire) != self) {
            return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
        }

        // Taken again and again is let go of again and again: only the last of
        // those lets another thread take it.
        if (mWriteHold > 1) {
            mWriteHold--;
            return NOERROR;
        }
        mWriteHold = 0;
        mWriter.store(0, std::memory_order_release);
    }
    else {
        auto at = mReadHolds.find(self);
        if (mReadHolds.end() == at) {
            return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
        }
        at->second--;
        mReadCount--;
        if (0 == at->second) {
            mReadHolds.erase(at);
        }
        else {
            // Another thread still cannot take the write lock while this one
            // reads more than once, so nobody is woken.
            return NOERROR;
        }
    }

    mFree.notify_all();
    return NOERROR;
}

Integer ReentrantReadWriteLock::ReleaseWriteWholly()
{
    Integer held = mWriteHold;
    mWriteHold = 0;
    mWriter.store(0, std::memory_order_release);
    mFree.notify_all();
    return held;
}

void ReentrantReadWriteLock::RetakeWrite(
    /* [in] */ Integer count,
    /* [in] */ std::unique_lock<std::timed_mutex>& guard)
{
    unsigned long self = (unsigned long)pthread_self();

    // Another thread may have taken the write lock while this one waited, so
    // taking it again waits its turn like any other taking of it, with the
    // number of times it was held before put back rather than beginning at one.
    //
    // What this thread itself holds of the read lock — which it may, from
    // having gone down — does not stand in its way here: it was held before the
    // wait as well, and letting it go is not what a wait on a condition does.
    Long ticket = mNextTicket++;
    ReadWriteWaiter waiter;
    waiter.mTicket = ticket;
    waiter.mWriting = true;
    waiter.mThreadId = Helpers::IdOfTheThreadThatAsks();
    mQueue.push_back(waiter);

    while (!CanTakeAfterAwait(self, ticket)) {
        mFree.wait(guard);
    }

    LeaveQueue(ticket);
    LeaveTheTurn(ticket);

    mWriter.store(self, std::memory_order_release);
    mWriteHold = count;
}

ECode ReentrantReadWriteLock::ReadLock(
    /* [out] */ AutoPtr<ILock>& lock)
{
    lock = mReadLock;
    return NOERROR;
}

ECode ReentrantReadWriteLock::WriteLock(
    /* [out] */ AutoPtr<ILock>& lock)
{
    lock = mWriteLock;
    return NOERROR;
}

ECode ReentrantReadWriteLock::IsFair(
    /* [out] */ Boolean& fair)
{
    fair = mFair;
    return NOERROR;
}

ECode ReentrantReadWriteLock::GetReadLockCount(
    /* [out] */ Integer& count)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    count = mReadCount;
    return NOERROR;
}

ECode ReentrantReadWriteLock::IsWriteLocked(
    /* [out] */ Boolean& locked)
{
    locked = (0 != mWriter.load(std::memory_order_acquire));
    return NOERROR;
}

ECode ReentrantReadWriteLock::IsWriteLockedByCurrentThread(
    /* [out] */ Boolean& locked)
{
    locked = WriteHeldByCaller();
    return NOERROR;
}

ECode ReentrantReadWriteLock::GetReadHoldCount(
    /* [out] */ Integer& count)
{
    count = ReadHoldOfCaller();
    return NOERROR;
}

ECode ReentrantReadWriteLock::GetWriteHoldCount(
    /* [out] */ Integer& count)
{
    if (!WriteHeldByCaller()) {
        count = 0;
        return NOERROR;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);
    count = mWriteHold;
    return NOERROR;
}

ECode ReentrantReadWriteLock::HasQueuedThreads(
    /* [out] */ Boolean& waiting)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    waiting = !mQueue.empty();
    return NOERROR;
}

ECode ReentrantReadWriteLock::GetQueueLength(
    /* [out] */ Integer& length)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    length = (Integer)mQueue.size();
    return NOERROR;
}

Boolean ReentrantReadWriteLock::ReadHeldByAnybody()
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    return (mReadCount > 0);
}

Boolean ReentrantReadWriteLock::WriteHeldByAnybody()
{
    return (0 != mWriter.load(std::memory_order_acquire));
}

ECode ReentrantReadWriteLock::HasQueuedThread(
    /* [in] */ como::core::IThread* thread,
    /* [out] */ Boolean& queued)
{
    if (nullptr == thread) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long id = 0;
    FAIL_RETURN(thread->GetId(id));

    std::unique_lock<std::timed_mutex> guard(mMutex);
    for (const ReadWriteWaiter& waiter : mQueue) {
        if (waiter.mThreadId == id) {
            queued = true;
            return NOERROR;
        }
    }
    queued = false;
    return NOERROR;
}

ECode ReentrantReadWriteLock::ConditionOfThisPair(
    /* [in] */ ICondition* condition,
    /* [out] */ WriteCondition*& ofThisPair)
{
    if (nullptr == condition) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);
    for (AutoPtr<WriteCondition>& made : mWriteConditions) {
        if ((ICondition*)made.Get() == condition) {
            ofThisPair = made;
            break;
        }
    }
    if (nullptr == ofThisPair) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // Whether the lock is held is asked last of the three, the way java asks
    // it: it looks at the condition first, and at who holds the lock only when
    // the condition is one of this pair's.
    if (!WriteHeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
    return NOERROR;
}

}  // namespace locks
}  // namespace concurrent
}  // namespace util
}  // namespace como
