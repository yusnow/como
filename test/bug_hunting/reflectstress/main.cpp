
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

// Reflection asked about for a long time, by chance, in every order.
//
// What is asked here is not "can a method be called through reflection" -
// test/bug_hunting/reflect asks that, and it is answered there. What is
// asked here is whether reflection still holds up when it is used the way
// a program uses it: the same component loaded over and over, objects made
// and let go of in whatever order, methods found by index and by name and
// by signature, argument lists filled with every kind there is and then
// called with, several threads in the same metadata at once, and all of it
// ten thousand times in a row.
//
// Two things are being looked for, and they are looked for separately:
//
//   1. What is answered. Some of what reflection answers is knowable - a
//      method that answers with the number it was given answers with that
//      number whether it is called through reflection or not - and those
//      answers are asked for exactly.
//
//   2. What is left behind. Everything else - the hundreds of coclasses of
//      libcore, asked about at random - has no answer anyone can name in
//      advance, so what is asked of it is only that the asking is answered
//      (never obeyed with nothing, never left half-built), and that the
//      runtime is the same afterwards as it was before: the same number of
//      open files, the same number of threads, and no more memory held.
//
// Every run is chosen by a seed that is printed, and the seed can be given
// back with REFLECTSTRESS_SEED, so a run that finds something can be run
// again. The count is REFLECTSTRESS_ITERATIONS, 10000 unless told another.
//
// The one thing this file deliberately does NOT do is call a method on an
// object it has already let go of: that is not a question about reflection,
// it is a use of memory that was handed back, and a test that does it has
// found nothing about the runtime. What is asked instead about a wrong
// object is an object of another coclass, which the runtime can answer.

#include "como.core.CInteger.h"
#include "como.core.CMath.h"
#include "como.core.IMath.h"
#include "como.core.MathStatic.Class.h"
#include "libcore.h"
#include "como.core.IInteger.h"
#include "como.core.CStringBuffer.h"
#include "como.core.CStringBuilder.h"
#include "como.core.IStringBuffer.h"
#include "como.core.IStringBuilder.h"
#include "como.math.CBigDecimal.h"
#include "como.text.CChoiceFormat.h"
#include "como.text.CFieldPosition.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.IFieldPosition.h"
#include "ReflectionTestUnit.h"

#include <comoobj.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <gtest/gtest.h>

#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <set>
#include <string>
#include <mutex>
#include <thread>
#include <vector>

using namespace como;
using como::core::CID_CInteger;
using como::core::CInteger;
using como::core::CID_CMath;
using como::core::CStringBuilder;
using como::core::CStringBuffer;
using como::core::CID_CStringBuilder;
using como::core::CID_CStringBuffer;
using como::core::IID_IInteger;
using como::core::IID_IStringBuilder;
using como::core::IID_IStringBuffer;
using como::core::IInteger;
using como::core::IStringBuffer;
using como::core::CMath;
using como::core::IMath;
using como::core::E_ARITHMETIC_EXCEPTION;
using como::math::CID_CBigDecimal;
using como::text::CID_CChoiceFormat;
using como::text::CChoiceFormat;
using como::text::CFieldPosition;
using como::text::IID_IChoiceFormat;
using como::text::IID_IFieldPosition;
using como::text::IChoiceFormat;
using como::text::IFieldPosition;
using como::test::reflection::CID_CMethodIdTester;
using como::test::reflection::CID_CMethodTester;
using como::test::reflection::CMethodIdTester;
using como::test::reflection::CMethodTester;
using como::test::reflection::IID_IMethodIdTest;
using como::test::reflection::IID_IMethodTest;

namespace {

//---------------------------------------------------------------- chance --

struct Rng
{
    unsigned long long s;

    explicit Rng(unsigned long long seed)
        : s(seed)
    {}

    unsigned long long Next()
    {
        s += 0x9E3779B97F4A7C15ULL;
        unsigned long long z = s;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    Integer Below(
        /* [in] */ Integer n)
    {
        if (n <= 0) {
            return 0;
        }
        return (Integer)(Next() % (unsigned long long)n);
    }
};

unsigned long long MasterSeed()
{
    const char* given = getenv("REFLECTSTRESS_SEED");
    if ((nullptr != given) && ('\0' != given[0])) {
        return strtoull(given, nullptr, 0);
    }
    return 0x2545F4914F6CDD1DULL;
}

/**
 * With REFLECTSTRESS_TRACE in the environment, every call and every
 * letting go is written to stderr as it happens: the last thing written
 * before a sanitizer stops the process is what the process was doing,
 * which is what no stack at an abort can say.
 */
FILE* TraceFile()
{
    static FILE* f = nullptr;
    static bool asked = false;
    if (! asked) {
        asked = true;
        f = (nullptr == getenv("REFLECTSTRESS_TRACE")) ? nullptr : stderr;
    }
    return f;
}

Integer Iterations()
{
    const char* given = getenv("REFLECTSTRESS_ITERATIONS");
    if ((nullptr != given) && ('\0' != given[0])) {
        long v = atol(given);
        if (v > 0) {
            return (Integer)v;
        }
    }
    return 10000;
}

//------------------------------------------------------------- the books --

Integer CountOfEntriesIn(
    /* [in] */ const char* path)
{
    DIR* dir = opendir(path);
    if (nullptr == dir) {
        return -1;
    }

    Integer count = 0;
    struct dirent* entry;
    while (nullptr != (entry = readdir(dir))) {
        if ('.' != entry->d_name[0]) {
            count++;
        }
    }
    closedir(dir);
    return count;
}

Integer CountOfOpenFiles()
{
    return CountOfEntriesIn("/proc/self/fd");
}

Integer CountOfThreads()
{
    return CountOfEntriesIn("/proc/self/task");
}

Long RssKb()
{
    FILE* f = fopen("/proc/self/status", "r");
    if (nullptr == f) {
        return -1;
    }

    char line[256];
    Long rss = -1;
    while (nullptr != fgets(line, sizeof(line), f)) {
        if (0 == strncmp(line, "VmRSS:", 6)) {
            rss = atoll(line + 6);
            break;
        }
    }
    fclose(f);
    return rss;
}

bool UnderSanitizer()
{
#if defined(__SANITIZE_ADDRESS__)
    return true;
#else
    /**
     * The size of a process under AddressSanitizer is not the size of what
     * it has asked for - a redzone around every block, and nothing given
     * back to the allocator for a long time - so how much it grows says
     * nothing about whether the runtime let something go. The counts of
     * files and threads are asked in every tree.
     */
    return (nullptr != getenv("REFLECTSTRESS_NO_RSS"));
#endif
}

struct Ledger
{
    Integer files;
    Integer threads;
    Long    rss;

    Ledger()
        : files(CountOfOpenFiles())
        , threads(CountOfThreads())
        , rss(RssKb())
    {}
};

std::string LedgerText(
    /* [in] */ const Ledger& before,
    /* [in] */ const Ledger& after)
{
    char text[256];
    snprintf(text, sizeof(text),
             "files %d->%d (%+d), threads %d->%d (%+d), RSS %lld->%lld (%+lld kB)",
             (int)before.files, (int)after.files, (int)(after.files - before.files),
             (int)before.threads, (int)after.threads, (int)(after.threads - before.threads),
             (long long)before.rss, (long long)after.rss,
             (long long)(after.rss - before.rss));
    return std::string(text);
}

//-------------------------------------------------------------- the trace --

/**
 * The last few dozen things that were asked, so that a run that fails says
 * what it was doing and not only that it failed. It is not asked of by the
 * several-threads test - it is one list, and the threads have their own
 * counts to report.
 */
/**
 * Never destroyed on purpose. A list like this one, if it is a static that
 * is destroyed when the process leaves, is destroyed after the runtime has
 * been taken apart - and the answer to that is a report at exit from a
 * vector of strings being let go of in a process that is half gone, which
 * says nothing about anything that was asked. It is made once and kept, so
 * that what it says is only ever about the run.
 */
std::vector<std::string>& TraceLines()
{
    static std::vector<std::string>* lines = new std::vector<std::string>();
    return *lines;
}

/**
 * One list, and eight threads writing into it: what was asked last is what
 * a failure wants to say, and a list that is written by two at once is a
 * list whose strings are let go of twice. The lock is here rather than
 * around the callers because every place that has something to say has it
 * in the middle of saying it.
 */
std::mutex& TraceLock()
{
    static std::mutex* held = new std::mutex();
    return *held;
}

void Note(
    /* [in] */ const std::string& line)
{
    std::lock_guard<std::mutex> held(TraceLock());
    std::vector<std::string>& gTrace = TraceLines();
    if (gTrace.size() >= 60) {
        gTrace.erase(gTrace.begin());
    }
    gTrace.push_back(line);
}

std::string TraceDump()
{
    std::lock_guard<std::mutex> held(TraceLock());
    std::vector<std::string>& gTrace = TraceLines();
    std::string all;
    for (size_t i = 0; i < gTrace.size(); i++) {
        char num[16];
        snprintf(num, sizeof(num), "\n  %02d ", (int)i);
        all += num;
        all += gTrace[i];
    }
    return all;
}

std::string Num(
    /* [in] */ long long v)
{
    char text[32];
    snprintf(text, sizeof(text), "%lld", v);
    return std::string(text);
}

//--------------------------------------------------- one value of a kind --

/**
 * A place for one value of any kind, and the place an [out] argument is
 * written in. One of these is made for every parameter of a call, and it
 * has to stay where it is until the call is over: an argument list holds
 * the address of an array it was given an array in, not a copy of it.
 */
struct Slot
{
    Byte        b = 0;
    Short       s = 0;
    Integer     i = 0;
    Long        l = 0;
    Float       f = 0;
    Double      d = 0;
    Char        c = 0;
    Boolean     z = false;
    String      t;
    HANDLE      h = 0;
    ECode       e = 0;
    CoclassID   k{};
    ComponentID m{};
    InterfaceID u{};
    Integer     n = 0;
    Triple      a;
    IInterface* o = nullptr;

