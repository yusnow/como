/*
 * Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "como/util/concurrent/locks/StampedLock.h"

#include "como/core/Thread.h"
#include "como/util/concurrent/Helpers.h"

#include <pthread.h>

using como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {
namespace locks {

COMO_INTERFACE_IMPL_LIGHT_1(ReadLockView, LightRefBase, ILock);

COMO_INTERFACE_IMPL_LIGHT_1(WriteLockView, LightRefBase, ILock);

COMO_INTERFACE_IMPL_LIGHT_1(ReadWriteLockView, LightRefBase, IReadWriteLock);

COMO_INTERFACE_IMPL_1(StampedLock, SyncObject, IStampedLock);

//---- StampedLock --------------------------------------------------------

ECode StampedLock::Constructor()
{
    mReaders = 0;
    mWritten = false;
    mWriter = 0;
    // One, and not nothing, so that no stamp of any of the three ways ever is.
    mRound = 1;
    mWaiting = 0;

    mReadLockView = new ReadLockView();
    if (nullptr == mReadLockView) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mReadLockView->Constructor(this);

    mWriteLockView = new WriteLockView();
    if (nullptr == mWriteLockView) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mWriteLockView->Constructor(this);

    mPairView = new ReadWriteLockView();
    if (nullptr == mPairView) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mPairView->Constructor(this);
    return NOERROR;
}

//---- IStampedLock -------------------------------------------------------

ECode StampedLock::WriteLock(
    /* [out] */ Long& stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean taken = false;
    NoteAWaiter();
    ECode ec = WaitUntilItMayBeTaken(true, false, -1, guard, taken);
    ForgetAWaiter();
    if (FAILED(ec)) {
        return ec;
    }

    TakeItForWriting();
    stamp = StampOf(WRITING);
    return NOERROR;
}

ECode StampedLock::TryWriteLock(
    /* [out] */ Long& stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (mWritten || (mReaders > 0)) {
        stamp = 0;
        return NOERROR;
    }

    TakeItForWriting();
    stamp = StampOf(WRITING);
    return NOERROR;
}

ECode StampedLock::TryWriteLock(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Long& stamp)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean taken = false;
    NoteAWaiter();
    ECode ec = WaitUntilItMayBeTaken(true, true, nanos > 0 ? nanos : 0, guard,
            taken);
    ForgetAWaiter();
    if (FAILED(ec)) {
        return ec;
    }

    if (!taken) {
        stamp = 0;
        return NOERROR;
    }

    TakeItForWriting();
    stamp = StampOf(WRITING);
    return NOERROR;
}

ECode StampedLock::WriteLockInterruptibly(
    /* [out] */ Long& stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean taken = false;
    NoteAWaiter();
    ECode ec = WaitUntilItMayBeTaken(true, true, -1, guard, taken);
    ForgetAWaiter();
    if (FAILED(ec)) {
        return ec;
    }

    TakeItForWriting();
    stamp = StampOf(WRITING);
    return NOERROR;
}

ECode StampedLock::UnlockWrite(
    /* [in] */ Long stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (!mWritten || !StillGood(stamp) || (WRITING != WhichWay(stamp))) {
        // No receipt of a write lock held now, which is what java answers here
        // by raising IllegalMonitorStateException.
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    LetGoOfWriting();
    return NOERROR;
}

ECode StampedLock::ReadLock(
    /* [out] */ Long& stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean taken = false;
    NoteAWaiter();
    ECode ec = WaitUntilItMayBeTaken(false, false, -1, guard, taken);
    ForgetAWaiter();
    if (FAILED(ec)) {
        return ec;
    }

    TakeItForReading();
    stamp = StampOf(READING);
    return NOERROR;
}

ECode StampedLock::TryReadLock(
    /* [out] */ Long& stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (mWritten) {
        stamp = 0;
        return NOERROR;
    }

    TakeItForReading();
    stamp = StampOf(READING);
    return NOERROR;
}

ECode StampedLock::TryReadLock(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Long& stamp)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean taken = false;
    NoteAWaiter();
    ECode ec = WaitUntilItMayBeTaken(false, true, nanos > 0 ? nanos : 0, guard,
            taken);
    ForgetAWaiter();
    if (FAILED(ec)) {
        return ec;
    }

    if (!taken) {
        stamp = 0;
        return NOERROR;
    }

    TakeItForReading();
    stamp = StampOf(READING);
    return NOERROR;
}

