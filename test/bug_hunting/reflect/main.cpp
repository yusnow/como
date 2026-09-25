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

// Bug hunting on what a method is asked to do through reflection: called
// without the object, without the argument list, with the argument list of
// another method, with an argument that is not one of its arguments, and
// with names and signatures that name nothing. A call made through
// reflection is answered either by the call or by a refusal - never by a
// read of what was not handed in, and never by a read of a place the
// argument list does not have.

#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include <comoobj.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <gtest/gtest.h>
#include <dirent.h>
#include <limits.h>
#include <string.h>
#include <atomic>
#include <string>
#include <thread>
#include <vector>

using namespace como;
using como::core::CInteger;
using como::core::CID_CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;

namespace {

unsigned long long gSeed = 0x9E3779B97F4A7C15ULL;

unsigned long long NextRandom()
{
    gSeed += 0x9E3779B97F4A7C15ULL;
    unsigned long long z = gSeed;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

Integer CountOfOpenFiles()
{
    DIR* dir = opendir("/proc/self/fd");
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

Integer CountOfThreads()
{
    DIR* dir = opendir("/proc/self/task");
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

// A boxed Integer with the two methods of it these tests call: one that
// answers with the value it boxes, and one that takes an object and
// answers with how the two compare.
struct Box
{
    AutoPtr<IInterface> object;
    AutoPtr<IMetaMethod> getValue;
    AutoPtr<IMetaMethod> compareTo;
    Integer value = 0;
};

bool MethodOf(
    /* [in] */ IMetaCoclass* klass,
    /* [in] */ const char* name,
    /* [out] */ AutoPtr<IMetaMethod>& method)
{
    method = nullptr;
    if (nullptr == klass) {
        return false;
    }

    Integer number = 0;
    if (FAILED(klass->GetMethodNumber(number)) || (number <= 0)) {
        return false;
    }

    Array<IMetaMethod*> methods(number);
    if (FAILED(klass->GetAllMethods(methods))) {
        return false;
    }

    for (Integer i = 0; i < number; i++) {
        IMetaMethod* mmObj = methods[i];
        if (nullptr == mmObj) {
            continue;
        }
        String mmName;
        (void)mmObj->GetName(mmName);
        if (mmName.Equals(name)) {
            method = mmObj;
            return true;
        }
    }

    return false;
}

bool MakeBox(
    /* [out] */ Box& box,
    /* [in] */ Integer value)
{
    box.value = value;

    if (FAILED(CInteger::New(value, IID_IInteger, (IInterface**)&box.object)) ||
                                                  (nullptr == box.object)) {
        return false;
    }

    AutoPtr<IMetaCoclass> klass;
    if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, klass)) ||
                                                  (nullptr == klass)) {
        return false;
    }

    return MethodOf(klass, "GetValue", box.getValue) &&
                        MethodOf(klass, "CompareTo", box.compareTo);
}

/**
 * A method called with nothing to call it on: the object is what the call
 * is made on, and an object that is not there is a call that cannot be
 * made - it is answered with a refusal, not with a read of nothing as
 * though it were the object.
 */
TEST(ReflectEdge, CalledWithNothingToCallItOn)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 7));

    AutoPtr<IArgumentList> args;
    ASSERT_EQ(NOERROR, box.getValue->CreateArgumentList(args));
    ASSERT_TRUE(args != nullptr);

    Integer value = -1;
    ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(
                                0, reinterpret_cast<HANDLE>(&value)));

    ECode ec = box.getValue->Invoke(nullptr, args);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
    // Nothing was called, so nothing was answered.
    EXPECT_EQ(-1, value);
}

/**
 * A method called with nothing to call it with: the arguments are what it
 * is called with, and an argument list that is not there is answered with
 * a refusal, not with a read of the arguments it does not have.
 */
TEST(ReflectEdge, CalledWithNothingToCallItWith)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 7));

    ECode ec = box.getValue->Invoke(box.object, nullptr);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

/**
 * The same two, asked of the ways to call a method that say what they
 * think of what they were given.
 */
TEST(ReflectEdge, WhatTheOtherWaysOfCallingSay)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 7));

    AutoPtr<IArgumentList> args;
    ASSERT_EQ(NOERROR, box.getValue->CreateArgumentList(args));

    Integer value = -1;
    ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(
                                0, reinterpret_cast<HANDLE>(&value)));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                                box.getValue->InvokeVm(nullptr, args));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                                box.getValue->InvokeVm(box.object, nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                                box.getValue->InvokeDsa(nullptr, 0, args));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                                box.getValue->InvokeDsa(box.object, 0, nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                                box.getValue->InvokeDsa(box.object, -1, args));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                              box.getValue->InvokeDsa(box.object, 1024, args));
}

