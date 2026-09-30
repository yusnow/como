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

#include "comorpc.h"
#include "CProxy.h"
#include "CStub.h"
#include <ThreadPoolChannelInvoke.h>

/*
 * use dbus always (?)
 *
#if defined(__android__)
#include "binder/CBinderChannelFactory.h"
#elif defined(__linux__)
#include "dbus/CDBusChannelFactory.h"
#endif
*/
#include "dbus/CDBusChannelFactory.h"
#include "dbus/ThreadPoolExecutor.h"
#include "util/comolog.h"

#if defined(RPC_OVER_ZeroMQ_SUPPORT)
#include "ZeroMQ/CZMQChannelFactory.h"
#include "ZeroMQ/CZMQUtils.h"
#include "ZeroMQ/ThreadPoolZmqActor.h"
#endif
#include "registry.h"

namespace como {

#if defined(__android__)
/*
 * use dbus always (?)
 *
static AutoPtr<IRPCChannelFactory> sLocalFactory = new CBinderChannelFactory(RPCType::Local);
*/
static AutoPtr<IRPCChannelFactory> sLocalFactory = new CDBusChannelFactory(RPCType::Local);
#elif defined(__linux__)
static AutoPtr<IRPCChannelFactory> sLocalFactory = new CDBusChannelFactory(RPCType::Local);
#endif
#if defined(RPC_OVER_ZeroMQ_SUPPORT)
static AutoPtr<IRPCChannelFactory> sRemoteFactory = new CZMQChannelFactory(RPCType::Remote);
#else
static AutoPtr<IRPCChannelFactory> sRemoteFactory;
#endif

ECode CoCreateParcel(
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IParcel>& parcel)
{
    AutoPtr<IRPCChannelFactory> factory =
                    ((type == RPCType::Local) ? sLocalFactory : sRemoteFactory);
    if (nullptr == factory) {
        // the channel of this RPC type was not built in: dbus and, with
        // RPC_OVER_ZeroMQ_SUPPORT, ZeroMQ
        parcel = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    return factory->CreateParcel(parcel);
}

ECode CoCreateInterfacePack(
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterfacePack>& ipack)
{
    AutoPtr<IRPCChannelFactory> factory =
                    ((type == RPCType::Local) ? sLocalFactory : sRemoteFactory);
    if (nullptr == factory) {
        ipack = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    return factory->CreateInterfacePack(ipack);
}

ECode CoCreateProxy(
    /* [in] */ IInterfacePack* ipack,
    /* [in] */ RPCType type,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IProxy>& proxy)
{
    AutoPtr<IRPCChannelFactory> factory =
                    ((type == RPCType::Local) ? sLocalFactory : sRemoteFactory);
    if (nullptr == factory) {
        proxy = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    AutoPtr<IRPCChannel> channel;
    ECode ec = factory->CreateChannel(RPCPeer::Proxy, channel);
    if (FAILED(ec)) {
        proxy = nullptr;
        return ec;
    }
    channel->Apply(ipack);

    String serverName;
    ipack->GetServerName(serverName);
    channel->SetServerName(serverName);

    Long serverObjectId;
    ipack->GetServerObjectId(serverObjectId);
    channel->SetServerObjectId(serverObjectId);

    CoclassID cid;
    ipack->GetCoclassID(cid);
    return CProxy::CreateObject(cid, channel, loader, proxy);
}

ECode CoCreateStub(
    /* [in] */ IInterface* object,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IStub>& stub)
{
    AutoPtr<IRPCChannelFactory> factory =
                    ((type == RPCType::Local) ? sLocalFactory : sRemoteFactory);
    if (nullptr == factory) {
        stub = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    AutoPtr<IRPCChannel> channel;
    ECode ec = factory->CreateChannel(RPCPeer::Stub, channel);
    if (FAILED(ec)) {
        stub = nullptr;
        return ec;
    }
    return CStub::CreateObject(object, channel, stub);
}

ECode CoMarshalInterface(
    /* [in] */ IInterface* object,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterfacePack>& ipack)
{
    if (nullptr == object) {
        ipack = nullptr;
        return NOERROR;
    }

    AutoPtr<IRPCChannelFactory> factory =
                    ((type == RPCType::Local) ? sLocalFactory : sRemoteFactory);
    if (nullptr == factory) {
        ipack = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    return factory->MarshalInterface(object, ipack);
}

ECode CoUnmarshalInterface(
    /* [in] */ IInterfacePack* data,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (nullptr == data) {
        object = nullptr;
        return NOERROR;
    }

    AutoPtr<IRPCChannelFactory> factory =
                    ((type == RPCType::Local) ? sLocalFactory : sRemoteFactory);
    if (nullptr == factory) {
        object = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    return factory->UnmarshalInterface(data, object);
}

ECode CoUnregisterImportObject(
    /* [in] */ RPCType type,
    /* [in] */ Long channel)
{
    return UnregisterImportObjectById(type, channel);
}

ECode CoUnregisterImportObjectByPack(
    /* [in] */ RPCType type,
    /* [in] */ IInterfacePack* ipack)
{
    return UnregisterImportObject(type, ipack);
}

ECode CoStopAll()
{
    // rpc/dbus
    //
    // The dispatcher threads loop on their own, so they have to be asked to
    // stop before the pool below tries to join them: a dispatcher that is
    // cancelled in the middle of a dispatch - which is what happens if the
    // threads are simply left running until the pool is destroyed - leaves its
    // connection and the reference the connection list keeps on it behind, and
    // the process then races with its own static destructors on the way out.
    ShutdownDBusService();
    if (! WaitDBusServiceShutdown(5000)) {
        Logger::E("CoStopAll", "not every dbus dispatcher stopped in time");
    }

    /**
     * A pool comes into being only the first time somebody asks the runtime for
     * it, so each of them is asked separately. They used to be behind one test
     * of the dbus pool alone: a process with no dbus pool was told NOERROR and
     * had nothing stopped, though every thread of the others was still running
     * - and a process with no ZeroMQ pool was dereferencing a null pointer
     * instead.
     */
    StopDBusPools();

#ifdef RPC_OVER_ZeroMQ_SUPPORT
    if (nullptr != TPZA_Executor::threadPool) {
        (void)TPZA_Executor::threadPool->StopAll();
    }
#endif

    /**
     * The pool a call is handed to, asked for by every call of every process
     * that made one - not by the calls of a safety build alone, which is what
     * the `#ifdef` around this used to say. Left out of it, its threads are
     * still running when CoStopAll() has answered: they are waiting on a
     * condition nobody signals any more, and the process goes on into its own
     * static destructors with eight of them in it.
     */
    if (nullptr != TPCI_Executor::threadPool) {
        (void)TPCI_Executor::threadPool->StopAll();
    }

    return NOERROR;
}

//-------------------------------------------------------------------------

static thread_local Integer sThreadCallTimeoutMs = -1;

Integer GetThreadCallTimeoutMs()
{
    return sThreadCallTimeoutMs;
}

CallTimeout::CallTimeout(Integer timeoutMs)
    : mSaved(sThreadCallTimeoutMs)
{
    sThreadCallTimeoutMs = timeoutMs;
}

CallTimeout::~CallTimeout()
{
    sThreadCallTimeoutMs = mSaved;
}

ECode CheckArrayElementKind(
    /* [in] */ IMetaParameter* param,
    /* [in] */ const Triple& array)
{
    if (nullptr == param) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * There is no element in an array that holds none, so there is nothing in
     * it to be read as another kind than it says.
     */
    if ((0 == array.mSize) || (nullptr == array.mData)) {
        return NOERROR;
    }

    AutoPtr<IMetaType> type;
    if (FAILED(param->GetType(type)) || (nullptr == type)) {
        return NOERROR;
    }

    AutoPtr<IMetaType> elemType;
    if (FAILED(type->GetElementType(elemType)) || (nullptr == elemType)) {
        /**
         * What the array holds could not be asked of the declaration, and this
         * is not the place to answer for a declaration that does not say.
         */
        return NOERROR;
    }

    TypeKind kind = TypeKind::Unknown;
    if (FAILED(elemType->GetTypeKind(kind)) || (TypeKind::Unknown == kind)) {
        return NOERROR;
    }

    if (kind != array.mType) {
        Logger::E("CheckArrayElementKind",
                  "An array of %s was given for a parameter written to take"
                  " an array of %s, and is not read as that.",
                  TypeKindHelper::GetTypeName(array.mType),
                  TypeKindHelper::GetTypeName(kind));
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return NOERROR;
}

} // namespace como
