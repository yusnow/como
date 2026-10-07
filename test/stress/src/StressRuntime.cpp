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

#include "StressRuntime.h"

#include <ServiceManager.h>
#include <como/core/Thread.h>
#include <comoapi.h>
#include <comoreflapi.h>
#include <comosp.h>
#include <rpcHelpers.h>

#include <mutex>
#include <stdio.h>
#include <string.h>

namespace como {
namespace stress {

// What CTestObject answers with, and how it is named where the fault log names
// it.
static const Long           kTestObjectGetValue = 12;
// What TestMethod1 answers with when it is asked of an object the other side
// holds: the argument plus this. It is the same three here as it is in the
// scenarios that call it through a proxy of their own.
static const Long           kRemoteMethodAnswer = 3;
static const char* const    kComponentName      = "RPCTestUnit";
static const char* const    kInterfaceName      = "ITestInterface";
static const char* const    kCoclassTestObject  = "como::test::rpc::CTestObject";

void RuntimeObjectApi(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "RuntimeObjectApi";

    /**
     * By the id of the coclass, with no metadata walk in between: the runtime
     * finds the component, brings up the class object and asks it for an
     * object. What it hands out is a reference that has to be given back, and
     * that is what the counters are for.
     */
    AutoPtr<IInterface> object;
    ECode ec = CoCreateObjectInstance(CID_CTestObject, IID_ITestInterface,
                                      nullptr, &object);
    VerifyOk(ctx, Channel::Runtime, scenario, kComponentName, "IInterface",
             "CoCreateObjectInstance", kCoclassTestObject, ec,
             nullptr != object);
    if (nullptr == object) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    AutoPtr<ITestInterface> test = ITestInterface::Probe(object);
    if (nullptr == test) {
        Fail(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
             "Probe", kCoclassTestObject, "the interface", "no interface");
        return;
    }

    Integer arg = (Integer)(ctx.iterations % 9973);
    Integer result = 0;
    ec = test->TestMethod1(arg, result);
    VerifyInteger(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
                  "TestMethod1", DescribeInteger("arg1", arg), ec, arg + 3, result);

    Integer value = 0;
    ec = test->GetValue(value);
    VerifyInteger(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
                  "GetValue", "none", ec, kTestObjectGetValue, value);
    ctx.stats->componentRelease.fetch_add(1);

    // The metadata of one coclass, asked for by its id rather than by walking
    // the component: a different lookup over the same metadata.
    AutoPtr<IMetaCoclass> byId;
    ec = CoGetCoclassMetadata(CID_CTestObject, nullptr, byId);
    VerifyOk(ctx, Channel::Runtime, scenario, kComponentName, "IMetaCoclass",
             "CoGetCoclassMetadata", kCoclassTestObject, ec, nullptr != byId);
    if (nullptr != byId) {
        String name;
        ec = byId->GetName(name);
        VerifyString(ctx, Channel::Runtime, scenario, kComponentName,
                     "IMetaCoclass", "GetName", "none", ec, "CTestObject",
                     name.string());
    }

    // The same coclass found by its name.
    String wanted(kCoclassTestObject);
    AutoPtr<IMetaCoclass> byName;
    ec = CoClassForName(wanted, nullptr, byName);
    VerifyOk(ctx, Channel::Runtime, scenario, kComponentName, "IMetaCoclass",
             "CoClassForName", kCoclassTestObject, ec, nullptr != byName);
    if (nullptr != byName) {
        String name;
        ec = byName->GetName(name);
        VerifyString(ctx, Channel::Runtime, scenario, kComponentName,
                     "IMetaCoclass", "GetName", "none", ec, "CTestObject",
                     name.string());
    }

    /**
     * The class object itself, which is what the runtime holds on to for the
     * coclass and what every one of the paths above ends up asking: an object
     * of it is made here and let go of again, because a class object that
     * keeps one of those to itself would never be unloaded.
     */
    AutoPtr<IClassObject> classObject;
    ec = CoAcquireClassFactory(CID_CTestObject, nullptr, classObject);
    VerifyOk(ctx, Channel::Runtime, scenario, kComponentName, "IClassObject",
             "CoAcquireClassFactory", kCoclassTestObject, ec,
             nullptr != classObject);
    if (nullptr == classObject) {
        return;
    }

    AutoPtr<IInterface> made;
    ec = classObject->CreateObject(IID_ITestInterface, &made);
    VerifyOk(ctx, Channel::Runtime, scenario, kComponentName, "IClassObject",
             "CreateObject", kCoclassTestObject, ec, nullptr != made);
    if (nullptr == made) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    AutoPtr<ITestInterface> madeTest = ITestInterface::Probe(made);
    if (nullptr != madeTest) {
        Integer madeValue = 0;
        ec = madeTest->GetValue(madeValue);
        VerifyInteger(ctx, Channel::Runtime, scenario, kComponentName,
                      kInterfaceName, "GetValue", "none", ec,
                      kTestObjectGetValue, madeValue);
    }
    else {
        Fail(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
             "Probe", kCoclassTestObject, "the interface", "no interface");
    }
    ctx.stats->componentRelease.fetch_add(1);
}

void NegativePaths(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "NegativePaths";

    AutoPtr<IInterface> object;
    ECode ec = CoCreateObjectInstance(CID_CTestObject, IID_ITestInterface,
                                      nullptr, &object);
    VerifyOk(ctx, Channel::Runtime, scenario, kComponentName, "IInterface",
             "CoCreateObjectInstance", kCoclassTestObject, ec,
             nullptr != object);
    if (nullptr == object) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    // An interface this object does not have: the answer is nothing, and not
    // something that happens to be at hand.
    AutoPtr<IService> notThere = IService::Probe(object);
    VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "IService",
                    "Probe", kCoclassTestObject, NOERROR, nullptr == notThere,
                    "no interface");

