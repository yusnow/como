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
#include "como/util/concurrent/ThreadPoolExecutor.h"

#include "como/core/Thread.h"
#include "como/util/CArrayList.h"
#include "como/util/concurrent/CTimeUnit.h"
#include "como/util/concurrent/CLinkedBlockingQueue.h"
#include "como/util/concurrent/CThreadPoolExecutor.h"

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;
using como::util::CArrayList;
using como::util::IList;

namespace como {
namespace util {
namespace concurrent {

//=========================================================================
// FutureTask
//=========================================================================

COMO_INTERFACE_IMPL_1(FutureTask, SyncObject, IFuture);

ECode FutureTask::Constructor(
    /* [in] */ IRunnable* task)
{
    if (nullptr == task) {
        return E_NULL_POINTER_EXCEPTION;
    }
    mTask = task;
    mCancelled = false;
    mDone = false;
    mOutcome = NOERROR;
    return NOERROR;
}

ECode FutureTask::Cancel(
    /* [in] */ Boolean mayInterruptIfRunning,
    /* [out] */ Boolean* cancelled)
{
    Boolean stopped = Stop();
    if (nullptr != cancelled) {
        *cancelled = stopped;
    }
    return NOERROR;
}

ECode FutureTask::IsCancelled(
    /* [out] */ Boolean& cancelled)
{
    std::unique_lock<std::mutex> guard(mMutex);
    cancelled = mCancelled;
    return NOERROR;
}

ECode FutureTask::IsDone(
    /* [out] */ Boolean& done)
{
    std::unique_lock<std::mutex> guard(mMutex);
    done = mDone;
    return NOERROR;
}

ECode FutureTask::Get(
    /* [out] */ AutoPtr<IInterface>& result)
{
    Boolean over = false;
    FAIL_RETURN(WaitForIt(false, -1, over));

    std::unique_lock<std::mutex> guard(mMutex);
    if (mCancelled) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    // A runnable answers nothing of its own, so what is taken out of a future
    // of one is nothing: what the body answered is in the ECode.
    result = nullptr;
    return mOutcome;
}

ECode FutureTask::Get(
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ AutoPtr<IInterface>& result)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(timeout, nanos));

    // A time that is not positive is no error and no wait: it is asked once,
    // there and then.
    Boolean over = false;
    FAIL_RETURN(WaitForIt(nanos > 0, nanos > 0 ? nanos : 0, over));

