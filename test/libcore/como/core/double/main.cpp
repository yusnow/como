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
#include <limits>
#include "como.core.DoubleStatic.Class.h"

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
    EXPECT_EQ(NOERROR, twinObject->GetHashCode(twinHash));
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
        EXPECT_STREQ("1.5", str.string()) << "value: " << (Double)1.5;
    }

    {
        AutoPtr<IDouble> box = NewDouble((Double)-2.25);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Double)-2.25;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Double)-2.25;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Double)-2.25;
        EXPECT_STREQ("-2.25", str.string()) << "value: " << (Double)-2.25;
    }

    {
        AutoPtr<IDouble> box = NewDouble((Double)0.0);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Double)0.0;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Double)0.0;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Double)0.0;
        EXPECT_STREQ("0.0", str.string()) << "value: " << (Double)0.0;
    }

}
//-------------------------------------------------------------------------
// What a Double answers when it is asked whether it is the same as another.
//
// These follow harmony-tests java/lang/DoubleTest.test_equalsLjava_lang_Object
// and test_compareToLjava_lang_Double. A Double is not simply the number it
// holds: two of them are the same when the bits of what they hold are the
// same, which is why a NaN is the same as another NaN (though no NaN is equal
// to anything, itself included, under ==) and why zero with a sign on it is
// not the same as zero without one (though the two are equal under ==).
//-------------------------------------------------------------------------

TEST(DoubleTest, TwoNotANumbersAreAlike)
{
    // Assert 3 of test_equalsLjava_lang_Object: NaN != NaN, but a boxed NaN
    // equals another boxed NaN.
    Double nan = std::numeric_limits<Double>::quiet_NaN();
    EXPECT_TRUE(nan != nan) << "a NaN is not equal to itself under ==";

    AutoPtr<IDouble> a = NewDouble(nan);
    AutoPtr<IDouble> b = NewDouble(nan);
    Boolean same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(a)->Equals(b, same));
    EXPECT_TRUE(same) << "a boxed NaN equals another boxed NaN";
}

TEST(DoubleTest, ZeroWithASignOnItIsNotZeroWithoutOne)
{
    // Assert 5 of test_equalsLjava_lang_Object, the other half of the same
    // pair: 0d == -0d, but a boxed 0.0 does not equal a boxed -0.0.
    EXPECT_TRUE(0.0 == -0.0) << "zero and signed zero are equal under ==";

    AutoPtr<IDouble> a = NewDouble(0.0);
    AutoPtr<IDouble> b = NewDouble(-0.0);
    Boolean same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(a)->Equals(b, same));
    EXPECT_FALSE(same) << "a boxed 0.0 does not equal a boxed -0.0";
}

TEST(DoubleTest, TheHashAgreesWithWhatEqualsSays)
{
    // The two together. Two things that answer equal must answer the same
    // hash, and a hash worked out of the bits is what makes that true of a
    // NaN and false of the two zeros - so these four answers stand or fall
    // as one.
    Double nan = std::numeric_limits<Double>::quiet_NaN();

    AutoPtr<IDouble> n1 = NewDouble(nan);
    AutoPtr<IDouble> n2 = NewDouble(nan);
    Long h1 = 0, h2 = 1;
    ASSERT_EQ(NOERROR, IObject::Probe(n1)->GetHashCode(h1));
    ASSERT_EQ(NOERROR, IObject::Probe(n2)->GetHashCode(h2));
    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(n1)->Equals(n2, same));
    EXPECT_TRUE(same) << "two NaNs are the same";
    EXPECT_EQ(h1, h2) << "two NaNs that are the same hash alike";

    AutoPtr<IDouble> z = NewDouble(0.0);
    AutoPtr<IDouble> nz = NewDouble(-0.0);
    Long hz = 0, hnz = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(z)->GetHashCode(hz));
    ASSERT_EQ(NOERROR, IObject::Probe(nz)->GetHashCode(hnz));
    Boolean zerosSame = true;
    ASSERT_EQ(NOERROR, IObject::Probe(z)->Equals(nz, zerosSame));
    EXPECT_FALSE(zerosSame) << "0.0 and -0.0 are not the same";
    EXPECT_NE(hz, hnz) << "two values that are not the same do not hash alike";

    // And the ordinary case, from test_hashCode: equal values, equal hashes.
    for (Integer i = -50; i < 50; ++i) {
        AutoPtr<IDouble> x = NewDouble((Double)i);
        AutoPtr<IDouble> y = NewDouble((Double)i);
        Long hx = 0, hy = 1;
        ASSERT_EQ(NOERROR, IObject::Probe(x)->GetHashCode(hx)) << "i=" << i;
        ASSERT_EQ(NOERROR, IObject::Probe(y)->GetHashCode(hy)) << "i=" << i;
        EXPECT_EQ(hx, hy) << "equal values hash alike, i=" << i;
    }
}