    // The same asked of the runtime: an object of this coclass through an
    // interface the coclass does not implement is refused.
    AutoPtr<IInterface> refused;
    ec = CoCreateObjectInstance(CID_CTestObject, IID_IService, nullptr, &refused);
    VerifyFailure(ctx, Channel::Runtime, scenario, kComponentName, "IInterface",
                  "CoCreateObjectInstance", "IID_IService on CTestObject", ec,
                  nullptr == refused, "a failure and no object");

    // A coclass that is not the coclass of anything.
    AutoPtr<IMetaCoclass> noCoclass;
    ec = CoGetCoclassMetadata(CoclassID::Null, nullptr, noCoclass);
    VerifyFailure(ctx, Channel::Runtime, scenario, kComponentName,
                  "IMetaCoclass", "CoGetCoclassMetadata", "CoclassID::Null", ec,
                  nullptr == noCoclass, "a failure and no metadata");

    // And a name that is not the name of anything.
    String missingName("como::test::rpc::CNoSuchCoclass");
    AutoPtr<IMetaCoclass> noName;
    ec = CoClassForName(missingName, nullptr, noName);
    VerifyFailure(ctx, Channel::Runtime, scenario, kComponentName,
                  "IMetaCoclass", "CoClassForName", "como::test::rpc::CNoSuchCoclass",
                  ec, nullptr == noName, "a failure and no metadata");

    /**
     * A method by the right name and the wrong signature. The metadata answers
     * the way it answers everything it does not have: no error, and no method
     * either. What is asked of it is that the two go together, because a
     * method handed back for a signature this interface does not carry is a
     * method that will be called with the wrong things.
     */
    AutoPtr<IMetaCoclass> klass;
    ec = ctx.metaComponent->GetCoclass(String(kCoclassTestObject), klass);
    if (nullptr != klass) {
        AutoPtr<IMetaMethod> noMethod;
        ec = klass->GetMethod(String("TestMethod1"), String("(Ljava/lang/String;)E"),
                              noMethod);
        VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName,
                        "IMetaCoclass", "GetMethod",
                        "TestMethod1 with a wrong signature", ec,
                        nullptr == noMethod, "no method for that signature");
    }

