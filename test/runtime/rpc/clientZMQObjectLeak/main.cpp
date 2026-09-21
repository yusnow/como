/*
 * Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "RPCTestUnit.h"
#include <comoapi.h>
#include <comosp.h>
#include <ServiceManager.h>
#include <rpcHelpers.h>
#include <RuntimeMonitor.h>
#include <gtest/gtest.h>
#include "ComoConfig.h"

#include <malloc.h>
#include <string>

using jing::RpcHelpers;
using jing::ServiceManager;

using namespace como::test::rpc;

static AutoPtr<IService> SERVICE;
static Boolean INITED { false };

static const int OBTAIN_SERVICE_TIMES { 500 };

/** The endpoints, exactly as the other ZeroMQ clients of the test suite name them. */
static const std::string LOCALHOST_ENDPOINT { "tcp://127.0.0.1:8085" };
static const std::string SERVICE_ENDPOINT { "tcp://127.0.0.1:8082" };
static const std::string SERVICEMANAGER_ENDPOINT { "tcp://127.0.0.1:8088" };

static const String SERVICE_NAME { "rpcserviceZMQ" };

static void AddEndpoint(const std::string& name, const std::string& endpoint)
{
    std::string ret = ComoConfig::AddZeroMQEndpoint(name, endpoint);
    EXPECT_EQ(name, ret);
}

TEST(ClientZMQTest, TestInitSvrAndClient)
{
    if (!INITED) {
        int times = OBTAIN_SERVICE_TIMES;

        AddEndpoint(std::string("localhost"), LOCALHOST_ENDPOINT);
        AddEndpoint(std::string("Service1"), SERVICE_ENDPOINT);
        AddEndpoint(std::string("ServiceManager"), SERVICEMANAGER_ENDPOINT);

        while (times-- > 0) {
            ECode ec = ServiceManager::GetInstance()->GetRemoteService(
                                        String("ServiceManager"),
                                        SERVICE_NAME,
                                        SERVICE);
            if (SUCCEEDED(ec)) {
                INITED = true;
                break;
            }
        }

        ASSERT_TRUE(INITED);
    }
}

/**
 * Ask the service for how much of its heap it has given out.
 *
 * The answer is mallinfo's uordblks, so it is what the service is holding on
 * to, not what the kernel has paged in for it: what a call leaves behind shows
 * up in it at once, and in the size of what is left behind.
 */
static Long ServerAllocatedSpace()
{
    IProxy* proxy = IProxy::Probe(SERVICE);
    EXPECT_TRUE(proxy != nullptr);

    Array<Byte> request;
    ECode ec = RuntimeMonitor::GenRtmCommand(RTM_CommandType::CMD_Server_CpuMemoryStatus,
                                             0, (const char*)"", request);
    EXPECT_EQ(NOERROR, ec);

    Array<Byte> response;
    ec = proxy->MonitorRuntime(request, response);
    EXPECT_EQ(NOERROR, ec);
    if (FAILED(ec)) {
        return -1;
    }

    EXPECT_TRUE(response.GetLength() >= static_cast<int>(sizeof(RTM_CpuMemoryStatus)));
    if (response.GetLength() < static_cast<int>(sizeof(RTM_CpuMemoryStatus))) {
        return -1;
    }

    RTM_CpuMemoryStatus status;
    memcpy(&status, response.GetPayload(), sizeof(RTM_CpuMemoryStatus));
    return status.totalAllocdSpace;
}

/**
 * Hand out an object that is not parcelable and let go of it the way a user of
 * the service is meant to; answer with how much of the service's heap that
 * cost.
 */
