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

/**
 * What is asked of an executor: CThreadPoolExecutor and the ways of making
 * one that CExecutors carries, the counterparts of
 * java.util.concurrent.ThreadPoolExecutor, ExecutorService and Executors.
 *
 * What is asked here is mostly about when a body is run and when it is not:
 * how many at once, whether being told to stop leaves what was handed in to
 * be run, whether being stopped now leaves what was waiting unrun, and what
 * the future answered for a body that was stopped.
 */
#include "como.util.concurrent.CExecutors.h"
#include "como.util.concurrent.CThreadPoolExecutor.h"
#include "como.util.concurrent.ExecutorsStatic.Class.h"
#include "como.util.concurrent.IExecutor.h"
#include "como.util.concurrent.IExecutorService.h"
#include "como.util.concurrent.IFuture.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.CLinkedBlockingQueue.h"
#include "como.util.concurrent.CSynchronousQueue.h"

using como::util::concurrent::CSynchronousQueue;
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.IThreadPoolExecutor.h"
#include "como.util.concurrent.IRejectedExecutionHandler.h"
#include "como.util.concurrent.CAbortPolicy.h"
#include "como.util.concurrent.CCallerRunsPolicy.h"
#include "como.util.concurrent.CDiscardPolicy.h"
#include "como.util.concurrent.CDiscardOldestPolicy.h"

#include "como.core.IInteger.h"
#include "como.core.IRunnable.h"
#include "como.util.ICollection.h"
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <condition_variable>
#include <thread>
#include <mutex>
#include <chrono>
#include <como/core/Runnable.h>
#include <como/core/Thread.h>

using namespace como;
using como::core::IThread;
using como::core::IID_IRunnable;
using como::core::IRunnable;
using como::core::Runnable;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::Thread;
using como::util::concurrent::CExecutors;
using como::util::concurrent::CLinkedBlockingQueue;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::CThreadPoolExecutor;
using como::util::concurrent::ExecutorsStatic::Class;
using como::util::concurrent::ExecutorsStatic::IID_Class;
using como::util::concurrent::CAbortPolicy;
using como::util::concurrent::CCallerRunsPolicy;
using como::util::concurrent::CDiscardOldestPolicy;
using como::util::concurrent::CDiscardPolicy;
using como::util::concurrent::IBlockingQueue;
using como::util::concurrent::IID_IRejectedExecutionHandler;
using como::util::concurrent::IID_IThreadPoolExecutor;
using como::util::concurrent::IRejectedExecutionHandler;
using como::util::concurrent::IThreadPoolExecutor;
using como::util::ICollection;

using como::util::concurrent::IID_IBlockingQueue;
using como::util::concurrent::IID_IExecutorService;
using como::util::concurrent::IID_IFuture;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::IExecutor;
using como::util::concurrent::IExecutorService;
using como::util::concurrent::IFuture;
using como::util::concurrent::ITimeUnit;

/**
 * What makes an executor: the ways java keeps on Executors, which COMO keeps
 * on the Class interface of CExecutors.
 */
static AutoPtr<Class> NewExecutors()
{
    AutoPtr<Class> makers;
    CExecutors::New(IID_Class, (IInterface**)&makers);
    return makers;
}

static AutoPtr<ITimeUnit> seconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::SECONDS, IID_ITimeUnit, (IInterface**)&unit);
    return unit;
}

/**
 * The queue a pool is made with here: one with no end, unless a case says
 * otherwise.
 */
static AutoPtr<IBlockingQueue> NewQueue()
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<ITimeUnit> NewMilliseconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&unit);
    return unit;
}

/**
 * A body that counts how many times it was run, and how many of them were
 * run at the same time.
 */
class Body
    : public Runnable
{
public:
    COMO_INTERFACE_DECL();

    Body(
        /* [in] */ Long sleepMs = 0)
        : mSleepMs(sleepMs)
    {}

    ECode Run() override
    {
        sRuns++;
        Integer inside = ++sInside;
        Integer most = sMostInside.load();
        while (inside > most && !sMostInside.compare_exchange_weak(most, inside)) {
        }
        if (mSleepMs > 0) {
            // A sleep of the plain kind, and not Thread::Sleep: what these
            // bodies are asked to do is to be inside for a while, and the
            // tests that want a sleep an interrupt ends use Sleeper.
            std::this_thread::sleep_for(std::chrono::milliseconds(mSleepMs));
        }
        sInside--;
        return NOERROR;
    }

    /**
     * What the bodies of this test share: how many were run, how many are
     * being run now, and the most that were ever being run at once. Asked by
     * more than one thread at a time, so they are counted atomically.
     */
    static std::atomic<Integer> sRuns;
    static std::atomic<Integer> sInside;
    static std::atomic<Integer> sMostInside;

private:
    Long mSleepMs;
};

COMO_INTERFACE_IMPL_1(Body, Runnable, IRunnable);

std::atomic<Integer> Body::sRuns;
std::atomic<Integer> Body::sInside;
std::atomic<Integer> Body::sMostInside;

/**
 * A body that sleeps the way a thread of this runtime sleeps, which is a sleep
 * an interrupt ends: what a stop of the pool reaches for when it is told to
 * stop what is running, see ShutdownNow().
 */
class Sleeper
    : public Runnable
{
public:
    COMO_INTERFACE_DECL();

    Sleeper(
        /* [in] */ Long sleepMs)
        : mSleepMs(sleepMs)
        , mOutcome(NOERROR)
    {}

    ECode Run() override
    {
        Integer inside = ++sInside;
        Integer most = sMostInside.load();
        while (inside > most && !sMostInside.compare_exchange_weak(most, inside)) {
        }
        mOutcome = Thread::Sleep(mSleepMs);
        sInside--;
        return NOERROR;
    }

    Long mSleepMs;
    ECode mOutcome;

    static std::atomic<Integer> sInside;
    static std::atomic<Integer> sMostInside;
};

COMO_INTERFACE_IMPL_1(Sleeper, Runnable, IRunnable);

std::atomic<Integer> Sleeper::sInside;
std::atomic<Integer> Sleeper::sMostInside;

/**
 * A body that waits until it is told to go on, which is how this test holds
 * a pool's only thread busy while it hands more work in.
 */
class HeldBody
    : public Runnable
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        {
            std::unique_lock<std::mutex> guard(sMutex);
            sRunning = true;
        }
        sStarted.notify_all();

        std::unique_lock<std::mutex> guard(sMutex);
        while (!sLetGo) {
            sGoOn.wait(guard);
        }
        return NOERROR;
    }

    static void WaitUntilRunning()
    {
        std::unique_lock<std::mutex> guard(sMutex);
        while (!sRunning) {
            sStarted.wait(guard);
        }
    }

    static void LetGo()
    {
        {
            std::unique_lock<std::mutex> guard(sMutex);
            sLetGo = true;
        }
        sGoOn.notify_all();
    }

    static void BeginAgain()
    {
        std::unique_lock<std::mutex> guard(sMutex);
        sRunning = false;
        sLetGo = false;
    }

private:
    static std::mutex sMutex;
    static std::condition_variable sStarted;
    static std::condition_variable sGoOn;
    static Boolean sRunning;
    static Boolean sLetGo;
};

COMO_INTERFACE_IMPL_1(HeldBody, Runnable, IRunnable);

std::mutex HeldBody::sMutex;
std::condition_variable HeldBody::sStarted;
std::condition_variable HeldBody::sGoOn;
Boolean HeldBody::sRunning = false;
Boolean HeldBody::sLetGo = false;

//-------------------------------------------------------------------------

/**
 * A body as the thing a pool takes: what is asked of a body is that it can
 * be run, but what is handed to a pool is any object at all, and an object
 * that can be run has more than one way of being one - so it is asked which
 * one it is rather than left to the compiler to pick.
 */
static AutoPtr<IInterface> ObjectOf(
    /* [in] */ IRunnable* body)
{
    return body->Probe(IID_IInterface);
}

/**
 * What is asked of a pool the moment it is made, and what is refused at its
 * making: a number of threads that is not positive, and no queue to hold
 * what is waiting.
 */
TEST(ExecutorTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());

    AutoPtr<IExecutorService> pool;
    EXPECT_EQ(NOERROR, makers->NewFixedThreadPool(2, pool));
    ASSERT_NE(nullptr, pool.Get());

    Boolean shutdown = true;
    Boolean terminated = true;
    EXPECT_EQ(NOERROR, pool->IsShutdown(shutdown));
    EXPECT_FALSE(shutdown);
    EXPECT_EQ(NOERROR, pool->IsTerminated(terminated));
    EXPECT_FALSE(terminated);

    // A number of threads that is not positive is refused.
    AutoPtr<IExecutorService> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, makers->NewFixedThreadPool(0, none));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, makers->NewFixedThreadPool(-1, none));

    // Made by hand: no queue, or fewer threads than it may make.
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<ITimeUnit> seconds;
    CTimeUnit::New(ITimeUnit::SECONDS, IID_ITimeUnit, (IInterface**)&seconds);
    ASSERT_NE(nullptr, seconds.Get());

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CThreadPoolExecutor::New(1, 1, 0, seconds, nullptr,
                    IID_IExecutorService, (IInterface**)&none));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CThreadPoolExecutor::New(2, 1, 0, seconds, queue,
                    IID_IExecutorService, (IInterface**)&none));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CThreadPoolExecutor::New(-1, 1, 0, seconds, queue,
                    IID_IExecutorService, (IInterface**)&none));
}

/**
 * A body handed in is run, and its future says so and answers nothing: what
 * java.util.concurrent answers for a Runnable, which computes no value.
 */
TEST(ExecutorTest, ABodyHandedInIsRunAndItsFutureSaysSo)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewFixedThreadPool(2, pool));

    Body::sRuns = 0;
    AutoPtr<Body> body = new Body();
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));
    ASSERT_NE(nullptr, future.Get());

    AutoPtr<IInterface> result;
    EXPECT_EQ(NOERROR, future->Get(result));
    EXPECT_TRUE(nullptr == result.Get()) << "a runnable computes no value";

    Boolean done = false;
    EXPECT_EQ(NOERROR, future->IsDone(done));
    EXPECT_TRUE(done);
    Boolean cancelled = true;
    EXPECT_EQ(NOERROR, future->IsCancelled(cancelled));
    EXPECT_FALSE(cancelled);
    EXPECT_EQ(1, Body::sRuns.load());

    // The same body through Execute, which answers no future at all.
    Body::sRuns = 0;
    EXPECT_EQ(NOERROR, IExecutor::Probe(pool)->Execute(ObjectOf(body).Get()));
    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
    EXPECT_EQ(1, Body::sRuns.load());

    // Nothing and a thing that is not a body are refused.
    AutoPtr<IFuture> notMade;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, pool->Submit(nullptr, notMade));
}

/**
 * How many are run at once: a pool of two runs two at a time, and a pool of
 * one runs them one at a time in the order they were handed in.
 */
TEST(ExecutorTest, HowManyAreRunAtOnceIsWhatThePoolWasMadeWith)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());

    // Two threads: four bodies of 200 ms each, two at a time.
    AutoPtr<IExecutorService> two;
    ASSERT_EQ(NOERROR, makers->NewFixedThreadPool(2, two));
    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    AutoPtr<IFuture> futures[4];
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<Body> body = new Body(200);
        ASSERT_EQ(NOERROR, two->Submit(ObjectOf(body).Get(), futures[i]));
    }
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    Long twoAtATime = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();

    EXPECT_EQ(4, Body::sRuns.load());
    EXPECT_LE(Body::sMostInside.load(), 2) << "a pool of two runs two at once";
    EXPECT_GE(Body::sMostInside.load(), 2) << "and it does run two at once";
    EXPECT_GE(twoAtATime, 380) << "four bodies of 200 ms, two at a time";

    // One thread: the same four, one at a time.
    AutoPtr<IExecutorService> one;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(one));
    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    before = std::chrono::steady_clock::now();
    AutoPtr<IFuture> singly[4];
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<Body> body = new Body(200);
        ASSERT_EQ(NOERROR, one->Submit(ObjectOf(body).Get(), singly[i]));
    }
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, singly[i]->Get(result));
    }
    Long oneAtATime = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();

    EXPECT_EQ(4, Body::sRuns.load());
    EXPECT_EQ(1, Body::sMostInside.load()) << "a pool of one runs one at a time";
    EXPECT_GE(oneAtATime, 780) << "four bodies of 200 ms, one at a time";
}

/**
 * A pool that keeps no thread makes one for each thing handed in: four
 * bodies of 200 ms are run at the same time, not one after another.
 */
TEST(ExecutorTest, APoolThatKeepsNoThreadRunsThemAllAtOnce)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewCachedThreadPool(pool));

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    AutoPtr<IFuture> futures[4];
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<Body> body = new Body(200);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), futures[i]));
    }
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    Long allAtOnce = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();

    EXPECT_EQ(4, Body::sRuns.load());
    EXPECT_GE(Body::sMostInside.load(), 4);
    EXPECT_LT(allAtOnce, 700) << "four of them at once, not one after another";
}

/**
 * Being told to stop takes no more in, but what was handed in before is still
 * run: what java calls shutdown.
 */
TEST(ExecutorTest, BeingToldToStopTakesNoMoreInButRunsWhatWasHandedIn)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewFixedThreadPool(2, pool));

    Body::sRuns = 0;
    AutoPtr<IFuture> futures[3];
    for (Integer i = 0; i < 3; i++) {
        AutoPtr<Body> body = new Body(100);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), futures[i]));
    }

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean shutdown = false;
    EXPECT_EQ(NOERROR, pool->IsShutdown(shutdown));
    EXPECT_TRUE(shutdown);

    // Nothing new is taken in after.
    AutoPtr<Body> late = new Body();
    AutoPtr<IFuture> notTaken;
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, pool->Submit(ObjectOf(late).Get(), notTaken));
    EXPECT_TRUE(nullptr == notTaken.Get());

    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
    EXPECT_EQ(NOERROR, pool->IsTerminated(terminated));
    EXPECT_TRUE(terminated);

    // What was handed in before was run.
    EXPECT_EQ(3, Body::sRuns.load());
    for (Integer i = 0; i < 3; i++) {
        Boolean done = false;
        EXPECT_EQ(NOERROR, futures[i]->IsDone(done));
        EXPECT_TRUE(done);
    }
}

/**
 * Being stopped now does not run what was still waiting: what java calls
 * shutdownNow, and it answers how many bodies that was.
 */
TEST(ExecutorTest, BeingStoppedNowDoesNotRunWhatWasStillWaiting)
{
    HeldBody::BeginAgain();

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    // One thread, so that everything handed in after the first waits.
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    Body::sRuns = 0;
    AutoPtr<IFuture> waiting[4];
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<Body> body = new Body();
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), waiting[i]));
    }

    Integer dropped = -1;
    EXPECT_EQ(NOERROR, pool->ShutdownNow(&dropped));
    EXPECT_EQ(4, dropped);

    HeldBody::LetGo();

    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);

    // The one that was being run was run; the four that were waiting were
    // not.
    EXPECT_EQ(0, Body::sRuns.load());
    for (Integer i = 0; i < 4; i++) {
        Boolean done = true;
        EXPECT_EQ(NOERROR, waiting[i]->IsDone(done));
        EXPECT_FALSE(done);
    }
}

/**
 * A body that was stopped before it was run is not run, and what its future
 * answers is that it was stopped: what java raises as CancellationException,
 * which this library answers as E_ILLEGAL_STATE_EXCEPTION.
 */
