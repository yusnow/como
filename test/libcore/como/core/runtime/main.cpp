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

#include "como.core.CRuntime.h"
#include "como.core.CThread.h"
#include "como.core.ICharacter.h"
#include "como.core.IMath.h"
#include "como.core.IRuntime.h"
#include "como.core.IShort.h"
#include "como.core.IThread.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

/**
 * A coclass of the contract has no Constructor, it is created through
 * the factory the code generator emits for it. Exit() and Halt() are
 * part of the contract but they end the process, so no test calls them:
 * what is checked is that the metadata can describe them.
 */
static AutoPtr<IRuntime> NewRuntime()
{
    AutoPtr<IRuntime> runtime;
    ECode ec = CRuntime::New(IID_IRuntime, (IInterface**)&runtime);
    EXPECT_EQ(NOERROR, ec);
    return runtime;
}

/**
 * G-01: an interface constant has to be usable as a value a client can
 * bind to a reference. The code generator used to emit nothing but the
 * `static constexpr` declaration of the member, so the linker could not
 * find the definition of, say, ICharacter::MIN_RADIX and the client did
 * not link. Every binding below is such an use.
 */
TEST(RuntimeTest, TestInterfaceConstantsAreReferencable)
{
    const Integer& minRadix = ICharacter::MIN_RADIX;
    const Integer& maxCodePoint = ICharacter::MAX_CODE_POINT;
    const Char& maxHighSurrogate = ICharacter::MAX_HIGH_SURROGATE;
    const Byte& uppercaseLetter = ICharacter::UPPERCASE_LETTER;
    const Short& shortMax = IShort::MAX_VALUE;
    const Double& pi = IMath::PI;

    EXPECT_EQ(2, minRadix);
    EXPECT_EQ(0x10FFFF, maxCodePoint);
    EXPECT_EQ(0xDBFF, (Integer)maxHighSurrogate);
    EXPECT_EQ(1, (Integer)uppercaseLetter);
    EXPECT_EQ(32767, (Integer)shortMax);
    EXPECT_EQ(3.141592653589793, pi);

    // The address of a constant is one address in the whole program.
    EXPECT_TRUE(&ICharacter::MIN_RADIX == &minRadix);
    EXPECT_TRUE(&IMath::PI == &pi);
}

/**
 * java.lang.Runtime is a singleton: the objects a client holds are
 * handles, and what they share - the shutdown hooks - is what makes the
 * two of them the same runtime.
 */
TEST(RuntimeTest, TestRuntimeStateIsShared)
{
    AutoPtr<IRuntime> first = NewRuntime();
    AutoPtr<IRuntime> second = NewRuntime();
    ASSERT_TRUE(first != nullptr);
    ASSERT_TRUE(second != nullptr);
    EXPECT_TRUE(first.Get() != second.Get());

    AutoPtr<IThread> hook;
    ASSERT_EQ(NOERROR, CThread::New(IID_IThread, (IInterface**)&hook));
    ASSERT_TRUE(hook != nullptr);

    /** Registered through one handle... */
    EXPECT_EQ(NOERROR, first->AddShutdownHook(hook));
    /** ...and there already for the other one. */
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, second->AddShutdownHook(hook));

    /** Removed through the other handle... */
    Boolean removed = false;
    EXPECT_EQ(NOERROR, second->RemoveShutdownHook(hook, removed));
    EXPECT_TRUE(removed);
    /** ...and gone for the first one too. */
    removed = true;
    EXPECT_EQ(NOERROR, first->RemoveShutdownHook(hook, removed));
    EXPECT_FALSE(removed);

    /** The processors of the machine are the same from either handle. */
    Integer fromFirst = 0;
    Integer fromSecond = 0;
    EXPECT_EQ(NOERROR, first->AvailableProcessors(fromFirst));
    EXPECT_EQ(NOERROR, second->AvailableProcessors(fromSecond));
    EXPECT_EQ(fromFirst, fromSecond);
}

TEST(RuntimeTest, TestAvailableProcessors)
{
    AutoPtr<IRuntime> runtime = NewRuntime();
    ASSERT_TRUE(runtime != nullptr);

    Integer ncpu = 0;
    EXPECT_EQ(NOERROR, runtime->AvailableProcessors(ncpu));

    /** A machine that runs this code has at least one processor. */
    EXPECT_GE(ncpu, 1);
}

/**
 * The shutdown hooks are the state of the singleton: a hook is accepted
 * once, removing it reports whether it was there, and a null hook is
 * rejected before anything else.
 */
