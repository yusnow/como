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

#include "StressScenarios.h"
#include "StressConcurrency.h"
#include "StressCorelib.h"
#include "StressReflection.h"
#include "StressRandom.h"
#include "StressRuntime.h"

#include <ServiceManager.h>
#include <comoapi.h>
#include <comoobj.h>
#include <rpcHelpers.h>

#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace como {
namespace stress {

// The component under test is the one the RPC tests already use, so that what
// the soak test says about a method is about the same method the functional
// tests know, and so that the local runs and the RPC runs can be read against
// each other.
static const char* const kComponentName     = "RPCTestUnit";
static const char* const kCoclassTestObject = "como::test::rpc::CTestObject";
static const char* const kCoclassService    = "como::test::rpc::CService";
static const char* const kInterfaceName     = "ITestInterface";

// What CTestObject and CParcelableTestObject answer with.
static const Long       kTestObjectGetValue     = 12;
static const Long       kParcelableGetValue     = 23;
static const Long       kRemoteMethodOffset     = 3;
static const Long       kParcelableMethodOffset = 6;

// How many calls a worker puts through one long lived object before it makes
// another one. Keeping one object does not let a per-object leak show, and
// making one per call does not let anything else show.
static const Long       kLocalObjectMaxAge      = 5000;

// The values the echo methods are called with are taken from the iteration, so
// that a wrong answer is a wrong answer for a known input and not a constant
// that every call happens to agree with.
static const Long       kArgumentRange          = 9973;

std::string DescribeInteger(
    /* [in] */ const char* name,
    /* [in] */ Long value)
{
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%s=%lld", name, value);
    return std::string(buffer);
}

const char* ChannelName(
    /* [in] */ Channel channel)
{
    switch (channel) {
        case Channel::Rpc:
            return "rpc";
        case Channel::Reflection:
            return "reflection";
        case Channel::Corelib:
            return "corelib";
        case Channel::Runtime:
            return "runtime";
        default:
            return "local";
    }
}

void CountCall(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel)
{
    switch (channel) {
        case Channel::Rpc:
            ctx.stats->rpcCalls.fetch_add(1);
            break;

        case Channel::Reflection:
            ctx.stats->reflectionCalls.fetch_add(1);
            break;

        case Channel::Corelib:
            ctx.stats->corelibCalls.fetch_add(1);
            break;

        case Channel::Runtime:
            ctx.stats->runtimeCalls.fetch_add(1);
            break;

        default:
            ctx.stats->interfaceCalls.fetch_add(1);
            break;
    }
}

void Fail(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ const std::string& expected,
    /* [in] */ const std::string& actual)
{
    switch (channel) {
        case Channel::Rpc:
            ctx.stats->rpcFailures.fetch_add(1);
            break;

        case Channel::Reflection:
            ctx.stats->reflectionFailures.fetch_add(1);
            break;

        case Channel::Corelib:
            ctx.stats->corelibFailures.fetch_add(1);
            break;

        case Channel::Runtime:
            ctx.stats->runtimeFailures.fetch_add(1);
            break;

        default:
            ctx.stats->interfaceFailures.fetch_add(1);
            break;
    }
    ctx.stats->failures.fetch_add(1);

    ctx.faultLog->Record(scenario, ctx.iterations, ChannelName(channel),
                         component, interfaceName, method, input, expected, actual);
}

void VerifyInteger(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Long expected,
    /* [in] */ Long actual)
{
    CountCall(ctx, channel);
    if (FAILED(ec) || (expected != actual)) {
        char expectedText[64];
        char actualText[64];
        snprintf(expectedText, sizeof(expectedText), "NOERROR and %lld", expected);
        snprintf(actualText, sizeof(actualText), "0x%08X and %lld", ec, actual);
        Fail(ctx, channel, scenario, component, interfaceName, method, input,
             expectedText, actualText);
    }
}

void VerifyOk(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Boolean condition)
{
    CountCall(ctx, channel);
    if (FAILED(ec) || !condition) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X and %s", ec,
                 condition ? "succeeded" : "no object");
        Fail(ctx, channel, scenario, component, interfaceName, method, input,
             "NOERROR and an object", actualText);
    }
}

void VerifyString(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ const std::string& expected,
    /* [in] */ const std::string& actual)
{
    CountCall(ctx, channel);
    if (FAILED(ec) || (expected != actual)) {
        char actualText[128];
        snprintf(actualText, sizeof(actualText), "0x%08X and %s", ec,
                 actual.c_str());
        Fail(ctx, channel, scenario, component, interfaceName, method, input,
             expected, actualText);
    }
}

void VerifyCondition(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Boolean condition,
    /* [in] */ const char* what)
{
    CountCall(ctx, channel);
    if (FAILED(ec) || !condition) {
        std::string got(condition ? what : "something else");
        char actualText[160];
        snprintf(actualText, sizeof(actualText), "0x%08X and %s", ec,
                 got.c_str());
        Fail(ctx, channel, scenario, component, interfaceName, method, input,
             what, actualText);
    }
}

void VerifyFailure(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Boolean condition,
    /* [in] */ const char* what)
{
    CountCall(ctx, channel);
    if (!FAILED(ec) || !condition) {
        char actualText[160];
        snprintf(actualText, sizeof(actualText), "0x%08X and %s", ec,
                 condition ? what : "something else");
        Fail(ctx, channel, scenario, component, interfaceName, method, input,
             what, actualText);
    }
}

Boolean NearlyEqual(
    /* [in] */ Double left,
    /* [in] */ Double right)
{
    Double diff = left - right;
    if (diff < 0.0) {
        diff = -diff;
    }
    Double scale = (left < 0.0) ? -left : left;
    if (scale < 1.0) {
        scale = 1.0;
    }
    return (diff / scale) <= 1e-6;
}

/**
 * Create a coclass, probe it, call it, and let it go. Every iteration is one
 * object that has to be gone by the end of it, so the counters for created and
 * released have to stay level, and so does the memory if the objects really
 * are going away.
 */
static void LocalCreateDestroy(
    /* [in] */ WorkerContext& ctx)
{
    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassTestObject), klass);
    if (FAILED(ec) || (nullptr == klass)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Local, "LocalCreateDestroy", kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassTestObject, "the coclass", actualText);
        return;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_ITestInterface, &object);
    VerifyOk(ctx, Channel::Local, "LocalCreateDestroy", kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassTestObject, ec, nullptr != object);
    if (FAILED(ec) || (nullptr == object)) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    // AddRef and Release have to come back to where they started, whatever the
    // count was to begin with.
    Integer held = object->AddRef();
    Integer left = object->Release();
    VerifyInteger(ctx, Channel::Local, "LocalCreateDestroy", kComponentName,
                  kInterfaceName, "AddRef/Release", "one AddRef then one Release", NOERROR,
                  held - 1, left);

    AutoPtr<ITestInterface> test = ITestInterface::Probe(object);
    VerifyOk(ctx, Channel::Local, "LocalCreateDestroy", kComponentName, kInterfaceName,
             "Probe", kCoclassTestObject, NOERROR, nullptr != test);
    if (nullptr == test) {
        return;
    }

    Integer arg = (Integer)(ctx.iterations % kArgumentRange);
    Integer result = 0;
    ec = test->TestMethod1(arg, result);
    VerifyInteger(ctx, Channel::Local, "LocalCreateDestroy", kComponentName, kInterfaceName, "TestMethod1",
                  DescribeInteger("arg1", arg), ec, arg + kRemoteMethodOffset, result);

    Integer value = 0;
    ec = test->GetValue(value);
    VerifyInteger(ctx, Channel::Local, "LocalCreateDestroy", kComponentName, kInterfaceName, "GetValue",
                  "none", ec, kTestObjectGetValue, value);

    ctx.stats->componentRelease.fetch_add(1);
}