ECode StampedLock::ReadLockInterruptibly(
    /* [out] */ Long& stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean taken = false;
    NoteAWaiter();
    ECode ec = WaitUntilItMayBeTaken(false, true, -1, guard, taken);
    ForgetAWaiter();
    if (FAILED(ec)) {
        return ec;
    }

    TakeItForReading();
    stamp = StampOf(READING);
    return NOERROR;
}

ECode StampedLock::UnlockRead(
    /* [in] */ Long stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if ((mReaders == 0) || !StillGood(stamp) || (READING != WhichWay(stamp))) {
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    LetGoOfReading();
    return NOERROR;
}

ECode StampedLock::Unlock(
    /* [in] */ Long stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (!StillGood(stamp)) {
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    // Whichever of the two real ways it was taken in, and nothing at all when
    // it is one of reading with a hope, which is what java answers there too.
    switch (WhichWay(stamp)) {
        case WRITING:
            if (!mWritten) {
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            }
            LetGoOfWriting();
            return NOERROR;

        case READING:
            if (mReaders == 0) {
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            }
            LetGoOfReading();
            return NOERROR;

        default:
            return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
}

ECode StampedLock::TryOptimisticRead(
    /* [out] */ Long& stamp)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    // There is no hope while a thread writes with it, which is what java
    // answers as a stamp of nothing.
    stamp = mWritten ? 0 : StampOf(HOPED);
    return NOERROR;
}

ECode StampedLock::Validate(
    /* [in] */ Long stamp,
    /* [out] */ Boolean& valid)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    valid = StillGood(stamp);
    return NOERROR;
}

ECode StampedLock::TryConvertToWriteLock(
    /* [in] */ Long stamp,
    /* [out] */ Long& result)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (!StillGood(stamp)) {
        result = 0;
        return NOERROR;
    }

    switch (WhichWay(stamp)) {
        case WRITING:
            // It is held that way already.
            result = stamp;
            return NOERROR;

        case READING:
            // Only when no other thread reads with it: the one that is given up
            // has to be the last one.
            if (mReaders != 1) {
                result = 0;
                return NOERROR;
            }
            LetGoOfReading();
            TakeItForWriting();
            result = StampOf(WRITING);
            return NOERROR;

        default:
            if (mWritten || (mReaders > 0)) {
                result = 0;
                return NOERROR;
            }
            TakeItForWriting();
            result = StampOf(WRITING);
            return NOERROR;
    }
}

ECode StampedLock::TryConvertToReadLock(
    /* [in] */ Long stamp,
    /* [out] */ Long& result)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (!StillGood(stamp)) {
        result = 0;
        return NOERROR;
    }

    switch (WhichWay(stamp)) {
        case READING:
            result = stamp;
            return NOERROR;

        case WRITING:
            // Writing is let go of and reading is taken in its place, both
            // there and then: no thread gets in between.
            LetGoOfWriting();
            TakeItForReading();
            result = StampOf(READING);
            return NOERROR;

        default:
            if (mWritten) {
                result = 0;
                return NOERROR;
            }
            TakeItForReading();
            result = StampOf(READING);
            return NOERROR;
    }
}

ECode StampedLock::TryConvertToOptimisticRead(
    /* [in] */ Long stamp,
    /* [out] */ Long& result)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (!StillGood(stamp)) {
        result = 0;
        return NOERROR;
    }

    switch (WhichWay(stamp)) {
        case READING:
            if (mReaders == 0) {
                result = 0;
                return NOERROR;
            }
            LetGoOfReading();
            result = StampOf(HOPED);
            return NOERROR;

        case WRITING:
            if (!mWritten) {
                result = 0;
                return NOERROR;
            }
            LetGoOfWriting();
            result = StampOf(HOPED);
            return NOERROR;

        default:
            result = stamp;
            return NOERROR;
    }
}

ECode StampedLock::TryUnlockWrite(
    /* [out] */ Boolean& unlocked)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (!mWritten) {
        unlocked = false;
        return NOERROR;
    }

    LetGoOfWriting();
    unlocked = true;
    return NOERROR;
}

ECode StampedLock::TryUnlockRead(
    /* [out] */ Boolean& unlocked)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    if (mReaders == 0) {
        unlocked = false;
        return NOERROR;
    }

    LetGoOfReading();
    unlocked = true;
    return NOERROR;
}

ECode StampedLock::IsWriteLocked(
    /* [out] */ Boolean& locked)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    locked = mWritten;
    return NOERROR;
}

ECode StampedLock::IsReadLocked(
    /* [out] */ Boolean& locked)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    locked = (mReaders > 0);
    return NOERROR;
}