TEST(DoubleTest, TheOrderThatDoublePutsTheseValuesIn)
{
    // test_compareToLjava_lang_Double gives these in the order Double puts
    // them in: a NaN is the greatest of them, and zero with a sign on it
    // comes before zero without one.
    Double values[] = {
        -std::numeric_limits<Double>::infinity(),
        -std::numeric_limits<Double>::max(),
        -2.0,
        -std::numeric_limits<Double>::min(),
        -0.0,
         0.0,
         std::numeric_limits<Double>::min(),
         2.0,
         std::numeric_limits<Double>::max(),
         std::numeric_limits<Double>::infinity(),
         std::numeric_limits<Double>::quiet_NaN(),
    };
    const Integer n = 11;

    for (Integer i = 0; i < n; ++i) {
        AutoPtr<IDouble> a = NewDouble(values[i]);

        Integer self = 99;
        ASSERT_EQ(NOERROR, a->CompareTo(a, self)) << "i=" << i;
        EXPECT_EQ(0, self) << "a value compares equal to itself, i=" << i;

        for (Integer j = 0; j < n; ++j) {
            AutoPtr<IDouble> b = NewDouble(values[j]);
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
 * como::core::DoubleStatic::Class -- the static members of java.lang.Double.
 *-----------------------------------------------------------------------*/
static AutoPtr<DoubleStatic::Class> GetDoubleClass()
{
    AutoPtr<IDouble> object;
    ECode ec = CDouble::New(0.0, IID_IDouble, (IInterface**)&object);
    EXPECT_EQ(NOERROR, ec);
    return DoubleStatic::Class::Probe(object.Get());
}

TEST(DoubleTest, TestDoubleClassIsServedByTheCoclass)
{
    ASSERT_NE(nullptr, GetDoubleClass().Get());
}

TEST(DoubleTest, TestParseDoubleAndDoubleToString)
{
    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    ASSERT_NE(nullptr, cls.Get());

    Double value = 0.0;
    EXPECT_EQ(NOERROR, cls->ParseDouble(String("1.5"), value));
    EXPECT_DOUBLE_EQ(1.5, value);

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                            cls->ParseDouble(String("not a number"), value));

    String str;
    EXPECT_EQ(NOERROR, cls->ToString(1.5, str));
    EXPECT_STREQ("1.5", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString(3.0, str));
    EXPECT_STREQ("0x1.8p1", str.string());
}

TEST(DoubleTest, TestDoubleIsNaNIsInfiniteIsFinite)
{
    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    ASSERT_NE(nullptr, cls.Get());

    Double nan = std::numeric_limits<Double>::quiet_NaN();
    Double inf = std::numeric_limits<Double>::infinity();

    Boolean answer = false;
    EXPECT_EQ(NOERROR, cls->IsNaN(nan, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->IsNaN(1.5, answer));
    EXPECT_FALSE(answer);

    EXPECT_EQ(NOERROR, cls->IsInfinite(-inf, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->IsFinite(1.5, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->IsFinite(nan, answer));
    EXPECT_FALSE(answer);
}

TEST(DoubleTest, TestDoubleMaxMinSumCompare)
{
    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    ASSERT_NE(nullptr, cls.Get());

    Double result = 0.0;
    EXPECT_EQ(NOERROR, cls->Max(1.0, 2.0, result));
    EXPECT_DOUBLE_EQ(2.0, result);
    EXPECT_EQ(NOERROR, cls->Min(1.0, 2.0, result));
    EXPECT_DOUBLE_EQ(1.0, result);
    EXPECT_EQ(NOERROR, cls->Sum(1.5, 2.0, result));
    EXPECT_DOUBLE_EQ(3.5, result);

    Integer order = 0;
    EXPECT_EQ(NOERROR, cls->Compare(1.0, 2.0, order));
    EXPECT_EQ(-1, order);
    EXPECT_EQ(NOERROR, cls->Compare(2.0, 2.0, order));
    EXPECT_EQ(0, order);
}

TEST(DoubleTest, TestDoubleBitsAndHashCode)
{
    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    ASSERT_NE(nullptr, cls.Get());

    Long bits = 0;
    EXPECT_EQ(NOERROR, cls->DoubleToLongBits(1.0, bits));
    EXPECT_EQ(0x3ff0000000000000LL, bits);

    EXPECT_EQ(NOERROR, cls->DoubleToRawLongBits(1.0, bits));
    EXPECT_EQ(0x3ff0000000000000LL, bits);

    Double value = 0.0;
    EXPECT_EQ(NOERROR, cls->LongBitsToDouble(0x3ff0000000000000LL, value));
    EXPECT_DOUBLE_EQ(1.0, value);

    Integer hash = 0;
    EXPECT_EQ(NOERROR, cls->HashCode(1.0, hash));
    EXPECT_EQ((Integer)(0x3ff0000000000000LL ^ 0x3ff00000LL), hash);
}

TEST(DoubleTest, TestDoubleValueOf)
{
    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    ASSERT_NE(nullptr, cls.Get());

    AutoPtr<IDouble> object;
    ASSERT_EQ(NOERROR, cls->ValueOf(1.5, object));
    ASSERT_NE(nullptr, object.Get());

    Double held = 0.0;
    EXPECT_EQ(NOERROR, object->GetValue(held));
    EXPECT_DOUBLE_EQ(1.5, held);

    AutoPtr<IDouble> fromText;
    ASSERT_EQ(NOERROR, cls->ValueOf(String("2.5"), fromText));
    ASSERT_NE(nullptr, fromText.Get());
    EXPECT_EQ(NOERROR, fromText->GetValue(held));
    EXPECT_DOUBLE_EQ(2.5, held);
}
//--------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/lang/DoubleTest.java
//       harmony/tests/java/lang/DoubleTest.java
//
// test_toString: what a number says of itself standing in a box is what the
// static method says of the same number - java/lang/Float.java has one call
// the other.
//--------------------------------------------------------------------------

static void TheNumbersWrittenOutByAndroidsDoubleTest(
    /* [out] */ Array<Double>& values,
    /* [out] */ Array<String>& expected)
{
    values = Array<Double>(5);
    expected = Array<String>(5);
    values[0] = 12.90898;
    expected[0] = String("12.90898");
    values[1] = 1.7014118346046924e+308;
    expected[1] = String("1.7014118346046924E308");
    values[2] = 1e19;
    expected[2] = String("1.0E19");
    values[3] = 1e-36;
    expected[3] = String("1.0E-36");
    values[4] = 1.0e-38;
    expected[4] = String("1.0E-38");
}

TEST(DoubleTest, WhatANumberHeldInABoxSaysIsWhatTheClassSaysOfIt)
{
    Array<Double> values;
    Array<String> expected;
    TheNumbersWrittenOutByAndroidsDoubleTest(values, expected);

    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    ASSERT_NE(nullptr, cls.Get());

    for (Integer i = 0; i < values.GetLength(); i++) {
        AutoPtr<IDouble> box = NewDouble(values[i]);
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
