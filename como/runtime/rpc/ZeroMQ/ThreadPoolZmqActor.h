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

#ifndef __COMO_THREADPOOLZMQACTOR_H__
#define __COMO_THREADPOOLZMQACTOR_H__

#include <atomic>
#include <vector>
#include "zmq.h"
#include "comoobj.h"
#include "comotypes.h"
#include "comoref.h"
#include "util/arraylist.h"
#include "util/mutex.h"
#include "comoerror.h"
#include "CZMQChannel.h"

namespace como {

// If the message has been processed, returned 0
using HANDLE_MESSAGE_FUNCTION = ECode(*)(HANDLE,Integer,void *,zmq_msg_t&);

/*
+==ThreadPoolZmqActor==+== thread pool
|                      |
| TPZA_Executor ^^^^^^^|^^ thread
|                      |
| TPZA_Executor (1)  --+----> Worker ... Worker ... Worker ......
| TPZA_Executor (2)  --+----> Worker ... Worker ... Worker ......
|                      |
|       ......         |
|                      |
+======================+
*/

class ThreadPoolZmqActor;
enum WORKER_STATUS {
    WORKER_TASK_READY,
    WORKER_TASK_RUNNING,
    WORKER_TASK_DAEMON_RUNNING,
    WORKER_TASK_FINISH
};

// TPZA: Thread Pool ZeroMQ Actor
class TPZA_Executor : public LightRefBase
{
public:
    class Worker : public Object
    {
    public:
        Worker(CZMQChannel *channel, AutoPtr<IStub> stub, std::string& endpoint);
        ~Worker();

    public:
        std::string     mEndpoint;
        Long            mChannel;
        AutoPtr<IStub>  mStub;
        struct timespec lastAccessTime;
        int             mWorkerStatus;

        Long state;
    };

public:
    static AutoPtr<TPZA_Executor> GetInstance();

    int RunTask(
        /* [in] */ AutoPtr<TPZA_Executor::Worker> task);

    int CleanTask(int posWorkerList);

    int SetDefaultHandleMessage(HANDLE_MESSAGE_FUNCTION func);

    static HANDLE_MESSAGE_FUNCTION defaultHandleMessage;

    /**
     * Plain pointers, and zero without being told so.
     *
     * What these two are held in used to be an AutoPtr, and an AutoPtr is built
     * by a constructor: the initialization of these very statics therefore ran
     * as part of this translation unit's turn - which, for a caller that asked
     * for the pool before main() (the Remote factory is a global object of
     * another translation unit and does exactly that), came AFTER the pool had
     * already been built, and put the pointer back to nothing. The pool built
     * before main() was then nobody's: no pointer to it anywhere, its threads
     * running for good and walking the list below, which nobody could tell
     * them to stop doing - and a second pool was built for everybody else.
     *
     * A pointer to nothing is put in place before anything runs, and nothing
     * ever writes over it: what is built first is what everybody gets.
     */
    static ThreadPoolZmqActor* threadPool;

private:
    static TPZA_Executor* sInstance;
    static Mutex sInstanceLock;
};

/**
 * ThreadPoolZmqActor is a reactor
 *
 * "reactor" is a deterministic model for the simultaneous computation of a
 * reaction system. If, given an initial state and a set of inputs, the system
 * has only one possible behavior, it is deterministic, which has the following
 * advantages:
 *   - it is testable and easier to trace
 *   - Makes simulation more useful
 *   - Makes validation easier to scale
 *
 * The system must define "state", "input", and "behavior". If the concept of
 * "action" includes the time of action, then no modern programming language
 * computer program is deterministic. The dominant parallel and distributed
 * programming paradigm has abandoned determinism: "Everything is asynchronous"
 *
 * Reactor is a "sparse synchronization" model that facilitates componentization
 * and allows for distributed execution, establishing relationships between
 * events across timelines and allowing:
 *   - Build programs that respond predictably to unpredictable external events;
 *   - Set deadlines that can be controlled;
 *   - Maintaining deterministic distributed execution semantics under
 *     quantifiable assumptions.
 *
 * Reactor model development includes:
 *   - Formalization of Reactor - a deterministic model for concurrent
 *     computation of reactor systems
 *   - Implement an effective runtime system for Reactor
 */
/**
 * COM_PUBLIC because a test asks the list of workers about who is holding one
 * (test/bug_hunting/zeromq), and this tree hides everything a class is not
 * marked with - see CZMQUtils, exported for the same reason.
 */
class COM_PUBLIC ThreadPoolZmqActor : public LightRefBase
{
public:
    static std::vector<TPZA_Executor::Worker*> mWorkerList;     // task list
    /**
     * Whether the manager has been asked to look at the list: written by
     * whoever hands a body in (under the mutex) and set again by the
     * constructor after the manager thread is already up, so it is an atomic
     * rather than a plain bool (measured with TSan: the constructor's write and
     * the manager's read under the mutex were reported as a data race).
     */
    static std::atomic<bool> signal_;

    /**
     * Says whether a worker was found, and for `isDaemon` hands out a reference
     * of the caller's own - see the body for why the caller cannot lean on the
     * one the list holds.
     */
    static Boolean PickWorkerByChannelHandle(
            /* [in] */ HANDLE hChannel,
            /* [in] */ bool isDaemon,
            /* [out] */ AutoPtr<TPZA_Executor::Worker>& worker);
    // After the construct of this class returns, if mThreadNum is negative,
    // the construct was unsuccessful.
    int         mThreadNum;         // most thread number

private:
    /**
     * Nothing tells the threads of this pool to stop but StopAll(), and a
     * process that never calls it leaves them running while the process takes
     * itself apart - the manager goes on walking mWorkerList after the list is
     * gone.
     *
     * This is built and destroyed as part of this translation unit, and it is
     * defined just after mWorkerList, so that it is destroyed just before it:
     * the threads are waited for while there is still a list for them to walk.
     * An exit handler registered with atexit() is no good here - those run
     * after the library's own destructors have already been through, which is
     * where the list is taken apart.
     */
    struct StopTheThreadsWhenTheProcessLeaves {
        ~StopTheThreadsWhenTheProcessLeaves();
    };
    static StopTheThreadsWhenTheProcessLeaves sStopTheThreads;

    /**
     * Set by whoever stops the runtime and looked at by the manager and the
     * handler threads, some of them with no lock to hold it: an atomic, so that
     * what one thread writes is what the others read (measured with TSan: a
     * plain bool was a data race between the last breath of the process and the
     * manager's look at it).
     */
    static std::atomic<bool> shutdown;
    pthread_t   pthread_id_Manager;
#ifdef COMO_FUNCTION_SAFETY_RTOS
    pthread_t  pthread_id_HandleMessage[ComoConfig::ThreadPoolZmqActor_MAX_THREAD_NUM];
#else
    pthread_t  *pthread_id_HandleMessage;
#endif

public:
    static void *threadManager(void *threadData);
    static void *threadHandleMessage(void *threadData);
    static pthread_mutex_t pthreadMutex;
    static pthread_cond_t pthreadCond;

    ThreadPoolZmqActor();

    static int AddTask(
        /* [in] */ AutoPtr<TPZA_Executor::Worker> task);

    static int CleanTask(int posWorkerList);
    static ECode CleanWorkerByChannelHandle(HANDLE hChannel);
    int StopAll();
    int GetTaskListSize();
};

} // namespace como

#endif // __COMO_THREADPOOLZMQACTOR_H__
