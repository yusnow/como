
//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#include "RPCTestUnitMonitor.h"
#include <comoapi.h>
#include <comosp.h>
#include <ServiceManager.h>
#include <cstdio>
#include <unistd.h>
#include "ComoConfig.h"
#include "comorpc.h"
#include "CZMQUtils.h"

using como::test::rpc::CServiceMonitor;
using como::test::rpc::CServiceQuiet;
using como::test::rpc::IServiceMonitor;
using como::test::rpc::IID_IServiceMonitor;
using jing::ServiceManager;

/**
 * Two services under two names, out of two coclasses that differ in one thing
 * only: CServiceMonitor declares a constant named monitor and CServiceQuiet
 * does not. A client that calls one and then the other is asking whether it is
 * the constant that has the calls written down, and it needs both of them up
 * at once to ask it.
 *
 * Both are put up from the same endpoint, and the same object of each is what
 * every client of that name gets: what is being asked about is the coclass, not
 * who is calling.
 */
int main(int argv, char** argc)
{
    AutoPtr<IServiceMonitor> watched;
    AutoPtr<IServiceMonitor> quiet;

    std::string ret = ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                            std::string("tcp://127.0.0.1:8083"));
    if (std::string("localhost") != ret) {
        printf("Failed to AddZeroMQEndpoint\n");
    }

    ret = ComoConfig::AddZeroMQEndpoint(std::string("Service1"),
                                            std::string("tcp://127.0.0.1:8082"));
    if (std::string("Service1") != ret) {
        printf("Failed to AddZeroMQEndpoint\n");
    }

    ret = ComoConfig::AddZeroMQEndpoint(std::string("ServiceManager"),
                                            std::string("tcp://127.0.0.1:8088"));
    if (std::string("ServiceManager") != ret) {
        printf("Failed to AddZeroMQEndpoint\n");
    }

    std::string name;
    std::string endpoint;

    std::map<std::string, ServerNodeInfo*>::iterator iter =
               ComoConfig::ServerNameEndpointMap.find(std::string("localhost"));
    if (iter != ComoConfig::ServerNameEndpointMap.end()) {
        name = iter->first;
        endpoint = iter->second->endpoint;
    }
    else {
        Logger::E("CZMQChannel", "Hasn't register any servers");
        return 0;
    }

    ECode ec = CServiceMonitor::New(IID_IServiceMonitor,
                                                (IInterface**)&watched);
    if (FAILED(ec)) {
        printf("Failed, CServiceMonitor::New\n");
        return 1;
    }

    ec = CServiceQuiet::New(IID_IServiceMonitor, (IInterface**)&quiet);
    if (FAILED(ec)) {
        printf("Failed, CServiceQuiet::New\n");
        return 1;
    }

    AutoPtr<ServiceManager> instance = ServiceManager::GetInstance();
    instance->AddRemoteService(String("localhost"),
                               String("ServiceManager"),
                               String("rpcserviceMonitorZMQ"), watched);

    instance->AddRemoteService(String("localhost"),
                               String("ServiceManager"),
                               String("rpcserviceQuietZMQ"), quiet);

    printf("RPC serviceMonitorZMQ waiting for calling endpoint: %s\n",
                                                        endpoint.c_str());

    CZMQUtils::CzmqProxy(nullptr, endpoint.c_str(), nullptr);

    if (FAILED(instance->WaitForRuntimeToEnd())) {
        while (true) {
            printf(".");
            sleep(5);
        }
        printf("\n");
    }

    return 0;
}
