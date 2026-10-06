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

#ifndef __COMO_CONFIG_H__
#define __COMO_CONFIG_H__

#include <map>
#include <string>
#include "comotypes.h"
#include "mutex.h"
#include "MemPool.h"

namespace como {

// CPU, DSA(Domain Specific Architecture)
using CpuInvokeDsa = ECode(*)(
    /* [in] */ HANDLE func,
    /* [in] */ Byte* params,
    /* [in] */ Integer paramNum,
    /* [in] */ Integer stackParamNum,
    /* [in] */ struct ParameterInfo* paramInfos);

#define MAX_DSA_IN_ONE_SYSTEM   2
#define ENABLE_RUNTIME_LOGGER   1


class ServerNodeInfo {
public:
    ServerNodeInfo();

    void *socket;
    std::string endpoint;
    int inChannel;
};


// FSCP: Function Safety Computing Platform
typedef struct tagFSCP_MEM_AREA_INFO {
    size_t mem_size;        // Size of space to be managed
    void  *base;            // Base address of space to be managed
    size_t allocated;       // Allocated size
} FSCP_MEM_AREA_INFO;

class COM_PUBLIC ComoConfig
{
public:
    ComoConfig();

    static std::string AddZeroMQEndpoint(std::string serverName, std::string endpoint);
    static std::string GetZeroMQEndpoint(std::string serverName);

    // REM in ThreadPoolExecutor::Worker::Run():
    /**
     * The threads that read the connections of this process, and so how many
     * of them are read at one time. One reads every connection the process
     * has, so this is not one per component published: the components of one
     * process are read by the same few threads whatever their number.
     */
    static int ThreadPool_MAX_DBUS_DISPATCHER;

    /**
     * The threads that answer the invokes a dbus dispatcher hands over, and
     * so how many invokes one service answers at one time.
     *
     * They are not taken from the pool the dispatchers run on: a dispatcher's
     * Run() is the loop that reads the connection and does not return, so a
     * thread given to one is given away for as long as the process lives.
     * Nor does any thread of another pool answer them: a task a pool is given
     * is answered by the threads of that pool, and no other.
     */
    static int ThreadPool_MAX_STUB_INVOKE;

    static int  DBUS_CONNECTION_MAX_NUM;
    static long DBUS_BUS_CHECK_EXPIRES_PERIOD;
    static long DBUS_BUS_SESSION_EXPIRES;

    /**
     * How many connections to the bus this process keeps to make its calls
     * on, and so how many calls it can have out at one time.
     *
     * It is not the number of threads that make the calls on a proxy. Those
     * threads make every call of that kind, and they are most of the calls a
     * process makes, but asking whether a peer is still there, letting one
     * go, and asking for the metadata of a component are made by whatever
     * thread asks - a zmq actor asks for metadata - and a call that is not
     * made by one of those threads waits for a connection just the same. It
     * wants to be at least ThreadPoolChannelInvoke_MAX_THREAD_NUM, and a
     * little over it.
     */
    static int  DBUS_CLIENT_CONNECTION_MAX_NUM;

    /**
     * How many ZMQ_REQ sockets one thread keeps: one per endpoint it speaks
     * to, and no more than this many. Past that, the one that was asked for
     * longest ago is closed and a socket for the new endpoint takes its place
     * - see PerThreadRequestSockets in CZMQChannel.cpp.
     *
     * It is not a limit on the peers one may talk to: it is a limit on how
     * many connections one thread holds open at once. A peer that is no
     * longer spoken to is reconnected to when it is spoken to again, and a
     * peer that comes back on another port is another endpoint - which is
     * exactly why this number has to be bounded: without it, a process that
     * meets many peers holds one connection per peer it ever met, forever.
     *
     * Small on purpose, because what it bounds is per thread: eight threads
     * that each keep eight sockets is sixty-four connections for a process
     * that is talking to six peers. Four is room enough for the peers one
     * call is made to at a time, and a fifth peer costs one reconnect -
     * which is what an unbounded cache would have cost nothing but a file
     * descriptor it never gave back.
     *
     * What a thread keeps is its own, so closing one is safe; a socket a call
     * is being made on is never the one given up.
     */
    static int  ZMQ_REQUEST_SOCKET_MAX_NUM;

    /**
     * Given up by a thread for room, not because it broke, and kept in case
     * that thread speaks to the endpoint again - which costs nothing, while
     * asking libzmq for a new socket costs file descriptors. Bounded because
     * each one of them is still an open socket.
     */
    static int  ZMQ_REQUEST_SOCKET_RETIRED_MAX_NUM;

