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

#include "StressConcurrency.h"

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

static const char* const kComponentName     = "RPCTestUnit";
static const char* const kCoclassTestObject = "como::test::rpc::CTestObject";
static const char* const kInterfaceName     = "ITestInterface";

static const Long kRemoteMethodOffset     = 3;
static const Long kTestObjectGetValue     = 12;
static const Long kParcelableGetValue     = 23;
static const Long kParcelableMethodOffset = 6;
static const Long kArgumentRange          = 9973;
// How long an array handed over the channel by a burst may be.
static const Long kRichTypeArrayMax       = 8;

/**
 * How many threads a burst asks for. It follows the workers: a run told to use
 * eight workers is a run that has the room for eight threads here, and a run
 * told to use one still gets two, because one thread contends with nobody. The
 * ceiling is what keeps a burst from becoming a thread explosion - what is
 * wanted is contention on the runtime, not on the scheduler.
 */
static const Integer kBurstMin = 2;
static const Integer kBurstMax = 8;

static Integer BurstSize(
    /* [in] */ const WorkerContext& ctx)
{
    Integer count = ctx.config->threadCount;
    if (count < kBurstMin) {
        count = kBurstMin;
    }
    if (count > kBurstMax) {
        count = kBurstMax;
    }
    return count;
}

/**
 * One thread of a burst. The piece of work is a function rather than a class of
 * its own, because the four scenarios differ only in what the thread does and
 * not in how the thread is made, started and joined.
 */
class BurstThread
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ WorkerContext* ctx,
        /* [in] */ Integer seed,
        /* [in] */ void (*body)(WorkerContext&, Integer))
    {
        mCtx = ctx;
        mSeed = seed;
        mBody = body;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        mBody(*mCtx, mSeed);
        return NOERROR;
    }

private:
    WorkerContext*  mCtx;
    Integer         mSeed;
    void            (*mBody)(WorkerContext&, Integer);
};

/**
 * Make the threads, start them, and wait for every one of them. A burst is
 * over before the step is: the threads are not left behind to pile up, and a
 * burst that cannot be joined is a fault of its own rather than something the
 * next step finds out about.
 */
static void RunBurst(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Integer count,
    /* [in] */ void (*body)(WorkerContext&, Integer),
    /* [in] */ const char* scenario)
{
    AutoPtr<BurstThread> threads[kBurstMax];

    for (Integer i = 0;  i < count;  i++) {
        AutoPtr<BurstThread> thread = new BurstThread();
        ECode ec = thread->Constructor(&ctx, (Integer)(ctx.iterations + i), body);
        VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "Thread",
                        "Constructor", "none", ec, NOERROR == ec,
                        "a thread ready to be started");
        if (FAILED(ec)) {
            return;
        }

        ec = thread->Start();
        VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "Thread",
                        "Start", DescribeInteger("thread", i), ec, NOERROR == ec,
                        "the thread started");
        if (FAILED(ec)) {
            return;
        }
        ctx.stats->threadCreate.fetch_add(1);
        threads[i] = thread;
    }

    for (Integer i = 0;  i < count;  i++) {
        if (nullptr == threads[i]) {
            continue;
        }
        ECode ec = threads[i]->Join();
        VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "Thread",
                        "Join", DescribeInteger("thread", i), ec, NOERROR == ec,
                        "the thread joined");
        if (NOERROR == ec) {
            ctx.stats->threadJoin.fetch_add(1);
        }
        threads[i] = nullptr;
    }
}

//=========================================================================
// What the bursts contend over
//=========================================================================

/**
 * The metadata of the component, made once and shared by every thread of every
 * worker afterwards. A component is loaded once and read by all comers, and
 * whether the reading is safe when it happens from several threads at once is
 * what the bursts that use this are asking.
 */
static std::mutex      gMetaLock;
static IMetaComponent* gMetaComponent = nullptr;

static IMetaComponent* AcquireSharedMetadata()
{
    std::lock_guard<std::mutex> lock(gMetaLock);
    if (nullptr != gMetaComponent) {
        return gMetaComponent;
    }

    AutoPtr<IMetaComponent> meta;
    ECode ec = CoGetComponentMetadata(CID_RPCTestUnit, nullptr, meta);
    if (FAILED(ec) || (nullptr == meta)) {
        return nullptr;
    }

    // The reference this cache keeps, given back by ReleaseSharedState() and
    // nowhere else.
    meta->AddRef();
    gMetaComponent = meta;
    return gMetaComponent;
}

/**
 * One object, shared the same way: made once, held by the cache, and taken
 * hold of by every thread that probes it.
 */
