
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

/**
 * Whether a coclass is watched is said by the coclass itself: a constant named
 * monitor in the .cdl, which the runtime asks about when it makes a stub or a
 * proxy of it. What that gives is the same thing a command gives - the calls are
 * written down - only nobody has to send anything for it, and the coclass is
 * the one that asks.
 *
 * Nothing else in the tree can be asked about it: no .cdl of the project
 * declares such a constant, so this is asked here, of two coclasses that differ
 * in that one thing and in nothing else (componentMonitorZMQ). What is asserted
 * is what the calls leave behind, which is the same question the command is
 * asked about, and the one that says nothing is the control: a call of it is
 * made in the same way, and nothing comes of it.
 */

#include "RPCTestUnitMonitor.h"
#include <comoapi.h>
#include <comosp.h>
#include <ServiceManager.h>
#include <gtest/gtest.h>
#include "ComoConfig.h"
#include "RuntimeMonitor.h"
#include <stdio.h>
#include <unistd.h>

using como::test::rpc::IServiceMonitor;
using jing::ServiceManager;

static AutoPtr<IServiceMonitor> WATCHED;
static AutoPtr<IServiceMonitor> QUIET;

namespace {

/**
 * One command of the monitor, handed to the service through the same door
 * every command goes in by.
 */
ECode SayToTheService(
    /* [in] */ IProxy* proxy,
    /* [in] */ RTM_CommandType command,
    /* [out] */ Array<Byte>& response)
{
    Array<Byte> request;
    ECode ec = RuntimeMonitor::GenRtmCommand(command, 0, (const char*)"",
                                             request);
    if (FAILED(ec)) {
        return ec;
    }
    return proxy->MonitorRuntime(request, response);
}

/**
 * What is waiting in one of the queues, taken out one at a time and counted:
 * a queue is only empty when nothing more comes out of it.
 */
Integer TakeWhatIsWaiting(
    /* [in] */ IProxy* proxy,
    /* [in] */ RTM_CommandType command)
{
    Integer taken = 0;
    while (taken < 200) {
        Array<Byte> response;
        ECode ec = SayToTheService(proxy, command, response);
        if (FAILED(ec)) {
            break;
        }
        if (nullptr == response.GetPayload()) {
            break;
        }
        taken++;
    }
    return taken;
}

/**
 * A call of the service, made only so that there is a call to be written down.
 */
ECode MakeACall(
    /* [in] */ IServiceMonitor* service)
{
    Integer result = 0;
    ECode ec = service->TestMethod1(7, result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(13, result);
    return ec;
}

/**
 * What is waiting, asked until it comes: a call is written down as it is
 * served, and not before.
 */
Integer WaitForOneRecord(
    /* [in] */ IProxy* proxy,
    /* [in] */ RTM_CommandType command)
{
    Integer taken = 0;
    for (Integer i = 0;  i < 60;  i++) {
        taken += TakeWhatIsWaiting(proxy, command);
        if (taken > 0) {
            break;
        }
        usleep(50000);
    }
    return taken;
}

} // namespace

TEST(MonitorByCoclass, TestGetTheService)
{
    AutoPtr<IInterface> obj;
    ServiceManager::GetInstance()->GetRemoteService("ServiceManager",
                                            "rpcserviceMonitorZMQ", obj);
    WATCHED = IServiceMonitor::Probe(obj);

    obj = nullptr;
    ServiceManager::GetInstance()->GetRemoteService("ServiceManager",
                                            "rpcserviceQuietZMQ", obj);
    QUIET = IServiceMonitor::Probe(obj);

    EXPECT_TRUE(WATCHED != nullptr);
    EXPECT_TRUE(QUIET != nullptr);
}

/**
 * What the calls of this process leave behind in its own queue: the proxy of a
 * coclass that says it is to be watched writes them down, and the one of a
 * coclass that says nothing writes nothing.
 *
 * Nothing is sent to turn the watching on, and nothing is sent before the call
 * either - which is the whole point: what is asked is whether the coclass
 * itself is enough.
 */
TEST(MonitorByCoclass, WhatTheCallsOfThisProcessLeaveBehind)
{
    ASSERT_TRUE(WATCHED != nullptr);
    ASSERT_TRUE(QUIET != nullptr);
    IProxy* proxy = IProxy::Probe(WATCHED);
    ASSERT_TRUE(proxy != nullptr);

    ASSERT_EQ(NOERROR, MakeACall(WATCHED));
    EXPECT_LT(0, WaitForOneRecord(proxy,
                        RTM_CommandType::CMD_Client_InvokeMethod))
            << "a call of a coclass that declares monitor was made, and nothing"
               " was written down for it";

    /**
     * And the other one, in the same way, after what is left over is taken out.
     */
    TakeWhatIsWaiting(proxy, RTM_CommandType::CMD_Client_InvokeMethod);
    ASSERT_EQ(NOERROR, MakeACall(QUIET));
    usleep(200000);
    EXPECT_EQ(0, TakeWhatIsWaiting(proxy,
                        RTM_CommandType::CMD_Client_InvokeMethod))
            << "the coclass declares no monitor, yet its calls were written"
               " down";
}

/**
 * The same question of the service: its stub of the coclass that declares
 * monitor writes the calls down, and the one of the other writes nothing. What
 * is asked of it is the queue of the service, over the same channel the calls
 * themselves go in by.
 */
TEST(MonitorByCoclass, WhatTheCallsLeaveBehindInTheService)
{
    ASSERT_TRUE(WATCHED != nullptr);
    ASSERT_TRUE(QUIET != nullptr);
    IProxy* proxy = IProxy::Probe(WATCHED);
    ASSERT_TRUE(proxy != nullptr);

    ASSERT_EQ(NOERROR, MakeACall(WATCHED));
    EXPECT_LT(0, WaitForOneRecord(proxy,
                        RTM_CommandType::CMD_Server_InvokeMethod))
            << "a call of a coclass that declares monitor was served, and the"
               " service wrote nothing down for it";

    TakeWhatIsWaiting(proxy, RTM_CommandType::CMD_Server_InvokeMethod);
    ASSERT_EQ(NOERROR, MakeACall(QUIET));
    usleep(200000);
    EXPECT_EQ(0, TakeWhatIsWaiting(proxy,
                        RTM_CommandType::CMD_Server_InvokeMethod))
            << "the coclass declares no monitor, yet the service wrote its"
               " calls down";
}

int main(int argc, char **argv)
{
    std::string ret = ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                            std::string("tcp://127.0.0.1:8085"));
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

    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
