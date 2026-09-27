//=========================================================================
// Copyright (C) 2021 The C++ Component Model(COMO) Open Source Project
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
#include <pthread.h>
#include "util/comolog.h"
#include "ComoConfig.h"
#include "ComoerrorHelper.h"
#include "ThreadPoolChannelInvoke.h"
#if defined(RPC_OVER_ZeroMQ_SUPPORT)
    #include "ZeroMQ/CZMQUtils.h"
#endif

namespace como {

static ComoEcError g_ecErrors[] = {
    {FUNCTION_SAFETY_CALL_TIMEOUT, "FUNCTION_SAFETY_CALL_TIMEOUT"},                                 // (0, 0x01)
    {FUNCTION_SAFETY_CALL_OUT_OF_MEMORY, "FUNCTION_SAFETY_CALL_OUT_OF_MEMORY"},
#if defined(RPC_OVER_ZeroMQ_SUPPORT)
    {E_ZMQ_FUN_CODE_ERROR, "E_ZMQ_FUN_CODE_ERROR"},
    {ZMQ_BAD_REPLY_DATA, "ZMQ_BAD_REPLY_DATA"},
    {ZMQ_BAD_PACKET, "ZMQ_BAD_PACKET"}
#endif
};

//-------------------------------------------------------------------------
// TPCI : ThreadPoolChannelInvoke
TPCI_Executor::Worker::Worker(AutoPtr<IRPCChannel> channel, AutoPtr<IMetaMethod> method,
                              AutoPtr<IParcel> inParcel, AutoPtr<IParcel> outParcel)
    : mChannel(channel)
    , mMethod(method)
    , mInParcel(inParcel)
    , mOutParcel(outParcel)
    , mWorkerStatus(TPCI_WORKER_TASK_READY)
    , mCond(PTHREAD_COND_INITIALIZER)
    , ec(NOERROR)
{
    pthread_mutex_init(&mMutex, NULL);

    /**
     * The deadline of the one who waits for this Worker - `CProxy`, when the
     * interface declares a "timeout" constant - is measured on
     * CLOCK_MONOTONIC, like every other clock reading here. But a cond that
     * is only statically initialized counts against CLOCK_REALTIME, and a
     * MONOTONIC deadline read on that clock is always in the past: the wait
     * answers ETIMEDOUT at once, and the call is reported as having timed out
     * however quickly it was in fact answered. Measured, 2 s asked for:
     * 0.000 s waited. So the clock of the cond is set here, before anyone
     * can wait on it.
     */
    pthread_condattr_t condAttr;
    if (0 == pthread_condattr_init(&condAttr)) {
        pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);
        pthread_cond_init(&mCond, &condAttr);
        pthread_condattr_destroy(&condAttr);
    }

    clock_gettime(CLOCK_MONOTONIC, &mCreateTime);
}

ECode TPCI_Executor::Worker::Invoke()
{
    return mChannel->Invoke(mMethod, mInParcel, mOutParcel);
}

//-------------------------------------------------------------------------

AutoPtr<TPCI_Executor> TPCI_Executor::sInstance = nullptr;
Mutex TPCI_Executor::sInstanceLock;
AutoPtr<ThreadPoolChannelInvoke> TPCI_Executor::threadPool = nullptr;

AutoPtr<TPCI_Executor> TPCI_Executor::GetInstance()
{
    Mutex::AutoLock lock(sInstanceLock);
    if (nullptr == sInstance) {
        sInstance = new TPCI_Executor();
        if (nullptr != sInstance) {
            threadPool = new ThreadPoolChannelInvoke(
                        ComoConfig::ThreadPoolChannelInvoke_MAX_THREAD_NUM);
        }

        if (nullptr == threadPool) {
            delete sInstance;
            return nullptr;
        }

        ComoerrorHelper::RegisterEcErrors(g_ecErrors,
                                        sizeof(g_ecErrors)/sizeof(ComoEcError));
    }
    return sInstance;
}

int TPCI_Executor::RunTask(AutoPtr<IRPCChannel> channel, AutoPtr<IMetaMethod> method,
                               AutoPtr<IParcel> inParcel, AutoPtr<IParcel> outParcel)
{
    // AddTask(w) and subsequent operations are bare pointer to record
    Worker *w = new Worker(channel, method, inParcel, outParcel);
    if (nullptr == w) {
        return -1;
    }
    return threadPool->AddTask(w);
}

