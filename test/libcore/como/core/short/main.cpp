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

#include "como.core.CShort.h"
#include "como.core.IComparable.h"
#include "como.core.IShort.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

static AutoPtr<IShort> NewShort(
    /* [in] */ Short value)
{
    AutoPtr<IShort> sh;
    ECode ec = CShort::New(value, IID_IShort, (IInterface**)&sh);
    EXPECT_EQ(NOERROR, ec);
    return sh;
}

/**
 * CShort is the boxed form of a Short, created through the factory the
 * code generator emits for the coclass.
 */
TEST(ShortTest, TestIsRegisteredAsShort)
{
    AutoPtr<IShort> sh = NewShort(1234);
    ASSERT_NE(nullptr, sh.Get());

    EXPECT_NE(nullptr, IComparable::Probe(sh.Get()));
}

/**
 * A boxed Short widens to every other number without losing the value,
 * and narrows the way a C++ cast does.
 */
TEST(ShortTest, TestValueAndConversions)
{
    AutoPtr<IShort> sh = NewShort(0x1234);
    ASSERT_NE(nullptr, sh.Get());

    Short value = 0;
    EXPECT_EQ(NOERROR, sh->GetValue(value));
    EXPECT_EQ(0x1234, (Integer)value);

    Byte b = 0;
    EXPECT_EQ(NOERROR, sh->ByteValue(b));
    EXPECT_EQ(0x34, (Integer)b);

    EXPECT_EQ(NOERROR, sh->ShortValue(value));
    EXPECT_EQ(0x1234, (Integer)value);

    Integer i = 0;
    EXPECT_EQ(NOERROR, sh->IntegerValue(i));
    EXPECT_EQ(0x1234, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, sh->LongValue(l));
    EXPECT_EQ(4660LL, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, sh->FloatValue(f));
    EXPECT_FLOAT_EQ(4660.0f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, sh->DoubleValue(d));
    EXPECT_DOUBLE_EQ(4660.0, d);
}

/**
 * The limits of the type are values of their own, and a negative Short
 * has to stay negative in every widening conversion.
 */
TEST(ShortTest, TestBoundaryValues)
{
    struct Case {
        Short mValue;
        Integer mInt;
    };
    static const Case CASES[] = {
        { 0, 0 },
        { 1, 1 },
        { -1, -1 },
        { IShort::MIN_VALUE, -32768 },
        { IShort::MAX_VALUE, 32767 },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IShort> sh = NewShort(CASES[i].mValue);
        ASSERT_NE(nullptr, sh.Get()) << "value: " << CASES[i].mInt;

        Short value = 0;
        EXPECT_EQ(NOERROR, sh->GetValue(value)) << "value: " << CASES[i].mInt;
        EXPECT_EQ(CASES[i].mInt, (Integer)value) << "value: " << CASES[i].mInt;

        Integer n = 0;
        EXPECT_EQ(NOERROR, sh->IntegerValue(n)) << "value: " << CASES[i].mInt;
        EXPECT_EQ(CASES[i].mInt, n) << "value: " << CASES[i].mInt;

        Long l = 0;
        EXPECT_EQ(NOERROR, sh->LongValue(l)) << "value: " << CASES[i].mInt;
        EXPECT_EQ((Long)CASES[i].mInt, l) << "value: " << CASES[i].mInt;
    }
}

/**
 * The three ways out of a comparison, and the "less" an object that is
 * not a boxed Short answers with.
 */
TEST(ShortTest, TestCompareTo)
{
    AutoPtr<IShort> small = NewShort(-7);
    AutoPtr<IShort> large = NewShort(7);
    AutoPtr<IShort> twin = NewShort(-7);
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
TEST(ShortTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CShort, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CShort", name.string());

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
        if (strcmp(interfaceName.string(), "IShort") == 0) {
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
