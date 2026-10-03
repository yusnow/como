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

#include <vector>
#include <string>
#include <unordered_map>
#include <unistd.h>
#include <time.h>
#include "zmq.h"
#include "ComoConfig.h"
#include "comorpc.h"
#include "CZMQChannel.h"
#include "CZMQParcel.h"
#include "CZMQInterfacePack.h"
#include "util/comolog.h"
#include "util/mistring.h"
#include "CZMQUtils.h"
#include "ThreadPoolZmqActor.h"

namespace como {

// $ ./comouuid --cpp -cityhash como::CZMQChannel
// {0x46ca0640,0x3dc3,0x1fa5,0xc63a,{0x2b,0x62,0xec,0x49,0x7c,0x2f}}
const CoclassID CID_CZMQChannel =
        {{0x46ca0640,0x3dc3,0x1fa5,0xc63a,{0x2b,0x62,0xec,0x49,0x7c,0x2f}}, &CID_COMORuntime};

COMO_INTERFACE_IMPL_1(CZMQChannel, Object, IRPCChannel);

COMO_OBJECT_IMPL(CZMQChannel);

CZMQChannel::CZMQChannel(
    /* [in] */ RPCType type,
    /* [in] */ RPCPeer peer)
    : mType(type)
    , mPeer(peer)
    , mStarted(false)
    , mServerObjectId(0)
    , mSocket(nullptr)
    , mPubSocket(0)
{
    mEndpoint = ComoConfig::localhostInprocEndpoint;
}

void CZMQChannel::ForgetSocket()
{
    /**
     * The socket comes from the cache kept per endpoint (CzmqGetSocket()), and
     * every channel of that endpoint talks on it, so it is not this channel's
     * to close. Forget it and the next call asks the cache again, which hands
     * back a new socket if the one here was dropped in the meantime.
     */
    mSocket = nullptr;
}

Integer CZMQChannel::SendBuf(
    /* [in] */ Integer eventCode,
    /* [in] */ void *socket,
    /* [in] */ const void *buf,
    /* [in] */ size_t bufSize)
{
    Integer rc = CZMQUtils::CzmqSendBuf(mServerObjectId, eventCode, socket,
                                                            buf, bufSize);
    if (rc < 0) {
        /**
         * Only the channel's own socket is forgotten here. The publish socket
         * is handed in from the outside and is not this channel's to look
         * after.
         */
        if (socket == mSocket) {
            ForgetSocket();
        }
    }

    return rc;
}

CMemPool *CZMQChannel::memPool = new CMemPool(nullptr, ComoConfig::POOL_SIZE_Channel,
                                              sizeof(CZMQChannel));
void *CZMQChannel::MemPoolAlloc(size_t ulSize)
{
    return memPool->Alloc(ulSize, MUST_USE_MEM_POOL);
}

void CZMQChannel::MemPoolFree(Short id, const void *p)
{
    memPool->Free((void *)p);
}

ECode CZMQChannel::Apply(
    /* [in] */ IInterfacePack* ipack)
{
    // DBus distinguishes channels by name, ZeroMQ channels have no name
    //mName = CZMQInterfacePack::From(ipack)->GetDBusName();
    return NOERROR;
}

ECode CZMQChannel::GetRPCType(
    /* [out] */ RPCType& type)
{
    type = mType;
    return NOERROR;
}

ECode CZMQChannel::SetServerName(
    /* [in] */ const String& serverName)
{
    /**
     * A socket connected for the name that was set before talks to the wrong
     * peer from here on: forget it, the next call asks for the socket of the
     * new endpoint.
     */
    if (mServerName != serverName) {
        ForgetSocket();
    }

    mServerName = serverName;
    return NOERROR;
}

ECode CZMQChannel::GetServerName(
    /* [out] */ String& serverName)
{
    serverName = mServerName;
    return NOERROR;
}

ECode CZMQChannel::SetServerObjectId(
        /* [out] */ Long serverObjectId)
{
    mServerObjectId = serverObjectId;
    return NOERROR;
}

ECode CZMQChannel::GetServerObjectId(
    /* [out] */ Long& serverObjectId)
{
    serverObjectId = mServerObjectId;
    return NOERROR;
}

ECode CZMQChannel::IsPeerAlive(
    /* [in, out] */ Long& lvalue,
    /* [out] */ Boolean& alive)
{
    /**
     * 1. Find out who asked me for IsPeerAlive and establish a socket connection with it.
     * 2. 'mSocket' is used to process requests, not to communicate with client
     */
    /**
     * The socket is asked for on every call rather than kept from an earlier
     * one, see mSocket: a socket that got stuck half way through a message is
     * dropped from the cache, and holding on to it would leave this channel
     * talking on a socket that answers nothing but EFSM.
     */
    ZmqTransactionLock transaction(mServerName);
    mSocket = CZMQUtils::CzmqGetSocket(nullptr, mServerName, ZMQ_REQ);
    if (nullptr == mSocket) {
        Logger::E("CZMQChannel::ReleasePeer",
                  "CzmqGetSocket error, endpoint: %s", mServerName);
        return E_RUNTIME_EXCEPTION;
    }
    void *socket = mSocket;

    Logger::D("CZMQChannel::ReleasePeer",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::Actor_IsPeerAlive, socket,
                                                 (void *)&lvalue, sizeof(Long));
    if (rc <= 0) {
        lvalue = rc;
        alive = false;
        return E_RUNTIME_EXCEPTION;
    }

    ECode ec;
    HANDLE hChannel;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, ec, socket, msg, 0);
    if (rc > 0) {
        #pragma pack(1)
        struct PeerState {
            Long state;
            Boolean alive;
        };
        #pragma pack()
        PeerState* peerState;

        if (SUCCEEDED(ec) && (zmq_msg_size(&msg) == sizeof(PeerState))) {
            peerState = (PeerState*)zmq_msg_data(&msg);
            lvalue = peerState->state;
            alive = peerState->alive;
        }
        else {
            lvalue = rc;
            alive = false;
            Logger::E("CZMQChannel::ReleasePeer",
                    "ObjectId: 0x%llX, Fail, ECode: 0x%X", mServerObjectId, ec);
        }
    }
    else {
        lvalue = rc;
        alive = false;
        ec = ZMQ_BAD_REPLY_DATA;
        Logger::E("CZMQChannel::ReleasePeer", "RCZMQUtils::CzmqRecvMsg().");
    }