ECode StampedLock::GetReadLockCount(
    /* [out] */ Integer& count)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    count = mReaders;
    return NOERROR;
}

ECode StampedLock::AsReadWriteLock(
    /* [out] */ AutoPtr<IReadWriteLock>& lock)
{
    lock = mPairView.Get();
    return NOERROR;
}

//---- What the keeping is -------------------------------------------------

Long StampedLock::StampOf(
    /* [in] */ Integer way)
{
    return (mRound << 2) | way;
}

Boolean StampedLock::StillGood(
    /* [in] */ Long stamp)
{
    // Nothing is no stamp at all, and a round that is gone by is one that a
    // thread has written in since.
    return (0 != stamp) && ((stamp >> 2) == mRound);
}

Integer StampedLock::WhichWay(
    /* [in] */ Long stamp)
{
    return (Integer)(stamp & 3);
}

void StampedLock::TakeItForWriting()
{
    // A round of writing begins, which is what makes every stamp that was
    // answered before go bad.
    mRound++;
    mWritten = true;
    mWriter = (unsigned long)pthread_self();
}

void StampedLock::TakeItForReading()
{
    mReaders++;
    mReadersWhoTookIt.push_back((unsigned long)pthread_self());
}

void StampedLock::LetGoOfWriting()
{
    // And another one begins as it is let go of.
    mRound++;
    mWritten = false;
    mWriter = 0;
    mMightBeFree.notify_all();
}

void StampedLock::LetGoOfReading()
{
    mReaders--;
    if (!mReadersWhoTookIt.empty()) {
        // The last one that was taken: a stamp is a receipt and does not say
        // who took it, so this is the best that can be known.
        mReadersWhoTookIt.pop_back();
    }
    mMightBeFree.notify_all();
}

Integer StampedLock::ReadHoldCountOfThisThread()
{
    unsigned long self = (unsigned long)pthread_self();
    Integer held = 0;
    for (unsigned long who : mReadersWhoTookIt) {
        if (who == self) {
            held++;
        }
    }
    return held;
}

