//=========================================================================
// Copyright (C) 2022 The C++ Component Model(COMO) Open Source Project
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

#include "RPCTestUnit.h"
#include <comoapi.h>
#include <comosp.h>
#include <ServiceManager.h>
#include <rpcHelpers.h>
#include <gtest/gtest.h>
#include "ComoConfig.h"
#include "RuntimeMonitor.h"
#include <stdio.h>
#include <unistd.h>

using como::test::rpc::CID_CService;
using como::test::rpc::IService;
using como::test::rpc::ITestInterface;
using jing::ServiceManager;
using jing::RpcHelpers;

static AutoPtr<IService> SERVICE;
static Boolean SERVICE_WasAskedFor = false;

/**
 * The service these cases ask their questions of.
 *
 * Which case runs first is not something anybody here gets to say - gtest can
 * shuffle the cases, and it does in the stress run - so a case cannot count on
 * TestGetRPCService having run ahead of it and left the service behind. What
 * is asked for is asked for by whoever needs it, and asked for once.
 */
static Boolean ServiceIsThere()
{
    if (! SERVICE_WasAskedFor) {
        SERVICE_WasAskedFor = true;
        AutoPtr<IInterface> obj;
        ServiceManager::GetInstance()->GetRemoteService(
                                    "ServiceManager", "rpcserviceZMQ", obj);
        SERVICE = IService::Probe(obj);
    }
    return nullptr != SERVICE;
}

/**
 * What a command was answered with, as text to be printed.
 *
 * What comes back out of MonitorRuntime() is an array of bytes, and an array
 * that holds nothing says so with a null payload - which is not text and is
 * not to be handed to %s (see the comment at the one place it used to be).
 * Asked for text, what has nothing to show says so, and says it in words that
 * cannot be mistaken for an answer that was given.
 */
static const char* TextOfTheAnswer(
    /* [in] */ const Array<Byte>& answer)
{
    const Byte* said = answer.GetPayload();
    if (nullptr == said) {
        return "(nothing was answered)";
    }
    return (const char*)said;
}

TEST(ClientMonitor, TestGetRPCService)
{
    AutoPtr<IInterface> obj;
    ServiceManager::GetInstance()->GetRemoteService("ServiceManager", "rpcserviceZMQ", obj);
    SERVICE = IService::Probe(obj);
    ASSERT_TRUE(ServiceIsThere());
}

TEST(ClientMonitor, TestCMD_Client_Activate_InvokeMethod)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    Array<Byte> request;

    ECode ec = RuntimeMonitor::GenRtmCommand(
                           RTM_CommandType::CMD_Client_Activate_InvokeMethod, 0,
                                            (const char *)"", request);
    EXPECT_EQ(NOERROR, ec);

    Array<Byte> response;
    ec = proxy->MonitorRuntime(request, response);
    EXPECT_EQ(NOERROR, ec);
}

TEST(ClientMonitor, TestCMD_Server_Activate_InvokeMethod)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    Array<Byte> request;

    ECode ec = RuntimeMonitor::GenRtmCommand(
                           RTM_CommandType::CMD_Server_Activate_InvokeMethod, 0,
                                            (const char *)"", request);
    EXPECT_EQ(NOERROR, ec);

    Array<Byte> response;
    ec = proxy->MonitorRuntime(request, response);
    EXPECT_EQ(NOERROR, ec);
}

TEST(ClientMonitor, TestCallTestMethod4)
{
    ASSERT_TRUE(ServiceIsThere());
    ECode ec = E_REMOTE_EXCEPTION;
    AutoPtr<ITestInterface> obj;
    ec = SERVICE->TestMethod4(obj);
    EXPECT_EQ(ec, NOERROR);
    EXPECT_TRUE(obj != nullptr);
    EXPECT_TRUE(IProxy::Probe(obj) != nullptr);
}

TEST(ClientMonitor, TestMonitorRuntime)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    RTM_Command *rtmCommand = RuntimeMonitor::GenRtmCommand(
                                        RTM_CommandType::CMD_BY_STRING, 0,
                                        (const char *)"ExportObject=1", nullptr, 0);
    ASSERT_NE(nullptr, rtmCommand);

    Array<Byte> response;
    Array<Byte> request(rtmCommand->length);
    request.CopyRaw((Byte*)rtmCommand, rtmCommand->length);
    free(rtmCommand);

    ECode ec = proxy->MonitorRuntime(request, response);
    /**
     * A call that was not answered is answered with an array that holds
     * nothing, and the payload of that is a null pointer - handing it to %s is
     * a read of nothing at all (glibc is kind enough to say "(null)", which is
     * glibc's kindness and not any promise made here; in the aubsan tree this
     * very line is a SEGV). So whether anything came back is asked first, and
     * only then is what it said printed.
     */
    printf("Monitor Response:\n%s\n", TextOfTheAnswer(response));
    EXPECT_EQ(0, ec);
}

