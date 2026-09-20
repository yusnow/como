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

/**
 * Two boxes of the same number are the same number: they answer true
 * to Equals and the same hash. A box of another number, and nothing
 * at all, are not this number.
 */
TEST(DoubleTest, TestEqualsAndHashCode)
{
    AutoPtr<IDouble> one = NewDouble((Double)1.5);
    AutoPtr<IDouble> twin = NewDouble((Double)1.5);
    AutoPtr<IDouble> other = NewDouble((Double)2.5);
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, twin.Get());
    ASSERT_NE(nullptr, other.Get());

    // The equality and the hash of a boxed number are read through
    // the contract every object answers to.
    AutoPtr<IObject> object = IObject::Probe(one.Get());
    AutoPtr<IObject> twinObject = IObject::Probe(twin.Get());
    AutoPtr<IObject> otherObject = IObject::Probe(other.Get());
    ASSERT_NE(nullptr, object.Get());
    ASSERT_NE(nullptr, twinObject.Get());
    ASSERT_NE(nullptr, otherObject.Get());

    // It is equal to itself, and to a box of the same number.
    Boolean same = false;
    EXPECT_EQ(NOERROR, object->Equals(one.Get(), same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, object->Equals(twin.Get(), same));
    EXPECT_TRUE(same);

    // It is not equal to a box of another number, and there is
    // nothing to be equal to in a null argument.
    EXPECT_EQ(NOERROR, object->Equals(other.Get(), same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, object->Equals(nullptr, same));
    EXPECT_FALSE(same);

    // Equal values answer the same hash, and the hash of a value is
    // the one it answers every time it is asked for.
    Long hash = 0, twinHash = 0, otherHash = 0;
    EXPECT_EQ(NOERROR, object->GetHashCode(hash));
    EXPECT_EQ(NOERROR, object->GetHashCode(twinHash));
    EXPECT_EQ(hash, twinHash);
    EXPECT_EQ(NOERROR, twinObject->GetHashCode(twinHash));
    EXPECT_EQ(hash, twinHash);
    EXPECT_EQ(NOERROR, otherObject->GetHashCode(otherHash));
    EXPECT_NE(hash, otherHash);

    // The hash is built out of the whole value, and not out of the
    // number it is cut down to: two of them that are the same only
    // in the width of an Integer do not answer the same hash, and
    // neither do two that differ only after the decimal point.
    static const struct {
        Double whole;
        Double cutDown;
    } PAIRS[] = {
        { 4294967296.0, 0.0 },
        { 1.5, 1.25 }
    };
    static const Integer PAIR_NUMBER = sizeof(PAIRS) / sizeof(PAIRS[0]);

    for (Integer i = 0; i < PAIR_NUMBER; i++) {
        AutoPtr<IDouble> whole = NewDouble(PAIRS[i].whole);
        AutoPtr<IDouble> cutDown = NewDouble(PAIRS[i].cutDown);
        ASSERT_NE(nullptr, whole.Get()) << "value: " << PAIRS[i].whole;
        ASSERT_NE(nullptr, cutDown.Get()) << "value: " << PAIRS[i].whole;
        AutoPtr<IObject> wholeObject = IObject::Probe(whole.Get());
        AutoPtr<IObject> cutDownObject = IObject::Probe(cutDown.Get());
        ASSERT_NE(nullptr, wholeObject.Get()) << "value: " << PAIRS[i].whole;
        ASSERT_NE(nullptr, cutDownObject.Get()) << "value: " << PAIRS[i].whole;
        Long wholeHash = 0, cutDownHash = 0;
        EXPECT_EQ(NOERROR, wholeObject->GetHashCode(wholeHash))
                << "value: " << PAIRS[i].whole;
        EXPECT_EQ(NOERROR, cutDownObject->GetHashCode(cutDownHash))
                << "value: " << PAIRS[i].whole;
        EXPECT_NE(wholeHash, cutDownHash) << "value: " << PAIRS[i].whole;
    }
}

/**
 * A box writes out the number it holds.
 */
TEST(DoubleTest, TestToString)
{
    {
        AutoPtr<IDouble> box = NewDouble((Double)1.5);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Double)1.5;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Double)1.5;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Double)1.5;
        EXPECT_STREQ("1.500000", str.string()) << "value: " << (Double)1.5;
    }

    {
        AutoPtr<IDouble> box = NewDouble((Double)-2.25);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Double)-2.25;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Double)-2.25;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Double)-2.25;
        EXPECT_STREQ("-2.250000", str.string()) << "value: " << (Double)-2.25;
    }

    {
        AutoPtr<IDouble> box = NewDouble((Double)0.0);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Double)0.0;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Double)0.0;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Double)0.0;
        EXPECT_STREQ("0.000000", str.string()) << "value: " << (Double)0.0;
    }

}
int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
