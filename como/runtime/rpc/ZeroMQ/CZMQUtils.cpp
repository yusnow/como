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

#include <unordered_map>
#include <unistd.h>
#include <atomic>
#include <dirent.h>
#include "util/mutex.h"
#include "util/comothreadstate.h"
#include "mistring.h"
#include "checksum.h"
#include "ComoConfig.h"
#include "CZMQUtils.h"
#include "StrToX_Hashmap.h"
#include <stdio.h>

namespace como {

#ifdef COMO_FUNCTION_SAFETY_RTOS
    static char heap_StrToX_Hashmap[ComoConfig::ZMQ_SOCKETS_HEAPSIZE];
    static StrToX_Hashmap *heap_StrToX = new StrToX_Hashmap(heap_StrToX_Hashmap,
                                                    sizeof(heap_StrToX_Hashmap));
#else
#endif

/**
 * The sockets of the context that everybody shares, one per endpoint.
 *
 * Made once and never taken apart, which is deliberate: what is wanted of this
 * map is not that it is tidied away at the end but that it is still whole when
 * the end comes. As a plain static map it was destroyed at a moment nobody
 * chooses, and on this machine that moment fell before ThreadPoolZmqActor's
 * static guard - so whoever went looking for what to close found an empty map,
 * the sockets stayed open, and zmq_ctx_term() never answered (it waits for
 * every socket of its context to be closed). Measured: "shared sockets closed:
 * 0" in a process that had put up a service.
 *
 * It is also what these were asking for by being made with new and never
 * gotten back any other way.
 */
static std::unordered_map<std::string, EndpointSocket*>& SharedSockets()
{
    static std::unordered_map<std::string, EndpointSocket*> *sockets =
                        new std::unordered_map<std::string, EndpointSocket*>();
    return *sockets;
}

static zmq_pollitem_t *zmq_pollitems = nullptr;
static int zmq_pollitemNum = 0;
static Mutex zmq_pollitemLock;

/**
 * The turn of every endpoint, see ZmqTransactionLock.
 *
 * Entries are only ever added: an endpoint spoken to once may be spoken to
 * again later, and a lock somebody is waiting on must not go away under him.
 * What a process talks to is a handful of endpoints, so nothing accumulates.
 */
#ifndef COMO_FUNCTION_SAFETY_RTOS
static std::unordered_map<std::string, Mutex*> zmq_transactionLocks;
static Mutex zmq_transactionLocksLock;
#endif

static Mutex *GetTransactionLock(const char *endpoint)
{
    if (nullptr == endpoint) {
        return nullptr;
    }

#ifndef COMO_FUNCTION_SAFETY_RTOS
    std::string strEndpoint(endpoint);
    Mutex::AutoLock lock(zmq_transactionLocksLock);

    std::unordered_map<std::string, Mutex*>::iterator iter =
                                        zmq_transactionLocks.find(strEndpoint);
    if (iter != zmq_transactionLocks.end()) {
        return iter->second;
    }

    Mutex *transactionLock = new Mutex();
    if (nullptr == transactionLock) {
        Logger::E("CZMQUtils::GetTransactionLock", "new Mutex error");
        return nullptr;
    }
    zmq_transactionLocks.emplace(strEndpoint, transactionLock);

    return transactionLock;
#else
    /**
     * One turn for every endpoint: a runtime that keeps no map of its sockets
     * has few enough of them for taking turns globally to be of no matter.
     */
    static Mutex transactionLock;
    return &transactionLock;
#endif
}

ZmqTransactionLock::ZmqTransactionLock(
    /* [in] */ const char *endpoint)
    : mLock(GetTransactionLock(endpoint))
{
    if (nullptr != mLock) {
        mLock->Lock();
    }
}

ZmqTransactionLock::ZmqTransactionLock(
    /* [in] */ const std::string& endpoint)
    : mLock(GetTransactionLock(endpoint.c_str()))
{
    if (nullptr != mLock) {
        mLock->Lock();
    }
}

ZmqTransactionLock::~ZmqTransactionLock()
{
    if (nullptr != mLock) {
        mLock->Unlock();
    }
}

static void *comoZmqContext = nullptr;

/**
 * The socket the monitor thread reads events from, and the flag that stops it.
 * There is no monitor thread under COMO_FUNCTION_SAFETY_RTOS, and neither of
 * these is used there.
 *
 * Every endpoint gets a monitor thread of its own and they all read from this
 * one socket, so the pointer is said once and taken once: whoever gets here
 * first is whose socket it is, and whoever takes it back is whose job closing
 * it was. Taking it back says it as well - the pointer is nothing afterwards,
 * and that is how CzmqDestroyContext() knows the last of them is done with it,
 * which it has to know before asking the context to go away.
 */
#ifndef COMO_FUNCTION_SAFETY_RTOS
static std::atomic<void*> socketZMQ_PAIR{nullptr};
static bool shutdown = false;
#endif

// ZMQ receive timeout, in milliseconds. A value one day means a
// single stuck channel could hang the service thread for a whole day, and
// during that window the per-thread REP socket stopped processing new
// requests
//
// Note that this is also how long one zmq_recv() call waits: retrying an
// EAGAIN from it N times costs N x ZMQ_RCV_TIMEOUT, not N x 1ms.
//
// `int CZMQUtils::ZMQ_RCV_TIMEOUT = ComoConfig::ZMQ_RCV_TIMEOUT_MS;`
// Made with nothing in it, so that its own making is not a write: a copy taken
// from the configuration here would be a dynamic initialisation, and the first
// handler thread can be up and asking before it has run (measured with TSan:
// "Atomic read ... Previous write of size 4 by main thread: std::atomic<int>::
// atomic(int)" on this very line). A reader that finds nothing in it asks the
// configuration, which is what it was a copy of all along.
std::atomic<int> CZMQUtils::ZMQ_RCV_TIMEOUT(0);

/**
 * The timeout a socket is given: the copy above when it has been made, and the
 * configuration itself when it has not.
 *
 * Measured before this fallback was here: a handler thread that won the race
 * asked for a socket while ZMQ_RCV_TIMEOUT still read zero, the socket was
 * told to come back empty handed at once, and the idle loop then went round
 * 600 thousand times a second - 707 MB of one DEBUG line in the nine seconds
 * that binary lived, and one bare CPU for as long as the process did. Whether
 * the thread won that race came down to whether the process was the first of
 * a suite (cold pages) or not, so it looked like an intermittent test hang.
 */
int CZMQUtils::GetRecvTimeout()
{
    // Read once: what is compared and what is answered have to be the same
    // reading of it, and it is read while another thread may be making it.
    const int configured = ZMQ_RCV_TIMEOUT.load();
    return (configured > 0) ? configured : ComoConfig::ZMQ_RCV_TIMEOUT_MS;
}

/**
 * How many ZMQ_RCV_TIMEOUT windows to wait for the frame that completes a
 * message whose head has already been read. Once a head is in, the socket is
 * in the middle of a message and there is no way out but to keep reading, so
 * this one does retry -- but it counts receive windows, not rounds, because
 * every round blocks for a whole window when the peer has stalled.
 */
#define TRY_zmq_msg_recv_MIDMSG_TIMES   12              // 12 x ZMQ_RCV_TIMEOUT

/**
 * How long to keep trying to finish a message that was started: a socket in
 * the middle of a multi-part message has no other way out. 1000 x 1ms.
 */
#define TRY_zmq_send_MOST_TIMES         1000

/*
int rc = zmq_ctx_shutdown(context);
*/
void *CZMQUtils::CzmqGetContext() {

    Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);

    if (nullptr == comoZmqContext) {
        comoZmqContext = zmq_ctx_new();

        /* custom context
        zmq_ctx_set(comoZmqContext, ZMQ_IO_THREADS, 1);
        */
    }
    return comoZmqContext;
}

/**
 * How long the context is given to go away before it is left to itself, see
 * CzmqDestroyContext().
 *
 * Asked for, not waited for: a context whose sockets are all closed answers in
 * 0.3 ms on this machine (libzmq 4.3.5), so this is hundreds of times more than
 * it needs, and small enough that a process which is never going to get an
 * answer still leaves when it means to rather than a second or two later. What
 * such a process is waiting for is a socket nobody here can reach, and there
 * is nothing to be gained by going on asking.
 */
constexpr int kTermWaitMs = 200;

/**
 * How long the monitor thread is given to reach the end of the turn it was in,
 * once it has been told to stop. It was asleep in a read when the context was
 * shut down; that read came back at once, and after it there is only the end of
 * one lap of its loop left. The socket it was reading from is closed next, and
 * a socket is not something to hand from one thread to another - better nobody
 * is reading it at that moment.
 */
