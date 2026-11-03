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
#include "como/core/Math.h"
#include "como.core.IComparable.h"
#include "como.core.IDouble.h"
#include "libcore.h"
#include <comoapi.h>
#include <como/core/StringUtils.h>
#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include "como.core.DoubleStatic.Class.h"

using namespace como;
using namespace como::core;
using como::core::Math;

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

//-------------------------------------------------------------------------
// What java answers of the values a double box can hold, and of pairs of
// them. Every answer is a number or a piece of text java decides; the figures
// of a number of the language are compared as the bits they are made of,
// because two spellings of one value are the same answer while one bit of
// difference in the last place is not.
//-------------------------------------------------------------------------

/** One value and what java answers of it. */
struct AnsweredOfADouble {
    const char* figures;
    const char* answers;
};

/** Two values and what java answers of the pair. */
struct AnsweredOfTwoDoubles {
    const char* one;
    const char* other;
    const char* answers;
};

/** The figures of a word, as java writes them. */
static String HexOfALong(
    /* [in] */ Long word)
{
    return String::Format("%llx", (unsigned long long)word);
}

/** 1 or 0, the way java's booleans are written in the table. */
static String FlagOf(
    /* [in] */ Boolean said)
{
    return said ? String("1") : String("0");
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal94(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** What java answers of one value. */
static String AskOfOneDouble(
    /* [in] */ Long figures)
{
    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }
    Double value = Math::LongBitsToDouble(figures);

    AutoPtr<IDouble> box;
    if (FAILED(CDouble::New(value, IID_IDouble, (IInterface**)&box))) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    String text;
    Long word = 0;
    Integer number = 0;
    Boolean said = false;
    Byte b = 0;
    Short s = 0;
    Integer i = 0;
    Long l = 0;
    Float f = 0.0f;
    Double d = 0.0;

    ec = cls->ToString(value, text);
    answers.push_back(SUCCEEDED(ec) ? text : NameOfTheRefusal94(ec));
    ec = cls->ToHexString(value, text);
    answers.push_back(SUCCEEDED(ec) ? text : NameOfTheRefusal94(ec));

    ec = cls->IsNaN(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf(said) : NameOfTheRefusal94(ec));
    ec = cls->IsInfinite(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf(said) : NameOfTheRefusal94(ec));
    ec = cls->IsFinite(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf(said) : NameOfTheRefusal94(ec));

    ec = cls->DoubleToLongBits(value, word);
    answers.push_back(SUCCEEDED(ec) ? HexOfALong(word) : NameOfTheRefusal94(ec));
    ec = cls->DoubleToRawLongBits(value, word);
    answers.push_back(SUCCEEDED(ec) ? HexOfALong(word) : NameOfTheRefusal94(ec));
    ec = cls->HashCode(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal94(ec));

    ec = box->ByteValue(b);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)b)
            : NameOfTheRefusal94(ec));
    ec = box->ShortValue(s);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)s)
            : NameOfTheRefusal94(ec));
    ec = box->IntegerValue(i);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", i)
            : NameOfTheRefusal94(ec));
    ec = box->LongValue(l);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", l)
            : NameOfTheRefusal94(ec));
    ec = box->FloatValue(f);
    answers.push_back(SUCCEEDED(ec)
            ? String::Format("%d", (Integer)Math::FloatToRawIntegerBits(f))
            : NameOfTheRefusal94(ec));
    ec = box->DoubleValue(d);
    answers.push_back(SUCCEEDED(ec) ? HexOfALong(Math::DoubleToRawLongBits(d))
            : NameOfTheRefusal94(ec));

    AutoPtr<IObject> face = IObject::Probe(box.Get());
    ec = face->GetHashCode(l);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", l)
            : NameOfTheRefusal94(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

/** What java answers of two values taken together. */
static String AskOfTwoDoubles(
    /* [in] */ Long one,
    /* [in] */ Long other)
{
    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }
    Double a = Math::LongBitsToDouble(one);
    Double b = Math::LongBitsToDouble(other);

    std::vector<String> answers;
    ECode ec = NOERROR;
    Double result = 0.0;
    Integer order = 0;

    ec = cls->Max(a, b, result);
    answers.push_back(SUCCEEDED(ec) ? HexOfALong(Math::DoubleToRawLongBits(result))
            : NameOfTheRefusal94(ec));
    ec = cls->Min(a, b, result);
    answers.push_back(SUCCEEDED(ec) ? HexOfALong(Math::DoubleToRawLongBits(result))
            : NameOfTheRefusal94(ec));
    ec = cls->Sum(a, b, result);
    answers.push_back(SUCCEEDED(ec) ? HexOfALong(Math::DoubleToRawLongBits(result))
            : NameOfTheRefusal94(ec));
    ec = cls->Compare(a, b, order);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", order)
            : NameOfTheRefusal94(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfADouble ANSWERED_OF_EACH_DOUBLE_BOX[] = {
    { "0", "0.0|0x0.0p0|0|0|1|0|0|0|0|0|0|0|0|0|0" },
    { "8000000000000000", "-0.0|-0x0.0p0|0|0|1|8000000000000000|8000000000000000|-2147483648|0|0|0|0|-2147483648|8000000000000000|-2147483648" },
    { "3ff0000000000000", "1.0|0x1.0p0|0|0|1|3ff0000000000000|3ff0000000000000|1072693248|1|1|1|1|1065353216|3ff0000000000000|1072693248" },
    { "bff0000000000000", "-1.0|-0x1.0p0|0|0|1|bff0000000000000|bff0000000000000|-1074790400|-1|-1|-1|-1|-1082130432|bff0000000000000|-1074790400" },
    { "3fe0000000000000", "0.5|0x1.0p-1|0|0|1|3fe0000000000000|3fe0000000000000|1071644672|0|0|0|0|1056964608|3fe0000000000000|1071644672" },
    { "3ff8000000000000", "1.5|0x1.8p0|0|0|1|3ff8000000000000|3ff8000000000000|1073217536|1|1|1|1|1069547520|3ff8000000000000|1073217536" },
    { "7fefffffffffffff", "1.7976931348623157E308|0x1.fffffffffffffp1023|0|0|1|7fefffffffffffff|7fefffffffffffff|-2146435072|-1|-1|2147483647|9223372036854775807|2139095040|7fefffffffffffff|-2146435072" },
    { "ffefffffffffffff", "-1.7976931348623157E308|-0x1.fffffffffffffp1023|0|0|1|ffefffffffffffff|ffefffffffffffff|1048576|0|0|-2147483648|-9223372036854775808|-8388608|ffefffffffffffff|1048576" },
    { "10000000000000", "2.2250738585072014E-308|0x1.0p-1022|0|0|1|10000000000000|10000000000000|1048576|0|0|0|0|0|10000000000000|1048576" },
    { "fffffffffffff", "2.225073858507201E-308|0x0.fffffffffffffp-1022|0|0|1|fffffffffffff|fffffffffffff|-1048576|0|0|0|0|0|fffffffffffff|-1048576" },
    { "1", "4.9E-324|0x0.0000000000001p-1022|0|0|1|1|1|1|0|0|0|0|0|1|1" },
    { "8000000000000001", "-4.9E-324|-0x0.0000000000001p-1022|0|0|1|8000000000000001|8000000000000001|-2147483647|0|0|0|0|-2147483648|8000000000000001|-2147483647" },
    { "7ff0000000000000", "Infinity|Infinity|0|1|0|7ff0000000000000|7ff0000000000000|2146435072|-1|-1|2147483647|9223372036854775807|2139095040|7ff0000000000000|2146435072" },
    { "fff0000000000000", "-Infinity|-Infinity|0|1|0|fff0000000000000|fff0000000000000|-1048576|0|0|-2147483648|-9223372036854775808|-8388608|fff0000000000000|-1048576" },
    { "7ff8000000000000", "NaN|NaN|1|0|0|7ff8000000000000|7ff8000000000000|2146959360|0|0|0|0|2143289344|7ff8000000000000|2146959360" },
    { "fff8000000000000", "NaN|NaN|1|0|0|7ff8000000000000|fff8000000000000|2146959360|0|0|0|0|-4194304|fff8000000000000|2146959360" },
    { "7ff0000000000001", "NaN|NaN|1|0|0|7ff8000000000000|7ff0000000000001|2146959360|0|0|0|0|2143289344|7ff0000000000001|2146959360" },
    { "4340000000000000", "9.007199254740992E15|0x1.0p53|0|0|1|4340000000000000|4340000000000000|1128267776|-1|-1|2147483647|9007199254740992|1509949440|4340000000000000|1128267776" },
    { "4340000000000001", "9.007199254740994E15|0x1.0000000000001p53|0|0|1|4340000000000001|4340000000000001|1128267777|-1|-1|2147483647|9007199254740994|1509949440|4340000000000001|1128267777" },
    { "3ff199999999999a", "1.1|0x1.199999999999ap0|0|0|1|3ff199999999999a|3ff199999999999a|-1503133693|1|1|1|1|1066192077|3ff199999999999a|-1503133693" },
    { "4009000000000000", "3.125|0x1.9p1|0|0|1|4009000000000000|4009000000000000|1074331648|3|3|3|3|1078460416|4009000000000000|1074331648" },
    { "40fe240c9fcb0c02", "123456.789012|0x1.e240c9fcb0c02p16|0|0|1|40fe240c9fcb0c02|40fe240c9fcb0c02|-550164466|64|-7616|123456|123456|1206984805|40fe240c9fcb0c02|-550164466" },
    { "4415af1d78b58c40", "1.0E20|0x1.5af1d78b58c4p66|0|0|1|4415af1d78b58c40|4415af1d78b58c40|1017127773|-1|-1|2147483647|9223372036854775807|1621981420|4415af1d78b58c40|1017127773" },
    { "416312d000000000", "1.0E7|0x1.312dp23|0|0|1|416312d000000000|416312d000000000|1097011920|-128|-27008|10000000|10000000|1259902592|416312d000000000|1097011920" },
    { "3f50624dd2f1a9fc", "0.001|0x1.0624dd2f1a9fcp-10|0|0|1|3f50624dd2f1a9fc|3f50624dd2f1a9fc|-308163663|0|0|0|0|981668463|3f50624dd2f1a9fc|-308163663" },
    { "7e37e43c8800759c", "1.0E300|0x1.7e43c8800759cp996|0|0|1|7e37e43c8800759c|7e37e43c8800759c|-164130400|-1|-1|2147483647|9223372036854775807|2139095040|7e37e43c8800759c|-164130400" },
    { "54b249ad2594c37d", "1.0E100|0x1.249ad2594c37dp332|0|0|1|54b249ad2594c37d|54b249ad2594c37d|1898351312|-1|-1|2147483647|9223372036854775807|2139095040|54b249ad2594c37d|1898351312" },
    { "2", "1.0E-323|0x0.0000000000002p-1022|0|0|1|2|2|2|0|0|0|0|0|2|2" },
    { "3fd5555555555555", "0.3333333333333333|0x1.5555555555555p-2|0|0|1|3fd5555555555555|3fd5555555555555|1786773504|0|0|0|0|1051372203|3fd5555555555555|1786773504" },
    { "c330000000000000", "-4.503599627370496E15|-0x1.0p52|0|0|1|c330000000000000|c330000000000000|-1020264448|0|0|-2147483648|-4503599627370496|-645922816|c330000000000000|-1020264448" },
};

static const AnsweredOfTwoDoubles ANSWERED_OF_EACH_PAIR_OF_BOXES[] = {
    { "3ff0000000000000", "4000000000000000", "4000000000000000|3ff0000000000000|4008000000000000|-1" },
    { "7ff8000000000000", "3ff0000000000000", "7ff8000000000000|7ff8000000000000|7ff8000000000000|1" },
    { "3ff0000000000000", "7ff8000000000000", "7ff8000000000000|7ff8000000000000|7ff8000000000000|-1" },
    { "0", "8000000000000000", "0|8000000000000000|0|1" },
    { "8000000000000000", "0", "0|8000000000000000|0|-1" },
    { "7ff0000000000000", "fff0000000000000", "7ff0000000000000|fff0000000000000|fff8000000000000|1" },
    { "7ff0000000000000", "7ff0000000000000", "7ff0000000000000|7ff0000000000000|7ff0000000000000|0" },
    { "8000000000000000", "3ff0000000000000", "3ff0000000000000|8000000000000000|3ff0000000000000|-1" },
    { "3ff0000000000000", "3ff0000000000000", "3ff0000000000000|3ff0000000000000|4000000000000000|0" },
    { "7fefffffffffffff", "7fefffffffffffff", "7fefffffffffffff|7fefffffffffffff|7ff0000000000000|0" },
    { "1", "0", "1|0|1|1" },
};

#define HOW_MANY_ANSWERED_OF_A_BOX \
    ((Integer)(sizeof(ANSWERED_OF_EACH_DOUBLE_BOX) / \
               sizeof(ANSWERED_OF_EACH_DOUBLE_BOX[0])))

#define HOW_MANY_ANSWERED_OF_A_PAIR \
    ((Integer)(sizeof(ANSWERED_OF_EACH_PAIR_OF_BOXES) / \
               sizeof(ANSWERED_OF_EACH_PAIR_OF_BOXES[0])))

TEST(DoubleTest, WhatJavaAnswersOfEachBoxAndOfEachPair)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_BOX;  i++) {
        const AnsweredOfADouble& row = ANSWERED_OF_EACH_DOUBLE_BOX[i];
        Long figures = (Long)strtoull(row.figures, nullptr, 16);
        String got = AskOfOneDouble(figures);
        EXPECT_STREQ(row.answers, got.string())
                << "the value: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_PAIR;  i++) {
        const AnsweredOfTwoDoubles& row = ANSWERED_OF_EACH_PAIR_OF_BOXES[i];
        String got = AskOfTwoDoubles((Long)strtoull(row.one, nullptr, 16),
                                     (Long)strtoull(row.other, nullptr, 16));
        EXPECT_STREQ(row.answers, got.string())
                << "the pair: " << row.one << " and " << row.other;
    }
}

