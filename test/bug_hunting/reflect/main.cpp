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
#include "como.core.CStringBuilder.h"
#include "como.core.IStringBuilder.h"
#include <comoobj.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <comorpc.h>
#include <cstdlib>
#include <gtest/gtest.h>
#include <dirent.h>
#include <limits.h>
#include <string.h>
#include <atomic>
#include <string>
#include <chrono>
#include <thread>
#include <vector>

using namespace como;
using como::core::CInteger;
using como::core::CID_CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::CStringBuilder;
using como::core::IStringBuilder;
using como::core::IID_IStringBuilder;
using como::core::CID_CStringBuilder;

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

            /**
             * A name may carry what it belongs to in front of it: a method
             * is asked for as "nameSpace.methodName" as well, and
             * "como::core::IInteger.GetValue" is one way of asking for
             * GetValue. What answers it is the method, and what the method
             * calls itself is its own name - the part after the dot, which
             * is why that is what the answer is compared with, and not the
             * whole of what was asked. What is never answered is a method
             * that is called by another name.
             */
            size_t dot = names[i].rfind('.');
            std::string bare = (dot == std::string::npos) ? names[i]
                                                          : names[i].substr(dot + 1);
            EXPECT_STREQ(bare.c_str(), name.string());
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

/**
 * What one method makes for two callers at once: two argument lists of the
 * same method, standing side by side, each holding what its own caller put
 * into it. A list that answered for the list of another caller would be a
 * list whose parameters somebody else set, whatever else it keeps of its
 * own.
 *
 * What each of them answers is not guessed at here - it is asked of the same
 * method without reflection, and that is what the list has to answer too.
 */
TEST(ReflectHot, TwoArgumentListsOfOneMethodStandApart)
{
    Box left;
    Box right;
    ASSERT_TRUE(MakeBox(left, 11));
    ASSERT_TRUE(MakeBox(right, 22));

    AutoPtr<IArgumentList> leftArgs;
    AutoPtr<IArgumentList> rightArgs;
    ASSERT_EQ(NOERROR, left.compareTo->CreateArgumentList(leftArgs));
    ASSERT_EQ(NOERROR, right.compareTo->CreateArgumentList(rightArgs));

    ASSERT_EQ(NOERROR, leftArgs->SetInputArgumentOfInterface(0, right.object));
    ASSERT_EQ(NOERROR, rightArgs->SetInputArgumentOfInterface(0, left.object));

    Integer leftResult = 0;
    Integer rightResult = 0;
    ASSERT_EQ(NOERROR, leftArgs->SetOutputArgumentOfInteger(
                                1, reinterpret_cast<HANDLE>(&leftResult)));
    ASSERT_EQ(NOERROR, rightArgs->SetOutputArgumentOfInteger(
                                1, reinterpret_cast<HANDLE>(&rightResult)));

    ASSERT_EQ(NOERROR, left.compareTo->Invoke(left.object, leftArgs));
    ASSERT_EQ(NOERROR, right.compareTo->Invoke(right.object, rightArgs));

    Integer saidByItself = 0;
    ASSERT_EQ(NOERROR, IInteger::Probe(left.object)->CompareTo(
                                    right.object, saidByItself));
    EXPECT_EQ(saidByItself, leftResult)
              << "a list that was filled for another answered for this one";

    Integer saidByTheOther = 0;
    ASSERT_EQ(NOERROR, IInteger::Probe(right.object)->CompareTo(
                                    left.object, saidByTheOther));
    EXPECT_EQ(saidByTheOther, rightResult)
              << "a list that was filled for another answered for this one";
}

/**
 * One method is the method of every object of its kind, and it stays itself
 * between them: what each object answers through it is what that object
 * answers, not what the object that was asked before it answered.
 */
TEST(ReflectHot, OneMethodAskedThroughManyObjects)
{
    const int OBJECTS = 4;
    std::vector<Box> boxes(OBJECTS);
    for (int i = 0; i < OBJECTS; i++) {
        ASSERT_TRUE(MakeBox(boxes[i], (i + 1) * 100));
    }

    AutoPtr<IMetaMethod> getValue = boxes[0].getValue;

    for (int round = 0; round < 200; round++) {
        for (int i = 0; i < OBJECTS; i++) {
            AutoPtr<IArgumentList> args;
            ASSERT_EQ(NOERROR, getValue->CreateArgumentList(args));

            Integer value = -1;
            ASSERT_EQ(NOERROR, args->SetOutputArgumentOfInteger(
                                    0, reinterpret_cast<HANDLE>(&value)));
            ASSERT_EQ(NOERROR, getValue->Invoke(boxes[i].object, args));
            ASSERT_EQ(boxes[i].value, value)
                      << "object " << i << " answered through round "
                      << round;
        }
    }
}

/**
 * Many threads at once, each asking its own object through the one method
 * they share. What the method keeps is kept for all of them at once, so a
 * thread is never holding a thing another thread lets go of - and each one
 * gets the answer that belongs to its own object.
 */
TEST(ReflectConcurrent, ManyThreadsAskingTheirOwnObjects)
{
    const int THREADS = 8;
    const Integer ROUNDS = 300;

    std::vector<Box> boxes(THREADS);
    for (int t = 0; t < THREADS; t++) {
        ASSERT_TRUE(MakeBox(boxes[t], (t + 1) * 1000));
    }

    AutoPtr<IMetaMethod> getValue = boxes[0].getValue;

    std::atomic<int> wrong(0);
    std::atomic<int> failed(0);
    std::vector<std::thread> threads;

    for (int t = 0; t < THREADS; t++) {
        threads.push_back(std::thread([&boxes, getValue, ROUNDS, t,
                                                &wrong, &failed]() {
            for (Integer i = 0; i < ROUNDS; i++) {
                AutoPtr<IArgumentList> args;
                if (FAILED(getValue->CreateArgumentList(args)) ||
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

                if (FAILED(getValue->Invoke(boxes[t].object, args))) {
                    failed++;
                    continue;
                }

                if (boxes[t].value != value) {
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

//-------------------------------------------------------------------------

/**
 * Where a method sits in the numbers a request names it by: which of the
 * interfaces of the coclass, and which method in that interface. Both are
 * counted the way the stub counts them, which is the way the coclass lists
 * them.
 */
bool WhereDoesMethodSit(
    /* [in] */ IMetaCoclass* klass,
    /* [in] */ const char* name,
    /* [out] */ Integer& interfaceIndex,
    /* [out] */ Integer& methodIndex)
{
    interfaceIndex = -1;
    methodIndex = -1;
    if (nullptr == klass) {
        return false;
    }

    Integer interfaceNumber = 0;
    if (FAILED(klass->GetInterfaceNumber(interfaceNumber)) ||
                                                (interfaceNumber <= 0)) {
        return false;
    }
    Array<IMetaInterface*> interfaces(interfaceNumber);
    if (FAILED(klass->GetAllInterfaces(interfaces))) {
        return false;
    }

    for (Integer i = 0; i < interfaces.GetLength(); i++) {
        if (nullptr == interfaces[i]) {
            continue;
        }
        Integer methodNumber = 0;
        if (FAILED(interfaces[i]->GetMethodNumber(methodNumber)) ||
                                                (methodNumber <= 0)) {
            continue;
        }
        Array<IMetaMethod*> methods(methodNumber);
        if (FAILED(interfaces[i]->GetAllMethods(methods))) {
            continue;
        }
        for (Integer m = 0; m < methods.GetLength(); m++) {
            if (nullptr == methods[m]) {
                continue;
            }
            String methodName;
            if (FAILED(methods[m]->GetName(methodName))) {
                continue;
            }
            if (methodName.Equals(name)) {
                interfaceIndex = i;
                methodIndex = m;
                return true;
            }
        }
    }
    return false;
}

/**
 * The header a request carries in front of its arguments: where it is going,
 * what it is asking for, and a clock. Nothing follows it here, because the
 * method asked for takes no argument.
 */
std::vector<Byte> RequestOf(
    /* [in] */ Integer interfaceIndex,
    /* [in] */ Integer methodIndex)
{
    std::vector<Byte> request;
    auto putInteger = [&](Integer value) {
        for (size_t i = 0; i < sizeof(Integer); i++) {
            request.push_back((Byte)((value >> (i * 8)) & 0xFF));
        }
    };

    putInteger(RPC_MAGIC_NUMBER);
    putInteger(interfaceIndex);
    putInteger(methodIndex);

    // A Long is asked for on an 8-byte boundary, and three Integers is
    // twelve bytes: four short of one.
    while ((request.size() % 8) != 0) {
        request.push_back(0x00);
    }
    for (size_t i = 0; i < sizeof(Long); i++) {
        request.push_back(0x5A);
    }
    return request;
}

/**
 * A call made over RPC - which leaves this method hot - and then the same
 * method asked by somebody who has nothing to do with that call.
 *
 * Hotness belongs to the method: once the method has been through a whole
 * invocation, the three things it asks of an argument (the index being one it
 * has, the kind being the one that slot holds, input or output being allowed
 * there at all) have been asked and answered from metadata that does not move,
 * so the stub stops asking them again. That is the whole point of it, and it
 * is safe because the stub is the one who knows the answers already: it takes
 * every argument out of the parcel under the index and the kind the metadata
 * gave.
 *
 * What it does NOT license is handing that hotness to somebody else. The list
 * a caller makes for itself out of CreateArgumentList starts cold and asks all
 * three; only the list the stub fills in for a request is told otherwise. So
 * the caller below is still answered by refusals, and it has to stay that way -
 * if hotness ever reached lists that nobody filled in, every one of the three
 * below stops being a refusal and starts being an out-of-bounds read.
 */
TEST(ReflectHot, WhatACallOverRPCLeavesBehindForTheNextCaller)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 7));

    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, klass));
    ASSERT_TRUE(klass != nullptr);

    Integer interfaceIndex = -1;
    Integer methodIndex = -1;
    ASSERT_TRUE(WhereDoesMethodSit(klass, "GetValue", interfaceIndex,
                                                       methodIndex))
              << "GetValue is not among the methods of CInteger";

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(box.object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<Byte> request = RequestOf(interfaceIndex, methodIndex);
    AutoPtr<IParcel> argParcel;
    AutoPtr<IParcel> resParcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, argParcel));
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, resParcel));
    ASSERT_EQ(NOERROR, argParcel->SetData(
                            reinterpret_cast<HANDLE>(request.data()),
                            (Long)request.size()));
    ASSERT_EQ(NOERROR, stub->Invoke(argParcel, resParcel))
              << "the call did not get through, and nothing below says"
              << " anything about who checks what afterwards";

    /**
     * And now the method is asked by a caller of its own, with an argument
     * of a kind it does not take, and with an argument it does not have.
     */
    AutoPtr<IArgumentList> args;
    ASSERT_EQ(NOERROR, box.getValue->CreateArgumentList(args));

    Long wrongKind = 0;
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, args->SetInputArgumentOfLong(0,
                                                    wrongKind))
              << "the kind of an argument it does not take was accepted of"
              << " a caller who has nothing to do with the call above";

    Integer value = -1;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, args->SetOutputArgumentOfInteger(
                                    5, reinterpret_cast<HANDLE>(&value)))
              << "an argument it does not have was accepted of a caller who"
              << " has nothing to do with the call above";

    Integer theWrongWayRound = 0;
    EXPECT_EQ(E_IOATTRIBUTE_MISMATCH_EXCEPTION,
                    args->SetInputArgumentOfInteger(0, theWrongWayRound))
              << "an argument put in where one comes out was accepted of a"
              << " caller who has nothing to do with the call above";
}

/**
 * A request that carries an argument of its own, and is answered by it.
 *
 * Most of what a stub is asked for takes nothing at all, and a test that only
 * ever asks for those never finds out whether what was carried actually
 * arrived. This one carries an Integer, appends it to a builder, and asks the
 * builder what it holds: the answer has to be the number that was sent.
 */
