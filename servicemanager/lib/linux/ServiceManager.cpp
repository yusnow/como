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

#include <unordered_map>
#include <dbus/dbus.h>
#include "ComoContext.h"
#include "ServiceManager.h"
#include "comorpc.h"
#include "comolog.h"
#ifdef RPC_OVER_ZeroMQ_SUPPORT
#include "CZMQUtils.h"
#endif
#include "ComoConfig.h"

namespace jing {

AutoPtr<ServiceManager> ServiceManager::sInstance = new ServiceManager();

AutoPtr<ServiceManager> ServiceManager::GetInstance()
{
    return sInstance;
}

ECode ServiceManager::AddService(
    /* [in] */ const String& name,
    /* [in] */ IInterface* object)
{
    if (name.IsEmpty() || object == nullptr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<IInterfacePack> ipack;
    ECode ec = CoMarshalInterface(object, RPCType::Local, ipack);
    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddService",
            "Marshal the interface which named \"%s\" failed.",  name.string());
        return ec;
    }
    ipack->SetServerName(String(""));

    AutoPtr<IParcel> parcel;
    ec = CoCreateParcel(RPCType::Local, parcel);
    if (FAILED(ec) || (nullptr == parcel)) {
        Logger_E("ServiceManager::AddService", "CoCreateParcel fail, ECode is %d", ec);
        return FAILED(ec) ? ec : E_RUNTIME_EXCEPTION;
    }