TEST(ExecutorTest, ABodyThatWasStoppedBeforeItWasRunIsNotRun)
{
    HeldBody::BeginAgain();

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    Body::sRuns = 0;
    AutoPtr<Body> body = new Body();
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));

    Boolean cancelled = false;
    EXPECT_EQ(NOERROR, future->Cancel(true, &cancelled));
    EXPECT_TRUE(cancelled);

    Boolean done = false;
    EXPECT_EQ(NOERROR, future->IsDone(done));
    EXPECT_TRUE(done);
    EXPECT_EQ(NOERROR, future->IsCancelled(cancelled));
    EXPECT_TRUE(cancelled);

    // Stopping it twice changes nothing.
    cancelled = true;
    EXPECT_EQ(NOERROR, future->Cancel(true, &cancelled));
    EXPECT_FALSE(cancelled);

    HeldBody::LetGo();
    AutoPtr<IInterface> result;
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, future->Get(result));

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
    EXPECT_EQ(0, Body::sRuns.load()) << "a body that was stopped is not run";
}

/**
 * Waiting for a body that is not over yet: for a stretch of time and then no
 * longer, which is answered as having run out.
 */
TEST(ExecutorTest, WaitingForABodyThatIsNotOverYet)
{
    HeldBody::BeginAgain();

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    // A body behind it in the queue is not over yet.
    AutoPtr<Body> body = new Body();
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));

    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    AutoPtr<IInterface> result;
    EXPECT_EQ(como::util::concurrent::E_TIMEOUT_EXCEPTION,
            future->Get(300, millis, result));
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_GE(waited, 250);
    EXPECT_LT(waited, 3000);

    Boolean done = false;
    EXPECT_EQ(NOERROR, future->IsDone(done));
    EXPECT_FALSE(done);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            future->Get(1, nullptr, result));

    // Let go, and it is run: waiting for it now comes back straight away.
    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, future->Get(result));
    EXPECT_EQ(NOERROR, future->IsDone(done));
    EXPECT_TRUE(done);

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * What is answered of a future that is asked with no time to wait: a time of
 * nothing, and one that is not positive. Asked once, there and then, and
 * answered as a time that ran out when what it stands for is not over yet -
 * java raises TimeoutException there, and takes no time at all over it
 * (measured here: zero milliseconds for a time of nothing and for one of
 * minus five). Waiting for a body that is not over yet with no time to wait
 * is not the same as waiting for it for as long as it takes.
 */
TEST(ExecutorTest, WhatAFutureAskedWithNoTimeToWaitAnswers)
{
    HeldBody::BeginAgain();

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    // A body behind it in the queue is not over yet, and stays not over for
    // as long as this test does not let go of the one in front of it.
    AutoPtr<Body> body = new Body();
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));

    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    AutoPtr<IInterface> result;
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(como::util::concurrent::E_TIMEOUT_EXCEPTION,
            future->Get(0, millis, result)) << "a time of nothing";
    EXPECT_EQ(como::util::concurrent::E_TIMEOUT_EXCEPTION,
            future->Get(-5, millis, result)) << "a time that is not positive";
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_LT(waited, 1000) << "asked there and then, not waited for";

    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, future->Get(result));

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Waiting for everything a pool has been handed to be over, with no time to
 * wait: a time of nothing, and one that is not positive. Asked once, there and
 * then, and answered as false while it is not over - java answers false there
 * and takes no time over it (measured here: zero milliseconds for a time of
 * nothing and for one of minus five).
 */
TEST(ExecutorTest, WaitingForItAllToBeOverWithNoTimeToWait)
{
    HeldBody::BeginAgain();

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    // Told to stop, but what it was handed is not over yet.
    EXPECT_EQ(NOERROR, pool->Shutdown());

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    Boolean terminated = true;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(0, NewMilliseconds(), &terminated));
    EXPECT_FALSE(terminated) << "a time of nothing";
    terminated = true;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(-5, NewMilliseconds(), &terminated));
    EXPECT_FALSE(terminated) << "a time that is not positive";
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_LT(waited, 1000) << "asked there and then, not waited for";

    HeldBody::LetGo();
    terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Interrupts itself, and tells whether the interrupt is still standing without
 * taking it away by asking.
 */
static void InterruptMyself()
{
    AutoPtr<IThread> self;
    if (SUCCEEDED(Thread::GetCurrentThread(&self)) && (nullptr != self)) {
        self->Interrupt();
    }
}

static Boolean MyInterruptIsStillStanding()
{
    AutoPtr<IThread> self;
    if (SUCCEEDED(Thread::GetCurrentThread(&self)) && (nullptr != self)) {
        Boolean interrupted = false;
        self->IsInterrupted(interrupted);
        return interrupted;
    }
    return false;
}

/**
 * What a future answers for a thread that came interrupted: the interrupt,
 * before anything is waited for and before the time is looked at - java raises
 * InterruptedException there for every way of asking (measured: get(),
 * get(2000 ms), get(0) and get(-5) on a body that is not over yet, all in no
 * time at all, with the flag taken away by the asking). What is over already
 * is answered even for such a thread, and the interrupt is left standing.
 */
TEST(ExecutorTest, WhatAFutureAnswersForAThreadThatCameInterrupted)
{
    HeldBody::BeginAgain();

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    AutoPtr<Body> body = new Body();
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));

    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    AutoPtr<IInterface> result;
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();

    InterruptMyself();
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, future->Get(result))
            << "no time at all";

    InterruptMyself();
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION,
            future->Get(2000, millis, result)) << "two seconds";

    InterruptMyself();
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION,
            future->Get(0, millis, result)) << "a time of nothing";

    InterruptMyself();
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION,
            future->Get(-5, millis, result)) << "a time that is not positive";

    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_LT(waited, 1000) << "answered there and then, not waited for";

    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, future->Get(result));

    // Over is over: the interrupt is not asked about any more, and it is left
    // standing.
    InterruptMyself();
    EXPECT_EQ(NOERROR, future->Get(result));
    EXPECT_TRUE(MyInterruptIsStillStanding()) << "the interrupt is left standing";
    Thread::Interrupted();

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Waiting for everything a pool has been handed to be over, on a thread that
 * came interrupted: the interrupt ends the wait, but only when there is a wait
 * - what is over is answered as over, and a time that is not positive is asked
 * once, there and then, and neither of those two looks at the interrupt
 * (measured: java answers InterruptedException for two seconds, and answers
 * false for a time of nothing and for one that is not positive, with the flag
 * left standing; and it answers true when it is already over).
 */
TEST(ExecutorTest, WaitingForItAllToBeOverWhileInterrupted)
{
    HeldBody::BeginAgain();

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    EXPECT_EQ(NOERROR, pool->Shutdown());

    InterruptMyself();
    Boolean terminated = true;
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION,
            pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_FALSE(terminated);
    Long waited = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_LT(waited, 1000) << "the interrupt ended the wait";

    // Asked once, there and then: not a wait, so no interrupt is looked for.
    InterruptMyself();
    terminated = true;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(0, NewMilliseconds(), &terminated));
    EXPECT_FALSE(terminated);
    EXPECT_TRUE(MyInterruptIsStillStanding()) << "the interrupt is left standing";
    Thread::Interrupted();

    HeldBody::LetGo();
    terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Many bodies handed in at once are all run, exactly once each, and the pool
 * is over afterwards.
 */
TEST(ExecutorTest, ManyBodiesHandedInAtOnceAreAllRunOnceEach)
{
    const Integer MANY = 200;

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewFixedThreadPool(4, pool));

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    AutoPtr<IFuture> futures[MANY];
    for (Integer i = 0; i < MANY; i++) {
        AutoPtr<Body> body = new Body();
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), futures[i]));
    }
    for (Integer i = 0; i < MANY; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }

    EXPECT_EQ(MANY, Body::sRuns.load());
    EXPECT_EQ(0, Body::sInside.load());
    EXPECT_LE(Body::sMostInside.load(), 4);

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

//-------------------------------------------------------------------------

/**
 * A body that counts its own runs, so that two bodies handed to the same pool
 * can be told apart: whether the one that was taken out was run, and whether
 * the one taken in its place was.
 */
class Counted
    : public Runnable
{
public:
    COMO_INTERFACE_DECL();

    Counted(
        /* [in] */ std::atomic<Integer>* runs)
        : mRuns(runs)
    {}

    ECode Run() override
    {
        if (nullptr != mRuns) {
            (*mRuns)++;
        }
        return NOERROR;
    }

private:
    std::atomic<Integer>* mRuns;
};

COMO_INTERFACE_IMPL_1(Counted, Runnable, IRunnable);

/**
 * How many threads this process has, counted in /proc/self/task. A pool that
 * has been told to stop and that has said it is finished must have no thread
 * of its own left going: this is how the test below asks whether the ones it
 * made were seen home or left to find their own way out.
 */
static Long HowManyThreadsThisProcessHas()
{
    DIR* tasks = opendir("/proc/self/task");
    if (nullptr == tasks) {
        return -1;
    }
    Long count = 0;
    struct dirent* entry = nullptr;
    while (nullptr != (entry = readdir(tasks))) {
        if ('.' != entry->d_name[0]) {
            count++;
        }
    }
    closedir(tasks);
    return count;
}

/**
 * Waits for this process to have wanted threads, and answers how many it came
 * to. A thread that has been let go of does not vanish the moment it is told
 * to, so a count taken at once is not an answer to whether it is gone.
 */
static Long WaitedForThisManyThreadsInTheProcess(
    /* [in] */ Long wanted)
{
    Long count = -1;
    for (Integer tries = 0; tries < 1000; tries++) {
        count = HowManyThreadsThisProcessHas();
        if (count == wanted) {
            return count;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return count;
}

/**
 * Waits for how many threads a pool has to come to wanted, and answers what
 * it came to. Numbers like these are not standing still, so this test waits
 * for the one it wants rather than asking once and hoping.
 */
static Integer WaitedForThisManyThreads(
    /* [in] */ IThreadPoolExecutor* face,
    /* [in] */ Integer wanted)
{
    Integer size = -1;
    for (Integer tries = 0; tries < 2000; tries++) {
        if (SUCCEEDED(face->GetPoolSize(size)) && size == wanted) {
            return size;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    face->GetPoolSize(size);
    return size;
}

/**
 * Waits for how many of a pool's threads are busy to come to wanted, and
 * answers what it came to.
 */
static Integer WaitedForThisManyBusy(
    /* [in] */ IThreadPoolExecutor* face,
    /* [in] */ Integer wanted)
{
    Integer busy = -1;
    for (Integer tries = 0; tries < 2000; tries++) {
        if (SUCCEEDED(face->GetActiveCount(busy)) && busy == wanted) {
            return busy;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    face->GetActiveCount(busy);
    return busy;
}

/**
 * Waits for how many bodies a pool says it has run to come to wanted, and
 * answers what it came to. A thread counts a body once the body is over, and
 * the body is over - and the future that stands for it has answered - before
 * the thread gets round to counting it, so a count taken the moment a future
 * answers is not an answer to how many have been counted. java counts them in
 * the same order, in a finally that runs after the body (and after the future
 * of the body has been marked over).
 */
static Long WaitedForThisManyRun(
    /* [in] */ IThreadPoolExecutor* face,
    /* [in] */ Long wanted)
{
    Long done = -1;
    for (Integer tries = 0; tries < 2000; tries++) {
        if (SUCCEEDED(face->GetCompletedTaskCount(done)) && done == wanted) {
            return done;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    face->GetCompletedTaskCount(done);
    return done;
}

/**
 * Waits for a pool's queue to hold wanted bodies, and answers how many it
 * holds now.
 */
static Integer WaitedForThisManyWaiting(
    /* [in] */ IThreadPoolExecutor* face,
    /* [in] */ Integer wanted)
{
    Integer waiting = -1;
    for (Integer tries = 0; tries < 2000; tries++) {
        AutoPtr<IBlockingQueue> queue;
        if (SUCCEEDED(face->GetQueue(queue)) && nullptr != queue.Get()
                && SUCCEEDED(ICollection::Probe(queue)->GetSize(waiting))
                && waiting == wanted) {
            return waiting;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return waiting;
}

//-------------------------------------------------------------------------

/**
 * What a pool says about itself: how many threads it keeps and may make, how
 * many it has, how many of them are busy, the most it ever had, how much work
 * it has been handed and how much of it is done, and the queue it holds the
 * waiting work in. The counterparts of what java calls getCorePoolSize,
 * getPoolSize, getActiveCount, getLargestPoolSize, getTaskCount,
 * getCompletedTaskCount and getQueue.
 */
TEST(ExecutorTest, WhatAPoolSaysAboutItself)
{
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(2, pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Integer core = -1;
    Integer most = -1;
    EXPECT_EQ(NOERROR, face->GetCorePoolSize(core));
    EXPECT_EQ(2, core);
    EXPECT_EQ(NOERROR, face->GetMaximumPoolSize(most));
    EXPECT_EQ(2, most);

    // Nothing handed in yet: no thread, and nothing run.
    Integer size = -1;
    Integer busy = -1;
    Integer largest = -1;
    Long tasks = -1;
    Long done = -1;
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, face->GetActiveCount(busy));
    EXPECT_EQ(0, busy);
    EXPECT_EQ(NOERROR, face->GetLargestPoolSize(largest));
    EXPECT_EQ(0, largest);
    EXPECT_EQ(NOERROR, face->GetTaskCount(tasks));
    EXPECT_EQ(0, tasks);
    EXPECT_EQ(NOERROR, face->GetCompletedTaskCount(done));
    EXPECT_EQ(0, done);

    AutoPtr<IBlockingQueue> queue;
    EXPECT_EQ(NOERROR, face->GetQueue(queue));
    ASSERT_NE(nullptr, queue.Get());
    Boolean empty = false;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // Four bodies of 200 ms: two being run and two waiting.
    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    AutoPtr<IFuture> futures[4];
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<Body> body = new Body(200);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), futures[i]));
    }
    EXPECT_EQ(2, WaitedForThisManyBusy(face, 2)) << "a pool of two runs two at once";
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(NOERROR, face->GetTaskCount(tasks));
    EXPECT_EQ(4, tasks) << "two being run and two waiting";

    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(4, Body::sRuns.load());
    EXPECT_EQ(4, WaitedForThisManyRun(face, 4))
            << "a body is counted once it is over, and not before";
    EXPECT_EQ(NOERROR, face->GetActiveCount(busy));
    EXPECT_EQ(0, busy);
    EXPECT_EQ(NOERROR, face->GetLargestPoolSize(largest));
    EXPECT_EQ(2, largest) << "the most it ever had, which it keeps";
    EXPECT_EQ(NOERROR, face->GetTaskCount(tasks));
    EXPECT_EQ(4, tasks);

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * What is refused when the number of threads is changed: fewer than none, more
 * threads kept than may be made, and fewer that may be made than are kept.
 */
TEST(ExecutorTest, WhatIsRefusedWhenItsSizeIsChanged)
{
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(2, pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, face->SetCorePoolSize(-1));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, face->SetMaximumPoolSize(0));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, face->SetMaximumPoolSize(-3));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, face->SetMaximumPoolSize(1))
            << "fewer than it keeps";

    /**
     * More than it may make is taken, and the most is left as it was. This is
     * what Android's own java.util.concurrent does and what the upstream JDK
     * does not: Android reverted that refusal (see the "Android-changed" note
     * above setCorePoolSize in its ThreadPoolExecutor.java) because a commonly
     * used library sets the number it keeps before the most it may make. What
     * this one is a counterpart of is the Android class.
     */
    Integer size = -1;
    EXPECT_EQ(NOERROR, face->SetCorePoolSize(4)) << "more than it may make";
    EXPECT_EQ(NOERROR, face->GetCorePoolSize(size));
    EXPECT_EQ(4, size);
    EXPECT_EQ(NOERROR, face->GetMaximumPoolSize(size));
    EXPECT_EQ(2, size) << "the most is left as it was";
    EXPECT_EQ(NOERROR, face->SetCorePoolSize(2));
    EXPECT_EQ(NOERROR, face->GetCorePoolSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, face->SetCorePoolSize(1));
    EXPECT_EQ(NOERROR, face->GetCorePoolSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, face->SetMaximumPoolSize(3));
    EXPECT_EQ(NOERROR, face->GetMaximumPoolSize(size));
    EXPECT_EQ(3, size);

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * How long a thread with nothing to do is kept, and what is refused when it is
 * set: a time that is negative, and no way of counting it at all.
 */
TEST(ExecutorTest, HowLongAThreadWithNothingToDoIsKept)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 5, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Long kept = -1;
    EXPECT_EQ(NOERROR, face->GetKeepAliveTime(seconds(), kept));
    EXPECT_EQ(5, kept);
    EXPECT_EQ(NOERROR, face->GetKeepAliveTime(NewMilliseconds(), kept));
    EXPECT_EQ(5000, kept) << "the same while, counted another way";
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            face->GetKeepAliveTime(nullptr, kept));

    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            face->SetKeepAliveTime(-1, seconds()));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            face->SetKeepAliveTime(1, nullptr));

    EXPECT_EQ(NOERROR, face->SetKeepAliveTime(2, seconds()));
    EXPECT_EQ(NOERROR, face->GetKeepAliveTime(seconds(), kept));
    EXPECT_EQ(2, kept);
    EXPECT_EQ(NOERROR, face->GetKeepAliveTime(NewMilliseconds(), kept));
    EXPECT_EQ(2000, kept);

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A thread that is not one of this runtime's is brought in by asking for it,
 * and taken back out the same way; while it is in, it is the thread this
 * library has standing for it, and after it is out, there is none again.
 *
 * This is what a caller in another library's thread asks for before it uses
 * this one at all: making any object of this library takes a monitor, and a
 * thread this library was never told about is kept out of monitors.
 */
/**
 * A pool made and used by a thread that is not one of this runtime's runs its
 * work on threads that are, and those can be interrupted: the caller is brought
 * in for the length of making each of them (see Thread::AttachCurrentThread)
 * and taken back out again. So a library that calls a service from a std::thread
 * still stops what it is running when the service is told to.
 */
TEST(ExecutorTest, APoolMadeByAThreadThatIsNotOneOfOursStopsWhatItRuns)
{
    Sleeper::sInside = 0;
    std::atomic<Integer> created((Integer)0x80000001);
    std::atomic<Integer> outcome((Integer)NOERROR);
    std::atomic<Integer> terminated(0);

    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    AutoPtr<IBlockingQueue> queue = NewQueue();
    std::atomic<Integer> broughtIn((Integer)0x80000001);
    std::atomic<Integer> takenBack((Integer)0x80000001);
    std::thread giver([&]() {
        /**
         * A thread of another library's is brought in first, and taken back out
         * at the end: that is what lets it make anything of this library's at
         * all - making an object takes a monitor, and a thread this library was
         * never told about is kept out of monitors. What is being asked here is
         * the pool, not the bringing in: that the workers it makes can be
         * interrupted even though it was made by a thread that is not one of
         * ours.
         */
        AutoPtr<IThread> me;

        broughtIn = Thread::AttachCurrentThread(me);



        AutoPtr<IExecutorService> pool;
        created = CThreadPoolExecutor::New(1, 1, 0, millis, queue,
                        IID_IExecutorService, (IInterface**)&pool);
        if (FAILED((ECode)created.load())) {
            return;
        }


        AutoPtr<Sleeper> body = new Sleeper(4000);
        AutoPtr<IFuture> future;
        if (FAILED(pool->Submit(ObjectOf(body).Get(), future))) {
            return;
        }

        for (Integer i = 0; (i < 2000) && (0 == Sleeper::sInside.load()); i++) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }


        Integer dropped = 0;
        pool->ShutdownNow(&dropped);


        AutoPtr<IInterface> result;
        future->Get(result);
        outcome = body->mOutcome;

        Boolean over = false;
        pool->AwaitTermination(30, millis, &over);
        terminated = over ? 1 : 0;

        /**
         * What it made is let go of before it takes itself out: letting go of
         * an object of this library takes a monitor, and a thread that has
         * taken itself out is kept out of monitors again.
         */
        pool = nullptr;
        future = nullptr;
        body = nullptr;

        me = nullptr;
        takenBack = Thread::DetachCurrentThread();
    });
    giver.join();

    EXPECT_EQ(NOERROR, (ECode)broughtIn.load());
    EXPECT_EQ(NOERROR, (ECode)takenBack.load());
    EXPECT_EQ(NOERROR, (ECode)created.load());
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, (ECode)outcome.load())
            << "the body was interrupted: what ran it is a thread of this"
            << " runtime even though the pool was made by one that is not";
    EXPECT_EQ(1, terminated.load());
}

