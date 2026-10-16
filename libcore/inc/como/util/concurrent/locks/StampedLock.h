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

#ifndef COMO_UTIL_CONCURRENT_LOCKS_STAMPEDLOCK_H_
#define COMO_UTIL_CONCURRENT_LOCKS_STAMPEDLOCK_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.locks.ICondition.h"
#include "como.util.concurrent.locks.ILock.h"
#include "como.util.concurrent.locks.IReadWriteLock.h"
#include "como.util.concurrent.locks.IStampedLock.h"

#include <condition_variable>
#include <mutex>
#include <vector>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace locks {

class StampedLock;

/**
 * This one seen as the lock that is read with, see
 * IStampedLock::AsReadWriteLock. Taking it is taking this one in the way that
 * is read with, and letting it go is letting go of one of those, whichever
 * thread took it and whichever stamp came back then: a stamp is a receipt, and
 * the view keeps none.
 *
 * It is not a coclass of its own: it is made by the one it belongs to and means
 * nothing without it, and it is held on to by whoever asks for it the way any
 * other object handed over is.
 */
class ReadLockView
    : public LightRefBase
    , public ILock
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ StampedLock* stamped);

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
    StampedLock* mStamped;
};

/**
 * This one seen as the lock that is written with, see
 * IStampedLock::AsReadWriteLock. Taking it is taking this one in the way that
 * is written with, and letting it go is letting go of that, whichever thread
 * took it.
 */
class WriteLockView
    : public LightRefBase
    , public ILock
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ StampedLock* stamped);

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
    StampedLock* mStamped;
};

/**
 * This one seen as a pair of locks, see IStampedLock::AsReadWriteLock. It is
 * the same two every time it is asked for, and it is not a coclass of its own
 * either.
 */
class ReadWriteLockView
    : public LightRefBase
    , public IReadWriteLock
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ StampedLock* stamped);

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
    StampedLock* mStamped;
};

/**
 * A lock that is taken with a number by way of a receipt, the counterpart of
 * java.util.concurrent.locks.StampedLock. It answers the contract in IStampedLock;
 * this is the part that does the keeping.
 *
 * Three ways of taking it are answered by a stamp, the number given back when
 * it is let go: writing, which one thread does at a time; reading, which any
 * number of threads do at once; and reading with a hope, which takes nothing at
 * all. A stamp says which round of writing this is - every taking and every
 * letting go of the write lock begins another one - and which of the three ways
 * it belongs to; nothing is a stamp, and is what is answered when nothing could
 * be taken.
 *
 * It is not reentrant and keeps no account of who took what beyond what the two
 * questions about a thread need, and it does not favour readers over writers or
 * the other way round: what is waited for is taken by whichever thread asks for
 * it once it may be, which is what java's own says of itself too.
 *
 * What is not the same as in java is how the waiting is done: java keeps the
 * whole of the count in one number and changes it without a lock, while this
 * one keeps it behind a mutex and a condition, and waits in slices of a
 * millisecond so that an interrupt can end a wait that may be interrupted. The
 * calls are the same to look at and answer the same things. Java also keeps the
 * number of threads reading with it down to 126 and queues readers past that;
 * this one keeps no such number down.
 */
