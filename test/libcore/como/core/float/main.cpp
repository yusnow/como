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
#include <limits>
#include "como.core.FloatStatic.Class.h"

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

    // Nothing is not something to compare with: java answers a
    // NullPointerException there, and so does this library.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            large->CompareTo(nullptr, result));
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

/**
 * Two boxes of the same number are the same number: they answer true
 * to Equals and the same hash. A box of another number, and nothing
 * at all, are not this number.
 */
TEST(FloatTest, TestEqualsAndHashCode)
{
    AutoPtr<IFloat> one = NewFloat((Float)1.5);
    AutoPtr<IFloat> twin = NewFloat((Float)1.5);
    AutoPtr<IFloat> other = NewFloat((Float)2.5);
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
    EXPECT_EQ(NOERROR, twinObject->GetHashCode(twinHash));
    EXPECT_EQ(hash, twinHash);
    EXPECT_EQ(NOERROR, twinObject->GetHashCode(twinHash));
    EXPECT_EQ(hash, twinHash);
    EXPECT_EQ(NOERROR, otherObject->GetHashCode(otherHash));
    EXPECT_NE(hash, otherHash);

    // The hash is built out of the whole value, and not out of the
    // number it is cut down to: two of them that are the same only
    // in the width of an Integer do not answer the same hash.
    AutoPtr<IFloat> whole = NewFloat((Float)1.5);
    AutoPtr<IFloat> cutDown = NewFloat((Float)1.25);
    ASSERT_NE(nullptr, whole.Get());
    ASSERT_NE(nullptr, cutDown.Get());
    AutoPtr<IObject> wholeObject = IObject::Probe(whole.Get());
    AutoPtr<IObject> cutDownObject = IObject::Probe(cutDown.Get());
    ASSERT_NE(nullptr, wholeObject.Get());
    ASSERT_NE(nullptr, cutDownObject.Get());
    Long wholeHash = 0, cutDownHash = 0;
    EXPECT_EQ(NOERROR, wholeObject->GetHashCode(wholeHash));
    EXPECT_EQ(NOERROR, cutDownObject->GetHashCode(cutDownHash));
    EXPECT_NE(wholeHash, cutDownHash);
}

/**
 * A box writes out the number it holds.
 */
TEST(FloatTest, TestToString)
{
    {
        AutoPtr<IFloat> box = NewFloat((Float)1.5);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Float)1.5;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Float)1.5;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Float)1.5;
        EXPECT_STREQ("1.5", str.string()) << "value: " << (Float)1.5;
    }

    {
        AutoPtr<IFloat> box = NewFloat((Float)-2.25);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Float)-2.25;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Float)-2.25;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Float)-2.25;
        EXPECT_STREQ("-2.25", str.string()) << "value: " << (Float)-2.25;
    }

    {
        AutoPtr<IFloat> box = NewFloat((Float)0.0);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Float)0.0;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Float)0.0;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Float)0.0;
        EXPECT_STREQ("0.0", str.string()) << "value: " << (Float)0.0;
    }

}
//-------------------------------------------------------------------------
// The same four asked of a Float. harmony-tests java/lang/FloatTest holds
// these to the same contract as Double: Float.equals reads the bits of what
// it holds (Float.floatToIntBits), so a NaN is the same as another NaN and
// zero with a sign on it is not zero without one; and Float.compare puts a
// NaN above every other value.
//-------------------------------------------------------------------------

TEST(FloatTest, TwoNotANumbersAreAlike)
{
    Float nan = std::numeric_limits<Float>::quiet_NaN();
    EXPECT_TRUE(nan != nan) << "a NaN is not equal to itself under ==";

    AutoPtr<IFloat> a = NewFloat(nan);
    AutoPtr<IFloat> b = NewFloat(nan);
    Boolean same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(a)->Equals(b, same));
    EXPECT_TRUE(same) << "a boxed NaN equals another boxed NaN";
}

TEST(FloatTest, ZeroWithASignOnItIsNotZeroWithoutOne)
{
    EXPECT_TRUE(0.0f == -0.0f) << "zero and signed zero are equal under ==";

    AutoPtr<IFloat> a = NewFloat(0.0f);
    AutoPtr<IFloat> b = NewFloat(-0.0f);
    Boolean same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(a)->Equals(b, same));
    EXPECT_FALSE(same) << "a boxed 0.0 does not equal a boxed -0.0";
}

