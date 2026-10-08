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
 * The bench of the two paths this runtime spends its time on: a call made
 * through reflection, and a call made to another object - in this process
 * or in another one.
 *
 * Both are timed one layer at a time, because the number that matters is
 * not what a call costs but what each thing done on the way to it costs:
 *
 *   direct            the C++ call, with nothing of the runtime near it
 *   reflection        metadata -> argument list -> the call -> the answer
 *   reflection, list  the same, the list made once and used again
 *   local RPC         a request written into a parcel, answered in process
 *   remote RPC        the same request, answered by another process
 *
 * The difference between two rows is what the layer between them costs,
 * and that is the only thing an optimization can be measured against.
 *
 * Three things are asked of every row: how long it takes (average and the
 * tail, because a path that is fast on average and slow at the tail is a
 * path that cannot be used), how many allocations it makes (counted here,
 * in the allocator of this process, so what is counted is every allocation
 * of the call and not the ones this file writes), and what it does when
 * several threads ask for it at once.
 *
 * Remote rows need a service to answer them: they are run when BENCH_RPC
 * is set, and left out - and said to be left out - when it is not.
 *
 * The wide row asks for one of the components of the RPC tests, so what
 * this program is started with has to let the runtime find them: LIB_PATH
 * with the directory holding RPCTestUnit.so in it, next to libcore.so,
 * or no CService is made and the row is left out.
 *
 * What is timed is written on stderr; the services and this program's own
 * logging go to stdout.
 */

#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "RPCTestUnit.h"

#include <comoapi.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <comorpc.h>
#include <ServiceManager.h>
#include <comolog.h>

#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>
#include <vector>

using namespace como;
using como::core::CInteger;
using como::core::CID_CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::test::rpc::CService;
using como::test::rpc::CID_CService;
using como::test::rpc::IID_IService;
using como::test::rpc::IService;

//-------------------------------------------------------------------------
// Counting the allocator of this process.
//
// These are the definitions every allocation in this process is answered
// by, the ones of the library included: a symbol of the program itself is
// found before the one of a shared object it is linked with. What is asked
// of the real allocator is asked through RTLD_NEXT, which is the next one
// in the order - the one of libc - and not by name, which would be this
// one again.
//-------------------------------------------------------------------------

namespace {

std::atomic<long long> gAllocCount(0);
std::atomic<long long> gFreeCount(0);
std::atomic<long long> gAllocBytes(0);
std::atomic<int>       gCounting(0);

using MallocFn  = void* (*)(size_t);
using CallocFn  = void* (*)(size_t, size_t);
using ReallocFn = void* (*)(void*, size_t);
using FreeFn    = void (*)(void*);

MallocFn  realMalloc  = nullptr;
CallocFn  realCalloc  = nullptr;
ReallocFn realRealloc = nullptr;
FreeFn    realFree    = nullptr;

void AllocatorInit()
{
    if (nullptr != realMalloc) {
        return;
    }
    realMalloc  = reinterpret_cast<MallocFn>(dlsym(RTLD_NEXT, "malloc"));
    realCalloc  = reinterpret_cast<CallocFn>(dlsym(RTLD_NEXT, "calloc"));
    realRealloc = reinterpret_cast<ReallocFn>(dlsym(RTLD_NEXT, "realloc"));
    realFree    = reinterpret_cast<FreeFn>(dlsym(RTLD_NEXT, "free"));
}

} // namespace

extern "C" {

void* malloc(size_t size)
{
    AllocatorInit();
    void* p = realMalloc(size);
    if (nullptr != p) {
        if (gCounting.load(std::memory_order_relaxed)) {
            gAllocCount.fetch_add(1, std::memory_order_relaxed);
            gAllocBytes.fetch_add((long long)size, std::memory_order_relaxed);
        }
    }
    return p;
}

void* calloc(size_t n, size_t size)
{
    AllocatorInit();
    void* p = realCalloc(n, size);
    if (nullptr != p) {
        if (gCounting.load(std::memory_order_relaxed)) {
            gAllocCount.fetch_add(1, std::memory_order_relaxed);
            gAllocBytes.fetch_add((long long)(n * size), std::memory_order_relaxed);
        }
    }
    return p;
}

void* realloc(void* old, size_t size)
{
    AllocatorInit();
    void* p = realRealloc(old, size);
    if (nullptr != p) {
        if (gCounting.load(std::memory_order_relaxed)) {
            gAllocCount.fetch_add(1, std::memory_order_relaxed);
            if (nullptr != old) {
                gFreeCount.fetch_add(1, std::memory_order_relaxed);
            }
        }
    }
    return p;
}

void free(void* p)
{
    AllocatorInit();
    if (nullptr != p) {
        if (gCounting.load(std::memory_order_relaxed)) {
            gFreeCount.fetch_add(1, std::memory_order_relaxed);
        }
    }
    realFree(p);
}

} // extern "C"