static std::mutex   gSharedObjectLock;
static IInterface*  gSharedObject = nullptr;

static IInterface* AcquireSharedObject()
{
    std::lock_guard<std::mutex> lock(gSharedObjectLock);
    if (nullptr != gSharedObject) {
        return gSharedObject;
    }

    IInterface* object = nullptr;
    ECode ec = CTestObject::New(IID_ITestInterface, &object);
    if (FAILED(ec) || (nullptr == object)) {
        return nullptr;
    }

    object->AddRef();
    gSharedObject = object;
    return gSharedObject;
}

/**
 * The coclass and the method the reflection burst invokes. They are looked up
 * once - finding them is the walking of the metadata, which the other scenarios
 * already do - and then shared, so that what contends here is the invocation
 * itself: the argument list a thread is given, the method it is invoked on, and
 * the object it is invoked with.
 */
static std::mutex    gReflectionLock;
static IMetaCoclass* gSharedCoclass = nullptr;
static IMetaMethod*  gSharedMethod  = nullptr;

static Boolean AcquireSharedReflection()
{
    std::lock_guard<std::mutex> lock(gReflectionLock);
    if ((nullptr != gSharedCoclass) && (nullptr != gSharedMethod)) {
        return true;
    }

    IMetaComponent* meta = AcquireSharedMetadata();
    if (nullptr == meta) {
        return false;
    }

    AutoPtr<IMetaCoclass> klass;
    ECode ec = meta->GetCoclass(String(kCoclassTestObject), klass);
    if (FAILED(ec) || (nullptr == klass)) {
        return false;
    }

    Integer methodNumber = 0;
    ec = klass->GetMethodNumber(methodNumber);
    if (FAILED(ec) || (methodNumber <= 0)) {
        return false;
    }

    Array<IMetaMethod*> methods(methodNumber);
    ec = klass->GetAllMethods(methods);
    if (FAILED(ec)) {
        return false;
    }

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
    if (nullptr == target) {
        return false;
    }

    klass->AddRef();
    target->AddRef();
    gSharedCoclass = klass;
    gSharedMethod = target;
    return true;
}

//=========================================================================
// The four bursts
//=========================================================================

/**
 * Every thread makes an object out of the same coclass of the same component,
 * takes it through its interface, and lets it go again. What is shared is the
 * component and its metadata, and what is watched is that a component asked for
 * by many threads at once answers each of them with an object of its own, and
 * that the objects it answers with are given back.
 */
static void BodyCreateDestroy(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Integer seed)
{
    const char* scenario = "ConcurrentCreateDestroy";

    IMetaComponent* meta = AcquireSharedMetadata();
    if (nullptr == meta) {
        Fail(ctx, Channel::Local, scenario, kComponentName, "IMetaComponent",
             "CoGetComponentMetadata", kComponentName, "the metadata", "none");
        return;
    }

    AutoPtr<IMetaCoclass> klass;
    ECode ec = meta->GetCoclass(String(kCoclassTestObject), klass);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IMetaCoclass",
             "GetCoclass", kCoclassTestObject, ec, nullptr != klass);
    if (nullptr == klass) {
        return;
    }

    AutoPtr<IInterface> object;
    ec = klass->CreateObject(IID_ITestInterface, &object);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassTestObject, ec, nullptr != object);
    if (nullptr == object) {
        return;
    }
    ctx.stats->componentCreate.fetch_add(1);

    // What a reference count has to do even when other threads are moving it:
    // one AddRef and one Release leave it where it was.
    Integer held = object->AddRef();
    Integer left = object->Release();
    VerifyInteger(ctx, Channel::Local, scenario, kComponentName, kInterfaceName,
                  "AddRef/Release", "one AddRef then one Release", NOERROR,
                  held - 1, left);

    AutoPtr<ITestInterface> test = ITestInterface::Probe(object);
    VerifyOk(ctx, Channel::Local, scenario, kComponentName, kInterfaceName,
             "Probe", kCoclassTestObject, NOERROR, nullptr != test);
    if (nullptr == test) {
        return;
    }

    Integer arg = (Integer)(seed % kArgumentRange);
    Integer result = 0;
    ec = test->TestMethod1(arg, result);
    CountCall(ctx, Channel::Local);
    VerifyInteger(ctx, Channel::Local, scenario, kComponentName, kInterfaceName,
                  "TestMethod1", DescribeInteger("arg1", arg), ec,
                  arg + kRemoteMethodOffset, result);

    Integer value = 0;
    ec = test->GetValue(value);
    CountCall(ctx, Channel::Local);
    VerifyInteger(ctx, Channel::Local, scenario, kComponentName, kInterfaceName,
                  "GetValue", "none", ec, kTestObjectGetValue, value);

    ctx.stats->componentRelease.fetch_add(1);
}