ECode StampedLock::WaitUntilItMayBeTaken(
    /* [in] */ Boolean forWriting,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [in,out] */ std::unique_lock<std::timed_mutex>& guard,
    /* [out] */ Boolean& taken)
{
    // An interrupt that came before the wait ends it, the way
    // java.util.concurrent.locks.StampedLock answers by raising
    // InterruptedException: it is asked before anything else, even before
    // whether the lock is free at all, and even when all that was asked for was
    // one look at it. What is asked without being interruptible - writeLock and
    // readLock - takes no notice of it at all.
    if (interruptible && Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    Boolean timed = (nanos > 0);
    Boolean once = (0 == nanos);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    while (forWriting ? (mWritten || (mReaders > 0)) : mWritten) {
        if (once) {
            taken = false;
            return NOERROR;
        }
        if (interruptible && Thread::Interrupted()) {
            return E_INTERRUPTED_EXCEPTION;
        }
        if (WaitASlice(guard, interruptible, timed, deadline)) {
            taken = false;
            return NOERROR;
        }
    }
    taken = true;
    return NOERROR;
}

Boolean StampedLock::WaitASlice(
    /* [in,out] */ std::unique_lock<std::timed_mutex>& guard,
    /* [in] */ Boolean interruptible,
    /* [in] */ Boolean timed,
    /* [in] */ std::chrono::steady_clock::time_point deadline)
{
    // An interrupt cannot wake a thread that waits on a condition variable, so
    // a wait that can be interrupted looks up now and then. A millisecond is
    // short enough that an interrupt is not sat on, and long enough that
    // waiting costs nothing.
    std::chrono::steady_clock::time_point now =
            std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point untilThen = deadline;
    if (!timed || (interruptible &&
            (deadline - now) > std::chrono::milliseconds(1))) {
        untilThen = now + std::chrono::milliseconds(1);
    }

    if (std::cv_status::timeout == mMightBeFree.wait_until(guard, untilThen)) {
        return timed && untilThen >= deadline;
    }
    return false;
}

//---- The three ways of seeing it ----------------------------------------

ECode ReadLockView::Constructor(
    /* [in] */ StampedLock* stamped)
{
    mStamped = stamped;
    return NOERROR;
}

ECode ReadLockView::Lock()
{
    Long stamp = 0;
    return mStamped->ReadLock(stamp);
}

ECode ReadLockView::LockInterruptibly()
{
    Long stamp = 0;
    return mStamped->ReadLockInterruptibly(stamp);
}

ECode ReadLockView::TryLock(
    /* [out] */ Boolean* taken)
{
    Long stamp = 0;
    FAIL_RETURN(mStamped->TryReadLock(stamp));
    if (nullptr != taken) {
        *taken = (0 != stamp);
    }
    return NOERROR;
}

ECode ReadLockView::TryLock(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* taken)
{
    Long stamp = 0;
    FAIL_RETURN(mStamped->TryReadLock(time, unit, stamp));
    if (nullptr != taken) {
        *taken = (0 != stamp);
    }
    return NOERROR;
}

ECode ReadLockView::Unlock()
{
    // Whichever thread took it, and whichever stamp came back then: the view
    // keeps none.
    Boolean letGo = false;
    FAIL_RETURN(mStamped->TryUnlockRead(letGo));
    return letGo ? NOERROR : E_ILLEGAL_MONITOR_STATE_EXCEPTION;
}

ECode ReadLockView::IsLocked(
    /* [out] */ Boolean& locked)
{
    return mStamped->IsReadLocked(locked);
}

ECode ReadLockView::HasWaiters(
    /* [in] */ ICondition* condition,
    /* [out] */ Boolean& waiting)
{
    if (nullptr == condition) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // A StampedLock makes no conditions at all - see NewCondition, which
    // refuses to make one - so no condition anybody could hand here is one of
    // this lock's, and that is what java answers IllegalArgumentException over.
    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode ReadLockView::GetWaitQueueLength(
    /* [in] */ ICondition* condition,
    /* [out] */ Integer& length)
{
    if (nullptr == condition) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // No condition is one of this lock's, see HasWaiters.
    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode ReadLockView::HasQueuedThread(
    /* [in] */ como::core::IThread* thread,
    /* [out] */ Boolean& queued)
{
    return mStamped->HasQueuedThread(thread, queued);
}

ECode ReadLockView::NewCondition(
    /* [out] */ AutoPtr<ICondition>& cond)
{
    // More than one thread may hold it, so there is nothing a single one of
    // them could be woken about, which is what java's own view answers here by
    // raising UnsupportedOperationException.
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode ReadLockView::GetHoldCount(
    /* [out] */ Integer& count)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    count = mStamped->ReadHoldCountOfThisThread();
    return NOERROR;
}

ECode ReadLockView::IsHeldByCurrentThread(
    /* [out] */ Boolean& held)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    held = mStamped->ReadHoldCountOfThisThread() > 0;
    return NOERROR;
}

ECode ReadLockView::IsFair(
    /* [out] */ Boolean& fair)
{
    fair = false;
    return NOERROR;
}

ECode ReadLockView::HasQueuedThreads(
    /* [out] */ Boolean& waiting)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    waiting = (mStamped->mWaiting > 0);
    return NOERROR;
}

ECode ReadLockView::GetQueueLength(
    /* [out] */ Integer& length)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    length = mStamped->mWaiting;
    return NOERROR;
}

//---- ----

ECode WriteLockView::Constructor(
    /* [in] */ StampedLock* stamped)
{
    mStamped = stamped;
    return NOERROR;
}

ECode WriteLockView::Lock()
{
    Long stamp = 0;
    return mStamped->WriteLock(stamp);
}

ECode WriteLockView::LockInterruptibly()
{
    Long stamp = 0;
    return mStamped->WriteLockInterruptibly(stamp);
}

ECode WriteLockView::TryLock(
    /* [out] */ Boolean* taken)
{
    Long stamp = 0;
    FAIL_RETURN(mStamped->TryWriteLock(stamp));
    if (nullptr != taken) {
        *taken = (0 != stamp);
    }
    return NOERROR;
}

ECode WriteLockView::TryLock(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* taken)
{
    Long stamp = 0;
    FAIL_RETURN(mStamped->TryWriteLock(time, unit, stamp));
    if (nullptr != taken) {
        *taken = (0 != stamp);
    }
    return NOERROR;
}

ECode WriteLockView::Unlock()
{
    Boolean letGo = false;
    FAIL_RETURN(mStamped->TryUnlockWrite(letGo));
    return letGo ? NOERROR : E_ILLEGAL_MONITOR_STATE_EXCEPTION;
}

ECode WriteLockView::IsLocked(
    /* [out] */ Boolean& locked)
{
    return mStamped->IsWriteLocked(locked);
}

