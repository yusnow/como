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

#include "como.core.CDouble.h"
#include "como.core.IComparable.h"
#include "como.core.IDouble.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <cmath>

using namespace como;
using namespace como::core;

static AutoPtr<IDouble> NewDouble(
    /* [in] */ Double value)
{
    AutoPtr<IDouble> dbl;
    ECode ec = CDouble::New(value, IID_IDouble, (IInterface**)&dbl);
    EXPECT_EQ(NOERROR, ec);
    return dbl;
}

/**
 * CDouble is the boxed form of a Double, created through the factory
 * the code generator emits for the coclass.
 */
TEST(DoubleTest, TestIsRegisteredAsDouble)
{
    AutoPtr<IDouble> dbl = NewDouble(3.141592653589793);
    ASSERT_NE(nullptr, dbl.Get());

    EXPECT_NE(nullptr, IComparable::Probe(dbl.Get()));
}

/**
 * The value of the box is the value it was created with, and it
 * narrows to the other numbers the way a C++ cast does.
 */
TEST(DoubleTest, TestValueAndConversions)
{
    AutoPtr<IDouble> dbl = NewDouble(3.75);
    ASSERT_NE(nullptr, dbl.Get());

    Double value = 0.0;
    EXPECT_EQ(NOERROR, dbl->GetValue(value));
    EXPECT_DOUBLE_EQ(3.75, value);

    EXPECT_EQ(NOERROR, dbl->DoubleValue(value));
    EXPECT_DOUBLE_EQ(3.75, value);

    Byte b = 0;
    EXPECT_EQ(NOERROR, dbl->ByteValue(b));
    EXPECT_EQ(3, (Integer)b);

    Short s = 0;
    EXPECT_EQ(NOERROR, dbl->ShortValue(s));
    EXPECT_EQ(3, (Integer)s);

    Integer i = 0;
    EXPECT_EQ(NOERROR, dbl->IntegerValue(i));
    EXPECT_EQ(3, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, dbl->LongValue(l));
    EXPECT_EQ(3LL, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, dbl->FloatValue(f));
    EXPECT_FLOAT_EQ(3.75f, f);
}

/**
 * A Double is not only a number: the infinities and the NaN are values
 * of their own, and the box has to tell them apart.
 */
TEST(DoubleTest, TestInfinityAndNaN)
{
    AutoPtr<IDouble> finite = NewDouble(1.0);
    AutoPtr<IDouble> positive = NewDouble(INFINITY);
    AutoPtr<IDouble> negative = NewDouble(-INFINITY);
    AutoPtr<IDouble> nan = NewDouble(NAN);
    ASSERT_NE(nullptr, finite.Get());
    ASSERT_NE(nullptr, positive.Get());
    ASSERT_NE(nullptr, negative.Get());
    ASSERT_NE(nullptr, nan.Get());

    Boolean result = true;

    EXPECT_EQ(NOERROR, finite->IsInfinite(result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, finite->IsNaN(result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, positive->IsInfinite(result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, positive->IsNaN(result));
    EXPECT_FALSE(result);

    // the sign of an infinity does not make it a number
    EXPECT_EQ(NOERROR, negative->IsInfinite(result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, nan->IsNaN(result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, nan->IsInfinite(result));
    EXPECT_FALSE(result);
}

/**
 * A Double holds the biggest of the finite numbers: it is a value of
 * its own and not an infinity.
 */
TEST(DoubleTest, TestExtremeValues)
{
    static const Double VALUES[] = {
        0.0, -0.0, 1.0, -1.0, 4.9e-324, 1.7976931348623157e308
    };
    static const Integer VALUE_NUMBER =
            sizeof(VALUES) / sizeof(VALUES[0]);

    for (Integer i = 0; i < VALUE_NUMBER; i++) {
        AutoPtr<IDouble> dbl = NewDouble(VALUES[i]);
        ASSERT_NE(nullptr, dbl.Get()) << "value: " << VALUES[i];

        Double value = 0.0;
        EXPECT_EQ(NOERROR, dbl->GetValue(value)) << "value: " << VALUES[i];
        EXPECT_DOUBLE_EQ(VALUES[i], value) << "value: " << VALUES[i];

        Boolean result = true;
        EXPECT_EQ(NOERROR, dbl->IsInfinite(result)) << "value: " << VALUES[i];
        EXPECT_FALSE(result) << "value: " << VALUES[i];
    }
}

/**
 * The three ways out of a comparison, and the "less" an object that is
 * not a boxed Double answers with.
 */
TEST(DoubleTest, TestCompareTo)
{
    AutoPtr<IDouble> small = NewDouble(-1.5);
    AutoPtr<IDouble> large = NewDouble(1.5);
    AutoPtr<IDouble> twin = NewDouble(-1.5);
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
TEST(DoubleTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CDouble, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CDouble", name.string());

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
        if (strcmp(interfaceName.string(), "IDouble") == 0) {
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