    /**
     * How long an endpoint whose socket broke is left without a new one. A
     * peer that is down is asked about every few milliseconds by whoever is
     * watching for it, and making a socket for each of those questions is
     * what used to run this process out of file descriptors. Zero asks for
     * one socket per question, which is the old behaviour.
     */
    static int  ZMQ_RECONNECT_COOLDOWN_MS;

    /**
     * How long a socket waits, when it is closed, for messages it has not
     * managed to send. libzmq's own default is -1: wait forever. That turns
     * out to be the wrong answer for every socket here, because the sockets
     * this runtime gives up are precisely the ones that have an unanswered
     * request behind them - a peer that stopped answering, a request whose
     * reply never came. With the default, closing such a socket does not give
     * back a single one of its descriptors, and taking the context down
     * blocks on those same messages without end.
     *
     * Zero says what is meant: a socket closed in that state has nothing to
     * say to anybody, and whatever it still holds is dropped. Somebody who
     * means to give messages a bounded chance instead of none can raise it.
     */
    static int  ZMQ_LINGER_MS;

    /**
     * How long a method call waits for its reply, in milliseconds. The calls
     * used to pass -1, which asks libdbus for its own default (25 seconds, as
     * measured) and thereby hides the timeout: nobody reading the call site can
     * tell how long it waits, and it cannot be changed at runtime. Spelled out
     * here it is visible and adjustable; the value is libdbus's default.
     */
    static int  DBUS_METHOD_CALL_TIMEOUT;
    // TPCI: Thread Pool Channel Invoke
    static Long TPCI_TASK_EXPIRES;
    // TPZA: Thread Pool ZMQ Actor
    static Long TPZA_TASK_EXPIRES;

    /**
     * What a call that declares no deadline of its own is given. An
     * interface may say how long a call of it is worth waiting for - its
     * `timeout` in the cdl - and when it says nothing, this is what its
     * calls are given. In microseconds, which is the unit the timeout an
     * interface declares is in.
     */
    static Long CALL_TIMEOUT_DEFAULT_USEC;

    /**
     * How long one zmq receive waits before it gives up with EAGAIN, and so
     * the window a worker that has nothing to answer wakes up in: receiving
     * is retried down in the transport, so this is also what one retry costs
     * a call whose peer has stopped answering. In milliseconds.
     */
    static int ZMQ_RCV_TIMEOUT_MS;

    static char *localhostTcpEndpoint;
    static char *localhostInprocEndpoint;

    /**
     * How many calls a process can have on the way at one time.
     *
     * A call made through a proxy is not made by the thread that asked for
     * it: it is given to one of these threads - which is what lets it be
     * given a deadline - and the thread that asked waits for it. What is
     * asked for more than this is waited for, and a wait longer than the
     * deadline is a call that fails.
     */
    static int ThreadPoolChannelInvoke_MAX_THREAD_NUM;
    static int Logger_sLevel;

    static int ThreadPoolZmqActor_MAX_THREAD_NUM;
    static int ThreadPoolZmqActor_RC_THREAD_NUM;

    static int MAX_SIZE_WorkerList;

    static CpuInvokeDsa cpuInvokeDsa[MAX_DSA_IN_ONE_SYSTEM];

    static std::map<std::string, ServerNodeInfo*> ServerNameEndpointMap;

    static Mutex CZMQUtils_ContextLock;

    static FSCP_MEM_AREA_INFO FscpMemAreaInfo[];
    static int numFscpMemAreaInfo;

    static std::string sPhxPaxosDataPath;

    static int POOL_SIZE_Parcel;
    static int POOL_SIZE_InterfacePack;
    static int POOL_SIZE_Channel;
    static int POOL_SIZE_Proxy;
    static int POOL_SIZE_InterfaceProxy;

    static CMemPoolSet::MemPoolItem itemsSharedBuffer[];
    static int numSharedBuffer;
    static int unitNumGeneralBuffer;
    static int unitSizeGeneralBuffer;

    static int MAX_SIZE_Parcel;

    static constexpr int ZMQ_SOCKETS_HEAPSIZE = (1 << 10);   // 1KB
};

// defined in VerifiedU64Pointer.cpp
extern int gUnfixedMemError;
extern int gFixedMemError;

} // namespace como

#endif // __COMO_CONFIG_H__
