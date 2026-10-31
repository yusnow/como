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

#include "como/util/concurrent/locks/ReentrantLock.h"

#include "como/core/Thread.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como/util/concurrent/Helpers.h"

#include <chrono>
#include <pthread.h>

using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {
namespace locks {

//=========================================================================
// Condition
//=========================================================================

COMO_INTERFACE_IMPL_1(Condition, SyncObject, ICondition);

ECode Condition::Constructor(
    /* [in] */ ReentrantLock* lock)
{
    mLock = lock;
    return NOERROR;
}

void Condition::Wake(
    /* [in] */ WaitNode* node)
{
    for (auto at = mQueue.begin(); at != mQueue.end(); ++at) {
        if (*at == node) {
            mQueue.erase(at);
            break;
        }
    }
    node->woke = true;
}

ECode Condition::WaitFor(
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
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    std::chrono::steady_clock::time_point deadline;
    Boolean timed = (nanos >= 0);
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    std::unique_lock<std::timed_mutex> guard(mLock->mMutex);

    // The lock is let go of wholly, and only after the mutex is held: this
    // thread is the one that held the lock, and letting it go under the mutex
    // is what keeps another thread from taking the lock in between letting it
    // go and starting to wait, which is the gap a wake-up would fall into.
    Integer held = mLock->ReleaseWholly();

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
    Wake(&node);

    if (timed) {
        std::chrono::steady_clock::time_point now =
                std::chrono::steady_clock::now();
        remaining = now < deadline
                ? (Long)std::chrono::duration_cast<std::chrono::nanoseconds>(
                        deadline - now).count()
                : 0;
    }

    // The lock is taken again as it was held before the wait, whether this
    // thread was woken, ran out of time, or was interrupted: what java does
    // before its await answers at all.
    mLock->Retake(held, guard);

    if (interrupted) {
        return como::core::E_INTERRUPTED_EXCEPTION;
    }
    return NOERROR;
}

ECode Condition::Await()
{
    // An interrupt is asked about before anything else, the way
    // java.util.concurrent.locks.Condition.await answers by raising
    // InterruptedException: even before whether this thread holds the lock,
    // which is asked second.
    if (Thread::Interrupted()) {
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    Boolean woken = false;
    Long remaining = 0;
    if (!mLock->HeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
    return WaitFor(true, -1, woken, remaining);
}

ECode Condition::AwaitUninterruptibly()
{
    Boolean woken = false;
    Long remaining = 0;
    if (!mLock->HeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
    return WaitFor(false, -1, woken, remaining);
}

ECode Condition::AwaitNanos(
    /* [in] */ Long nanosTimeout,
    /* [out] */ Long& remaining)
{
    // An interrupt is asked about before anything else, even before whether
    // this thread holds the lock and before a time that is not positive is
    // answered: what java raises InterruptedException over, and it raises it
    // over a wait of no time at all too.
    if (Thread::Interrupted()) {
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    if (!mLock->HeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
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

ECode Condition::Await(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* awoken)
{
    // Nothing to count the time in is refused before anything else is looked
    // at, the way java.util.concurrent.locks.Condition.await does: it turns
    // the time into nanoseconds before it asks who holds the lock.
    if (nullptr == unit) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // An interrupt is asked about before the lock is, and before a time that
    // is not positive is answered: what java raises InterruptedException over.
    if (Thread::Interrupted()) {
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    if (!mLock->HeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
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

ECode Condition::Signal()
{
    if (!mLock->HeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
    {
        std::unique_lock<std::timed_mutex> guard(mLock->mMutex);
        if (!mQueue.empty()) {
            WaitNode* first = mQueue.front();
            mQueue.pop_front();
            first->woke = true;
        }
    }
    mWoken.notify_all();
    return NOERROR;
}

ECode Condition::SignalAll()
{
    if (!mLock->HeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
    {
        std::unique_lock<std::timed_mutex> guard(mLock->mMutex);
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
// ReentrantLock
//=========================================================================

COMO_INTERFACE_IMPL_1(ReentrantLock, SyncObject, ILock);

ECode ReentrantLock::Constructor()
{
    mOwner.store(0);
    mHoldCount = 0;
    mFair = false;
    mNextTicket = 0;
    mServing = 0;
    mQueued = 0;
    return NOERROR;
}

ECode ReentrantLock::Constructor(
    /* [in] */ Boolean fair)
{
    Constructor();
    mFair = fair;
    return NOERROR;
}

Boolean ReentrantLock::HeldByCaller()
{
    return mOwner.load(std::memory_order_acquire)
            == (unsigned long)pthread_self();
}

Long ReentrantLock::IdOfCaller()
{
    return Helpers::IdOfTheThreadThatAsks();
}

Boolean ReentrantLock::CanTake(
    /* [in] */ Long ticket)
{
    if (0 != mOwner.load(std::memory_order_acquire)) {
        return false;
    }
    if (mFair) {
        return mServing == ticket;
    }
    return true;
}

void ReentrantLock::Seize()
{
    mOwner.store((unsigned long)pthread_self(), std::memory_order_release);
    mHoldCount = 1;
}

ECode ReentrantLock::Take(
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ Long& remaining,
    /* [out] */ Boolean& taken)
{
    taken = false;
    remaining = nanos;

    unsigned long self = (unsigned long)pthread_self();

    // An interrupt that came before the taking of it ends it, the way
    // java.util.concurrent.locks.ReentrantLock answers by raising
    // InterruptedException. It is asked about before the lock is taken, and
    // that includes the taking of it again by a thread that already holds it:
    // java asks whether the thread has been interrupted first and only then
    // whether it may take the lock, so a thread that comes holding an
    // interrupt is answered about the interrupt and takes the lock not at
    // all, whether the lock is free, held by another, or held by itself.
    //
    // Asking for the lock without waiting - TryLock - is not ended by an
    // interrupt, which is why interruptible is false for it: java's tryLock
    // takes the lock ahead of everything else whatever has been asked of the
    // thread.
    if (interruptible && Thread::Interrupted()) {
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    // A thread that holds the lock may take it again without waiting: that is
    // what a lock that can be taken again is for, and waiting here would be
    // a thread waiting for itself.
    if (mOwner.load(std::memory_order_acquire) == self) {
        mHoldCount++;
        taken = true;
        return NOERROR;
    }

    // A nanos of nothing is asking without waiting: the lock is taken if
    // nobody holds it, and the answer comes back at once either way. More
    // than nothing is a deadline, and less than nothing waits for ever.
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

    Long ticket = mFair ? mNextTicket++ : 0;
    mQueued++;
    mQueuedIds.push_back(IdOfCaller());

    Boolean interrupted = false;
    while (!CanTake(ticket)) {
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
            if (std::cv_status::timeout == mFree.wait_until(guard, until)) {
                // A slice ending is not the wait ending: only the deadline
                // is.
                if (!timed || until < deadline) {
                    continue;
                }
                if (!CanTake(ticket)) {
                    break;
                }
            }
        }
        else {
            mFree.wait(guard);
        }
    }

    Boolean got = CanTake(ticket);

    // Leaving the queue moves the turn on when it was this thread's turn, and
    // otherwise only marks this thread's ticket as one to be stepped over: a
    // thread that gives up must neither keep a turn for itself nor take the
    // turn of the thread in front of it.
    LeaveTheQueue(ticket);
    TakeOutOfTheQueueOfThoseWhoWait();

    if (got) {
        Seize();
        taken = true;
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
        return como::core::E_INTERRUPTED_EXCEPTION;
    }
    return NOERROR;
}

ECode ReentrantLock::Lock()
{
    Boolean taken = false;
    Long remaining = 0;
    return Take(false, -1, remaining, taken);
}

ECode ReentrantLock::LockInterruptibly()
{
    Boolean taken = false;
    Long remaining = 0;
    return Take(true, -1, remaining, taken);
}

ECode ReentrantLock::TryLock(
    /* [out] */ Boolean* taken)
{
    Boolean got = false;

    // Asking without waiting takes the lock ahead of threads that were
    // waiting for it, on a fair lock as much as on one that is not: that is
    // what java.util.concurrent.locks.ReentrantLock.tryLock does, and it says
    // so of itself. Only a fair turn is kept out of its way.
    unsigned long self = (unsigned long)pthread_self();
    if (mOwner.load(std::memory_order_acquire) == self) {
        mHoldCount++;
        got = true;
    }
    else if (mMutex.try_lock()) {
        if (0 == mOwner.load(std::memory_order_acquire)) {
            mOwner.store(self, std::memory_order_release);
            mHoldCount = 1;
            got = true;
        }
        mMutex.unlock();
    }

    if (nullptr != taken) {
        *taken = got;
    }
    return NOERROR;
}

ECode ReentrantLock::TryLock(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* taken)
{
    if (nullptr == unit) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    // A time that is not positive is no error and no wait: the lock is asked
    // for once, there and then, which is what
    // java.util.concurrent.locks.ReentrantLock does.
    Boolean got = false;
    Long remaining = 0;
    ECode ec = Take(true, nanos > 0 ? nanos : 0, remaining, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode ReentrantLock::Unlock()
{
    if (!HeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);

    // Taken again and again is let go of again and again: only the last of
    // those lets another thread take the lock.
    if (mHoldCount > 1) {
        mHoldCount--;
        return NOERROR;
    }

    mHoldCount = 0;
    mOwner.store(0, std::memory_order_release);
    mFree.notify_all();
    return NOERROR;
}

ECode ReentrantLock::NewCondition(
    /* [out] */ AutoPtr<ICondition>& cond)
{
    AutoPtr<Condition> made = new Condition();
    if (nullptr == made) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    made->Constructor(this);
    {
        std::unique_lock<std::timed_mutex> guard(mMutex);
        mConditions.push_back(made);
    }
    cond = made;
    return NOERROR;
}

ECode ReentrantLock::GetHoldCount(
    /* [out] */ Integer& count)
{
    count = HeldByCaller() ? mHoldCount : 0;
    return NOERROR;
}

ECode ReentrantLock::IsHeldByCurrentThread(
    /* [out] */ Boolean& held)
{
    held = HeldByCaller();
    return NOERROR;
}

ECode ReentrantLock::IsFair(
    /* [out] */ Boolean& fair)
{
    fair = mFair;
    return NOERROR;
}

ECode ReentrantLock::HasQueuedThreads(
    /* [out] */ Boolean& waiting)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    waiting = (mQueued > 0);
    return NOERROR;
}

ECode ReentrantLock::GetQueueLength(
    /* [out] */ Integer& length)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    length = mQueued;
    return NOERROR;
}

ECode ReentrantLock::IsLocked(
    /* [out] */ Boolean& locked)
{
    locked = (0 != mOwner.load(std::memory_order_acquire));
    return NOERROR;
}

ECode ReentrantLock::HasWaiters(
    /* [in] */ ICondition* condition,
    /* [out] */ Boolean& waiting)
{
    Condition* real = nullptr;
    ECode ec = ConditionOfThisLock(condition, real);
    if (FAILED(ec)) {
        return ec;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);
    waiting = !real->mQueue.empty();
    return NOERROR;
}

ECode ReentrantLock::GetWaitQueueLength(
    /* [in] */ ICondition* condition,
    /* [out] */ Integer& length)
{
    Condition* real = nullptr;
    ECode ec = ConditionOfThisLock(condition, real);
    if (FAILED(ec)) {
        return ec;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);
    length = (Integer)real->mQueue.size();
    return NOERROR;
}

ECode ReentrantLock::HasQueuedThread(
    /* [in] */ como::core::IThread* thread,
    /* [out] */ Boolean& queued)
{
    if (nullptr == thread) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long id = 0;
    FAIL_RETURN(thread->GetId(id));

    std::unique_lock<std::timed_mutex> guard(mMutex);
    for (Long waiting : mQueuedIds) {
        if (waiting == id) {
            queued = true;
            return NOERROR;
        }
    }
    queued = false;
    return NOERROR;
}

/**
 * Answers the condition when it is one this lock made, and refuses when it is
 * not: nothing at all, one that belongs to another lock, or one that this
 * thread does not hold the lock for.
 */
ECode ReentrantLock::ConditionOfThisLock(
    /* [in] */ ICondition* condition,
    /* [out] */ Condition*& ofThisLock)
{
    if (nullptr == condition) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);
    for (AutoPtr<Condition>& made : mConditions) {
        if ((ICondition*)made.Get() == condition) {
            ofThisLock = made;
            break;
        }
    }
    if (nullptr == ofThisLock) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // Whether the lock is held is asked last of the three, the way java asks
    // it: it looks at the condition first and at who holds the lock only when
    // the condition is one of this lock's.
    if (!HeldByCaller()) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
    return NOERROR;
}

void ReentrantLock::LeaveTheQueue(
    /* [in] */ Long ticket)
{
    if (!mFair) {
        return;
    }
    if (mServing == ticket) {
        mServing = ticket + 1;
        while (mDeparted.erase(mServing) > 0) {
            mServing++;
        }
    }
    else if (mServing < ticket) {
        mDeparted.insert(ticket);
    }
}

void ReentrantLock::TakeOutOfTheQueueOfThoseWhoWait()
{
    Long self = IdOfCaller();
    for (auto at = mQueuedIds.begin(); at != mQueuedIds.end(); ++at) {
        if (*at == self) {
            mQueuedIds.erase(at);
            break;
        }
    }
    mQueued--;
}

Integer ReentrantLock::ReleaseWholly()
{
    Integer held = mHoldCount;
    mHoldCount = 0;
    mOwner.store(0, std::memory_order_release);
    mFree.notify_all();
    return held;
}

void ReentrantLock::Retake(
    /* [in] */ Integer count,
    /* [in] */ std::unique_lock<std::timed_mutex>& guard)
{
    // Another thread may have taken the lock while this one waited, so taking
    // it again waits its turn like any other taking of it, with the number of
    // times it was held before put back rather than beginning at one.
    Long ticket = mFair ? mNextTicket++ : 0;
    mQueued++;
    mQueuedIds.push_back(IdOfCaller());
    while (!CanTake(ticket)) {
        mFree.wait(guard);
    }
    LeaveTheQueue(ticket);
    TakeOutOfTheQueueOfThoseWhoWait();

    Seize();
    mHoldCount = count;
}

}  // namespace locks
}  // namespace concurrent
}  // namespace util
}  // namespace como
