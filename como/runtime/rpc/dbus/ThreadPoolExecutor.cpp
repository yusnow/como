//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

//=========================================================================
// Copyright (C) 2012 The Elastos Open Source Project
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

#include <assert.h>
#include <cerrno>
#include <csignal>
#include <unistd.h>
#include <pthread.h>
#include "ThreadPoolExecutor.h"
#include "util/comolog.h"
#include "ComoConfig.h"
#include "ComoContext.h"

namespace como {

//-------------------------------------------------------------------------

ThreadPoolExecutor::Worker::Worker(
    /* [in] */ Runnable* task,
    /* [in] */ ThreadPoolExecutor* owner)
    : mTask(task)
    , mOwner(owner)
{}

ECode ThreadPoolExecutor::Worker::Run()
{
    // This run will not return, but wait in the processing mechanism of the message queue
    // CDBusChannel::ServiceRunnable::Run()
    // The number ComoConfig::ThreadPool_MAX_THREAD_NUM must be greater than the
    // number ComoConfig::ThreadPool_MAX_DBUS_DISPATCHER
    mEc = mTask->Run();

    /**
     * about mEc:
     * `mEc` records the execution of the COMO method and does not carry the
     * return value of the method. The value mEc is used to check whether the
     * calling process is correct.
     */

    return mEc;
}

//-------------------------------------------------------------------------

AutoPtr<ThreadPoolExecutor> ThreadPoolExecutor::sInstance = nullptr;
Mutex ThreadPoolExecutor::sInstanceLock;
AutoPtr<ThreadPool> ThreadPoolExecutor::threadPool = nullptr;

AutoPtr<ThreadPoolExecutor> ThreadPoolExecutor::GetInstance()
{
    Mutex::AutoLock lock(sInstanceLock);
    if (nullptr == sInstance) {
        sInstance = new ThreadPoolExecutor();
        if (nullptr != sInstance) {
            threadPool = new ThreadPool(ComoConfig::ThreadPool_MAX_THREAD_NUM);
        }

        if (nullptr == threadPool) {
            delete sInstance;
            sInstance = nullptr;
            return nullptr;
        }
        if (threadPool->mThreadNum <= 0) {
            delete sInstance;
            delete threadPool;
            sInstance = nullptr;
            threadPool = nullptr;
            return nullptr;
        }
    }
    return sInstance;
}

int ThreadPoolExecutor::RunTask(
    /* [in] */ Runnable* task)
{
    /**
     * Although the argument `task` is bare pointer, but the object `worker`
     * stores `task` in a smart pointer (AutoPtr): attribute mTask of the
     * object `worker`.
     */
    AutoPtr<Worker> worker = new Worker(task, this);
    if (nullptr == worker) {
        return -1;
    }

    return threadPool->AddTask(worker);
}

/**
 * `ThreadPoolExecutor::Worker` w implements the Runnable interface, it is a task,
 * this thread will be waiting for such a task.
 * This thread gets `w` and executes it: w->Run().
 */
void *ThreadPool::threadFunc(void *threadData)
{
    ECode ec;
    ThreadPool* thisPool = static_cast<ThreadPool*>(threadData);

    while (true) {
        pthread_mutex_lock(&thisPool->m_pthreadMutex);

        while ((0 == thisPool->mWorkerList.GetSize()) && (! thisPool->mShutdown)) {
            pthread_cond_wait(&thisPool->m_pthreadCond, &thisPool->m_pthreadMutex);
        }

        if (thisPool->mShutdown) {
            pthread_mutex_unlock(&thisPool->m_pthreadMutex);
            pthread_exit(nullptr);
        }

        Long i = thisPool->mWorkerList.GetSize() - 1;
        AutoPtr<ThreadPoolExecutor::Worker> w = thisPool->mWorkerList.Get(i);
        thisPool->mWorkerList.Remove(i);

        /**
         * The entry is out of the list, and the reference the list had on it
         * comes with it - see AddTask(). That one is this thread's now, and
         * is not one on top of the reference `w` is already holding.
         */
        w->Release();
#ifdef __DEBUG__
        {
            pid_t pid;
            pthread_t tid;

            pid = getpid();
            tid = pthread_self();
            Logger::D("ThreadPool", "pid:%u tid:%u (0x%X) mWorkerList.GetSize()=%d",
                      (unsigned int)pid, (unsigned int)tid, (unsigned int)tid, i);
        }
#endif
        thisPool->mRuningWorkerSize++;
        pthread_mutex_unlock(&thisPool->m_pthreadMutex);
        ec = w->Run();
    }

    return reinterpret_cast<void*>(ec);
}

//-------------------------------------------------------------------------
// ThreadPool
//

ThreadPool::ThreadPool(int threadNum)
    : mWorkerList()
    , mShutdown(false)
    , mThreadNum(threadNum)
{
    mRuningWorkerSize = 0;

    pthread_mutex_init(&m_pthreadMutex, nullptr);
    pthread_cond_init(&m_pthreadCond, nullptr);

#ifdef COMO_FUNCTION_SAFETY_RTOS
    if (mThreadNum >= sizeof(ComoContext::gThreadsWorking)) {
        Logger::E("ThreadPool::ThreadPool",
                  "ComoContext::gThreadsWorking too small");
        mThreadNum = -1;
        return;
    }
#else
    mPthreadIds = (pthread_t*)calloc(mThreadNum, sizeof(pthread_t));
    if (nullptr == mPthreadIds) {
        Logger::E("ThreadPool::ThreadPool",
                  "create thread error, calloc %d return nullptr", mThreadNum);
        mThreadNum = -1;
        return;
    }
#endif

    Logger::D("ThreadPool::ThreadPool", "pthread_create");
    for (int i = 0;  i < mThreadNum;  i++) {
        // The threads stay joinable: the destructor has to be able to wait for
        // them, or they would outlive the pool and the task list it owns.
        int ret = pthread_create(&mPthreadIds[i], nullptr, ThreadPool::threadFunc, this);
        if (0 != ret) {
            Logger::E("ThreadPool::ThreadPool",
                      "ThreadPool create thread error");
            mThreadNum = -1;
            return;
        }
    }

    /**
     * Put the thread handle in Context for determining if all threads have exited
     */
#ifndef COMO_FUNCTION_SAFETY_RTOS
    ComoContext::gThreadsWorking = (pthread_t*)realloc(ComoContext::gThreadsWorking,
                      sizeof(pthread_t*) * (ComoContext::gThreadsWorkingNum + mThreadNum));
    if (nullptr == ComoContext::gThreadsWorking) {
        Logger::E("ThreadPool::ThreadPool",
                  "calloc ComoContext::gThreadsWorking error");
        mThreadNum = -1;
        return;
    }
#endif
    /**
     * When functional safety calculating, ComoContext::gThreadsWorking is an array.
     */
    for (int i = 0;  i < mThreadNum;  i++) {
        ComoContext::gThreadsWorking[ComoContext::gThreadsWorkingNum++] = mPthreadIds[i];
    }
}

ThreadPool::~ThreadPool()
{
    if (nullptr == mPthreadIds) {
        // StopAll() has already joined the threads and released the array.
        mThreadNum = 0;
        return;
    }

    // Let a thread that is waiting for work leave its loop on its own before
    // it is cancelled, so that it does not die holding the lock below.
    mShutdown = true;
    pthread_cond_broadcast(&m_pthreadCond);

    for (int i = 0;  i < mThreadNum;  i++) {
        pthread_cancel(mPthreadIds[i]);
    }

    for (int i = 0;  i < mThreadNum;  i++) {
        // A cancelled thread is not gone until it has been joined. Without
        // this it may still be running while the pool and the task list below
        // it are destroyed, which shows up as an occasional crash when a
        // service process exits.
        pthread_join(mPthreadIds[i], nullptr);

        // The POSIX standard itself does not provide a direct way to determine
        // whether pthread_t is a legitimate thread handle.
        mPthreadIds[i] = 0;
    }

    mThreadNum = 0;

    // The lock and the condition are this pool's own, and every thread that
    // took them is joined above. StopAll() has destroyed them already, and
    // says so by leaving mPthreadIds nullptr, which is where this returns.
    pthread_mutex_destroy(&m_pthreadMutex);
    pthread_cond_destroy(&m_pthreadCond);
}

int ThreadPool::AddTask(ThreadPoolExecutor::Worker *task)
{
    pthread_mutex_lock(&m_pthreadMutex);

    if (! mWorkerList.Add(task)) {
        pthread_mutex_unlock(&m_pthreadMutex);
        return -1;
    }

    /**
     * The list is what holds a task that is waiting: the thread that runs it
     * takes the entry out of the list before it runs it, and nothing else
     * has a reference of its own on it. Without this one a task that was
     * given to the pool while every thread was busy - which is what a task
     * is given to a pool for - was gone before anybody ran it.
     */
    task->AddRef();

    pthread_mutex_unlock(&m_pthreadMutex);
    pthread_cond_signal(&m_pthreadCond);
    return 0;
}

int ThreadPool::StopAll()
{
    if (mShutdown) {
        return -1;
    }

    mShutdown = true;
    pthread_cond_broadcast(&m_pthreadCond);

    for (int i = 0;  i < mThreadNum;  i++) {
        pthread_join(mPthreadIds[i], nullptr);
    }

    free(mPthreadIds);
    mPthreadIds = nullptr;
    // mPthreadIds being nullptr is what tells the destructor that the threads
    // have been joined already.
    mThreadNum = 0;

    pthread_mutex_destroy(&m_pthreadMutex);
    pthread_cond_destroy(&m_pthreadCond);

    return 0;
}

} // namespace como
