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

#include "como/util/concurrent/CountDownLatch.h"

#include <como/core/Thread.h>

namespace como {
namespace util {
using como::core::Thread;

namespace concurrent {

COMO_INTERFACE_IMPL_1(CountDownLatch, SyncObject, ICountDownLatch);

ECode CountDownLatch::Constructor(
    /* [in] */ Integer count)
{
    if (count < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mCount = count;
    return NOERROR;
}

ECode CountDownLatch::WaitFor(
    /* [in] */ Boolean interruptible,
    /* [in] */ Boolean timed,
    /* [in] */ Long nanos,
    /* [out] */ Boolean* opened)
{
    if (nullptr != opened) {
        *opened = false;
    }

    // An interrupt that came before the wait ends it, the way
    // java.util.concurrent.CountDownLatch.await answers by raising
    // InterruptedException.
    if (interruptible && Thread::Interrupted()) {
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    // How long is waited: for ever when no time was given at all, and when a
    // time was given, no longer than nanos nanoseconds. A time that is not
    // positive is no wait at all - which is what the interface says of it -
    // and it is asked once, there and then, the way java answers
    // await(timeout) of a timeout of nothing: the latch is not open, and
    // nothing is waited for. "Nothing was given" and "less than nothing was
    // given" are not the same question, which is why timed is asked on its
    // own.
    Boolean askedOnce = (timed && nanos <= 0);
    Boolean deadlineGiven = (timed && nanos > 0);
    std::chrono::steady_clock::time_point deadline;
    if (deadlineGiven) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    std::unique_lock<std::mutex> guard(mMutex);

    while (mCount > 0) {
        if (askedOnce) {
            break;
        }

        if (interruptible && Thread::Interrupted()) {
            return como::core::E_INTERRUPTED_EXCEPTION;
        }

        if (deadlineGiven || interruptible) {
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
            if (std::cv_status::timeout == mOpened.wait_until(guard, until)) {
                // A slice ending is not the wait ending: only the deadline is.
                if (!deadlineGiven || until < deadline) {
                    continue;
                }
                break;
            }
        }
        else {
            mOpened.wait(guard);
        }
    }

    Boolean open = (0 == mCount);
    if (nullptr != opened) {
        *opened = open;
    }
    return NOERROR;
}

ECode CountDownLatch::Await()
{
    return WaitFor(false, false, 0, nullptr);
}

ECode CountDownLatch::AwaitInterruptibly()
{
    return WaitFor(true, false, 0, nullptr);
}

ECode CountDownLatch::Await(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* opened)
{
    if (nullptr == unit) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    return WaitFor(true, true, nanos, opened);
}

ECode CountDownLatch::CountDown()
{
    {
        std::lock_guard<std::mutex> guard(mMutex);
        if (0 == mCount) {
            // A latch that is open already stays open: counting it down again
            // does nothing at all, which is what
            // java.util.concurrent.CountDownLatch does.
            return NOERROR;
        }
        mCount--;
        if (mCount > 0) {
            return NOERROR;
        }
    }
    // Every thread waiting at it is woken, and each of them sees the number
    // is nothing.
    mOpened.notify_all();
    return NOERROR;
}

ECode CountDownLatch::GetCount(
    /* [out] */ Long& count)
{
    std::lock_guard<std::mutex> guard(mMutex);
    count = mCount;
    return NOERROR;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