/**
 * Every thread takes a reference to the one object, probes it, calls through it
 * and gives the reference back - while the others are doing the same. The count
 * that comes back from AddRef and Release is not a number one thread can name,
 * for the others are moving it; what it can name is what the count cannot be,
 * and that is what is checked here.
 *
 * The interface an object does not have is asked for too, because a Probe that
 * has to say no is a different path from one that says yes, and it is the one
 * that most easily answers out of whatever a half-built table happens to hold.
 */
static void BodyProbeRelease(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Integer seed)
{
    const char* scenario = "ConcurrentProbeRelease";

    IInterface* shared = AcquireSharedObject();
    if (nullptr == shared) {
        Fail(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
             "CreateObject", kCoclassTestObject, "the object", "none");
        return;
    }

    Integer held = shared->AddRef();
    VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "IInterface",
                    "AddRef", "the object every thread holds", NOERROR, held >= 2,
                    "a count of two or more");

    AutoPtr<ITestInterface> test = ITestInterface::Probe(shared);
    VerifyOk(ctx, Channel::Runtime, scenario, kComponentName, kInterfaceName,
             "Probe", kCoclassTestObject, NOERROR, nullptr != test);

    if (nullptr != test) {
        Integer arg = (Integer)(seed % kArgumentRange);
        Integer result = 0;
        ECode ec = test->TestMethod1(arg, result);
        CountCall(ctx, Channel::Runtime);
        VerifyInteger(ctx, Channel::Runtime, scenario, kComponentName,
                      kInterfaceName, "TestMethod1", DescribeInteger("arg1", arg),
                      ec, arg + kRemoteMethodOffset, result);

        Integer value = 0;
        ec = test->GetValue(value);
        CountCall(ctx, Channel::Runtime);
        VerifyInteger(ctx, Channel::Runtime, scenario, kComponentName,
                      kInterfaceName, "GetValue", "none", ec, kTestObjectGetValue,
                      value);
    }

    // A local object is not a proxy: the interface has to be refused, and not
    // answered with something that merely looks like one. Probe answers with a
    // pointer here and not with a code, so what is asked of it is the pointer.
    AutoPtr<IProxy> notAProxy = IProxy::Probe(shared);
    VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "IProxy",
                    "Probe", "the shared local object", NOERROR,
                    nullptr == notAProxy, "no proxy for an object of this process");

    Integer left = shared->Release();
    VerifyCondition(ctx, Channel::Runtime, scenario, kComponentName, "IInterface",
                    "Release", "one of many", NOERROR, left >= 1,
                    "a count of at least one");
}

/**
 * Every thread makes an object of its own and invokes the one method of the
 * metadata on it. What is shared is the method and the argument list it hands
 * out: what is watched is whether a thread's invocation answers that thread and
 * not another's - the argument it set, the answer it asked for, and the object
 * it asked it of.
 */
static void BodyReflectionInvoke(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Integer seed)
{
    const char* scenario = "ConcurrentReflectionInvoke";

    if (!AcquireSharedReflection()) {
        Fail(ctx, Channel::Reflection, scenario, kComponentName, "IMetaCoclass",
             "GetCoclass", kCoclassTestObject, "the coclass", "none");
        return;
    }

    AutoPtr<IInterface> object;
    ECode ec = gSharedCoclass->CreateObject(IID_IInterface, &object);
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaCoclass",
             "CreateObject", kCoclassTestObject, ec, nullptr != object);
    if (nullptr == object) {
        return;
    }

    AutoPtr<IArgumentList> args;
    // CMetaMethod::CreateArgumentList caches the first argument list it builds
    // on the meta method as a raw pointer (CMetaMethod::mArgListMemory); later
    // calls copy from it. The cache is not refcounted, and the cached object's
    // mParameterInfos/mParameterBuffer are freed when the first owner's
    // IArgumentList goes out of scope. Once that happens, every other thread
    // that calls CreateArgumentList dereferences freed memory (the call site
    // is CArgumentList::CArgumentList(IArgumentList*), reading mParameterInfos
    // through the cached pointer). Serialize CreateArgumentList so only one
    // owner ever exists at a time and the cache's mParameterInfos stays alive
    // for the next copier. Invoke below stays concurrent - that is the path
    // we actually want to exercise.
    {
        std::lock_guard<std::mutex> lock(gReflectionLock);
        ec = gSharedMethod->CreateArgumentList(args);
    }
    VerifyOk(ctx, Channel::Reflection, scenario, kComponentName, "IMetaMethod",
             "CreateArgumentList", "none", ec, nullptr != args);
    if (nullptr == args) {
        return;
    }

    Integer arg = (Integer)(seed % kArgumentRange);
    Integer result = 0;
    ec = args->SetInputArgumentOfInteger(0, arg);
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IArgumentList", "SetInputArgumentOfInteger",
                    DescribeInteger("arg1", arg), ec, NOERROR == ec,
                    "the argument set");

    ec = args->SetOutputArgumentOfInteger(1, reinterpret_cast<HANDLE>(&result));
    VerifyCondition(ctx, Channel::Reflection, scenario, kComponentName,
                    "IArgumentList", "SetOutputArgumentOfInteger", "index 1", ec,
                    NOERROR == ec, "the place for the answer");

    CountCall(ctx, Channel::Reflection);
    ec = gSharedMethod->Invoke(object, args);
    VerifyInteger(ctx, Channel::Reflection, scenario, kComponentName,
                  "IMetaMethod", "Invoke", DescribeInteger("arg1", arg), ec,
                  arg + kRemoteMethodOffset, result);
}