namespace {

//-------------------------------------------------------------------------

struct Row
{
    std::string what;
    double      avg;
    double      p50;
    double      p95;
    double      p99;
    double      allocs;
    long long   bytes;
};

long long NowNs()
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
}

/**
 * One row: `body` run `iterations` times, timed every time, with the
 * allocator counted over the whole of it. The first thousand runs are what
 * warms the path - metadata built, connections made - and are not timed.
 */
template<typename Body>
Row Measure(const std::string& what, int iterations, Body body)
{
    const int warmup = (iterations > 1000) ? 1000 : 0;
    for (int i = 0;  i < warmup;  i++) {
        body(i);
    }

    std::vector<double> samples;
    samples.reserve(iterations);

    const long long allocsBefore = gAllocCount.load();
    const long long bytesBefore  = gAllocBytes.load();

    for (int i = 0;  i < iterations;  i++) {
        long long began = NowNs();
        body(i);
        long long ended = NowNs();
        samples.push_back(static_cast<double>(ended - began));
    }

    const long long allocs = gAllocCount.load() - allocsBefore;
    const long long bytes  = gAllocBytes.load() - bytesBefore;

    std::sort(samples.begin(), samples.end());

    Row r;
    r.what   = what;
    r.avg    = 0.0;
    for (double s : samples) {
        r.avg += s;
    }
    r.avg    = samples.empty() ? 0.0 : r.avg / samples.size();
    r.p50    = samples.empty() ? 0.0 : samples[samples.size() * 50 / 100];
    r.p95    = samples.empty() ? 0.0 : samples[samples.size() * 95 / 100];
    r.p99    = samples.empty() ? 0.0 : samples[samples.size() * 99 / 100];
    r.allocs = samples.empty() ? 0.0 : (double)allocs / samples.size();
    r.bytes  = samples.empty() ? 0 : bytes / (long long)samples.size();
    return r;
}

void PrintRow(const Row& r)
{
    fprintf(stderr, "   %-26s %10.1f %10.1f %10.1f %10.1f %9.2f\n",
            r.what.c_str(), r.avg, r.p50, r.p95, r.p99, r.allocs);
}

void PrintHead()
{
    fprintf(stderr, "   %-26s %10s %10s %10s %10s %9s\n",
            "what", "avg ns", "p50", "p95", "p99", "allocs");
}

//-------------------------------------------------------------------------
// The object every layer is asked about: a boxed int, and the method of it
// that answers with the value.
//-------------------------------------------------------------------------

struct Target
{
    AutoPtr<IInterface> object;
    IInteger*           direct = nullptr;
    AutoPtr<IMetaMethod> method;
    Integer             interfaceIndex = 0;
    Integer             methodIndex = 0;
    AutoPtr<IStub>      stub;

    /**
     * The widest call there is among the components of this program:
     * TestMethod2 of IService, sixteen arguments in and sixteen out. It is
     * here because the method above cannot answer for it: a method of one
     * argument says nothing about what a call costs that has a list to lay
     * out, and laying the arguments out is the one thing in the middle of a
     * call that grows with the number of them.
     */
    AutoPtr<IInterface>  wideObject;
    AutoPtr<IMetaMethod> wideMethod;

    /**
     * A constructor, and the list it is called with. Making that list is the
     * same question a method's list is: asked of metadata once, answered for
     * every caller - and every caller used to be told the answer one at a
     * time.
     */
    AutoPtr<IMetaConstructor> ctor;

