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

#include "como.core.CFloat.h"
#include "como.core.IComparable.h"
#include "como.core.IFloat.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <cmath>

using namespace como;
using namespace como::core;

static AutoPtr<IFloat> NewFloat(
    /* [in] */ Float value)
{
    AutoPtr<IFloat> flt;
    ECode ec = CFloat::New(value, IID_IFloat, (IInterface**)&flt);
    EXPECT_EQ(NOERROR, ec);
    return flt;
}

/**
 * CFloat is the boxed form of a Float, created through the factory the
 * code generator emits for the coclass.
 */
TEST(FloatTest, TestIsRegisteredAsFloat)
{
    AutoPtr<IFloat> flt = NewFloat(3.14f);
    ASSERT_NE(nullptr, flt.Get());

    EXPECT_NE(nullptr, IComparable::Probe(flt.Get()));
}

/**
 * The value of the box is the value it was created with, and it
 * narrows to the other numbers the way a C++ cast does.
 */
TEST(FloatTest, TestValueAndConversions)
{
    AutoPtr<IFloat> flt = NewFloat(3.75f);
    ASSERT_NE(nullptr, flt.Get());

    Float value = 0.0f;
    EXPECT_EQ(NOERROR, flt->GetValue(value));
    EXPECT_FLOAT_EQ(3.75f, value);

    EXPECT_EQ(NOERROR, flt->FloatValue(value));
    EXPECT_FLOAT_EQ(3.75f, value);

    Byte b = 0;
    EXPECT_EQ(NOERROR, flt->ByteValue(b));
    EXPECT_EQ(3, (Integer)b);

    Short s = 0;
    EXPECT_EQ(NOERROR, flt->ShortValue(s));
    EXPECT_EQ(3, (Integer)s);

    Integer i = 0;
    EXPECT_EQ(NOERROR, flt->IntegerValue(i));
    EXPECT_EQ(3, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, flt->LongValue(l));
    EXPECT_EQ(3LL, l);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, flt->DoubleValue(d));
    EXPECT_DOUBLE_EQ(3.75, d);
}

/**
 * A Float is not only a number: the infinities and the NaN are values
 * of their own, and the box has to tell them apart.
 */
TEST(FloatTest, TestInfinityAndNaN)
{
    AutoPtr<IFloat> finite = NewFloat(1.0f);
    AutoPtr<IFloat> infinite = NewFloat(INFINITY);
    AutoPtr<IFloat> nan = NewFloat(NAN);
    ASSERT_NE(nullptr, finite.Get());
    ASSERT_NE(nullptr, infinite.Get());
    ASSERT_NE(nullptr, nan.Get());

    Boolean result = true;

    EXPECT_EQ(NOERROR, finite->IsInfinite(result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, finite->IsNaN(result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, infinite->IsInfinite(result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, infinite->IsNaN(result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, nan->IsNaN(result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, nan->IsInfinite(result));
    EXPECT_FALSE(result);
}

/**
 * The three ways out of a comparison, and the "less" an object that is
 * not a boxed Float answers with. A NaN is not equal to itself, so it
 * compares greater than nothing and less than nothing.
 */
TEST(FloatTest, TestCompareTo)
{
    AutoPtr<IFloat> small = NewFloat(-1.5f);
    AutoPtr<IFloat> large = NewFloat(1.5f);
    AutoPtr<IFloat> twin = NewFloat(-1.5f);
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
TEST(FloatTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CFloat, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CFloat", name.string());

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
        if (strcmp(interfaceName.string(), "IFloat") == 0) {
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
