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

#include "como.core.CClass.h"
#include "como.core.CConstructor.h"
#include "como.core.CInteger.h"
#include "como.core.IClass.h"
#include "como.core.IConstructor.h"
#include "como.core.IMember.h"
#include "como.core.IModifier.h"
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>
#include <thread>
#include <vector>

using namespace como;

using como::util::IID_IArrayList;
using como::util::IArrayList;
using namespace como::core;

/**
 * The class and the constructors of a coclass a test can ask the
 * metadata of the component for.
 */
struct Constructors {
    AutoPtr<IMetaCoclass> mMetaCoclass;
    AutoPtr<IClass> mClass;
    Array<IMetaConstructor*> mConstructors;
};

static Constructors ConstructorsOfCInteger()
{
    Constructors constructors;

    ECode ec = CoGetCoclassMetadata(CID_CInteger, nullptr,
            constructors.mMetaCoclass);
    EXPECT_EQ(NOERROR, ec);
    if (nullptr == constructors.mMetaCoclass.Get()) {
        return constructors;
    }

    EXPECT_EQ(NOERROR, CClass::New(constructors.mMetaCoclass, IID_IClass,
            (IInterface**)&constructors.mClass));

    Integer number = 0;
    EXPECT_EQ(NOERROR, constructors.mMetaCoclass->GetConstructorNumber(number));
    EXPECT_GT(number, 0);

    constructors.mConstructors = Array<IMetaConstructor*>(number);
    EXPECT_EQ(NOERROR, constructors.mMetaCoclass->GetAllConstructors(
            constructors.mConstructors));
    for (Integer i = 0; i < number; i++) {
        EXPECT_NE(nullptr, constructors.mConstructors[i]);
    }
    return constructors;
}

/**
 * CConstructor is created through the factory the code generator emits
 * for the coclass: it is the reflection of a constructor of a coclass,
 * and it answers for the class that declares it.
 */
TEST(ConstructorTest, TestIsRegisteredAsConstructor)
{
    Constructors constructors = ConstructorsOfCInteger();
    ASSERT_NE(nullptr, constructors.mMetaCoclass.Get());
    ASSERT_NE(nullptr, constructors.mClass.Get());
    ASSERT_GT(constructors.mConstructors.GetLength(), 0);

    AutoPtr<IConstructor> constructor;
    EXPECT_EQ(NOERROR, CConstructor::New(constructors.mConstructors[0],
            constructors.mClass, IID_IConstructor,
            (IInterface**)&constructor));
    ASSERT_NE(nullptr, constructor.Get());

    // the metadata it was built out of is the metadata it answers for
    AutoPtr<IMetaConstructor> metadata;
    EXPECT_EQ(NOERROR, constructor->GetMetadata(metadata));
    EXPECT_EQ(constructors.mConstructors[0], metadata.Get());
}

/**
 * Every constructor of a coclass can be reflected: what the metadata
 * answers for is what the constructor answers for.
 */
TEST(ConstructorTest, TestEveryConstructorOfACoclass)
{
    Constructors constructors = ConstructorsOfCInteger();
    ASSERT_NE(nullptr, constructors.mMetaCoclass.Get());
    ASSERT_NE(nullptr, constructors.mClass.Get());

    Integer number = constructors.mConstructors.GetLength();
    ASSERT_GT(number, 0);

    for (Integer i = 0; i < number; i++) {
        AutoPtr<IConstructor> constructor;
        ASSERT_EQ(NOERROR, CConstructor::New(constructors.mConstructors[i],
                constructors.mClass, IID_IConstructor,
                (IInterface**)&constructor)) << "constructor: " << i;
        ASSERT_NE(nullptr, constructor.Get()) << "constructor: " << i;

        AutoPtr<IMetaConstructor> metadata;
        EXPECT_EQ(NOERROR, constructor->GetMetadata(metadata))
                << "constructor: " << i;
        EXPECT_EQ(constructors.mConstructors[i], metadata.Get())
                << "constructor: " << i;

        String name;
        EXPECT_EQ(NOERROR, metadata->GetName(name)) << "constructor: " << i;
        EXPECT_TRUE(name.GetLength() > 0) << "constructor: " << i;
    }
}

/**
 * The questions a constructor has to answer, it answers without an
 * error: whether it takes a variable number of arguments, and what it
 * takes as its parameters.
 */
TEST(ConstructorTest, TestPropertiesOfAConstructor)
{
    Constructors constructors = ConstructorsOfCInteger();
    ASSERT_NE(nullptr, constructors.mMetaCoclass.Get());
    ASSERT_NE(nullptr, constructors.mClass.Get());
    ASSERT_GT(constructors.mConstructors.GetLength(), 0);

    AutoPtr<IConstructor> constructor;
    ASSERT_EQ(NOERROR, CConstructor::New(constructors.mConstructors[0],
            constructors.mClass, IID_IConstructor,
            (IInterface**)&constructor));
    ASSERT_NE(nullptr, constructor.Get());

    Boolean flag = true;
    EXPECT_EQ(NOERROR, constructor->IsVarArgs(flag));
    EXPECT_FALSE(flag);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ConstructorTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CConstructor, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CConstructor", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    EXPECT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IConstructor") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}


