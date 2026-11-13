/*
 * Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
 *
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
 */

#include <gtest/gtest.h>

#include <como/util/Timer.h>
#include <como/util/TimerTask.h>

#include <atomic>
#include <chrono>

using namespace como;
using como::util::Timer;
using como::util::TimerTask;

namespace {

Long Now()
{
    auto since = std::chrono::system_clock::now().time_since_epoch();
    return (Long)std::chrono::duration_cast<std::chrono::milliseconds>(since).count();
}

/** A task that counts how often it ran. */
class CountingTask : public TimerTask
{
public:
    void Run() override
    {
        mRuns++;
    }

    std::atomic<Integer> mRuns = { 0 };
};

/** Waits until the task has run this often, and says whether it got there. */
template <typename ATask>
Boolean Reaches(ATask* task, Integer wanted)
{
    Long deadline = Now() + 2000;
    while (Now() < deadline) {
        if (task->mRuns >= wanted) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return task->mRuns >= wanted;
}

/** Waits this long without anything else to do. */
void Rest(Integer milliseconds)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

}

/**
 * A task put in for a delay runs once when the time comes, and does not run
 * again - java's one-shot schedule.
 */
TEST(TimerTest, AOneshotTaskRunsOnceAfterItsDelay)
{
    Timer timer;
    CountingTask task;

    EXPECT_EQ(NOERROR, timer.Schedule(&task, 120));
    EXPECT_TRUE(Reaches(&task, 1));

    Rest(250);
    EXPECT_EQ(1, (int)task.mRuns) << "a one-shot runs once";
}

/**
 * A task put in with a period runs again and again - java's
 * schedule(task, delay, period).
 */
TEST(TimerTest, ARepeatingTaskRunsAgainAndAgain)
{
    Timer timer;
    CountingTask task;

    EXPECT_EQ(NOERROR, timer.Schedule(&task, 40, 60));
    EXPECT_TRUE(Reaches(&task, 3)) << "three runs inside two seconds";

    timer.Cancel();
}

/**
 * A task cancelled before its time comes does not run, and the second
 * cancel of the same task says it was not put in any more - which is what
 * java's TimerTask.cancel answers.
 */
TEST(TimerTest, CancelKeepsWhatIsPutInFromRunning)
{
    Timer timer;
    CountingTask task;

    EXPECT_EQ(NOERROR, timer.Schedule(&task, 10000));
    EXPECT_TRUE(task.Cancel()) << "the first cancel says it stood in";
    EXPECT_FALSE(task.Cancel()) << "and the second says it did not";

    Rest(300);
    EXPECT_EQ(0, (int)task.mRuns) << "and nothing ran";
}

/**
 * Whatever is put in after the timer was cancelled is refused, the way java
 * answers IllegalStateException.
 */
TEST(TimerTest, ScheduleAfterCancelIsRefused)
{
    Timer timer;
    CountingTask task;

    timer.Cancel();
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, timer.Schedule(&task, 100));
}

/**
 * A task stands in one timer at a time: putting it in another is refused
 * the way java answers IllegalStateException.
 */
TEST(TimerTest, WhatStandsInOneTimerIsNotPutInAnother)
{
    Timer first;
    Timer second;
    CountingTask task;

    EXPECT_EQ(NOERROR, first.Schedule(&task, 5000));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, second.Schedule(&task, 100));

    first.Cancel();
    second.Cancel();
}

/**
 * A delay that is negative and a period that is not a run are refused, the
 * way java answers IllegalArgumentException.
 */
TEST(TimerTest, WhatIsNotARunIsRefused)
{
    Timer timer;
    CountingTask task;

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, timer.Schedule(&task, -1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, timer.Schedule(&task, 0, 0));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, timer.Schedule(&task, 10, -5));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              timer.ScheduleAtFixedRate(&task, 0, 0));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, timer.ScheduleAtFixedRate(&task, -1, 10));

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, timer.Schedule(nullptr, 10));
}

/**
 * Purge takes out what was cancelled and says how many it took, and a second
 * purge finds nothing to take.
 */
TEST(TimerTest, PurgeTakesOutWhatWasCancelled)
{
    Timer timer;
    CountingTask gone;
    CountingTask kept;

    EXPECT_EQ(NOERROR, timer.Schedule(&gone, 100000));
    EXPECT_EQ(NOERROR, timer.Schedule(&kept, 100000));
    EXPECT_TRUE(gone.Cancel());

    EXPECT_EQ(1, (int)timer.Purge());
    EXPECT_EQ(0, (int)timer.Purge()) << "and the second finds nothing";

    timer.Cancel();
}

/**
 * ScheduledExecutionTime answers when the task was put in to run for: about
 * now plus the delay that was asked for.
 */
TEST(TimerTest, ScheduledExecutionTimeIsWhenItWasPutInFor)
{
    Timer timer;
    CountingTask task;

    Long before = Now();
    EXPECT_EQ(NOERROR, timer.Schedule(&task, 200));
    Long at = task.ScheduledExecutionTime();
    EXPECT_GE(at, before + 199);
    EXPECT_LE(at, before + 1200);

    timer.Cancel();
}

/**
 * A task that was run once and cancelled after the fact does not run again,
 * and the timer that holds nothing to do still takes a new task in.
 */