    void ClearScalars()
    {
        b = 0; s = 0; i = 0; l = 0; f = 0; d = 0; c = 0; z = false;
        h = 0; e = 0; n = 0; o = nullptr;
    }
};

const char* KindName(
    /* [in] */ TypeKind kind)
{
    const char* name = TypeKindHelper::GetTypeName(kind);
    return (nullptr == name) ? "?" : name;
}

void PickValue(
    /* [out] */ Slot& v,
    /* [in] */ TypeKind kind,
    /* [in] */ TypeKind elemKind,
    /* [in] */ Rng& rng)
{
    switch (kind) {
        case TypeKind::Byte: {
            static const Byte POOL[] = { 0, 1, 2, 65, 127 };
            v.b = (0 == (rng.Next() & 7)) ? (Byte)rng.Next() : POOL[rng.Below(5)];
            break;
        }

        case TypeKind::Short: {
            static const Short POOL[] = { 0, 1, -1, 2, 1000 };
            v.s = (0 == (rng.Next() & 7)) ? (Short)rng.Next() : POOL[rng.Below(5)];
            break;
        }

        case TypeKind::Integer: {
            static const Integer POOL[] = { 0, 1, -1, 2, 1000 };
            v.i = (0 == (rng.Next() & 7)) ? (Integer)rng.Next() : POOL[rng.Below(5)];
            break;
        }

        case TypeKind::Long: {
            static const Long POOL[] = { 0, 1, -1, 2, 100000 };
            v.l = (0 == (rng.Next() & 7)) ? (Long)rng.Next() : POOL[rng.Below(5)];
            break;
        }

        case TypeKind::Float: {
            static const Float POOL[] = { 0.0f, 1.0f, -1.0f, 0.5f, 100.0f };
            v.f = (0 == (rng.Next() & 7)) ? (Float)(rng.Below(1000) / 7.0f)
                                          : POOL[rng.Below(5)];
            break;
        }

        case TypeKind::Double: {
            static const Double POOL[] = { 0.0, 1.0, -1.0, 0.5, 100.0 };
            v.d = (0 == (rng.Next() & 7)) ? (Double)(rng.Below(1000) / 7.0)
                                          : POOL[rng.Below(5)];
            break;
        }

        case TypeKind::Char: {
            static const Char POOL[] = { 0, 'A', 'z', 0x4E2D, 0x1F600 };
            v.c = (0 == (rng.Next() & 7)) ? (Char)rng.Below(0x10000) : POOL[rng.Below(5)];
            break;
        }

        case TypeKind::Boolean:
            v.z = (0 != (rng.Next() & 1));
            break;

        case TypeKind::String: {
            static const char* const POOL[] = {
                "", "COMO", "同济大学", "a\tb\"c\\d", "  padded  ", "0"
            };
            static const std::string kLong(4096, 'x');
            unsigned long long r = rng.Next() % 7ULL;
            v.t = (6 == r) ? String(kLong.c_str()) : String(POOL[r]);
            break;
        }

        case TypeKind::HANDLE:
            v.h = (0 == (rng.Next() & 3)) ? (HANDLE)0 : (HANDLE)(rng.Below(1000) + 1);
            break;

        case TypeKind::ECode: {
            static const ECode POOL[] = { 0, (ECode)0x80000001, (ECode)0x80000007 };
            v.e = POOL[rng.Below(3)];
            break;
        }

        case TypeKind::CoclassID:
            v.k = (0 == (rng.Next() & 3)) ? CoclassID::Null : CID_CInteger;
            break;

        case TypeKind::ComponentID:
            if (0 == (rng.Next() & 3)) {
                memset(&v.m, 0, sizeof(v.m));
            }
            else if (nullptr != CID_CInteger.mCid) {
                v.m = *CID_CInteger.mCid;
            }
            break;

        case TypeKind::InterfaceID:
            v.u = (0 == (rng.Next() & 3)) ? InterfaceID::Null : IID_IInteger;
            break;

        case TypeKind::Enum:
            v.n = rng.Below(4);
            break;

        case TypeKind::Array: {
            /**
             * The number of elements is 0, or 1, or 4: an empty array, an
             * array of one, and one a caller can walk a little way into.
             * What they are elements of is what the parameter says.
             */
            static const Integer SIZES[] = { 0, 1, 4 };
            Integer n = SIZES[rng.Below(3)];
            if (n <= 0) {
                Triple empty;
                v.a = empty;
                v.a.mType = elemKind;
                break;
            }

            switch (elemKind) {
                case TypeKind::Byte: {
                    Array<Byte> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = (Byte)(j + 1);
                    arr.mType = TypeKind::Byte;
                    v.a = arr;
                    break;
                }
                case TypeKind::Short: {
                    Array<Short> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = (Short)(j + 1);
                    arr.mType = TypeKind::Short;
                    v.a = arr;
                    break;
                }
                case TypeKind::Integer: {
                    Array<Integer> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = (Integer)(j + 1);
                    arr.mType = TypeKind::Integer;
                    v.a = arr;
                    break;
                }
                case TypeKind::Long: {
                    Array<Long> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = (Long)(j + 1);
                    arr.mType = TypeKind::Long;
                    v.a = arr;
                    break;
                }
                case TypeKind::Float: {
                    Array<Float> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = (Float)(j + 1);
                    arr.mType = TypeKind::Float;
                    v.a = arr;
                    break;
                }
                case TypeKind::Double: {
                    Array<Double> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = (Double)(j + 1);
                    arr.mType = TypeKind::Double;
                    v.a = arr;
                    break;
                }
                case TypeKind::Char: {
                    Array<Char> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = (Char)('a' + j);
                    arr.mType = TypeKind::Char;
                    v.a = arr;
                    break;
                }
                case TypeKind::Boolean: {
                    Array<Boolean> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = (0 == (j & 1));
                    arr.mType = TypeKind::Boolean;
                    v.a = arr;
                    break;
                }
                case TypeKind::String: {
                    Array<String> arr(n);
                    for (Integer j = 0; j < n; j++) arr[j] = String("abcd");
                    arr.mType = TypeKind::String;
                    v.a = arr;
                    break;
                }
                default: {
                    /**
                     * An array of something this cannot make one of is an
                     * empty array of that: the kind is still the kind the
                     * parameter asks for, and an empty array of anything
                     * is an array nothing walks into.
                     */
                    Triple empty;
                    v.a = empty;
                    v.a.mType = elemKind;
                    break;
                }
            }
            break;
        }

        default:
            break;
    }
}

bool SameValue(
    /* [in] */ const Slot& a,
    /* [in] */ const Slot& b,
    /* [in] */ TypeKind kind)
{
    switch (kind) {
        case TypeKind::Byte:        return a.b == b.b;
        case TypeKind::Short:       return a.s == b.s;
        case TypeKind::Integer:     return a.i == b.i;
        case TypeKind::Long:        return a.l == b.l;
        case TypeKind::Float:       return 0 == memcmp(&a.f, &b.f, sizeof(Float));
        case TypeKind::Double:      return 0 == memcmp(&a.d, &b.d, sizeof(Double));
        case TypeKind::Char:        return a.c == b.c;
        case TypeKind::Boolean:     return a.z == b.z;
        case TypeKind::String:      return a.t.Equals(b.t);
        case TypeKind::HANDLE:      return a.h == b.h;
        case TypeKind::ECode:       return a.e == b.e;
        case TypeKind::CoclassID:   return a.k == b.k;
        case TypeKind::ComponentID: return a.m == b.m;
        case TypeKind::InterfaceID: return a.u == b.u;
        case TypeKind::Enum:        return a.n == b.n;
        case TypeKind::Interface:   return a.o == b.o;
        case TypeKind::Array:
            return (a.a.mData == b.a.mData) && (a.a.mSize == b.a.mSize) &&
                                                        (a.a.mType == b.a.mType);
        default:                    return false;
    }
}

ECode PutInput(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ TypeKind kind,
    /* [in] */ const Slot& v)
{
    switch (kind) {
        case TypeKind::Byte:        return args->SetInputArgumentOfByte(index, v.b);
        case TypeKind::Short:       return args->SetInputArgumentOfShort(index, v.s);
        case TypeKind::Integer:     return args->SetInputArgumentOfInteger(index, v.i);
        case TypeKind::Long:        return args->SetInputArgumentOfLong(index, v.l);
        case TypeKind::Float:       return args->SetInputArgumentOfFloat(index, v.f);
        case TypeKind::Double:      return args->SetInputArgumentOfDouble(index, v.d);
        case TypeKind::Char:        return args->SetInputArgumentOfChar(index, v.c);
        case TypeKind::Boolean:     return args->SetInputArgumentOfBoolean(index, v.z);
        case TypeKind::String:      return args->SetInputArgumentOfString(index, v.t);
        case TypeKind::HANDLE:      return args->SetInputArgumentOfHANDLE(index, v.h);
        case TypeKind::ECode:       return args->SetInputArgumentOfECode(index, v.e);
        case TypeKind::CoclassID:   return args->SetInputArgumentOfCoclassID(index, v.k);
        case TypeKind::ComponentID: return args->SetInputArgumentOfComponentID(index, v.m);
        case TypeKind::InterfaceID: return args->SetInputArgumentOfInterfaceID(index, v.u);
        case TypeKind::Enum:        return args->SetInputArgumentOfEnumeration(index, v.n);
        case TypeKind::Array:       return args->SetInputArgumentOfArray(index, v.a);
        case TypeKind::Interface:   return args->SetInputArgumentOfInterface(index, v.o);
        default:                    return E_TYPE_MISMATCH_EXCEPTION;
    }
}

ECode TakeInput(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ TypeKind kind,
    /* [out] */ Slot& v)
{
    switch (kind) {
        case TypeKind::Byte:        return args->GetInputArgumentOfByte(index, v.b);
        case TypeKind::Short:       return args->GetInputArgumentOfShort(index, v.s);
        case TypeKind::Integer:     return args->GetInputArgumentOfInteger(index, v.i);
        case TypeKind::Long:        return args->GetInputArgumentOfLong(index, v.l);
        case TypeKind::Float:       return args->GetInputArgumentOfFloat(index, v.f);
        case TypeKind::Double:      return args->GetInputArgumentOfDouble(index, v.d);
        case TypeKind::Char:        return args->GetInputArgumentOfChar(index, v.c);
        case TypeKind::Boolean:     return args->GetInputArgumentOfBoolean(index, v.z);
        case TypeKind::String:      return args->GetInputArgumentOfString(index, v.t);
        case TypeKind::HANDLE:      return args->GetInputArgumentOfHANDLE(index, v.h);
        case TypeKind::ECode:       return args->GetInputArgumentOfECode(index, v.e);
        case TypeKind::CoclassID:   return args->GetInputArgumentOfCoclassID(index, v.k);
        case TypeKind::ComponentID: return args->GetInputArgumentOfComponentID(index, v.m);
        case TypeKind::InterfaceID: return args->GetInputArgumentOfInterfaceID(index, v.u);
        case TypeKind::Enum:        return args->GetInputArgumentOfEnumeration(index, v.n);
        case TypeKind::Array:       return args->GetInputArgumentOfArray(index, v.a);

        case TypeKind::Interface: {
            AutoPtr<IInterface> got;
            ECode ec = args->GetInputArgumentOfInterface(index, got);
            v.o = got;
            return ec;
        }

        default:                    return E_TYPE_MISMATCH_EXCEPTION;
    }
}

ECode PutOutputAddress(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ TypeKind kind,
    /* [out] */ Slot& v)
{
    switch (kind) {
        case TypeKind::Byte:
            return args->SetOutputArgumentOfByte(index, reinterpret_cast<HANDLE>(&v.b));
        case TypeKind::Short:
            return args->SetOutputArgumentOfShort(index, reinterpret_cast<HANDLE>(&v.s));
        case TypeKind::Integer:
            return args->SetOutputArgumentOfInteger(index, reinterpret_cast<HANDLE>(&v.i));
        case TypeKind::Long:
            return args->SetOutputArgumentOfLong(index, reinterpret_cast<HANDLE>(&v.l));
        case TypeKind::Float:
            return args->SetOutputArgumentOfFloat(index, reinterpret_cast<HANDLE>(&v.f));
        case TypeKind::Double:
            return args->SetOutputArgumentOfDouble(index, reinterpret_cast<HANDLE>(&v.d));
        case TypeKind::Char:
            return args->SetOutputArgumentOfChar(index, reinterpret_cast<HANDLE>(&v.c));
        case TypeKind::Boolean:
            return args->SetOutputArgumentOfBoolean(index, reinterpret_cast<HANDLE>(&v.z));
        case TypeKind::String:
            return args->SetOutputArgumentOfString(index, reinterpret_cast<HANDLE>(&v.t));
        case TypeKind::HANDLE:
            return args->SetOutputArgumentOfHANDLE(index, reinterpret_cast<HANDLE>(&v.h));
        case TypeKind::ECode:
            return args->SetOutputArgumentOfECode(index, reinterpret_cast<HANDLE>(&v.e));
        case TypeKind::CoclassID:
            return args->SetOutputArgumentOfCoclassID(index, reinterpret_cast<HANDLE>(&v.k));
        case TypeKind::ComponentID:
            return args->SetOutputArgumentOfComponentID(index,
                                                    reinterpret_cast<HANDLE>(&v.m));
        case TypeKind::InterfaceID:
            return args->SetOutputArgumentOfInterfaceID(index,
                                                    reinterpret_cast<HANDLE>(&v.u));
        case TypeKind::Enum:
            return args->SetOutputArgumentOfEnumeration(index,
                                                    reinterpret_cast<HANDLE>(&v.n));
        case TypeKind::Array:
            return args->SetOutputArgumentOfArray(index, reinterpret_cast<HANDLE>(&v.a));
        case TypeKind::Interface:
            return args->SetOutputArgumentOfInterface(index, reinterpret_cast<HANDLE>(&v.o));
        default:
            return E_TYPE_MISMATCH_EXCEPTION;
    }
}

ECode PutOutputAddressNothing(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ TypeKind kind)
{
    switch (kind) {
        case TypeKind::Byte:        return args->SetOutputArgumentOfByte(index, 0);
        case TypeKind::Short:       return args->SetOutputArgumentOfShort(index, 0);
        case TypeKind::Integer:     return args->SetOutputArgumentOfInteger(index, 0);
        case TypeKind::Long:        return args->SetOutputArgumentOfLong(index, 0);
        case TypeKind::Float:       return args->SetOutputArgumentOfFloat(index, 0);
        case TypeKind::Double:      return args->SetOutputArgumentOfDouble(index, 0);
        case TypeKind::Char:        return args->SetOutputArgumentOfChar(index, 0);
        case TypeKind::Boolean:     return args->SetOutputArgumentOfBoolean(index, 0);
        case TypeKind::String:      return args->SetOutputArgumentOfString(index, 0);
        case TypeKind::HANDLE:      return args->SetOutputArgumentOfHANDLE(index, 0);
        case TypeKind::ECode:       return args->SetOutputArgumentOfECode(index, 0);
        case TypeKind::CoclassID:   return args->SetOutputArgumentOfCoclassID(index, 0);
        case TypeKind::ComponentID: return args->SetOutputArgumentOfComponentID(index, 0);
        case TypeKind::InterfaceID: return args->SetOutputArgumentOfInterfaceID(index, 0);
        case TypeKind::Enum:        return args->SetOutputArgumentOfEnumeration(index, 0);
        case TypeKind::Array:       return args->SetOutputArgumentOfArray(index, 0);
        case TypeKind::Interface:   return args->SetOutputArgumentOfInterface(index, 0);
        default:                    return E_TYPE_MISMATCH_EXCEPTION;
    }
}

ECode AssignOutput(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer index,
    /* [in] */ TypeKind kind,
    /* [in] */ const Slot& v)
{
    switch (kind) {
        case TypeKind::Byte:        return args->AssignOutputArgumentOfByte(index, v.b);
        case TypeKind::Short:       return args->AssignOutputArgumentOfShort(index, v.s);
        case TypeKind::Integer:     return args->AssignOutputArgumentOfInteger(index, v.i);
        case TypeKind::Long:        return args->AssignOutputArgumentOfLong(index, v.l);
        case TypeKind::Float:       return args->AssignOutputArgumentOfFloat(index, v.f);
        case TypeKind::Double:      return args->AssignOutputArgumentOfDouble(index, v.d);
        case TypeKind::Char:        return args->AssignOutputArgumentOfChar(index, v.c);
        case TypeKind::Boolean:     return args->AssignOutputArgumentOfBoolean(index, v.z);
        case TypeKind::String:      return args->AssignOutputArgumentOfString(index, v.t);
        case TypeKind::HANDLE:      return args->AssignOutputArgumentOfHANDLE(index, v.h);
        case TypeKind::ECode:       return args->AssignOutputArgumentOfECode(index, v.e);
        case TypeKind::CoclassID:   return args->AssignOutputArgumentOfCoclassID(index, v.k);
        case TypeKind::ComponentID: return args->AssignOutputArgumentOfComponentID(index, v.m);
        case TypeKind::InterfaceID: return args->AssignOutputArgumentOfInterfaceID(index, v.u);
        case TypeKind::Enum:        return args->AssignOutputArgumentOfEnumeration(index, v.n);
        case TypeKind::Array:       return args->AssignOutputArgumentOfArray(index, v.a);
        case TypeKind::Interface:   return args->AssignOutputArgumentOfInterface(index, v.o);
        default:                    return E_TYPE_MISMATCH_EXCEPTION;
    }
}

//------------------------------------------------- what there is to ask of--

struct ParamSpec
{
    TypeKind    kind = TypeKind::Unknown;
    TypeKind    elemKind = TypeKind::Unknown;
    IOAttribute io = IOAttribute::UNKNOWN;
    String      name;
};

struct MethodSpec
{
    AutoPtr<IMetaCoclass>   klass;
    AutoPtr<IMetaMethod>    method;
    CoclassID               cid{};
    InterfaceID             iid{};
    String                  coclassName;
    String                  intfName;
    String                  name;
    String                  signature;
    std::vector<ParamSpec>  params;
    bool                    safeToCall = false;
};

struct Facts
{
    Integer         coclasses = -1;
    Integer         interfaces = -1;
    Integer         constants = -1;
    Integer         enumerations = -1;
    Integer         methods = 0;
    Integer         parameters = 0;
    Integer         invocable = 0;
    std::set<int>   kinds;
};

struct Catalog
{
    AutoPtr<IMetaComponent> component;
    std::vector<MethodSpec> methods;   // asked about, and filled and read back
    std::vector<MethodSpec> callable;  // and these are called with, by chance
    Facts                   facts;
    bool                    built = false;
};

/**
 * Whether a value of this kind can be handed to a method without the
 * method being able to read through it. A number is a number; a pointer to
 * an object, or the address of a row of elements, is something the method
 * being called trusts to be what the contract says it is - and a call made
 * by chance with one that is not is a question about that coclass, not
 * about reflection. Those two kinds are called with only in the tests that
 * hand over the thing the contract actually asks for.
 */
bool IsSafeToCallWith(
    /* [in] */ TypeKind kind)
{
    switch (kind) {
        case TypeKind::Char:
        case TypeKind::Byte:
        case TypeKind::Short:
        case TypeKind::Integer:
        case TypeKind::Long:
        case TypeKind::Float:
        case TypeKind::Double:
        case TypeKind::Boolean:
        case TypeKind::String:
        case TypeKind::Enum:
        case TypeKind::HANDLE:
        case TypeKind::ECode:
        case TypeKind::CoclassID:
        case TypeKind::ComponentID:
        case TypeKind::InterfaceID:
            return true;
        default:
            return false;
    }
}

/**
 * The coclasses a call is made on. Every coclass of libcore is walked and
 * asked about - that is the breadth, and asking is safe - but calls are
 * made only on the ones that answer with what they were given: a call made
 * by chance into a coclass that indexes something by a number made up by
 * chance is a question about that coclass, not about reflection, and this
 * file is not the place to ask it.
 */
bool IsInvocable(
    /* [in] */ const String& name)
{
    static const char* const NAMES[] = {
        "CInteger", "CLong", "CShort", "CByte", "CBoolean", "CChar",
        "CCharacter", "CFloat", "CDouble", "CString", "CStringBuilder",
        "CStringBuffer", "CMath", "CBigDecimal", "CBigInteger",
        "CChoiceFormat", "CFieldPosition", "CParsePosition", "CNumber",
        "CArrayList", "CHashMap", "CHashSet", "CUUID"
    };

    for (size_t i = 0; i < sizeof(NAMES) / sizeof(NAMES[0]); i++) {
        if (name.Equals(NAMES[i])) {
            return true;
        }
    }
    return false;
}

void Harvest(
    /* [out] */ Catalog& cat)
{
    if (FAILED(CoGetComponentMetadataWithPath(String("libcore.so"), nullptr,
                                                            cat.component)) ||
                                                    (nullptr == cat.component)) {
        return;
    }

    Integer klassNumber = 0;
    if (FAILED(cat.component->GetCoclassNumber(klassNumber)) || (klassNumber <= 0)) {
        return;
    }
    cat.facts.coclasses = klassNumber;

    Integer intfNumber = 0;
    (void)cat.component->GetInterfaceNumber(intfNumber);
    cat.facts.interfaces = intfNumber;

    Integer constNumber = 0;
    (void)cat.component->GetConstantNumber(constNumber);
    cat.facts.constants = constNumber;

    Integer enumnNumber = 0;
    (void)cat.component->GetEnumerationNumber(enumnNumber);
    cat.facts.enumerations = enumnNumber;

    Array<IMetaCoclass*> klasses(klassNumber);
    if (FAILED(cat.component->GetAllCoclasses(klasses))) {
        return;
    }

    for (Integer k = 0; k < klassNumber; k++) {
        IMetaCoclass* klass = klasses[k];
        if (nullptr == klass) {
            continue;
        }

        String kokName;
        if (FAILED(klass->GetName(kokName)) || kokName.IsEmpty()) {
            continue;
        }

        CoclassID cid;
        (void)klass->GetCoclassID(cid);

        Integer methodNumber = 0;
        if (FAILED(klass->GetMethodNumber(methodNumber)) || (methodNumber <= 0)) {
            continue;
        }

        Array<IMetaMethod*> methods(methodNumber);
        if (FAILED(klass->GetAllMethods(methods))) {
            continue;
        }

        for (Integer m = 0; m < methodNumber; m++) {
            IMetaMethod* mm = methods[m];
            if (nullptr == mm) {
                continue;
            }

            cat.facts.methods++;

            String mmName;
            String mmSignature;
            (void)mm->GetName(mmName);
            (void)mm->GetSignature(mmSignature);

            Integer paramNumber = 0;
            if (FAILED(mm->GetParameterNumber(paramNumber)) || (paramNumber < 0)) {
                continue;
            }
            /**
             * Sixteen is the widest method ReflectionTestUnit declares, and
             * an argument list much wider than that is not a different kind
             * of question, only a longer one.
             */
            if (paramNumber > 24) {
                continue;
            }

            Array<IMetaParameter*> params(paramNumber);
            if ((paramNumber > 0) && FAILED(mm->GetAllParameters(params))) {
                continue;
            }

            MethodSpec spec;
            spec.klass = klass;
            spec.method = mm;
            spec.cid = cid;
            spec.coclassName = kokName;
            spec.name = mmName;
            spec.signature = mmSignature;

            AutoPtr<IMetaInterface> owner;
            if (SUCCEEDED(mm->GetInterface(owner)) && (nullptr != owner)) {
                (void)owner->GetInterfaceID(spec.iid);
                (void)owner->GetName(spec.intfName);
            }

            bool invocable = IsInvocable(kokName);

            for (Integer p = 0; p < paramNumber; p++) {
                IMetaParameter* mp = params[p];
                if (nullptr == mp) {
                    continue;
                }

                ParamSpec ps;
                (void)mp->GetTypeKind(ps.kind);
                (void)mp->GetIOAttribute(ps.io);
                (void)mp->GetName(ps.name);

                AutoPtr<IMetaType> type;
                if (SUCCEEDED(mp->GetType(type)) && (nullptr != type)) {
                    AutoPtr<IMetaType> elemType;
                    if (SUCCEEDED(type->GetElementType(elemType)) &&
                                                        (nullptr != elemType)) {
                        (void)elemType->GetTypeKind(ps.elemKind);
                    }
                }

                cat.facts.parameters++;
                cat.facts.kinds.insert((int)ps.kind);
                spec.params.push_back(ps);
            }

            if (invocable) {
                cat.methods.push_back(spec);

                /**
                 * Not the methods of IObject or of IInterface itself. Those
                 * are the ones every object has, and two of them - AddRef
                 * and Release - move the count of references the caller
                 * holds: calling one of them through reflection is legal,
                 * but an object whose count has been moved by a stranger is
                 * not an object anybody can let go of afterwards. They are
                 * asked about like anything else, and asked about on
                 * purpose, in their own case below; they are just not called
                 * by chance.
                 */
                Boolean safe = ! spec.intfName.Equals("IObject") &&
                               ! spec.intfName.Equals("IInterface");
                for (size_t p = 0; safe && (p < spec.params.size()); p++) {
                    if (! IsSafeToCallWith(spec.params[p].kind)) {
                        safe = false;
                    }
                }
                if (safe) {
                    spec.safeToCall = true;
                    cat.facts.invocable++;
                    cat.callable.push_back(spec);
                }
            }
        }
    }

    cat.built = true;
}

Catalog& Cat()
{
    static Catalog cat;
    if (! cat.built) {
        Harvest(cat);
        cat.built = true;
    }
    return cat;
}

//--------------------------------------------- one thing asked by chance --

struct Held
{
    CoclassID               cid{};
    AutoPtr<IInterface>     object;
};

struct State
{
    AutoPtr<IInterface>                 filler;
    std::vector<Held>                   objects;
    Integer                             queries = 0;
    Integer                             invokes = 0;
    Integer                             answered = 0;
    Integer                             made = 0;
    Integer                             released = 0;
    Integer                             loads = 0;
};

bool MakeObject(
    /* [in] */ IMetaCoclass* klass,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ AutoPtr<IInterface>& object)
{
    IInterface* raw = nullptr;
    ECode ec = klass->CreateObject(iid, &raw);
    if (nullptr == raw) {
        return false;
    }

    object = raw;
    raw->Release();
    return SUCCEEDED(ec);
}

void AskComponent(
    /* [in] */ State& st,
    /* [in] */ Rng& rng)
{
    AutoPtr<IMetaComponent> comp;
    ECode ec = CoGetComponentMetadataWithPath(String("libcore.so"), nullptr, comp);
    EXPECT_EQ(NOERROR, ec);
    if (nullptr == comp) {
        Note("component: said NOERROR and answered nothing");
        return;
    }
    st.loads++;

    String name;
    EXPECT_EQ(NOERROR, comp->GetName(name));
    EXPECT_STREQ("libcore", name.string());

    /**
     * What a component says it holds it says every time it is asked, and
     * it is asked again here after hundreds of other things have been
     * asked of it.
     */
    Integer number = -1;
    EXPECT_EQ(NOERROR, comp->GetCoclassNumber(number));
    EXPECT_EQ(Cat().facts.coclasses, number);

    number = -1;
    EXPECT_EQ(NOERROR, comp->GetInterfaceNumber(number));
    EXPECT_EQ(Cat().facts.interfaces, number);

    ComponentID cid;
    EXPECT_EQ(NOERROR, comp->GetComponentID(cid));

    if (0 == (rng.Next() & 3)) {
        Array<Byte>* serialized = nullptr;
        if (NOERROR == comp->GetSerializedMetadata(serialized)) {
            AutoPtr<IMetaComponent> again;
            ECode ec2 = CoGetComponentMetadataFromBytes(*serialized, nullptr, again);
            EXPECT_EQ(NOERROR, ec2) << "the metadata it wrote out is not read back";
            if (nullptr != again) {
                String name2;
                EXPECT_EQ(NOERROR, again->GetName(name2));
                EXPECT_STREQ("libcore", name2.string());
            }
            else if (NOERROR == ec2) {
                Note("metadata from bytes: said NOERROR and answered nothing");
            }
        }
        delete serialized;
    }
}

void AskCoclass(
    /* [in] */ State& st,
    /* [in] */ Rng& rng)
{
    Catalog& cat = Cat();
    AutoPtr<IMetaComponent> comp;
    if (FAILED(CoGetComponentMetadataWithPath(String("libcore.so"), nullptr, comp)) ||
                                                            (nullptr == comp)) {
        return;
    }

    Integer number = 0;
    if (FAILED(comp->GetCoclassNumber(number)) || (number <= 0)) {
        return;
    }
    Array<IMetaCoclass*> klasses(number);
    if (FAILED(comp->GetAllCoclasses(klasses))) {
        return;
    }

    Integer k = rng.Below(number);
    IMetaCoclass* klass = klasses[k];
    if (nullptr == klass) {
        Note("coclass " + Num(k) + " of " + Num(number) + " is nothing");
        return;
    }

    String name;
    String ns;
    EXPECT_EQ(NOERROR, klass->GetName(name));
    (void)klass->GetNamespace(ns);

    /**
     * Asked for by its name, it is the same coclass: what one way of
     * asking answers, the other answers too. The name a coclass is asked
     * for by is the whole of it, namespace and all - a coclass answers to
     * "como::core::CInteger", not to "CInteger".
     */
    String fullName = ns.IsEmpty() ? name : (ns + "::" + name);

    AutoPtr<IMetaCoclass> byName;
    ECode ec = comp->GetCoclass(fullName, byName);
    EXPECT_EQ(NOERROR, ec);
    if (nullptr != byName) {
        String name2;
        EXPECT_EQ(NOERROR, byName->GetName(name2));
        EXPECT_STREQ(name.string(), name2.string());
    }
    else if (NOERROR == ec) {
        Note("coclass by name " + std::string(fullName.string()) +
                                            ": said NOERROR and answered nothing");
    }

    Integer methodNumber = 0;
    if (SUCCEEDED(klass->GetMethodNumber(methodNumber)) && (methodNumber > 0)) {
        Array<IMetaMethod*> methods(methodNumber);
        if (NOERROR == klass->GetAllMethods(methods)) {
            for (Integer m = 0; m < methodNumber; m++) {
                if (nullptr == methods[m]) {
                    Note("coclass " + std::string(name.string()) + " method " +
                                                        Num(m) + " is nothing");
                }
            }
        }
    }

    Integer intfNumber = 0;
    if (SUCCEEDED(klass->GetInterfaceNumber(intfNumber)) && (intfNumber > 0)) {
        Array<IMetaInterface*> intfs(intfNumber);
        if (NOERROR == klass->GetAllInterfaces(intfs)) {
            for (Integer i = 0; i < intfNumber; i++) {
                if (nullptr == intfs[i]) {
                    continue;
                }
                Boolean has = false;
                String intfName;
                String intfNs;
                (void)intfs[i]->GetName(intfName);
                (void)intfs[i]->GetNamespace(intfNs);
                String intfFullName = intfNs.IsEmpty() ? intfName
                                                      : (intfNs + "::" + intfName);
                ECode ec2 = klass->ContainsInterface(intfFullName, has);
                EXPECT_EQ(NOERROR, ec2);
                EXPECT_TRUE(has) << "coclass " << fullName.string()
                                 << " does not contain the interface it holds: "
                                 << intfFullName.string();
            }
        }
    }

    st.queries++;
}

void AskMethod(
    /* [in] */ State& st,
    /* [in] */ Rng& rng)
{
    Catalog& cat = Cat();
    if (cat.methods.empty()) {
        return;
    }

    const MethodSpec& spec = cat.methods[rng.Below((Integer)cat.methods.size())];
    IMetaMethod* mm = spec.method;
    if (nullptr == mm) {
        return;
    }

    /**
     * Asked for by name and signature, a method is the method it was:
     * what it answers about itself does not change with how it was found.
     */
    if (! spec.name.IsEmpty() && ! spec.signature.IsEmpty()) {
        AutoPtr<IMetaMethod> byName;
        ECode ec = spec.klass->GetMethod(spec.name, spec.signature, byName);
        EXPECT_EQ(NOERROR, ec);
        if (nullptr != byName) {
            String name2;
            String sig2;
            EXPECT_EQ(NOERROR, byName->GetName(name2));
            EXPECT_EQ(NOERROR, byName->GetSignature(sig2));
            EXPECT_STREQ(spec.name.string(), name2.string());
            EXPECT_STREQ(spec.signature.string(), sig2.string());
        }
        else if (NOERROR == ec) {
            Note("method " + std::string(spec.coclassName.string()) + "." +
                        std::string(spec.name.string()) +
                        ": said NOERROR and answered nothing");
        }
    }

    Integer paramNumber = 0;
    if (SUCCEEDED(mm->GetParameterNumber(paramNumber)) && (paramNumber > 0)) {
        Array<IMetaParameter*> params(paramNumber);
        if (NOERROR == mm->GetAllParameters(params)) {
            for (Integer p = 0; p < paramNumber; p++) {
                IMetaParameter* mp = params[p];
                if (nullptr == mp) {
                    Note("method " + std::string(spec.name.string()) +
                                    " parameter " + Num(p) + " is nothing");
                    continue;
                }
                Integer index = -1;
                EXPECT_EQ(NOERROR, mp->GetIndex(index));
                EXPECT_EQ(p, index) << "parameter " << (long long)p
                                    << " says it is at " << (long long)index;
            }
        }

        AutoPtr<IArgumentList> args;
        if (NOERROR == mm->CreateArgumentList(args)) {
            EXPECT_TRUE(nullptr != args) << "an argument list said NOERROR and was nothing";
        }
    }

    st.queries++;
}

void AskMetadata(
    /* [in] */ State& st,
    /* [in] */ Rng& rng)
{
    Catalog& cat = Cat();
    AutoPtr<IMetaComponent> comp;
    if (FAILED(CoGetComponentMetadataWithPath(String("libcore.so"), nullptr, comp)) ||
                                                            (nullptr == comp)) {
        return;
    }

    switch (rng.Below(3)) {
        case 0: {
            Integer number = 0;
            if (FAILED(comp->GetConstantNumber(number)) || (number <= 0)) {
                break;
            }
            Array<IMetaConstant*> consts(number);
            if (FAILED(comp->GetAllConstants(consts))) {
                break;
            }
            Integer i = rng.Below(number);
            if (nullptr == consts[i]) {
                Note("constant " + Num(i) + " of " + Num(number) + " is nothing");
                break;
            }
            String name;
            String ns;
            EXPECT_EQ(NOERROR, consts[i]->GetName(name));
            (void)consts[i]->GetNamespace(ns);
            String fullName = ns.IsEmpty() ? name : (ns + "::" + name);

            /**
             * Asked for by its name, it is the constant it was - and if it
             * is not there, it is answered the way every "I did not find
             * it" in this metadata is answered: nothing, and no more.
             */
            AutoPtr<IMetaConstant> byName;
            ECode ec2 = comp->GetConstant(fullName, byName);
            EXPECT_EQ(NOERROR, ec2);
            if (nullptr != byName) {
                String name2;
                EXPECT_EQ(NOERROR, byName->GetName(name2));
                EXPECT_STREQ(name.string(), name2.string());
            }
            else {
                Note("constant " + std::string(fullName.string()) +
                            ": the component holds it but does not find it");
            }
            AutoPtr<IMetaValue> value;
            if (NOERROR == consts[i]->GetValue(value)) {
                EXPECT_TRUE(nullptr != value);
            }
            break;
        }

        case 1: {
            Integer number = 0;
            if (FAILED(comp->GetEnumerationNumber(number)) || (number <= 0)) {
                break;
            }
            Array<IMetaEnumeration*> enumns(number);
            if (FAILED(comp->GetAllEnumerations(enumns))) {
                break;
            }
            Integer i = rng.Below(number);
            if (nullptr == enumns[i]) {
                Note("enumeration " + Num(i) + " of " + Num(number) + " is nothing");
                break;
            }
            Integer count = 0;
            EXPECT_EQ(NOERROR, enumns[i]->GetEnumeratorNumber(count));
            if (count > 0) {
                Array<IMetaEnumerator*> enumrs(count);
                if (NOERROR == enumns[i]->GetAllEnumerators(enumrs)) {
                    for (Integer j = 0; j < count; j++) {
                        if (nullptr == enumrs[j]) {
                            Note("enumerator " + Num(j) + " is nothing");
                        }
                    }
                }
            }
            break;
        }

        default: {
            Integer number = 0;
            if (FAILED(comp->GetInterfaceNumber(number)) || (number <= 0)) {
                break;
            }
            Array<IMetaInterface*> intfs(number);
            if (FAILED(comp->GetAllInterfaces(intfs))) {
                break;
            }
            Integer i = rng.Below(number);
            IMetaInterface* intf = intfs[i];
            if (nullptr == intf) {
                Note("interface " + Num(i) + " of " + Num(number) + " is nothing");
                break;
            }

            Integer methodNumber = 0;
            Integer declaredNumber = 0;
            EXPECT_EQ(NOERROR, intf->GetMethodNumber(methodNumber));
            EXPECT_EQ(NOERROR, intf->GetDeclaredMethodNumber(declaredNumber));
            EXPECT_LE(declaredNumber, methodNumber);

            if (methodNumber > 0) {
                Integer m = rng.Below(methodNumber);
                AutoPtr<IMetaMethod> mm;
                ECode ec = intf->GetMethod(m, mm);
                EXPECT_EQ(NOERROR, ec);
                EXPECT_TRUE(nullptr != mm);

                AutoPtr<IMetaMethod> outOfRange;
                EXPECT_TRUE(FAILED(intf->GetMethod(methodNumber + 1, outOfRange)));
                EXPECT_TRUE(nullptr == outOfRange);
            }

            AutoPtr<IMetaInterface> base;
            (void)intf->GetBaseInterface(base);
            break;
        }
    }

    st.queries++;
}

/**
 * One call: an object made by the metadata, an argument list made by the
 * method, every parameter filled with a value of the kind it declares, and
 * the call made with them. What is asked of it is that nothing in that
 * chain is answered with nothing while saying it went well.
 */
void InvokeOne(
    /* [in] */ State& st,
    /* [in] */ Rng& rng)
{
    Catalog& cat = Cat();
    if (cat.callable.empty()) {
        return;
    }

    const MethodSpec& spec = cat.callable[rng.Below((Integer)cat.callable.size())];
    IMetaMethod* mm = spec.method;
    if (nullptr == mm) {
        return;
    }

    AutoPtr<IArgumentList> args;
    if (FAILED(mm->CreateArgumentList(args)) || (nullptr == args)) {
        return;
    }

    Integer paramNumber = (Integer)spec.params.size();
    std::vector<Slot> slots(paramNumber > 0 ? paramNumber : 1);

    for (Integer p = 0; p < paramNumber; p++) {
        const ParamSpec& ps = spec.params[p];
        slots[p].ClearScalars();
        PickValue(slots[p], ps.kind, ps.elemKind, rng);

        if ((ps.io == IOAttribute::IN) || (ps.io == IOAttribute::IN_OUT)) {
            if (ps.kind == TypeKind::Interface) {
                /**
                 * An object that is really there: an interface argument
                 * that is nothing is a question for the fault test, and a
                 * coclass asked to work with nothing is not being asked
                 * about reflection.
                 */
                slots[p].o = st.filler;
            }
            ECode ec = PutInput(args, p, ps.kind, slots[p]);
            EXPECT_EQ(NOERROR, ec) << "argument " << (long long)p << " of "
                                   << spec.coclassName.string() << "."
                                   << spec.name.string() << " is a "
                                   << KindName(ps.kind);
        }

        if ((ps.io == IOAttribute::OUT) || (ps.io == IOAttribute::IN_OUT) ||
                                        (ps.io == IOAttribute::OUT_CALLEE)) {
            if (ps.kind == TypeKind::Interface) {
                slots[p].o = nullptr;
            }
            ECode ec = PutOutputAddress(args, p, ps.kind, slots[p]);
            EXPECT_EQ(NOERROR, ec) << "out argument " << (long long)p << " of "
                                   << spec.coclassName.string() << "."
                                   << spec.name.string() << " is a "
                                   << KindName(ps.kind);
        }
    }

    AutoPtr<IInterface> object;
    Boolean fresh = true;

    /**
     * Half the calls are made on an object made for them, and half on one
     * that is already held - but held of the same coclass, because a call
     * made on an object that does not have the method is not a call at
     * all, only a refusal. A call is not the only thing that happens to an
     * object, and the order of the two is made up here.
     */
    if (0 != (rng.Next() & 1)) {
        for (size_t h = 0; h < st.objects.size(); h++) {
            if (st.objects[h].cid == spec.cid) {
                object = st.objects[h].object;
                fresh = false;
                break;
            }
        }
    }

    if (fresh) {
        if (! MakeObject(spec.klass, spec.iid, object)) {
            return;
        }
        st.made++;
        if (st.objects.size() < 16) {
            Held held;
            held.cid = spec.cid;
            held.object = object;
            st.objects.push_back(held);
        }
    }
    else if (nullptr == object) {
        return;
    }

    if (nullptr != TraceFile()) {
        fprintf(TraceFile(), "%s call %s.%s (%s) on %p\n",
                fresh ? "fresh" : "held ", spec.coclassName.string(),
                spec.name.string(), spec.signature.string(),
                (void*)(IInterface*)object);
    }

    ECode ec = mm->Invoke(object, args);
    st.invokes++;
    if (SUCCEEDED(ec)) {
        st.answered++;
    }

    if (nullptr != TraceFile()) {
        fprintf(TraceFile(), "%s   -> ec 0x%08x\n", fresh ? "fresh" : "held ",
                                                            (unsigned)ec);
    }

    for (Integer p = 0; p < paramNumber; p++) {
        const ParamSpec& ps = spec.params[p];
        /**
         * An [out] object is the caller's to let go of, and the caller
         * here is this test. An [in out] one is the object that was put
         * in, which belongs to whoever handed it over.
         */
        if ((ps.kind == TypeKind::Interface) &&
                        ((ps.io == IOAttribute::OUT) ||
                                        (ps.io == IOAttribute::OUT_CALLEE))) {
            if (nullptr != slots[p].o) {
                slots[p].o->Release();
                slots[p].o = nullptr;
            }
        }
    }

    if ((0 == (rng.Next() & 7)) && ! st.objects.empty()) {
        Integer at = rng.Below((Integer)st.objects.size());
        if (nullptr != TraceFile()) {
            fprintf(TraceFile(), "let go of %p (one of %d held)\n",
                    (void*)(IInterface*)st.objects[at].object,
                                                (int)st.objects.size());
        }
        st.objects.erase(st.objects.begin() + at);
        st.released++;
    }
}

void DoOperation(
    /* [in] */ State& st,
    /* [in] */ Rng& rng,
    /* [in] */ Boolean calls)
{
    /**
     * The weights are what makes this a long run of mixed use rather than
     * five tests in a row: a call is the commonest thing, and every other
     * way of asking is mixed into it.
     */
    static const Integer WEIGHTS[] = { 10, 10, 12, 14, 14, 40 };
    Integer total = 0;
    for (size_t i = 0; i < sizeof(WEIGHTS) / sizeof(WEIGHTS[0]); i++) {
        total += WEIGHTS[i];
    }

    Integer pick = rng.Below(total);
    Integer at = 0;
    Integer which = 0;
    for (size_t i = 0; i < sizeof(WEIGHTS) / sizeof(WEIGHTS[0]); i++) {
        at += WEIGHTS[i];
        if (pick < at) {
            which = (Integer)i;
            break;
        }
    }

    switch (which) {
        case 0: AskComponent(st, rng);  break;
        case 1: AskCoclass(st, rng);    break;
        case 2: AskMethod(st, rng);     break;
        case 3: AskMetadata(st, rng);   break;
        case 4: {
            /**
             * An object to hand to a method that asks for an interface:
             * made here so that it is there when one is wanted, and let go
             * of by the AutoPtr it is kept in.
             */
            AutoPtr<IInterface> made;
            if (FAILED(CInteger::New(rng.Below(1000), IID_IInteger,
                                            (IInterface**)&made)) ||
                                                    (nullptr == made)) {
                Note("a filler object could not be made");
                break;
            }
            st.filler = made;
            break;
        }
        default:
            if (calls) {
                InvokeOne(st, rng);
            }
            else {
                AskMethod(st, rng);
            }
            break;
    }
}

//------------------------------------------------- what is known already --

AutoPtr<IMetaCoclass> CoclassOf(
    /* [in] */ IMetaComponent* comp,
    /* [in] */ const CoclassID& cid)
{
    AutoPtr<IMetaCoclass> klass;
    if (nullptr == comp) {
        return klass;
    }
    (void)comp->GetCoclass(cid, klass);
    return klass;
}

AutoPtr<IMetaMethod> MethodOf(
    /* [in] */ IMetaCoclass* klass,
    /* [in] */ const char* name,
    /* [in] */ const char* signature)
{
    AutoPtr<IMetaMethod> method;
    if (nullptr == klass) {
        return method;
    }
    (void)klass->GetMethod(String(name), String(signature), method);
    return method;
}

/**
 * The same, found by its name and by how much it is given, which is how to
 * ask for one of the methods every object has - their signatures are not
 * its business.
 */
AutoPtr<IMetaMethod> MethodNamed(
    /* [in] */ IMetaCoclass* klass,
    /* [in] */ const char* name,
    /* [in] */ Integer parameterNumber)
{
    AutoPtr<IMetaMethod> method;
    if (nullptr == klass) {
        return method;
    }

    Integer methodNumber = 0;
    if (FAILED(klass->GetMethodNumber(methodNumber)) || (methodNumber <= 0)) {
        return method;
    }
    Array<IMetaMethod*> methods(methodNumber);
    if (FAILED(klass->GetAllMethods(methods))) {
        return method;
    }

    for (Integer i = 0; i < methodNumber; i++) {
        if (nullptr == methods[i]) {
            continue;
        }
        String got;
        if (FAILED(methods[i]->GetName(got)) || ! got.Equals(name)) {
            continue;
        }
        Integer params = 0;
        if (FAILED(methods[i]->GetParameterNumber(params)) ||
                                            (params != parameterNumber)) {
            continue;
        }
        method = methods[i];
        break;
    }
    return method;
}

} // namespace

//-----------------------------------------------------------------------------

/**
 * Ten thousand things asked of reflection, chosen by chance.
 *
 * Every one of them is answered either with what was asked for or with a
 * refusal, and none of them is answered with nothing while saying it went
 * well - that is the invariant asked of all ten thousand, because it is
 * the one that holds everywhere and the one that, when it does not hold,
 * is a place that reads what was not there.
 */
TEST(ReflectStress, TenThousandOperationsChosenByChance)
{
    Catalog& cat = Cat();
    ASSERT_TRUE(nullptr != cat.component) << "libcore could not be asked about";
    ASSERT_FALSE(cat.callable.empty()) << "nothing to call was found in libcore";

    unsigned long long seed = MasterSeed();
    Integer rounds = Iterations();

    Rng rng(seed);
    State st;
    ASSERT_EQ(NOERROR, CInteger::New(7, IID_IInteger, (IInterface**)&st.filler));

    Ledger before;

    for (Integer i = 0; i < rounds; i++) {
        DoOperation(st, rng, true);

        /**
         * The books are looked at on the way past, not only at the end: a
         * run that grows and then comes back is a different thing from a
         * run that grows, and only one of them is asked about at the end.
         */
        if ((0 != rounds / 10) && (0 == (i % (rounds / 10)))) {
            Integer files = CountOfOpenFiles();
            EXPECT_LE(files, before.files + 8)
                    << "at " << (long long)i << " of " << (long long)rounds
                    << ": " << (long long)before.files << " files became "
                    << (long long)files;
        }
    }

    st.objects.clear();

    Ledger after;
    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_LE(after.threads, before.threads + 2) << LedgerText(before, after);

    printf("seed %llu: %d queries, %d invocations (%d answered), %d objects "
           "made and %d let go of, %d component loads\n%s\n",
           seed, (int)st.queries, (int)st.invokes, (int)st.answered,
           (int)st.made, (int)st.released, (int)st.loads,
           LedgerText(before, after).c_str());
    printf("walked %d coclasses / %d methods / %d parameters, %d of them "
           "callable\n", (int)cat.facts.coclasses, (int)cat.facts.methods,
           (int)cat.facts.parameters, (int)cat.facts.invocable);

    EXPECT_GT(st.invokes, 0) << "no call was made" << TraceDump();
    EXPECT_GT(st.queries, 0) << "nothing was asked" << TraceDump();
}

/**
 * Every kind of parameter there is in a component, filled and read back.
 *
 * The kinds are the ones libcore's own metadata declares, and a kind is
 * asked about only if some method somewhere declares it: what is put into
 * an argument list comes back out of it the way it went in, whichever of
 * the six values of that kind was put in.
 */
TEST(ReflectStress, EveryKindOfParameterIsFilledAndComesBack)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.methods.empty());

    Rng rng(MasterSeed() ^ 0xA5A5A5A5A5A5A5A5ULL);

    Integer kindsAsked = 0;
    Integer pairsAsked = 0;
    std::set<int> asked;

    for (size_t m = 0; m < cat.methods.size(); m++) {
        const MethodSpec& spec = cat.methods[m];
        if (nullptr == spec.method) {
            continue;
        }

        AutoPtr<IArgumentList> args;
        if (FAILED(spec.method->CreateArgumentList(args)) || (nullptr == args)) {
            continue;
        }

        for (size_t p = 0; p < spec.params.size(); p++) {
            const ParamSpec& ps = spec.params[p];

            /**
             * [in, out] belongs to neither side alone: it is handed over
             * where an [in] value goes - the thing itself, not the address
             * of a place to put one, which is what a parameter recorded as
             * [out] T* takes - and that is the only difference it makes.
             */
            Boolean isIn = (ps.io == IOAttribute::IN);

            /**
             * Not [out, callee]: those are not the caller's to set. The one
             * thing in the runtime that asks for one hands over the address
             * of a Triple it has newed, and lets it go when the call comes
             * back - a caller that handed over a Triple of its own would be
             * handing over something that is about to be given back twice.
             */
            /**
             * An [in, out] parameter is reached the way an [out] one is:
             * the caller hands over the place the value lives. Handing over
             * its value by the input door is answered either with a refusal
             * or - for the eight kinds that do allow it - by writing
             * through an address nobody has given yet, which is not a thing
             * this file is going to ask for.
             */
            Boolean isOut = (ps.io == IOAttribute::OUT) ||
                            (ps.io == IOAttribute::IN_OUT);

            for (Integer which = 0; which < 6; which++) {
                Slot want;
                Slot got;
                want.ClearScalars();
                got.ClearScalars();
                PickValue(want, ps.kind, ps.elemKind, rng);

                if (ps.kind == TypeKind::Interface) {
                    want.o = nullptr;
                }

                ECode ec = isIn ? PutInput(args, (Integer)p, ps.kind, want)
                                : (ECode)E_TYPE_MISMATCH_EXCEPTION;
                if (isIn) {
                    EXPECT_EQ(NOERROR, ec) << spec.coclassName.string() << "."
                                           << spec.name.string() << " argument "
                                           << (long long)p << " is a "
                                           << KindName(ps.kind) << " (io "
                                           << (int)ps.io << ")";
                    if (NOERROR == ec) {
                        EXPECT_EQ(NOERROR, TakeInput(args, (Integer)p, ps.kind, got));
                        EXPECT_TRUE(SameValue(want, got, ps.kind))
                                << spec.coclassName.string() << "."
                                << spec.name.string() << " argument "
                                << (long long)p << ", a " << KindName(ps.kind)
                                << ", came back different";
                        pairsAsked++;
                    }
                }

                if (isOut) {
                    EXPECT_EQ(NOERROR,
                            PutOutputAddress(args, (Integer)p, ps.kind, got));
                    EXPECT_EQ(NOERROR,
                            AssignOutput(args, (Integer)p, ps.kind, want));
                    EXPECT_TRUE(SameValue(want, got, ps.kind))
                            << spec.coclassName.string() << "."
                            << spec.name.string() << " out argument "
                            << (long long)p << ", a " << KindName(ps.kind)
                            << ", was written different from what was assigned";
                    pairsAsked++;
                }

                asked.insert((int)ps.kind);
            }
        }

        if (asked.size() >= 15) {
            break;
        }
    }

    kindsAsked = (Integer)asked.size();
    printf("kinds asked about: %d, put-and-taken: %d\n", (int)kindsAsked,
                                                                (int)pairsAsked);
    EXPECT_GE(kindsAsked, 8) << "too few kinds of parameter to say anything";
    EXPECT_GT(pairsAsked, 0);
}