    ctx.stats->componentRelease.fetch_add(1);

    /**
     * The same question put to the other side of the channel: a value the
     * service will not take. What comes back is the service refusing, and it
     * has to come back as a failure and not as an answer that looks like one -
     * an error that a channel swallowed is an error nobody hears about.
     */
    if (ctx.rpcReady && (nullptr != ctx.service)) {
        Integer result = 0;
        String name;
        ec = ctx.service->TestMethod7((StressEnum)99, result, name);
        VerifyFailure(ctx, Channel::Rpc, scenario, kComponentName, "IService",
                      "TestMethod7", "an ordinal the service does not have", ec,
                      true, "the service refusing");
    }
}

/**
 * The object every worker takes hold of at once. It is made the first time it
 * is asked for - which is on one of the workers, where the runtime is known to
 * be up - and it is kept by a reference of its own until the run is over, so
 * that what the workers do to it is done to an object that is there for all of
 * them and not to one that goes away under them.
 */
static std::mutex      gSharedLock;
static IInterface*     gSharedObject = nullptr;

static IInterface* AcquireSharedObject()
{
    std::lock_guard<std::mutex> lock(gSharedLock);
    if (nullptr != gSharedObject) {
        return gSharedObject;
    }

    IInterface* object = nullptr;
    ECode ec = CTestObject::New(IID_ITestInterface, &object);
    if (FAILED(ec) || (nullptr == object)) {
        return nullptr;
    }

    // The reference this cache keeps: it is what makes the object outlast the
    // comings and goings of the workers, and it is given back in
    // ReleaseSharedObject and nowhere else.
    object->AddRef();
    gSharedObject = object;
    return gSharedObject;
}

void ReleaseSharedObject()
{
    std::lock_guard<std::mutex> lock(gSharedLock);
    if (nullptr != gSharedObject) {
        gSharedObject->Release();
        gSharedObject = nullptr;
    }
}

void SharedObjectRace(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "SharedObjectRace";

    IInterface* shared = AcquireSharedObject();
    if (nullptr == shared) {
        // Nothing to contend over: said once, and then left alone, because a
        // run that cannot make the object has already said so elsewhere.
        return;
    }

    Integer held = shared->AddRef();
    VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "IInterface",
                    "AddRef", "the object every worker holds", NOERROR, held >= 2,
                    "a count of two or more");

    AutoPtr<ITestInterface> test = ITestInterface::Probe(shared);
    if (nullptr == test) {
        Fail(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
             "Probe", kCoclassTestObject, "the interface", "no interface");
        shared->Release();
        return;
    }

    Integer arg = (Integer)(ctx.iterations % 9973);
    Integer result = 0;
    ECode ec = test->TestMethod1(arg, result);
    VerifyInteger(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
                  "TestMethod1", DescribeInteger("arg1", arg), ec, arg + 3, result);

    Integer value = 0;
    ec = test->GetValue(value);
    VerifyInteger(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
                  "GetValue", "none", ec, kTestObjectGetValue, value);

    test = nullptr;

    /**
     * Letting go of a reference while other threads are taking and dropping
     * theirs: the count that comes back is not a number this thread can name,
     * because the others are moving it at the same time. What it can name is
     * what the count cannot be - zero, which would be a count that forgot the
     * reference this thread is still holding - and that is what is checked
     * here.
     */
    Integer left = shared->Release();
    VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "IInterface",
                    "Release", "one of many", NOERROR, left >= 1,
                    "a count of at least one");
}

/**
 * A thread of the runtime that does a little work and is done. What is watched
 * is not the work but the thread: that it starts, that it is joined, and that
 * the runtime lets go of whatever it keeps for it.
 */
