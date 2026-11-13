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
 * The tasks are held by the caller and not kept alive by the timer, which is
 * how java holds them as well: a task that has run once leaves the timer by
 * itself, and one that runs again and again is put back after each run.
 *
 * What is not the same as java, told straight: java hands a task over to the
 * garbage collector and the queue keeps it alive until the timer is done with
 * it. Here the caller holds it and the timer only points at it, so a task that
 * stands in a timer - or that is being run by one - must not be let go of.
 * Cancelling the timer (or letting it be destroyed, which cancels it and joins
 * its thread) is the one sure way to know that nothing of it is under way any
 * more; a task that was cancelled and taken out by a purge is likewise the
 * caller's to free, but a purge leaves a task alone while it runs, so it may
 * take a second purge to get that answer.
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
     * on ends. What stands in the tasks is not changed by this - a task that
     * was put in still answers that it was cancelled when it is asked, which
     * is what java answers. Calling it again has no effect.
     */
    void Cancel();

    /**
     * Takes the cancelled tasks that still stand in the timer out of it and
     * answers how many went, which is what java's purge answers as well: a
     * task that has run once is already out, and after the timer was
     * cancelled there is nothing left to take out.
     *
     * A task that is running is left where it is - it is not one the caller
     * may let go of yet - so a second purge may be needed for it.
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
