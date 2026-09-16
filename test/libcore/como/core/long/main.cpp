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

#include "como.core.CLong.h"
#include "como.core.IComparable.h"
#include "como.core.ILong.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

static AutoPtr<ILong> NewLong(
    /* [in] */ Long value)
{
    AutoPtr<ILong> lng;
    ECode ec = CLong::New(value, IID_ILong, (IInterface**)&lng);
    EXPECT_EQ(NOERROR, ec);
    return lng;
}

/**
 * CLong is the boxed form of a Long, created through the factory the
 * code generator emits for the coclass.
 */
TEST(LongTest, TestIsRegisteredAsLong)
{
    AutoPtr<ILong> lng = NewLong(42LL);
    ASSERT_NE(nullptr, lng.Get());

    EXPECT_NE(nullptr, IComparable::Probe(lng.Get()));
}

/**
 * A boxed Long keeps all of its 64 bits, and narrows the way a C++
 * cast does.
 */
TEST(LongTest, TestValueAndConversions)
{
    AutoPtr<ILong> lng = NewLong(0x0102030405060708LL);
    ASSERT_NE(nullptr, lng.Get());

    Long value = 0;
    EXPECT_EQ(NOERROR, lng->GetValue(value));
    EXPECT_EQ(0x0102030405060708LL, value);

    EXPECT_EQ(NOERROR, lng->LongValue(value));
    EXPECT_EQ(0x0102030405060708LL, value);

    Byte b = 0;
    EXPECT_EQ(NOERROR, lng->ByteValue(b));
    EXPECT_EQ(0x08, (Integer)b);

    Short s = 0;
    EXPECT_EQ(NOERROR, lng->ShortValue(s));
    EXPECT_EQ(0x0708, (Integer)s);

    Integer i = 0;
    EXPECT_EQ(NOERROR, lng->IntegerValue(i));
    EXPECT_EQ((Integer)0x05060708, i);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, lng->FloatValue(f));
    EXPECT_FLOAT_EQ((Float)0x0102030405060708LL, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, lng->DoubleValue(d));
    EXPECT_DOUBLE_EQ((Double)0x0102030405060708LL, d);
}

/**
 * The limits of the type are values of their own, and a negative Long
 * has to stay negative: the widening to Double is the only one that
 * keeps all of them.
 */
TEST(LongTest, TestBoundaryValues)
{
    static const Long VALUES[] = {
        0LL, 1LL, -1LL, 2147483648LL, -2147483649LL,
        ILong::MIN_VALUE, ILong::MAX_VALUE
    };
    static const Integer VALUE_NUMBER =
            sizeof(VALUES) / sizeof(VALUES[0]);

    for (Integer i = 0; i < VALUE_NUMBER; i++) {
        AutoPtr<ILong> lng = NewLong(VALUES[i]);
        ASSERT_NE(nullptr, lng.Get()) << "value: " << VALUES[i];

        Long value = 0;
        EXPECT_EQ(NOERROR, lng->GetValue(value)) << "value: " << VALUES[i];
        EXPECT_EQ(VALUES[i], value) << "value: " << VALUES[i];

        Double d = 0.0;
        EXPECT_EQ(NOERROR, lng->DoubleValue(d)) << "value: " << VALUES[i];
        EXPECT_DOUBLE_EQ((Double)VALUES[i], d) << "value: " << VALUES[i];
    }
}

/**
 * The three ways out of a comparison, and the "less" an object that is
 * not a boxed Long answers with.
 */
TEST(LongTest, TestCompareTo)
{
    AutoPtr<ILong> small = NewLong(-7LL);
    AutoPtr<ILong> large = NewLong(7LL);
    AutoPtr<ILong> twin = NewLong(-7LL);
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

    // a Long is wider than an Integer: the two orders have to agree
    AutoPtr<ILong> beyondInteger = NewLong(4294967296LL);
    ASSERT_NE(nullptr, beyondInteger.Get());
    EXPECT_EQ(NOERROR, beyondInteger->CompareTo(large, result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, large->CompareTo(nullptr, result));
    EXPECT_EQ(-1, result);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(LongTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CLong, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CLong", name.string());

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
        if (strcmp(interfaceName.string(), "ILong") == 0) {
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
