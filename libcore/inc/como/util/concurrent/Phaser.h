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

#ifndef COMO_UTIL_CONCURRENT_PHASER_H_
#define COMO_UTIL_CONCURRENT_PHASER_H_

#include "como/core/SyncObject.h"
#include "como.core.IInteger.h"
#include "como.util.concurrent.IPhaser.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <condition_variable>
#include <mutex>

namespace como {
namespace util {
namespace concurrent {

using como::core::IInteger;
using como::core::SyncObject;

/**
 * A barrier that a number of threads come to and that goes on to the next round
 * when every one of them has come, the counterpart of
 * java.util.concurrent.Phaser. It answers the contract in IPhaser; this is the
 * part that does the counting.
 *
 * How many threads it waits for is told at its making and may be told again at
 * any time, and a thread that has come may take itself out of the count for
 * good. A round is over when every thread counted in has come; the next one
 * begins at once, and the number of rounds gone through grows by one. It is
 * over once no thread is counted in any more, or when ForceTermination is asked
 * of it, and from then on nothing waits for anything and the number of rounds
 * is answered as a negative number.
 *
 * A whole family of them - one made as a child of another - goes through its
 * rounds together: the head of the family keeps the number of rounds, a child
 * is one of the threads its parent waits for, and it comes to its parent when
 * every one of its own threads has come. The head being over is the whole
 * family being over.
 *
 * What is not the same as in java is how the waiting is done: java keeps the
 * whole of the count in one number and changes it without a lock, while this
 * one keeps it behind a mutex held by the head of the family, and waits in
 * slices of a millisecond so that an interrupt can end a wait that may be
 * interrupted. The calls are the same to look at and answer the same things.
 * Java also splits a family into tiers once more than 65535 threads are counted
 * in; this one keeps one count and refuses more than that many, as java does.
 */
class COM_PUBLIC Phaser
    : public SyncObject
    , public IPhaser
{
public:
    COMO_INTERFACE_DECL();

    /**
     * One that waits for no thread at all, with no parent.
     */
    ECode Constructor();

    /**
     * One that waits for parties threads, with no parent.
     *
     * Returns como::core::E_ILLEGAL_ARGUMENT_EXCEPTION when parties is
     * negative or more than 65535.
     */
    ECode Constructor(
        /* [in] */ Integer parties);

    /**
     * One that waits for no thread at all, made a child of parent.
     */
    ECode Constructor(
        /* [in] */ IPhaser* parent);

    /**
     * One that waits for parties threads, made a child of parent.
     *
     * Returns como::core::E_ILLEGAL_ARGUMENT_EXCEPTION when parties is
     * negative or more than 65535.
     */
    ECode Constructor(
        /* [in] */ IPhaser* parent,
        /* [in] */ Integer parties);

    //---- IPhaser ---------------------------------------------------------

    ECode Arrive(
        /* [out] */ Integer& phase) override;

    ECode ArriveAndDeregister(
        /* [out] */ Integer& phase) override;

    ECode ArriveAndAwaitAdvance(
        /* [out] */ Integer& phase) override;

    ECode AwaitAdvance(
        /* [in] */ Integer phase,
        /* [out] */ Integer& result) override;

    ECode AwaitAdvanceInterruptibly(
        /* [in] */ Integer phase,
        /* [out] */ Integer& result) override;

    ECode AwaitAdvanceInterruptibly(
        /* [in] */ Integer phase,
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Integer& result) override;

    ECode Register(
        /* [out] */ Integer& phase) override;

    ECode BulkRegister(
        /* [in] */ Integer parties,
        /* [out] */ Integer& phase) override;

    ECode ForceTermination() override;

    ECode GetPhase(
        /* [out] */ Integer& phase) override;

    ECode GetRegisteredParties(
        /* [out] */ Integer& parties) override;

    ECode GetArrivedParties(
        /* [out] */ Integer& parties) override;

    ECode GetUnarrivedParties(
        /* [out] */ Integer& parties) override;

    ECode IsTerminated(
        /* [out] */ Boolean& terminated) override;

    ECode GetParent(
        /* [out] */ AutoPtr<IPhaser>& parent) override;

    ECode GetRoot(
        /* [out] */ AutoPtr<IPhaser>& root) override;

private:
    /**
     * The head of the family this belongs to: the one that keeps the number of
     * rounds and that every thread in the family waits on. This one itself when
     * it was made with no parent. Nothing has to be held to ask: a parent is
     * given once, at the making.
     */
    Phaser* Root();

    /**
     * The number of rounds gone through, as it is answered: a negative number
     * once this one is over. Every one of a family answers the same, so it is
     * asked of the head of the family. The mutex is held by the caller.
     */
    Integer Phase();

    /**
     * Answers whether this one is over: whether the head of the family is. The
     * mutex is held by the caller.
     */
    Boolean Over();

    /**
     * Brings what this one counts in line with the round the head of the family
     * is going through: once the head has gone on to another round, every
     * thread counted in has to come again. The mutex is held by the caller.
     */
    void Reconcile();

    /**
     * Counts threads in for the round being gone through and for every one
     * after it. Counting in the first of them is what makes a child one of the
     * threads its parent waits for. The mutex is held by the caller.
     */
    ECode RegisterCounted(
        /* [in] */ Integer count,
        /* [out] */ Integer& phase);

    /**
     * Counts this one in as one of the threads its parent waits for, and on up
     * the family for as long as those above it were waiting for nothing. The
     * mutex is held by the caller.
     */
    ECode RegisterWithParent();

    /**
     * Says that a thread has come, and answers the number of the round it came
     * to - a negative one when this one was over already. Coming when nobody is
     * counted in, or when every thread counted in has come already, is refused
     * with como::core::E_ILLEGAL_STATE_EXCEPTION. The mutex is held by the
     * caller.
     */
    ECode ComeTo(
        /* [in] */ Boolean deregistering,
        /* [out] */ Integer& arrivedAt);

    /**
     * Ends the round: this is the arrival of the last thread that had not come.
     * The head of the family goes on to the next round, or is over when nobody
     * is counted in any more; a child comes to its parent instead, and takes
     * itself out of the parent's count when nobody is counted into it any more.
     * The mutex is held by the caller.
     */
    void CompleteRound();

    /**
     * Waits for the round numbered arrivedAt to be over.
     *
     * A nanos of nothing is asking once, there and then, and is answered with
     * como::util::concurrent::E_TIMEOUT_EXCEPTION when the round has not ended
     * yet; more than nothing is a deadline; and less than nothing is a wait
     * without end.
     *
     * Returns como::core::E_INTERRUPTED_EXCEPTION when interruptible and an
     * interrupt ended the wait. The mutex of the head of the family is held by
     * the caller, which is what lets it wait.
     */
    ECode WaitForTheNextRound(
        /* [in] */ Integer arrivedAt,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [in,out] */ std::unique_lock<std::timed_mutex>& guard);

    /**
     * Waits on the condition for one slice, and answers whether the time it was
     * given ran out. The mutex is held by the caller.
     */
    Boolean WaitASlice(
        /* [in,out] */ std::unique_lock<std::timed_mutex>& guard,
        /* [in] */ Boolean interruptible,
        /* [in] */ Boolean timed,
        /* [in] */ std::chrono::steady_clock::time_point deadline);

private:
    /**
     * A mutex that can be waited for with a deadline, which asking for no
     * longer than a stretch of time needs. Every thread in a family waits on
     * the one the head of the family keeps.
     */
    std::timed_mutex mMutex;

    /** Woken when the head of the family goes on to another round, or is over.
     */
    std::condition_variable_any mAdvanced;

    /**
     * The one this was made a child of. It is held on to, so that it outlives
     * this one; mParentSelf is the same one, seen as what it really is, so
     * that this one can come to it.
     */
    AutoPtr<IPhaser> mParent;

    Phaser* mParentSelf;

    /** How many threads are counted in. */
    Integer mParties;

    /** How many of them have not come to the round being gone through. */
    Integer mUnarrived;

    /**
     * The number of the round this one is going through. Only the head of the
     * family keeps it for itself; the others are brought in line with it by
     * Reconcile.
     */
    Integer mPhase;

    /**
     * Whether this one is over. Kept by the head of the family, and read for
     * every one of them from there.
     */
    Boolean mOver;
};

}
}
}

#endif // COMO_UTIL_CONCURRENT_PHASER_H_
