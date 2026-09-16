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

#include "como.core.CArrayHolder.h"
#include "como.core.IArrayHolder.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

/**
 * CArrayHolder is created through the factory the code generator emits
 * for the coclass: it holds the data of the array it was created with.
 */
TEST(ArrayHolderTest, TestIsRegisteredAsArrayHolder)
{
    Triple triple;
    triple.AllocData(4 * sizeof(Integer));
    ASSERT_NE(nullptr, triple.mData);
    for (Integer i = 0; i < 4; i++) {
        static_cast<Integer*>(triple.mData)[i] = i * 10;
    }
    triple.mSize = 4;
    triple.mType = TypeKind::Integer;

    AutoPtr<IArrayHolder> holder;
    EXPECT_EQ(NOERROR, CArrayHolder::New(triple, IID_IArrayHolder,
            (IInterface**)&holder));
    ASSERT_NE(nullptr, holder.Get());

    Triple out;
    EXPECT_EQ(NOERROR, holder->GetArray(&out));
    ASSERT_NE(nullptr, out.mData);
    for (Integer i = 0; i < 4; i++) {
        EXPECT_EQ(i * 10, static_cast<Integer*>(out.mData)[i])
                << "index: " << i;
    }
    // the array the holder holds is the array it was created with
    EXPECT_EQ(4, out.mSize);
    EXPECT_EQ(TypeKind::Integer, out.mType);

    Integer type = -1;
    EXPECT_EQ(NOERROR, holder->GetArrayType(type));
    EXPECT_EQ(IArrayHolder::TYPE_INTEGER_ARRAY, type);
    out.FreeData();

    triple.FreeData();
}

/**
 * An array of a kind the holder does not know about is still an array
 * it can hold, and the holder answers the questions about it without
 * an error.
 */
TEST(ArrayHolderTest, TestEveryKindOfArray)
{
    static const TypeKind KINDS[] = {
        TypeKind::Char, TypeKind::Byte, TypeKind::Short, TypeKind::Integer,
        TypeKind::Long, TypeKind::Float, TypeKind::Double,
        TypeKind::Boolean, TypeKind::String, TypeKind::Interface,
        TypeKind::Unknown
    };
    static const Integer KIND_NUMBER =
            sizeof(KINDS) / sizeof(KINDS[0]);

    for (Integer i = 0; i < KIND_NUMBER; i++) {
        Triple triple;
        triple.AllocData(sizeof(Integer));
        ASSERT_NE(nullptr, triple.mData) << "kind: " << (Integer)KINDS[i];
        triple.mSize = 1;
        triple.mType = KINDS[i];

        AutoPtr<IArrayHolder> holder;
        ASSERT_EQ(NOERROR, CArrayHolder::New(triple, IID_IArrayHolder,
                (IInterface**)&holder)) << "kind: " << (Integer)KINDS[i];
        ASSERT_NE(nullptr, holder.Get()) << "kind: " << (Integer)KINDS[i];

        Integer type = -1;
        EXPECT_EQ(NOERROR, holder->GetArrayType(type))
                << "kind: " << (Integer)KINDS[i];
        EXPECT_NE(-1, type) << "kind: " << (Integer)KINDS[i];

        Triple out;
        EXPECT_EQ(NOERROR, holder->GetArray(&out))
                << "kind: " << (Integer)KINDS[i];
        ASSERT_NE(nullptr, out.mData) << "kind: " << (Integer)KINDS[i];
        out.FreeData();

        triple.FreeData();
    }
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ArrayHolderTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CArrayHolder, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CArrayHolder", name.string());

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
        if (strcmp(interfaceName.string(), "IArrayHolder") == 0) {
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
