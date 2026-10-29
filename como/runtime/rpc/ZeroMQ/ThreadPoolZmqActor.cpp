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

#include <unistd.h>
#include <assert.h>
#include <cerrno>
#include <csignal>
#include <pthread.h>
#include <limits.h>
#include <string.h>
#include "mutex.h"
#include "zmq.h"
#include "util/comolog.h"
#include "ComoConfig.h"
#include "ComoContext.h"
#include "registry.h"
#include "ThreadPoolZmqActor.h"
#include "CZMQUtils.h"
#include "CZMQParcel.h"
#include "RuntimeMonitor.h"
#include "ComoerrorHelper.h"
#ifdef RedundantComputing_SUPPORT
  #include "PaxosUtils.h"
#endif

namespace como {

static struct timespec lastCheckConnExpireTime = {0, 0};
static bool LivingWorker(TPZA_Executor::Worker *worker);

//-------------------------------------------------------------------------
// TPZA : ThreadPoolZmqActor
TPZA_Executor::Worker::Worker(CZMQChannel *channel, AutoPtr<IStub> stub,
                                                          std::string& endpoint)
    : mStub(stub)
    , mWorkerStatus(WORKER_TASK_READY)
    , mEndpoint(endpoint)
    , state(0)
{
    clock_gettime(CLOCK_MONOTONIC, &lastAccessTime);
    channel->GetServerObjectId(mChannel);
}

TPZA_Executor::Worker::~Worker()
{
/**
 * The ZeroMQ socket managed by ZeroMQ/zmq_sockets are always open. In order to
 * improve the efficiency of use, always maintain the connection with all servers.
 */
}

static void SendECode(HANDLE hChannel, void *socket, ECode ec)
{
    // Need log, CzmqSendBuf has output log, otherwise will have to continue
    (void)CZMQUtils::CzmqSendBuf(hChannel, ec, socket,
                                              (const void *)&ec, sizeof(ECode));
}

/**
 * `TPZA_Executor::Worker` worker implements the IStub interface, it is a task.
 * This thread gets `worker` and others commands, and do it.
 */
void *ThreadPoolZmqActor::threadHandleMessage(void *threadData)
{
    void     *socket;
    HANDLE    hChannel;
    Integer   eventCode;
    zmq_msg_t msg;
    ECode     ec;
    HANDLE    resData;
    Long      resSize;
    Integer   iRet;
    AutoPtr<TPZA_Executor::Worker> worker;

    (void)ComoContext::Wait_Starting_ComoRuntime();

    socket = CZMQUtils::CzmqGetRepSocket(nullptr, nullptr);
    if (nullptr == socket) {
        /**
         * Nothing to listen on. While the runtime is leaving that is the
         * ordinary answer - the context has been shut down, and every socket
         * operation answers ETERM from then on - so a thread started that late
         * goes away quietly instead of reporting the shutdown as an error.
         */
        if (shutdown) {
            Logger::D("threadHandleMessage",
                      "the context is gone, no socket to listen on, leaving");
        }
        else {
            Logger::E("threadHandleMessage", "socket is nullptr");
        }
        return nullptr;
    }

  while (! shutdown) {
    /**
     * The worker is picked per request, and it must not carry over from the one
     * before: a request that finds nothing would otherwise act on the worker of
     * the request before it.
     *
     * Setting it to nothing is also what lets go of the reference this thread
     * took for the request - the list may have given its own up in the meantime
     * (see PickWorkerByChannelHandle), and then this one is the last.
     */
    worker = nullptr;

    iRet = CZMQUtils::CzmqRecvMsg(hChannel, eventCode, socket, msg, 0);
    if (iRet > 0) {
        int option_value = -1;

        size_t option_len = sizeof(option_value);
        int rc = zmq_getsockopt(socket, ZMQ_TYPE, &option_value, &option_len);
        if (0 != rc) {
            Logger::E("ThreadPoolZmqActor::threadHandleMessage",
                                        "zmq_getsockopt error, errno %d %s",
                                        zmq_errno(), zmq_strerror(zmq_errno()));
            CZMQUtils::CzmqCloseSocket(socket);
            return nullptr;
        }

        if ((ZMQ_SUB == option_value) && (ZmqFunCode::Method_Invoke != eventCode)) {
            zmq_msg_close(&msg);
            /**
             * A subscriber is not asked and does not answer: sending on a
             * ZMQ_SUB socket only fails, so drop the request here.
             */
            Logger::E("threadHandleMessage",
                             "Bad socket type: a ZMQ_SUB socket has no reply");
            continue;
        }

        /**
         * The goto statement here, if removed by the `do {} while (0);` method,
         * will cause confusion due to the break in the do-while loop and the
         * break in the switch-case.
         */
        switch (eventCode) {
            case ZmqFunCode::Method_Invoke: {
                AutoPtr<IParcel> resParcel;

                PickWorkerByChannelHandle(hChannel, true, worker);
                if (nullptr == worker) {
                    zmq_msg_close(&msg);
                    Logger::E("threadHandleMessage",
                                            "Method_Invoke, Bad channel value");
                    SendECode(0, socket, ZMQ_BAD_PACKET);
                    break;
                }

#ifdef COMO_FUNCTION_SAFETY_RTOS
                void *buf = CZMQParcel::MemPoolAlloc(sizeof(CZMQParcel));
                if (nullptr == buf) {
                    Logger::E("threadHandleMessage",
                                "Method_Invoke, new CZMQParcel return nullptr");
                    resData = reinterpret_cast<HANDLE>((char*)"");
                    resSize = 1;
                    ec = E_OUT_OF_MEMORY_ERROR;
                    goto HandleMessage_Method_Invoke;
                }

                CZMQParcel *czmqParcel = new(buf) CZMQParcel();
                AutoPtr<IParcel> argParcel = czmqParcel;
                czmqParcel->SetFunFreeMem(CZMQParcel::MemPoolFree, 0);
#else
                AutoPtr<IParcel> argParcel = new CZMQParcel();
                if (nullptr == argParcel) {
                    Logger::E("threadHandleMessage",
                                "Method_Invoke, new CZMQParcel return nullptr");
                    resData = reinterpret_cast<HANDLE>((char*)"");
                    resSize = 1;
                    ec = E_OUT_OF_MEMORY_ERROR;
                    goto HandleMessage_Method_Invoke;
                }
#endif

                ec = argParcel->SetData(reinterpret_cast<HANDLE>(
                                       zmq_msg_data(&msg)), zmq_msg_size(&msg));
                if (FAILED(ec)) {
                    Logger::E("threadHandleMessage",
                                     "Method_Invoke, argParcel->SetData error");
                    resData = reinterpret_cast<HANDLE>((char*)"");
                    resSize = 1;
                    goto HandleMessage_Method_Invoke;
                }

#ifdef COMO_FUNCTION_SAFETY_RTOS
                buf = CZMQParcel::MemPoolAlloc(sizeof(CZMQParcel));
                if (nullptr == buf) {
                    Logger::E("threadHandleMessage",
                                "Method_Invoke, new CZMQParcel return nullptr");
                    resData = reinterpret_cast<HANDLE>((char*)"");
                    resSize = 1;
                    ec = E_OUT_OF_MEMORY_ERROR;
                    goto HandleMessage_Method_Invoke;
                }

                czmqParcel = new(buf) CZMQParcel();
                resParcel = czmqParcel;
                czmqParcel->SetFunFreeMem(CZMQParcel::MemPoolFree, 0);
#else
                resParcel = new CZMQParcel();
                if (nullptr == resParcel) {
                    Logger::E("threadHandleMessage",
                                "Method_Invoke, new CZMQParcel return nullptr");
                    resData = reinterpret_cast<HANDLE>((char*)"");
                    resSize = 1;
                    ec = E_OUT_OF_MEMORY_ERROR;
                    goto HandleMessage_Method_Invoke;
                }
#endif

                ec = worker->mStub->Invoke(argParcel, resParcel);

                /**
                 * A call that did not go through answers with a reason and
                 * lets go of the parcel it was given, so nothing is left to
                 * take a result out of, see InterfaceStub::Invoke(). The
                 * reason is what goes back to the caller and it goes back on
                 * its own: reaching into a parcel that is not there took the
                 * whole process with it, and one call that cannot be carried
                 * out is not a reason for the other peers to lose their
                 * service.
                 */
                if (nullptr == resParcel) {
                    resData = reinterpret_cast<HANDLE>((char*)"");
                    resSize = 1;
                    goto HandleMessage_Method_Invoke;
                }

                resParcel->GetData(resData);
                resParcel->GetDataSize(resSize);

                /**
                 * A call that did not go through has nothing to hand back, and
                 * a parcel nothing was written to holds no bytes at all - but
                 * what is owed here is an answer, not a parcel: this is the
                 * socket that has to answer before it may be asked again, and
                 * nothing sent of a request that came in leaves it answering
                 * "Operation cannot be accomplished in current state" (EFSM) to
                 * every request after it, for as long as this service lives -
                 * for every peer calling on it, while the peer that asked waits
                 * for an answer that is not coming.
                 *
                 * Nothing to say is one byte, the way every other answer to a
                 * call that did not go through says so: no bytes is a length
                 * CzmqSendBuf() does not send.
                 */
                if ((0 == resSize) || (0 == resData)) {
                    resData = reinterpret_cast<HANDLE>((char*)"");
                    resSize = 1;
                }

HandleMessage_Method_Invoke:
                zmq_msg_close(&msg);
                if (ZMQ_SUB != option_value) {
                    // Need log, CzmqSendBuf has output log, otherwise will have
                    // to continue
                    (void)CZMQUtils::CzmqSendBuf(worker->mChannel, ec,
                                        socket, (const void *)resData, resSize);
                }
                else {
                    // TODO
                    /**
                     * Redundant computing, by broadcasting incoming requests,
                     * using a data synchronization mechanism to write out the
                     * result.
                     */

#ifdef RedundantComputing_SUPPORT
                    PaxosUtils::PhxSendBuf(ComoContext::gEchoServer,
                                        worker->mChannel, ec,
                                        socket, (const void *)resData, resSize);
#endif
                }

                // `ReleaseWorker`, This Worker is a daemon
                clock_gettime(CLOCK_MONOTONIC, &(worker->lastAccessTime));

                // It shouldn't be WORKER_TASK_FINISH.
                // A request ends, but the channel still needs to be.
                worker->mWorkerStatus = WORKER_TASK_DAEMON_RUNNING;
                break;
            }

            case ZmqFunCode::GetComponentMetadata: {
                Array<Byte>* metadata = nullptr;
                AutoPtr<IMetaComponent> mc;

                PickWorkerByChannelHandle(hChannel, true, worker);
                if (nullptr == worker) {
                    zmq_msg_close(&msg);
                    Logger::E("threadHandleMessage",
                              "GetComponentMetadata, Bad channel value 0x%lX", hChannel);
                    SendECode(0, socket, E_NOT_FOUND_EXCEPTION);
                    break;
                }

#ifdef COMO_FUNCTION_SAFETY_RTOS
                void *buf = CZMQParcel::MemPoolAlloc(sizeof(CZMQParcel));
                if (nullptr == buf) {
                    Logger::E("threadHandleMessage",
                         "GetComponentMetadata, new CZMQParcel return nullptr");
                    ec = E_OUT_OF_MEMORY_ERROR;
                    goto HandleMessage_GetComponentMetadata;
                }

                CZMQParcel *czmqParcel = new(buf) CZMQParcel();
                AutoPtr<IParcel> argParcel = czmqParcel;
                czmqParcel->SetFunFreeMem(CZMQParcel::MemPoolFree, 0);
#else
                AutoPtr<IParcel> argParcel = new CZMQParcel();
                if (nullptr == argParcel) {
                    Logger::E("threadHandleMessage",
                         "GetComponentMetadata, new CZMQParcel return nullptr");
                    ec = E_OUT_OF_MEMORY_ERROR;
                    goto HandleMessage_GetComponentMetadata;
                }
#endif

                ec = argParcel->SetData(reinterpret_cast<HANDLE>(
                                       zmq_msg_data(&msg)), zmq_msg_size(&msg));

                if (FAILED(ec)) {
                    Logger::E("threadHandleMessage",
                              "GetComponentMetadata, argParcel->SetData error");
                    goto HandleMessage_GetComponentMetadata;
                }

                CoclassID cid;
                ec = argParcel->ReadCoclassID(cid);
                if (FAILED(ec)) {
                    /**
                     * Asked about a component, and what came did not bring a
                     * whole CoclassID: there is nothing here to look for, and
                     * what `cid` holds now is whatever stood in this bit of the
                     * thread's stack - following `*cid.mCid` out of it follows
                     * no pointer anybody put there.
                     */
                    Logger::E("threadHandleMessage",
                              "GetComponentMetadata, ReadCoclassID error,"
                                                        " ECode: 0x%X(%s)", ec,
                              ComoerrorHelper::GetEcErrorInfo(ec));
                    goto HandleMessage_GetComponentMetadata;
                }

                /**
                 * What a CoclassID carries is the uuid of a coclass and, behind
                 * it, the component that coclass belongs to - and there need
                 * not be one: whether there is is written down as a tag, and a
                 * request anybody's own writes says TAG_NULL when there is not,
                 * which is read back as nothing behind the uuid. Asking after
                 * `*cid.mCid` then is asking after a component no request
                 * named.
                 */
                if (nullptr == cid.mCid) {
                    Logger::E("threadHandleMessage",
                              "GetComponentMetadata, no component to coclass"
                                                     " 0x%X", cid.mUuid.mData1);
                    ec = E_NOT_FOUND_EXCEPTION;
                    goto HandleMessage_GetComponentMetadata;
                }

                ec = CoGetComponentMetadata(*cid.mCid, nullptr, mc);
                if (FAILED(ec)) {
                    Logger::E("threadHandleMessage",
                               "CoGetComponentMetadata error, ECode: 0x%X(%s)", ec,
                               ComoerrorHelper::GetEcErrorInfo(ec));
                    ReleaseCoclassID(cid);
                    goto HandleMessage_GetComponentMetadata;
                }

                ec = mc->GetSerializedMetadata(metadata);

                ReleaseCoclassID(cid);
                if (SUCCEEDED(ec)) {
                    (void)CZMQUtils::CzmqSendBuf(worker->mChannel, ec,
                           socket, metadata->GetPayload(), metadata->GetLength());
                }
                else {
                    (void)CZMQUtils::CzmqSendBuf(worker->mChannel, ec,
                                                          socket, (char*)"", 1);
                }
                /**
                 * The answer of an argument the callee looks after is a
                 * place, and the room it stands in was made by the side that
                 * answered: it has been sent, so this side lets it go.
                 */
                delete metadata;

                // The reply is on its way, the message itself is done with
                zmq_msg_close(&msg);

                // `ReleaseWorker`, This Worker is a daemon
                worker->mWorkerStatus = WORKER_TASK_DAEMON_RUNNING;
                clock_gettime(CLOCK_MONOTONIC, &(worker->lastAccessTime));
                break;

HandleMessage_GetComponentMetadata:
                zmq_msg_close(&msg);
                (void)CZMQUtils::CzmqSendBuf(worker->mChannel, ec,
                                                          socket, (char*)"", 1);

                // `ReleaseWorker`, This Worker is a daemon
                worker->mWorkerStatus = WORKER_TASK_DAEMON_RUNNING;
                break;
            }

            case ZmqFunCode::Actor_IsPeerAlive: {
                #pragma pack(1)
                struct PeerState {
                    Long state;
                    Boolean alive;
                };
                #pragma pack()
                PeerState peerState;
                peerState.alive = true;
                peerState.state = 0;

                /**
                 * The worker has to be looked up first: what is being asked
                 * about is the state of the object this channel stands for,
                 * and until the worker is found there is nothing to report.
                 */
                PickWorkerByChannelHandle(hChannel, true, worker);
                if (nullptr == worker) {
                    peerState.alive = false;
                }
                else {
                    /**
                     * It was asked for and it answered, whatever came of it:
                     * the worker was asked about, and that is what keeps it
                     * here.
                     */
                    worker->mWorkerStatus = WORKER_TASK_DAEMON_RUNNING;
                    clock_gettime(CLOCK_MONOTONIC, &(worker->lastAccessTime));

                    if (zmq_msg_size(&msg) < sizeof(Long)) {
                        /**
                         * Whether the peer is there is answered out of nothing
                         * this request carries, and there is no identifier in
                         * it to remember: eight bytes were read out of five,
                         * which read past them into whatever stands beside the
                         * message - and what was read was written down as this
                         * peer's identifier and handed back with the answer to
                         * the request after it.
                         */
                        peerState.alive = false;
                    }
                    else {
                        peerState.state = worker->state;

                        // Remember the Identifier (a Long type data) passed in
                        // the client request
                        memcpy(&worker->state, zmq_msg_data(&msg), sizeof(Long));
                    }
                }

                (void)CZMQUtils::CzmqSendBuf(hChannel, NOERROR, socket,
                                   (const void *)&peerState, sizeof(peerState));

                zmq_msg_close(&msg);

                break;
            }

            case ZmqFunCode::Object_Release: {
                Long hash;
                Boolean offExportTable = false;

                PickWorkerByChannelHandle(hChannel, true, worker);
                if ((nullptr == worker) || (zmq_msg_size(&msg) < sizeof(Long))) {
                    Logger::E("threadHandleMessage",
                                            "Object_Release, Bad channel value");
                    ec = ZMQ_BAD_PACKET;
                    goto HandleMessage_Object_Release;
                }

                /**
                 * Eight bytes of the message stand for what is to be released,
                 * and they are taken as a Long here - but asking how many
                 * bytes a message holds says nothing about where those bytes
                 * begin, and a Long read out of an address that is not one of
                 * its own is not a read at all: UBSan says so on every call
                 * ("load of misaligned address ... for type 'Long', which
                 * requires 8 byte alignment"). So the bytes are carried over
                 * by memcpy, which asks nothing of the address. The same is
                 * done twice more in this function.
                 */
                memcpy(&hash, zmq_msg_data(&msg), sizeof(Long));

                // At this time, the Channel object may be released itself.
                if (0 != hash) {
                    if (IsExportObjectService(RPCType::Remote, hash)) {
                        /**
                         * It was put forward as a service, so one caller
                         * letting go of it is not the whole story: it stays on
                         * the export table, which is what lets the next client
                         * that asks for the service by name be answered. What
                         * goes is what this caller had of it.
                         */
                        Logger::D("threadHandleMessage",
                                  "Object_Release: 0x%lX is a service, it stays"
                                  " on the export table", hash);
                    }
                    else {
                        ec = UnregisterExportObjectById(RPCType::Remote, hash);
                        if (FAILED(ec)) {
                            Logger::E("threadHandleMessage",
                                      "Object_Release error, ECode: 0x%X(%s)", ec,
                                      ComoerrorHelper::GetEcErrorInfo(ec));
                        }
                        else {
                            offExportTable = true;
                        }
                    }
                }

                // `ReleaseWorker` will NOT delete this work
                /**
                 * What this worker stands for is off the export table, so
                 * nobody can ask for it by name any more: its task is over,
                 * and the place it took in the list may be taken by another
                 * once there is no room left - the places are few, see
                 * ComoConfig::MAX_SIZE_WorkerList, and a service that hands
                 * out an object per call runs out of them within as many
                 * calls.
                 *
                 * The worker itself stays where it is until that place is
                 * needed, so that a channel its client is still calling on
                 * keeps answering: what a method invoke looks for is the
                 * worker, and a service released this way is expected to go on
                 * working.
                 */
                worker->mWorkerStatus = offExportTable ? WORKER_TASK_FINISH
                                                      : WORKER_TASK_DAEMON_RUNNING;
                clock_gettime(CLOCK_MONOTONIC, &(worker->lastAccessTime));

HandleMessage_Object_Release:
                zmq_msg_close(&msg);
                SendECode(hChannel, socket, ec);

                break;
            }

            case ZmqFunCode::ReleasePeer: {

                /**
                 * Whether this peer is a service is asked before the worker is
                 * picked, because it decides both: a service keeps its worker
                 * and keeps its place on the export table, and anything else
                 * loses both - `ReleaseWorker` will DELETE this work, which is
                 * what the 'false' of PickWorkerByChannelHandle means.
                 */
                const Boolean peerIsService = IsExportObjectService(
                                                    RPCType::Remote, hChannel);

                /**
                 * What is handed out for a service is a reference of this
                 * thread's own; for anything else nothing is handed out at all -
                 * the worker was released and taken off the list by the call, so
                 * there is nothing left for the code below to touch.
                 */
                const Boolean peerFound = PickWorkerByChannelHandle(hChannel,
                                                        peerIsService, worker);

                if ((! peerFound) || (zmq_msg_size(&msg) < sizeof(Long))) {
                    Logger::E("threadHandleMessage",
                                                "ReleasePeer, Bad channel value");
                    ec = ZMQ_BAD_PACKET;
                    goto HandleMessage_Object_ReleasePeer;
                }

                if (peerIsService) {
                    /**
                     * A peer that was put forward as a service - AddService() -
                     * is asked for by name by every client that comes along, so
                     * one client saying it is done with it takes nothing away
                     * from the next one: what is released here is what this
                     * client had, and the service stays where clients can find
                     * it, with the worker that answers for it.
                     */
                    Logger::D("threadHandleMessage",
                              "ReleasePeer: 0x%lX is a service, it stays on the"
                              " export table with its worker", hChannel);
                    clock_gettime(CLOCK_MONOTONIC, &(worker->lastAccessTime));
                    ec = NOERROR;
                }
                else {
                    // now, hChannel is mServerObjectId, reference to
                    // CZMQUtils::CzmqSendBuf in class CZMQChannel
                    ec = UnregisterExportObjectById(RPCType::Remote, hChannel);
                    if (FAILED(ec)) {
                        /**
                         * A peer that is not in the export table any more was
                         * released already, and that says nothing about whether
                         * it was there: that is what the worker above answers,
                         * and it was found. Reporting a failure here has
                         * ReleaseStub() say the peer is gone while it was
                         * released all the same.
                         */
                        Logger::D("threadHandleMessage",
                                  "ReleasePeer: no export object 0x%lX, released"
                                  " with its worker", hChannel);
                        ec = NOERROR;
                    }
                }

HandleMessage_Object_ReleasePeer:
                zmq_msg_close(&msg);
                SendECode(hChannel, socket, ec);

                break;
            }

            case ZmqFunCode::RuntimeMonitor: {
                Array<Byte> resBuffer;
                RTM_Command rtmCommand;

                /**
                 * Twelve bytes of a message say what a command asks for, and
                 * what is read as those twelve out of a message that does not
                 * hold them is whatever stood beside it in the heap. Whether
                 * the monitor is to be started, or stopped, is asked of that.
                 */
                if (zmq_msg_size(&msg) < sizeof(RTM_Command)) {
                    Logger::E("threadHandleMessage",
                                           "RuntimeMonitor, Too short a command");
                    ec = ZMQ_BAD_PACKET;
                    goto HandleMessage_RuntimeMonitor;
                }

                /**
                 * The command is read into one of its own rather than asked of
                 * the bytes where they lie: a message is a span of bytes
                 * placed where libzmq pleased, and asked only how long it is -
                 * so laying a struct over that address, which is what the
                 * pointer used to do, is reading a struct out of an address
                 * that is not one of its own (UBSan again: "member access
                 * within misaligned address ... for type 'struct
                 * RTM_Command'"). The twelve bytes above were asked for; this
                 * carries them over.
                 */
                memcpy(&rtmCommand, zmq_msg_data(&msg), sizeof(RTM_Command));

                /**
                 * The monitor has to be running for a command of it to have
                 * anything to answer with - what it reports is written into
                 * queues it sets up when it starts, see
                 * RuntimeMonitor::StartMonitorOnce().
                 */
                if (FAILED(RuntimeMonitor::StartMonitorOnce())) {
                    ec = E_OUT_OF_MEMORY_ERROR;
                    goto HandleMessage_RuntimeMonitor;
                }

                PickWorkerByChannelHandle(hChannel, true, worker);

                /**
                 * Two of the commands are about an object: they switch the
                 * watching of the calls of the one whose channel they name, and
                 * with no worker behind that name there is nothing to switch.
                 * The rest are about this process - what it has taken of the
                 * cpu, what one of its queues holds, what it has handed out -
                 * and are answered whoever asks.
                 *
                 * Answered to whoever asks is what this used to refuse: a peer
                 * that named a worker that is gone (a monitor watching a
                 * service that has been recycled, say) got nothing at all back,
                 * and the refusal was written down as an error of this process
                 * - one line every time the peer asked, for as long as it went
                 * on asking, which is what a monitor does. The name a peer uses
                 * is that peer's to get wrong; the status being asked for is
                 * this process's to answer.
                 */
                switch (rtmCommand.command) {
                    case RTM_CommandType::CMD_Server_Activate_InvokeMethod:
                    case RTM_CommandType::CMD_Server_Deactivate_InvokeMethod: {
                        if (nullptr == worker) {
                            Logger::D("threadHandleMessage",
                                      "a monitor command named channel 0x%lX,"
                                      " which is nobody's any more",
                                      (unsigned long)(size_t)hChannel);
                            ec = ZMQ_BAD_PACKET;
                            goto HandleMessage_RuntimeMonitor;
                        }

                        CStub::From(worker->mStub)->mMonitorInvokeMethod =
                              (RTM_CommandType::CMD_Server_Activate_InvokeMethod
                                                    == rtmCommand.command);
                        /**
                         * The command asks for nothing back but the word that
                         * it was carried out, so that is what has to be said:
                         * `ec` still holds what the request before this one
                         * left in it, which answers no question of this one.
                         */
                        ec = NOERROR;
                        goto HandleMessage_RuntimeMonitor;
                    }
                }

                ec = RuntimeMonitor::RuntimeMonitorMsgProcessor(msg, resBuffer);
                if (SUCCEEDED(ec)) {
                    if (nullptr == resBuffer.GetPayload()) {
                        ec = E_OUT_OF_MEMORY_ERROR;
                        goto HandleMessage_RuntimeMonitor;
                    }

                    resData = reinterpret_cast<HANDLE>(resBuffer.GetPayload());
                    resSize = resBuffer.GetLength();
                    (void)CZMQUtils::CzmqSendBuf(
                            (nullptr != worker) ? worker->mChannel : hChannel,
                            ec, socket, (const void *)resData, resSize);
                    zmq_msg_close(&msg);
                    /**
                     * `ReleaseWorker` will NOT delete this work - and there is
                     * none to say it of when the command named nobody: what
                     * was answered above is this process's own, and the worker
                     * it may have named is nobody's to hold on to here.
                     */
                    if (nullptr != worker) {
                        worker->mWorkerStatus = WORKER_TASK_DAEMON_RUNNING;
                    }
                    break;
                }

HandleMessage_RuntimeMonitor:
                zmq_msg_close(&msg);
                /**
                 * A request that found no worker lands here too, so worker may
                 * well be nullptr, fall back to the channel of the request.
                 */
                SendECode((nullptr == worker) ? hChannel : worker->mChannel,
                                                                  socket, ec);

                // `ReleaseWorker` will NOT delete this work
                if (nullptr != worker) {
                    worker->mWorkerStatus = WORKER_TASK_DAEMON_RUNNING;
                }

                break;
            }

            default:
                PickWorkerByChannelHandle(hChannel, true, worker);
                if (nullptr == worker) {
                    SendECode(0, socket, ZMQ_BAD_PACKET);
                    goto HandleMessage_Default;
                }

                if (nullptr != TPZA_Executor::defaultHandleMessage) {
                    if (TPZA_Executor::defaultHandleMessage(
                                   reinterpret_cast<HANDLE>(nullptr), eventCode,
                                                            socket, msg) != 0) {
                        Logger::E("threadHandleMessage",
                                                  "defaultHandleMessage error");
                    }
                    else {
                        // defaultHandleMessage will call CzmqSendBuf
                        worker->mWorkerStatus = WORKER_TASK_DAEMON_RUNNING;
                        goto HandleMessage_Default;
                    }
                }
                SendECode(worker->mChannel, socket, NOERROR);
HandleMessage_Default:
                zmq_msg_close(&msg);
        }
    }
    else if (iRet < 0) {
        if (iRet < -1) {
            zmq_msg_close(&msg);
        }

        /**
         * Nothing usable was received, so there is no request to answer. A
         * reply sent here would either break the alternation this socket type
         * insists on (EFSM, and the socket is stuck for the requests that
         * follow), or tell the client NOERROR about a call that never ran.
         * eventCode says what went wrong, go back to waiting.
         *
         * An idle endpoint reports EAGAIN once per ZMQ_RCV_TIMEOUT, which is
         * the normal state of a service that is not being called: saying so
         * at error level writes a line every few seconds forever.
         */
        if (MAKE_COMORT_ECODE(0x1, EAGAIN) == eventCode) {
            Logger::D("threadHandleMessage",
                      "CzmqRecvMsg timed out, ECode: 0x%X", eventCode);
        }
        else if (MAKE_COMORT_ECODE(0x1, ETERM) == eventCode) {
            /**
             * The context was terminated. That is how a receive parked in a
             * socket is woken when the process is leaving, and it is not a
             * fault of this thread - the same reason CzmqRecvMsg keeps quiet
             * about it. Leaving the loop here rather than going round again is
             * what keeps a terminated context from becoming a spin: every
             * receive after this one would answer ETERM at once.
             */
            Logger::D("threadHandleMessage",
                      "the context was terminated, leaving, ECode: 0x%X",
                      eventCode);
            break;
        }
        else {
            Logger::E("threadHandleMessage",
                      "CzmqRecvMsg error, ECode: 0x%X", eventCode);
        }
    }
  } // while (true)

  CZMQUtils::CzmqCloseSocket(socket);

  /**
   * What this thread was keeping for itself, given back while it is still this
   * thread doing the giving. The request sockets are held in this thread's own
   * thread_local cache, so leaving is the only moment they can be closed
   * without finding that cache already being taken apart - asking from the
   * exit-time guard, where every other socket is tidied up, costs seven test
   * binaries their exit (measured: 114 cases instead of 73, and none of them
   * failing).
   */
  CZMQUtils::CzmqCloseRequestSocketsOfThisThread();

  return nullptr;
}

//-------------------------------------------------------------------------

TPZA_Executor* TPZA_Executor::sInstance = nullptr;
Mutex TPZA_Executor::sInstanceLock;

/**
 * Zero before anything runs, see the note where it is declared: it is left
 * alone by every initialization, so that the pool built before main() - which
 * is what a caller in another translation unit asking early gets - is the one
 * everybody keeps asking for. Holding it here rather than in an AutoPtr also
 * keeps the pool out of the destructors: its threads are waited for by
 * sStopTheThreads below, and a pool taken apart under them is no good either.
 */
ThreadPoolZmqActor* TPZA_Executor::threadPool = nullptr;
HANDLE_MESSAGE_FUNCTION TPZA_Executor::defaultHandleMessage = nullptr;

/**
 * TPZA_Executor::GetInstance
 */
AutoPtr<TPZA_Executor> TPZA_Executor::GetInstance()
{
    Mutex::AutoLock lock(sInstanceLock);

    if (nullptr == sInstance) {
        sInstance = new TPZA_Executor();
        REFCOUNT_ADD(sInstance);

        if (nullptr != sInstance) {
            threadPool = new ThreadPoolZmqActor();
            REFCOUNT_ADD(threadPool);
        }

        if (nullptr == threadPool) {
            REFCOUNT_RELEASE(sInstance);
            sInstance = nullptr;
            return nullptr;
        }

        // Actually ThreadPoolZmqActor() is not constructed successfully
        if (threadPool->mThreadNum < 0) {
            REFCOUNT_RELEASE(sInstance);
            REFCOUNT_RELEASE(threadPool);
            sInstance = nullptr;
            threadPool = nullptr;
            return nullptr;
        }
    }

    return sInstance;
}

/**
 * TPZA_Executor::RunTask
 */
int TPZA_Executor::RunTask(
    /* [in] */ AutoPtr<TPZA_Executor::Worker> task)
{
    return threadPool->AddTask(task);
}

/**
 * TPZA_Executor::CleanTask
 */
int TPZA_Executor::CleanTask(int posWorkerList)
{
    return threadPool->CleanTask(posWorkerList);
}

/**
 * TPZA_Executor::SetDefaultHandleMessage
 */
int TPZA_Executor::SetDefaultHandleMessage(HANDLE_MESSAGE_FUNCTION func)
{
    defaultHandleMessage = func;
    return 0;
}

static void CalWaitTime(struct timespec& curTime, int timeout_ms)
{
    clock_gettime(CLOCK_MONOTONIC, &curTime);
    long nsec = curTime.tv_nsec + (timeout_ms % 1000) * 1000000;
                                                      // 654321
    curTime.tv_sec = curTime.tv_sec + nsec / 1000000000 + timeout_ms / 1000;
                                           // 987654321
    curTime.tv_nsec = nsec % 1000000000;
                           // 987654321
}

static bool LivingWorker(TPZA_Executor::Worker *worker)
{
    if (nullptr == worker) {
        return false;
    }

    switch (worker->mWorkerStatus) {
        case WORKER_TASK_READY:
        case WORKER_TASK_RUNNING:
        case WORKER_TASK_DAEMON_RUNNING:
            return true;
    }
    return false;
}

/**
 * Which of two workers was asked for last. Neither may be nullptr.
 */
static bool AskedForMoreRecently(TPZA_Executor::Worker *worker,
                                             TPZA_Executor::Worker *than)
{
    if (worker->lastAccessTime.tv_sec != than->lastAccessTime.tv_sec) {
        return worker->lastAccessTime.tv_sec > than->lastAccessTime.tv_sec;
    }
    return worker->lastAccessTime.tv_nsec > than->lastAccessTime.tv_nsec;
}

/**
 * Whether nobody has asked this worker for anything in the last `ns`
 * nanoseconds.
 */
static bool UnaskedForLongerThan(
    /* [in] */ TPZA_Executor::Worker* worker,
    /* [in] */ const struct timespec& now,
    /* [in] */ Long ns)
{
    return 1000000000LL * (now.tv_sec - worker->lastAccessTime.tv_sec) +
           /*987654321*/(now.tv_nsec - worker->lastAccessTime.tv_nsec) > ns;
}

/**
 * ThreadPoolZmqActor::threadManager
 */
void *ThreadPoolZmqActor::threadManager(void *threadData)
{
    int i;
    int iWorkerInQueue;

    (void)ComoContext::Wait_Starting_ComoRuntime();

    while (true) {
        pthread_mutex_lock(&pthreadMutex);

        struct timespec curTime;
        CalWaitTime(curTime, 1000 * 60 * 5);    // 60*5 seconds
        while ((! signal_) && (! shutdown)) {
            // The work of cleaning up the mWorkerList later may
            // also need to be done regularly - and that is what this wait
            // running out is for, so it is a reason to go and do it, not a
            // reason to wait again. Waiting again on the same deadline that
            // has just run out would return at once, forever, and the list
            // would never be looked at.
            //
            // The deadline is an absolute moment, so it is computed once,
            // above: a wake that is not that moment being reached goes back
            // to waiting for the very same moment.
            if (0 != pthread_cond_timedwait(&pthreadCond, &pthreadMutex, &curTime)) {
                break;
            }
        }
        signal_ = false;

        pthread_mutex_unlock(&pthreadMutex);

        struct timespec currentTime;
        clock_gettime(CLOCK_MONOTONIC, &currentTime);

        // check for time out connection
        // ns accuracy is not required
        if (mWorkerList.size() > ComoConfig::DBUS_CONNECTION_MAX_NUM ||
                         (currentTime.tv_sec - lastCheckConnExpireTime.tv_sec) >
                                    ComoConfig::DBUS_BUS_CHECK_EXPIRES_PERIOD) {
            clock_gettime(CLOCK_MONOTONIC, &lastCheckConnExpireTime);

            pthread_mutex_lock(&pthreadMutex);

            for (i = 0;  i < mWorkerList.size();  i++) {
                if (! LivingWorker(mWorkerList[i])) {
                    continue;
                }

                if (1000000000LL * (currentTime.tv_sec - mWorkerList[i]->lastAccessTime.tv_sec) +
                   /*987654321*/(currentTime.tv_nsec - mWorkerList[i]->lastAccessTime.tv_nsec) >
                                                         ComoConfig::DBUS_BUS_SESSION_EXPIRES) {
                    //@ `ReleaseWorker`
                    // If a Worker has not been accessed for a long time or has
                    // been actively released, it will be REFCOUNT_RELEASE
                    REFCOUNT_RELEASE(mWorkerList[i]);
                    mWorkerList[i] = nullptr;
                }
            }
            pthread_mutex_unlock(&pthreadMutex);
        }

        if (shutdown) {
            CZMQUtils::CzmqCloseRequestSocketsOfThisThread();
            pthread_exit(nullptr);
            return nullptr;
        }
    }

    CZMQUtils::CzmqCloseRequestSocketsOfThisThread();

    return reinterpret_cast<void*>(NOERROR);
}

//-------------------------------------------------------------------------
// ThreadPoolZmqActor
//

std::atomic<bool> ThreadPoolZmqActor::shutdown(false);
std::vector<TPZA_Executor::Worker*> ThreadPoolZmqActor::mWorkerList;   // task list

/**
 * Defined here, right after the list, and so destroyed right before it.
 *
 * What the threads are, so that they can be waited for at a time when asking
 * the object is no longer safe: the object itself is held by a static pointer
 * of another translation unit, and may well be gone by then.
 */
static int        sExitThreadNum = 0;
static pthread_t* sExitHandleMessage = nullptr;
static pthread_t  sExitManager = 0;

ThreadPoolZmqActor::StopTheThreadsWhenTheProcessLeaves
                              ThreadPoolZmqActor::sStopTheThreads;

ThreadPoolZmqActor::StopTheThreadsWhenTheProcessLeaves::~
                                        StopTheThreadsWhenTheProcessLeaves()
{
    /**
     * No pool was ever built in this process: there is no thread to wait for.
     * What there may well be is a context - a process only has to have made
     * one call for one to exist - and what that context is owed is owed all
     * the same. Destroying it asks for nothing if none was made.
     */
    if (0 == sExitManager) {
        CZMQUtils::CzmqDestroyContext();
        return;
    }

    /**
     * StopAll() has been here already and has waited for these threads
     * itself: waiting for them twice asks for nothing.
     *
     * It did not pay what the context is owed, and must not: stopping the
     * runtime is not the same thing as the process being over, and whoever
     * stopped it is entitled to start it again. So it falls to this moment,
     * which is the one that only comes once.
     */
    if (shutdown) {
        CZMQUtils::CzmqDestroyContext();
        return;
    }

    shutdown = true;
    pthread_cond_broadcast(&pthreadCond);

    /**
     * The workers sit in zmq_recv() with a receive timeout of a day, so the
     * flag alone would not reach them for a day.
     */
    (void)zmq_ctx_shutdown(CZMQUtils::CzmqGetContext());
    CZMQUtils::CzmqShutdownMonitor();

    if (nullptr != sExitHandleMessage) {
        for (int i = 0;  i < sExitThreadNum;  i++) {
            pthread_join(sExitHandleMessage[i], nullptr);
        }
    }
    pthread_join(sExitManager, nullptr);

    /**
     * Every thread this library started is accounted for by now, and their
     * sockets went with them - the cache each of them kept is a per-thread
     * one, taken apart when its thread leaves. What is left to hand back is
     * shared: the context itself, whatever everybody was using it for, and the
     * sockets nobody needed any more but nobody had closed either.
     *
     * Asked here because this is the one place in this library that is known
     * to be running at a time when everything else has finished being asked:
     * this object was declared after mWorkerList, so it is taken apart before
     * it, and nothing else gets a turn in between.
     */
    CZMQUtils::CzmqDestroyContext();
}

std::atomic<bool> ThreadPoolZmqActor::signal_(false);

pthread_mutex_t ThreadPoolZmqActor::pthreadMutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t ThreadPoolZmqActor::pthreadCond = PTHREAD_COND_INITIALIZER;


static int MakeRealtimePthread_attr(pthread_attr_t& attr)
{
    struct sched_param param;
    int ret;

    // Initialize pthread attributes (default values)
    ret = pthread_attr_init(&attr);
    if (0 != ret) {
        return ret;
    }

    // Set a specific stack size
    ret = pthread_attr_setstacksize(&attr, PTHREAD_STACK_MIN);
    if (0 != ret) {
        return ret;
    }

    // Set scheduler policy and priority of pthread
    ret = pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    if (0 != ret) {
        return ret;
    }
    param.sched_priority = 80;
    ret = pthread_attr_setschedparam(&attr, &param);
    if (0 != ret) {
        return ret;
    }
    // Use scheduling parameters of attr
    ret = pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    if (0 != ret) {
        return ret;
    }

    return 0;
}

/**
 * constructor of class ThreadPoolZmqActor
 * create ComoConfig::ThreadPoolZmqActor_MAX_THREAD_NUM socket.
 *
 * One thread corresponds to an zmq_pollitems element in CZMQUtils::CzmqGetSockets.
 */
ThreadPoolZmqActor::ThreadPoolZmqActor()
{
    mThreadNum = ComoConfig::ThreadPoolZmqActor_MAX_THREAD_NUM;
#ifdef COMO_FUNCTION_SAFETY_RTOS
    if ((ComoContext::gThreadsWorkingNum +
         ComoConfig::ThreadPoolZmqActor_MAX_THREAD_NUM + 1 >
                                        sizeof(ComoContext::gThreadsWorking)) {
        mThreadNum = -1;
        return;
    }
#else
    pthread_id_HandleMessage = (pthread_t*)calloc(mThreadNum, sizeof(pthread_t));
    if (nullptr == pthread_id_HandleMessage) {
        Logger::E("ThreadPoolChannelInvoke", "calloc() error");
        mThreadNum = -1;
        return;
    }
#endif

    /**
     * Every clock reading in this file is CLOCK_MONOTONIC, and so is the
     * deadline `CalWaitTime` computes for the manager's wait. But a cond that
     * is only statically initialized counts against CLOCK_REALTIME, and a
     * MONOTONIC deadline read on that clock is always in the past: the wait
     * then answers ETIMEDOUT at once, every time, and the manager spins in
     * place of waiting for the five minutes it asked for. Measured, 2 s asked
     * for: 0.000 s waited. So the clock of the cond is set here, before any
     * thread can wait on it.
     */
    pthread_condattr_t condAttr;
    if (0 == pthread_condattr_init(&condAttr)) {
        pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);
        pthread_cond_init(&pthreadCond, &condAttr);
        pthread_condattr_destroy(&condAttr);
    }

    /**
     * The list and the flag the manager is about to look at are made ready
     * before there is a manager to look at them. They used to be made ready
     * after the threads were created, which is a race with no lock in it and a
     * worse one than a flag being read too early: the manager asks the list how
     * big it is (see threadManager) while reserve() below may still be moving
     * its storage, and reading a vector that is being reallocated is reading
     * memory that may be gone. Measured with TSan: "Read of size 8 ...
     * std::vector<...>::size() ... at ThreadPoolZmqActor.cpp:979 / Previous
     * write ... by main thread" on this vector.
     */
    signal_ = false;
    mWorkerList.reserve(ComoConfig::MAX_SIZE_WorkerList);

    pthread_attr_t threadAddr;
    pthread_attr_init(&threadAddr);
    pthread_attr_setdetachstate(&threadAddr, PTHREAD_CREATE_DETACHED);

    Logger::D("ThreadPoolZmqActor::ThreadPoolZmqActor", "pthread_create threadManager");
    if (pthread_create(&pthread_id_Manager, nullptr,
                             ThreadPoolZmqActor::threadManager, nullptr) != 0) {
        Logger::E("ThreadPoolZmqActor", "pthread_create() error");
        mThreadNum = -1;
        return;
    }

    pthread_attr_t attr;
    int ret = MakeRealtimePthread_attr(attr);
    (void)ret;

    Logger::D("ThreadPoolZmqActor::ThreadPoolZmqActor", "pthread_create threadHandleMessage");
    for (size_t i = 0;  i < mThreadNum;  i++) {
        if (pthread_create(&pthread_id_HandleMessage[i], nullptr,
                                         threadHandleMessage, (void *)i) != 0) {
            Logger::E("ThreadPoolZmqActor", "pthread_create() error");
            mThreadNum = -1;
            return;
        }
    }

    /**
     * Put the thread handle in Context for determining if all threads have exited
     */
#ifndef COMO_FUNCTION_SAFETY_RTOS
    /**
     * gThreadsWorking is grown as threads are added. Give realloc the size of
     * an element, not of a pointer to one, and never let a failed realloc drop
     * the pointer that is already there.
     */
    pthread_t *threadsWorking = (pthread_t*)realloc(ComoContext::gThreadsWorking,
                    sizeof(pthread_t) * (ComoContext::gThreadsWorkingNum
                                                            + mThreadNum + 1));
    if (nullptr == threadsWorking) {
        Logger::E("ThreadPool", "realloc ComoContext::gThreadsWorking error");
        mThreadNum = -1;
        return;
    }
    ComoContext::gThreadsWorking = threadsWorking;
#else
    /**
     * When functional safety calculating, ComoContext::gThreadsWorking is an
     * array of MAX_NUM_THREADS_WORKING, and it cannot grow: say so rather than
     * write past its end.
     */
    if (ComoContext::gThreadsWorkingNum + mThreadNum + 1 > MAX_NUM_THREADS_WORKING) {
        Logger::E("ThreadPool",
                  "no room for %d thread(s) in gThreadsWorking, %d of %d taken",
                  mThreadNum + 1, ComoContext::gThreadsWorkingNum,
                  MAX_NUM_THREADS_WORKING);
        mThreadNum = -1;
        return;
    }
#endif
    ComoContext::gThreadsWorking[ComoContext::gThreadsWorkingNum++] =
                                                             pthread_id_Manager;
    for (int i = 0;  i < mThreadNum;  i++) {
        ComoContext::gThreadsWorking[ComoContext::gThreadsWorkingNum++] =
                                                    pthread_id_HandleMessage[i];
    }

    sExitThreadNum = mThreadNum;
    sExitHandleMessage = pthread_id_HandleMessage;
    sExitManager = pthread_id_Manager;
}

/**
 * return position in mWorkerList
 */
int ThreadPoolZmqActor::AddTask(
    /* [in] */ AutoPtr<TPZA_Executor::Worker> task)
{
    int i;

    pthread_mutex_lock(&pthreadMutex);

    /**
     * An empty place first: one whose worker was let go of already, and is
     * nobody's to ask for any more.
     */
    for (i = 0;  i < mWorkerList.size();  i++) {
        if (nullptr == mWorkerList[i]) {
            break;
        }
    }

    /**
     * Then a place of its own, as long as there is room for one: no worker is
     * let go of while there is room for everybody.
     */
    if ((i >= mWorkerList.size()) &&
                        (mWorkerList.size() < ComoConfig::MAX_SIZE_WorkerList)) {
        i = mWorkerList.size();
        mWorkerList.push_back(nullptr);
    }

    /**
     * No room left. The place of a worker whose task is over is free to take:
     * what is left of such a worker is a stub nobody can name any more - the
     * export object it stood for has been unregistered, see
     * ZmqFunCode::Object_Release - so waiting for it to expire as well is
     * waiting for nothing.
     *
     * Waiting is what used to be done here, and TPZA_TASK_EXPIRES is 30
     * seconds: a service that hands out an object per call had its
     * ComoConfig::MAX_SIZE_WorkerList places filled within as many calls,
     * after which every StartListening() failed with E_TOO_MUCH_TASK and
     * every object it handed out came back empty - for good, the way the list
     * is swept only every 48 hours.
     *
     * Of those, the one that has not been asked for for the longest time is
     * the one to take. A service this process put up with AddService() is
     * released the same way an object it hands out is, see
     * ZmqFunCode::Object_Release, and is expected to go on answering: what
     * keeps it from being picked here is that it is asked for, which is
     * written down in lastAccessTime, while an object that was handed out and
     * given back is not asked for again.
     */
    Long givenUp = 0;
    if (i >= mWorkerList.size()) {
        // Two walks follow, in this order: a worker whose task is over is
        // cheaper to take than one that is still being asked for.

        i = -1;
        for (int n = 0;  n < mWorkerList.size();  n++) {
            if ((nullptr == mWorkerList[n]) || LivingWorker(mWorkerList[n])) {
                continue;
            }

            if ((i < 0) || AskedForMoreRecently(mWorkerList[i], mWorkerList[n])) {
                i = n;
            }
        }

        if (i < 0) {
            // No place is free: take the one nobody has asked for for the
            // longest time.

            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);

            for (int n = 0;  n < mWorkerList.size();  n++) {
                if (nullptr == mWorkerList[n]) {
                    continue;
                }
                if (IsExportObjectService(RPCType::Remote,
                                                    mWorkerList[n]->mChannel)) {
                    continue;
                }
                if (! UnaskedForLongerThan(mWorkerList[n], now,
                                                ComoConfig::TPZA_TASK_EXPIRES)) {
                    continue;
                }

                if ((i < 0) ||
                        AskedForMoreRecently(mWorkerList[i], mWorkerList[n])) {
                    i = n;
                }
            }

            if (i >= 0) {
                givenUp = mWorkerList[i]->mChannel;
                mWorkerList[i]->mWorkerStatus = WORKER_TASK_FINISH;
            }
        }

        if (i < 0) {
            pthread_mutex_unlock(&pthreadMutex);
            return -1;
        }
    }