/**
 * A method called with the argument list of another method. One of them
 * takes an object and answers with how the two compare; the other takes
 * nothing. Given the argument list of the one that takes nothing, the
 * method that takes an object reads an argument that was never made -
 * which is a place outside the arguments, not an object.
 */
TEST(ReflectFault, CalledWithTheArgumentsOfAnotherMethod)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 7));

    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, box.getValue->CreateArgumentList(args));
        Integer value = -1;
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(
                                    0, reinterpret_cast<HANDLE>(&value)));

        // One argument where the method asks for two.
        ECode ec = box.compareTo->Invoke(box.object, args);
        EXPECT_TRUE(FAILED(ec)) << "called with one argument instead of two";
    }

    {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, box.compareTo->CreateArgumentList(args));

        // Two arguments where the method asks for one: the call is not
        // wrong because of the one it was given, but the list is not the
        // list of this method either.
        ECode ec = box.getValue->Invoke(box.object, args);
        EXPECT_TRUE(FAILED(ec)) << "called with two arguments instead of one";
    }
}

/**
 * An argument that is not one of its arguments: before the first one,
 * past the last one, and the two ends of an Integer.
 */
TEST(ReflectEdge, AnArgumentThatIsNotOneOfItsArguments)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 7));

    const Integer INDEXES[] = { -1, 1, 2, 100, INT_MIN, INT_MAX };
    int value = 0;

    for (Integer i = 0; i < (Integer)(sizeof(INDEXES) / sizeof(INDEXES[0])); i++) {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, box.getValue->CreateArgumentList(args));

        Integer index = INDEXES[i];
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                        args->SetOutputArgumentOfInteger(
                                index, reinterpret_cast<HANDLE>(&value)))
                  << "index " << (long long)index;
    }
}

/**
 * An argument of another kind, and an argument asked for in the other
 * direction: a Long where an Integer is, and an argument put in where
 * only one that comes out is.
 */
TEST(ReflectEdge, AnArgumentOfAnotherKind)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 7));

    AutoPtr<IArgumentList> args;
    ASSERT_EQ(NOERROR, box.getValue->CreateArgumentList(args));

    Long longValue = 0;
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION,
                    args->SetInputArgumentOfLong(0, longValue));

    Integer intValue = 0;
    EXPECT_EQ(E_IOATTRIBUTE_MISMATCH_EXCEPTION,
                    args->SetInputArgumentOfInteger(0, intValue));

    // The way out of it is the one it has: putting out is answered.
    EXPECT_EQ(NOERROR, args->SetOutputArgumentOfInteger(
                                0, reinterpret_cast<HANDLE>(&intValue)));
}

/**
 * Names that are not the name of a method, asked of the coclass and of
 * the interface: empty, a dot on its own, a dot at either end, a name
 * with a namespace in front of it that is not its namespace, one very
 * long, and one made up by chance. None of them names a method, and none
 * of them is answered with one.
 */
TEST(ReflectFuzz, NamesThatAreNotTheNameOfAMethod)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, klass));
    ASSERT_TRUE(klass != nullptr);

    std::string veryLong(8192, 'a');

    std::vector<std::string> names;
    names.push_back("");
    names.push_back(".");
    names.push_back("..");
    names.push_back(".GetValue");
    names.push_back("GetValue.");
    names.push_back("como::core::IInteger.GetValue");
    names.push_back("como::core::IInteger::GetValue");
    names.push_back("GetValue ");
    names.push_back(" GetValue");
    names.push_back("getvalue");
    names.push_back("GetValue()");
    names.push_back(veryLong);

    char random[24];
    for (Integer i = 0; i < 20; i++) {
        for (size_t j = 0; j < sizeof(random) - 1; j++) {
            random[j] = (char)(NextRandom() & 0x7F);
        }
        random[sizeof(random) - 1] = '\0';
        names.push_back(random);
    }

    for (size_t i = 0; i < names.size(); i++) {
        AutoPtr<IMetaMethod> method;
        ECode ec = klass->GetMethod(String(names[i].c_str()), String(), method);
        // What is asked for is either a method of that name or nothing at
        // all: never a method of another name, and never a crash on the
        // way to deciding which.
        // A name that names nothing is a refusal, and a name that is not
        // even a name is a refusal too: what is never answered is a
        // method of another name.
        EXPECT_TRUE(SUCCEEDED(ec) ||
                              (E_ILLEGAL_ARGUMENT_EXCEPTION == ec) ||
                              (E_INVALID_SIGNATURE_EXCEPTION == ec))
                  << names[i] << " -> " << (long)ec;
        if (SUCCEEDED(ec) && (nullptr != method)) {
            String name;
            method->GetName(name);
            EXPECT_STREQ(names[i].c_str(), name.string());
        }
    }
}

