//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#include "como/util/Timer.h"
#include <chrono>

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace util {

Long Timer::Now()
{
    auto since = std::chrono::system_clock::now().time_since_epoch();
    return (Long)std::chrono::duration_cast<std::chrono::milliseconds>(since).count();
}

Timer::Timer()
{
    // The thread is made here and not at the first task: a timer that is
    // cancelled before anything is put in still knows it was cancelled, and a
    // thread made later would have to be told about it separately.
    mThread = std::thread([this]() {
        Run();
    });
}

Timer::~Timer()
{
    Cancel();
    if (mThread.joinable()) {
        mThread.join();
    }
}

ECode Timer::Schedule(
    /* [in] */ TimerTask* task,
    /* [in] */ Long delay)
{
    return PutIn(task, delay, 0, false);
}

ECode Timer::Schedule(
    /* [in] */ TimerTask* task,
    /* [in] */ Long delay,
    /* [in] */ Long period)
{
    if (period <= 0) {
        // A run that repeats every nothing or every less than nothing is not
        // a run, which is what java answers.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return PutIn(task, delay, period, false);
}

ECode Timer::ScheduleAtFixedRate(
    /* [in] */ TimerTask* task,
    /* [in] */ Long delay,
    /* [in] */ Long period)
{
    if (period <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return PutIn(task, delay, period, true);
}

ECode Timer::PutIn(
    /* [in] */ TimerTask* task,
    /* [in] */ Long delay,
    /* [in] */ Long period,
    /* [in] */ Boolean fixedRate)
{
    if (nullptr == task) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (delay < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    std::lock_guard<std::mutex> held(mMutex);
    if (mCancelled) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    {
        std::lock_guard<std::mutex> heldTask(task->mMutex);
        // A task stands in one timer at a time, and one that was taken out of
        // the running - because it was cancelled or because it ran once - is
        // not put in again: java answers IllegalStateException for all three.
        if (TimerTask::VIRGIN != task->mState) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        task->mState = TimerTask::SCHEDULED;
        task->mWhen = Now() + delay;
        // A period of less than nothing is how a fixed rate is told apart from
        // a fixed delay, which is how java tells them apart as well.
        task->mPeriod = fixedRate ? -period : period;
    }
    mTasks.push_back(task);
    mWaking.notify_one();
    return NOERROR;
}

void Timer::Run()
{
    std::unique_lock<std::mutex> held(mMutex);
    while (!mCancelled) {
        // What is next is the one that is due first among those that are still
        // to run; a task that was cancelled or that already ran is not among
        // them, and one that is running is skipped - it stays in the list so
        // that whoever holds it knows it is still being used.
        TimerTask* next = nullptr;
        Long when = 0;
        for (size_t i = 0; i < mTasks.size(); i++) {
            TimerTask* one = mTasks[i];
            std::lock_guard<std::mutex> heldTask(one->mMutex);
            if (TimerTask::SCHEDULED != one->mState || one->mRunning) {
                continue;
            }
            if (nullptr == next || one->mWhen < when) {
                next = one;
                when = one->mWhen;
            }
        }
        if (nullptr == next) {
            // Nothing stands: wait until something is put in or the timer is
            // cancelled.
            mWaking.wait(held);
            continue;
        }
        Long now = Now();
        if (when > now) {
            mWaking.wait_for(held, std::chrono::milliseconds(when - now));
            // What was waited for may have been cancelled or overtaken while
            // the wait ran, so the next one is looked for again.
            continue;
        }
        Boolean oneShot = false;
        {
            std::lock_guard<std::mutex> heldTask(next->mMutex);
            if (TimerTask::SCHEDULED != next->mState || next->mRunning) {
                // It was cancelled or taken by this same thread before, which
                // the look above did not see.
                continue;
            }
            oneShot = (0 == next->mPeriod);
            next->mRunning = true;
            if (oneShot) {
                // A task that runs once has run: java sets this before the run
                // as well, which is why cancelling it while it runs answers
                // false.
                next->mState = TimerTask::EXECUTED;
            }
            else {
                // The next run is counted before this one runs, which is what
                // java does: a task that asks when it was to run while it runs
                // is answered this one, not the next.
                next->mWhen = (next->mPeriod < 0)
                        ? (when - next->mPeriod) : (Now() + next->mPeriod);
            }
        }
        // What is due runs with the lock let go of: a task that takes its time
        // must not hold up the timer's own bookkeeping.
        held.unlock();
        next->Run();
        held.lock();
        {
            std::lock_guard<std::mutex> heldTask(next->mMutex);
            next->mRunning = false;
        }
        if (oneShot) {
            // It is out of the list as soon as it ran, which is why a purge
            // afterwards finds nothing to take out - java's answer as well.
            for (size_t i = 0; i < mTasks.size(); i++) {
                if (mTasks[i] == next) {
                    mTasks.erase(mTasks.begin() + i);
                    break;
                }
            }
        }
    }
}

void Timer::Cancel()
{
    std::lock_guard<std::mutex> held(mMutex);
    if (mCancelled) {
        return;
    }
    mCancelled = true;
    // What has not run does not run, and the list is let go of: java clears
    // its queue here as well, which is why asking for the cancelled ones
    // afterwards answers none and why a task that was in the list still
    // answers that it was cancelled - its own state is not touched by this.
    mTasks.clear();
    mWaking.notify_all();
}

Integer Timer::Purge()
{
    std::lock_guard<std::mutex> held(mMutex);
    Integer removed = 0;
    for (size_t i = 0; i < mTasks.size(); ) {
        TimerTask* one = mTasks[i];
        Boolean cancelled = false;
        {
            std::lock_guard<std::mutex> heldTask(one->mMutex);
            // What is running stays where it is: its holder may not let go of
            // it while the run is under way.
            cancelled = (TimerTask::CANCELLED == one->mState && !one->mRunning);
        }
        if (cancelled) {
            mTasks.erase(mTasks.begin() + i);
            removed++;
        }
        else {
            i++;
        }
    }
    return removed;
}

Boolean Timer::IsCancelled() const
{
    std::lock_guard<std::mutex> held(mMutex);
    return mCancelled;
}

//-------------------------------------------------------------------------
// The task.
//-------------------------------------------------------------------------

Boolean TimerTask::Cancel()
{
    std::lock_guard<std::mutex> held(mMutex);
    // What is answered is whether it stood in a timer and had not run yet: a
    // task that never was put in, one that ran once, and one that was
    // cancelled before all answer false, and a timer being cancelled does not
    // change what its tasks hold.
    Boolean stood = (SCHEDULED == mState);
    mState = CANCELLED;
    return stood;
}

Long TimerTask::ScheduledExecutionTime()
{
    std::lock_guard<std::mutex> held(mMutex);
    if (VIRGIN == mState) {
        // It was never put in a timer, which java answers as nothing.
        return 0;
    }
    // What is answered is the run that is in progress, or the one that is
    // next while nothing has run yet: the time held is the next one, and a
    // period of less than nothing is a fixed rate counted from the run before
    // it, so the run before it is what it is taken away from either way.
    return (mPeriod < 0) ? (mWhen + mPeriod) : (mWhen - mPeriod);
}

Boolean TimerTask::IsCancelled()
{
    std::lock_guard<std::mutex> held(mMutex);
    return (CANCELLED == mState);
}

}  // namespace util
}  // namespace como