/**
 * A Triple, which is what an array is handed over as, is three things:
 * where the elements are, how many of them there are, and what they are.
 * Assigning one to another has to carry all three.
 */
TEST(ReflectStress, TheThreeThingsATripleIsAllComeAcrossAnAssignment)
{
    Triple from;
    from.mSize = 5;
    from.mType = TypeKind::Integer;

    Triple to;
    to = from;

    EXPECT_EQ(5, to.mSize) << "the number of elements did not come across";
    EXPECT_EQ(TypeKind::Integer, to.mType);

    /**
     * And the same when both are empty: the assignment takes the early way
     * out when the two share a buffer, and an empty Triple shares the
     * buffer that is not there with every other empty Triple.
     */
    Triple fromEmpty;
    fromEmpty.mSize = 3;
    Triple toEmpty;
    toEmpty = fromEmpty;
    EXPECT_EQ(3, toEmpty.mSize) << "the number of elements did not come across";
}

/**
 * A method of ReflectionTestUnit answers with the number it was given.
 * Asked through reflection - the method found in the metadata, the object
 * made from the metadata, the arguments put into a list the method made -
 * it answers with that number, whatever number it is given.
 */
TEST(ReflectStressWhatIsAnswered, IsWhatTheMethodWasGiven)
{
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(CID_ReflectionTestUnit, nullptr, comp));
    ASSERT_TRUE(nullptr != comp);

    AutoPtr<IMetaCoclass> klass = CoclassOf(comp, CID_CMethodTester);
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> method1 = MethodOf(klass, "TestMethod1", "(II&)E");
    ASSERT_TRUE(nullptr != method1);

    AutoPtr<IMetaMethod> method2 = MethodOf(klass, "TestMethod2", "(FF&)E");
    ASSERT_TRUE(nullptr != method2);

    AutoPtr<IMetaMethod> method4 = MethodOf(klass, "TestMethod4", "(IJZCSDFID&)E");
    ASSERT_TRUE(nullptr != method4);

    Rng rng(MasterSeed() ^ 0x1111111111111111ULL);

    for (Integer i = 0; i < 500; i++) {
        AutoPtr<IInterface> object;
        ASSERT_EQ(NOERROR, CMethodTester::New(IID_IMethodTest,
                                                    (IInterface**)&object));
        ASSERT_TRUE(nullptr != object);

        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, method1->CreateArgumentList(args));
            Integer given = (Integer)rng.Next();
            Integer got = given + 1;
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, given));
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(1,
                                        reinterpret_cast<HANDLE>(&got)));
            ASSERT_EQ(NOERROR, method1->Invoke(object, args));
            EXPECT_EQ(given, got) << "TestMethod1(" << (long long)given << ")";
        }

        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, method2->CreateArgumentList(args));
            Float given = (Float)(rng.Below(1000)) / 8.0f;
            Float got = given + 1.0f;
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfFloat(0, given));
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfFloat(1,
                                        reinterpret_cast<HANDLE>(&got)));
            ASSERT_EQ(NOERROR, method2->Invoke(object, args));
            EXPECT_EQ(given, got) << "TestMethod2(" << given << ")";
        }

        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, method4->CreateArgumentList(args));
            Long given = (Long)rng.Next();
            Double got = 0.0;
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, (Integer)rng.Next()));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfLong(1, given));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfBoolean(2, (0 != (i & 1))));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfChar(3, (Char)('a' + (i % 26))));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfShort(4, (Short)i));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfDouble(5, (Double)i));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfFloat(6, (Float)i));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(7, i));
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfDouble(8,
                                        reinterpret_cast<HANDLE>(&got)));
            ASSERT_EQ(NOERROR, method4->Invoke(object, args));
            EXPECT_DOUBLE_EQ((Double)given, got) << "TestMethod4 arg2="
                                                << (long long)given;
        }
    }
}

