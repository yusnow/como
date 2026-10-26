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
#include "como.core.CInteger.h"
#include "como.core.CMethod.h"
#include "como.core.IClass.h"
#include "como.core.IMethod.h"
#include "como.core.IMember.h"
#include "como.core.IModifier.h"
#include "como.core.IAnnotation.h"
#include "como.core.ITypeVariable.h"
#include "como.core.IType.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

/**
 * The class and the methods of a coclass a test can ask the metadata
 * of the component for.
 */
struct Members {
    AutoPtr<IMetaCoclass> mMetaCoclass;
    AutoPtr<IClass> mClass;
    Array<IMetaMethod*> mMethods;
};

static Members MembersOfCInteger()
{
    Members members;

    ECode ec = CoGetCoclassMetadata(CID_CInteger, nullptr, members.mMetaCoclass);
    EXPECT_EQ(NOERROR, ec);
    if (nullptr == members.mMetaCoclass.Get()) {
        return members;
    }

    EXPECT_EQ(NOERROR, CClass::New(members.mMetaCoclass, IID_IClass,
            (IInterface**)&members.mClass));

    Integer number = 0;
    EXPECT_EQ(NOERROR, members.mMetaCoclass->GetMethodNumber(number));
    EXPECT_GT(number, 0);

    members.mMethods = Array<IMetaMethod*>(number);
    EXPECT_EQ(NOERROR, members.mMetaCoclass->GetAllMethods(members.mMethods));
    for (Integer i = 0; i < number; i++) {
        EXPECT_NE(nullptr, members.mMethods[i]);
    }
    return members;
}

/**
 * CMethod is created through the factory the code generator emits for
 * the coclass: it is the reflection of a method of a coclass, and it
 * answers for the class that declares it.
 */
TEST(MethodTest, TestIsRegisteredAsMethod)
{
    Members members = MembersOfCInteger();
    ASSERT_NE(nullptr, members.mMetaCoclass.Get());
    ASSERT_NE(nullptr, members.mClass.Get());
    ASSERT_GT(members.mMethods.GetLength(), 0);

    AutoPtr<IMethod> method;
    EXPECT_EQ(NOERROR, CMethod::New(members.mMethods[0], members.mClass,
            IID_IMethod, (IInterface**)&method));
    ASSERT_NE(nullptr, method.Get());

    // the metadata it was built out of is the metadata it answers for
    AutoPtr<IMetaMethod> metadata;
    EXPECT_EQ(NOERROR, method->GetMetadata(metadata));
    EXPECT_EQ(members.mMethods[0], metadata.Get());
}

/**
 * Every method of a coclass can be reflected: what the metadata
 * answers for is what the method answers for.
 */
TEST(MethodTest, TestEveryMethodOfACoclass)
{
    Members members = MembersOfCInteger();
    ASSERT_NE(nullptr, members.mMetaCoclass.Get());
    ASSERT_NE(nullptr, members.mClass.Get());

    Integer number = members.mMethods.GetLength();
    ASSERT_GT(number, 0);

    for (Integer i = 0; i < number; i++) {
        AutoPtr<IMethod> method;
        ASSERT_EQ(NOERROR, CMethod::New(members.mMethods[i], members.mClass,
                IID_IMethod, (IInterface**)&method)) << "method: " << i;
        ASSERT_NE(nullptr, method.Get()) << "method: " << i;

        AutoPtr<IMetaMethod> metadata;
        EXPECT_EQ(NOERROR, method->GetMetadata(metadata)) << "method: " << i;
        EXPECT_EQ(members.mMethods[i], metadata.Get())
                << "method: " << i;

        String name;
        EXPECT_EQ(NOERROR, metadata->GetName(name)) << "method: " << i;
        EXPECT_TRUE(name.GetLength() > 0) << "method: " << i;
    }
}

/**
 * The questions a method has to answer, it answers without an error:
 * whether it takes a variable number of arguments, whether it is a
 * bridge, and what it returns.
 */
