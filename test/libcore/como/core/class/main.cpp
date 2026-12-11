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
#include "como.core.ICharacter.h"
#include "como.core.CInteger.h"
#include "como.core.IClass.h"
#include "como.core.IInteger.h"
#include "como.core.CString.h"
#include "como.core.CLong.h"
#include "como.core.ILong.h"
#include "como.core.IModifier.h"
#include "como.core.IMember.h"
#include "como.core.IGenericDeclaration.h"
#include "como.core.IAnnotatedElement.h"
#include "como.core.IType.h"
#include "como.core.IPackage.h"
#include "como.core.IMethod.h"
#include "como.core.IField.h"
#include "como.core.IConstructor.h"
#include "libcore.h"
#include <como/core/CoreUtils.h>
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>
#include <vector>

using namespace como;
using namespace como::core;

static AutoPtr<IMetaCoclass> MetaCoclassOfCInteger()
{
    AutoPtr<IMetaCoclass> metaCoclass;
    ECode ec = CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass);
    EXPECT_EQ(NOERROR, ec);
    return metaCoclass;
}

/**
 * CClass is created through the factory the code generator emits for
 * the coclass, and it can be created with nothing in it.
 */
TEST(ClassTest, TestIsRegisteredAsClass)
{
    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());
}

/**
 * A class can be built out of the metadata of a coclass: it is what
 * the reflection of a component answers for every coclass in it.
 */
TEST(ClassTest, TestClassOfACoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());

    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    String name;
    EXPECT_EQ(NOERROR, klass->GetName(name));
    EXPECT_STREQ("CInteger", name.string());

    String ns;
    EXPECT_EQ(NOERROR, klass->GetNamespace(ns));
    EXPECT_STREQ("como::core", ns.string());

    // the coclass it was built out of is the coclass it answers for
    AutoPtr<IMetaCoclass> answered;
    EXPECT_EQ(NOERROR, klass->GetCoclass(answered));
    EXPECT_EQ(metaCoclass.Get(), answered.Get());

    Boolean isInterface = true;
    EXPECT_EQ(NOERROR, klass->IsInterface(isInterface));
    EXPECT_FALSE(isInterface);
}

/**
 * A class can be built out of the metadata of an interface, and it is
 * not the same thing as a class built out of a coclass.
 */
TEST(ClassTest, TestClassOfAnInterface)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());

    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));
    ASSERT_NE(nullptr, metaInterface.Get());

    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    String name;
    EXPECT_EQ(NOERROR, klass->GetName(name));
    EXPECT_STREQ("IInteger", name.string());

    AutoPtr<IMetaInterface> answered;
    EXPECT_EQ(NOERROR, klass->GetInterface(answered));
    EXPECT_EQ(metaInterface.Get(), answered.Get());
}

/**
 * A class can be built out of a type of the language: it is the class
 * of a primitive type.
 */
TEST(ClassTest, TestClassOfATypeKind)
{
    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(TypeKind::Integer, IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    TypeKind kind = TypeKind::Unknown;
    EXPECT_EQ(NOERROR, klass->GetTypeKind(kind));
    EXPECT_EQ(TypeKind::Integer, kind);

    Boolean primitive = false;
    EXPECT_EQ(NOERROR, klass->IsPrimitive(primitive));
    EXPECT_TRUE(primitive);
}

/**
 * A class can be built out of the name of a coclass: a client asks
 * for a class by its name when it does not hold the metadata of it.
 */
TEST(ClassTest, TestClassOfAName)
{
    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(String("como::core::CInteger"), IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    String name;
    EXPECT_EQ(NOERROR, klass->GetName(name));
    EXPECT_STREQ("CInteger", name.string());
}

/**
 * The text of a class is the text a user reads in a log, and a class
 * is equal to the class of the same coclass.
 */
TEST(ClassTest, TestTextOfAClass)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());

    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    String str;
    EXPECT_EQ(NOERROR, klass->ToString(str));
    EXPECT_TRUE(str.GetLength() > 0);

    String simpleName;
    EXPECT_EQ(NOERROR, klass->GetSimpleName(simpleName));
    EXPECT_TRUE(simpleName.GetLength() > 0);

    // the very same coclass gives the very same class
    AutoPtr<IClass> twin;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass,
            (IInterface**)&twin));
    ASSERT_NE(nullptr, twin.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, klass->Equals(twin, same));
    EXPECT_TRUE(same);

    // an object of the coclass is an instance of the class
    AutoPtr<IInteger> integer;
    ASSERT_EQ(NOERROR, CInteger::New(1, IID_IInteger, (IInterface**)&integer));
    ASSERT_NE(nullptr, integer.Get());

    Boolean instance = false;
    EXPECT_EQ(NOERROR, klass->IsInstance(integer, instance));
    EXPECT_TRUE(instance);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ClassTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CClass, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CClass", name.string());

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
        if (strcmp(interfaceName.string(), "IClass") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}


//-------------------------------------------------------------------------
// The chain a type is on, the package it belongs to, what it is declared by
// and in, and the members it answers - each of which says which type it
// belongs to.
//-------------------------------------------------------------------------

static AutoPtr<IClass> AnyClass()
{
    AutoPtr<IClass> any;
    if (FAILED(CClass::New(IID_IClass, (IInterface**)&any))) {
        return nullptr;
    }
    return any;
}

static AutoPtr<IClass> ClassOfTheCoclass()
{
    AutoPtr<IMetaCoclass> metaCoclass;
    if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass)) ||
            metaCoclass == nullptr) {
        return nullptr;
    }

    AutoPtr<IClass> klass;
    if (FAILED(CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass))) {
        return nullptr;
    }
    return klass;
}

/**
 * The component the metadata of this test comes from, asked of a coclass
 * rather than found by a path: what a test run from another directory would
 * not find.
 */
static AutoPtr<IMetaComponent> ComponentOfTheCoclass()
{
    AutoPtr<IMetaCoclass> metaCoclass;
    if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass)) ||
            metaCoclass == nullptr) {
        return nullptr;
    }

    AutoPtr<IMetaComponent> component;
    if (FAILED(metaCoclass->GetComponent(component))) {
        return nullptr;
    }
    return component;
}

static AutoPtr<IClass> ClassOfTheInterface()
{
    AutoPtr<IMetaCoclass> metaCoclass;
    if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass)) ||
            metaCoclass == nullptr) {
        return nullptr;
    }

    AutoPtr<IMetaInterface> metaInterface;
    if (FAILED(metaCoclass->GetInterface(IID_IInteger, metaInterface)) ||
            metaInterface == nullptr) {
        return nullptr;
    }

    AutoPtr<IClass> klass;
    if (FAILED(CClass::New(metaInterface, IID_IClass, (IInterface**)&klass))) {
        return nullptr;
    }
    return klass;
}

/**
 * Two class objects of the same type are not the same object, so what is
 * asked of them is whether they are equal - which is what java.lang.Class
 * says of two class objects as well.
 */
static Boolean SameClass(
    /* [in] */ IClass* one,
    /* [in] */ IClass* other)
{
    if ((one == nullptr) || (other == nullptr)) {
        return (one == nullptr) && (other == nullptr);
    }

    Boolean same = false;
    EXPECT_EQ(NOERROR, one->Equals(other, same));
    return same;
}

static void CollectInterfaces(
    /* [in] */ IClass* klass,
    /* [in, out] */ std::vector<AutoPtr<IClass>>& found)
{
    if (klass == nullptr) {
        return;
    }

    Array<IClass*>* held = nullptr;
    if (FAILED(klass->GetInterfaces(&held))) {
        return;
    }

    Array<IClass*> list;
    if (held != nullptr) {
        list = *held;
        delete held;
    }

    for (Integer i = 0; i < list.GetLength(); i++) {
        IClass* one = list[i];
        if (one == nullptr) {
            continue;
        }

        Boolean known = false;
        for (size_t j = 0; j < found.size(); j++) {
            if (SameClass(found[j].Get(), one)) {
                known = true;
                break;
            }
        }
        if (known) {
            continue;
        }

        found.push_back(AutoPtr<IClass>(one));
        CollectInterfaces(one, found);
    }
}

static String NameOf(
    /* [in] */ IMember* member)
{
    String name;
    if (member != nullptr) {
        EXPECT_EQ(NOERROR, member->GetName(name));
    }
    return name;
}

static String SignatureOf(
    /* [in] */ IMethod* method)
{
    AutoPtr<IMetaMethod> metaMethod;
    if (method == nullptr || FAILED(method->GetMetadata(metaMethod)) ||
            metaMethod == nullptr) {
        return String();
    }

    String signature;
    EXPECT_EQ(NOERROR, metaMethod->GetSignature(signature));
    return signature;
}

static Boolean Declares(
    /* [in] */ IClass* klass,
    /* [in] */ const String& name,
    /* [in] */ const String& signature)
{
    if (klass == nullptr) {
        return false;
    }

    Array<IMethod*>* held = nullptr;
    if (FAILED(klass->GetDeclaredMethods(&held))) {
        return false;
    }

    Array<IMethod*> declared;
    if (held != nullptr) {
        declared = *held;
        delete held;
    }

    for (Integer i = 0; i < declared.GetLength(); i++) {
        AutoPtr<IMember> member = IMember::Probe(declared[i]);
        if (member == nullptr) {
            continue;
        }
        if (!NameOf(member).Equals(name)) {
            continue;
        }
        if (SignatureOf(declared[i]).Equals(signature)) {
            return true;
        }
    }

    return false;
}

/**
 * Whether the class object answers every face of the chain its declaration
 * puts it on: an interface that extends another is not only the one at its
 * leaf, and a question asked of the ones it inherits has to reach it.
 */
TEST(ClassTest, TestEveryFaceOfTheChainIsAskable)
{
    AutoPtr<IClass> klass = ClassOfTheCoclass();
    ASSERT_TRUE(klass != nullptr);

    Array<IMethod*>* methodsHeld = nullptr;
    ASSERT_EQ(NOERROR, klass->GetMethods(&methodsHeld));
    Array<IMethod*> methods;
    if (methodsHeld != nullptr) {
        methods = *methodsHeld;
        delete methodsHeld;
    }
    ASSERT_GT(methods.GetLength(), 0);

    IInterface* method = methods[0];
    AutoPtr<IMember> member = IMember::Probe(method);
    ASSERT_TRUE(member != nullptr) << "a method is a member: java.lang.reflect.Member";
    EXPECT_TRUE(IAccessibleObject::Probe(method) != nullptr);
    EXPECT_TRUE(IGenericDeclaration::Probe(method) != nullptr);
    EXPECT_TRUE(IAnnotatedElement::Probe(method) != nullptr);
    EXPECT_TRUE(IType::Probe(method) != nullptr);

    // and the faces that name things answer a name
    String name;
    EXPECT_EQ(NOERROR, member->GetName(name));
    EXPECT_FALSE(name.IsEmpty()) << "a method of the metadata has a name";

    AutoPtr<IType> asType = IType::Probe(method);
    ASSERT_TRUE(asType != nullptr);
    String typeName;
    EXPECT_EQ(NOERROR, asType->GetTypeName(typeName));
    EXPECT_FALSE(typeName.IsEmpty());

    // a class and a package are on their own chains too
    EXPECT_TRUE(IGenericDeclaration::Probe(klass.Get()) != nullptr);
    EXPECT_TRUE(IAnnotatedElement::Probe(klass.Get()) != nullptr);
    AutoPtr<IType> klassAsType = IType::Probe(klass.Get());
    ASSERT_TRUE(klassAsType != nullptr);
    EXPECT_EQ(NOERROR, klassAsType->GetTypeName(typeName));
    EXPECT_FALSE(typeName.IsEmpty());

    AutoPtr<IPackage> package;
    ASSERT_EQ(NOERROR, klass->GetPackage(package));
    ASSERT_TRUE(package != nullptr);
    EXPECT_TRUE(IAnnotatedElement::Probe(package.Get()) != nullptr);
    EXPECT_TRUE(IType::Probe(package.Get()) != nullptr);
}

/**
 * The package of a type is the namespace its declaration is in, and a type
 * that is declared in none - a built-in type, and an array, which is declared
 * nowhere - belongs to none.
 */