    if ((rc < -1) || (rc > 0)) {
        // Release message
        zmq_msg_close(&msg);
    }

    return ec;
}

ECode CZMQChannel::ReleasePeer(
    /* [out] */ Boolean& alive)
{
    /**
     * 1. Find out who asked me for ReleasePeer and establish a socket connection with it.
     * 2. 'mSocket' is used to process requests, not to communicate with client
     */
    /**
     * The socket is asked for on every call rather than kept from an earlier
     * one, see mSocket: a socket that got stuck half way through a message is
     * dropped from the cache, and holding on to it would leave this channel
     * talking on a socket that answers nothing but EFSM.
     */
    ZmqTransactionLock transaction(mServerName);
    mSocket = CZMQUtils::CzmqGetSocket(nullptr, mServerName, ZMQ_REQ);
    if (nullptr == mSocket) {
        Logger::E("CZMQChannel::ReleasePeer",
                  "CzmqGetSocket error, endpoint: %s", mServerName);
        return E_RUNTIME_EXCEPTION;
    }
    void *socket = mSocket;

    Logger::D("CZMQChannel::ReleasePeer",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::ReleasePeer, socket,
                                        (void *)&mServerObjectId, sizeof(Long));
    if (rc <= 0) {
        return E_RUNTIME_EXCEPTION;
    }

    alive = true;

    ECode ec;
    HANDLE hChannel;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, ec, socket, msg, 0);
    if (rc > 0) {
        if (FAILED(ec)) {
            alive = false;
            Logger::E("CZMQChannel::ReleasePeer",
                    "ObjectId: 0x%llX, Fail, ECode: 0x%X", mServerObjectId, ec);
        }
    }
    else {
        alive = false;
        ec = ZMQ_BAD_REPLY_DATA;
        Logger::E("CZMQChannel::ReleasePeer", "RCZMQUtils::CzmqRecvMsg().");
    }

    if ((rc < -1) || (rc > 0)) {
        // Release message
        zmq_msg_close(&msg);
    }

    return ec;
}