/**
 * Calls through one object, over and over, with the object itself renewed now
 * and then. What this watches is the call path: the arguments, the answers and
 * the state of the object after a lot of calls through it.
 */
static void LocalHighFrequencyCalls(
    /* [in] */ WorkerContext& ctx)
{
    if ((nullptr == ctx.localObject) || (ctx.localObjectAge > kLocalObjectMaxAge)) {
        if (nullptr != ctx.localObject) {
            ctx.stats->componentRelease.fetch_add(1);
            ctx.localObject = nullptr;
        }

        AutoPtr<IMetaCoclass> klass;
        ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassTestObject), klass);
        if (FAILED(ec) || (nullptr == klass)) {
            char actualText[64];
            snprintf(actualText, sizeof(actualText), "0x%08X", ec);
            Fail(ctx, Channel::Local, "LocalHighFrequencyCalls", kComponentName,
                 "IMetaComponent", "GetCoclass", kCoclassTestObject,
                 "the coclass", actualText);
            return;
        }

        AutoPtr<IInterface> object;
        ec = klass->CreateObject(IID_ITestInterface, &object);
        VerifyOk(ctx, Channel::Local, "LocalHighFrequencyCalls", kComponentName,
                 "IMetaCoclass", "CreateObject", kCoclassTestObject, ec,
                 nullptr != object);
        if (FAILED(ec) || (nullptr == object)) {
            return;
        }

        ctx.localObject = ITestInterface::Probe(object);
        if (nullptr == ctx.localObject) {
            Fail(ctx, Channel::Local, "LocalHighFrequencyCalls", kComponentName,
                 kInterfaceName, "Probe", kCoclassTestObject, "the interface",
                 "no interface");
            return;
        }
        ctx.stats->componentCreate.fetch_add(1);
        ctx.localObjectAge = 0;
    }

    ctx.localObjectAge++;

    Integer arg = (Integer)(ctx.iterations % kArgumentRange);
    Integer result = 0;
    ECode ec = ctx.localObject->TestMethod1(arg, result);
    VerifyInteger(ctx, Channel::Local, "LocalHighFrequencyCalls", kComponentName,
                  kInterfaceName, "TestMethod1", DescribeInteger("arg1", arg), ec,
                  arg + kRemoteMethodOffset, result);

    Integer value = 0;
    ec = ctx.localObject->GetValue(value);
    VerifyInteger(ctx, Channel::Local, "LocalHighFrequencyCalls", kComponentName,
                  kInterfaceName, "GetValue", "none", ec, kTestObjectGetValue, value);
}

/**
 * Two interfaces on one object, taken and let go in the order an application
 * would: Probe A, Probe B, call through A, Release B, Release A, Release the
 * object. If holding a second interface keeps the object from going away, or
 * letting go of one lets go of more than one, this is where it shows.
 */
static void InterfaceCombination(
    /* [in] */ WorkerContext& ctx)
{
    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassTestObject), klass);
    if (FAILED(ec) || (nullptr == klass)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Local, "InterfaceCombination", kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassTestObject, "the coclass", actualText);
        return;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_ITestInterface, &object);
    VerifyOk(ctx, Channel::Local, "InterfaceCombination", kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassTestObject, ec, nullptr != object);
    if (FAILED(ec) || (nullptr == object)) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    AutoPtr<ITestInterface> intfA = ITestInterface::Probe(object);
    VerifyOk(ctx, Channel::Local, "InterfaceCombination", kComponentName, kInterfaceName,
             "Probe", "interface A", NOERROR, nullptr != intfA);
    if (nullptr == intfA) {
        return;
    }

    AutoPtr<IObject> intfB = IObject::Probe(object);
    VerifyOk(ctx, Channel::Local, "InterfaceCombination", kComponentName, "IObject",
             "Probe", "interface B", NOERROR, nullptr != intfB);
    if (nullptr == intfB) {
        return;
    }

    // Holding B must not disturb what A answers with.
    Integer arg = (Integer)(ctx.iterations % kArgumentRange);
    Integer result = 0;
    ec = intfA->TestMethod1(arg, result);
    VerifyInteger(ctx, Channel::Local, "InterfaceCombination", kComponentName,
                  kInterfaceName, "TestMethod1", DescribeInteger("arg1", arg), ec,
                  arg + kRemoteMethodOffset, result);

    Integer held = intfB->AddRef();
    Integer left = intfB->Release();
    VerifyInteger(ctx, Channel::Local, "InterfaceCombination", kComponentName,
                  kInterfaceName, "IObject.AddRef/Release", "one AddRef then one Release", NOERROR,
                  held - 1, left);

    intfB = nullptr;
    intfA = nullptr;
    object = nullptr;

    ctx.stats->componentRelease.fetch_add(1);
}

/**
 * The side of an object that is not one of its own methods: its name, its hash,
 * whether it is itself and not another one, and what a weak reference does when
 * the object is still there and when it is gone. The last one is the interesting
 * one for a soak test, because a weak reference that quietly keeps the object
 * alive is an object leak with good manners.
 */