    bool SetUp()
    {
        if (FAILED(CInteger::New(7, IID_IInteger,
                                 reinterpret_cast<IInterface**>(&object))) ||
                                                    (nullptr == object)) {
            fprintf(stderr, "no CInteger could be made\n");
            return false;
        }

        direct = IInteger::Probe(object);
        if (nullptr == direct) {
            fprintf(stderr, "the object does not answer to IInteger\n");
            return false;
        }

        AutoPtr<IMetaCoclass> klass;
        if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, klass)) ||
                                                        (nullptr == klass)) {
            fprintf(stderr, "no metadata for CInteger\n");
            return false;
        }

        Integer interfaceNumber = 0;
        if (FAILED(klass->GetInterfaceNumber(interfaceNumber)) ||
                                                (interfaceNumber <= 0)) {
            fprintf(stderr, "CInteger declares no interface\n");
            return false;
        }

        Array<IMetaInterface*> interfaces(interfaceNumber);
        if (FAILED(klass->GetAllInterfaces(interfaces))) {
            return false;
        }

        for (Integer i = 0;  i < interfaceNumber;  i++) {
            if (nullptr == interfaces[i]) {
                continue;
            }
            Integer methodNumber = 0;
            if (FAILED(interfaces[i]->GetMethodNumber(methodNumber))) {
                continue;
            }
            for (Integer m = 0;  m < methodNumber;  m++) {
                AutoPtr<IMetaMethod> mm;
                if (FAILED(interfaces[i]->GetMethod(m, mm)) || (nullptr == mm)) {
                    continue;
                }
                String name;
                (void)mm->GetName(name);
                if (name.Equals("GetValue")) {
                    method = mm;
                    interfaceIndex = i;
                    methodIndex = m;
                    break;
                }
            }
            if (nullptr != method) {
                break;
            }
        }

        if (nullptr == method) {
            fprintf(stderr, "no \"GetValue\" in the metadata of CInteger\n");
            return false;
        }

        if (FAILED(CoCreateStub(object, RPCType::Local, stub)) ||
                                                        (nullptr == stub)) {
            fprintf(stderr, "no stub could be made for the object\n");
            return false;
        }

        SetUpWide();

        return true;
    }

    /**
     * Left unset when the wide call is not to be had - it is one more thing
     * this program needs of the runtime, and a bench that cannot make it can
     * still answer every other question it is asked.
     */
    void SetUpWide()
    {
        if (FAILED(CService::New(IID_IService,
                        reinterpret_cast<IInterface**>(&wideObject))) ||
                                                (nullptr == wideObject)) {
            fprintf(stderr, "no CService could be made\n");
            return;
        }

        AutoPtr<IMetaCoclass> klass;
        if (FAILED(CoGetCoclassMetadata(CID_CService, nullptr, klass)) ||
                                                        (nullptr == klass)) {
            fprintf(stderr, "no metadata for CService\n");
            return;
        }

        Integer interfaceNumber = 0;
        if (FAILED(klass->GetInterfaceNumber(interfaceNumber)) ||
                                                (interfaceNumber <= 0)) {
            return;
        }

        Array<IMetaInterface*> interfaces(interfaceNumber);
        if (FAILED(klass->GetAllInterfaces(interfaces))) {
            return;
        }

        for (Integer i = 0;  i < interfaceNumber;  i++) {
            if (nullptr == interfaces[i]) {
                continue;
            }
            Integer methodNumber = 0;
            if (FAILED(interfaces[i]->GetMethodNumber(methodNumber))) {
                continue;
            }
            for (Integer m = 0;  m < methodNumber;  m++) {
                AutoPtr<IMetaMethod> mm;
                if (FAILED(interfaces[i]->GetMethod(m, mm)) || (nullptr == mm)) {
                    continue;
                }
                String name;
                (void)mm->GetName(name);
                if (name.Equals("TestMethod2")) {
                    wideMethod = mm;
                    break;
                }
            }
            if (nullptr != wideMethod) {
                break;
            }
        }

        if (nullptr == wideMethod) {
            fprintf(stderr, "no \"TestMethod2\" in the metadata of CService\n");
        }

        Integer ctorNumber = 0;
        if (FAILED(klass->GetConstructorNumber(ctorNumber)) ||
                                                    (ctorNumber <= 0)) {
            return;
        }

        Array<IMetaConstructor*> ctors(ctorNumber);
        if (FAILED(klass->GetAllConstructors(ctors)) ||
                                                    (nullptr == ctors[0])) {
            fprintf(stderr, "no constructor in the metadata of CService\n");
            return;
        }
        ctor = ctors[0];
    }
};

/**
 * The request a proxy writes: a magic number, the place of the interface
 * in the stub, the place of the method in it, a clock - asked for on an
 * eight-byte boundary, so there is padding before it - and then whatever
 * the arguments come to.
 */