TEST(ExecutorTest, AThreadThatIsNotOneOfOursIsBroughtInAndTakenBackOut)
{
    std::atomic<Integer> broughtIn((Integer)0x80000001);
    std::atomic<Integer> sameOne(0);
    std::atomic<Integer> takenBack((Integer)0x80000001);
    std::atomic<Integer> noneAfter(0);

    std::thread giver([&]() {
        AutoPtr<IThread> me;
        broughtIn = Thread::AttachCurrentThread(me);

        AutoPtr<IThread> asked;
        Thread::GetCurrentThread(&asked);
        sameOne = ((nullptr != asked.Get()) && (asked.Get() == me.Get())) ? 1 : 0;

        me = nullptr;
        takenBack = Thread::DetachCurrentThread();

        AutoPtr<IThread> after;
        Thread::GetCurrentThread(&after);
        noneAfter = (nullptr == after.Get()) ? 1 : 0;
    });
    giver.join();

    EXPECT_EQ(NOERROR, (ECode)broughtIn.load());
    EXPECT_EQ(1, sameOne.load()) << "what was answered is the thread this"
            << " library has standing for the caller";
    EXPECT_EQ(NOERROR, (ECode)takenBack.load());
    EXPECT_EQ(1, noneAfter.load()) << "once taken out, it is not one of ours"
            << " any more";
}

TEST(ExecutorTest, AStopRightOutEndsWhatIsRunning)
{
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 0, NewMilliseconds(),
            NewQueue(), IID_IExecutorService, (IInterface**)&pool));

    AutoPtr<Sleeper> body = new Sleeper(4000);
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));

    for (Integer i = 0; (i < 2000) && (0 == Sleeper::sInside.load()); i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    ASSERT_EQ(1, Sleeper::sInside.load()) << "nothing came in to be run";

    Integer dropped = 0;
    ASSERT_EQ(NOERROR, pool->ShutdownNow(&dropped));

    AutoPtr<IInterface> result;
    ASSERT_EQ(NOERROR, future->Get(result));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, body->mOutcome)
            << "what was running is interrupted";

    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A pool told to stop taking work in - and nothing more - leaves what it is
 * running alone: java's shutdown() interrupts the threads that are waiting for
 * a body, not the ones that are running one. The body runs to its end and the
 * pool is over once it has.
 */
TEST(ExecutorTest, ATellingToStopThatLeavesWhatRunsAlone)
{
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 0, NewMilliseconds(),
            NewQueue(), IID_IExecutorService, (IInterface**)&pool));

    AutoPtr<Sleeper> body = new Sleeper(200);
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));

    for (Integer i = 0; (i < 2000) && (0 == Sleeper::sInside.load()); i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    ASSERT_EQ(1, Sleeper::sInside.load()) << "nothing came in to be run";

    ASSERT_EQ(NOERROR, pool->Shutdown());

    AutoPtr<IInterface> result;
    ASSERT_EQ(NOERROR, future->Get(result));
    EXPECT_EQ(NOERROR, body->mOutcome) << "a body that is running is not"
            << " interrupted by being told to stop taking work in";

    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A future stopped with mayInterruptIfRunning: the thread running it is
 * interrupted, and the answer that was going to be given is dropped - java
 * calls that CancellationException, which this one answers as
 * E_ILLEGAL_STATE_EXCEPTION.
 */
TEST(ExecutorTest, AStopThatMayInterruptEndsWhatIsRunning)
{
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 0, NewMilliseconds(),
            NewQueue(), IID_IExecutorService, (IInterface**)&pool));

    AutoPtr<Sleeper> body = new Sleeper(4000);
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));

    for (Integer i = 0; (i < 2000) && (0 == Sleeper::sInside.load()); i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    ASSERT_EQ(1, Sleeper::sInside.load()) << "nothing came in to be run";

    Boolean cancelled = false;
    ASSERT_EQ(NOERROR, future->Cancel(true, &cancelled));
    EXPECT_TRUE(cancelled) << "a body that is running is stopped too";

    /**
     * The answer is there at once, and the body is not: a stopped body is
     * answered as stopped while it is still winding down (java answers it the
     * same way), so what it comes to is waited for here rather than read the
     * moment the answer is.
     */
    AutoPtr<IInterface> result;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, future->Get(result));

    for (Integer i = 0; (i < 2000) && (0 != Sleeper::sInside.load()); i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    EXPECT_EQ(0, Sleeper::sInside.load()) << "the body is still in there: an"
            << " interrupt was supposed to end what it was waiting for";
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, body->mOutcome)
            << "the thread running it was interrupted";

    Boolean done = false;
    EXPECT_EQ(NOERROR, future->IsDone(done));
    EXPECT_TRUE(done);

    ASSERT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * The number it keeps made smaller: the threads that are idle are woken, and
 * the ones now beyond what the pool keeps go when the time a thread is kept
 * has run out - and not before.
 *
 * What java answers was asked of it here (linux x64, OpenJDK 17): four threads
 * kept for a minute, the kept number made two, is still four a second later,
 * and four a second and a third later; with the time a thread is kept made a
 * tenth of a second, the same pool is left with two within three hundred
 * milliseconds. What setCorePoolSize() does is interrupt the idle ones - it
 * does not let them go: each of them comes round, finds itself beyond the
 * number the pool keeps, and waits out the time a thread is kept.
 *
 * (This was written the other way round, on a measurement that is not
 * repeatable: a pool whose threads are kept for an hour does not drop to the
 * new number at once, and a test that says it does is a test of nothing.)
 */
TEST(ExecutorTest, ANumberKeptThatIsMadeSmallerLetsGoOfWhatItNoLongerKeeps)
{
    const Integer KEPT = 4;
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(KEPT, KEPT, 1000,
            NewMilliseconds(), queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    AutoPtr<Body> bodies[KEPT];
    AutoPtr<IFuture> futures[KEPT];
    for (Integer i = 0; i < KEPT; i++) {
        bodies[i] = new Body(10);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(bodies[i]).Get(), futures[i]));
    }
    for (Integer i = 0; i < KEPT; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(KEPT, Body::sRuns.load());
    EXPECT_EQ(KEPT, WaitedForThisManyThreads(face, KEPT));

    ASSERT_EQ(NOERROR, face->SetCorePoolSize(2));

    // Not at once: a tenth of a second is less than the second a thread is
    // kept for, so all four are still there.
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    Integer size = -1;
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(KEPT, size) << "a thread beyond what the pool keeps waits out the"
            << " time a thread is kept, and does not go the moment it is woken";

    EXPECT_EQ(2, WaitedForThisManyThreads(face, 2))
            << "and then it goes, when the time it is kept has run out";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A most that is never reached while the queue has room: more threads than the
 * pool keeps are made only when there is nowhere left to put the body. An
 * endless queue always has room, so a pool made with one runs with the threads
 * it keeps and never with the most it may have - what java says of it is that
 * "maximumPoolSize has no effect" when the queue never fills.
 *
 * Before this was looked at the pool made a thread for every body handed in
 * while the queue was not empty, which is not a rule java has: a cached pool
 * (which keeps none) grew by a thread per body even with threads sitting idle.
 */
TEST(ExecutorTest, AMostThatIsNeverReachedWhileTheQueueHasRoom)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(2, 4, 60, seconds(),
            queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    AutoPtr<Body> bodies[4];
    AutoPtr<IFuture> futures[4];
    for (Integer i = 0; i < 4; i++) {
        bodies[i] = new Body(100);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(bodies[i]).Get(), futures[i]));
    }
    EXPECT_EQ(2, WaitedForThisManyThreads(face, 2))
            << "the queue has room for all four, so the two it keeps are"
            << " all it makes";
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(4, Body::sRuns.load());
    EXPECT_EQ(2, WaitedForThisManyThreads(face, 2));

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A thread beyond the most the pool may have: it is let go there and then, and
 * not after it has had nothing to do for as long as a thread is kept. The most
 * is made smaller than how many it has, and the time a thread is kept is an
 * hour - so nothing can be put down to having waited long enough, and what is
 * left standing is only what the smallness of that most took away.
 *
 * What java answers was asked of it here (linux x64, OpenJDK): four made with
 * a most of four, then the most made two, leaves two of them straight away
 * (measured six hundred milliseconds later).
 */
TEST(ExecutorTest, AThreadBeyondTheMostItMayHaveIsLetGoAtOnce)
{
    const Integer FEW = 4;
    // Room for one: a thread beyond the ones it keeps is made only when
    // there is nowhere left to put the body, see the doc above.
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(1, IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(2, FEW, 3600000,
            NewMilliseconds(), queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    // Two fill the threads it keeps, one waits, and the two after them
    // find the queue full and are given threads of their own.
    const Integer BODIES = FEW + 1;
    AutoPtr<Body> bodies[BODIES];
    AutoPtr<IFuture> futures[BODIES];
    for (Integer i = 0; i < BODIES; i++) {
        bodies[i] = new Body(100);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(bodies[i]).Get(), futures[i]));
    }
    for (Integer i = 0; i < BODIES; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(BODIES, Body::sRuns.load());
    EXPECT_EQ(FEW, WaitedForThisManyThreads(face, FEW));

    EXPECT_EQ(NOERROR, face->SetMaximumPoolSize(2));
    EXPECT_EQ(2, WaitedForThisManyThreads(face, 2))
            << "the ones beyond the most it may have are let go at once";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A thread beyond the ones the pool keeps, when the time a thread is kept is
 * nothing: it is let go as soon as it has nothing to do, and not kept for as
 * long as no time at all can be counted.
 *
 * What java answers was asked of it here (linux x64, OpenJDK): a pool that
 * keeps one and may make four, given four bodies each busy for a while and a
 * queue with room for one, is left with one thread when the time it keeps a
 * thread for is nothing, and with three of them six hundred milliseconds
 * later when that time is two seconds - a time of nothing is asked of the
 * queue at once and answered at once.
 */
TEST(ExecutorTest, AThreadBeyondTheOneItKeepsIsLetGoWhenTheTimeItIsKeptIsNothing)
{
    const Integer FEW = 4;
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, FEW, 0, NewMilliseconds(),
            queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    AutoPtr<Body> bodies[FEW];
    AutoPtr<IFuture> futures[FEW];
    for (Integer i = 0; i < FEW; i++) {
        bodies[i] = new Body(100);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(bodies[i]).Get(), futures[i]));
    }
    for (Integer i = 0; i < FEW; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(FEW, Body::sRuns.load());

    EXPECT_EQ(1, WaitedForThisManyThreads(face, 1))
            << "a time of nothing keeps none of the ones beyond the one it keeps";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Whether the threads a pool keeps may be let go too, when they have had
 * nothing to do for as long as a thread is kept: not by default, and not when
 * there is no time to judge them by.
 */
TEST(ExecutorTest, LettingTheThreadsItKeepsGoToo)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 0, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Boolean allowed = true;
    EXPECT_EQ(NOERROR, face->AllowsCoreThreadTimeOut(allowed));
    EXPECT_FALSE(allowed);
    // There being no time to judge them by, it could not keep such a promise.
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, face->AllowCoreThreadTimeOut(true));

    EXPECT_EQ(NOERROR, face->SetKeepAliveTime(30, NewMilliseconds()));
    EXPECT_EQ(NOERROR, face->AllowCoreThreadTimeOut(true));
    EXPECT_EQ(NOERROR, face->AllowsCoreThreadTimeOut(allowed));
    EXPECT_TRUE(allowed);

    // And so the one thread it keeps is let go once it has nothing to do,
    // which is the whole of what being allowed to means.
    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    AutoPtr<Body> body = new Body();
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));
    AutoPtr<IInterface> result;
    ASSERT_EQ(NOERROR, future->Get(result));
    EXPECT_EQ(1, Body::sRuns.load());
    EXPECT_EQ(0, WaitedForThisManyThreads(face, 0))
            << "the thread it keeps is let go too";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Threads made before there is work for them, so that one is ready for the
 * next body handed in. What java calls prestartCoreThread and
 * prestartAllCoreThreads.
 */