TEST(ClassTest, TestThePackageOfATypeIsItsNamespace)
{
    AutoPtr<IClass> klass = ClassOfTheCoclass();
    ASSERT_TRUE(klass != nullptr);

    AutoPtr<IPackage> package;
    ASSERT_EQ(NOERROR, klass->GetPackage(package));
    ASSERT_TRUE(package != nullptr) << "a coclass of a component is in its namespace";
    String name;
    EXPECT_EQ(NOERROR, package->GetName(name));
    EXPECT_STREQ("como::core", name.string());

    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);
    AutoPtr<IPackage> packageOfInterface;
    ASSERT_EQ(NOERROR, intf->GetPackage(packageOfInterface));
    ASSERT_TRUE(packageOfInterface != nullptr);
    EXPECT_EQ(NOERROR, packageOfInterface->GetName(name));
    EXPECT_STREQ("como::core", name.string());

    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);

    AutoPtr<IClass> builtIn;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), builtIn));
    ASSERT_TRUE(builtIn != nullptr);
    AutoPtr<IPackage> packageOfBuiltIn;
    EXPECT_EQ(NOERROR, builtIn->GetPackage(packageOfBuiltIn));
    EXPECT_TRUE(packageOfBuiltIn == nullptr) << "a built-in type is in no namespace";

    AutoPtr<IClass> array;
    ASSERT_EQ(NOERROR, any->GetArrayClass(builtIn, array));
    ASSERT_TRUE(array != nullptr);
    AutoPtr<IPackage> packageOfArray;
    EXPECT_EQ(NOERROR, array->GetPackage(packageOfArray));
    EXPECT_TRUE(packageOfArray == nullptr)
            << "an array is declared nowhere, which java answers null for too";

    AutoPtr<IClass> arrayOfCoclass;
    ASSERT_EQ(NOERROR, any->GetArrayClass(klass, arrayOfCoclass));
    ASSERT_TRUE(arrayOfCoclass != nullptr);
    AutoPtr<IPackage> packageOfThatArray;
    EXPECT_EQ(NOERROR, arrayOfCoclass->GetPackage(packageOfThatArray));
    EXPECT_TRUE(packageOfThatArray == nullptr)
            << "not the package of its elements either";
}

/**
 * No type of a component extends another: the types a coclass has are the
 * interfaces it serves, which GetInterfaces answers with, and an interface
 * extends only the interface its declaration names.
 */
TEST(ClassTest, TestNoTypeHasASuperclass)
{
    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);
    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);
    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);
    AutoPtr<IClass> builtIn;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Long"), builtIn));
    AutoPtr<IClass> array;
    ASSERT_EQ(NOERROR, any->GetArrayClass(builtIn, array));

    IClass* all[4] = { coclass.Get(), intf.Get(), builtIn.Get(), array.Get() };
    const char* what[4] = { "a coclass", "an interface", "a built-in type", "an array" };

    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IClass> superclass;
        EXPECT_EQ(NOERROR, all[i]->GetSuperclass(superclass));
        EXPECT_TRUE(superclass == nullptr) << what[i] << " has no class it extends";

        AutoPtr<IType> genericSuperclass;
        EXPECT_EQ(NOERROR, all[i]->GetGenericSuperclass(genericSuperclass));
        EXPECT_TRUE(genericSuperclass == nullptr) << what[i] << " has none to describe either";
    }
}

/**
 * No type is declared inside another, which is what a CDL declaration says:
 * a type is declared in a namespace and in no type. Every question about the
 * type a type is written in answers nothing.
 */
TEST(ClassTest, TestNoTypeIsDeclaredInsideAnother)
{
    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);
    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);

    IClass* all[2] = { coclass.Get(), intf.Get() };
    const char* what[2] = { "a coclass", "an interface" };

    for (Integer i = 0; i < 2; i++) {
        AutoPtr<IClass> declaring;
        EXPECT_EQ(NOERROR, all[i]->GetDeclaringClass(declaring));
        EXPECT_TRUE(declaring == nullptr) << what[i] << " is declared in a namespace";

        AutoPtr<IClass> enclosing;
        EXPECT_EQ(NOERROR, all[i]->GetEnclosingClass(enclosing));
        EXPECT_TRUE(enclosing == nullptr);

        AutoPtr<IConstructor> constructor;
        EXPECT_EQ(NOERROR, all[i]->GetEnclosingConstructor(constructor));
        EXPECT_TRUE(constructor == nullptr);

        AutoPtr<IMethod> method;
        EXPECT_EQ(NOERROR, all[i]->GetEnclosingMethod(method));
        EXPECT_TRUE(method == nullptr);

        Array<IClass*>* classesHeld = nullptr;
        EXPECT_EQ(NOERROR, all[i]->GetClasses(&classesHeld));
        Array<IClass*> classes;
        if (classesHeld != nullptr) {
            classes = *classesHeld;
            delete classesHeld;
        }
        EXPECT_EQ(0, classes.GetLength()) << "CDL declares no nested type";

        Array<IClass*>* declaredHeld = nullptr;
        EXPECT_EQ(NOERROR, all[i]->GetDeclaredClasses(&declaredHeld));
        if (declaredHeld != nullptr) {
            classes = *declaredHeld;
            delete declaredHeld;
        }
        EXPECT_EQ(0, classes.GetLength());

        // and no type carries signers of its own
        Array<IInterface*>* signersHeld = nullptr;
        EXPECT_EQ(NOERROR, all[i]->GetSigners(&signersHeld));
        if (signersHeld != nullptr) {
            Array<IInterface*> signers = *signersHeld;
            delete signersHeld;
            EXPECT_EQ(0, signers.GetLength());
        }
    }
}

/**
 * What a list of methods says about the type each of them belongs to.
 */
static void ExpectEveryMethodIsDeclaredWhereItSays(
    /* [in] */ IClass* klass)
{
    std::vector<AutoPtr<IClass>> interfaces;
    CollectInterfaces(klass, interfaces);

    Array<IMethod*>* held = nullptr;
    ASSERT_EQ(NOERROR, klass->GetMethods(&held));
    Array<IMethod*> methods;
    if (held != nullptr) {
        methods = *held;
        delete held;
    }
    EXPECT_GT(methods.GetLength(), 0);

    for (Integer i = 0; i < methods.GetLength(); i++) {
        IMethod* method = methods[i];
        ASSERT_TRUE(method != nullptr);

        AutoPtr<IMember> member = IMember::Probe(method);
        ASSERT_TRUE(member != nullptr) << "method " << i << " is not a member";

        String name = NameOf(member);
        EXPECT_FALSE(name.IsEmpty()) << "method " << i << " has a name";

        AutoPtr<IClass> declaring;
        EXPECT_EQ(NOERROR, member->GetDeclaringClass(declaring));
        ASSERT_TRUE(declaring != nullptr) << name.string() << " belongs to no type";

        if (!SameClass(declaring.Get(), klass)) {
            Boolean among = false;
            for (size_t j = 0; j < interfaces.size(); j++) {
                if (SameClass(interfaces[j].Get(), declaring.Get())) {
                    among = true;
                    break;
                }
            }
            EXPECT_TRUE(among) << name.string()
                    << " says it is declared by a type this one is not on";
        }

        // the type it names is the one whose list of declared methods holds it
        EXPECT_TRUE(Declares(declaring.Get(), name, SignatureOf(method)))
                << name.string() << " is not declared by the type it belongs to";
    }
}

TEST(ClassTest, TestAMethodIsDeclaredByTheTypeItBelongsTo)
{
    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);
    ExpectEveryMethodIsDeclaredWhereItSays(coclass);

    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);
    ExpectEveryMethodIsDeclaredWhereItSays(intf);

    /*
     * The four methods every interface inherits are the ones como::IInterface
     * declares: they belong to that interface and not to the one the list was
     * asked of, which is what a method's declaring class is for.
     */
    Array<IMethod*>* held = nullptr;
    ASSERT_EQ(NOERROR, intf->GetMethods(&held));
    Array<IMethod*> methods;
    if (held != nullptr) {
        methods = *held;
        delete held;
    }
    ASSERT_GT(methods.GetLength(), 0);

    AutoPtr<IMember> member = IMember::Probe(methods[0]);
    ASSERT_TRUE(member != nullptr);
    String name = NameOf(member);
    EXPECT_TRUE(name.Equals(String("Probe")) || name.Equals(String("AddRef")) ||
            name.Equals(String("Release")) || name.Equals(String("GetInterfaceID")))
            << "the list of an interface starts with the ones it inherits";

    AutoPtr<IClass> declaring;
    ASSERT_EQ(NOERROR, member->GetDeclaringClass(declaring));
    ASSERT_TRUE(declaring != nullptr);
    String declaringName;
    EXPECT_EQ(NOERROR, declaring->GetName(declaringName));
    EXPECT_STREQ("IInterface", declaringName.string());
    EXPECT_FALSE(SameClass(declaring.Get(), intf))
            << "an inherited method is not declared by the interface that inherits it";

    // and the ones the interface declares say so
    AutoPtr<IMember> own = IMember::Probe(methods[methods.GetLength() - 1]);
    ASSERT_TRUE(own != nullptr);
    AutoPtr<IClass> itsOwn;
    ASSERT_EQ(NOERROR, own->GetDeclaringClass(itsOwn));
    EXPECT_TRUE(SameClass(itsOwn.Get(), intf));

    Array<IMethod*>* declaredHeld = nullptr;
    ASSERT_EQ(NOERROR, intf->GetDeclaredMethods(&declaredHeld));
    Array<IMethod*> declared;
    if (declaredHeld != nullptr) {
        declared = *declaredHeld;
        delete declaredHeld;
    }
    EXPECT_GT(declared.GetLength(), 0);
    EXPECT_LT(declared.GetLength(), methods.GetLength())
            << "it declares some of what it holds and not all of it";
    for (Integer i = 0; i < declared.GetLength(); i++) {
        AutoPtr<IMember> one = IMember::Probe(declared[i]);
        ASSERT_TRUE(one != nullptr);
        AutoPtr<IClass> by;
        EXPECT_EQ(NOERROR, one->GetDeclaringClass(by));
        EXPECT_TRUE(SameClass(by.Get(), intf))
                << NameOf(one).string() << " is declared by the interface it was asked of";
    }
}

TEST(ClassTest, TestAConstructorIsDeclaredByTheClassItBuilds)
{
    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);

    Array<IConstructor*>* held = nullptr;
    ASSERT_EQ(NOERROR, coclass->GetConstructors(&held));
    Array<IConstructor*> constructors;
    if (held != nullptr) {
        constructors = *held;
        delete held;
    }
    ASSERT_GT(constructors.GetLength(), 0) << "a coclass is built by its constructor";

    for (Integer i = 0; i < constructors.GetLength(); i++) {
        AutoPtr<IMember> member = IMember::Probe(constructors[i]);
        ASSERT_TRUE(member != nullptr) << "a constructor is a member";

        AutoPtr<IClass> declaring;
        EXPECT_EQ(NOERROR, member->GetDeclaringClass(declaring));
        EXPECT_TRUE(SameClass(declaring.Get(), coclass))
                << "a constructor is declared by the class it builds";
    }

    /*
     * The types a constructor takes: CInteger is built out of one Integer, and
     * asking the class for the constructor of that type answers it again.
     */
    Array<IClass*>* paramsHeld = nullptr;
    ASSERT_EQ(NOERROR, constructors[0]->GetParameterTypes(&paramsHeld));
    Array<IClass*> params;
    if (paramsHeld != nullptr) {
        params = *paramsHeld;
        delete paramsHeld;
    }
    ASSERT_EQ(1, params.GetLength()) << "the value a CInteger is built out of";
    EXPECT_TRUE(params[0] != nullptr);

    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);
    AutoPtr<IClass> integerType;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), integerType));
    EXPECT_TRUE(SameClass(params[0], integerType.Get()));

    AutoPtr<IConstructor> byParameters;
    EXPECT_EQ(NOERROR, coclass->GetConstructor(params, byParameters));
    ASSERT_TRUE(byParameters != nullptr);
    AutoPtr<IMetaConstructor> asked;
    AutoPtr<IMetaConstructor> answered;
    EXPECT_EQ(NOERROR, constructors[0]->GetMetadata(asked));
    EXPECT_EQ(NOERROR, byParameters->GetMetadata(answered));
    EXPECT_EQ(asked.Get(), answered.Get()) << "the same constructor of the metadata";

    // a class that is no coclass is built by nothing
    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);
    Array<IConstructor*>* noneHeld = nullptr;
    ASSERT_EQ(NOERROR, intf->GetConstructors(&noneHeld));
    Array<IConstructor*> none;
    if (noneHeld != nullptr) {
        none = *noneHeld;
        delete noneHeld;
    }
    EXPECT_EQ(0, none.GetLength()) << "an interface declares no constructor";

    // the declared ones of a coclass are the ones it holds
    Array<IConstructor*>* declaredHeld = nullptr;
    ASSERT_EQ(NOERROR, coclass->GetDeclaredConstructors(&declaredHeld));
    Array<IConstructor*> declared;
    if (declaredHeld != nullptr) {
        declared = *declaredHeld;
        delete declaredHeld;
    }
    EXPECT_EQ(constructors.GetLength(), declared.GetLength());
}