class ShortLivedThread
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ WorkerContext* ctx,
        /* [in] */ Integer seed)
    {
        mCtx = ctx;
        mSeed = seed;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        AutoPtr<IInterface> object;
        ECode ec = CTestObject::New(IID_ITestInterface, &object);
        if (FAILED(ec) || (nullptr == object)) {
            return ec;
        }

        AutoPtr<ITestInterface> test = ITestInterface::Probe(object);
        if (nullptr == test) {
            return como::core::E_ILLEGAL_STATE_EXCEPTION;
        }

        Integer arg = mSeed % 9973;
        Integer result = 0;
        ec = test->TestMethod1(arg, result);
        VerifyInteger(*mCtx, Channel::Runtime, "ThreadLifecycle", kComponentName,
                      kInterfaceName, "TestMethod1", DescribeInteger("arg1", arg),
                      ec, arg + 3, result);
        return NOERROR;
    }

private:
    WorkerContext*  mCtx;
    Integer         mSeed;
};

// How many times this has been asked to make threads, counted here rather than
// read off the run. A gate read off the iteration count is a gate this scenario
// used to have, and it never opened: the step is taken every twenty-second call
// and asks for threads on every sixty-fourth, and a number that is both cannot
// be found, so a whole run went by - twenty-two minutes of it - with no thread
// made here at all, saying nothing about what a thread going away leaves behind.
static std::atomic<Long> gLifecycleRuns(0);

void ThreadLifecycle(
    /* [in] */ WorkerContext& ctx)
{
    // Not every time round: a thread is not a cheap thing to make, and what
    // would be measured then is the making of them and not the runtime.
    if ((gLifecycleRuns.fetch_add(1) % 64) != 0) {
        return;
    }

    const Integer kBatch = 2;
    AutoPtr<ShortLivedThread> threads[kBatch];

    for (Integer i = 0;  i < kBatch;  i++) {
        AutoPtr<ShortLivedThread> thread = new ShortLivedThread();
        ECode ec = thread->Constructor(&ctx, (Integer)(ctx.iterations + i));
        if (FAILED(ec)) {
            VerifyCondition(ctx, Channel::Runtime, "ThreadLifecycle", kComponentName,
                            "Thread", "Constructor", "none", ec, false,
                            "a thread ready to be started");
            return;
        }

        ec = thread->Start();
        VerifyCondition(ctx, Channel::Runtime, "ThreadLifecycle", kComponentName,
                        "Thread", "Start", "none", ec, true, "the thread started");
        if (FAILED(ec)) {
            return;
        }
        ctx.stats->threadCreate.fetch_add(1);
        threads[i] = thread;
    }

    for (Integer i = 0;  i < kBatch;  i++) {
        if (nullptr == threads[i]) {
            continue;
        }
        ECode ec = threads[i]->Join();
        VerifyCondition(ctx, Channel::Runtime, "ThreadLifecycle", kComponentName,
                        "Thread", "Join", DescribeInteger("thread", i), ec, true,
                        "the thread joined");
        if (NOERROR == ec) {
            ctx.stats->threadJoin.fetch_add(1);
        }
        threads[i] = nullptr;
    }
}

/**
 * The same contention, but over the channel rather than over an object of this
 * process: one proxy to the service, made once, called by every worker at the
 * same time as the others.
 *
 * Every other scenario calls through a service its own worker made and its own
 * worker alone uses, which never asks anything of the proxy that more than one
 * thread is holding: the reference count it keeps, the answer it is waiting
 * for, the objects it hands out and takes back. Whether those survive being
 * asked for by several threads at once is another question, and it is asked
 * here - on the local object above it is the count alone that is contended
 * over, and here it is the count and the channel both.
 */
static std::mutex   gSharedServiceLock;
static IService*    gSharedService = nullptr;

/**
 * The sizes a call over the channel is asked to carry. A parcel that has to
 * grow past what it was given room for is a different path from one that did
 * not have to, and it is not the one the other scenarios take: theirs are chosen
 * small so that the time goes into the calls and not into the copying.
 */
static const Long   kShareBigSize      = 1024;
static const Long   kShareBigTextSize  = 4096;

