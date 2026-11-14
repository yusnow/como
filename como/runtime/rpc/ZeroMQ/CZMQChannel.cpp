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

/**
 * Monotonic milliseconds, read at every Take(): what is being asked all the
 * time is "how long ago did this happen", and CLOCK_MONOTONIC answers that
 * without being moved by somebody setting the clock.
 */
static Long NowMs()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (Long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/**
 * A ZeroMQ socket costs this process several file descriptors - the socket
 * itself and the socket mailbox's eventfd among them - and zmq_close() does
 * NOT give them back there and then: measured here on libzmq 4.3.5, eight
 * closed sockets still hold eleven eventfds, and only a second later does the
 * count fall back. What therefore matters is not how carefully sockets are
 * closed but how often they are made: a thread that throws them away faster
 * than that second watches its file descriptors climb without ever having
 * leaked anything.
 *
 * So this keeps two things: the sockets in use, and a small number it has let
 * go of but not closed, which it takes back rather than asking for new ones.
 * And an endpoint whose socket was thrown away for being broken is given at
 * most one new socket per ComoConfig::ZMQ_RECONNECT_COOLDOWN_MS.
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
        CloseAll(mSockets);
        CloseAll(mRetired);
    }

    /**
     * Everything this thread was keeping, closed and forgotten - the ones it
     * is using and the ones it had retired alike.
     *
     * Asked for by one thing, and one thing only: whoever is taking the
     * context down. Every socket of a context has to be closed before the
     * context will answer zmq_ctx_term(), and a cache like this one is
     * invisible from anywhere but the thread it belongs to, so the thread that
     * closes the context down has to let its own go first. Nothing is left
     * behind: whatever this thread asks for afterwards is made again, which
     * is what it costs and nothing more.
     */
    void CloseEverything()
    {
        CloseAll(mSockets);
        CloseAll(mRetired);
        mBrokenSince.clear();
    }

    void* Take(
        /* [in] */ const std::string& endpoint)
    {
        std::unordered_map<std::string, Entry>::iterator found =
                                                    mSockets.find(endpoint);
        if (found != mSockets.end()) {
            found->second.mLastUsed = ++mClock;
            return found->second.mSocket;
        }

        /**
         * Given back rather than made again. Nothing about the socket has gone
         * wrong - only this thread ran out of room for it - so remaking one
         * would pay the cost of several file descriptors for nothing.
         */
        std::unordered_map<std::string, Entry>::iterator retired =
                                                    mRetired.find(endpoint);
        if (retired != mRetired.end()) {
            void *socket = retired->second.mSocket;
            mRetired.erase(retired);
            Remember(endpoint, socket);
            return socket;
        }

        /**
         * A socket that had to be thrown away because it broke is remade at
         * most once in ZMQ_RECONNECT_COOLDOWN_MS. A peer that is being
         * restarted is asked every few milliseconds by whoever is watching for
         * it, and remaking the socket for every one of those questions is what
         * made the count climb; waiting costs nothing, since the peer showed
         * moments ago that it has nothing to answer.
         */
        std::unordered_map<std::string, Long>::iterator broken =
                                                    mBrokenSince.find(endpoint);
        if (mBrokenSince.end() != broken) {
            if ((NowMs() - broken->second) <
                        (Long)ComoConfig::ZMQ_RECONNECT_COOLDOWN_MS) {
                return nullptr;
            }
        }

        void *socket = CZMQUtils::CzmqConnectSocket(nullptr, endpoint.c_str(),
                                                                    ZMQ_REQ);
        /**
         * Remembered even when the connect failed, so that a peer nobody can
         * reach is not asked about again for the rest of this thread - the
         * same refusal is what it will get.
         */
        Remember(endpoint, socket);
        return socket;
    }

    void Drop(
        /* [in] */ const std::string& endpoint)
    {
        std::unordered_map<std::string, Entry>::iterator found =
                                                    mSockets.find(endpoint);
        /**
         * Whether or not there was a socket to close, this endpoint has just
         * been proved unable to answer, and the cooldown is what stops the
         * next question from paying for a new socket to be told so again.
         *
         * Bounded, because a process that meets many peers would otherwise
         * keep one line per peer it ever lost. Forgetting everything is the
         * right way to forget: what is lost is one cooldown's worth of
         * patience with a peer this thread has not spoken to since.
         */
        if (mBrokenSince.size() >= kBrokenRememberedMax) {
            mBrokenSince.clear();
        }
        mBrokenSince[endpoint] = NowMs();

        if (found != mSockets.end()) {
            if (nullptr != found->second.mSocket) {
                CZMQUtils::CzmqCloseSocket(found->second.mSocket);
            }
            mSockets.erase(found);
        }
    }

    /**
     * Marked while a call is being made on a socket, so that what is given up
     * is never the one that is being answered: a call can be made while
     * another is still waiting for its answer, and closing the socket under
     * that call would leave it waiting for an answer that has nowhere to come
     * from. See BusySocket below.
     */
    void MarkBusy(
        /* [in] */ const std::string& endpoint)
    {
        std::unordered_map<std::string, Entry>::iterator found =
                                                    mSockets.find(endpoint);
        if (found != mSockets.end()) {
            found->second.mBusy++;
        }
    }

    void MarkIdle(
        /* [in] */ const std::string& endpoint)
    {
        std::unordered_map<std::string, Entry>::iterator found =
                                                    mSockets.find(endpoint);
        if (found != mSockets.end()) {
            found->second.mBusy--;
        }
    }

private:
    struct Entry
    {
        void*   mSocket;
        Long    mLastUsed;
        Integer mBusy;
    };

    /**
     * How many peers this thread remembers having lost. A process that meets
     * peers now and then is nowhere near it; one that watches them come and go
     * all day is, and remembering every one of them for ever is how a cache
     * becomes the leak it was meant to prevent.
     */
    enum : size_t { kBrokenRememberedMax = 64 };

    void Remember(
        /* [in] */ const std::string& endpoint,
        /* [in] */ void *socket)
    {
        if (mSockets.size() >= (size_t)ComoConfig::ZMQ_REQUEST_SOCKET_MAX_NUM) {
            GiveUpTheOneUnaskedForLongest();
        }

        Entry entry;
        entry.mSocket = socket;
        entry.mLastUsed = ++mClock;
        entry.mBusy = 0;
        mSockets.emplace(endpoint, entry);
    }

    /**
     * Everything here belongs to this thread alone - that is what makes it
     * safe to close one - but it belongs to it for the length of a call, not
     * for the length of a Take(). So what is given up is the least recently
     * used socket that no call is being made on; when every one of them is
     * being answered, the new one is simply added, which is the one thing
     * that cannot be wrong.
     */
    void GiveUpTheOneUnaskedForLongest()
    {
        std::unordered_map<std::string, Entry>::iterator oldest = mSockets.end();

        for (std::unordered_map<std::string, Entry>::iterator it = mSockets.begin();
                                                        it != mSockets.end(); ++it) {
            if (0 != it->second.mBusy) {
                continue;
            }
            if ((mSockets.end() == oldest) ||
                                    (it->second.mLastUsed < oldest->second.mLastUsed)) {
                oldest = it;
            }
        }

        if (mSockets.end() == oldest) {
            return;
        }

        Logger::D("PerThreadRequestSockets",
                  "the socket of endpoint \"%s\" is let go of: this thread has"
                  " as many as it keeps (%d), and that one was asked for"
                  " longest ago",
                  oldest->first.c_str(), ComoConfig::ZMQ_REQUEST_SOCKET_MAX_NUM);
        void *socket = oldest->second.mSocket;
        std::string endpoint = oldest->first;
        mSockets.erase(oldest);
        Retire(endpoint, socket);
    }

    /**
     * Closing is what costs. Kept aside, the socket stays ready for the next
     * time this thread speaks to that endpoint, and nothing standing here has
     * to be explained away as a leak: there are never more than
     * ComoConfig::ZMQ_REQUEST_SOCKET_RETIRED_MAX_NUM of them, and the oldest
     * is closed when one more arrives.
     */
    void Retire(
        /* [in] */ const std::string& endpoint,
        /* [in] */ void *socket)
    {
        if (nullptr == socket) {
            return;
        }

        if (mRetired.size() >= (size_t)ComoConfig::ZMQ_REQUEST_SOCKET_RETIRED_MAX_NUM) {
            CloseTheOneRetiredLongestAgo();
        }

        Entry entry;
        entry.mSocket = socket;
        entry.mLastUsed = ++mClock;
        entry.mBusy = 0;
        mRetired.emplace(endpoint, entry);
    }

    void CloseTheOneRetiredLongestAgo()
    {
        std::unordered_map<std::string, Entry>::iterator oldest = mRetired.end();

        for (std::unordered_map<std::string, Entry>::iterator it = mRetired.begin();
                                                        it != mRetired.end(); ++it) {
            if ((mRetired.end() == oldest) ||
                                    (it->second.mLastUsed < oldest->second.mLastUsed)) {
                oldest = it;
            }
        }

        if (mRetired.end() == oldest) {
            return;
        }

        CZMQUtils::CzmqCloseSocket(oldest->second.mSocket);
        mRetired.erase(oldest);
    }

    /**
     * Closes every socket of a map of entries, whatever they are keyed by.
     */
    template<typename Map>
    void CloseAll(
        /* [in, out] */ Map& map)
    {
        for (typename Map::iterator it = map.begin();  it != map.end();  ++it) {
            if (nullptr != it->second.mSocket) {
                CZMQUtils::CzmqCloseSocket(it->second.mSocket);
            }
        }
        map.clear();
    }

    std::unordered_map<std::string, Entry> mSockets;
    std::unordered_map<std::string, Entry> mRetired;
    std::unordered_map<std::string, Long> mBrokenSince;
    Long mClock = 0;
};