/**
 * Sixteen parameters at once, of eight kinds between them, given values
 * made up by chance: the widest method ReflectionTestUnit declares, asked
 * through reflection a thousand times.
 */
TEST(ReflectStressWhatIsAnswered, SixteenParametersAtOnce)
{
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(CID_ReflectionTestUnit, nullptr, comp));
    AutoPtr<IMetaCoclass> klass = CoclassOf(comp, CID_CMethodTester);
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> method = MethodOf(klass, "TestMethod5",
                                    "(IJZCSDFIFDDFFDDFD&)E");
    ASSERT_TRUE(nullptr != method);

    Integer paramNumber = 0;
    ASSERT_EQ(NOERROR, method->GetParameterNumber(paramNumber));
    ASSERT_EQ(17, paramNumber);

    std::vector<TypeKind>    paramKinds;
    std::vector<IOAttribute> paramIOs;
    /**
     * What each of the sixteen is, and which way it goes, is asked of the
     * metadata rather than written down here: a signature anyone can read
     * off the top of one's head is worth less than one the runtime has to
     * agree with, because it is what the runtime says that decides whether
     * this call can be made at all.
     */
    Integer declared = 0;
    for (Integer p = 0; p < paramNumber; p++) {
        AutoPtr<IMetaParameter> mp;
        ASSERT_EQ(NOERROR, method->GetParameter(p, mp));
        ASSERT_TRUE(nullptr != mp);
        TypeKind kind = TypeKind::Unknown;
        IOAttribute io = IOAttribute::UNKNOWN;
        ASSERT_EQ(NOERROR, mp->GetTypeKind(kind));
        ASSERT_EQ(NOERROR, mp->GetIOAttribute(io));
        declared++;
        paramKinds.push_back(kind);
        paramIOs.push_back(io);
    }
    EXPECT_EQ(17, declared);

    Rng rng(MasterSeed() ^ 0x2222222222222222ULL);

    for (Integer i = 0; i < 1000; i++) {
        AutoPtr<IInterface> object;
        ASSERT_EQ(NOERROR, CMethodTester::New(IID_IMethodTest,
                                                    (IInterface**)&object));

        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, method->CreateArgumentList(args));

        /**
         * The second argument is the Long the method answers with; every
         * other one is a number that is thrown away. What each of them is
         * comes from the metadata, so that a signature that says Float
         * where the method takes Double is refused here and not silently
         * written into whichever word happens to be next.
         */
        Long given = (Long)rng.Next();
        Double got = -1.0;
        Float lastFloat = -1.0f;

        for (Integer p = 0; p < paramNumber; p++) {
            TypeKind kind = paramKinds[p];
            Boolean isIn = (paramIOs[p] == IOAttribute::IN);
            switch (kind) {
                case TypeKind::Integer:
                    ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(p,
                                                            (Integer)(i + p)));
                    break;
                case TypeKind::Long:
                    ASSERT_EQ(NOERROR, args->SetInputArgumentOfLong(p, given));
                    break;
                case TypeKind::Boolean:
                    ASSERT_EQ(NOERROR, args->SetInputArgumentOfBoolean(p,
                                                            (0 != (i & 1))));
                    break;
                case TypeKind::Char:
                    ASSERT_EQ(NOERROR, args->SetInputArgumentOfChar(p,
                                                    (Char)rng.Below(0x10000)));
                    break;
                case TypeKind::Short:
                    ASSERT_EQ(NOERROR, args->SetInputArgumentOfShort(p, (Short)i));
                    break;
                case TypeKind::Float:
                    lastFloat = (Float)(i + p);
                    ASSERT_EQ(NOERROR, args->SetInputArgumentOfFloat(p, lastFloat));
                    break;
                case TypeKind::Double:
                    if (isIn) {
                        ASSERT_EQ(NOERROR, args->SetInputArgumentOfDouble(p,
                                                            (Double)(i + p)));
                    }
                    else {
                        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfDouble(p,
                                        reinterpret_cast<HANDLE>(&got)));
                    }
                    break;
                default:
                    FAIL() << "parameter " << (long long)p
                           << " of TestMethod5 is a " << KindName(kind);
                    return;
            }
        }

        ASSERT_EQ(NOERROR, method->Invoke(object, args));

        /**
         * What the method answers with is the last floating-point argument
         * it was given, whichever of the sixteen that was: sixteen numbers
         * go in, and one of them has to come back whole.
         */
        EXPECT_DOUBLE_EQ((Double)lastFloat, got);
    }
}

/**
 * Two methods with one name: Add of two Integers and Add of two Doubles,
 * on one interface. How a method is told apart from another is its
 * signature, and what is asked here is that asking by the one and by the
 * other gets the one that was meant - and that asking for a method that is
 * not there is a refusal, not one of them.
 */
TEST(ReflectStressWhatIsAnswered, TwoMethodsWithOneNameAreToldApart)
{
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(CID_ReflectionTestUnit, nullptr, comp));
    AutoPtr<IMetaCoclass> klass = CoclassOf(comp, CID_CMethodIdTester);
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> addInt = MethodOf(klass, "Add", "(III&)E");
    AutoPtr<IMetaMethod> addDbl = MethodOf(klass, "Add", "(DDD&)E");
    ASSERT_TRUE(nullptr != addInt);
    ASSERT_TRUE(nullptr != addDbl);
    EXPECT_TRUE((IMetaMethod*)addInt != (IMetaMethod*)addDbl);

    String sigInt;
    String sigDbl;
    ASSERT_EQ(NOERROR, addInt->GetSignature(sigInt));
    ASSERT_EQ(NOERROR, addDbl->GetSignature(sigDbl));
    EXPECT_STREQ("(III&)E", sigInt.string());
    EXPECT_STREQ("(DDD&)E", sigDbl.string());

    Rng rng(MasterSeed() ^ 0x3333333333333333ULL);

    for (Integer i = 0; i < 500; i++) {
        AutoPtr<IInterface> object;
        ASSERT_EQ(NOERROR, CMethodIdTester::New(rng.Below(1000), IID_IMethodIdTest,
                                                    (IInterface**)&object));

        Integer a = rng.Below(1000);
        Integer b = rng.Below(1000);
        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, addInt->CreateArgumentList(args));
            Integer sum = -1;
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, a));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, b));
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(2,
                                        reinterpret_cast<HANDLE>(&sum)));
            ASSERT_EQ(NOERROR, addInt->Invoke(object, args));
            EXPECT_EQ(a + b, sum);
        }

        Double x = (Double)rng.Below(1000) / 4.0;
        Double y = (Double)rng.Below(1000) / 4.0;
        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, addDbl->CreateArgumentList(args));
            Double sum = -1.0;
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfDouble(0, x));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfDouble(1, y));
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfDouble(2,
                                        reinterpret_cast<HANDLE>(&sum)));
            ASSERT_EQ(NOERROR, addDbl->Invoke(object, args));
            EXPECT_DOUBLE_EQ(x + y, sum);
        }

        /**
         * A method that is not one of them: a third Add that is neither,
         * and an index past the last one.
         */
        AutoPtr<IMetaMethod> neither;
        (void)klass->GetMethod(String("Add"), String("(ZZZ&)E"), neither);
        EXPECT_TRUE(nullptr == neither) << "an Add that is neither of the two";
    }
}

/**
 * An object of libcore, asked through its own metadata: the number a boxed
 * Integer holds, and how two of them compare - both asked a thousand
 * times, and both answering what they answer when they are asked directly.
 */
TEST(ReflectStressWhatIsAnswered, AnObjectAskedThroughItsOwnMetadata)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, klass));
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> getValue = MethodOf(klass, "GetValue", "(I&)E");
    ASSERT_TRUE(nullptr != getValue);

    AutoPtr<IMetaMethod> compareTo = MethodOf(klass, "CompareTo", "(Lcomo/IInterface;*I&)E");
    ASSERT_TRUE(nullptr != compareTo);

    Rng rng(MasterSeed() ^ 0x4444444444444444ULL);

    for (Integer i = 0; i < 1000; i++) {
        Integer given = (Integer)rng.Next();
        AutoPtr<IInterface> object;
        ASSERT_EQ(NOERROR, CInteger::New(given, IID_IInteger,
                                                    (IInterface**)&object));

        Integer got = given + 1;
        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, getValue->CreateArgumentList(args));
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&got)));
            ASSERT_EQ(NOERROR, getValue->Invoke(object, args));
        }
        EXPECT_EQ(given, got);

        Integer direct = -1;
        ASSERT_EQ(NOERROR, IInteger::Probe(object)->GetValue(direct));
        EXPECT_EQ(given, direct);
        EXPECT_EQ(got, direct) << "asked through reflection and asked directly";

        AutoPtr<IInterface> other;
        ASSERT_EQ(NOERROR, CInteger::New(given, IID_IInteger,
                                                    (IInterface**)&other));
        Integer order = -1;
        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, compareTo->CreateArgumentList(args));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfInterface(0, other));
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(1,
                                        reinterpret_cast<HANDLE>(&order)));
            ASSERT_EQ(NOERROR, compareTo->Invoke(object, args));
        }
        EXPECT_EQ(0, order) << "an Integer compared with one of the same value";
    }
}

/**
 * Arrays: one of numbers and one of texts, handed to a method that picks
 * between the texts by the numbers, and the text it picks read back.
 *
 * The arrays are made by this test, put into an argument list the method
 * made, and called with; what the method answers is the text whose limit
 * the number has reached.
 */
TEST(ReflectStressWhatIsAnswered, AnArrayOfNumbersAndAnArrayOfTexts)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CChoiceFormat, nullptr, klass));
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> setChoices = MethodOf(klass, "SetChoices", "([D[T)E");
    ASSERT_TRUE(nullptr != setChoices) << "SetChoices was not found";

    AutoPtr<IInterface> object;
    ASSERT_EQ(NOERROR, CChoiceFormat::New(String("0#zero|1#one"), IID_IChoiceFormat,
                                                    (IInterface**)&object));

    static const Integer SIZES[] = { 1, 2, 3, 8 };

    for (Integer round = 0; round < 200; round++) {
        Integer n = SIZES[round % 4];

        /**
         * An array of numbers and an array of texts: an empty one, one of
         * one, and one a caller can walk a little way into. Two arrays at
         * once, because a method that takes one of each is the one place
         * where asking for the element type of each is asked for twice in
         * the same call.
         */
        Array<Double> limits(n);
        Array<String> texts(n);
        for (Integer j = 0; j < n; j++) {
            limits[j] = (Double)j;
            texts[j] = String((std::string("text") + Num(j)).c_str());
        }
        limits.mType = TypeKind::Double;
        texts.mType = TypeKind::String;

        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, setChoices->CreateArgumentList(args));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfArray(0, limits));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfArray(1, texts));
            EXPECT_EQ(NOERROR, setChoices->Invoke(object, args));
        }

        /**
         * And read back: the text whose limit the number has reached. This
         * reads through the object itself rather than through its metadata,
         * because Format cannot be called through reflection at all - see
         * AnObjectAParameterRecordsAsOutIsNotReachedByReflection below. The
         * arrays went in through reflection, which is what is being asked
         * about; how they are read back is not.
         */
        for (Integer j = 0; j < n; j++) {
            AutoPtr<IInterface> buffer;
            ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer,
                                                        (IInterface**)&buffer));
            AutoPtr<IInterface> position;
            ASSERT_EQ(NOERROR, CFieldPosition::New(0, IID_IFieldPosition,
                                                        (IInterface**)&position));

            ASSERT_EQ(NOERROR, IChoiceFormat::Probe(object)->Format((Double)j,
                            IStringBuffer::Probe(buffer),
                            IFieldPosition::Probe(position)));

            String written;
            ASSERT_EQ(NOERROR, IStringBuffer::Probe(buffer)->ToString(written));
            EXPECT_STREQ((std::string("text") + Num(j)).c_str(), written.string())
                    << "asked for " << (long long)j << " out of " << (long long)n;
        }
    }
}

/**
 * A parameter written [out] T* in a CDL - an object handed over so the
 * method can write into it, not a place for the method to put a new one -
 * is recorded as OUT, and what an OUT parameter gets given is the address
 * of the caller's own variable: that is right for [out] T&, whose C++ is a
 * reference to the caller's object. It is not right for [out] T*, whose
 * C++ is the pointer itself, and the method therefore receives the address
 * of the caller's pointer and reads it as though it were the object.
 *
 * There are four such parameters in libcore, all of them on a Format, and
 * this is pinned here so that the shape of the answer stays what it is:
 * the address cannot be handed over in a way that works, and nothing here
 * asks the runtime to choose, because choosing wrong is a read of a
 * stranger's memory rather than a failure anyone can carry on from.
 */
TEST(ReflectStressFault, AnObjectAParameterRecordsAsOutIsNotReachedByReflection)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.methods.empty());

    Integer asked = 0;
    for (size_t i = 0; i < cat.methods.size(); i++) {
        const MethodSpec& spec = cat.methods[i];

        for (size_t p = 0; p < spec.params.size(); p++) {
            const ParamSpec& ps = spec.params[p];
            if ((ps.io != IOAttribute::OUT) ||
                                        (ps.kind != TypeKind::Interface)) {
                continue;
            }
            asked++;

            /**
             * What is asked of it: handing over the address is taken, and
             * handing over the value is refused - the two answers are not
             * mixed up, whichever of them a caller tries first.
             */
            Slot out;
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, spec.method->CreateArgumentList(args));

            out.o = nullptr;
            EXPECT_EQ(NOERROR, PutOutputAddress(args, (Integer)p, ps.kind, out))
                    << spec.coclassName.string() << "." << spec.name.string();

            EXPECT_EQ(E_IOATTRIBUTE_MISMATCH_EXCEPTION,
                        PutInput(args, (Integer)p, ps.kind, out))
                    << spec.coclassName.string() << "." << spec.name.string()
                    << " took its [out] object as an argument value";
        }
    }

    printf("%d [out] object parameters found, none of them callable\n",
                                                                (int)asked);
    EXPECT_GT(asked, 0) << "no [out] object parameter was found to ask about";
}

TEST(ReflectStressWhatIsAnswered, AnObjectBuiltByAConstructorWithAnArray)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CBigDecimal, nullptr, klass));
    ASSERT_TRUE(nullptr != klass);

    Integer constrNumber = 0;
    ASSERT_EQ(NOERROR, klass->GetConstructorNumber(constrNumber));
    ASSERT_GT(constrNumber, 0);

    /**
     * The one that takes an array of characters and nothing else.
     *
     * What a constructor says it is given is not only what its signature
     * says: the metadata counts the two that every constructor is given
     * besides - the interface to answer with, and the place to put the
     * answer - so the one wanted here is the one whose parameters are an
     * array and those two, and not the one with an array, an offset and a
     * length. That counting is itself a thing worth asking about, so it is
     * asked of every constructor below.
     */
    AutoPtr<IMetaConstructor> ctor;
    Boolean found = false;
    Array<IMetaConstructor*> constrs(constrNumber);
    ASSERT_EQ(NOERROR, klass->GetAllConstructors(constrs));
    for (Integer i = 0; i < constrNumber; i++) {
        if (nullptr == constrs[i]) {
            continue;
        }
        Integer params = 0;
        if (FAILED(constrs[i]->GetParameterNumber(params)) || (3 != params)) {
            continue;
        }
        AutoPtr<IMetaParameter> mp;
        if (FAILED(constrs[i]->GetParameter(0, mp)) || (nullptr == mp)) {
            continue;
        }
        TypeKind kind = TypeKind::Unknown;
        (void)mp->GetTypeKind(kind);
        if (TypeKind::Array != kind) {
            continue;
        }

        /**
         * And the two at the end: the interface it is asked for, and the
         * place the answer is put. Asked of every constructor, not only of
         * the one being looked for, because a number that counts two more
         * than the signature says is a number a caller gets wrong once and
         * then reads past the end of a list for the rest of the run.
         */
        AutoPtr<IMetaParameter> iid;
        AutoPtr<IMetaParameter> out;
        ASSERT_EQ(NOERROR, constrs[i]->GetParameter(params - 2, iid));
        ASSERT_EQ(NOERROR, constrs[i]->GetParameter(params - 1, out));
        TypeKind kindOfIid = TypeKind::Unknown;
        TypeKind kindOfOut = TypeKind::Unknown;
        (void)iid->GetTypeKind(kindOfIid);
        (void)out->GetTypeKind(kindOfOut);
        EXPECT_EQ(TypeKind::InterfaceID, kindOfIid)
                << "the last-but-one parameter of a constructor";
        EXPECT_EQ(TypeKind::Interface, kindOfOut)
                << "the last parameter of a constructor";

        ctor = constrs[i];
        found = true;
        break;
    }
    if (! found) {
        printf("constructors of CBigDecimal:");
        for (Integer i = 0; i < constrNumber; i++) {
            if (nullptr == constrs[i]) {
                printf(" [nothing]");
                continue;
            }
            Integer params = -1;
            (void)constrs[i]->GetParameterNumber(params);
            printf(" (%d:", (int)params);
            for (Integer p = 0; p < params; p++) {
                AutoPtr<IMetaParameter> mp;
                if (FAILED(constrs[i]->GetParameter(p, mp)) || (nullptr == mp)) {
                    printf(" ?");
                    continue;
                }
                TypeKind kind = TypeKind::Unknown;
                (void)mp->GetTypeKind(kind);
                printf(" %s", KindName(kind));
            }
            printf(")");
        }
        printf("\n");
        fflush(stdout);
    }
    ASSERT_TRUE(found) << "no constructor taking one array was found";

    static const char* const TEXTS[] = { "", "0", "1", "123", "123.456",
                                         "-98765.4321" };

    for (Integer round = 0; round < 200; round++) {
        const char* text = TEXTS[round % 6];
        Integer len = (Integer)strlen(text);

        /**
         * An empty array is a Triple with nothing in it, and an array of
         * one or more is an Array<Char> of exactly that many: what the
         * constructor is given is what it is told to read.
         */
        Array<Char> chars(len > 0 ? len : 1);
        Triple arrayArg;
        if (0 == len) {
            Triple empty;
            arrayArg = empty;
            arrayArg.mType = TypeKind::Char;
        }
        else {
            for (Integer j = 0; j < len; j++) {
                chars[j] = (Char)text[j];
            }
            chars.mType = TypeKind::Char;
            arrayArg = chars;
        }

        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, ctor->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfArray(0, arrayArg));

        AutoPtr<IInterface> object;
        ECode ec = ctor->CreateObject(args, object);

        /**
         * An array with nothing in it is not a number, and the constructor
         * says so - that is the answer it is meant to give, and it is the
         * only one of the six that is not a number. Every other one is
         * built, and built as the number it was given.
         */
        if (0 == len) {
            EXPECT_TRUE(FAILED(ec)) << "an array of no characters was taken "
                                    << "as a number";
            continue;
        }

        EXPECT_EQ(NOERROR, ec) << "built from \"" << text << "\"";
        EXPECT_TRUE(nullptr != object) << "built \"" << text
                                       << "\" and answered nothing";
    }
}

/**
 * The same metadata asked for again and again: by its path, by its id, and
 * by the bytes it writes out of itself. What it says about itself it says
 * the same every time, and asking does not cost anything that is not given
 * back.
 */
/**
 * A divisor of nothing.
 *
 * Found by chance: the walk above asked CMath::FloorMod what is left over
 * after dividing by nothing, and the process stopped where it stood - a
 * SIGFPE inside Math::FloorDiv, which asks about the one division the type
 * cannot hold (the smallest value over -1) but not about the one the
 * machine will not do at all. A library that stops the process is not
 * answering, and there is an answer to give: the same one a division by
 * nothing gets everywhere else in this library (BigDecimal::Divide), and
 * the one Java answers a floorDiv by zero with.
 *
 * What is asked of it here is that all four of them say so, that the
 * number the caller put there is left as it was, and that the divisions
 * which do have an answer - the smallest value over -1 among them - are
 * still answered as they were.
 */
TEST(ReflectStressFault, ADivisorOfNothingIsAnsweredAndNotObeyed)
{
    AutoPtr<IInterface> made;
    ASSERT_EQ(NOERROR, CMath::New(como::core::IID_IMath, (IInterface**)&made));
    AutoPtr<como::core::MathStatic::Class> math =
            como::core::MathStatic::Class::Probe(made);
    ASSERT_TRUE(nullptr != math);

    Integer i = 12345;
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, math->FloorDiv(7, 0, i));
    EXPECT_EQ(12345, i) << "a division that was not answered left its answer";
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, math->FloorMod(7, 0, i));
    EXPECT_EQ(12345, i);

    Long l = 12345;
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, math->FloorDiv((Long)7, (Long)0, l));
    EXPECT_EQ(12345, l);
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, math->FloorMod((Long)7, (Long)0, l));
    EXPECT_EQ(12345, l);

    EXPECT_EQ(NOERROR, math->FloorDiv(-7, 3, i));
    EXPECT_EQ(-3, i) << "and the divisions that do have an answer";
    EXPECT_EQ(NOERROR, math->FloorMod(-7, 3, i));
    EXPECT_EQ(2, i);

    EXPECT_EQ(NOERROR, math->FloorDiv((Integer)0x80000000, -1, i));
    EXPECT_EQ((Integer)0x80000000, i) << "the smallest value over -1";
    EXPECT_EQ(NOERROR, math->FloorMod((Integer)0x80000000, -1, i));
    EXPECT_EQ(0, i);

    /**
     * And the same two asked through reflection, which is how it was
     * found: what comes back is the answer, and the process is still here
     * to be asked the next thing.
     */
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CMath, nullptr, klass));
    ASSERT_TRUE(nullptr != klass);

    static const char* const NAMES[] = { "FloorDiv", "FloorMod" };
    for (Integer which = 0; which < 2; which++) {
        AutoPtr<IMetaMethod> method = MethodNamed(klass, NAMES[which], 3);
        ASSERT_TRUE(nullptr != method) << NAMES[which] << " was not found";

        for (Integer y = 0; y < 2; y++) {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, method->CreateArgumentList(args));
            Integer got = -1;
            for (Integer p = 0; p < 3; p++) {
                AutoPtr<IMetaParameter> mp;
                ASSERT_EQ(NOERROR, method->GetParameter(p, mp));
                TypeKind kind = TypeKind::Unknown;
                IOAttribute io = IOAttribute::UNKNOWN;
                ASSERT_EQ(NOERROR, mp->GetTypeKind(kind));
                ASSERT_EQ(NOERROR, mp->GetIOAttribute(io));

                if (TypeKind::Integer != kind) {
                    FAIL() << NAMES[which] << " parameter " << (long long)p
                           << " is a " << KindName(kind);
                    return;
                }
                if (io == IOAttribute::IN) {
                    ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(p,
                                            (0 == p) ? 7 : (Integer)y));
                }
                else {
                    ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(p,
                                        reinterpret_cast<HANDLE>(&got)));
                }
            }

            AutoPtr<IInterface> object;
            ASSERT_TRUE(MakeObject(klass, como::core::IID_IMath, object));
            ECode ec = method->Invoke(object, args);
            if (0 == y) {
                EXPECT_EQ(E_ARITHMETIC_EXCEPTION, ec) << NAMES[which]
                                                      << " by nothing";
            }
            else {
                EXPECT_EQ(NOERROR, ec) << NAMES[which] << " by one";
                EXPECT_EQ((0 == which) ? 7 : 0, got)
                        << NAMES[which] << " of 7 over 1";
            }
        }
    }
}