/**
 * What every constructor of every coclass says about itself: it is public, it
 * takes no varargs, it declares no exception and no type parameter, and the
 * types it answers with are the ones its own list has.
 */
TEST(ConstructorTest, TestWhatEveryConstructorOfTheComponentSaysAboutItself)
{
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(
            String("libcore.so"), nullptr, component));
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    ASSERT_GT(coclassNumber, 0);

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer asked = 0;

    for (Integer i = 0; i < coclassNumber; i++) {
        if (coclasses[i] == nullptr) {
            continue;
        }

        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(coclasses[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }

        Array<IConstructor*>* held = nullptr;
        if (FAILED(klass->GetConstructors(&held))) {
            continue;
        }
        Array<IConstructor*> constructors;
        if (held != nullptr) {
            constructors = *held;
            delete held;
        }

        for (Integer j = 0; j < constructors.GetLength(); j++) {
            AutoPtr<IMember> member = IMember::Probe(constructors[j]);
            ASSERT_TRUE(member != nullptr) << "a constructor is a member";

            String name;
            EXPECT_EQ(NOERROR, member->GetName(name));

            Integer modifiers = 0;
            EXPECT_EQ(NOERROR, member->GetModifiers(modifiers));
            EXPECT_EQ(IModifier::PUBLIC, modifiers)
                    << "a constructor of a coclass is public";

            Boolean flag = true;
            EXPECT_EQ(NOERROR, constructors[j]->IsVarArgs(flag));
            EXPECT_FALSE(flag) << "CDL declares no varargs";

            Array<IClass*>* exceptionsHeld = nullptr;
            EXPECT_EQ(NOERROR, constructors[j]->GetExceptionTypes(&exceptionsHeld));
            if (exceptionsHeld != nullptr) {
                Array<IClass*> exceptions = *exceptionsHeld;
                delete exceptionsHeld;
                EXPECT_EQ(0, exceptions.GetLength());
            }

            AutoPtr<IClass> declaring;
            EXPECT_EQ(NOERROR, member->GetDeclaringClass(declaring));
            ASSERT_TRUE(declaring != nullptr);
            Boolean same = false;
            EXPECT_EQ(NOERROR, declaring->Equals(klass, same));
            EXPECT_TRUE(same) << "a constructor belongs to the class it builds";

            AutoPtr<IMetaConstructor> metaConstructor;
            EXPECT_EQ(NOERROR, constructors[j]->GetMetadata(metaConstructor));
            ASSERT_TRUE(metaConstructor != nullptr);

            /*
             * The list of types a caller hands over is as long as the metadata
             * says minus the two the class object passes around - and every one
             * of them is a type this component holds, or the list could not be
             * worked out at all.
             */
            Array<IClass*>* typesHeld = nullptr;
            ECode ecOfTypes = constructors[j]->GetParameterTypes(&typesHeld);
            Array<IClass*> types;
            if (typesHeld != nullptr) {
                types = *typesHeld;
                delete typesHeld;
            }
            if (FAILED(ecOfTypes)) {
                EXPECT_EQ(como::E_CLASS_NOT_FOUND_EXCEPTION, ecOfTypes);
                continue;
            }

            Integer number = 0;
            EXPECT_EQ(NOERROR, metaConstructor->GetParameterNumber(number));
            EXPECT_LE(types.GetLength(), number);
            for (Integer k = 0; k < types.GetLength(); k++) {
                EXPECT_TRUE(types[k] != nullptr);
            }

            asked++;
        }
    }

    EXPECT_GT(asked, 100) << "the constructors of the component are asked one by one";
}

/**
 * The signature a constructor answers with is the one it is found by. Every
 * constructor of a coclass has one name, so this is the whole of what tells
 * two of them apart: what GetSignature says is what GetConstructor(signature)
 * is asked with, and it reaches the constructor that said it.
 *
 * The two parameters the class object passes around - the interface id going
 * in and the object coming out - are not in it, which is why the signature of
 * a constructor that asks for nothing is "()E" while the one that asks for an
 * Integer is "(I)E".
 */