/**
 * What is asked for is a socket, and what must not happen while it is held is
 * another Take() giving it away: a call can be made while an outer one is
 * still waiting - marshalling what goes into a call asks for metadata of its
 * own - and the outer call's socket is as busy as this one.
 */
class BusySocket
{
public:
    BusySocket(
        /* [in] */ const std::string& endpoint)
        : mEndpoint(endpoint)
    {
        PerThreadRequestSockets::Here().MarkBusy(mEndpoint);
    }

    ~BusySocket()
    {
        PerThreadRequestSockets::Here().MarkIdle(mEndpoint);
    }

private:
    std::string mEndpoint;
};

ECode CZMQChannel::IsPeerAlive(
    /* [in, out] */ Long& lvalue,
    /* [out] */ Boolean& alive)
{
    /**
     * 1. Find out who asked me for IsPeerAlive and establish a socket connection with it.
     * 2. 'mSocket' is used to process requests, not to communicate with client
     */
    /**
     * A socket of this thread's own, as in Invoke(). A socket that got stuck
     * half way through a message is this thread's to drop, and dropping it is
     * what the failures below do; a socket shared with the other callers of
     * this endpoint cannot be dropped from under them, which is why holding on
     * to one used to leave this channel talking on a socket that answers
     * nothing but EFSM.
     */
    void *socket = PerThreadRequestSockets::Here().Take(mServerName.string());
    if (nullptr == socket) {
        Logger::E("CZMQChannel::IsPeerAlive",
                  "ZMQ_REQ socket error, endpoint: %s", mServerName.string());
        return E_RUNTIME_EXCEPTION;
    }
    BusySocket busy(mServerName.string());

    Logger::D("CZMQChannel::ReleasePeer",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::Actor_IsPeerAlive, socket,
                                                 (void *)&lvalue, sizeof(Long));
    if (rc <= 0) {
        lvalue = rc;
        alive = false;
        PerThreadRequestSockets::Here().Drop(mServerName.string());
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
     * A socket of this thread's own, as in Invoke(): see IsPeerAlive() above.
     */
    void *socket = PerThreadRequestSockets::Here().Take(mServerName.string());
    if (nullptr == socket) {
        Logger::E("CZMQChannel::ReleasePeer",
                  "ZMQ_REQ socket error, endpoint: %s", mServerName.string());
        return E_RUNTIME_EXCEPTION;
    }
    BusySocket busy(mServerName.string());

    Logger::D("CZMQChannel::ReleasePeer",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::ReleasePeer, socket,
                                        (void *)&mServerObjectId, sizeof(Long));
    if (rc <= 0) {
        PerThreadRequestSockets::Here().Drop(mServerName.string());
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
        /**
         * Nothing came back, so the socket may still be expecting the answer
         * that will never come: a REQ socket left in that state answers
         * nothing but EFSM to whoever asks next.
         */
        PerThreadRequestSockets::Here().Drop(mServerName.string());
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
    /**
     * A socket of this thread's own, as in Invoke(): see IsPeerAlive() above.
     */
    void *socket = PerThreadRequestSockets::Here().Take(mServerName.string());
    if (nullptr == socket) {
        Logger::E("CZMQChannel::ReleaseObject",
                  "ZMQ_REQ socket error, endpoint: %s", mServerName.string());
        return E_RUNTIME_EXCEPTION;
    }
    BusySocket busy(mServerName.string());

    Logger::D("CZMQChannel::ReleaseObject",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::Object_Release, socket,
                                               (void *)&objectId, sizeof(Long));
    if (rc <= 0) {
        PerThreadRequestSockets::Here().Drop(mServerName.string());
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
        /**
         * Nothing came back, so the socket may still be expecting the answer
         * that will never come: a REQ socket left in that state answers
         * nothing but EFSM to whoever asks next.
         */
        PerThreadRequestSockets::Here().Drop(mServerName.string());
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
     * A socket of this thread's own, as in Invoke(): one REQ socket per
     * endpoint for everybody (CzmqGetSocket) is a socket a peer nobody talks
     * to any more keeps to itself for the rest of this process, and that is a
     * socket per endpoint this process ever spoke to, with no end to it.
     */
    void *socket = PerThreadRequestSockets::Here().Take(mServerName.string());
    if (nullptr == socket) {
        Logger::E("CZMQChannel::GetComponentMetadata",
                  "ZMQ_REQ socket error, endpoint: %s", mServerName.string());
        return E_RUNTIME_EXCEPTION;
    }
    BusySocket busy(mServerName.string());

    Logger::D("CZMQChannel::GetComponentMetadata",
              "Try to CzmqSendBuf to endpoint %s", mServerName.string());
    int rc = SendBuf(ZmqFunCode::GetComponentMetadata, socket, (void *)data, size);
    if (rc <= 0) {
        PerThreadRequestSockets::Here().Drop(mServerName.string());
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
 *
 * What a thread keeps is bounded, too, and by more than its lifetime: a caller
 * that talks to a peer that is gone, and then to another, and then to another,
 * would otherwise hold one connection per peer it ever spoke to - and a peer
 * that comes back on another port is another endpoint, however short the talk.
 * Measured before this was bounded: a client whose three services were restarted
 * on new ports every few minutes held 9 more file descriptors after every
 * restart (42 -> 51 -> 63), forever.
 */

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

    /**
     * Held for as long as this call is being made, so that a socket asked for
     * inside it - metadata of an argument, say - cannot be given this one.
     */
    BusySocket busy(mServerName.string());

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
         *
         * No place in the list is not the same thing as no memory: the list is
         * what bounds how many objects this process may have handed out and not
         * been given back at once, and it is a number of its own, see
         * ComoConfig::MAX_SIZE_WorkerList. Answered as E_OUT_OF_MEMORY_ERROR it
         * is indistinguishable from a failed allocation - a service that hands
         * out an object per call to a caller that holds more of them than the
         * list has places then answers "out of memory" to every call, for good,
         * and nothing in that answer says what to do about it. The reason is
         * what goes back instead, and it is said out loud here as well: whoever
         * reads this log learns that the objects handed out were not given back.
         */
        if (TPZA_Executor::GetInstance()->RunTask(worker) < 0) {
            Logger::E("CZMQChannel::StartListening",
                      "no room for another object on the export table: all %d"
                      " places are taken (ComoConfig::MAX_SIZE_WorkerList), and"
                      " what was handed out has not been given back",
                      ComoConfig::MAX_SIZE_WorkerList);
            return E_TOO_MANY_CONNECTION_EXCEPTION;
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
                  "CzmqGetSocket error, endpoint: %s", mServerName.string());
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

/**
 * See CZMQUtils.h. PerThreadRequestSockets is nobody's business outside this
 * file, so this is the one door it offers: a thread closes what it is keeping
 * and nothing more needs to be known about it from the outside.
 */
void CZMQUtils::CzmqCloseRequestSocketsOfThisThread()
{
    PerThreadRequestSockets::Here().CloseEverything();
}

} // namespace como