    /**
     * What is sent is the pack, and it is written into the parcel here: a
     * write that does not happen leaves the parcel shorter than the pack, and
     * what the service manager gets is bytes it reads as one anyway.
     */
    ec = IParcelable::Probe(ipack)->WriteToParcel(parcel);
    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddService",
                            "WriteToParcel fail, ECode is 0x%X", ec);
        return ec;
    }

    HANDLE buffer;
    ec = parcel->GetData(buffer);
    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddService",
                            "GetData fail, ECode is 0x%X", ec);
        return ec;
    }

    Long size;
    ec = parcel->GetDataSize(size);
    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddService",
                            "GetDataSize fail, ECode is 0x%X", ec);
        return ec;
    }

    DBusError err;
    DBusConnection* conn = nullptr;
    DBusMessage* msg = nullptr;
    DBusMessage* reply = nullptr;
    DBusMessageIter args, subArg;
    const char* str = nullptr;

    dbus_error_init(&err);

    conn = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        Logger_E("ServiceManager::AddService",
                 "Connect to bus daemon failed, error is \"%s\".", err.message);
        ec = E_RUNTIME_EXCEPTION;
        goto Exit;
    }

    msg = dbus_message_new_method_call(DBUS_NAME, OBJECT_PATH, INTERFACE_PATH,
                                                                  "AddService");
    if (nullptr == msg) {
        Logger_E("ServiceManager::AddService", "Fail to create dbus message.");
        ec = E_RUNTIME_EXCEPTION;
        goto Exit;
    }

    dbus_message_iter_init_append(msg, &args);
    str = name.string();
    dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &str);
    dbus_message_iter_open_container(&args,
                            DBUS_TYPE_ARRAY, DBUS_TYPE_BYTE_AS_STRING, &subArg);
    dbus_message_iter_append_fixed_array(&subArg,
                                          DBUS_TYPE_BYTE, (void*)&buffer, size);
    dbus_message_iter_close_container(&args, &subArg);

    reply = dbus_connection_send_with_reply_and_block(conn, msg,
                                    ComoConfig::DBUS_METHOD_CALL_TIMEOUT, &err);
    if (dbus_error_is_set(&err)) {
        Logger_E("ServiceManager::AddService",
                          "Fail to send message, error is \"%s\"", err.message);
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    if (! dbus_message_iter_init(reply, &args)) {
        Logger_E("ServiceManager::AddService", "Reply has no results.");
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    if (DBUS_TYPE_INT32 != dbus_message_iter_get_arg_type(&args)) {
        Logger_E("ServiceManager::AddService", "The first result is not Integer.");
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    dbus_message_iter_get_basic(&args, &ec);

    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddService", "Remote call failed with ec = 0x%X", ec);
    }
    else {
        // Remember the name: it is the only record of what this process has put
        // on the remote registry, and Shutdown() needs it to take the entry off
        // again.
        std::lock_guard<std::mutex> lock(mLocalServicesLock);
        mLocalServices.push_back(name);
    }

Exit:
    if (msg != nullptr) {
        dbus_message_unref(msg);
    }
    if (reply != nullptr) {
        dbus_message_unref(reply);
    }
    if (conn != nullptr) {
        dbus_connection_close(conn);
        dbus_connection_unref(conn);
    }

    dbus_error_free(&err);

    return ec;
}

#ifdef RPC_OVER_ZeroMQ_SUPPORT

ECode ServiceManager::AddRemoteService(
    /* [in] */ const String& thisServerName,
    /* [in] */ const String& snServiceManager,
    /* [in] */ const String& name,
    /* [in] */ IInterface* object)
{
    if (name.IsEmpty() || (nullptr == object)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Logger_D("ServiceManager::AddRemoteService",
            "thisServerName: %s  snServiceManager: %s  name: %s",
            thisServerName.string(), snServiceManager.string(), name.string());

    AutoPtr<IInterfacePack> ipack;
    ECode ec = CoMarshalInterface(object, RPCType::Remote, ipack);
    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddRemoteService",
                                "Marshal the interface which named '%s' failed",
                                name.string());
        return ec;
    }

    if ((nullptr == thisServerName) || thisServerName.IsEmpty() ||
                  (nullptr == snServiceManager) || snServiceManager.IsEmpty()) {
        return AddService(name, object);
    }

    /**
     * Check whether we should call GiveMeAhand to setup waiting endpoint
     */
    std::string str(thisServerName.string());
    std::string strep = ComoConfig::GetZeroMQEndpoint(str);
    if (strep.empty()) {
        Logger_E("ServiceManager::AddRemoteService",
                              "GetZeroMQEndpoint \"%s\" failed", strep.c_str());
        return E_NOT_FOUND_EXCEPTION;
    }

    // Tell ZeroMQ which port to listen to and wait for the request from the client
    // "localhost" is in ComoConfig::ServerNameEndpointMap,
    // added by ComoConfig::AddZeroMQEndpoint
    if (thisServerName.Compare("localhost") != 0) {
        ipack->GiveMeAhand(thisServerName);
    }

    /**
     * Prepare parcel
     */
    // Tell others my (thisServerName) identification information as a service
    // provider so that others can find me
    // name, hold name of Service, `ZeroMQ_ServiceNameAndEndpoint`
    ipack->SetServerName(name + "\n" + String(strep.c_str()));
    // This has been done in CoMarshalInterface.
    //ipack->SetServerObjectId(hash);

    AutoPtr<IParcel> parcel;
    ec = CoCreateParcel(RPCType::Remote, parcel);
    if (FAILED(ec) || (nullptr == parcel)) {
        Logger_E("ServiceManager::AddRemoteService",
                            "CoCreateParcel fail, ECode is 0x%X", ec);
        return FAILED(ec) ? ec : E_RUNTIME_EXCEPTION;
    }

    /**
     * What is sent is the pack, and it is written into the parcel here: a
     * write that does not happen leaves the parcel shorter than the pack, and
     * what the service manager gets is bytes it reads as one anyway.
     */
    ec = IParcelable::Probe(ipack)->WriteToParcel(parcel);
    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddRemoteService",
                            "WriteToParcel fail, ECode is 0x%X", ec);
        return ec;
    }

    HANDLE buffer;
    ec = parcel->GetData(buffer);
    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddRemoteService",
                            "GetData fail, ECode is 0x%X", ec);
        return ec;
    }

    Long size;
    ec = parcel->GetDataSize(size);
    if (FAILED(ec)) {
        Logger_E("ServiceManager::AddRemoteService",
                            "GetDataSize fail, ECode is 0x%X", ec);
        return ec;
    }

    /**
     * tell ServiceManager to add service
     */
    std::map<std::string, ServerNodeInfo*>::iterator iter =
            ComoConfig::ServerNameEndpointMap.find(std::string(snServiceManager.string()));
    std::string strServerEndpoint;
    void *socket;

    bool found;
    if (iter != ComoConfig::ServerNameEndpointMap.end()) {
        strServerEndpoint = iter->second->endpoint;
        found = true;
    }
    else {
        found = false;
        strServerEndpoint = "";
        Logger::E("ServiceManager::AddRemoteService",
                      "Unregistered ServerName: %s", snServiceManager.string());
    }

    /**
     * Everything from here to the reply is one request/reply exchange on the
     * socket of this endpoint, which every caller of it shares, see
     * ZmqTransactionLock.
     */
    ZmqTransactionLock transaction(strServerEndpoint);
    if (found && (nullptr != iter->second->socket)) {
        socket = iter->second->socket;
    }
    else {
        socket = CZMQUtils::CzmqGetSocket(nullptr,
                                            strServerEndpoint.c_str(), ZMQ_REQ);
    }

    if (nullptr == socket) {
        Logger::E("ServiceManager::AddRemoteService",
                        "socket is nullptr, ServerManager:%s ServerEndpoint:%s",
                        snServiceManager.string(), strServerEndpoint.c_str());
        return E_REMOTE_EXCEPTION;
    }

    Logger::D("ServiceManager::AddRemoteService",
              "Try to CzmqSendBuf to endpoint %s", strServerEndpoint.c_str());

    Integer rc = CZMQUtils::CzmqSendBuf(reinterpret_cast<HANDLE>(nullptr),
                                        ZmqFunCode::AddService,
                                        socket, (const void *)buffer, size);
    if (rc <= 0) {
        Logger::E("ServiceManager::AddRemoteService",
                                               "CzmqSendBuf error, rc: %d", rc);
        return E_REMOTE_EXCEPTION;
    }

    HANDLE hChannel;
    Integer eventCode;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, eventCode, socket, msg, 0);
    if (rc <= 0) {
        Logger::E("ServiceManager::AddRemoteService",
                                       "CzmqRecvMsg error, rc: %d, ECode: 0x%X",
                                       rc, eventCode);
        return E_REMOTE_EXCEPTION;
    }

    if ((ZmqFunCode::AnswerECode != eventCode) ||
                                        (zmq_msg_size(&msg) != sizeof(ECode))) {
        Logger::E("ServiceManager::AddRemoteService",
                                       "CzmqRecvMsg error, rc: %d, ECode: 0x%X",
                                       rc, eventCode);
        zmq_msg_close(&msg);
        return E_REMOTE_EXCEPTION;
    }

    ECode ecAdd = *(ECode *)zmq_msg_data(&msg);
    zmq_msg_close(&msg);

    return ecAdd;
}