TEST(ExecutorTest, ThreadsMadeBeforehand)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(3, 3, 60, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Integer size = -1;
    Boolean started = false;
    EXPECT_EQ(NOERROR, face->PrestartCoreThread(&started));
    EXPECT_TRUE(started);
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(1, size);

    Integer made = 0;
    EXPECT_EQ(NOERROR, face->PrestartAllCoreThreads(&made));
    EXPECT_EQ(2, made);
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(3, size);

    // As many as it keeps already: none more is made.
    EXPECT_EQ(NOERROR, face->PrestartCoreThread(&started));
    EXPECT_FALSE(started);
    EXPECT_EQ(NOERROR, face->PrestartAllCoreThreads(&made));
    EXPECT_EQ(0, made);

    // One that has been told to stop makes none either.
    EXPECT_EQ(NOERROR, pool->Shutdown());
    EXPECT_EQ(NOERROR, face->PrestartCoreThread(&started));
    EXPECT_FALSE(started);

    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A body taken out of the queue before its turn comes is not run, and one that
 * was never handed in, or that has already been taken out, was not there to be
 * taken out. What java calls remove(Runnable).
 *
 * What comes out is what was handed in: a body handed in through Execute() is
 * in the queue as itself and is found, while a body handed in through Submit()
 * has a future standing for it in the queue, so the body is not found - the
 * future is. What was taken out is not stopped either: stopping a body is what
 * its future's cancel() is for.
 *
 * What java answers was asked of it here (linux x64, OpenJDK 17,
 * jprobe/TPE70c.java): remove(body) after execute(body) is true, remove(body)
 * after submit(body) is false, remove(the future in the queue) is true,
 * remove(null) is false, and a body that was taken out is not run.
 */
TEST(ExecutorTest, TakingABodyOutBeforeItIsRun)
{
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(1, pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    AutoPtr<IExecutor> asExecutor = IExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());
    ASSERT_NE(nullptr, asExecutor.Get());

    HeldBody::BeginAgain();
    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    Boolean removed = false;

    // Handed in through Execute(): the body itself is what is in the queue, and
    // what comes out of it.
    Body::sRuns = 0;
    AutoPtr<Body> executed = new Body(0);
    ASSERT_EQ(NOERROR, asExecutor->Execute(ObjectOf(executed).Get()));
    EXPECT_EQ(NOERROR, face->Remove(ObjectOf(executed).Get(), &removed));
    EXPECT_TRUE(removed) << "a body handed in through Execute() is in the queue"
            << " as itself";
    EXPECT_EQ(NOERROR, face->Remove(ObjectOf(executed).Get(), &removed));
    EXPECT_FALSE(removed) << "it was taken out once already";

    // Handed in through Submit(): what is in the queue is the future standing
    // for the body, so the body is not found there and the future is.
    std::atomic<Integer> runs(0);
    AutoPtr<Counted> body = new Counted(&runs);
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));
    EXPECT_EQ(NOERROR, face->Remove(ObjectOf(body).Get(), &removed));
    EXPECT_FALSE(removed) << "the queue holds the future, not the body";
    EXPECT_EQ(NOERROR, face->Remove(static_cast<IInterface*>(future.Get()), &removed));
    EXPECT_TRUE(removed) << "the future is what was handed in";

    // Nothing at all is not a body, and nothing is taken out: java answers
    // false rather than raising.
    EXPECT_EQ(NOERROR, face->Remove(nullptr, &removed));
    EXPECT_FALSE(removed) << "nothing at all was taken out";

    AutoPtr<Counted> elsewhere = new Counted(&runs);
    EXPECT_EQ(NOERROR, face->Remove(ObjectOf(elsewhere).Get(), &removed));
    EXPECT_FALSE(removed) << "one that was never handed in";

    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
    EXPECT_EQ(0, runs.load()) << "a body taken out before its turn is not run";
    EXPECT_EQ(0, Body::sRuns.load()) << "and neither is one handed in through"
            << " Execute()";
}

/**
 * What purge takes out: the bodies that were stopped before their turn came,
 * and only those. What java calls purge.
 */
TEST(ExecutorTest, WhatPurgeTakesOut)
{
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(1, pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    HeldBody::BeginAgain();
    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    std::atomic<Integer> stoppedRuns(0);
    std::atomic<Integer> keptRuns(0);
    AutoPtr<Counted> stopped = new Counted(&stoppedRuns);
    AutoPtr<Counted> kept = new Counted(&keptRuns);
    AutoPtr<IFuture> stoppedFuture;
    AutoPtr<IFuture> keptFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(stopped).Get(), stoppedFuture));
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(kept).Get(), keptFuture));

    Boolean cancelled = false;
    ASSERT_EQ(NOERROR, stoppedFuture->Cancel(false, &cancelled));
    EXPECT_TRUE(cancelled);

    ASSERT_EQ(NOERROR, face->Purge());

    Integer waiting = -1;
    AutoPtr<IBlockingQueue> queue;
    ASSERT_EQ(NOERROR, face->GetQueue(queue));
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(waiting));
    EXPECT_EQ(1, waiting) << "the one that was stopped is gone, the other stays";

    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
    EXPECT_EQ(0, stoppedRuns.load());
    EXPECT_EQ(1, keptRuns.load());
}

/**
 * What a pool does with a body it cannot take in, which is what the four ways
 * of refusing say: let the caller know, run it there and then, drop it without
 * a word, or drop the one that has waited longest and take this one in its
 * place.
 */
TEST(ExecutorTest, WhatIsDoneWithABodyItCannotTakeIn)
{
    // Room for one, and one thread: the second body handed in has nowhere to
    // go and nobody to run it.
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(1, IID_IBlockingQueue, (IInterface**)&queue);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 60, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    AutoPtr<IRejectedExecutionHandler> handler;
    EXPECT_EQ(NOERROR, face->GetRejectedExecutionHandler(handler));
    ASSERT_NE(nullptr, handler.Get()) << "one that refuses is what it is made with";
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            face->SetRejectedExecutionHandler(nullptr));

    HeldBody::BeginAgain();
    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    std::atomic<Integer> firstRuns(0);
    std::atomic<Integer> secondRuns(0);
    std::atomic<Integer> thirdRuns(0);
    std::atomic<Integer> fourthRuns(0);
    AutoPtr<Counted> first = new Counted(&firstRuns);
    AutoPtr<Counted> second = new Counted(&secondRuns);
    AutoPtr<Counted> third = new Counted(&thirdRuns);
    AutoPtr<Counted> fourth = new Counted(&fourthRuns);

    AutoPtr<IFuture> futures[4];
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(first).Get(), futures[0]));

    // What it is made with lets the caller know.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
            pool->Submit(ObjectOf(second).Get(), futures[1]));
    EXPECT_TRUE(nullptr == futures[1].Get()) << "nothing is answered for it";

    // Dropped without a word, and answered as though it had gone in.
    AutoPtr<IRejectedExecutionHandler> dropper;
    ASSERT_EQ(NOERROR, CDiscardPolicy::New(IID_IRejectedExecutionHandler,
            (IInterface**)&dropper));
    ASSERT_EQ(NOERROR, face->SetRejectedExecutionHandler(dropper));
    EXPECT_EQ(NOERROR, pool->Submit(ObjectOf(second).Get(), futures[1]));

    // The one that has waited longest is dropped to make room.
    AutoPtr<IRejectedExecutionHandler> oldestFirst;
    ASSERT_EQ(NOERROR, CDiscardOldestPolicy::New(IID_IRejectedExecutionHandler,
            (IInterface**)&oldestFirst));
    ASSERT_EQ(NOERROR, face->SetRejectedExecutionHandler(oldestFirst));
    EXPECT_EQ(NOERROR, pool->Submit(ObjectOf(third).Get(), futures[2]));

    // Run there and then, on the thread that handed it in.
    AutoPtr<IRejectedExecutionHandler> onThisThread;
    ASSERT_EQ(NOERROR, CCallerRunsPolicy::New(IID_IRejectedExecutionHandler,
            (IInterface**)&onThisThread));
    ASSERT_EQ(NOERROR, face->SetRejectedExecutionHandler(onThisThread));
    EXPECT_EQ(NOERROR, pool->Submit(ObjectOf(fourth).Get(), futures[3]));
    EXPECT_EQ(1, fourthRuns.load()) << "run here, before the call answered";

    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);

    EXPECT_EQ(0, firstRuns.load()) << "dropped to make room for another";
    EXPECT_EQ(0, secondRuns.load()) << "dropped without a word";
    EXPECT_EQ(1, thirdRuns.load()) << "taken in the place of the one dropped";
    EXPECT_EQ(1, fourthRuns.load());
}

/**
 * A pool that has been told to stop leaves what is handed to it to the handler
 * as well: the one that refuses still refuses, and the one that drops lets the
 * call be answered as though it had gone in - which is the only place the two
 * can be told apart.
 */
TEST(ExecutorTest, WhatIsHandedToAPoolThatHasBeenToldToStopIsLeftToTheHandler)
{
    AutoPtr<IExecutorService> refusing;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(1, refusing));
    EXPECT_EQ(NOERROR, refusing->Shutdown());

    std::atomic<Integer> refusedRuns(0);
    AutoPtr<Counted> refused = new Counted(&refusedRuns);
    AutoPtr<IFuture> future;
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
            refusing->Submit(ObjectOf(refused).Get(), future));

    AutoPtr<IExecutorService> dropping;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(1, dropping));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(dropping);
    ASSERT_NE(nullptr, face.Get());
    AutoPtr<IRejectedExecutionHandler> dropper;
    ASSERT_EQ(NOERROR, CDiscardPolicy::New(IID_IRejectedExecutionHandler,
            (IInterface**)&dropper));
    ASSERT_EQ(NOERROR, face->SetRejectedExecutionHandler(dropper));
    EXPECT_EQ(NOERROR, dropping->Shutdown());

    std::atomic<Integer> droppedRuns(0);
    AutoPtr<Counted> dropped = new Counted(&droppedRuns);
    AutoPtr<IFuture> notMade;
    EXPECT_EQ(NOERROR, dropping->Submit(ObjectOf(dropped).Get(), notMade))
            << "dropped, not refused";

    Boolean terminated = false;
    EXPECT_EQ(NOERROR, refusing->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
    terminated = false;
    EXPECT_EQ(NOERROR, dropping->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
    EXPECT_EQ(0, refusedRuns.load());
    EXPECT_EQ(0, droppedRuns.load());
}

/**
 * Makes and lets go of many threads: a pool that keeps none makes one for each
 * thing handed in and lets it go again soon after.
 */
static void SeeManyThreadsComeAndGo()
{
    const Integer MANY = 200;
    /**
     * A queue that holds nothing: a pool that keeps no thread runs what it is
     * handed only because there is no room to keep it in, which is why java
     * makes its cached pool with a SynchronousQueue too. Given a queue that
     * holds work, java's own pool would take the body in and never run it -
     * there is no thread to run it and none is made, the queue having had room.
     */
    AutoPtr<IBlockingQueue> queue;
    CSynchronousQueue::New(false, IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(0, MANY, 1, NewMilliseconds(),
            queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    AutoPtr<Body> bodies[MANY];
    AutoPtr<IFuture> futures[MANY];
    for (Integer i = 0; i < MANY; i++) {
        bodies[i] = new Body();
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(bodies[i]).Get(), futures[i]));
    }
    for (Integer i = 0; i < MANY; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(MANY, Body::sRuns.load());
    EXPECT_EQ(0, WaitedForThisManyThreads(face, 0))
            << "a pool that keeps none lets them all go";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Threads that come and go leave nothing behind: a pool that has been told to
 * stop has no thread of its own going any more, and a pool that keeps threads
 * really has them while it does.
 *
 * How much room this process has been given was tried as the measure of this
 * and does not answer: a process that has made two hundred threads keeps a
 * mark of some hundreds of megabytes - the rooms the memory giver keeps for
 * itself, sixty-four megabytes at a time - and two hundred seen home and two
 * hundred left to find their own way out came out within one another's reach
 * of each other every time it was asked. What does answer is how many threads
 * this process has, counted in /proc/self/task.
 */
TEST(ExecutorTest, ThreadsThatComeAndGoLeaveNothingBehind)
{
    Long threadsBefore = HowManyThreadsThisProcessHas();
    ASSERT_LT(0, threadsBefore);

    // Two hundred made and let go again: the pool keeps none, so when it has
    // been told to stop none of them is left going.
    SeeManyThreadsComeAndGo();
    Long afterComingAndGoing = WaitedForThisManyThreadsInTheProcess(threadsBefore);
    // What the count is compared with is the process, not the pool, and the
    // process has threads of its own that come and go while the test runs (the
    // service threads of the test harness among them): a slack of two is what
    // keeps this from failing on a machine that is busy with other tests, while
    // still telling "the pool kept none" from "the pool kept a hundred".
    EXPECT_LE(afterComingAndGoing, threadsBefore + 2)
            << "a pool that keeps none leaves no thread of its own going";
    EXPECT_GE(afterComingAndGoing + 2, threadsBefore)
            << "a pool that keeps none leaves no thread of its own going";

    // Fifty that it does keep: while it has them, this process has fifty more
    // than it had, and when it is told to stop it has none of them left.
    const Integer KEPT = 50;
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(KEPT, KEPT, 1, NewMilliseconds(),
            queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    AutoPtr<Body> bodies[KEPT];
    AutoPtr<IFuture> futures[KEPT];
    for (Integer i = 0; i < KEPT; i++) {
        bodies[i] = new Body();
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(bodies[i]).Get(), futures[i]));
    }
    for (Integer i = 0; i < KEPT; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(KEPT, Body::sRuns.load());

    Long whileKept = WaitedForThisManyThreadsInTheProcess(threadsBefore + KEPT);
    EXPECT_GE(whileKept, threadsBefore + KEPT - 2)
            << "a pool that keeps fifty has fifty threads of its own going";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);

    Long afterStop = WaitedForThisManyThreadsInTheProcess(threadsBefore);
    EXPECT_LE(afterStop, threadsBefore + 2)
            << "a pool that has been told to stop leaves no thread going";
    EXPECT_GE(afterStop + 2, threadsBefore)
            << "a pool that has been told to stop leaves no thread going";
}

/**
 * Many threads handing work to one pool at once: everything handed in is run
 * once, and nothing is run twice.
 */
TEST(ExecutorTest, ManyThreadsHammeringOnePoolAtOnce)
{
    const Integer THREADS = 8;
    const Integer EACH = 100;

    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(4, pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    AutoPtr<Body> bodies[THREADS * EACH];
    for (Integer i = 0; i < THREADS * EACH; i++) {
        bodies[i] = new Body();
    }

    std::thread* givers[THREADS];
    for (Integer t = 0; t < THREADS; t++) {
        givers[t] = new std::thread([pool, &bodies, t, EACH]() {
            for (Integer i = 0; i < EACH; i++) {
                AutoPtr<IFuture> future;
                pool->Submit(ObjectOf(bodies[t * EACH + i]).Get(), future);
                AutoPtr<IInterface> result;
                future->Get(result);
            }
        });
    }
    for (Integer t = 0; t < THREADS; t++) {
        givers[t]->join();
        delete givers[t];
    }

    EXPECT_EQ(THREADS * EACH, Body::sRuns.load());
    EXPECT_EQ(0, Body::sInside.load());
    EXPECT_LE(Body::sMostInside.load(), 4);

    Long done = -1;
    EXPECT_EQ(NOERROR, face->GetCompletedTaskCount(done));
    EXPECT_EQ(THREADS * EACH, done);

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A body handed in while the pool's thread is between two looks at the queue
 * is run, and not left lying in the queue until somebody hands in another
 * one: the only thread of a pool that has nothing to do sits waiting, and
 * what is handed in has to wake it - but it decides to sit down only after it
 * has looked, so a body handed in after the look and before the sitting down
 * is one nobody is woken about.
 *
 * This is asked of a pool of one thread, with one body at a time: the body is
 * handed in, and this thread waits for it there and then, so the queue is
 * empty at the moment the pool's thread looks into it - which is exactly the
 * moment the next body is handed in.
 */
TEST(ExecutorTest, WhatIsHandedInWhileItsThreadIsLookingIsRun)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));

    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    const Integer TIMES = 300;

    for (Integer i = 0; i < TIMES; i++) {
        AutoPtr<Body> body = new Body();
        AutoPtr<IFuture> future;
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future))
                << "body " << i << " was not taken in";

        AutoPtr<IInterface> result;
        ECode ec = future->Get(3000, millis, result);
        ASSERT_EQ(NOERROR, ec) << "body " << i
                << " was left lying in the queue, waiting for the next one"
                << " to be handed in before it was run";
    }

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Nothing that was taken in is left lying in the queue once the handing in is
 * over: every body that was handed in is run, and the pool is over
 * afterwards. This is what a lost waking-up would break - a thread that sits
 * down to wait while there is still something in the queue, and is then never
 * woken about it because the waking-up was called out before it had sat down.
 */