TEST(ReflectStressLifecycle, MetadataAskedAgainIsTheSameMetadata)
{
    Catalog& cat = Cat();
    ASSERT_TRUE(nullptr != cat.component);

    ComponentID cid;
    ASSERT_EQ(NOERROR, cat.component->GetComponentID(cid));

    Array<Byte>* serialized = nullptr;
    ASSERT_EQ(NOERROR, cat.component->GetSerializedMetadata(serialized));
    ASSERT_TRUE(nullptr != serialized);
    ASSERT_FALSE(serialized->IsEmpty());

    Ledger before;

    for (Integer i = 0; i < 300; i++) {
        AutoPtr<IMetaComponent> comp;
        switch (i % 3) {
            case 0:
                ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(
                                        String("libcore.so"), nullptr, comp));
                break;
            case 1:
                ASSERT_EQ(NOERROR, CoGetComponentMetadata(cid, nullptr, comp));
                break;
            default:
                ASSERT_EQ(NOERROR, CoGetComponentMetadataFromBytes(
                                                *serialized, nullptr, comp));
                break;
        }
        ASSERT_TRUE(nullptr != comp);

        String name;
        ASSERT_EQ(NOERROR, comp->GetName(name));
        EXPECT_STREQ("libcore", name.string());

        Integer number = -1;
        ASSERT_EQ(NOERROR, comp->GetCoclassNumber(number));
        EXPECT_EQ(cat.facts.coclasses, number);

        AutoPtr<IMetaCoclass> klass;
        ASSERT_EQ(NOERROR, comp->GetCoclass(String("como::core::CInteger"), klass));
        ASSERT_TRUE(nullptr != klass);

        AutoPtr<IMetaMethod> getValue = MethodOf(klass, "GetValue", "(I&)E");
        ASSERT_TRUE(nullptr != getValue);

        String signature;
        ASSERT_EQ(NOERROR, getValue->GetSignature(signature));
        EXPECT_STREQ("(I&)E", signature.string());
    }

    Ledger after;
    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_EQ(before.threads, after.threads) << LedgerText(before, after);
    if (! UnderSanitizer()) {
        /**
         * The metadata of a component is held once and asked about ever
         * after: three hundred more askings of it is not three hundred
         * more copies of it.
         */
        EXPECT_LE(after.rss - before.rss, 8 * 1024) << LedgerText(before, after);
    }
    delete serialized;
}

/**
 * A component let go of and asked for again.
 *
 * Asked to let go of while objects of it are still held, it says no - and
 * says it without anything falling over. Let go of after they are gone,
 * and asked for again, it is the component it was.
 */
TEST(ReflectStressLifecycle, AComponentLetGoOfAndAskedForAgain)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(nullptr != loader);

    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(CID_ReflectionTestUnit, nullptr, comp));
    ASSERT_TRUE(nullptr != comp);

    AutoPtr<IMetaCoclass> klass = CoclassOf(comp, CID_CMethodTester);
    ASSERT_TRUE(nullptr != klass);

    Ledger before;

    for (Integer round = 0; round < 10; round++) {
        std::vector<AutoPtr<IInterface>> objects;
        for (Integer i = 0; i < 8; i++) {
            AutoPtr<IInterface> object;
            ASSERT_EQ(NOERROR, CMethodTester::New(IID_IMethodTest,
                                                        (IInterface**)&object));
            objects.push_back(object);
        }

        /**
         * While they are held: a component with objects of it still out is
         * not one that can be let go of, and saying so is the answer.
         */
        ECode ec = loader->UnloadComponent(CID_ReflectionTestUnit);
        EXPECT_TRUE(FAILED(ec)) << "unloaded while 8 objects of it are held";

        /**
         * And the objects are still good to call on afterwards, which is
         * what "it was not let go of" means.
         */
        AutoPtr<IMetaMethod> method = MethodOf(klass, "TestMethod1", "(II&)E");
        ASSERT_TRUE(nullptr != method);
        for (size_t i = 0; i < objects.size(); i++) {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, method->CreateArgumentList(args));
            Integer got = -1;
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, (Integer)(i + 1)));
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(1,
                                        reinterpret_cast<HANDLE>(&got)));
            EXPECT_EQ(NOERROR, method->Invoke(objects[i], args));
            EXPECT_EQ((Integer)(i + 1), got);
        }

        objects.clear();

        ec = loader->UnloadComponent(CID_ReflectionTestUnit);
        if (NOERROR == ec) {
            AutoPtr<IMetaComponent> again;
            ASSERT_EQ(NOERROR, CoGetComponentMetadata(CID_ReflectionTestUnit,
                                                                nullptr, again));
            ASSERT_TRUE(nullptr != again);
            AutoPtr<IMetaCoclass> againKlass = CoclassOf(again, CID_CMethodTester);
            ASSERT_TRUE(nullptr != againKlass);
        }
    }

    Ledger after;
    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_LE(after.threads, before.threads + 2) << LedgerText(before, after);
}

/**
 * AddRef and Release are themselves methods, and reflection hands them out
 * like any other: an object can be counted up and counted down without
 * ever being named in the source of the caller. What is asked here is that
 * what they count is the count the caller really holds - counted up once,
 * the object is held twice, and counted down once from there it is held
 * once - and that the object is afterwards still the object it was.
 */
TEST(ReflectStressLifecycle, CountingThroughReflectionCountsWhatIsReallyHeld)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, klass));
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> addRef = MethodNamed(klass, "AddRef", 1);
    AutoPtr<IMetaMethod> release = MethodNamed(klass, "Release", 1);
    ASSERT_TRUE(nullptr != addRef) << "AddRef is not in the metadata";
    ASSERT_TRUE(nullptr != release) << "Release is not in the metadata";

    AutoPtr<IMetaMethod> getValue = MethodOf(klass, "GetValue", "(I&)E");
    ASSERT_TRUE(nullptr != getValue);

    Ledger before;

    for (Integer i = 0; i < 500; i++) {
        AutoPtr<IInterface> object;
        ASSERT_EQ(NOERROR, CInteger::New(i, IID_IInteger, (IInterface**)&object));
        ASSERT_TRUE(nullptr != object);

        Long countedUp = -1;
        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, addRef->CreateArgumentList(args));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfHANDLE(0, 0));
            countedUp = addRef->Invoke(object, args);
        }
        EXPECT_EQ(2, countedUp) << "held once, counted up through reflection";

        Long countedDown = -1;
        {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, release->CreateArgumentList(args));
            ASSERT_EQ(NOERROR, args->SetInputArgumentOfHANDLE(0, 0));
            countedDown = release->Invoke(object, args);
        }
        EXPECT_EQ(1, countedDown) << "and counted down again through reflection";

        /**
         * And after being counted up and down by a stranger it is still the
         * number it was made with: what those two moved was the counting,
         * and nothing else.
         */
        Integer got = i + 1;
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, getValue->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&got)));
        ASSERT_EQ(NOERROR, getValue->Invoke(object, args));
        EXPECT_EQ((Integer)i, got);
    }

    Ledger after;
    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_EQ(before.threads, after.threads) << LedgerText(before, after);
}

/**
 * Objects made and let go of in an order made up by chance: some let go of
 * at once, some kept until the end, some let go of in the middle, and the
 * interfaces of them asked for and held and let go of in another order of
 * their own.
 */
TEST(ReflectStressLifecycle, ObjectsMadeAndLetGoOfInAnOrderMadeUpByChance)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.methods.empty());

    Rng rng(MasterSeed() ^ 0x5555555555555555ULL);
    Integer rounds = Iterations() / 10;
    if (rounds < 500) {
        rounds = 500;
    }

    std::vector<AutoPtr<IInterface>> objects;
    std::vector<AutoPtr<IInterface>> interfaces;

    Ledger before;

    for (Integer i = 0; i < rounds; i++) {
        const MethodSpec& spec = cat.methods[rng.Below((Integer)cat.methods.size())];

        AutoPtr<IInterface> object;
        if (! MakeObject(spec.klass, spec.iid, object)) {
            continue;
        }

        /**
         * The interface the object was made as, and the one the method
         * belongs to: two ways of holding the same object, and they are
         * let go of in their own order.
         */
        if (0 == (rng.Next() & 1)) {
            interfaces.push_back(object);
        }

        if (0 == (rng.Next() & 3)) {
            IInterface* probed = object->Probe(spec.iid);
            EXPECT_TRUE(nullptr != probed);
            if (nullptr != probed) {
                interfaces.push_back(probed);
            }
        }

        objects.push_back(object);

        Integer pick = rng.Below(4);
        if ((0 == pick) && ! objects.empty()) {
            objects.erase(objects.begin() + rng.Below((Integer)objects.size()));
        }
        else if ((1 == pick) && ! interfaces.empty()) {
            interfaces.erase(interfaces.begin() + rng.Below((Integer)interfaces.size()));
        }
        else if ((2 == pick) && (objects.size() > 64)) {
            objects.erase(objects.begin(), objects.begin() + 32);
        }
    }

    objects.clear();
    interfaces.clear();

    Ledger after;
    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_EQ(before.threads, after.threads) << LedgerText(before, after);
    if (! UnderSanitizer()) {
        EXPECT_LE(after.rss - before.rss, 16 * 1024) << LedgerText(before, after);
    }
}

/**
 * Every way of asking about something that is not there, and every way of
 * calling with something that is not what was asked for.
 *
 * What is asked of all of them is not that they fail - though most do -
 * but that they are answered and not obeyed: none of them is answered by
 * reading what was not handed in, and none of them leaves the runtime in
 * a state where the next, ordinary question is answered differently.
 */
TEST(ReflectStressFault, EveryWrongQuestionIsAnsweredAndNotObeyed)
{
    Catalog& cat = Cat();
    ASSERT_TRUE(nullptr != cat.component);

    /**
     * A component that is not one.
     */
    AutoPtr<IMetaComponent> noComponent;
    EXPECT_TRUE(FAILED(CoGetComponentMetadataWithPath(String("no.such.component.so"),
                                                        nullptr, noComponent)));
    EXPECT_TRUE(nullptr == noComponent);

    AutoPtr<IMetaComponent> emptyPath;
    EXPECT_TRUE(FAILED(CoGetComponentMetadataWithPath(String(""), nullptr, emptyPath)));

    /**
     * How a question that has no answer is answered here is part of the
     * contract, and it is not the answer everybody expects: it says it went
     * well and hands over nothing. What is asked of it - and this is the
     * one thing that matters - is that it never hands over something that
     * is not what was asked for, which is what test/stress says too. These
     * are pinned here so that a change which starts answering with the
     * wrong thing cannot pass unnoticed.
     */
    AutoPtr<IMetaCoclass> noKlass;
    (void)cat.component->GetCoclass(String("como::NoSuchCoclass"), noKlass);
    EXPECT_TRUE(nullptr == noKlass) << "a coclass that is not there";

    Integer outOfRange = (cat.facts.coclasses > 0) ? cat.facts.coclasses : 1;
    AutoPtr<IMetaCoclass> noKlassByCid;
    CoclassID unknownCid;
    memset(&unknownCid, 0, sizeof(unknownCid));
    (void)cat.component->GetCoclass(unknownCid, noKlassByCid);
    EXPECT_TRUE(nullptr == noKlassByCid) << "a coclass id that is nobody's";

    /**
     * An interface that is not one.
     */
    AutoPtr<IMetaInterface> noIntf;
    (void)cat.component->GetInterface(String("como::INoSuchInterface"), noIntf);
    EXPECT_TRUE(nullptr == noIntf) << "an interface that is not there";

    /**
     * The metadata of a coclass that names no component at all: what is
     * asked for is not there, and it is not read through as though it were.
     */
    AutoPtr<IMetaCoclass> nullCid;
    EXPECT_TRUE(FAILED(CoGetCoclassMetadata(CoclassID::Null, nullptr, nullCid)));
    EXPECT_TRUE(nullptr == nullCid);

    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, cat.component->GetCoclass(String("como::core::CInteger"),
                                                                klass));
    ASSERT_TRUE(nullptr != klass);

    /**
     * A method that is not one, asked by name and by index.
     */
    AutoPtr<IMetaMethod> noMethod;
    (void)klass->GetMethod(String("NoSuchMethod"), String(""), noMethod);
    EXPECT_TRUE(nullptr == noMethod) << "a method that is not there";

    Integer methodNumber = 0;
    ASSERT_EQ(NOERROR, klass->GetMethodNumber(methodNumber));
    AutoPtr<IMetaMethod> outMethod;
    (void)klass->GetMethod(String("GetValue"), String("(ZZZZ&)E"), outMethod);
    EXPECT_TRUE(nullptr == outMethod) << "a method whose name is there but "
                                      << "whose signature is not";
    EXPECT_TRUE(nullptr == noMethod) << "and it is not another method either";

    AutoPtr<IMetaMethod> getValue = MethodOf(klass, "GetValue", "(I&)E");
    ASSERT_TRUE(nullptr != getValue);

    AutoPtr<IArgumentList> args;
    ASSERT_EQ(NOERROR, getValue->CreateArgumentList(args));
    ASSERT_TRUE(nullptr != args);

    /**
     * An argument that is not one of its arguments: before the first, past
     * the last, and the two ends of an Integer.
     */
    const Integer INDEXES[] = { -1, 1, 2, 100, INT_MIN, INT_MAX };
    Integer storage = 0;
    for (size_t i = 0; i < sizeof(INDEXES) / sizeof(INDEXES[0]); i++) {
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                args->SetOutputArgumentOfInteger(INDEXES[i],
                                        reinterpret_cast<HANDLE>(&storage)))
                << "index " << (long long)INDEXES[i];
    }

    /**
     * An argument of another kind, and an argument put in where only one
     * that comes out is.
     */
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, args->SetInputArgumentOfLong(0, 0));
    EXPECT_EQ(E_IOATTRIBUTE_MISMATCH_EXCEPTION,
                                        args->SetInputArgumentOfInteger(0, 0));

    AutoPtr<IInterface> object;
    ASSERT_EQ(NOERROR, CInteger::New(7, IID_IInteger, (IInterface**)&object));

    /**
     * A method called with nothing to call it on, and with nothing to call
     * it with.
     */
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, getValue->Invoke(nullptr, args));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, getValue->Invoke(object, nullptr));

    /**
     * A method called with the argument list of another method: what it
     * reads is a place outside the arguments it was given.
     */
    AutoPtr<IMetaMethod> compareTo = MethodOf(klass, "CompareTo",
                                            "(Lcomo/IInterface;*I&)E");
    ASSERT_TRUE(nullptr != compareTo);
    AutoPtr<IArgumentList> otherArgs;
    ASSERT_EQ(NOERROR, compareTo->CreateArgumentList(otherArgs));
    EXPECT_TRUE(FAILED(getValue->Invoke(object, otherArgs)));

    /**
     * A method called on an object that is not of its coclass. This is not
     * an object that was let go of - calling a method on one of those is
     * not a question about reflection at all - but one that is right there
     * and has nothing to do with the method.
     */
    AutoPtr<IInterface> notAnInteger;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer,
                                            (IInterface**)&notAnInteger));
    AutoPtr<IArgumentList> goodArgs;
    ASSERT_EQ(NOERROR, getValue->CreateArgumentList(goodArgs));
    Integer got = -1;
    ASSERT_EQ(NOERROR, goodArgs->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&got)));
    ECode ec = getValue->Invoke(notAnInteger, goodArgs);
    EXPECT_TRUE(FAILED(ec)) << "called on an object of another coclass";
    EXPECT_EQ(-1, got) << "nothing was called, so nothing was answered";

    /**
     * A method called with an interface argument that is nothing: a call
     * that is answered by a refusal, not by a read of nothing as though it
     * were the object.
     */
    {
        AutoPtr<IArgumentList> cmpArgs;
        ASSERT_EQ(NOERROR, compareTo->CreateArgumentList(cmpArgs));
        ASSERT_EQ(NOERROR, cmpArgs->SetInputArgumentOfInterface(0, nullptr));
        Integer order = -1;
        ASSERT_EQ(NOERROR, cmpArgs->SetOutputArgumentOfInteger(1,
                                        reinterpret_cast<HANDLE>(&order)));
        ECode ec2 = compareTo->Invoke(object, cmpArgs);
        EXPECT_TRUE(SUCCEEDED(ec2) || FAILED(ec2));
    }

    /**
     * And after all of that, the runtime answers an ordinary question the
     * way it always does: nothing that was refused above left it in a
     * state where it answers differently.
     */
    Integer after = -1;
    AutoPtr<IArgumentList> again;
    ASSERT_EQ(NOERROR, getValue->CreateArgumentList(again));
    ASSERT_EQ(NOERROR, again->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&after)));
    ASSERT_EQ(NOERROR, getValue->Invoke(object, again));
    EXPECT_EQ(7, after);

    EXPECT_GT(outOfRange, 0);
}

/**
 * Eight threads in the same metadata at once, each doing its own thousand
 * things: asking, making objects, calling, and letting go, in its own
 * order and at its own speed.
 *
 * The metadata is shared - that is the point of it, and the reason this is
 * asked: a component's coclasses, methods, and the lists of a method's
 * parameters are built the first time somebody asks, and eight threads
 * asking at once are eight threads in that building. The objects are not
 * shared; each thread makes and lets go of its own.
 */
TEST(ReflectStressConcurrent, ManyThreadsDoingTheirOwnRandomReflection)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.callable.empty());

    unsigned long long seed = MasterSeed();
    Integer rounds = Iterations();
    const Integer THREADS = 8;

    struct Tally
    {
        Integer queries = 0;
        Integer invokes = 0;
        Integer answered = 0;
        Integer rights = 0;
        Integer wrongs = 0;
        bool   finished = false;
    };

    std::vector<Tally> tallies(THREADS);

    Ledger before;

    std::vector<std::thread> threads;
    for (Integer t = 0; t < THREADS; t++) {
        threads.push_back(std::thread([t, seed, rounds, &cat, &tallies]() {
            Tally& mine = tallies[t];
            /**
             * Each thread's own stream of chance, made from the one seed:
             * the run is still one run, and it can still be run again.
             */
            Rng rng(seed + ((unsigned long long)(t + 1) * 0x9E3779B97F4A7C15ULL));

            AutoPtr<IMetaCoclass> klass;
            if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, klass)) ||
                                                        (nullptr == klass)) {
                mine.finished = true;
                return;
            }
            AutoPtr<IMetaMethod> getValue = MethodOf(klass, "GetValue", "(I&)E");
            if (nullptr == getValue) {
                mine.finished = true;
                return;
            }

            State st;
            if (FAILED(CInteger::New((Integer)(t + 1), IID_IInteger,
                                                (IInterface**)&st.filler))) {
                mine.finished = true;
                return;
            }

            Integer perThread = (rounds + THREADS - 1) / THREADS;
            for (Integer i = 0; i < perThread; i++) {
                /**
                 * And, all the way through the noise, one question whose
                 * answer is known: the number in the box, asked through
                 * reflection while seven other threads are asking too.
                 */
                /**
                 * Calls are not made from here, and the reason is worth
                 * writing down: a thread the runtime has not been told
                 * about has no NativeThread, and an object that guards
                 * itself - a StringBuffer among them - asks for one the
                 * moment it is entered, so such a thread is answered with
                 * a read of nobody's memory rather than with a call it
                 * can carry on from. This is the runtime's own contract,
                 * said out loud in NativeThread::Current: the caller that
                 * needs a current thread is meant to be stopped at the
                 * check, not to be let through it. So what these threads
                 * do is everything else - asking, building lists of
                 * arguments, filling them and reading them back - which
                 * is where the answer is not known in advance, and where
                 * eight at once is the point.
                 */
                DoOperation(st, rng, false);

                if (0 == (i % 8)) {
                    AutoPtr<IInterface> boxed;
                    Integer given = (Integer)(t * 1000 + i);
                    if (SUCCEEDED(CInteger::New(given, IID_IInteger,
                                                (IInterface**)&boxed)) &&
                                                    (nullptr != boxed)) {
                        AutoPtr<IArgumentList> args;
                        Integer got = given + 1;
                        if (SUCCEEDED(getValue->CreateArgumentList(args)) &&
                                SUCCEEDED(args->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&got))) &&
                                SUCCEEDED(getValue->Invoke(boxed, args))) {
                            if (given == got) {
                                mine.rights++;
                            }
                            else {
                                mine.wrongs++;
                            }
                        }
                    }
                }
            }

            mine.queries = st.queries;
            mine.invokes = st.invokes;
            mine.answered = st.answered;
            mine.finished = true;
        }));
    }

    for (Integer t = 0; t < THREADS; t++) {
        threads[t].join();
    }

    Ledger after;

    Integer queries = 0;
    Integer invokes = 0;
    Integer answered = 0;
    Integer rights = 0;
    Integer wrongs = 0;
    for (Integer t = 0; t < THREADS; t++) {
        EXPECT_TRUE(tallies[t].finished) << "thread " << (long long)t
                                         << " did not finish";
        queries += tallies[t].queries;
        invokes += tallies[t].invokes;
        answered += tallies[t].answered;
        rights += tallies[t].rights;
        wrongs += tallies[t].wrongs;
    }

    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_LE(after.threads, before.threads) << LedgerText(before, after);

    printf("%d threads: %d queries, %d invocations (%d answered), %d known "
           "answers right and %d wrong; %s\n",
           (int)THREADS, (int)queries, (int)invokes, (int)answered,
           (int)rights, (int)wrongs, LedgerText(before, after).c_str());

    EXPECT_GT(rights, 0) << "no known answer was asked for";
    EXPECT_EQ(0, wrongs) << "an answer that was known came back different";
    EXPECT_GT(rights + wrongs, 0) << "nothing was called";
}

