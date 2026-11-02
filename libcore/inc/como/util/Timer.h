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

#ifndef COMO_UTIL_TIMER_H_
#define COMO_UTIL_TIMER_H_

#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>
#include "como/util/TimerTask.h"

namespace como {
namespace util {

/**
 * What runs tasks when the time comes, the counterpart of java's Timer: what
 * is put in it is run on a thread of its own, once after a delay or again and
 * again, at a fixed rate or at a fixed delay.
 *
 * The thread is a thread of the process (std::thread) and not one of the
 * runtime's: a timer that stood on the runtime's own threads would have to be
 * started and stopped by whoever owns them, and what a timer promises is only
 * that the task runs - not where.
 *
 * What is not done here yet, told straight: the tasks are held by the caller
 * and not kept alive by the timer (java holds them as well, but its queue
 * drops a task once it is done, which here happens at Purge or at the next
 * look).
 */
class COM_PUBLIC Timer
{
    friend class TimerTask;

public:
    Timer();

    ~Timer();

    /**
     * Puts the task in to run once, after the delay given (in milliseconds,
     * counted from now).
     *
     * Returns E_ILLEGAL_STATE_EXCEPTION when the timer was cancelled or the
     * task already stands in a timer, and E_ILLEGAL_ARGUMENT_EXCEPTION when
     * the delay is less than nothing.
     */
    ECode Schedule(
        /* [in] */ TimerTask* task,
        /* [in] */ Long delay);

    /**
     * Puts the task in to run after the delay given and then again every
     * period, the next run counted from the end of the one before it (java's
     * fixed-delay scheduling).
     *
     * Returns the same codes as Schedule, and E_ILLEGAL_ARGUMENT_EXCEPTION
     * when the period is nothing or less.
     */
    ECode Schedule(
        /* [in] */ TimerTask* task,
        /* [in] */ Long delay,
        /* [in] */ Long period);

    /**
     * Puts the task in to run after the delay given and then again every
     * period, the next run counted from the one before it and not from its end
     * (java's fixed-rate scheduling): a run that is late does not push the
     * ones after it back.
     *
     * Returns the same codes as Schedule.
     */
    ECode ScheduleAtFixedRate(
        /* [in] */ TimerTask* task,
        /* [in] */ Long delay,
        /* [in] */ Long period);

    /**
     * Stops this timer: what has not run does not run, and the thread it stood
     * on ends. Calling it again has no effect.
     */
    void Cancel();

    /**
     * Takes the cancelled and the finished tasks out of the timer and answers
     * how many went, which is what java's purge answers as well.
     */
    Integer Purge();

    /** Answers whether this timer was cancelled. */
    Boolean IsCancelled() const;

    /** Milliseconds since the epoch, which is the clock this timer counts on
     * and the one its tasks answer their times in. */
    static Long Now();

private:
    /** Puts the task in with the shape of run asked for, which is the one
     * place the three ways in agree on. */
    ECode PutIn(
        /* [in] */ TimerTask* task,
        /* [in] */ Long delay,
        /* [in] */ Long period,
        /* [in] */ Boolean fixedRate);

    /** What the thread does: waits for the next due task, runs what is due. */
    void Run();

    mutable std::mutex mMutex;

    std::condition_variable mWaking;

    std::vector<TimerTask*> mTasks;

    Boolean mCancelled = false;

    std::thread mThread;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_TIMER_H_
