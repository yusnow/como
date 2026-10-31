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

#ifndef COMO_UTIL_CONCURRENT_SEMAPHORE_H_
#define COMO_UTIL_CONCURRENT_SEMAPHORE_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.ISemaphore.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <condition_variable>
#include <set>
#include <mutex>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {

/**
 * A number of permits that threads take before they go on and hand back when
 * they are done, the counterpart of java.util.concurrent.Semaphore, see
 * libcore/luni java/util/concurrent/Semaphore.java. How many there are at the
 * making of it is the most that may be out at once, so it is what a caller
 * uses to let no more than so many threads into a stretch of work at a time.
 *
 * A permit handed back by a thread was not necessarily taken by that thread,
 * which is what sets this apart from a lock: any thread may hand one back,
 * and the number may go up past what it began as.
 *
 * A fair one hands a permit that comes back to the thread that has waited
 * longest for one; one that is not lets a thread that comes along take it
 * ahead of threads that were waiting, which is quicker and lets a thread
 * starve. What sets fairness apart here from fairness in a lock is that a
 * thread which asks for more permits than are going holds up every thread
 * behind it, which is what java.util.concurrent.Semaphore does too.
 */
class COM_PUBLIC Semaphore
    : public SyncObject
    , public ISemaphore
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ Integer permits);

    ECode Constructor(
        /* [in] */ Integer permits,
        /* [in] */ Boolean fair);

    ECode Acquire() override;

    ECode Acquire(
        /* [in] */ Integer permits) override;

    ECode AcquireInterruptibly() override;

    ECode AcquireInterruptibly(
        /* [in] */ Integer permits) override;

    ECode TryAcquire(
        /* [out] */ Boolean* taken = nullptr) override;

    ECode TryAcquire(
        /* [in] */ Integer permits,
        /* [out] */ Boolean* taken = nullptr) override;

    ECode TryAcquire(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* taken = nullptr) override;

    ECode TryAcquire(
        /* [in] */ Integer permits,
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* taken = nullptr) override;

    ECode Release() override;

    ECode Release(
        /* [in] */ Integer permits) override;

    ECode AvailablePermits(
        /* [out] */ Integer& permits) override;

    ECode DrainPermits(
        /* [out] */ Integer& permits) override;

    ECode ReducePermits(
        /* [in] */ Integer reduction) override;

    ECode IsFair(
        /* [out] */ Boolean& fair) override;

    ECode HasQueuedThreads(
        /* [out] */ Boolean& waiting) override;

    ECode GetQueueLength(
        /* [out] */ Integer& length) override;

    /**
     * Answers what is written of this semaphore, the way java writes one: what
     * Object says of it, followed by how many permits are going, as
     * "[Permits = n]" - jsr166's testToString asks for that text, negative
     * counts included.
     */
    ECode ToString(
        /* [out] */ String& desc) override;

private:
    /**
     * Takes permits of them for the calling thread, waiting no longer than
     * nanos nanoseconds (a negative nanos waits for ever), and letting an
     * interrupt end the wait when interruptible. Answers through taken whether
     * they were taken and through remaining how much of the time was left.
     *
     * barging says that the call does not take a place in the queue of a fair
     * semaphore: java's untimed tryAcquire is documented not to honour
     * fairness, and it is the only thing that goes round the queue here.
     */
    ECode Take(
        /* [in] */ Integer permits,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [in] */ Boolean barging,
        /* [out] */ Long& remaining,
        /* [out] */ Boolean& taken);

    /**
     * Answers whether the thread that waits on ticket may take permits of them
     * now: that many are going, and, when this semaphore is fair and the call
     * took a place in its queue, that thread's turn has come.
     */
    Boolean CanTake(
        /* [in] */ Integer permits,
        /* [in] */ Long ticket,
        /* [in] */ Boolean barging);

    /**
     * Moves the turn on past the tickets of the threads that have left the
     * queue without being served, so that a turn is never kept for a thread
     * that is not there. Called with mMutex held.
     */
    void SkipDepartedTickets();

    /** A mutex that can be waited for with a deadline, which asking for
     * a permit for no longer than a stretch of time needs. */
    std::timed_mutex mMutex;

    /** Woken when permits come back, so that those who wait look again. */
    std::condition_variable_any mFree;

    /** How many permits are going. Read and written under mMutex. */
    Integer mPermits;

    Boolean mFair;

    /** The number handed to the next thread that waits for a fair semaphore. */
    Long mNextTicket;

    /** Whose turn it is to take from a fair semaphore. */
    Long mServing;

    /**
     * The tickets of the threads that left the queue before their turn came.
     * A fair semaphore hands its turns out in the order the tickets were
     * taken, and a theorem that leaves has to be skipped when the turn comes
     * to where it would have been served - otherwise the turn is kept for a
     * thread that has gone and every thread behind it waits for ever.
     */
    std::set<Long> mDeparted;

    /** How many threads are waiting for a permit. */
    Integer mQueued;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_SEMAPHORE_H_