#else

ECode ServiceManager::AddRemoteService(
    /* [in] */ const String& thisServerName,
    /* [in] */ const String& thatServerName,
    /* [in] */ const String& name,
    /* [in] */ IInterface* object)
{
    return NOERROR;
}
#endif

ECode ServiceManager::GetService(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (name.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    object = nullptr;

    ECode ec = NOERROR;
    DBusError err;
    DBusConnection* conn = nullptr;
    DBusMessage* msg = nullptr;
    DBusMessage* reply = nullptr;
    DBusMessageIter args, subArg;
    const char* str = nullptr;

    dbus_error_init(&err);

    conn = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        Logger_E("ServiceManager::GetService",
                 "Connect to bus daemon failed, error is \"%s\".", err.message);
        ec = E_RUNTIME_EXCEPTION;
        goto Exit;
    }

    msg = dbus_message_new_method_call(DBUS_NAME, OBJECT_PATH, INTERFACE_PATH,
                                                                  "GetService");
    if (nullptr == msg) {
        Logger_E("ServiceManager::GetService", "Fail to create dbus message.");
        ec = E_RUNTIME_EXCEPTION;
        goto Exit;
    }

    dbus_message_iter_init_append(msg, &args);
    str = name.string();
    dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &str);

    reply = dbus_connection_send_with_reply_and_block(conn, msg,
                                    ComoConfig::DBUS_METHOD_CALL_TIMEOUT, &err);
    if (dbus_error_is_set(&err)) {
        Logger_E("ServiceManager::GetService",
                          "Fail to send message, error is \"%s\"", err.message);
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    if (! dbus_message_iter_init(reply, &args)) {
        Logger_E("ServiceManager::GetService", "Reply has no results.");
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    if (DBUS_TYPE_INT32 != dbus_message_iter_get_arg_type(&args)) {
        Logger_E("ServiceManager::GetService", "The first result is not Integer.");
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    dbus_message_iter_get_basic(&args, &ec);

    if (SUCCEEDED(ec)) {
        if (! dbus_message_iter_next(&args)) {
            Logger_E("ServiceManager::GetService", "Reply has no out arguments.");
            ec = E_REMOTE_EXCEPTION;
            goto Exit;
        }
        if (DBUS_TYPE_ARRAY != dbus_message_iter_get_arg_type(&args)) {
            Logger_E("ServiceManager::GetService", "Reply arguments is not array.");
            ec = E_REMOTE_EXCEPTION;
            goto Exit;
        }

        void* replyData = nullptr;
        Integer replySize;
        dbus_message_iter_recurse(&args, &subArg);
        dbus_message_iter_get_fixed_array(&subArg, &replyData, &replySize);
        if (replyData != nullptr) {
            AutoPtr<IParcel> parcel;
            ec = CoCreateParcel(RPCType::Local, parcel);
            if (FAILED(ec)) {
                Logger_E("ServiceManager::GetService",
                                    "CoCreateParcel failed with ec = 0x%X", ec);
                goto Exit;
            }

            parcel->SetData(reinterpret_cast<HANDLE>(replyData), replySize);

            AutoPtr<IInterfacePack> ipack;
            ec = CoCreateInterfacePack(RPCType::Local, ipack);
            if (SUCCEEDED(ec)) {
                ec = IParcelable::Probe(ipack)->ReadFromParcel(parcel);
                if (FAILED(ec)) {
                    Logger_E("ServiceManager::GetService",
                                    "ReadFromParcel failed with ec = 0x%X", ec);
                }

                String str = nullptr;
                ec = ipack->GetServerName(str);
                ipack->SetProxyInfo(0);
                if ((nullptr == str) || str.IsEmpty()) {
                    ec = CoUnmarshalInterface(ipack, RPCType::Local, object);
                }
                else {
                    ec = CoUnmarshalInterface(ipack, RPCType::Remote, object);
                }

                if (FAILED(ec)) {
                    Logger_E("ServiceManager::GetService",
                              "CoUnmarshalInterface failed with ec = 0x%X", ec);
                }
            }
            else {
                Logger_E("ServiceManager::GetService",
                             "CoCreateInterfacePack failed with ec = 0x%X", ec);
            }
        }
    }
    else {
        Logger_E("ServiceManager::GetService", "Remote call failed with ec = 0x%X", ec);
    }

Exit:
    if (msg != nullptr) {
        dbus_message_unref(msg);
    }
    if (reply != nullptr) {
        dbus_message_unref(reply);
    }
    if (conn != nullptr) {
        dbus_connection_close(conn);
        dbus_connection_unref(conn);
    }

    dbus_error_free(&err);

    return ec;
}

ECode ServiceManager::RemoveService(
    /* [in] */ const String& name)
{
    if (name.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode ec = NOERROR;
    DBusError err;
    DBusConnection* conn = nullptr;
    DBusMessage* msg = nullptr;
    DBusMessage* reply = nullptr;
    DBusMessageIter args;
    const char* str = nullptr;

    dbus_error_init(&err);

    conn = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err)) {
        Logger_E("ServiceManager::RemoveService",
                 "Connect to bus daemon failed, error is \"%s\".", err.message);
        ec = E_RUNTIME_EXCEPTION;
        goto Exit;
    }

    msg = dbus_message_new_method_call(DBUS_NAME, OBJECT_PATH, INTERFACE_PATH,
                                                                "RemoveService");
    if (nullptr == msg) {
        Logger_E("ServiceManager::RemoveService", "Fail to create dbus message.");
        ec = E_RUNTIME_EXCEPTION;
        goto Exit;
    }

    dbus_message_iter_init_append(msg, &args);
    str = name.string();
    dbus_message_iter_append_basic(&args, DBUS_TYPE_STRING, &str);

    reply = dbus_connection_send_with_reply_and_block(conn, msg,
                                    ComoConfig::DBUS_METHOD_CALL_TIMEOUT, &err);
    if (dbus_error_is_set(&err)) {
        Logger_E("ServiceManager::RemoveService",
                          "Fail to send message, error is \"%s\"", err.message);
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    if (! dbus_message_iter_init(reply, &args)) {
        Logger_E("ServiceManager", "Reply has no results.");
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    if (DBUS_TYPE_INT32 != dbus_message_iter_get_arg_type(&args)) {
        Logger_E("ServiceManager::RemoveService",
                                            "The first result is not Integer.");
        ec = E_REMOTE_EXCEPTION;
        goto Exit;
    }

    dbus_message_iter_get_basic(&args, &ec);

    if (FAILED(ec)) {
        Logger_E("ServiceManager::RemoveService",
                                       "Remote call failed with ec = 0x%X", ec);
    }
    else {
        std::lock_guard<std::mutex> lock(mLocalServicesLock);
        for (auto it = mLocalServices.begin();  it != mLocalServices.end();  it++) {
            if (*it == name) {
                mLocalServices.erase(it);
                break;
            }
        }
    }

Exit:
    if (msg != nullptr) {
        dbus_message_unref(msg);
    }
    if (reply != nullptr) {
        dbus_message_unref(reply);
    }
    if (conn != nullptr) {
        dbus_connection_close(conn);
        dbus_connection_unref(conn);
    }

    dbus_error_free(&err);

    return ec;
}

#ifdef RPC_OVER_ZeroMQ_SUPPORT

ECode ServiceManager::RemoveRemoteService(
    /* [in] */ const String& snServiceManager,
    /* [in] */ const String& name)
{
    if (name.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Logger_D("ServiceManager::RemoveRemoteService",
                                         "snServiceManager: %s  name: %s",
                                         snServiceManager.string(), name.string());

    if ((nullptr == snServiceManager) || snServiceManager.IsEmpty()) {
        return RemoveService(name);
    }

    /**
     * tell ServiceManager to add service
     */
    std::map<std::string, ServerNodeInfo*>::iterator iter =
            ComoConfig::ServerNameEndpointMap.find(std::string(snServiceManager.string()));
    std::string strServerEndpoint;
    void *socket;

    bool found;
    if (iter != ComoConfig::ServerNameEndpointMap.end()) {
        strServerEndpoint = iter->second->endpoint;
        found = true;
    }
    else {
        found = false;
        strServerEndpoint = "";
        Logger::E("ServiceManager::RemoveRemoteService",
                        "Unregistered ServerName: %s", snServiceManager.string());
    }

    /**
     * Everything from here to the reply is one request/reply exchange on the
     * socket of this endpoint, which every caller of it shares, see
     * ZmqTransactionLock.
     */
    ZmqTransactionLock transaction(strServerEndpoint);
    if (found && (nullptr != iter->second->socket)) {
        socket = iter->second->socket;
    }
    else {
        socket = CZMQUtils::CzmqGetSocket(nullptr,
                                            strServerEndpoint.c_str(), ZMQ_REQ);
    }

    if (nullptr == socket) {
        Logger::E("ServiceManager::RemoveRemoteService",
                        "socket is nullptr, ServerManager:%s ServerEndpoint:%s",
                        snServiceManager.string(), strServerEndpoint.c_str());
        return E_REMOTE_EXCEPTION;
    }

    Logger::D("ServiceManager::RemoveRemoteService",
              "Try to CzmqSendBuf to endpoint %s", strServerEndpoint.c_str());
    const char *str = name.string();
    Integer rc = CZMQUtils::CzmqSendBuf(reinterpret_cast<HANDLE>(nullptr),
                                      ZmqFunCode::RemoveService,
                                      socket, (const void *)str, strlen(str)+1);
    if (rc <= 0) {
        Logger::E("ServiceManager::RemoveRemoteService",
                                               "CzmqSendBuf error, rc: %d", rc);
        return E_REMOTE_EXCEPTION;
    }

    HANDLE hChannel;
    Integer eventCode;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, eventCode, socket, msg, 0);
    if (rc <= 0) {
        Logger::E("ServiceManager::RemoveRemoteService",
                                       "CzmqRecvMsg error, rc: %d, ECode: 0x%X",
                                       rc, eventCode);
        return E_REMOTE_EXCEPTION;
    }

    if ((ZmqFunCode::AnswerECode != eventCode) ||
                                        (zmq_msg_size(&msg) != sizeof(ECode))) {
        Logger::E("ServiceManager::RemoveRemoteService",
                                       "CzmqRecvMsg error, rc: %d, ECode: 0x%X",
                                       rc, eventCode);
        zmq_msg_close(&msg);
        return E_REMOTE_EXCEPTION;
    }

    /**
     * What the reply says is not what this call answers: the service is off
     * the registry either way once the registry has answered, which is what
     * the caller asked for.
     */
    zmq_msg_close(&msg);

    return NOERROR;
}

ECode ServiceManager::GetRemoteService(
    /* [in] */ const String& snServiceManager,
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (name.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Logger_D("ServiceManager::GetRemoteService",
                                         "snServiceManager: %s  name: %s",
                                         snServiceManager.string(), name.string());

    if ((nullptr == snServiceManager) || snServiceManager.IsEmpty()) {
        return RemoveService(name);
    }

    /**
     * tell ServiceManager to add service
     */
    std::map<std::string, ServerNodeInfo*>::iterator iter =
            ComoConfig::ServerNameEndpointMap.find(std::string(snServiceManager.string()));
    std::string strServerEndpoint;
    void *socket;

    bool found;
    if (iter != ComoConfig::ServerNameEndpointMap.end()) {
        strServerEndpoint = iter->second->endpoint;
        found = true;
    }
    else {
        found = false;
        strServerEndpoint = "";
        Logger::E("ServiceManager::GetRemoteService",
                        "Unregistered ServerName: %s", snServiceManager.string());
    }

    /**
     * Everything from here to the reply is one request/reply exchange on the
     * socket of this endpoint, which every caller of it shares, see
     * ZmqTransactionLock.
     */
    ZmqTransactionLock transaction(strServerEndpoint);
    if (found && (nullptr != iter->second->socket)) {
        socket = iter->second->socket;
    }
    else {
        socket = CZMQUtils::CzmqGetSocket(nullptr,
                                            strServerEndpoint.c_str(), ZMQ_REQ);
    }

    if (nullptr == socket) {
        Logger::E("ServiceManager::GetRemoteService",
                        "socket is nullptr, ServerManager:%s ServerEndpoint:%s",
                        snServiceManager.string(), strServerEndpoint.c_str());
        return E_REMOTE_EXCEPTION;
    }

    Logger::D("ServiceManager::GetRemoteService",
              "Try to CzmqSendBuf to endpoint %s", strServerEndpoint.c_str());

    const char *str = name.string();
    Integer rc = CZMQUtils::CzmqSendBuf(reinterpret_cast<HANDLE>(nullptr),
                                      ZmqFunCode::GetService,
                                      socket, (const void *)str, strlen(str)+1);
    if (rc <= 0) {
        Logger::E("ServiceManager::GetRemoteService",
                                               "CzmqSendBuf error, rc: %d", rc);
        return E_REMOTE_EXCEPTION;
    }

    HANDLE hChannel;
    Integer eventCode;
    zmq_msg_t msg;
    rc = CZMQUtils::CzmqRecvMsg(hChannel, eventCode, socket, msg, 0);
    if ((rc <= 0) || FAILED(eventCode)) {
        Logger::E("ServiceManager::GetRemoteService",
                                       "CzmqRecvMsg error, rc: %d, ECode: 0x%X",
                                       rc, eventCode);
        zmq_msg_close(&msg);
        return eventCode;
    }

    void *replyData = zmq_msg_data(&msg);
    size_t replySize = zmq_msg_size(&msg);
    ECode ec;

    if (replyData != nullptr) {
        AutoPtr<IParcel> parcel;
        ec = CoCreateParcel(RPCType::Remote, parcel);
        if (FAILED(ec)) {
            Logger_E("ServiceManager::GetRemoteService",
                                    "CoCreateParcel failed with ec = 0x%X", ec);
            zmq_msg_close(&msg);
            return ec;
        }

        parcel->SetData(reinterpret_cast<HANDLE>(replyData), replySize);
        /**
         * SetData() copies what it is given, so nothing below reads the
         * message any more. A message that is not closed stays allocated.
         */
        zmq_msg_close(&msg);

        AutoPtr<IInterfacePack> ipack;
        ec = CoCreateInterfacePack(RPCType::Remote, ipack);
        if (SUCCEEDED(ec)) {
            ec = IParcelable::Probe(ipack)->ReadFromParcel(parcel);
            if (FAILED(ec)) {
                Logger_E("ServiceManager::GetRemoteService",
                                    "ReadFromParcel failed with ec = 0x%X", ec);
                return ec;
            }

            String str;
            ec = ipack->GetServerName(str);
            ipack->SetProxyInfo(0);
            if (str.IsEmpty()) {
                ec = CoUnmarshalInterface(ipack, RPCType::Local, object);
            }
            else {
                ec = CoUnmarshalInterface(ipack, RPCType::Remote, object);
            }

            if (FAILED(ec)) {
                Logger_E("ServiceManager::GetRemoteService",
                              "CoUnmarshalInterface failed with ec = 0x%X", ec);
                return ec;
            }
        }
        else {
            Logger_E("ServiceManager::GetRemoteService",
                             "CoCreateInterfacePack failed with ec = 0x%X", ec);
            return ec;
        }
    }
    else {
        Logger_E("ServiceManager::GetRemoteService", "Bad reply data");
        zmq_msg_close(&msg);
        return ZMQ_BAD_REPLY_DATA;
    }

    return ec;
}

#else

ECode ServiceManager::RemoveRemoteService(
    /* [in] */ const String& snServiceManager,
    /* [in] */ const String& name)
{
    return NOERROR;
}

ECode ServiceManager::GetRemoteService(
    /* [in] */ const String& snServiceManager,
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IInterface>& object)
{
    return NOERROR;
}

#endif

ECode ServiceManager::WaitForRuntimeToEnd()
{
    if (ComoContext::gThreadsWorkingNum <= 0) {
        return E_RUNTIME_EXCEPTION;
    }

    for (int i = 0;  i < ComoContext::gThreadsWorkingNum;  i++) {
        void *retval;
        pthread_join(ComoContext::gThreadsWorking[i], &retval);
    }

    return NOERROR;
}

ECode ServiceManager::Shutdown()
{
    // Take the services of this process off the remote registry while the
    // runtime can still talk to it: CoStopAll() below closes the dbus side of
    // the runtime, after which the registry can no longer be reached.
    std::vector<String> names;
    {
        std::lock_guard<std::mutex> lock(mLocalServicesLock);
        names.swap(mLocalServices);
    }

    ECode ec = NOERROR;
    Logger_D("ServiceManager::Shutdown", "%zu service(s) to deregister",
                                                                  names.size());
    for (String& name : names) {
        ECode ecRemove = RemoveService(name);
        if (FAILED(ecRemove)) {
            Logger_E("ServiceManager::Shutdown",
                     "RemoveService \"%s\" failed with ec = 0x%X",
                                                 name.string(), ecRemove);
            ec = ecRemove;
        }
    }

    ECode ecStop = como::CoStopAll();
    return FAILED(ec) ? ec : ecStop;
}

} // namespace jing