TEST(ClientMonitor, TestCMD_Server_InvokeMethod)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    RTM_Command *rtmCommand = RuntimeMonitor::GenRtmCommand(
                                    RTM_CommandType::CMD_Server_InvokeMethod, 0,
                                                    (const char *)"", nullptr, 0);
    ASSERT_NE(nullptr, rtmCommand);

    Array<Byte> response;
    Array<Byte> request(rtmCommand->length);
    request.Copy((Byte*)rtmCommand, rtmCommand->length);
    free(rtmCommand);

    ECode ec = proxy->MonitorRuntime(request, response);
/*
typedef struct tagRTM_InvokeMethod {
    Long            length;             // total length of this struct
    struct timespec time;
    UUID            coclassID_mUuid;
    UUID            interfaceID_mUuid;
    Long            serverObjectId;
    Integer         methodIndexPlus4;
    Integer         in_out;             // 0: in; 1: out
    Byte            parcel[0];          // from here, Byte *parcel;
} RTM_InvokeMethod;
*/
    RTM_InvokeMethod *rtmInvokeMethod = (RTM_InvokeMethod*)response.GetPayload();
    EXPECT_NE(nullptr, rtmInvokeMethod);

    if (nullptr == rtmInvokeMethod)
        return;

    RTM_InvokeMethod* rtmDeserialized = RuntimeMonitor::DeserializeRtmInvokeMethod(
                                        rtmInvokeMethod, response.GetLength());
    EXPECT_NE(nullptr, rtmDeserialized);

    // what is asked about below is the ComponentID the record was read into
    if (nullptr == rtmDeserialized)
        return;

    String str = DumpUUID(rtmInvokeMethod->coclassID.mUuid);
    printf("    TestCMD_Server_InvokeMethod: RTM_InvokeMethod coclassID_mUuid: %s\n", str.string());

    str = DumpUUID(rtmInvokeMethod->coclassID.mCid->mUuid);
    printf("    TestCMD_Server_InvokeMethod: RTM_InvokeMethod ComponentID mUuid: %s\n", str.string());
    printf("    TestCMD_Server_InvokeMethod: RTM_InvokeMethod ComponentID mUri: %s\n",
                                                            rtmInvokeMethod->coclassID.mCid->mUri);

    String strBuffer;
    RuntimeMonitor::DumpRtmInvokeMethod(rtmInvokeMethod, strBuffer);
    printf("DumpRtmInvokeMethod: %s\n", strBuffer.string());

    EXPECT_EQ(0, ec);
}

TEST(ClientMonitor, TestCMD_Client_InvokeMethod)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    RTM_Command *rtmCommand = RuntimeMonitor::GenRtmCommand(
                                    RTM_CommandType::CMD_Client_InvokeMethod, 0,
                                                        (const char *)"", nullptr, 0);
    ASSERT_NE(nullptr, rtmCommand);

    Array<Byte> response;
    Array<Byte> request(rtmCommand->length);
    request.Copy((Byte*)rtmCommand, rtmCommand->length);
    free(rtmCommand);

    ECode ec = proxy->MonitorRuntime(request, response);

    RTM_InvokeMethod *rtmInvokeMethod = (RTM_InvokeMethod*)response.GetPayload();
    EXPECT_NE(nullptr, rtmInvokeMethod);

    if (nullptr == rtmInvokeMethod)
        return;

    RTM_InvokeMethod* rtmDeserialized = RuntimeMonitor::DeserializeRtmInvokeMethod(
                                        rtmInvokeMethod, response.GetLength());
    EXPECT_NE(nullptr, rtmDeserialized);

    // what is asked about below is the ComponentID the record was read into
    if (nullptr == rtmDeserialized)
        return;

    String str = DumpUUID(rtmInvokeMethod->coclassID.mUuid);
    printf("    TestCMD_Client_InvokeMethod, RTM_InvokeMethod coclassID_mUuid: %s\n", str.string());

    str = DumpUUID(rtmInvokeMethod->coclassID.mCid->mUuid);
    printf("    TestCMD_Client_InvokeMethod, RTM_InvokeMethod ComponentID mUuid: %s\n", str.string());
    printf("    TestCMD_Client_InvokeMethod, RTM_InvokeMethod ComponentID mUri: %s\n",
                                                            rtmInvokeMethod->coclassID.mCid->mUri);

    EXPECT_EQ(0, ec);
}

