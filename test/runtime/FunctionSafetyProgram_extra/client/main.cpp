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

#include <comoapi.h>
#include <comosp.h>
#include <comoobj.h>
#include <cstdio>
#include <cstdlib>
#include <gtest/gtest.h>
#include <time.h>
#include <unistd.h>
#include <ComoContext.h>
#include "ExpiresTestUnit.h"
#include "como.test.expires.IExpiresTest.h"
#include "como.test.expires.CExpiresTest.h"
#include <ServiceManager.h>
#include <ComoFunctionSafetyObject.h>

using namespace como;

using como::test::expires::CExpiresTest;
using como::test::expires::IExpiresTest;
using como::test::expires::IID_IExpiresTest;
using jing::ServiceManager;

static AutoPtr<IExpiresTest> ExpiresTest;

TEST(RPCTest, TestGetExpiresTest)
{
    AutoPtr<IInterface> obj;
    ServiceManager::GetInstance()->GetService("expiretest", obj);
    ExpiresTest = IExpiresTest::Probe(obj);
    ASSERT_NE(ExpiresTest, nullptr);
}

TEST(TestFunctionSafetyProgram, testExpires1)
{
    Integer isvalid;
    IComoFunctionSafetyObject *icfso = IComoFunctionSafetyObject::Probe(ExpiresTest);
    EXPECT_NE(nullptr, icfso);
    ECode ec;

    Integer arg1, arg2, wait_time, result;
    arg1 = 10;
    arg2 = 20;
    result = 0;
    ec = ExpiresTest->Add(arg1, arg2, result);
    EXPECT_EQ(ec, NOERROR);
    EXPECT_EQ(result, 30);
    icfso->IsValid(isvalid);
    EXPECT_EQ(isvalid, CFSO_ExpireVALID);

    wait_time = 5000;   // 5000ns
    result = 0;
    ec = ExpiresTest->Add_Wait(arg1, arg2, wait_time, result);
    EXPECT_EQ(ec, NOERROR);
    EXPECT_EQ(result, 30);
    icfso->IsValid(isvalid);
    EXPECT_EQ(isvalid, CFSO_ExpireVALID);

    wait_time = 20000;  // 20000ns
    result = 0;
    ec = ExpiresTest->Add_Wait(arg1, arg2, wait_time, result);
    EXPECT_NE(ec, 0);
    EXPECT_EQ(result, 30);
    icfso->IsValid(isvalid);
    EXPECT_EQ(isvalid, CFSO_ExpireTime);
}

TEST(TestFunctionSafetyProgram, testExpires2)
{
    Integer isvalid;
    IComoFunctionSafetyObject *icfso = IComoFunctionSafetyObject::Probe(ExpiresTest);
    EXPECT_NE(nullptr, icfso);
    ECode ec;

    Integer arg1, arg2, wait_time, result;
    arg1 = 30;
    arg2 = 20;
    result = 0;
    ec = ExpiresTest->Sub(arg1, arg2, result);
    EXPECT_EQ(ec, NOERROR);
    EXPECT_EQ(result, 10);
    icfso->IsValid(isvalid);
    EXPECT_EQ(isvalid, CFSO_ExpireVALID);

    wait_time = 5000;   // 5000ns
    result = 0;
    ec = ExpiresTest->Sub_Wait(arg1, arg2, wait_time, result);
    EXPECT_EQ(ec, NOERROR);
    EXPECT_EQ(result, 10);
    icfso->IsValid(isvalid);
    EXPECT_EQ(isvalid, CFSO_ExpireVALID);

    wait_time = 20000;  // 20000ns
    result = 0;
    ec = ExpiresTest->Sub_Wait(arg1, arg2, wait_time, result);
    EXPECT_NE(ec, 0);
    EXPECT_EQ(result, 10);
    icfso->IsValid(isvalid);
    EXPECT_EQ(isvalid, CFSO_ExpireTime);
}

/**
 * What a call that was given a deadline answers with when the deadline ran out
 * before the peer did - `FUNCTION_SAFETY_CALL_TIMEOUT`, see
 * ThreadPoolChannelInvoke.h. It is written here with the macro the runtime
 * writes it with, that header being one a component is not given.
 */
constexpr ECode kCallTimeout = MAKE_COMORT_ECODE(1, 0x1);

/**
 * A call that takes longer than the timeout the interface declares.
 *
 * `IExpiresTest` declares `timeout = 100000` - 100 ms - and `Add_Wait` is
 * asked to take 300 ms. What is looked for is that the call comes back at the
 * deadline and not when the peer gets around to answering: a proxy that
 * declared a timeout and then waited for the peer anyway has not declared one.
 */
TEST(TestFunctionSafetyProgram, TimeoutOfACallThatTakesLongerThanDeclared)
{
    Integer result = 0;
    struct timespec before, after;

    clock_gettime(CLOCK_MONOTONIC, &before);
    ECode ec = ExpiresTest->Add_Wait(10, 20, 300000000, result);   // 300 ms
    clock_gettime(CLOCK_MONOTONIC, &after);

    Long ms = 1000LL * (after.tv_sec - before.tv_sec) +
                       (after.tv_nsec - before.tv_nsec) / 1000000;

    EXPECT_EQ(ec, kCallTimeout) << "a call that came back after " << ms
                                << " ms was not answered with a timeout, "
                                   "though the interface gives one 100 ms";
    EXPECT_GT(250, ms) << "the call waited for the peer instead of for the "
                          "deadline it declared";

    /**
     * The call is still being made - what the deadline cuts short is the
     * waiting for it, not the making of it - and this process is about to
     * leave. Give it the rest of its 300 ms rather than going while a
     * channel of it is in the middle of a call.
     */
    usleep(400000);
}

/**
 * A call that comes back within the timeout the interface declares.
 *
 * The other half of the one above: handing calls to a pool that answers them
 * by a deadline is of no use if a call that is answered in time is reported as
 * one that was not.
 */
TEST(TestFunctionSafetyProgram, ACallThatComesBackInTimeIsNotATimeout)
{
    Integer result = 0;

    ECode ec = ExpiresTest->Add_Wait(10, 20, 1000, result);         // 1 us
    EXPECT_EQ(ec, NOERROR);
    EXPECT_EQ(result, 30);
}

static void *area_malloc(Short iMemArea, size_t size)
{
    (void)iMemArea;

    void *ptr = malloc(size);
    return ptr;
}

static void area_free(Short iMemArea, const void *ptr)
{
    (void)iMemArea;

    free((void*)ptr);
}

int main(int argc, char **argv)
{
    ECode ec = ComoContext::SetGctxMemFun(area_malloc, area_free);
    EXPECT_EQ(NOERROR, ec);

    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