int TPCI_Executor::CleanTask(int pos)
{
    return threadPool->CleanTask(pos);
}

int ThreadPoolChannelInvoke::LookingForReadyWorker()
{
    for (int i = 0;  i < mWorkerList.size();  i++) {
        /**
         * An empty slot is room to put the next task in - that is what
         * `AddTask` takes one for - and not a task of its own. Answering one
         * as work hands the thread a Worker that is not there.
         */
        if (nullptr == mWorkerList[i]) {
            continue;
        }
        if (TPCI_WORKER_TASK_READY == mWorkerList[i]->mWorkerStatus) {
            return i;
        }
    }
    return -1;
}

void *ThreadPoolChannelInvoke::threadFunc(void *threadData)
{
    int i;

    while (true) {
        pthread_mutex_lock(&m_pthreadMutex);

        /**
         * Waited for on a condition - `LookingForReadyWorker()` finding
         * something to do - and not on a flag that was raised when a task
         * arrived. A flag is raised once but is taken down only by a thread
         * on its way to waiting, so one that arrived while every thread was
         * busy stays standing after the work it spoke of has been taken: the
         * next time there is nothing to do, the flag answers for work that is
         * not there, and the pool concludes that it has lost a task and
         * switches itself off - for good, `shutdown` never being taken down
         * again. The condition is asked again under the mutex, so a task that
         * arrives between the asking and the waiting is not missed either.
         */
        i = LookingForReadyWorker();
        while ((i < 0) && (! shutdown)) {
            pthread_cond_wait(&m_pthreadCond, &m_pthreadMutex);
            i = LookingForReadyWorker();
        }

        if (shutdown) {
            pthread_mutex_unlock(&m_pthreadMutex);
            pthread_exit(nullptr);
            return nullptr;
        }

        /**
         * The slot owns the Worker: `AddTask` puts it there and `CleanTask`
         * takes it away, and both delete it. So it is taken here as a bare
         * pointer - held in an `AutoPtr` it was freed the moment this
         * iteration ended, while the slot went on holding the address: the
         * next look for work read a Worker that had been freed, and
         * `CleanTask` then freed it a second time.
         */
        TPCI_Executor::Worker* w = mWorkerList[i];
        w->mWorkerStatus = TPCI_WORKER_TASK_RUNNING;

        pthread_mutex_unlock(&m_pthreadMutex);

        // the w->Invoke() will block until the Channel (dbus, binder, ZeroMQ)
        // finish this Worker. such as: CDBusChannel::Invoke()
        w->ec = w->Invoke();

        /**
         * The answer is published under the mutex of the Worker, `ec` first
         * and then the status, and the signal is sent while it is still held:
         * whoever waits for this Worker wakes on the status and reads `ec`
         * the moment it does, and a signal sent without holding the mutex can
         * land between that waiter testing the status and it starting to
         * wait - and is then lost.
         */
        pthread_mutex_lock(&w->mMutex);
        w->mWorkerStatus = TPCI_WORKER_TASK_FINISH;
        pthread_cond_signal(&(w->mCond));
        pthread_mutex_unlock(&w->mMutex);
    }

    return reinterpret_cast<void*>(NOERROR);
}

//-------------------------------------------------------------------------
// ThreadPoolChannelInvoke
//

bool ThreadPoolChannelInvoke::shutdown = false;
std::vector<TPCI_Executor::Worker*> ThreadPoolChannelInvoke::mWorkerList;   // task list

pthread_mutex_t ThreadPoolChannelInvoke::m_pthreadMutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t ThreadPoolChannelInvoke::m_pthreadCond = PTHREAD_COND_INITIALIZER;

/**
 * constructor of class ThreadPoolChannelInvoke
 *
 * One thread corresponds to an Channel invoke.
 */
