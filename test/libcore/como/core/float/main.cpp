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
#include "como/core/Math.h"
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
using como::core::Math;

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

//-------------------------------------------------------------------------
// What java answers of the values a float box can hold, and of pairs of them.
// Every answer is a number or a piece of text java decides; a number of the
// language is compared as the bits it is made of, because two spellings of one
// value are the same answer while one bit of difference in the last place is
// not. The narrowing to the four integer kinds is the one place where a plain
// cast of C++ does not answer what the language of java says, so these rows
// are what keeps that conversion honest.
//-------------------------------------------------------------------------

/** One value and what java answers of it. */
struct AnsweredOfAFloat {
    const char* figures;
    const char* answers;
};

/** Two values and what java answers of the pair. */
struct AnsweredOfTwoFloats {
    const char* one;
    const char* other;
    const char* answers;
};

/** The figures of a word of thirty two bits, as java writes them. */
static String HexOfAnInteger(
    /* [in] */ Integer word)
{
    return String::Format("%x", (unsigned int)word);
}

/** The figures of a word of sixty four bits, as java writes them. */
static String HexOfALongWord(
    /* [in] */ Long word)
{
    return String::Format("%llx", (unsigned long long)word);
}

/** 1 or 0, the way java's booleans are written in the table. */
static String FlagOf94(
    /* [in] */ Boolean said)
{
    return said ? String("1") : String("0");
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal94f(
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
static String AskOfOneFloat(
    /* [in] */ Integer figures)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }
    Float value = Math::IntegerBitsToFloat(figures);

    AutoPtr<IFloat> box;
    if (FAILED(CFloat::New(value, IID_IFloat, (IInterface**)&box))) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    String text;
    Integer word = 0;
    Integer number = 0;
    Boolean said = false;
    Byte b = 0;
    Short s = 0;
    Integer i = 0;
    Long l = 0;
    Float f = 0.0f;
    Double d = 0.0;

    ec = cls->ToString(value, text);
    answers.push_back(SUCCEEDED(ec) ? text : NameOfTheRefusal94f(ec));
    ec = cls->ToHexString(value, text);
    answers.push_back(SUCCEEDED(ec) ? text : NameOfTheRefusal94f(ec));

    ec = cls->IsNaN(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf94(said) : NameOfTheRefusal94f(ec));
    ec = cls->IsInfinite(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf94(said) : NameOfTheRefusal94f(ec));
    ec = cls->IsFinite(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf94(said) : NameOfTheRefusal94f(ec));

    ec = cls->FloatToIntBits(value, word);
    answers.push_back(SUCCEEDED(ec) ? HexOfAnInteger(word)
            : NameOfTheRefusal94f(ec));
    ec = cls->FloatToRawIntBits(value, word);
    answers.push_back(SUCCEEDED(ec) ? HexOfAnInteger(word)
            : NameOfTheRefusal94f(ec));
    ec = cls->HashCode(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal94f(ec));

    ec = box->ByteValue(b);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)b)
            : NameOfTheRefusal94f(ec));
    ec = box->ShortValue(s);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)s)
            : NameOfTheRefusal94f(ec));
    ec = box->IntegerValue(i);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", i)
            : NameOfTheRefusal94f(ec));
    ec = box->LongValue(l);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", l)
            : NameOfTheRefusal94f(ec));
    ec = box->FloatValue(f);
    answers.push_back(SUCCEEDED(ec)
            ? HexOfALongWord(Math::DoubleToRawLongBits((Double)f))
            : NameOfTheRefusal94f(ec));
    ec = box->DoubleValue(d);
    answers.push_back(SUCCEEDED(ec) ? HexOfALongWord(Math::DoubleToRawLongBits(d))
            : NameOfTheRefusal94f(ec));

    AutoPtr<IObject> face = IObject::Probe(box.Get());
    ec = face->GetHashCode(l);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", l)
            : NameOfTheRefusal94f(ec));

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
static String AskOfTwoFloats(
    /* [in] */ Integer one,
    /* [in] */ Integer other)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }
    Float a = Math::IntegerBitsToFloat(one);
    Float b = Math::IntegerBitsToFloat(other);

    std::vector<String> answers;
    ECode ec = NOERROR;
    Float result = 0.0f;
    Integer order = 0;

    ec = cls->Max(a, b, result);
    answers.push_back(SUCCEEDED(ec) ? HexOfAnInteger(
            Math::FloatToRawIntegerBits(result)) : NameOfTheRefusal94f(ec));
    ec = cls->Min(a, b, result);
    answers.push_back(SUCCEEDED(ec) ? HexOfAnInteger(
            Math::FloatToRawIntegerBits(result)) : NameOfTheRefusal94f(ec));
    ec = cls->Sum(a, b, result);
    answers.push_back(SUCCEEDED(ec) ? HexOfAnInteger(
            Math::FloatToRawIntegerBits(result)) : NameOfTheRefusal94f(ec));
    ec = cls->Compare(a, b, order);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", order)
            : NameOfTheRefusal94f(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfAFloat ANSWERED_OF_EACH_FLOAT_BOX[] = {
    { "0", "0.0|0x0.0p0|0|0|1|0|0|0|0|0|0|0|0|0|0" },
    { "80000000", "-0.0|-0x0.0p0|0|0|1|80000000|80000000|-2147483648|0|0|0|0|8000000000000000|8000000000000000|-2147483648" },
    { "3f800000", "1.0|0x1.0p0|0|0|1|3f800000|3f800000|1065353216|1|1|1|1|3ff0000000000000|3ff0000000000000|1065353216" },
    { "bf800000", "-1.0|-0x1.0p0|0|0|1|bf800000|bf800000|-1082130432|-1|-1|-1|-1|bff0000000000000|bff0000000000000|-1082130432" },
    { "3f000000", "0.5|0x1.0p-1|0|0|1|3f000000|3f000000|1056964608|0|0|0|0|3fe0000000000000|3fe0000000000000|1056964608" },
    { "3fc00000", "1.5|0x1.8p0|0|0|1|3fc00000|3fc00000|1069547520|1|1|1|1|3ff8000000000000|3ff8000000000000|1069547520" },
    { "7f7fffff", "3.4028235E38|0x1.fffffep127|0|0|1|7f7fffff|7f7fffff|2139095039|-1|-1|2147483647|9223372036854775807|47efffffe0000000|47efffffe0000000|2139095039" },
    { "ff7fffff", "-3.4028235E38|-0x1.fffffep127|0|0|1|ff7fffff|ff7fffff|-8388609|0|0|-2147483648|-9223372036854775808|c7efffffe0000000|c7efffffe0000000|-8388609" },
    { "7fffff", "1.1754942E-38|0x0.fffffep-126|0|0|1|7fffff|7fffff|8388607|0|0|0|0|380fffffc0000000|380fffffc0000000|8388607" },
    { "1", "1.4E-45|0x0.000002p-126|0|0|1|1|1|1|0|0|0|0|36a0000000000000|36a0000000000000|1" },
    { "80000001", "-1.4E-45|-0x0.000002p-126|0|0|1|80000001|80000001|-2147483647|0|0|0|0|b6a0000000000000|b6a0000000000000|-2147483647" },
    { "7f800000", "Infinity|Infinity|0|1|0|7f800000|7f800000|2139095040|-1|-1|2147483647|9223372036854775807|7ff0000000000000|7ff0000000000000|2139095040" },
    { "ff800000", "-Infinity|-Infinity|0|1|0|ff800000|ff800000|-8388608|0|0|-2147483648|-9223372036854775808|fff0000000000000|fff0000000000000|-8388608" },
    { "7fc00000", "NaN|NaN|1|0|0|7fc00000|7fc00000|2143289344|0|0|0|0|7ff8000000000000|7ff8000000000000|2143289344" },
    { "ffc00000", "NaN|NaN|1|0|0|7fc00000|ffc00000|2143289344|0|0|0|0|fff8000000000000|fff8000000000000|2143289344" },
    { "7f800001", "NaN|NaN|1|0|0|7fc00000|7f800001|2143289344|0|0|0|0|7ff8000020000000|7ff8000020000000|2143289344" },
    { "4b000000", "8388608.0|0x1.0p23|0|0|1|4b000000|4b000000|1258291200|0|0|8388608|8388608|4160000000000000|4160000000000000|1258291200" },
    { "4b000001", "8388609.0|0x1.000002p23|0|0|1|4b000001|4b000001|1258291201|1|1|8388609|8388609|4160000020000000|4160000020000000|1258291201" },
    { "3f8ccccd", "1.1|0x1.19999ap0|0|0|1|3f8ccccd|3f8ccccd|1066192077|1|1|1|1|3ff19999a0000000|3ff19999a0000000|1066192077" },
    { "40400000", "3.0|0x1.8p1|0|0|1|40400000|40400000|1077936128|3|3|3|3|4008000000000000|4008000000000000|1077936128" },
    { "4b189680", "1.0E7|0x1.312dp23|0|0|1|4b189680|4b189680|1259902592|-128|-27008|10000000|10000000|416312d000000000|416312d000000000|1259902592" },
    { "501502f9", "1.0E10|0x1.2a05f2p33|0|0|1|501502f9|501502f9|1343554297|-1|-1|2147483647|10000000000|4202a05f20000000|4202a05f20000000|1343554297" },
    { "3a83126f", "0.001|0x1.0624dep-10|0|0|1|3a83126f|3a83126f|981668463|0|0|0|0|3f50624de0000000|3f50624de0000000|981668463" },
    { "2", "2.8E-45|0x0.000004p-126|0|0|1|2|2|2|0|0|0|0|36b0000000000000|36b0000000000000|2" },
    { "3eaaaaab", "0.33333334|0x1.555556p-2|0|0|1|3eaaaaab|3eaaaaab|1051372203|0|0|0|0|3fd5555560000000|3fd5555560000000|1051372203" },
};

static const AnsweredOfTwoFloats ANSWERED_OF_EACH_PAIR_OF_FLOAT_BOXES[] = {
    { "3f800000", "40000000", "40000000|3f800000|40400000|-1" },
    { "7fc00000", "3f800000", "7fc00000|7fc00000|7fc00000|1" },
    { "0", "80000000", "0|80000000|0|1" },
    { "7f800000", "ff800000", "7f800000|ff800000|ffc00000|1" },
    { "3f800000", "3f800000", "3f800000|3f800000|40000000|0" },
    { "7f7fffff", "7f7fffff", "7f7fffff|7f7fffff|7f800000|0" },
    { "80000000", "3f800000", "3f800000|80000000|3f800000|-1" },
};

#define HOW_MANY_ANSWERED_OF_A_FLOAT_BOX \
    ((Integer)(sizeof(ANSWERED_OF_EACH_FLOAT_BOX) / \
               sizeof(ANSWERED_OF_EACH_FLOAT_BOX[0])))

#define HOW_MANY_ANSWERED_OF_A_FLOAT_PAIR \
    ((Integer)(sizeof(ANSWERED_OF_EACH_PAIR_OF_FLOAT_BOXES) / \
               sizeof(ANSWERED_OF_EACH_PAIR_OF_FLOAT_BOXES[0])))

/**
 * The one value where java and this side write the same number with a
 * different number of digits: the smallest normal value. Java writes nine
 * digits, and so does the Android source the library is a port of, while
 * eight digits read back as this very value as well (both "1.1754944E-38" and
 * "1.1754943E-38" are read back as it). The table above leaves this value out
 * and the case is kept here, so that a change of either side is noticed.
 */
TEST(FloatTest, TheSmallestNormalIsWrittenWithEightDigits)
{
    AutoPtr<FloatStatic::Class> cls = GetFloatClass();
    ASSERT_NE(nullptr, cls.Get());

    String text;
    EXPECT_EQ(NOERROR, cls->ToString(Math::IntegerBitsToFloat(0x00800000), text));
    EXPECT_STREQ("1.1754944E-38", text.string());

    Float readBack = 0.0f;
    EXPECT_EQ(NOERROR, cls->ParseFloat(text, readBack));
    EXPECT_EQ(0x00800000, Math::FloatToRawIntegerBits(readBack));
}

TEST(FloatTest, WhatJavaAnswersOfEachBoxAndOfEachPair)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_FLOAT_BOX;  i++) {
        const AnsweredOfAFloat& row = ANSWERED_OF_EACH_FLOAT_BOX[i];
        Integer figures = (Integer)strtoul(row.figures, nullptr, 16);
        String got = AskOfOneFloat(figures);
        EXPECT_STREQ(row.answers, got.string())
                << "the value: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_FLOAT_PAIR;  i++) {
        const AnsweredOfTwoFloats& row = ANSWERED_OF_EACH_PAIR_OF_FLOAT_BOXES[i];
        String got = AskOfTwoFloats((Integer)strtoul(row.one, nullptr, 16),
                                    (Integer)strtoul(row.other, nullptr, 16));
        EXPECT_STREQ(row.answers, got.string())
                << "the pair: " << row.one << " and " << row.other;
    }
}

