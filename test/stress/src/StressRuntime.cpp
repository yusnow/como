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

#include <como/core/Thread.h>
#include <comoapi.h>
#include <comoreflapi.h>
#include <comosp.h>

#include <mutex>
#include <stdio.h>
#include <string.h>

namespace como {
namespace stress {

// What CTestObject answers with, and how it is named where the fault log names
// it.
static const Long           kTestObjectGetValue = 12;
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

void ThreadLifecycle(
    /* [in] */ WorkerContext& ctx)
{
    // Not every time round: a thread is not a cheap thing to make, and what
    // would be measured then is the making of them and not the runtime.
    if ((ctx.iterations % 64) != 0) {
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

} // namespace stress
} // namespace como