std::vector<Byte> MakeRequest(
    /* [in] */ Integer interfaceIndex,
    /* [in] */ Integer methodIndex)
{
    std::vector<Byte> request;

    auto putInteger = [&](Integer value) {
        for (Integer i = 0;  i < (Integer)sizeof(Integer);  i++) {
            request.push_back(static_cast<Byte>((value >> (i * 8)) & 0xFF));
        }
    };

    putInteger(RPC_MAGIC_NUMBER);
    putInteger(interfaceIndex);
    putInteger(methodIndex);

    while ((request.size() % 8) != 0) {
        request.push_back(static_cast<Byte>(0));
    }
    for (Integer i = 0;  i < (Integer)sizeof(Long);  i++) {
        request.push_back(static_cast<Byte>(0x5A));
    }

    return request;
}

//-------------------------------------------------------------------------

int EnvInt(const char* name, int fallback)
{
    const char* value = getenv(name);
    if ((nullptr == value) || (0 == value[0])) {
        return fallback;
    }
    return atoi(value);
}

} // namespace

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;

    AllocatorInit();

    const int iterations = EnvInt("BENCH_ITERATIONS", 20000);
    const int threads    = EnvInt("BENCH_THREADS", 0);
    const bool remote    = (nullptr != getenv("BENCH_RPC"));

    /**
     * The runtime writes a line for every call at the level it is built
     * at, and that is what a bench would be measuring if it were left on:
     * what is asked for here is the cost of the path.
     */
    if (nullptr == getenv("BENCH_LOG")) {
        Logger::SetLevel(Logger::ERROR);
    }

    Target target;
    if (! target.SetUp()) {
        return 1;
    }

    /**
     * The report is written to stderr because the runtime logs to stdout: if
     * that stream cannot be sent away, the two come out mixed together.
     */
    if (nullptr == freopen("/dev/null", "w", stdout)) {
        fprintf(stderr, "bench: stdout was not sent to /dev/null, so the"
                        " runtime's own logging will stand in the report\n");
    }

    fprintf(stderr, "\n== one thread, %d iterations of each ==\n", iterations);
    PrintHead();

    gCounting.store(1);

    Integer sink = 0;

    std::vector<Row> rows;

    rows.push_back(Measure("direct", iterations, [&](int) {
        Integer value = 0;
        target.direct->GetValue(value);
        sink += value;
    }));

    rows.push_back(Measure("reflection, a list each", iterations, [&](int) {
        AutoPtr<IArgumentList> list;
        if (FAILED(target.method->CreateArgumentList(list)) ||
                                                    (nullptr == list)) {
            return;
        }
        Integer value = 0;
        (void)list->SetOutputArgumentOfInteger(0, reinterpret_cast<HANDLE>(&value));
        (void)target.method->Invoke(target.object, list);
        sink += value;
    }));

    AutoPtr<IArgumentList> reused;
    if (FAILED(target.method->CreateArgumentList(reused)) || (nullptr == reused)) {
        fprintf(stderr, "no argument list could be made\n");
        return 1;
    }

    rows.push_back(Measure("reflection, one list", iterations, [&](int) {
        Integer value = 0;
        (void)reused->SetOutputArgumentOfInteger(0, reinterpret_cast<HANDLE>(&value));
        (void)target.method->Invoke(target.object, reused);
        sink += value;
    }));

    /**
     * The same question put to a method that has a list worth laying out:
     * thirty-two arguments, sixteen of them floating point. What the three
     * rows above cost is the same whatever the method's parameters are -
     * they are made of one argument - and this is the row that moves when
     * something in the middle of a call is done once per argument.
     */
    struct WideOut
    {
        Integer r1;  Long    r2;  Boolean r3;  Char  r4;  Short r5;
        Double  r6;  Float   r7;  Integer r8;  Float r9;  Double r10;
        Double  r11; Float   r12; Float   r13; Double r14; Double r15;
        Float   r16;
    } wide;

    AutoPtr<IArgumentList> wideList;
    if (nullptr != target.wideMethod) {
        if (FAILED(target.wideMethod->CreateArgumentList(wideList)) ||
                                                    (nullptr == wideList)) {
            fprintf(stderr, "   (no argument list could be made for"
                            " TestMethod2)\n");
        }
        else {
            /**
             * The arguments are put in once and not timed: what is asked
             * here is what the call made with them costs, and the sixteen
             * in are the same every time. What they are is what
             * Service.cdl declares them to be, in its order.
             */
            (void)wideList->SetInputArgumentOfInteger(0, 1);
            (void)wideList->SetInputArgumentOfLong(1, 2);
            (void)wideList->SetInputArgumentOfBoolean(2, true);
            (void)wideList->SetInputArgumentOfChar(3, 'c');
            (void)wideList->SetInputArgumentOfShort(4, 5);
            (void)wideList->SetInputArgumentOfDouble(5, 6.0);
            (void)wideList->SetInputArgumentOfFloat(6, 7.0f);
            (void)wideList->SetInputArgumentOfInteger(7, 8);
            (void)wideList->SetInputArgumentOfFloat(8, 9.0f);
            (void)wideList->SetInputArgumentOfDouble(9, 10.0);
            (void)wideList->SetInputArgumentOfDouble(10, 11.0);
            (void)wideList->SetInputArgumentOfFloat(11, 12.0f);
            (void)wideList->SetInputArgumentOfFloat(12, 13.0f);
            (void)wideList->SetInputArgumentOfDouble(13, 14.0);
            (void)wideList->SetInputArgumentOfDouble(14, 15.0);
            (void)wideList->SetInputArgumentOfFloat(15, 16.0f);

            (void)wideList->SetOutputArgumentOfInteger(16,
                                        reinterpret_cast<HANDLE>(&wide.r1));
            (void)wideList->SetOutputArgumentOfLong(17,
                                        reinterpret_cast<HANDLE>(&wide.r2));
            (void)wideList->SetOutputArgumentOfBoolean(18,
                                        reinterpret_cast<HANDLE>(&wide.r3));
            (void)wideList->SetOutputArgumentOfChar(19,
                                        reinterpret_cast<HANDLE>(&wide.r4));
            (void)wideList->SetOutputArgumentOfShort(20,
                                        reinterpret_cast<HANDLE>(&wide.r5));
            (void)wideList->SetOutputArgumentOfDouble(21,
                                        reinterpret_cast<HANDLE>(&wide.r6));
            (void)wideList->SetOutputArgumentOfFloat(22,
                                        reinterpret_cast<HANDLE>(&wide.r7));
            (void)wideList->SetOutputArgumentOfInteger(23,
                                        reinterpret_cast<HANDLE>(&wide.r8));
            (void)wideList->SetOutputArgumentOfFloat(24,
                                        reinterpret_cast<HANDLE>(&wide.r9));
            (void)wideList->SetOutputArgumentOfDouble(25,
                                        reinterpret_cast<HANDLE>(&wide.r10));
            (void)wideList->SetOutputArgumentOfDouble(26,
                                        reinterpret_cast<HANDLE>(&wide.r11));
            (void)wideList->SetOutputArgumentOfFloat(27,
                                        reinterpret_cast<HANDLE>(&wide.r12));
            (void)wideList->SetOutputArgumentOfFloat(28,
                                        reinterpret_cast<HANDLE>(&wide.r13));
            (void)wideList->SetOutputArgumentOfDouble(29,
                                        reinterpret_cast<HANDLE>(&wide.r14));
            (void)wideList->SetOutputArgumentOfDouble(30,
                                        reinterpret_cast<HANDLE>(&wide.r15));
            (void)wideList->SetOutputArgumentOfFloat(31,
                                        reinterpret_cast<HANDLE>(&wide.r16));

            rows.push_back(Measure("reflection, 32 arguments", iterations,
                                                                [&](int) {
                (void)target.wideMethod->Invoke(target.wideObject, wideList);
                sink += wide.r1;
            }));
        }
    }

    /**
     * The list of a constructor: made from the same answer, asked of the
     * metadata in the same way, and - since the first caller - copied off a
     * model this constructor keeps. What is timed is only the making of the
     * list, which is the part that stands between every caller and the
     * object; creating the object itself is another question, and a much
     * more expensive one.
     */
    if (nullptr != target.ctor) {
        rows.push_back(Measure("constructor, a list", iterations, [&](int) {
            AutoPtr<IArgumentList> list;
            if (FAILED(target.ctor->CreateArgumentList(list)) ||
                                                    (nullptr == list)) {
                return;
            }
            sink += 1;
        }));
    }

    std::vector<Byte> request = MakeRequest(target.interfaceIndex,
                                            target.methodIndex);

    rows.push_back(Measure("local RPC, fresh parcels", iterations, [&](int) {
        AutoPtr<IParcel> argParcel, resParcel;
        if (FAILED(CoCreateParcel(RPCType::Local, argParcel)) ||
                                        FAILED(CoCreateParcel(RPCType::Local, resParcel))) {
            return;
        }
        (void)argParcel->SetData(reinterpret_cast<HANDLE>(request.data()),
                                 (Long)request.size());
        (void)target.stub->Invoke(argParcel, resParcel);
    }));

    AutoPtr<IParcel> argKept, resKept;
    (void)CoCreateParcel(RPCType::Local, argKept);
    (void)CoCreateParcel(RPCType::Local, resKept);

    rows.push_back(Measure("local RPC, parcels reused", iterations, [&](int) {
        (void)argKept->SetData(reinterpret_cast<HANDLE>(request.data()),
                               (Long)request.size());
        (void)target.stub->Invoke(argKept, resKept);
    }));

    if (remote) {
        AutoPtr<IInterface> obj;
        ECode ec = jing::ServiceManager::GetInstance()->GetService(
                                                    String("rpcservice"), obj);
        AutoPtr<IService> service = IService::Probe(obj);
        if (nullptr == service) {
            fprintf(stderr, "   (no \"rpcservice\" answered: 0x%08x)\n", ec);
        }
        else {
            Integer value = -1;
            (void)service->TestMethod1(9, value);      // the way in, untimed

            rows.push_back(Measure("remote RPC", iterations, [&](int i) {
                Integer result = -1;
                (void)service->TestMethod1(i, result);
                sink += result;
            }));
        }
    }

    for (const Row& r : rows) {
        PrintRow(r);
    }

    //---------------------------------------------------------------------
    // What a parcel costs to write and to read, by the size of what is
    // put into it: a small message is almost all header, and a large one
    // is almost all copy, so the two are not the same question.
    //---------------------------------------------------------------------

    fprintf(stderr, "\n== one parcel, written and read back ==\n");
    PrintHead();

    std::vector<Row> parcelRows;

    /**
     * The bytes of an array are held the way every array of the runtime
     * holds them: in the buffer of a `Triple`, which is counted, because
     * a copy of a Triple is another holder of the very same bytes and not
     * a copy of them.
     */
    std::vector<Long> sizes;
    std::vector<Triple> arrays;
    std::vector<String> texts;

    for (Long size : { (Long)0, (Long)16, (Long)1024,
                                        (Long)65536, (Long)1048576 }) {
        sizes.push_back(size);

        Triple t;
        t.AllocData(size);
        if ((nullptr != t.mData) && (size > 0)) {
            memset(t.mData, 0x5A, (size_t)size);
        }
        t.mSize = size;
        t.mType = TypeKind::Byte;
        arrays.push_back(t);

        texts.push_back(String(std::string((size_t)size, 'x').c_str()));
    }

    for (size_t i = 0;  i < sizes.size();  i++) {
        std::string what = "Array<Byte> of " + std::to_string(sizes[i]);
        parcelRows.push_back(Measure(what.c_str(), iterations, [&](int) {
            AutoPtr<IParcel> parcel;
            if (FAILED(CoCreateParcel(RPCType::Local, parcel))) {
                return;
            }
            (void)parcel->WriteArray(arrays[i]);
            (void)parcel->SetDataPosition(0);
            Triple back;
            back.mData = nullptr;
            back.mSize = 0;
            back.mType = TypeKind::Unknown;
            (void)parcel->ReadArray(&back);
            back.FreeData();
        }));

        std::string whatString = "String of " + std::to_string(sizes[i]);
        parcelRows.push_back(Measure(whatString.c_str(), iterations, [&](int) {
            AutoPtr<IParcel> parcel;
            if (FAILED(CoCreateParcel(RPCType::Local, parcel))) {
                return;
            }
            (void)parcel->WriteString(texts[i]);
            (void)parcel->SetDataPosition(0);
            String back;
            (void)parcel->ReadString(back);
        }));
    }

    parcelRows.push_back(Measure("Integer", iterations, [&](int i) {
        AutoPtr<IParcel> parcel;
        if (FAILED(CoCreateParcel(RPCType::Local, parcel))) {
            return;
        }
        (void)parcel->WriteInteger(i);
        (void)parcel->SetDataPosition(0);
        Integer back = 0;
        (void)parcel->ReadInteger(back);
    }));

    for (const Row& r : parcelRows) {
        PrintRow(r);
    }

    for (Triple& t : arrays) {
        t.FreeData();
    }

    gCounting.store(0);

    //---------------------------------------------------------------------
    // Several threads asking for the same thing: what is measured is what
    // the path answers with when the lock, the cache line or the one
    // thread that serves it is what everybody is waiting for.
    //---------------------------------------------------------------------

    if (threads > 0) {
        fprintf(stderr, "\n== %d threads at once, each asking as fast as it"
                        " is answered ==\n", threads);
        fprintf(stderr, "   %-26s %10s %10s %10s\n",
                "what", "ns/call", "calls/s", "p99 ns");

        struct Threaded
        {
            const char* what;
            double      ns;
            double      perSecond;
            double      p99;
        };

        auto Run = [&](const char* what, int rounds,
                       std::function<void(int)> body) -> Threaded {
            std::vector<std::vector<double>> samples(threads);
            std::atomic<int> ready(0);

            long long began = NowNs();

            std::vector<std::thread> crowd;
            for (int t = 0;  t < threads;  t++) {
                crowd.emplace_back([&, t]() {
                    ready.fetch_add(1);
                    while (ready.load() < threads) {
                        ;
                    }
                    for (int n = 0;  n < rounds;  n++) {
                        long long one = NowNs();
                        body(t);
                        samples[t].push_back(
                                static_cast<double>(NowNs() - one));
                    }
                });
            }
            for (std::thread& one : crowd) {
                one.join();
            }

            long long took = NowNs() - began;

            std::vector<double> all;
            for (auto& one : samples) {
                all.insert(all.end(), one.begin(), one.end());
            }
            std::sort(all.begin(), all.end());

            Threaded r;
            r.what = what;
            r.ns   = took / (double)(threads * rounds);
            r.perSecond = (threads * rounds) * 1000000000.0 / (double)took;
            r.p99  = all.empty() ? 0.0 : all[all.size() * 99 / 100];
            return r;
        };

        const int rounds = iterations / 4 > 0 ? iterations / 4 : 100;

        std::vector<Threaded> threaded;

        threaded.push_back(Run("reflection, own list", rounds, [&](int) {
            AutoPtr<IArgumentList> list;
            if (FAILED(target.method->CreateArgumentList(list)) ||
                                                    (nullptr == list)) {
                return;
            }
            Integer value = 0;
            (void)list->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&value));
            (void)target.method->Invoke(target.object, list);
        }));

        threaded.push_back(Run("reflection, one list", rounds, [&](int) {
            Integer value = 0;
            (void)reused->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&value));
            (void)target.method->Invoke(target.object, reused);
        }));

        if (nullptr != target.ctor) {
            threaded.push_back(Run("constructor, a list", rounds, [&](int) {
                AutoPtr<IArgumentList> list;
                (void)target.ctor->CreateArgumentList(list);
            }));
        }

        threaded.push_back(Run("local RPC, fresh parcels", rounds, [&](int) {
            AutoPtr<IParcel> argParcel, resParcel;
            if (FAILED(CoCreateParcel(RPCType::Local, argParcel)) ||
                                FAILED(CoCreateParcel(RPCType::Local, resParcel))) {
                return;
            }
            (void)argParcel->SetData(reinterpret_cast<HANDLE>(request.data()),
                                     (Long)request.size());
            (void)target.stub->Invoke(argParcel, resParcel);
        }));

        if (remote) {
            AutoPtr<IInterface> obj;
            (void)jing::ServiceManager::GetInstance()->GetService(
                                                    String("rpcservice"), obj);
            AutoPtr<IService> service = IService::Probe(obj);
            if (nullptr != service) {
                threaded.push_back(Run("remote RPC", rounds / 10 > 0 ?
                                            rounds / 10 : 10, [&](int i) {
                    Integer result = -1;
                    (void)service->TestMethod1(i, result);
                }));
            }
        }

        for (const Threaded& r : threaded) {
            fprintf(stderr, "   %-26s %10.1f %10.0f %10.1f\n",
                    r.what, r.ns, r.perSecond, r.p99);
        }
    }

    fprintf(stderr, "\n(sink %d, so that nothing above is taken out by the"
                    " compiler)\n\n", (int)sink);
    return 0;
}