TEST(MethodTest, TestPropertiesOfAMethod)
{
    Members members = MembersOfCInteger();
    ASSERT_NE(nullptr, members.mMetaCoclass.Get());
    ASSERT_NE(nullptr, members.mClass.Get());
    ASSERT_GT(members.mMethods.GetLength(), 0);

    AutoPtr<IMethod> method;
    ASSERT_EQ(NOERROR, CMethod::New(members.mMethods[0], members.mClass,
            IID_IMethod, (IInterface**)&method));
    ASSERT_NE(nullptr, method.Get());

    Boolean flag = true;
    EXPECT_EQ(NOERROR, method->IsVarArgs(flag));
    EXPECT_EQ(NOERROR, method->IsBridge(flag));
    EXPECT_EQ(NOERROR, method->IsDefault(flag));

    AutoPtr<IClass> returnType;
    EXPECT_EQ(NOERROR, method->GetReturnType(returnType));
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(MethodTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CMethod, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CMethod", name.string());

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
        if (strcmp(interfaceName.string(), "IMethod") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}


/**
 * What every method of every interface says about itself, asked one by one:
 * a method of a CDL interface is public and abstract, it is no bridge, no
 * default method, no varargs and no synthetic one, it declares no exception
 * and no type parameter and hands back no annotation, and its text names it.
 */
TEST(MethodTest, TestWhatEveryMethodOfTheComponentSaysAboutItself)
{
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(
            String("libcore.so"), nullptr, component));
    ASSERT_TRUE(component != nullptr);

    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, component->GetInterfaceNumber(interfaceNumber));
    ASSERT_GT(interfaceNumber, 0);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, component->GetAllInterfaces(interfaces));

    Integer asked = 0;

    for (Integer i = 0; i < interfaceNumber; i++) {
        if (interfaces[i] == nullptr) {
            continue;
        }

        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(interfaces[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }

        Array<IMethod*>* held = nullptr;
        if (FAILED(klass->GetMethods(&held))) {
            continue;
        }
        Array<IMethod*> methods;
        if (held != nullptr) {
            methods = *held;
            delete held;
        }

        for (Integer j = 0; j < methods.GetLength(); j++) {
            AutoPtr<IMember> member = IMember::Probe(methods[j]);
            ASSERT_TRUE(member != nullptr) << "a method is a member";

            String name;
            ASSERT_EQ(NOERROR, member->GetName(name));
            EXPECT_FALSE(name.IsEmpty());

            Integer modifiers = 0;
            EXPECT_EQ(NOERROR, member->GetModifiers(modifiers));
            EXPECT_EQ(IModifier::PUBLIC | IModifier::ABSTRACT, modifiers)
                    << name.string() << " is a method of an interface";

            Boolean flag = true;
            EXPECT_EQ(NOERROR, methods[j]->IsBridge(flag));
            EXPECT_FALSE(flag) << name.string() << " is no bridge";
            EXPECT_EQ(NOERROR, methods[j]->IsDefault(flag));
            EXPECT_FALSE(flag) << name.string() << " is no default method";
            EXPECT_EQ(NOERROR, methods[j]->IsVarArgs(flag));
            EXPECT_FALSE(flag) << name.string() << " takes no varargs";
            EXPECT_EQ(NOERROR, member->IsSynthetic(flag));
            EXPECT_FALSE(flag) << name.string() << " is no synthetic one";

            AutoPtr<IAnnotation> annotation;
            EXPECT_EQ(NOERROR, methods[j]->GetDefaultValue(annotation));
            EXPECT_TRUE(annotation == nullptr) << name.string() << " has no default value";

            AutoPtr<IClass> declaring;
            EXPECT_EQ(NOERROR, member->GetDeclaringClass(declaring));
            EXPECT_TRUE(declaring != nullptr);

            AutoPtr<IClass> returned;
            EXPECT_EQ(NOERROR, methods[j]->GetReturnType(returned));
            EXPECT_TRUE(returned == nullptr)
                    << "a COMO method answers with an ECode and hands its result over";

            Array<IClass*>* exceptionsHeld = nullptr;
            EXPECT_EQ(NOERROR, methods[j]->GetExceptionTypes(&exceptionsHeld));
            if (exceptionsHeld != nullptr) {
                Array<IClass*> exceptions = *exceptionsHeld;
                delete exceptionsHeld;
                EXPECT_EQ(0, exceptions.GetLength());
            }

            Array<ITypeVariable*>* parametersHeld = nullptr;
            EXPECT_EQ(NOERROR, methods[j]->GetTypeParameters(&parametersHeld));
            if (parametersHeld != nullptr) {
                Array<ITypeVariable*> parameters = *parametersHeld;
                delete parametersHeld;
                EXPECT_EQ(0, parameters.GetLength());
            }

            AutoPtr<IType> asType = IType::Probe(methods[j]);
            ASSERT_TRUE(asType != nullptr);
            String text;
            EXPECT_EQ(NOERROR, asType->GetTypeName(text));
            EXPECT_FALSE(text.IsEmpty()) << name.string() << " has a type name";

            AutoPtr<IMetaMethod> metaMethod;
            EXPECT_EQ(NOERROR, methods[j]->GetMetadata(metaMethod));
            ASSERT_TRUE(metaMethod != nullptr);
            String sameName;
            EXPECT_EQ(NOERROR, metaMethod->GetName(sameName));
            EXPECT_TRUE(sameName.Equals(name));

            asked++;
        }
    }

    EXPECT_GT(asked, 1000) << "the methods of the component are asked one by one";
}

