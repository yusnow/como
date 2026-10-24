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
#include "como/util/concurrent/Phaser.h"

#include "como.core.IInteger.h"
#include "como/core/Thread.h"

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

/** How many threads may be counted in, which is the most java counts: what
 * java.util.concurrent.Phaser says as MAX_PARTIES. */
static const Integer MAX_PARTIES = 65535;

COMO_INTERFACE_IMPL_1(Phaser, SyncObject, IPhaser);

ECode Phaser::Constructor()
{
    return Constructor(nullptr, 0);
}

ECode Phaser::Constructor(
    /* [in] */ Integer parties)
{
    return Constructor(nullptr, parties);
}

ECode Phaser::Constructor(
    /* [in] */ IPhaser* parent)
{
    return Constructor(parent, 0);
}

ECode Phaser::Constructor(
    /* [in] */ IPhaser* parent,
    /* [in] */ Integer parties)
{
    // Room for less than no thread, or for more than an Integer can keep count
    // of in the way java keeps it, is what java refuses at the making of it.
    if ((parties < 0) || (parties > MAX_PARTIES)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // Nothing is made a child of nothing, which is what java does with a
    // parent of null.
    mParent = parent;
    mParentSelf = (nullptr == parent) ? nullptr : (Phaser*)parent;
    mParties = 0;
    mUnarrived = 0;
    mPhase = 0;
    mOver = false;

    if (parties > 0) {
        // Being counted in for the first time is what makes this one a thread
        // its parent waits for.
        if (nullptr != mParentSelf) {
            std::unique_lock<std::timed_mutex> guard(Root()->mMutex);
            if (!Root()->mOver) {
                FAIL_RETURN(RegisterWithParent());
            }
        }
        mParties = parties;
        mUnarrived = parties;
    }
    return NOERROR;
}

//---- IPhaser -------------------------------------------------------------

ECode Phaser::Arrive(
    /* [out] */ Integer& phase)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);

    Integer arrivedAt = 0;
    FAIL_RETURN(ComeTo(false, arrivedAt));
    phase = arrivedAt;
    return NOERROR;
}

ECode Phaser::ArriveAndDeregister(
    /* [out] */ Integer& phase)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);

    Integer arrivedAt = 0;
    FAIL_RETURN(ComeTo(true, arrivedAt));
    phase = arrivedAt;
    return NOERROR;
}

ECode Phaser::ArriveAndAwaitAdvance(
    /* [out] */ Integer& phase)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);

    Integer arrivedAt = 0;
    FAIL_RETURN(ComeTo(false, arrivedAt));
    if (Over()) {
        // It was over already, or this thread's coming was what took the last
        // thread out of the count.
        phase = Phase();
        return NOERROR;
    }

    // What is waited for is the round this thread came to being over, whether
    // it was this thread's coming that ended it or not. No interrupt ends this
    // wait, which is what java.util.concurrent.Phaser does here.
    WaitForTheNextRound(arrivedAt, false, -1, guard);
    phase = Phase();
    return NOERROR;
}

ECode Phaser::AwaitAdvance(
    /* [in] */ Integer phase,
    /* [out] */ Integer& result)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);

    // A number of a round that is no round at all is answered as itself, and
    // there is nothing to wait for when the round asked about is not the one
    // being gone through.
    if (phase < 0) {
        result = phase;
        return NOERROR;
    }

    Integer now = Phase();
    if (now != phase) {
        result = now;
        return NOERROR;
    }

    WaitForTheNextRound(phase, false, -1, guard);
    result = Phase();
    return NOERROR;
}

ECode Phaser::AwaitAdvanceInterruptibly(
    /* [in] */ Integer phase,
    /* [out] */ Integer& result)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);

    if (phase < 0) {
        result = phase;
        return NOERROR;
    }

    Integer now = Phase();
    if (now != phase) {
        result = now;
        return NOERROR;
    }

    FAIL_RETURN(WaitForTheNextRound(phase, true, -1, guard));
    result = Phase();
    return NOERROR;
}

ECode Phaser::AwaitAdvanceInterruptibly(
    /* [in] */ Integer phase,
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Integer& result)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    // A time that is not positive is no error and no wait: it is asked once,
    // there and then.
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);

    if (phase < 0) {
        result = phase;
        return NOERROR;
    }

    Integer now = Phase();
    if (now != phase) {
        result = now;
        return NOERROR;
    }

    FAIL_RETURN(WaitForTheNextRound(phase, true, nanos > 0 ? nanos : 0, guard));
    result = Phase();
    return NOERROR;
}

ECode Phaser::Register(
    /* [out] */ Integer& phase)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);
    return RegisterCounted(1, phase);
}

ECode Phaser::BulkRegister(
    /* [in] */ Integer parties,
    /* [out] */ Integer& phase)
{
    if (parties < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);
    return RegisterCounted(parties, phase);
}

ECode Phaser::ForceTermination()
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);

    // It is the head of the family that is made over: every one of them answers
    // the same, and every thread waiting in the family is let go at once. How
    // many threads are counted in is not changed.
    Phaser* head = Root();
    if (!head->mOver) {
        head->mOver = true;
        head->mAdvanced.notify_all();
    }
    return NOERROR;
}

ECode Phaser::GetPhase(
    /* [out] */ Integer& phase)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);
    phase = Phase();
    return NOERROR;
}

ECode Phaser::GetRegisteredParties(
    /* [out] */ Integer& parties)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);
    Reconcile();
    parties = mParties;
    return NOERROR;
}

ECode Phaser::GetArrivedParties(
    /* [out] */ Integer& parties)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);
    Reconcile();
    parties = mParties - mUnarrived;
    return NOERROR;
}

