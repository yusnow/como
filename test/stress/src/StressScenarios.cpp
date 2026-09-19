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

#include <ServiceManager.h>
#include <comoapi.h>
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

static std::string DescribeInteger(
    /* [in] */ const char* name,
    /* [in] */ Long value)
{
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%s=%lld", name, value);
    return std::string(buffer);
}

static void CountCall(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Boolean isRpc)
{
    if (isRpc) {
        ctx.stats->rpcCalls.fetch_add(1);
    }
    else {
        ctx.stats->interfaceCalls.fetch_add(1);
    }
}

static void Fail(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Boolean isRpc,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ const std::string& expected,
    /* [in] */ const std::string& actual)
{
    if (isRpc) {
        ctx.stats->rpcFailures.fetch_add(1);
    }
    else {
        ctx.stats->interfaceFailures.fetch_add(1);
    }
    ctx.stats->failures.fetch_add(1);

    ctx.faultLog->Record(scenario, ctx.iterations, isRpc ? "rpc" : "local",
                         component, interfaceName, method, input, expected, actual);
}

static void VerifyInteger(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Boolean isRpc,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Long expected,
    /* [in] */ Long actual)
{
    CountCall(ctx, isRpc);
    if (FAILED(ec) || (expected != actual)) {
        char expectedText[64];
        char actualText[64];
        snprintf(expectedText, sizeof(expectedText), "NOERROR and %lld", expected);
        snprintf(actualText, sizeof(actualText), "0x%08X and %lld", ec, actual);
        Fail(ctx, isRpc, scenario, component, kInterfaceName, method, input,
             expectedText, actualText);
    }
}

static void VerifyOk(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Boolean isRpc,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Boolean condition)
{
    CountCall(ctx, isRpc);
    if (FAILED(ec) || !condition) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X and %s", ec,
                 condition ? "succeeded" : "no object");
        Fail(ctx, isRpc, scenario, component, interfaceName, method, input,
             "NOERROR and an object", actualText);
    }
}