static void LocalObjectIdentity(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "LocalObjectIdentity";

    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassTestObject), klass);
    if (FAILED(ec) || (nullptr == klass)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Local, scenario, kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassTestObject, "the coclass", actualText);
        return;
    }

    AutoPtr<IInterface> objectA;
    ec = klass->CreateObject(IID_ITestInterface, &objectA);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IMetaCoclass",
             "CreateObject", "object A", ec, nullptr != objectA);
    if (nullptr == objectA) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    AutoPtr<IInterface> objectB;
    ec = klass->CreateObject(IID_ITestInterface, &objectB);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IMetaCoclass",
             "CreateObject", "object B", ec, nullptr != objectB);
    if (nullptr == objectB) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    // A coclass that is not in the component must not be handed out: the
    // runtime says it found nothing by answering with an empty handle, and
    // what is checked here is that it never makes one up out of what happens
    // to be lying around.
    AutoPtr<IMetaCoclass> missing;
    ec = ctx.metaComponent->GetCoclass(String("como::test::rpc::CNoSuchCoclass"),
                                       missing);
    if (nullptr != missing) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Local, scenario, kComponentName, "IMetaComponent",
             "GetCoclass", "como::test::rpc::CNoSuchCoclass", "no coclass",
             actualText);
        missing = nullptr;
    }
    else {
        ctx.stats->interfaceCalls.fetch_add(1);
    }

    // A method that is not there is answered the same way.
    AutoPtr<IMetaMethod> noMethod;
    ec = klass->GetMethod(String("NoSuchMethod"), String(""), noMethod);
    if (nullptr != noMethod) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Local, scenario, kComponentName, "IMetaCoclass",
             "GetMethod", "NoSuchMethod", "no method", actualText);
        noMethod = nullptr;
    }
    else {
        ctx.stats->interfaceCalls.fetch_add(1);
    }

    AutoPtr<IObject> identity = IObject::Probe(objectA);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IObject", "Probe",
             "object A", NOERROR, nullptr != identity);
    if (nullptr == identity) {
        return;
    }

    // The name of what it is: asked of the runtime and not of the object, and
    // bare, without the namespace the coclass was written in.
    String name = Object::GetCoclassName(objectA);
    VerifyString(ctx, Channel::Local, scenario, kComponentName, "Object",
                 "GetCoclassName", "none", NOERROR, "CTestObject", name.string());

    Long hashOne = 0;
    Long hashTwo = 1;
    ec = identity->GetHashCode(hashOne);
    VerifyCondition(ctx, Channel::Local, scenario, kComponentName, "IObject",
                    "GetHashCode", "first call", ec, true, "an answer");
    ec = identity->GetHashCode(hashTwo);
    VerifyInteger(ctx, Channel::Local, scenario, kComponentName, "IObject",
                  "GetHashCode", "second call", ec, hashOne, hashTwo);

    Long crc64 = 0;
    ec = identity->GetCRC64(crc64);
    VerifyCondition(ctx, Channel::Local, scenario, kComponentName, "IObject",
                    "GetCRC64", "none", ec, crc64 != 0, "a crc64");

    String desc;
    ec = identity->ToString(desc);
    VerifyCondition(ctx, Channel::Local, scenario, kComponentName, "IObject",
                    "ToString", "none", ec, desc.GetLength() > 0, "a description");

    Boolean same = true;
    ec = identity->Equals(objectA, same);
    VerifyCondition(ctx, Channel::Local, scenario, kComponentName, "IObject",
                    "Equals", "the same object", ec, same, "equal to itself");
    ec = identity->Equals(objectB, same);
    VerifyCondition(ctx, Channel::Local, scenario, kComponentName, "IObject",
                    "Equals", "another object", ec, !same,
                    "not equal to another one");

    AutoPtr<IWeakReference> weak = Object::GetWeakReference(objectA);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName,
             "IWeakReferenceSource", "GetWeakReference", "object A", NOERROR,
             nullptr != weak);
    if (nullptr != weak) {
        AutoPtr<IInterface> resolved;
        ec = weak->Resolve(IID_ITestInterface, &resolved);
        VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IWeakReference",
                 "Resolve", kInterfaceName, ec, nullptr != resolved);
        if (nullptr != resolved) {
            AutoPtr<ITestInterface> test = ITestInterface::Probe(resolved);
            Integer arg = (Integer)(ctx.iterations % kArgumentRange);
            Integer result = 0;
            ec = test->TestMethod1(arg, result);
            VerifyInteger(ctx, Channel::Local, scenario, kComponentName,
                          kInterfaceName, "TestMethod1", DescribeInteger("arg1", arg),
                          ec, arg + kRemoteMethodOffset, result);
        }

        // An interface the object does not have must not be handed out of a
        // weak reference either.
        AutoPtr<IInterface> notThere;
        ec = weak->Resolve(IID_IService, &notThere);
        if (nullptr != notThere) {
            Fail(ctx, Channel::Local, scenario, kComponentName, "IWeakReference",
                 "Resolve", kInterfaceName, "no object for IService", "an object");
            notThere = nullptr;
        }
        else {
            ctx.stats->interfaceCalls.fetch_add(1);
        }

        // The object is let go of here, with only the weak reference left. What
        // it resolves to afterwards has to be nothing: an object that survives
        // its last strong reference is held by something it never met.
        resolved = nullptr;
        identity = nullptr;
        objectA = nullptr;
        AutoPtr<IInterface> gone;
        ec = weak->Resolve(IID_ITestInterface, &gone);
        if (nullptr != gone) {
            Fail(ctx, Channel::Local, scenario, kComponentName, "IWeakReference",
                 "Resolve", "after the last reference", "no object", "an object");
            gone = nullptr;
        }
        else {
            ctx.stats->interfaceCalls.fetch_add(1);
        }
    }

    objectB = nullptr;
    ctx.stats->componentRelease.fetch_add(2);
}

/**
 * The echo methods over RPC: one integer, then the sixteen argument method,
 * then an integer with a string. What comes back has to be what went in, every
 * time, and the point of watching it for hours is that a channel which is
 * slowly losing its state answers correctly for a while before it does not.
 */
static void RpcCalls(
    /* [in] */ WorkerContext& ctx)
{
    Integer arg1 = (Integer)(ctx.iterations % kArgumentRange);
    Integer result1 = 0;
    ECode ec = ctx.service->TestMethod1(arg1, result1);
    VerifyInteger(ctx, Channel::Rpc, "RpcCalls", kComponentName, kInterfaceName, "TestMethod1",
                  DescribeInteger("arg1", arg1), ec, arg1, result1);

    // TestMethod2 is the one with sixteen arguments of sixteen kinds. If the
    // parcel loses the place it keeps a value in, this is the call that shows
    // it, because every value has to come back in its own place and not just
    // somewhere in the answer.
    Integer arg2 = arg1 + 1;
    Long arg3 = arg1 + 2;
    Boolean arg4 = ((arg1 % 2) == 0) ? true : false;
    Char arg5 = (Char)('A' + (arg1 % 26));
    Short arg6 = (Short)(arg1 % 32767);
    Double arg7 = (Double)arg1 + 0.25;
    Float arg8 = (Float)arg1 + 0.5f;
    Integer arg9 = arg1 + 3;
    Float arg10 = (Float)arg1 + 0.75f;
    Double arg11 = (Double)arg1 + 1.25;
    Double arg12 = (Double)arg1 + 1.75;
    Float arg13 = (Float)arg1 + 2.5f;
    Float arg14 = (Float)arg1 + 3.5f;
    Double arg15 = (Double)arg1 + 4.25;
    Double arg16 = (Double)arg1 + 5.75;
    Float arg17 = (Float)arg1 + 6.5f;

    Integer result2 = 0;
    Long result3 = 0;
    Boolean result4 = false;
    Char result5 = U'\0';
    Short result6 = 0;
    Double result7 = 0.0;
    Float result8 = 0.0f;
    Integer result9 = 0;
    Float result10 = 0.0f;
    Double result11 = 0.0;
    Double result12 = 0.0;
    Float result13 = 0.0f;
    Float result14 = 0.0f;
    Double result15 = 0.0;
    Double result16 = 0.0;
    Float result17 = 0.0f;

    ec = ctx.service->TestMethod2(arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9,
                                  arg10, arg11, arg12, arg13, arg14, arg15,
                                  arg16, arg17, result2, result3, result4,
                                  result5, result6, result7, result8, result9,
                                  result10, result11, result12, result13,
                                  result14, result15, result16, result17);
    CountCall(ctx, Channel::Rpc);

    Boolean echoed =
            (result2 == arg2) && (result3 == arg3) && (result4 == arg4) &&
            (result5 == arg5) && (result6 == arg6) &&
            NearlyEqual(result7, arg7) &&
            NearlyEqual((Double)result8, (Double)arg8) &&
            (result9 == arg9) &&
            NearlyEqual((Double)result10, (Double)arg10) &&
            NearlyEqual(result11, arg11) && NearlyEqual(result12, arg12) &&
            NearlyEqual((Double)result13, (Double)arg13) &&
            NearlyEqual((Double)result14, (Double)arg14) &&
            NearlyEqual(result15, arg15) && NearlyEqual(result16, arg16) &&
            NearlyEqual((Double)result17, (Double)arg17);

    if (FAILED(ec) || !echoed) {
        char actualText[128];
        snprintf(actualText, sizeof(actualText), "0x%08X and %s", ec,
                 echoed ? "echoed" : "a value came back changed");
        Fail(ctx, Channel::Rpc, "RpcCalls", kComponentName, kInterfaceName, "TestMethod2",
             DescribeInteger("arg1", arg2), "NOERROR and every argument back",
             actualText);
    }

    Integer echoInteger = arg1 + 10;
    String echoString(String::Format("como-stress-%d", arg1));
    Integer resultInteger = 0;
    String resultString;
    ec = ctx.service->TestMethod3(echoInteger, echoString, resultInteger,
                                  resultString);
    CountCall(ctx, Channel::Rpc);

    Boolean echoedText = (resultInteger == echoInteger) &&
            (nullptr != resultString.string()) &&
            (0 == strcmp(echoString.string(), resultString.string()));
    if (FAILED(ec) || !echoedText) {
        char actualText[128];
        snprintf(actualText, sizeof(actualText), "0x%08X and %d / %s", ec,
                 resultInteger,
                 (nullptr == resultString.string()) ? "(null)" : resultString.string());
        Fail(ctx, Channel::Rpc, "RpcCalls", kComponentName, kInterfaceName, "TestMethod3",
             DescribeInteger("arg1", echoInteger),
             std::string("NOERROR and ") + echoString.string(),
             actualText);
    }
}

