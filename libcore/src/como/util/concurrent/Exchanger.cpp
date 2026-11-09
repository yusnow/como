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

#include "como/util/concurrent/Exchanger.h"

#include <como/core/Thread.h>

using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(Exchanger, SyncObject, IExchanger);

ECode Exchanger::Meet(
    /* [in] */ IInterface* x,
    /* [in] */ Boolean interruptible,
    /* [in] */ Boolean timed,
    /* [in] */ Long nanos,
    /* [out] */ AutoPtr<IInterface>& other)
{
    other = nullptr;

    // An interrupt that came before the wait ends it, the way
    // java.util.concurrent.Exchanger.exchange answers by raising
    // InterruptedException.
    if (interruptible && Thread::Interrupted()) {
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    // How long is waited: for ever when no time was given at all, and when a
    // time was given, no longer than nanos nanoseconds. A time that is not
    // positive is no wait at all - which is what the interface says of it -
    // and it is asked once, there and then, the way java answers
    // exchange(x, timeout) of a timeout of nothing: nobody is here to meet,
    // so nothing is handed over. "Nothing was given" and "less than nothing
    // was given" are not the same question, which is why timed is asked on its
    // own.
    Boolean askedOnce = (timed && nanos <= 0);
    Boolean deadlineGiven = (timed && nanos > 0);
    std::chrono::steady_clock::time_point deadline;
    if (deadlineGiven) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    std::unique_lock<std::mutex> guard(mMutex);

    if (nullptr == mWaiting) {
        if (askedOnce) {
            // Nobody is here to meet, and asked once there and then: nothing
            // is handed over, and the place is left as it was.
            return E_TIMEOUT_EXCEPTION;
        }

        // Nobody is here yet: a meeting of this thread's own is made and left
        // here, and this thread waits for somebody to come and take it.
        Meeting mine;
        mine.brought = x;
        mWaiting = &mine;
        Long meeting = mMeeting;

        while (!mine.taken && mMeeting == meeting) {
            if (interruptible && Thread::Interrupted()) {
                // Nothing is handed over: what was left here is taken away
                // again, and the place is free for the next two threads.
                mWaiting = nullptr;
                mMeeting++;
                return como::core::E_INTERRUPTED_EXCEPTION;
            }

            if (deadlineGiven || interruptible) {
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
                    if (!deadlineGiven || soon < until) {
                        until = soon;
                    }
                }
                if (std::cv_status::timeout == mMet.wait_until(guard, until)) {
                    // A slice ending is not the wait ending: only the deadline
                    // is.
                    if (!deadlineGiven || until < deadline) {
                        continue;
                    }
                    /**
                     * The deadline fell while this thread stood waiting for
                     * the lock back, and the hand of the other side met it in
                     * that gap: what was left for this thread is what comes
                     * out of here, and only a wait that nobody met ends
                     * unmet (B257) - the way the SynchronousQueue and the
                     * LinkedTransferQueue both answer it, and the way java
                     * answers a deadline that lost the race with a meeting.
                     */
                    if (mine.taken) {
                        break;
                    }
                    mWaiting = nullptr;
                    mMeeting++;
                    return E_TIMEOUT_EXCEPTION;
                }
            }
            else {
                mMet.wait(guard);
            }
        }

        if (!mine.taken) {
            // The place was taken away from this thread by a reset of the
            // meeting - by nobody, as there is none here - so nothing is handed
            // over.
            return E_TIMEOUT_EXCEPTION;
        }

        // Somebody came: what they left for this thread is what is answered,
        // read from this thread's own meeting and not from a place that another
        // meeting may have taken since.
        other = mine.leftForThem;
        return NOERROR;
    }

    // Somebody is waiting: what they brought is taken, what was brought here is
    // left for them in their own meeting, and both of them go on.
    Meeting* theirs = mWaiting;
    AutoPtr<IInterface> got = theirs->brought;
    theirs->leftForThem = x;
    theirs->taken = true;
    mWaiting = nullptr;
    mMeeting++;
    mMet.notify_all();

    other = got;
    return NOERROR;
}

ECode Exchanger::Exchange(
    /* [in] */ IInterface* x,
    /* [out] */ AutoPtr<IInterface>& other)
{
    return Meet(x, false, false, 0, other);
}

ECode Exchanger::ExchangeInterruptibly(
    /* [in] */ IInterface* x,
    /* [out] */ AutoPtr<IInterface>& other)
{
    return Meet(x, true, false, 0, other);
}

ECode Exchanger::Exchange(
    /* [in] */ IInterface* x,
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ AutoPtr<IInterface>& other)
{
    if (nullptr == unit) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    return Meet(x, true, true, nanos, other);
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