static Boolean NearlyEqual(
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
        Fail(ctx, false, "LocalCreateDestroy", kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassTestObject, "the coclass", actualText);
        return;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_ITestInterface, &object);
    VerifyOk(ctx, false, "LocalCreateDestroy", kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassTestObject, ec, nullptr != object);
    if (FAILED(ec) || (nullptr == object)) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    // AddRef and Release have to come back to where they started, whatever the
    // count was to begin with.
    Integer held = object->AddRef();
    Integer left = object->Release();
    VerifyInteger(ctx, false, "LocalCreateDestroy", kComponentName,
                  "AddRef/Release", "one AddRef then one Release", NOERROR,
                  held - 1, left);

    AutoPtr<ITestInterface> test = ITestInterface::Probe(object);
    VerifyOk(ctx, false, "LocalCreateDestroy", kComponentName, kInterfaceName,
             "Probe", kCoclassTestObject, NOERROR, nullptr != test);
    if (nullptr == test) {
        return;
    }

    Integer arg = (Integer)(ctx.iterations % kArgumentRange);
    Integer result = 0;
    ec = test->TestMethod1(arg, result);
    VerifyInteger(ctx, false, "LocalCreateDestroy", kComponentName, "TestMethod1",
                  DescribeInteger("arg1", arg), ec, arg + kRemoteMethodOffset, result);

    Integer value = 0;
    ec = test->GetValue(value);
    VerifyInteger(ctx, false, "LocalCreateDestroy", kComponentName, "GetValue",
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
            Fail(ctx, false, "LocalHighFrequencyCalls", kComponentName,
                 "IMetaComponent", "GetCoclass", kCoclassTestObject,
                 "the coclass", actualText);
            return;
        }

        AutoPtr<IInterface> object;
        ec = klass->CreateObject(IID_ITestInterface, &object);
        VerifyOk(ctx, false, "LocalHighFrequencyCalls", kComponentName,
                 "IMetaCoclass", "CreateObject", kCoclassTestObject, ec,
                 nullptr != object);
        if (FAILED(ec) || (nullptr == object)) {
            return;
        }

        ctx.localObject = ITestInterface::Probe(object);
        if (nullptr == ctx.localObject) {
            Fail(ctx, false, "LocalHighFrequencyCalls", kComponentName,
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
    VerifyInteger(ctx, false, "LocalHighFrequencyCalls", kComponentName,
                  "TestMethod1", DescribeInteger("arg1", arg), ec,
                  arg + kRemoteMethodOffset, result);

    Integer value = 0;
    ec = ctx.localObject->GetValue(value);
    VerifyInteger(ctx, false, "LocalHighFrequencyCalls", kComponentName,
                  "GetValue", "none", ec, kTestObjectGetValue, value);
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
        Fail(ctx, false, "InterfaceCombination", kComponentName, "IMetaComponent",
             "GetCoclass", kCoclassTestObject, "the coclass", actualText);
        return;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_ITestInterface, &object);
    VerifyOk(ctx, false, "InterfaceCombination", kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassTestObject, ec, nullptr != object);
    if (FAILED(ec) || (nullptr == object)) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    AutoPtr<ITestInterface> intfA = ITestInterface::Probe(object);
    VerifyOk(ctx, false, "InterfaceCombination", kComponentName, kInterfaceName,
             "Probe", "interface A", NOERROR, nullptr != intfA);
    if (nullptr == intfA) {
        return;
    }

    AutoPtr<IObject> intfB = IObject::Probe(object);
    VerifyOk(ctx, false, "InterfaceCombination", kComponentName, "IObject",
             "Probe", "interface B", NOERROR, nullptr != intfB);
    if (nullptr == intfB) {
        return;
    }

    // Holding B must not disturb what A answers with.
    Integer arg = (Integer)(ctx.iterations % kArgumentRange);
    Integer result = 0;
    ec = intfA->TestMethod1(arg, result);
    VerifyInteger(ctx, false, "InterfaceCombination", kComponentName,
                  "TestMethod1", DescribeInteger("arg1", arg), ec,
                  arg + kRemoteMethodOffset, result);

    Integer held = intfB->AddRef();
    Integer left = intfB->Release();
    VerifyInteger(ctx, false, "InterfaceCombination", kComponentName,
                  "IObject.AddRef/Release", "one AddRef then one Release", NOERROR,
                  held - 1, left);

    intfB = nullptr;
    intfA = nullptr;
    object = nullptr;

    ctx.stats->componentRelease.fetch_add(1);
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
    VerifyInteger(ctx, true, "RpcCalls", kComponentName, "TestMethod1",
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
    CountCall(ctx, true);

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
        Fail(ctx, true, "RpcCalls", kComponentName, kInterfaceName, "TestMethod2",
             DescribeInteger("arg1", arg2), "NOERROR and every argument back",
             actualText);
    }

    Integer echoInteger = arg1 + 10;
    String echoString(String::Format("como-stress-%d", arg1));
    Integer resultInteger = 0;
    String resultString;
    ec = ctx.service->TestMethod3(echoInteger, echoString, resultInteger,
                                  resultString);
    CountCall(ctx, true);

    Boolean echoedText = (resultInteger == echoInteger) &&
            (nullptr != resultString.string()) &&
            (0 == strcmp(echoString.string(), resultString.string()));
    if (FAILED(ec) || !echoedText) {
        char actualText[128];
        snprintf(actualText, sizeof(actualText), "0x%08X and %d / %s", ec,
                 resultInteger,
                 (nullptr == resultString.string()) ? "(null)" : resultString.string());
        Fail(ctx, true, "RpcCalls", kComponentName, kInterfaceName, "TestMethod3",
             DescribeInteger("arg1", echoInteger),
             std::string("NOERROR and ") + echoString.string(),
             actualText);
    }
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
    VerifyOk(ctx, true, "RpcObjectLifecycle", kComponentName, "IService",
             "TestMethod4", "none", ec, nullptr != remoteObject);
    if (nullptr == remoteObject) {
        return;
    }
    ctx.stats->rpcObjectCreate.fetch_add(1);

    // What comes back has to be a proxy: an object that stands for one held by
    // the other side, and not a local one.
    AutoPtr<IProxy> proxy = IProxy::Probe(remoteObject);
    VerifyOk(ctx, true, "RpcObjectLifecycle", kComponentName, "IProxy", "Probe",
             "the remote object", NOERROR, nullptr != proxy);

    Integer result = 0;
    ec = remoteObject->TestMethod1(arg, result);
    VerifyInteger(ctx, true, "RpcObjectLifecycle", kComponentName, "TestMethod1",
                  DescribeInteger("arg1", arg), ec, arg + kRemoteMethodOffset,
                  result);

    ec = jing::RpcHelpers::ReleaseRemoteObject(ctx.service, remoteObject);
    if (FAILED(ec)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, true, "RpcObjectLifecycle", kComponentName, kInterfaceName,
             "RpcHelpers::ReleaseRemoteObject", "the remote object", "NOERROR",
             actualText);
    }
    else {
        ctx.stats->rpcObjectRelease.fetch_add(1);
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
        Fail(ctx, true, "RpcObjectLifecycle", kComponentName, kInterfaceName,
             "RpcHelpers::ReleaseImportObject", "the proxy", "NOERROR",
             actualText);
    }

    AutoPtr<ITestInterface> parcelable;
    ec = ctx.service->TestMethod5(parcelable);
    VerifyOk(ctx, true, "RpcObjectLifecycle", kComponentName, "IService",
             "TestMethod5", "none", ec, nullptr != parcelable);
    if (nullptr == parcelable) {
        return;
    }
    ctx.stats->rpcObjectCreate.fetch_add(1);

    Integer parcelableResult = 0;
    ec = parcelable->TestMethod1(arg, parcelableResult);
    VerifyInteger(ctx, true, "RpcObjectLifecycle", kComponentName, "TestMethod1",
                  DescribeInteger("arg1", arg), ec, arg + kParcelableMethodOffset,
                  parcelableResult);

    Integer parcelableValue = 0;
    ec = parcelable->GetValue(parcelableValue);
    VerifyInteger(ctx, true, "RpcObjectLifecycle", kComponentName, "GetValue",
                  "none", ec, kParcelableGetValue, parcelableValue);

    /**
     * The parcelable one was never in the table of imported objects - it is an
     * object of this process that came over whole - so there is nothing to
     * unregister. It goes away with the last reference to it.
     */
    parcelable = nullptr;
    ctx.stats->rpcObjectRelease.fetch_add(1);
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
{
    for (Integer i = 0;  i < 5;  i++) {
        steps[i] = 0;
    }
}