TEST(FloatTest, TheHashAgreesWithWhatEqualsSays)
{
    Float nan = std::numeric_limits<Float>::quiet_NaN();

    AutoPtr<IFloat> n1 = NewFloat(nan);
    AutoPtr<IFloat> n2 = NewFloat(nan);
    Long h1 = 0, h2 = 1;
    ASSERT_EQ(NOERROR, IObject::Probe(n1)->GetHashCode(h1));
    ASSERT_EQ(NOERROR, IObject::Probe(n2)->GetHashCode(h2));
    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(n1)->Equals(n2, same));
    EXPECT_TRUE(same) << "two NaNs are the same";
    EXPECT_EQ(h1, h2) << "two NaNs that are the same hash alike";

    AutoPtr<IFloat> z = NewFloat(0.0f);
    AutoPtr<IFloat> nz = NewFloat(-0.0f);
    Long hz = 0, hnz = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(z)->GetHashCode(hz));
    ASSERT_EQ(NOERROR, IObject::Probe(nz)->GetHashCode(hnz));
    Boolean zerosSame = true;
    ASSERT_EQ(NOERROR, IObject::Probe(z)->Equals(nz, zerosSame));
    EXPECT_FALSE(zerosSame) << "0.0 and -0.0 are not the same";
    EXPECT_NE(hz, hnz) << "two values that are not the same do not hash alike";
}

TEST(FloatTest, TheOrderThatFloatPutsTheseValuesIn)
{
    Float values[] = {
        -std::numeric_limits<Float>::infinity(),
        -std::numeric_limits<Float>::max(),
        -2.0f,
        -std::numeric_limits<Float>::min(),
        -0.0f,
         0.0f,
         std::numeric_limits<Float>::min(),
         2.0f,
         std::numeric_limits<Float>::max(),
         std::numeric_limits<Float>::infinity(),
         std::numeric_limits<Float>::quiet_NaN(),
    };
    const Integer n = 11;

    for (Integer i = 0; i < n; ++i) {
        AutoPtr<IFloat> a = NewFloat(values[i]);

        Integer self = 99;
        ASSERT_EQ(NOERROR, a->CompareTo(a, self)) << "i=" << i;
        EXPECT_EQ(0, self) << "a value compares equal to itself, i=" << i;

        for (Integer j = 0; j < n; ++j) {
            AutoPtr<IFloat> b = NewFloat(values[j]);
            Integer c = 99;
            ASSERT_EQ(NOERROR, a->CompareTo(b, c)) << "i=" << i << " j=" << j;
            Integer want = (i == j) ? 0 : (i < j ? -1 : 1);
            EXPECT_EQ(want, c) << "compareTo values[" << i << "] against values["
                               << j << "]";
        }
    }
}


int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}


/*------------------------------------------------------------------------
 * como::core::FloatStatic::Class -- the static members of java.lang.Float.
 *-----------------------------------------------------------------------*/
static AutoPtr<FloatStatic::Class> GetFloatClass()
{
    AutoPtr<IFloat> object;
    ECode ec = CFloat::New(0.0f, IID_IFloat, (IInterface**)&object);
    EXPECT_EQ(NOERROR, ec);
    return FloatStatic::Class::Probe(object.Get());
}

TEST(FloatTest, TestFloatClassIsServedByTheCoclass)
{
    ASSERT_NE(nullptr, GetFloatClass().Get());
}

TEST(FloatTest, TestParseFloatAndFloatToString)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    ASSERT_NE(nullptr, cls.Get());

    Float value = 0.0f;
    EXPECT_EQ(NOERROR, cls->ParseFloat(String("1.5"), value));
    EXPECT_FLOAT_EQ(1.5f, value);

    EXPECT_EQ(NOERROR, cls->ParseFloat(String("-2.25e1"), value));
    EXPECT_FLOAT_EQ(-22.5f, value);

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                                cls->ParseFloat(String("not a number"), value));

    String str;
    EXPECT_EQ(NOERROR, cls->ToString(1.5f, str));
    EXPECT_STREQ("1.5", str.string());
}

TEST(FloatTest, TestFloatToHexString)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToHexString(3.0f, str));
    EXPECT_STREQ("0x1.8p1", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString(1.0f, str));
    EXPECT_STREQ("0x1.0p0", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString(0.0f, str));
    EXPECT_STREQ("0x0.0p0", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString(-2.0f, str));
    EXPECT_STREQ("-0x1.0p1", str.string());
}