TEST(ReflectHot, ARequestThatCarriesItsOwnArgumentIsAnsweredByIt)
{
    AutoPtr<IInterface> object;
    {
        IInterface* made = nullptr;
        ASSERT_EQ(NOERROR, CStringBuilder::New(IID_IStringBuilder, &made));
        object = made;
        ASSERT_TRUE(object != nullptr);
    }
    AutoPtr<IStringBuilder> builder = IStringBuilder::Probe(object);
    ASSERT_TRUE(builder != nullptr);

    /**
     * "Append" is the name of six methods on this coclass, and which of them
     * a request names depends on which one is counted - so this one is looked
     * for by what it takes, not only by what it is called.
     */
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuilder, nullptr,
                                                                klass));
    ASSERT_TRUE(klass != nullptr);

    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, klass->GetInterfaceNumber(interfaceNumber));
    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, klass->GetAllInterfaces(interfaces));

    Integer interfaceIndex = -1;
    Integer methodIndex = -1;
    for (Integer i = 0; i < interfaces.GetLength(); i++) {
        if (nullptr == interfaces[i]) {
            continue;
        }
        Integer methodNumber = 0;
        if (FAILED(interfaces[i]->GetMethodNumber(methodNumber)) ||
                                                (methodNumber <= 0)) {
            continue;
        }
        Array<IMetaMethod*> methods(methodNumber);
        if (FAILED(interfaces[i]->GetAllMethods(methods))) {
            continue;
        }
        for (Integer m = 0; m < methods.GetLength(); m++) {
            if (nullptr == methods[m]) {
                continue;
            }
            String name;
            if (FAILED(methods[m]->GetName(name)) || (! name.Equals("Append"))) {
                continue;
            }
            Integer parameterNumber = 0;
            (void)methods[m]->GetParameterNumber(parameterNumber);
            if (1 != parameterNumber) {
                continue;
            }
            Array<IMetaParameter*> params(parameterNumber);
            if (FAILED(methods[m]->GetAllParameters(params)) ||
                                        (nullptr == params[0])) {
                continue;
            }
            AutoPtr<IMetaType> type;
            if (FAILED(params[0]->GetType(type)) || (nullptr == type)) {
                continue;
            }
            TypeKind kind;
            if (FAILED(type->GetTypeKind(kind)) || (kind != TypeKind::Integer)) {
                continue;
            }
            IOAttribute attr;
            if (FAILED(params[0]->GetIOAttribute(attr)) ||
                                            (attr != IOAttribute::IN)) {
                continue;
            }
            interfaceIndex = i;
            methodIndex = m;
            break;
        }
        if (methodIndex >= 0) {
            break;
        }
    }

    if (methodIndex < 0) {
        // Nothing to carry an Integer on: say so instead of saying "passed".
        FAIL() << "Append(Integer) is not among the methods of CStringBuilder";
    }

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    std::vector<Byte> request = RequestOf(interfaceIndex, methodIndex);
    const Integer CARRIED = 12345;
    for (size_t i = 0; i < sizeof(Integer); i++) {
        request.push_back((Byte)((CARRIED >> (i * 8)) & 0xFF));
    }

    AutoPtr<IParcel> argParcel;
    AutoPtr<IParcel> resParcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, argParcel));
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, resParcel));
    ASSERT_EQ(NOERROR, argParcel->SetData(
                            reinterpret_cast<HANDLE>(request.data()),
                            (Long)request.size()));
    ASSERT_EQ(NOERROR, stub->Invoke(argParcel, resParcel))
              << "the request carried an argument and was not taken";

    String contents;
    ASSERT_EQ(NOERROR, builder->ToString(contents));
    EXPECT_TRUE(contents.Equals("12345"))
              << "the builder holds \"" << contents.string()
              << "\" after being asked to append " << (long long)CARRIED;
}

/**
 * Every place a request can name, named in turn: each of the interfaces of
 * the coclass, then one past the last of them, then a thousand. Each of these
 * asks for method 0, which may or may not be a method that interface has -
 * what is being asked here is only whether the request is answered, and not
 * answered by reading nothing at all.
 */
TEST(ReflectFault, ARequestNamingEachOfTheInterfacesInTurn)
{
    Box box;
    ASSERT_TRUE(MakeBox(box, 7));

    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, klass));
    ASSERT_TRUE(klass != nullptr);

    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, klass->GetInterfaceNumber(interfaceNumber));
    ASSERT_TRUE(interfaceNumber > 0);

    AutoPtr<IStub> stub;
    ASSERT_EQ(NOERROR, CoCreateStub(box.object, RPCType::Local, stub));
    ASSERT_TRUE(stub != nullptr);

    AutoPtr<IParcel> argParcel;
    AutoPtr<IParcel> resParcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, argParcel));
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, resParcel));

    /**
     * A request naming an interface this object has has to be answered by
     * that interface - not answered by reading a place that holds nothing.
     * Each interface is asked for by number, and asked for a method that
     * takes nothing, because this request carries nothing.
     */
    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, klass->GetAllInterfaces(interfaces));

    for (Integer i = 0; i < interfaces.GetLength(); i++) {
        Integer noArguments = -1;
        if (nullptr != interfaces[i]) {
            Integer methodNumber = 0;
            (void)interfaces[i]->GetMethodNumber(methodNumber);
            Array<IMetaMethod*> methods(methodNumber);
            if (SUCCEEDED(interfaces[i]->GetAllMethods(methods))) {
                for (Integer m = 0; m < methods.GetLength(); m++) {
                    if (nullptr == methods[m]) {
                        continue;
                    }
                    Integer parameterNumber = 1;
                    (void)methods[m]->GetParameterNumber(parameterNumber);
                    if (0 == parameterNumber) {
                        noArguments = m;
                        break;
                    }
                }
            }
        }
        if (noArguments < 0) {
            continue;   // nothing on this interface to ask without arguments
        }

        std::vector<Byte> request = RequestOf(i, noArguments);
        ASSERT_EQ(NOERROR, argParcel->SetData(
                                reinterpret_cast<HANDLE>(request.data()),
                                (Long)request.size()));

        ECode ec = stub->Invoke(argParcel, resParcel);
        EXPECT_EQ(NOERROR, ec) << "interface index " << (long long)i
                    << ", method " << (long long)noArguments
                    << ": ec 0x" << std::hex << (int)ec;
    }

    Integer farAway = 1000;
    std::vector<Byte> request = RequestOf(farAway, 0);
    ASSERT_EQ(NOERROR, argParcel->SetData(
                            reinterpret_cast<HANDLE>(request.data()),
                            (Long)request.size()));
    EXPECT_TRUE(FAILED(stub->Invoke(argParcel, resParcel)))
              << "an interface index nobody has was answered";
}

// -------------------------------------------------------------------------
// The argument list: every kind of argument
// -------------------------------------------------------------------------

// An argument is put in and asked for again, and an argument that comes out
// is given the place it is to be written in and then asked for through that
// place. What comes back has to be what went in: a list is a block of bytes
// the parameters are laid out in, and a kind whose read does not agree with
// its write is a call that quietly gets the wrong value.
#define REFLECT_IN(KIND, T, VALUE)                                          \
        do {                                                                \
            EXPECT_EQ(NOERROR, args->SetInputArgumentOf##KIND(i,            \
                                        static_cast<T>(VALUE))) << #KIND;   \
            T got = static_cast<T>(0);                                      \
            EXPECT_EQ(NOERROR, args->GetInputArgumentOf##KIND(i, got))      \
                                                                << #KIND;   \
            EXPECT_EQ(static_cast<T>(VALUE), got) << #KIND;                 \
        } while (0)

#define REFLECT_OUT(KIND, T, VALUE)                                         \
        do {                                                                \
            T storage = static_cast<T>(0);                                  \
            EXPECT_EQ(NOERROR, args->SetOutputArgumentOf##KIND(i,           \
                                reinterpret_cast<HANDLE>(&storage)))        \
                                                                << #KIND;   \
            EXPECT_EQ(NOERROR, args->AssignOutputArgumentOf##KIND(i,        \
                                        static_cast<T>(VALUE))) << #KIND;   \
            EXPECT_EQ(static_cast<T>(VALUE), storage) << #KIND;             \
            if (inOut) {                                                    \
                T back = static_cast<T>(0);                                 \
                EXPECT_EQ(NOERROR, args->GetInputArgumentOf##KIND(i, back)) \
                                                                << #KIND;   \
                EXPECT_EQ(static_cast<T>(VALUE), back) << #KIND;            \
            }                                                               \
        } while (0)

/**
 * One argument of one method. Answers whether its kind is one this knows how
 * to ask about: a kind libcore never declares is a kind no test can ask for.
 */
Boolean ArgumentComesBack(
    /* [in] */ IArgumentList* args,
    /* [in] */ Integer i,
    /* [in] */ TypeKind kind,
    /* [in] */ IOAttribute io)
{
    // An [in, out] argument is given the place it is written in, like an
    // [out] one - that is how the stub fills it - and it is read back
    // through the way in.
    Boolean inOut = (IOAttribute::IN_OUT == io);
    Boolean isIn = (IOAttribute::IN == io);

    switch (kind) {
        case TypeKind::Char:
            if (isIn) {
                REFLECT_IN(Char, Char, U'Q');
            }
            else {
                REFLECT_OUT(Char, Char, U'Q');
            }
            return true;

        case TypeKind::Byte:
            if (isIn) {
                REFLECT_IN(Byte, Byte, 0x5A);
            }
            else {
                REFLECT_OUT(Byte, Byte, 0x5A);
            }
            return true;

        case TypeKind::Short:
            if (isIn) {
                REFLECT_IN(Short, Short, 0x1234);
            }
            else {
                REFLECT_OUT(Short, Short, 0x1234);
            }
            return true;

        case TypeKind::Integer:
            if (isIn) {
                REFLECT_IN(Integer, Integer, 0x12345678);
            }
            else {
                REFLECT_OUT(Integer, Integer, 0x12345678);
            }
            return true;

        case TypeKind::Long:
            if (isIn) {
                REFLECT_IN(Long, Long, 0x123456789ABCDEF0LL);
            }
            else {
                REFLECT_OUT(Long, Long, 0x123456789ABCDEF0LL);
            }
            return true;

        case TypeKind::Float:
            if (isIn) {
                REFLECT_IN(Float, Float, 1.5f);
            }
            else {
                REFLECT_OUT(Float, Float, 1.5f);
            }
            return true;

        case TypeKind::Double:
            if (isIn) {
                REFLECT_IN(Double, Double, 1.5e300);
            }
            else {
                REFLECT_OUT(Double, Double, 1.5e300);
            }
            return true;

        case TypeKind::Boolean:
            if (isIn) {
                REFLECT_IN(Boolean, Boolean, true);
            }
            else {
                REFLECT_OUT(Boolean, Boolean, true);
            }
            return true;

        case TypeKind::String: {
            String text("hello");
            if (isIn) {
                EXPECT_EQ(NOERROR, args->SetInputArgumentOfString(i, text));
                String got;
                EXPECT_EQ(NOERROR, args->GetInputArgumentOfString(i, got));
                EXPECT_STREQ(text.string(), got.string());
            }
            else {
                String storage;
                EXPECT_EQ(NOERROR, args->SetOutputArgumentOfString(i,
                                        reinterpret_cast<HANDLE>(&storage)));
                EXPECT_EQ(NOERROR, args->AssignOutputArgumentOfString(i, text));
                EXPECT_STREQ(text.string(), storage.string());
                if (inOut) {
                    String back;
                    EXPECT_EQ(NOERROR, args->GetInputArgumentOfString(i, back));
                    EXPECT_STREQ(text.string(), back.string());
                }
            }
            return true;
        }

        case TypeKind::HANDLE:
            if (isIn) {
                REFLECT_IN(HANDLE, HANDLE, 0x1234);
            }
            else {
                REFLECT_OUT(HANDLE, HANDLE, 0x1234);
            }
            return true;

        case TypeKind::ECode:
            if (isIn) {
                REFLECT_IN(ECode, ECode, 0x80000001);
            }
            else {
                REFLECT_OUT(ECode, ECode, 0x80000001);
            }
            return true;

        case TypeKind::Enum:
            if (isIn) {
                REFLECT_IN(Enumeration, Integer, 3);
            }
            else {
                REFLECT_OUT(Enumeration, Integer, 3);
            }
            return true;

        case TypeKind::CoclassID: {
            CoclassID want = CID_CInteger;
            CoclassID got;
            if (isIn) {
                EXPECT_EQ(NOERROR, args->SetInputArgumentOfCoclassID(i, want));
                EXPECT_EQ(NOERROR, args->GetInputArgumentOfCoclassID(i, got));
            }
            else {
                EXPECT_EQ(NOERROR, args->SetOutputArgumentOfCoclassID(i,
                                        reinterpret_cast<HANDLE>(&got)));
                EXPECT_EQ(NOERROR, args->AssignOutputArgumentOfCoclassID(i, want));
            }
            EXPECT_EQ(0, memcmp(&want.mUuid, &got.mUuid, sizeof(UUID)));
            return true;
        }

        case TypeKind::ComponentID: {
            ComponentID want = *CID_CInteger.mCid;
            ComponentID got;
            if (isIn) {
                EXPECT_EQ(NOERROR, args->SetInputArgumentOfComponentID(i, want));
                EXPECT_EQ(NOERROR, args->GetInputArgumentOfComponentID(i, got));
            }
            else {
                EXPECT_EQ(NOERROR, args->SetOutputArgumentOfComponentID(i,
                                        reinterpret_cast<HANDLE>(&got)));
                EXPECT_EQ(NOERROR, args->AssignOutputArgumentOfComponentID(i, want));
            }
            EXPECT_EQ(0, memcmp(&want.mUuid, &got.mUuid, sizeof(UUID)));
            return true;
        }

        case TypeKind::InterfaceID: {
            InterfaceID want = IID_IInteger;
            InterfaceID got;
            if (isIn) {
                EXPECT_EQ(NOERROR, args->SetInputArgumentOfInterfaceID(i, want));
                EXPECT_EQ(NOERROR, args->GetInputArgumentOfInterfaceID(i, got));
            }
            else {
                EXPECT_EQ(NOERROR, args->SetOutputArgumentOfInterfaceID(i,
                                        reinterpret_cast<HANDLE>(&got)));
                EXPECT_EQ(NOERROR, args->AssignOutputArgumentOfInterfaceID(i, want));
            }
            EXPECT_EQ(0, memcmp(&want.mUuid, &got.mUuid, sizeof(UUID)));
            return true;
        }

        case TypeKind::Interface: {
            AutoPtr<IInterface> object;
            EXPECT_EQ(NOERROR, CInteger::New(7, IID_IInteger,
                                                    (IInterface**)&object));
            if (isIn) {
                EXPECT_EQ(NOERROR,
                            args->SetInputArgumentOfInterface(i, object));
                AutoPtr<IInterface> got;
                EXPECT_EQ(NOERROR, args->GetInputArgumentOfInterface(i, got));
                EXPECT_TRUE(object == got);
            }
            else {
                /**
                 * The place an object that comes out is written in is a
                 * place for the pointer, and the reference in it belongs to
                 * whoever asked for the object - not to this test, which
                 * only looks at what was put there.
                 */
                IInterface* got = nullptr;
                EXPECT_EQ(NOERROR, args->SetOutputArgumentOfInterface(i,
                                        reinterpret_cast<HANDLE>(&got)));
                EXPECT_EQ(NOERROR,
                            args->AssignOutputArgumentOfInterface(i, object));
                EXPECT_TRUE((IInterface*)object == got);
            }
            return true;
        }

        case TypeKind::Array: {
            // What a Triple holds is a list's to keep, so what is asked of
            // it here is only that the way in and the way out agree.
            Triple empty;
            if (isIn) {
                EXPECT_EQ(NOERROR, args->SetInputArgumentOfArray(i, empty));
                Triple got;
                EXPECT_EQ(NOERROR, args->GetInputArgumentOfArray(i, got));
            }
            else {
                Triple got;
                EXPECT_EQ(NOERROR, args->SetOutputArgumentOfArray(i,
                                        reinterpret_cast<HANDLE>(&got)));
                EXPECT_EQ(NOERROR, args->AssignOutputArgumentOfArray(i, empty));
            }
            return true;
        }

        default:
            return false;
    }
}