ECode CZMQChannel::ReleaseObject(
    /* [in] */ Long objectId)
{
    /**
     * 1. Find out who asked me for ReleaseObject and establish a socket connection with it.
     * 2. 'mSocket' is used to process requests, not to communicate with client
     */
    ZmqTransactionLock transaction(mServerName);
    mSocket = CZMQUtils::CzmqGetSocket(nullptr, mServerName, ZMQ_REQ);
    if (nullptr == mSocket) {
        Logger::E("CZMQChannel::ReleaseObject",
                  "CzmqGetSocket error, endpoint: %s", mServerName);
        return E_RUNTIME_EXCEPTION;
    }
    void *socket = mSocket;

    Logger::D("CZMQChannel::ReleaseObject",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::Object_Release, socket,
                                               (void *)&objectId, sizeof(Long));
    if (rc <= 0) {
        return E_RUNTIME_EXCEPTION;
    }

    ECode ec;
    HANDLE hChannel;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, ec, socket, msg, 0);
    if (rc > 0) {
        if (FAILED(ec)) {
            Logger::E("CZMQChannel::ReleaseObject",
                      "ObjectId: 0x%llX, Fail, ECode: 0x%X", objectId, ec);
        }
    }
    else {
        ec = ZMQ_BAD_REPLY_DATA;
        Logger::E("CZMQChannel::ReleaseObject", "RCZMQUtils::CzmqRecvMsg().");
    }

    if ((rc < -1) || (rc > 0)) {
        // Release message
        zmq_msg_close(&msg);
    }

    return ec;
}

ECode CZMQChannel::LinkToDeath(
    /* [in] */ IProxy* proxy,
    /* [in] */ IDeathRecipient* recipient,
    /* [in] */ HANDLE cookie,
    /* [in] */ Integer flags)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode CZMQChannel::UnlinkToDeath(
    /* [in] */ IProxy* proxy,
    /* [in] */ IDeathRecipient* recipient,
    /* [in] */ HANDLE cookie,
    /* [in] */ Integer flags,
    /* [out] */ AutoPtr<IDeathRecipient>* outRecipient)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode CZMQChannel::GetComponentMetadata(
    /* [in] */ const CoclassID& cid,
    /* [out, callee] */ Array<Byte>*& metadata)
{
    ECode ec = NOERROR;
    HANDLE data;
    Long size;
    AutoPtr<IParcel> parcel;
    /**
     * What is sent is asked for as a whole or not asked for at all: every
     * one of these can say it did not happen, and going on after one did
     * sends a request the other side cannot read - a coclass id that is not
     * there, or nothing at all where it was written. A peer that asks for the
     * metadata of a component hears about it instead of being given bytes
     * that are not the answer.
     */
    ec = CoCreateParcel(RPCType::Remote, parcel);
    if (FAILED(ec) || (nullptr == parcel)) {
        Logger::E("CZMQChannel::GetComponentMetadata",
                  "CoCreateParcel error, ec is 0x%X", ec);
        return FAILED(ec) ? ec : E_RUNTIME_EXCEPTION;
    }

    ec = parcel->WriteCoclassID(cid);
    if (FAILED(ec)) {
        Logger::E("CZMQChannel::GetComponentMetadata",
                  "WriteCoclassID error, ec is 0x%X", ec);
        return ec;
    }

    ec = parcel->GetData(data);
    if (FAILED(ec)) {
        Logger::E("CZMQChannel::GetComponentMetadata",
                  "GetData error, ec is 0x%X", ec);
        return ec;
    }

    ec = parcel->GetDataSize(size);
    if (FAILED(ec)) {
        Logger::E("CZMQChannel::GetComponentMetadata",
                  "GetDataSize error, ec is 0x%X", ec);
        return ec;
    }

    /**
     * 1. Find out who asked me for GetComponentMetadata and establish a socket
     * connection with it.
     * 2. 'mSocket' is used to process requests, not to communicate with client
     */
    ZmqTransactionLock transaction(mServerName);
    mSocket = CZMQUtils::CzmqGetSocket(nullptr, mServerName, ZMQ_REQ);
    if (nullptr == mSocket) {
        Logger::E("CZMQChannel::GetComponentMetadata",
                  "CzmqGetSocket error, endpoint: %s", mServerName);
        return E_RUNTIME_EXCEPTION;
    }
    void *socket = mSocket;

    Logger::D("CZMQChannel::GetComponentMetadata",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::GetComponentMetadata, socket, (void *)data, size);
    if (rc <= 0) {
        return E_RUNTIME_EXCEPTION;
    }

    HANDLE hChannel;
    ECode eventCode;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, eventCode, socket, msg, 0);
    if (rc > 0) {
        if (FAILED(eventCode)) {
            Logger::E("CZMQChannel::GetComponentMetadata",
                      "Bad eventCode: 0x%X, mServerObjectId: 0x%lX",
                      eventCode, mServerObjectId);
            ec = E_RUNTIME_EXCEPTION;
        }
        else {
            void* replyData = zmq_msg_data(&msg);
            Integer replySize = zmq_msg_size(&msg);
            metadata = new Array<Byte>(Array<Byte>::Allocate(replySize));
            if (metadata->IsNull()) {
                delete metadata;
                metadata = nullptr;
                Logger::E("CZMQChannel::GetComponentMetadata",
                          "Malloc %d size metadata failed.", replySize);
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            else {
                memcpy(metadata->GetPayload(), replyData, replySize);
            }
        }
    }
    else {
        ec = ZMQ_BAD_REPLY_DATA;
        Logger::E("CZMQChannel::GetComponentMetadata",
                  "RCZMQUtils::CzmqRecvMsg().");
    }

    if ((rc < -1) || (rc > 0)) {
        // Release message
        zmq_msg_close(&msg);
    }

    return ec;
}