// Which call this is, of the ones made through the proxy everybody shares. It
// is counted here and not read off the run, for the reason the thread scenarios
// count their own: whether a call with this number in it is ever made would
// otherwise depend on how many scenarios there are and on which number this one
// is, and some of the branches would go for a whole run without being taken.
static std::atomic<Long> gShareRuns(0);

static IService* AcquireSharedService(
    /* [in] */ WorkerContext& ctx)
{
    std::lock_guard<std::mutex> lock(gSharedServiceLock);
    if (nullptr != gSharedService) {
        return gSharedService;
    }

    // The shared handle is one for the whole process and is asked for once, so
    // the service it is aimed at is the one this worker drew and not whichever
    // happens to be named first.
    std::string aimedAt = ServiceNameFor(*ctx.config, ctx.index);

    AutoPtr<IInterface> intfService;
    ECode ec = jing::ServiceManager::GetInstance()->GetRemoteService(
            String("ServiceManager"), String(aimedAt.c_str()),
            intfService);
    if (FAILED(ec) || (nullptr == intfService)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Rpc, "RpcSharedProxy", kComponentName, "IService",
             "GetRemoteService", aimedAt, "the service",
             actualText);
        return nullptr;
    }

    AutoPtr<IService> service = IService::Probe(intfService);
    if (nullptr == service) {
        Fail(ctx, Channel::Rpc, "RpcSharedProxy", kComponentName, "IService",
             "Probe", ctx.config->serviceName, "the interface", "no interface");
        return nullptr;
    }

    // The reference this cache keeps: it is what makes the proxy outlast the
    // comings and goings of the workers, and it is given back in
    // ReleaseSharedService and nowhere else.
    service->AddRef();
    gSharedService = service;
    return gSharedService;
}