TEST(ClassTest, TestAFieldIsDeclaredByTheClassItBelongsTo)
{
    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);

    Array<IField*>* held = nullptr;
    ASSERT_EQ(NOERROR, intf->GetFields(&held));
    Array<IField*> fields;
    if (held != nullptr) {
        fields = *held;
        delete held;
    }
    ASSERT_GT(fields.GetLength(), 0) << "the constants of IInteger";

    Boolean foundMin = false;
    for (Integer i = 0; i < fields.GetLength(); i++) {
        AutoPtr<IMember> member = IMember::Probe(fields[i]);
        ASSERT_TRUE(member != nullptr) << "a field is a member";

        String name = NameOf(member);
        EXPECT_FALSE(name.IsEmpty());

        AutoPtr<IClass> declaring;
        EXPECT_EQ(NOERROR, member->GetDeclaringClass(declaring));
        EXPECT_TRUE(SameClass(declaring.Get(), intf))
                << name.string() << " is a constant this interface declares";

        if (name.Equals(String("MIN_VALUE"))) {
            foundMin = true;

            // the type of a field is the class of the type its metadata names
            AutoPtr<IClass> type;
            EXPECT_EQ(NOERROR, fields[i]->GetType(type));
            ASSERT_TRUE(type != nullptr);

            AutoPtr<IMetaConstant> metaConstant;
            ASSERT_EQ(NOERROR, fields[i]->GetMetadata(metaConstant));
            ASSERT_TRUE(metaConstant != nullptr);
            AutoPtr<IMetaType> metaType;
            ASSERT_EQ(NOERROR, metaConstant->GetType(metaType));
            ASSERT_TRUE(metaType != nullptr);

            AutoPtr<IClass> bridged;
            EXPECT_EQ(NOERROR, intf->GetClassOf(metaType, bridged));
            EXPECT_TRUE(SameClass(bridged.Get(), type.Get()))
                    << "the bridge from a metadata type to a class object";
        }
    }
    EXPECT_TRUE(foundMin) << "the smallest value of the type is among its constants";

    // the declared ones are the ones it holds
    Array<IField*>* declaredHeld = nullptr;
    ASSERT_EQ(NOERROR, intf->GetDeclaredFields(&declaredHeld));
    Array<IField*> declared;
    if (declaredHeld != nullptr) {
        declared = *declaredHeld;
        delete declaredHeld;
    }
    EXPECT_EQ(fields.GetLength(), declared.GetLength());

    // a coclass holds no constant of its own
    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);
    Array<IField*>* noneHeld = nullptr;
    ASSERT_EQ(NOERROR, coclass->GetFields(&noneHeld));
    Array<IField*> none;
    if (noneHeld != nullptr) {
        none = *noneHeld;
        delete noneHeld;
    }
    EXPECT_EQ(0, none.GetLength()) << "the constants belong to the interfaces";
}

/**
 * The bridge from a type of the metadata to the class object of it: every
 * parameter of every method of an interface, asked twice - once through the
 * metadata of the method and once through the types the method answers - is
 * the same class.
 */
TEST(ClassTest, TestTheClassOfAMetadataType)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CClass, nullptr, metaCoclass));
    ASSERT_TRUE(metaCoclass != nullptr);

    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IClass, metaInterface));
    ASSERT_TRUE(metaInterface != nullptr);

    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&klass));

    Array<IMethod*>* held = nullptr;
    ASSERT_EQ(NOERROR, klass->GetMethods(&held));
    Array<IMethod*> methods;
    if (held != nullptr) {
        methods = *held;
        delete held;
    }
    ASSERT_GT(methods.GetLength(), 0);

    Integer compared = 0;
    Integer notAnswered = 0;
    for (Integer i = 0; i < methods.GetLength(); i++) {
        AutoPtr<IMetaMethod> metaMethod;
        ASSERT_EQ(NOERROR, methods[i]->GetMetadata(metaMethod));
        if (metaMethod == nullptr) {
            continue;
        }

        Array<IClass*>* typesHeld = nullptr;
        ECode ecOfTypes = methods[i]->GetParameterTypes(&typesHeld);
        Array<IClass*> types;
        if (typesHeld != nullptr) {
            types = *typesHeld;
            delete typesHeld;
        }
        if (FAILED(ecOfTypes)) {
            /*
             * A parameter whose type belongs to another component has no class
             * object here, and the method answers that it cannot hand one over
             * rather than handing over another.
             */
            notAnswered++;
            continue;
        }

        /*
         * What the method answers is the types of its [in] parameters, which
         * is what a Java method takes in; the ones its caller gets back are
         * the out parameters and are not among them.
         */
        Integer number = 0;
        ASSERT_EQ(NOERROR, metaMethod->GetParameterNumber(number));

        Integer taken = 0;
        for (Integer j = 0; j < number; j++) {
            AutoPtr<IMetaParameter> parameter;
            ASSERT_EQ(NOERROR, metaMethod->GetParameter(j, parameter));
            if (parameter == nullptr) {
                continue;
            }

            IOAttribute attribute = IOAttribute::UNKNOWN;
            ASSERT_EQ(NOERROR, parameter->GetIOAttribute(attribute));
            if (attribute != IOAttribute::IN) {
                continue;
            }

            AutoPtr<IMetaType> metaType;
            ASSERT_EQ(NOERROR, parameter->GetType(metaType));
            if (metaType == nullptr) {
                continue;
            }

            AutoPtr<IClass> bridged;
            ECode ec = klass->GetClassOf(metaType, bridged);
            EXPECT_EQ(NOERROR, ec);
            ASSERT_TRUE(bridged != nullptr);

            EXPECT_LT(taken, types.GetLength());
            EXPECT_TRUE(SameClass(bridged.Get(), types[taken]))
                    << "the " << taken << "th taken parameter of method " << i;
            taken++;
            compared++;
        }
        EXPECT_EQ(types.GetLength(), taken)
                << "method " << i << " answers one type for every [in] parameter";
    }
    EXPECT_GT(compared, 0) << "the interface has methods with parameters";

    /*
     * The ones that could not answer name a type of another component - the
     * metadata of a method of this component may name one - and a class object
     * of a type this component does not hold is one it cannot hand over.
     */
    EXPECT_GT(notAnswered, 0) << "some of them name a type of another component";

    /*
     * One method whose parameter is of this component, found by its name:
     * GetPrimitiveClass takes the name of a built-in type, and that bridges.
     */
    AutoPtr<IMethod> picked;
    for (Integer i = 0; i < methods.GetLength(); i++) {
        AutoPtr<IMetaMethod> one;
        ASSERT_EQ(NOERROR, methods[i]->GetMetadata(one));
        if (one == nullptr) {
            continue;
        }
        String oneName;
        ASSERT_EQ(NOERROR, one->GetName(oneName));
        if (oneName.Equals(String("GetPrimitiveClass"))) {
            picked = methods[i];
            break;
        }
    }
    ASSERT_TRUE(picked != nullptr) << "the interface answers one by that name";

    Array<IClass*>* pickedHeld = nullptr;
    ASSERT_EQ(NOERROR, picked->GetParameterTypes(&pickedHeld));
    Array<IClass*> pickedTypes;
    if (pickedHeld != nullptr) {
        pickedTypes = *pickedHeld;
        delete pickedHeld;
    }
    ASSERT_EQ(1, pickedTypes.GetLength());

    AutoPtr<IMetaMethod> metaOfPicked;
    ASSERT_EQ(NOERROR, picked->GetMetadata(metaOfPicked));
    ASSERT_TRUE(metaOfPicked != nullptr);

    Integer takenOfPicked = 0;
    Integer numberOfPicked = 0;
    ASSERT_EQ(NOERROR, metaOfPicked->GetParameterNumber(numberOfPicked));
    for (Integer i = 0; i < numberOfPicked; i++) {
        AutoPtr<IMetaParameter> parameter;
        ASSERT_EQ(NOERROR, metaOfPicked->GetParameter(i, parameter));
        if (parameter == nullptr) {
            continue;
        }

        IOAttribute attribute = IOAttribute::UNKNOWN;
        ASSERT_EQ(NOERROR, parameter->GetIOAttribute(attribute));
        if (attribute != IOAttribute::IN) {
            continue;
        }

        AutoPtr<IMetaType> metaType;
        ASSERT_EQ(NOERROR, parameter->GetType(metaType));
        ASSERT_TRUE(metaType != nullptr);

        AutoPtr<IClass> bridged;
        EXPECT_EQ(NOERROR, klass->GetClassOf(metaType, bridged));
        ASSERT_TRUE(bridged != nullptr);
        EXPECT_LT(takenOfPicked, pickedTypes.GetLength());
        EXPECT_TRUE(SameClass(bridged.Get(), pickedTypes[takenOfPicked]))
                << "the name of a built-in type is a text";
        takenOfPicked++;
    }
    EXPECT_EQ(1, takenOfPicked);

    // a type that is not there is refused rather than answered
    AutoPtr<IClass> nothing;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            klass->GetClassOf(nullptr, nothing));
    EXPECT_TRUE(nothing == nullptr);

    // an array of a built-in type is the array class of it
    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);
    AutoPtr<IClass> builtIn;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Char"), builtIn));
    ASSERT_TRUE(builtIn != nullptr);
    AutoPtr<IClass> array;
    ASSERT_EQ(NOERROR, any->GetArrayClass(builtIn, array));
    ASSERT_TRUE(array != nullptr);
    AutoPtr<IClass> component;
    EXPECT_EQ(NOERROR, array->GetComponentType(component));
    EXPECT_TRUE(SameClass(component.Get(), builtIn.Get()));
}




/**
 * One list of members, asked two ways: everything GetMethods holds is found
 * again by GetMethod with the name it answers and the types it takes, and what
 * is found is that method - the round trip a caller that knows the name it is
 * looking for walks.
 */
static Boolean SameTypes(
    /* [in] */ const Array<IClass*>& one,
    /* [in] */ const Array<IClass*>& other)
{
    if (one.GetLength() != other.GetLength()) {
        return false;
    }

    for (Integer i = 0; i < one.GetLength(); i++) {
        if (!SameClass(one[i], other[i])) {
            return false;
        }
    }

    return true;
}

static void ExpectEveryMethodIsFoundByItsTypes(
    /* [in] */ IClass* klass,
    /* [in, out] */ Integer& found,
    /* [in, out] */ Integer& skipped)
{
    Array<IMethod*>* held = nullptr;
    ASSERT_EQ(NOERROR, klass->GetMethods(&held));
    Array<IMethod*> methods;
    if (held != nullptr) {
        methods = *held;
        delete held;
    }
    EXPECT_GT(methods.GetLength(), 0);

    for (Integer i = 0; i < methods.GetLength(); i++) {
        AutoPtr<IMetaMethod> metaMethod;
        ASSERT_EQ(NOERROR, methods[i]->GetMetadata(metaMethod));
        ASSERT_TRUE(metaMethod != nullptr);

        String name;
        ASSERT_EQ(NOERROR, metaMethod->GetName(name));
        EXPECT_FALSE(name.IsEmpty());

        Array<IClass*>* typesHeld = nullptr;
        ECode ecOfTypes = methods[i]->GetParameterTypes(&typesHeld);
        Array<IClass*> types;
        if (typesHeld != nullptr) {
            types = *typesHeld;
            delete typesHeld;
        }
        if (FAILED(ecOfTypes)) {
            skipped++;
            continue;
        }

        AutoPtr<IMethod> asked;
        ECode ec = klass->GetMethod(name, types, asked);
        EXPECT_EQ(NOERROR, ec) << name.string()
                << " is in the list but is not found by its name and types";
        if (FAILED(ec) || asked == nullptr) {
            continue;
        }

        /*
         * More than one method may answer to the same name and the same types
         * when only what they hand back differs, so what is asked is that the
         * one answered with is of them: the same name and the same types.
         */
        String askedName;
        EXPECT_EQ(NOERROR, asked->GetName(askedName));
        EXPECT_TRUE(askedName.Equals(name))
                << name.string() << " answered with " << askedName.string();

        Array<IClass*>* askedHeld = nullptr;
        EXPECT_EQ(NOERROR, asked->GetParameterTypes(&askedHeld));
        Array<IClass*> askedTypes;
        if (askedHeld != nullptr) {
            askedTypes = *askedHeld;
            delete askedHeld;
        }
        EXPECT_TRUE(SameTypes(askedTypes, types))
                << name.string() << " answered with another set of types";
        found++;
    }
}

TEST(ClassTest, TestEveryMethodIsFoundByTheTypesItTakes)
{
    Integer found = 0;
    Integer skipped = 0;

    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);
    ExpectEveryMethodIsFoundByItsTypes(coclass, found, skipped);

    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);
    ExpectEveryMethodIsFoundByItsTypes(intf, found, skipped);

    EXPECT_GT(found, 0) << "the lists answer something";
    EXPECT_GT(skipped, 0) << "some of them take a type of another component";

    // and a name that is not there is refused rather than answered
    Array<IClass*> noTypes(0);
    AutoPtr<IMethod> nothing;
    EXPECT_EQ(como::E_NOT_FOUND_EXCEPTION,
            intf->GetMethod(String("no such method"), noTypes, nothing));
    EXPECT_TRUE(nothing == nullptr);
}