TEST(RuntimeTest, TestShutdownHooks)
{
    AutoPtr<IRuntime> runtime = NewRuntime();
    ASSERT_TRUE(runtime != nullptr);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, runtime->AddShutdownHook(nullptr));

    Boolean removed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            runtime->RemoveShutdownHook(nullptr, removed));

    AutoPtr<IThread> hook;
    ASSERT_EQ(NOERROR, CThread::New(IID_IThread, (IInterface**)&hook));
    ASSERT_TRUE(hook != nullptr);

    /** Removing a hook that was never registered is not an error. */
    removed = true;
    EXPECT_EQ(NOERROR, runtime->RemoveShutdownHook(hook, removed));
    EXPECT_FALSE(removed);

    /** A hook is registered once. */
    EXPECT_EQ(NOERROR, runtime->AddShutdownHook(hook));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, runtime->AddShutdownHook(hook));

    /** A registered hook is reported and removed once. */
    removed = false;
    EXPECT_EQ(NOERROR, runtime->RemoveShutdownHook(hook, removed));
    EXPECT_TRUE(removed);

    removed = true;
    EXPECT_EQ(NOERROR, runtime->RemoveShutdownHook(hook, removed));
    EXPECT_FALSE(removed);
}

/**
 * traceInstructions() and traceMethodCalls() are requests a virtual
 * machine is free to ignore; accepting them is the whole contract.
 */
TEST(RuntimeTest, TestTraceSwitches)
{
    AutoPtr<IRuntime> runtime = NewRuntime();
    ASSERT_TRUE(runtime != nullptr);

    EXPECT_EQ(NOERROR, runtime->TraceInstructions(true));
    EXPECT_EQ(NOERROR, runtime->TraceInstructions(false));
    EXPECT_EQ(NOERROR, runtime->TraceMethodCalls(true));
    EXPECT_EQ(NOERROR, runtime->TraceMethodCalls(false));
}

TEST(RuntimeTest, TestMetadata)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    ECode ec = CoGetCoclassMetadata(CID_CRuntime, nullptr, metaCoclass);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(metaCoclass != nullptr);

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CRuntime", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    ASSERT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    /**
     * Every method of the CDL contract, Exit() and Halt() included: a
     * metadata that can describe them is what makes the method
     * resolution of the FFI, of the ArkTS bridge and of the RPC work,
     * even for the methods a test can not call.
     */
    static const char* DECLARED_METHODS[] = {
        "AddShutdownHook", "AvailableProcessors", "Exit", "Halt",
        "RemoveShutdownHook", "TraceInstructions", "TraceMethodCalls",
    };
    static const Integer DECLARED_METHOD_NUMBER =
            sizeof(DECLARED_METHODS) / sizeof(DECLARED_METHODS[0]);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IRuntime") != 0) {
            continue;
        }
        found = true;

        Integer declaredNumber = 0;
        interfaces[i]->GetDeclaredMethodNumber(declaredNumber);
        EXPECT_EQ(DECLARED_METHOD_NUMBER, declaredNumber);

        Array<IMetaMethod*> methods(declaredNumber);
        interfaces[i]->GetDeclaredMethods(methods);
        ASSERT_EQ(declaredNumber, methods.GetLength());

        for (Integer m = 0; m < methods.GetLength(); m++) {
            String methodName;
            methods[m]->GetName(methodName);
            Boolean declared = false;
            for (Integer d = 0; d < DECLARED_METHOD_NUMBER; d++) {
                if (strcmp(methodName.string(), DECLARED_METHODS[d]) == 0) {
                    declared = true;
                    break;
                }
            }
            EXPECT_TRUE(declared) << "unexpected method: " << methodName.string();

            String signature;
            methods[m]->GetSignature(signature);
            EXPECT_TRUE(signature.string() != nullptr && signature.GetLength() > 0)
                    << "method without signature: " << methodName.string();
        }
    }
    EXPECT_TRUE(found);

    /** The metadata alone must be able to create the object. */
    IInterface* object = nullptr;
    ec = metaCoclass->CreateObject(IID_IRuntime, &object);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(object != nullptr);

    AutoPtr<IRuntime> runtime = IRuntime::Probe(object);
    ASSERT_TRUE(runtime != nullptr);

    Integer ncpu = 0;
    EXPECT_EQ(NOERROR, runtime->AvailableProcessors(ncpu));
    EXPECT_GE(ncpu, 1);

    object->Release();
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