TEST(ExecutorTest, NothingHandedInIsLeftLyingInTheQueue)
{
    const Integer THREADS = 4;
    const Integer EACH = 2000;

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewFixedThreadPool(THREADS, pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    AutoPtr<Body> bodies[THREADS * EACH];
    for (Integer i = 0; i < THREADS * EACH; i++) {
        bodies[i] = new Body();
    }

    std::thread* givers[THREADS];
    for (Integer t = 0; t < THREADS; t++) {
        givers[t] = new std::thread([pool, &bodies, t, EACH]() {
            for (Integer i = 0; i < EACH; i++) {
                AutoPtr<IFuture> future;
                pool->Submit(ObjectOf(bodies[t * EACH + i]).Get(), future);
            }
        });
    }
    for (Integer t = 0; t < THREADS; t++) {
        givers[t]->join();
        delete givers[t];
    }

    // Nothing more is handed in from here on: whatever is still in the queue
    // has to be taken out by a thread that is waiting for it, and a thread
    // that was never woken about it will sit there for ever.
    Long done = -1;
    for (Integer i = 0; i < 3000; i++) {
        EXPECT_EQ(NOERROR, face->GetCompletedTaskCount(done));
        if (done == THREADS * EACH) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(THREADS * EACH, done) << "what was taken in was not all run";
    EXPECT_EQ(THREADS * EACH, Body::sRuns.load());

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Nothing is not a body: java answers NullPointerException for execute(null),
 * and the pool is left as it was - what is handed in afterwards is run as
 * though nothing had happened.
 */
TEST(ExecutorTest, ExecuteNothingIsRefused)
{
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(1, pool));
    AutoPtr<IExecutor> asExecutor = IExecutor::Probe(pool);
    ASSERT_NE(nullptr, asExecutor.Get());

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asExecutor->Execute(nullptr));

    Body::sRuns = 0;
    AutoPtr<Body> body = new Body();
    EXPECT_EQ(NOERROR, asExecutor->Execute(ObjectOf(body).Get()));

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
    EXPECT_EQ(1, Body::sRuns.load());
}

/**
 * A queue with no room left refuses what is handed in - through Execute as
 * well as through Submit - and what it refused was never taken in: java asks
 * getTaskCount() there, which counts what the pool took, not what it was
 * offered. The two ways of handing work in go through the same one.
 */
TEST(ExecutorTest, AQueueWithNoRoomLeftRefusesWhatIsHandedIn)
{
    // Room for one, and one thread: one body being run, one waiting, and the
    // third has nowhere to go.
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(1, IID_IBlockingQueue, (IInterface**)&queue);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 60, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IExecutor> asExecutor = IExecutor::Probe(pool);
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, asExecutor.Get());
    ASSERT_NE(nullptr, face.Get());

    HeldBody::BeginAgain();
    AutoPtr<HeldBody> held = new HeldBody();
    ASSERT_EQ(NOERROR, asExecutor->Execute(ObjectOf(held).Get()));
    HeldBody::WaitUntilRunning();

    Body::sRuns = 0;
    AutoPtr<Body> waiting = new Body(0);
    ASSERT_EQ(NOERROR, asExecutor->Execute(ObjectOf(waiting).Get()));

    // Through Execute: refused, and nothing is answered either way.
    AutoPtr<Body> throughExecute = new Body(0);
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
            asExecutor->Execute(ObjectOf(throughExecute).Get()));

    // Through Submit: refused, and no future is made for it.
    AutoPtr<Body> throughSubmit = new Body(0);
    AutoPtr<IFuture> notMade;
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
            pool->Submit(ObjectOf(throughSubmit).Get(), notMade));
    EXPECT_TRUE(nullptr == notMade.Get());

    Long tasks = -1;
    EXPECT_EQ(NOERROR, face->GetTaskCount(tasks));
    EXPECT_LE(tasks, 2) << "what was refused was not taken in";

    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);

    EXPECT_EQ(1, Body::sRuns.load()) << "only the one that had room was run";
}

/**
 * What a pool made by hand refuses at its making, beyond the queue that is
 * not there: fewer threads than none, a time that is negative, and no unit to
 * count the time in. Java raises IllegalArgumentException for the first two
 * and NullPointerException for the third; one that is right is made.
 */
TEST(ExecutorTest, WhatIsRefusedWhenItIsMadeByHand)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(10, IID_IBlockingQueue, (IInterface**)&queue);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<ITimeUnit> millis = NewMilliseconds();

    AutoPtr<IExecutorService> made;

    // More threads may be made than are kept, but neither may be negative.
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            CThreadPoolExecutor::New(1, -1, 0, millis, queue,
                    IID_IExecutorService, (IInterface**)&made));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            CThreadPoolExecutor::New(-1, 1, 0, millis, queue,
                    IID_IExecutorService, (IInterface**)&made));

    // A time a thread is kept for is not negative.
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            CThreadPoolExecutor::New(1, 1, -1, millis, queue,
                    IID_IExecutorService, (IInterface**)&made));

    // A time with no unit to count it in is not a time.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CThreadPoolExecutor::New(1, 1, 0, nullptr, queue,
                    IID_IExecutorService, (IInterface**)&made));

    // And one that is right is made, with the numbers it was given.
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 2, 30, millis, queue,
            IID_IExecutorService, (IInterface**)&made));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(made);
    ASSERT_NE(nullptr, face.Get());
    Integer core = -1;
    Integer most = -1;
    EXPECT_EQ(NOERROR, face->GetCorePoolSize(core));
    EXPECT_EQ(1, core);
    EXPECT_EQ(NOERROR, face->GetMaximumPoolSize(most));
    EXPECT_EQ(2, most);

    EXPECT_EQ(NOERROR, made->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, made->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A wait for a body that has not been run yet is ended by an interrupt: that
 * is what java raises from get() there, and what this library answers as
 * E_INTERRUPTED_EXCEPTION. The interrupt ends the wait, not the body: what
 * was handed in is run when the pool may run it, and asking again afterwards
 * answers what it answered.
 */
static AutoPtr<IFuture> sWaitingOn;
static ECode sWaitingOutcome = NOERROR;
static AutoPtr<IInterface> sWaitingResult;
static Boolean sWaitingBack = false;

namespace {

class WaitingOnAFuture
    : public Thread
{
public:
    ECode Run() override
    {
        sWaitingOutcome = sWaitingOn->Get(sWaitingResult);
        sWaitingBack = true;
        return NOERROR;
    }
};

}  // namespace

TEST(ExecutorTest, AnInterruptEndsTheWaitForABody)
{
    HeldBody::BeginAgain();

    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, NewExecutors()->NewSingleThreadExecutor(pool));

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    Body::sRuns = 0;
    AutoPtr<Body> body = new Body();
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));

    sWaitingOn = future;
    sWaitingOutcome = NOERROR;
    sWaitingResult = nullptr;
    sWaitingBack = false;
    AutoPtr<WaitingOnAFuture> waiter = new WaitingOnAFuture();
    ASSERT_EQ(NOERROR, waiter->Constructor());
    ASSERT_EQ(NOERROR, waiter->Start());

    // It is waiting, and nothing has answered it: the body is behind the one
    // that is being run.
    Thread::Sleep(300, 0);
    EXPECT_FALSE(sWaitingBack) << "it waits for a body that has not been run";

    EXPECT_EQ(NOERROR, waiter->Interrupt());
    ASSERT_EQ(NOERROR, waiter->Join(10000));
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, sWaitingOutcome)
            << "an interrupt ends the wait";
    EXPECT_TRUE(nullptr == sWaitingResult.Get());

    // The body was not stopped by that: it is run when it may be, and asking
    // again answers what it answered.
    HeldBody::LetGo();
    AutoPtr<IInterface> result;
    EXPECT_EQ(NOERROR, future->Get(result));
    EXPECT_EQ(1, Body::sRuns.load()) << "the interrupt ended the wait, not the body";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * The three handlers that do not refuse, on a pool that has been told to stop:
 * the one that runs a body on the thread that handed it in does not run it
 * either - the pool is going, and running it would be running what it was told
 * not to; the two that drop it answer as though it had gone in and run
 * nothing. Java asks exactly this of all three, and the difference between them
 * here is only which of them says so.
 */
TEST(ExecutorTest, WhatTheOtherHandlersDoOnceItHasBeenToldToStop)
{
    AutoPtr<IRejectedExecutionHandler> onThisThread;
    ASSERT_EQ(NOERROR, CCallerRunsPolicy::New(IID_IRejectedExecutionHandler,
            (IInterface**)&onThisThread));
    AutoPtr<IRejectedExecutionHandler> dropper;
    ASSERT_EQ(NOERROR, CDiscardPolicy::New(IID_IRejectedExecutionHandler,
            (IInterface**)&dropper));
    AutoPtr<IRejectedExecutionHandler> oldestFirst;
    ASSERT_EQ(NOERROR, CDiscardOldestPolicy::New(IID_IRejectedExecutionHandler,
            (IInterface**)&oldestFirst));

    AutoPtr<IRejectedExecutionHandler> handlers[3];
    handlers[0] = onThisThread;
    handlers[1] = dropper;
    handlers[2] = oldestFirst;
    const char* names[3] = { "caller runs", "discard", "discard oldest" };

    for (Integer i = 0; i < 3; i++) {
        AutoPtr<IBlockingQueue> queue;
        CLinkedBlockingQueue::New(1, IID_IBlockingQueue, (IInterface**)&queue);
        ASSERT_NE(nullptr, queue.Get());
        AutoPtr<IExecutorService> pool;
        ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 60, seconds(), queue,
                IID_IExecutorService, (IInterface**)&pool));
        AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
        ASSERT_NE(nullptr, face.Get());
        ASSERT_EQ(NOERROR, face->SetRejectedExecutionHandler(handlers[i]));

        EXPECT_EQ(NOERROR, pool->Shutdown());

        std::atomic<Integer> runs(0);
        AutoPtr<Counted> body = new Counted(&runs);
        AutoPtr<IFuture> future;
        EXPECT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future))
                << names[i] << ": taken by the handler, not refused";
        EXPECT_EQ(0, runs.load()) << names[i] << ": not run after being told to stop";

        Boolean terminated = false;
        EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
        EXPECT_TRUE(terminated);
    }
}

/**
 * A thread beyond the ones a pool keeps, when the time a thread is kept is
 * nothing: it goes as soon as it has nothing to do, and the pool sits with the
 * threads it keeps and no more.
 *
 * What java answers was asked of it here (linux x64, OpenJDK 17): a pool that
 * keeps one and may make four, with room for one body in its queue, given four
 * bodies each busy for a hundred and fifty milliseconds, is left with the one
 * thread it keeps once they are over - a time of nothing is asked of the queue
 * at once and answered at once, so there is nothing for the other two to wait
 * for. (The three threads it may make beyond the one it keeps are made only
 * when the queue has no room, which is why there are three of them and not
 * four.)
 *
 * This one was found spinning: with no time to wait for, a thread considered
 * for being let go took neither of the two waits and went round the loop
 * again, so it never left and never stopped asking - two threads at a hundred
 * percent for as long as the pool was there, and a pool that never came back
 * to the number of threads it keeps.
 */
