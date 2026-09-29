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

#ifndef __COMO_THREADPOOLEXECUTOR_H__
#define __COMO_THREADPOOLEXECUTOR_H__

#include "comotypes.h"
#include "comoref.h"
#include "util/arraylist.h"
#include "util/mutex.h"

namespace como {

class ThreadPool;

class ThreadPoolExecutor : public LightRefBase
{
public:
    class Runnable : public LightRefBase
    {
    public:
        virtual ECode Run() = 0;
    };

    /**
     * A task together with what is needed to run it on a thread of a pool.
     *
     * There is no executor here to own it: pools are not one for the whole
     * runtime any more, and a task is given to the pool that is to answer it.
     */
    class Worker : public LightRefBase
    {
    public:
        Worker(
            /* [in] */ Runnable* task);

        ECode Run();

        AutoPtr<Runnable>   mTask;
        Mutex               mLock;
        ECode               mEc;
    };
};

class ThreadPool : public LightRefBase
{
private:
    /**
     * The tasks given to this pool that none of its threads has taken yet.
     *
     * It is one list per pool, and not one list for every pool: the number
     * of threads a pool is made with is what says how many of its tasks are
     * answered at one time, and a task this pool was given is not to be
     * answered by a thread of another pool that happens to be waiting - the
     * invoke pool is made with four threads so that four invokes are in the
     * object at one time, which is not what it asks for if the threads of
     * the dispatcher pool come and answer its tasks too.
     */
    ArrayList<ThreadPoolExecutor::Worker*> mWorkerList;

    /**
     * Whether the threads of this pool are to leave their loops. It is not
     * one for every pool: stopping one pool is not to stop the threads of
     * another, whose tasks are still being given to it.
     */
    bool mShutdown;

#ifdef COMO_FUNCTION_SAFETY_RTOS
    pthread_t mPthreadIds[sizeof(ComoContext::gThreadsWorking)];
#else
    pthread_t *mPthreadIds;
#endif

    pthread_mutex_t m_pthreadMutex;
    pthread_cond_t m_pthreadCond;

protected:
    /**
     * `threadData` is the pool the thread belongs to: which list it takes
     * its tasks from, and which shutdown to watch, is not the same for every
     * thread.
     */
    static void *threadFunc(void *threadData);

public:

    /**
     * most thread number
     *
     * After the construct of this class returns, if mThreadNum is negative,
     * the construct was unsuccessful.
     */
    int mThreadNum;

    int mRuningWorkerSize;

    ThreadPool(int threadNum = 10);
    ~ThreadPool();
    int AddTask(ThreadPoolExecutor::Worker *task);
    int StopAll();
};

/**
 * Stop the dbus side of the runtime: the dispatcher threads are asked to leave
 * their loops and to close the connection each of them registered, and
 * WaitDBusServiceShutdown() waits until they are really out.
 *
 * They are declared here, and not in CDBusChannel.h, because the translation
 * unit that stops the whole runtime (comorpc.cpp) does not have the dbus
 * headers on its include path. Both are implemented in CDBusChannel.cpp, next
 * to the dispatcher loop they act on.
 */
void ShutdownDBusService();

Boolean WaitDBusServiceShutdown(
    /* [in] */ int milliseconds);

/**
 * Stop the pools the dbus side of the runtime runs on: the dispatchers' and
 * the one that answers the invokes. Both are declared here for the reason the
 * two above are, and both are implemented in CDBusChannel.cpp, next to the
 * pool each of them stops.
 */
void StopDBusPools();

} // namespace como

#endif // __COMO_THREADPOOLEXECUTOR_H__
