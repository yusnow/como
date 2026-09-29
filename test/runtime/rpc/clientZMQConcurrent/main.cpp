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

// Several threads calling into an RPC service at the same time.
//
// Every channel that talks to one peer used to be handed the same ZeroMQ
// socket, and a ZMQ_REQ socket is neither thread safe nor able to have more
// than one request in flight: the frames of two requests sent at the same
// time end up in one message, after which the socket answers every send with
// EFSM and every call of every thread fails. Nothing here looks for a
// particular error - it looks for calls that fail or answer with something
// other than what was sent, whichever error they come with.

#include "RPCTestUnit.h"
#include <comoapi.h>
#include <comosp.h>
#include <ServiceManager.h>
#include <rpcHelpers.h>
#include <gtest/gtest.h>
#include "ComoConfig.h"

#include <atomic>
#include <cstring>
#include <thread>
#include <vector>

using como::test::rpc::CID_CService;
using como::test::rpc::IService;
using como::test::rpc::ITestInterface;
using jing::ServiceManager;
using jing::RpcHelpers;

namespace {

constexpr int kThreads = 4;
constexpr int kIterations = 100;

/**
 * What one thread found: how many calls were made, and how many of them did
 * not come back as they were sent. Counting is done here rather than with
 * EXPECT_* in the thread, so that the expectations are checked where gtest
 * expects them to be checked.
 */
struct ThreadResult {
    std::atomic<int> calls { 0 };
    std::atomic<int> failures { 0 };
    /** Which of the calls of one round failed last, for the report below. */
    std::atomic<int> stage { 0 };
    std::atomic<int> ec { 0 };
};

void CallAndCheck(
    /* [in] */ IService *service,
    /* [in] */ int value,
    /* [in, out] */ ThreadResult& result)
{
    result.calls++;

    Integer ec = NOERROR;
    Integer result1 = 0;
    ec = service->TestMethod1(value, result1);
    if ((NOERROR != ec) || (value != result1)) {
        result.failures++;
        result.stage = 1;
        result.ec = ec;
        return;
    }

    String text("como concurrent rpc");
    Integer echoed = 0;
    String echoText;
    ec = service->TestMethod3(value, text, echoed, echoText);
    /**
     * String has no operator!=, and it does have operator const char*(), so
     * comparing two of them with != would compare where they are kept rather
     * than what they say: the text is compared as text.
     */
    if ((NOERROR != ec) || (value != echoed) ||
                                (0 != strcmp(text.string(), echoText.string()))) {
        result.failures++;
        result.stage = 2;
        result.ec = ec;
        return;
    }

    AutoPtr<ITestInterface> obj;
    ec = service->TestMethod4(obj);
    if ((NOERROR != ec) || (nullptr == obj)) {
        result.failures++;
        result.stage = 3;
        result.ec = ec;
        return;
    }

    Integer result4 = 0;
    ec = obj->TestMethod1(value, result4);
    if ((NOERROR != ec) || (value + 3 != result4)) {
        result.failures++;
        result.stage = 4;
        result.ec = ec;
        return;
    }

    ec = RpcHelpers::ReleaseRemoteObject(service, obj);
    if (NOERROR != ec) {
        result.failures++;
    }
}

} // namespace

/**
 * One service, several threads on it at the same time: the proxy, its channel
 * and the socket of the endpoint are shared by all of them.
 */
TEST(ClientZmqConcurrentTest, ConcurrentCallsOnOneService)
{
    AutoPtr<IInterface> obj;
    ECode ec = ServiceManager::GetInstance()->GetRemoteService(
                                    String("ServiceManager"),
                                    String("rpcserviceZMQ"), obj);
    ASSERT_EQ(NOERROR, ec);

    AutoPtr<IService> service = IService::Probe(obj);
    ASSERT_TRUE(service != nullptr);

    std::vector<ThreadResult> results(kThreads);
    std::vector<std::thread> threads;

    for (int i = 0;  i < kThreads;  i++) {
        /**
         * AutoPtr of the same object in every thread: the service is shared,
         * not resolved again, so that one channel is what they all call on.
         */
        AutoPtr<IService> shared = service;
        ThreadResult& result = results[i];
        threads.emplace_back([shared, &result]() {
            for (int n = 0;  n < kIterations;  n++) {
                CallAndCheck(shared, n, result);
            }
        });
    }

    for (std::thread& thread : threads) {
        thread.join();
    }

    int calls = 0;
    int failures = 0;
    for (ThreadResult& result : results) {
        calls += result.calls;
        failures += result.failures;
        if (0 != result.failures) {
            printf("    thread failed %d of %d, last at call %d, ECode 0x%X\n",
                                                        result.failures.load(),
                                                        result.calls.load(),
                                                        result.stage.load(),
                                                        result.ec.load());
        }
    }

    EXPECT_EQ(kThreads * kIterations, calls);
    EXPECT_EQ(0, failures);
}

/**
 * Several threads resolving the service at the same time: the service manager
 * is talked to on a socket of its own endpoint, and that one is shared too.
 */