    if (nullptr != mWorkerList[i]) {
        REFCOUNT_RELEASE(mWorkerList[i]);
    }
    mWorkerList[i] = task;
    REFCOUNT_ADD(task);

    signal_ = true;
    pthread_cond_signal(&pthreadCond);
    pthread_mutex_unlock(&pthreadMutex);

    /**
     * Off the export table, and said outside the lock: what it stood for
     * cannot be asked for by name any more, so nobody is answered with a
     * worker that is gone.
     */
    if (0 != givenUp) {
        Logger::E("ThreadPoolZmqActor",
                  "the place of object 0x%lX was taken back: nobody asked it"
                  " for anything in %lld seconds, and what this process hands"
                  " out needs the room",
                  givenUp,
                  (long long)(ComoConfig::TPZA_TASK_EXPIRES / 1000000000LL));
        UnregisterExportObjectById(RPCType::Remote, givenUp);
    }

    return i;
}

/**
 * Find Worker by ChannelHandle, `mSocket + mChannel` is unique id of an IStub.
 *
 * `worker` is always set: to nothing when no worker was found, and to nothing
 * as well when one was found and let go of (`! isDaemon`). What this function
 * answers is whether one was found.
 */
Boolean ThreadPoolZmqActor::PickWorkerByChannelHandle(
    /* [in] */ HANDLE hChannel,
    /* [in] */ bool isDaemon,
    /* [out] */ AutoPtr<TPZA_Executor::Worker>& worker)
{
    int i;

    worker = nullptr;

    /**
     * The reference the list holds is not the caller's to lean on: the list
     * gives it up whenever it likes - the manager expires a worker that has not
     * been asked for in `DBUS_BUS_SESSION_EXPIRES`, `AddTask` takes the place
     * of one whose task is over, `CleanTask` clears one - and a worker nobody
     * holds is deleted right then, while the caller is still looking at it. So
     * for `isDaemon` what is handed out is a reference of the caller's own,
     * taken while the lock is still held: the worker goes on standing for as
     * long as the request does, whoever else lets it go in the meantime, and it
     * is the caller that lets it go at the end of it.
     *
     * `! isDaemon` says the caller wants it gone rather than held: the worker is
     * released and taken out of the list here, and nothing is handed out - what
     * comes back says only that there was one.
     */
    pthread_mutex_lock(&pthreadMutex);

    for (i = 0;  i < mWorkerList.size();  i++) {
        if (nullptr == mWorkerList[i]) {
            continue;
        }

        if (mWorkerList[i]->mChannel == hChannel) {
            break;
        }
    }

    Boolean found = (i < mWorkerList.size());

    if (found) {
        // `ReleaseWorker`
        if (isDaemon) {
            worker = mWorkerList[i];
        }
        else {
            REFCOUNT_RELEASE(mWorkerList[i]);
            mWorkerList[i] = nullptr;
        }
    }

    pthread_mutex_unlock(&pthreadMutex);

    return found;
}