ECode Phaser::GetUnarrivedParties(
    /* [out] */ Integer& parties)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);
    Reconcile();
    parties = mUnarrived;
    return NOERROR;
}

ECode Phaser::IsTerminated(
    /* [out] */ Boolean& terminated)
{
    std::unique_lock<std::timed_mutex> guard(Root()->mMutex);
    terminated = Root()->mOver;
    return NOERROR;
}

ECode Phaser::GetParent(
    /* [out] */ AutoPtr<IPhaser>& parent)
{
    parent = mParent;
    return NOERROR;
}

ECode Phaser::GetRoot(
    /* [out] */ AutoPtr<IPhaser>& root)
{
    root = (IPhaser*)Root();
    return NOERROR;
}

//---- What the counting is -----------------------------------------------

Phaser* Phaser::Root()
{
    Phaser* at = this;
    while (nullptr != at->mParentSelf) {
        at = at->mParentSelf;
    }
    return at;
}

Integer Phaser::Phase()
{
    Phaser* head = Root();
    // What java answers as the number of the last round with the sign bit set
    // on it.
    return head->mOver ? head->mPhase + IInteger::MIN_VALUE : head->mPhase;
}

Boolean Phaser::Over()
{
    return Root()->mOver;
}

void Phaser::Reconcile()
{
    Phaser* head = Root();
    if (this == head) {
        return;
    }

    // Once the head of the family has gone on to another round, every thread
    // counted into this one has to come again.
    if (mPhase != head->mPhase) {
        mPhase = head->mPhase;
        mUnarrived = mParties;
    }
}

ECode Phaser::RegisterCounted(
    /* [in] */ Integer count,
    /* [out] */ Integer& phase)
{
    if (Over()) {
        phase = Phase();
        return NOERROR;
    }

    Reconcile();

    if (mParties + count > MAX_PARTIES) {
        // More than java counts: what java.util.concurrent.Phaser answers here
        // as IllegalStateException.
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    if ((count > 0) && (0 == mParties)) {
        FAIL_RETURN(RegisterWithParent());
    }

    mParties += count;
    mUnarrived += count;
    phase = Phase();
    return NOERROR;
}

ECode Phaser::RegisterWithParent()
{
    if (nullptr == mParentSelf) {
        return NOERROR;
    }

    mParentSelf->Reconcile();

    // One that was waiting for nothing has to be counted into its own parent
    // first, and so on up the family.
    if (0 == mParentSelf->mParties) {
        FAIL_RETURN(mParentSelf->RegisterWithParent());
    }

    if (mParentSelf->mParties >= MAX_PARTIES) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    mParentSelf->mParties++;
    mParentSelf->mUnarrived++;
    return NOERROR;
}

ECode Phaser::ComeTo(
    /* [in] */ Boolean deregistering,
    /* [out] */ Integer& arrivedAt)
{
    if (Over()) {
        arrivedAt = Phase();
        return NOERROR;
    }

    Reconcile();

    if (mUnarrived == 0) {
        // Nobody is counted in, or every one of them has come already: there is
        // no round for this thread to come to, which is what java answers here
        // as IllegalStateException.
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    // The round this thread came to is the one it is answered, even when its
    // coming is what ends that round.
    arrivedAt = mPhase;

    mUnarrived--;
    if (deregistering) {
        mParties--;
    }

    if (mUnarrived == 0) {
        CompleteRound();
    }
    return NOERROR;
}

void Phaser::CompleteRound()
{
    if (nullptr == mParentSelf) {
        // The head of the family: the round is over and the next one begins, or
        // the whole thing is over when nobody is counted in any more, which is
        // the answer java's own onAdvance gives.
        mPhase = (mPhase == IInteger::MAX_VALUE) ? 0 : mPhase + 1;
        if (mParties == 0) {
            mOver = true;
        }
        else {
            mUnarrived = mParties;
        }
        mAdvanced.notify_all();
        return;
    }

    // A child comes to its parent instead of going on to another round of its
    // own: the whole family goes through its rounds together. Taking the last
    // thread out of this one is what takes it out of the parent's count too.
    mParentSelf->Reconcile();
    mParentSelf->mUnarrived--;
    if (mParties == 0) {
        mParentSelf->mParties--;
    }

    if (mParentSelf->mUnarrived == 0) {
        mParentSelf->CompleteRound();
    }
}

ECode Phaser::WaitForTheNextRound(
    /* [in] */ Integer arrivedAt,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [in,out] */ std::unique_lock<std::timed_mutex>& guard)
{
    Boolean timed = (nanos > 0);
    Boolean once = (0 == nanos);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    while (!Over() && (Root()->mPhase == arrivedAt)) {
        // The interrupt is asked about before the time is looked at: java's
        // awaitAdvanceInterruptibly asks it first, so a call that is given no
        // time at all still answers InterruptedException when an interrupt is
        // standing.
        if (interruptible && Thread::Interrupted()) {
            return E_INTERRUPTED_EXCEPTION;
        }
        if (once) {
            // Asked once, there and then, and the round is not over yet.
            return E_TIMEOUT_EXCEPTION;
        }
        if (WaitASlice(guard, interruptible, timed, deadline)) {
            return E_TIMEOUT_EXCEPTION;
        }
    }
    return NOERROR;
}

Boolean Phaser::WaitASlice(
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

    if (std::cv_status::timeout == Root()->mAdvanced.wait_until(guard,
            untilThen)) {
        return timed && untilThen >= deadline;
    }
    return false;
}

}
}
}