/**
 * Every kind of argument, asked of the parameters libcore's metadata
 * declares: what is put into a list comes back out of it the way it went in.
 *
 * Most of the pairs that read and write one kind were never asked for by
 * anything in the suite, so a kind whose read does not agree with its write
 * had nothing to answer it. This is where they are asked.
 */
TEST(ReflectArgument, EveryKindOfArgumentComesBackOutTheWayItWentIn)
{
    ComponentID cid;
    if (nullptr != CID_CInteger.mCid) {
        cid = *CID_CInteger.mCid;
    }
    else {
        memcpy(&cid.mUuid, &CID_CInteger.mUuid, sizeof(UUID));
        cid.mUri = nullptr;
    }

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(cid, nullptr, component));
    ASSERT_TRUE(component != nullptr);

    Integer klassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(klassNumber));
    ASSERT_GT(klassNumber, 0);

    Array<IMetaCoclass*> klasses(klassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(klasses));

    Integer kinds = 0;
    Integer methods = 0;

    for (Integer k = 0;  k < klassNumber;  k++) {
        IMetaCoclass* klass = klasses[k];
        if (nullptr == klass) {
            continue;
        }

        Integer methodNumber = 0;
        if (FAILED(klass->GetMethodNumber(methodNumber)) ||
                                                    (methodNumber <= 0)) {
            continue;
        }

        Array<IMetaMethod*> ms(methodNumber);
        if (FAILED(klass->GetAllMethods(ms))) {
            continue;
        }

        for (Integer m = 0;  m < methodNumber;  m++) {
            IMetaMethod* mm = ms[m];
            if (nullptr == mm) {
                continue;
            }

            Integer paramNumber = 0;
            if (FAILED(mm->GetParameterNumber(paramNumber)) ||
                                                    (paramNumber <= 0)) {
                continue;
            }

            Array<IMetaParameter*> params(paramNumber);
            if (FAILED(mm->GetAllParameters(params))) {
                continue;
            }

            AutoPtr<IArgumentList> args;
            if (FAILED(mm->CreateArgumentList(args)) || (nullptr == args)) {
                continue;
            }
            methods++;

            for (Integer i = 0;  i < paramNumber;  i++) {
                IMetaParameter* mp = params[i];
                if (nullptr == mp) {
                    continue;
                }

                TypeKind kind;
                IOAttribute io;
                (void)mp->GetTypeKind(kind);
                (void)mp->GetIOAttribute(io);

                if (ArgumentComesBack(args, i, kind, io)) {
                    kinds++;
                }
            }

            // Every kind there is has been asked about, or enough of the
            // component has been walked to have asked about all of the ones
            // it declares.
            if (kinds >= 17) {
                break;
            }
        }

        if (kinds >= 17) {
            break;
        }
    }

    EXPECT_GT(methods, 0) << "no method was asked for an argument list";
    EXPECT_GE(kinds, 15) << "kinds asked about: " << (long long)kinds;
}

//-------------------------------------------------------------------------

namespace {

/**
 * The methods of a coclass that take more than one parameter: what is asked of
 * them below is asked before anything else has asked it, and what a method
 * answers it with is a list of its parameters, built one slot at a time.
 */
bool MethodsTakingMoreThanOneParameterOf(
    /* [in] */ IMetaCoclass* klass,
    /* [out] */ std::vector<AutoPtr<IMetaMethod>>& methods)
{
    if (nullptr == klass) {
        return false;
    }

    Integer number = 0;
    if (FAILED(klass->GetMethodNumber(number)) || (number <= 0)) {
        return false;
    }

    Array<IMetaMethod*> all(number);
    if (FAILED(klass->GetAllMethods(all))) {
        return false;
    }

    for (Integer i = 0;  i < number;  i++) {
        IMetaMethod* mmObj = all[i];
        if (nullptr == mmObj) {
            continue;
        }

        Integer params = 0;
        /**
         * How many there are is what the metadata says, and asking it does not
         * build them: a method whose parameters have been built already is a
         * method there is nothing left to race here.
         */
        if (FAILED(mmObj->GetParameterNumber(params)) || (params < 2)) {
            continue;
        }

        methods.push_back(mmObj);
    }

    return true;
}

}  // namespace

/**
 * Parameters asked for the first time by many threads at once.
 *
 * The parameters of a method are a list, and the list is filled in one slot at
 * a time. A thread that asks while another is filling it in can be given a
 * list whose first slot is there and whose second is not, and it asks that
 * second one - a parameter that is not there - for the type of it. So what is
 * asked here is asked of methods nothing has asked for yet, and every thread
 * is let go at the same method at the same moment, so that the filling in is
 * gone through while the others are asking.
 *
 * A method with one parameter has no second slot to be empty, which is why the
 * ones with a single parameter are left out above.
 */
TEST(ReflectConcurrent, ParametersAskedForTheFirstTimeByManyThreadsAtOnce)
{
    /**
     * Every coclass of the component, and of every one of them every method
     * that takes more than one parameter: a list of parameters is built once,
     * so each of these is ONE chance at the moment that is being asked about,
     * and there is no way to ask for the same chance twice.
     */
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(String("libcore.so"),
                                                    nullptr, component));
    ASSERT_TRUE(nullptr != component);

    std::vector<AutoPtr<IMetaMethod>> methods;

    Integer klassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(klassNumber));
    ASSERT_TRUE(klassNumber > 0);

    Array<IMetaCoclass*> klasses(klassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(klasses));

    for (Integer c = 0;  c < klassNumber;  c++) {
        (void)MethodsTakingMoreThanOneParameterOf(klasses[c], methods);
    }

    ASSERT_FALSE(methods.empty()) << "no coclass of libcore.so has a method"
                                  << " that takes more than one parameter";

    const int THREADS = 8;
    std::atomic<int> arrived(0);
    std::atomic<int> failed(0);

    /** How many of the threads were turned away for each method. */
    std::vector<std::atomic<int>> turnedAway(methods.size());
    for (size_t m = 0;  m < turnedAway.size();  m++) {
        turnedAway[m].store(0);
    }

    std::vector<std::thread> threads;
    for (int t = 0;  t < THREADS;  t++) {
        threads.push_back(std::thread([&methods, THREADS, t, &arrived,
                                        &failed, &turnedAway]() {
            for (size_t m = 0;  m < methods.size();  m++) {
                /**
                 * Every thread waits here until every one of them has come to
                 * this same method, and then they are let go together.
                 */
                (void)arrived.fetch_add(1);
                while (arrived.load() < (((int)m + 1) * THREADS)) {
                    ;
                }

                /**
                 * Let go together is not the same as arriving together, and
                 * it is the arriving that has to be spread out: one of them
                 * takes the list in hand and fills in one slot after the
                 * other, and what is caught here is another one asking in the
                 * middle of that. If all of them ask at once they all find
                 * the list untouched and all of them wait their turn, which
                 * is a question that was never the one being asked.
                 */
                std::chrono::steady_clock::time_point until =
                              std::chrono::steady_clock::now() +
                                        std::chrono::nanoseconds(t * 600);
                while (std::chrono::steady_clock::now() < until) {
                    ;
                }

                /**
                 * An argument list is made out of every parameter of the
                 * method, one after the other: it is the list of parameters
                 * that is read here, and a slot of it that is still empty is
                 * a parameter that is not there.
                 */
                AutoPtr<IArgumentList> args;
                if (FAILED(methods[m]->CreateArgumentList(args)) ||
                                                        (nullptr == args)) {
                    failed++;
                    turnedAway[m].fetch_add(1);
                }
            }
        }));
    }

    for (size_t i = 0;  i < threads.size();  i++) {
        threads[i].join();
    }

    /**
     * Some methods are turned away whatever is asked of them - a parameter
     * there is no argument list to be made for - and that is one of them
     * answering, not the list being half built. So each one is asked again
     * now, by this thread alone, and what is counted is only this: a method
     * that answers now but turned somebody away while it was being asked by
     * everybody at once. That is a list that was not whole when it was read.
     */
    int notWhole = 0;
    for (size_t m = 0;  m < methods.size();  m++) {
        if (0 == turnedAway[m].load()) {
            continue;
        }

        AutoPtr<IArgumentList> args;
        if (SUCCEEDED(methods[m]->CreateArgumentList(args)) &&
                                                  (nullptr != args)) {
            notWhole++;
        }
    }

    EXPECT_EQ(0, notWhole) << notWhole << " method(s) turned a caller away"
                           << " while they were being built and answer now"
                           << " that they are built (" << failed.load()
                           << " turnings away in all, some of them the"
                           << " method's own answer)";
}

//=========================================================================
// Metadata that arrives as bytes
//
// A component says what it is made of in numbers, and most of those numbers
// are which of the things it also describes a thing is: this type is the
// interface number 6, this coclass implements the interfaces 2 and 9. They
// are followed as they stand, and one that names something the component
// does not have is a read of whatever stands where that thing would have
// been - which is outside everything that was handed over.
//
// Metadata is not only read out of a component that was built here: a
// process asks another one for the metadata of a service, and what comes
// back is bytes. So this is not a question about how a .so is written, it
// is what a component is allowed to say about itself.
//=========================================================================

#include "metadata/Component.h"

// In the form metadata is handed over in, everything it points at is how far
// into the block it begins, and the block is one piece of memory.
static void* InTheBlock(
    /* [in] */ Byte* block,
    /* [in] */ void* howFar)
{
    return (nullptr == howFar) ? nullptr :
            reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(block) +
                                    reinterpret_cast<uintptr_t>(howFar));
}

static Array<Byte> TheMetadataOfLibcore()
{
    AutoPtr<IMetaComponent> mc;
    if (FAILED(CoGetComponentMetadataWithPath(String("libcore.so"), nullptr,
                                                        mc)) ||
                                                    (nullptr == mc)) {
        return Array<Byte>();
    }

    Array<Byte>* bytes = nullptr;
    if (FAILED(mc->GetSerializedMetadata(bytes))) {
        delete bytes;
        return Array<Byte>();
    }
    Array<Byte> held = (nullptr != bytes) ? *bytes : Array<Byte>();
    delete bytes;
    return held;
}