int ThreadPoolZmqActor::CleanTask(int posWorkerList)
{
    if ((posWorkerList < 0) || (posWorkerList >= mWorkerList.size())) {
        return -1;
    }

    pthread_mutex_lock(&pthreadMutex);

    if (nullptr != mWorkerList[posWorkerList]) {
        REFCOUNT_RELEASE(mWorkerList[posWorkerList]);
    }

    mWorkerList[posWorkerList] = nullptr;
    pthread_mutex_unlock(&pthreadMutex);

    return posWorkerList;
}

int ThreadPoolZmqActor::StopAll()
{
    if (shutdown) {
        return -1;
    }

    shutdown = true;
    pthread_cond_broadcast(&pthreadCond);

    /**
     * The workers are sitting in zmq_recv() with a receive timeout of a day,
     * so the flag alone would not reach them for a day. Shutting the context
     * down makes every call on its sockets return at once with ETERM.
     */
    (void)zmq_ctx_shutdown(CZMQUtils::CzmqGetContext());

    /**
     * The monitor thread watches a flag of its own, and nothing but this call
     * ever sets it, so it would go on polling long after everything else is
     * gone. Tell it to stop too.
     */
    CZMQUtils::CzmqShutdownMonitor();

    for (int i = 0;  i < mThreadNum;  i++) {
        pthread_join(pthread_id_HandleMessage[i], nullptr);
    }
    free(pthread_id_HandleMessage);
    pthread_id_HandleMessage = nullptr;

    pthread_join(pthread_id_Manager, nullptr);

    pthread_mutex_destroy(&pthreadMutex);
    pthread_cond_destroy(&pthreadCond);

    return 0;
}

int ThreadPoolZmqActor::GetTaskListSize()
{
    return mWorkerList.size();
}

/*
 * Clean Worker by ChannelHandle, `mSocket + mChannel` is unique id of an IStub
 */
ECode ThreadPoolZmqActor::CleanWorkerByChannelHandle(HANDLE hChannel)
{
    int i;
    ECode ec = NOERROR;

    pthread_mutex_lock(&pthreadMutex);

    for (i = 0;  i < mWorkerList.size();  i++) {
        if (nullptr == mWorkerList[i]) {
            continue;
        }

        if (mWorkerList[i]->mChannel == hChannel) {
            break;
        }
    }
    if (i < mWorkerList.size()) {
        //@ `ReleaseWorkerWhenPickIt`
        REFCOUNT_RELEASE(mWorkerList[i]);
        mWorkerList[i] = nullptr;
    }
    else {
        ec = E_NOT_FOUND_EXCEPTION;
    }

    pthread_mutex_unlock(&pthreadMutex);

    return ec;
}

} // namespace como