class COM_PUBLIC StampedLock
    : public SyncObject
    , public IStampedLock
{
public:
    COMO_INTERFACE_DECL();

    /**
     * One that no thread holds.
     */
    ECode Constructor();

    //---- IStampedLock ---------------------------------------------------

    ECode WriteLock(
        /* [out] */ Long& stamp) override;

    ECode TryWriteLock(
        /* [out] */ Long& stamp) override;

    ECode TryWriteLock(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Long& stamp) override;

    ECode WriteLockInterruptibly(
        /* [out] */ Long& stamp) override;

    ECode UnlockWrite(
        /* [in] */ Long stamp) override;

    ECode ReadLock(
        /* [out] */ Long& stamp) override;

    ECode TryReadLock(
        /* [out] */ Long& stamp) override;

    ECode TryReadLock(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Long& stamp) override;

    ECode ReadLockInterruptibly(
        /* [out] */ Long& stamp) override;

    ECode UnlockRead(
        /* [in] */ Long stamp) override;

    ECode Unlock(
        /* [in] */ Long stamp) override;

    ECode TryOptimisticRead(
        /* [out] */ Long& stamp) override;

    ECode Validate(
        /* [in] */ Long stamp,
        /* [out] */ Boolean& valid) override;

    ECode TryConvertToWriteLock(
        /* [in] */ Long stamp,
        /* [out] */ Long& result) override;

    ECode TryConvertToReadLock(
        /* [in] */ Long stamp,
        /* [out] */ Long& result) override;

    ECode TryConvertToOptimisticRead(
        /* [in] */ Long stamp,
        /* [out] */ Long& result) override;

    ECode TryUnlockWrite(
        /* [out] */ Boolean& unlocked) override;

    ECode TryUnlockRead(
        /* [out] */ Boolean& unlocked) override;

    ECode IsWriteLocked(
        /* [out] */ Boolean& locked) override;

    ECode IsReadLocked(
        /* [out] */ Boolean& locked) override;

    ECode GetReadLockCount(
        /* [out] */ Integer& count) override;

    ECode AsReadWriteLock(
        /* [out] */ AutoPtr<IReadWriteLock>& lock) override;

private:
    /** Which of the three ways a stamp belongs to: reading with a hope,
     * writing, or reading. */
    static const Integer HOPED = 0;

    static const Integer WRITING = 1;

    static const Integer READING = 2;

    /**
     * A stamp for the round being gone through now, of the way asked about.
     * The mutex is held by the caller.
     */
    Long StampOf(
        /* [in] */ Integer way);

    /**
     * Whether no thread has taken it in the way that is written with since the
     * stamp given was answered. The mutex is held by the caller.
     */
    Boolean StillGood(
        /* [in] */ Long stamp);

    /**
     * Which of the three ways a stamp belongs to. The mutex is held by the
     * caller.
     */
    Integer WhichWay(
        /* [in] */ Long stamp);

    /**
     * Takes it in the way that is written with, the mutex being held by the
     * caller and nothing else holding it.
     */
    void TakeItForWriting();

    /**
     * Takes it in the way that is read with. The mutex is held by the caller,
     * and no thread may hold it in the way that is written with.
     */
    void TakeItForReading();

    /**
     * Lets go of what is held in the way that is written with. The mutex is
     * held by the caller.
     */
    void LetGoOfWriting();

    /**
     * Lets go of one of what is held in the way that is read with, the last one
     * that was taken: a stamp is a receipt and does not say who took it. The
     * mutex is held by the caller.
     */
    void LetGoOfReading();

    /**
     * Waits until it may be taken in the way asked about: in the way that is
     * written with only when nothing holds it at all, and in the way that is
     * read with whenever no thread writes with it. taken is answered as false
     * when it was asked once and could not be had, or when the time ran out.
     *
     * A nanos of nothing is asking once, there and then; more than nothing is a
     * deadline; and less than nothing is a wait without end.
     *
     * Returns como::core::E_INTERRUPTED_EXCEPTION when interruptible and an
     * interrupt ended the wait. The mutex is held by the caller, which is what
     * lets it wait.
     */
    ECode WaitUntilItMayBeTaken(
        /* [in] */ Boolean forWriting,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [in,out] */ std::unique_lock<std::timed_mutex>& guard,
        /* [out] */ Boolean& taken);

    /**
     * Waits on the condition for one slice, and answers whether the time it was
     * given ran out. The mutex is held by the caller.
     */
    Boolean WaitASlice(
        /* [in,out] */ std::unique_lock<std::timed_mutex>& guard,
        /* [in] */ Boolean interruptible,
        /* [in] */ Boolean timed,
        /* [in] */ std::chrono::steady_clock::time_point deadline);

    /**
     * How many of the threads reading with it took theirs as this thread. The
     * mutex is held by the caller.
     */
    Integer ReadHoldCountOfThisThread();

private:
    /**
     * A mutex that can be waited for with a deadline, which asking for no
     * longer than a stretch of time needs.
     */
    std::timed_mutex mMutex;

    /** Woken whenever it may be that something can be taken now. */
    std::condition_variable_any mMightBeFree;

    /** How many threads hold it in the way that is read with. */
    Integer mReaders;

    /**
     * Which thread took each of those, so that what is asked about a thread
     * alone can be answered. Letting go takes the last one off, for a stamp
     * does not say who took it.
     */
    std::vector<unsigned long> mReadersWhoTookIt;

    /** Whether a thread holds it in the way that is written with. */
    Boolean mWritten;

    /** Which one, when one does. */
    unsigned long mWriter;

    /**
     * Which round of writing this is: every taking and every letting go of it
     * in the way that is written with begins another one, which is what makes a
     * stamp of reading with a hope go bad.
     */
    Long mRound;

    /** How many threads are waiting to take it. */
    Integer mWaiting;

    /**
     * Which threads those are, by the number Helpers::IdOfTheThreadThatAsks
     * answers, in no order that anybody may lean on. Kept so that
     * ILock::HasQueuedThread can be answered; a thread puts its number here
     * when it starts waiting to take the lock and takes it out again when it
     * stops, which NoteAWaiter and ForgetAWaiter do along with the count.
     */
    std::vector<Long> mWaitingIds;

    /** Counts one more thread as waiting, and remembers which one. */
    void NoteAWaiter();

    /** Counts one less thread as waiting, and forgets which one. */
    void ForgetAWaiter();

    /**
     * Answers whether the thread is waiting to take it, which is what
     * ILock::HasQueuedThread asks of a view of this one.
     */
    ECode HasQueuedThread(
        /* [in] */ como::core::IThread* thread,
        /* [out] */ Boolean& queued);

    /**
     * The three ways of seeing it. They belong to it, which holds on to them,
     * so they are never let go of before it is.
     */
    AutoPtr<ReadLockView> mReadLockView;

    AutoPtr<WriteLockView> mWriteLockView;

    AutoPtr<ReadWriteLockView> mPairView;

    friend class ReadLockView;

    friend class WriteLockView;

    friend class ReadWriteLockView;
};

}
}
}
}

#endif // COMO_UTIL_CONCURRENT_LOCKS_STAMPEDLOCK_H_