void RpcSharedProxy(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "RpcSharedProxy";

    IService* shared = AcquireSharedService(ctx);
    if (nullptr == shared) {
        return;
    }

    Integer held = shared->AddRef();
    VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName, "IService",
                    "AddRef", "the proxy every worker holds", NOERROR, held >= 2,
                    "a count of two or more");

    Integer arg = (Integer)(ctx.iterations % 9973);
    Long share = gShareRuns.fetch_add(1);

    // One method this time round and another the next: what is wanted is every
    // one of them called through a proxy somebody else is calling through at
    // the same moment, and not one of them called more often than the others.
    switch (share % 4) {
        case 0: {
            Integer result = 0;
            ECode ec = shared->TestMethod1(arg, result);
            VerifyInteger(ctx, Channel::Rpc, scenario, kComponentName, "IService",
                          "TestMethod1", DescribeInteger("arg1", arg), ec, arg,
                          result);
            break;
        }

        case 1: {
            // Every so often a string too long for the parcel to have been
            // given room for when it was made.
            Long letters = ((share % 64) == 1) ? kShareBigTextSize : 32;
            String text = String("como");
            for (Long i = 0;  i < letters;  i++) {
                text += String::Format("%d", (Integer)(i % 10));
            }
            Integer resultInteger = 0;
            String resultString;
            ECode ec = shared->TestMethod3(arg, text, resultInteger,
                                           resultString);
            Boolean echoed = SUCCEEDED(ec) && (resultInteger == arg) &&
                    (nullptr != resultString.string()) &&
                    (0 == strcmp(text.string(), resultString.string()));
            VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName,
                            "IService", "TestMethod3",
                            DescribeInteger("letters", letters), ec, echoed,
                            "the number and the string back unchanged");
            break;
        }

        case 2: {
            // An object made on the other side and called through the proxy the
            // other workers are using at this moment.
            AutoPtr<ITestInterface> remoteObject;
            ECode ec = shared->TestMethod4(remoteObject);
            VerifyOk(ctx, Channel::Rpc, scenario, kComponentName, "IService",
                     "TestMethod4", "none", ec, nullptr != remoteObject);
            if (nullptr == remoteObject) {
                break;
            }
            ctx.stats->rpcObjectCreate.fetch_add(1);
            NoteProxyMade(*ctx.stats);

            Integer result = 0;
            ec = remoteObject->TestMethod1(arg, result);
            VerifyInteger(ctx, Channel::Rpc, scenario, kComponentName,
                          kInterfaceName, "TestMethod1",
                          DescribeInteger("arg1", arg), ec,
                          arg + kRemoteMethodAnswer, result);

            ec = jing::RpcHelpers::ReleaseRemoteObject(shared, remoteObject);
            if (SUCCEEDED(ec)) {
                ctx.stats->rpcObjectRelease.fetch_add(1);
                NoteProxyGone(*ctx.stats);
            }
            if (FAILED(ec)) {
                char actualText[64];
                snprintf(actualText, sizeof(actualText), "0x%08X", ec);
                Fail(ctx, Channel::Rpc, scenario, kComponentName, kInterfaceName,
                     "RpcHelpers::ReleaseRemoteObject", "the remote object",
                     "NOERROR", actualText);
            }
            ec = jing::RpcHelpers::ReleaseImportObject(shared, remoteObject);
            if (FAILED(ec)) {
                char actualText[64];
                snprintf(actualText, sizeof(actualText), "0x%08X", ec);
                Fail(ctx, Channel::Rpc, scenario, kComponentName, kInterfaceName,
                     "RpcHelpers::ReleaseImportObject", "the proxy", "NOERROR",
                     actualText);
            }
            break;
        }

        default: {
            Long size = ((share % 32) == 3)
                    ? kShareBigSize
                    : (share % 16) + 1;
            Array<Integer> input(size);
            for (Long i = 0;  i < size;  i++) {
                input[i] = (Integer)(arg + i);
            }
            Array<Integer> output(size);
            ECode ec = shared->TestMethod6(input, &output);
            Boolean reversed = (output.GetLength() == size);
            for (Long i = 0;  reversed && (i < size);  i++) {
                if (output[i] != input[size - i - 1]) {
                    reversed = false;
                }
            }
            VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName,
                            "IService", "TestMethod6",
                            DescribeInteger("elements", size), ec, reversed,
                            "the array back the other way round");
            break;
        }
    }

    Integer left = shared->Release();
    VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName, "IService",
                    "Release", "one of many", NOERROR, left >= 1,
                    "a count of at least one");
}

/**
 * Let go of the proxy RpcSharedProxy shares, once the run is over, and for the
 * same reason the shared local object is let go of here rather than at the end
 * of the process: so that what the runtime does while a proxy goes away is
 * still watched by something.
 */
void ReleaseSharedService()
{
    std::lock_guard<std::mutex> lock(gSharedServiceLock);
    if (nullptr != gSharedService) {
        gSharedService->Release();
        gSharedService = nullptr;
    }
}

/**
 * A thread that speaks to the service and is gone again, bringing up a channel
 * of its own to do it. That is not what the other scenarios do: they call
 * through a proxy made before they started and kept after they end, so what the
 * runtime keeps for a thread that is going away - a proxy, a socket, a table
 * entry - is never made in the first place. Whether the runtime lets go of it
 * when the thread is joined is what a thread like this one is for.
 */
