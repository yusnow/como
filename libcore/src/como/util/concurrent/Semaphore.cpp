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

#include "como/util/concurrent/Semaphore.h"

#include "como.core.IInteger.h"
#include "como/core/StringUtils.h"
#include "como/core/Thread.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <chrono>

using como::core::StringUtils;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

/** The most permits a semaphore can be holding, which is the most an Integer
 * can hold: how many there are is asked for and answered as an Integer. */
const Integer SEMAPHORE_MAX_PERMITS = 0x7fffffff;

COMO_INTERFACE_IMPL_1(Semaphore, SyncObject, ISemaphore);

ECode Semaphore::Constructor(
    /* [in] */ Integer permits)
{
    // Fewer than none is allowed, the way java.util.concurrent.Semaphore
    // allows it: such a semaphore owes permits, and the first thread that
    // asks has to wait for somebody to hand some in before it may go on.
    mPermits = permits;
    mFair = false;
    mNextTicket = 0;
    mServing = 0;
    mQueued = 0;
    return NOERROR;
}

ECode Semaphore::Constructor(
    /* [in] */ Integer permits,
    /* [in] */ Boolean fair)
{
    FAIL_RETURN(Constructor(permits));
    mFair = fair;
    return NOERROR;
}

Boolean Semaphore::CanTake(
    /* [in] */ Integer permits,
    /* [in] */ Long ticket,
    /* [in] */ Boolean barging)
{
    if (mPermits < permits) {
        return false;
    }
    if (mFair && !barging) {
        return mServing == ticket;
    }
    return true;
}

void Semaphore::SkipDepartedTickets()
{
    while (mDeparted.erase(mServing) > 0) {
        mServing++;
    }
}

