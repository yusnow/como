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

#include "como/core/CThread.h"

using como::core::CThread;
using como::core::IID_IThread;

#include "como/core/Thread.h"
#include "como/util/CArrayList.h"
#include "como/util/concurrent/CTimeUnit.h"
#include "como/util/concurrent/CLinkedBlockingQueue.h"
#include "como/util/concurrent/CSynchronousQueue.h"
#include "como/util/concurrent/CThreadPoolExecutor.h"
#include "como/util/concurrent/CAbortPolicy.h"
#include "como/util/concurrent/CCallerRunsPolicy.h"
#include "como/util/concurrent/CDiscardPolicy.h"
#include "como/util/concurrent/CDiscardOldestPolicy.h"

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IID_IRunnable;
using como::core::Thread;
using como::util::CArrayList;
using como::util::IList;

namespace como {
namespace util {
namespace concurrent {

//=========================================================================
// FutureTask
//=========================================================================

COMO_INTERFACE_IMPL_3(FutureTask, SyncObject, IFuture, IRunnable, IRunningFuture);

ECode FutureTask::Constructor(
    /* [in] */ IRunnable* task)
{
    if (nullptr == task) {
        return E_NULL_POINTER_EXCEPTION;
    }
    mTask = task;
    mCancelled = false;
    mDone = false;
    mBegun = false;
    mOutcome = NOERROR;
    return NOERROR;
}

ECode FutureTask::SetRunner(
    /* [in] */ IThread* runner)
{
    std::unique_lock<std::mutex> guard(mMutex);
    mRunner = runner;
    return NOERROR;
}

ECode FutureTask::Cancel(
    /* [in] */ Boolean mayInterruptIfRunning,
    /* [out] */ Boolean* cancelled)
{
    AutoPtr<IThread> runner;
    {
        std::unique_lock<std::mutex> guard(mMutex);

        // What is over is over, and a body that has been run to the end is not
        // stopped after the fact. Everything else is what java stops: it holds
        // the body in one state from the moment it is handed in until it is
        // over, so a body that is being run right now is stopped too - its
        // answer is dropped, and get() raises what java calls
        // CancellationException, which this one answers as
        // E_ILLEGAL_STATE_EXCEPTION.
        if (mDone) {
            if (nullptr != cancelled) {
                *cancelled = false;
            }
            return NOERROR;
        }

        mCancelled = true;
        mDone = true;

        // Held while the interrupt is given, and given outside the lock: what
        // is interrupted is a thread that may be a moment away from letting go
        // of itself here.
        runner = mRunner;
    }

    if (mayInterruptIfRunning && (nullptr != runner.Get())) {
        runner->Interrupt();
    }

    /**
     * Whoever waits for the answer is woken here and not when the body, which
     * keeps running to whatever end it comes to, is over: java answers a
     * stopped body as soon as it is stopped, and the body is not run again.
     */
    mOver.notify_all();

    if (nullptr != cancelled) {
        *cancelled = true;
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
    // there and then, and answered as a time that ran out when it is not over
    // yet, which is what java raises there as TimeoutException.
    Boolean over = false;
    FAIL_RETURN(WaitForIt(true, nanos, over));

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

    // What is over is over: an interrupt is not asked about any more once the
    // body has been run or stopped. java answers a future that is over even
    // for a thread that came interrupted - it only waits when there is
    // something to wait for - and so does this one.
    if (mDone) {
        over = true;
        return NOERROR;
    }

    // Then the interrupt, before the wait and before the time is looked at:
    // java raises InterruptedException there, and does it even for a time of
    // nothing (measured: get(), get(2000 ms), get(0) and get(-5) on a body
    // that is not over yet all answer InterruptedException in no time at all,
    // with the flag cleared).
    if (Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    // Asked for no time at all - or for a time that is not positive - it is
    // asked once, there and then, and answers what stands at that moment. Only
    // being asked with no time at all waits, and waits for as long as it
    // takes.
    Boolean waits = timed ? (nanos > 0) : true;
    std::chrono::steady_clock::time_point deadline =
            std::chrono::steady_clock::now() + std::chrono::nanoseconds(nanos);
    while (waits && !mDone) {
        // An interrupt cannot wake a thread that waits on a condition
        // variable, so the wait is a millisecond at a time and the interrupt
        // is looked for whenever it wakes: that is how the queues of this
        // package do it too.
        std::chrono::steady_clock::time_point now =
                std::chrono::steady_clock::now();
        if (timed && now >= deadline) {
            break;
        }
        std::chrono::steady_clock::time_point untilThen =
                now + std::chrono::milliseconds(1);
        if (timed && untilThen >= deadline) {
            untilThen = deadline;
        }
        mOver.wait_until(guard, untilThen);
        if (mDone) {
            break;
        }
        if (Thread::Interrupted()) {
            return E_INTERRUPTED_EXCEPTION;
        }
    }

    over = mDone;
    return NOERROR;
}

ECode FutureTask::Run(
    /* [out] */ Boolean* ran)
{
    if (nullptr != ran) {
        *ran = false;
    }
    {
        std::unique_lock<std::mutex> guard(mMutex);
        if (mCancelled || mDone) {
            return NOERROR;
        }
        mBegun = true;
    }

    ECode outcome = mTask->Run();

    {
        std::unique_lock<std::mutex> guard(mMutex);
        mOutcome = outcome;
        mDone = true;
    }
    if (nullptr != ran) {
        *ran = true;
    }
    mOver.notify_all();
    return outcome;
}

ECode FutureTask::Run()
{
    // A body of its own: running it is running the body it stands for, and
    // answering it. What java's RunnableFuture does, and what a handler that
    // runs a body it could not take in is handed one handed in through
    // Submit() for (see Reject()).
    return Run(nullptr);
}

Boolean FutureTask::Stop()
{
    {
        std::unique_lock<std::mutex> guard(mMutex);
        if (mDone || mBegun) {
            return false;
        }
        mCancelled = true;
        mDone = true;
    }
    mOver.notify_all();
    return true;
}

Boolean FutureTask::WasCancelled()
{
    std::unique_lock<std::mutex> guard(mMutex);
    return mCancelled;
}

//=========================================================================
// ThreadPoolExecutor
//=========================================================================

COMO_INTERFACE_IMPL_3(ThreadPoolExecutor, SyncObject, IExecutor, IExecutorService,
        IThreadPoolExecutor);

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

    // Each thread that goes hands itself over to be seen home, rather than sit
    // in its place until this one is let go of - a thread nobody has waited
    // for keeps its place, and the room it was given for its stack, in this
    // process. What is left is to wait for the ones still going to say they
    // are done, seeing each of them home as it does.
    while (true) {
        Boolean allGone = false;
        {
            std::unique_lock<std::mutex> guard(mMutex);
            SeeHomeThoseThatHaveGone();
            allGone = (0 == mThreadCount);
            if (allGone) {
                // Nothing is going any more, so what is left in their places
                // is nobody's to hand over and can be waited for here.
                for (AutoPtr<PoolWorker>& worker : mThreads) {
                    if (nullptr != worker->mThread) {
                        worker->mThread->Join();
                    }
                }
                mThreads.clear();
            }
        }
        if (allGone) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

/**
 * What a pool is made with, for a body it cannot take in: the one that lets
 * the caller know, which is what java makes a pool with too.
 */
static AutoPtr<IRejectedExecutionHandler> NewRefusingHandler()
{
    AutoPtr<IRejectedExecutionHandler> handler = new AbortPolicy();
    return handler;
}

ECode ThreadPoolExecutor::Constructor(
    /* [in] */ Integer corePoolSize,
    /* [in] */ Integer maximumPoolSize,
    /* [in] */ Long keepAliveTime,
    /* [in] */ ITimeUnit* unit,
    /* [in] */ IBlockingQueue* workQueue)
{
    return Constructor(corePoolSize, maximumPoolSize, keepAliveTime, unit,
                       workQueue, nullptr);
}

ECode ThreadPoolExecutor::Constructor(
    /* [in] */ Integer corePoolSize,
    /* [in] */ Integer maximumPoolSize,
    /* [in] */ Long keepAliveTime,
    /* [in] */ ITimeUnit* unit,
    /* [in] */ IBlockingQueue* workQueue,
    /* [in] */ IThreadFactory* threadFactory)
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
    mIdleCount = 0;
    mHandover = nullptr;
    mLargestPoolSize = 0;
    mThreadFactory = threadFactory;
    mCompletedTasks = 0;
    mAllowCoreThreadTimeOut = false;
    mHandler = NewRefusingHandler();
    if (nullptr == mHandler) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

//---- IExecutor ----------------------------------------------------------

ECode ThreadPoolExecutor::Execute(
    /* [in] */ IInterface* command)
{
    if (nullptr == command) {
        return E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<IRunnable> body = IRunnable::Probe(command);
    if (nullptr == body) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * What is put in the queue is the body itself, and not a future standing
     * for it: java's execute() hands the queue the Runnable it was given, and
     * only submit() wraps it (in a FutureTask) and calls execute() with that.
     * It is why java's remove(body) finds a body handed in through execute()
     * and does not find one handed in through submit(), and why getQueue()
     * holds what was handed in.
     */
    AutoPtr<IFuture> unused;
    return HandIn(command, body, nullptr, unused);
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
    AutoPtr<IRunnable> body = IRunnable::Probe(task);
    if (nullptr == body) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<FutureTask> made = new FutureTask();
    FAIL_RETURN(made->Constructor(body));

    // The body is wrapped and the future is what is handed in, which is what
    // java's submit() does: it makes a FutureTask and hands that to execute().
    return HandIn(made->Probe(IID_IInterface), body, made, future);
}

/**
 * What a pool does with what it is handed, whether it is a body or a future
 * standing for one: the order java does it in, and the one place both ways in
 * go through.
 */
ECode ThreadPoolExecutor::HandIn(
    /* [in] */ AutoPtr<IInterface> entry,
    /* [in] */ IRunnable* body,
    /* [in] */ FutureTask* made,
    /* [out] */ AutoPtr<IFuture>& future)
{
    future = nullptr;
    Boolean refused = false;
    {
        std::unique_lock<std::mutex> guard(mMutex);

        // A pool that has been told to stop takes nothing more in, and what it
        // does with what is handed to it anyway is the business of the handler
        // as much as a queue with no room for it is: java leaves both to it.
        if (mShutdown) {
            refused = true;
        }
        else {
            /**
             * What java does, in the order it does it (ThreadPoolExecutor's
             * execute()):
             *
             *   fewer threads than it keeps        -> a thread, handed the body
             *   else, the queue has room for it    -> the queue
             *   else, fewer threads than it may    -> a thread, handed the body
             *   else                               -> refused
             *
             * The body is handed straight to a thread that is made for it
             * rather than put in the queue for it to find: a queue that takes
             * nothing in without somebody already waiting on it - a
             * SynchronousQueue, which is what java's cached pool holds - would
             * otherwise refuse a body that this pool has a thread for, and a
             * pool that keeps none would make a thread for every body it is
             * given rather than reuse the ones it has.
             *
             * Being handed to a thread it was made for is also why a body is
             * not queued first and taken out again: the two are the same body,
             * but only one of them leaves the queue empty when a thread was
             * there for it.
             */
            Boolean queued = false;

            /**
             * java's order, with its fall-through: a thread is made when there
             * are fewer than the pool keeps, and when one cannot be made the
             * body is put in the queue instead (ThreadPoolExecutor.execute()'s
             * "if (addWorker(command, true)) return;"). What is left over when
             * the queue has no room either gets a thread if the pool may have
             * one, and is refused when it may not.
             */
            if (mThreadCount < mCorePoolSize) {
                queued = MakeAThread(entry);
            }
            if (!queued && QueueIt(entry)) {
                queued = true;
            }
            /**
             * A queue that takes nothing in unless a thread is already waiting
             * inside it - a SynchronousQueue, which is what a pool that keeps
             * no thread is made with - refuses a body that a thread of this
             * pool is sitting idle for. java hands it to that thread directly:
             * its threads wait inside the queue. Here the waiting is done on
             * this pool's own condition variable, so the body is left in the
             * one place an idle thread looks before it looks in the queue.
             *
             * One body, and no more: a thread that is handed a body is a thread
             * with work in hand, and java's next offer finds nobody waiting and
             * makes another thread (measured on linux x64, OpenJDK 17: a pool
             * that keeps no thread, given a body and then a second one after the
             * first is over, is left with the one thread it made; given three
             * at once it makes three).
             */
            if (!queued && (mIdleCount > 0) && (nullptr == mHandover.Get())) {
                mHandover = entry;
                queued = true;
            }
            if (!queued && (mThreadCount < mMaximumPoolSize)) {
                queued = MakeAThread(entry);
            }

            refused = !queued;

            // Woken while the mutex is still held, and never after it has been
            // let go of: a thread of this pool decides to sit down and wait
            // while it holds the mutex, and a waking-up called out after the
            // mutex was let go of can fall into the gap between its last look
            // into the queue and its sitting down - in which case what was
            // handed in is left lying there until somebody hands in another.
            mWork.notify_all();
        }
    }

    // Asked without the mutex held: a handler may well ask this one something
    // back - whether it has been told to stop, or how much is waiting - and
    // one of them hands the body back to it to be taken in again.
    if (refused) {
        ECode ec = Reject(body, made);
        /**
         * Answered as java answers it: a handler that takes what was refused in
         * hand - by running it there and then, or by dropping it - lets the call
         * come back with the future it made, which is what submit() answers
         * there (submit() hands the future to execute() and answers the very
         * future it made, whatever the handler did with it). One that refuses
         * answers nothing, and neither does one that comes to no good end.
         */
        if (SUCCEEDED(ec)) {
            future = made;
        }
        return ec;
    }

    future = made;
    return NOERROR;
}

ECode ThreadPoolExecutor::Shutdown()
{
    std::vector<AutoPtr<IThread>> idle;
    {
        std::unique_lock<std::mutex> guard(mMutex);
        mShutdown = true;

        /**
         * The threads that are waiting for a body are woken the way java wakes
         * them - ThreadPoolExecutor.shutdown() interrupts the idle ones - so
         * that a wait that is not on this pool's condition variable (a queue
         * that waits inside itself, as a SynchronousQueue does) is ended too.
         * The ones that are running something are left alone: java only
         * interrupts those when the pool is stopped outright.
         */
        for (AutoPtr<PoolWorker>& mine : mThreads) {
            if (!mine->mRunning && (nullptr != mine->mThread)) {
                idle.push_back(mine->mThread);
            }
        }
    }

    for (AutoPtr<IThread>& one : idle) {
        one->Interrupt();
    }

    mWork.notify_all();
    return NOERROR;
}

ECode ThreadPoolExecutor::ShutdownNow(
    /* [out] */ Integer* number)
{
    Integer dropped = 0;
    std::vector<AutoPtr<IThread>> all;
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
        // And one that was waiting to be handed to an idle thread is left to be
        // waited for by whoever handed it in, as one that was in the queue is.
        if (nullptr != mHandover) {
            mHandover = nullptr;
            dropped++;
        }

        /**
         * Every thread is interrupted, the ones running something included:
         * "attempts to stop all actively executing tasks" is what java says
         * shutdownNow() does, and the interrupt is the whole of that attempt.
         * A body that is waiting for something - a queue, a lock, a future -
         * comes out of it; one that never looks at the flag runs to its end,
         * as it does in java.
         */
        for (AutoPtr<PoolWorker>& mine : mThreads) {
            if (nullptr != mine->mThread) {
                all.push_back(mine->mThread);
            }
        }
    }

    for (AutoPtr<IThread>& one : all) {
        one->Interrupt();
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

ECode ThreadPoolExecutor::IsTerminating(
    /* [out] */ Boolean& terminating)
{
    std::unique_lock<std::mutex> guard(mMutex);

    /**
     * Told to stop and not over yet, which is what java answers
     * (isTerminating() is "runStateAtLeast(c, SHUTDOWN) && runStateLessThan(c,
     * TERMINATED)"). A pool that was never told to stop answers no, and one
     * that is over answers no as well - including one stopped outright with
     * nothing running, which is over there and then.
     */
    terminating = mShutdown && !AllOver();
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

    // Over is over, and a time that is not positive is asked once, there and
    // then: neither of those two looks at an interrupt, as everywhere else in
    // this package, and as java does - it answers true when it is over and
    // false for a time of nothing, with the interrupt left standing, and only
    // looks at the interrupt once it is going to wait (measured).
    if (AllOver() || nanos <= 0) {
        if (nullptr != terminated) {
            *terminated = AllOver();
        }
        return NOERROR;
    }

    if (Thread::Interrupted()) {
        if (nullptr != terminated) {
            *terminated = AllOver();
        }
        return E_INTERRUPTED_EXCEPTION;
    }

    {
        // An interrupt cannot wake a thread that waits on a condition
        // variable, so the wait is a millisecond at a time and the interrupt
        // is looked for whenever it wakes, which is how the queues of this
        // package do it too.
        std::chrono::steady_clock::time_point deadline =
                std::chrono::steady_clock::now() + std::chrono::nanoseconds(nanos);
        while (!AllOver()) {
            std::chrono::steady_clock::time_point now =
                    std::chrono::steady_clock::now();
            if (now >= deadline) {
                break;
            }
            std::chrono::steady_clock::time_point untilThen =
                    now + std::chrono::milliseconds(1);
            if (untilThen >= deadline) {
                untilThen = deadline;
            }
            mFinished.wait_until(guard, untilThen);
            if (AllOver()) {
                break;
            }
            if (Thread::Interrupted()) {
                if (nullptr != terminated) {
                    *terminated = AllOver();
                }
                return E_INTERRUPTED_EXCEPTION;
            }
        }
    }

    if (nullptr != terminated) {
        *terminated = AllOver();
    }
    return NOERROR;
}

//---- What the pool says about itself ------------------------------------

ECode ThreadPoolExecutor::GetCorePoolSize(
    /* [out] */ Integer& size)
{
    std::unique_lock<std::mutex> guard(mMutex);
    size = mCorePoolSize;
    return NOERROR;
}

ECode ThreadPoolExecutor::SetCorePoolSize(
    /* [in] */ Integer size)
{
    /**
     * Only a negative number is refused. A number more than the most it may
     * make is taken, and the most is left as it was, which is what Android's
     * own java.util.concurrent does: it reverted the refusal the upstream JDK
     * has here, because a commonly used library calls setCorePoolSize(N) and
     * then setMaximumPoolSize(N). The note is written above setCorePoolSize in
     * libcore/ojluni/src/main/java/java/util/concurrent/ThreadPoolExecutor.java
     * ("Android-changed: Reverted code that threw an IAE ..."). The threads it
     * makes are then counted against the number it keeps and not against the
     * most, there as here: addWorker() puts the number it keeps in front of the
     * most when it is asked to make a kept thread.
     */
    if (size < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::unique_lock<std::mutex> guard(mMutex);
    Integer delta = size - mCorePoolSize;
    mCorePoolSize = size;

    // More than it kept before, and work already waiting for a thread: a
    // thread is made for it now rather than left to wait for the next body
    // handed in - one for each body that is waiting, and no more, which is what
    // java prestarts (setCorePoolSize() makes min(delta, workQueue.size()) of
    // them, and stops as soon as the queue runs out). Making as many as the new
    // number it keeps would leave threads with nothing to do for as long as a
    // thread is kept (measured on linux x64, OpenJDK 17: one body waiting and
    // the kept number made four, java is left with two threads).
    if (delta > 0) {
        Integer waiting = 0;
        // The queue is of the pool's own making and answers for its size; the
        // answer is still asked for rather than read out of nobody's number
        // (the same shape TakeOutWhatWasStopped was noted for, with a channel
        // to answer through this time).
        ICollection* held = ICollection::Probe(mWorkQueue);
        if (nullptr == held) {
            return como::core::E_ILLEGAL_STATE_EXCEPTION;
        }
        FAIL_RETURN(held->GetSize(waiting));
        Integer left = (delta < waiting) ? delta : waiting;
        while (left > 0) {
            // Counted against the number it keeps, and not against the most it
            // may make: java's addWorker(null, true) knows only the first of
            // the two, and the number it keeps may be the larger one (see
            // SetCorePoolSize()).
            if (mThreadCount >= mCorePoolSize) {
                break;
            }
            if (!MakeAThread(nullptr)) {
                break;
            }
            left--;
            if (!WorkIsWaiting()) {
                break;
            }
        }
    }

    /**
     * Fewer than it has: the ones sitting idle are woken so that they may look
     * again and go - java interrupts the idle ones there, and a thread beyond
     * what the pool keeps is gone at once rather than after having had nothing
     * to do for as long as a thread is kept (measured: four kept and the kept
     * number made two, java is left with two of them straight away, where this
     * one kept all four for the whole hour they were kept for).
     */
    if (mThreadCount > mCorePoolSize) {
        for (AutoPtr<PoolWorker>& mine : mThreads) {
            if (!mine->mRunning && (nullptr != mine->mThread)) {
                mine->mThread->Interrupt();
            }
        }
    }

    mWork.notify_all();
    return NOERROR;
}

ECode ThreadPoolExecutor::GetMaximumPoolSize(
    /* [out] */ Integer& size)
{
    std::unique_lock<std::mutex> guard(mMutex);
    size = mMaximumPoolSize;
    return NOERROR;
}

ECode ThreadPoolExecutor::SetMaximumPoolSize(
    /* [in] */ Integer size)
{
    if (size <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::unique_lock<std::mutex> guard(mMutex);
    if (size < mCorePoolSize) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mMaximumPoolSize = size;

    // Fewer than it has: the idle ones are woken to look again and go, the
    // same way java's setMaximumPoolSize() interrupts them.
    if (mThreadCount > mMaximumPoolSize) {
        for (AutoPtr<PoolWorker>& mine : mThreads) {
            if (!mine->mRunning && (nullptr != mine->mThread)) {
                mine->mThread->Interrupt();
            }
        }
    }

    mWork.notify_all();
    return NOERROR;
}

ECode ThreadPoolExecutor::GetKeepAliveTime(
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Long& time)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<ITimeUnit> nanos;
    CTimeUnit::New(ITimeUnit::NANOSECONDS, IID_ITimeUnit, (IInterface**)&nanos);
    if (nullptr == nanos) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    std::unique_lock<std::mutex> guard(mMutex);
    return unit->Convert(mKeepAliveNanos, nanos, time);
}

ECode ThreadPoolExecutor::SetKeepAliveTime(
    /* [in] */ Long time,
    /* [in] */ ITimeUnit* unit)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (time < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Long nanos = 0;
    FAIL_RETURN(unit->ToNanos(time, nanos));

    std::unique_lock<std::mutex> guard(mMutex);
    // The threads it keeps may only be let go too when there is a time to
    // judge them by.
    if (mAllowCoreThreadTimeOut && nanos <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mKeepAliveNanos = nanos;
    mWork.notify_all();
    return NOERROR;
}

ECode ThreadPoolExecutor::GetPoolSize(
    /* [out] */ Integer& size)
{
    std::unique_lock<std::mutex> guard(mMutex);
    size = mThreadCount;
    return NOERROR;
}

ECode ThreadPoolExecutor::GetActiveCount(
    /* [out] */ Integer& count)
{
    std::unique_lock<std::mutex> guard(mMutex);
    count = mBusyCount;
    return NOERROR;
}

ECode ThreadPoolExecutor::GetLargestPoolSize(
    /* [out] */ Integer& size)
{
    std::unique_lock<std::mutex> guard(mMutex);
    size = mLargestPoolSize;
    return NOERROR;
}

ECode ThreadPoolExecutor::GetTaskCount(
    /* [out] */ Long& count)
{
    std::unique_lock<std::mutex> guard(mMutex);
    Integer waiting = 0;
    ICollection::Probe(mWorkQueue)->GetSize(waiting);
    if (nullptr != mHandover) {
        // One that has been handed over to an idle thread but not yet taken by
        // it is a body the pool has taken in, and counted as such.
        waiting++;
    }
    count = mCompletedTasks + mBusyCount + waiting;
    return NOERROR;
}

ECode ThreadPoolExecutor::GetCompletedTaskCount(
    /* [out] */ Long& count)
{
    std::unique_lock<std::mutex> guard(mMutex);
    count = mCompletedTasks;
    return NOERROR;
}

ECode ThreadPoolExecutor::GetThreadFactory(
    /* [out] */ AutoPtr<IThreadFactory>& threadFactory)
{
    std::unique_lock<std::mutex> guard(mMutex);
    threadFactory = mThreadFactory;
    return NOERROR;
}

ECode ThreadPoolExecutor::GetQueue(
    /* [out] */ AutoPtr<IBlockingQueue>& queue)
{
    std::unique_lock<std::mutex> guard(mMutex);
    queue = mWorkQueue;
    return NOERROR;
}

ECode ThreadPoolExecutor::PrestartCoreThread(
    /* [out] */ Boolean* started)
{
    std::unique_lock<std::mutex> guard(mMutex);
    Boolean made = false;
    // Counted against the number it keeps only, which is what java asks
    // (prestartCoreThread() asks addWorker(null, true), and that one knows only
    // that number). The most it may make is the smaller of the two when the one
    // it keeps has been made bigger than it.
    if (!mShutdown && mThreadCount < mCorePoolSize) {
        MakeAThread(nullptr);
        made = true;
    }
    if (nullptr != started) {
        *started = made;
    }
    return NOERROR;
}

ECode ThreadPoolExecutor::PrestartAllCoreThreads(
    /* [out] */ Integer* started)
{
    std::unique_lock<std::mutex> guard(mMutex);
    Integer made = 0;
    while (!mShutdown && mThreadCount < mCorePoolSize) {
        MakeAThread(nullptr);
        made++;
    }
    if (nullptr != started) {
        *started = made;
    }
    return NOERROR;
}

ECode ThreadPoolExecutor::AllowsCoreThreadTimeOut(
    /* [out] */ Boolean& allowed)
{
    std::unique_lock<std::mutex> guard(mMutex);
    allowed = mAllowCoreThreadTimeOut;
    return NOERROR;
}

ECode ThreadPoolExecutor::AllowCoreThreadTimeOut(
    /* [in] */ Boolean allowed)
{
    std::unique_lock<std::mutex> guard(mMutex);
    // Being allowed to let the threads it keeps go when there is no time to
    // judge them by would be a promise it could not keep.
    if (allowed && mKeepAliveNanos <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mAllowCoreThreadTimeOut = allowed;
    mWork.notify_all();
    return NOERROR;
}

ECode ThreadPoolExecutor::Remove(
    /* [in] */ IInterface* task,
    /* [out] */ Boolean* removed)
{
    if (nullptr != removed) {
        *removed = false;
    }

    /**
     * What is taken out is what was handed in, and not a body that a future
     * found in the queue stands for: java's remove() is workQueue.remove(task),
     * which finds a body handed in through Execute() - the queue holds that
     * very object - and does not find one handed in through Submit(), whose
     * future is what the queue holds (measured: OpenJDK 17 answers false
     * there, and true for the future itself).
     *
     * Nothing at all is not a body, and nothing is taken out: java's
     * workQueue.remove(null) answers false rather than raising (measured on the
     * same machine). What was taken out is not stopped either - stopping a body
     * is what its future's cancel() is for, and java says so of remove().
     */
    if (nullptr == task || nullptr == IRunnable::Probe(task)) {
        return NOERROR;
    }

    Boolean gone = false;
    {
        std::unique_lock<std::mutex> guard(mMutex);
        ICollection::Probe(mWorkQueue)->Remove(task, &gone);
    }

    if (gone) {
        // A thread with nothing to do may be sitting down; what it was waiting
        // for is not there any more, so it is woken to look again.
        mWork.notify_all();
    }

    if (nullptr != removed) {
        *removed = gone;
    }
    return NOERROR;
}

ECode ThreadPoolExecutor::Purge()
{
    std::unique_lock<std::mutex> guard(mMutex);
    TakeOutWhatWasStopped();
    return NOERROR;
}

ECode ThreadPoolExecutor::GetRejectedExecutionHandler(
    /* [out] */ AutoPtr<IRejectedExecutionHandler>& handler)
{
    std::unique_lock<std::mutex> guard(mMutex);
    handler = mHandler;
    return NOERROR;
}

ECode ThreadPoolExecutor::SetRejectedExecutionHandler(
    /* [in] */ IRejectedExecutionHandler* handler)
{
    if (nullptr == handler) {
        return E_NULL_POINTER_EXCEPTION;
    }
    std::unique_lock<std::mutex> guard(mMutex);
    mHandler = handler;
    return NOERROR;
}

//---- The threads --------------------------------------------------------

ThreadPoolExecutor::PoolWorker::PoolWorker(
    /* [in] */ ThreadPoolExecutor* pool,
    /* [in] */ AutoPtr<IInterface> firstTask)
    : mRunning(false)
    , mPool(pool)
    , mFirstTask(firstTask)
{}

ECode ThreadPoolExecutor::PoolWorker::Run()
{
    mPool->Work(this, mFirstTask);
    return NOERROR;
}

void ThreadPoolExecutor::Work(
    /* [in] */ PoolWorker* mine,
    /* [in] */ AutoPtr<IInterface> firstTask)
{
    /**
     * A thread made for a body has it already, and does not go looking for one
     * first: that is what makes a pool whose queue takes nothing in - a
     * SynchronousQueue, which is what java's cached pool is made with - able to
     * run anything at all, and what keeps a body from being queued behind the
     * thread that is about to be made for it.
     */
    AutoPtr<IInterface> head = firstTask;

    /**
     * Whether the last wait came to nothing: a thread that has had nothing to
     * do for as long as a thread is kept. java keeps it across the turns of its
     * getTask() the same way, and forgets it as soon as there is a body to run.
     */
    Boolean timedOut = false;

    while (true) {
        // Whether this turn has already counted the taking of a body as work in
        // hand (see the slot below).
        Boolean countedAsBusy = false;

        if (nullptr == head) {
            /**
             * What an idle thread was handed while it sat waiting is taken
             * first: it is here and not in the queue because the waiting is
             * done on mWork, and a queue that takes nothing in without a thread
             * waiting inside it would never have held it (see HandIn()).
             *
             * Taken while the count of busy threads is raised, in the same
             * breath: a thread that has been handed a body has work in hand,
             * and the next body handed in has to find nobody waiting rather
             * than put itself behind this one.
             */
            std::unique_lock<std::mutex> guard(mMutex);
            if (nullptr != mHandover) {
                head = mHandover;
                mHandover = nullptr;
                mBusyCount++;
                mine->mRunning = true;
                countedAsBusy = true;
            }
            guard.unlock();
        }
        if (nullptr == head) {
            IQueue::Probe(mWorkQueue)->Poll(head);
        }

        if (nullptr == head) {
            /**
             * An interrupt that came to this thread while it sat idle is used
             * up here: it was meant for a thread with nothing to do (a stop
             * that wakes the ones that are not running anything, see
             * Shutdown()), and what it would otherwise do is stand through the
             * body this thread runs next, which never asked to be interrupted.
             * java's own getTask() takes it for what it is and asks the queue
             * again, and clears it the same way.
             */
            Thread::Interrupted();

            std::unique_lock<std::mutex> guard(mMutex);

            // Told to stop and nothing left to do: this thread is over. It
            // does not wait for the others - each one comes to this on its
            // own, and the pool is over when the last of them is gone.
            Boolean empty = false;
            ICollection::Probe(mWorkQueue)->IsEmpty(empty);
            // A body waiting to be handed over is work left to do as much as
            // one in the queue: no thread goes while there is one here.
            if (mShutdown && empty && (nullptr == mHandover.Get())) {
                mThreadCount--;
                LetGoOf(mine->mThread);
                mFinished.notify_all();
                return;
            }

            // One more than the pool may have is let go there and then: such
            // a one is over the most it may have because that most was made
            // smaller, and java asks nothing of the queue for it - it is gone
            // the moment it has nothing to do, and not after having had
            // nothing to do for as long as a thread is kept (measured: four
            // made and the most made two, java is left with two of them
            // straight away, where this one kept all four).
            if (mThreadCount > mMaximumPoolSize) {
                mThreadCount--;
                LetGoOf(mine->mThread);
                mFinished.notify_all();
                return;
            }

            // There is something waiting: go and take it rather than sit down.
            // Sitting down here would be sitting down while there is work to
            // do, and nothing that comes after would wake this thread for it -
            // what was handed in would lie in the queue until somebody handed
            // in another. A queue that holds something nobody can take out yet
            // is the one that keeps this from being a spin: it is waited on a
            // slice at a time, and looked into again.
            if (!empty) {
                mWork.wait_for(guard, std::chrono::milliseconds(1));
                continue;
            }

            /**
             * What java decides at the top of every turn round its getTask():
             * a thread that has waited out the time a thread is kept, and is
             * beyond the ones the pool keeps (or whose kept ones may be let go
             * too), goes. Each one decides for itself, with the count as it
             * stands at that moment, so a pool made to keep fewer of them is
             * left with the number it keeps and not with none of them - four
             * threads kept for a minute, the kept number made two, is still
             * four a second later, and two once the minute has run out
             * (measured on linux x64, OpenJDK 17).
             *
             * A time of nothing is no time to wait: java asks the queue with a
             * time of nothing and is answered at once, so such a one goes on
             * its next turn, there and then (measured on the same machine: a
             * pool that keeps one and may make four, with room for one body in
             * its queue, is left with the one thread it keeps once the bodies
             * are over). Waiting for nothing at all was a spin here: neither of
             * the two waits was taken, so the thread went round the loop again
             * for as long as the pool was there.
             */
            Boolean mayBeLetGo = (mThreadCount > mCorePoolSize)
                    || mAllowCoreThreadTimeOut;
            if (mayBeLetGo && timedOut && (nullptr == mHandover.Get())) {
                mThreadCount--;
                LetGoOf(mine->mThread);
                mFinished.notify_all();
                return;
            }

            if (!mayBeLetGo) {
                timedOut = false;
                mIdleCount++;
                mWork.wait(guard);
                mIdleCount--;
            }
            else if (mKeepAliveNanos > 0) {
                // Counted as waiting for as long as the wait lasts, and not a
                // moment longer: what is handed over is handed to a thread that
                // is waiting now, not to one that is about to go.
                mIdleCount++;
                timedOut = (std::cv_status::timeout == mWork.wait_for(
                        guard, std::chrono::nanoseconds(mKeepAliveNanos)));
                mIdleCount--;
            }
            else {
                timedOut = true;
            }

            if (nullptr == head) {
                continue;
            }
        }

        // There is a body to run: what was waited out is over and done with.
        timedOut = false;

        /**
         * What was taken out of the queue is either a body handed in through
         * Execute() or a future standing for one handed in through Submit():
         * java asks nothing of what it takes out but that it can be run
         * (runWorker() calls task.run()), and a body handed in as itself is
         * run as it is.
         */
        /**
         * What answers IFuture is not necessarily the FutureTask above: a body
         * may be a future of its own (a CFutureTask, which runs a callable and
         * keeps what it answered), and casting one to the other reads SetRunner
         * out of the wrong vtable. What is asked instead is whether the body
         * answers IRunningFuture, which only this pool's own future does;
         * anything else is run as the runnable it is.
         */
        IRunningFuture* task = IRunningFuture::Probe(head);
        IRunnable* plain = IRunnable::Probe(head.Get());
        if ((nullptr == task) && (nullptr == plain)) {
            head = nullptr;
            continue;
        }

        {
            std::unique_lock<std::mutex> guard(mMutex);
            if (!countedAsBusy) {
                mBusyCount++;
            }
            mine->mRunning = true;

            /**
             * An interrupt that came while this thread was idle is used up here,
             * and not before the body: Shutdown() takes this same lock to decide
             * which threads are idle, so an interrupt it aimed at an idle thread
             * either lands before this point - and is used up here - or finds
             * the flag set and leaves it alone. Without this, a thread that had
             * just taken a body out of the queue but was still marked idle could
             * be interrupted, and the body would then begin with an interrupt
             * standing, which is what a timed wait inside it reports as
             * E_INTERRUPTED_EXCEPTION (measured: a pool feeding a bounded queue
             * failed that way once in a full run, never on its own).
             *
             * java does the same thing in the same place: its getTask() clears
             * the interrupt it took for being idle before it hands the body on
             * (ThreadPoolExecutor.runWorker / getTask).
             */
            Thread::Interrupted();
        }
        /**
         * Said before the body is run and not after: what is running it is
         * what a stop that may interrupt reaches for, and a stop that came
         * while it was being started would find nobody to interrupt.
         */
        if (nullptr != task) {
            /**
             * What runs the body is the thread the worker was given, not the
             * worker: a stop that may interrupt reaches for a thread, and the
             * worker is only the body it is running.
             */
            task->SetRunner(mine->mThread);
            plain->Run();
            task->SetRunner(nullptr);
        }
        else {
            plain->Run();
        }
        {
            std::unique_lock<std::mutex> guard(mMutex);
            mBusyCount--;
            mine->mRunning = false;
            /**
             * Counted whether or not the body was still there to be run, which
             * is what java counts: a thread adds to its own count for every body
             * it takes out of the queue, in a finally that runs even when the
             * body had been stopped while it waited
             * (ThreadPoolExecutor.runWorker()).
             */
            mCompletedTasks++;
        }

        /**
         * The reference the queue gave is let go of here and not before: what
         * is being run is held by it, and letting go of the head as soon as it
         * was taken out of the queue would leave the body running with nothing
         * keeping it alive (measured: a pool that had run empty was asked for
         * its queue and the process was taken with it).
         */
        head = nullptr;
    }
}

Boolean ThreadPoolExecutor::MakeAThread(
    /* [in] */ AutoPtr<IInterface> firstTask)
{
    // The mutex is held by the caller.

    SeeHomeThoseThatHaveGone();

    /**
     * A thread of this runtime, and not a std::thread: only a thread of this
     * runtime can be interrupted, and being able to interrupt is the whole of
     * what java's shutdownNow() and a future's cancel(true) mean.
     *
     * A caller that is not one of ours - a std::thread, or any thread of
     * another library - is brought in for the length of this call (see
     * Thread::AttachCurrentThread()): making a thread takes a group, and taking
     * a group takes a monitor, and this library keeps out of its monitors a
     * thread it was never told about. It is taken back out before this returns,
     * so nothing is left standing behind the caller.
     *
     * When none can be brought in - a runtime that is not up, or is going down
     * - no thread is made, and it says so: what was handed in is then the
     * caller's to be told about, which is what java does when its addWorker
     * fails (see Submit()).
     */
    AutoPtr<IThread> self;
    Thread::GetCurrentThread(&self);
    Boolean broughtIn = false;
    if (nullptr == self) {
        ECode ec = Thread::AttachCurrentThread(self);
        if (FAILED(ec) || (nullptr == self)) {
            return false;
        }
        broughtIn = true;
    }

    Boolean made = false;
    AutoPtr<PoolWorker> mine = new PoolWorker(this, firstTask);
    if (nullptr != mine) {
        /**
         * The thread is made around the worker, by whoever the pool was told to
         * ask: the factory, when it has one, and CThread when it has not. What
         * is asked of it is a thread that will run the worker, and what comes
         * back is started here - a factory makes a thread, it does not start it,
         * which is java's bargain too.
         */
        AutoPtr<IThread> thread;
        ECode ec = (nullptr != mThreadFactory)
                ? mThreadFactory->NewThread((IRunnable*)mine.Get(), thread)
                : CThread::New((IRunnable*)mine.Get(), IID_IThread,
                               (IInterface**)&thread);

        if (SUCCEEDED(ec) && (nullptr != thread)) {
            mine->mThread = thread;
            mThreads.push_back(mine);
            if (SUCCEEDED(thread->Start())) {
                made = true;
                mThreadCount++;
                if (mThreadCount > mLargestPoolSize) {
                    mLargestPoolSize = mThreadCount;
                }
            }
            else {
                mThreads.pop_back();
            }
        }
    }

    if (broughtIn) {
        Thread::DetachCurrentThread();
    }

    return made;
}

void ThreadPoolExecutor::LetGoOf(
    /* [in] */ IThread* mine)
{
    // The mutex is held by the caller.
    //
    // A thread that is on its way out hands itself over, so that whoever comes
    // next sees it home: a thread nobody has waited for keeps its place - and
    // the room it was given for its stack - in this process for as long as it
    // runs. Two hundred of them left unwaited for was measured at sixteen
    // hundred megabytes against thirty-five.
    for (auto it = mThreads.begin(); it != mThreads.end(); ++it) {
        if (((*it)->mThread.Get() == mine) || (nullptr == (*it)->mThread)) {
            if (nullptr != (*it)->mThread) {
                mGone.push_back((*it)->mThread);
            }
            mThreads.erase(it);
            return;
        }
    }
}

void ThreadPoolExecutor::SeeHomeThoseThatHaveGone()
{
    // The mutex is held by the caller. Each of them has already said it is
    // going with the mutex held, so none of them needs the mutex again:
    // waiting for one of them is waiting for nothing that is still to be
    // done.
    for (AutoPtr<IThread>& gone : mGone) {
        gone->Join();
    }
    mGone.clear();

}

Integer ThreadPoolExecutor::TakeOutWhatWasStopped()
{
    // The mutex is held by the caller.
    Integer dropped = 0;
    Array<IInterface*>* held = nullptr;
    ICollection::Probe(mWorkQueue)->ToArray(&held);
    if (nullptr == held) {
        return 0;
    }
    Array<IInterface*> waiting = *held;
    delete held;

    for (Long i = 0; i < waiting.GetLength(); i++) {
        IInterface* entry = waiting[i];
        if (nullptr == entry) {
            continue;
        }
        FutureTask* one = static_cast<FutureTask*>(IFuture::Probe(entry));
        if (nullptr != one && one->WasCancelled()) {
            Boolean gone = false;
            ICollection::Probe(mWorkQueue)->Remove(entry, &gone);
            if (gone) {
                dropped++;
            }
        }
    }
    return dropped;
}

Boolean ThreadPoolExecutor::AllOver()
{
    if (!mShutdown) {
        return false;
    }
    Boolean empty = false;
    ICollection::Probe(mWorkQueue)->IsEmpty(empty);
    // A body waiting to be handed over is not over either.
    return empty && (nullptr == mHandover.Get()) && (0 == mThreadCount);
}

Boolean ThreadPoolExecutor::QueueIt(
    /* [in] */ IInterface* entry)
{
    Boolean changed = false;
    // Without waiting: a queue that has no room for it says so, and the
    // caller decides what that means.
    ECode ec = IQueue::Probe(mWorkQueue)->Offer(entry, &changed);
    return SUCCEEDED(ec) && changed;
}

Boolean ThreadPoolExecutor::WorkIsWaiting()
{
    // The mutex is held by the caller.
    Boolean empty = true;
    ICollection::Probe(mWorkQueue)->IsEmpty(empty);
    return !empty;
}

ECode ThreadPoolExecutor::Reject(
    /* [in] */ IRunnable* body,
    /* [in] */ FutureTask* task)
{
    AutoPtr<IRejectedExecutionHandler> handler;
    {
        std::unique_lock<std::mutex> guard(mMutex);
        handler = mHandler;
    }
    if (nullptr == handler) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    /**
     * What the handler is given is what was handed in: the future standing for
     * the body when it came in through Submit(), and the body itself when it
     * came in through Execute() - java's reject() is given the command, and for
     * submit() that command is the FutureTask. It matters for the handlers that
     * run it: one that runs a future runs the body and answers the future, and
     * one that hands it in again hands in the same future.
     */
    IRunnable* what = (nullptr != task) ? static_cast<IRunnable*>(task) : body;
    return handler->RejectedExecution(what, (IThreadPoolExecutor*)this);
}

//=========================================================================
// What a pool does with a body it cannot take in
//=========================================================================

COMO_INTERFACE_IMPL_1(AbortPolicy, SyncObject, IRejectedExecutionHandler);

COMO_OBJECT_IMPL(CAbortPolicy);

ECode AbortPolicy::RejectedExecution(
    /* [in] */ IRunnable* task,
    /* [in] */ IThreadPoolExecutor* pool)
{
    if (nullptr == task || nullptr == pool) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // The one that lets the caller know: what java raises as
    // RejectedExecutionException out of execute, and what this package
    // answers as E_ILLEGAL_STATE_EXCEPTION.
    return E_ILLEGAL_STATE_EXCEPTION;
}

COMO_INTERFACE_IMPL_1(CallerRunsPolicy, SyncObject, IRejectedExecutionHandler);

COMO_OBJECT_IMPL(CCallerRunsPolicy);

ECode CallerRunsPolicy::RejectedExecution(
    /* [in] */ IRunnable* task,
    /* [in] */ IThreadPoolExecutor* pool)
{
    if (nullptr == task || nullptr == pool) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Boolean shutdown = false;
    IExecutorService::Probe(pool)->IsShutdown(shutdown);
    if (shutdown) {
        // There is nothing to run it on: the pool is going, and running the
        // body here would be running it after it was told not to.
        return NOERROR;
    }
    // Run it here, on the thread that handed it in, which is what slows the
    // handing in of work down to the pace the pool can keep up with.
    return task->Run();
}

COMO_INTERFACE_IMPL_1(DiscardPolicy, SyncObject, IRejectedExecutionHandler);

COMO_OBJECT_IMPL(CDiscardPolicy);

ECode DiscardPolicy::RejectedExecution(
    /* [in] */ IRunnable* task,
    /* [in] */ IThreadPoolExecutor* pool)
{
    if (nullptr == task || nullptr == pool) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // Nothing at all, and the caller is answered as though it had been taken
    // in.
    return NOERROR;
}

COMO_INTERFACE_IMPL_1(DiscardOldestPolicy, SyncObject, IRejectedExecutionHandler);

COMO_OBJECT_IMPL(CDiscardOldestPolicy);

ECode DiscardOldestPolicy::RejectedExecution(
    /* [in] */ IRunnable* task,
    /* [in] */ IThreadPoolExecutor* pool)
{
    if (nullptr == task || nullptr == pool) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Boolean shutdown = false;
    IExecutorService::Probe(pool)->IsShutdown(shutdown);
    if (shutdown) {
        return NOERROR;
    }

    AutoPtr<IBlockingQueue> queue;
    pool->GetQueue(queue);
    if (nullptr == queue) {
        return NOERROR;
    }

    // The one that has waited longest is dropped to make room, and then the
    // new one is handed in again - through the pool, so that it is wrapped
    // and may still be refused, rather than put straight into the queue where
    // no thread would know what to do with it.
    AutoPtr<IInterface> oldest;
    IQueue::Probe(queue)->Poll(oldest);
    if (nullptr == oldest) {
        return NOERROR;
    }
    return IExecutor::Probe(pool)->Execute(task->Probe(IID_IInterface));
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
    return NewPool(nThreads, nThreads, 0, NewQueue(), executor);
}

ECode Executors::NewSingleThreadExecutor(
    /* [out] */ AutoPtr<IExecutorService>& executor)
{
    // One thread, so that what is handed in is run one thing at a time, in
    // the order it was handed in.
    return NewPool(1, 1, 0, NewQueue(), executor);
}

ECode Executors::NewCachedThreadPool(
    /* [out] */ AutoPtr<IExecutorService>& executor)
{
    // Keeps none, so a thread is made for each thing handed in when no
    // thread is free, and lets one that has had nothing to do for a minute
    // go.
    //
    // What it holds the work in takes nothing in: java makes this pool with a
    // SynchronousQueue, and that is the whole of how it works - a body is
    // either handed to a thread that is waiting for one, or a thread is made
    // for it. A queue that holds work would keep the body instead, and the
    // pool would then have to make a thread for every body handed in rather
    // than reuse the ones it already has (measured: this is what it did).
    AutoPtr<IBlockingQueue> queue;
    ECode ec = CSynchronousQueue::New(false, IID_IBlockingQueue,
                                            (IInterface**)&queue);
    if (FAILED(ec)) {
        return ec;
    }
    if (nullptr == queue) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NewPool(0, IInteger::MAX_VALUE, 60, queue, executor);
}

ECode Executors::NewPool(
    /* [in] */ Integer corePoolSize,
    /* [in] */ Integer maximumPoolSize,
    /* [in] */ Long keepAliveTime,
    /* [in] */ AutoPtr<IBlockingQueue> queue,
    /* [out] */ AutoPtr<IExecutorService>& executor)
{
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