/**
 * The same round trip over every coclass of the component: what each list
 * holds is found again by the name it answers and the types it takes. Nothing
 * of the metadata is picked out by hand here, so an overload or a method with
 * an odd shape anywhere in the component is walked as well.
 */
TEST(ClassTest, TestEveryMethodOfEveryTypeIsFoundByNameAndType)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    ASSERT_GT(coclassNumber, 0);

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer found = 0;
    Integer skipped = 0;
    Integer classes = 0;

    for (Integer i = 0; i < coclassNumber; i++) {
        if (coclasses[i] == nullptr) {
            continue;
        }

        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(coclasses[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }

        String name;
        EXPECT_EQ(NOERROR, klass->GetName(name));
        EXPECT_FALSE(name.IsEmpty()) << "coclass " << i << " has a name";

        ExpectEveryMethodIsFoundByItsTypes(klass, found, skipped);
        classes++;
    }

    EXPECT_GT(classes, 100) << "the component has its coclasses";
    EXPECT_GT(found, 1000) << "and their methods are found again";
}


/**
 * The same over every interface of the component. An interface is where the
 * methods of the metadata live, so this one walks the lists the coclasses are
 * built out of rather than the ones they answer with.
 */
TEST(ClassTest, TestEveryMethodOfEveryInterfaceIsFoundByNameAndType)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, component->GetInterfaceNumber(interfaceNumber));
    ASSERT_GT(interfaceNumber, 0);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, component->GetAllInterfaces(interfaces));

    Integer found = 0;
    Integer skipped = 0;
    Integer classes = 0;

    for (Integer i = 0; i < interfaceNumber; i++) {
        if (interfaces[i] == nullptr) {
            continue;
        }

        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(interfaces[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }

        String name;
        EXPECT_EQ(NOERROR, klass->GetName(name));
        EXPECT_FALSE(name.IsEmpty()) << "interface " << i << " has a name";

        ExpectEveryMethodIsFoundByItsTypes(klass, found, skipped);
        classes++;
    }

    EXPECT_GT(classes, 100) << "the component has its interfaces";
    EXPECT_GT(found, 1000) << "and their methods are found again";
}

/**
 * And over the constructors: the types a class says it is built out of are the
 * ones that find that constructor again.
 */
TEST(ClassTest, TestEveryConstructorIsFoundByTheTypesItTakes)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    ASSERT_GT(coclassNumber, 0);

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer found = 0;
    Integer classes = 0;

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

        if (constructors.GetLength() > 0) {
            classes++;
        }

        for (Integer j = 0; j < constructors.GetLength(); j++) {
            Array<IClass*>* typesHeld = nullptr;
            if (FAILED(constructors[j]->GetParameterTypes(&typesHeld))) {
                continue;
            }
            Array<IClass*> types;
            if (typesHeld != nullptr) {
                types = *typesHeld;
                delete typesHeld;
            }

            AutoPtr<IConstructor> asked;
            ECode ec = klass->GetConstructor(types, asked);
            EXPECT_EQ(NOERROR, ec) << "a constructor is in the list but is not found "
                    "by the types it takes";
            if (FAILED(ec) || asked == nullptr) {
                continue;
            }

            Array<IClass*>* askedHeld = nullptr;
            EXPECT_EQ(NOERROR, asked->GetParameterTypes(&askedHeld));
            Array<IClass*> askedTypes;
            if (askedHeld != nullptr) {
                askedTypes = *askedHeld;
                delete askedHeld;
            }
            EXPECT_TRUE(SameTypes(askedTypes, types))
                    << "the constructor answered with another set of types";
            found++;
        }
    }

    EXPECT_GT(classes, 100) << "the component has its coclasses";
    EXPECT_GT(found, 100) << "and their constructors are found again";
}

static String SignatureOfConstructor(
    /* [in] */ IConstructor* constructor)
{
    AutoPtr<IMetaConstructor> metaConstructor;
    if (constructor == nullptr ||
            FAILED(constructor->GetMetadata(metaConstructor)) ||
            metaConstructor == nullptr) {
        return String();
    }

    String signature;
    EXPECT_EQ(NOERROR, metaConstructor->GetSignature(signature));
    return signature;
}

/**
 * Every way of making a coclass has one and the same name, so the signature
 * is what a caller has to give to reach one: it is what the metadata tells the
 * overloads apart by, and it is the question that does not depend on working
 * out the types the constructor takes - a constructor whose parameter type
 * belongs to another component has no class object here at all, and asking
 * with types cannot answer for that one.
 */
TEST(ClassTest, TestEveryConstructorIsFoundByItsSignature)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    ASSERT_GT(coclassNumber, 0);

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer ways = 0;
    Integer found = 0;
    Integer declared = 0;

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
            String signature = SignatureOfConstructor(constructors[j]);
            EXPECT_FALSE(signature.IsEmpty()) << "a constructor has a signature";
            ways++;

            AutoPtr<IConstructor> asked;
            ECode ec = klass->GetConstructor(signature, asked);
            EXPECT_EQ(NOERROR, ec) << signature.string()
                    << " is in the list but is not found by its signature";
            if (FAILED(ec) || asked == nullptr) {
                continue;
            }

            EXPECT_TRUE(SignatureOfConstructor(asked).Equals(signature))
                    << signature.string() << " was answered with another signature";
            found++;

            AutoPtr<IConstructor> byDeclaration;
            EXPECT_EQ(NOERROR,
                    klass->GetDeclaredConstructor(signature, byDeclaration));
            if (byDeclaration != nullptr) {
                EXPECT_TRUE(SignatureOfConstructor(byDeclaration).Equals(signature));
                declared++;
            }
        }
    }

    EXPECT_GT(ways, 300) << "the component has its constructors";
    EXPECT_EQ(ways, found) << "and every one of them is found by its signature";
    EXPECT_EQ(ways, declared) << "and by the same question asked as declared";
}

/**
 * The two ways of making a thread group, told apart by their signatures: one
 * asks for nothing and the other for a name, and the two questions - the one
 * with an empty list of types and the one with the signature of the default
 * constructor - reach the same one.
 */
TEST(ClassTest, TestAConstructorIsAskedForByItsSignature)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, component->GetCoclass(String("como::core::CThreadGroup"),
            metaCoclass));
    ASSERT_TRUE(metaCoclass != nullptr);

    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass));
    ASSERT_TRUE(klass != nullptr);

    Array<IConstructor*>* held = nullptr;
    ASSERT_EQ(NOERROR, klass->GetConstructors(&held));
    Array<IConstructor*> constructors;
    if (held != nullptr) {
        constructors = *held;
        delete held;
    }
    ASSERT_GE(constructors.GetLength(), 2) << "a thread group is made two ways";

    String askingNothing = SignatureOfConstructor(constructors[0]);
    String askingForAName = SignatureOfConstructor(constructors[1]);
    EXPECT_FALSE(askingNothing.Equals(askingForAName));
    EXPECT_FALSE(askingNothing.IsEmpty());
    EXPECT_FALSE(askingForAName.IsEmpty());

    AutoPtr<IConstructor> bySignature;
    EXPECT_EQ(NOERROR, klass->GetConstructor(askingForAName, bySignature));
    ASSERT_TRUE(bySignature != nullptr);
    EXPECT_TRUE(SignatureOfConstructor(bySignature).Equals(askingForAName));

    AutoPtr<IConstructor> byTypes;
    Array<IClass*> noTypes(0);
    EXPECT_EQ(NOERROR, klass->GetConstructor(noTypes, byTypes));
    ASSERT_TRUE(byTypes != nullptr);
    EXPECT_TRUE(SignatureOfConstructor(byTypes).Equals(askingNothing))
            << "an empty list of types asks for the one that asks for nothing";

    // a signature the class does not declare is not a constructor of it
    AutoPtr<IConstructor> nothing;
    EXPECT_EQ(como::E_NOT_FOUND_EXCEPTION,
            klass->GetConstructor(String("(ZZZ)E"), nothing));
    EXPECT_EQ(nullptr, nothing.Get());
}

/**
 * A coclass that declares no constructor is still made somehow: CDL gives it
 * the default one, which asks for nothing, and that is the only way of making
 * it there is. What answers for it is the class object's own CreateObject -
 * attaching the metadata and asking it back are no ways of making an object,
 * and reporting them as such answered three constructors where there is one.
 */
TEST(ClassTest, TestACoclassThatDeclaresNoConstructorHasTheDefaultOne)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, component->GetCoclass(String("como::core::CCharacter"),
            metaCoclass));
    ASSERT_TRUE(metaCoclass != nullptr);

    Integer number = -1;
    EXPECT_EQ(NOERROR, metaCoclass->GetConstructorNumber(number));
    EXPECT_EQ(1, number) << "a coclass that declares none has the default one";

    AutoPtr<IMetaConstructor> constructor;
    EXPECT_EQ(NOERROR, metaCoclass->GetConstructor(String("()E"), constructor));
    ASSERT_TRUE(constructor != nullptr);

    String signature;
    EXPECT_EQ(NOERROR, constructor->GetSignature(signature));
    EXPECT_STREQ("()E", signature.string());

    Boolean isDefault = false;
    EXPECT_EQ(NOERROR, constructor->IsDefault(isDefault));
    EXPECT_TRUE(isDefault);

    // and it is a way of making one: it asks for nothing and the object comes
    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass));
    ASSERT_TRUE(klass != nullptr);

    AutoPtr<IConstructor> bySignature;
    EXPECT_EQ(NOERROR, klass->GetConstructor(String("()E"), bySignature));
    ASSERT_TRUE(bySignature != nullptr);

    Array<IClass*>* typesHeld = nullptr;
    EXPECT_EQ(NOERROR, bySignature->GetParameterTypes(&typesHeld));
    Array<IClass*> types;
    if (typesHeld != nullptr) {
        types = *typesHeld;
        delete typesHeld;
    }
    EXPECT_EQ(0, types.GetLength()) << "the default constructor asks for nothing";

    AutoPtr<IInterface> made;
    EXPECT_EQ(NOERROR, bySignature->NewInstance(nullptr, made));
    ASSERT_TRUE(made != nullptr) << "the default constructor makes the object";
    AutoPtr<ICharacter> asCharacter = ICharacter::Probe(made);
    EXPECT_TRUE(asCharacter != nullptr) << "what was made is a character";
}


/**
 * The three names of a type, and the text of it, all saying the same thing.
 */
static void ExpectTheNamesAgree(
    /* [in] */ IClass* klass)
{
    String name;
    ASSERT_EQ(NOERROR, klass->GetName(name));
    ASSERT_FALSE(name.IsEmpty());

    /*
     * The name of a type is the leaf of its declaration: the namespace it
     * is in is answered by GetNamespace, and java says the same of
     * Class#getSimpleName.
     */
    EXPECT_LT(name.IndexOf(String("::")), 0)
            << "the name " << name.string() << " carries a namespace";

    String simple;
    EXPECT_EQ(NOERROR, klass->GetSimpleName(simple));
    Integer leaf = name.LastIndexOf(String("::"));
    String leafName = (leaf >= 0) ? name.Substring(leaf + 2) : name;
    EXPECT_TRUE(simple.Equals(leafName)) << name.string() << " is simple as "
            << simple.string() << " and its leaf is " << leafName.string();

    AutoPtr<IType> asType = IType::Probe(klass);
    ASSERT_TRUE(asType != nullptr);
    String typeName;
    EXPECT_EQ(NOERROR, asType->GetTypeName(typeName));
    EXPECT_TRUE(typeName.Equals(name)) << "the type name of " << name.string()
            << " is " << typeName.string();

    String text;
    EXPECT_EQ(NOERROR, klass->ToString(text));
    EXPECT_FALSE(text.IsEmpty()) << name.string() << " has no text";
    EXPECT_GE(text.IndexOf(name), 0) << "the text " << text.string()
            << " does not name " << name.string();
}


/**
 * What is assignable from what, over every coclass and every interface it
 * serves: a type takes itself, an interface takes the classes that serve it and
 * the ones that serve a type it extends, and a class takes none of them.
 */