ECode WriteLockView::HasWaiters(
    /* [in] */ ICondition* condition,
    /* [out] */ Boolean& waiting)
{
    if (nullptr == condition) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // No condition is one of this lock's, see ReadLockView::HasWaiters.
    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode WriteLockView::GetWaitQueueLength(
    /* [in] */ ICondition* condition,
    /* [out] */ Integer& length)
{
    if (nullptr == condition) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // No condition is one of this lock's, see ReadLockView::HasWaiters.
    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode WriteLockView::HasQueuedThread(
    /* [in] */ como::core::IThread* thread,
    /* [out] */ Boolean& queued)
{
    return mStamped->HasQueuedThread(thread, queued);
}

ECode WriteLockView::NewCondition(
    /* [out] */ AutoPtr<ICondition>& cond)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode WriteLockView::GetHoldCount(
    /* [out] */ Integer& count)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    count = (mStamped->mWritten &&
            (mStamped->mWriter == (unsigned long)pthread_self())) ? 1 : 0;
    return NOERROR;
}

ECode WriteLockView::IsHeldByCurrentThread(
    /* [out] */ Boolean& held)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    held = mStamped->mWritten &&
            (mStamped->mWriter == (unsigned long)pthread_self());
    return NOERROR;
}

ECode WriteLockView::IsFair(
    /* [out] */ Boolean& fair)
{
    fair = false;
    return NOERROR;
}

ECode WriteLockView::HasQueuedThreads(
    /* [out] */ Boolean& waiting)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    waiting = (mStamped->mWaiting > 0);
    return NOERROR;
}

ECode WriteLockView::GetQueueLength(
    /* [out] */ Integer& length)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    length = mStamped->mWaiting;
    return NOERROR;
}

//---- ----

ECode ReadWriteLockView::Constructor(
    /* [in] */ StampedLock* stamped)
{
    mStamped = stamped;
    return NOERROR;
}

ECode ReadWriteLockView::ReadLock(
    /* [out] */ AutoPtr<ILock>& lock)
{
    lock = mStamped->mReadLockView.Get();
    return NOERROR;
}

ECode ReadWriteLockView::WriteLock(
    /* [out] */ AutoPtr<ILock>& lock)
{
    lock = mStamped->mWriteLockView.Get();
    return NOERROR;
}

ECode ReadWriteLockView::IsFair(
    /* [out] */ Boolean& fair)
{
    fair = false;
    return NOERROR;
}

ECode ReadWriteLockView::GetReadLockCount(
    /* [out] */ Integer& count)
{
    return mStamped->GetReadLockCount(count);
}

ECode ReadWriteLockView::IsWriteLocked(
    /* [out] */ Boolean& locked)
{
    return mStamped->IsWriteLocked(locked);
}

ECode ReadWriteLockView::IsWriteLockedByCurrentThread(
    /* [out] */ Boolean& locked)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    locked = mStamped->mWritten &&
            (mStamped->mWriter == (unsigned long)pthread_self());
    return NOERROR;
}

ECode ReadWriteLockView::GetReadHoldCount(
    /* [out] */ Integer& count)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    count = mStamped->ReadHoldCountOfThisThread();
    return NOERROR;
}

ECode ReadWriteLockView::GetWriteHoldCount(
    /* [out] */ Integer& count)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    count = (mStamped->mWritten &&
            (mStamped->mWriter == (unsigned long)pthread_self())) ? 1 : 0;
    return NOERROR;
}

ECode ReadWriteLockView::HasQueuedThreads(
    /* [out] */ Boolean& waiting)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    waiting = (mStamped->mWaiting > 0);
    return NOERROR;
}

ECode ReadWriteLockView::GetQueueLength(
    /* [out] */ Integer& length)
{
    std::unique_lock<std::timed_mutex> guard(mStamped->mMutex);
    length = mStamped->mWaiting;
    return NOERROR;
}

void StampedLock::NoteAWaiter()
{
    mWaiting++;
    mWaitingIds.push_back(Helpers::IdOfTheThreadThatAsks());
}

void StampedLock::ForgetAWaiter()
{
    mWaiting--;
    Long self = Helpers::IdOfTheThreadThatAsks();
    for (auto at = mWaitingIds.begin(); at != mWaitingIds.end(); ++at) {
        if (*at == self) {
            mWaitingIds.erase(at);
            break;
        }
    }
}

ECode StampedLock::HasQueuedThread(
    /* [in] */ como::core::IThread* thread,
    /* [out] */ Boolean& queued)
{
    if (nullptr == thread) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long id = 0;
    FAIL_RETURN(thread->GetId(id));

    std::unique_lock<std::timed_mutex> guard(mMutex);
    for (Long waiting : mWaitingIds) {
        if (waiting == id) {
            queued = true;
            return NOERROR;
        }
    }
    queued = false;
    return NOERROR;
}

}
}
}
}