TEST(ExecutorTest, AThreadKeptForNoTimeAtAllIsLetGoAsSoonAsItHasNothingToDo)
{
    const Integer FEW = 4;
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(1, IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, FEW, 0, NewMilliseconds(),
            queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    AutoPtr<Body> bodies[FEW];
    AutoPtr<IFuture> futures[FEW];
    for (Integer i = 0; i < FEW; i++) {
        bodies[i] = new Body(150);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(bodies[i]).Get(), futures[i]));
    }
    for (Integer i = 0; i < FEW; i++) {
        AutoPtr<IInterface> result;
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(FEW, Body::sRuns.load());
    EXPECT_EQ(FEW, WaitedForThisManyRun(face, FEW));

    EXPECT_EQ(1, WaitedForThisManyThreads(face, 1))
            << "a time of nothing keeps none of the ones beyond the ones it keeps";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A number kept made bigger while one body waits: one thread is made for that
 * body, and not one for each of the threads the pool now keeps.
 *
 * What java answers was asked of it here (linux x64, OpenJDK 17): a pool that
 * keeps one and may make four, with one body running and one waiting, whose
 * kept number is made four, is left with two threads - the one that was there
 * and one more, for the one body waiting. java makes min(delta, queue.size())
 * of them, which is what its own comment calls a heuristic ("we don't really
 * know how many new threads are needed").
 */
TEST(ExecutorTest, ABiggerKeptNumberMakesAThreadOnlyForEachWaitingBody)
{
    HeldBody::BeginAgain();

    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 4, 60, seconds(),
            queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    std::atomic<Integer> runs(0);
    AutoPtr<Counted> waiting = new Counted(&runs);
    AutoPtr<IFuture> waitingFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(waiting).Get(), waitingFuture));
    EXPECT_EQ(1, WaitedForThisManyWaiting(face, 1));

    ASSERT_EQ(NOERROR, face->SetCorePoolSize(4));

    // One thread for the one body waiting: the kept number is four, but there
    // is work for one thread and no more.
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    Integer size = -1;
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(2, size) << "a thread for each body waiting, and not for each"
            << " thread the pool now keeps";

    HeldBody::LetGo();
    AutoPtr<IInterface> result;
    EXPECT_EQ(NOERROR, waitingFuture->Get(result));
    EXPECT_EQ(1, runs.load());

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A body that was stopped while it waited is counted as one the pool has run,
 * once a thread has taken it out of the queue: what java counts is the taking,
 * not the running.
 *
 * What java answers was asked of it here (linux x64, OpenJDK 17): a pool of one
 * thread, with one body running and one stopped before it was run, answers two
 * when asked how many bodies it has run, once the thread has taken the stopped
 * one out of the queue - a thread adds to its own count in a finally that runs
 * whether or not the body was still there to be run. The body itself is not
 * run, and its future says it was stopped.
 */
TEST(ExecutorTest, ABodyStoppedWhileItWaitedIsCountedWhenAThreadTakesIt)
{
    HeldBody::BeginAgain();

    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 60, seconds(),
            queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    Body::sRuns = 0;
    AutoPtr<Body> body = new Body();
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(body).Get(), future));
    EXPECT_EQ(1, WaitedForThisManyWaiting(face, 1));

    Boolean cancelled = false;
    EXPECT_EQ(NOERROR, future->Cancel(false, &cancelled));
    EXPECT_TRUE(cancelled);

    Long done = -1;
    EXPECT_EQ(NOERROR, face->GetCompletedTaskCount(done));
    EXPECT_EQ(0, done) << "nothing has been taken out of the queue yet";

    HeldBody::LetGo();
    EXPECT_EQ(2, WaitedForThisManyRun(face, 2))
            << "the stopped body is counted when a thread takes it";
    EXPECT_EQ(0, Body::sRuns.load()) << "and is not run";
    AutoPtr<IInterface> result;
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, future->Get(result))
            << "its future says it was stopped";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * The number it keeps made bigger than the most it may make: the threads it is
 * told it keeps are made all the same, and the most is not what they are
 * counted against.
 *
 * The counterpart here is Android's own java.util.concurrent, which takes such
 * a number (see WhatIsRefusedWhenItsSizeIsChanged) and then counts the threads
 * it makes against the number it keeps when the thread is a kept one:
 * addWorker() asks "wc >= (core ? corePoolSize : maximumPoolSize)". So a pool
 * that keeps four and may make two makes four where a thread is made for a body
 * or beforehand - and then the ones beyond the most are let go again, which is
 * the other half of the same rule ("wc > maximumPoolSize" sends a thread with
 * nothing to do away at once).
 */
TEST(ExecutorTest, AKeptNumberAboveTheMostStillMakesItsThreads)
{
    const Integer KEPT = 4;

    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 2, 60, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    ASSERT_EQ(NOERROR, face->SetCorePoolSize(KEPT));

    // Threads made beforehand: one for each thread it keeps, and not one for
    // each it may make - what prestartAllCoreThreads() asks for is the number
    // the pool keeps. The ones that are beyond the most it may make are then
    // let go at once, since a thread beyond the most goes as soon as it has
    // nothing to do (java asks the same in getTask(): "wc > maximumPoolSize"),
    // so the pool settles back to the most.
    Integer started = -1;
    EXPECT_EQ(NOERROR, face->PrestartAllCoreThreads(&started));
    EXPECT_EQ(KEPT, started) << "one for each thread it keeps";
    EXPECT_EQ(2, WaitedForThisManyThreads(face, 2))
            << "and the ones beyond the most are let go at once";

    AutoPtr<IInterface> result;
    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);

    // And a body handed in makes a kept thread the same way: three bodies, and
    // three threads, while the most it may make is the smaller number.
    AutoPtr<IBlockingQueue> second;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&second);
    AutoPtr<IExecutorService> other;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 2, 60, seconds(), second,
            IID_IExecutorService, (IInterface**)&other));
    AutoPtr<IThreadPoolExecutor> otherFace = IThreadPoolExecutor::Probe(other);
    ASSERT_NE(nullptr, otherFace.Get());
    ASSERT_EQ(NOERROR, otherFace->SetCorePoolSize(KEPT));

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;
    AutoPtr<Body> bodies[3];
    AutoPtr<IFuture> futures[3];
    for (Integer i = 0; i < 3; i++) {
        bodies[i] = new Body(500);
        ASSERT_EQ(NOERROR, other->Submit(ObjectOf(bodies[i]).Get(), futures[i]));
    }
    Integer size = -1;
    EXPECT_EQ(NOERROR, otherFace->GetPoolSize(size));
    EXPECT_EQ(3, size) << "a kept thread for each body handed in, and not the"
            << " most it may make";

    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(3, Body::sRuns.load());

    EXPECT_EQ(NOERROR, other->Shutdown());
    EXPECT_EQ(NOERROR, other->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * What a pool's queue holds is what was handed in: the body itself for a body
 * handed in through Execute(), and the future standing for it for one handed in
 * through Submit().
 *
 * What java answers was asked of it here (linux x64, OpenJDK 17,
 * jprobe/TPE70c.java): after execute(body) the queue's one element is the body
 * object itself; after submit(body) it is a future, and not the body.
 */
TEST(ExecutorTest, WhatTheQueueHoldsIsWhatWasHandedIn)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(10, IID_IBlockingQueue, (IInterface**)&queue);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 60, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    AutoPtr<IExecutor> asExecutor = IExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());
    ASSERT_NE(nullptr, asExecutor.Get());

    HeldBody::BeginAgain();
    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    AutoPtr<Body> throughExecute = new Body(0);
    ASSERT_EQ(NOERROR, asExecutor->Execute(ObjectOf(throughExecute).Get()));
    AutoPtr<Body> throughSubmit = new Body(0);
    AutoPtr<IFuture> submitted;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(throughSubmit).Get(), submitted));
    EXPECT_EQ(2, WaitedForThisManyWaiting(face, 2))
            << "the body handed in through Execute() and the future handed in"
            << " through Submit()";

    Array<IInterface*>* held2 = nullptr;
    ICollection::Probe(queue)->ToArray(&held2);
    ASSERT_NE(nullptr, held2);
    Array<IInterface*> waiting = *held2;
    delete held2;
    ASSERT_EQ(2, waiting.GetLength());

    EXPECT_EQ(static_cast<IInterface*>(ObjectOf(throughExecute).Get()), waiting[0])
            << "a body handed in through Execute() is in the queue as itself";
    EXPECT_NE(static_cast<IInterface*>(ObjectOf(throughSubmit).Get()), waiting[1])
            << "a body handed in through Submit() is not: a future is";
    EXPECT_EQ(static_cast<IInterface*>(submitted.Get()), waiting[1])
            << "and that future is the one that was answered to the caller";

    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A handler that runs what it cannot take in here runs it on the thread that
 * handed it in - and what it is handed is the future for a body handed in
 * through Submit(), so that the caller's future is answered.
 *
 * java's reject() is given the command it was asked to take in, and for
 * submit() that command is the FutureTask; running it runs the body and makes
 * the future answer (measured on linux x64, OpenJDK 17, jprobe/TPE70c.java:
 * the future of a submit() that a CallerRunsPolicy ran answers, done and not
 * cancelled). Handing this one the body alone would run the body and leave the
 * caller waiting for an answer that never comes.
 */
TEST(ExecutorTest, WhatAHandlerThatRunsItHereIsHanded)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(1, IID_IBlockingQueue, (IInterface**)&queue);
    ASSERT_NE(nullptr, queue.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 60, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    AutoPtr<IRejectedExecutionHandler> onThisThread;
    ASSERT_EQ(NOERROR, CCallerRunsPolicy::New(IID_IRejectedExecutionHandler,
            (IInterface**)&onThisThread));
    ASSERT_EQ(NOERROR, face->SetRejectedExecutionHandler(onThisThread));

    HeldBody::BeginAgain();
    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    // The one place in the queue is taken, so the next body has nowhere to go.
    AutoPtr<Body> filling = new Body(0);
    AutoPtr<IFuture> fillingFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(filling).Get(), fillingFuture));

    Body::sRuns = 0;
    AutoPtr<Body> ranHere = new Body(0);
    AutoPtr<IFuture> future;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(ranHere).Get(), future));
    EXPECT_EQ(1, Body::sRuns.load()) << "run on the thread that handed it in";

    // The pool is taken down before what is answered about the future is looked
    // at: the body that is holding the pool's one thread is let go first, so
    // that a test that fails here does not leave it holding it for ever.
    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);

    ASSERT_NE(nullptr, future.Get()) << "a handler that took it in leaves the"
            << " caller with the future it made, which is what java answers";
    Boolean done = false;
    EXPECT_EQ(NOERROR, future->IsDone(done));
    EXPECT_TRUE(done) << "the future of a body a handler ran answers";
    if (done) {
        AutoPtr<IInterface> result;
        EXPECT_EQ(NOERROR, future->Get(result));
    }
}

/**
 * A pool that keeps no thread hands a body to the one that is waiting for it
 * rather than making another, which is what a cached pool is for.
 *
 * What java answers was asked of it here (linux x64, OpenJDK 17,
 * jprobe/TPE70d.java): one body of ten milliseconds, and a hundred milliseconds
 * later another one, leave the pool with the one thread that was made for the
 * first - a hundred milliseconds is well inside the minute a thread is kept for
 * - and the most it ever had was one. Three bodies handed in at once make
 * three, and none is left after it has been told to stop.
 */
TEST(ExecutorTest, APoolThatKeepsNoThreadHandsToTheOneThatIsWaiting)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewCachedThreadPool(pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    AutoPtr<Body> first = new Body(10);
    AutoPtr<IFuture> firstFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(first).Get(), firstFuture));
    AutoPtr<IInterface> result;
    ASSERT_EQ(NOERROR, firstFuture->Get(result));

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    Integer size = -1;
    Integer most = -1;
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(1, size) << "the one thread it made is waiting for another body";
    EXPECT_EQ(NOERROR, face->GetLargestPoolSize(most));
    EXPECT_EQ(1, most);

    AutoPtr<Body> second = new Body(10);
    AutoPtr<IFuture> secondFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(second).Get(), secondFuture));
    ASSERT_EQ(NOERROR, secondFuture->Get(result));

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(1, size) << "the body was handed to the thread that was waiting"
            << " for it, and no other was made";
    EXPECT_EQ(NOERROR, face->GetLargestPoolSize(most));
    EXPECT_EQ(1, most) << "and there was never a second one";

    // Three at once, and none of them can be handed to the waiting one, so
    // three threads are made.
    AutoPtr<Body> together[3];
    AutoPtr<IFuture> futures[3];
    for (Integer i = 0; i < 3; i++) {
        together[i] = new Body(200);
        ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(together[i]).Get(), futures[i]));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(NOERROR, face->GetPoolSize(size));
    EXPECT_EQ(3, size) << "one for each body that nobody was waiting for";

    for (Integer i = 0; i < 3; i++) {
        ASSERT_EQ(NOERROR, futures[i]->Get(result));
    }
    EXPECT_EQ(5, Body::sRuns.load());

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * Many threads handing bodies in at once to a pool that keeps no thread: every
 * body is run once, and none is lost on the way to a thread.
 *
 * This is the pool whose queue takes nothing in unless a thread is waiting, so
 * what is handed in goes one of two ways - to a thread that is waiting, or to a
 * thread made for it - and the way the first one is chosen is the place a body
 * could be dropped. java loses none either: eight threads handing in fifty
 * bodies each is four hundred run.
 */
TEST(ExecutorTest, ACachedPoolLosesNothingWhenManyThreadsHandThingsIn)
{
    const Integer THREADS = 8;
    const Integer EACH = 50;

    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewCachedThreadPool(pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    // One body each, so that no two threads of the test share one.
    AutoPtr<Body> bodies[THREADS * EACH];
    for (Integer i = 0; i < THREADS * EACH; i++) {
        bodies[i] = new Body(0);
    }

    std::thread* givers[THREADS];
    for (Integer t = 0; t < THREADS; t++) {
        givers[t] = new std::thread([pool, &bodies, t, EACH]() {
            for (Integer i = 0; i < EACH; i++) {
                AutoPtr<IFuture> future;
                if (FAILED(pool->Submit(
                        ObjectOf(bodies[t * EACH + i]).Get(), future))) {
                    continue;
                }
                AutoPtr<IInterface> result;
                future->Get(result);
            }
        });
    }
    for (Integer t = 0; t < THREADS; t++) {
        givers[t]->join();
        delete givers[t];
    }

    EXPECT_EQ(THREADS * EACH, Body::sRuns.load()) << "no body was lost";
    EXPECT_EQ(0, Body::sInside.load());
    EXPECT_EQ(THREADS * EACH, WaitedForThisManyRun(face, THREADS * EACH));

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * A body handed to a thread that is waiting for one is run even when the pool
 * is told to stop right afterwards: it was taken in before the stop, and what
 * was taken in is run - which is what shutdown does with what is waiting in a
 * queue too.
 *
 * java makes no difference between the two: a body is handed to a waiting
 * thread or put in the queue, and either way shutdown lets it finish. Here the
 * body waits in the pool's own hand-over place for a moment, so no thread may go
 * while there is one there.
 */
TEST(ExecutorTest, ABodyHandedToAWaitingThreadIsRunEvenIfThePoolStopsAtOnce)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewCachedThreadPool(pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    // One body first, so that the pool has a thread with nothing to do.
    AutoPtr<Body> first = new Body(0);
    AutoPtr<IFuture> firstFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(first).Get(), firstFuture));
    AutoPtr<IInterface> result;
    ASSERT_EQ(NOERROR, firstFuture->Get(result));
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    AutoPtr<Body> waiting = new Body(0);
    AutoPtr<IFuture> waitingFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(waiting).Get(), waitingFuture));

    // Told to stop with the body not yet taken by the thread it was handed to.
    ASSERT_EQ(NOERROR, pool->Shutdown());

    // Waited for with a stretch of time in hand, and not for ever: if the body
    // were dropped by the stop this is answered as a time that ran out rather
    // than left hanging, which is what a test that failed here would otherwise
    // do (the pool's own threads are waited for when the pool is let go of).
    EXPECT_EQ(NOERROR, waitingFuture->Get(5000, NewMilliseconds(), result))
            << "a body taken in before the stop is run";
    EXPECT_EQ(2, Body::sRuns.load());

    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