static void AskAboutAType(
    /* [in] */ IMetaType* type,
    /* [in] */ Integer depth,
    /* [in, out] */ Long& asked)
{
    if ((nullptr == type) || (depth > 8)) {
        return;
    }

    String name;
    (void)type->GetName(name);
    TypeKind kind;
    (void)type->GetTypeKind(kind);
    TypeModification mod;
    (void)type->GetTypeModification(mod);
    String module;
    (void)type->GetExternalModuleName(module);

    AutoPtr<IMetaType> element;
    if (SUCCEEDED(type->GetElementType(element)) && (nullptr != element)) {
        AskAboutAType(element, depth + 1, asked);
    }
    asked++;
}

static void AskAboutAMethod(
    /* [in] */ IMetaMethod* method,
    /* [in, out] */ Long& asked)
{
    if (nullptr == method) {
        return;
    }

    String str;
    (void)method->GetName(str);
    (void)method->GetSignature(str);

    Integer number = 0;
    if (SUCCEEDED(method->GetParameterNumber(number)) && (number > 0)) {
        Array<IMetaParameter*> params(number);
        if (SUCCEEDED(method->GetAllParameters(params))) {
            for (Integer i = 0;  i < number;  i++) {
                IMetaParameter* param = params[i];
                if (nullptr == param) {
                    continue;
                }

                (void)param->GetName(str);
                TypeKind kind;
                (void)param->GetTypeKind(kind);
                IOAttribute io;
                (void)param->GetIOAttribute(io);

                AutoPtr<IMetaType> type;
                if (SUCCEEDED(param->GetType(type))) {
                    AskAboutAType(type, 0, asked);
                }
                asked++;
            }
        }
    }
    asked++;
}

static void AskAboutAnInterface(
    /* [in] */ IMetaInterface* intf,
    /* [in, out] */ Long& asked)
{
    if (nullptr == intf) {
        return;
    }

    String str;
    (void)intf->GetName(str);
    (void)intf->GetNamespace(str);
    InterfaceID iid;
    (void)intf->GetInterfaceID(iid);

    AutoPtr<IMetaInterface> base;
    (void)intf->GetBaseInterface(base);

    Integer number = 0;
    if (SUCCEEDED(intf->GetMethodNumber(number)) && (number > 0)) {
        Array<IMetaMethod*> methods(number);
        if (SUCCEEDED(intf->GetAllMethods(methods))) {
            for (Integer i = 0;  i < number;  i++) {
                AskAboutAMethod(methods[i], asked);
            }
        }
    }

    Integer constNumber = 0;
    if (SUCCEEDED(intf->GetConstantNumber(constNumber)) &&
                                                    (constNumber > 0)) {
        Array<IMetaConstant*> consts(constNumber);
        if (SUCCEEDED(intf->GetAllConstants(consts))) {
            for (Integer i = 0;  i < constNumber;  i++) {
                if (nullptr == consts[i]) {
                    continue;
                }
                (void)consts[i]->GetName(str);
                AutoPtr<IMetaType> type;
                if (SUCCEEDED(consts[i]->GetType(type))) {
                    AskAboutAType(type, 0, asked);
                }
                asked++;
            }
        }
    }
    asked++;
}

static void AskAboutACoclass(
    /* [in] */ IMetaCoclass* klass,
    /* [in, out] */ Long& asked)
{
    if (nullptr == klass) {
        return;
    }

    String str;
    (void)klass->GetName(str);
    (void)klass->GetNamespace(str);
    CoclassID cid;
    (void)klass->GetCoclassID(cid);

    Integer number = 0;
    if (SUCCEEDED(klass->GetMethodNumber(number)) && (number > 0)) {
        Array<IMetaMethod*> methods(number);
        if (SUCCEEDED(klass->GetAllMethods(methods))) {
            for (Integer i = 0;  i < number;  i++) {
                AskAboutAMethod(methods[i], asked);
            }
        }
    }

    Integer ctorNumber = 0;
    if (SUCCEEDED(klass->GetConstructorNumber(ctorNumber)) &&
                                                    (ctorNumber > 0)) {
        Array<IMetaConstructor*> ctors(ctorNumber);
        if (SUCCEEDED(klass->GetAllConstructors(ctors))) {
            for (Integer i = 0;  i < ctorNumber;  i++) {
                AskAboutAMethod(ctors[i], asked);
            }
        }
    }

    Integer intfNumber = 0;
    if (SUCCEEDED(klass->GetInterfaceNumber(intfNumber)) &&
                                                    (intfNumber > 0)) {
        Array<IMetaInterface*> intfs(intfNumber);
        if (SUCCEEDED(klass->GetAllInterfaces(intfs))) {
            for (Integer i = 0;  i < intfNumber;  i++) {
                AskAboutAnInterface(intfs[i], asked);
            }
        }
    }

    /**
     * The constants of a coclass are built for the asking too, and building
     * them is what gives up the ones already built when one of them cannot be
     * built - a list that nobody asks about is a list nobody finds out about.
     */
    Integer constNumber = 0;
    if (SUCCEEDED(klass->GetConstantNumber(constNumber)) && (constNumber > 0)) {
        Array<IMetaConstant*> consts(constNumber);
        if (SUCCEEDED(klass->GetAllConstants(consts))) {
            for (Integer i = 0;  i < constNumber;  i++) {
                if (nullptr == consts[i]) {
                    continue;
                }
                (void)consts[i]->GetName(str);
                AutoPtr<IMetaType> type;
                if (SUCCEEDED(consts[i]->GetType(type))) {
                    AskAboutAType(type, 0, asked);
                }
                AutoPtr<IMetaValue> value;
                (void)consts[i]->GetValue(value);
                asked++;
            }
        }
    }
    asked++;
}

static void AskAboutAComponent(
    /* [in] */ IMetaComponent* component,
    /* [in, out] */ Long& asked)
{
    if (nullptr == component) {
        return;
    }

    String str;
    (void)component->GetName(str);
    ComponentID cid;
    (void)component->GetComponentID(cid);

    Integer number = 0;
    if (SUCCEEDED(component->GetCoclassNumber(number)) && (number > 0)) {
        Array<IMetaCoclass*> klasses(number);
        if (SUCCEEDED(component->GetAllCoclasses(klasses))) {
            for (Integer i = 0;  i < number;  i++) {
                AskAboutACoclass(klasses[i], asked);
            }
        }
    }

    if (SUCCEEDED(component->GetInterfaceNumber(number)) && (number > 0)) {
        Array<IMetaInterface*> intfs(number);
        if (SUCCEEDED(component->GetAllInterfaces(intfs))) {
            for (Integer i = 0;  i < number;  i++) {
                AskAboutAnInterface(intfs[i], asked);
            }
        }
    }

    if (SUCCEEDED(component->GetEnumerationNumber(number)) && (number > 0)) {
        Array<IMetaEnumeration*> enumns(number);
        if (SUCCEEDED(component->GetAllEnumerations(enumns))) {
            for (Integer i = 0;  i < number;  i++) {
                IMetaEnumeration* enumn = enumns[i];
                if (nullptr == enumn) {
                    continue;
                }
                (void)enumn->GetName(str);
                Integer enumrNumber = 0;
                if (SUCCEEDED(enumn->GetEnumeratorNumber(enumrNumber)) &&
                                                    (enumrNumber > 0)) {
                    Array<IMetaEnumerator*> enumrs(enumrNumber);
                    if (SUCCEEDED(enumn->GetAllEnumerators(enumrs))) {
                        for (Integer e = 0;  e < enumrNumber;  e++) {
                            if (nullptr == enumrs[e]) {
                                continue;
                            }
                            (void)enumrs[e]->GetName(str);
                            Integer value = 0;
                            (void)enumrs[e]->GetValue(value);
                            asked++;
                        }
                    }
                }
                asked++;
            }
        }
    }

    if (SUCCEEDED(component->GetConstantNumber(number)) && (number > 0)) {
        Array<IMetaConstant*> consts(number);
        if (SUCCEEDED(component->GetAllConstants(consts))) {
            for (Integer i = 0;  i < number;  i++) {
                if (nullptr == consts[i]) {
                    continue;
                }
                (void)consts[i]->GetName(str);
                AutoPtr<IMetaType> type;
                if (SUCCEEDED(consts[i]->GetType(type))) {
                    AskAboutAType(type, 0, asked);
                }
                AutoPtr<IMetaValue> value;
                (void)consts[i]->GetValue(value);
                asked++;
            }
        }
    }
}

static ECode LoadAndAsk(
    /* [in] */ const Array<Byte>& bytes,
    /* [out] */ Long& asked)
{
    asked = 0;

    AutoPtr<IMetaComponent> component;
    ECode ec = CoGetComponentMetadataFromBytes(bytes, nullptr, component);
    if (FAILED(ec)) {
        return ec;
    }
    if (nullptr == component) {
        return E_RUNTIME_EXCEPTION;
    }

    AskAboutAComponent(component, asked);
    return NOERROR;
}

/**
 * Makes every array type of the component name itself as its element type.
 *
 * The number an array carries is which type its elements are, and the number
 * of every array here is one of this component's types - what the serializer
 * asks before anything else. What it does not ask is whether the chain of
 * element types ends: an array of itself is a chain of one, and a chain of one
 * that comes back to itself is never walked to its end.
 */
static Integer SetEveryArrayTypeIndexToItsOwn(
    /* [in, out] */ Array<Byte>& bytes)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);
    como::MetaType** types = reinterpret_cast<como::MetaType**>(
                                            InTheBlock(block, mc->mTypes));
    if (nullptr == types) {
        return 0;
    }

    Integer changed = 0;
    for (Integer i = 0;  i < mc->mTypeNumber;  i++) {
        como::MetaType* mt = reinterpret_cast<como::MetaType*>(
                                            InTheBlock(block, types[i]));
        if (nullptr == mt) {
            continue;
        }
        if ((TypeKind::Array != mt->mKind) || (0 == mt->mIndex)) {
            continue;
        }
        mt->mIndex = i;
        changed++;
    }
    return changed;
}

static Integer SetEveryTypeIndex(
    /* [in, out] */ Array<Byte>& bytes,
    /* [in] */ Integer value)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);
    como::MetaType** types = reinterpret_cast<como::MetaType**>(
                                            InTheBlock(block, mc->mTypes));
    if (nullptr == types) {
        return 0;
    }

    Integer changed = 0;
    for (Integer i = 0;  i < mc->mTypeNumber;  i++) {
        como::MetaType* mt = reinterpret_cast<como::MetaType*>(
                                            InTheBlock(block, types[i]));
        if (nullptr == mt) {
            continue;
        }
        mt->mIndex = value;
        changed++;
    }
    return changed;
}

static Integer SetEveryBaseInterfaceIndex(
    /* [in, out] */ Array<Byte>& bytes,
    /* [in] */ Integer value)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);
    como::MetaInterface** intfs = reinterpret_cast<como::MetaInterface**>(
                                        InTheBlock(block, mc->mInterfaces));
    if (nullptr == intfs) {
        return 0;
    }

    Integer changed = 0;
    for (Integer i = 0;  i < mc->mInterfaceNumber;  i++) {
        como::MetaInterface* mi = reinterpret_cast<como::MetaInterface*>(
                                            InTheBlock(block, intfs[i]));
        if (nullptr == mi) {
            continue;
        }
        mi->mBaseInterfaceIndex = value;
        changed++;
    }
    return changed;
}

static Integer SetEveryCoclassInterfaceIndex(
    /* [in, out] */ Array<Byte>& bytes,
    /* [in] */ Integer value)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);
    como::MetaCoclass** klasses = reinterpret_cast<como::MetaCoclass**>(
                                        InTheBlock(block, mc->mCoclasses));
    if (nullptr == klasses) {
        return 0;
    }

    Integer changed = 0;
    for (Integer i = 0;  i < mc->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = reinterpret_cast<como::MetaCoclass*>(
                                            InTheBlock(block, klasses[i]));
        if (nullptr == mk) {
            continue;
        }
        int* indexes = reinterpret_cast<int*>(
                                    InTheBlock(block, mk->mInterfaceIndexes));
        if (nullptr == indexes) {
            continue;
        }
        for (Integer j = 0;  j < mk->mInterfaceNumber;  j++) {
            indexes[j] = value;
            changed++;
        }
    }
    return changed;
}