class ShortLivedRpcThread
    : public core::Thread
{
public:
    /**
     * The service is shared rather than made here, because what this thread is
     * for is a channel of its own and not a service lookup of its own. It is
     * held by a reference of its own, taken here and given back when the thread
     * goes away, so that the proxy is there for the whole thread and not for
     * part of it.
     */
    ECode Constructor(
        /* [in] */ WorkerContext* ctx,
        /* [in] */ IService* shared,
        /* [in] */ Integer seed)
    {
        if ((nullptr == ctx) || (nullptr == shared)) {
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        mCtx = ctx;
        mService = shared;
        mSeed = seed;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        AutoPtr<ITestInterface> object;
        ECode ec = mService->TestMethod4(object);
        VerifyOk(*mCtx, Channel::Rpc, "RpcThreadChurn", kComponentName,
                 "IService", "TestMethod4", "none", ec, nullptr != object);
        if (nullptr == object) {
            return ec;
        }

        AutoPtr<ITestInterface> test = ITestInterface::Probe(object);
        if (nullptr == test) {
            Fail(*mCtx, Channel::Rpc, "RpcThreadChurn", kComponentName,
                 kInterfaceName, "Probe", "the remote object", "the interface",
                 "no interface");
            return como::core::E_ILLEGAL_STATE_EXCEPTION;
        }

        Integer arg = mSeed % 9973;
        Integer result = 0;
        ec = test->TestMethod1(arg, result);
        VerifyInteger(*mCtx, Channel::Rpc, "RpcThreadChurn", kComponentName,
                      kInterfaceName, "TestMethod1",
                      DescribeInteger("arg1", arg), ec,
                      arg + kRemoteMethodAnswer, result);

        ec = jing::RpcHelpers::ReleaseRemoteObject(mService, test);
        if (FAILED(ec)) {
            char actualText[64];
            snprintf(actualText, sizeof(actualText), "0x%08X", ec);
            Fail(*mCtx, Channel::Rpc, "RpcThreadChurn", kComponentName,
                 kInterfaceName, "RpcHelpers::ReleaseRemoteObject",
                 "the remote object", "NOERROR", actualText);
        }
        ec = jing::RpcHelpers::ReleaseImportObject(mService, test);
        if (FAILED(ec)) {
            char actualText[64];
            snprintf(actualText, sizeof(actualText), "0x%08X", ec);
            Fail(*mCtx, Channel::Rpc, "RpcThreadChurn", kComponentName,
                 kInterfaceName, "RpcHelpers::ReleaseImportObject",
                 "the proxy", "NOERROR", actualText);
        }
        return NOERROR;
    }

private:
    WorkerContext*      mCtx;
    AutoPtr<IService>   mService;
    Integer             mSeed;
};

/**
 * The same short-lived threads over the channel. Not given its own gate by
 * accident: it is the going away of the thread that is being asked about, so it
 * is made to happen often enough to be seen and rarely enough not to become the
 * run.
 */
static std::atomic<Long> gChurnRuns(0);

void RpcThreadChurn(
    /* [in] */ WorkerContext& ctx)
{
    if ((gChurnRuns.fetch_add(1) % 128) != 0) {
        return;
    }

    IService* shared = AcquireSharedService(ctx);
    if (nullptr == shared) {
        return;
    }

    const Integer kBatch = 2;
    AutoPtr<ShortLivedRpcThread> threads[kBatch];

    for (Integer i = 0;  i < kBatch;  i++) {
        AutoPtr<ShortLivedRpcThread> thread = new ShortLivedRpcThread();
        ECode ec = thread->Constructor(&ctx, shared, (Integer)(ctx.iterations + i));
        if (FAILED(ec)) {
            VerifyCondition(ctx, Channel::Rpc, "RpcThreadChurn", kComponentName,
                            "Thread", "Constructor", "none", ec, false,
                            "a thread ready to be started");
            return;
        }

        ec = thread->Start();
        VerifyCondition(ctx, Channel::Rpc, "RpcThreadChurn", kComponentName,
                        "Thread", "Start", "none", ec, true, "the thread started");
        if (FAILED(ec)) {
            return;
        }
        ctx.stats->threadCreate.fetch_add(1);
        threads[i] = thread;
    }

    for (Integer i = 0;  i < kBatch;  i++) {
        if (nullptr == threads[i]) {
            continue;
        }
        ECode ec = threads[i]->Join();
        VerifyCondition(ctx, Channel::Rpc, "RpcThreadChurn", kComponentName,
                        "Thread", "Join", DescribeInteger("thread", i), ec, true,
                        "the thread joined");
        if (NOERROR == ec) {
            ctx.stats->threadJoin.fetch_add(1);
        }
        threads[i] = nullptr;
    }
}

} // namespace stress
} // namespace como
