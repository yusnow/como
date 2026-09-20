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

    class Worker : public LightRefBase
    {
    public:
        Worker(
            /* [in] */ Runnable* task,
            /* [in] */ ThreadPoolExecutor* owner);

        ECode Run();

        AutoPtr<Runnable>   mTask;
        ThreadPoolExecutor *mOwner;
        Mutex               mLock;
        ECode               mEc;
    };

    static AutoPtr<ThreadPoolExecutor> GetInstance();
    static AutoPtr<ThreadPool> threadPool;

    int RunTask(
        /* [in] */ Runnable* task);

private:
    static AutoPtr<ThreadPoolExecutor> sInstance;
    static Mutex sInstanceLock;
};

class ThreadPool : public LightRefBase
{
private:
    // The task list is built the first time it is asked for, and not by the
    // static initialization of the file it lives in: a thread started by
    // the static initialization of another file asks for it, and which of
    // the two runs first is not something the language says.
    static ArrayList<ThreadPoolExecutor::Worker*>& GetWorkerList();

    static bool mShutdown;

#ifdef COMO_FUNCTION_SAFETY_RTOS
    pthread_t mPthreadIds[sizeof(ComoContext::gThreadsWorking)];
#else
    pthread_t *mPthreadIds;
#endif

    static pthread_mutex_t m_pthreadMutex;
    static pthread_cond_t m_pthreadCond;

protected:
    static void *threadFunc(void *threadData);

public:

    /**
     * most thread number
     *
     * After the construct of this class returns, if mThreadNum is negative,
     * the construct was unsuccessful.
     */
    int mThreadNum;

    static int mRuningWorkerSize;

    ThreadPool(int threadNum = 10);
    ~ThreadPool();
    static int AddTask(ThreadPoolExecutor::Worker *task);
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

} // namespace como

#endif // __COMO_THREADPOOLEXECUTOR_H__