static Integer SetEveryParameterTypeIndex(
    /* [in, out] */ Array<Byte>& bytes,
    /* [in] */ Integer value)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);
    como::MetaInterface** intfs = reinterpret_cast<como::MetaInterface**>(
                                        InTheBlock(block, mc->mInterfaces));
    if (nullptr == intfs) {
        return 0;
    }

    Integer changed = 0;
    for (Integer i = 0;  i < mc->mInterfaceNumber;  i++) {
        como::MetaInterface* mi = reinterpret_cast<como::MetaInterface*>(
                                            InTheBlock(block, intfs[i]));
        if (nullptr == mi) {
            continue;
        }
        como::MetaMethod** methods = reinterpret_cast<como::MetaMethod**>(
                                        InTheBlock(block, mi->mMethods));
        if (nullptr == methods) {
            continue;
        }
        for (Integer m = 0;  m < mi->mMethodNumber;  m++) {
            como::MetaMethod* mm = reinterpret_cast<como::MetaMethod*>(
                                        InTheBlock(block, methods[m]));
            if (nullptr == mm) {
                continue;
            }
            como::MetaParameter** params = reinterpret_cast<como::MetaParameter**>(
                                        InTheBlock(block, mm->mParameters));
            if (nullptr == params) {
                continue;
            }
            for (Integer p = 0;  p < mm->mParameterNumber;  p++) {
                como::MetaParameter* mp = reinterpret_cast<como::MetaParameter*>(
                                        InTheBlock(block, params[p]));
                if (nullptr == mp) {
                    continue;
                }
                // A parameter that carries a default value has its type
                // looked at when the metadata is loaded; one that does not
                // is the case this is about.
                if (mp->mProperties & PARAMETER_VALUE_DEFAULT) {
                    continue;
                }
                mp->mTypeIndex = value;
                changed++;
            }
        }
    }
    return changed;
}

static Integer SetEveryCoclassInterfaceNumber(
    /* [in, out] */ Array<Byte>& bytes,
    /* [in] */ Integer value)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);
    como::MetaCoclass** klasses = reinterpret_cast<como::MetaCoclass**>(
                                        InTheBlock(block, mc->mCoclasses));
    if (nullptr == klasses) {
        return 0;
    }

    Integer changed = 0;
    for (Integer i = 0;  i < mc->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = reinterpret_cast<como::MetaCoclass*>(
                                            InTheBlock(block, klasses[i]));
        if (nullptr == mk) {
            continue;
        }
        mk->mInterfaceNumber = value;
        changed++;
    }
    return changed;
}

TEST(MetaFromBytes, TheMetadataOfAComponentComesBackWholeAndCanBeAsked)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty()) << "libcore.so metadata could not be read";

    Long asked = 0;
    ASSERT_EQ(NOERROR, LoadAndAsk(bytes, asked));
    EXPECT_GT(asked, 0) << "nothing was asked of the component";
}

TEST(MetaFromBytes, ATypeThatNamesATypeThereIsNot)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    ASSERT_GT(SetEveryTypeIndex(bytes, 0x7FFFFFFF), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

TEST(MetaFromBytes, AnArrayTypeWhoseElementTypeIsItself)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    /**
     * Every array is made of itself: the number it carries is one of the
     * types of this component - so every check about which type a number
     * names is answered - and the chain of element types still has no end.
     *
     * Two things walk it: the name of the type, which is worked out by working
     * out the name of its element type, and the element type itself, which is
     * an object made of that same object. Either one is a walk with no end,
     * which is a stack that runs out; asking it while the metadata is being
     * taken in is asking it before anything walks.
     */
    ASSERT_GT(SetEveryArrayTypeIndexToItsOwn(bytes), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

TEST(MetaFromBytes, ATypeThatNamesATypeBeforeTheFirstOne)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    ASSERT_GT(SetEveryTypeIndex(bytes, -1), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

TEST(MetaFromBytes, AnInterfaceWhoseBaseIsNotOneOfTheInterfaces)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    ASSERT_GT(SetEveryBaseInterfaceIndex(bytes, 0x7FFFFFFF), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

TEST(MetaFromBytes, AnInterfaceThatIsBuiltOnAnInterfaceBuiltOnIt)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    /**
     * Every interface is built on the first of them, and the first of them is
     * built on the first of them: which one a thing is built on is in range -
     * it is one of the interfaces of this component - and the chain still
     * comes back to where it started, so there is no end to walk it to.
     *
     * What asks how many methods such an interface has, or which interface it
     * is built on, asks the interface before it and is answered by asking the
     * interface before that: a walk that never ends, which is a stack that
     * runs out. It is asked about while the metadata is being taken in
     * instead, and the metadata is not taken in.
     */
    ASSERT_GT(SetEveryBaseInterfaceIndex(bytes, 0), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

TEST(MetaFromBytes, ACoclassWhoseInterfaceIsNotOneOfTheInterfaces)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    ASSERT_GT(SetEveryCoclassInterfaceIndex(bytes, 0x7FFFFFFF), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

TEST(MetaFromBytes, AParameterWhoseTypeIsNotOneOfTheTypes)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    ASSERT_GT(SetEveryParameterTypeIndex(bytes, 0x7FFFFFFF), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

// One of the numbers that say which of the things the component describes a
// thing is, together with how many of those things there are.
struct IndexSlot
{
    Integer* where;
    Integer number;
    Boolean noneIsAllowed;
};

static void CollectIndexSlots(
    /* [in] */ Array<Byte>& bytes,
    /* [out] */ std::vector<IndexSlot>& slots)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);

    // METAFUZZ_KIND narrows a run down to one kind of number - 0 a type's,
    // 1 an interface's base, 2 a coclass's interface, 3 a method's - which is
    // how a crash in one of these rounds is told which kind brought it.
    const char* only = getenv("METAFUZZ_KIND");
    int kind = (nullptr == only) ? -1 : atoi(only);

    como::MetaType** types = reinterpret_cast<como::MetaType**>(
                                            InTheBlock(block, mc->mTypes));
    if ((nullptr != types) && ((kind < 0) || (0 == kind))) {
        for (Integer i = 0;  i < mc->mTypeNumber;  i++) {
            como::MetaType* mt = reinterpret_cast<como::MetaType*>(
                                            InTheBlock(block, types[i]));
            if (nullptr == mt) {
                continue;
            }
            if (TypeKind::Array == mt->mKind) {
                slots.push_back({&mt->mIndex, mc->mTypeNumber, false});
            }
            else if (TypeKind::Enum == mt->mKind) {
                slots.push_back({&mt->mIndex, mc->mEnumerationNumber, false});
            }
            else if (TypeKind::Interface == mt->mKind) {
                slots.push_back({&mt->mIndex, mc->mInterfaceNumber, false});
            }
        }
    }

    como::MetaInterface** intfs = reinterpret_cast<como::MetaInterface**>(
                                        InTheBlock(block, mc->mInterfaces));
    if ((nullptr != intfs) && ((kind < 0) || (1 == kind))) {
        for (Integer i = 0;  i < mc->mInterfaceNumber;  i++) {
            como::MetaInterface* mi = reinterpret_cast<como::MetaInterface*>(
                                            InTheBlock(block, intfs[i]));
            if (nullptr == mi) {
                continue;
            }
            slots.push_back({&mi->mBaseInterfaceIndex, mc->mInterfaceNumber,
                                                                    true});
            slots.push_back({&mi->mOuterInterfaceIndex, mc->mInterfaceNumber,
                                                                    true});
        }
    }

    como::MetaCoclass** klasses = reinterpret_cast<como::MetaCoclass**>(
                                        InTheBlock(block, mc->mCoclasses));
    if ((nullptr != klasses) && ((kind < 0) || (2 == kind))) {
        for (Integer i = 0;  i < mc->mCoclassNumber;  i++) {
            como::MetaCoclass* mk = reinterpret_cast<como::MetaCoclass*>(
                                            InTheBlock(block, klasses[i]));
            if (nullptr == mk) {
                continue;
            }
            int* indexes = reinterpret_cast<int*>(
                                    InTheBlock(block, mk->mInterfaceIndexes));
            if (nullptr == indexes) {
                continue;
            }
            for (Integer j = 0;  j < mk->mInterfaceNumber;  j++) {
                slots.push_back({&indexes[j], mc->mInterfaceNumber, false});
            }
        }
    }

    if ((nullptr != intfs) && ((kind < 0) || (3 == kind))) {
        for (Integer i = 0;  i < mc->mInterfaceNumber;  i++) {
            como::MetaInterface* mi = reinterpret_cast<como::MetaInterface*>(
                                            InTheBlock(block, intfs[i]));
            if (nullptr == mi) {
                continue;
            }
            como::MetaMethod** methods = reinterpret_cast<como::MetaMethod**>(
                                        InTheBlock(block, mi->mMethods));
            if (nullptr == methods) {
                continue;
            }
            for (Integer m = 0;  m < mi->mMethodNumber;  m++) {
                como::MetaMethod* mm = reinterpret_cast<como::MetaMethod*>(
                                        InTheBlock(block, methods[m]));
                if (nullptr == mm) {
                    continue;
                }
                como::MetaParameter** params =
                        reinterpret_cast<como::MetaParameter**>(
                                        InTheBlock(block, mm->mParameters));
                if (nullptr == params) {
                    continue;
                }
                for (Integer p = 0;  p < mm->mParameterNumber;  p++) {
                    como::MetaParameter* mp =
                        reinterpret_cast<como::MetaParameter*>(
                                        InTheBlock(block, params[p]));
                    if (nullptr == mp) {
                        continue;
                    }
                    slots.push_back({&mp->mTypeIndex, mc->mTypeNumber, true});
                }

                // What the method returns is a number of a type in the same
                // way, and -1 is a method that returns an ECode.
                slots.push_back({&mm->mReturnTypeIndex, mc->mTypeNumber,
                                                                    true});
            }
        }
    }
}

static Integer SetEveryConstantTypeIndex(
    /* [in, out] */ Array<Byte>& bytes,
    /* [in] */ Integer value,
    /* [in] */ Boolean leaveTheFirstOneWhole = false)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);
    como::MetaConstant** consts = reinterpret_cast<como::MetaConstant**>(
                                        InTheBlock(block, mc->mConstants));
    if (nullptr == consts) {
        return 0;
    }

    Integer changed = 0;
    for (Integer i = (leaveTheFirstOneWhole ? 1 : 0);
                                    i < mc->mConstantNumber;  i++) {
        como::MetaConstant* mk = reinterpret_cast<como::MetaConstant*>(
                                            InTheBlock(block, consts[i]));
        if (nullptr == mk) {
            continue;
        }
        mk->mTypeIndex = value;
        changed++;
    }
    return changed;
}

TEST(MetaFromBytes, AConstantWhoseTypeIsNotOneOfTheTypes)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    ASSERT_GT(SetEveryConstantTypeIndex(bytes, 0x7FFFFFFF), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

/**
 * A type index of -1 is what a constant whose type is not in this component's
 * type table says - it is what the serializer itself writes for one, and it is
 * what a parameter and a method are asked about under the same name. It is the
 * number of no type at all, and the type before the first one is not there to
 * be asked about either.
 */
TEST(MetaFromBytes, AConstantThatSaysItsTypeIsNobodyS)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    ASSERT_GT(SetEveryConstantTypeIndex(bytes, -1), 0);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR,
                CoGetComponentMetadataFromBytes(bytes, nullptr, component));
    ASSERT_TRUE(nullptr != component);

    Integer number = 0;
    ASSERT_EQ(NOERROR, component->GetConstantNumber(number));
    ASSERT_GT(number, 0);

    /**
     * A constant like that has no type and so no value, and the list of them
     * is not answered: what it would be answered with otherwise is whatever
     * the metadata holds just before the first of the types, which is what the
     * index -1 names when it is taken for the number of one.
     */
    Array<IMetaConstant*> consts(number);
    EXPECT_TRUE(FAILED(component->GetAllConstants(consts)));
}

TEST(MetaFromBytes, ACoclassThatSaysItImplementsNoInterfaceAtAll)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    // The last of the interfaces a coclass implements is the interface of
    // its class object, and it is asked for by taking the last of them: a
    // coclass that says it implements none has no last one to take.
    ASSERT_GT(SetEveryCoclassInterfaceNumber(bytes, 0), 0);

    Long asked = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, LoadAndAsk(bytes, asked));
}

/**
 * How many methods an interface is answered for: the ones it declares itself,
 * and the ones the interface it is built on is answered for. It is the number
 * a coclass counts its own methods from.
 */
static Integer MethodNumberOfTheInterface(
    /* [in] */ Array<Byte>& bytes,
    /* [in] */ Integer index)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);
    como::MetaInterface** intfs = reinterpret_cast<como::MetaInterface**>(
                                        InTheBlock(block, mc->mInterfaces));
    if (nullptr == intfs) {
        return -1;
    }

    Integer number = 0;
    // The chain ends at an interface that is built on nothing: a chain that
    // comes back to where it started is not what this is looking for, and it
    // is asked about in another case.
    for (Integer i = index, step = 0;
                (i >= 0) && (i < mc->mInterfaceNumber) &&
                                (step <= mc->mInterfaceNumber);  step++) {
        como::MetaInterface* mi = reinterpret_cast<como::MetaInterface*>(
                                            InTheBlock(block, intfs[i]));
        if (nullptr == mi) {
            break;
        }
        number += mi->mMethodNumber;
        i = mi->mBaseInterfaceIndex;
    }
    return number;
}

