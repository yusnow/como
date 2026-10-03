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

#include <binder/Parcel.h>
#include <binder/ProcessState.h>
#include "rpc/comorpc.h"
#include "rpc/binder/CBinderChannel.h"
#include "rpc/binder/CBinderParcel.h"
#include "rpc/binder/InterfacePack.h"
#include "util/comolog.h"
#include "ComoConfig.h"

namespace como {

void DeathRecipientList::Add(
    /* [in] */ DeathRecipient* recipient)
{
    Mutex::AutoLock lock(mLock);
    mDeathRecipients.Add(recipient);
}

void DeathRecipientList::Remove(
    /* [in] */ DeathRecipient* recipient)
{
    Mutex::AutoLock lock(mLock);

    Integer N = mDeathRecipients.GetSize();
    for (Integer i = 0; i < N; i++) {
        if (mDeathRecipients.Get(i) == recipient) {
            mDeathRecipients.Remove(i);
            return;
        }
    }
}

android::sp<DeathRecipient> DeathRecipientList::Find(
    /* [in] */ IDeathRecipient* recipient)
{
    Mutex::AutoLock lock(mLock);

    Integer N = mDeathRecipients.GetSize();
    for (Integer i = 0; i < N; i++) {
        if (mDeathRecipients.Get(i)->Matches(recipient)) {
            return mDeathRecipients.Get(i);
        }
    }
    return nullptr;
}

//-------------------------------------------------------------------------------------------

DeathRecipient::DeathRecipient(
    /* [in] */ IProxy* proxy,
    /* [in] */ IDeathRecipient* recipient,
    /* [in] */ DeathRecipientList* list)
    : mProxy(Object::GetWeakReference(proxy))
    , mObject(Object::GetWeakReference(recipient))
{
    mDeathRecipients->Add(this);
}

void DeathRecipient::binderDied(
    /* [in] */ const android::wp<android::IBinder>& who)
{
    AutoPtr<IDeathRecipient> recipient;
    mObject->Resolve(IID_IDeathRecipient, (IInterface**)&recipient);
    if (recipient != nullptr) {
        AutoPtr<IProxy> proxy;
        mProxy->Resolve(IID_IProxy, (IInterface**)&proxy);
        recipient->StubDied(proxy);
    }
}

void DeathRecipient::ClearReference()
{
    mDeathRecipients->Remove(this);
}

Boolean DeathRecipient::Matches(
    /* [in] */ IDeathRecipient* recipient)
{
    if (recipient == nullptr) {
        return false;
    }

    AutoPtr<IDeathRecipient> dr;
    mObject->Resolve(IID_IDeathRecipient, (IInterface**)&dr);
    if (dr == nullptr) {
        return false;
    }

    return dr == recipient;
}

//-------------------------------------------------------------------------------------------

CBinderChannel::ServiceRunnable::ServiceRunnable(
    /* [in] */ CBinderChannel* owner,
    /* [in] */ IStub* target)
    : mOwner(owner)
    , mTarget(target)
{}

android::status_t CBinderChannel::ServiceRunnable::onTransact(
    /* [in] */ uint32_t code,
    /* [in] */ const android::Parcel& data,
    /* [in] */ android::Parcel* reply,
    /* [in] */ uint32_t flags)
{
    switch(code) {
        case COMMAND_GET_COMPONENT_METADATA: {
            AutoPtr<IParcel> argParcel = new CBinderParcel(
                    const_cast<android::Parcel*>(&data), false);

            /**
             * What a CoclassID carries is the uuid of a coclass and, behind it,
             * the component that coclass belongs to - and there need not be
             * one: whether there is is written down as a tag, read back as
             * nothing behind the uuid when it says TAG_NULL. What comes out of a
             * read that failed is not anything anybody put there at all.
             */
            CoclassID cid;
            ECode ec = argParcel->ReadCoclassID(cid);
            /**
             * What the callee looks after is a place, and the room behind it is
             * the callee's to make: what comes back from the component is the
             * address of an array this side did not make, and nobody but this
             * side is going to let it go.
             */
            Array<Byte>* metadata = nullptr;
            if (SUCCEEDED(ec) && (nullptr == cid.mCid)) {
                ec = E_NOT_FOUND_EXCEPTION;
            }
            if (SUCCEEDED(ec)) {
                AutoPtr<IMetaComponent> mc;
                ec = CoGetComponentMetadata(*cid.mCid, nullptr, mc);
                if (SUCCEEDED(ec)) {
                    ec = mc->GetSerializedMetadata(metadata);
                }
            }
            ReleaseCoclassID(cid);

            reply->writeInt32(ec);
            if (SUCCEEDED(ec)) {
                reply->writeInt32(metadata->GetLength());
                reply->write(metadata->GetPayload(), metadata->GetLength());
            }
            else {
                reply->writeInt32(1);
                reply->write("", 1);
            }

            /**
             * The bytes are in the reply by now, and that is what they were
             * asked for.
             */
            delete metadata;

            return android::NO_ERROR;
        }
        case COMMAND_INVOKE: {
            AutoPtr<IParcel> argParcel = new CBinderParcel(
                    const_cast<android::Parcel*>(&data), false);
            AutoPtr<IParcel> resParcel = new CBinderParcel(reply, false);

            /**
             * The head of the answer is the one number the caller reads to know
             * how the call went, and everything it believes about the results
             * behind it comes of that number. It is put there before the call
             * so that a call the object does not come back from leaves "it
             * failed", and both of them are asked whether they were written:
             * unsaid, the caller is left reading one it made up for itself.
             */
            ECode writtenEc = resParcel->WriteInteger(E_FAILED_EXCEPTION);
            if (FAILED(writtenEc)) {
                Logger::E("CBinderChannel", "The answer of this call could not"
                          " be started, ec is 0x%X.", writtenEc);
            }

            ECode ec = mTarget->Invoke(argParcel, resParcel);
            resParcel->SetDataPosition(0);
            writtenEc = resParcel->WriteInteger(ec);
            if (FAILED(writtenEc)) {
                Logger::E("CBinderChannel", "How the call went could not be"
                          " written into the answer, ec is 0x%X. The call"
                          " itself answered 0x%X.", writtenEc, ec);
            }

            return android::NO_ERROR;
        }
        default:
            break;
    }

    return BBinder::onTransact(code, data, reply, flags);
}

//-------------------------------------------------------------------------------------------

const CoclassID CID_CBinderChannel =
        {{0xcc32c56d,0x2cc7,0x4627,0x9594,{0x54,0xb1,0x9b,0xec,0x86,0x14}}, &CID_COMORuntime};

Boolean CBinderChannel::sThreadPoolStarted = false;
Mutex CBinderChannel::sThreadPoolLock;

COMO_INTERFACE_IMPL_1(CBinderChannel, Object, IRPCChannel);

COMO_OBJECT_IMPL(CBinderChannel);

CBinderChannel::CBinderChannel(
    /* [in] */ RPCType type,
    /* [in] */ RPCPeer peer)
    : mType(type)
    , mPeer(peer)
    , mOrgue(new DeathRecipientList())
    , mServerName(nullptr)
    , mPubSocket(0)
{}

CMemPool *CBinderChannel::memPool = new CMemPool(nullptr, ComoConfig::POOL_SIZE_Channel,
                                                 sizeof(CBinderChannel));
void *CBinderChannel::MemPoolAlloc(size_t ulSize)
{
    return memPool->Alloc(ulSize, MUST_USE_MEM_POOL);
}

void CBinderChannel::MemPoolFree(Short id, const void *p)
{
    memPool->Free((void *)p);
}

ECode CBinderChannel::Apply(
    /* [in] */ IInterfacePack* ipack)
{
    mBinder = InterfacePack::From(ipack)->GetAndroidBinder();
    return NOERROR;
}

ECode CBinderChannel::GetRPCType(
    /* [out] */ RPCType& type)
{
    type = mType;
    return NOERROR;
}

ECode CBinderChannel::GetServerName(
    /* [out] */ String& serverName)
{
    serverName = mServerName;
    return NOERROR;
}

ECode CBinderChannel::SetServerName(
    /* [in] */ const String& serverName)
{
    mServerName = serverName;
    return NOERROR;
}

ECode CBinderChannel::IsPeerAlive(
    /* [in, out] */ Long& lvalue,
    /* [out] */ Boolean& alive)
{
    alive = mBinder->isBinderAlive() ? true : false;
    return NOERROR;
}

ECode CBinderChannel::ReleasePeer(
    /* [out] */ Boolean& alive)
{
    //TODO
    alive = mBinder->isBinderAlive() ? true : false;
    return NOERROR;
}

ECode CBinderChannel::ReleaseObject(
    /* [in] */ Long objectId)
{
    //TODO
    objectId = 0;
    return NOERROR;
}

ECode CBinderChannel::LinkToDeath(
    /* [in] */ IProxy* proxy,
    /* [in] */ IDeathRecipient* recipient,
    /* [in] */ HANDLE cookie,
    /* [in] */ Integer flags)
{
    if (recipient == nullptr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    android::sp<DeathRecipient> dr = new DeathRecipient(proxy, recipient, mOrgue);
    android::status_t st = mBinder->linkToDeath(dr, nullptr, flags);
    if (st != android::NO_ERROR) {
        dr->ClearReference();
    }

    return st == android::NO_ERROR ? NOERROR : E_FAILED_EXCEPTION;
}

ECode CBinderChannel::UnlinkToDeath(
    /* [in] */ IProxy* proxy,
    /* [in] */ IDeathRecipient* recipient,
    /* [in] */ HANDLE cookie,
    /* [in] */ Integer flags,
    /* [out] */ AutoPtr<IDeathRecipient>* outRecipient)
{
    if (recipient == nullptr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    android::sp<DeathRecipient> origDR = mOrgue->Find(recipient);
    android::status_t st = android::NO_ERROR;
    if (origDR != nullptr) {
        android::wp<android::IBinder::DeathRecipient> wdr;
        st = mBinder->unlinkToDeath(origDR, nullptr, flags, &wdr);
        if (st == android::NO_ERROR && wdr != nullptr) {
            android::sp<android::IBinder::DeathRecipient> sdr = wdr.promote();
            DeathRecipient* dr = static_cast<DeathRecipient*>(sdr.get());
            if (dr != nullptr) {
                dr->ClearReference();
            }
        }
    }

    return st == android::NO_ERROR ? NOERROR : E_FAILED_EXCEPTION;
}

ECode CBinderChannel::GetComponentMetadata(
    /* [in] */ const CoclassID& cid,
    /* [out, callee] */ Array<Byte>*& metadata)
{
    /**
     * The request is asked for as a whole or not asked for at all: any of
     * these can say it did not happen, and going on after one did sends bytes
     * the other side reads as a coclass id that is not there.
     */
    AutoPtr<IParcel> parcel;
    ECode ec = CoCreateParcel(RPCType::Local, parcel);
    if (FAILED(ec) || (nullptr == parcel)) {
        Logger::E("CBinderChannel", "CoCreateParcel failed, ec is 0x%X", ec);
        return FAILED(ec) ? ec : E_RUNTIME_EXCEPTION;
    }

    ec = parcel->WriteCoclassID(cid);
    if (FAILED(ec)) {
        Logger::E("CBinderChannel", "WriteCoclassID failed, ec is 0x%X", ec);
        return ec;
    }

    HANDLE data;
    ec = parcel->GetPayload(data);
    if (FAILED(ec)) {
        Logger::E("CBinderChannel", "GetPayload failed, ec is 0x%X", ec);
        return ec;
    }

    android::Parcel reply;

    Logger::D("CBinderChannel", "Send message.");

    if (mBinder->transact(COMMAND_GET_COMPONENT_METADATA,
            *reinterpret_cast<android::Parcel*>(data), &reply) != android::NO_ERROR) {
        Logger::E("CBinderChannel", "Get component metadata failed.");
        return E_REMOTE_EXCEPTION;
    }

    ec = reply.readInt32();
    if (FAILED(ec)) {
        Logger::D("CBinderChannel", "Remote call failed with ec = 0x%X.", ec);
        return ec;
    }

    Integer replySize = reply.readInt32();
    /**
     * What the callee looks after is a place, and the room behind it is asked
     * for by the side that answers: this side makes it and hands over its
     * address, and it goes on holding nothing.
     */
    metadata = new Array<Byte>(Array<Byte>::Allocate(replySize));
    if ((nullptr == metadata) || metadata->IsNull()) {
        delete metadata;
        metadata = nullptr;
        Logger::E("CBinderChannel::GetComponentMetadata",
                                    "Malloc %d size metadata failed.", replySize);
        return E_OUT_OF_MEMORY_ERROR;
    }
    reply.read(metadata->GetPayload(), replySize);

    return NOERROR;
}

ECode CBinderChannel::Invoke(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IParcel* argParcel,
    /* [out] */ AutoPtr<IParcel>& resParcel)
{
    resParcel = new CBinderParcel();

    HANDLE data, reply;
    argParcel->GetPayload(data);
    resParcel->GetPayload(reply);

    Logger::D("CBinderChannel", "Send message.");

    if (mBinder->transact(COMMAND_INVOKE,
            *reinterpret_cast<android::Parcel*>(data),
            reinterpret_cast<android::Parcel*>(reply)) != android::NO_ERROR) {
        Logger::E("CBinderChannel", "Get component metadata failed.");
        return E_REMOTE_EXCEPTION;
    }

    ECode ec;
    resParcel->ReadInteger(ec);
    if (FAILED(ec)) {
        Logger::D("CBinderChannel", "Remote call failed with ec = 0x%X.", ec);
        return ec;
    }

    return NOERROR;
}

ECode CBinderChannel::StartListening(
    /* [in] */ IStub* stub)
{
    if (mPeer == RPCPeer::Stub) {
        mBinder = new ServiceRunnable(this, stub);
        if (nullptr == mBinder) {
            Logger::E("CBinderChannel::StartListening",
                                                  "new ServiceRunnable failed");
            return E_OUT_OF_MEMORY_ERROR;
        }

        if (sThreadPoolStarted) {
            return NOERROR;
        }

        Mutex::AutoLock lock(sThreadPoolLock);

        if (sThreadPoolStarted) {
            return NOERROR;
        }

        android::ProcessState::self()->startThreadPool();
        sThreadPoolStarted = true;
    }

    return NOERROR;
}

ECode CBinderChannel::Match(
    /* [in] */ IInterfacePack* ipack,
    /* [out] */ Boolean& matched)
{
    IBinderInterfacePack* idpack = IBinderInterfacePack::Probe(ipack);
    if (idpack != nullptr) {
        InterfacePack* pack = (InterfacePack*)idpack;
        if (pack->GetAndroidBinder() == mBinder) {
            matched = true;
            return NOERROR;
        }
    }
    matched = false;
    return NOERROR;
}

ECode CBinderChannel::MonitorRuntime(
    /* [in] */ const Array<Byte>& request,
    /* [out] */ Array<Byte>& response)
{
    return NOERROR;
}

ECode CBinderChannel::SetPubSocket(
    /* [in] */ HANDLE pubSocket)
{
    mPubSocket = pubSocket;
    return NOERROR;
}

} // namespace como