TEST(ClassTest, TestWhatIsAssignableOnlyGoesOneWay)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer checked = 0;
    Integer classes = 0;

    for (Integer i = 0; i < coclassNumber; i++) {
        if (coclasses[i] == nullptr) {
            continue;
        }

        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(coclasses[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }
        classes++;

        String name;
        EXPECT_EQ(NOERROR, klass->GetName(name));

        Boolean takes = false;
        EXPECT_EQ(NOERROR, klass->IsAssignableFrom(klass, takes));
        EXPECT_TRUE(takes) << name.string() << " does not take itself";

        std::vector<AutoPtr<IClass>> interfaces;
        CollectInterfaces(klass, interfaces);
        EXPECT_GT(interfaces.size(), 0) << name.string() << " serves no interface";

        for (size_t j = 0; j < interfaces.size(); j++) {
            String intfName;
            EXPECT_EQ(NOERROR, interfaces[j]->GetName(intfName));

            EXPECT_EQ(NOERROR, interfaces[j]->IsAssignableFrom(klass, takes));
            EXPECT_TRUE(takes) << intfName.string() << " does not take "
                    << name.string() << ", which serves it";

            EXPECT_EQ(NOERROR, klass->IsAssignableFrom(interfaces[j].Get(), takes));
            EXPECT_FALSE(takes) << name.string() << " takes " << intfName.string()
                    << ", and a class takes none of its interfaces";

            checked++;
        }
    }

    EXPECT_GT(classes, 100) << "the component has its coclasses";
    EXPECT_GT(checked, 500) << "and they serve their interfaces";

    // and two types of no relation to each other take neither
    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);
    AutoPtr<IClass> integer;
    AutoPtr<IClass> longType;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), integer));
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Long"), longType));

    Boolean takes = true;
    EXPECT_EQ(NOERROR, integer->IsAssignableFrom(longType, takes));
    EXPECT_FALSE(takes) << "a Long is no Integer";
    EXPECT_EQ(NOERROR, longType->IsAssignableFrom(integer, takes));
    EXPECT_FALSE(takes) << "an Integer is no Long";
    EXPECT_EQ(NOERROR, integer->IsAssignableFrom(integer, takes));
    EXPECT_TRUE(takes);

    // nothing is assignable from nothing, and nothing takes nothing
    AutoPtr<IClass> nothing;
    EXPECT_EQ(NOERROR, integer->IsAssignableFrom(nullptr, takes));
    EXPECT_FALSE(takes);
}

/**
 * The names a type answers with say the same thing: the simple one is the leaf
 * of the full one, and the type name of a type that is no array is the full
 * one.
 */
TEST(ClassTest, TestTheNamesOfEveryTypeAgree)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, component->GetInterfaceNumber(interfaceNumber));

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));
    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, component->GetAllInterfaces(interfaces));

    Integer checked = 0;

    for (Integer i = 0; i < coclassNumber; i++) {
        if (coclasses[i] == nullptr) {
            continue;
        }
        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(coclasses[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }
        ExpectTheNamesAgree(klass);
        checked++;
    }

    for (Integer i = 0; i < interfaceNumber; i++) {
        if (interfaces[i] == nullptr) {
            continue;
        }
        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(interfaces[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }
        ExpectTheNamesAgree(klass);
        checked++;
    }

    EXPECT_GT(checked, 200) << "the component has its types";

    // the leaf of a name is what the simple one is, and an array says so
    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);
    AutoPtr<IClass> array;
    AutoPtr<IClass> integer;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), integer));
    ASSERT_EQ(NOERROR, any->GetArrayClass(integer, array));

    AutoPtr<IType> asType = IType::Probe(array.Get());
    ASSERT_TRUE(asType != nullptr);
    String name;
    EXPECT_EQ(NOERROR, asType->GetTypeName(name));
    EXPECT_STREQ("Integer[]", name.string());

    String simple;
    EXPECT_EQ(NOERROR, array->GetSimpleName(simple));
    EXPECT_STREQ("Integer[]", simple.string());
}


/**
 * The constants of every interface, found again by the name they answer with -
 * and a class that declares methods declares some of what it answers with,
 * never anything else.
 */
TEST(ClassTest, TestEveryFieldAndMethodOfEveryTypeIsReachable)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, component->GetInterfaceNumber(interfaceNumber));

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));
    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, component->GetAllInterfaces(interfaces));

    Integer fieldsFound = 0;
    Integer classesWithFields = 0;
    Integer declaredInAll = 0;

    for (Integer pass = 0; pass < 2; pass++) {
        Integer number = (pass == 0) ? coclassNumber : interfaceNumber;

        for (Integer i = 0; i < number; i++) {
            AutoPtr<IClass> klass;
            bool made = (pass == 0)
                    ? (nullptr != coclasses[i] && SUCCEEDED(CClass::New(
                            coclasses[i], IID_IClass, (IInterface**)&klass)))
                    : (nullptr != interfaces[i] && SUCCEEDED(CClass::New(
                            interfaces[i], IID_IClass, (IInterface**)&klass)));
            if (!made || klass == nullptr) {
                continue;
            }

            String className;
            EXPECT_EQ(NOERROR, klass->GetName(className));

            // what it answers with holds what it declares
            Array<IMethod*>* allHeld = nullptr;
            ASSERT_EQ(NOERROR, klass->GetMethods(&allHeld));
            Array<IMethod*> all;
            if (allHeld != nullptr) {
                all = *allHeld;
                delete allHeld;
            }

            Array<IMethod*>* declaredHeld = nullptr;
            EXPECT_EQ(NOERROR, klass->GetDeclaredMethods(&declaredHeld));
            Array<IMethod*> declared;
            if (declaredHeld != nullptr) {
                declared = *declaredHeld;
                delete declaredHeld;
            }
            EXPECT_LE(declared.GetLength(), all.GetLength()) << className.string();

            for (Integer j = 0; j < declared.GetLength(); j++) {
                AutoPtr<IMember> member = IMember::Probe(declared[j]);
                ASSERT_TRUE(member != nullptr);

                /*
                 * The two lists are built separately, so what is compared is
                 * the name and the signature rather than the object: two
                 * calls make two CMethod objects of the same method.
                 */
                String declaredName = NameOf(member);
                String declaredSignature = SignatureOf(declared[j]);
                Boolean among = false;
                for (Integer k = 0; k < all.GetLength(); k++) {
                    AutoPtr<IMember> one = IMember::Probe(all[k]);
                    if (one == nullptr || !NameOf(one).Equals(declaredName)) {
                        continue;
                    }
                    if (SignatureOf(all[k]).Equals(declaredSignature)) {
                        among = true;
                        break;
                    }
                }
                EXPECT_TRUE(among) << NameOf(member).string()
                        << " is declared by " << className.string()
                        << " and is not among what it answers with";
                declaredInAll++;
            }

            // the constants of it, found again by their names
            Array<IField*>* fieldsHeld = nullptr;
            EXPECT_EQ(NOERROR, klass->GetFields(&fieldsHeld));
            Array<IField*> fields;
            if (fieldsHeld != nullptr) {
                fields = *fieldsHeld;
                delete fieldsHeld;
            }
            if (fields.GetLength() > 0) {
                classesWithFields++;
            }

            for (Integer j = 0; j < fields.GetLength(); j++) {
                AutoPtr<IMember> member = IMember::Probe(fields[j]);
                ASSERT_TRUE(member != nullptr) << "a field is a member";
                String name = NameOf(member);
                EXPECT_FALSE(name.IsEmpty());

                AutoPtr<IField> asked;
                ECode ec = klass->GetField(name, asked);
                EXPECT_EQ(NOERROR, ec) << name.string() << " is in the list of "
                        << className.string() << " and is not found by its name";
                if (FAILED(ec) || asked == nullptr) {
                    continue;
                }

                AutoPtr<IMember> found = IMember::Probe(asked);
                ASSERT_TRUE(found != nullptr);
                EXPECT_TRUE(NameOf(found).Equals(name));
                fieldsFound++;
            }
        }
    }

    EXPECT_GT(classesWithFields, 20) << "the interfaces of the component hold constants";
    EXPECT_GT(fieldsFound, 100) << "and they are found again";
    EXPECT_GT(declaredInAll, 500) << "and the methods declared are among the ones answered";
}


/**
 * The modifiers of the three kinds of type that are neither a coclass nor an
 * interface: java answers public abstract final for a built-in type and for an
 * array, and public final enum for an enumeration of its own.
 */
TEST(ClassTest, TestTheModifiersOfABuiltInTypeAnArrayAndAnEnumeration)
{
    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);

    AutoPtr<IClass> integer;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), integer));
    ASSERT_TRUE(integer != nullptr);
    AutoPtr<IClass> array;
    ASSERT_EQ(NOERROR, any->GetArrayClass(integer, array));
    ASSERT_TRUE(array != nullptr);

    IClass* both[2] = { integer.Get(), array.Get() };
    const char* what[2] = { "a built-in type", "an array" };

    for (Integer i = 0; i < 2; i++) {
        Integer modifiers = 0;
        EXPECT_EQ(NOERROR, both[i]->GetModifiers(modifiers));
        EXPECT_NE(0, modifiers & IModifier::PUBLIC) << what[i] << " is public";
        EXPECT_NE(0, modifiers & IModifier::ABSTRACT) << what[i] << " is abstract";
        EXPECT_NE(0, modifiers & IModifier::FINAL) << what[i] << " is final";
        EXPECT_EQ(0, modifiers & IModifier::INTERFACE) << what[i] << " is no interface";
        EXPECT_EQ(0, modifiers & IModifier::ENUM) << what[i] << " is no enumeration";
    }

    // an enumeration of the component
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer enumerationNumber = 0;
    ASSERT_EQ(NOERROR, component->GetEnumerationNumber(enumerationNumber));
    ASSERT_GT(enumerationNumber, 0) << "the component has its enumerations";

    Array<IMetaEnumeration*> enumerations(enumerationNumber);
    ASSERT_EQ(NOERROR, component->GetAllEnumerations(enumerations));

    AutoPtr<IClass> ofTheEnumeration;
    for (Integer i = 0; i < enumerationNumber; i++) {
        if (enumerations[i] != nullptr && SUCCEEDED(CClass::New(
                enumerations[i], IID_IClass, (IInterface**)&ofTheEnumeration))) {
            break;
        }
    }
    ASSERT_TRUE(ofTheEnumeration != nullptr);

    String name;
    EXPECT_EQ(NOERROR, ofTheEnumeration->GetName(name));
    EXPECT_FALSE(name.IsEmpty());

    Integer modifiers = 0;
    EXPECT_EQ(NOERROR, ofTheEnumeration->GetModifiers(modifiers));
    EXPECT_NE(0, modifiers & IModifier::PUBLIC) << "an enumeration is public";
    EXPECT_NE(0, modifiers & IModifier::FINAL) << "and final";
    EXPECT_NE(0, modifiers & IModifier::ENUM) << "and marked as one";
    EXPECT_EQ(0, modifiers & IModifier::ABSTRACT) << "and not abstract";
}


/**
 * The questions only one kind of type answers yes to, asked of all five kinds.
 */