// What the methods that carry more than a scalar are called with: an array
// whose length changes from call to call, and an enumeration.
//
// A Triple is not one of them: the proxy marshals one as the element of an
// array and not as an argument of its own, so a call over the channel is
// refused before it is sent, which is a thing that is true of the channel and
// not of the service.
static const Long kRichTypeArrayMax     = 8;
static const char* const kRichTypeNames[] = { "Zero", "One", "Two", "Three" };

/**
 * The methods that carry an array, an enumeration and an array of strings,
 * called the same way locally and over the channel. What makes them worth a
 * scenario of their own is what they make the runtime do: every call marshals
 * a buffer nobody owns but the caller, allocates one on the other end, and has
 * to let go of both. The scalar methods cannot show a leak there, because
 * there is nothing to allocate.
 */
static void RichTypeCalls(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ IService* service)
{
    Integer arg = (Integer)(ctx.iterations % kArgumentRange);

    // An array of integers, handed back the other way round: every place in it
    // is checked, because an array that comes back with the right length and
    // the wrong contents is what a lost element looks like.
    Long size = (ctx.iterations % kRichTypeArrayMax) + 1;
    Array<Integer> input(size);
    for (Long i = 0;  i < size;  i++) {
        input[i] = (Integer)(arg + i);
    }
    Array<Integer> output(size);
    ECode ec = service->TestMethod6(input, &output);
    Boolean reversed = (output.GetLength() == size);
    for (Long i = 0;  reversed && (i < size);  i++) {
        if (output[i] != input[size - i - 1]) {
            reversed = false;
        }
    }
    VerifyCondition(ctx, channel, scenario, kComponentName, "IService", "TestMethod6",
                    DescribeInteger("elements", size), ec, reversed,
                    "the array back the other way round");

    // An enumeration: what comes back has to be the ordinal and the name of
    // the one that went in.
    Integer ordinal = (Integer)(ctx.iterations % 4);
    Integer result = -1;
    String name;
    ec = service->TestMethod7((StressEnum)ordinal, result, name);
    Boolean answered = (result == ordinal) && (nullptr != name.string()) &&
            (0 == strcmp(kRichTypeNames[ordinal], name.string()));
    VerifyCondition(ctx, channel, scenario, kComponentName, "IService", "TestMethod7",
                    DescribeInteger("ordinal", ordinal), ec, answered,
                    "the ordinal and the name of the value");

    // An array of strings: the number of them and the last one.
    Array<String> texts(2);
    texts[0] = String("como");
    texts[1] = String::Format("stress-%d", arg);
    Integer count = 0;
    String last;
    ec = service->TestMethod9(texts, count, last);
    Boolean answeredTexts = (count == 2) && (nullptr != last.string()) &&
            (0 == strcmp(texts[1].string(), last.string()));
    VerifyCondition(ctx, channel, scenario, kComponentName, "IService", "TestMethod9",
                    DescribeInteger("strings", 2), ec, answeredTexts,
                    "the number of strings and the last one");
}

/**
 * The same four methods on an object of this process. It is what the RPC case
 * is read against: an answer that is right here and wrong there is a channel
 * that is losing something, and not a service that is.
 */
static void LocalRichTypes(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "LocalRichTypes";

    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassService), klass);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassService, ec, nullptr != klass);
    if (nullptr == klass) {
        return;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_IService, &object);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassService, ec, nullptr != object);
    if (nullptr == object) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    AutoPtr<IService> service = IService::Probe(object);
    if (nullptr == service) {
        Fail(ctx, Channel::Local, scenario, kComponentName, "IService", "Probe",
             kCoclassService, "the interface", "no interface");
        return;
    }

    RichTypeCalls(ctx, Channel::Local, scenario, service);

    ctx.stats->componentRelease.fetch_add(1);
}

static void RpcRichTypes(
    /* [in] */ WorkerContext& ctx)
{
    RichTypeCalls(ctx, Channel::Rpc, "RpcRichTypes", ctx.service);
}

/**
 * Objects that come back over RPC: a proxy to one the server holds, and a
 * parcelable one the client ends up holding. The proxy has to be let go of in
 * the way the runtime asks for - ReleaseRemoteObject and ReleaseImportObject -
 * and the point of doing it for hours is that the stub on one side and the
 * proxy on the other are what a leak here would be made of.
 */
static void RpcObjectLifecycle(
    /* [in] */ WorkerContext& ctx)
{
    Integer arg = (Integer)(ctx.iterations % kArgumentRange);

    AutoPtr<ITestInterface> remoteObject;
    ECode ec = ctx.service->TestMethod4(remoteObject);
    VerifyOk(ctx, Channel::Rpc, "RpcObjectLifecycle", kComponentName, "IService",
             "TestMethod4", "none", ec, nullptr != remoteObject);
    if (nullptr == remoteObject) {
        return;
    }
    ctx.stats->rpcObjectCreate.fetch_add(1);
    NoteProxyMade(*ctx.stats);

    // What comes back has to be a proxy: an object that stands for one held by
    // the other side, and not a local one.
    AutoPtr<IProxy> proxy = IProxy::Probe(remoteObject);
    VerifyOk(ctx, Channel::Rpc, "RpcObjectLifecycle", kComponentName, "IProxy", "Probe",
             "the remote object", NOERROR, nullptr != proxy);

    Integer result = 0;
    ec = remoteObject->TestMethod1(arg, result);
    VerifyInteger(ctx, Channel::Rpc, "RpcObjectLifecycle", kComponentName, kInterfaceName, "TestMethod1",
                  DescribeInteger("arg1", arg), ec, arg + kRemoteMethodOffset,
                  result);

    ec = jing::RpcHelpers::ReleaseRemoteObject(ctx.service, remoteObject);
    if (FAILED(ec)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Rpc, "RpcObjectLifecycle", kComponentName, kInterfaceName,
             "RpcHelpers::ReleaseRemoteObject", "the remote object", "NOERROR",
             actualText);
    }
    else {
        ctx.stats->rpcObjectRelease.fetch_add(1);
        NoteProxyGone(*ctx.stats);
    }

    /**
     * Letting go of the object on the other side is not the same as letting go
     * of what stands for it here: the proxy is in the table of imported
     * objects, and it is off that table only when it is unregistered. Doing
     * one and not the other is what an object leak here is made of, which is
     * exactly what this scenario is for.
     */
    ec = jing::RpcHelpers::ReleaseImportObject(ctx.service, remoteObject);
    if (FAILED(ec)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Rpc, "RpcObjectLifecycle", kComponentName, kInterfaceName,
             "RpcHelpers::ReleaseImportObject", "the proxy", "NOERROR",
             actualText);
    }

    AutoPtr<ITestInterface> parcelable;
    ec = ctx.service->TestMethod5(parcelable);
    VerifyOk(ctx, Channel::Rpc, "RpcObjectLifecycle", kComponentName, "IService",
             "TestMethod5", "none", ec, nullptr != parcelable);
    if (nullptr == parcelable) {
        return;
    }
    ctx.stats->rpcObjectCreate.fetch_add(1);
    ctx.stats->rpcParcelableCreate.fetch_add(1);

    Integer parcelableResult = 0;
    ec = parcelable->TestMethod1(arg, parcelableResult);
    VerifyInteger(ctx, Channel::Rpc, "RpcObjectLifecycle", kComponentName, kInterfaceName, "TestMethod1",
                  DescribeInteger("arg1", arg), ec, arg + kParcelableMethodOffset,
                  parcelableResult);

    Integer parcelableValue = 0;
    ec = parcelable->GetValue(parcelableValue);
    VerifyInteger(ctx, Channel::Rpc, "RpcObjectLifecycle", kComponentName, kInterfaceName, "GetValue",
                  "none", ec, kParcelableGetValue, parcelableValue);

    /**
     * The parcelable one was never in the table of imported objects - it is an
     * object of this process that came over whole - so there is nothing to
     * unregister. It goes away with the last reference to it.
     */
    parcelable = nullptr;
    ctx.stats->rpcObjectRelease.fetch_add(1);
    ctx.stats->rpcParcelableRelease.fetch_add(1);
}