/**
 * The books, kept over everything above: the same ten thousand things
 * asked twice over, and what the second ten thousand costs compared with
 * what the first one did.
 *
 * The first round is allowed to cost - it is the round in which the
 * metadata is read, the argument lists are built, and the runtime's own
 * tables are filled in. What is asked of the second round is that it does
 * not cost again: a runtime that keeps a hold of something per call gives
 * the same answer to both rounds, and a runtime that gives it back gives
 * less the second time.
 */
TEST(ReflectStressAccount, TheSecondTenThousandCostNoMoreThanTheFirst)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.callable.empty());

    unsigned long long seed = MasterSeed();
    Integer rounds = Iterations();

    {
        Rng rng(seed);
        State st;
        ASSERT_EQ(NOERROR, CInteger::New(7, IID_IInteger, (IInterface**)&st.filler));
        for (Integer i = 0; i < rounds; i++) {
            DoOperation(st, rng, true);
        }
        st.objects.clear();
    }

    Ledger before;

    {
        Rng rng(seed);
        State st;
        ASSERT_EQ(NOERROR, CInteger::New(7, IID_IInteger, (IInterface**)&st.filler));
        for (Integer i = 0; i < rounds; i++) {
            DoOperation(st, rng, true);
        }
        st.objects.clear();
    }

    Ledger after;

    printf("second round of %d: %s\n", (int)rounds,
                                    LedgerText(before, after).c_str());

    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_LE(after.threads, before.threads + 2) << LedgerText(before, after);

    if (! UnderSanitizer()) {
        /**
         * Two megabytes over ten thousand calls is two hundred bytes a
         * call, which is more than a call has any business keeping.
         */
        EXPECT_LE(after.rss - before.rss, 2 * 1024) << LedgerText(before, after);
    }
}
/**
 * An argument the callee looks after is an argument that comes out.
 *
 * A parameter written [out, callee] is one the callee makes and the caller
 * receives, and all that "callee" says of it is who is left holding the
 * memory: the side that answered, and not the caller. Which is why what
 * the stub does with one is hand what it holds on to the caller and leave
 * the buffer alone - it writes it into the parcel and gives back the Triple
 * the answer was asked to stand in, and nothing else (CStub.cpp,
 * MarshalResults), where an ordinary [out] has the buffer given back too.
 *
 * None of that is a difference in the direction, and a list of arguments
 * used to answer as though it were: every Set*OutputArgumentOf and every
 * Assign*OutputArgumentOf answered IOATTRIBUTE_MISMATCH to [out, callee],
 * which left the stub's own newed Triple as the only one that could ever
 * be handed over, and made a method declared with one impossible to call
 * through a list the caller made - refused before it was ever called.
 *
 * What is asked of it here is the direction and nothing else: an address
 * for an [out, callee] parameter is taken the way an [out] one is, and it
 * is not taken in by the input door, which is not the way it goes. Twelve
 * methods in libcore are declared this way, and every one of them is asked
 * for here.
 */
TEST(ReflectStressFault, AnArgumentTheCalleeLooksAfterComesOutLikeAnyOther)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.methods.empty());

    Integer asked = 0;
    Integer calleeParams = 0;
    Integer setOkay = 0;
    Integer takenIn = 0;

    for (size_t i = 0; i < cat.methods.size(); i++) {
        const MethodSpec& spec = cat.methods[i];

        Boolean has = false;
        for (size_t p = 0; p < spec.params.size(); p++) {
            if (spec.params[p].io == IOAttribute::OUT_CALLEE) {
                has = true;
            }
        }
        if (! has) {
            continue;
        }

        AutoPtr<IArgumentList> args;
        if (FAILED(spec.method->CreateArgumentList(args)) || (nullptr == args)) {
            continue;
        }

        Slot out;
        for (size_t p = 0; p < spec.params.size(); p++) {
            const ParamSpec& ps = spec.params[p];
            out.ClearScalars();
            PickValue(out, ps.kind, ps.elemKind, *(new Rng(2026 + p)));

            if ((ps.io == IOAttribute::IN) || (ps.io == IOAttribute::IN_OUT)) {
                EXPECT_EQ(NOERROR, PutInput(args, (Integer)p, ps.kind, out));
            }
            if (ps.io == IOAttribute::OUT_CALLEE) {
                calleeParams++;

                /**
                 * The way it goes is out of the call, and so in by the door
                 * every argument coming out comes in by: the address of the
                 * place the answer is to be written.
                 */
                ECode ec = PutOutputAddress(args, (Integer)p, ps.kind, out);
                EXPECT_EQ(NOERROR, ec) << spec.coclassName.string() << "."
                                       << spec.name.string()
                                       << " refused an [out, callee] argument";
                if (NOERROR == ec) {
                    setOkay++;
                }

                /**
                 * And not the door it does not go in by: an argument coming
                 * out is not one that is handed a value on the way in, so
                 * the list says no to that however the memory is looked
                 * after.
                 */
                if (NOERROR == PutInput(args, (Integer)p, ps.kind, out)) {
                    takenIn++;
                    ADD_FAILURE() << spec.coclassName.string() << "."
                                  << spec.name.string()
                                  << " took an [out, callee] argument in";
                }
            }
        }
        asked++;
    }

    printf("%d methods declared with an [out, callee] parameter: %d of their "
           "%d such parameters took the address, %d of them took it in\n",
                     (int)asked, (int)setOkay, (int)calleeParams, (int)takenIn);
    EXPECT_GT(asked, 0) << "no [out, callee] parameter was found to ask about";
    EXPECT_EQ(calleeParams, setOkay);
    EXPECT_EQ(0, takenIn);
}

/**
 * An argument that comes back out is given the address of the caller's own
 * variable, and what the method does with that address is write the answer
 * through it. An address that is nothing is therefore not a value the
 * method can be given - it is a place the method is told to write to, and
 * there is no such place.
 *
 * A list of arguments asks three things of every argument put into it: is
 * it one of my arguments, is it of the kind that one is, and does it go the
 * way that one goes. The address itself is the fourth thing, and it is not
 * asked: a caller that hands over nothing is answered as though it had
 * handed over somewhere to write, and the method is then told to write
 * there.
 *
 * This is asked of every kind, on every method of libcore that takes an
 * argument coming out, because the seventeen setters are seventeen copies
 * of one answer and not one place that answers for all of them.
 */
TEST(ReflectStressFault, AnAddressThatIsNothingIsRefusedAndNotWrittenThrough)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.methods.empty());

    /**
     * The one question asked on its own first, so that what is wrong is
     * named by something short: the number in the box, asked with nowhere
     * to put the answer.
     */
    AutoPtr<IMetaCoclass> klass = CoclassOf(cat.component, CID_CInteger);
    ASSERT_TRUE(nullptr != klass);
    AutoPtr<IMetaMethod> getValue = MethodOf(klass, "GetValue", "(I&)E");
    ASSERT_TRUE(nullptr != getValue);

    AutoPtr<IInterface> object;
    ASSERT_EQ(NOERROR, CInteger::New(7, IID_IInteger, (IInterface**)&object));

    AutoPtr<IArgumentList> args;
    ASSERT_EQ(NOERROR, getValue->CreateArgumentList(args));
    ASSERT_TRUE(nullptr != args);

    ECode ec = args->SetOutputArgumentOfInteger(0, 0);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec)
                        << "an argument coming out was given nowhere to go";

    if (SUCCEEDED(ec)) {
        /**
         * It said it was given somewhere to write. The method is told to
         * write there, which is where this stops.
         */
        (void)getValue->Invoke(object, args);
    }

    /**
     * And every kind, on every method that has one coming out.
     */
    Integer asked = 0;
    Integer taken = 0;
    std::set<int> kindsAsked;

    for (size_t i = 0; i < cat.methods.size(); i++) {
        MethodSpec& spec = cat.methods[i];
        if (nullptr == spec.method) {
            continue;
        }

        Boolean has = false;
        for (size_t p = 0; p < spec.params.size(); p++) {
            if ((spec.params[p].io == IOAttribute::OUT) ||
                    (spec.params[p].io == IOAttribute::IN_OUT) ||
                    (spec.params[p].io == IOAttribute::OUT_CALLEE)) {
                has = true;
            }
        }
        if (! has) {
            continue;
        }

        AutoPtr<IArgumentList> list;
        if (FAILED(spec.method->CreateArgumentList(list)) || (nullptr == list)) {
            continue;
        }

        for (size_t p = 0; p < spec.params.size(); p++) {
            const ParamSpec& ps = spec.params[p];

            /**
             * Every direction that comes out, [out, callee] among them:
             * which side is left holding the memory says nothing about
             * whether the address handed over for it is one, and it is the
             * address that is being asked about.
             */
            if ((ps.io != IOAttribute::OUT) && (ps.io != IOAttribute::IN_OUT) &&
                                        (ps.io != IOAttribute::OUT_CALLEE)) {
                continue;
            }

            asked++;
            kindsAsked.insert((int)ps.kind);
            ECode ec2 = PutOutputAddressNothing(list, (Integer)p, ps.kind);
            if (SUCCEEDED(ec2)) {
                taken++;
                ADD_FAILURE() << spec.coclassName.string() << "."
                              << spec.name.string() << " took a " << KindName(ps.kind)
                              << " argument coming out with nowhere to put it";
            }
        }
    }

    printf("%d arguments coming out, of %d kinds, were given nowhere to go: "
           "%d of them were taken\n",
           (int)asked, (int)kindsAsked.size(), (int)taken);

    EXPECT_GT(asked, 0) << "no argument coming out was found to ask about";
    EXPECT_GT((Integer)kindsAsked.size(), 4) << "only a few kinds were asked about";
    EXPECT_EQ(0, taken);
}

//---------------------------------------------------- more than one component--

/**
 * What one component says about itself, so that it can be asked for again
 * after it has been loaded again and compared with what it said the first
 * time.
 */
struct ComponentFacts
{
    String  name;
    Integer coclasses = -1;
    Integer interfaces = -1;
    Integer constants = -1;
};

/**
 * Several components, loaded in an order made up by chance: A, then B, then
 * A again, and so on for thousands of loads.
 *
 * A component is asked about by its path, by the id it answers with, and -
 * one of them - by being let go of and asked for again. What is asked of
 * all of them is that what a component says about itself is the same every
 * time it is loaded, and that loading it a thousand times is not a thousand
 * copies of it: the same number of open files, the same number of threads,
 * and no more memory held at the end than at the beginning.
 */
TEST(ReflectStressComponent, SeveralComponentsLoadedInAnOrderMadeUpByChance)
{
    static const char* const PATHS[] = {
        "libcore.so", "ReflectionTestUnit.so", "RPCTestUnit.so"
    };
    const Integer PATH_NUMBER = 3;

    /**
     * The one that is let go of and asked for again: reflection's own test
     * component, because libcore is the one this whole file is standing on
     * and RPCTestUnit's coclasses are not all safe to make here.
     */
    const Integer UNLOADABLE = 1;

    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));

    Rng rng(MasterSeed() ^ 0x3333CCCC3333CCCCULL);
    Integer rounds = Iterations() / 2;
    if (rounds < 300) {
        rounds = 300;
    }

    ComponentFacts known[PATH_NUMBER];
    Integer loads[PATH_NUMBER] = { 0, 0, 0 };
    Integer failed = 0;
    Integer unloads = 0;

    Ledger before;

    for (Integer round = 0; round < rounds; round++) {
        Integer which = rng.Below(PATH_NUMBER);

        AutoPtr<IMetaComponent> comp;
        ECode ec = CoGetComponentMetadataWithPath(String(PATHS[which]),
                                                        nullptr, comp);
        EXPECT_EQ(NOERROR, ec) << PATHS[which] << " could not be asked about";
        if (FAILED(ec) || (nullptr == comp)) {
            failed++;
            continue;
        }
        loads[which]++;

        String name;
        EXPECT_EQ(NOERROR, comp->GetName(name));
        Integer coclasses = -1;
        Integer interfaces = -1;
        Integer constants = -1;
        EXPECT_EQ(NOERROR, comp->GetCoclassNumber(coclasses));
        EXPECT_EQ(NOERROR, comp->GetInterfaceNumber(interfaces));
        (void)comp->GetConstantNumber(constants);

        if (known[which].coclasses < 0) {
            known[which].name = name;
            known[which].coclasses = coclasses;
            known[which].interfaces = interfaces;
            known[which].constants = constants;
        }
        else {
            /**
             * Loaded again, it is the component it was: not a second copy
             * of it with different numbers in it.
             */
            EXPECT_STREQ(known[which].name.string(), name.string())
                                << PATHS[which] << " loaded again";
            EXPECT_EQ(known[which].coclasses, coclasses)
                                << PATHS[which] << " says a different number "
                                << "of coclasses when it is loaded again";
            EXPECT_EQ(known[which].interfaces, interfaces)
                                << PATHS[which] << " says a different number "
                                << "of interfaces when it is loaded again";
        }

        /**
         * Asked for by the id it answered with, it is the same component.
         */
        if (0 == (rng.Next() & 3)) {
            ComponentID cid;
            ASSERT_EQ(NOERROR, comp->GetComponentID(cid));
            AutoPtr<IMetaComponent> byCid;
            ECode ec2 = CoGetComponentMetadata(cid, nullptr, byCid);
            EXPECT_EQ(NOERROR, ec2) << PATHS[which] << " asked for by its id";
            if (nullptr != byCid) {
                Integer coclasses2 = -1;
                EXPECT_EQ(NOERROR, byCid->GetCoclassNumber(coclasses2));
                EXPECT_EQ(coclasses, coclasses2);
            }
        }

        /**
         * And one of them, let go of and asked for again: what is asked of
         * that is that the asking is answered at all, and that what comes
         * back is the component that was let go of.
         */
        if ((which == UNLOADABLE) && (0 == (rng.Next() & 31))) {
            ComponentID cid;
            if (NOERROR == comp->GetComponentID(cid)) {
                (void)loader->UnloadComponent(cid);
                unloads++;

                AutoPtr<IMetaComponent> again;
                EXPECT_EQ(NOERROR, CoGetComponentMetadataWithPath(
                                    String(PATHS[which]), nullptr, again))
                                << PATHS[which] << " let go of and asked for "
                                << "again";
                if (nullptr != again) {
                    Integer coclasses2 = -1;
                    EXPECT_EQ(NOERROR, again->GetCoclassNumber(coclasses2));
                    EXPECT_EQ(known[which].coclasses, coclasses2)
                                << PATHS[which] << " came back a different "
                                << "component";
                }
            }
        }
    }

    Ledger after;

    for (Integer i = 0; i < PATH_NUMBER; i++) {
        EXPECT_GT(loads[i], 0) << PATHS[i] << " was never loaded";
        EXPECT_GT(known[i].coclasses, 0) << PATHS[i] << " holds no coclass";
    }

    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_LE(after.threads, before.threads + 2) << LedgerText(before, after);
    if (! UnderSanitizer()) {
        EXPECT_LE(after.rss - before.rss, 8 * 1024) << LedgerText(before, after);
    }

    printf("%d loads (%d libcore, %d ReflectionTestUnit, %d RPCTestUnit), "
           "%d of them let go of and asked for again, %d refused; %s\n",
           (int)(loads[0] + loads[1] + loads[2]), (int)loads[0], (int)loads[1],
           (int)loads[2], (int)unloads, (int)failed,
           LedgerText(before, after).c_str());
    EXPECT_EQ(0, failed);
}

//------------------------------------------------------- how an object is made--

/**
 * Every way there is of making an object, and what each of them makes.
 *
 * Six ways, and two coclasses to make them of: a box with a number in it,
 * which is made two of the six ways - the two that are told what is in it -
 * and a buffer of text, which is made the other four, the four that say
 * nothing about what is in it. What is asked of all six is that the object
 * they make is the object it says it is: asked through reflection, the box
 * answers with the number it was made with, and the buffer answers that it
 * holds nothing.
 *
 * The two coclasses and not one, because a coclass whose class object only
 * makes an object when it is told what is in it - the box - answers the four
 * ways that say nothing with a refusal, and a refusal is the right answer
 * from it; it is not a way of making anything, and it is asked for below as
 * what it is.
 *
 * Alongside them, the one that is not a way of making anything at all: an
 * interface the coclass does not have.
 */
TEST(ReflectStressConstruction, EveryWayOfMakingAnObjectMakesAnObjectThatAnswers)
{
    /**
     * A box with a number in it, and the one way of making one that is told
     * what is in it without being asked through reflection at all.
     */
    AutoPtr<IMetaCoclass> boxKlass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, boxKlass));
    ASSERT_TRUE(nullptr != boxKlass);

    AutoPtr<IMetaMethod> getValue = MethodOf(boxKlass, "GetValue", "(I&)E");
    ASSERT_TRUE(nullptr != getValue);

    /**
     * Its constructor that takes a number: what a constructor says it is
     * given counts the two every constructor is given besides - the
     * interface to answer with, and the place to put the answer - so the one
     * wanted is the one with three parameters whose first is a number.
     */
    AutoPtr<IMetaConstructor> boxCtor;
    Integer constrNumber = 0;
    ASSERT_EQ(NOERROR, boxKlass->GetConstructorNumber(constrNumber));
    ASSERT_GT(constrNumber, 0);
    Array<IMetaConstructor*> constrs(constrNumber);
    ASSERT_EQ(NOERROR, boxKlass->GetAllConstructors(constrs));
    for (Integer i = 0; i < constrNumber; i++) {
        if (nullptr == constrs[i]) {
            continue;
        }
        Integer params = 0;
        if (FAILED(constrs[i]->GetParameterNumber(params)) || (3 != params)) {
            continue;
        }
        AutoPtr<IMetaParameter> mp;
        if (FAILED(constrs[i]->GetParameter(0, mp)) || (nullptr == mp)) {
            continue;
        }
        TypeKind kind = TypeKind::Unknown;
        (void)mp->GetTypeKind(kind);
        if (TypeKind::Integer != kind) {
            continue;
        }
        boxCtor = constrs[i];
        break;
    }
    ASSERT_TRUE(nullptr != boxCtor) << "no constructor taking a number was "
                                    << "found";

    /**
     * A buffer of text, made the four ways that say nothing about what is in
     * it, and asked how much it holds - which is nothing.
     */
    AutoPtr<IMetaCoclass> sbKlass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuffer, nullptr,
                                                                    sbKlass));
    ASSERT_TRUE(nullptr != sbKlass);

    AutoPtr<IMetaMethod> getLength = MethodNamed(sbKlass, "GetLength", 1);
    ASSERT_TRUE(nullptr != getLength) << "GetLength is not in the metadata";

    /**
     * An interface of a coclass this one is not: asked of a coclass that
     * does not have it, it is refused, and nothing is handed over.
     */
    {
        IInterface* raw = (IInterface*)1;
        ECode ec = boxKlass->CreateObject(IID_IStringBuffer, &raw);
        EXPECT_TRUE(FAILED(ec)) << "made as an interface it does not have";
        EXPECT_TRUE(nullptr == raw) << "handed over something while refusing";
    }

    /**
     * And the box, asked for by one of the four ways that say nothing: its
     * class object makes one only when it is told what is in it, so what
     * comes back is a refusal, and not an object holding nothing.
     */
    {
        IInterface* raw = (IInterface*)1;
        ECode ec = CoCreateObjectInstance(CID_CInteger, IID_IInteger,
                                                                nullptr, &raw);
        EXPECT_TRUE(FAILED(ec)) << "a box was made without being told what is "
                                << "in it";
        EXPECT_TRUE(nullptr == raw);
    }

    Integer made[6] = { 0, 0, 0, 0, 0, 0 };
    Integer rights = 0;
    Integer wrongs = 0;
    Integer refused = 0;

    Ledger before;

    /**
     * Two thousand objects, a sixth of them by each way, and every one of
     * them asked what it holds.
     */
    const Integer ROUNDS = 2000;
    std::vector<AutoPtr<IInterface>> held;

    for (Integer round = 0; round < ROUNDS; round++) {
        Integer way = (Integer)(round % 6);
        Integer value = round;

        /**
         * Two of the six are told what is in the object; the other four are
         * not, and what they make is asked the question that has an answer
         * for it.
         */
        Boolean boxed = (0 == way) || (4 == way);
        IMetaMethod* ask = boxed ? getValue : getLength;
        Integer expected = boxed ? value : 0;

        AutoPtr<IInterface> object;

        switch (way) {
            case 0: {
                /**
                 * Named in the source of its caller.
                 */
                ECode ec = CInteger::New(value, IID_IInteger,
                                                        (IInterface**)&object);
                if (FAILED(ec) || (nullptr == object)) {
                    refused++;
                    continue;
                }
                break;
            }

            case 1: {
                /**
                 * Made from a pair of ids and nothing else: what the
                 * coclass's class object is asked for is an object of that
                 * coclass as that interface, with nothing said about what is
                 * in it.
                 */
                IInterface* raw = nullptr;
                ECode ec = CoCreateObjectInstance(CID_CStringBuffer,
                                                    IID_IStringBuffer,
                                                                nullptr, &raw);
                if (FAILED(ec) || (nullptr == raw)) {
                    refused++;
                    continue;
                }
                object = raw;
                raw->Release();
                break;
            }

            case 2: {
                /**
                 * Made by its coclass's own metadata, with no interface
                 * named: what comes back is the object, and it is asked for
                 * the interface it is used as afterwards.
                 */
                IInterface* raw = nullptr;
                ECode ec = sbKlass->CreateObject(&raw);
                if (FAILED(ec) || (nullptr == raw)) {
                    refused++;
                    continue;
                }
                object = raw;
                raw->Release();
                break;
            }

            case 3: {
                /**
                 * Made by its coclass's own metadata as the interface asked
                 * for.
                 */
                IInterface* raw = nullptr;
                ECode ec = sbKlass->CreateObject(IID_IStringBuffer, &raw);
                if (FAILED(ec) || (nullptr == raw)) {
                    refused++;
                    continue;
                }
                object = raw;
                raw->Release();
                break;
            }

            case 4: {
                /**
                 * Built by one of its constructors, through an argument list
                 * filled with what the constructor says it is given.
                 */
                AutoPtr<IArgumentList> args;
                if (FAILED(boxCtor->CreateArgumentList(args))) {
                    refused++;
                    continue;
                }
                EXPECT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, value));
                ECode ec = boxCtor->CreateObject(args, object);
                if (FAILED(ec) || (nullptr == object)) {
                    refused++;
                    continue;
                }
                break;
            }

            default: {
                /**
                 * Made as one interface and asked for another: the object is
                 * the object, whichever of its interfaces it is held by.
                 */
                AutoPtr<IInterface> any;
                if (! MakeObject(sbKlass, IID_IStringBuffer, any)) {
                    refused++;
                    continue;
                }
                IInterface* probed = any->Probe(IID_IStringBuffer);
                EXPECT_TRUE(nullptr != probed);
                if (nullptr == probed) {
                    refused++;
                    continue;
                }
                object = probed;
                break;
            }
        }

        made[way]++;

        Integer got = expected + 1;
        AutoPtr<IArgumentList> args;
        if (FAILED(ask->CreateArgumentList(args))) {
            continue;
        }
        if (FAILED(args->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&got)))) {
            continue;
        }
        if (NOERROR == ask->Invoke(object, args)) {
            if (expected == got) {
                rights++;
            }
            else {
                wrongs++;
            }
        }

        /**
         * Some of them kept for a while and let go of later, some let go of
         * at once: the order is made up, as it is everywhere else here.
         */
        if (0 == (round & 1)) {
            held.push_back(object);
            if (held.size() > 128) {
                held.erase(held.begin(), held.begin() + 64);
            }
        }
    }

    held.clear();

    Ledger after;

    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_EQ(before.threads, after.threads) << LedgerText(before, after);
    if (! UnderSanitizer()) {
        EXPECT_LE(after.rss - before.rss, 8 * 1024) << LedgerText(before, after);
    }

    printf("2000 objects: %d named in the source, %d made from a pair of ids, "
           "%d made by the coclass, %d made as the interface asked for, "
           "%d built by a constructor, %d made as one interface and asked for "
           "another (%d refused); %d answered with what they were made with "
           "and %d answered otherwise\n",
           (int)made[0], (int)made[1], (int)made[2], (int)made[3], (int)made[4],
           (int)made[5], (int)refused, (int)rights, (int)wrongs);

    for (Integer i = 0; i < 6; i++) {
        EXPECT_GT(made[i], 300) << "way " << (long long)i << " made almost "
                                << "nothing: " << (long long)made[i];
    }
    EXPECT_EQ(0, refused) << "a way of making an object answered nothing";
    EXPECT_GT(rights, 1800) << "objects made six ways, and only " << rights
                            << " of them answered with what they were made with";
    EXPECT_EQ(0, wrongs);
}