/**
 * One REQ socket per endpoint, per thread - see CZMQChannel::Invoke for why it
 * is not one socket per endpoint for everybody.
 *
 * A thread that leaves takes its sockets with it: they are not the runtime's to
 * keep, and a process that makes threads for its work would otherwise leave one
 * connection behind per thread it ever had.
 */
class PerThreadRequestSockets
{
public:
    static PerThreadRequestSockets& Here()
    {
        static thread_local PerThreadRequestSockets sockets;
        return sockets;
    }

    ~PerThreadRequestSockets()
    {
        for (std::unordered_map<std::string, void*>::iterator it = mSockets.begin();
                                                    it != mSockets.end(); ++it) {
            if (nullptr != it->second) {
                CZMQUtils::CzmqCloseSocket(it->second);
            }
        }
    }

    void* Take(
        /* [in] */ const std::string& endpoint)
    {
        std::unordered_map<std::string, void*>::iterator found =
                                                    mSockets.find(endpoint);
        if (found != mSockets.end()) {
            return found->second;
        }
        void *socket = CZMQUtils::CzmqConnectSocket(nullptr, endpoint.c_str(),
                                                                    ZMQ_REQ);
        /**
         * Remembered even when the connect failed, so that a peer nobody can
         * reach is not asked about again for the rest of this thread - the
         * same refusal is what it will get.
         */
        mSockets.emplace(endpoint, socket);
        return socket;
    }

    void Drop(
        /* [in] */ const std::string& endpoint)
    {
        std::unordered_map<std::string, void*>::iterator found =
                                                    mSockets.find(endpoint);
        if (found != mSockets.end()) {
            if (nullptr != found->second) {
                CZMQUtils::CzmqCloseSocket(found->second);
            }
            mSockets.erase(found);
        }
    }

private:
    std::unordered_map<std::string, void*> mSockets;
};