/**
 * The proxy this worker has been calling through is let go of and the service
 * asked for again, every time this step comes round. Each of those walks the
 * lookup, the proxy creation and the proxy teardown paths of the channel, which
 * is what a client that comes and goes does to the runtime: the new proxy is
 * taken hold of before the old one is dropped, so that a failed lookup leaves
 * the worker with what it had.
 */
static void RpcServiceRecycle(
    /* [in] */ WorkerContext& ctx)
{
    std::string aimedAt = ServiceNameFor(*ctx.config, ctx.iterations + ctx.index);

    AutoPtr<IInterface> intfService;
    ECode ec = jing::ServiceManager::GetInstance()->GetRemoteService(
            String("ServiceManager"), String(aimedAt.c_str()),
            intfService);
    AutoPtr<IService> service;
    if (SUCCEEDED(ec) && (nullptr != intfService)) {
        service = IService::Probe(intfService);
    }
    VerifyOk(ctx, Channel::Rpc, "RpcServiceRecycle", "ServiceManager", "IService",
             "GetRemoteService", aimedAt, ec,
             nullptr != service);
    if (nullptr == service) {
        return;
    }

    Integer arg = (Integer)(ctx.iterations % kArgumentRange);
    Integer result = 0;
    ec = service->TestMethod1(arg, result);
    VerifyInteger(ctx, Channel::Rpc, "RpcServiceRecycle", kComponentName,
                  kInterfaceName, "TestMethod1", DescribeInteger("arg1", arg), ec,
                  arg, result);

    // The proxy this worker had is let go of the way the runtime asks for, and
    // only then is the new one put in its place: replacing it first would leave
    // the old registration behind if the release refused. An answer other than
    // NOERROR here says the old import was not taken off the registry, which is
    // a leak of the channel for every lookup and therefore worth a fault.
    if (nullptr != ctx.service) {
        ec = jing::RpcHelpers::ReleaseImportObject(ctx.service, ctx.service);
        VerifyCondition(ctx, Channel::Rpc, "RpcServiceRecycle", kComponentName,
                        "RpcHelpers", "ReleaseImportObject", "the proxy it had",
                        ec, NOERROR == ec, "the registration undone");
    }
    ctx.service = service;
    ctx.stats->rpcServiceRecycle.fetch_add(1);
}

/**
 * The metadata of the component: its coclasses, the interfaces of one of them,
 * the methods of those, and what each of them says about itself. It is walked
 * over and over because the metadata is built once and read by every thread at
 * once after that, and because the numbers and the arrays have to agree every
 * time and not only the first time.
 */