    std::unique_lock<std::mutex> guard(mMutex);
    if (!mDone) {
        return E_TIMEOUT_EXCEPTION;
    }
    if (mCancelled) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    result = nullptr;
    return mOutcome;
}

ECode FutureTask::WaitForIt(
    /* [in] */ Boolean timed,
    /* [in] */ Long nanos,
    /* [out] */ Boolean& over)
{
    std::unique_lock<std::mutex> guard(mMutex);

    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    while (!mDone) {
        if (timed) {
            if (std::cv_status::timeout == mOver.wait_until(guard, deadline)) {
                break;
            }
        }
        else {
            mOver.wait(guard);
        }
    }

    over = mDone;
    return NOERROR;
}

ECode FutureTask::Run()
{
    {
        std::unique_lock<std::mutex> guard(mMutex);
        if (mCancelled || mDone) {
            return NOERROR;
        }
    }

    ECode outcome = mTask->Run();

    {
        std::unique_lock<std::mutex> guard(mMutex);
        mOutcome = outcome;
        mDone = true;
    }
    mOver.notify_all();
    return outcome;
}

Boolean FutureTask::Stop()
{
    {
        std::unique_lock<std::mutex> guard(mMutex);
        if (mDone) {
            return false;
        }
        mCancelled = true;
        mDone = true;
    }
    mOver.notify_all();
    return true;
}

//=========================================================================
// ThreadPoolExecutor
//=========================================================================

COMO_INTERFACE_IMPL_2(ThreadPoolExecutor, SyncObject, IExecutor, IExecutorService);

ThreadPoolExecutor::~ThreadPoolExecutor()
{
    // Nothing is left running when the pool itself is let go of: whatever was
    // still waiting is not run, and the threads are seen home. This is also
    // asked of a pool that was never made - one whose constructor was handed
    // something it refuses - and such a one has no queue to empty.
    if (nullptr != mWorkQueue) {
        Integer dropped = 0;
        ShutdownNow(&dropped);
    }
    else {
        std::unique_lock<std::mutex> guard(mMutex);
        mShutdown = true;
    }
    mWork.notify_all();
    for (std::thread& thread : mThreads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

ECode ThreadPoolExecutor::Constructor(
    /* [in] */ Integer corePoolSize,
    /* [in] */ Integer maximumPoolSize,
    /* [in] */ Long keepAliveTime,
    /* [in] */ ITimeUnit* unit,
    /* [in] */ IBlockingQueue* workQueue)
{
    if (nullptr == unit || nullptr == workQueue) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (corePoolSize < 0 || maximumPoolSize <= 0
            || maximumPoolSize < corePoolSize) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (keepAliveTime < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Long nanos = 0;
    FAIL_RETURN(unit->ToNanos(keepAliveTime, nanos));

    mCorePoolSize = corePoolSize;
    mMaximumPoolSize = maximumPoolSize;
    mKeepAliveNanos = nanos;
    mWorkQueue = workQueue;
    mThreadCount = 0;
    mBusyCount = 0;
    mShutdown = false;
    return NOERROR;
}

//---- IExecutor ----------------------------------------------------------

ECode ThreadPoolExecutor::Execute(
    /* [in] */ IInterface* command)
{
    AutoPtr<IFuture> future;
    return Submit(command, future);
}

//---- IExecutorService ---------------------------------------------------

ECode ThreadPoolExecutor::Submit(
    /* [in] */ IInterface* task,
    /* [out] */ AutoPtr<IFuture>& future)
{
    future = nullptr;
    if (nullptr == task) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == IRunnable::Probe(task)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<FutureTask> made = new FutureTask();
    FAIL_RETURN(made->Constructor(IRunnable::Probe(task)));

    {
        std::unique_lock<std::mutex> guard(mMutex);
        if (mShutdown) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }

        Boolean queued = QueueIt(made);

        // Another thread when there is room for one and what was just handed
        // in is still waiting to be taken: a pool that keeps none makes one
        // for each thing handed in, and one that keeps as many as it may
        // make never makes more than that many, though what comes in beyond
        // them waits its turn in the queue.
        Boolean waiting = false;
        ICollection::Probe(mWorkQueue)->IsEmpty(waiting);
        waiting = !waiting;
        if (mThreadCount < mCorePoolSize
                || (mThreadCount < mMaximumPoolSize && waiting)) {
            MakeAThread();
        }

        if (!queued) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
    }

    mWork.notify_all();
    future = made;
    return NOERROR;
}

ECode ThreadPoolExecutor::Shutdown()
{
    {
        std::unique_lock<std::mutex> guard(mMutex);
        mShutdown = true;
    }
    mWork.notify_all();
    return NOERROR;
}

ECode ThreadPoolExecutor::ShutdownNow(
    /* [out] */ Integer* number)
{
    Integer dropped = 0;
    {
        std::unique_lock<std::mutex> guard(mMutex);
        mShutdown = true;

        // What was still waiting is taken out of the queue and not run: how
        // many bodies that was is answered, and the bodies themselves are
        // still held by whoever handed them in.
        AutoPtr<IArrayList> into;
        CArrayList::New(IID_IArrayList, (IInterface**)&into);
        if (nullptr != into) {
            mWorkQueue->DrainTo(ICollection::Probe(into), &dropped);
        }
    }
    mWork.notify_all();
    if (nullptr != number) {
        *number = dropped;
    }
    return NOERROR;
}

ECode ThreadPoolExecutor::IsShutdown(
    /* [out] */ Boolean& shutdown)
{
    std::unique_lock<std::mutex> guard(mMutex);
    shutdown = mShutdown;
    return NOERROR;
}

ECode ThreadPoolExecutor::IsTerminated(
    /* [out] */ Boolean& terminated)
{
    std::unique_lock<std::mutex> guard(mMutex);
    if (!mShutdown) {
        terminated = false;
        return NOERROR;
    }

    terminated = AllOver();
    return NOERROR;
}

ECode ThreadPoolExecutor::AwaitTermination(
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* terminated)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(timeout, nanos));

    std::unique_lock<std::mutex> guard(mMutex);

    // A time that is not positive is no error and no wait, as everywhere
    // else in this package.
    Boolean timed = (nanos > 0);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    while (!AllOver()) {
        if (timed) {
            if (std::cv_status::timeout == mFinished.wait_until(guard, deadline)) {
                break;
            }
        }
        else {
            mFinished.wait(guard);
        }
    }

    if (nullptr != terminated) {
        *terminated = AllOver();
    }
    return NOERROR;
}

//---- The threads --------------------------------------------------------

void ThreadPoolExecutor::Work()
{
    while (true) {
        AutoPtr<IInterface> head;
        IQueue::Probe(mWorkQueue)->Poll(head);

        if (nullptr == head) {
            std::unique_lock<std::mutex> guard(mMutex);

            // Told to stop and nothing left to do: this thread is over. It
            // does not wait for the others - each one comes to this on its
            // own, and the pool is over when the last of them is gone.
            Boolean empty = false;
            ICollection::Probe(mWorkQueue)->IsEmpty(empty);
            if (mShutdown && empty) {
                mThreadCount--;
                mFinished.notify_all();
                return;
            }

            // A thread beyond the ones the pool keeps is let go when it has
            // had nothing to do for as long as it is kept.
            if (mThreadCount > mCorePoolSize) {
                if (std::cv_status::timeout == mWork.wait_for(guard,
                        std::chrono::nanoseconds(mKeepAliveNanos))) {
                    AutoPtr<IInterface> again;
                    IQueue::Probe(mWorkQueue)->Poll(again);
                    if (nullptr == again) {
                        mThreadCount--;
                        mFinished.notify_all();
                        return;
                    }
                    head = again;
                }
            }
            else {
                mWork.wait(guard);
            }

            if (nullptr == head) {
                continue;
            }
        }

        FutureTask* task = static_cast<FutureTask*>(IFuture::Probe(head));
        if (nullptr == task) {
            continue;
        }

        {
            std::unique_lock<std::mutex> guard(mMutex);
            mBusyCount++;
        }
        task->Run();
        {
            std::unique_lock<std::mutex> guard(mMutex);
            mBusyCount--;
        }
    }
}

void ThreadPoolExecutor::MakeAThread()
{
    // The mutex is held by the caller.
    mThreadCount++;
    mThreads.push_back(std::thread(&ThreadPoolExecutor::Work, this));
}

Boolean ThreadPoolExecutor::AllOver()
{
    if (!mShutdown) {
        return false;
    }
    Boolean empty = false;
    ICollection::Probe(mWorkQueue)->IsEmpty(empty);
    return empty && (0 == mThreadCount);
}

Boolean ThreadPoolExecutor::QueueIt(
    /* [in] */ FutureTask* task)
{
    Boolean changed = false;
    // Without waiting: a queue that has no room for it says so, and the
    // caller decides what that means.
    ECode ec = IQueue::Probe(mWorkQueue)->Offer(
            task->Probe(IID_IInterface), &changed);
    return SUCCEEDED(ec) && changed;
}

//=========================================================================
// Executors
//=========================================================================

using como::util::concurrent::ExecutorsStatic::Class;
using como::util::concurrent::ExecutorsStatic::IID_Class;

COMO_INTERFACE_IMPL_1(Executors, SyncObject, Class);

ECode Executors::NewFixedThreadPool(
    /* [in] */ Integer nThreads,
    /* [out] */ AutoPtr<IExecutorService>& executor)
{
    // A number of threads that is not positive is refused, which is what
    // java.util.concurrent.Executors raises there as
    // IllegalArgumentException.
    if (nThreads <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // Keeps that many, never makes more, and keeps them for ever: what is
    // handed in beyond them waits.
    return NewPool(nThreads, nThreads, 0, executor);
}

ECode Executors::NewSingleThreadExecutor(
    /* [out] */ AutoPtr<IExecutorService>& executor)
{
    // One thread, so that what is handed in is run one thing at a time, in
    // the order it was handed in.
    return NewPool(1, 1, 0, executor);
}

ECode Executors::NewCachedThreadPool(
    /* [out] */ AutoPtr<IExecutorService>& executor)
{
    // Keeps none, so a thread is made for each thing handed in when no
    // thread is free, and lets one that has had nothing to do for a minute
    // go.
    return NewPool(0, IInteger::MAX_VALUE, 60, executor);
}

ECode Executors::NewPool(
    /* [in] */ Integer corePoolSize,
    /* [in] */ Integer maximumPoolSize,
    /* [in] */ Long keepAliveTime,
    /* [out] */ AutoPtr<IExecutorService>& executor)
{
    AutoPtr<IBlockingQueue> queue = NewQueue();
    if (nullptr == queue) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    AutoPtr<ITimeUnit> seconds;
    CTimeUnit::New(ITimeUnit::SECONDS, IID_ITimeUnit, (IInterface**)&seconds);
    if (nullptr == seconds) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return CThreadPoolExecutor::New(corePoolSize, maximumPoolSize,
            keepAliveTime, seconds, queue,
            IID_IExecutorService, (IInterface**)&executor);
}

AutoPtr<IBlockingQueue> Executors::NewQueue()
{
    AutoPtr<IBlockingQueue> queue;
    CLinkedBlockingQueue::New(IID_IBlockingQueue, (IInterface**)&queue);
    return queue;
}

}
}
}