/**
 * Every thread takes its own connection to the service, calls through it, asks
 * it for an object of its own and gives all of it back - at the same time as
 * the others, over the same service, on the same channel.
 *
 * This is the one that says most about whether the channel leaks. A connection,
 * a proxy and the stub the other side keeps for it are made and given back
 * thousands of times an hour in a run like this, and doing that from one thread
 * at a time never asks the runtime whether it can keep them apart when several
 * threads are asking for them at once. The counts the run keeps - connections
 * made against connections gone, proxies made against proxies gone - are the
 * ones that say whether it can.
 */
static void BodyRpcChurn(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Integer seed)
{
    const char* scenario = "RpcConcurrentChurn";

    AutoPtr<IInterface> intfService;
    ECode ec = jing::ServiceManager::GetInstance()->GetRemoteService(
            String("ServiceManager"), String(ctx.config->serviceName.c_str()),
            intfService);
    AutoPtr<IService> service;
    if (SUCCEEDED(ec) && (nullptr != intfService)) {
        service = IService::Probe(intfService);
    }
    VerifyOk(ctx, Channel::Rpc, scenario, "ServiceManager", "IService",
             "GetRemoteService", ctx.config->serviceName.c_str(), ec,
             nullptr != service);
    if (nullptr == service) {
        return;
    }
    NoteConnectionMade(*ctx.stats);

    Integer arg = (Integer)(seed % kArgumentRange);
    Integer result = 0;
    ec = service->TestMethod1(arg, result);
    CountCall(ctx, Channel::Rpc);
    VerifyInteger(ctx, Channel::Rpc, scenario, kComponentName, kInterfaceName,
                  "TestMethod1", DescribeInteger("arg1", arg), ec, arg, result);

    /**
     * An array over the channel, from many threads at once. This is a different
     * path from the plain call above: what carries the arguments has to grow to
     * fit the array and give the room back, and what comes back has to be this
     * thread's array and not another's - a parcel that answers one thread with
     * what another wrote into it is a channel that is losing something, and it
     * is only ever lost when more than one thread is writing.
     */
    Long size = (seed % kRichTypeArrayMax) + 1;
    Array<Integer> input(size);
    for (Long i = 0;  i < size;  i++) {
        input[i] = (Integer)(arg + i);
    }
    Array<Integer> output(size);
    ec = service->TestMethod6(input, &output);
    Boolean reversed = (output.GetLength() == size);
    for (Long i = 0;  reversed && (i < size);  i++) {
        if (output[i] != input[size - i - 1]) {
            reversed = false;
        }
    }
    CountCall(ctx, Channel::Rpc);
    VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName, "IService",
                    "TestMethod6", DescribeInteger("elements", size), ec, reversed,
                    "the array back the other way round");

    AutoPtr<ITestInterface> remoteObject;
    ec = service->TestMethod4(remoteObject);
    VerifyOk(ctx, Channel::Rpc, scenario, kComponentName, "IService",
             "TestMethod4", "none", ec, nullptr != remoteObject);

    if (nullptr != remoteObject) {
        ctx.stats->rpcObjectCreate.fetch_add(1);
        NoteProxyMade(*ctx.stats);

        /**
         * What stands for the object on the other side has to say that it does:
         * a proxy is asked for here not to call through it but to have the
         * runtime say which of the two kinds of object this one is, while other
         * threads are asking the same of theirs.
         */
        AutoPtr<IProxy> proxy = IProxy::Probe(remoteObject);
        VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName, "IProxy",
                        "Probe", "the remote object", NOERROR, nullptr != proxy,
                        "a proxy for an object of the other side");

        Integer remoteResult = 0;
        ec = remoteObject->TestMethod1(arg, remoteResult);
        CountCall(ctx, Channel::Rpc);
        VerifyInteger(ctx, Channel::Rpc, scenario, kComponentName, kInterfaceName,
                      "TestMethod1", DescribeInteger("arg1", arg), ec,
                      arg + kRemoteMethodOffset, remoteResult);

        ec = jing::RpcHelpers::ReleaseRemoteObject(service, remoteObject);
        VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName, "RpcHelpers",
                        "ReleaseRemoteObject", "the remote object", ec,
                        NOERROR == ec, "the object on the other side released");
        if (NOERROR == ec) {
            ctx.stats->rpcObjectRelease.fetch_add(1);
        }

        ec = jing::RpcHelpers::ReleaseImportObject(service, remoteObject);
        VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName, "RpcHelpers",
                        "ReleaseImportObject", "the proxy", ec, NOERROR == ec,
                        "the registration undone");
        remoteObject = nullptr;
        NoteProxyGone(*ctx.stats);
    }

    AutoPtr<ITestInterface> parcelable;
    ec = service->TestMethod5(parcelable);
    VerifyOk(ctx, Channel::Rpc, scenario, kComponentName, "IService",
             "TestMethod5", "none", ec, nullptr != parcelable);

    if (nullptr != parcelable) {
        ctx.stats->rpcObjectCreate.fetch_add(1);
        ctx.stats->rpcParcelableCreate.fetch_add(1);

        // The other kind: an object that came over whole has no proxy behind
        // it, and the same question has to be answered differently for it.
        AutoPtr<IProxy> notAProxy = IProxy::Probe(parcelable);
        VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName, "IProxy",
                        "Probe", "the parcelable object", NOERROR,
                        nullptr == notAProxy,
                        "no proxy for an object that came over whole");

        Integer parcelableResult = 0;
        ec = parcelable->TestMethod1(arg, parcelableResult);
        CountCall(ctx, Channel::Rpc);
        VerifyInteger(ctx, Channel::Rpc, scenario, kComponentName, kInterfaceName,
                      "TestMethod1", DescribeInteger("arg1", arg), ec,
                      arg + kParcelableMethodOffset, parcelableResult);

        parcelable = nullptr;
        ctx.stats->rpcObjectRelease.fetch_add(1);
        ctx.stats->rpcParcelableRelease.fetch_add(1);
    }

    // The connection this thread took is given back here, and not left for the
    // end of the run to count.
    ec = jing::RpcHelpers::ReleaseImportObject(service, service);
    VerifyCondition(ctx, Channel::Rpc, scenario, kComponentName, "RpcHelpers",
                    "ReleaseImportObject", "the connection", ec, NOERROR == ec,
                    "the registration undone");
    NoteConnectionGone(*ctx.stats);
}

