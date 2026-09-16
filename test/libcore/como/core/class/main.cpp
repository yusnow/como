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
#include "como.core.IClass.h"
#include "como.core.IInteger.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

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

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
