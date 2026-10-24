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

#ifndef __CZMQUTILS_H__
#define __CZMQUTILS_H__

#include <atomic>
#include <string>
#include <pthread.h>
#include "zmq.h"
#include "comotypes.h"
#include "comoref.h"
#include "mutex.h"

namespace como {

class ZmqFunCode {
public:
    enum  : std::uint16_t {
        GetComponentMetadata = 0x0,
        Method_Invoke        = 0x0101U,
        Actor_IsPeerAlive    = 0x0102U,
        Object_Release       = 0x0103U,
        ReleasePeer          = 0x0104U,
        AddService           = 0x0201U,
        GetService           = 0x0202U,
        RemoveService        = 0x0203U,
        RuntimeMonitor       = 0x0301U,
        AnswerECode          = 0x1111U
    };
};

/**
 * These ECode ecErrors are registered in ThreadPoolChannelInvoke.cpp
 */
constexpr ECode E_ZMQ_FUN_CODE_ERROR = MAKE_COMORT_ECODE(0, 0xE0U);
constexpr ECode ZMQ_BAD_REPLY_DATA = MAKE_COMORT_ECODE(0, 0xE1U);
constexpr ECode ZMQ_BAD_PACKET = MAKE_COMORT_ECODE(0, 0xE2U);

#pragma pack(1)
typedef struct tagCOMO_ZMQ_RPC_MSG_HEAD {
    HANDLE  hChannel;
    Integer eCode;      // eventCode, ECode
    Long crc64;
    Integer msgSize;
} COMO_ZMQ_RPC_MSG_HEAD;
#pragma pack()

class EndpointSocket {
public:
    EndpointSocket()
        : socket(nullptr)
    {}

    ~EndpointSocket() {
        if (nullptr != socket) {
            (void)zmq_close(socket);
        }
    }

public:
    void *socket;
    std::string endpoint;
};

/**
 * Takes the turn of one endpoint for as long as it lives.
 *
 * The socket of an endpoint is a shared one: CzmqGetSocket() hands the same
 * one to everybody who talks to that peer, be it another channel or another
 * thread. A ZMQ_REQ socket is not thread safe, and it insists on send and
 * recv taking turns, so two users of it must not be served at the same time:
 * the frames of their two requests end up interleaved in one message, and a
 * socket left in the middle of one answers every send after that with EFSM.
 *
 * Make one of these before asking for the socket of an endpoint, and let it
 * go only when the reply to that request has been received: everything a
 * request/reply exchange does to the socket belongs in between. Asking for
 * the socket inside that window matters as well, a socket dropped by somebody
 * else between there and the send would be one that is already closed.
 *
 * A request/reply exchange on a ZMQ_REQ socket has one request in flight at a
 * time no matter who sends it, so taking turns costs no concurrency that was
 * there to lose.
 */
class COM_PUBLIC ZmqTransactionLock {
public:
    explicit ZmqTransactionLock(
        /* [in] */ const char *endpoint);

    explicit ZmqTransactionLock(
        /* [in] */ const std::string& endpoint);

    ~ZmqTransactionLock();

private:
    ZmqTransactionLock(const ZmqTransactionLock&) = delete;
    ZmqTransactionLock& operator=(const ZmqTransactionLock&) = delete;

    Mutex *mLock;
};

class COM_PUBLIC CZMQUtils {
public:
    static void *CzmqGetContext();

    /**
     * What CzmqGetContext() is owed for every context it makes.
     *
     * A context holds everything its sockets were made of - their queues, the
     * thread awake in it, whatever was in flight - and none of it is given
     * back until zmq_ctx_term() says so. This process makes one context and
     * keeps it for life, so what is owed is paid here, at the end of that
     * life; see StopTheThreadsWhenTheProcessLeaves in ThreadPoolZmqActor.cpp,
     * which is the one place in this library that is known to run while there
     * is still something left to tidy.
     *
     * It closes every socket it can reach first, because it has to:
     * zmq_ctx_term() waits for the sockets of its context to be closed, and
     * one that never is would keep it waiting for ever - measured here on
     * libzmq 4.3.5, one socket left open and the term did not come back in
     * five seconds, while the same two sockets closed let it return in 0.3 ms.
     * A ZMQ_LINGER of 0, which every socket here is made with, does nothing
     * for a socket nobody closed: what it bounds is how long a closed socket
     * keeps what it had.
     *
     * What it cannot reach is a socket some thread is holding for itself, so
     * the term is given a bound: it is waited for, and then it is left to
     * finish or not. A process that would otherwise be kept here walks away
     * instead, which is no worse than not having asked.
     */
    static void CzmqDestroyContext();