ECode Semaphore::Take(
    /* [in] */ Integer permits,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [in] */ Boolean barging,
    /* [out] */ Long& remaining,
    /* [out] */ Boolean& taken)
{
    taken = false;
    remaining = nanos;

    if (permits < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // An interrupt that is already standing ends a wait that may be ended
    // before it begins - whether or not there is a permit to be had, and
    // whether or not the call was going to wait at all. java asks about the
    // interrupt before it looks at how many permits are going
    // (AQS.acquireSharedInterruptibly and tryAcquireSharedNanos), so nothing
    // is taken by a call that is refused.
    if (interruptible && Thread::Interrupted()) {
        remaining = 0;
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    // A nanos of nothing is asking without waiting: what is going is taken if
    // there is enough of it, and the answer comes back at once either way.
    // More than nothing is a deadline, and less than nothing waits for ever.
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

    // A call that goes round the queue of a fair semaphore takes no turn in
    // it, and must not move the turn on either: the thread that waits keeps
    // the turn it was given.
    Boolean reserving = mFair && !barging;
    Long ticket = reserving ? mNextTicket++ : 0;
    mQueued++;

    Boolean interrupted = false;
    while (!CanTake(permits, ticket, barging)) {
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
                if (!CanTake(permits, ticket, barging)) {
                    break;
                }
            }
        }
        else {
            mFree.wait(guard);
        }
    }

    Boolean got = CanTake(permits, ticket, barging);

    // Leaving the queue moves the turn on when it was this thread's turn, and
    // otherwise only marks this thread's ticket as one to be skipped: a thread
    // that gives up must neither keep a turn for itself nor take the turn of
    // the thread in front of it.
    if (reserving) {
        if (mServing == ticket) {
            mServing = ticket + 1;
            SkipDepartedTickets();
        } else if (mServing < ticket) {
            mDeparted.insert(ticket);
        }
    }
    mQueued--;

    if (got) {
        mPermits -= permits;
        taken = true;
        // What is left over goes to the threads behind this one, if any of
        // them can use it.
        if (mPermits > 0) {
            mFree.notify_all();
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
        return como::core::E_INTERRUPTED_EXCEPTION;
    }
    return NOERROR;
}

ECode Semaphore::Acquire()
{
    Boolean taken = false;
    Long remaining = 0;
    return Take(1, false, -1, false, remaining, taken);
}

ECode Semaphore::Acquire(
    /* [in] */ Integer permits)
{
    Boolean taken = false;
    Long remaining = 0;
    return Take(permits, false, -1, false, remaining, taken);
}

ECode Semaphore::AcquireInterruptibly()
{
    Boolean taken = false;
    Long remaining = 0;
    return Take(1, true, -1, false, remaining, taken);
}

ECode Semaphore::AcquireInterruptibly(
    /* [in] */ Integer permits)
{
    Boolean taken = false;
    Long remaining = 0;
    return Take(permits, true, -1, false, remaining, taken);
}

ECode Semaphore::TryAcquire(
    /* [out] */ Boolean* taken)
{
    Boolean got = false;
    Long remaining = 0;
    ECode ec = Take(1, false, 0, true, remaining, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode Semaphore::TryAcquire(
    /* [in] */ Integer permits,
    /* [out] */ Boolean* taken)
{
    if (permits < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Boolean got = false;
    Long remaining = 0;
    ECode ec = Take(permits, false, 0, true, remaining, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode Semaphore::TryAcquire(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* taken)
{
    if (nullptr == unit) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    // A time that is not positive is no error and no wait: it is asked once,
    // there and then, which is what java.util.concurrent.Semaphore does.
    Boolean got = false;
    Long remaining = 0;
    ECode ec = Take(1, true, nanos > 0 ? nanos : 0, false, remaining, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode Semaphore::TryAcquire(
    /* [in] */ Integer permits,
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* taken)
{
    if (nullptr == unit) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    if (permits < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    // As above: a time that is not positive is asked once, there and then.
    Boolean got = false;
    Long remaining = 0;
    ECode ec = Take(permits, true, nanos > 0 ? nanos : 0, false, remaining, got);
    if (nullptr != taken) {
        *taken = got;
    }
    return ec;
}

ECode Semaphore::ToString(
    /* [out] */ String& desc)
{
    // What Object answers, and not what this method answers: asking Object's
    // static helper would come back here and go round for ever.
    String base;
    FAIL_RETURN(Object::ToString(base));

    Integer permits = 0;
    FAIL_RETURN(AvailablePermits(permits));

    desc = base + String("[Permits = ") + StringUtils::ToString(permits) + String("]");
    return NOERROR;
}

ECode Semaphore::Release()
{
    return Release(1);
}

ECode Semaphore::Release(
    /* [in] */ Integer permits)
{
    if (permits < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);
    // A number of permits that would not fit is not one that is silently taken
    // in and then comes out wrong the next time it is asked for.
    if (mPermits > SEMAPHORE_MAX_PERMITS - permits) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mPermits += permits;
    mFree.notify_all();
    return NOERROR;
}

ECode Semaphore::AvailablePermits(
    /* [out] */ Integer& permits)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    permits = mPermits;
    return NOERROR;
}

ECode Semaphore::DrainPermits(
    /* [out] */ Integer& permits)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    permits = mPermits;
    mPermits = 0;
    return NOERROR;
}

ECode Semaphore::ReducePermits(
    /* [in] */ Integer reduction)
{
    if (reduction < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);

    // Taking away more than there is to take from one that owes permits would
    // leave behind a count that is not a count at all: it would come out the
    // other side as a huge number going. What java raises an Error over there,
    // this answers as the refusal it gives for any number it will not take,
    // and what is counted is left alone.
    if (mPermits < como::core::IInteger::MIN_VALUE + reduction) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mPermits -= reduction;
    return NOERROR;
}

ECode Semaphore::IsFair(
    /* [out] */ Boolean& fair)
{
    fair = mFair;
    return NOERROR;
}

ECode Semaphore::HasQueuedThreads(
    /* [out] */ Boolean& waiting)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    waiting = (mQueued > 0);
    return NOERROR;
}

ECode Semaphore::GetQueueLength(
    /* [out] */ Integer& length)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    length = mQueued;
    return NOERROR;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