/**
 * The four methods every interface is built on - AddRef, Release, Probe,
 * GetInterfaceID - are counted in before the ones an interface declares, so
 * an interface that is answered for fewer than four of them is counted as
 * giving back a place it does not give back.
 */
static Integer AnInterfaceThatIsAnsweredForFewerThanFourMethods(
    /* [in] */ Array<Byte>& bytes)
{
    Byte* block = bytes.GetPayload();
    como::MetaComponent* mc = reinterpret_cast<como::MetaComponent*>(block);

    for (Integer i = 0;  i < mc->mInterfaceNumber;  i++) {
        Integer number = MethodNumberOfTheInterface(bytes, i);
        if ((number >= 0) && (number < 4)) {
            return i;
        }
    }
    return -1;
}

/**
 * A coclass that says it implements an interface that is answered for fewer
 * methods than the four every interface is built on. That is in range - it is
 * one of the interfaces of this component - and the metadata is taken in, so
 * what it is about is the walk that comes after: the number of methods is
 * counted from what each interface answers, and counting an interface that
 * answers fewer than four makes the number come out smaller than the number of
 * places the methods are put in.
 *
 * What used to happen then is that the walk went on past the end of the list
 * it had counted, and asked a name of a place past the end, which holds
 * nothing.
 */
TEST(MetaFromBytes, ACoclassWhoseInterfaceIsAnsweredForFewerMethodsThanAreCountedIn)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    Integer intf = AnInterfaceThatIsAnsweredForFewerThanFourMethods(bytes);
    ASSERT_GE(intf, 0);

    ASSERT_GT(SetEveryCoclassInterfaceIndex(bytes, intf), 0);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR,
                CoGetComponentMetadataFromBytes(bytes, nullptr, component));
    ASSERT_TRUE(nullptr != component);

    Integer klassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(klassNumber));
    ASSERT_GT(klassNumber, 0);

    Array<IMetaCoclass*> klasses(klassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(klasses));

    Long refused = 0;
    Long asked = 0;
    for (Integer i = 0;  i < klassNumber;  i++) {
        IMetaCoclass* mk = klasses[i];
        if (nullptr == mk) {
            continue;
        }

        Integer number = 0;
        ECode ec = mk->GetMethodNumber(number);
        if (FAILED(ec)) {
            refused++;
            continue;
        }

        Array<IMetaMethod*> methods(number);
        ec = mk->GetAllMethods(methods);
        if (FAILED(ec)) {
            refused++;
            continue;
        }
        asked += number;
    }

    // A list of methods that cannot be filled in is a list that is not
    // answered: it is not walked past its end.
    EXPECT_GT(refused, 0);
    printf("[fewer-than-four] interface %d: %lld refused, %lld asked\n",
                                                    intf, refused, asked);
}

TEST(MetaFromBytes, NumbersChangedAtRandomAreEitherRefusedOrAnswered)
{
    Array<Byte> whole = TheMetadataOfLibcore();
    ASSERT_FALSE(whole.IsEmpty());

    std::vector<IndexSlot> slots;

    // The seed is fixed so that the suite asks the same questions every time;
    // METAFUZZ_SEED lets a hunt ask others without changing what the suite
    // does.
    unsigned long long seed = 0x2545F4914F6CDD1DULL;
    const char* seedAsked = getenv("METAFUZZ_SEED");
    if (nullptr != seedAsked) {
        seed = strtoull(seedAsked, nullptr, 0);
    }
    const unsigned long long step = 6364136223846793005ULL;
    Long loaded = 0;
    Long refused = 0;
    Long asked = 0;

    for (Integer round = 0;  round < 200;  round++) {
        // A copy of its own: an Array that is given another one shares what
        // the other one holds, and every round has to start from the
        // metadata as it is, not from what the rounds before it made of it.
        Array<Byte> bytes = Array<Byte>::Allocate(whole.GetLength());
        ASSERT_FALSE(bytes.IsNull());
        memcpy(bytes.GetPayload(), whole.GetPayload(), whole.GetLength());

        // The numbers are where they are in this copy of the block: the ones
        // in the copy it was made from are not the ones being changed here.
        slots.clear();
        CollectIndexSlots(bytes, slots);
        ASSERT_FALSE(slots.empty());

        // Two of those numbers changed: some of them to something that is
        // there, so that the metadata is taken in and walked, and some of
        // them to something that is not.
        for (Integer n = 0;  n < 2;  n++) {
            seed = seed * step + 1442695040888963407ULL;
            IndexSlot& slot = slots[(seed >> 33) % slots.size()];

            seed = seed * step + 1442695040888963407ULL;
            Boolean inRange = (0 != ((seed >> 32) & 1));
            if (inRange) {
                *slot.where = (Integer)((seed >> 33) %
                                    (unsigned long long)slot.number);
            }
            else {
                *slot.where = ((seed >> 33) & 1) ? 0x7FFFFFFF : -2;
            }
        }

        Long askedHere = 0;
        if (NOERROR == LoadAndAsk(bytes, askedHere)) {
            loaded++;
            asked += askedHere;
        }
        else {
            refused++;
        }
    }

    printf("[metafuzz] %zu index slots, seed 0x%llX: %lld loaded, %lld"
           " refused, %lld things asked\n", slots.size(), seed, loaded,
                                                            refused, asked);

    // Both ways have to have been taken: a run in which nothing was ever
    // taken in has not walked anything, and a run in which everything was
    // taken in has not asked anything of a number that names nothing.
    EXPECT_GT(refused, 0);
    EXPECT_GT(loaded, 0);
    EXPECT_GT(asked, 0);
}

} // namespace

namespace {

/**
 * Two ways of asking have to agree: what is found under a name has to be the
 * thing found under the id that name was read from, and what is found under
 * an id has to be the thing found under its name. Asking by one's name and
 * by one's number are two different maps walked by two different pieces of
 * code, so a thing standing in one of them and not the other is a thing that
 * can be asked for and not found.
 */

static bool SameUuid(
    const UUID& a,
    const UUID& b)
{
    return a == b;
}

static ECode LoadTheComponent(
    AutoPtr<IMetaComponent>& comp)
{
    return CoGetComponentMetadataWithPath(String("libcore.so"), nullptr, comp);
}

TEST(MetaQuery, WhatIsFoundByNameIsTheThingFoundById)
{
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, LoadTheComponent(comp));
    ASSERT_TRUE(nullptr != comp);

    Integer klassNumber = 0;
    ASSERT_EQ(NOERROR, comp->GetCoclassNumber(klassNumber));
    ASSERT_GT(klassNumber, 0);

    Array<IMetaCoclass*> klasses(klassNumber);
    ASSERT_EQ(NOERROR, comp->GetAllCoclasses(klasses));

    Long byName = 0, byId = 0, disagree = 0, missed = 0;

    for (Integer i = 0;  i < klassNumber;  i++) {
        IMetaCoclass* k = klasses[i];
        if (nullptr == k) {
            continue;
        }

        String ns, nm;
        (void)k->GetNamespace(ns);
        (void)k->GetName(nm);
        String fullName = (0 == ns.GetLength()) ? nm :
                        String::Format("%s::%s", ns.string(), nm.string());
        if (0 == fullName.GetLength()) {
            continue;
        }

        CoclassID cid;
        ASSERT_EQ(NOERROR, k->GetCoclassID(cid));

        AutoPtr<IMetaCoclass> gotByName, gotById;
        ECode ec1 = comp->GetCoclass(fullName, gotByName);
        ECode ec2 = comp->GetCoclass(cid, gotById);

        bool found1 = (NOERROR == ec1) && (nullptr != gotByName);
        bool found2 = (NOERROR == ec2) && (nullptr != gotById);

        if (found1 != found2) {
            missed++;
            continue;
        }
        if (! found1) {
            continue;
        }

        byName++;
        byId++;

        CoclassID c1, c2;
        (void)gotByName->GetCoclassID(c1);
        (void)gotById->GetCoclassID(c2);
        if (! SameUuid(c1.mCid->mUuid, c2.mCid->mUuid)) {
            disagree++;
        }
    }

    printf("[metaquery] %lld coclasses: %lld by name, %lld by id, %lld"
           " disagreeing, %lld in one map only\n", (Long)klassNumber,
                        byName, byId, disagree, missed);

    EXPECT_GT(byName, 0);
    EXPECT_EQ(byName, byId);
    EXPECT_EQ(0, disagree);
    EXPECT_EQ(0, missed);
}

/**
 * What an interface says it declares is a number read out of the metadata,
 * and the methods handed back for it are taken from the end of a list whose
 * length is a different number. The two have to agree - what is declared
 * cannot be more than there is - and what is handed back has to stay inside
 * the array the caller gave: a slot the caller did not ask about has to come
 * back the way it was given.
 */
TEST(MetaDeclared, WhatAnInterfaceSaysItDeclaresIsDeclaredInIt)
{
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, LoadTheComponent(comp));
    ASSERT_TRUE(nullptr != comp);

    Integer intfNumber = 0;
    ASSERT_EQ(NOERROR, comp->GetInterfaceNumber(intfNumber));
    ASSERT_GT(intfNumber, 0);

    Array<IMetaInterface*> intfs(intfNumber);
    ASSERT_EQ(NOERROR, comp->GetAllInterfaces(intfs));

    Long asked = 0, tooManyDeclared = 0, emptySlots = 0, writtenPast = 0;
    Long shortArray = 0, longArray = 0;

    for (Integer i = 0;  i < intfNumber;  i++) {
        IMetaInterface* mi = intfs[i];
        if (nullptr == mi) {
            continue;
        }

        Integer declared = 0, all = 0;
        (void)mi->GetDeclaredMethodNumber(declared);
        (void)mi->GetMethodNumber(all);
        asked++;

        if (declared > all) {
            tooManyDeclared++;
            continue;
        }
        if (declared <= 0) {
            continue;
        }

        Array<IMetaMethod*> dm(declared);
        if (FAILED(mi->GetDeclaredMethods(dm))) {
            continue;
        }
        for (Integer m = 0;  m < declared;  m++) {
            if (nullptr == dm[m]) {
                emptySlots++;
            }
        }

        // An array shorter than what is declared: only that many are filled.
        if (declared > 1) {
            Array<IMetaMethod*> small(declared - 1);
            if (NOERROR == mi->GetDeclaredMethods(small)) {
                shortArray++;
            }
        }

        // An array longer than what is declared: the slots beyond it are the
        // caller's and have to come back as they were given.
        Array<IMetaMethod*> big(declared + 3);
        for (Integer m = 0;  m < declared + 3;  m++) {
            big.Set(m, nullptr);
        }
        if (NOERROR == mi->GetDeclaredMethods(big)) {
            longArray++;
            for (Integer m = declared;  m < declared + 3;  m++) {
                if (nullptr != big[m]) {
                    writtenPast++;
                }
            }
        }
    }

    printf("[metadeclared] %lld interfaces asked: %lld say they declare more"
           " than they have, %lld empty slots, %lld slots written past what"
           " was asked for\n", asked, tooManyDeclared, emptySlots,
                                                        writtenPast);

    EXPECT_GT(asked, 0);
    EXPECT_GT(longArray, 0);
    EXPECT_EQ(0, tooManyDeclared);
    EXPECT_EQ(0, emptySlots);
    EXPECT_EQ(0, writtenPast);
}

/**
 * An index is asked for by number, and most numbers are not the number of
 * anything: less than nothing, one past the end, and the two ends of what an
 * Integer can hold. Each of them has to be answered by a refusal - not by a
 * read of a slot that is not there, and not with something left behind in
 * what the caller handed in.
 */