static void HandOutObjectAndMeasure(int times, Long& grown)
{
    grown = 0;

    Long before = ServerAllocatedSpace();
    if (before < 0) {
        grown = -1;
        return;
    }

    for (int i = 0; i < times; i++) {
        AutoPtr<ITestInterface> remoteObject;
        ECode ec = SERVICE->TestMethod4(remoteObject);
        ASSERT_EQ(NOERROR, ec);
        ASSERT_TRUE(remoteObject != nullptr);

        ec = RpcHelpers::ReleaseRemoteObject(SERVICE, remoteObject);
        ASSERT_EQ(NOERROR, ec);

        ec = RpcHelpers::ReleaseImportObject(SERVICE, remoteObject);
        ASSERT_EQ(NOERROR, ec);

        remoteObject = nullptr;
    }

    Long after = ServerAllocatedSpace();
    grown = (after < 0) ? -1 : (after - before);
}

/**
 * The same, for an object that is parcelable: it is not registered with the
 * export table at all, the service writes it into the parcel and is done with
 * it.
 */
static void HandOutParcelableAndMeasure(int times, Long& grown)
{
    grown = 0;

    Long before = ServerAllocatedSpace();
    if (before < 0) {
        grown = -1;
        return;
    }

    for (int i = 0; i < times; i++) {
        AutoPtr<ITestInterface> parcelable;
        ECode ec = SERVICE->TestMethod5(parcelable);
        ASSERT_EQ(NOERROR, ec);
        ASSERT_TRUE(parcelable != nullptr);

        int value;
        ec = parcelable->GetValue(value);
        ASSERT_EQ(NOERROR, ec);

        parcelable = nullptr;
    }

    Long after = ServerAllocatedSpace();
    grown = (after < 0) ? -1 : (after - before);
}

/**
 * A call that hands out nothing at all: whatever the other two grow by, the
 * calls themselves are not to blame for it.
 */
static void PlainCallsAndMeasure(int times, Long& grown)
{
    grown = 0;

    Long before = ServerAllocatedSpace();
    if (before < 0) {
        grown = -1;
        return;
    }

    for (int i = 0; i < times; i++) {
        int result;
        // TestMethod1 answers with what it was given
        ECode ec = SERVICE->TestMethod1(i, result);
        ASSERT_EQ(NOERROR, ec);
        ASSERT_EQ(i, result);
    }

    Long after = ServerAllocatedSpace();
    grown = (after < 0) ? -1 : (after - before);
}

/**
 * What this client itself has had handed out to it by its allocator, which is
 * where a proxy that was never let go of shows up.
 */
static Long ClientAllocatedSpace()
{
#if defined(__GLIBC__) && defined(__GLIBC_PREREQ) && __GLIBC_PREREQ(2, 33)
    struct mallinfo2 info = mallinfo2();
    return (Long)info.uordblks;
#elif defined(__GLIBC__)
    struct mallinfo info = mallinfo();
    return (Long)((unsigned long)info.uordblks);
#else
    return 0;
#endif
}

/**
 * Ask the service for a proxy again and hand it back, `times` times, answering
 * with how much of this client's heap that cost and with the first release
 * that was refused.
 *
 * Handing it back matters as much as asking for it: a lookup registers what it
 * hands out, and the release is what takes that registration off again.
 */
static void ObtainServiceAgainAndMeasure(int times, Long& grown, ECode& refused)
{
    grown = 0;
    refused = NOERROR;

    Long before = ClientAllocatedSpace();

    for (int i = 0; i < times; i++) {
        AutoPtr<IInterface> proxy;
        ECode ec = ServiceManager::GetInstance()->GetRemoteService(
                                    String("ServiceManager"),
                                    SERVICE_NAME,
                                    proxy);
        ASSERT_EQ(NOERROR, ec);
        ASSERT_TRUE(proxy != nullptr);

        AutoPtr<IService> service = IService::Probe(proxy);
        ASSERT_TRUE(service != nullptr);

        int answer = -1;
        ec = service->TestMethod1(i, answer);
        ASSERT_EQ(NOERROR, ec);
        ASSERT_EQ(i, answer);

        ec = RpcHelpers::ReleaseImportObject(service, service);
        if (FAILED(ec) && SUCCEEDED(refused)) {
            refused = ec;
        }
    }

    grown = ClientAllocatedSpace() - before;
}

static const int kTimes { 20000 };