TEST(TimerTest, WhatRanOnceDoesNotRunAgainWhenCancelledAfterTheFact)
{
    Timer timer;
    CountingTask task;

    EXPECT_EQ(NOERROR, timer.Schedule(&task, 60));
    EXPECT_TRUE(Reaches(&task, 1));
    // A one-shot that has already run answers false, which is what java's
    // TimerTask.cancel answers for it ("scheduled for one-time execution and
    // has not yet run" no longer holds).
    EXPECT_FALSE(task.Cancel());

    Rest(120);
    EXPECT_EQ(1, (int)task.mRuns) << "the cancel after the run keeps it at one";

    CountingTask another;
    EXPECT_EQ(NOERROR, timer.Schedule(&another, 60))
            << "and the timer still takes a task in";
    EXPECT_TRUE(Reaches(&another, 1));

    timer.Cancel();
}

/** A task that writes down the time it was told it was to run for, from
 * inside the run itself, which is what java answers that time for. */
class StampingTask : public TimerTask
{
public:
    void Run() override
    {
        int n = mRuns++;
        if (n < 4) {
            mStamps[n] = ScheduledExecutionTime();
        }
    }

    std::atomic<Integer> mRuns = { 0 };
    Long mStamps[4] = { 0, 0, 0, 0 };
};

/**
 * Cancelling a timer says nothing about the tasks that stood in it: java's
 * Timer.cancel clears the queue and leaves every task at the state it was at,
 * so a task that was put in still answers that it was to be cancelled, still
 * answers when it was to run, and there is nothing left for a purge to take
 * out.
 */
TEST(TimerTest, ACancelledTimerLeavesWhatItsTasksHoldAlone)
{
    Timer timer;
    CountingTask task;

    EXPECT_EQ(NOERROR, timer.Schedule(&task, 10000));
    Long at = task.ScheduledExecutionTime();
    timer.Cancel();

    EXPECT_EQ(0, (int)timer.Purge()) << "the timer was emptied by the cancel";
    EXPECT_TRUE(task.Cancel()) << "and the task still says it stood in it";
    EXPECT_EQ(at, task.ScheduledExecutionTime())
            << "and still says when it was to run";
    EXPECT_TRUE(task.IsCancelled());

    Rest(120);
    EXPECT_EQ(0, (int)task.mRuns) << "and nothing ran";
}

/**
 * A task that runs once leaves the timer by itself: java takes it out of the
 * queue before it runs, so a purge afterwards finds nothing to take out.
 */
TEST(TimerTest, WhatRanOnceIsOutOfTheTimerAlready)
{
    Timer timer;
    CountingTask task;

    EXPECT_EQ(NOERROR, timer.Schedule(&task, 30));
    EXPECT_TRUE(Reaches(&task, 1));

    EXPECT_EQ(0, (int)timer.Purge()) << "it left when it ran";
    EXPECT_EQ(0, (int)timer.Purge());

    timer.Cancel();
}

/**
 * What a repeating task is told it was to run for is the run it ran last, not
 * the one that is next, which is what java answers: inside the run it is the
 * run in progress, and between two runs it is the one before.
 */
TEST(TimerTest, TheTimeOfARepeatingTaskIsTheOneItRanLast)
{
    Timer timer;
    StampingTask task;

    Long before = Now();
    EXPECT_EQ(NOERROR, timer.Schedule(&task, 100, 400));
    // Nothing has run yet, and java answers the run that is next less one
    // period, which stands before now.
    Long ahead = task.ScheduledExecutionTime();
    EXPECT_GE(ahead, before - 400);
    EXPECT_LE(ahead, before - 200);

    EXPECT_TRUE(Reaches(&task, 1));
    Long firstRun = task.mStamps[0];
    EXPECT_GE(firstRun, before + 50) << "the first run is the one it was put in for";
    EXPECT_LE(firstRun, before + 900);

    // Between the first and the second run the time answered is the first
    // run itself, which is what the task was told from inside it.
    EXPECT_EQ(firstRun, task.ScheduledExecutionTime())
            << "between two runs it is the one before";

    timer.Cancel();
}

/**
 * A task is put in once: one that was cancelled, one that already ran and one
 * that stands in a timer are all refused, the way java answers
 * IllegalStateException.
 */
TEST(TimerTest, ATaskIsNotPutInAgainOnceItWasCancelledOrRan)
{
    Timer timer;
    CountingTask cancelled;
    CountingTask ran;

    EXPECT_EQ(NOERROR, timer.Schedule(&cancelled, 10000));
    EXPECT_TRUE(cancelled.Cancel());
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
              timer.Schedule(&cancelled, 10));

    EXPECT_EQ(NOERROR, timer.Schedule(&ran, 20));
    EXPECT_TRUE(Reaches(&ran, 1));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, timer.Schedule(&ran, 10));

    timer.Cancel();
}

/**
 * A task outlives the timer it stood in: the timer holds it and not the other
 * way round, so asking a task about itself after its timer is gone is a
 * question the task can answer on its own.
 */
TEST(TimerTest, ATaskOutlivesTheTimerItStoodIn)
{
    Timer* timer = new Timer();
    CountingTask task;

    EXPECT_EQ(NOERROR, timer->Schedule(&task, 10000));
    Long at = task.ScheduledExecutionTime();
    delete timer;

    EXPECT_TRUE(task.Cancel()) << "it still says it stood in a timer";
    EXPECT_EQ(at, task.ScheduledExecutionTime());
    EXPECT_TRUE(task.IsCancelled());
}