/**
 * The exponent of a hexadecimal literal is a number of its own, and java
 * answers zero for one so small that the value underflows and infinity for one
 * so large that it overflows. Neither is a place for a shift by a count that
 * is not a width: what java answered of these, printed by HEX.java:
 *
 *   0x1p-2000000000            -> 0x0.0p0
 *   0x1p-999999999999999999    -> 0x0.0p0
 *   0x1p2147483647             -> Infinity
 *   0x1p-1074                  -> 0x0.0000000000001p-1022
 *   0x1p-1075                  -> 0x0.0p0
 *   0x1p-1023                  -> 0x0.8p-1022
 */
TEST(DoubleTest, AHexadecimalLiteralWithAnExponentAtTheEnds)
{
    AutoPtr<DoubleStatic::Class> cls = GetDoubleClass();
    ASSERT_NE(nullptr, cls.Get());

    static const struct {
        const char* literal;
        Double value;
    } ROWS[] = {
        { "0x1p-2000000000",             0.0 },
        { "0x1p-999999999999999999",     0.0 },
        { "0x1p-1075",                   0.0 },
        { "0x1p2147483647",              static_cast<Double>(1.0 / 0.0) },
        { "0x1p-1074",                   4.9406564584124654e-324 },
        { "0x1p-1023",                   1.1125369292536007e-308 },
    };
    static const Integer ROW_NUMBER = sizeof(ROWS) / sizeof(ROWS[0]);

    for (Integer i = 0;  i < ROW_NUMBER;  i++) {
        Double value = -1.0;
        EXPECT_EQ(NOERROR, cls->ParseDouble(String(ROWS[i].literal), value))
                << "the literal: " << ROWS[i].literal;
        EXPECT_EQ(ROWS[i].value, value) << "the literal: " << ROWS[i].literal;
    }
}


