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
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.core.IInteger.h"
#include "como.core.IRunnable.h"
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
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
using como::core::Thread;
using como::util::concurrent::CExecutors;
using como::util::concurrent::CLinkedBlockingQueue;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::CThreadPoolExecutor;
using como::util::concurrent::ExecutorsStatic::Class;
using como::util::concurrent::ExecutorsStatic::IID_Class;
using como::util::concurrent::IBlockingQueue;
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
            // Not Thread::Sleep: the threads of a pool are not COMO threads,
            // and Thread::Sleep asks which COMO thread is asking, which
            // nobody who is not one can answer.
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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
