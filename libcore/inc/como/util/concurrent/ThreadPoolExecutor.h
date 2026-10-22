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
#include "como.util.concurrent.IRejectedExecutionHandler.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.IThreadPoolExecutor.h"
#include "como.util.concurrent.ExecutorsStatic.Class.h"

#include "como/core/SyncObject.h"
#include "como/core/Thread.h"
#include "como.core.IRunnable.h"
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

using como::core::IRunnable;
using como::core::IThread;
using como::core::Thread;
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
     *
     * Answered through ran as to whether the body was run: a body that was
     * stopped before its turn came is not, and is not counted as one the pool
     * has run.
     */
    ECode Run(
        /* [out] */ Boolean* ran = nullptr);

    /**
     * Stops the body without running it, and wakes everyone waiting for it.
     * Answered as to whether this call is the one that stopped it.
     */
    Boolean Stop();

    /**
     * Answers whether this one stands for body: whether the body that would be
     * run is that one.
     */
    Boolean IsFor(
        /* [in] */ IRunnable* body);

    /**
     * Says which thread is running the body right now, so that a stop that may
     * interrupt finds it. Set and cleared by the pool's threads; nothing else
     * has any business saying it.
     */
    void SetRunner(
        /* [in] */ IThread* runner);

    /**
     * Answers whether this one was stopped before its body was run.
     */
    Boolean WasCancelled();

private:
    ECode WaitForIt(
        /* [in] */ Boolean timed,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& over);

private:
    std::mutex mMutex;
    std::condition_variable_any mOver;

    /**
     * The thread running the body, when one is, kept so that it may be
     * interrupted; held so that it cannot be let go of while it is being
     * interrupted.
     */
    AutoPtr<IThread> mRunner;

    AutoPtr<IRunnable> mTask;
    Boolean mCancelled;
    Boolean mDone;
    // Set when its turn comes, before the body is called: until the
    // body has come back it is being run, which is not a moment at
    // which it can be stopped.
    Boolean mBegun;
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
    , public IThreadPoolExecutor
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

    //---- IThreadPoolExecutor ---------------------------------------------

    ECode GetCorePoolSize(
        /* [out] */ Integer& size) override;

    ECode SetCorePoolSize(
        /* [in] */ Integer size) override;

    ECode GetMaximumPoolSize(
        /* [out] */ Integer& size) override;

    ECode SetMaximumPoolSize(
        /* [in] */ Integer size) override;

    ECode GetKeepAliveTime(
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Long& time) override;

    ECode SetKeepAliveTime(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit) override;

    ECode GetPoolSize(
        /* [out] */ Integer& size) override;

    ECode GetActiveCount(
        /* [out] */ Integer& count) override;

    ECode GetLargestPoolSize(
        /* [out] */ Integer& size) override;

    ECode GetTaskCount(
        /* [out] */ Long& count) override;

    ECode GetCompletedTaskCount(
        /* [out] */ Long& count) override;

    ECode GetQueue(
        /* [out] */ AutoPtr<IBlockingQueue>& queue) override;

    ECode PrestartCoreThread(
        /* [out] */ Boolean* started = nullptr) override;

    ECode PrestartAllCoreThreads(
        /* [out] */ Integer* started = nullptr) override;

    ECode AllowsCoreThreadTimeOut(
        /* [out] */ Boolean& allowed) override;

    ECode AllowCoreThreadTimeOut(
        /* [in] */ Boolean allowed) override;

    ECode Remove(
        /* [in] */ IInterface* task,
        /* [out] */ Boolean* removed = nullptr) override;

    ECode Purge() override;

    ECode GetRejectedExecutionHandler(
        /* [out] */ AutoPtr<IRejectedExecutionHandler>& handler) override;

    ECode SetRejectedExecutionHandler(
        /* [in] */ IRejectedExecutionHandler* handler) override;

private:
    /**
     * One thread of the pool.
     *
     * A thread of this runtime, not a std::thread: only a thread of this
     * runtime can be interrupted, and being able to interrupt is the whole of
     * what java's shutdownNow() and a future's cancel(true) mean. A std::thread
     * has no NativeThread behind it, so asking whether it has been interrupted
     * is answered no for ever (see Thread::Interrupted()) and nobody holds
     * anything to interrupt it by.
     */
    class PoolThread : public Thread
    {
    public:
        PoolThread(
            /* [in] */ ThreadPoolExecutor* pool,
            /* [in] */ AutoPtr<IInterface> firstTask);

        ECode Run() override;

        /**
         * Whether it is running a body right now, which is what tells a thread
         * that is waiting for one from a thread that has work in hand: only the
         * ones waiting are woken by a plain end to taking work in, see
         * Shutdown().
         *
         * Guarded by the pool's mutex.
         */
        Boolean mRunning;

    private:
        ThreadPoolExecutor* mPool;
        AutoPtr<IInterface> mFirstTask;
    };

    /**
     * The body of a thread of the pool: takes what is waiting and runs it,
     * until it is told to stop and there is nothing left, or until it has
     * had nothing to do for longer than it is kept and there are more
     * threads than the pool keeps.
     *
     * mine is where this thread's own std::thread stands, given to it so that
     * it may hand it over when it goes: a thread nobody is ever going to wait
     * for keeps its place - and the room it was given - in this process.
     */
    void Work(
        /* [in] */ PoolThread* asThread,
        /* [in] */ std::thread* asPlain,
        /* [in] */ AutoPtr<IInterface> firstTask);

    /**
     * Makes another thread, when there is room for one and no thread is
     * sitting idle. The mutex is held by the caller.
     */
    void MakeAThread(
        /* [in] */ AutoPtr<IInterface> firstTask);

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

    /**
     * Answers whether there is work waiting that no thread is running: the
     * queue is not empty. The mutex is held by the caller.
     */
    Boolean WorkIsWaiting();

    /**
     * Hands the body to what this one was made to hand a body it cannot take
     * in to, and answers what that one answers.
     */
    ECode Reject(
        /* [in] */ IRunnable* body,
        /* [in] */ FutureTask* task);

    /**
     * Takes out of the queue every body that was stopped before it was run,
     * and answers how many that was. The mutex is held by the caller.
     */
    Integer TakeOutWhatWasStopped();

    /**
     * Hands over the std::thread of a thread that is on its way out, so that
     * somebody sees it home. Called by the thread itself, with the mutex
     * held.
     */
    void LetGoOf(
        /* [in] */ PoolThread* asThread,
        /* [in] */ std::thread* asPlain);

    /**
     * Waits for the threads that have said they are going, and lets go of what
     * they handed over. The mutex is held by the caller.
     */
    void SeeHomeThoseThatHaveGone();