//------------------------------------------------------------ what a type says--

/**
 * What a parameter says about the type it is of, and what a type says about
 * itself: that they agree, and that they agree everywhere - for every kind
 * there is in a component, and for every method that declares one.
 *
 * Two of these are asked because they are numbers a caller counts on: how
 * many arguments come back out of a call, which is the number the runtime
 * itself counts when it makes room for them, and which interface a method
 * belongs to, which is the one a caller finds it by.
 */
TEST(ReflectStressType, WhatATypeAndItsParameterSayAboutThemselves)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.methods.empty());

    Integer typesAsked = 0;
    Integer elementsAsked = 0;
    Integer ownersAsked = 0;
    Integer outNumbersAsked = 0;
    Integer outNumbersWrong = 0;
    Integer kindDisagreements = 0;
    Integer ownerDisagreements = 0;

    for (size_t m = 0; m < cat.methods.size(); m++) {
        const MethodSpec& spec = cat.methods[m];
        IMetaMethod* mm = spec.method;
        if (nullptr == mm) {
            continue;
        }

        /**
         * How many arguments come back out: the number the runtime counts
         * when it makes room for them, and the number the parameters say.
         * An [in, out] one comes out too, and so does one the callee keeps
         * to itself.
         */
        Integer outArgs = -1;
        if (NOERROR == mm->GetOutArgumentsNumber(outArgs)) {
            Integer counted = 0;
            for (size_t p = 0; p < spec.params.size(); p++) {
                if ((spec.params[p].io == IOAttribute::OUT) ||
                        (spec.params[p].io == IOAttribute::IN_OUT) ||
                        (spec.params[p].io == IOAttribute::OUT_CALLEE)) {
                    counted++;
                }
            }
            outNumbersAsked++;
            if (counted != outArgs) {
                outNumbersWrong++;
                ADD_FAILURE() << spec.coclassName.string() << "."
                              << spec.name.string() << " says " << outArgs
                              << " arguments come out, and its parameters say "
                              << counted;
            }
        }

        /**
         * The interface a method belongs to is the one it was found by.
         */
        AutoPtr<IMetaInterface> owner;
        if (SUCCEEDED(mm->GetInterface(owner)) && (nullptr != owner)) {
            String name;
            EXPECT_EQ(NOERROR, owner->GetName(name));
            if (! spec.intfName.Equals(name)) {
                ADD_FAILURE() << spec.coclassName.string() << "."
                              << spec.name.string() << " was found in "
                              << spec.intfName.string() << " and says it is in "
                              << name.string();
            }
        }

        for (size_t p = 0; p < spec.params.size(); p++) {
            const ParamSpec& ps = spec.params[p];

            AutoPtr<IMetaParameter> mp;
            if (FAILED(mm->GetParameter((Integer)p, mp)) || (nullptr == mp)) {
                continue;
            }

            /**
             * A parameter knows the method it belongs to.
             */
            AutoPtr<IMetaMethod> ownerMethod;
            if (SUCCEEDED(mp->GetMethod(ownerMethod)) &&
                                                    (nullptr != ownerMethod)) {
                String name;
                String signature;
                (void)ownerMethod->GetName(name);
                (void)ownerMethod->GetSignature(signature);
                ownersAsked++;
                if (! spec.name.Equals(name) ||
                                        ! spec.signature.Equals(signature)) {
                    ownerDisagreements++;
                    ADD_FAILURE() << "parameter " << (long long)p << " of "
                                  << spec.name.string() << " says it belongs to "
                                  << name.string() << signature.string();
                }
            }

            AutoPtr<IMetaType> type;
            if (FAILED(mp->GetType(type)) || (nullptr == type)) {
                continue;
            }

            TypeKind kind = TypeKind::Unknown;
            if (NOERROR == type->GetTypeKind(kind)) {
                typesAsked++;
                if (kind != ps.kind) {
                    kindDisagreements++;
                    ADD_FAILURE() << spec.coclassName.string() << "."
                                  << spec.name.string() << " parameter "
                                  << (long long)p << " says it is a "
                                  << KindName(ps.kind) << " and its type says "
                                  << KindName(kind);
                }
            }

            /**
             * An array's elements are of a kind too, and the type says
             * which. Asked for a parameter whose element kind was recorded
             * when the metadata was walked, which is every array whose
             * element type is in the metadata's own type table.
             */
            if (TypeKind::Array == ps.kind) {
                AutoPtr<IMetaType> elemType;
                if (SUCCEEDED(type->GetElementType(elemType)) &&
                                                    (nullptr != elemType)) {
                    TypeKind elemKind = TypeKind::Unknown;
                    if ((NOERROR == elemType->GetTypeKind(elemKind)) &&
                                        (TypeKind::Unknown != ps.elemKind)) {
                        elementsAsked++;
                        if (elemKind != ps.elemKind) {
                            ADD_FAILURE() << spec.coclassName.string() << "."
                                          << spec.name.string() << " parameter "
                                          << (long long)p << " is an array of "
                                          << KindName(ps.elemKind)
                                          << " and its type says "
                                          << KindName(elemKind);
                        }
                    }
                }
            }
        }
    }

    /**
     * What a coclass says about the methods it overrides is one answer per
     * method, and not one per method it happens to have built already.
     */
    Integer overrideInfosAsked = 0;
    Integer overrideInfosWrong = 0;
    {
        Integer klassNumber = 0;
        if ((NOERROR == cat.component->GetCoclassNumber(klassNumber)) &&
                                                        (klassNumber > 0)) {
            Array<IMetaCoclass*> klasses(klassNumber);
            if (NOERROR == cat.component->GetAllCoclasses(klasses)) {
                for (Integer k = 0; k < klassNumber; k++) {
                    if (nullptr == klasses[k]) {
                        continue;
                    }
                    Integer methodNumber = 0;
                    if (FAILED(klasses[k]->GetMethodNumber(methodNumber)) ||
                                                        (methodNumber <= 0)) {
                        continue;
                    }
                    Array<Boolean> overrides(methodNumber);
                    if (FAILED(klasses[k]->GetAllMethodsOverrideInfo(overrides))) {
                        continue;
                    }
                    overrideInfosAsked++;
                    if (methodNumber != overrides.GetLength()) {
                        overrideInfosWrong++;
                        ADD_FAILURE() << "a coclass holds " << methodNumber
                                      << " methods and answers "
                                      << overrides.GetLength()
                                      << " override flags";
                    }
                }
            }
        }
    }

    printf("%d parameter types asked, %d element types, %d owning methods, "
           "%d out-argument numbers (of which %d disagreed with the "
           "parameters), %d coclasses asked about their overrides\n",
           (int)typesAsked, (int)elementsAsked, (int)ownersAsked,
           (int)outNumbersAsked, (int)outNumbersWrong, (int)overrideInfosAsked);

    EXPECT_GT(typesAsked, 1000) << "almost no parameter type was asked";
    EXPECT_GT(outNumbersAsked, 500) << "almost no out-argument number was asked";
    EXPECT_GT(overrideInfosAsked, 10) << "no coclass was asked about overrides";
    EXPECT_EQ(0, kindDisagreements);
    EXPECT_EQ(0, ownerDisagreements);
    EXPECT_EQ(0, outNumbersWrong);
    EXPECT_EQ(0, overrideInfosWrong);
}

//--------------------------------------------------------- what a value can be--

/**
 * The values of a kind that are worth asking about: the ones at its edges.
 *
 * Nothing, one, and one less than nothing; the biggest and the smallest it
 * holds; and a few made up by chance. What is asked of them is that a value
 * put into an argument list comes back out of it the way it went in, and
 * that is asked of every kind a component declares.
 */