TEST(ClassTest, TestTheQuestionsOnlyOneKindOfTypeAnswersYesTo)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);
    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);

    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);
    AutoPtr<IClass> builtIn;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), builtIn));
    ASSERT_TRUE(builtIn != nullptr);
    AutoPtr<IClass> array;
    ASSERT_EQ(NOERROR, any->GetArrayClass(builtIn, array));
    ASSERT_TRUE(array != nullptr);

    Integer enumNumber = 0;
    ASSERT_EQ(NOERROR, component->GetEnumerationNumber(enumNumber));
    ASSERT_GT(enumNumber, 0);
    Array<IMetaEnumeration*> enums(enumNumber);
    ASSERT_EQ(NOERROR, component->GetAllEnumerations(enums));
    AutoPtr<IClass> ofEnum;
    for (Integer i = 0; i < enumNumber; i++) {
        if (enums[i] != nullptr && SUCCEEDED(CClass::New(
                enums[i], IID_IClass, (IInterface**)&ofEnum))) {
            break;
        }
    }
    ASSERT_TRUE(ofEnum != nullptr);

    struct Shape
    {
        IClass* klass;
        const char* what;
        Boolean isInterface;
        Boolean isArray;
        Boolean isPrimitive;
        Boolean isEnum;
    };
    Shape shapes[5] = {
        { coclass.Get(), "a coclass",     false, false, false, false },
        { intf.Get(),    "an interface",  true,  false, false, false },
        { builtIn.Get(), "a built-in type", false, false, true, false },
        { array.Get(),   "an array",      false, true,  false, false },
        { ofEnum.Get(),  "an enumeration", false, false, false, true },
    };

    for (Integer i = 0; i < 5; i++) {
        Boolean result = true;

        EXPECT_EQ(NOERROR, shapes[i].klass->IsInterface(result));
        EXPECT_EQ(shapes[i].isInterface, result) << shapes[i].what;

        EXPECT_EQ(NOERROR, shapes[i].klass->IsArray(result));
        EXPECT_EQ(shapes[i].isArray, result) << shapes[i].what;

        EXPECT_EQ(NOERROR, shapes[i].klass->IsPrimitive(result));
        EXPECT_EQ(shapes[i].isPrimitive, result) << shapes[i].what;

        EXPECT_EQ(NOERROR, shapes[i].klass->IsEnum(result));
        EXPECT_EQ(shapes[i].isEnum, result) << shapes[i].what;

        // nothing of CDL is an annotation, an anonymous, a local, a member or
        // a synthetic class
        EXPECT_EQ(NOERROR, shapes[i].klass->IsAnnotation(result));
        EXPECT_FALSE(result) << shapes[i].what << " is no annotation";
        EXPECT_EQ(NOERROR, shapes[i].klass->IsAnonymousClass(result));
        EXPECT_FALSE(result) << shapes[i].what;
        EXPECT_EQ(NOERROR, shapes[i].klass->IsLocalClass(result));
        EXPECT_FALSE(result) << shapes[i].what;
        EXPECT_EQ(NOERROR, shapes[i].klass->IsMemberClass(result));
        EXPECT_FALSE(result) << shapes[i].what;
        EXPECT_EQ(NOERROR, shapes[i].klass->IsSynthetic(result));
        EXPECT_FALSE(result) << shapes[i].what;

        // and nothing of it asks for assertions to be enabled
        EXPECT_EQ(NOERROR, shapes[i].klass->DesiredAssertionStatus(result));
        EXPECT_FALSE(result) << shapes[i].what;

        String text;
        EXPECT_EQ(NOERROR, shapes[i].klass->ToGenericString(text));
        EXPECT_FALSE(text.IsEmpty()) << shapes[i].what << " has no generic text";
    }

    // the interfaces described are the interfaces answered, described
    Array<IClass*>* held = nullptr;
    ASSERT_EQ(NOERROR, coclass->GetInterfaces(&held));
    Array<IClass*> interfaces;
    if (held != nullptr) {
        interfaces = *held;
        delete held;
    }
    Array<IType*>* describedHeld = nullptr;
    ASSERT_EQ(NOERROR, coclass->GetGenericInterfaces(&describedHeld));
    Array<IType*> described;
    if (describedHeld != nullptr) {
        described = *describedHeld;
        delete describedHeld;
    }
    EXPECT_EQ(interfaces.GetLength(), described.GetLength());
    for (Integer i = 0; i < described.GetLength(); i++) {
        AutoPtr<IType> asType = IType::Probe(interfaces[i]);
        ASSERT_TRUE(asType != nullptr);
        String one;
        String other;
        EXPECT_EQ(NOERROR, asType->GetTypeName(one));
        ASSERT_TRUE(described[i] != nullptr);
        EXPECT_EQ(NOERROR, described[i]->GetTypeName(other));
        EXPECT_TRUE(one.Equals(other)) << "interface " << i << " is described as "
                << other.string() << " and answered as " << one.string();
    }
}

/**
 * The constants of an enumeration, and none at all for a type that is no
 * enumeration.
 */
TEST(ClassTest, TestTheConstantsOfAnEnumeration)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer enumNumber = 0;
    ASSERT_EQ(NOERROR, component->GetEnumerationNumber(enumNumber));
    ASSERT_GT(enumNumber, 0);

    Array<IMetaEnumeration*> enums(enumNumber);
    ASSERT_EQ(NOERROR, component->GetAllEnumerations(enums));

    Integer asked = 0;
    for (Integer i = 0; i < enumNumber && asked < 5; i++) {
        if (enums[i] == nullptr) {
            continue;
        }

        AutoPtr<IClass> ofEnum;
        if (FAILED(CClass::New(enums[i], IID_IClass, (IInterface**)&ofEnum)) ||
                ofEnum == nullptr) {
            continue;
        }

        AutoPtr<IMetaEnumeration> metaEnumeration;
        EXPECT_EQ(NOERROR, ofEnum->GetEnumeration(metaEnumeration));
        ASSERT_TRUE(metaEnumeration != nullptr) << "an enumeration answers the metadata of it";

        Integer number = 0;
        ASSERT_EQ(NOERROR, metaEnumeration->GetEnumeratorNumber(number));
        EXPECT_GT(number, 0);

        Array<IMetaEnumerator*>* held = nullptr;
        EXPECT_EQ(NOERROR, ofEnum->GetEnumConstants(&held));
        ASSERT_TRUE(held != nullptr) << "an enumeration has its constants";
        Array<IMetaEnumerator*> constants = *held;
        delete held;

        EXPECT_EQ(number, constants.GetLength());
        for (Integer j = 0; j < constants.GetLength(); j++) {
            ASSERT_TRUE(constants[j] != nullptr);
            String name;
            EXPECT_EQ(NOERROR, constants[j]->GetName(name));
            EXPECT_FALSE(name.IsEmpty()) << "constant " << j << " of enumeration " << i;
        }
        asked++;
    }
    EXPECT_GT(asked, 0) << "the component has its enumerations";

    // a type that is no enumeration answers nothing at all
    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);
    Array<IMetaEnumerator*>* noneHeld = nullptr;
    EXPECT_EQ(NOERROR, coclass->GetEnumConstants(&noneHeld));
    EXPECT_TRUE(noneHeld == nullptr)
            << "java answers null for a class that is no enumeration, not an empty array";

    AutoPtr<IMetaEnumeration> none;
    EXPECT_EQ(NOERROR, coclass->GetEnumeration(none));
    EXPECT_TRUE(none == nullptr);

    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);
    AutoPtr<IClass> builtIn;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Long"), builtIn));
    Array<IMetaEnumerator*>* ofBuiltIn = nullptr;
    EXPECT_EQ(NOERROR, builtIn->GetEnumConstants(&ofBuiltIn));
    EXPECT_TRUE(ofBuiltIn == nullptr);
}

/**
 * An object of a coclass made through the default constructor of it: CClass
 * declares one, so a class object of CClass makes one.
 */
TEST(ClassTest, TestANewInstanceIsMadeThroughItsDefaultConstructor)
{
    /*
     * The class object of the coclass itself, not the declared type of its
     * name: only a coclass is built by a constructor.
     */
    AutoPtr<IMetaCoclass> metaCClass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CClass, nullptr, metaCClass));
    ASSERT_TRUE(metaCClass != nullptr);

    AutoPtr<IClass> ofCClass;
    ASSERT_EQ(NOERROR, CClass::New(metaCClass, IID_IClass, (IInterface**)&ofCClass));
    ASSERT_TRUE(ofCClass != nullptr);

    AutoPtr<IInterface> made;
    EXPECT_EQ(NOERROR, ofCClass->NewInstance(made));
    ASSERT_TRUE(made != nullptr) << "CClass declares a constructor of no arguments";

    AutoPtr<IClass> asClass = IClass::Probe(made);
    EXPECT_TRUE(asClass != nullptr) << "what was made is a class object";
    if (asClass != nullptr) {
        ClassKind kind = ClassKind::UNKNOWN;
        EXPECT_EQ(NOERROR, asClass->GetKind(kind));
        EXPECT_EQ(ClassKind::UNKNOWN, kind) << "the handle that stands for no type";
    }

    /*
     * A coclass whose constructors all take something is not built by
     * newInstance: CInteger is built out of the value it holds.
     */
    AutoPtr<IClass> ofCInteger = ClassOfTheCoclass();
    ASSERT_TRUE(ofCInteger != nullptr);
    AutoPtr<IInterface> ofNothing;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            ofCInteger->NewInstance(ofNothing));
    EXPECT_TRUE(ofNothing == nullptr)
            << "a constructor that takes something is no constructor of none";

    // and a class that is no coclass makes nothing
    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);
    AutoPtr<IInterface> nothing;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, intf->NewInstance(nothing));
    EXPECT_TRUE(nothing == nullptr);
}


/**
 * Third item: the reflection door builds every coclass of the component, one
 * after another. A coclass whose constructors all take something refuses
 * with the answer that says so; so does one whose constructor is stated
 * deleted (Constructor() = delete in the CDL - the marks of a text and of
 * a date field are declared by their workings, and no caller outside may
 * build one); one that has a constructor of no arguments is built, and
 * what is built is alive and says which coclass it is. What no door may
 * answer is success with nothing in hand.
 */
TEST(ClassTest, TestEveryCoclassIsBuiltByItsReflectedDefaultConstructor)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    ASSERT_GT(coclassNumber, 0);

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer built = 0;
    Integer takesSomething = 0;

    for (Integer i = 0; i < coclassNumber; i++) {
        if (coclasses[i] == nullptr) {
            continue;
        }

        String name;
        ASSERT_EQ(NOERROR, coclasses[i]->GetName(name)) << "coclass " << i;

        AutoPtr<IClass> klass;
        ASSERT_EQ(NOERROR, CClass::New(coclasses[i], IID_IClass,
                (IInterface**)&klass)) << name.string();

        AutoPtr<IInterface> made;
        ECode ec = klass->NewInstance(made);
        if (NOERROR == ec) {
            ASSERT_TRUE(made != nullptr)
                    << name.string() << " was made and is not there";
            built++;

            // what was made is alive: it answers the questions of an object
            AutoPtr<IObject> asObject = IObject::Probe(made);
            ASSERT_TRUE(asObject != nullptr)
                    << name.string() << " does not answer as an object";
            Long hash = 0;
            EXPECT_EQ(NOERROR, asObject->GetHashCode(hash))
                    << name.string() << " is not alive";

            // and it says which coclass it is, and it says the same name
            AutoPtr<IMetaCoclass> saidCoclass;
            EXPECT_EQ(NOERROR, asObject->GetCoclass(saidCoclass))
                    << name.string() << " does not say what it is";
            String saidName;
            if (saidCoclass != nullptr) {
                EXPECT_EQ(NOERROR, saidCoclass->GetName(saidName));
                EXPECT_STREQ(name.string(), saidName.string())
                        << "what was built says another name than its metadata";
            }
        }
        else if (E_UNSUPPORTED_OPERATION_EXCEPTION == ec) {
            EXPECT_TRUE(made == nullptr)
                    << name.string() << " refused and still hands something out";
            takesSomething++;
        }
        else {
            EXPECT_EQ(NOERROR, ec)
                    << name.string() << " answered what belongs to neither door";
        }
    }

    EXPECT_GT(built, 0) << "the component has coclasses a constructor builds";
    EXPECT_GT(takesSomething, 0) << "and coclasses that take their value first";
}

/**
 * B241: a constructor the CDL states deleted is one no caller outside may
 * call, and the door that tries has to be told no. java answers
 * InstantiationException when Class.newInstance meets a constructor it may
 * not call; the family of "this construction is not supported here" is
 * answered with the unsupported-operation code, the same one the coclass
 * that declares no constructor of no arguments answers with. What the
 * deleted one must never answer is success with nothing in hand - that is
 * what it answered before the code generator said no.
 */
TEST(ClassTest, TestTheMarkCoclassesThatRefuseToBeBuilt)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    static const char* const MARKS[] = {
        "como::text::CAttributedCharacterIteratorAttribute",
        "como::text::CDateFormatField",
    };
    static const Integer MARK_NUMBER = sizeof(MARKS) / sizeof(MARKS[0]);

    for (Integer i = 0; i < MARK_NUMBER; i++) {
        AutoPtr<IMetaCoclass> metaCoclass;
        ASSERT_EQ(NOERROR, component->GetCoclass(String(MARKS[i]), metaCoclass))
                << MARKS[i];
        ASSERT_TRUE(metaCoclass != nullptr);

        AutoPtr<IClass> klass;
        ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass,
                (IInterface**)&klass)) << MARKS[i];

        AutoPtr<IInterface> made;
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, klass->NewInstance(made))
                << MARKS[i] << " is stated deleted and says so";
        EXPECT_TRUE(made == nullptr)
                << MARKS[i] << " refused and still hands something out";
    }
}


/**
 * The class loader of each kind of type, and the three lookups that go over
 * what a type declares rather than over all it answers with.
 */