private:
    std::mutex mMutex;
    std::condition_variable_any mWork;
    std::condition_variable_any mFinished;

    /**
     * A deque rather than a vector: a thread is given the address of its own
     * place in it, and a vector would move that place out from under it when
     * it grew.
     */
    std::deque<AutoPtr<IThread>> mThreads;

    /**
     * The threads of a pool that was made by a thread that is not one of this
     * runtime's, which cannot make one of its own: making a thread takes a
     * group, and taking a group takes a monitor, and a thread this library has
     * never been told about is kept out of monitors (see
     * NativeMonitor::MonitorEnter). Such a pool runs its work on threads of
     * std::thread, and cannot interrupt what they run - there is nothing to
     * interrupt them by. A pool made by one of this runtime's threads, which is
     * what a service or a test main is, is all PoolThread.
     */
    std::deque<std::unique_ptr<std::thread>> mPlainThreads;

    /**
     * What the threads that have gone handed over, so that somebody may see
     * them home. Waited for by whoever makes a thread next, and by this one
     * when it is let go of.
     */
    std::vector<AutoPtr<IThread>> mGone;
    std::vector<std::thread> mGonePlain;

    Integer mCorePoolSize;
    Integer mMaximumPoolSize;
    Long mKeepAliveNanos;
    AutoPtr<IBlockingQueue> mWorkQueue;

    Integer mThreadCount;
    Integer mBusyCount;
    Boolean mShutdown;

    /**
     * What is kept about how it has gone, none of which is begun again by a
     * change of size or by being told to stop: the most threads it has ever
     * had at once, and how many bodies it has run.
     */
    Integer mLargestPoolSize;
    Long mCompletedTasks;

    /**
     * Whether the threads it keeps may be let go too, when they have had
     * nothing to do for as long as a thread is kept.
     */
    Boolean mAllowCoreThreadTimeOut;

    /**
     * What it does with a body it cannot take in. Never nothing: one that
     * refuses is what it is made with.
     */
    AutoPtr<IRejectedExecutionHandler> mHandler;
};

/**
 * What a pool does with a body it cannot take in: lets the one that handed it
 * in know, which is what a pool does unless it is told otherwise. The
 * counterpart of java.util.concurrent.ThreadPoolExecutor.AbortPolicy.
 */
class COM_PUBLIC AbortPolicy
    : public SyncObject
    , public IRejectedExecutionHandler
{
public:
    COMO_INTERFACE_DECL();

    ECode RejectedExecution(
        /* [in] */ IRunnable* task,
        /* [in] */ IThreadPoolExecutor* pool) override;
};

/**
 * What a pool does with a body it cannot take in: runs it there and then, on
 * the thread that handed it in, which is what slows the handing in of work
 * down to the pace the pool can keep up with. The counterpart of
 * java.util.concurrent.ThreadPoolExecutor.CallerRunsPolicy.
 */
class COM_PUBLIC CallerRunsPolicy
    : public SyncObject
    , public IRejectedExecutionHandler
{
public:
    COMO_INTERFACE_DECL();

    ECode RejectedExecution(
        /* [in] */ IRunnable* task,
        /* [in] */ IThreadPoolExecutor* pool) override;
};

/**
 * What a pool does with a body it cannot take in: nothing at all, and the one
 * that handed it in is answered as though it had been taken in. The
 * counterpart of java.util.concurrent.ThreadPoolExecutor.DiscardPolicy.
 */
class COM_PUBLIC DiscardPolicy
    : public SyncObject
    , public IRejectedExecutionHandler
{
public:
    COMO_INTERFACE_DECL();

    ECode RejectedExecution(
        /* [in] */ IRunnable* task,
        /* [in] */ IThreadPoolExecutor* pool) override;
};

/**
 * What a pool does with a body it cannot take in: drops the body that has
 * waited longest and takes the new one in its place. The counterpart of
 * java.util.concurrent.ThreadPoolExecutor.DiscardOldestPolicy.
 */
class COM_PUBLIC DiscardOldestPolicy
    : public SyncObject
    , public IRejectedExecutionHandler
{
public:
    COMO_INTERFACE_DECL();

    ECode RejectedExecution(
        /* [in] */ IRunnable* task,
        /* [in] */ IThreadPoolExecutor* pool) override;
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
        /* [in] */ AutoPtr<IBlockingQueue> queue,
        /* [out] */ AutoPtr<IExecutorService>& executor);

private:
    /**
     * The queue the pools that wait for room are made with: one with no end, so
     * that what is handed in beyond what the threads can take at once waits
     * instead of being refused. The cached pool is not one of them - it is made
     * with a queue that holds nothing, see NewCachedThreadPool().
     */
    AutoPtr<IBlockingQueue> NewQueue();
};

}
}
}

#endif // __COMO_UTIL_CONCURRENT_THREADPOOLEXECUTOR_H__
