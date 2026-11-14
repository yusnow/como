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

#include <unistd.h>
#include <pthread.h>
#include "comolog.h"
#include "ComoConfig.h"
#include "CZMQUtils.h"
#include "ServiceManager.h"
#include "RpcOverZeroMQ.h"

namespace jing {

void *threadFunc(void *threadData);
static void *socket = nullptr;

int RpcOverZeroMQ::startTPZA_Executor()
{
    Logger::D("ServiceManager", "starting daemon for RPC over ZeroMQ...");

    // prepare ComoConfig
    std::string ret = ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                       ServiceManager::options->GetLocalhost());
    if (std::string("localhost") != ret) {
        Logger::E("startTPZA_Executor", "Failed to AddZeroMQEndpoint\n");
        return -1;
    }

    ret = ComoConfig::AddZeroMQEndpoint(std::string("ServiceManager"),
                                  ServiceManager::options->GetServiceManager());
    if (std::string("ServiceManager") != ret) {
        Logger::E("startTPZA_Executor", "Failed to AddZeroMQEndpoint\n");
        return -2;
    }

    // end of prepare ComoConfig

    std::string strep = ComoConfig::GetZeroMQEndpoint("ServiceManager");

    socket = CZMQUtils::CzmqGetSocket(nullptr, strep.c_str(), ZMQ_REP);
    if (nullptr == socket) {
        Logger::E("startTPZA_Executor",
                  "CzmqGetSocket error, Server: 'ServiceManager', Endpoint: %s",
                  strep.c_str());
        return -3;
    }

    Logger::D("startTPZA_Executor", "Server: 'ServiceManager', Endpoint: %s",
                                                                 strep.c_str());
    pthread_attr_t threadAddr;
    pthread_attr_init(&threadAddr);
    pthread_attr_setdetachstate(&threadAddr, PTHREAD_CREATE_DETACHED);
    pthread_t pthread_id;
    if (pthread_create(&pthread_id, nullptr, threadFunc, nullptr) != 0) {
        Logger::E("ThreadPoolZmqActor", "pthread_create() error");
        return -4;
    }

    return 0;
}

void *RpcOverZeroMQ::threadFunc(void *threadData)
{
    ECode ec;
    Integer rc;
    HANDLE hChannel;
    Integer eventCode;
    zmq_msg_t msg;

    while (true) {
        ec = NOERROR;

        rc = CZMQUtils::CzmqRecvMsg(hChannel, eventCode, socket, msg, 0);
        if (rc > 0) {
            ec = HandleMessage(hChannel, eventCode, socket, msg);
        }
        else {
            // The receive itself failed. EAGAIN is a benign timeout; everything
            // else (EFSM, ETERM, ...) is a socket-state error that sleep(60)
            // will not recover from -- the recv would just keep failing once
            // a minute forever. Back off briefly and loop so that whatever
            // produced the bad state has a chance to clear, instead of
            // starving every ZMQ service that tries to register or look up
            // through this socket in the meantime.
            const int zmqErrno = (rc < -2) ? -(rc + 2) : 0;
            if (zmqErrno == EAGAIN) {
                /**
                 * Nothing was offered on the endpoint within ZMQ_RCV_TIMEOUT.
                 * That is the normal state of an idle service, not a fault,
                 * so go round again without saying anything: an error line
                 * here would be written once per timeout forever.
                 */
                continue;
            }
            Logger::E("RpcOverZeroMQ::threadFunc",
                      "CZMQUtils::CzmqRecvMsg failed: %d, errno=%d (%s)",
                      rc, zmqErrno,
                      (zmqErrno != 0) ? zmq_strerror(zmqErrno) : "n/a");
            if (zmqErrno == EFSM) {
                // The REP socket has dropped into a state (mid-request,
                // mid-reply, etc.) from which the only recovery is to close
                // and rebuild it. CzmqCloseSocketByName drops the cached
                // entry on the same endpoint so a follow-up CzmqGetSocket
                // creates a fresh REP socket bound on the same endpoint.
                // Note: CzmqCloseSocketByName also calls zmq_disconnect()
                // on the cached entry, which fails on a REP socket (bind,
                // not connect) but the entry is deleted regardless, so
                // its return value cannot be used as the success check.
                std::string strep = ComoConfig::GetZeroMQEndpoint("ServiceManager");
                Logger::E("RpcOverZeroMQ::threadFunc",
                          "REP socket entered EFSM, recreating on %s",
                          strep.c_str());
                (void)CZMQUtils::CzmqCloseSocketByName(strep.c_str());
                void *newSocket = CZMQUtils::CzmqGetSocket(nullptr,
                                                  strep.c_str(), ZMQ_REP);
                if (nullptr == newSocket) {
                    Logger::E("RpcOverZeroMQ::threadFunc",
                              "Failed to recreate REP socket on %s,"
                              " exiting thread", strep.c_str());
                    return reinterpret_cast<void*>(E_ZMQ_FUN_CODE_ERROR);
                }
                socket = newSocket;
                Logger::D("RpcOverZeroMQ::threadFunc",
                          "REP socket recreated on %s", strep.c_str());
            }
            usleep(1000 * 100);         // 100 ms; retry quickly
        }

        // In the service program, the complete recv() and send() must appear in
        // pairs. Similarly, in the client program, after send(), there should
        // also be recv(). This rule is guaranteed by HandleMessage()

        if (FAILED(ec)) {
            Logger::E("RpcOverZeroMQ::threadFunc", "ECode: 0x%X", ec);
            usleep(200);
        }
    }

    return reinterpret_cast<void*>(ec);
}