void ReflectionMetadata(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "ReflectionMetadata";

    Integer coclassNumber = 0;
    ECode ec = ctx.metaComponent->GetCoclassNumber(coclassNumber);
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaComponent", "GetCoclassNumber", "none", ec,
                    coclassNumber > 0, "at least one coclass");
    if (FAILED(ec) || (coclassNumber <= 0)) {
        return;
    }

    // The array is the caller's: it is made the size the component said it
    // has, and what is watched is that every place in it was filled.
    Array<IMetaCoclass*> klasses(coclassNumber);
    ec = ctx.metaComponent->GetAllCoclasses(klasses);
    Boolean klassesFilled = true;
    for (Integer i = 0;  i < klasses.GetLength();  i++) {
        if (nullptr == klasses[i]) {
            klassesFilled = false;
        }
    }
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaComponent", "GetAllCoclasses",
                    DescribeInteger("coclasses", coclassNumber), ec,
                    klassesFilled, "a coclass in every place");

    AutoPtr<IMetaCoclass> klass;
    ec = ctx.metaComponent->GetCoclass(String(kCoclassTestObject), klass);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName,
             "IMetaComponent", "GetCoclass", kCoclassTestObject, ec,
             nullptr != klass);
    if (nullptr == klass) {
        return;
    }

    String name;
    ec = klass->GetName(name);
    VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                 "IMetaCoclass", "GetName", "none", ec, "CTestObject",
                 name.string());

    String ns;
    ec = klass->GetNamespace(ns);
    VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                 "IMetaCoclass", "GetNamespace", "none", ec, "como::test::rpc",
                 ns.string());

    // Found by its name and found by its ID have to be the same coclass.
    CoclassID cid;
    ec = klass->GetCoclassID(cid);
    AutoPtr<IMetaCoclass> byCid;
    if (NOERROR == ec) {
        ec = ctx.metaComponent->GetCoclass(cid, byCid);
    }
    String byCidName;
    if (nullptr != byCid) {
        byCid->GetName(byCidName);
    }
    VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                 "IMetaComponent", "GetCoclass(cid)", "none", ec, "CTestObject",
                 byCidName.string());

    Integer methodNumber = 0;
    ec = klass->GetMethodNumber(methodNumber);
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaCoclass", "GetMethodNumber", "none", ec,
                    methodNumber > 0, "at least one method");

    Array<IMetaMethod*> methods(methodNumber);
    ec = klass->GetAllMethods(methods);
    Boolean methodsFilled = true;
    for (Integer i = 0;  i < methods.GetLength();  i++) {
        if (nullptr == methods[i]) {
            methodsFilled = false;
        }
    }
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaCoclass", "GetAllMethods",
                    DescribeInteger("methods", methodNumber), ec,
                    methodsFilled, "a method in every place");

    // Every method knows its own name and signature, and the one that is asked
    // for by name and signature is the one the walk found.
    String signature;
    Boolean found = false;
    for (Integer i = 0;  i < methods.GetLength();  i++) {
        IMetaMethod* method = methods[i];
        if (nullptr == method) {
            continue;
        }
        String methodName, methodSignature;
        ec = method->GetName(methodName);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaMethod", "GetName", DescribeInteger("index", i), ec,
                        methodName.GetLength() > 0, "a name");
        ec = method->GetSignature(methodSignature);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaMethod", "GetSignature", DescribeInteger("index", i),
                        ec, methodSignature.GetLength() > 0, "a signature");
        if (methodName.Equals("TestMethod1")) {
            found = true;
            signature = methodSignature;
        }
    }
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaCoclass", "GetAllMethods", "TestMethod1", NOERROR,
                    found, "TestMethod1 among the methods");

    AutoPtr<IMetaMethod> byName;
    ec = klass->GetMethod(String("TestMethod1"), signature, byName);
    String byNameName;
    if (nullptr != byName) {
        byName->GetName(byNameName);
    }
    VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                 "IMetaCoclass", "GetMethod(name, signature)", "TestMethod1", ec,
                 "TestMethod1", byNameName.string());

    Integer intfNumber = 0;
    ec = klass->GetInterfaceNumber(intfNumber);
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaCoclass", "GetInterfaceNumber", "none", ec,
                    intfNumber > 0, "at least one interface");

    Array<IMetaInterface*> intfs(intfNumber);
    ec = klass->GetAllInterfaces(intfs);
    Boolean intfsFilled = true;
    for (Integer i = 0;  i < intfs.GetLength();  i++) {
        if (nullptr == intfs[i]) {
            intfsFilled = false;
        }
    }
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaCoclass", "GetAllInterfaces",
                    DescribeInteger("interfaces", intfNumber), ec,
                    intfsFilled, "an interface in every place");

    AutoPtr<IMetaInterface> intf;
    ec = klass->GetInterface(IID_ITestInterface, intf);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaCoclass",
             "GetInterface(iid)", kInterfaceName, ec, nullptr != intf);
    if (nullptr != intf) {
        String intfName;
        ec = intf->GetName(intfName);
        VerifyString(ctx, Channel::Reflection, scenario, kComponentName,
                     "IMetaInterface", "GetName", "none", ec, kInterfaceName,
                     intfName.string());

        InterfaceID iid;
        ec = intf->GetInterfaceID(iid);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaInterface", "GetInterfaceID", "none", ec,
                        (iid == IID_ITestInterface), "the ID of ITestInterface");

        Integer intfMethodNumber = 0;
        ec = intf->GetMethodNumber(intfMethodNumber);
        VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                        "IMetaInterface", "GetMethodNumber", "none", ec,
                        intfMethodNumber > 0, "at least one method");
    }

    // Whatever there is of these in the component - it may well be nothing -
    // the number and the array have to agree.
    Integer constantNumber = 0;
    ec = ctx.metaComponent->GetConstantNumber(constantNumber);
    Array<IMetaConstant*> consts(constantNumber);
    if (NOERROR == ec) {
        ec = ctx.metaComponent->GetAllConstants(consts);
    }
    Boolean constsFilled = true;
    for (Integer i = 0;  i < consts.GetLength();  i++) {
        if (nullptr == consts[i]) {
            constsFilled = false;
        }
    }
    VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                  "IMetaComponent", "GetAllConstants",
                  DescribeInteger("constants", constantNumber), ec,
                  constantNumber, consts.GetLength());
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaComponent", "GetAllConstants",
                    DescribeInteger("constants", constantNumber), ec,
                    constsFilled, "a constant in every place");

    Integer enumnNumber = 0;
    ec = ctx.metaComponent->GetEnumerationNumber(enumnNumber);
    Array<IMetaEnumeration*> enumns(enumnNumber);
    if (NOERROR == ec) {
        ec = ctx.metaComponent->GetAllEnumerations(enumns);
    }
    Boolean enumnsFilled = true;
    for (Integer i = 0;  i < enumns.GetLength();  i++) {
        if (nullptr == enumns[i]) {
            enumnsFilled = false;
        }
    }
    VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                  "IMetaComponent", "GetAllEnumerations",
                  DescribeInteger("enumerations", enumnNumber), ec,
                  enumnNumber, enumns.GetLength());
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IMetaComponent", "GetAllEnumerations",
                    DescribeInteger("enumerations", enumnNumber), ec,
                    enumnsFilled, "an enumeration in every place");
}

/**
 * Calling a method the way the runtime itself does it when it has nothing but
 * the metadata: an argument list, an input in it, a place for the output, and
 * an Invoke. What comes back has to be what the direct call gives, and the
 * reflection path is a different one from that.
 */
void ReflectionInvoke(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "ReflectionInvoke";

    AutoPtr<IMetaCoclass> klass;
    ECode ec = ctx.metaComponent->GetCoclass(String(kCoclassTestObject), klass);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName,
             "IMetaComponent", "GetCoclass", kCoclassTestObject, ec,
             nullptr != klass);
    if (nullptr == klass) {
        return;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_IInterface, &object);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassTestObject, ec, nullptr != object);
    if (nullptr == object) {
        return;
    }

    // The method is found by walking, so that this does not depend on the
    // signature being written down in two places.
    Integer methodNumber = 0;
    ec = klass->GetMethodNumber(methodNumber);
    Array<IMetaMethod*> methods(methodNumber);
    ec = klass->GetAllMethods(methods);
    AutoPtr<IMetaMethod> target;
    for (Integer i = 0;  i < methods.GetLength();  i++) {
        if (nullptr == methods[i]) {
            continue;
        }
        String methodName;
        methods[i]->GetName(methodName);
        if (methodName.Equals("TestMethod1")) {
            target = methods[i];
            break;
        }
    }
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaCoclass",
             "GetAllMethods", "TestMethod1", ec, nullptr != target);
    if (nullptr == target) {
        return;
    }

    AutoPtr<IArgumentList> args;
    ec = target->CreateArgumentList(args);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaMethod",
             "CreateArgumentList", "none", ec, nullptr != args);
    if (nullptr == args) {
        return;
    }

    Integer arg = (Integer)(ctx.iterations % kArgumentRange);
    Integer result = 0;
    ec = args->SetInputArgumentOfInteger(0, arg);
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IArgumentList", "SetInputArgumentOfInteger",
                    DescribeInteger("arg1", arg), ec, true, "the argument set");

    // Where the answer is to be put: the runtime writes it there itself.
    ec = args->SetOutputArgumentOfInteger(1, reinterpret_cast<HANDLE>(&result));
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IArgumentList", "SetOutputArgumentOfInteger", "index 1", ec,
                    true, "the place for the answer");

    ec = target->Invoke(object, args);
    VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                  "IMetaMethod", "Invoke", DescribeInteger("arg1", arg), ec,
                  arg + kRemoteMethodOffset, result);
}

WorkerContext::WorkerContext()
    : index(0)
    , config(nullptr)
    , stats(nullptr)
    , faultLog(nullptr)
    , deadlineMs(0)
    , iterations(0)
    , localObjectAge(0)
    , progressMs(nullptr)
    , stepCount(0)
    , localReady(false)
    , rpcReady(false)
    , reflectionReady(false)
    , corelibReady(false)
{
    for (Integer i = 0;  i < (Integer)(sizeof(steps) / sizeof(steps[0]));  i++) {
        steps[i] = 0;
    }
}