    /**
     * Closes every ZeroMQ socket this thread has been quietly keeping for
     * itself - the request sockets CZMQChannel hands out one per endpoint -
     * and forgets them. One thread's cache is invisible from another thread,
     * so a caller that is about to take the context down closes what it can
     * see and leaves nothing of its own behind; the implementation lives next
     * to the cache itself, in CZMQChannel.cpp.
     */
    static void CzmqCloseRequestSocketsOfThisThread();

    static void *CzmqGetPollitemsSocket(int idSocket);

    static void *CzmqGetSocket(void *context, const char *endpoint, int type);

    /**
     * Creates the same socket CzmqGetSocket() would, but keeps no record of it:
     * the socket belongs to the caller, which has to close it with
     * CzmqCloseSocket() when it is done with it.
     *
     * Use this one for socket types that cannot be shared. A ZMQ_REQ socket
     * insists on send and recv taking turns, and it is not thread safe, so
     * handing the same one to every channel that talks to an endpoint - which
     * is what CzmqGetSocket() does - breaks as soon as two of them are used at
     * the same time. One socket per caller has none of that.
     */
    static void *CzmqConnectSocket(void *context, const char *endpoint, int type);

    static Integer CzmqRecvBuf(HANDLE& hChannel, Integer& eventCode,
                         void *socket, void *buf, size_t bufSize, int flags);

    static Integer CzmqRecvMsg(HANDLE& hChannel, Integer& eventCode,
                                    void *socket, zmq_msg_t& msg, int flags);

    static int CzmqCloseSocketByName(const char *serverName);

    static int CzmqCloseSocket(void *zmqSocket);

    static Integer CzmqSendBuf(HANDLE hChannel, Integer eventCode, void *socket,
                                                const void *buf, size_t bufSize);

    static EndpointSocket *CzmqFindSocket(std::string& endpoint);

    static void *CzmqSocketMonitor(const char *serverName);

    /**
     * Tells the monitor thread started by CzmqSocketMonitor() to stop.
     */
    static void CzmqShutdownMonitor();

    static void *CzmqPoll();

    COM_PUBLIC static int CzmqProxy(void *context, const char *tcpEndpoint,
                                                    const char *inprocEndpoint);

    static int CzmqGetSockets(void *context, const char *endpoint);

    static void *CzmqGetRepSocket(void *context, const char *endpoint);

    static void *CzmqGetPubSocket(void *context, const char *endpoint);

    static void *CzmqGetSubSocket(void *context, const char *endpoint);

    /**
     * How long a socket waits, in milliseconds.
     *
     * This is a copy of ComoConfig::ZMQ_RCV_TIMEOUT_MS made by a dynamic
     * initializer, so it reads zero until that initializer has run. The pool
     * is built by a global initializer in another translation unit and starts
     * its handler thread there, and that thread can ask for its socket before
     * this file's initializer has had its turn.
     *
     * Zero is not "wait forever" to ZeroMQ, it is "do not wait at all": a
     * socket given that one is told to come back empty handed at once, so the
     * idle loop never sleeps and writes a line for every pass. Every socket is
     * therefore given GetRecvTimeout(), which falls back to the configuration
     * - that one is in .data and readable from the first instruction.
     */
    static int GetRecvTimeout();

    // milliseconds
    /**
     * An atomic, made with nothing in it, and not a copy of the configuration:
     * it is read by whichever handler thread asks for a socket first, and that
     * thread may well be up before this file's dynamic initialisation has run.
     * A copy taken here would be that initialisation, and its own making would
     * be the write the first reader races with (measured with TSan, twice: a
     * plain int was a data race with CZMQUtils.cpp:178, and so was an atomic
     * made dynamically). A reader that finds nothing in it asks the
     * configuration through GetRecvTimeout().
     */
    static std::atomic<int> ZMQ_RCV_TIMEOUT;
};

} // namespace como

#endif // __CZMQUTILS_H__
