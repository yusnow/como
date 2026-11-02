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
     * Says that this task is not to run; a task that stands in a timer is
     * taken out of it the next time the timer looks for what is next.
     *
     * Answers whether the task stood in a timer at the time of asking, which
     * is what java answers as well.
     */
    Boolean Cancel();

    /**
     * Answers when this task is to run, the last time it was put in a timer
     * for. What it answers while the task runs is the time the run began.
     */
    Long ScheduledExecutionTime();

    /** Answers whether this task was cancelled. */
    Boolean IsCancelled();

private:
    /** When the task is to run next, in milliseconds since the epoch. */
    Long mWhen = 0;

    /** How often it runs, which is 0 for one that runs once. */
    Long mPeriod = 0;

    /** Whether the runs are at a fixed rate rather than at a fixed delay. */
    Boolean mFixedRate = false;

    /** Whether it was cancelled. */
    Boolean mCancelled = false;

    /** Whether it already ran and is not to run again. */
    Boolean mDone = false;

    /** The timer it stands in, if any. */
    Timer* mOwner = nullptr;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_TIMERTASK_H_