ThreadPoolChannelInvoke::ThreadPoolChannelInvoke(int threadNum)
{
    mThreadNum = threadNum;

    /**
     * The single instance is implemented by TPCI_Executor::GetInstance(), and
     * this object is constructed only when COMO_Runtime is started, so dynamic
     * memory can be used.
     */
    mPthreadIds = (pthread_t*)calloc(mThreadNum, sizeof(pthread_t));
    if (nullptr == mPthreadIds) {
        Logger::E("ThreadPoolChannelInvoke", "calloc() error");
        return;
    }

    Logger::D("ThreadPoolChannelInvoke", "pthread_create");
    for (int i = 0;  i < mThreadNum;  i++) {
        /**
         * Joinable, as StopAll() waits for these threads with pthread_join().
         * Joining a detached one is an error: it does not wait at all, and the
         * mutex and the cond it destroys right after would still be in use.
         */
        if (pthread_create(&mPthreadIds[i], nullptr,
                           ThreadPoolChannelInvoke::threadFunc, nullptr) != 0) {
            Logger::E("ThreadPoolChannelInvoke", "pthread_create() error");
            mThreadNum = i;
            break;
        }
    }
}

/*
 * return position in mWorkerList
 */
int ThreadPoolChannelInvoke::AddTask(TPCI_Executor::Worker *task)
{
    int i;
    struct timespec currentTime;
    clock_gettime(CLOCK_MONOTONIC, &currentTime);

    pthread_mutex_lock(&m_pthreadMutex);

    for (i = 0;  i < mWorkerList.size();  i++) {
        if (nullptr == mWorkerList[i]) {
            break;
        }

        // COMO Runtime could set mWorkerStatus as TPCI_WORKER_IDLE
        if (TPCI_WORKER_IDLE == mWorkerList[i]->mWorkerStatus) {
            break;
        }

        if (TPCI_WORKER_TASK_RUNNING == mWorkerList[i]->mWorkerStatus) {
            continue;
        }

        if (1000000000LL * (currentTime.tv_sec - mWorkerList[i]->mCreateTime.tv_sec) +
           /*987654321*/(currentTime.tv_nsec - mWorkerList[i]->mCreateTime.tv_nsec) >
                                                     ComoConfig::TPCI_TASK_EXPIRES) {
            break;
        }
    }
    if (i < mWorkerList.size()) {
        if (nullptr != mWorkerList[i]) {
            delete mWorkerList[i];
        }
        mWorkerList[i] = task;
    }
    else {
        mWorkerList.push_back(task);
    }

    pthread_mutex_unlock(&m_pthreadMutex);
    pthread_cond_signal(&m_pthreadCond);

    return i;
}

int ThreadPoolChannelInvoke::CleanTask(int pos)
{
    if ((pos < 0) || (pos >= mWorkerList.size())) {
        return -1;
    }

    pthread_mutex_lock(&m_pthreadMutex);
    delete mWorkerList[pos];
    mWorkerList[pos] = nullptr;
    pthread_mutex_unlock(&m_pthreadMutex);

    return pos;
}

int ThreadPoolChannelInvoke::StopAll()
{
    if (shutdown) {
        return -1;
    }

    /**
     * `shutdown` is read by a thread that holds the mutex, so it is written
     * holding it as well, and the broadcast is sent while it is still held:
     * sent afterwards it can land between that thread asking whether there is
     * work and it starting to wait, and then there is nobody left to wake it
     * and the join below waits for a thread that is gone.
     */
    pthread_mutex_lock(&m_pthreadMutex);
    shutdown = true;
    pthread_cond_broadcast(&m_pthreadCond);
    pthread_mutex_unlock(&m_pthreadMutex);

    for (int i = 0;  i < mThreadNum;  i++) {
        pthread_join(mPthreadIds[i], nullptr);
    }

    free(mPthreadIds);
    mPthreadIds = nullptr;

    /**
     * Give the task being processed a chance to destruct, perhaps some tasks
     * need to be destructed to clean up the environment.
     */
    for (int i = 0;  i < mWorkerList.size();  i++) {
        if (nullptr != mWorkerList[i]) {
            delete mWorkerList[i];
            mWorkerList[i] = nullptr;
        }
    }

    pthread_mutex_destroy(&m_pthreadMutex);
    pthread_cond_destroy(&m_pthreadCond);

    return 0;
}

int ThreadPoolChannelInvoke::GetTaskListSize()
{
    return mWorkerList.size();
}

} // namespace como