static const Integer kStepLocalCreateDestroy    = 0;
static const Integer kStepLocalHighFrequency    = 1;
static const Integer kStepRpcCalls              = 2;
static const Integer kStepRpcObjectLifecycle    = 3;
static const Integer kStepInterfaceCombination  = 4;
static const Integer kStepReflectionMetadata    = 5;
static const Integer kStepReflectionInvoke      = 6;
static const Integer kStepCorelibCollections    = 7;
static const Integer kStepCorelibConcurrent     = 8;
static const Integer kStepCorelibNumbers        = 9;
static const Integer kStepCorelibTextTime       = 10;
static const Integer kStepLocalObjectIdentity   = 11;
static const Integer kStepRpcServiceRecycle     = 12;
static const Integer kStepCorelibOrdered        = 13;
static const Integer kStepLocalRichTypes        = 14;
static const Integer kStepRpcRichTypes          = 15;
static const Integer kStepRuntimeObjectApi      = 16;
static const Integer kStepNegativePaths         = 17;
static const Integer kStepThreadLifecycle       = 18;
static const Integer kStepSharedObjectRace      = 19;
static const Integer kStepRpcSharedProxy        = 20;
static const Integer kStepRpcThreadChurn        = 21;
static const Integer kStepConcurrentCreateDestroy = 22;
static const Integer kStepConcurrentProbeRelease  = 23;
static const Integer kStepConcurrentReflection    = 24;
static const Integer kStepRpcConcurrentChurn      = 25;
static const Integer kStepReflectionParameters    = 26;
static const Integer kStepReflectionInterfaces    = 27;
static const Integer kStepReflectionEnumConst     = 28;
static const Integer kStepReflectionTypeMatrix    = 29;
static const Integer kStepReflectionBigComponent  = 30;
static const Integer kStepReflectionFreshBuild    = 31;