ECode RpcOverZeroMQ::HandleMessage(HANDLE hChannel, Integer eventCode,
                                                   void *socket, zmq_msg_t& msg)
{
    ECode ec = NOERROR;
    Integer rc;
    void *data = zmq_msg_data(&msg);
    size_t size = zmq_msg_size(&msg);

    switch (eventCode) {
        case ZmqFunCode::AddService: {      // 0x0201
            AutoPtr<IParcel> parcel;
            ServiceManager::InterfacePack ipack;

            CoCreateParcel(RPCType::Remote, parcel);
            parcel->SetData(reinterpret_cast<HANDLE>(data), size);

            // Keep the same order with InterfacePack::WriteToParcel() in
            // como/runtime/rpc/ZeroMQ/InterfacePack.cpp
            parcel->ReadCoclassID(ipack.mCid);
            parcel->ReadInterfaceID(ipack.mIid);
            parcel->ReadBoolean(ipack.mIsParcelable);
            parcel->ReadLong(ipack.mServerObjectId);

            //@ `ZeroMQ_ServiceNameAndEndpoint`
            String serverName, name;
            parcel->ReadString(serverName);
            Integer pos = serverName.IndexOf('\n', 0);
            if (pos < 0) {
                Logger::E("RpcOverZeroMQ::HandleMessage",
                                  "AddService, bad serverName: %s", serverName.string());
                goto HandleMessage_Exit_AddService;
            }
            name = serverName.Substring(0, pos);

            Logger::D("RpcOverZeroMQ::HandleMessage",
                                         "AddService: %s", serverName.string());

            // 4096, any big number, the max length of serverName
            // String::GetLength() cost time
            ipack.mServerName = serverName.Substring(pos+1, 4096);

            Logger::D("RpcOverZeroMQ::HandleMessage",
                                     "AddService: %s, serverName: %s",
                                     name.string(), ipack.mServerName.string());
            ec = ServiceManager::GetInstance()->AddService(name, ipack);

        HandleMessage_Exit_AddService:
            rc = CZMQUtils::CzmqSendBuf(reinterpret_cast<HANDLE>(nullptr),
                                         ZmqFunCode::AnswerECode,
                                         socket, (const void *)&ec, sizeof(ec));
            if (rc <= 0) {
                usleep(100);
            }

            zmq_msg_close(&msg);
            break;
        }
        case ZmqFunCode::GetService: {      // 0x0202
            Logger::D("RpcOverZeroMQ::HandleMessage",
                                                 "GetService: %s", (char*)data);

            ServiceManager::InterfacePack* ipack = nullptr;
            HANDLE resData = reinterpret_cast<HANDLE>("");
            Long resSize = 1;
            AutoPtr<IParcel> parcel;

            ec = ServiceManager::GetInstance()->GetService((char*)data, &ipack);

            if (FAILED(ec)) {
                Logger::E("RpcOverZeroMQ::HandleMessage",
                           "ServiceManager::GetService error, %s", (char*)data);
                goto HandleMessage_Exit_GetService;
            }

            if (nullptr != ipack) {
                if (! ipack->mServerName.IsEmpty()) {
                    // Keep the same order with InterfacePack::ReadFromParcel() in
                    // como/runtime/rpc/ZeroMQ/InterfacePack.cpp
                    ec = CoCreateParcel(RPCType::Remote, parcel);
                    if (FAILED(ec)) {
                        goto HandleMessage_Exit_GetService;
                    }

                    /**
                     * Every one of these is asked whether it happened: they
                     * write into the same bytes that are sent back, and one
                     * that did not happen leaves a caller reading the rest as
                     * if it had moved up in its place - a coclass id made of
                     * what the interface id should have been.
                     */
                    ec = parcel->WriteCoclassID(ipack->mCid);
                    if (SUCCEEDED(ec)) {
                        ec = parcel->WriteInterfaceID(ipack->mIid);
                    }
                    if (SUCCEEDED(ec)) {
                        ec = parcel->WriteBoolean(ipack->mIsParcelable);
                    }
                    if (SUCCEEDED(ec)) {
                        ec = parcel->WriteLong(ipack->mServerObjectId);
                    }
                    if (SUCCEEDED(ec)) {
                        ec = parcel->WriteString(ipack->mServerName);
                    }
                    if (FAILED(ec)) {
                        Logger::E("RpcOverZeroMQ::HandleMessage",
                                  "The pack could not be put together,"
                                                    " ec is 0x%X", ec);
                        goto HandleMessage_Exit_GetService;
                    }

                    ec = parcel->GetData(resData);
                    if (SUCCEEDED(ec)) {
                        ec = parcel->GetDataSize(resSize);
                    }
                    if (FAILED(ec)) {
                        Logger::E("RpcOverZeroMQ::HandleMessage",
                                  "The pack could not be asked for,"
                                                    " ec is 0x%X", ec);
                        goto HandleMessage_Exit_GetService;
                    }
                }
            }

        HandleMessage_Exit_GetService:
            rc = CZMQUtils::CzmqSendBuf(reinterpret_cast<HANDLE>(nullptr),
                                        ec,
                                        socket, (const void *)resData, resSize);
            if (rc <= 0) {
                usleep(100);
            }

            break;
        }
        case ZmqFunCode::RemoveService: {   // 0x0203
            // Get the unique ID of the service and clean up other management
            // data related to it
            ServiceManager::InterfacePack* ipack = nullptr;
            ec = ServiceManager::GetInstance()->GetService((char*)data, &ipack);
            if (FAILED(ec)) {
                Logger::E("RpcOverZeroMQ::HandleMessage",
                        "ServiceManager::RemoveService error, %s", (char*)data);
                goto HandleMessage_Exit_RemoveService;
            }

            if (nullptr != ipack) {
                if (! ipack->mServerName.IsEmpty()) {
                    Logger::D("RpcOverZeroMQ::HandleMessage",
                              "ServerObjectId: 0x%llX", ipack->mServerObjectId);
                    //TODO
                    // Delete the worker corresponding to the service
                    if (FAILED(ec)) {
                        Logger::E("RpcOverZeroMQ::HandleMessage",
                                "CleanWorkerByChannelHandle error, ECode: 0x%X",
                                ec);
                        goto HandleMessage_Exit_RemoveService;
                    }
                }
            }

            ec = ServiceManager::GetInstance()->RemoveService((char*)data);

        HandleMessage_Exit_RemoveService:
            rc = CZMQUtils::CzmqSendBuf(reinterpret_cast<HANDLE>(nullptr),
                                         ZmqFunCode::AnswerECode,
                                         socket, (const void *)&ec, sizeof(ec));
            if (rc <= 0)
                usleep(100);

            break;
        }
        default:
            ec = E_ZMQ_FUN_CODE_ERROR;
            rc = CZMQUtils::CzmqSendBuf(reinterpret_cast<HANDLE>(nullptr),
                                         ZmqFunCode::AnswerECode,
                                         socket, (const void *)&ec, sizeof(ec));
            if (rc <= 0) {
                usleep(100);
            }

            Logger::E("RpcOverZeroMQ", "HandleMessage() unknown eventCode");
    }

    return NOERROR;
}

} // namespace jing
