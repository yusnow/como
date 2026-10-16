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

#ifndef COMO_UTIL_CONCURRENT_CYCLICBARRIER_H_
#define COMO_UTIL_CONCURRENT_CYCLICBARRIER_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.ICyclicBarrier.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <condition_variable>
#include <mutex>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {

/**
 * A meeting place that a number of threads come to and wait at until all of
 * them have come, the counterpart of java.util.concurrent.CyclicBarrier, see
 * libcore/luni java/util/concurrent/CyclicBarrier.java. How many have to come
 * is fixed when it is made; the last one to come lets all of them go on at
 * once.
 *
 * It is cyclic: once the threads have been let through, it is as good as new
 * and the same threads may come to it again, which is what sets it apart from a
 * latch. Every going-through is a round of its own, and what a thread is told
 * is which place in the round it came to.
 *
 * A barrier is broken when a thread that was waiting at it does not see the
 * round out - when it is interrupted, when it gives up waiting, or when the
 * barrier is reset while it waits. A broken barrier answers every later wait
 * with como::util::concurrent::E_BROKEN_BARRIER_EXCEPTION until it is reset,
 * and it is broken for all of the threads of that round and not only for the
 * one that gave up: a round either happens or it does not.
 *
 * What java lets be handed in to be run once per round, when the last thread
 * comes - the barrier action - cannot be asked of an interface here, so it is
 * not declared.
 */
class COM_PUBLIC CyclicBarrier
    : public SyncObject
    , public ICyclicBarrier
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ Integer parties);

    ECode GetParties(
        /* [out] */ Integer& parties) override;

    ECode Await(
        /* [out] */ Integer& index) override;

    ECode AwaitInterruptibly(
        /* [out] */ Integer& index) override;

    ECode Await(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Integer& index) override;

    ECode IsBroken(
        /* [out] */ Boolean& broken) override;

    ECode Reset() override;

    ECode GetNumberWaiting(
        /* [out] */ Integer& waiting) override;

private:
    /**
     * Comes to this barrier and waits for the round it came to to be seen out,
     * and lets an interrupt end the wait when interruptible. When timed, it
     * waits no longer than nanos nanoseconds, and a nanos that is not positive
     * is no wait at all: it is asked once, there and then. When it is not
     * timed, nanos is not looked at and it waits however long it takes.
     * Answers through index the place in the round this thread came to.
     */
    ECode WaitFor(
        /* [in] */ Boolean interruptible,
        /* [in] */ Boolean timed,
        /* [in] */ Long nanos,
        /* [out] */ Integer& index);

    /**
     * Breaks the round that is being waited out: every thread waiting at it is
     * answered with como::util::concurrent::E_BROKEN_BARRIER_EXCEPTION, and
     * the barrier stays broken until it is reset. The mutex is held by the
     * caller.
     */
    void BreakThisRound();

    std::mutex mMutex;

    std::condition_variable mRoundOver;

    Integer mParties = 0;

    /**
     * How many of the threads of this round have still to come. It is the
     * number of parties at the beginning of a round and is nothing once the
     * last one has come.
     */
    Integer mStillToCome = 0;

    /**
     * Which round this is. A round is over - and the next one begun - when
     * this number changes, which is what a thread waiting at the barrier looks
     * for.
     */
    Long mRound = 0;

    /**
     * Which round was broken, or -1 when none was. Kept as a round number
     * rather than as one answer of yes or no, so that a thread that was woken
     * can tell which of the two ways its own round ended even after the next
     * one has begun.
     */
    Long mBrokenRound = -1;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_CYCLICBARRIER_H_