ECode CZMQChannel::Invoke(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IParcel* argParcel,
    /* [out] */ AutoPtr<IParcel>& resParcel)
{
    ECode ec = NOERROR;

    /**
     * 1. Find out who asked me for Invoke and establish a socket connection with it.
     * 2. 'mSocket' is used to process requests, not to communicate with client
     */
    if (mServerName.IsEmpty()) {
        Logger::E("CZMQChannel::Invoke", "serverName error");
        return E_RUNTIME_EXCEPTION;
    }

    /**
     * A socket of this thread's own, one per endpoint it speaks to.
     *
     * Used to be one socket per endpoint for the whole runtime (CZMQUtils::
     * CzmqGetSocket keeps such a cache), and because a ZMQ_REQ socket takes
     * turns strictly - a receive for every send, in that order - every caller
     * had to wait its turn for it, which they did by taking a mutex per
     * endpoint around this whole function. What that queue was really saying
     * was "somebody else is using the socket", which is not a reason this
     * request cannot go out now: two REQ sockets of their own speak to one
     * peer perfectly well, each keeping its own turn, and the peer answers
     * each of them to whoever asked. Nothing but this caller ever reads this
     * socket, so nothing has to be waited for.
     */
    void *socket = PerThreadRequestSockets::Here().Take(mServerName.string());
    if (nullptr == socket) {
        Logger::E("CZMQChannel::Invoke",
                  "ZMQ_REQ socket error, channel endpoint: %s",
                  mServerName.string());
        return E_RUNTIME_EXCEPTION;
    }

    Logger::D("CZMQChannel::Invoke",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());

    HANDLE data;
    Long size;
    argParcel->GetData(data);
    argParcel->GetDataSize(size);
    int rc = SendBuf(ZmqFunCode::Method_Invoke, socket, (void *)data, size);
    if (rc <= 0) {
        PerThreadRequestSockets::Here().Drop(mServerName.string());
        return E_RUNTIME_EXCEPTION;
    }

    /**
     * It's time to send a request to the server, and if there are redundant
     * computing requirements, I broadcast the request.
     */
    if (0 != mPubSocket) {
        rc = SendBuf(ZmqFunCode::Method_Invoke,
                                        (void *)mPubSocket, (void *)data, size);
        if (rc <= 0) {
            return E_RUNTIME_EXCEPTION;
        }
    }

    HANDLE hChannel;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, ec, socket, msg, 0);

    if (rc > 0) {
        if (SUCCEEDED(ec)) {
#ifdef COMO_FUNCTION_SAFETY_RTOS
            void *buf = CZMQParcel::MemPoolAlloc(sizeof(CZMQParcel));
            if (nullptr == buf) {
                zmq_msg_close(&msg);
                return E_OUT_OF_MEMORY_ERROR;
            }

            CZMQParcel *czmqParcel = new(buf) CZMQParcel();
            resParcel = czmqParcel;
            czmqParcel->SetFunFreeMem(CZMQParcel::MemPoolFree, 0);
#else
            resParcel = new CZMQParcel();
#endif
            // When COMO_FUNCTION_SAFETY_RTOS, this judgment is redundant
            if (nullptr != resParcel) {
                Integer hasOutArgs;
                method->GetOutArgumentsNumber(hasOutArgs);
                if (hasOutArgs != 0) {
                    resParcel->SetData(reinterpret_cast<HANDLE>(zmq_msg_data(&msg)),
                                                                zmq_msg_size(&msg));
                }
            }
            else {
                Logger::E("CZMQChannel::Invoke", "new CZMQParcel failed.");
                ec = E_OUT_OF_MEMORY_ERROR;
            }
        }
        else {
            Logger::D("CZMQChannel::Invoke",
                      "Remote call failed with ec = 0x%X.", ec);
        }
    }
    else {
        /**
         * Nothing came back, so there is no remote ECode to report, but the
         * call did not succeed either: say so rather than hand back an
         * ECode that was never set.
         *
         * The socket is given up too: it may be expecting a reply that will
         * never come, and a REQ socket kept in that state answers nothing but
         * EFSM to whoever asks next, so a new one is made for the next call
         * instead of this one being waited out.
         */
        ec = ZMQ_BAD_REPLY_DATA;
        PerThreadRequestSockets::Here().Drop(mServerName.string());
        Logger::E("CZMQChannel::Invoke",
                  "CzmqRecvMsg error, endpoint: %s, rc: %d",
                  mServerName.string(), rc);
    }

    if ((rc < -1) || (rc > 0)) {
        // Release message
        zmq_msg_close(&msg);
    }

    return ec;
}