/**
 * A significand of nothing is zero however large the exponent is: 0 * 10^n is
 * 0 for every n, and java answers a zero (signed, when the text is) for all of
 * these. ZERO.java printed the right hand side.
 *
 * The last two are the internal boundary this used to step at: the exponent
 * shortcut in InitialParse answers infinity above 1024 and zero below it
 * without looking at the digits, so a zero significand used to come out as
 * infinity from 1025 up.
 */
TEST(DoubleTest, AZeroSignificandIsZeroWhateverTheExponentSays)
{
    static const struct {
        const char* literal;
        unsigned long long bits;
    } ROWS[] = {
        { "0e400",                  0x0000000000000000ULL },
        { "0e309",                  0x0000000000000000ULL },
        { "0e1024",                 0x0000000000000000ULL },
        { "0e1025",                 0x0000000000000000ULL },
        { "0e2147483647",           0x0000000000000000ULL },
        { "0.0e999999",             0x0000000000000000ULL },
        { "0.000e309",              0x0000000000000000ULL },
        { "0e-2147483647",          0x0000000000000000ULL },
        { "0e999999999999999999",   0x0000000000000000ULL },
        { "0x0p2147483647",         0x0000000000000000ULL },
        { "-0e999999",              0x8000000000000000ULL },
        { "-0e1025",                0x8000000000000000ULL },
    };
    static const Integer ROW_NUMBER = sizeof(ROWS) / sizeof(ROWS[0]);

    for (Integer i = 0;  i < ROW_NUMBER;  i++) {
        Double value = 1.0;
        EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String(ROWS[i].literal), value))
                << "the literal: " << ROWS[i].literal;
        EXPECT_EQ(ROWS[i].bits,
                  (unsigned long long)Math::DoubleToRawLongBits(value))
                << "the literal: " << ROWS[i].literal;
    }
}