TEST(ClientMonitor, TestCMD_Server_CpuMemoryStatus)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    RTM_Command *rtmCommand = RuntimeMonitor::GenRtmCommand(
                                    RTM_CommandType::CMD_Server_CpuMemoryStatus, 0,
                                                              (const char *)"", nullptr, 0);
    ASSERT_NE(nullptr, rtmCommand);

    Array<Byte> response;
    Array<Byte> request(rtmCommand->length);
    request.Copy((Byte*)rtmCommand, rtmCommand->length);
    free(rtmCommand);

    ECode ec = proxy->MonitorRuntime(request, response);
/*
typedef struct tagRTM_CpuMemoryStatus {
    Float           cpuUsagePercent;    // CPU usage percentage
    Long            totalAllocdSpace;   // Total allocated space (uordblks)
    Long            totalFreeSpace;     // Total free space (fordblks)
} RTM_CpuMemoryStatus;
*/
    RTM_CpuMemoryStatus *status = (RTM_CpuMemoryStatus*)response.GetPayload();
    EXPECT_NE(nullptr, status);

    if (nullptr == status)
        return;

    printf("cpuUsagePercent: %f\n", status->cpuUsagePercent);
    printf("totalAllocdSpace: %lld\n", status->totalAllocdSpace);
    printf("totalFreeSpace: %lld\n", status->totalFreeSpace);

    EXPECT_EQ(0, ec);
}

TEST(ClientMonitor, TestCMD_Server_Dump_InvokeMethod)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    Array<Byte> request;
    Array<Byte> response;

    ECode ec = RuntimeMonitor::GenRtmCommand(
                                RTM_CommandType::CMD_Server_Dump_InvokeMethod, 0,
                                (const char *)"", request);

    ec = proxy->MonitorRuntime(request, response);
    printf("CMD_Server_Dump_InvokeMethod:\n%s\n", TextOfTheAnswer(response));
    EXPECT_EQ(0, ec);
}

TEST(ClientMonitor, TestCMD_Client_Dump_InvokeMethod)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    Array<Byte> request;
    Array<Byte> response;

    ECode ec = RuntimeMonitor::GenRtmCommand(
                                RTM_CommandType::CMD_Client_Dump_InvokeMethod, 0,
                                (const char *)"", request);

    ec = proxy->MonitorRuntime(request, response);
    printf("CMD_Client_Dump_InvokeMethod:\n%s\n", TextOfTheAnswer(response));
    EXPECT_EQ(0, ec);
}

TEST(ClientMonitor, TestCMD_Client_Dectivate_InvokeMethod)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    Array<Byte> request;
    Array<Byte> response;

    ECode ec = RuntimeMonitor::GenRtmCommand(
                           RTM_CommandType::CMD_Client_Deactivate_InvokeMethod, 0,
                                                     (const char *)"", request);
    EXPECT_EQ(NOERROR, ec);

    ec = proxy->MonitorRuntime(request, response);
    EXPECT_EQ(NOERROR, ec);
}

TEST(ClientMonitor, TestCMD_Server_Deactivate_InvokeMethod)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    Array<Byte> request;
    Array<Byte> response;

    ECode ec = RuntimeMonitor::GenRtmCommand(
                           RTM_CommandType::CMD_Server_Deactivate_InvokeMethod, 0,
                                                     (const char *)"", request);
    EXPECT_EQ(NOERROR, ec);

    ec = proxy->MonitorRuntime(request, response);
    EXPECT_EQ(NOERROR, ec);
}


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
 * What is in the queue of the calls the service has served: taken out one at a
 * time, and counted, because a queue is only empty when nothing more comes out
 * of it - "nothing was handed over" is also what an answer that never came
 * looks like.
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
 * A call to the service, made only so that there is a call to be watched.
 */
ECode MakeACall(
    /* [in] */ IService* service)
{
    Integer result = 0;
    return service->TestMethod1(7, result);
}

} // namespace

/**
 * What the two commands do, and not what they answer.
 *
 * CMD_Server_Activate_InvokeMethod and CMD_Server_Deactivate_InvokeMethod are
 * answered with the word that they were carried out, which says nothing about
 * whether anything is being watched: the thing they are asked for is that the
 * calls that come after them are written down, and that the calls that come
 * after the other one are not. So what is asked here is the record of a call,
 * which is what the monitor writes when it is watching and nothing at all when
 * it is not.
 */