/**
 * Signatures that are not signatures: empty, half of one, one made up by
 * chance, and one very long. A method is either the one of that
 * signature or not asked for at all; what is never asked for is a read
 * of the signature as though it said what a signature says.
 */
TEST(ReflectFuzz, SignaturesThatAreNotSignatures)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, klass));
    ASSERT_TRUE(klass != nullptr);

    std::string veryLong(4096, '(');

    std::vector<std::string> signatures;
    signatures.push_back("");
    signatures.push_back("(");
    signatures.push_back(")");
    signatures.push_back("()");
    signatures.push_back("(I&");
    signatures.push_back("I&)E");
    signatures.push_back("(I&)E");
    signatures.push_back("(IIIIIIIIIIIIIIIIIIIIIIIIIIIIIIII)E");
    signatures.push_back(veryLong);

    char random[32];
    for (Integer i = 0; i < 30; i++) {
        for (size_t j = 0; j < sizeof(random) - 1; j++) {
            random[j] = (char)(NextRandom() & 0x7F);
        }
        random[sizeof(random) - 1] = '\0';
        signatures.push_back(random);
    }

    for (size_t i = 0; i < signatures.size(); i++) {
        AutoPtr<IMetaMethod> method;
        ECode ec = klass->GetMethod(String("GetValue"),
                                        String(signatures[i].c_str()), method);
        EXPECT_TRUE(SUCCEEDED(ec)) << signatures[i] << " -> " << (long)ec;
        if (SUCCEEDED(ec) && (nullptr != method) && ! signatures[i].empty()) {
            String signature;
            method->GetSignature(signature);
            EXPECT_STREQ(signatures[i].c_str(), signature.string());
        }
    }
}

/**
 * What an object answers through reflection is what it answers when it is
 * asked: the value it boxes, asked for a thousand times, and the same
 * every time.
 */
TEST(ReflectProperty, WhatItAnswersThroughReflectionItAnswersWhenAsked)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 42));

    Integer asked = -1;
    EXPECT_EQ(NOERROR, IInteger::Probe(box.object)->GetValue(asked));
    EXPECT_EQ(42, asked);

    Integer filesBefore = CountOfOpenFiles();
    Integer threadsBefore = CountOfThreads();

    for (Integer i = 0; i < 1000; i++) {
        AutoPtr<IArgumentList> args;
        ASSERT_EQ(NOERROR, box.getValue->CreateArgumentList(args));

        Integer value = -1;
        ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(
                                    0, reinterpret_cast<HANDLE>(&value)));
        ASSERT_EQ(NOERROR, box.getValue->Invoke(box.object, args));
        ASSERT_EQ(42, value);
    }

    EXPECT_EQ(filesBefore, CountOfOpenFiles());
    EXPECT_EQ(threadsBefore, CountOfThreads());
}

/**
 * One method, asked by many threads at once: the argument list a method
 * makes is made once and shared, and what one thread is in the middle of
 * must not be let go of by another.
 */
TEST(ReflectConcurrent, OneMethodAskedByManyThreads)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 42));

    const int THREADS = 8;
    const Integer ROUNDS = 300;

    std::atomic<int> wrong(0);
    std::atomic<int> failed(0);
    std::vector<std::thread> threads;

    for (int t = 0; t < THREADS; t++) {
        threads.push_back(std::thread([&box, ROUNDS, &wrong, &failed]() {
            for (Integer i = 0; i < ROUNDS; i++) {
                AutoPtr<IArgumentList> args;
                if (FAILED(box.getValue->CreateArgumentList(args)) ||
                                                  (nullptr == args)) {
                    failed++;
                    continue;
                }

                Integer value = -1;
                if (FAILED(args->SetOutputArgumentOfInteger(
                                    0, reinterpret_cast<HANDLE>(&value)))) {
                    failed++;
                    continue;
                }

                if (FAILED(box.getValue->Invoke(box.object, args))) {
                    failed++;
                    continue;
                }

                if (42 != value) {
                    wrong++;
                }
            }
        }));
    }

    for (size_t i = 0; i < threads.size(); i++) {
        threads[i].join();
    }

    EXPECT_EQ(0, failed.load());
    EXPECT_EQ(0, wrong.load());
}

} // namespace
