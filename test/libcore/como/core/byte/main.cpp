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

#include "como.core.CByte.h"
#include "como.core.IByte.h"
#include "como.core.IComparable.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

static AutoPtr<IByte> NewByte(
    /* [in] */ Byte value)
{
    AutoPtr<IByte> byte;
    ECode ec = CByte::New(value, IID_IByte, (IInterface**)&byte);
    EXPECT_EQ(NOERROR, ec);
    return byte;
}

/**
 * CByte is the boxed form of a Byte, created through the factory the
 * code generator emits for the coclass.
 */
TEST(ByteTest, TestIsRegisteredAsByte)
{
    AutoPtr<IByte> byte = NewByte(7);
    ASSERT_NE(nullptr, byte.Get());

    EXPECT_NE(nullptr, IComparable::Probe(byte.Get()));
}

/**
 * A boxed Byte widens to every other number without losing the value.
 */
TEST(ByteTest, TestValueAndConversions)
{
    AutoPtr<IByte> byte = NewByte(65);
    ASSERT_NE(nullptr, byte.Get());

    Byte value = 0;
    EXPECT_EQ(NOERROR, byte->GetValue(value));
    EXPECT_EQ(65, (Integer)value);

    EXPECT_EQ(NOERROR, byte->ByteValue(value));
    EXPECT_EQ(65, (Integer)value);

    Short s = 0;
    EXPECT_EQ(NOERROR, byte->ShortValue(s));
    EXPECT_EQ(65, (Integer)s);

    Integer i = 0;
    EXPECT_EQ(NOERROR, byte->IntegerValue(i));
    EXPECT_EQ(65, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, byte->LongValue(l));
    EXPECT_EQ(65LL, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, byte->FloatValue(f));
    EXPECT_FLOAT_EQ(65.0f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, byte->DoubleValue(d));
    EXPECT_DOUBLE_EQ(65.0, d);
}

/**
 * The limits of the type are values of their own, and a negative Byte
 * has to stay negative in every widening conversion.
 */
TEST(ByteTest, TestBoundaryValues)
{
    struct Case {
        Byte mValue;
        Integer mInt;
    };
    static const Case CASES[] = {
        { 0, 0 },
        { 1, 1 },
        { -1, -1 },
        { IByte::MIN_VALUE, -128 },
        { IByte::MAX_VALUE, 127 },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IByte> byte = NewByte(CASES[i].mValue);
        ASSERT_NE(nullptr, byte.Get()) << "value: " << CASES[i].mInt;

        Byte value = 0;
        EXPECT_EQ(NOERROR, byte->GetValue(value)) << "value: " << CASES[i].mInt;
        EXPECT_EQ(CASES[i].mInt, (Integer)value) << "value: " << CASES[i].mInt;

        Integer n = 0;
        EXPECT_EQ(NOERROR, byte->IntegerValue(n)) << "value: " << CASES[i].mInt;
        EXPECT_EQ(CASES[i].mInt, n) << "value: " << CASES[i].mInt;

        Long l = 0;
        EXPECT_EQ(NOERROR, byte->LongValue(l)) << "value: " << CASES[i].mInt;
        EXPECT_EQ((Long)CASES[i].mInt, l) << "value: " << CASES[i].mInt;
    }
}

/**
 * The three ways out of a comparison, and the "less" an object that is
 * not a boxed Byte answers with.
 */
TEST(ByteTest, TestCompareTo)
{
    AutoPtr<IByte> small = NewByte(-1);
    AutoPtr<IByte> large = NewByte(1);
    AutoPtr<IByte> twin = NewByte(-1);
    ASSERT_NE(nullptr, small.Get());
    ASSERT_NE(nullptr, large.Get());
    ASSERT_NE(nullptr, twin.Get());

    Integer result = 0;

    EXPECT_EQ(NOERROR, small->CompareTo(small, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, small->CompareTo(twin, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, small->CompareTo(large, result));
    EXPECT_EQ(-1, result);

    EXPECT_EQ(NOERROR, large->CompareTo(small, result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, large->CompareTo(nullptr, result));
    EXPECT_EQ(-1, result);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ByteTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CByte, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CByte", name.string());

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
        if (strcmp(interfaceName.string(), "IByte") == 0) {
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