TEST(ClientZmqConcurrentTest, ConcurrentGetRemoteService)
{
    std::vector<ThreadResult> results(kThreads);
    std::vector<std::thread> threads;

    for (int i = 0;  i < kThreads;  i++) {
        ThreadResult& result = results[i];
        threads.emplace_back([&result]() {
            AutoPtr<IInterface> obj;
            ECode ec = ServiceManager::GetInstance()->GetRemoteService(
                                    String("ServiceManager"),
                                    String("rpcserviceZMQ"), obj);
            if (NOERROR != ec) {
                result.failures++;
                return;
            }

            AutoPtr<IService> service = IService::Probe(obj);
            if (nullptr == service) {
                result.failures++;
                return;
            }

            for (int n = 0;  n < kIterations;  n++) {
                CallAndCheck(service, n, result);
            }
        });
    }

    for (std::thread& thread : threads) {
        thread.join();
    }

    int calls = 0;
    int failures = 0;
    for (ThreadResult& result : results) {
        calls += result.calls;
        failures += result.failures;
    }

    EXPECT_EQ(kThreads * kIterations, calls);
    EXPECT_EQ(0, failures);
}

/**
 * Each caller its own service, all of them asking at the same time.
 *
 * This is the case a server actually faces: many callers, every one with a
 * service it resolved for itself and a channel of its own, and every one of
 * them has to be answered with its own number rather than somebody else's.
 * These calls used to go out one after another, because a channel borrowed the
 * one socket the runtime keeps for that endpoint and held a lock on the
 * endpoint for the whole round trip. They go out together now, which is worth
 * checking for the one thing that going together can do wrong: a reply
 * reaching a caller who never asked for it.
 */
TEST(ClientZmqConcurrentTest, ConcurrentCallersEachWithItsOwnService)
{
    std::vector<ThreadResult> results(kThreads);
    std::vector<std::thread> threads;

    for (int i = 0;  i < kThreads;  i++) {
        ThreadResult& result = results[i];
        threads.emplace_back([&result, i]() {
            AutoPtr<IInterface> resolved;
            ECode ec = ServiceManager::GetInstance()->GetRemoteService(
                                            String("ServiceManager"),
                                            String("rpcserviceZMQ"), resolved);
            if (NOERROR != ec) {
                result.failures++;
                result.stage = 0;
                result.ec = ec;
                return;
            }

            AutoPtr<IService> mine = IService::Probe(resolved);
            if (nullptr == mine) {
                result.failures++;
                result.stage = 0;
                return;
            }

            /**
             * A number belonging to this thread, a million apart from the next
             * thread's, so that an answer meant for somebody else is not a
             * number this thread could ever have asked for and cannot be taken
             * for its own.
             */
            for (int n = 0;  n < kIterations;  n++) {
                CallAndCheck(mine, (i + 1) * 1000000 + n, result);
            }
        });
    }

    for (std::thread& thread : threads) {
        thread.join();
    }

    int calls = 0;
    int failures = 0;
    for (ThreadResult& result : results) {
        calls += result.calls;
        failures += result.failures;
        if (0 != result.failures) {
            printf("    thread failed %d of %d, last at call %d, ECode 0x%X\n",
                                                        result.failures.load(),
                                                        result.calls.load(),
                                                        result.stage.load(),
                                                        result.ec.load());
        }
    }

    EXPECT_EQ(kThreads * kIterations, calls);
    EXPECT_EQ(0, failures);
}

/**
 * A service is there for everybody who asks for it, and a caller that is done
 * with it does not take it away from the ones who come after.
 *
 * Regression: letting go of a service - which is what a caller does when it is
 * finished, and what IProxy::ReleaseStub() asks for - took the object off the
 * export table of the process that had put it there. The service was still up
 * and still answered everybody who already had it, but the next caller that
 * asked for it by name was answered with E_NOT_FOUND out of
 * GetComponentMetadata(): the name was in the service manager, the object was
 * not on the table any more. Every client after the first one was turned away.
 */
TEST(ClientZmqConcurrentTest, AServiceIsStillThereAfterACallerHasLetGoOfIt)
{
    AutoPtr<IInterface> resolved;
    ASSERT_EQ(NOERROR, ServiceManager::GetInstance()->GetRemoteService(
                                    String("ServiceManager"),
                                    String("rpcserviceZMQ"), resolved));

    AutoPtr<IService> service = IService::Probe(resolved);
    ASSERT_TRUE(service != nullptr);

    Integer echoed = 0;
    ASSERT_EQ(NOERROR, service->TestMethod1(9, echoed));
    ASSERT_EQ(9, echoed);

    IProxy* proxy = IProxy::Probe(service);
    ASSERT_TRUE(proxy != nullptr);

    Boolean alive = false;
    proxy->ReleaseStub(alive);

    // Let go of it, and ask for it again, the way the next caller does.
    AutoPtr<IInterface> resolvedAgain;
    EXPECT_EQ(NOERROR, ServiceManager::GetInstance()->GetRemoteService(
                                    String("ServiceManager"),
                                    String("rpcserviceZMQ"), resolvedAgain));

    AutoPtr<IService> again = IService::Probe(resolvedAgain);
    ASSERT_TRUE(again != nullptr) << "the service is gone after one caller let"
                                     " go of it";

    Integer echoedAgain = 0;
    EXPECT_EQ(NOERROR, again->TestMethod1(11, echoedAgain));
    EXPECT_EQ(11, echoedAgain);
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
