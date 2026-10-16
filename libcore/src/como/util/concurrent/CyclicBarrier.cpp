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

#include "como/util/concurrent/CyclicBarrier.h"

#include <como/core/Thread.h>

namespace como {
namespace util {
using como::core::Thread;

namespace concurrent {

COMO_INTERFACE_IMPL_1(CyclicBarrier, SyncObject, ICyclicBarrier);

ECode CyclicBarrier::Constructor(
    /* [in] */ Integer parties)
{
    if (parties <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mParties = parties;
    mStillToCome = parties;
    return NOERROR;
}

void CyclicBarrier::BreakThisRound()
{
    // A round either happens or it does not: the threads that were waiting at
    // it are told it did not, and the next thread to come is told the same
    // until this barrier is reset.
    //
    // The count of how many are still to come goes back to the beginning, the
    // way java's breakBarrier sends it there (it sets count = parties): a
    // round nobody is going to see out has nobody waiting at it, and java
    // answers getNumberWaiting of a broken barrier as nothing.
    mBrokenRound = mRound;
    mStillToCome = mParties;
    mRoundOver.notify_all();
}

ECode CyclicBarrier::WaitFor(
    /* [in] */ Boolean interruptible,
    /* [in] */ Boolean timed,
    /* [in] */ Long nanos,
    /* [out] */ Integer& index)
{
    index = -1;

    // How long is waited: for ever when no time was given at all, and when a
    // time was given, no longer than nanos nanoseconds. A time that is not
    // positive is no wait at all - which is what the interface says of it -
    // and it is asked once, there and then, the way java answers a timeout of
    // nothing: a round it cannot wait out is a round that does not happen.
    // "Nothing was given" and "less than nothing was given" are not the same
    // question, which is why timed is asked on its own.
    Boolean askedOnce = (timed && nanos <= 0);
    Boolean deadlineGiven = (timed && nanos > 0);
    std::chrono::steady_clock::time_point deadline;
    if (deadlineGiven) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    std::unique_lock<std::mutex> guard(mMutex);

    if (mBrokenRound == mRound) {
        return E_BROKEN_BARRIER_EXCEPTION;
    }

    // An interrupt that came before the wait ends it, the way
    // java.util.concurrent.CyclicBarrier.await answers by raising
    // InterruptedException - but only after the round has been asked about,
    // which is the order java asks them in: its dowait raises
    // BrokenBarrierException where it asks whether the round was broken, and
    // only afterwards looks at the interrupt. So a thread that comes to a
    // broken round holding an interrupt is answered about the round, and it
    // keeps its interrupt (java leaves the flag set there).
    if (interruptible && Thread::Interrupted()) {
        BreakThisRound();
        return como::core::E_INTERRUPTED_EXCEPTION;
    }

    // The place in the round this thread came to: one fewer than the number of
    // parties for the first to come, and nothing for the last one.
    Long round = mRound;
    index = --mStillToCome;

    if (0 == index) {
        // The last one to come: the round is over and the next one begins, and
        // every thread waiting at it goes on.
        mStillToCome = mParties;
        mRound++;
        mRoundOver.notify_all();
        return NOERROR;
    }

    while (mRound == round && mBrokenRound != round) {
        if (askedOnce) {
            // Nobody is coming: asked once, there and then, it is answered.
            // The round is broken for everybody, the way it is when a thread
            // gives up waiting.
            BreakThisRound();
            return E_TIMEOUT_EXCEPTION;
        }

        if (interruptible && Thread::Interrupted()) {
            BreakThisRound();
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
                if (!deadlineGiven || soon < until) {
                    until = soon;
                }
            }
            if (std::cv_status::timeout
                    == mRoundOver.wait_until(guard, until)) {
                // A slice ending is not the wait ending: only the deadline is.
                if (!deadlineGiven || until < deadline) {
                    continue;
                }
                /**
                 * Out of time. Whether this one is answered with
                 * E_TIMEOUT_EXCEPTION depends on whether it is the one that
                 * broke the round: another that ran out of time at the very
                 * same moment may have broken it already, and such a thread
                 * wakes to find the round broken. java asks about the break
                 * before it asks about the time - its dowait raises
                 * BrokenBarrierException where it asks whether the generation
                 * is broken, and only afterwards TimeoutException - so
                 * **exactly one** of the threads waiting at a round is
                 * answered TimeoutException, whichever got there first, and
                 * every other one is answered BrokenBarrierException. (300
                 * rounds on a JDK, at 1 ms and again at 200 ms: one
                 * TimeoutException and one BrokenBarrierException, every
                 * round.)
                 *
                 * Answering E_TIMEOUT_EXCEPTION to every one of them - which
                 * is what this used to do - is not only not what java answers,
                 * it cannot be answered on purpose either: which of these
                 * threads wakes first is not a thing anyone can say.
                 */
                if (mBrokenRound == round) {
                    return E_BROKEN_BARRIER_EXCEPTION;
                }
                // The round did not happen, for everybody who was waiting at it
                // and not only for this thread.
                BreakThisRound();
                return E_TIMEOUT_EXCEPTION;
            }
        }
        else {
            mRoundOver.wait(guard);
        }
    }

    if (mBrokenRound == round) {
        return E_BROKEN_BARRIER_EXCEPTION;
    }
    return NOERROR;
}

ECode CyclicBarrier::GetParties(
    /* [out] */ Integer& parties)
{
    std::lock_guard<std::mutex> guard(mMutex);
    parties = mParties;
    return NOERROR;
}

ECode CyclicBarrier::Await(
    /* [out] */ Integer& index)
{
    return WaitFor(false, false, 0, index);
}

ECode CyclicBarrier::AwaitInterruptibly(
    /* [out] */ Integer& index)
{
    return WaitFor(true, false, 0, index);
}

ECode CyclicBarrier::Await(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Integer& index)
{
    if (nullptr == unit) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    return WaitFor(true, true, nanos, index);
}

ECode CyclicBarrier::IsBroken(
    /* [out] */ Boolean& broken)
{
    std::lock_guard<std::mutex> guard(mMutex);
    broken = (mBrokenRound == mRound);
    return NOERROR;
}

ECode CyclicBarrier::Reset()
{
    {
        std::lock_guard<std::mutex> guard(mMutex);
        // The round that is being waited out is broken, so that every thread
        // waiting at it is answered; then the next one starts from nothing.
        //
        // What is remembered as broken stays the number of the round that was
        // broken and is not cleared: a thread that was waiting at that round
        // asks whether it was its own round that was broken, so clearing the
        // number here would let such a thread wake, find a round number that
        // is not its own, and believe the round happened. The round that begins
        // now is a different number, so it is not the broken one.
        BreakThisRound();
        mRound++;
        mStillToCome = mParties;
    }
    mRoundOver.notify_all();
    return NOERROR;
}

ECode CyclicBarrier::GetNumberWaiting(
    /* [out] */ Integer& waiting)
{
    std::lock_guard<std::mutex> guard(mMutex);
    waiting = mParties - mStillToCome;
    return NOERROR;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