TEST(ClassTest, TestTheClassLoaderAndTheDeclaredLookups)
{
    AutoPtr<IClass> coclass = ClassOfTheCoclass();
    ASSERT_TRUE(coclass != nullptr);
    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);
    AutoPtr<IClass> any = AnyClass();
    ASSERT_TRUE(any != nullptr);
    AutoPtr<IClass> builtIn;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), builtIn));
    AutoPtr<IClass> array;
    ASSERT_EQ(NOERROR, any->GetArrayClass(builtIn, array));

    AutoPtr<IClassLoader> loader;
    EXPECT_EQ(NOERROR, coclass->GetClassLoader(loader));
    EXPECT_TRUE(loader != nullptr) << "a coclass was loaded by the component's loader";

    /*
     * An interface was loaded by nobody and the metadata keeps no loader of
     * it, so what it answers with is the loader of the system - not nothing,
     * because a type that answers no loader is one that belongs to no
     * component at all.
     */
    AutoPtr<IClassLoader> ofInterface;
    EXPECT_EQ(NOERROR, intf->GetClassLoader(ofInterface));
    EXPECT_TRUE(ofInterface != nullptr) << "an interface answers a loader";

    IClass* withoutLoader[2] = { builtIn.Get(), array.Get() };
    const char* what[2] = { "a built-in type", "an array" };
    for (Integer i = 0; i < 2; i++) {
        AutoPtr<IClassLoader> none;
        EXPECT_EQ(NOERROR, withoutLoader[i]->GetClassLoader(none));
        EXPECT_TRUE(none == nullptr) << what[i] << " has no loader to answer with";
    }

    // the lookups over the declared list answer what the others do
    Array<IMethod*>* declaredHeld = nullptr;
    ASSERT_EQ(NOERROR, intf->GetDeclaredMethods(&declaredHeld));
    Array<IMethod*> declared;
    if (declaredHeld != nullptr) {
        declared = *declaredHeld;
        delete declaredHeld;
    }
    ASSERT_GT(declared.GetLength(), 0);

    AutoPtr<IMetaMethod> metaMethod;
    ASSERT_EQ(NOERROR, declared[0]->GetMetadata(metaMethod));
    ASSERT_TRUE(metaMethod != nullptr);
    String name;
    ASSERT_EQ(NOERROR, metaMethod->GetName(name));

    Array<IClass*>* typesHeld = nullptr;
    ASSERT_EQ(NOERROR, declared[0]->GetParameterTypes(&typesHeld));
    Array<IClass*> types;
    if (typesHeld != nullptr) {
        types = *typesHeld;
        delete typesHeld;
    }

    AutoPtr<IMethod> asked;
    EXPECT_EQ(NOERROR, intf->GetDeclaredMethod(name, types, asked));
    ASSERT_TRUE(asked != nullptr) << name.string() << " is declared but not found";
    AutoPtr<IMember> member = IMember::Probe(asked);
    ASSERT_TRUE(member != nullptr);
    EXPECT_TRUE(NameOf(member).Equals(name));
    EXPECT_TRUE(SignatureOf(asked).Equals(SignatureOf(declared[0])));

    // the constant of it, asked for as declared
    Array<IField*>* fieldsHeld = nullptr;
    ASSERT_EQ(NOERROR, intf->GetDeclaredFields(&fieldsHeld));
    Array<IField*> fields;
    if (fieldsHeld != nullptr) {
        fields = *fieldsHeld;
        delete fieldsHeld;
    }
    ASSERT_GT(fields.GetLength(), 0);
    AutoPtr<IMember> one = IMember::Probe(fields[0]);
    ASSERT_TRUE(one != nullptr);
    String fieldName = NameOf(one);

    AutoPtr<IField> declaredField;
    EXPECT_EQ(NOERROR, intf->GetDeclaredField(fieldName, declaredField));
    ASSERT_TRUE(declaredField != nullptr);
    AutoPtr<IMember> found = IMember::Probe(declaredField);
    ASSERT_TRUE(found != nullptr);
    EXPECT_TRUE(NameOf(found).Equals(fieldName));

    // and the constructor of a coclass, asked for as declared
    Array<IConstructor*>* ctorsHeld = nullptr;
    ASSERT_EQ(NOERROR, coclass->GetDeclaredConstructors(&ctorsHeld));
    Array<IConstructor*> ctors;
    if (ctorsHeld != nullptr) {
        ctors = *ctorsHeld;
        delete ctorsHeld;
    }
    ASSERT_GT(ctors.GetLength(), 0);

    Array<IClass*>* ctorTypesHeld = nullptr;
    ASSERT_EQ(NOERROR, ctors[0]->GetParameterTypes(&ctorTypesHeld));
    Array<IClass*> ctorTypes;
    if (ctorTypesHeld != nullptr) {
        ctorTypes = *ctorTypesHeld;
        delete ctorTypesHeld;
    }

    AutoPtr<IConstructor> declaredCtor;
    EXPECT_EQ(NOERROR, coclass->GetDeclaredConstructor(ctorTypes, declaredCtor));
    ASSERT_TRUE(declaredCtor != nullptr);
}



/**
 * Every method the list holds, found again by the name it answers with and the
 * signature the metadata gives it - the question that tells apart two methods
 * of one name whose only difference is what they hand back.
 */
static void ExpectEveryMethodIsFoundByItsSignature(
    /* [in] */ IClass* klass,
    /* [in, out] */ Integer& found,
    /* [in, out] */ Integer& skipped)
{
    Array<IMethod*>* held = nullptr;
    ASSERT_EQ(NOERROR, klass->GetMethods(&held));
    Array<IMethod*> methods;
    if (held != nullptr) {
        methods = *held;
        delete held;
    }
    EXPECT_GT(methods.GetLength(), 0);

    for (Integer i = 0; i < methods.GetLength(); i++) {
        AutoPtr<IMember> member = IMember::Probe(methods[i]);
        ASSERT_TRUE(member != nullptr);

        String name;
        ASSERT_EQ(NOERROR, member->GetName(name));

        AutoPtr<IMetaMethod> metaMethod;
        ASSERT_EQ(NOERROR, methods[i]->GetMetadata(metaMethod));
        if (metaMethod == nullptr) {
            skipped++;
            continue;
        }

        String signature;
        ASSERT_EQ(NOERROR, metaMethod->GetSignature(signature));
        EXPECT_FALSE(signature.IsEmpty()) << name.string() << " has a signature";

        AutoPtr<IMethod> asked;
        ECode ec = klass->GetMethod(name, signature, asked);
        EXPECT_EQ(NOERROR, ec) << name.string() << signature.string()
                << " is in the list but is not found by its name and signature";
        if (FAILED(ec) || asked == nullptr) {
            continue;
        }

        EXPECT_TRUE(SignatureOf(asked).Equals(signature))
                << name.string() << " was answered with another signature";
        found++;
    }
}

/**
 * The signature of a method is what the question needs: it is what CDL tells
 * overloads apart by, and unlike the types a caller hands over it does not
 * leave out what a method hands back. Two methods of one name can differ only
 * there - a stream declares Read([out] Integer&) and
 * Read([out] Array<Byte>&, [out] Integer&) - and only the signature reaches
 * the one that is meant.
 */
TEST(ClassTest, TestEveryMethodIsFoundByItsNameAndSignature)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, component->GetInterfaceNumber(interfaceNumber));

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));
    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, component->GetAllInterfaces(interfaces));

    Integer found = 0;
    Integer skipped = 0;

    for (Integer pass = 0; pass < 2; pass++) {
        Integer number = (pass == 0) ? coclassNumber : interfaceNumber;

        for (Integer i = 0; i < number; i++) {
            AutoPtr<IClass> klass;
            bool made = (pass == 0)
                    ? (nullptr != coclasses[i] && SUCCEEDED(CClass::New(
                            coclasses[i], IID_IClass, (IInterface**)&klass)))
                    : (nullptr != interfaces[i] && SUCCEEDED(CClass::New(
                            interfaces[i], IID_IClass, (IInterface**)&klass)));
            if (!made || klass == nullptr) {
                continue;
            }

            ExpectEveryMethodIsFoundByItsSignature(klass, found, skipped);
        }
    }

    EXPECT_GT(found, 1000) << "the methods of the component are found this way";

    // a name that is not there, and a signature that is not there
    AutoPtr<IClass> intf = ClassOfTheInterface();
    ASSERT_TRUE(intf != nullptr);
    AutoPtr<IMethod> nothing;
    EXPECT_EQ(como::E_NOT_FOUND_EXCEPTION,
            intf->GetMethod(String("no such method"), String("()E"), nothing));
    EXPECT_TRUE(nothing == nullptr);
    EXPECT_EQ(como::E_NOT_FOUND_EXCEPTION,
            intf->GetMethod(String("GetValue"), String("(ZZZZZZZZ)E"), nothing));
    EXPECT_TRUE(nothing == nullptr);

    // and one that is there, asked for as declared
    AutoPtr<IMethod> declared;
    EXPECT_EQ(NOERROR, intf->GetDeclaredMethod(
            String("GetValue"), String("(I&)E"), declared));
    EXPECT_TRUE(declared != nullptr);
}

/**
 * The pair that made the point: a byte buffer holds two methods called Get,
 * one that hands back a byte and one that hands back a stretch of them. What
 * they hand back is the only difference, so the question asked with types
 * cannot tell them apart and the one asked with a signature can.
 */
TEST(ClassTest, TestTwoMethodsOfOneNameAreToldApartByTheirSignatures)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, component->GetInterfaceNumber(interfaceNumber));

    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, component->GetAllInterfaces(interfaces));

    AutoPtr<IMetaInterface> metaInterface;
    for (Integer i = 0; i < interfaceNumber; i++) {
        if (interfaces[i] == nullptr) {
            continue;
        }
        String one;
        ASSERT_EQ(NOERROR, interfaces[i]->GetName(one));
        if (one.Equals(String("IByteBuffer"))) {
            metaInterface = interfaces[i];
            break;
        }
    }
    ASSERT_TRUE(metaInterface != nullptr) << "the component names the byte buffer";

    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&klass));
    ASSERT_TRUE(klass != nullptr);

    // both take nothing, so the types a caller hands over are the same
    Array<IClass*> nothing;
    AutoPtr<IMethod> byTypes;
    EXPECT_EQ(NOERROR, klass->GetMethod(String("Get"), nothing, byTypes));
    ASSERT_TRUE(byTypes != nullptr) << "one of them is reached this way, either one";

    // and the signature says which is which
    String one = String("(B&)E");
    String another = String("([B&)E");

    AutoPtr<IMethod> byOne;
    AutoPtr<IMethod> byAnother;
    EXPECT_EQ(NOERROR, klass->GetMethod(String("Get"), one, byOne));
    EXPECT_EQ(NOERROR, klass->GetMethod(String("Get"), another, byAnother));
    ASSERT_TRUE(byOne != nullptr);
    ASSERT_TRUE(byAnother != nullptr);

    String signatureOfOne = SignatureOf(byOne);
    String signatureOfAnother = SignatureOf(byAnother);
    EXPECT_TRUE(signatureOfOne.Equals(one)) << signatureOfOne.string();
    EXPECT_TRUE(signatureOfAnother.Equals(another)) << signatureOfAnother.string();
    EXPECT_FALSE(signatureOfOne.Equals(signatureOfAnother))
            << "they are two methods and the two questions answered one each";
}


int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * Assignable-from is the algebra java.lang.Class gives it: everything is
 * assignable from itself, a coclass takes what its interfaces are, an interface
 * does not take the coclass, and nothing of another kind goes in. What it is
 * built on - the metadata of the component - is the same thing the reflection
 * answers, so this is where a wrong answer would show.
 */
TEST(ClassTest, TestWhatIsAssignableFromWhat)
{
    AutoPtr<IMetaCoclass> integerCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, integerCoclass.Get());

    AutoPtr<IMetaInterface> integerInterface;
    ASSERT_EQ(NOERROR, integerCoclass->GetInterface(IID_IInteger, integerInterface));
    ASSERT_NE(nullptr, integerInterface.Get());

    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(integerCoclass, IID_IClass, (IInterface**)&ofTheCoclass));
    ASSERT_NE(nullptr, ofTheCoclass.Get());

    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(integerInterface, IID_IClass, (IInterface**)&ofTheInterface));
    ASSERT_NE(nullptr, ofTheInterface.Get());

    AutoPtr<IMetaCoclass> longCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CLong, nullptr, longCoclass));
    ASSERT_NE(nullptr, longCoclass.Get());
    AutoPtr<IMetaInterface> longInterface;
    ASSERT_EQ(NOERROR, longCoclass->GetInterface(IID_ILong, longInterface));
    AutoPtr<IClass> ofAnotherInterface;
    ASSERT_EQ(NOERROR, CClass::New(longInterface, IID_IClass, (IInterface**)&ofAnotherInterface));
    ASSERT_NE(nullptr, ofAnotherInterface.Get());

    Boolean yes = false;

    // Everything is assignable from itself.
    EXPECT_EQ(NOERROR, ofTheCoclass->IsAssignableFrom(ofTheCoclass, yes));
    EXPECT_TRUE(yes) << "a coclass from itself";
    EXPECT_EQ(NOERROR, ofTheInterface->IsAssignableFrom(ofTheInterface, yes));
    EXPECT_TRUE(yes) << "an interface from itself";

    // What an interface is, a coclass that has it is.
    EXPECT_EQ(NOERROR, ofTheInterface->IsAssignableFrom(ofTheCoclass, yes));
    EXPECT_TRUE(yes) << "the interface from its coclass";

    // And not the other way round: an interface does not take the coclass.
    EXPECT_EQ(NOERROR, ofTheCoclass->IsAssignableFrom(ofTheInterface, yes));
    EXPECT_FALSE(yes) << "a coclass from a bare interface";

    // Nothing of another kind goes in.
    EXPECT_EQ(NOERROR, ofTheInterface->IsAssignableFrom(ofAnotherInterface, yes));
    EXPECT_FALSE(yes) << "IInteger from ILong";
    EXPECT_EQ(NOERROR, ofTheCoclass->IsAssignableFrom(ofAnotherInterface, yes));
    EXPECT_FALSE(yes) << "CInteger from ILong";
}