/**
 * The signature a method answers with is the one it is found by: what
 * GetSignature says of a method is what GetMethod(name, signature) is asked
 * with to reach that same method again, and the one it reaches answers with
 * the same signature. What CDL tells two overloads of one name apart by is
 * this, so the question and the answer have to name the same thing.
 */
TEST(MethodTest, TestTheSignatureIsWhatTheMethodIsFoundBy)
{
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(
            String("libcore.so"), nullptr, component));
    ASSERT_TRUE(component != nullptr);

    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, component->GetCoclass(String("como::core::CInteger"),
            metaCoclass));
    ASSERT_TRUE(metaCoclass != nullptr);

    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass));
    ASSERT_TRUE(klass != nullptr);

    Array<IMethod*>* held = nullptr;
    ASSERT_EQ(NOERROR, klass->GetMethods(&held));
    Array<IMethod*> methods;
    if (held != nullptr) {
        methods = *held;
        delete held;
    }
    ASSERT_GT(methods.GetLength(), 10) << "a coclass answers the methods of every interface";

    Integer found = 0;

    for (Integer i = 0; i < methods.GetLength(); i++) {
        if (methods[i] == nullptr) {
            continue;
        }

        AutoPtr<IMember> member = IMember::Probe(methods[i]);
        ASSERT_TRUE(member != nullptr);
        String name;
        ASSERT_EQ(NOERROR, member->GetName(name));

        String signature;
        ASSERT_EQ(NOERROR, methods[i]->GetSignature(signature));
        EXPECT_FALSE(signature.IsEmpty()) << name.string() << " has a signature";
        EXPECT_TRUE(signature.StartsWith(String("(")))
                << signature.string() << " is a signature";

        AutoPtr<IMethod> asked;
        ECode ec = klass->GetMethod(name, signature, asked);
        EXPECT_EQ(NOERROR, ec) << name.string() << signature.string()
                << " is in the list but is not found by its signature";
        if (FAILED(ec) || asked == nullptr) {
            continue;
        }

        String answered;
        EXPECT_EQ(NOERROR, asked->GetSignature(answered));
        EXPECT_TRUE(answered.Equals(signature))
                << name.string() << " was answered with " << answered.string();
        found++;
    }

    EXPECT_EQ(methods.GetLength(), found)
            << "every method of the class is found by the signature it answers with";
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