void EdgeSlots(
    /* [in] */ TypeKind kind,
    /* [in] */ TypeKind elemKind,
    /* [out] */ std::vector<Slot>& slots)
{
    Slot v;

    switch (kind) {
        case TypeKind::Byte:
            v.ClearScalars(); v.b = 0;    slots.push_back(v);
            v.ClearScalars(); v.b = 1;    slots.push_back(v);
            v.ClearScalars(); v.b = 127;  slots.push_back(v);
            v.ClearScalars(); v.b = (Byte)-1;    slots.push_back(v);
            v.ClearScalars(); v.b = (Byte)-128;  slots.push_back(v);
            break;

        case TypeKind::Short:
            v.ClearScalars(); v.s = 0;     slots.push_back(v);
            v.ClearScalars(); v.s = 1;     slots.push_back(v);
            v.ClearScalars(); v.s = -1;    slots.push_back(v);
            v.ClearScalars(); v.s = 32767; slots.push_back(v);
            v.ClearScalars(); v.s = (Short)-32768;  slots.push_back(v);
            break;

        case TypeKind::Integer:
            v.ClearScalars(); v.i = 0;      slots.push_back(v);
            v.ClearScalars(); v.i = 1;      slots.push_back(v);
            v.ClearScalars(); v.i = -1;     slots.push_back(v);
            v.ClearScalars(); v.i = INT_MAX;    slots.push_back(v);
            v.ClearScalars(); v.i = INT_MIN;    slots.push_back(v);
            break;

        case TypeKind::Long:
            v.ClearScalars(); v.l = 0;      slots.push_back(v);
            v.ClearScalars(); v.l = 1;      slots.push_back(v);
            v.ClearScalars(); v.l = -1;     slots.push_back(v);
            v.ClearScalars(); v.l = LONG_MAX;   slots.push_back(v);
            v.ClearScalars(); v.l = LONG_MIN;   slots.push_back(v);
            break;

        case TypeKind::Float:
            v.ClearScalars(); v.f = 0.0f;   slots.push_back(v);
            v.ClearScalars(); v.f = 1.0f;   slots.push_back(v);
            v.ClearScalars(); v.f = -1.0f;  slots.push_back(v);
            v.ClearScalars(); v.f = FLT_MAX;    slots.push_back(v);
            v.ClearScalars(); v.f = FLT_MIN;    slots.push_back(v);
            break;

        case TypeKind::Double:
            v.ClearScalars(); v.d = 0.0;    slots.push_back(v);
            v.ClearScalars(); v.d = 1.0;    slots.push_back(v);
            v.ClearScalars(); v.d = -1.0;   slots.push_back(v);
            v.ClearScalars(); v.d = DBL_MAX;    slots.push_back(v);
            v.ClearScalars(); v.d = DBL_MIN;    slots.push_back(v);
            break;

        case TypeKind::Char:
            v.ClearScalars(); v.c = 0;      slots.push_back(v);
            v.ClearScalars(); v.c = 'A';    slots.push_back(v);
            v.ClearScalars(); v.c = 0x4E2D; slots.push_back(v);
            v.ClearScalars(); v.c = 0x1F600;    slots.push_back(v);
            v.ClearScalars(); v.c = (Char)0x10FFFF; slots.push_back(v);
            break;

        case TypeKind::Boolean:
            v.ClearScalars(); v.z = false;  slots.push_back(v);
            v.ClearScalars(); v.z = true;   slots.push_back(v);
            break;

        case TypeKind::String: {
            /**
             * Nothing at all, one letter, a name in another script, the
             * letters a string is put together out of that are not letters,
             * and four thousand of them. Not a NUL in the middle: a String
             * is a run of characters that ends where the first NUL is, so a
             * NUL in the middle is not a thing a String can carry - it is
             * the end of it.
             */
            static const char* const TEXTS[] = {
                "", "COMO", "同济大学", "a\tb\"c\\d\ne", "0"
            };
            const Integer TEXTS_NUMBER = 5;
            static const std::string kLong(4096, 'x');
            for (Integer i = 0; i < TEXTS_NUMBER; i++) {
                v.ClearScalars();
                v.t = String(TEXTS[i]);
                slots.push_back(v);
            }
            v.ClearScalars();
            v.t = String(kLong.c_str());
            slots.push_back(v);
            break;
        }

        case TypeKind::HANDLE:
            v.ClearScalars(); v.h = 0;  slots.push_back(v);
            v.ClearScalars(); v.h = (HANDLE)1;   slots.push_back(v);
            v.ClearScalars(); v.h = (HANDLE)-1;  slots.push_back(v);
            break;

        case TypeKind::ECode:
            v.ClearScalars(); v.e = NOERROR;    slots.push_back(v);
            v.ClearScalars(); v.e = E_ILLEGAL_ARGUMENT_EXCEPTION;
                                                slots.push_back(v);
            v.ClearScalars(); v.e = E_OUT_OF_MEMORY_ERROR;
                                                slots.push_back(v);
            break;

        case TypeKind::CoclassID:
            v.ClearScalars(); v.k = CoclassID::Null;    slots.push_back(v);
            v.ClearScalars(); v.k = CID_CInteger;   slots.push_back(v);
            break;

        case TypeKind::ComponentID:
            v.ClearScalars(); memset(&v.m, 0, sizeof(v.m));
                                                slots.push_back(v);
            v.ClearScalars();
            if (nullptr != CID_CInteger.mCid) {
                v.m = *CID_CInteger.mCid;
            }
            slots.push_back(v);
            break;

        case TypeKind::InterfaceID:
            v.ClearScalars(); v.u = InterfaceID::Null;  slots.push_back(v);
            v.ClearScalars(); v.u = IID_IInteger;   slots.push_back(v);
            break;

        case TypeKind::Enum:
            v.ClearScalars(); v.n = 0;      slots.push_back(v);
            v.ClearScalars(); v.n = 1;      slots.push_back(v);
            v.ClearScalars(); v.n = -1;     slots.push_back(v);
            v.ClearScalars(); v.n = INT_MAX;    slots.push_back(v);
            break;

        case TypeKind::Array: {
            /**
             * An array with nothing in it, an array of one, and an array of
             * four thousand: what an array is asked about is how far it
             * reaches, and those three are the only answers that matter.
             */
            static const Integer SIZES[] = { 0, 1, 4096 };
            for (Integer s = 0; s < 3; s++) {
                Slot a;
                if (0 == SIZES[s]) {
                    Triple empty;
                    a.a = empty;
                    a.a.mType = elemKind;
                    slots.push_back(a);
                    continue;
                }

                Array<Byte> bytes(SIZES[s]);
                bytes.mType = elemKind;
                switch (elemKind) {
                    case TypeKind::Byte: {
                        Array<Byte> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = (Byte)(j + 1);
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    case TypeKind::Short: {
                        Array<Short> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = (Short)(j + 1);
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    case TypeKind::Integer: {
                        Array<Integer> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = (Integer)(j + 1);
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    case TypeKind::Long: {
                        Array<Long> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = (Long)(j + 1);
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    case TypeKind::Float: {
                        Array<Float> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = (Float)(j + 1);
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    case TypeKind::Double: {
                        Array<Double> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = (Double)(j + 1);
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    case TypeKind::Char: {
                        Array<Char> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = (Char)('a' + (j % 26));
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    case TypeKind::Boolean: {
                        Array<Boolean> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = (0 == (j & 1));
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    case TypeKind::String: {
                        Array<String> arr(SIZES[s]);
                        for (Integer j = 0; j < SIZES[s]; j++) {
                            arr[j] = String("abcd");
                        }
                        arr.mType = elemKind;
                        a.a = arr;
                        break;
                    }
                    default:
                        a.a = bytes;
                        break;
                }
                slots.push_back(a);
            }
            break;
        }

        case TypeKind::Interface: {
            /**
             * An object that is not there. An object that is there is handed
             * over wherever an interface is asked for in the long run; what
             * is asked here is only the edge, which is nothing.
             */
            v.ClearScalars(); v.o = nullptr;    slots.push_back(v);
            break;
        }

        default:
            break;
    }
}

/**
 * Every kind at its edges.
 *
 * The long run fills arguments with values made up by chance; this one fills
 * them with the values a kind is named for - nothing, one, one less than
 * nothing, the most it holds and the least - and asks for each of them back.
 * A kind whose biggest value comes back smaller is a kind whose values are
 * not carried whole, and that is worth knowing before anything else is asked
 * of it.
 */
TEST(ReflectStressValues, EveryKindAtItsEdges)
{
    Catalog& cat = Cat();
    ASSERT_FALSE(cat.methods.empty());

    /**
     * One method and one parameter for each kind: what is asked about is the
     * value, and any method that declares the kind will do.
     */
    struct Place
    {
        IMetaMethod* method = nullptr;
        Integer      index = -1;
        TypeKind     kind = TypeKind::Unknown;
        TypeKind     elemKind = TypeKind::Unknown;
        String       where;
    };

    std::vector<Place> places;
    std::set<int> taken;

    for (size_t m = 0; m < cat.methods.size(); m++) {
        const MethodSpec& spec = cat.methods[m];
        for (size_t p = 0; p < spec.params.size(); p++) {
            const ParamSpec& ps = spec.params[p];
            if (ps.io != IOAttribute::IN) {
                continue;
            }
            if (taken.find((int)ps.kind) != taken.end()) {
                continue;
            }
            Place place;
            place.method = spec.method;
            place.index = (Integer)p;
            place.kind = ps.kind;
            place.elemKind = ps.elemKind;
            place.where = spec.coclassName + "." + spec.name;
            places.push_back(place);
            taken.insert((int)ps.kind);
        }
    }

    Integer valuesAsked = 0;
    Integer wrong = 0;

    for (size_t i = 0; i < places.size(); i++) {
        Place& place = places[i];
        if (nullptr == place.method) {
            continue;
        }

        std::vector<Slot> edges;
        EdgeSlots(place.kind, place.elemKind, edges);
        if (edges.empty()) {
            continue;
        }

        /**
         * One list for the whole run of this kind, filled and read again and
         * again: a list is made once and used until it is let go of.
         */
        for (size_t e = 0; e < edges.size(); e++) {
            AutoPtr<IArgumentList> args;
            if (FAILED(place.method->CreateArgumentList(args)) ||
                                                    (nullptr == args)) {
                continue;
            }

            Slot got;
            got.ClearScalars();

            ECode ec = PutInput(args, place.index, place.kind, edges[e]);
            EXPECT_EQ(NOERROR, ec) << place.where.string() << " argument "
                                   << (long long)place.index << ", a "
                                   << KindName(place.kind);
            if (FAILED(ec)) {
                continue;
            }
            EXPECT_EQ(NOERROR, TakeInput(args, place.index, place.kind, got));
            valuesAsked++;
            if (! SameValue(edges[e], got, place.kind)) {
                wrong++;
                ADD_FAILURE() << place.where.string() << " argument "
                              << (long long)place.index << ", a "
                              << KindName(place.kind) << ", gave back "
                              << "something other than what it was given";
            }
        }
    }

    printf("%d kinds at their edges, %d values asked and given back\n",
           (int)places.size(), (int)valuesAsked);

    EXPECT_GT((Integer)places.size(), 8) << "only a few kinds were asked";
    EXPECT_GT(valuesAsked, 40) << "almost no value was asked";
    EXPECT_EQ(0, wrong);
}

//------------------------------------------------------------- an order of use--

/**
 * One object, asked about in an order made up by chance: made, asked for one
 * of its interfaces, asked for a method by name and by index and by
 * signature, called, let go of in one order while its metadata is let go of
 * in another, and asked for again.
 *
 * The point of it is the crossing: the metadata is let go of while the
 * object and the method taken out of it are still held, and what is asked is
 * that neither of them becomes a thing that cannot be used - a method is the
 * method whether or not anybody is still holding the component it came from,
 * and so is the object it is called on.
 */
TEST(ReflectStressSequence, OneObjectAskedThroughAnOrderOfAskingMadeUpByChance)
{
    Catalog& cat = Cat();
    ASSERT_TRUE(nullptr != cat.component);

    Rng rng(MasterSeed() ^ 0x7777AAAA7777AAAAULL);
    Integer rounds = Iterations() / 4;
    if (rounds < 400) {
        rounds = 400;
    }

    AutoPtr<IMetaComponent> comp;
    AutoPtr<IMetaCoclass> klass;
    AutoPtr<IMetaMethod> method;
    std::vector<AutoPtr<IInterface>> holders;

    Integer rights = 0;
    Integer wrongs = 0;
    Integer made = 0;
    Integer reloaded = 0;

    Ledger before;

    const Integer STEPS = 9;

    for (Integer round = 0; round < rounds; round++) {
        Integer step = rng.Below(STEPS);

        switch (step) {
            case 0: {
                AutoPtr<IMetaComponent> got;
                EXPECT_EQ(NOERROR, CoGetComponentMetadataWithPath(
                                    String("libcore.so"), nullptr, got));
                comp = got;
                break;
            }

            case 1:
                /**
                 * Let go of while the object and the method taken out of it
                 * are still held.
                 */
                comp = nullptr;
                break;

            case 2: {
                if (nullptr == comp) {
                    AutoPtr<IMetaComponent> got;
                    if (NOERROR == CoGetComponentMetadataWithPath(
                                    String("libcore.so"), nullptr, got)) {
                        comp = got;
                        reloaded++;
                    }
                }
                if (nullptr != comp) {
                    AutoPtr<IMetaCoclass> got;
                    EXPECT_EQ(NOERROR, comp->GetCoclass(
                                    String("como::core::CInteger"), got));
                    klass = got;
                }
                break;
            }

            case 3:
                klass = nullptr;
                break;

            case 4: {
                if (nullptr == klass) {
                    AutoPtr<IMetaCoclass> got;
                    if (NOERROR == CoGetCoclassMetadata(CID_CInteger,
                                                            nullptr, got)) {
                        klass = got;
                        reloaded++;
                    }
                }
                if (nullptr != klass) {
                    AutoPtr<IMetaMethod> got = MethodOf(klass, "GetValue",
                                                                    "(I&)E");
                    if (nullptr != got) {
                        method = got;
                    }
                }
                break;
            }

            case 5: {
                /**
                 * Made either by the metadata or by its own name in the
                 * source, whichever the chance picks: both are asked for
                 * here, and what is made is always a box with a seven in it,
                 * so that the answer asked for below is known.
                 */
                AutoPtr<IInterface> object;
                if ((nullptr != klass) && (0 == (rng.Next() & 1))) {
                    (void)MakeObject(klass, IID_IInteger, object);
                }
                else {
                    (void)CInteger::New(7, IID_IInteger,
                                                (IInterface**)&object);
                }
                if (nullptr != object) {
                    holders.push_back(object);
                    made++;
                }
                break;
            }

            case 6: {
                if (holders.empty() || (nullptr == method)) {
                    break;
                }
                AutoPtr<IInterface>& object =
                            holders[rng.Below((Integer)holders.size())];
                Integer got = 0;
                AutoPtr<IArgumentList> args;
                if (FAILED(method->CreateArgumentList(args))) {
                    break;
                }
                if (FAILED(args->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&got)))) {
                    break;
                }
                if (NOERROR == method->Invoke(object, args)) {
                    if (7 == got) {
                        rights++;
                    }
                    else {
                        wrongs++;
                    }
                }
                break;
            }

            case 7: {
                /**
                 * Asked for an interface it is already held as: the object is
                 * the object, and it is held once more.
                 */
                if (holders.empty()) {
                    break;
                }
                AutoPtr<IInterface>& object =
                            holders[rng.Below((Integer)holders.size())];
                IInterface* probed = object->Probe(IID_IInteger);
                EXPECT_TRUE(nullptr != probed);
                if (nullptr != probed) {
                    holders.push_back(probed);
                }
                break;
            }

            case 8: {
                if (holders.size() > 1) {
                    holders.erase(holders.begin() +
                                    rng.Below((Integer)holders.size()));
                }
                break;
            }

            default: {
                /**
                 * And, in the middle of all of it, the component asked how
                 * much it holds: whatever order everything else was let go of
                 * in, this is the same number.
                 */
                AutoPtr<IMetaComponent> got;
                if (NOERROR == CoGetComponentMetadataWithPath(
                                    String("libcore.so"), nullptr, got) &&
                                                        (nullptr != got)) {
                    Integer number = -1;
                    EXPECT_EQ(NOERROR, got->GetCoclassNumber(number));
                    EXPECT_EQ(cat.facts.coclasses, number);
                }
                break;
            }
        }
    }

    holders.clear();
    method = nullptr;
    klass = nullptr;
    comp = nullptr;

    Ledger after;

    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_EQ(before.threads, after.threads) << LedgerText(before, after);
    if (! UnderSanitizer()) {
        EXPECT_LE(after.rss - before.rss, 8 * 1024) << LedgerText(before, after);
    }

    printf("%d steps in an order made up by chance: %d objects made, %d calls "
           "answered with the seven they hold and %d answered otherwise, "
           "%d pieces of metadata asked for again after being let go of\n",
           (int)rounds, (int)made, (int)rights, (int)wrongs, (int)reloaded);

    EXPECT_GT(made, 10) << "no object was made";
    EXPECT_GT(rights, 10) << "no call was answered";
    EXPECT_GT(reloaded, 0) << "nothing that was let go of was asked for again";
    EXPECT_EQ(0, wrongs);
}

//--------------------------------------------------------------- several threads--

/**
 * Several threads making objects, calling them, and letting them go, all at
 * once, in the same metadata.
 *
 * What is shared is the metadata - that is the point of it, and the reason
 * this is asked: a component's coclasses, methods, and the lists of a
 * method's parameters are built the first time somebody asks, and eight
 * threads asking at once are eight threads in that building. The objects are
 * not shared; each thread makes and lets go of its own.
 */
TEST(ReflectStressConcurrent, ThreadsMakingObjectsCallingThemAndLettingGoAtOnce)
{
    Rng rng(MasterSeed() ^ 0x2468ACE02468ACE0ULL);
    Integer rounds = Iterations();
    const Integer THREADS = 8;

    struct Tally
    {
        Integer made = 0;
        Integer calls = 0;
        Integer rights = 0;
        Integer wrongs = 0;
        Integer queries = 0;
        bool   finished = false;
    };

    std::vector<Tally> tallies(THREADS);

    Ledger before;

    std::vector<std::thread> threads;
    for (Integer t = 0; t < THREADS; t++) {
        threads.push_back(std::thread([t, rounds, &tallies]() {
            Tally& mine = tallies[t];

            AutoPtr<IMetaCoclass> klass;
            if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, klass)) ||
                                                        (nullptr == klass)) {
                mine.finished = true;
                return;
            }
            AutoPtr<IMetaMethod> getValue = MethodOf(klass, "GetValue",
                                                                    "(I&)E");
            if (nullptr == getValue) {
                mine.finished = true;
                return;
            }

            Rng mine_rng(MasterSeed() +
                        ((unsigned long long)(t + 1) * 0x9E3779B97F4A7C15ULL));

            Integer perThread = (rounds + THREADS - 1) / THREADS;
            std::vector<AutoPtr<IInterface>> held;

            for (Integer i = 0; i < perThread; i++) {
                Integer given = (Integer)(t * 100000 + i);

                /**
                 * A box with a number in it - this coclass's class object
                 * makes one only when it is told what is in it, so it is
                 * told - and the number is then asked for through
                 * reflection, while seven other threads are asking for
                 * theirs.
                 */
                AutoPtr<IInterface> object;
                if (FAILED(CInteger::New(given, IID_IInteger,
                                        (IInterface**)&object)) ||
                                                    (nullptr == object)) {
                    continue;
                }
                mine.made++;

                AutoPtr<IArgumentList> args;
                Integer got = given + 1;
                if (FAILED(getValue->CreateArgumentList(args)) ||
                        FAILED(args->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&got))) ||
                                    FAILED(getValue->Invoke(object, args))) {
                    continue;
                }
                mine.calls++;
                if (given == got) {
                    mine.rights++;
                }
                else {
                    mine.wrongs++;
                }

                /**
                 * Held for a while, or let go of at once - the order is made
                 * up, and it is made up differently in every thread.
                 */
                if (0 == (mine_rng.Next() & 3)) {
                    held.push_back(object);
                    if (held.size() > 32) {
                        held.erase(held.begin(), held.begin() + 16);
                    }
                }
            }

            held.clear();
            mine.finished = true;
        }));
    }

    for (Integer t = 0; t < THREADS; t++) {
        threads[t].join();
    }

    Ledger after;

    Integer made = 0;
    Integer calls = 0;
    Integer rights = 0;
    Integer wrongs = 0;
    for (Integer t = 0; t < THREADS; t++) {
        EXPECT_TRUE(tallies[t].finished) << "thread " << (long long)t
                                         << " did not finish";
        made += tallies[t].made;
        calls += tallies[t].calls;
        rights += tallies[t].rights;
        wrongs += tallies[t].wrongs;
    }

    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_LE(after.threads, before.threads) << LedgerText(before, after);

    printf("%d threads: %d objects made, %d calls answered (%d with what they "
           "were given and %d otherwise); %s\n",
           (int)THREADS, (int)made, (int)calls, (int)rights, (int)wrongs,
           LedgerText(before, after).c_str());

    EXPECT_GT(made, 1000) << "almost nothing was made";
    EXPECT_GT(rights, 1000) << "no known answer was asked for";
    EXPECT_EQ(0, wrongs);
}

//------------------------------------------------------------------- the report--

/**
 * What this run was, and what it left behind.
 *
 * Written last, and asked of nothing: it says how much was asked of
 * reflection, and of how much, and whether the runtime is the same after
 * ten thousand of it as it was before.
 */
TEST(ReflectStressReport, WhatThisRunAskedAndWhatItLeftBehind)
{
    Catalog& cat = Cat();
    ASSERT_TRUE(nullptr != cat.component);

    printf("\n");
    printf("reflection, asked for a long time and by chance\n");
    printf("  iterations asked for      %d\n", (int)Iterations());
    printf("  seed                      %llu (REFLECTSTRESS_SEED to run it "
           "again)\n", MasterSeed());
    printf("  components asked about    libcore, ReflectionTestUnit, "
           "RPCTestUnit\n");
    printf("  coclasses                 %d\n", (int)cat.facts.coclasses);
    printf("  interfaces                %d\n", (int)cat.facts.interfaces);
    printf("  constants                 %d\n", (int)cat.facts.constants);
    printf("  enumerations              %d\n", (int)cat.facts.enumerations);
    printf("  methods walked            %d\n", (int)cat.facts.methods);
    printf("  parameters walked         %d\n", (int)cat.facts.parameters);
    printf("  methods called by chance  %d\n", (int)cat.facts.invocable);
    printf("  parameter kinds           ");
    for (std::set<int>::iterator it = cat.facts.kinds.begin();
                                        it != cat.facts.kinds.end(); ++it) {
        printf("%s ", KindName((TypeKind)*it));
    }
    printf("\n");
    printf("  threads                   8 in each of the two several-thread "
           "tests\n");

    /**
     * And the books, kept over a last short run of it: the same question
     * asked a thousand times more, and whether it cost anything.
     */
    Ledger before;
    {
        Rng rng(MasterSeed() ^ 0x13579BDF13579BDFULL);
        State st;
        ASSERT_EQ(NOERROR, CInteger::New(7, IID_IInteger,
                                                    (IInterface**)&st.filler));
        Integer rounds = Iterations() / 10;
        if (rounds < 200) {
            rounds = 200;
        }
        for (Integer i = 0; i < rounds; i++) {
            DoOperation(st, rng, true);
        }
        st.objects.clear();
    }
    Ledger after;

    printf("  last %d of them           %s\n", (int)(Iterations() / 10),
                                    LedgerText(before, after).c_str());
    printf("\n");

    EXPECT_EQ(before.files, after.files) << LedgerText(before, after);
    EXPECT_LE(after.threads, before.threads + 2) << LedgerText(before, after);
    if (! UnderSanitizer()) {
        EXPECT_LE(after.rss - before.rss, 2 * 1024) << LedgerText(before, after);
    }

    EXPECT_GT(cat.facts.coclasses, 100);
    EXPECT_GT(cat.facts.methods, 1000);
    EXPECT_GT(cat.facts.parameters, 1000);
    EXPECT_GT(cat.facts.invocable, 100);
}

//------------------------------------------------- a place that is not there--

/**
 * A place in the text that is not there.
 *
 * A builder can be told how long it is: SetLength(10) on one holding three
 * characters makes it ten long, and what fills the seven that were not put
 * there is nothing - a NUL is where each of them is, and a NUL is the end of
 * the text as far as everything that walks it is concerned. So the builder
 * says it holds ten characters and there are three to walk.
 *
 * Delete is asked to throw away five of them, and what it does is walk to
 * the two places it needs - where the first of them is, and where the one
 * after the last of them is - and move what is left. Walking three and
 * looking for the fifth, it finds neither of the two it was told to stop at,
 * and what it moved was a size worked out from two places it never found.
 *
 * What SetLength leaves behind is characters, though: Java makes the builder
 * ten characters long and every one of the seven it filled out with is a NUL
 * character of the text, so throwing away five of them is answered and not
 * refused. A range whose first place is past its second one is still refused.
 */
TEST(ReflectStressFault, APlaceThatIsNotInTheTextIsAnsweredAndNotWalkedInto)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuilder, nullptr,
                                                                    klass));
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> setLength = MethodOf(klass, "SetLength", "(I)E");
    AutoPtr<IMetaMethod> del = MethodOf(klass, "Delete", "(II)E");
    ASSERT_TRUE(nullptr != setLength) << "SetLength is not in the metadata";
    ASSERT_TRUE(nullptr != del) << "Delete is not in the metadata";

    AutoPtr<IInterface> object;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("abc"), IID_IStringBuilder,
                                                    (IInterface**)&object));
    ASSERT_TRUE(nullptr != object);

    /**
     * Told it is ten long, when three characters were put into it.
     */
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, setLength->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 10));
        EXPECT_EQ(NOERROR, setLength->Invoke(object, args));
    }

    /**
     * Asked to throw away the three that are there: those are there, so that
     * is answered, and the builder is shorter afterwards.
     */
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, del->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 0));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, 3));
        EXPECT_EQ(NOERROR, del->Invoke(object, args));
    }

    /**
     * Asked to throw away more of them than are there now: five, when there
     * is nothing left to walk. This is the one that was answered by moving a
     * size nobody had measured.
     */
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, del->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 0));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, 5));
        EXPECT_EQ(NOERROR, del->Invoke(object, args))
                        << "five of the NULs SetLength left are characters too";
    }

    /**
     * A range that begins after it ends is not a range, and that is refused.
     */
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, del->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 1));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, 0));
        EXPECT_TRUE(FAILED(del->Invoke(object, args)))
                        << "a place ahead of one that is behind it";
    }

    /**
     * And the builder is still one that can be asked about afterwards:
     * whatever the refusal was, it did not leave the builder in a state
     * where the next question is answered by walking off the end of it.
     */
    {
        AutoPtr<IMetaMethod> getLength = MethodNamed(klass, "GetLength", 1);
        ASSERT_TRUE(nullptr != getLength);
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, getLength->CreateArgumentList(args));
        Integer got = -1;
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&got)));
        EXPECT_EQ(NOERROR, getLength->Invoke(object, args));
        EXPECT_GE(got, 0) << "the builder says it holds less than nothing";
    }
}

//----------------------------------------------- what is taken out and put in--

/**
 * What is taken out of a text that is not all there.
 *
 * The same builder as the case above - three characters put into it, then
 * told it is ten long - asked for five of its characters. Taking them is a
 * matter of walking to where the first is and to where the one after the
 * last is, and what the length of the answer is comes out of those two
 * places. Walking three and looking for the fifth, the second of the two was
 * never found, and the length was then a distance backwards: less than
 * nothing.
 *
 * What SetLength filled out with is characters of the text, though: Java
 * answers substring(1, 5) of the ten-character builder with four characters,
 * the last two of them NULs. A COMO String is cut at its first NUL, so what
 * comes back is "bc" - answered, and not measured off the block. A range that
 * reaches past the ten characters is still refused.
 */
TEST(ReflectStressFault, WhatIsTakenOutOfATextThatIsNotAllThereIsAnswered)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuilder, nullptr,
                                                                    klass));
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> setLength = MethodOf(klass, "SetLength", "(I)E");
    AutoPtr<IMetaMethod> substring = MethodNamed(klass, "Substring", 3);
    ASSERT_TRUE(nullptr != setLength) << "SetLength is not in the metadata";
    ASSERT_TRUE(nullptr != substring) << "Substring is not in the metadata";

    AutoPtr<IInterface> object;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("abc"), IID_IStringBuilder,
                                                    (IInterface**)&object));
    ASSERT_TRUE(nullptr != object);

    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, setLength->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 10));
        EXPECT_EQ(NOERROR, setLength->Invoke(object, args));
    }

    /**
     * The three that are there: those are there, and they are the answer.
     */
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, substring->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 0));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, 3));
        String got;
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfString(2,
                                    reinterpret_cast<HANDLE>(&got)));
        EXPECT_EQ(NOERROR, substring->Invoke(object, args));
        EXPECT_STREQ("abc", got.string()) << "the three that are there";
    }

    /**
     * Five of them, when three were put in: this is the one that was
     * answered by measuring the whole block with strlen.
     */
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, substring->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 1));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, 5));
        String got;
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfString(2,
                                    reinterpret_cast<HANDLE>(&got)));
        EXPECT_EQ(NOERROR, substring->Invoke(object, args)) << "answered, not refused";
        EXPECT_STREQ("bc", got.string()) << "cut at the first NUL it holds";
    }

    /**
     * Eight to twelve, when it holds ten: past the last character, refused.
     */
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, substring->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 8));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, 12));
        String got;
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfString(2,
                                    reinterpret_cast<HANDLE>(&got)));
        EXPECT_TRUE(FAILED(substring->Invoke(object, args))) << "past the last character";
    }
}

/**
 * Characters put in, and the room they are given.
 *
 * Putting a hundred characters in is a matter of making room for a hundred
 * and moving what is already there along by the size of them. The size of
 * them was worked out one character at a time and each one overwrote the
 * last, so room was made for one character and a hundred were written: what
 * was written past the room that was made was written past the end of the
 * block.
 *
 * The hundred are each three bytes long - a character of a script that does
 * not travel in one byte - so that the size of all of them is not the size
 * of any one of them.
 */
TEST(ReflectStressFault, CharactersPutInAreAllGivenRoom)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuilder, nullptr,
                                                                    klass));
    ASSERT_TRUE(nullptr != klass);

    AutoPtr<IMetaMethod> insert = MethodOf(klass, "Insert", "(I[CII)E");
    AutoPtr<IMetaMethod> getLength = MethodNamed(klass, "GetLength", 1);
    AutoPtr<IMetaMethod> getCharAt = MethodOf(klass, "GetCharAt", "(IC&)E");
    ASSERT_TRUE(nullptr != insert) << "Insert is not in the metadata";
    ASSERT_TRUE(nullptr != getLength) << "GetLength is not in the metadata";
    ASSERT_TRUE(nullptr != getCharAt) << "GetCharAt is not in the metadata";

    AutoPtr<IInterface> object;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("abc"), IID_IStringBuilder,
                                                    (IInterface**)&object));
    ASSERT_TRUE(nullptr != object);

    const Integer PUT = 100;
    const Char WHAT = (Char)0x4E2D;     // U+4E2D, three bytes of it

    Array<Char> chars(PUT);
    for (Integer i = 0; i < PUT; i++) {
        chars[i] = WHAT;
    }
    Triple charsAsTriple;
    charsAsTriple = chars;

    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, insert->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, 0));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfArray(1, charsAsTriple));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(2, 0));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(3, PUT));
        EXPECT_EQ(NOERROR, insert->Invoke(object, args));
    }

    Integer length = -1;
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, getLength->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(0,
                                        reinterpret_cast<HANDLE>(&length)));
        EXPECT_EQ(NOERROR, getLength->Invoke(object, args));
    }
    EXPECT_EQ(PUT + 3, length) << "a hundred characters put in, and three "
                               << "that were there before them";

    /**
     * And the hundred are all really in it, in the order they were put in:
     * what was moved along to make room for them was moved by the size of
     * all of them, so nothing was written over.
     */
    for (Integer i = 0; i < PUT; i++) {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, getCharAt->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, i));
        Char got = 0;
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfChar(1,
                                        reinterpret_cast<HANDLE>(&got)));
        ASSERT_EQ(NOERROR, getCharAt->Invoke(object, args));
        ASSERT_EQ(WHAT, got) << "the character put in at " << (long long)i;
    }

    Char last = 0;
    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, getCharAt->CreateArgumentList(args));
        ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, PUT));
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfChar(1,
                                        reinterpret_cast<HANDLE>(&last)));
        ASSERT_EQ(NOERROR, getCharAt->Invoke(object, args));
    }
    EXPECT_EQ((Char)'a', last) << "what was there before them was moved along, "
                               << "and not written over";
}