TEST(MetaEdge, NumbersThatAreNotAnIndexOfAnything)
{
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, LoadTheComponent(comp));
    ASSERT_TRUE(nullptr != comp);

    Integer intfNumber = 0;
    ASSERT_EQ(NOERROR, comp->GetInterfaceNumber(intfNumber));
    Array<IMetaInterface*> intfs(intfNumber);
    ASSERT_EQ(NOERROR, comp->GetAllInterfaces(intfs));

    Integer walked = 0, answered = 0, answeredForNothing = 0;
    Integer minNumber = INT_MAX, maxNumber = 0;

    for (Integer i = 0;  i < intfNumber && walked < 40;  i++) {
        IMetaInterface* mi = intfs[i];
        if (nullptr == mi) {
            continue;
        }
        Integer methodNumber = 0;
        (void)mi->GetMethodNumber(methodNumber);
        if (methodNumber <= 0) {
            continue;
        }
        walked++;
        if (methodNumber < minNumber) minNumber = methodNumber;
        if (methodNumber > maxNumber) maxNumber = methodNumber;

        const Integer indices[] = { 0, methodNumber - 1, INT_MIN, -2, -1,
                                    methodNumber, methodNumber + 1, INT_MAX };
        for (size_t k = 0;  k < sizeof(indices)/sizeof(indices[0]);  k++) {
            AutoPtr<IMetaMethod> mm;
            ECode ec = mi->GetMethod(indices[k], mm);
            if (NOERROR == ec) {
                if ((indices[k] >= 0) && (indices[k] < methodNumber)) {
                    answered++;
                    EXPECT_TRUE(nullptr != mm);
                }
                else {
                    answeredForNothing++;
                }
            }
            else {
                EXPECT_TRUE(nullptr == mm) << "index " << (long)indices[k];
            }
        }

        /**
         * A name that is no name, and a name longer than any name. Neither
         * is the name of a method, so neither may come back with one. What
         * is asked of them is not a code - a name nobody answers to is
         * answered by nothing handed back, which is what "not found" is in
         * this house - but it is not answered by a method standing at some
         * slot that happens to be read for it.
         */
        AutoPtr<IMetaMethod> mm;
        (void)mi->GetMethod(String(""), String(""), mm);
        EXPECT_TRUE(nullptr == mm);

        std::string hugeName(65536, 'x');
        AutoPtr<IMetaMethod> mm2;
        (void)mi->GetMethod(String(hugeName.c_str()),
                                        String(hugeName.c_str()), mm2);
        EXPECT_TRUE(nullptr == mm2);
    }

    printf("[metaedge] %d interfaces walked, %lld to %lld methods each: %lld"
           " indices answered, %lld answered for an index nothing stands"
           " at\n", walked, (Long)minNumber, (Long)maxNumber,
                                (Long)answered, (Long)answeredForNothing);

    EXPECT_GT(walked, 0);
    EXPECT_GT(answered, 0);
    EXPECT_EQ(0, answeredForNothing);
}


namespace {

/**
 * The same story told in a different order has to end the same way.
 *
 * What is being asked for is the whole component - every method of every
 * interface, with what each of them takes - and it is asked for eight times
 * over, by eight callers walking the interfaces in eight different orders,
 * all at once. The metadata is one thing shared by all of them, and most of
 * what they are answered by is built the first time anybody asks for it, so
 * the order they come in decides who does the building and who comes in
 * behind it.
 *
 * Two things have to hold. The answer each of them gets has to be the same
 * answer - the same methods, the same signatures, the same parameters, in
 * whatever order they were asked - and nobody may be answered by less than
 * the one caller who walked it alone was answered by: a refusal that only
 * happens when somebody else is asking at the same time is a half-built
 * thing being handed out.
 */

struct MethodWalk {
    std::vector<std::string>    lines;
    std::vector<Integer>        order;
    Long                        refused = 0;
};

static void DescribeMethod(
    IMetaMethod* mm,
    std::string& out)
{
    String name, sig;
    (void)mm->GetName(name);
    (void)mm->GetSignature(sig);

    Integer paramNumber = 0;
    (void)mm->GetParameterNumber(paramNumber);

    char buf[320];
    snprintf(buf, sizeof(buf), "%s(%s)#%lld",
                    name.string(), sig.string(), (long long)paramNumber);
    out += buf;

    for (Integer p = 0;  p < paramNumber;  p++) {
        AutoPtr<IMetaParameter> param;
        if ((NOERROR != mm->GetParameter(p, param)) || (nullptr == param)) {
            out += "|nothing";
            continue;
        }

        IOAttribute ioAttr = IOAttribute::UNKNOWN;
        (void)param->GetIOAttribute(ioAttr);
        AutoPtr<IMetaType> type;
        (void)param->GetType(type);
        TypeKind kind = TypeKind::Unknown;
        if (nullptr != type) {
            (void)type->GetTypeKind(kind);
        }
        snprintf(buf, sizeof(buf), "|%lld/%d", (long long)ioAttr, (int)kind);
        out += buf;
    }
}

static void WalkTheComponent(
    IMetaComponent* comp,
    MethodWalk& out)
{
    Integer intfNumber = (Integer)out.order.size();

    Array<IMetaInterface*> intfs(intfNumber);
    if (FAILED(comp->GetAllInterfaces(intfs))) {
        out.refused++;
        return;
    }

    for (size_t k = 0;  k < out.order.size();  k++) {
        IMetaInterface* mi = intfs[out.order[k]];
        if (nullptr == mi) {
            out.refused++;
            continue;
        }

        Integer methodNumber = 0;
        if (FAILED(mi->GetMethodNumber(methodNumber)) || (methodNumber <= 0)) {
            continue;
        }

        Array<IMetaMethod*> methods(methodNumber);
        if (FAILED(mi->GetAllMethods(methods))) {
            out.refused++;
            continue;
        }

        String iname;
        (void)mi->GetName(iname);

        for (Integer m = 0;  m < methodNumber;  m++) {
            IMetaMethod* mm = methods[m];
            if (nullptr == mm) {
                out.refused++;
                continue;
            }
            std::string line = std::string(iname.string()) + ":";
            DescribeMethod(mm, line);
            out.lines.push_back(line);
        }
    }
}

static void ShuffleOrder(
    std::vector<Integer>& v,
    unsigned seed)
{
    unsigned s = seed + 1;
    for (size_t i = v.size();  i > 1;  i--) {
        s = s * 1103515245u + 12345u;
        size_t j = (s >> 16) % i;
        Integer t = v[i - 1];
        v[i - 1] = v[j];
        v[j] = t;
    }
}

TEST(MetaSequence, AStoryToldInManyOrdersEndsTheSameWay)
{
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, LoadTheComponent(comp));
    ASSERT_TRUE(nullptr != comp);

    Integer intfNumber = 0;
    ASSERT_EQ(NOERROR, comp->GetInterfaceNumber(intfNumber));
    ASSERT_GT(intfNumber, 0);

    // Alone first: what one caller walking it by itself is answered by is
    // what everybody else has to be answered by too.
    MethodWalk base;
    for (Integer i = 0;  i < intfNumber;  i++) {
        base.order.push_back(i);
    }
    WalkTheComponent(comp, base);
    ASSERT_FALSE(base.lines.empty());
    std::sort(base.lines.begin(), base.lines.end());

    const int CALLERS = 8;

    std::vector<MethodWalk> walks(CALLERS);
    std::vector<std::thread> callers;

    for (int t = 0;  t < CALLERS;  t++) {
        for (Integer i = 0;  i < intfNumber;  i++) {
            walks[t].order.push_back(i);
        }
        ShuffleOrder(walks[t].order, (unsigned)(t * 7919 + 13));
    }

    for (int t = 0;  t < CALLERS;  t++) {
        callers.push_back(std::thread([&comp, &walks, t]() {
            WalkTheComponent(comp, walks[t]);
        }));
    }
    for (size_t i = 0;  i < callers.size();  i++) {
        callers[i].join();
    }

    Long differ = 0, moreRefused = 0, fewerLines = 0;

    for (int t = 0;  t < CALLERS;  t++) {
        std::sort(walks[t].lines.begin(), walks[t].lines.end());

        if (walks[t].lines != base.lines) {
            differ++;
        }
        if (walks[t].refused > base.refused) {
            moreRefused++;
        }
        if ((Long)walks[t].lines.size() < (Long)base.lines.size()) {
            fewerLines++;
        }
    }

    printf("[metasequence] %lld interfaces, %zu methods described alone and"
           " by %d callers at once: %lld answered differently, %lld refused"
           " more, %lld came away with less\n", (Long)intfNumber,
                    base.lines.size(), CALLERS, differ, moreRefused,
                                                            fewerLines);

    EXPECT_EQ(0, differ);
    EXPECT_EQ(0, moreRefused);
    EXPECT_EQ(0, fewerLines);
}

/**
 * What a coclass says its component is, after the component has been let go
 * of. A coclass holds its component by a plain pointer - CMetaCoclass::mOwner
 * - and hands it back with a reference added to it: GetComponent answers
 * "comp = mOwner". A component made out of bytes is not one the class loader
 * keeps: when the caller lets go of it, nobody else is holding it, and the
 * pointer the coclass still has stands in memory that has been given back.
 *
 * What is answered has to be either a component that is still here or nothing
 * at all - never a pointer to one that is gone, and never a component that can
 * no longer say what it used to say.
 */
TEST(MetaOwner, WhatACoclassSaysItsComponentIsAfterItHasBeenLetGoOf)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataFromBytes(bytes, nullptr, comp));
    ASSERT_TRUE(nullptr != comp);

    Integer klassNumber = 0;
    ASSERT_EQ(NOERROR, comp->GetCoclassNumber(klassNumber));
    ASSERT_GT(klassNumber, 0);

    Array<IMetaCoclass*> klasses(klassNumber);
    ASSERT_EQ(NOERROR, comp->GetAllCoclasses(klasses));
    ASSERT_TRUE(nullptr != klasses[0]);

    /**
     * A reference of our own is what keeps the coclass here: the component
     * lets go of its coclasses when it goes, so without this the question
     * would be asked of a coclass that is gone as well - and that is a
     * different story from the one being told here.
     */
    AutoPtr<IMetaCoclass> held = klasses[0];

    /**
     * While the component is still here, what a coclass says its component is
     * has to be that component - a whole one, able to say what it says. This
     * is asked of the component that is still held, before any of it is let go
     * of, and it is what keeps the answer below from being nothing by accident.
     */
    AutoPtr<IMetaComponent> whileHere;
    ECode ecHere = klasses[0]->GetComponent(whileHere);
    Integer hereNumber = -1;
    ECode ecHere2 = (nullptr != whileHere) ?
                        whileHere->GetCoclassNumber(hereNumber) : NOERROR;
    EXPECT_EQ(NOERROR, ecHere);
    EXPECT_TRUE(nullptr != whileHere);
    EXPECT_EQ(NOERROR, ecHere2);
    EXPECT_EQ(klassNumber, hereNumber);

    /**
     * The question above was answered with a reference of its own, and while
     * that is held the component is still here - so it is let go of before the
     * component is, or nothing below would be asked of anything at all.
     */
    whileHere = nullptr;

    comp = nullptr;

    AutoPtr<IMetaComponent> back;
    ECode ec = held->GetComponent(back);

    Integer again = -1;
    ECode ec2 = (nullptr != back) ? back->GetCoclassNumber(again) : NOERROR;

    printf("[metaowner] while it was here a coclass said %lld coclass(es);"
           " after it was let go of it answered 0x%X, component %s, and says"
           " %lld\n", (Long)hereNumber, ec,
           (nullptr != back) ? "still named" : "nothing", (Long)again);

    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(NOERROR, ec2);

    /**
     * Nothing is a good answer - the component is gone, and a pointer to it is
     * not - but what is answered cannot be a component that is no longer here:
     * a number read out of memory that has been given back is not an answer,
     * and asking it is what a pointer to a gone one is caught by.
     */
    if (nullptr != back) {
        EXPECT_EQ(klassNumber, again);
    }
}

/**
 * The same question asked of every kind of metadata that points back at what
 * holds it: an interface at the component, a method at its interface, a
 * parameter at its method, an enumerator at its enumeration. Not one of those
 * pointers is a reference, so not one of them keeps what it points at here,
 * and each of them is handed out - with a reference added to it - by
 * GetComponent(), GetInterface(), GetMethod() and GetEnumeration().
 *
 * Here the whole component is let go of at once, so everything in it is a
 * candidate for being gone: what each of them says its owner is has to be
 * something that is still here - able to answer a question of its own - or
 * nothing at all. Asking it that question is what one that is gone is caught
 * by.
 */
