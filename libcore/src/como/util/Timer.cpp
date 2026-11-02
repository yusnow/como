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
    if (task->mOwner != nullptr) {
        // A task stands in one timer at a time, which is what java answers
        // IllegalStateException for.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    task->mOwner = this;
    task->mWhen = Now() + delay;
    task->mPeriod = period;
    task->mFixedRate = fixedRate;
    task->mCancelled = false;
    task->mDone = false;
    mTasks.push_back(task);
    mWaking.notify_one();
    return NOERROR;
}

void Timer::Run()
{
    std::unique_lock<std::mutex> held(mMutex);
    while (!mCancelled) {
        // What is next is the one that is due first, and a task that was
        // cancelled or already ran is not in the running.
        TimerTask* next = nullptr;
        Long when = 0;
        for (size_t i = 0; i < mTasks.size(); i++) {
            TimerTask* one = mTasks[i];
            if (one->mCancelled || one->mDone) {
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
        // What is due runs with the lock let go of: a task that takes its time
        // must not hold up the timer's own bookkeeping.
        held.unlock();
        if (!next->mCancelled) {
            next->mWhen = when;
            next->Run();
        }
        held.lock();
        if (next->mCancelled || next->mPeriod == 0) {
            next->mDone = true;
        }
        else if (next->mFixedRate) {
            // At a fixed rate the next run is counted from this one, so a run
            // that was late does not push the ones after it back.
            next->mWhen = when + next->mPeriod;
        }
        else {
            // At a fixed delay it is counted from the end of this one.
            next->mWhen = Now() + next->mPeriod;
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
    for (size_t i = 0; i < mTasks.size(); i++) {
        TimerTask* one = mTasks[i];
        if (!one->mDone) {
            // What has not run does not run.
            one->mCancelled = true;
        }
    }
    mWaking.notify_all();
}

Integer Timer::Purge()
{
    std::lock_guard<std::mutex> held(mMutex);
    Integer removed = 0;
    for (size_t i = 0; i < mTasks.size(); ) {
        TimerTask* one = mTasks[i];
        if (one->mCancelled || one->mDone) {
            one->mOwner = nullptr;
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
    Timer* owner = mOwner;
    if (nullptr == owner) {
        // What stands in no timer answers false: there is nothing to take it
        // out of, which is what java answers as well.
        mCancelled = true;
        return false;
    }
    std::lock_guard<std::mutex> held(owner->mMutex);
    if (mCancelled || mDone) {
        return false;
    }
    mCancelled = true;
    return true;
}

Long TimerTask::ScheduledExecutionTime()
{
    Timer* owner = mOwner;
    if (nullptr == owner) {
        return 0;
    }
    std::lock_guard<std::mutex> held(owner->mMutex);
    return mWhen;
}

Boolean TimerTask::IsCancelled()
{
    Timer* owner = mOwner;
    if (nullptr == owner) {
        return mCancelled;
    }
    std::lock_guard<std::mutex> held(owner->mMutex);
    return mCancelled;
}

}  // namespace util
}  // namespace como
