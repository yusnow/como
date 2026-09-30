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

#ifndef __COMO_THREADPOOLCHANNELINVOKE_H__
#define __COMO_THREADPOOLCHANNELINVOKE_H__

#include <vector>
#include "comoobj.h"
#include "comotypes.h"
#include "comoref.h"
#include "util/arraylist.h"
#include "util/mutex.h"
#include "comoerror.h"

namespace como {

constexpr ECode RPC_CALL_TIMEOUT = MAKE_COMORT_ECODE(1, 0x1);
constexpr ECode RPC_CALL_OUT_OF_MEMORY = MAKE_COMORT_ECODE(1, 0x2);

/**
 * The names these two went by before, kept here so that code written against
 * any of them still builds. The names they carry now say whose they are,
 * which is what the old ones did not.
 */
constexpr ECode CALL_TIMEOUT = RPC_CALL_TIMEOUT;

constexpr ECode FUNCTION_SAFETY_CALL_TIMEOUT = RPC_CALL_TIMEOUT;

constexpr ECode FUNCTION_SAFETY_CALL_OUT_OF_MEMORY = RPC_CALL_OUT_OF_MEMORY;

class ThreadPoolChannelInvoke;
enum TPCI_WORKER_STATUS {
    TPCI_WORKER_IDLE = 0,
    TPCI_WORKER_TASK_READY,
    TPCI_WORKER_TASK_RUNNING,
    TPCI_WORKER_TASK_FINISH
};

// TPCI: Thread Pool Channel Invoke
class TPCI_Executor
    : public LightRefBase
{
public:
    class Worker
        : public Object
    {
    public:
        Worker(AutoPtr<IRPCChannel> channel, AutoPtr<IMetaMethod> method,
                         AutoPtr<IParcel> inParcel, AutoPtr<IParcel> outParcel);

        /**
         * The mutex and the cond are made in the constructor, so they are
         * unmade here. There is a place for this only because the Worker is
         * now held by reference - see `ThreadPoolChannelInvoke::mWorkerList` -
         * which is what says when the last of them has let go.
         */
        ~Worker();

        ECode Invoke();

    public:
        AutoPtr<IRPCChannel> mChannel;
        AutoPtr<IMetaMethod> mMethod;
        AutoPtr<IParcel>     mInParcel;
        AutoPtr<IParcel>     mOutParcel;
        pthread_mutex_t      mMutex;
        pthread_cond_t       mCond;
        struct timespec      mCreateTime;
        int                  mWorkerStatus;
        ECode                ec;
    };

public:
    static AutoPtr<TPCI_Executor> GetInstance();
    static AutoPtr<TPCI_Executor> sInstance;
    static AutoPtr<ThreadPoolChannelInvoke> threadPool;

    int RunTask(AutoPtr<IRPCChannel> channel, AutoPtr<IMetaMethod> method,
                         AutoPtr<IParcel> inParcel, AutoPtr<IParcel> outParcel);

    /**
     * A reference of the caller's own on the Worker it was given, so that the
     * taking of the slot back - `CleanTask`, or `AddTask` giving the slot to
     * somebody else - cannot pull it away while the caller waits for it.
     */
    AutoPtr<Worker> GetWorker(int posWorkerList);

    int CleanTask(int posWorkerList, Worker* task);

private:
    /**
     * A plain pthread mutex, and not the `Mutex` of the runtime: this file is
     * compiled into the test that exercises the pool, and that test is linked
     * against the runtime rather than being part of it - the `Mutex` of the
     * runtime is not one a build with hidden visibility lets anybody outside
     * the library call.
     */
    static pthread_mutex_t sInstanceLock;
};

class ThreadPoolChannelInvoke
    : public LightRefBase
{
public:
    /**
     * The slots. A slot holds a reference of the Worker that is in it, and
     * that reference is what makes it the owner: `AddTask` puts one there and
     * `CleanTask` takes one out, and neither of them frees anything - the
     * Worker goes when the last reference to it does, whether that is the
     * slot, the thread that is running it, or the caller that is waiting for
     * it. It used to be a bare pointer every one of those three could `delete`,
     * which is how a Worker that was still being run came to be freed.
     */
    static std::vector<AutoPtr<TPCI_Executor::Worker>> mWorkerList;     // task list

private:
    int         mThreadNum;         // Maximum number of threads
    pthread_t  *mPthreadIds;

    static bool shutdown;
    static pthread_mutex_t m_pthreadMutex;
    static pthread_cond_t m_pthreadCond;

protected:
    static void *threadFunc(void *threadData);
    static int LookingForReadyWorker();

public:
    ThreadPoolChannelInvoke(int threadNum = 10);
    static AutoPtr<TPCI_Executor::Worker> GetWorker(int posWorkerList);
    static int AddTask(TPCI_Executor::Worker *task);
    static int CleanTask(int posWorkerList, TPCI_Executor::Worker *task);
    int StopAll();

    /**
     * Stop the threads of the pool and wait for them, without touching
     * anything of the object that started them.
     *
     * This is what the process needs when it leaves without having been asked
     * to stop: see StopTheThreadsWhenTheProcessLeaves in
     * ThreadPoolChannelInvoke.cpp. StopAll() is a member and it frees what the
     * object owns - its copy of the thread ids, the mutex and the cond - and
     * none of that is safe to reach from a static destructor, least of all
     * from one that may run after the object is gone.
     */
    static int StopThreadsHeldByThisProcess();
    int GetTaskListSize();
};

} // namespace como

#endif // __COMO_THREADPOOLCHANNELINVOKE_H__