/**
 * What it answers about being on its way out: a pool that was never told to
 * stop answers no; one told to stop with a body still running answers yes, and
 * answers no once everything is over; one stopped outright with nothing
 * running is over there and then, and answers no.
 *
 * What java answers was asked of it here (linux x64, OpenJDK 17,
 * jprobe/TPE70e.java, which is the counterpart of
 * java.util.concurrent.ThreadPoolExecutor.isTerminating()).
 */
TEST(ExecutorTest, WhatItAnswersAboutBeingOnItsWayOut)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(1, 1, 60, seconds(), queue,
            IID_IExecutorService, (IInterface**)&pool));

    Boolean terminating = true;
    Boolean terminated = true;
    EXPECT_EQ(NOERROR, pool->IsTerminating(terminating));
    EXPECT_FALSE(terminating) << "it was never told to stop";

    HeldBody::BeginAgain();
    AutoPtr<HeldBody> held = new HeldBody();
    AutoPtr<IFuture> heldFuture;
    ASSERT_EQ(NOERROR, pool->Submit(ObjectOf(held).Get(), heldFuture));
    HeldBody::WaitUntilRunning();

    terminating = true;
    EXPECT_EQ(NOERROR, pool->IsTerminating(terminating));
    EXPECT_FALSE(terminating) << "still taking work in";

    // Told to stop with the body still running: on its way out, not over.
    ASSERT_EQ(NOERROR, pool->Shutdown());
    EXPECT_EQ(NOERROR, pool->IsTerminating(terminating));
    EXPECT_TRUE(terminating) << "told to stop and a body is still running";
    EXPECT_EQ(NOERROR, pool->IsTerminated(terminated));
    EXPECT_FALSE(terminated);

    HeldBody::LetGo();
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);

    terminating = true;
    EXPECT_EQ(NOERROR, pool->IsTerminating(terminating));
    EXPECT_FALSE(terminating) << "over, and not on its way out any more";

    // Stopped outright with nothing running: over there and then.
    AutoPtr<IExecutorService> other;
    ASSERT_EQ(NOERROR, NewExecutors()->NewFixedThreadPool(1, other));
    Integer dropped = -1;
    ASSERT_EQ(NOERROR, other->ShutdownNow(&dropped));
    EXPECT_EQ(0, dropped);
    terminated = false;
    EXPECT_EQ(NOERROR, other->IsTerminated(terminated));
    EXPECT_TRUE(terminated);
    terminating = true;
    EXPECT_EQ(NOERROR, other->IsTerminating(terminating));
    EXPECT_FALSE(terminating) << "over, not on its way out";
}

/**
 * What a pool says about itself never contradicts itself while bodies are being
 * handed in and run: what java's own testPoolSizeInvariants asks of a pool that
 * is standing still, asked here while it is moving.
 *
 * Only what is true however the answers were ordered is asked, because each of
 * them is a separate question and the pool moves in between:
 *   - no more threads than it ever had, and no more than it may make;
 *   - no more threads busy than it ever had;
 *   - no more bodies counted as run than it has been handed (java's taskCount
 *     is the bodies run, the bodies being run and the bodies waiting, so it
 *     never goes below the count of what has been run).
 * "No more busy than there are threads" is not asked: a thread may be let go
 * between the two questions and make an honest pair look wrong.
 */