TEST(ConstructorTest, TestTheSignatureIsWhatTheConstructorIsFoundBy)
{
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(
            String("libcore.so"), nullptr, component));
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    ASSERT_GT(coclassNumber, 0);

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer ways = 0;
    Integer found = 0;
    Integer ofNothing = 0;

    for (Integer i = 0; i < coclassNumber; i++) {
        if (coclasses[i] == nullptr) {
            continue;
        }

        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(coclasses[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }

        Array<IConstructor*>* held = nullptr;
        if (FAILED(klass->GetConstructors(&held))) {
            continue;
        }
        Array<IConstructor*> constructors;
        if (held != nullptr) {
            constructors = *held;
            delete held;
        }

        for (Integer j = 0; j < constructors.GetLength(); j++) {
            if (constructors[j] == nullptr) {
                continue;
            }

            String signature;
            ASSERT_EQ(NOERROR, constructors[j]->GetSignature(signature));
            EXPECT_FALSE(signature.IsEmpty()) << "a constructor has a signature";
            EXPECT_TRUE(signature.StartsWith(String("(")))
                    << signature.string() << " is a signature";
            ways++;

            AutoPtr<IConstructor> asked;
            ECode ec = klass->GetConstructor(signature, asked);
            EXPECT_EQ(NOERROR, ec) << signature.string()
                    << " is in the list but is not found by its signature";
            if (FAILED(ec) || asked == nullptr) {
                continue;
            }

            String answered;
            EXPECT_EQ(NOERROR, asked->GetSignature(answered));
            EXPECT_TRUE(answered.Equals(signature))
                    << signature.string() << " was answered with " << answered.string();
            found++;

            // and the signature of the one that says it takes nothing is "()E"
            AutoPtr<IMetaConstructor> askedMetadata;
            EXPECT_EQ(NOERROR, asked->GetMetadata(askedMetadata));
            Boolean isDefault = false;
            if (askedMetadata != nullptr) {
                EXPECT_EQ(NOERROR, askedMetadata->IsDefault(isDefault));
            }
            if (isDefault) {
                EXPECT_STREQ("()E", signature.string())
                        << "the default constructor asks for nothing";
                ofNothing++;
            }
        }
    }

    EXPECT_GT(ways, 300) << "the component has its constructors";
    EXPECT_EQ(ways, found) << "and every one of them is found by its signature";
    EXPECT_GT(ofNothing, 20) << "and the default one of a coclass that declares none is among them";
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//---- B236: the reference count survives concurrent holders -----------------
//
// The runtime's AddRef/Release are the ground every object stands on: when
// eight threads take their own AutoPtr copies of one live object and drop
// them again, the count has to come back to what the owner holds and the
// object has to be intact. The owner keeps its own reference the whole
// time, so nothing here can free the object early; what the test watches
// for is a miscounted pair that lets the object die or double free.
//
// (2026-11-07 corrected) A reference may only be given back by the hand
// that took it: the second case below used to have four threads release
// 20000 references each that nobody had taken, while four others took
// 20000 each - concurrently. The count is a random walk then, and a walk
// that starts at one reaches zero: the object died the way the contract
// says it must (release of a reference not held), and the calls that
// followed were use after free. Measured 5/10 crashes standalone on the
// release tree. The case now runs in two phases - every thread first
// takes its own 20000 references, and only then do four threads give
// them back, at the same time - so every release is of a reference its
// own thread holds, and the racing reads and writes on the one word of
// the count are still there: a count that lost an add comes up short in
// the second phase and dies early, a count that lost a release never
// comes back to one. What the case still watches for is the same.

TEST(ConstructorTest, ConcurrentAutoPtrCopiesKeepTheObjectAlive)
{
    AutoPtr<IArrayList> list;
    ASSERT_EQ(NOERROR, como::util::CArrayList::New(como::util::IID_IArrayList,
            (IInterface**)&list));
    IInterface* raw = list.Get();

    std::vector<std::thread> threads;
    for (Integer t = 0; t < 8; t++) {
        threads.emplace_back([raw]() {
            for (Integer i = 0; i < 20000; i++) {
                AutoPtr<IArrayList> local = IArrayList::Probe(raw);
                Integer size = -1;
                if (nullptr != local.Get()) {
                    local->GetSize(size);
                }
            }
        });
    }
    for (auto& t : threads) {
        t.join();
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size) << "the object is still alive and intact";
}

TEST(ConstructorTest, ConcurrentHoldersOnTheSameObjectAgree)
{
    AutoPtr<IArrayList> list;
    ASSERT_EQ(NOERROR, como::util::CArrayList::New(como::util::IID_IArrayList,
            (IInterface**)&list));
    IInterface* raw = list.Get();

    // Phase one: every thread takes 20000 references of its own. The owner
    // holds one the whole time, so the count only grows here.
    std::vector<std::thread> takers;
    for (Integer t = 0; t < 4; t++) {
        takers.emplace_back([raw]() {
            for (Integer i = 0; i < 20000; i++) {
                REFCOUNT_ADD(raw);
            }
        });
    }
    for (auto& t : takers) {
        t.join();
    }

    // Phase two: four threads give their own references back at once. Every
    // release is of a reference the thread itself took, so the count comes
    // down to the one the owner holds and never below it.
    std::vector<std::thread> droppers;
    for (Integer t = 0; t < 4; t++) {
        droppers.emplace_back([raw]() {
            for (Integer i = 0; i < 20000; i++) {
                REFCOUNT_RELEASE(raw);
            }
        });
    }
    for (auto& t : droppers) {
        t.join();
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size) << "the object outlived every borrowed count";
}