/**
 * Cast answers the object when it is an instance, and refuses when it is not -
 * java answers the object itself (the same pointer) and a ClassCastException.
 */
TEST(ClassTest, TestCastAnswersWhatBelongsAndRefusesWhatDoesNot)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    AutoPtr<IInteger> integer;
    ASSERT_EQ(NOERROR, CInteger::New(7, IID_IInteger, (IInterface**)&integer));
    ASSERT_NE(nullptr, integer.Get());

    AutoPtr<IInterface> taken;
    EXPECT_EQ(NOERROR, klass->Cast(integer, taken));
    EXPECT_EQ((IInterface*)integer.Get(), taken.Get()) << "the very object, not a copy";

    AutoPtr<IInterface> boxed = CoreUtils::Box(String("not a number"));
    AutoPtr<IInterface> refused;
    EXPECT_TRUE(FAILED(klass->Cast(boxed, refused))) << "a text is not an integer";
    EXPECT_EQ(nullptr, refused.Get());
}

/**
 * The three questions java answers about a class of a kind, asked of an
 * interface and of a coclass: neither is an array nor a primitive, and only
 * the interface is an interface.
 */
TEST(ClassTest, TestWhatAKindOfClassIs)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));

    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&ofTheCoclass));
    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));

    Boolean answer = true;
    EXPECT_EQ(NOERROR, ofTheCoclass->IsInterface(answer));
    EXPECT_FALSE(answer) << "a coclass is not an interface";
    EXPECT_EQ(NOERROR, ofTheInterface->IsInterface(answer));
    EXPECT_TRUE(answer) << "an interface is";

    for (Integer which = 0; which < 2; which++) {
        AutoPtr<IClass> klass = (0 == which) ? ofTheCoclass : ofTheInterface;
        EXPECT_EQ(NOERROR, klass->IsArray(answer));
        EXPECT_FALSE(answer) << "which " << which;
        EXPECT_EQ(NOERROR, klass->IsPrimitive(answer));
        EXPECT_FALSE(answer) << "which " << which;
    }
}

/**
 * The interfaces a class answers are the ones its coclass serves, and every one
 * of them is a class that says it is an interface - the invariant the FFI walks
 * when it looks for a method on the interfaces an object could be talked to
 * through.
 */
TEST(ClassTest, TestTheInterfacesOfAClassAreAllInterfaces)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    Array<IClass*>* answered = nullptr;
    ASSERT_EQ(NOERROR, klass->GetInterfaces(&answered));
    ASSERT_NE(nullptr, answered);
    Array<IClass*> interfaces = *answered;
    delete answered;
    ASSERT_GT(interfaces.GetLength(), 0);

    Boolean foundIInteger = false;
    for (Integer i = 0; i < interfaces.GetLength(); i++) {
        ASSERT_NE(nullptr, interfaces[i]);
        Boolean anInterface = false;
        EXPECT_EQ(NOERROR, interfaces[i]->IsInterface(anInterface)) << "i " << i;
        EXPECT_TRUE(anInterface) << "i " << i;

        String name;
        EXPECT_EQ(NOERROR, interfaces[i]->GetName(name));
        if (strcmp(name.string(), "IInteger") == 0) {
            foundIInteger = true;
        }
    }
    EXPECT_TRUE(foundIInteger) << "the interface of the coclass is among them";
}

/**
 * A built-in type is reached by its name, matched without regard to case, and
 * it knows it is one: the counterpart of Integer.TYPE.
 */
TEST(ClassTest, TestABuiltInTypeIsReachedByName)
{
    AutoPtr<IClass> any;
    ASSERT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&any));
    ASSERT_NE(nullptr, any.Get());

    AutoPtr<IClass> integer;
    EXPECT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), integer));
    ASSERT_NE(nullptr, integer.Get());

    Boolean answer = false;
    EXPECT_EQ(NOERROR, integer->IsPrimitive(answer));
    EXPECT_TRUE(answer) << "a built-in type is one";
    EXPECT_EQ(NOERROR, integer->IsArray(answer));
    EXPECT_FALSE(answer);
    EXPECT_EQ(NOERROR, integer->IsInterface(answer));
    EXPECT_FALSE(answer);

    ClassKind kind = ClassKind::UNKNOWN;
    EXPECT_EQ(NOERROR, integer->GetKind(kind));
    EXPECT_EQ(ClassKind::PRIMITIVE, kind);

    // The name is matched without regard to case, the way CDL matches it.
    AutoPtr<IClass> sameOne;
    EXPECT_EQ(NOERROR, any->GetPrimitiveClass(String("integer"), sameOne));
    ASSERT_NE(nullptr, sameOne.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, integer->Equals(sameOne, same));
    EXPECT_TRUE(same) << "the same type either way it is written";

    // And a name that is no built-in type is refused.
    AutoPtr<IClass> nothing;
    EXPECT_TRUE(FAILED(any->GetPrimitiveClass(String("no such type"), nothing)));
    EXPECT_EQ(nullptr, nothing.Get());
}

/**
 * An array type knows its element type, and the element type's array is the
 * same array again: the round trip the reflection of a parameter walks.
 */
TEST(ClassTest, TestAnArrayTypeKnowsItsElement)
{
    AutoPtr<IClass> any;
    ASSERT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&any));
    AutoPtr<IClass> element;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Long"), element));
    ASSERT_NE(nullptr, element.Get());

    AutoPtr<IClass> array;
    EXPECT_EQ(NOERROR, any->GetArrayClass(element, array));
    ASSERT_NE(nullptr, array.Get());

    Boolean isArray = false;
    EXPECT_EQ(NOERROR, array->IsArray(isArray));
    EXPECT_TRUE(isArray) << "an array of a type is an array";
    EXPECT_EQ(NOERROR, array->IsPrimitive(isArray));
    EXPECT_FALSE(isArray) << "and is not a built-in type itself";

    AutoPtr<IClass> component;
    EXPECT_EQ(NOERROR, array->GetComponentType(component));
    ASSERT_NE(nullptr, component.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, element->Equals(component, same));
    EXPECT_TRUE(same) << "the element type it was made from";

    ClassKind kind = ClassKind::UNKNOWN;
    EXPECT_EQ(NOERROR, array->GetKind(kind));
    EXPECT_NE(ClassKind::UNKNOWN, kind);

    // The array of an array is an array whose element is that array.
    AutoPtr<IClass> arrayOfArray;
    EXPECT_EQ(NOERROR, any->GetArrayClass(array, arrayOfArray));
    ASSERT_NE(nullptr, arrayOfArray.Get());
    AutoPtr<IClass> componentOfComponent;
    EXPECT_EQ(NOERROR, arrayOfArray->GetComponentType(componentOfComponent));
    ASSERT_NE(nullptr, componentOfComponent.Get());
    EXPECT_EQ(NOERROR, array->Equals(componentOfComponent, same));
    EXPECT_TRUE(same);

    // And a built-in type has no element: java answers null there, and so
    // does this one rather than refusing the question.
    AutoPtr<IClass> none;
    EXPECT_EQ(NOERROR, element->GetComponentType(none));
    EXPECT_EQ(nullptr, none.Get());
}

/**
 * A wrapper class answers the built-in type it wraps - the counterpart of the
 * TYPE constant - and a class that is no wrapper refuses to.
 */
TEST(ClassTest, TestAWrapperAnswersTheTypeItWraps)
{
    AutoPtr<IClass> any;
    ASSERT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&any));
    AutoPtr<IClass> builtIn;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), builtIn));

    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    AutoPtr<IClass> wrapper;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&wrapper));

    AutoPtr<IClass> wrapped;
    EXPECT_EQ(NOERROR, wrapper->GetWrapperClass(wrapped));
    ASSERT_NE(nullptr, wrapped.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, builtIn->Equals(wrapped, same));
    EXPECT_TRUE(same) << "the built-in type CInteger wraps";

    // A class that is no wrapper of a built-in type refuses to answer.
    AutoPtr<IClass> ofTheInterface;
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));
    AutoPtr<IClass> refused;
    EXPECT_TRUE(FAILED(ofTheInterface->GetWrapperClass(refused)));
    EXPECT_EQ(nullptr, refused.Get());
}

/**
 * The name a class answers with is the name another side can look it up by,
 * and a name nobody knows is refused rather than answered with nothing.
 */
TEST(ClassTest, TestANameIsWhatAnswersAndWhatIsLookedUp)
{
    AutoPtr<IClass> any;
    ASSERT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&any));

    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CString, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&ofTheCoclass));

    String name;
    ASSERT_EQ(NOERROR, ofTheCoclass->GetName(name));
    EXPECT_TRUE(name.GetLength() > 0);

    // GetName answers the short name (the one the metadata answers); the name
    // a type is looked up by is the canonical one, the full CDL name.
    String canonical;
    EXPECT_EQ(NOERROR, ofTheCoclass->GetCanonicalName(canonical));
    EXPECT_STREQ("como::core::CString", canonical.string());

    AutoPtr<IClass> lookedUp;
    EXPECT_EQ(NOERROR, any->ForName(canonical, false, nullptr, lookedUp));
    ASSERT_NE(nullptr, lookedUp.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, ofTheCoclass->Equals(lookedUp, same));
    EXPECT_TRUE(same) << "looked up by the name it answers";

    AutoPtr<IClass> nothing;
    EXPECT_TRUE(FAILED(any->ForName(String("no::such::Thing"), false, nullptr, nothing)));
    EXPECT_EQ(nullptr, nothing.Get());
}

/**
 * An interface class knows the objects that serve it, and the ones that do not
 * are not instances of it: the question the FFI asks before it hands an object
 * to a method that takes that interface.
 */
TEST(ClassTest, TestAnInterfaceKnowsItsObjects)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));
    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));

    AutoPtr<IInteger> integer;
    ASSERT_EQ(NOERROR, CInteger::New(3, IID_IInteger, (IInterface**)&integer));

    Boolean answer = false;
    EXPECT_EQ(NOERROR, ofTheInterface->IsInstance(integer, answer));
    EXPECT_TRUE(answer) << "an object of the interface is one";

    AutoPtr<IInterface> aText = CoreUtils::Box(String("not a number"));
    EXPECT_EQ(NOERROR, ofTheInterface->IsInstance(aText, answer));
    EXPECT_FALSE(answer) << "a text is not";

    // Nothing is an instance of anything, the way java answers: isInstance of
    // a null reference is false (only a cast of one is allowed through).
    EXPECT_EQ(NOERROR, ofTheInterface->IsInstance(nullptr, answer));
    EXPECT_FALSE(answer);
}

/**
 * AsSubclass answers the same class object it is given when that one is the
 * class or a subtype of it, and refuses otherwise - java answers the argument
 * and a ClassCastException.
 */
TEST(ClassTest, TestAsSubclassAnswersWhatIsOneAndRefusesWhatIsNot)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));

    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));
    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&ofTheCoclass));

    // java's asSubclass asks whether the class it is called on is a subtype of
    // the argument and answers itself: the coclass is a subtype of the
    // interface, so that way round it answers.
    AutoPtr<IClass> answered;
    EXPECT_EQ(NOERROR, ofTheCoclass->AsSubclass(ofTheInterface, answered));
    EXPECT_EQ(ofTheCoclass.Get(), answered.Get()) << "the very class object it is called on";

    // An interface is not a subtype of a coclass, so that way round it is
    // refused (java answers a ClassCastException).
    AutoPtr<IClass> refused;
    EXPECT_TRUE(FAILED(ofTheInterface->AsSubclass(ofTheCoclass, refused)));
    EXPECT_EQ(nullptr, refused.Get());
}

/**
 * The modifiers of a class of each kind are the ones java puts on a public
 * final class and on a public abstract interface.
 */
TEST(ClassTest, TestTheModifiersOfAKindOfClass)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));

    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&ofTheCoclass));
    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));

    Integer modifiers = 0;
    EXPECT_EQ(NOERROR, ofTheCoclass->GetModifiers(modifiers));
    EXPECT_NE(0, modifiers & IModifier::PUBLIC) << "a coclass of the component is public";
    EXPECT_EQ(0, modifiers & IModifier::INTERFACE) << "a coclass is not an interface";
    EXPECT_EQ(0, modifiers & IModifier::ABSTRACT) << "nor abstract";

    EXPECT_EQ(NOERROR, ofTheInterface->GetModifiers(modifiers));
    EXPECT_NE(0, modifiers & IModifier::PUBLIC) << "an interface of the component is public";
    EXPECT_NE(0, modifiers & IModifier::INTERFACE) << "an interface is one";
    EXPECT_NE(0, modifiers & IModifier::ABSTRACT) << "and abstract";
}