TEST(ExecutorTest, WhatItSaysAboutItselfNeverContradictsItself)
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(4, IID_IBlockingQueue, (IInterface**)&queue);
    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, CThreadPoolExecutor::New(2, 4, 200, NewMilliseconds(),
            queue, IID_IExecutorService, (IInterface**)&pool));
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Body::sRuns = 0;
    Body::sInside = 0;
    Body::sMostInside = 0;

    std::atomic<Boolean> enough(false);
    std::vector<std::thread> givers;
    for (Integer t = 0; t < 3; t++) {
        givers.emplace_back([&]() {
            while (!enough.load()) {
                AutoPtr<Body> body = new Body(1);
                AutoPtr<IFuture> future;
                if (FAILED(pool->Submit(body->Probe(IID_IInterface), future))) {
                    continue;
                }
                AutoPtr<IInterface> answer;
                future->Get(answer);
            }
        });
    }

    Integer samples = 0;
    for (Integer i = 0; i < 300; i++) {
        Integer core = -1;
        Integer most = -1;
        Integer size = -1;
        Integer busy = -1;
        Integer largest = -1;
        Long tasks = -1;
        Long done = -1;
        if (FAILED(face->GetCorePoolSize(core))
                || FAILED(face->GetMaximumPoolSize(most))
                || FAILED(face->GetPoolSize(size))
                || FAILED(face->GetActiveCount(busy))
                || FAILED(face->GetLargestPoolSize(largest))
                || FAILED(face->GetTaskCount(tasks))
                || FAILED(face->GetCompletedTaskCount(done))) {
            continue;
        }
        samples++;
        EXPECT_LE(0, size);
        EXPECT_LE(0, busy);
        EXPECT_LE(0, largest);
        EXPECT_LE(0, done);
        EXPECT_LE(size, largest) << "no more threads than it ever had";
        EXPECT_LE(busy, largest) << "no more threads busy than it ever had";
        EXPECT_LE(largest, most) << "no more threads than it may make";
        EXPECT_LE(core, most) << "no more kept than it may make";
        EXPECT_LE(done, tasks) << "no more run than it has been handed";
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    enough = true;
    for (std::thread& one : givers) {
        one.join();
    }
    EXPECT_LT(0, samples) << "the pool was asked something";

    EXPECT_EQ(NOERROR, pool->Shutdown());
    Boolean terminated = false;
    EXPECT_EQ(NOERROR, pool->AwaitTermination(30, seconds(), &terminated));
    EXPECT_TRUE(terminated);
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

//---- What Android's own java.util.concurrent answers --------------------------
//
// java.util.concurrent.ThreadPoolExecutor of this project's reference tree
// (Android 80's ojluni), asked in a way one thread can ask and the answer
// cannot move under it: what a pool refuses to be made with, what a fresh one
// says of itself, what the setters refuse, and what happens once it has been
// told to stop. Nothing here asks what a pool is doing at a moment (how many
// threads it has, how many bodies it has run) - those move with the wind, and
// java says of them that they are numbers to look at, not to lean on.
//
// The two answers java gives as RejectedExecutionException come out of this
// tree as IllegalStateException: there is no RejectedExecutionException here,
// and com::util::concurrent answers the refusal it does have. That is a name,
// not a behaviour, so the two are counted as one.

namespace {

class _NothingAtAll
    : public Runnable
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(_NothingAtAll, Runnable, IRunnable);

struct WhatIsAsked
{
    const char* mSpec;
    const char* mWant;
};

static const WhatIsAsked WHAT_IS_ASKED[] = {
    { "new:-1,1,0",            "!IllegalArgumentException" },
    { "new:1,0,0",             "!IllegalArgumentException" },
    { "new:2,1,0",             "!IllegalArgumentException" },
    { "new:1,1,-1",            "!IllegalArgumentException" },
    { "new:1,1,0,nullq",       "!NullPointerException" },
    { "new:2,4,7",             "made" },
    { "core",                  "2" },
    { "max",                   "4" },
    { "ka",                    "7" },
    { "ka.seconds",            "0" },
    { "poolsize",              "0" },
    { "active",                "0" },
    { "largest",               "0" },
    { "tasks",                 "0" },
    { "completed",             "0" },
    { "room",                  "2147483647" },
    { "acto",                  "false" },
    { "shutdown.asked",        "false" },
    { "terminated.asked",      "false" },
    { "setcore:-1",            "!IllegalArgumentException" },
    { "setcore:0",             "0" },
    { "setcore:3",             "3" },
    { "setcore:9",             "9" },
    { "max.after.core9",       "4" },
    { "setmax:0",              "!IllegalArgumentException" },
    { "setmax:-1",             "!IllegalArgumentException" },
    { "setmax:2",              "!IllegalArgumentException" },
    { "setmax:9",              "9" },
    { "setka:-1",              "!IllegalArgumentException" },
    { "setka:0,null",          "!NullPointerException" },
    { "setka:0",               "0" },
    { "acto.before",           "false" },
    { "acto:1.ka0",            "!IllegalArgumentException" },
    { "acto:1.ka5",            "true" },
    { "setka:0.acto",          "!IllegalArgumentException" },
    { "acto:0",                "false" },
    { "exec:null",             "!NullPointerException" },
    { "submit:null",           "!NullPointerException" },
    { "shutdown.asked2",       "false" },
    { "shutdown.now",          "no" },
    { "shutdown.asked3",       "true" },
    { "terminated.right",      "true" },
    { "exec.after.shutdown",   "!IllegalStateException" },
    { "terminated.after",      "true" },
    { "new:0,4,7",             "made" },
    { "pre.core0",             "false" },
    { "pall.core0",            "0" },
    { "new:2,4,7",             "made" },
    { "pre.1",                 "true" },
    { "pre.2",                 "true" },
    { "pre.3",                 "false" },
    { "pall",                  "0" },
    { "new:1,1,0,synch",       "made" },
    { "rm.fresh",              "false" },
    { "rm.null",               "false" },
    { "exec.synchronous",      "!IllegalStateException" },
    { "new:0,0,0",             "!IllegalArgumentException" },
    { "new:1,1,0",             "made" },
    { "core.one",              "1" },
    { "setcore:2",             "2" },
    { "setmax:0x",             "!IllegalArgumentException" },
    { "shutdown.now2",         "no" },
    { "prest.after.shutdown",  "false" },
    { "new:1,1,0,nullq2",      "!NullPointerException" },
    { "new:2,4,7",             "made" },
};

/** The name of what went wrong, in the words java uses. */
static String NameOfThat(
    /* [in] */ ECode ec)
{
    if (ec == NOERROR) {
        return String("no");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::core::E_ILLEGAL_STATE_EXCEPTION) {
        return String("!IllegalStateException");
    }
    if (ec == E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String("!") + String::Format("%08x", (int)ec);
}

static String NumberOf(
    /* [in] */ Integer value)
{
    return String::Format("%d", (int)value);
}

static String LongOf(
    /* [in] */ Long value)
{
    return String::Format("%lld", (long long)value);
}

static String TruthOf(
    /* [in] */ Boolean value)
{
    return value ? String("true") : String("false");
}

/** A pool the asks are asked of, and what it was made with. */
struct APoolToAsk
{
    AutoPtr<IExecutorService> mPool;
    AutoPtr<IThreadPoolExecutor> mFace;
    AutoPtr<IBlockingQueue> mQueue;
    AutoPtr<ITimeUnit> mMs;
    AutoPtr<IRunnable> mBody;
};

static AutoPtr<ITimeUnit> Milliseconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&unit);
    return unit;
}

/** Answers what java answers for one ask, as text. */
static String WhatItAnswers(
    /* [in] */ const char* spec,
    /* [in, out] */ APoolToAsk& state)
{
    String ask(spec);
    Integer a = 0, b = 0;
    Long c = 0;

    if (ask.StartsWith("new:")) {
        Boolean synch = ask.EndsWith(",synch");
        if (strstr(spec, "nullq") != nullptr) {
            return NameOfThat(CThreadPoolExecutor::New(1, 1, 0, state.mMs, nullptr,
                    IID_IExecutorService, (IInterface**)&state.mPool));
        }
        if (sscanf(spec, "new:%d,%d,%lld", &a, &b, &c) != 3) {
            return String("!BadSpec");
        }
        if (synch) {
            CSynchronousQueue::New(IID_IBlockingQueue, (IInterface**)&state.mQueue);
        }
        else {
            CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&state.mQueue);
        }
        ECode ec = CThreadPoolExecutor::New(a, b, c, state.mMs, state.mQueue,
                IID_IExecutorService, (IInterface**)&state.mPool);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        state.mFace = IThreadPoolExecutor::Probe(state.mPool);
        state.mBody = new _NothingAtAll();
        return String("made");
    }

    if (nullptr == state.mPool.Get() || nullptr == state.mFace.Get()) {
        return String("!NoPool");
    }
    IThreadPoolExecutor* face = state.mFace.Get();
    IExecutorService* pool = state.mPool.Get();

    if (ask.Equals("core")) {
        Integer v = -1;
        ECode ec = face->GetCorePoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("max")) {
        Integer v = -1;
        ECode ec = face->GetMaximumPoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("ka")) {
        Long v = -1;
        ECode ec = face->GetKeepAliveTime(state.mMs, v);
        return (ec == NOERROR) ? LongOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("ka.seconds")) {
        AutoPtr<ITimeUnit> unit;
        CTimeUnit::New(ITimeUnit::SECONDS, IID_ITimeUnit, (IInterface**)&unit);
        Long v = -1;
        ECode ec = face->GetKeepAliveTime(unit, v);
        return (ec == NOERROR) ? LongOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("poolsize")) {
        Integer v = -1;
        ECode ec = face->GetPoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("active")) {
        Integer v = -1;
        ECode ec = face->GetActiveCount(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("largest")) {
        Integer v = -1;
        ECode ec = face->GetLargestPoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("tasks")) {
        Long v = -1;
        ECode ec = face->GetTaskCount(v);
        return (ec == NOERROR) ? LongOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("completed")) {
        Long v = -1;
        ECode ec = face->GetCompletedTaskCount(v);
        return (ec == NOERROR) ? LongOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("room")) {
        AutoPtr<IBlockingQueue> q;
        ECode ec = face->GetQueue(q);
        if (ec != NOERROR || nullptr == q.Get()) {
            return NameOfThat((ec == NOERROR) ? como::core::E_NULL_POINTER_EXCEPTION : ec);
        }
        Integer v = -1;
        ec = q->RemainingCapacity(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("acto") || ask.Equals("acto.before")) {
        Boolean v = true;
        ECode ec = face->AllowsCoreThreadTimeOut(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("shutdown.asked") || ask.Equals("shutdown.asked2")) {
        Boolean v = true;
        ECode ec = pool->IsShutdown(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("shutdown.asked3")) {
        Boolean v = false;
        ECode ec = pool->IsShutdown(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("terminated.asked")) {
        Boolean v = true;
        ECode ec = pool->IsTerminated(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("terminated.right") || ask.Equals("terminated.after")) {
        Boolean v = false;
        ECode ec = pool->IsTerminated(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("max.after.core9")) {
        Integer v = -1;
        ECode ec = face->GetMaximumPoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.StartsWith("setcore:") || ask.StartsWith("setmax:")) {
        /**
         * java asks this one the way `p.setCorePoolSize(n); p.getCorePoolSize()`
         * does: what is answered is the number it keeps once it has been set,
         * not how the setting went.
         */
        Boolean core = ask.StartsWith("setcore:");
        if (sscanf(spec, (core ? "setcore:%d" : "setmax:%d"), &a) != 1) {
            return String("!BadSpec");
        }
        ECode ec = core ? face->SetCorePoolSize(a) : face->SetMaximumPoolSize(a);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        Integer v = -1;
        ec = core ? face->GetCorePoolSize(v) : face->GetMaximumPoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("setka:-1")) {
        return NameOfThat(face->SetKeepAliveTime(-1, state.mMs));
    }
    if (ask.Equals("setka:0.acto")) {
        return NameOfThat(face->SetKeepAliveTime(0, state.mMs));
    }
    if (ask.Equals("setka:0,null")) {
        return NameOfThat(face->SetKeepAliveTime(0, nullptr));
    }
    if (ask.Equals("setka:0")) {
        ECode ec = face->SetKeepAliveTime(0, state.mMs);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        Long v = -1;
        ec = face->GetKeepAliveTime(state.mMs, v);
        return (ec == NOERROR) ? LongOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("acto:1.ka0")) {
        return NameOfThat(face->AllowCoreThreadTimeOut(true));
    }
    if (ask.Equals("acto:1.ka5")) {
        ECode ec = face->SetKeepAliveTime(5, state.mMs);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        ec = face->AllowCoreThreadTimeOut(true);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        Boolean v = false;
        ec = face->AllowsCoreThreadTimeOut(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("acto:0")) {
        ECode ec = face->AllowCoreThreadTimeOut(false);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        Boolean v = true;
        ec = face->AllowsCoreThreadTimeOut(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("exec:null")) {
        AutoPtr<IExecutor> asExecutor = IExecutor::Probe(state.mPool);
        return NameOfThat(asExecutor->Execute(nullptr));
    }
    if (ask.Equals("submit:null")) {
        AutoPtr<IFuture> future;
        return NameOfThat(pool->Submit(nullptr, future));
    }
    if (ask.Equals("shutdown.now")) {
        return NameOfThat(pool->Shutdown());
    }
    if (ask.Equals("exec.after.shutdown")) {
        AutoPtr<IExecutor> asExecutor = IExecutor::Probe(state.mPool);
        AutoPtr<IInterface> body =
                (state.mBody == nullptr) ? AutoPtr<IInterface>() : ObjectOf(state.mBody);
        return NameOfThat(asExecutor->Execute(body.Get()));
    }
    if (ask.Equals("exec.synchronous")) {
        /**
         * java asks this one twice: the first body finds a thread that can be
         * made for it, the second finds the queue with no room and no thread
         * left to make.
         */
        AutoPtr<IExecutor> asExecutor = IExecutor::Probe(state.mPool);
        AutoPtr<IInterface> body = ObjectOf(state.mBody);
        if (nullptr == body.Get()) {
            return String("!NoBody");
        }
        ECode ec = asExecutor->Execute(body.Get());
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        return NameOfThat(asExecutor->Execute(body.Get()));
    }
    if (ask.Equals("terminated.after")) {
        Boolean v = false;
        ECode ec = pool->AwaitTermination(5, state.mMs, &v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("pre.core0") || ask.Equals("pre.1") || ask.Equals("pre.2") ||
        ask.Equals("pre.3")) {
        Boolean started = false;
        ECode ec = face->PrestartCoreThread(&started);
        return (ec == NOERROR) ? TruthOf(started) : NameOfThat(ec);
    }
    if (ask.Equals("pall.core0") || ask.Equals("pall")) {
        Integer started = -1;
        ECode ec = face->PrestartAllCoreThreads(&started);
        return (ec == NOERROR) ? NumberOf(started) : NameOfThat(ec);
    }
    if (ask.Equals("new:0,0,0") || ask.Equals("new:1,1,0")) {
        AutoPtr<IBlockingQueue> queue;
        CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
        Integer core = (strcmp(spec, "new:1,1,0") == 0) ? 1 : 0;
        Integer most = (strcmp(spec, "new:1,1,0") == 0) ? 1 : 0;
        AutoPtr<IExecutorService> fresh;
        ECode ec = CThreadPoolExecutor::New(core, most, 0, state.mMs, queue,
                IID_IExecutorService, (IInterface**)&fresh);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        state.mPool = fresh;
        state.mFace = IThreadPoolExecutor::Probe(state.mPool);
        state.mBody = new _NothingAtAll();
        return String("made");
    }
    if (ask.Equals("core.one")) {
        Integer v = -1;
        ECode ec = face->GetCorePoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("setmax:0x")) {
        return NameOfThat(face->SetMaximumPoolSize(0));
    }
    if (ask.Equals("shutdown.now2")) {
        return NameOfThat(pool->Shutdown());
    }
    if (ask.Equals("prest.after.shutdown")) {
        Boolean started = true;
        ECode ec = face->PrestartCoreThread(&started);
        return (ec == NOERROR) ? TruthOf(started) : NameOfThat(ec);
    }
    if (ask.Equals("new:1,1,0,nullq2")) {
        AutoPtr<IExecutorService> fresh;
        ECode ec = CThreadPoolExecutor::New(1, 1, 0, state.mMs, nullptr,
                IID_IExecutorService, (IInterface**)&fresh);
        if (ec == NOERROR) {
            state.mPool = fresh;
            state.mFace = IThreadPoolExecutor::Probe(state.mPool);
        }
        return NameOfThat(ec);
    }
    if (ask.Equals("rm.fresh") || ask.Equals("rm.null")) {
        Boolean removed = true;
        AutoPtr<IInterface> body;
        if (ask.Equals("rm.fresh")) {
            AutoPtr<IRunnable> one = new _NothingAtAll();
            body = ObjectOf(one);
        }
        ECode ec = face->Remove(body.Get(), &removed);
        return (ec == NOERROR) ? TruthOf(removed) : NameOfThat(ec);
    }
    return String("!UnknownAsk");
}

} // namespace

TEST(ExecutorTest, WhatJavaAnswersForEachSeriesOfAsks)
{
    APoolToAsk state;
    state.mMs = Milliseconds();
    ASSERT_NE(nullptr, state.mMs.Get());

    for (size_t i = 0; i < sizeof(WHAT_IS_ASKED) / sizeof(WHAT_IS_ASKED[0]); i++) {
        String got = WhatItAnswers(WHAT_IS_ASKED[i].mSpec, state);
        EXPECT_STREQ(WHAT_IS_ASKED[i].mWant, got.string())
                << "asked: " << WHAT_IS_ASKED[i].mSpec;
    }

    if (state.mPool != nullptr) {
        state.mPool->ShutdownNow(nullptr);
    }
}

//---- What Android's own Executors answers for the pools it makes -------------
//
// The same truth machine as above (Android 80's java.util.concurrent), asked of
// the three pools Executors makes and of a pool made by hand with the numbers
// the first of them is made of.
//
// One part of this API cannot be asked at all: java's newSingleThreadExecutor
// hands back a wrapper (DelegatedExecutorService), not the ThreadPoolExecutor
// inside it, so none of the numbers a pool says of itself can be asked of it.
// Only what ExecutorService answers is asked of that one. This tree hands back
// the pool itself, which is why the single-thread pool is asked of separately
// below - that is a difference in what is handed back, not in what it does.

namespace {

struct WhatAFactoryIsAsked
{
    const char* mSpec;
    const char* mWant;
};

static const WhatAFactoryIsAsked WHAT_A_FACTORY_IS_ASKED[] = {
    { "fixed:0",        "!IllegalArgumentException" },
    { "fixed:-1",       "!IllegalArgumentException" },
    { "fixed:-5",       "!IllegalArgumentException" },
    { "fixed:1",        "made" },
    { "fixed1.core",    "1" },
    { "fixed1.max",     "1" },
    { "fixed1.ka.ms",   "0" },
    { "fixed1.ka.sec",  "0" },
    { "fixed1.room",    "2147483647" },
    { "fixed1.acto",    "false" },
    { "fixed1.poolsize", "0" },
    { "fixed1.tasks",   "0" },
    { "fixed:2",        "made" },
    { "fixed2.core",    "2" },
    { "fixed2.max",     "2" },
    { "fixed2.ka.ms",   "0" },
    { "fixed2.ka.sec",  "0" },
    { "fixed2.room",    "2147483647" },
    { "fixed2.acto",    "false" },
    { "fixed2.poolsize", "0" },
    { "fixed2.tasks",   "0" },
    { "fixed:7",        "made" },
    { "fixed7.core",    "7" },
    { "fixed7.max",     "7" },
    { "fixed7.ka.ms",   "0" },
    { "fixed7.ka.sec",  "0" },
    { "fixed7.room",    "2147483647" },
    { "fixed7.acto",    "false" },
    { "fixed7.poolsize", "0" },
    { "fixed7.tasks",   "0" },
    { "cached",         "made" },
    { "cached.core",    "0" },
    { "cached.max",     "2147483647" },
    { "cached.ka.ms",   "60000" },
    { "cached.ka.sec",  "60" },
    { "cached.room",    "0" },
    { "cached.acto",    "false" },
    { "cached.poolsize", "0" },
    { "cached.tasks",   "0" },
    { "single",         "made" },
    { "single.shutdown", "false" },
    { "single.terminated", "false" },
    { "single.exec-null", "!NullPointerException" },
    { "single.shutdown2", "no" },
    { "hand2",          "made" },
    { "hand2.core",     "2" },
    { "hand2.max",      "2" },
    { "hand2.ka.ms",    "0" },
    { "hand2.ka.sec",   "0" },
    { "hand2.room",     "2147483647" },
    { "hand2.acto",     "false" },
    { "hand2.poolsize", "0" },
    { "hand2.tasks",    "0" },
};

/** Answers what java answers for one ask about a pool a factory makes. */
static String WhatAFactoryAnswersFor(
    /* [in] */ const char* spec,
    /* [in] */ AutoPtr<Class>& makers,
    /* [in, out] */ AutoPtr<IExecutorService>& pool,
    /* [in, out] */ AutoPtr<IThreadPoolExecutor>& face)
{
    String ask(spec);
    Integer n = 0;

    if (ask.StartsWith("fixed:")) {
        if (sscanf(spec, "fixed:%d", &n) != 1) {
            return String("!BadSpec");
        }
        AutoPtr<IExecutorService> made;
        ECode ec = makers->NewFixedThreadPool(n, made);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        pool = made;
        face = IThreadPoolExecutor::Probe(pool);
        return String("made");
    }
    if (ask.Equals("cached")) {
        AutoPtr<IExecutorService> made;
        ECode ec = makers->NewCachedThreadPool(made);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        pool = made;
        face = IThreadPoolExecutor::Probe(pool);
        return String("made");
    }
    if (ask.Equals("single")) {
        AutoPtr<IExecutorService> made;
        ECode ec = makers->NewSingleThreadExecutor(made);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        pool = made;
        face = IThreadPoolExecutor::Probe(pool);
        return String("made");
    }
    if (ask.Equals("hand2")) {
        AutoPtr<IBlockingQueue> queue;
        CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
        AutoPtr<ITimeUnit> ms = Milliseconds();
        AutoPtr<IExecutorService> made;
        ECode ec = CThreadPoolExecutor::New(2, 2, 0, ms, queue,
                IID_IExecutorService, (IInterface**)&made);
        if (ec != NOERROR) {
            return NameOfThat(ec);
        }
        pool = made;
        face = IThreadPoolExecutor::Probe(pool);
        return String("made");
    }
    if (nullptr == pool.Get()) {
        return String("!NoPool");
    }
    if (ask.Equals("single.shutdown") || ask.Equals("single.terminated")) {
        Boolean v = !ask.EndsWith("shutdown");
        ECode ec = ask.EndsWith("shutdown")
                ? pool->IsShutdown(v) : pool->IsTerminated(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.Equals("single.exec-null")) {
        AutoPtr<IExecutor> asExecutor = IExecutor::Probe(pool);
        return NameOfThat(asExecutor->Execute(nullptr));
    }
    if (ask.Equals("single.shutdown2")) {
        return NameOfThat(pool->ShutdownNow(nullptr));
    }
    if (nullptr == face.Get()) {
        return String("!NoFace");
    }
    if (ask.EndsWith(".core")) {
        Integer v = -1;
        ECode ec = face->GetCorePoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.EndsWith(".max")) {
        Integer v = -1;
        ECode ec = face->GetMaximumPoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.EndsWith(".ka.ms")) {
        Long v = -1;
        ECode ec = face->GetKeepAliveTime(Milliseconds(), v);
        return (ec == NOERROR) ? LongOf(v) : NameOfThat(ec);
    }
    if (ask.EndsWith(".ka.sec")) {
        AutoPtr<ITimeUnit> unit;
        CTimeUnit::New(ITimeUnit::SECONDS, IID_ITimeUnit, (IInterface**)&unit);
        Long v = -1;
        ECode ec = face->GetKeepAliveTime(unit, v);
        return (ec == NOERROR) ? LongOf(v) : NameOfThat(ec);
    }
    if (ask.EndsWith(".room")) {
        AutoPtr<IBlockingQueue> q;
        ECode ec = face->GetQueue(q);
        if (ec != NOERROR || nullptr == q.Get()) {
            return NameOfThat((ec == NOERROR) ? como::core::E_NULL_POINTER_EXCEPTION : ec);
        }
        Integer v = -1;
        ec = q->RemainingCapacity(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.EndsWith(".acto")) {
        Boolean v = true;
        ECode ec = face->AllowsCoreThreadTimeOut(v);
        return (ec == NOERROR) ? TruthOf(v) : NameOfThat(ec);
    }
    if (ask.EndsWith(".poolsize")) {
        Integer v = -1;
        ECode ec = face->GetPoolSize(v);
        return (ec == NOERROR) ? NumberOf(v) : NameOfThat(ec);
    }
    if (ask.EndsWith(".tasks")) {
        Long v = -1;
        ECode ec = face->GetTaskCount(v);
        return (ec == NOERROR) ? LongOf(v) : NameOfThat(ec);
    }
    return String("!UnknownAsk");
}

} // namespace

TEST(ExecutorTest, WhatJavaAnswersForEachPoolAFactoryMakes)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());

    AutoPtr<IExecutorService> pool;
    AutoPtr<IThreadPoolExecutor> face;

    for (size_t i = 0;
         i < sizeof(WHAT_A_FACTORY_IS_ASKED) / sizeof(WHAT_A_FACTORY_IS_ASKED[0]); i++) {
        String got = WhatAFactoryAnswersFor(WHAT_A_FACTORY_IS_ASKED[i].mSpec,
                makers, pool, face);
        EXPECT_STREQ(WHAT_A_FACTORY_IS_ASKED[i].mWant, got.string())
                << "asked: " << WHAT_A_FACTORY_IS_ASKED[i].mSpec;
    }

    if (pool != nullptr) {
        pool->ShutdownNow(nullptr);
    }
}

/**
 * What this tree hands back where java hands back a wrapper: the single-thread
 * factory's pool can be asked the same numbers as any other, and they are the
 * ones java would have hidden inside the wrapper. java cannot be asked this, so
 * there is no line in the table above for it - this case is the record of it.
 */
TEST(ExecutorTest, TheSingleThreadPoolSaysWhatItIsMadeOf)
{
    AutoPtr<Class> makers = NewExecutors();
    ASSERT_NE(nullptr, makers.Get());

    AutoPtr<IExecutorService> pool;
    ASSERT_EQ(NOERROR, makers->NewSingleThreadExecutor(pool));
    ASSERT_NE(nullptr, pool.Get());

    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    ASSERT_NE(nullptr, face.Get());

    Integer core = -1;
    Integer most = -1;
    EXPECT_EQ(NOERROR, face->GetCorePoolSize(core));
    EXPECT_EQ(NOERROR, face->GetMaximumPoolSize(most));
    EXPECT_EQ(1, core);
    EXPECT_EQ(1, most);

    Long kept = -1;
    EXPECT_EQ(NOERROR, face->GetKeepAliveTime(Milliseconds(), kept));
    EXPECT_EQ(0, kept);

    AutoPtr<IBlockingQueue> queue;
    EXPECT_EQ(NOERROR, face->GetQueue(queue));
    ASSERT_NE(nullptr, queue.Get());
    Integer room = -1;
    EXPECT_EQ(NOERROR, queue->RemainingCapacity(room));
    EXPECT_EQ(2147483647, room);

    pool->ShutdownNow(nullptr);
}
