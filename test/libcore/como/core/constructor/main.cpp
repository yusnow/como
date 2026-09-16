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
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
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

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
