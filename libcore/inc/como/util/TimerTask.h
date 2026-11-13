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

#ifndef COMO_UTIL_TIMERTASK_H_
#define COMO_UTIL_TIMERTASK_H_

#include "como/core/SyncObject.h"
#include <mutex>

namespace como {
namespace util {

class Timer;

/**
 * What a timer runs, the counterpart of java's TimerTask: a caller writes Run
 * and the timer calls it when the time comes. What the task knows of itself -
 * when it is to run, whether it is cancelled - is asked through Cancel and
 * ScheduledExecutionTime, which is what java's own task answers as well.
 *
 * A task stands in one timer at a time: what is put into a timer and then into
 * another is taken for one that was never put in the first (java answers
 * IllegalStateException there).
 */
class COM_PUBLIC TimerTask
{
    friend class Timer;

public:
    TimerTask() = default;

    virtual ~TimerTask() = default;

    /** What the timer runs when the time comes. */
    virtual void Run() = 0;

    /**
     * Says that this task is not to run; a task that is due stays where it is
     * until the timer looks again, and a run that has begun runs to its end.
     *
     * Answers whether the task stood in a timer and had not run yet when it was
     * asked, which is what java answers as well: a task that was never put in,
     * one that already ran, and one that was cancelled before, all answer
     * false - including a task whose timer was cancelled, which java answers
     * true for, because cancelling a timer does not change what its tasks hold.
     */
    Boolean Cancel();

    /**
     * Answers when the task was to run the last time it ran, which is what
     * java answers: the run in progress while one is in progress, the one that
     * is next before anything has run. A task that was never put in a timer
     * answers 0.
     */
    Long ScheduledExecutionTime();

    /** Answers whether this task was cancelled. */
    Boolean IsCancelled();

private:
    /**
     * What a task is at, the four states java keeps as well. A task that ran
     * once stays EXECUTED; one that runs again and again is SCHEDULED between
     * its runs, which is why cancelling it in between answers true.
     */
    enum State
    {
        VIRGIN = 0,
        SCHEDULED = 1,
        EXECUTED = 2,
        CANCELLED = 3
    };

    /** What stands below is guarded by this, and the timer asks for it while
     * holding its own, so the timer comes first in the order. */
    mutable std::mutex mMutex;

    Integer mState = VIRGIN;

    /** When the task is to run next, in milliseconds since the epoch. */
    Long mWhen = 0;

    /** How often it runs: 0 for one that runs once, more than 0 for a fixed
     * delay, less than 0 for a fixed rate (which is how java tells them apart
     * as well). */
    Long mPeriod = 0;

    /** Whether a run of it is under way: such a task stays in the timer's
     * list - so that whoever holds it may not let go of it yet - but it is
     * not one the timer looks at, and it is not one a purge takes out. */
    Boolean mRunning = false;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_TIMERTASK_H_
