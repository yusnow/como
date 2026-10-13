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
#ifndef __COMO_UTIL_CONCURRENT_THREADPOOLEXECUTOR_H__
#define __COMO_UTIL_CONCURRENT_THREADPOOLEXECUTOR_H__

#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.IExecutor.h"
#include "como.util.concurrent.IExecutorService.h"
#include "como.util.concurrent.IFuture.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.ExecutorsStatic.Class.h"

#include "como/core/SyncObject.h"
#include "como.core.IRunnable.h"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

using como::core::IRunnable;
using como::core::SyncObject;
using como::util::concurrent::ExecutorsStatic::Class;

namespace como {
namespace util {
namespace concurrent {

/**
 * The answer to a body handed to a pool: what the one that handed it in
 * holds while the body is run, and asks when it wants to know.
 *
 * What Get answers is nothing, and what it returns is how the body went:
 * java.util.concurrent.Future.get answers the value a Callable computed, and
 * a Runnable computes none, so submitting a Runnable - which is all this
 * library can take, there being no Callable - is answered by a future whose
 * get answers null and carries the outcome. That is what java does too.
 */
class COM_PUBLIC FutureTask
    : public SyncObject
    , public IFuture
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IRunnable* task);

    //---- IFuture ---------------------------------------------------------

    ECode Cancel(
        /* [in] */ Boolean mayInterruptIfRunning,
        /* [out] */ Boolean* cancelled = nullptr) override;

    ECode IsCancelled(
        /* [out] */ Boolean& cancelled) override;

    ECode IsDone(
        /* [out] */ Boolean& done) override;

    ECode Get(
        /* [out] */ AutoPtr<IInterface>& result) override;

    ECode Get(
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ AutoPtr<IInterface>& result) override;

    //---- What the pool does with it --------------------------------------

    /**
     * Runs the body, and wakes everyone waiting for it. Called by the pool,
     * and once only: a body that was stopped is not run.
     */
    ECode Run();

    /**
     * Stops the body without running it, and wakes everyone waiting for it.
     * Answered as to whether this call is the one that stopped it.
     */
    Boolean Stop();

private:
    ECode WaitForIt(
        /* [in] */ Boolean timed,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& over);

private:
    std::mutex mMutex;
    std::condition_variable_any mOver;

    AutoPtr<IRunnable> mTask;
    Boolean mCancelled;
    Boolean mDone;
    ECode mOutcome;
};

/**
 * A pool of threads that runs what is handed to it, the counterpart of
 * java.util.concurrent.ThreadPoolExecutor.
 *
 * It keeps corePoolSize threads and may make up to maximumPoolSize of them;
 * what is handed in beyond what the threads can take at once waits in the
 * queue it was made with, and a thread that has had nothing to do for
 * keepAliveTime is let go when there are more threads than it keeps.
 *
 * Its life goes one way: taking work in, then being told to stop, then being
 * over. Being told to stop is not being over - what was handed in before is
 * still run - and nothing new is taken in after. ShutdownNow is the one that
 * does not run what was still waiting.
 *
 * The threads are made by the pool itself, not by whoever hands work in: the
 * call that hands a body in answers as soon as the body is in the queue.
 */
class COM_PUBLIC ThreadPoolExecutor
    : public SyncObject
    , public IExecutor
    , public IExecutorService
{
public:
    COMO_INTERFACE_DECL();

    ~ThreadPoolExecutor();

    ECode Constructor(
        /* [in] */ Integer corePoolSize,
        /* [in] */ Integer maximumPoolSize,
        /* [in] */ Long keepAliveTime,
        /* [in] */ ITimeUnit* unit,
        /* [in] */ IBlockingQueue* workQueue);

    //---- IExecutor -------------------------------------------------------

    ECode Execute(
        /* [in] */ IInterface* command) override;

    //---- IExecutorService ------------------------------------------------

    ECode Shutdown() override;

    ECode ShutdownNow(
        /* [out] */ Integer* number = nullptr) override;

    ECode IsShutdown(
        /* [out] */ Boolean& shutdown) override;

    ECode IsTerminated(
        /* [out] */ Boolean& terminated) override;

    ECode AwaitTermination(
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* terminated = nullptr) override;

    ECode Submit(
        /* [in] */ IInterface* task,
        /* [out] */ AutoPtr<IFuture>& future) override;

private:
    /**
     * The body of a thread of the pool: takes what is waiting and runs it,
     * until it is told to stop and there is nothing left, or until it has
     * had nothing to do for longer than it is kept and there are more
     * threads than the pool keeps.
     */
    void Work();

    /**
     * Makes another thread, when there is room for one and no thread is
     * sitting idle. The mutex is held by the caller.
     */
    void MakeAThread();

    /**
     * Whether everything is over: told to stop, nothing waiting, no thread
     * running. The mutex is held by the caller.
     */
    Boolean AllOver();

    /**
     * Puts the body in the queue it was made with, and answers whether it
     * went in - a queue that has no room for it says so rather than waiting,
     * and what that means is looked at by the caller.
     */
    Boolean QueueIt(
        /* [in] */ FutureTask* task);

private:
    std::mutex mMutex;
    std::condition_variable_any mWork;
    std::condition_variable_any mFinished;

    std::vector<std::thread> mThreads;

    Integer mCorePoolSize;
    Integer mMaximumPoolSize;
    Long mKeepAliveNanos;
    AutoPtr<IBlockingQueue> mWorkQueue;

    Integer mThreadCount;
    Integer mBusyCount;
    Boolean mShutdown;
};

/**
 * The ways of making an executor, the counterpart of the factory methods of
 * java.util.concurrent.Executors. What java declares static on Executors is
 * declared here on the interface COMO sets aside for the purpose, which
 * coclass CExecutors serves.
 */
class COM_PUBLIC Executors
    : public SyncObject
    , public ExecutorsStatic::Class
{
public:
    COMO_INTERFACE_DECL();

    ECode NewFixedThreadPool(
        /* [in] */ Integer nThreads,
        /* [out] */ AutoPtr<IExecutorService>& executor) override;

    ECode NewSingleThreadExecutor(
        /* [out] */ AutoPtr<IExecutorService>& executor) override;

    ECode NewCachedThreadPool(
        /* [out] */ AutoPtr<IExecutorService>& executor) override;

private:
    ECode NewPool(
        /* [in] */ Integer corePoolSize,
        /* [in] */ Integer maximumPoolSize,
        /* [in] */ Long keepAliveTime,
        /* [out] */ AutoPtr<IExecutorService>& executor);

private:
    /**
     * The queue each pool made here is given: one with no end, so that what
     * is handed in beyond what the threads can take at once waits instead of
     * being refused, which is what all three of these pools hold.
     */
    AutoPtr<IBlockingQueue> NewQueue();
};

}
}
}

#endif // __COMO_UTIL_CONCURRENT_THREADPOOLEXECUTOR_H__