constexpr int kMonitorLastTurnMs = 20;

/**
 * What a context about to be taken down announces from the thread doing the
 * taking down. Plain C initialisers on purpose: these are constants, so they
 * are in place before anything runs, and there is nothing here to be taken
 * apart again at the end - which matters, because taking things apart is the
 * business of the moment this is used in.
 */
static pthread_mutex_t contextGoneLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  contextGoneCond = PTHREAD_COND_INITIALIZER;
static bool            contextGone = false;

static void WaitAMillisecond()
{
    struct timespec nap;

    nap.tv_sec = 0;
    nap.tv_nsec = 1000000;
    (void)nanosleep(&nap, nullptr);
}

/**
 * Every socket of the context that the table knows about, closed and let go
 * of.
 *
 * Emptied first and closed afterwards. The table is shared with threads still
 * making and closing sockets, so nobody may be walking it while these are
 * being closed - but nor may the lock be held while taking them apart, which
 * is slow. Taking the whole table in one move is what allows both.
 *
 * Closing them is not optional: zmq_ctx_term() waits until every socket of its
 * context has been closed, and these never were - nothing else here ever took
 * them out of the table again, so from the context's point of view they were
 * open until the process ended.
 */
static void CloseEverySharedSocket()
{
#ifndef COMO_FUNCTION_SAFETY_RTOS
    std::unordered_map<std::string, EndpointSocket*> taken;

    {
        Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);
        taken.swap(SharedSockets());
    }

    for (std::unordered_map<std::string, EndpointSocket*>::iterator it = taken.begin();
                                                        it != taken.end();  ++it) {
        /**
         * ~EndpointSocket() closes the socket, and deleting is also what these
         * were owed all along: they were made with new and there was no way
         * back for them.
         */
        delete it->second;
    }
    taken.clear();
#endif
}

/**
 * The monitor thread lets its own resources go, so nobody can be joined to wait
 * for it. What can be waited for is the little while it takes to get to the end
 * of its lap once it has been told to stop, and that is all this waits for.
 */
static void GiveTheMonitorItsLastTurn()
{
#ifndef COMO_FUNCTION_SAFETY_RTOS
    for (int waited = 0;  waited < kMonitorLastTurnMs;  waited++) {
        WaitAMillisecond();
    }
#endif
}

static void *TermContext(void *context)
{
    (void)zmq_ctx_term(context);

    pthread_mutex_lock(&contextGoneLock);
    contextGone = true;
    pthread_cond_signal(&contextGoneCond);
    pthread_mutex_unlock(&contextGoneLock);

    return nullptr;
}

void CZMQUtils::CzmqDestroyContext()
{
    void *context;

    {
        Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);

        context = comoZmqContext;
        /**
         * Nobody gets this one again. Somebody who asks after this gets a
         * context of its own if it must have one; what it must not get is the
         * one that is being taken apart.
         */
        comoZmqContext = nullptr;
    }

    if (nullptr == context) {
        /**
         * None was ever made, so none is owed. Making one here, only to let it
         * go, would be the first thing ever to make one.
         */
        return;
    }

    /**
     * Every thread closes its own request sockets before it leaves - see
     * threadHandleMessage and threadManager - at the one moment when its own
     * cache is still whole. Nothing may be asked of that cache from here.
     *
     * That cache lives in a thread_local object belonging to whichever thread
     * was using it, and by the time this runs - while the library's static
     * objects are being taken apart - that object is being taken apart too.
     * Measured here: asking from this moment cost seven test binaries their
     * exit, every one of their cases passing and still reported FAILED, and
     * 41 cases fewer than without it. Leaving it alone costs nothing but what
     * the bound was put there for.
     */
    CloseEverySharedSocket();

    /**
     * Woken before it is told to go. Everything sitting in a send or a receive
     * on a socket of this context comes back at once with ETERM - that is how
     * the monitor thread gets out of the read it is in and closes the socket
     * it was reading from.
     */
    (void)zmq_ctx_shutdown(context);
    CzmqShutdownMonitor();
    GiveTheMonitorItsLastTurn();

#ifndef COMO_FUNCTION_SAFETY_RTOS
    /**
     * The socket the monitor threads read events from. One socket belonging to
     * the context rather than to any one of those threads (see the monitor
     * thread itself), and belonging to that context means it too has to be
     * closed before the context will answer.
     *
     * Taken back before being closed so that asking twice closes it once - it
     * is possible for this to be asked more than once in a process that was
     * asked to stop and then went on being used.
     */
    void *monitorSocket = socketZMQ_PAIR.exchange(nullptr);
    if (nullptr != monitorSocket) {
        (void)zmq_close(monitorSocket);
    }
#endif

    pthread_t term;
    bool gone;

    if (0 != pthread_create(&term, nullptr, TermContext, context)) {
        return;
    }

    /**
     * Waited for, and no longer than this. A context whose sockets are not all
     * closed never answers, and there is always something a thread somewhere
     * is holding that cannot be reached from here; keeping the process until
     * that changes is not a price worth paying for tidiness. Left to finish on
     * its own instead, or not to: what is left then is exactly what would have
     * been left had this never been asked, and either way the operating
     * system takes all of it back once the process is gone.
     */
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_nsec += (long)kTermWaitMs * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        deadline.tv_sec += 1;
        deadline.tv_nsec -= 1000000000L;
    }

    pthread_mutex_lock(&contextGoneLock);
    while (! contextGone) {
        if (ETIMEDOUT == pthread_cond_timedwait(&contextGoneCond, &contextGoneLock,
                                                                    &deadline)) {
            break;
        }
    }
    gone = contextGone;
    contextGone = false;                // in case there is ever another one
    pthread_mutex_unlock(&contextGoneLock);

    if (gone) {
        (void)pthread_join(term, nullptr);
    }
    else {
        (void)pthread_detach(term);
    }
}

/**
 * The socket type a socket was created with, or -1 if it cannot be read.
 */
static int SocketType(void *socket)
{
    int type = -1;
    size_t typeSize = sizeof(type);

    if (0 != zmq_getsockopt(socket, ZMQ_TYPE, &type, &typeSize)) {
        return -1;
    }
    return type;
}

void *CZMQUtils::CzmqGetPollitemsSocket(int idSocket)
{
    Mutex::AutoLock lock(zmq_pollitemLock);

    if ((idSocket >= 0) && (idSocket < zmq_pollitemNum)) {
        return zmq_pollitems[idSocket].socket;
    }
    return nullptr;
}

/**
 * ZMQ_REQ
 * ^^^^^^^
 * A socket of type 'ZMQ_REQ' is used by a _client_ to send requests to and
 * receive replies from a _service_. This socket type allows only an alternating
 * sequence of _zmq_send(request)_ and subsequent _zmq_recv(reply)_ calls. Each
 * request sent is round-robined among all _services_, and each reply received is
 * matched with the last issued request.
 * For connection-oriented transports, If the ZMQ_IMMEDIATE option is set and there
 * is no service available, then any send operation on the socket shall block until
 * at least one _service_ becomes available. The REQ socket shall not discard messages.
 *
 * ZMQ_REP
 * ^^^^^^^
 * A socket of type 'ZMQ_REP' is used by a _service_ to receive requests from and
 * send replies to a _client_. This socket type allows only an alternating
 * sequence of _zmq_recv(request)_ and subsequent _zmq_send(reply)_ calls. Each
 * request received is fair-queued from among all _clients_, and each reply sent
 * is routed to the _client_ that issued the last request. If the original
 * requester does not exist any more the reply is silently discarded.
 */