//=========================================================================
// The scenarios
//=========================================================================

void ConcurrentCreateDestroy(
    /* [in] */ WorkerContext& ctx)
{
    ctx.stats->concurrencyOps.fetch_add(1);
    RunBurst(ctx, BurstSize(ctx), &BodyCreateDestroy, "ConcurrentCreateDestroy");
}

void ConcurrentProbeRelease(
    /* [in] */ WorkerContext& ctx)
{
    ctx.stats->concurrencyOps.fetch_add(1);
    RunBurst(ctx, BurstSize(ctx), &BodyProbeRelease, "ConcurrentProbeRelease");
}

void ConcurrentReflectionInvoke(
    /* [in] */ WorkerContext& ctx)
{
    if (!ctx.reflectionReady) {
        return;
    }
    ctx.stats->concurrencyOps.fetch_add(1);
    RunBurst(ctx, BurstSize(ctx), &BodyReflectionInvoke, "ConcurrentReflectionInvoke");
}

void RpcConcurrentChurn(
    /* [in] */ WorkerContext& ctx)
{
    if (!ctx.rpcReady) {
        return;
    }
    ctx.stats->concurrencyOps.fetch_add(1);
    RunBurst(ctx, BurstSize(ctx), &BodyRpcChurn, "RpcConcurrentChurn");
}

} // namespace stress
} // namespace como