TEST(MetaOwner, WhatEachKindOfItSaysItsOwnerIsAfterTheComponentIsLetGoOf)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataFromBytes(bytes, nullptr, comp));
    ASSERT_TRUE(nullptr != comp);

    AutoPtr<IMetaInterface> intf;
    AutoPtr<IMetaMethod> method;
    AutoPtr<IMetaParameter> param;

    Integer intfNumber = 0;
    ASSERT_EQ(NOERROR, comp->GetInterfaceNumber(intfNumber));
    ASSERT_GT(intfNumber, 0);

    Array<IMetaInterface*> intfs(intfNumber);
    ASSERT_EQ(NOERROR, comp->GetAllInterfaces(intfs));

    for (Integer i = 0;  (i < intfNumber) && (nullptr == param);  i++) {
        if (nullptr == intfs[i]) {
            continue;
        }
        if (nullptr == intf) {
            intf = intfs[i];
        }

        Integer methodNumber = 0;
        if (FAILED(intfs[i]->GetMethodNumber(methodNumber)) ||
                                                    (methodNumber <= 0)) {
            continue;
        }

        Array<IMetaMethod*> methods(methodNumber);
        if (FAILED(intfs[i]->GetAllMethods(methods))) {
            continue;
        }

        for (Integer m = 0;  (m < methodNumber) && (nullptr == param);  m++) {
            if (nullptr == methods[m]) {
                continue;
            }
            if (nullptr == method) {
                method = methods[m];
            }

            Integer paramNumber = 0;
            if (FAILED(methods[m]->GetParameterNumber(paramNumber)) ||
                                                    (paramNumber <= 0)) {
                continue;
            }

            Array<IMetaParameter*> params(paramNumber);
            if (FAILED(methods[m]->GetAllParameters(params))) {
                continue;
            }
            for (Integer p = 0;  p < paramNumber;  p++) {
                if (nullptr != params[p]) {
                    param = params[p];
                    break;
                }
            }
        }
    }

    AutoPtr<IMetaEnumeration> enumr;
    AutoPtr<IMetaEnumerator> enumtor;

    Integer enumNumber = 0;
    if (SUCCEEDED(comp->GetEnumerationNumber(enumNumber)) && (enumNumber > 0)) {
        Array<IMetaEnumeration*> enums(enumNumber);
        if (SUCCEEDED(comp->GetAllEnumerations(enums))) {
            for (Integer i = 0;  (i < enumNumber) && (nullptr == enumtor);
                                                                    i++) {
                if (nullptr == enums[i]) {
                    continue;
                }
                if (nullptr == enumr) {
                    enumr = enums[i];
                }

                Integer torNumber = 0;
                if (FAILED(enums[i]->GetEnumeratorNumber(torNumber)) ||
                                                        (torNumber <= 0)) {
                    continue;
                }

                Array<IMetaEnumerator*> tors(torNumber);
                if (FAILED(enums[i]->GetAllEnumerators(tors))) {
                    continue;
                }
                for (Integer t = 0;  t < torNumber;  t++) {
                    if (nullptr != tors[t]) {
                        enumtor = tors[t];
                        break;
                    }
                }
            }
        }
    }

    ASSERT_TRUE(nullptr != intf);
    ASSERT_TRUE(nullptr != method);
    ASSERT_TRUE(nullptr != param);

    printf("[metaowner] held an interface, a method and a parameter, and %s\n",
           (nullptr != enumtor) ? "an enumeration with an enumerator" :
                                        "no enumeration that has one");

    comp = nullptr;

    Long componentSays = -1, intfSays = -1, methodSays = -1;
    Long enumSays = -1, enumtorSays = -1;

    AutoPtr<IMetaComponent> intfsComponent;
    EXPECT_EQ(NOERROR, intf->GetComponent(intfsComponent));
    if (nullptr != intfsComponent) {
        Integer n = 0;
        EXPECT_EQ(NOERROR, intfsComponent->GetCoclassNumber(n));
        componentSays = n;
    }

    AutoPtr<IMetaInterface> methodsInterface;
    EXPECT_EQ(NOERROR, method->GetInterface(methodsInterface));
    if (nullptr != methodsInterface) {
        Integer n = 0;
        EXPECT_EQ(NOERROR, methodsInterface->GetMethodNumber(n));
        intfSays = n;
    }

    AutoPtr<IMetaMethod> paramsMethod;
    EXPECT_EQ(NOERROR, param->GetMethod(paramsMethod));
    if (nullptr != paramsMethod) {
        Integer n = 0;
        EXPECT_EQ(NOERROR, paramsMethod->GetParameterNumber(n));
        methodSays = n;
    }

    if (nullptr != enumr) {
        AutoPtr<IMetaComponent> enumsComponent;
        EXPECT_EQ(NOERROR, enumr->GetComponent(enumsComponent));
        if (nullptr != enumsComponent) {
            Integer n = 0;
            EXPECT_EQ(NOERROR, enumsComponent->GetCoclassNumber(n));
            enumSays = n;
        }
    }

    if (nullptr != enumtor) {
        AutoPtr<IMetaEnumeration> enumtorsEnumeration;
        EXPECT_EQ(NOERROR, enumtor->GetEnumeration(enumtorsEnumeration));
        if (nullptr != enumtorsEnumeration) {
            Integer n = 0;
            EXPECT_EQ(NOERROR, enumtorsEnumeration->GetEnumeratorNumber(n));
            enumtorSays = n;
        }
    }

    printf("[metaowner] what each says its owner is: component %lld, interface"
           " %lld, method %lld, enumeration %lld, enumerator %lld\n",
           componentSays, intfSays, methodSays, enumSays, enumtorSays);
}

/**
 * A component made out of bytes was never loaded by anything: there is no
 * loader behind it. Being told to unload itself, it has to say so - it must
 * not call a loader it does not have.
 */
TEST(MetaOwner, WhatIsAnsweredWhenAComponentMadeOfBytesIsToldToUnload)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataFromBytes(bytes, nullptr, comp));
    ASSERT_TRUE(nullptr != comp);

    ECode ec = comp->Unload();

    printf("[metaowner] a component made of bytes was told to unload and"
           " answered 0x%X\n", ec);

    EXPECT_TRUE(FAILED(ec));
}

/*
 * CMetaConstructor::Invoke / InvokeDsa / InvokeVm went straight to
 * InvokeImpl(), which begins with `thisObject->Probe(...)` and then reads the
 * argument list - and InvokeDsa indexed ComoConfig::cpuInvokeDsa (an array of
 * MAX_DSA_IN_ONE_SYSTEM entries) with whatever number it was given.  The three
 * CMetaMethod variants all ask these questions before they start; the three
 * CMetaConstructor variants asked none of them, so:
 *
 *   idxDsa = 9999  ->  UBSan "index 9999 out of bounds for type
 *                      '<unknown> *[2]'", then a jump to whatever 8 bytes
 *                      were read there;
 *   no thisObject  ->  member call on null pointer of type 'struct IInterface'
 *                      at CMetaConstructor.cpp:271;
 *   no argList     ->  member call on null pointer of type 'struct
 *                      CArgumentList' at CMetaConstructor.cpp:229.
 *
 * The object handed to a constructor as `thisObject` is the class object, so
 * it is expected to be there just as it is for a method.
 */
static void AConstructorOfLibcore(
    /* [out] */ AutoPtr<IMetaConstructor>& ctor,
    /* [out] */ IInterface*& object,
    /* [out] */ AutoPtr<IArgumentList>& argList)
{
    ctor = nullptr;
    object = nullptr;
    argList = nullptr;

    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, LoadTheComponent(comp));
    ASSERT_TRUE(nullptr != comp);

    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, comp->GetCoclass(String("como::core::CStringBuilder"),
                                                                      klass));
    ASSERT_TRUE(nullptr != klass);

    Integer ctorNumber = 0;
    ASSERT_EQ(NOERROR, klass->GetConstructorNumber(ctorNumber));
    ASSERT_TRUE(ctorNumber > 0);

    Array<IMetaConstructor*> ctors(ctorNumber);
    ASSERT_EQ(NOERROR, klass->GetAllConstructors(ctors));
    ASSERT_TRUE(nullptr != ctors[0]);
    ctor = ctors[0];

    ASSERT_EQ(NOERROR, klass->CreateObject(&object));
    ASSERT_TRUE(nullptr != object);

    ASSERT_EQ(NOERROR, ctor->CreateArgumentList(argList));
    ASSERT_TRUE(nullptr != argList);
}

TEST(MetaConstructorInvoke, WhatAnIndexThatNamesNoDsaIsAnswered)
{
    AutoPtr<IMetaConstructor> ctor;
    IInterface* object = nullptr;
    AutoPtr<IArgumentList> argList;
    ASSERT_NO_FATAL_FAILURE(AConstructorOfLibcore(ctor, object, argList));

    ECode ec = ctor->InvokeDsa(object, 9999, argList);

    printf("[ctorinvoke] an index of 9999 was answered 0x%X\n", ec);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(MetaConstructorInvoke, WhatIsAnsweredWhenThereIsNoObjectToConstructOn)
{
    AutoPtr<IMetaConstructor> ctor;
    IInterface* object = nullptr;
    AutoPtr<IArgumentList> argList;
    ASSERT_NO_FATAL_FAILURE(AConstructorOfLibcore(ctor, object, argList));

    ECode ec = ctor->InvokeDsa(nullptr, 0, argList);

    printf("[ctorinvoke] a missing object was answered 0x%X\n", ec);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(MetaConstructorInvoke, WhatIsAnsweredWhenThereIsNoListOfArguments)
{
    AutoPtr<IMetaConstructor> ctor;
    IInterface* object = nullptr;
    AutoPtr<IArgumentList> argList;
    ASSERT_NO_FATAL_FAILURE(AConstructorOfLibcore(ctor, object, argList));

    ECode ec = ctor->InvokeDsa(object, 0, nullptr);

    printf("[ctorinvoke] a missing list was answered 0x%X\n", ec);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

/*
 * Guard against the fix itself: an index that does name a DSA must still be
 * let through.  It gets as far as the Probe() in InvokeImpl and is turned down
 * there (a StringBuilder is not the class object of its own coclass), which is
 * a different answer from "your arguments are no good".
 */
TEST(MetaConstructorInvoke, AConstructorAskedWithAnIndexThatNamesADsaIsLetThrough)
{
    AutoPtr<IMetaConstructor> ctor;
    IInterface* object = nullptr;
    AutoPtr<IArgumentList> argList;
    ASSERT_NO_FATAL_FAILURE(AConstructorOfLibcore(ctor, object, argList));

    ECode ec = ctor->InvokeDsa(object, 0, argList);

    printf("[ctorinvoke] an index of 0 was answered 0x%X\n", ec);
    EXPECT_NE(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

/**
 * The four lists a component is asked for - its coclasses, its interfaces,
 * its enumerations, its constants - are each built once, the first time
 * somebody asks, and whether one of them has been built is asked BEFORE the
 * lock is taken.
 *
 * That question is answered by a flag another thread may be writing at that
 * very moment, and a plain Boolean has nothing to say about when a thread
 * that is answered "built" may see the list that was built: it can be
 * answered "built" and then read a list that is still being filled in, and
 * what it is given from such a list is nothing at all, which the caller is
 * told is a coclass. CMetaMethod, CMetaInterface, CMetaCoclass,
 * CMetaConstructor and CMetaEnumeration each hold that flag as a
 * std::atomic<bool> for exactly this reason; the four in CMetaComponent did
 * not.
 *
 * What is asked here is a component nothing has been asked of yet - built
 * from the bytes, so that it is a new one each time - by many threads at
 * once, so that "the first time" is happening while the others are asking.
 */
TEST(ReflectConcurrent, AComponentAskedForItsCoclassesAtOnceByManyThreads)
{
    Array<Byte> bytes = TheMetadataOfLibcore();
    ASSERT_FALSE(bytes.IsEmpty());

    const int THREADS = 8;
    const int ROUNDS = 12;
    Long notWhole = 0;

    for (int round = 0;  round < ROUNDS;  round++) {
        AutoPtr<IMetaComponent> component;
        ASSERT_EQ(NOERROR, CoGetComponentMetadataFromBytes(bytes, nullptr,
                                                          component));
        ASSERT_TRUE(nullptr != component);

        Integer klassNumber = 0;
        ASSERT_EQ(NOERROR, component->GetCoclassNumber(klassNumber));
        ASSERT_TRUE(klassNumber > 0);

        std::atomic<int> arrived(0);
        std::atomic<int> empty(0);
        std::vector<std::thread> threads;

        for (int t = 0;  t < THREADS;  t++) {
            threads.push_back(std::thread([&component, klassNumber, THREADS,
                                            &arrived, &empty]() {
                (void)arrived.fetch_add(1);
                while (arrived.load() < THREADS) {
                    ;
                }

                Array<IMetaCoclass*> klasses(klassNumber);
                ECode ec = component->GetAllCoclasses(klasses);
                if (FAILED(ec)) {
                    (void)empty.fetch_add(1);
                    return;
                }
                for (Integer i = 0;  i < klasses.GetLength();  i++) {
                    if (nullptr == klasses[i]) {
                        (void)empty.fetch_add(1);
                        return;
                    }
                }
            }));
        }
        for (std::thread& th : threads) {
            th.join();
        }
        notWhole += empty.load();
    }

    EXPECT_EQ(0, notWhole) << "a thread was answered with the coclasses of the"
                           << " component and given one that is nothing";
}

} // namespace

} // namespace
