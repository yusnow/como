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
    {RPC_CALL_TIMEOUT, "RPC_CALL_TIMEOUT"},                                 // (0, 0x01)
    {RPC_CALL_OUT_OF_MEMORY, "RPC_CALL_OUT_OF_MEMORY"},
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

TPCI_Executor::Worker::~Worker()
{
    pthread_cond_destroy(&mCond);
    pthread_mutex_destroy(&mMutex);
}

ECode TPCI_Executor::Worker::Invoke()
{
    return mChannel->Invoke(mMethod, mInParcel, mOutParcel);
}

//-------------------------------------------------------------------------

AutoPtr<TPCI_Executor> TPCI_Executor::sInstance = nullptr;
pthread_mutex_t TPCI_Executor::sInstanceLock = PTHREAD_MUTEX_INITIALIZER;
AutoPtr<ThreadPoolChannelInvoke> TPCI_Executor::threadPool = nullptr;

AutoPtr<TPCI_Executor> TPCI_Executor::GetInstance()
{
    pthread_mutex_lock(&sInstanceLock);
    if (nullptr == sInstance) {
        sInstance = new TPCI_Executor();
        if (nullptr != sInstance) {
            threadPool = new ThreadPoolChannelInvoke(
                        ComoConfig::ThreadPoolChannelInvoke_MAX_THREAD_NUM);
        }

        if (nullptr == threadPool) {
            /**
             * Letting go of the instance is what takes it away - it was given
             * a reference of its own when it was put here, and deleting it out
             * from under the pointer that holds it would leave every caller
             * after this one looking at a TPCI_Executor that is gone.
             */
            sInstance = nullptr;
            pthread_mutex_unlock(&sInstanceLock);
            return nullptr;
        }

        ComoerrorHelper::RegisterEcErrors(g_ecErrors,
                                        sizeof(g_ecErrors)/sizeof(ComoEcError));
    }
    pthread_mutex_unlock(&sInstanceLock);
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

AutoPtr<TPCI_Executor::Worker> TPCI_Executor::GetWorker(int pos)
{
    return threadPool->GetWorker(pos);
}

int TPCI_Executor::CleanTask(int pos, Worker* task)
{
    return threadPool->CleanTask(pos, task);
}

int ThreadPoolChannelInvoke::LookingForReadyWorker()
{
    for (int i = 0;  i < mWorkerList.size();  i++) {
        /**
         * An empty slot is room to put the next task in - that is what
         * `AddTask` takes one for - and not a task of its own. Answering one
         * as work hands the thread a Worker that is not there.
         */
        if (nullptr == mWorkerList[i].Get()) {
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
         * A reference of this thread's own on the Worker it is about to run.
         * The slot is the owner, but it gives a slot away again - `AddTask`
         * to the next task, `CleanTask` to nobody - and it may well do that
         * while this thread is in the middle of `Invoke()`: with only the
         * slot's reference to keep it, the Worker would go while this thread
         * was still writing the answer into it.
         */
        AutoPtr<TPCI_Executor::Worker> w = mWorkerList[i];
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
std::vector<AutoPtr<TPCI_Executor::Worker>> ThreadPoolChannelInvoke::mWorkerList;   // task list

/**
 * The ids of the threads the pool is running, in this translation unit as well
 * as in the object that started them - see the constructor.
 */
static std::vector<pthread_t> sThreadIds;

/**
 * What stops the threads when the process leaves without having asked the pool
 * to stop.
 *
 * `mWorkerList` is one of this translation unit's statics, so it is destroyed
 * when the library is unloaded, and a thread of the pool is still waiting on
 * `m_pthreadCond` while that happens unless something stops it: the list is
 * walked by the thread that is given work out of it, and every Worker in it is
 * let go of as it is destroyed - under a thread that is holding one, or is
 * about to be given one. Crashing the process on its way out is what that
 * looks like.
 *
 * Defined after `mWorkerList` and after `sThreadIds`, and that is what makes
 * it work: within one translation unit the statics are destroyed in the
 * reverse order of their definitions, so this is destroyed before the list it
 * has to empty and before the ids it has to wait for. An `atexit` handler is
 * no good here - the handlers all run before the library's own destructors.
 */
static struct StopTheThreadsWhenTheProcessLeaves {
    ~StopTheThreadsWhenTheProcessLeaves() {
        (void)ThreadPoolChannelInvoke::StopThreadsHeldByThisProcess();
    }
} sStopTheThreads;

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

        /**
         * Written down here as well, for the moment the process leaves without
         * having been asked to stop: by then the object - and the memory its
         * own copy of the ids lives in - may be gone, and waiting for a thread
         * through a copy that is gone waits for nothing.
         */
        sThreadIds.push_back(mPthreadIds[i]);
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
        if (nullptr == mWorkerList[i].Get()) {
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
    /**
     * Letting go of the Worker that was in the slot - if there was one - is
     * all that putting this one there takes. It used to be `delete`d here,
     * which freed a Worker that another thread was still running, or that the
     * caller of it was still waiting for.
     */
    if (i < mWorkerList.size()) {
        mWorkerList[i] = task;
    }
    else {
        mWorkerList.push_back(task);
    }

    pthread_mutex_unlock(&m_pthreadMutex);
    pthread_cond_signal(&m_pthreadCond);

    return i;
}

AutoPtr<TPCI_Executor::Worker> ThreadPoolChannelInvoke::GetWorker(int pos)
{
    AutoPtr<TPCI_Executor::Worker> worker;

    pthread_mutex_lock(&m_pthreadMutex);
    if ((pos >= 0) && (pos < mWorkerList.size())) {
        worker = mWorkerList[pos];
    }
    pthread_mutex_unlock(&m_pthreadMutex);

    return worker;
}

int ThreadPoolChannelInvoke::CleanTask(int pos, TPCI_Executor::Worker *task)
{
    if ((pos < 0) || (pos >= mWorkerList.size())) {
        return -1;
    }

    pthread_mutex_lock(&m_pthreadMutex);
    /**
     * What is taken out of the slot is the Worker this was asked for, and
     * only that one. A slot is given away again as soon as it is free - to
     * the next task that `AddTask` has no room for - so by the time a caller
     * comes back with the position it was given, another task may be sitting
     * in it. Taking that one out drops a task on the floor whose caller is
     * waiting for it, which is not what was asked for here.
     *
     * Nothing is freed: the slot lets go of its reference, and the Worker
     * goes when the last of them does - which may well be after this, a
     * thread still being in the middle of running it.
     */
    if (task == mWorkerList[pos].Get()) {
        mWorkerList[pos] = nullptr;
    }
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
        mWorkerList[i] = nullptr;
    }

    pthread_mutex_destroy(&m_pthreadMutex);
    pthread_cond_destroy(&m_pthreadCond);

    return 0;
}

int ThreadPoolChannelInvoke::StopThreadsHeldByThisProcess()
{
    /**
     * StopAll() has been here already: it raised the same flag, waited for
     * these same threads and let go of what it owns. Joining a thread twice is
     * not a thing to do, so there is nothing left to do.
     */
    if (shutdown) {
        return 0;
    }

    /**
     * The flag is read by a thread that holds the mutex, so it is written
     * holding it, and the broadcast is sent while it is still held: sent
     * afterwards it can land between that thread asking whether there is work
     * and it starting to wait, and then there is nobody left to wake it and
     * the join below waits for a thread that will not come back.
     */
    pthread_mutex_lock(&m_pthreadMutex);
    shutdown = true;
    pthread_cond_broadcast(&m_pthreadCond);
    pthread_mutex_unlock(&m_pthreadMutex);

    for (pthread_t id : sThreadIds) {
        pthread_join(id, nullptr);
    }
    sThreadIds.clear();

    /**
     * Nothing of the object is touched: the mutex and the cond are left as they
     * are for the process to take with it, and the slots are emptied because
     * the list they are in is about to be destroyed - a Worker let go of here
     * is one no thread is waiting for any more, every one of them having been
     * waited for above.
     */
    pthread_mutex_lock(&m_pthreadMutex);
    for (int i = 0;  i < mWorkerList.size();  i++) {
        mWorkerList[i] = nullptr;
    }
    pthread_mutex_unlock(&m_pthreadMutex);

    return 0;
}

int ThreadPoolChannelInvoke::GetTaskListSize()
{
    pthread_mutex_lock(&m_pthreadMutex);
    int size = mWorkerList.size();
    pthread_mutex_unlock(&m_pthreadMutex);

    return size;
}

} // namespace como