void *CZMQUtils::CzmqConnectSocket(void *context, const char *endpoint, int type)
{
    char bufEndpoint[4096];
    MiString::shrink(bufEndpoint, sizeof(bufEndpoint), endpoint);

    if (nullptr == context) {
        context = CzmqGetContext();
    }

    void *socket;
    if (ZMQ_REP != type) {      // I am client
        socket = zmq_socket(context, ZMQ_REQ);
    }
    else {                      // I am server
        socket = zmq_socket(context, ZMQ_REP);
    }
    if (nullptr == socket) {
        Logger::E("CZMQUtils::CzmqConnectSocket",
                  "zmq_socket error, endpoint: \"%s\", errno %d, %s", bufEndpoint,
                  zmq_errno(), zmq_strerror(zmq_errno()));
        return nullptr;
    }

    /**
     * Nothing lingers after this socket is closed.
     *
     * ZMQ_LINGER says how long closing waits for messages that have been
     * queued but not yet sent, and its default is -1: forever. That default
     * costs everything here, because the sockets this runtime closes are the
     * ones that have an unanswered request behind them - a peer that stopped
     * answering, a reply that never came, a channel being given up. Such a
     * socket gives back none of its descriptors when closed, and taking the
     * context down blocks on those same messages without end; a client that
     * is polling a peer that went away therefore climbs in file descriptors
     * and eventually hangs on exit, though it never leaked anything.
     *
     * Zero is what is meant: closing a socket in that state is giving up on
     * it, and whatever it was still holding is nobody's business any more.
     */
    if (0 != zmq_setsockopt(socket, ZMQ_LINGER,
                         &ComoConfig::ZMQ_LINGER_MS, sizeof(int))) {
        Logger::E("CZMQUtils::CzmqConnectSocket",
                  "zmq_setsockopt ZMQ_LINGER error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
    }

    const int timeout = CZMQUtils::GetRecvTimeout();

    if (0 != zmq_setsockopt(socket, ZMQ_RCVTIMEO, &timeout, sizeof(int))) {
        Logger::E("CZMQUtils::CzmqConnectSocket",
                  "zmq_setsockopt ZMQ_RCVTIMEO error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
    }

    // Bound the per-call send timeout the same way ZMQ_RCV_TIMEOUT bounds the
    // receive side. Without SNDTIMEO, zmq_send() can block for the duration
    // of the whole HWM drain (until a peer reads), which under high churn
    // piles up backlog in CzmqSendBuf's retry loop and eventually drops the
    // socket -- the failure mode the 8-hour soak test sees.
    if (0 != zmq_setsockopt(socket, ZMQ_SNDTIMEO, &timeout, sizeof(int))) {
        Logger::E("CZMQUtils::CzmqConnectSocket",
                  "zmq_setsockopt ZMQ_SNDTIMEO error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
    }

    // Default ZMQ high-water mark is 1000 messages. Under a burst of
    // concurrent RPCs that ends up filling the per-socket send/recv queue and
    // triggering EAGAIN, which combined with the previous receive timeout
    // turned "channel busy" into "channel stuck forever". Raise the HWM on
    // both sides so the queues can absorb realistic bursts while the slower
    // side drains.
    int hwm = 10000;
    if (0 != zmq_setsockopt(socket, ZMQ_SNDHWM, &hwm, sizeof(hwm))) {
        Logger::E("CZMQUtils::CzmqConnectSocket",
                  "zmq_setsockopt ZMQ_SNDHWM error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
    }
    if (0 != zmq_setsockopt(socket, ZMQ_RCVHWM, &hwm, sizeof(hwm))) {
        Logger::E("CZMQUtils::CzmqConnectSocket",
                  "zmq_setsockopt ZMQ_RCVHWM error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
    }

    int rc;

    if (ZMQ_REP != type) {   // create outgoing connection from socket
        rc = zmq_connect(socket, bufEndpoint);
        if (0 != rc) {
            Logger::E("CZMQUtils::CzmqConnectSocket",
                      "zmq_connect error, endpoint: \"%s\", errno %d, %s", bufEndpoint,
                      zmq_errno(), zmq_strerror(zmq_errno()));
            (void)zmq_close(socket);
            return nullptr;
        }
    }
    else {                   // accept incoming connections on a socket
        rc = zmq_bind(socket, bufEndpoint);
        if (0 != rc) {
            Logger::E("CZMQUtils::CzmqConnectSocket",
                      "zmq_bind error, endpoint: \"%s\", errno %d, %s", bufEndpoint,
                      zmq_errno(), zmq_strerror(zmq_errno()));
            (void)zmq_close(socket);
            return nullptr;
        }
    }

    return socket;
}

void *CZMQUtils::CzmqGetSocket(void *context, const char *endpoint, int type)
{
    EndpointSocket *endpointSocket;
    char bufEndpoint[4096];
    MiString::shrink(bufEndpoint, sizeof(bufEndpoint), endpoint);

    Logger::D("CZMQUtils::CzmqGetSocket",
              "endpoint: %s, ZMQ_REP(4)/ZMQ_REQ(3): %d", bufEndpoint, type);
    {
        Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);

#ifndef COMO_FUNCTION_SAFETY_RTOS
        std::unordered_map<std::string, EndpointSocket*>::iterator iter =
                                     SharedSockets().find(std::string(bufEndpoint));
        if (iter != SharedSockets().end()) {
            endpointSocket = iter->second;
            /**
             * The same endpoint may be asked for as a client (ZMQ_REQ) and as
             * a service (ZMQ_REP). Handing back a socket of the other type
             * would break the send/recv alternation those socket types insist
             * on, so say no instead of passing the wrong socket out.
             */
            if (SocketType(endpointSocket->socket) !=
                                       (ZMQ_REP != type ? ZMQ_REQ : ZMQ_REP)) {
                Logger::E("CZMQUtils::CzmqGetSocket",
                          "endpoint \"%s\" already has a socket of another type,"
                          " ZMQ_REP(4)/ZMQ_REQ(3): %d", bufEndpoint, type);
                return nullptr;
            }
            return endpointSocket->socket;
        }
#else
        char **p = heap_StrToX->vHashmap(bufEndpoint, true);
        if ((nullptr != p) && (nullptr != *p)) {
            return ((EndpointSocket*)*p)->socket;
        }
#endif
    }

    void *socket = CzmqConnectSocket(context, bufEndpoint, type);

    if (nullptr != socket) {
        endpointSocket = new EndpointSocket();
        if (nullptr == endpointSocket) {
            Logger::E("CZMQUtils::CzmqGetSocket", "new EndpointSocket error");
            (void)zmq_close(socket);
            return nullptr;
        }

        endpointSocket->socket = socket;
        endpointSocket->endpoint = std::string(bufEndpoint);
        {
            Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);

#ifndef COMO_FUNCTION_SAFETY_RTOS
            SharedSockets().emplace(bufEndpoint, endpointSocket);
#else
            char **p = heap_StrToX->vHashmap(bufEndpoint, false);
            if (nullptr != p) {
                *p = (char*)endpointSocket;
            }
            else {
                Logger::E("CZMQUtils::CzmqGetSocket", "heap_StrToX, Out of memory");
                return nullptr;
            }
#endif
        }
    }

    return socket;
}

/**
 * serverName should be unique name
 */
int CZMQUtils::CzmqCloseSocketByName(const char *serverName)
{
    EndpointSocket *endpointSocket;

    Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);

#ifndef COMO_FUNCTION_SAFETY_RTOS
    std::unordered_map<std::string, EndpointSocket*>::iterator iter =
                                        SharedSockets().find(std::string(serverName));
    if (iter != SharedSockets().end()) {
        endpointSocket = iter->second;
#else
    char **p = heap_StrToX->vHashmap((char*)serverName, true);
    if (nullptr != p) {
        endpointSocket = (EndpointSocket*)*p;
#endif

        int rc;
        rc = zmq_disconnect(endpointSocket->socket, endpointSocket->endpoint.c_str());
        if (0 != rc) {
            Logger::E("CZMQUtils::CzmqCloseSocketByName", "errno %d, %s",
                                        zmq_errno(), zmq_strerror(zmq_errno()));
        }

        /**
         * ~EndpointSocket() closes the socket; closing it here as well would
         * close the same socket twice. The entry is dropped whether or not the
         * disconnect worked: a socket that can no longer be disconnected is of
         * no use to anybody, and leaving it in the map would only leak it.
         */
        delete(endpointSocket);
#ifndef COMO_FUNCTION_SAFETY_RTOS
        int delNum = SharedSockets().erase(std::string(serverName));
#else
        int delNum;
        *p = nullptr;
        delNum = 1;
#endif
        if (1 != delNum) {
            Logger::E("CZMQUtils::CzmqCloseSocketByName",
                                            "serverName should be unique name");
        }
        return (0 == rc) ? delNum : rc;
    }

    return 0;
}

/**
 * CzmqCloseSocket by socket
 */
int CZMQUtils::CzmqCloseSocket(void *zmqSocket)
{
    return zmq_close(zmqSocket);
}

/**
 * A socket that was left in the middle of a multi-part message answers every
 * send with EFSM for the rest of its life, and whoever holds the socket has no
 * way of telling. Take it out of the cache under its endpoint, so that the next
 * call gets a fresh socket instead of this stuck one.
 *
 * Only a socket of the cache is closed. One connected with CzmqConnectSocket()
 * belongs to the caller that asked for it, and closing it here would leave that
 * caller holding a socket that is gone: all that can be done for it is say what
 * became of it.
 *
 * Closing a cached socket is safe with nobody holding on to one across calls,
 * which is how the socket of an endpoint is got, see CZMQChannel.
 */
static void DropStuckSocket(void *socket)
{
    char endpoint[256];
    size_t endpointSize = sizeof(endpoint);

    if (0 != zmq_getsockopt(socket, ZMQ_LAST_ENDPOINT, endpoint, &endpointSize)) {
        Logger::E("CZMQUtils", "cannot tell which endpoint a stuck socket is on,"
                               " errno %d, %s", zmq_errno(),
                               zmq_strerror(zmq_errno()));
        return;
    }

    std::string strEndpoint(endpoint);
    if (nullptr == CZMQUtils::CzmqFindSocket(strEndpoint)) {
        /**
         * Not one of the cached ones, so it was connected for a single caller,
         * see CzmqConnectSocket(). It is that caller's to close - all that can
         * be done here is say what became of it.
         */
        Logger::E("CZMQUtils", "the socket of endpoint \"%s\" is stuck in the"
                  " middle of a message and is not a cached one: whoever holds"
                  " it has to close it", endpoint);
        return;
    }

    Logger::E("CZMQUtils", "drop the socket of endpoint \"%s\": it is stuck in"
                           " the middle of a message", endpoint);
    (void)CZMQUtils::CzmqCloseSocketByName(endpoint);
}

/**
 * Send an buffer through ZeroMQ
 */
Integer CZMQUtils::CzmqSendBuf(HANDLE hChannel, Integer eventCode, void *socket,
                                                const void *buf, size_t bufSize)
{
    /**
     * What waits inside here waits in a socket: a message that has not come
     * yet parks this thread for as long as the receive timeout, and for the
     * reply of a call that is being served, that is seconds. Saying so lets
     * the runtime treat this thread the way it treats one in native code -
     * it may be suspended there and then, and a monitor it holds may be
     * turned into one that others wait on instead of spinning at it.
     */
    ScopedComoNativeBlocking blocking;

    if (0 == bufSize) {
        return -1;
    }

    Long crc64 = crc_64_ecma(reinterpret_cast<const unsigned char *>(buf), bufSize);

    int numberOfBytes;
    COMO_ZMQ_RPC_MSG_HEAD funCodeAndCRC64;
    funCodeAndCRC64.eCode = eventCode;
    // [Comment:1] To calculate the crc64 value of structure funCodeAndCRC64,
    //             first set its member variable to 0.
    funCodeAndCRC64.crc64 = 0;
    funCodeAndCRC64.msgSize = bufSize;
    funCodeAndCRC64.hChannel = hChannel;

    // It is correct to assign this member variable twice, see [Comment:1].
    funCodeAndCRC64.crc64 = update_crc_64_ecma_bytes(crc64,
                            reinterpret_cast<const unsigned char *>(&funCodeAndCRC64),
                            sizeof(COMO_ZMQ_RPC_MSG_HEAD));

    numberOfBytes = zmq_send(socket, &funCodeAndCRC64, sizeof(funCodeAndCRC64),
                                                                   ZMQ_SNDMORE);
    if (-1 == numberOfBytes) {
        int err = zmq_errno();

        Logger::E("CZMQUtils::CzmqSendBuf", "zmq_send funCodeAndCRC64, errno %d, %s",
                                        err, zmq_strerror(err));
        /**
         * EFSM here says the socket was already in the middle of a message
         * before this call, so it is the one that has to go.
         */
        if (EFSM == err) {
            DropStuckSocket(socket);
        }
        return (-2 - err);
    }

    /**
     * The first frame went out with ZMQ_SNDMORE, so this socket is now in the
     * middle of a message and takes nothing else until the second frame has
     * gone out as well. There is no way back out of that state, so keep
     * sending: a signal (EINTR) or a queue that was full for a moment (EAGAIN)
     * are no reason to leave a socket stuck for good.
     */
    for (int tries = 0;  ;  tries++) {
        numberOfBytes = zmq_send(socket, buf, bufSize, 0);
        if (-1 != numberOfBytes) {
            break;
        }

        int err = zmq_errno();
        if (((EINTR == err) || (EAGAIN == err)) &&
                                    (tries < TRY_zmq_send_MOST_TIMES)) {
            usleep(1000);
            continue;
        }

        Logger::E("CZMQUtils::CzmqSendBuf", "zmq_send buffer, errno %d, %s",
                                        err, zmq_strerror(err));
        DropStuckSocket(socket);
        return (-2 - err);
    }

    return numberOfBytes;
}

/**
 * Receive message into buffer
 */
Integer CZMQUtils::CzmqRecvBuf(HANDLE& hChannel, Integer& eventCode,
                          void *socket, void *buf, size_t bufSize, int flags)
{
    /**
     * What waits inside here waits in a socket: a message that has not come
     * yet parks this thread for as long as the receive timeout, and for the
     * reply of a call that is being served, that is seconds. Saying so lets
     * the runtime treat this thread the way it treats one in native code -
     * it may be suspended there and then, and a monitor it holds may be
     * turned into one that others wait on instead of spinning at it.
     */
    ScopedComoNativeBlocking blocking;

    if (0 == bufSize) {
        return -1;
    }

    int numberOfBytes;
    COMO_ZMQ_RPC_MSG_HEAD funCodeAndCRC64;

    // Block until a message is available to be received from socket if flags != ZMQ_DONTWAIT
    numberOfBytes = zmq_recv(socket, &funCodeAndCRC64, sizeof(funCodeAndCRC64), flags);
    if (-1 == numberOfBytes) {
        /**
         * No retry loop here on purpose: zmq_recv() has already waited
         * ZMQ_RCV_TIMEOUT for a frame and no message has been started, so
         * the caller may simply call again. Retrying inside blocks for one
         * more ZMQ_RCV_TIMEOUT per round, which with the 36500-round cap
         * parked the thread for ~50 hours after the first idle timeout --
         * that is what stopped the service answering requests.
         */
        if (EAGAIN != zmq_errno()) {
            Logger::E("CZMQUtils::CzmqRecvBuf", "zmq_recv funCodeAndCRC64, errno %d, %s",
                                            zmq_errno(), zmq_strerror(zmq_errno()));
        }
        eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
        return (-2 - zmq_errno());
    }
    else {
        int more = 0;
        size_t more_size = sizeof(more);
        int rc = zmq_getsockopt(socket, ZMQ_RCVMORE, &more, &more_size);
        if (0 != rc) {
            Logger::E("CZMQUtils::CzmqRecvBuf",
                      "zmq_getsockopt ZMQ_RCVMORE error, errno %d, %s",
                      zmq_errno(), zmq_strerror(zmq_errno()));
            eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
            return (-2 - zmq_errno());
        }
        if (more) {
            numberOfBytes = zmq_recv(socket, buf, bufSize, 0);
            if (-1 == numberOfBytes) {
                if (EAGAIN == errno) {
                    int try_zmq_msg_recv = 0;
                    do {
                        // Nothing to read yet, do not burn the CPU on it
                        usleep(1000);
                        numberOfBytes = zmq_recv(socket, buf, bufSize, 0);
                        if (-1 == numberOfBytes) {
                            if (EAGAIN == errno) {
                                try_zmq_msg_recv++;
                            }
                            else {
                                break;
                            }
                        }
                        else {
                            // A frame has been read: stop, see the note in
                            // the retry loop of the head above.
                            break;
                        }
                    } while (try_zmq_msg_recv < TRY_zmq_msg_recv_MIDMSG_TIMES);
                }

                if (-1 == numberOfBytes) {
                    Logger::E("CZMQUtils::CzmqRecvBuf", "zmq_recv buf, errno %d, %s",
                                            zmq_errno(), zmq_strerror(zmq_errno()));
                    eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
                    return -1;
                }
            }
            /**
             * zmq_recv() truncates a message that does not fit instead of
             * failing, so this only catches a message that filled the buffer
             * to the brim. A truncated one is caught by the CRC below.
             */
            if (static_cast<size_t>(numberOfBytes) >= bufSize) {
                Logger::E("CZMQUtils::CzmqRecvBuf",
                          "Message is bigger than the buffer");
                eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
                return (-2 - zmq_errno());
            }

            Long crc64 = crc_64_ecma(reinterpret_cast<const unsigned char *>(buf), numberOfBytes);

            Long crcTmp = funCodeAndCRC64.crc64;
            funCodeAndCRC64.crc64 = 0;
            crc64 = update_crc_64_ecma_bytes(crc64,
                                    reinterpret_cast<const unsigned char *>(&funCodeAndCRC64),
                                    sizeof(COMO_ZMQ_RPC_MSG_HEAD));

            if ((crcTmp != crc64) || (funCodeAndCRC64.msgSize != numberOfBytes)) {
                Logger::E("CZMQUtils::CzmqRecvBuf", "bad packet");
                eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
                return (-2 - zmq_errno());
            }
            eventCode = funCodeAndCRC64.eCode;
            hChannel = funCodeAndCRC64.hChannel;
        }
        else {
            numberOfBytes = 0;
        }
    }

    if (numberOfBytes == -1) {
        Logger::E("CZMQUtils::CzmqSendBuf", "errno %d", zmq_errno());
        eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
        return (-2 - zmq_errno());
    }

    return numberOfBytes;
}

/**
 * Receive message into zmq_msg_t, it should be rleased with zmq_msg_close(&msg)
 */
Integer CZMQUtils::CzmqRecvMsg(HANDLE& hChannel, Integer& eventCode,
                                     void *socket, zmq_msg_t& msg, int flags)
{
    /**
     * What waits inside here waits in a socket: a message that has not come
     * yet parks this thread for as long as the receive timeout, and for the
     * reply of a call that is being served, that is seconds. Saying so lets
     * the runtime treat this thread the way it treats one in native code -
     * it may be suspended there and then, and a monitor it holds may be
     * turned into one that others wait on instead of spinning at it.
     */
    ScopedComoNativeBlocking blocking;

    int numberOfBytes;
    COMO_ZMQ_RPC_MSG_HEAD funCodeAndCRC64;

    /**
     * Initialize the message up front. Nearly every failure of this function
     * is answered by the caller with zmq_msg_close(&msg), and a message that
     * was never initialized cannot be closed. An empty message costs nothing.
     */
    if (0 != zmq_msg_init(&msg)) {
        Logger::E("CZMQUtils::CzmqRecvMsg", "zmq_msg_init error, errno %d, %s",
                                zmq_errno(), zmq_strerror(zmq_errno()));
        eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
        return -1;
    }

    // Block until a message is available to be received from socket if flags != ZMQ_DONTWAIT
    numberOfBytes = zmq_recv(socket, &funCodeAndCRC64, sizeof(funCodeAndCRC64), flags);
    if (-1 == numberOfBytes) {
        /**
         * No retry loop here on purpose: zmq_recv() has already waited
         * ZMQ_RCV_TIMEOUT for a frame and no message has been started, so
         * the caller may simply call again. Retrying inside blocks for one
         * more ZMQ_RCV_TIMEOUT per round, which with the 36500-round cap
         * parked the thread for ~50 hours after the first idle timeout --
         * that is what stopped the service answering requests.
         */
        /**
         * Two of the ways this call ends are not faults:
         *
         *   EAGAIN - the receive timeout of an endpoint nobody is calling;
         *   ETERM  - what a receive parked in a socket answers when the
         *            context is being torn down at the end of the process.
         *
         * The second one is why a program that never called RPC still used to
         * print "Context was terminated" as an ERROR on its way out: the
         * listener thread is parked inside zmq_recv, and the way it is woken is
         * the context being shut down. Saying so at error level reports the
         * shutdown as a fault. Only the rest is worth a line.
         */
        int err = zmq_errno();
        if ((EAGAIN != err) && (ETERM != err)) {
            Logger::E("CZMQUtils::CzmqRecvMsg", "zmq_recv error, %d, %s",
                                            err, zmq_strerror(err));
        }
        eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
        return (-2 - zmq_errno());
    }
    else {
        int more = 0;
        size_t more_size = sizeof(more);
        int rc = zmq_getsockopt(socket, ZMQ_RCVMORE, &more, &more_size);
        if (0 != rc) {
            Logger::E("CZMQUtils::CzmqRecvMsg",
                      "zmq_getsockopt ZMQ_RCVMORE error, errno %d, %s",
                      zmq_errno(), zmq_strerror(zmq_errno()));
            eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
            return (-2 - zmq_errno());
        }
        if (more) {
            // Block until a message is available to be received from socket
            numberOfBytes = zmq_msg_recv(&msg, socket, 0);
            if (-1 == numberOfBytes) {
                if (EAGAIN == errno) {
                    int try_zmq_msg_recv = 0;
                    do {
                        // Nothing to read yet, do not burn the CPU on it
                        usleep(1000);
                        numberOfBytes = zmq_msg_recv(&msg, socket, 0);
                        if (-1 == numberOfBytes) {
                            if (EAGAIN == errno) {
                                try_zmq_msg_recv++;
                            }
                            else {
                                break;
                            }
                        }
                        else {
                            // A frame has been read: stop, see the note in
                            // the retry loop of the head above.
                            break;
                        }
                    } while (try_zmq_msg_recv < TRY_zmq_msg_recv_MIDMSG_TIMES);
                }

                if (-1 == numberOfBytes) {
                    Logger::E("CZMQUtils::CzmqRecvMsg", "zmq_msg_recv error, errno %d, %s",
                                            zmq_errno(), zmq_strerror(zmq_errno()));
                    // msg has already been zmq_msg_init
                    eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
                    return (-2 - zmq_errno());
                }
            }

            Long crc64 = crc_64_ecma(reinterpret_cast<const unsigned char *>(
                                            zmq_msg_data(&msg)), numberOfBytes);

            Long crcTmp = funCodeAndCRC64.crc64;
            funCodeAndCRC64.crc64 = 0;
            crc64 = update_crc_64_ecma_bytes(crc64,
                        reinterpret_cast<const unsigned char *>(&funCodeAndCRC64),
                        sizeof(COMO_ZMQ_RPC_MSG_HEAD));

            if ((crcTmp != crc64) || (funCodeAndCRC64.msgSize != numberOfBytes)) {
                Logger::E("CZMQUtils::CzmqRecvMsg", "bad packet");
                // msg has already been zmq_msg_init
                eventCode = MAKE_COMORT_ECODE(0x1, zmq_errno());
                return (-2 - zmq_errno());
            }
            eventCode = funCodeAndCRC64.eCode;
            hChannel = funCodeAndCRC64.hChannel;
        }
        else {
            /**
             * No payload follows the head, so the caller sees 0 and does not
             * take the message over: close the empty message here.
             */
            zmq_msg_close(&msg);
            numberOfBytes = 0;
        }
    }

    return numberOfBytes;
}


EndpointSocket *CZMQUtils::CzmqFindSocket(std::string& endpoint)
{
    Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);

#ifndef COMO_FUNCTION_SAFETY_RTOS
    std::unordered_map<std::string, EndpointSocket*>::iterator iter =
                                                     SharedSockets().find(endpoint);
    if (iter != SharedSockets().end()) {
        return iter->second;
    }
#else
    char **p = heap_StrToX->vHashmap((char*)endpoint.c_str(), true);
    if (nullptr != p) {
        return (EndpointSocket*)*p;
    }
#endif

    return nullptr;
}

static int get_monitor_event(void *socket, uint32_t& value, char *msg_data,
                                                         size_t& msg_data_size);
static void *rep_socket_monitor(void *endpointSocket);

void *CZMQUtils::CzmqSocketMonitor(const char *serverName)
{
#ifndef COMO_FUNCTION_SAFETY_RTOS
    EndpointSocket *endpointSocket = nullptr;

    if (nullptr == serverName) {
        Logger::E("CZMQUtils::CzmqSocketMonitor", "serverName is nullptr");
        return nullptr;
    }

    {
        Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);

        std::unordered_map<std::string, EndpointSocket*>::iterator iter =
                                      SharedSockets().find(std::string(serverName));
        if (iter != SharedSockets().end()) {
            endpointSocket = iter->second;
        }
    }

    if (nullptr == endpointSocket) {
        Logger::E("CZMQUtils::CzmqSocketMonitor", "no socket for \"%s\"", serverName);
        return nullptr;
    }

    pthread_t thread ;
    // REP socket monitor, all events
    int rc = zmq_socket_monitor(endpointSocket->socket,
                                endpointSocket->endpoint.c_str(), ZMQ_EVENT_ALL);
    if (0 != rc) {
        return nullptr;
    }

    Logger::D("CZMQUtils::CzmqSocketMonitor", "pthread_create");
    rc = pthread_create(&thread, NULL, rep_socket_monitor, endpointSocket);
    if (0 != rc) {
        return nullptr;
    }

    // Nobody joins this thread, let its resources go once it is done
    (void)pthread_detach(thread);
#endif
    return nullptr;
}

void CZMQUtils::CzmqShutdownMonitor()
{
#ifndef COMO_FUNCTION_SAFETY_RTOS
    /**
     * The monitor thread only looks at this flag between two endpoints, and
     * nothing else ever set it, so it would keep going for as long as the
     * process lives. Say the word here; whoever shuts the runtime down calls
     * this on its way out.
     */
    shutdown = true;
#endif
}

/**
 * Read one event off the monitor socket; return value and address
 * by reference, if not null, and event number by value. Returns -1
 * in case of error.
 */
static int get_monitor_event(void *socket, uint32_t& value, char *msg_data,
                                                          size_t& msg_data_size)
{
    // First frame in message contains event number and value
    zmq_msg_t msg;
    zmq_msg_init(&msg);
    if (zmq_msg_recv(&msg, socket, ZMQ_DONTWAIT) == -1) {
        zmq_msg_close(&msg);
        return -1;              // Interrupted, presumably
    }

    if (! zmq_msg_more(&msg)) {
        Logger::E("get_monitor_event", "bad packet 1.");
        zmq_msg_close(&msg);
        return -1;
    }

    /**
     * What one event writes in its first frame is six bytes: a number two wide
     * and a value four wide. A frame shorter than that is not an event, and
     * reading six bytes off it reads past it - ask before reading, the way the
     * second frame does before it copies.
     */
    if (zmq_msg_size(&msg) < 6) {
        Logger::E("get_monitor_event", "bad packet 1: %zu bytes, 6 are read.",
                  zmq_msg_size(&msg));
        zmq_msg_close(&msg);
        return -1;
    }

    uint8_t *data = (uint8_t *)zmq_msg_data(&msg);

    /**
     * Six bytes were asked for above, and here they are taken apart as two
     * numbers - but asking how many bytes a frame holds says nothing about
     * where those bytes begin, and libzmq puts a message where it pleases:
     * reading a two-wide number off `data`, and worse a four-wide one off
     * `data + 2`, asks of that address an alignment it was never given, which
     * is what UBSan answers every time ("load of misaligned address"). The
     * bytes are carried over by memcpy instead, which is content with any
     * address, and which takes each of the two on its own terms.
     */
    uint16_t event;
    uint32_t valueRead;
    memcpy(&event, data, sizeof(event));
    memcpy(&valueRead, data + 2, sizeof(valueRead));
    value = valueRead;

    /**
     * Second frame in message contains event address. The frame just read has
     * to be closed before msg is initialized again, or its buffer leaks.
     */
    zmq_msg_close(&msg);
    zmq_msg_init(&msg);

    if (zmq_msg_recv(&msg, socket, ZMQ_DONTWAIT) == -1) {
        zmq_msg_close(&msg);
        return -1;              //  Interrupted, presumably
    }

    if (zmq_msg_more(&msg)) {
        Logger::E("get_monitor_event", "bad packet 2.");
        zmq_msg_close(&msg);
        return -1;
    }

    if (msg_data) {
        uint8_t *data = (uint8_t *)zmq_msg_data(&msg);
        size_t size = zmq_msg_size(&msg);

        if (msg_data_size > (size + 1)) {
            memcpy(msg_data, data, size);
            msg_data[size] = '\0';
        }
        else {
            memcpy(msg_data, data, msg_data_size-1);
            msg_data[msg_data_size-1] = '\0';
        }
        msg_data_size = size;
    }

    zmq_msg_close(&msg);

    return event;
}

#ifndef COMO_FUNCTION_SAFETY_RTOS
static size_t nextMonitorSocket = 0;

/**
 * Hands out the endpoints in turn, one per call. Call it with
 * ComoConfig::CZMQUtils_ContextLock held; the caller takes a copy of the
 * endpoint, so the map is not touched any more once this returns.
 */
static EndpointSocket *NextMonitorSocket()
{
    if (SharedSockets().empty()) {
        return nullptr;
    }

    if (nextMonitorSocket >= SharedSockets().size()) {
        nextMonitorSocket = 0;
    }

    std::unordered_map<std::string, EndpointSocket*>::iterator iter = SharedSockets().begin();
    for (size_t i = 0;  i < nextMonitorSocket;  i++) {
        iter++;
    }
    nextMonitorSocket++;

    return iter->second;
}
#endif

// REP socket monitor thread
static void *rep_socket_monitor(void *endpointSocket)
{
#ifndef COMO_FUNCTION_SAFETY_RTOS
    void *pair = socketZMQ_PAIR.load(std::memory_order_acquire);

    if (nullptr == pair) {
        void *made = zmq_socket(CZMQUtils::CzmqGetContext(), ZMQ_PAIR);
        if (nullptr == made) {
            return nullptr;
        }
        /**
         * Whichever of them got here first is whose socket this is; the rest
         * let the one they made go and read back what the winner left.
         */
        if (!socketZMQ_PAIR.compare_exchange_strong(pair, made)) {
            (void)zmq_close(made);
        }
    }

    uint32_t value;
    static char msg_data[1025];
    size_t msg_data_size;

    while (! shutdown) {
        int event;
        int rc;

        /**
         * The endpoints are kept in a map that is shared with everybody
         * creating and closing sockets, so it may not be walked without the
         * lock, and the lock must not be held while this thread blocks on the
         * monitor socket. Take a copy of one endpoint and work with that.
         */
        std::string endpoint;
        {
            Mutex::AutoLock lock(ComoConfig::CZMQUtils_ContextLock);

            if (nullptr != endpointSocket) {
                endpoint = ((EndpointSocket*)endpointSocket)->endpoint;
            }
            else {
                EndpointSocket *epSocket = NextMonitorSocket();
                if (nullptr == epSocket) {
                    Logger::E("rep_socket_monitor", "no socket to monitor");
                    return nullptr;
                }
                endpoint = epSocket->endpoint;
            }
        }

        // get_monitor_event() writes back how much it actually read
        msg_data_size = sizeof(msg_data);

        rc = zmq_connect(socketZMQ_PAIR, endpoint.c_str());
        if (0 != rc) {
            Logger::V("ZMQ monitor", "cann't connect %s\n", endpoint.c_str());
            sleep(1);
            continue;
        }

        event = get_monitor_event(socketZMQ_PAIR, value, msg_data, msg_data_size);
        switch (event) {
            case ZMQ_EVENT_LISTENING:
                Logger::V("ZMQ monitor", "listening socket descriptor %d\n", value);
                Logger::V("ZMQ monitor", "listening socket address %s\n", msg_data);
                break;
            case ZMQ_EVENT_ACCEPTED:
                Logger::V("ZMQ monitor", "accepted socket descriptor %d\n", value);
                Logger::V("ZMQ monitor", "accepted socket address %s\n", msg_data);
                break;
            case ZMQ_EVENT_CLOSE_FAILED:
                Logger::V("ZMQ monitor", "socket close failure error code %d\n", value);
                Logger::V("ZMQ monitor", "socket address %s\n", msg_data);
                break;
            case ZMQ_EVENT_CLOSED:
                Logger::V("ZMQ monitor", "closed socket descriptor %d\n", value);
                Logger::V("ZMQ monitor", "closed socket address %s\n", msg_data);
                break;
            case ZMQ_EVENT_DISCONNECTED:
                Logger::V("ZMQ monitor", "disconnected socket descriptor %d\n", value);
                Logger::V("ZMQ monitor", "disconnected socket address %s\n", msg_data);
                break;
            default:
                if (zmq_errno() != EAGAIN) {
                    // this socket is invalid, close it
                    CZMQUtils::CzmqCloseSocketByName(endpoint.c_str());
                }
        }

        rc = zmq_disconnect(socketZMQ_PAIR, endpoint.c_str());
        if (0 != rc) {
            Logger::V("ZMQ monitor", "cann't disconnect %s\n", endpoint.c_str());
        }
    }
    /**
     * Nothing is closed here, and that is deliberate. Every endpoint gets a
     * monitor thread and they all read from this one socket, so it belongs to
     * the context rather than to whichever thread happens to be leaving: taking
     * it away here takes it away from the others while they are still reading
     * it, the read answers something unexpected, and the monitor's answer to
     * that is to close the endpoint's socket and ask for a new one - which is
     * how a service that had come back stopped being answered. Measured: five
     * cases of testBugHuntRPC, every one of them a service taken away and
     * brought back again, none of them about leaving the process.
     *
     * Whoever takes the context down closes it instead.
     */
#endif
    return nullptr;
}

void *CZMQUtils::CzmqPoll()
{
    zmq_pollitem_t *items;
    int itemNum;

    {
        Mutex::AutoLock lock(zmq_pollitemLock);
        if (zmq_pollitemNum <= 0) {
            CzmqGetSockets(nullptr, nullptr);
        }
        items = zmq_pollitems;
        itemNum = zmq_pollitemNum;
    }

    if ((nullptr == items) || (itemNum <= 0)) {
        Logger::E("CZMQUtils::CzmqPoll", "no socket to poll");
        return nullptr;
    }

    /**
     * If none of the requested events have occurred on any zmq_pollitem_t item,
     * zmq_poll() shall wait timeout microseconds for an event to occur on any
     * of the requested items. If the value of timeout is 0, zmq_poll() shall
     * return immediately. If the value of timeout is -1, zmq_poll() shall block
     * indefinitely until a requested event has occurred on at least one
     * zmq_pollitem_t. The resolution of timeout is 1 millisecond.
     *
     * The events and revents members of zmq_pollitem_t are bit masks constructed
     * by OR'ing a combination of the following event flags: ZMQ_POLLIN,
     * ZMQ_POLLOUT, ZMQ_POLLERR.
     */
    /** Poll the snapshot taken above: another CzmqGetSockets() call may
     * replace the array while this thread waits here.
     */
    if (-1 == zmq_poll(items, itemNum, -1)) {
        Logger::E("CZMQUtils::CzmqPoll", "zmq_poll error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
        return nullptr;
    }

    {
        Mutex::AutoLock lock(zmq_pollitemLock);

        for (int i = 0;  i < zmq_pollitemNum;  i++) {
            if (zmq_pollitems[i].revents & ZMQ_POLLIN) {
                zmq_pollitems[i].revents = 0;
                return zmq_pollitems[i].socket;
            }
        }
    }

    return nullptr;
}

/**
 * Closes the sockets an earlier CzmqGetSockets() call created, if any, and
 * releases the array holding them. Call it with zmq_pollitemLock held.
 */
static void ClosePollSockets()
{
    for (int i = 0;  i < zmq_pollitemNum;  i++) {
        if (nullptr != zmq_pollitems[i].socket) {
            (void)zmq_close(zmq_pollitems[i].socket);
            zmq_pollitems[i].socket = nullptr;
        }
    }

    free(zmq_pollitems);
    zmq_pollitems = nullptr;
    zmq_pollitemNum = 0;
}

/**
 * Binding (zmq_bind or zmq_connect) multiple ports to one endpoint is
 * incorrect, so the functionality of this function needs to be redesigned.
 */
int CZMQUtils::CzmqGetSockets(void *context, const char *endpoint)
{
    // The sockets of an earlier call are still open, they have to go first or
    // the array holding them is lost.
    ClosePollSockets();

    int pollitemNum = ComoConfig::ThreadPoolZmqActor_MAX_THREAD_NUM +
                                        ComoConfig::ThreadPoolZmqActor_RC_THREAD_NUM;
    /**
     * calloc, so that items not filled in yet do not read back as events for
     * some socket in case a poll happens before this returns.
     */
    zmq_pollitem_t *pollitems = (zmq_pollitem_t*)calloc(pollitemNum,
                                                    sizeof(zmq_pollitem_t));
    if (nullptr == pollitems) {
        Logger::E("CZMQUtils::CzmqGetSockets", "calloc error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
        return -1;
    }

    if (nullptr == context) {
        context = CzmqGetContext();
    }

    for (int i = 0;  i < pollitemNum;  i++) {
        // Socket to talk to dispatcher
        void *socket;
        if (i < ComoConfig::ThreadPoolZmqActor_MAX_THREAD_NUM) {
            socket = zmq_socket(context, ZMQ_REP);    // I am server
        }
        else {
            socket = zmq_socket(context, ZMQ_SUB);    // I am subscriber
            if (nullptr != socket) {
                /**
                 * A ZMQ_SUB socket starts out subscribed to nothing and would
                 * never report a message, so take everything.
                 */
                if (0 != zmq_setsockopt(socket, ZMQ_SUBSCRIBE, "", 0)) {
                    Logger::E("CZMQUtils::CzmqGetSockets",
                              "zmq_setsockopt ZMQ_SUBSCRIBE error, errno %d, %s",
                              zmq_errno(), zmq_strerror(zmq_errno()));
                    (void)zmq_close(socket);
                    socket = nullptr;
                }
            }
        }
        if (nullptr == socket) {
            Logger::E("CZMQUtils::CzmqGetSockets",
                      "zmq_socket error, errno %d, %s",
                      zmq_errno(), zmq_strerror(zmq_errno()));
            for (int j = 0;  j < i;  j++) {
                (void)zmq_close(pollitems[j].socket);
            }
            free(pollitems);
            return -1;
        }

        int rc;
        if (nullptr == endpoint) {
            rc = zmq_connect(socket, ComoConfig::localhostInprocEndpoint);
        }
        else {
            rc = zmq_connect(socket, endpoint);
        }
        if (0 != rc) {
            Logger::E("CZMQUtils::CzmqGetSockets",
                      "zmq_connect error, endpoint: \"%s\", errno %d, %s",
                      (nullptr == endpoint) ? ComoConfig::localhostInprocEndpoint
                                            : endpoint,
                      zmq_errno(), zmq_strerror(zmq_errno()));
            (void)zmq_close(socket);
            for (int j = 0;  j < i;  j++) {
                (void)zmq_close(pollitems[j].socket);
            }
            free(pollitems);
            return -1;
        }

        //
        // ZMQ_POLLIN
        // For ZeroMQ sockets, at least one message may be received from the
        // socket without blocking. For standard sockets this is equivalent
        // to the POLLIN flag of the poll() system call and generally means
        // that at least one byte of data may be read from fd without blocking.
        // ZMQ_POLLOUT
        // For ZeroMQ sockets, at least one message may be sent to the socket
        // without blocking. For standard sockets this is equivalent to the
        // POLLOUT flag of the poll() system call and generally means that at
        // least one byte of data may be written to fd without blocking.
        //
        pollitems[i].socket = socket;
        pollitems[i].fd = 0;
        pollitems[i].revents = 0;
        pollitems[i].events = ZMQ_POLLIN;
    }

    zmq_pollitems = pollitems;
    zmq_pollitemNum = pollitemNum;

    return 0;
}

/**
 * parameter example:
 *      tcpEndpoint:
 *          "tcp://127.0.0.1:1239"
 *          "tcp://*:1239"
 *      inprocEndpoint: "inproc://workers"(ComoConfig::localhostInprocEndpoint)
 */
int CZMQUtils::CzmqProxy(void *context, const char *tcpEndpoint,
                                                     const char *inprocEndpoint)
{
    int rc;

    if (nullptr == tcpEndpoint) {
        Logger::E("CZMQUtils::CzmqProxy", "tcpEndpoint is nullptr");
        return -1;
    }

    char bufEndpoint[4096];
    MiString::shrink(bufEndpoint, sizeof(bufEndpoint), tcpEndpoint);

    if (nullptr == context) {
        context = CzmqGetContext();
    }

    if (nullptr == context) {
        Logger::E("CZMQUtils::CzmqProxy", "context is nullptr");
        return -1;
    }

    /**
     *   ZMQ_REQ(3) <---> ROUTER (frontend)
     * (tcpEndpoint)        |
     *                  zmq_proxy
     *                      |
     *                   DEALER (backend) <---> ZMQ_REP(4)(inprocEndpoint)
     */

    // Socket to talk to clients
    void *clients = zmq_socket(context, ZMQ_ROUTER);
    if (nullptr == clients) {
        Logger::E("CZMQUtils::CzmqProxy",
                  "zmq_socket ZMQ_ROUTER error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
        return -2;
    }

    rc = zmq_bind(clients, bufEndpoint);
    if (0 != rc) {
        Logger::E("CZMQUtils::CzmqProxy",
                  "zmq_bind error, endpoint: \"%s\", errno %d, %s", bufEndpoint,
                  zmq_errno(), zmq_strerror(zmq_errno()));
        (void)zmq_close(clients);
        return -2;
    }

    /**
     * Socket to talk to workers
     *
     * Shared Queue
     * When the frontend is a ZMQ_ROUTER socket, and the backend is a ZMQ_DEALER
     * socket, the proxy shall act as a shared queue that collects requests from
     * a set of clients, and distributes these fairly among a set of services.
     * Requests shall be fair-queued from frontend connections and distributed
     * evenly across backend connections. Replies shall automatically return to
     * the client that made the original request.
     */
    void *workers = zmq_socket(context, ZMQ_DEALER);
    if (nullptr == workers) {
        Logger::E("CZMQUtils::CzmqProxy",
                  "zmq_socket ZMQ_DEALER error, errno %d, %s",
                  zmq_errno(), zmq_strerror(zmq_errno()));
        (void)zmq_close(clients);
        return -3;
    }

    if (nullptr == inprocEndpoint) {
        inprocEndpoint = ComoConfig::localhostInprocEndpoint;
    }
    rc = zmq_bind(workers, inprocEndpoint);
    if (0 != rc) {
        Logger::E("CZMQUtils::CzmqProxy",
                  "zmq_bind error, endpoint: \"%s\", errno %d, %s", inprocEndpoint,
                  zmq_errno(), zmq_strerror(zmq_errno()));
        (void)zmq_close(clients);
        (void)zmq_close(workers);
        return -3;
    }

    /**
     * Connect Worker threads to client threads via a queue proxy
     * The zmq_proxy() function starts the built-in ZMQ proxy in the current
     * application thread.
     * The proxy connects a frontend socket to a backend socket. Conceptually,
     * data flows from frontend to backend. Depending on the socket types,
     * replies may flow in the opposite direction. The direction is conceptual
     * only; the proxy is fully symmetric and there is no technical difference
     * between frontend and backend.
     *
     * Before calling zmq_proxy() you must set any socket options, and connect
     * or bind both frontend and backend sockets. The two conventional proxy
     * models are:
     * zmq_proxy() runs in the current thread and returns only if/when the
     * current context is closed.
     * If the capture socket is not NULL, the proxy shall send all messages,
     * received on both frontend and backend, to the capture socket. The capture
     * socket should be a ZMQ_PUB, ZMQ_DEALER, ZMQ_PUSH, or ZMQ_PAIR socket.
     *
     * The zmq_proxy() function always returns -1 and errno set to ETERM (the 0MQ
     * context associated with either of the specified sockets was terminated).
     */
    (void)zmq_proxy(clients, workers, nullptr);

    // We never get here, but clean up anyhow
    (void)zmq_close(clients);
    (void)zmq_close(workers);
    /**
     * The context is the one shared by every socket of this process, it is not
     * this function's to destroy: doing so would pull the ground from under
     * all of the sockets still in use.
     */

    return 0;
}

/**
 * CZMQUtils::CzmqGetRepSocket, Obtain an ZMQ_REP-type socket, zmq_connect to
 * an endpoint.
 */
void *CZMQUtils::CzmqGetRepSocket(void *context, const char *endpoint)
{
    char bufEndpoint[4096];

    if (nullptr == endpoint) {
        endpoint = ComoConfig::localhostInprocEndpoint;
    }
    else {
        endpoint = MiString::shrink(bufEndpoint, sizeof(bufEndpoint), endpoint);
    }

    if (nullptr == context) {
        context = CzmqGetContext();
        if (nullptr == context) {
            return nullptr;
        }
    }

    void *worker  = zmq_socket(context, ZMQ_REP);
    if (nullptr != worker ) {
        int rc = zmq_connect(worker, endpoint);
        if (0 != rc) {
            /**
             * ETERM means the context has been shut down, which is what the
             * end of the process looks like from here: a listener thread that
             * is started that late has nothing to listen on, and saying so at
             * error level reports the shutdown as a fault. The answer is the
             * same either way - no socket - so only the rest is worth a line.
             */
            int err = zmq_errno();
            if (ETERM != err) {
                Logger::E("CZMQUtils::CzmqGetRepSocket",
                          "zmq_connect error, endpoint: \"%s\", errno %d, %s",
                          endpoint, err, zmq_strerror(err));
            }
            (void)zmq_close(worker);
            return nullptr;
        }

        // The worker-side REP socket never goes through CzmqConnectSocket(),
        // so apply the same timeout / HWM bounds here that CzmqConnectSocket()
        // applies to the client-side REQ socket. Without these the worker
        // can block indefinitely on send/recv and accumulate a backlog that
        // eventually drops every new request.
        const int timeout = CZMQUtils::GetRecvTimeout();

        if (0 != zmq_setsockopt(worker, ZMQ_RCVTIMEO,
                                          &timeout, sizeof(int))) {
            Logger::E("CZMQUtils::CzmqGetRepSocket",
                      "zmq_setsockopt ZMQ_RCVTIMEO error, errno %d, %s",
                      zmq_errno(), zmq_strerror(zmq_errno()));
        }
        if (0 != zmq_setsockopt(worker, ZMQ_SNDTIMEO,
                                          &timeout, sizeof(int))) {
            Logger::E("CZMQUtils::CzmqGetRepSocket",
                      "zmq_setsockopt ZMQ_SNDTIMEO error, errno %d, %s",
                      zmq_errno(), zmq_strerror(zmq_errno()));
        }
        int hwm = 10000;
        if (0 != zmq_setsockopt(worker, ZMQ_RCVHWM, &hwm, sizeof(hwm))) {
            Logger::E("CZMQUtils::CzmqGetRepSocket",
                      "zmq_setsockopt ZMQ_RCVHWM error, errno %d, %s",
                      zmq_errno(), zmq_strerror(zmq_errno()));
        }
        if (0 != zmq_setsockopt(worker, ZMQ_SNDHWM, &hwm, sizeof(hwm))) {
            Logger::E("CZMQUtils::CzmqGetRepSocket",
                      "zmq_setsockopt ZMQ_SNDHWM error, errno %d, %s",
                      zmq_errno(), zmq_strerror(zmq_errno()));
        }

        return worker;
    }

    return nullptr;
}

/**
 * A socket of type ZMQ_PUB is used by a publisher to distribute data. Messages
 * sent are distributed in a fan out fashion to all connected peers.
 *
 * The zmq_recv function is not implemented for this socket type. This means
 * that it can only send messages, not receive messages.
 *
 * When a ZMQ_PUB socket enters the mute state due to having reached the high
 * water mark for a subscriber, then any messages that would be sent to the
 * subscriber in question shall instead be dropped until the mute state ends.
 * The zmq_send() function shall never block for this socket type.
 */
void *CZMQUtils::CzmqGetPubSocket(void *context, const char *endpoint)
{
    char bufEndpoint[4096];

    if (nullptr == endpoint) {
        return nullptr;
    }

    endpoint = MiString::shrink(bufEndpoint, sizeof(bufEndpoint), endpoint);

    if (nullptr == context) {
        context = CzmqGetContext();
        if (nullptr == context) {
            return nullptr;
        }
    }

    void *publisher = zmq_socket(context, ZMQ_PUB);
    if (nullptr != publisher) {
        int rc = zmq_bind(publisher, endpoint);
        if (0 != rc) {
            Logger::E("CZMQUtils::CzmqGetPubSocket",
                      "zmq_bind error, endpoint: \"%s\", errno %d, %s", endpoint,
                      zmq_errno(), zmq_strerror(zmq_errno()));
            (void)zmq_close(publisher);
            return nullptr;
        }

        //zmq_setsockopt(publisher, ZMQ_SNDHWM, &nMaxNum, sizeof(nMaxNum));
        return publisher;
    }

    return nullptr;
}

/**
 * A socket of type ZMQ_SUB is used by a subscriber to subscribe to data
 * distributed by a publisher. Initially a ZMQ_SUB socket is not subscribed to
 * any messages, use the ZMQ_SUBSCRIBE option of zmq_setsockopt to specify which
 * messages to subscribe to. The zmq_send() function is not implemented for this
 * socket type.
 */
void *CZMQUtils::CzmqGetSubSocket(void *context, const char *endpoint)
{
    char bufEndpoint[4096];

    if (nullptr == endpoint) {
        return nullptr;
    }

    endpoint = MiString::shrink(bufEndpoint, sizeof(bufEndpoint), endpoint);

    if (nullptr == context) {
        context = CzmqGetContext();
        if (nullptr == context) {
            return nullptr;
        }
    }

    void *subscriber = zmq_socket(context, ZMQ_SUB);
    if (nullptr != subscriber) {
        /**
         * A ZMQ_SUB socket starts out subscribed to nothing and so would never
         * report a message, tell it to take everything.
         */
        if (0 != zmq_setsockopt(subscriber, ZMQ_SUBSCRIBE, "", 0)) {
            Logger::E("CZMQUtils::CzmqGetSubSocket",
                      "zmq_setsockopt ZMQ_SUBSCRIBE error, errno %d, %s",
                      zmq_errno(), zmq_strerror(zmq_errno()));
            (void)zmq_close(subscriber);
            return nullptr;
        }

        int rc = zmq_connect(subscriber, endpoint);
        if (0 != rc) {
            Logger::E("CZMQUtils::CzmqGetSubSocket",
                      "zmq_connect error, endpoint: \"%s\", errno %d, %s", endpoint,
                      zmq_errno(), zmq_strerror(zmq_errno()));
            (void)zmq_close(subscriber);
            return nullptr;
        }

        return subscriber;
    }

    return nullptr;
}

} // namespace como