static const Integer kStepLocalCreateDestroy    = 0;
static const Integer kStepLocalHighFrequency    = 1;
static const Integer kStepRpcCalls              = 2;
static const Integer kStepRpcObjectLifecycle    = 3;
static const Integer kStepInterfaceCombination  = 4;

ECode PrepareWorker(
    /* [in] */ WorkerContext& ctx)
{
    ctx.stepCount = 0;
    if (ctx.config->enableLocal) {
        ctx.steps[ctx.stepCount++] = kStepLocalCreateDestroy;
        ctx.steps[ctx.stepCount++] = kStepLocalHighFrequency;
        ctx.steps[ctx.stepCount++] = kStepInterfaceCombination;
    }
    if (ctx.config->enableRpc) {
        ctx.steps[ctx.stepCount++] = kStepRpcCalls;
        ctx.steps[ctx.stepCount++] = kStepRpcObjectLifecycle;
    }
    if (0 == ctx.stepCount) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (ctx.config->enableLocal) {
        ECode ec = CoGetComponentMetadata(CID_RPCTestUnit, nullptr,
                                          ctx.metaComponent);
        if (FAILED(ec) || (nullptr == ctx.metaComponent)) {
            char actualText[64];
            snprintf(actualText, sizeof(actualText), "0x%08X", ec);
            Fail(ctx, false, "PrepareWorker", kComponentName, "IMetaComponent",
                 "CoGetComponentMetadata", kComponentName, "the metadata",
                 actualText);
            ctx.localReady = false;
            return ec;
        }
        ctx.localReady = true;
    }

    if (ctx.config->enableRpc) {
        // The service is somewhere else, and it may still be starting up: wait
        // for it, but not forever, because a run that cannot reach its peer
        // has nothing to say about the runtime.
        Long giveUpAt = NowMilliseconds() +
                ctx.config->connectTimeoutSeconds * 1000;
        while (true) {
            AutoPtr<IInterface> intfService;
            ECode ec = jing::ServiceManager::GetInstance()->GetRemoteService(
                    String("ServiceManager"), String(ctx.config->serviceName.c_str()),
                    intfService);
            if (SUCCEEDED(ec) && (nullptr != intfService)) {
                ctx.service = IService::Probe(intfService);
            }
            if (nullptr != ctx.service) {
                ctx.rpcReady = true;
                break;
            }
            if (NowMilliseconds() >= giveUpAt) {
                char actualText[64];
                snprintf(actualText, sizeof(actualText), "0x%08X", ec);
                Fail(ctx, true, "PrepareWorker", kComponentName, "IService",
                     "GetRemoteService", ctx.config->serviceName,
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

    ctx.service = nullptr;
    ctx.metaComponent = nullptr;
}

} // namespace stress
} // namespace como