TEST(ClientMonitor, TestCMD_Server_Activate_InvokeMethodIsAskedAboutByWhatItDoes)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    /** Nothing is watched to begin with, and nothing of that is left over. */
    ASSERT_EQ(NOERROR, SayToTheService(proxy,
                        RTM_CommandType::CMD_Server_Deactivate_InvokeMethod,
                        *(new Array<Byte>())));
    Integer leftOver = TakeWhatIsWaiting(proxy,
                                RTM_CommandType::CMD_Server_InvokeMethod);
    EXPECT_EQ(0, leftOver) << "the queue was not empty to begin with";

    ASSERT_EQ(NOERROR, SayToTheService(proxy,
                          RTM_CommandType::CMD_Server_Activate_InvokeMethod,
                          *(new Array<Byte>())));
    ASSERT_EQ(NOERROR, MakeACall(SERVICE));

    /**
     * The record of that call. It is asked for until it comes, because it is
     * written as the call is served and not before: a queue that is asked the
     * moment after the call was made is not yet a queue with anything in it.
     */
    Integer taken = 0;
    for (Integer i = 0;  i < 60;  i++) {
        taken += TakeWhatIsWaiting(proxy,
                                RTM_CommandType::CMD_Server_InvokeMethod);
        if (taken > 0) {
            break;
        }
        usleep(50000);
    }
    EXPECT_LT(0, taken) << "the call was made with the monitor on, and no"
                           " record of it was written";

    /**
     * And after the other one, a call is made that leaves nothing.
     */
    ASSERT_EQ(NOERROR, SayToTheService(proxy,
                        RTM_CommandType::CMD_Server_Deactivate_InvokeMethod,
                        *(new Array<Byte>())));
    TakeWhatIsWaiting(proxy, RTM_CommandType::CMD_Server_InvokeMethod);
    usleep(200000);
    ASSERT_EQ(NOERROR, MakeACall(SERVICE));
    usleep(200000);
    EXPECT_EQ(0, TakeWhatIsWaiting(proxy,
                        RTM_CommandType::CMD_Server_InvokeMethod))
            << "the monitor was told to stop watching, and went on writing";
}

/**
 * The same two commands for the calls this process makes: what is watched is
 * the client's own queue, and it is the proxy that keeps it.
 */
TEST(ClientMonitor, TestCMD_Client_Activate_InvokeMethodIsAskedAboutByWhatItDoes)
{
    ASSERT_TRUE(ServiceIsThere());
    IProxy* proxy = IProxy::Probe(SERVICE);
    ASSERT_TRUE(proxy != nullptr);

    Array<Byte> ignored;
    ASSERT_EQ(NOERROR, SayToTheService(proxy,
                        RTM_CommandType::CMD_Client_Deactivate_InvokeMethod,
                        ignored));
    EXPECT_EQ(0, TakeWhatIsWaiting(proxy,
                                RTM_CommandType::CMD_Client_InvokeMethod));

    ASSERT_EQ(NOERROR, SayToTheService(proxy,
                          RTM_CommandType::CMD_Client_Activate_InvokeMethod,
                          ignored));
    ASSERT_EQ(NOERROR, MakeACall(SERVICE));

    Array<Byte> response;
    ASSERT_EQ(NOERROR, SayToTheService(proxy,
                                RTM_CommandType::CMD_Client_InvokeMethod,
                                response));
    EXPECT_TRUE(nullptr != response.GetPayload())
            << "the call was made with the monitor on, and no record of it was"
               " written";

    ASSERT_EQ(NOERROR, SayToTheService(proxy,
                        RTM_CommandType::CMD_Client_Deactivate_InvokeMethod,
                        ignored));
    TakeWhatIsWaiting(proxy, RTM_CommandType::CMD_Client_InvokeMethod);
    ASSERT_EQ(NOERROR, MakeACall(SERVICE));

    Array<Byte> after;
    ASSERT_EQ(NOERROR, SayToTheService(proxy,
                                RTM_CommandType::CMD_Client_InvokeMethod,
                                after));
    EXPECT_TRUE(nullptr == after.GetPayload())
            << "the monitor was told to stop watching, and went on writing";
}

int main(int argc, char **argv)
{
    std::string ret = ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                            std::string("tcp://127.0.0.1:8085"));
    if (std::string("localhost") != ret) {
        printf("Failed to AddZeroMQEndpoint\n");
    }

    ret = ComoConfig::AddZeroMQEndpoint(std::string("ServiceManager"),
                                            std::string("tcp://127.0.0.1:8088"));
    if (std::string("ServiceManager") != ret) {
        printf("Failed to AddZeroMQEndpoint\n");
    }

//    Logger::SetLevel(0);

    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