TEST(FloatTest, TestFloatIsNaNIsInfiniteIsFinite)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    ASSERT_NE(nullptr, cls.Get());

    Float nan = std::numeric_limits<Float>::quiet_NaN();
    Float inf = std::numeric_limits<Float>::infinity();

    Boolean answer = false;
    EXPECT_EQ(NOERROR, cls->IsNaN(nan, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->IsNaN(1.5f, answer));
    EXPECT_FALSE(answer);

    EXPECT_EQ(NOERROR, cls->IsInfinite(inf, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->IsInfinite(-inf, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->IsInfinite(1.5f, answer));
    EXPECT_FALSE(answer);

    EXPECT_EQ(NOERROR, cls->IsFinite(1.5f, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->IsFinite(nan, answer));
    EXPECT_FALSE(answer);
}

TEST(FloatTest, TestFloatMaxMinSumCompare)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    ASSERT_NE(nullptr, cls.Get());

    Float result = 0.0f;
    EXPECT_EQ(NOERROR, cls->Max(1.0f, 2.0f, result));
    EXPECT_FLOAT_EQ(2.0f, result);
    EXPECT_EQ(NOERROR, cls->Min(1.0f, 2.0f, result));
    EXPECT_FLOAT_EQ(1.0f, result);
    EXPECT_EQ(NOERROR, cls->Sum(1.0f, 2.0f, result));
    EXPECT_FLOAT_EQ(3.0f, result);

    Integer order = 0;
    EXPECT_EQ(NOERROR, cls->Compare(1.0f, 2.0f, order));
    EXPECT_EQ(-1, order);
    EXPECT_EQ(NOERROR, cls->Compare(2.0f, 1.0f, order));
    EXPECT_EQ(1, order);
    EXPECT_EQ(NOERROR, cls->Compare(2.0f, 2.0f, order));
    EXPECT_EQ(0, order);
}

TEST(FloatTest, TestFloatBitsAndHashCode)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer bits = 0;
    EXPECT_EQ(NOERROR, cls->FloatToIntBits(1.0f, bits));
    EXPECT_EQ(0x3f800000, bits);

    EXPECT_EQ(NOERROR, cls->FloatToRawIntBits(1.0f, bits));
    EXPECT_EQ(0x3f800000, bits);

    Float value = 0.0f;
    EXPECT_EQ(NOERROR, cls->IntBitsToFloat(0x3f800000, value));
    EXPECT_FLOAT_EQ(1.0f, value);

    Integer hash = 0;
    EXPECT_EQ(NOERROR, cls->HashCode(1.0f, hash));
    EXPECT_EQ(0x3f800000, hash);
}

TEST(FloatTest, TestFloatValueOf)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    ASSERT_NE(nullptr, cls.Get());

    AutoPtr<IFloat> object;
    ASSERT_EQ(NOERROR, cls->ValueOf(1.5f, object));
    ASSERT_NE(nullptr, object.Get());

    Float held = 0.0f;
    EXPECT_EQ(NOERROR, object->GetValue(held));
    EXPECT_FLOAT_EQ(1.5f, held);

    AutoPtr<IFloat> fromText;
    ASSERT_EQ(NOERROR, cls->ValueOf(String("2.5"), fromText));
    ASSERT_NE(nullptr, fromText.Get());
    EXPECT_EQ(NOERROR, fromText->GetValue(held));
    EXPECT_FLOAT_EQ(2.5f, held);
}
//--------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/lang/FloatTest.java
//       harmony/tests/java/lang/DoubleTest.java
//
// test_toString: what a number says of itself standing in a box is what the
// static method says of the same number - java/lang/Float.java has one call
// the other.
//--------------------------------------------------------------------------

static void TheNumbersWrittenOutByAndroidsFloatTest(
    /* [out] */ Array<Float>& values,
    /* [out] */ Array<String>& expected)
{
    values = Array<Float>(5);
    expected = Array<String>(5);
    values[0] = 12.90898f;
    expected[0] = String("12.90898");
    values[1] = 1.7014118346046924e+38f;
    expected[1] = String("1.7014118E38");
    values[2] = 1e19f;
    expected[2] = String("1.0E19");
    values[3] = 1e-36f;
    expected[3] = String("1.0E-36");
    values[4] = 1.0e-38f;
    expected[4] = String("1.0E-38");
}

TEST(FloatTest, WhatANumberHeldInABoxSaysIsWhatTheClassSaysOfIt)
{
    Array<Float> values;
    Array<String> expected;
    TheNumbersWrittenOutByAndroidsFloatTest(values, expected);

    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    ASSERT_NE(nullptr, cls.Get());

    for (Integer i = 0; i < values.GetLength(); i++) {
        AutoPtr<IFloat> box = NewFloat(values[i]);
        ASSERT_NE(nullptr, box.Get()) << "number at index " << i;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "number at index " << i;

        String said, saidByTheClass;
        EXPECT_EQ(NOERROR, object->ToString(said)) << "number at index " << i;
        EXPECT_EQ(NOERROR, cls->ToString(values[i], saidByTheClass))
                << "number at index " << i;

        EXPECT_STREQ(expected[i].string(), said.string())
                << "number at index " << i;
        EXPECT_STREQ(saidByTheClass.string(), said.string())
                << "number at index " << i << ": the box and the class differ";
    }
}