ECode CZMQChannel::StartListening(
    /* [in] */ IStub* stub)
{
    if (mPeer == RPCPeer::Stub) {
        std::string endpoint = GetEndpoint();

        AutoPtr<TPZA_Executor::Worker> worker = new TPZA_Executor::Worker(
                                                          this, stub, endpoint);
        if (nullptr == worker) {
            Logger::E("CZMQChannel::StartListening",
                                            "new TPZA_Executor::Worker failed");
            return E_OUT_OF_MEMORY_ERROR;
        }

        Logger::D("CZMQChannel::StartListening",
                                             "endpoint: %s", endpoint.c_str());

        /**
         * TPZA_Executor::GetInstance() just takes the variable that has already
         * been initialized, there is no need to determine whether it is nullptr.
         */
        if (TPZA_Executor::GetInstance()->RunTask(worker) < 0) {
            Logger::E("CZMQChannel::StartListening",
                                                "Too much Task in WorkerList");
            return E_OUT_OF_MEMORY_ERROR;
        }
    }

    return NOERROR;
}

ECode CZMQChannel::Match(
    /* [in] */ IInterfacePack* ipack,
    /* [out] */ Boolean& matched)
{
    IZMQInterfacePack* idpack = IZMQInterfacePack::Probe(ipack);
    if (nullptr != idpack) {
        IInterfacePack* pack = (IInterfacePack*)idpack;
        Long serverObjectId;

        // which server, the same machine, ServerAddress is nullptr
        // IZMQInterfacePack::mServerName;
        // which object
        // IZMQInterfacePack::mServerObjectId;

        pack->GetServerObjectId(serverObjectId);
        if (serverObjectId == mServerObjectId) {
            matched = true;
            return NOERROR;
        }
    }
    matched = false;
    return NOERROR;
}

ECode CZMQChannel::MonitorRuntime(
    /* [in] */ const Array<Byte>& request,
    /* [out] */ Array<Byte>& response)
{
    /**
     * 1. Find out who asked me for ReleaseObject and establish a socket connection with it.
     * 2. 'mSocket' is used to process requests, not to communicate with client
     */
    ZmqTransactionLock transaction(mServerName);
    mSocket = CZMQUtils::CzmqGetSocket(nullptr, mServerName, ZMQ_REQ);
    if (nullptr == mSocket) {
        Logger::E("CZMQChannel::MonitorRuntime",
                  "CzmqGetSocket error, endpoint: %s", mServerName);
        return E_RUNTIME_EXCEPTION;
    }
    void *socket = mSocket;

    HANDLE resData = reinterpret_cast<HANDLE>(request.GetPayload());
    /**
     * Send exactly what the caller handed in: reading one byte more would take
     * a byte that is not part of the array, and fold it into the CRC too.
     */
    Long resSize = request.GetLength();

    Logger::D("CZMQChannel::MonitorRuntime",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::RuntimeMonitor, socket,
                                                      (void *)resData, resSize);
    if (rc <= 0) {
        return E_RUNTIME_EXCEPTION;
    }

    ECode ec = NOERROR;
    HANDLE hChannel;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, ec, socket, msg, 0);
    if (rc > 0) {
        if (FAILED(ec)) {
            Logger::E("CZMQChannel::MonitorRuntime", "ECode: 0x%X", ec);
        }
        else {
            if (zmq_msg_size(&msg) > 0) {
                response = Array<Byte>::Allocate(zmq_msg_size(&msg));
                response.Copy((Byte*)zmq_msg_data(&msg), zmq_msg_size(&msg));
            }
        }
    }
    else {
        Logger::E("CZMQChannel::MonitorRuntime", "RCZMQUtils::CzmqRecvMsg().");
        ec = ZMQ_BAD_REPLY_DATA;
    }

    if ((rc < -1) || (rc > 0)) {
        // Release message
        zmq_msg_close(&msg);
    }

    return ec;
}

ECode CZMQChannel::SetPubSocket(
    /* [in] */ HANDLE pubSocket)
{
    int option_value;
    size_t option_len = sizeof(option_value);
    int rc = zmq_getsockopt((void*)pubSocket, ZMQ_TYPE, &option_value, &option_len);
    if (0 != rc) {
        Logger::E("CZMQChannel::SetPubSocket",
                                    "zmq_getsockopt error, errno %d %s",
                                    zmq_errno(), zmq_strerror(zmq_errno()));
        return E_FAILED_EXCEPTION;
    }

    if (ZMQ_SUB != option_value) {
        Logger::E("CZMQChannel::SetPubSocket", "pubSocket is no ZMQ_SUB type");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mPubSocket = pubSocket;
    return NOERROR;
}

} // namespace como