ECode PrepareWorker(
    /* [in] */ WorkerContext& ctx)
{
    ctx.stepCount = 0;
    if (ctx.config->enableLocal) {
        ctx.steps[ctx.stepCount++] = kStepLocalCreateDestroy;
        ctx.steps[ctx.stepCount++] = kStepLocalHighFrequency;
        ctx.steps[ctx.stepCount++] = kStepInterfaceCombination;
        ctx.steps[ctx.stepCount++] = kStepLocalObjectIdentity;
    }
    if (ctx.config->enableRpc) {
        ctx.steps[ctx.stepCount++] = kStepRpcCalls;
        ctx.steps[ctx.stepCount++] = kStepRpcObjectLifecycle;
        ctx.steps[ctx.stepCount++] = kStepRpcServiceRecycle;
        ctx.steps[ctx.stepCount++] = kStepRpcSharedProxy;
        ctx.steps[ctx.stepCount++] = kStepRpcThreadChurn;
    }
    if (ctx.config->enableRichTypes) {
        if (ctx.config->enableLocal) {
            ctx.steps[ctx.stepCount++] = kStepLocalRichTypes;
        }
        if (ctx.config->enableRpc) {
            ctx.steps[ctx.stepCount++] = kStepRpcRichTypes;
        }
    }
    if (ctx.config->enableReflection) {
        ctx.steps[ctx.stepCount++] = kStepReflectionMetadata;
        ctx.steps[ctx.stepCount++] = kStepReflectionInvoke;
        // What the metadata says about the pieces of a call - the parameters,
        // the interfaces, the enumerations and the constants - and what comes
        // of calling through it with every kind of argument there is.
        ctx.steps[ctx.stepCount++] = kStepReflectionParameters;
        ctx.steps[ctx.stepCount++] = kStepReflectionInterfaces;
        ctx.steps[ctx.stepCount++] = kStepReflectionEnumConst;
        ctx.steps[ctx.stepCount++] = kStepReflectionTypeMatrix;
        // And the same questions asked of a component nobody here has asked
        // about before, whose lists are still to be built.
        ctx.steps[ctx.stepCount++] = kStepReflectionBigComponent;
    }
    if (ctx.config->enableCorelib) {
        ctx.steps[ctx.stepCount++] = kStepCorelibCollections;
        ctx.steps[ctx.stepCount++] = kStepCorelibConcurrent;
        ctx.steps[ctx.stepCount++] = kStepCorelibNumbers;
        ctx.steps[ctx.stepCount++] = kStepCorelibTextTime;
        ctx.steps[ctx.stepCount++] = kStepCorelibOrdered;
    }
    if (ctx.config->enableRuntimeApi) {
        ctx.steps[ctx.stepCount++] = kStepRuntimeObjectApi;
        ctx.steps[ctx.stepCount++] = kStepNegativePaths;
        ctx.steps[ctx.stepCount++] = kStepThreadLifecycle;
        ctx.steps[ctx.stepCount++] = kStepSharedObjectRace;
    }
    /**
     * The bursts: several threads doing the same thing to something they share.
     * They are gated on their own group rather than on the runtime one, because
     * what they ask of the runtime is not what the runtime scenarios ask, and
     * a run that wants the one without the other can say so.
     */
    if (ctx.config->enableConcurrency) {
        /**
         * How much of the round the bursts get: the same four steps, put in
         * once for every level above the first. A round is walked step by step,
         * so this is what asks for more of the run to happen from several
         * threads at once, the way --concurrency asks for it of the draw in a
         * randomized run.
         */
        Integer rounds = ctx.config->concurrencyLevel;
        if (rounds < 1) {
            rounds = 1;
        }
        if (rounds > 4) {
            rounds = 4;
        }
        for (Integer round = 0;  round < rounds;  round++) {
            if (ctx.config->enableLocal) {
                ctx.steps[ctx.stepCount++] = kStepConcurrentCreateDestroy;
                ctx.steps[ctx.stepCount++] = kStepConcurrentProbeRelease;
            }
            if (ctx.config->enableReflection) {
                ctx.steps[ctx.stepCount++] = kStepConcurrentReflection;
                // The burst that asks for something nobody has asked for
                // before: the lists of a coclass of libcore, by every thread
                // of the burst at once, while they are being built.
                ctx.steps[ctx.stepCount++] = kStepReflectionFreshBuild;
            }
            if (ctx.config->enableRpc) {
                ctx.steps[ctx.stepCount++] = kStepRpcConcurrentChurn;
            }
        }
    }
    // TEMPORARY, for narrowing a leak down: STRESS_STEP=<n> leaves one step in
    // the list, so a run is made of that one thing and nothing else.
    {
        const char* only = getenv("STRESS_STEP");
        if ((nullptr != only) && (0 != only[0])) {
            fprintf(stderr, "[stress] only step %s\n", only);
            ctx.steps[0] = atoi(only);
            ctx.stepCount = 1;
        }
    }

    if (!ctx.config->enableRandom && (0 == ctx.stepCount)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (ctx.config->enableLocal || ctx.config->enableReflection) {
        ECode ec = CoGetComponentMetadata(CID_RPCTestUnit, nullptr,
                                          ctx.metaComponent);
        if (FAILED(ec) || (nullptr == ctx.metaComponent)) {
            char actualText[64];
            snprintf(actualText, sizeof(actualText), "0x%08X", ec);
            Fail(ctx, Channel::Reflection, "PrepareWorker", kComponentName,
                 "IMetaComponent", "CoGetComponentMetadata", kComponentName,
                 "the metadata", actualText);
            ctx.localReady = false;
            ctx.reflectionReady = false;
            return ec;
        }
        ctx.localReady = ctx.config->enableLocal;
        ctx.reflectionReady = ctx.config->enableReflection;
    }

    if (ctx.config->enableCorelib) {
        // One object made and let go of here: if libcore cannot be reached
        // there is no point in asking for it a hundred thousand times, so the
        // whole group is left out and the run says why.
        ctx.corelibReady = CorelibProbe(ctx);
    }

    if (ctx.config->enableRpc) {
        // The service is somewhere else, and it may still be starting up: wait
        // for it, but not forever, because a run that cannot reach its peer
        // has nothing to say about the runtime.
        Long giveUpAt = NowMilliseconds() +
                ctx.config->connectTimeoutSeconds * 1000;
        // One service is aimed at for the whole of trying: what is being waited
        // out is an answer that did not come, and asking a different peer each
        // time round would be two questions asked as one.
        const std::string aimedAt = ServiceNameFor(*ctx.config, ctx.index);
        while (true) {
            AutoPtr<IInterface> intfService;
            ECode ec = jing::ServiceManager::GetInstance()->GetRemoteService(
                    String("ServiceManager"), String(aimedAt.c_str()),
                    intfService);
            if (SUCCEEDED(ec) && (nullptr != intfService)) {
                ctx.service = IService::Probe(intfService);
            }
            if (nullptr != ctx.service) {
                ctx.rpcReady = true;
                NoteConnectionMade(*ctx.stats);
                break;
            }
            if (NowMilliseconds() >= giveUpAt) {
                char actualText[64];
                snprintf(actualText, sizeof(actualText), "0x%08X", ec);
                Fail(ctx, Channel::Rpc, "PrepareWorker", kComponentName, "IService",
                     "GetRemoteService", aimedAt,
                     "the service", actualText);
                ctx.rpcReady = false;
                return ec;
            }
            usleep(200 * 1000);
        }
    }

    return NOERROR;
}

void RunWorker(
    /* [in] */ WorkerContext& ctx)
{
    // What the workers are given by PrepareWorker is the readiness of the four
    // groups, and that is all the randomized driver needs too: it decides for
    // itself what to do next, so it does not walk the round of steps.
    if (ctx.config->enableRandom) {
        RunRandomWorker(ctx);
        return;
    }

    if (0 == ctx.stepCount) {
        return;
    }

    while (true) {
        Long now = NowMilliseconds();
        if (now >= ctx.deadlineMs) {
            break;
        }
        if ((ctx.config->maxIterations > 0) &&
                (ctx.stats->iterations.load() >= ctx.config->maxIterations)) {
            break;
        }

        Long iteration = ctx.stats->iterations.fetch_add(1);
        ctx.iterations = iteration;
        ctx.progressMs->store(now);

        switch (ctx.steps[iteration % ctx.stepCount]) {
            case kStepLocalCreateDestroy:
                if (ctx.localReady) {
                    LocalCreateDestroy(ctx);
                }
                break;

            case kStepLocalHighFrequency:
                if (ctx.localReady) {
                    LocalHighFrequencyCalls(ctx);
                }
                break;

            case kStepRpcCalls:
                if (ctx.rpcReady) {
                    RpcCalls(ctx);
                }
                break;

            case kStepRpcObjectLifecycle:
                if (ctx.rpcReady) {
                    RpcObjectLifecycle(ctx);
                }
                break;

            case kStepInterfaceCombination:
                if (ctx.localReady) {
                    InterfaceCombination(ctx);
                }
                break;

            case kStepReflectionMetadata:
                if (ctx.reflectionReady) {
                    ReflectionMetadata(ctx);
                }
                break;

            case kStepReflectionInvoke:
                if (ctx.reflectionReady) {
                    ReflectionInvoke(ctx);
                }
                break;

            case kStepCorelibCollections:
                if (ctx.corelibReady) {
                    CorelibCollections(ctx);
                }
                break;

            case kStepCorelibConcurrent:
                if (ctx.corelibReady) {
                    CorelibConcurrent(ctx);
                }
                break;

            case kStepCorelibNumbers:
                if (ctx.corelibReady) {
                    CorelibNumbers(ctx);
                }
                break;

            case kStepCorelibTextTime:
                if (ctx.corelibReady) {
                    CorelibTextTime(ctx);
                }
                break;

            case kStepLocalObjectIdentity:
                if (ctx.localReady) {
                    LocalObjectIdentity(ctx);
                }
                break;

            case kStepRpcServiceRecycle:
                if (ctx.rpcReady) {
                    RpcServiceRecycle(ctx);
                }
                break;

            case kStepCorelibOrdered:
                if (ctx.corelibReady) {
                    CorelibOrderedCollections(ctx);
                }
                break;

            case kStepLocalRichTypes:
                if (ctx.localReady) {
                    LocalRichTypes(ctx);
                }
                break;

            case kStepRpcRichTypes:
                if (ctx.rpcReady) {
                    RpcRichTypes(ctx);
                }
                break;

            case kStepRuntimeObjectApi:
                if (ctx.localReady) {
                    RuntimeObjectApi(ctx);
                }
                break;

            case kStepNegativePaths:
                if (ctx.localReady) {
                    NegativePaths(ctx);
                }
                break;

            case kStepThreadLifecycle:
                if (ctx.localReady) {
                    ThreadLifecycle(ctx);
                }
                break;

            case kStepSharedObjectRace:
                SharedObjectRace(ctx);
                break;

            case kStepRpcSharedProxy:
                if (ctx.rpcReady) {
                    RpcSharedProxy(ctx);
                }
                break;

            case kStepRpcThreadChurn:
                if (ctx.rpcReady) {
                    RpcThreadChurn(ctx);
                }
                break;

            case kStepConcurrentCreateDestroy:
                if (ctx.localReady) {
                    ConcurrentCreateDestroy(ctx);
                }
                break;

            case kStepConcurrentProbeRelease:
                if (ctx.localReady) {
                    ConcurrentProbeRelease(ctx);
                }
                break;

            case kStepConcurrentReflection:
                if (ctx.reflectionReady) {
                    ConcurrentReflectionInvoke(ctx);
                }
                break;

            case kStepRpcConcurrentChurn:
                if (ctx.rpcReady) {
                    RpcConcurrentChurn(ctx);
                }
                break;

            case kStepReflectionParameters:
                if (ctx.reflectionReady) {
                    ReflectionParameters(ctx);
                }
                break;

            case kStepReflectionInterfaces:
                if (ctx.reflectionReady) {
                    ReflectionInterfaces(ctx);
                }
                break;

            case kStepReflectionEnumConst:
                if (ctx.reflectionReady) {
                    ReflectionEnumerationsAndConstants(ctx);
                }
                break;

            case kStepReflectionTypeMatrix:
                if (ctx.reflectionReady) {
                    ReflectionTypeMatrix(ctx);
                }
                break;

            case kStepReflectionBigComponent:
                if (ctx.reflectionReady) {
                    ReflectionBigComponent(ctx);
                }
                break;

            case kStepReflectionFreshBuild:
                if (ctx.reflectionReady) {
                    ReflectionConcurrentBuild(ctx);
                }
                break;

            default:
                break;
        }
    }

    ctx.progressMs->store(NowMilliseconds());
}

void FinishWorker(
    /* [in] */ WorkerContext& ctx)
{
    if (nullptr != ctx.localObject) {
        ctx.localObject = nullptr;
        ctx.stats->componentRelease.fetch_add(1);
    }

    // The connection this worker took at the beginning is given back here, the
    // way RpcServiceRecycle gives one back in the middle of a run: the proxy is
    // taken off the registry before the handle to it is dropped, so that the
    // counts of what the channel was holding can be read at the end.
    if (nullptr != ctx.service) {
        AutoPtr<IService> service = ctx.service;
        ECode ec = jing::RpcHelpers::ReleaseImportObject(service, service);
        if (FAILED(ec)) {
            char actualText[64];
            snprintf(actualText, sizeof(actualText), "0x%08X", ec);
            Fail(ctx, Channel::Rpc, "FinishWorker", kComponentName, "RpcHelpers",
                 "ReleaseImportObject", "the connection", "NOERROR", actualText);
        }
        else {
            NoteConnectionGone(*ctx.stats);
        }
        ctx.service = nullptr;
    }
    ctx.metaComponent = nullptr;
}

} // namespace stress
} // namespace como