/**
 * How many times the service is asked for a proxy in the test below. Fewer
 * than the objects above: every one of them is a lookup over the wire.
 */
static const int kObtainTimes { 2000 };

/**
 * What one lookup and one release may cost this client. A registration that
 * was never taken off kept its proxy and its pack alive and cost some
 * hundreds of bytes per lookup, so this needs no tightening to see it.
 */
static const Long kAllowedGrowthPerLookup { 64 };

/**
 * A service that hands out an object is to be left, once the object has been
 * let go of, with no more of its heap given out than before.
 *
 * What it holds while an object is still handed out - the stub, the worker
 * that listens for it - comes out of a pool that is used over and over, so it
 * is all paid for in the warm up below and is not to grow with the number of
 * times an object is handed out.
 */
static const Long kAllowedGrowthPerHandOut { 8 };

TEST(ClientZMQTest, TestPlainCallsDoNotLeaveTheServiceGrowing)
{
    ASSERT_TRUE(INITED);

    // warm up: the caches of the service settle in, and are not to be counted
    Long grown;
    PlainCallsAndMeasure(2000, grown);

    PlainCallsAndMeasure(kTimes, grown);
    ASSERT_GE(grown, 0);

    long long per = static_cast<long long>(grown) / kTimes;
    printf("    plain calls:       %6d calls, %8lld bytes, %lld bytes per call\n",
                                    kTimes, static_cast<long long>(grown), per);

    EXPECT_LE(grown, kAllowedGrowthPerHandOut * kTimes);
}

TEST(ClientZMQTest, TestParcelableHandedOutIsLetGoOf)
{
    ASSERT_TRUE(INITED);

    Long grown;
    HandOutParcelableAndMeasure(2000, grown);

    HandOutParcelableAndMeasure(kTimes, grown);
    ASSERT_GE(grown, 0);

    long long per = static_cast<long long>(grown) / kTimes;
    printf("    parcelable object: %6d objects, %8lld bytes, %lld bytes per object\n",
                                    kTimes, static_cast<long long>(grown), per);

    EXPECT_LE(grown, kAllowedGrowthPerHandOut * kTimes);
}

TEST(ClientZMQTest, TestRemoteObjectHandedOutIsLetGoOf)
{
    ASSERT_TRUE(INITED);

    Long grown;
    HandOutObjectAndMeasure(2000, grown);

    HandOutObjectAndMeasure(kTimes, grown);
    ASSERT_GE(grown, 0);

    long long per = static_cast<long long>(grown) / kTimes;
    printf("    remote object:     %6d objects, %8lld bytes, %lld bytes per object\n",
                                    kTimes, static_cast<long long>(grown), per);

    EXPECT_LE(grown, kAllowedGrowthPerHandOut * kTimes);
}

/**
 * A proxy that is asked for again and handed back is to leave nothing behind.
 *
 * The registration of what a lookup hands out is undone by the release, and
 * the only answer that could be given to it used to be one nobody could make
 * up: what it was registered under was the hash of the proxy itself, and the
 * release asked for it by a number that was always zero for a service. So
 * every lookup left its registration behind, holding the proxy and its pack,
 * which is a few hundred bytes gained for every time a client asks for the
 * service - exactly what asking for it over and over does.
 */
TEST(ClientZMQTest, TestServiceProxyAskedForAgainIsHandedBack)
{
    ASSERT_TRUE(INITED);

    Long grown;
    ECode refused;

    // warm up: whatever settles in on the first lookups is not to be counted
    ObtainServiceAgainAndMeasure(200, grown, refused);

    ObtainServiceAgainAndMeasure(kObtainTimes, grown, refused);

    long long per = static_cast<long long>(grown) / kObtainTimes;
    printf("    service proxy:     %6d proxies, %8lld bytes, %lld bytes per proxy\n",
                             kObtainTimes, static_cast<long long>(grown), per);

    EXPECT_EQ(NOERROR, refused);
    EXPECT_LE(grown, kAllowedGrowthPerLookup * kObtainTimes);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
