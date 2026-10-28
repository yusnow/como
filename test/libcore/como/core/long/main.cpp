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
#include "como/core/Math.h"
#include "como.core.LongStatic.Class.h"
#include "como.core.IComparable.h"
#include "como.core.ILong.h"
#include "libcore.h"
#include "como/core/System.h"
#include <comoapi.h>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include <cstring>

#include "como.core.IInteger.h"
#include "como.core.CInteger.h"
#include "como.core.IByte.h"
#include "como.core.CByte.h"
#include "como.core.IShort.h"
#include "como.core.CShort.h"
#include "como.core.IBoolean.h"
#include "como.core.CBoolean.h"
using namespace como;
using como::core::E_ARITHMETIC_EXCEPTION;
using como::core::E_NUMBER_FORMAT_EXCEPTION;
using namespace como::core;
using como::core::Math;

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

/**
 * Two boxes of the same number are the same number: they answer true
 * to Equals and the same hash. A box of another number, and nothing
 * at all, are not this number.
 */
TEST(LongTest, TestEqualsAndHashCode)
{
    AutoPtr<ILong> one = NewLong((Long)42);
    AutoPtr<ILong> twin = NewLong((Long)42);
    AutoPtr<ILong> other = NewLong((Long)43);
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
    AutoPtr<ILong> whole = NewLong((Long)4294967296);
    AutoPtr<ILong> cutDown = NewLong((Long)0);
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
TEST(LongTest, TestToString)
{
    {
        AutoPtr<ILong> box = NewLong((Long)42);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Long)42;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Long)42;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Long)42;
        EXPECT_STREQ("42", str.string()) << "value: " << (Long)42;
    }

    {
        AutoPtr<ILong> box = NewLong((Long)-42);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Long)-42;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Long)-42;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Long)-42;
        EXPECT_STREQ("-42", str.string()) << "value: " << (Long)-42;
    }

    {
        AutoPtr<ILong> box = NewLong((Long)0);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Long)0;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Long)0;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Long)0;
        EXPECT_STREQ("0", str.string()) << "value: " << (Long)0;
    }

    {
        AutoPtr<ILong> box = NewLong(ILong::MIN_VALUE);
        ASSERT_NE(nullptr, box.Get()) << "value: " << ILong::MIN_VALUE;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << ILong::MIN_VALUE;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << ILong::MIN_VALUE;
        EXPECT_STREQ("-9223372036854775808", str.string()) << "value: " << ILong::MIN_VALUE;
    }

    {
        AutoPtr<ILong> box = NewLong(ILong::MAX_VALUE);
        ASSERT_NE(nullptr, box.Get()) << "value: " << ILong::MAX_VALUE;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << ILong::MAX_VALUE;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << ILong::MAX_VALUE;
        EXPECT_STREQ("9223372036854775807", str.string()) << "value: " << ILong::MAX_VALUE;
    }

}
int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/*--------------------------------------------------------------------------
 * como::core::LongStatic::Class -- the static members of java.lang.Long.
 *
 * A Long carries twice the bits, so these answer over 64 of them where java.lang.Long does.
 *-------------------------------------------------------------------------*/
static AutoPtr<LongStatic::Class> GetLongClass()
{
    AutoPtr<ILong> object;
    ECode ec = CLong::New(0, IID_ILong, (IInterface**)&object);
    EXPECT_EQ(NOERROR, ec);
    return LongStatic::Class::Probe(object.Get());
}

TEST(LongTest, TestClassIsServedByTheCoclass)
{
    /* Nothing below would be reachable unless the coclass really serves the
     * Class interface: the metadata has to name it and Probe has to route to
     * it. */
    ASSERT_NE(nullptr, GetLongClass().Get());
}

TEST(LongTest, TestParseLong)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    Long value = 0;
    EXPECT_EQ(NOERROR, cls->ParseLong(String("42"), value));
    EXPECT_EQ(42, value);

    EXPECT_EQ(NOERROR, cls->ParseLong(String("ff"), 16, value));
    EXPECT_EQ(255, value);

    EXPECT_EQ(NOERROR, cls->ParseLong(String("Kona"), 27, value));
    EXPECT_EQ(411787, value);

    EXPECT_EQ(NOERROR, cls->ParseLong(String("-42"), value));
    EXPECT_EQ(-42, value);

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ParseLong(String("42oh"), value));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ParseLong(String("7"), 1, value));
}

TEST(LongTest, TestLongToStringInRadix)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToString(42, str));
    EXPECT_STREQ("42", str.string());

    EXPECT_EQ(NOERROR, cls->ToString(-42, str));
    EXPECT_STREQ("-42", str.string());

    EXPECT_EQ(NOERROR, cls->ToString(255, 16, str));
    EXPECT_STREQ("ff", str.string());
}

TEST(LongTest, TestLongBitTwiddling)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer count = 0;
    EXPECT_EQ(NOERROR, cls->BitCount(0, count));
    EXPECT_EQ(0, count);

    EXPECT_EQ(NOERROR, cls->BitCount(-1, count));
    EXPECT_EQ(64, count);

    EXPECT_EQ(NOERROR, cls->BitCount((Long)0xf0f0f0f0, count));
    EXPECT_EQ(16, count);

    Long result = 0;
    EXPECT_EQ(NOERROR, cls->HighestOneBit(0, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->HighestOneBit(17, result));
    EXPECT_EQ(16, result);

    EXPECT_EQ(NOERROR, cls->HighestOneBit(-1, result));
    EXPECT_EQ((Long)0x8000000000000000, result);

    EXPECT_EQ(NOERROR, cls->LowestOneBit(12, result));
    EXPECT_EQ(4, result);

    EXPECT_EQ(NOERROR, cls->LowestOneBit(-1, result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, cls->Reverse(1, result));
    EXPECT_EQ((Long)0x8000000000000000, result);

    EXPECT_EQ(NOERROR, cls->ReverseBytes((Long)0x0102030405060708, result));
    EXPECT_EQ((Long)0x0807060504030201, result);
}

TEST(LongTest, TestLongZerosAndRotation)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->NumberOfLeadingZeros(0, result));
    EXPECT_EQ(64, result);

    EXPECT_EQ(NOERROR, cls->NumberOfLeadingZeros(1, result));
    EXPECT_EQ(63, result);

    EXPECT_EQ(NOERROR, cls->NumberOfLeadingZeros(-1, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->NumberOfTrailingZeros(0, result));
    EXPECT_EQ(64, result);

    EXPECT_EQ(NOERROR, cls->NumberOfTrailingZeros(8, result));
    EXPECT_EQ(3, result);

    Long roll = 0;
    EXPECT_EQ(NOERROR, cls->RotateLeft(1, 1, roll));
    EXPECT_EQ(2, roll);

    EXPECT_EQ(NOERROR, cls->RotateLeft(1, 63, roll));
    EXPECT_EQ((Long)0x8000000000000000, roll);

    EXPECT_EQ(NOERROR, cls->RotateRight(1, 1, roll));
    EXPECT_EQ((Long)0x8000000000000000, roll);

    EXPECT_EQ(NOERROR, cls->RotateLeft(42, 0, roll));
    EXPECT_EQ(42, roll);

    EXPECT_EQ(NOERROR, cls->RotateRight(42, 64, roll));
    EXPECT_EQ(42, roll);
}

TEST(LongTest, TestLongSignum)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->Signum(42, result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, cls->Signum(-42, result));
    EXPECT_EQ(-1, result);

    EXPECT_EQ(NOERROR, cls->Signum(0, result));
    EXPECT_EQ(0, result);
}


TEST(LongTest, TestLongCompareMaxMinSum)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->Compare(1LL, 2LL, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, cls->Compare(2LL, 1LL, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, cls->Compare(2LL, 2LL, result));
    EXPECT_EQ(0, result);

    Long wide = 0;
    EXPECT_EQ(NOERROR, cls->Max(1LL, 2LL, wide));
    EXPECT_EQ(2LL, wide);
    EXPECT_EQ(NOERROR, cls->Min(1LL, 2LL, wide));
    EXPECT_EQ(1LL, wide);
    EXPECT_EQ(NOERROR, cls->Sum(1LL, 2LL, wide));
    EXPECT_EQ(3LL, wide);

    // java.lang.Long.hashCode puts the two halves of the number through
    // "exclusive or", so every bit set in both halves comes out as nothing.
    EXPECT_EQ(NOERROR, cls->HashCode(-1LL, result));
    EXPECT_EQ(0, result);
    EXPECT_EQ(NOERROR, cls->HashCode(1LL, result));
    EXPECT_EQ(1, result);
}

TEST(LongTest, TestLongRadixWritings)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToBinaryString(-1LL, str));
    EXPECT_EQ(64, str.GetLength());
    EXPECT_STREQ("1111111111111111111111111111111111111111111111111111111111111111",
                                                                str.string());

    EXPECT_EQ(NOERROR, cls->ToOctalString(-1LL, str));
    EXPECT_STREQ("1777777777777777777777", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString(-1LL, str));
    EXPECT_STREQ("ffffffffffffffff", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString(255LL, str));
    EXPECT_STREQ("ff", str.string());
}

TEST(LongTest, TestLongToUnsignedString)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToUnsignedString(-1LL, str));
    EXPECT_STREQ("18446744073709551615", str.string());

    EXPECT_EQ(NOERROR, cls->ToUnsignedString(255LL, 16, str));
    EXPECT_STREQ("ff", str.string());

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ToUnsignedString(255LL, 37, str));
}

TEST(LongTest, TestLongDecodeAndValueOf)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    AutoPtr<ILong> object;
    ASSERT_EQ(NOERROR, cls->Decode(String("0x1f"), object));
    ASSERT_NE(nullptr, object.Get());
    Long held = 0;
    EXPECT_EQ(NOERROR, object->GetValue(held));
    EXPECT_EQ(31LL, held);

    AutoPtr<ILong> octal;
    ASSERT_EQ(NOERROR, cls->Decode(String("010"), octal));
    ASSERT_NE(nullptr, octal.Get());
    EXPECT_EQ(NOERROR, octal->GetValue(held));
    EXPECT_EQ(8LL, held);

    AutoPtr<ILong> notANumber;
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                            cls->Decode(String("not a number"), notANumber));

    AutoPtr<ILong> boxed;
    ASSERT_EQ(NOERROR, cls->ValueOf(42LL, boxed));
    ASSERT_NE(nullptr, boxed.Get());
    EXPECT_EQ(NOERROR, boxed->GetValue(held));
    EXPECT_EQ(42LL, held);

    AutoPtr<ILong> boxedText;
    ASSERT_EQ(NOERROR, cls->ValueOf(String("42"), boxedText));
    ASSERT_NE(nullptr, boxedText.Get());
    EXPECT_EQ(NOERROR, boxedText->GetValue(held));
    EXPECT_EQ(42LL, held);
}

//--------------------------------------------------------------------------
// The instance side, against numbers a JDK answered: what a box of a long
// holds, narrowed and widened, written out, hashed, and set against a box
// of another kind. (harmony's LongTest: test_byteValue, test_shortValue,
// test_intValue, test_longValue, test_floatValue, test_doubleValue,
// test_toString, test_hashCode, test_equalsLjava_lang_Object and
// test_compareTo.) The numbers are printed by
// /home/xilong/hd8t/tmp/jprobe/St14.java on this machine: a Float and a
// Double are given as the bits they are made of, because that is the only
// way to say one of them exactly.
//--------------------------------------------------------------------------

static AutoPtr<IInteger> NewIntegerOther(
    /* [in] */ Integer value)
{
    AutoPtr<IInteger> box;
    CInteger::New(value, IID_IInteger, (IInterface**)&box);
    return box;
}

static AutoPtr<IByte> NewByteOther(
    /* [in] */ Byte value)
{
    AutoPtr<IByte> box;
    CByte::New(value, IID_IByte, (IInterface**)&box);
    return box;
}

static AutoPtr<IShort> NewShortOther(
    /* [in] */ Short value)
{
    AutoPtr<IShort> box;
    CShort::New(value, IID_IShort, (IInterface**)&box);
    return box;
}

static AutoPtr<IBoolean> NewBooleanOther(
    /* [in] */ Boolean value)
{
    AutoPtr<IBoolean> box;
    CBoolean::New(value, IID_IBoolean, (IInterface**)&box);
    return box;
}

/**
 * The bits a Float and a Double are made of, so that what the box answers
 * can be compared with what a JDK answered instead of with a decimal
 * approximation of it.
 */
static Integer BitsOfFloat(
    /* [in] */ Float value)
{
    Integer bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static Long BitsOfDouble(
    /* [in] */ Double value)
{
    Long bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

/**
 * Every widening and every narrowing of every value: the ones that keep the
 * number, and the ones that cannot - 65535 narrowed to a byte is -1, and
 * 2147483647 narrowed to a short is -1 as well.
 */
TEST(LongTest, EveryConversionOfEveryValue)
{
    struct Case {
        Long mValue;
        Byte mByte;
        Short mShort;
        Integer mInteger;
        Long mLong;
        Integer mFloatBits;
        Long mDoubleBits;
        const char* mText;
    };
    static const Case CASES[] = {
        { (-9223372036854775807LL - 1), 0, 0, 0, (-9223372036854775807LL - 1), (Integer)0xdf000000u, (Long)0xc3e0000000000000ull, "-9223372036854775808" },
        { -1LL, -1, -1, -1, -1LL, (Integer)0xbf800000u, (Long)0xbff0000000000000ull, "-1" },
        { 0LL, 0, 0, 0, 0LL, (Integer)0x00000000u, (Long)0x0000000000000000ull, "0" },
        { 1LL, 1, 1, 1, 1LL, (Integer)0x3f800000u, (Long)0x3ff0000000000000ull, "1" },
        { 42LL, 42, 42, 42, 42LL, (Integer)0x42280000u, (Long)0x4045000000000000ull, "42" },
        { 1311768467294899695LL, -17, -12817, -1867788817, 1311768467294899695LL, (Integer)0x5d91a2b4u, (Long)0x43b234567890abceull, "1311768467294899695" },
        { 4294967296LL, 0, 0, 0, 4294967296LL, (Integer)0x4f800000u, (Long)0x41f0000000000000ull, "4294967296" },
        { 9223372036854775807LL, -1, -1, -1, 9223372036854775807LL, (Integer)0x5f000000u, (Long)0x43e0000000000000ull, "9223372036854775807" }
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<ILong> box = NewLong(CASES[i].mValue);
        ASSERT_NE(nullptr, box.Get()) << "value: " << CASES[i].mValue;

        Byte b = 0;
        EXPECT_EQ(NOERROR, box->ByteValue(b)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mByte, b) << "value: " << CASES[i].mValue;

        Short s = 0;
        EXPECT_EQ(NOERROR, box->ShortValue(s)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mShort, s) << "value: " << CASES[i].mValue;

        Integer v = 0;
        EXPECT_EQ(NOERROR, box->IntegerValue(v)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mInteger, v) << "value: " << CASES[i].mValue;

        Long l = 0;
        EXPECT_EQ(NOERROR, box->LongValue(l)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mLong, l) << "value: " << CASES[i].mValue;

        Float f = 0.0f;
        EXPECT_EQ(NOERROR, box->FloatValue(f)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mFloatBits, BitsOfFloat(f))
                << "value: " << CASES[i].mValue;

        Double d = 0.0;
        EXPECT_EQ(NOERROR, box->DoubleValue(d)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mDoubleBits, BitsOfDouble(d))
                << "value: " << CASES[i].mValue;

        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get());
        String text;
        EXPECT_EQ(NOERROR, object->ToString(text));
        EXPECT_STREQ(CASES[i].mText, text.string())
                << "value: " << CASES[i].mValue;
    }
}

/**
 * The hash a box answers is not any number: it is the one java answers,
 * which for a boxed long is the number itself, and for a boxed Long is the
 * high half of it folded into the low one - so that a Long(-1) answers 0
 * and a Long that is 1 shifted 32 places answers 1.
 */
TEST(LongTest, TheHashItAnswersIsTheOneJavaAnswers)
{
    struct Case {
        Long mValue;
        Long mHash;
    };
    static const Case CASES[] = {
        { (-9223372036854775807LL - 1), -2147483648LL },
        { -1LL, 0LL },
        { 0LL, 0LL },
        { 1LL, 1LL },
        { 42LL, 42LL },
        { 4294967296LL, 1LL },
        { 1311768467294899695LL, -2103469161LL },
        { 9223372036854775807LL, -2147483648LL }
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<ILong> box = NewLong(CASES[i].mValue);
        ASSERT_NE(nullptr, box.Get()) << "value: " << CASES[i].mValue;

        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get());

        Long hash = 0;
        EXPECT_EQ(NOERROR, object->GetHashCode(hash));
        EXPECT_EQ(CASES[i].mHash, hash) << "value: " << CASES[i].mValue;
    }
}

/**
 * A box is equal to a box of its own kind holding the same number, and to
 * no box of another kind: an Integer holding 1 is not a Long holding 1,
 * which is what a JDK answers for every one of these pairs.
 *
 * Being asked to compare itself with a box of another kind is where this
 * contract and java part ways, and it is written down rather than papered
 * over: java.lang.Integer.compareTo takes an Integer and answers
 * ClassCastException when it is handed anything else, while the contract
 * here takes any object and answers "less". That is §8.1 of
 * docs/libcore/android_tests_migration.md, and it is what the last two
 * lines below are guarding - not that it matches java, but that it keeps
 * answering the way the contract says it does.
 */
TEST(LongTest, ABoxOfAnotherKindIsNotTheSameBox)
{
    AutoPtr<IInteger> anInteger = NewIntegerOther((Integer)1);
    AutoPtr<IShort> aShort = NewShortOther((Short)1);
    AutoPtr<IByte> aByte = NewByteOther((Byte)1);
    AutoPtr<IBoolean> yes = NewBooleanOther(true);

    AutoPtr<ILong> box = NewLong(1LL);
    ASSERT_NE(nullptr, box.Get());

    AutoPtr<IObject> object = IObject::Probe(box.Get());
    ASSERT_NE(nullptr, object.Get());

    AutoPtr<ILong> twin = NewLong(1LL);
    ASSERT_NE(nullptr, twin.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, object->Equals(twin.Get(), same));
    EXPECT_TRUE(same) << "a box of its own kind holding the same number";

    EXPECT_EQ(NOERROR, object->Equals(anInteger.Get(), same));
    EXPECT_FALSE(same) << "anInteger";
    EXPECT_EQ(NOERROR, object->Equals(aShort.Get(), same));
    EXPECT_FALSE(same) << "aShort";
    EXPECT_EQ(NOERROR, object->Equals(aByte.Get(), same));
    EXPECT_FALSE(same) << "aByte";
    EXPECT_EQ(NOERROR, object->Equals(yes.Get(), same));
    EXPECT_FALSE(same) << "yes";

    Integer result = 0;
    EXPECT_EQ(NOERROR, box->CompareTo(anInteger.Get(), result));
    EXPECT_EQ(-1, result) << "anInteger";
    EXPECT_EQ(NOERROR, box->CompareTo(aShort.Get(), result));
    EXPECT_EQ(-1, result) << "aShort";
    EXPECT_EQ(NOERROR, box->CompareTo(aByte.Get(), result));
    EXPECT_EQ(-1, result) << "aByte";
    EXPECT_EQ(NOERROR, box->CompareTo(yes.Get(), result));
    EXPECT_EQ(-1, result) << "yes";
}


/**
 * The same run of questions for java.lang.Long, against the answers of
 * /home/xilong/hd8t/tmp/jprobe/U67.java.
 */
TEST(LongTest, WhatTheUnsignedHelpersAnswerAsJavaDoes)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    std::vector<std::string> got;
    Long v = 0;
    Integer cmp = 0;
    ECode ec = NOERROR;
    auto say = [&got](const char* tag, ECode code, Long value) {
        if (E_NUMBER_FORMAT_EXCEPTION == code) {
            got.push_back(std::string(tag) + "=!NumberFormatException");
        }
        else if (E_ARITHMETIC_EXCEPTION == code) {
            got.push_back(std::string(tag) + "=!ArithmeticException");
        }
        else if (NOERROR != code) {
            // Any other refusal is said out in full, so that a wrong code is
            // not taken for one of the two java names.
            got.push_back(std::string(tag) + "=!ECode " + std::to_string(code));
        }
        else {
            got.push_back(std::string(tag) + "=" + std::to_string(value));
        }
    };
    auto sayCmp = [&got](const char* tag, ECode code, Integer value) {
        if (NOERROR != code) {
            got.push_back(std::string(tag) + "=!IllegalArgumentException");
        }
        else {
            got.push_back(std::string(tag) + "=" + std::to_string(value));
        }
    };

    ec = cls->CompareUnsigned(-1LL, 1LL, cmp);
    sayCmp("l-compare(-1,1)", ec, cmp);
    ec = cls->CompareUnsigned(1LL, -1LL, cmp);
    sayCmp("l-compare(1,-1)", ec, cmp);
    ec = cls->CompareUnsigned(0LL, 0LL, cmp);
    sayCmp("l-compare(0,0)", ec, cmp);
    ec = cls->CompareUnsigned(ILong::MIN_VALUE, ILong::MAX_VALUE, cmp);
    sayCmp("l-compare(MIN,MAX)", ec, cmp);
    ec = cls->DivideUnsigned(-1LL, 2LL, v);
    say("l-divide(-1,2)", ec, v);
    ec = cls->DivideUnsigned(-1LL, -1LL, v);
    say("l-divide(-1,-1)", ec, v);
    ec = cls->DivideUnsigned(100LL, 7LL, v);
    say("l-divide(100,7)", ec, v);
    ec = cls->DivideUnsigned(ILong::MIN_VALUE, 2LL, v);
    say("l-divide(MIN,2)", ec, v);
    ec = cls->DivideUnsigned(1LL, 0LL, v);
    say("l-divide(1,0)", ec, v);
    ec = cls->RemainderUnsigned(-1LL, 2LL, v);
    say("l-remainder(-1,2)", ec, v);
    ec = cls->RemainderUnsigned(100LL, 7LL, v);
    say("l-remainder(100,7)", ec, v);
    ec = cls->RemainderUnsigned(1LL, 0LL, v);
    say("l-remainder(1,0)", ec, v);
    ec = cls->ParseUnsignedLong(String("18446744073709551615"), v);
    say("l-parse(18446744073709551615)", ec, v);
    ec = cls->ParseUnsignedLong(String("0"), v);
    say("l-parse(0)", ec, v);
    ec = cls->ParseUnsignedLong(String("9223372036854775808"), v);
    say("l-parse(9223372036854775808)", ec, v);
    ec = cls->ParseUnsignedLong(String("+7"), v);
    say("l-parse(+7)", ec, v);
    ec = cls->ParseUnsignedLong(String("-1"), v);
    say("l-parse(-1)", ec, v);
    ec = cls->ParseUnsignedLong(String("18446744073709551616"), v);
    say("l-parse(18446744073709551616)", ec, v);
    ec = cls->ParseUnsignedLong(String("ff"), 16, v);
    say("l-parse(ff,16)", ec, v);
    ec = cls->ParseUnsignedLong(String("FFFFFFFFFFFFFFFF"), 16, v);
    say("l-parse(FFFFFFFFFFFFFFFF,16)", ec, v);
    ec = cls->ParseUnsignedLong(String("7"), 37, v);
    say("l-parse(7,37)", ec, v);

    static const char* JDK[] = {
        "l-compare(-1,1)="                       "1",
        "l-compare(1,-1)="                       "-1",
        "l-compare(0,0)="                        "0",
        "l-compare(MIN,MAX)="                    "1",
        "l-divide(-1,2)="                        "9223372036854775807",
        "l-divide(-1,-1)="                       "1",
        "l-divide(100,7)="                       "14",
        "l-divide(MIN,2)="                       "4611686018427387904",
        "l-divide(1,0)="                         "!ArithmeticException",
        "l-remainder(-1,2)="                     "1",
        "l-remainder(100,7)="                    "2",
        "l-remainder(1,0)="                      "!ArithmeticException",
        "l-parse(18446744073709551615)="         "-1",
        "l-parse(0)="                            "0",
        "l-parse(9223372036854775808)="          "-9223372036854775808",
        "l-parse(+7)="                           "7",
        "l-parse(-1)="                           "!NumberFormatException",
        "l-parse(18446744073709551616)="         "!NumberFormatException",
        "l-parse(ff,16)="                        "255",
        "l-parse(FFFFFFFFFFFFFFFF,16)="          "-1",
        "l-parse(7,37)="                         "!NumberFormatException",
    };
    ASSERT_EQ(sizeof(JDK) / sizeof(JDK[0]), got.size())
            << "fewer answers came back than java was asked for";
    for (size_t i = 0; i < got.size(); i++) {
        EXPECT_EQ(std::string(JDK[i]), got[i]) << "line " << i + 1;
    }
}

/**
 * The same questions of java.lang.Long.getLong, against the answers of
 * /home/xilong/hd8t/tmp/jprobe/G67.java.
 */
TEST(LongTest, WhatIsReadOfTheSystemPropertiesAsJavaDoes)
{
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.plain"), String("42")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.hex"), String("0x10")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.oct"), String("010")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.hash"), String("#11")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.plus"), String("+7")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.minus"), String("-7")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.bad"), String("abc")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.space"), String(" 42")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.empty"), String("")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.big"), String("4294967296")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.longhex"), String("0xFFFFFFFFFFFFFFFF")));
    ASSERT_EQ(NOERROR, System::SetUnchangeableSystemProperty(String("t67.longplain"), String("9223372036854775807")));

    AutoPtr<LongStatic::Class> cls = GetLongClass();
    ASSERT_NE(nullptr, cls.Get());

    std::vector<std::string> got;
    auto say = [&got](const char* tag, ECode code, const AutoPtr<ILong>& value) {
        if (NOERROR != code) {
            got.push_back(std::string(tag) + "=!ECode " + std::to_string(code));
        }
        else if (nullptr == value.Get()) {
            got.push_back(std::string(tag) + "=~");
        }
        else {
            Long number = -1;
            EXPECT_EQ(NOERROR, value->LongValue(number));
            got.push_back(std::string(tag) + "=" + std::to_string(number));
        }
    };

    AutoPtr<ILong> read;
    say("l-plain", cls->GetLong(String("t67.longplain"), read), read);
    say("l-plain-small", cls->GetLong(String("t67.plain"), read), read);
    say("l-longhex", cls->GetLong(String("t67.longhex"), read), read);
    say("l-bad", cls->GetLong(String("t67.bad"), read), read);
    say("l-absent", cls->GetLong(String("t67.nothere"), read), read);
    say("l-absent-default", cls->GetLong(String("t67.nothere"), 5LL, read), read);
    say("l-bad-default", cls->GetLong(String("t67.bad"), 5LL, read), read);

    static const char* JDK[] = {
        "l-plain=9223372036854775807",
        "l-plain-small=42",
        "l-longhex=~",
        "l-bad=~",
        "l-absent=~",
        "l-absent-default=5",
        "l-bad-default=5",
    };
    ASSERT_EQ(sizeof(JDK) / sizeof(JDK[0]), got.size());
    for (size_t i = 0; i < got.size(); i++) {
        EXPECT_EQ(std::string(JDK[i]), got[i]) << "line " << i + 1;
    }
}

/*--------------------------------------------------------------------------
 * What java answers of a long: the writings, the bit tricks, the narrowings of
 * the box, and the three unsigned readings of a pair, and the texts read as
 * one. The unsigned kinds are the interesting half here: java reads the very
 * same bits as a number that is twice as large, so a division of two negatives
 * is a division of two large numbers.
 *------------------------------------------------------------------------*/

/** One value and what java answers of it. */
struct AnsweredOfALong {
    const char* figures;
    const char* answers;
};

/** Two values and what java answers of the pair. */
struct AnsweredOfALongPair {
    const char* one;
    const char* other;
    const char* answers;
};

/** One text, the base it is read in, and what java answers. */
struct AnsweredOfALongText {
    const char* spec;
    const char* answers;
};

/** The figures of a word, as java writes them. */
static String HexOfALong101(
    /* [in] */ Long word)
{
    return String::Format("%llx", (unsigned long long)word);
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal101(
    /* [in] */ ECode ec)
{
    if (ec == E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    if (ec == E_ARITHMETIC_EXCEPTION) {
        return String("!ArithmeticException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** What java answers of one value. */
static String AskOfOneLong(
    /* [in] */ Long value)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }
    AutoPtr<ILong> box;
    if (FAILED(CLong::New(value, IID_ILong, (IInterface**)&box))) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    String said;
    Integer number = 0;
    Long word = 0;
    Byte small = 0;
    Short shorter = 0;
    Integer narrow = 0;
    Float single = 0.0f;
    Double wide = 0.0;

    ec = cls->ToString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal101(ec));
    ec = cls->ToBinaryString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal101(ec));
    ec = cls->ToOctalString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal101(ec));
    ec = cls->ToHexString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal101(ec));
    ec = cls->ToUnsignedString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal101(ec));
    ec = cls->ToUnsignedString(value, 16, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal101(ec));

    ec = cls->BitCount(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal101(ec));
    ec = cls->HighestOneBit(value, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));
    ec = cls->LowestOneBit(value, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));
    ec = cls->NumberOfLeadingZeros(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal101(ec));
    ec = cls->NumberOfTrailingZeros(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal101(ec));
    ec = cls->Signum(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal101(ec));
    ec = cls->Reverse(value, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));
    ec = cls->ReverseBytes(value, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));
    ec = cls->RotateLeft(value, 4, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));
    ec = cls->RotateRight(value, 4, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));
    ec = cls->Compare(value, 0, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal101(ec));
    ec = cls->HashCode(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal101(ec));

    ec = box->ByteValue(small);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)small)
            : NameOfTheRefusal101(ec));
    ec = box->ShortValue(shorter);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)shorter)
            : NameOfTheRefusal101(ec));
    ec = box->IntegerValue(narrow);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", narrow)
            : NameOfTheRefusal101(ec));
    ec = box->LongValue(word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));

    AutoPtr<IObject> face = IObject::Probe(box.Get());
    ec = face->GetHashCode(word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));

    ec = box->FloatValue(single);
    answers.push_back(SUCCEEDED(ec)
            ? String::Format("%x", (unsigned int)Math::FloatToRawIntegerBits(single))
            : NameOfTheRefusal101(ec));
    ec = box->DoubleValue(wide);
    answers.push_back(SUCCEEDED(ec) ? HexOfALong101(Math::DoubleToRawLongBits(wide))
            : NameOfTheRefusal101(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

/** What java answers of two values taken as though they had no sign. */
static String AskOfALongPair(
    /* [in] */ Long one,
    /* [in] */ Long other)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    Integer order = 0;
    Long word = 0;
    String said;

    ec = cls->CompareUnsigned(one, other, order);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", order)
            : NameOfTheRefusal101(ec));

    ec = cls->DivideUnsigned(one, other, word);
    if (SUCCEEDED(ec)) {
        cls->ToUnsignedString(word, said);
        answers.push_back(said);
    }
    else {
        answers.push_back(NameOfTheRefusal101(ec));
    }

    ec = cls->RemainderUnsigned(one, other, word);
    if (SUCCEEDED(ec)) {
        cls->ToUnsignedString(word, said);
        answers.push_back(said);
    }
    else {
        answers.push_back(NameOfTheRefusal101(ec));
    }

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

/** What java answers of one text, read four ways. */
static String AskOfALongText(
    /* [in] */ const String& spec)
{
    AutoPtr<LongStatic::Class> cls = GetLongClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    Integer bar = spec.IndexOf("|");
    String text = spec.Substring(0, bar);
    Integer radix = (Integer)strtol(
            spec.Substring(bar + 1, spec.GetLength()).string(), nullptr, 10);

    std::vector<String> answers;
    Long word = 0;
    ECode ec = cls->ParseLong(text, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));

    word = 0;
    ec = cls->ParseLong(text, radix, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));

    word = 0;
    ec = cls->ParseUnsignedLong(text, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));

    word = 0;
    ec = cls->ParseUnsignedLong(text, radix, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal101(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfALong ANSWERED_OF_EACH_LONG[] = {
    { "0", "0|0|0|0|0|0|0|0|0|64|64|0|0|0|0|0|0|0|0|0|0|0|0|0|0" },
    { "1", "1|1|1|1|1|1|1|1|1|63|0|1|-9223372036854775808|72057594037927936|16|1152921504606846976|1|1|1|1|1|1|1|3f800000|3ff0000000000000" },
    { "ffffffffffffffff", "-1|1111111111111111111111111111111111111111111111111111111111111111|1777777777777777777777|ffffffffffffffff|18446744073709551615|ffffffffffffffff|64|-9223372036854775808|1|0|0|-1|-1|-1|-1|-1|-1|0|-1|-1|-1|-1|0|bf800000|bff0000000000000" },
    { "2", "2|10|2|2|2|2|1|2|2|62|1|1|4611686018427387904|144115188075855872|32|2305843009213693952|1|2|2|2|2|2|2|40000000|4000000000000000" },
    { "fffffffffffffffe", "-2|1111111111111111111111111111111111111111111111111111111111111110|1777777777777777777776|fffffffffffffffe|18446744073709551614|fffffffffffffffe|63|-9223372036854775808|2|0|1|-1|9223372036854775807|-72057594037927937|-17|-1152921504606846977|-1|1|-2|-2|-2|-2|1|c0000000|c000000000000000" },
    { "7fffffffffffffff", "9223372036854775807|111111111111111111111111111111111111111111111111111111111111111|777777777777777777777|7fffffffffffffff|9223372036854775807|7fffffffffffffff|63|4611686018427387904|1|1|0|1|-2|-129|-9|-576460752303423489|1|-2147483648|-1|-1|-1|9223372036854775807|-2147483648|5f000000|43e0000000000000" },
    { "8000000000000000", "-9223372036854775808|1000000000000000000000000000000000000000000000000000000000000000|1000000000000000000000|8000000000000000|9223372036854775808|8000000000000000|1|-9223372036854775808|-9223372036854775808|0|63|-1|1|128|8|576460752303423488|-1|-2147483648|0|0|0|-9223372036854775808|-2147483648|df000000|c3e0000000000000" },
    { "7f", "127|1111111|177|7f|127|7f|7|64|1|57|0|1|-144115188075855872|9151314442816847872|2032|-1152921504606846969|1|127|127|127|127|127|127|42fe0000|405fc00000000000" },
    { "80", "128|10000000|200|80|128|80|1|128|128|56|7|1|72057594037927936|-9223372036854775808|2048|8|1|128|-128|128|128|128|128|43000000|4060000000000000" },
    { "ff", "255|11111111|377|ff|255|ff|8|128|1|56|0|1|-72057594037927936|-72057594037927936|4080|-1152921504606846961|1|255|-1|255|255|255|255|437f0000|406fe00000000000" },
    { "ffff", "65535|1111111111111111|177777|ffff|65535|ffff|16|32768|1|48|0|1|-281474976710656|-281474976710656|1048560|-1152921504606842881|1|65535|-1|-1|65535|65535|65535|477fff00|40efffe000000000" },
    { "10000", "65536|10000000000000000|200000|10000|65536|10000|1|65536|65536|47|16|1|140737488355328|1099511627776|1048576|4096|1|65536|0|0|65536|65536|65536|47800000|40f0000000000000" },
    { "5555555555555555", "6148914691236517205|101010101010101010101010101010101010101010101010101010101010101|525252525252525252525|5555555555555555|6148914691236517205|5555555555555555|32|4611686018427387904|1|1|0|1|-6148914691236517206|6148914691236517205|6148914691236517205|6148914691236517205|1|0|85|21845|1431655765|6148914691236517205|0|5eaaaaab|43d5555555555555" },
    { "aaaaaaaaaaaaaaaa", "-6148914691236517206|1010101010101010101010101010101010101010101010101010101010101010|1252525252525252525252|aaaaaaaaaaaaaaaa|12297829382473034410|aaaaaaaaaaaaaaaa|32|-9223372036854775808|2|0|1|-1|6148914691236517205|-6148914691236517206|-6148914691236517206|-6148914691236517206|-1|0|-86|-21846|-1431655766|-6148914691236517206|0|deaaaaab|c3d5555555555555" },
    { "f0f0f0f0f0f0f0f", "1085102592571150095|111100001111000011110000111100001111000011110000111100001111|74170360741703607417|f0f0f0f0f0f0f0f|1085102592571150095|f0f0f0f0f0f0f0f|32|576460752303423488|1|4|0|1|-1085102592571150096|1085102592571150095|-1085102592571150096|-1085102592571150096|1|0|15|3855|252645135|1085102592571150095|0|5d70f0f1|43ae1e1e1e1e1e1e" },
    { "ff00ff00ff00ff", "71777214294589695|11111111000000001111111100000000111111110000000011111111|3770017740077600377|ff00ff00ff00ff|71777214294589695|ff00ff00ff00ff|32|36028797018963968|1|8|0|1|-71777214294589696|-71777214294589696|1148435428713435120|-1148435428713435121|1|0|-1|255|16711935|71777214294589695|0|5b7f00ff|436fe01fe01fe020" },
    { "123456789abcdef", "81985529216486895|100100011010001010110011110001001101010111100110111101111|4432126361152746757|123456789abcdef|81985529216486895|123456789abcdef|32|72057594037927936|1|7|0|1|-597899502893742976|-1167088121787636991|1311768467463790320|-1147797409030816546|1|-2004318072|-17|-12817|-1985229329|81985529216486895|-2004318072|5b91a2b4|43723456789abcdf" },
    { "a", "10|1010|12|a|10|a|2|8|2|60|1|1|5764607523034234880|720575940379279360|160|-6917529027641081856|1|10|10|10|10|10|10|41200000|4024000000000000" },
    { "64", "100|1100100|144|64|100|64|3|64|4|57|2|1|2738188573441261568|7205759403792793600|1600|4611686018427387910|1|100|100|100|100|100|100|42c80000|4059000000000000" },
    { "4000000000000000", "4611686018427387904|100000000000000000000000000000000000000000000000000000000000000|400000000000000000000|4000000000000000|4611686018427387904|4000000000000000|1|4611686018427387904|4611686018427387904|1|62|1|2|64|4|288230376151711744|1|1073741824|0|0|0|4611686018427387904|1073741824|5e800000|43d0000000000000" },
    { "7ffffffffffffff0", "9223372036854775792|111111111111111111111111111111111111111111111111111111111110000|777777777777777777760|7ffffffffffffff0|9223372036854775792|7ffffffffffffff0|59|4611686018427387904|16|1|4|1|1152921504606846974|-1080863910568919169|-249|576460752303423487|1|-2147483633|-16|-16|-16|9223372036854775792|-2147483633|5f000000|43e0000000000000" },
    { "ffffffffffffff80", "-128|1111111111111111111111111111111111111111111111111111111110000000|1777777777777777777600|ffffffffffffff80|18446744073709551488|ffffffffffffff80|57|-9223372036854775808|128|0|7|-1|144115188075855871|-9151314442816847873|-2033|1152921504606846968|-1|127|-128|-128|-128|-128|127|c3000000|c060000000000000" },
    { "8000000000000001", "-9223372036854775807|1000000000000000000000000000000000000000000000000000000000000001|1000000000000000000001|8000000000000001|9223372036854775809|8000000000000001|2|-9223372036854775808|1|0|0|-1|-9223372036854775807|72057594037928064|24|1729382256910270464|-1|-2147483647|1|1|1|-9223372036854775807|-2147483647|df000000|c3e0000000000000" },
    { "7ffffffffffffffe", "9223372036854775806|111111111111111111111111111111111111111111111111111111111111110|777777777777777777776|7ffffffffffffffe|9223372036854775806|7ffffffffffffffe|62|4611686018427387904|2|1|1|1|9223372036854775806|-72057594037928065|-25|-1729382256910270465|1|-2147483647|-2|-2|-2|9223372036854775806|-2147483647|5f000000|43e0000000000000" },
};

static const AnsweredOfALongPair ANSWERED_OF_EACH_LONG_PAIR[] = {
    { "1", "2", "-1|0|1" },
    { "ffffffffffffffff", "2", "1|9223372036854775807|1" },
    { "ffffffffffffffff", "fffffffffffffffe", "1|1|1" },
    { "8000000000000000", "7fffffffffffffff", "1|1|1" },
    { "8000000000000000", "ffffffffffffffff", "-1|0|9223372036854775808" },
    { "0", "0", "0|!ArithmeticException|!ArithmeticException" },
    { "64", "a", "1|10|0" },
    { "64", "0", "1|!ArithmeticException|!ArithmeticException" },
    { "7fffffffffffffff", "ffffffffffffffff", "-1|0|9223372036854775807" },
    { "fffffffe", "ffffffff", "-1|0|4294967294" },
};

static const AnsweredOfALongText ANSWERED_OF_EACH_LONG_TEXT[] = {
    { "0|10", "0|0|0|0" },
    { "+0|10", "0|0|0|0" },
    { "-0|10", "0|0|!NumberFormatException|!NumberFormatException" },
    { "1|10", "1|1|1|1" },
    { "-1|10", "-1|-1|!NumberFormatException|!NumberFormatException" },
    { "9223372036854775807|10", "9223372036854775807|9223372036854775807|9223372036854775807|9223372036854775807" },
    { "-9223372036854775808|10", "-9223372036854775808|-9223372036854775808|!NumberFormatException|!NumberFormatException" },
    { "9223372036854775808|10", "!NumberFormatException|!NumberFormatException|-9223372036854775808|-9223372036854775808" },
    { "-9223372036854775809|10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "18446744073709551615|10", "!NumberFormatException|!NumberFormatException|-1|-1" },
    { "|10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "+|10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "-|10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { " 1|10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "1 |10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "1a|10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "1a|16", "!NumberFormatException|26|!NumberFormatException|26" },
    { "ff|16", "!NumberFormatException|255|!NumberFormatException|255" },
    { "-ff|16", "!NumberFormatException|-255|!NumberFormatException|!NumberFormatException" },
    { "z|36", "!NumberFormatException|35|!NumberFormatException|35" },
    { "10|2", "10|2|10|2" },
    { "10|8", "10|8|10|8" },
    { "777|8", "777|511|777|511" },
    { "7fffffffffffffff|16", "!NumberFormatException|9223372036854775807|!NumberFormatException|9223372036854775807" },
    { "-8000000000000000|16", "-8000000000000000|-9223372036854775808|!NumberFormatException|!NumberFormatException" },
    { "zzzzzz|36", "!NumberFormatException|2176782335|!NumberFormatException|2176782335" },
    { "1|1", "1|!NumberFormatException|1|!NumberFormatException" },
    { "1|0", "1|!NumberFormatException|1|!NumberFormatException" },
    { "1|37", "1|!NumberFormatException|1|!NumberFormatException" },
    { "+9223372036854775807|10", "9223372036854775807|9223372036854775807|9223372036854775807|9223372036854775807" },
    { "--1|10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "0x10|10", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "0x10|16", "!NumberFormatException|!NumberFormatException|!NumberFormatException|!NumberFormatException" },
};

#define HOW_MANY_ANSWERED_OF_A_LONG \
    ((Integer)(sizeof(ANSWERED_OF_EACH_LONG) / sizeof(ANSWERED_OF_EACH_LONG[0])))

#define HOW_MANY_ANSWERED_OF_A_LONG_PAIR \
    ((Integer)(sizeof(ANSWERED_OF_EACH_LONG_PAIR) / \
               sizeof(ANSWERED_OF_EACH_LONG_PAIR[0])))

#define HOW_MANY_ANSWERED_OF_A_LONG_TEXT \
    ((Integer)(sizeof(ANSWERED_OF_EACH_LONG_TEXT) / \
               sizeof(ANSWERED_OF_EACH_LONG_TEXT[0])))

TEST(LongTest, WhatJavaAnswersOfEachLongPairAndText)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_LONG;  i++) {
        const AnsweredOfALong& row = ANSWERED_OF_EACH_LONG[i];
        Long value = (Long)strtoull(row.figures, nullptr, 16);
        String got = AskOfOneLong(value);
        EXPECT_STREQ(row.answers, got.string()) << "the value: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_LONG_PAIR;  i++) {
        const AnsweredOfALongPair& row = ANSWERED_OF_EACH_LONG_PAIR[i];
        String got = AskOfALongPair((Long)strtoull(row.one, nullptr, 16),
                                    (Long)strtoull(row.other, nullptr, 16));
        EXPECT_STREQ(row.answers, got.string())
                << "the pair: " << row.one << " and " << row.other;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_LONG_TEXT;  i++) {
        const AnsweredOfALongText& row = ANSWERED_OF_EACH_LONG_TEXT[i];
        String got = AskOfALongText(String(row.spec));
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.spec;
    }
}


//-------------------------------------------------------------------------
// What java answers of a text read by decode, at this width.
//
// decode reads the prefixes parseInt refuses (0x, 0X and # for sixteen, a
// leading nought for eight) and then narrows what it read to this width, so a
// number that reads fine and does not fit is refused after all.
//-------------------------------------------------------------------------

/** One text and what java answered of it. */
struct AnsweredOfADecodedLong {
    const char* text;
    const char* answers;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal132(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    return String::Format("!ECode 0x%x", ec);
}

static const AnsweredOfADecodedLong HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_LONG[] = {
    { "0", "0" },
    { "1", "1" },
    { "-1", "-1" },
    { "+1", "1" },
    { "10", "10" },
    { "010", "8" },
    { "0x10", "16" },
    { "0X10", "16" },
    { "#10", "16" },
    { "-0x10", "-16" },
    { "+0x10", "16" },
    { "0x", "!NumberFormatException" },
    { "0b10", "!NumberFormatException" },
    { "-010", "-8" },
    { "+010", "8" },
    { "0x1f", "31" },
    { "#1F", "31" },
    { "00", "0" },
    { "0x0", "0" },
    { " 0x10", "!NumberFormatException" },
    { "0x10 ", "!NumberFormatException" },
    { "0xg", "!NumberFormatException" },
    { "-", "!NumberFormatException" },
    { "+", "!NumberFormatException" },
    { "0x7fffffff", "2147483647" },
    { "0x80000000", "2147483648" },
    { "077777777777", "8589934591" },
    { "0xffffffff", "4294967295" },
    { "0x7fff", "32767" },
    { "0x8000", "32768" },
    { "0177777", "65535" },
    { "0x7f", "127" },
    { "0x80", "128" },
    { "0377", "255" },
};

#define HOW_MANY_HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_LONG \
    ((Integer)(sizeof(HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_LONG) / sizeof(HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_LONG[0])))

TEST(LongTest, WhatJavaAnswersOfEachTextReadByDecode)
{
    AutoPtr<LongStatic::Class> cls = NewLong(0);

    for (Integer i = 0;  i < HOW_MANY_HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_LONG;  i++) {
        const AnsweredOfADecodedLong& row = HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_LONG[i];
        AutoPtr<ILong> value;
        ECode ec = cls->Decode(String(row.text), value);
        String got;
        if (FAILED(ec) || (value == nullptr)) {
            got = NameOfTheRefusal132(ec);
        }
        else {
            Long narrow = 0;
            value->LongValue(narrow);
            got = String::Format("%lld", narrow);
        }
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.text;
    }
}


//-------------------------------------------------------------------------
// What java answers of a text read by valueOf, at this width.
//
// valueOf is the parse and a box around it: decimal only, and a number that
// does not fit the width is refused after it is read.
//-------------------------------------------------------------------------

/** One text and what java answered of it. */
struct AnsweredOfAValueOfText135 {
    const char* text;
    const char* answers;
};

static const AnsweredOfAValueOfText135 JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135[] = {
    { "10", "10" },
    { "-10", "-10" },
    { "010", "10" },
    { "0x10", "!NumberFormatException" },
    { "+10", "10" },
    { "32767", "32767" },
    { "32768", "32768" },
    { "-32769", "-32769" },
    { "127", "127" },
    { "128", "128" },
    { "-129", "-129" },
    { "2147483648", "2147483648" },
    { "", "!NumberFormatException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135) / sizeof(JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135[0])))

TEST(LongTest, WhatJavaAnswersOfEachTextReadByValueOf)
{
    AutoPtr<LongStatic::Class> cls = NewLong(0);

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135;  i++) {
        const AnsweredOfAValueOfText135& row = JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135[i];
        AutoPtr<ILong> value;
        ECode ec = cls->ValueOf(String(row.text), value);
        String got;
        if (FAILED(ec) || (value == nullptr)) {
            got = String("!NumberFormatException");
        }
        else {
            Long narrow = 0;
            value->LongValue(narrow);
            got = String::Format("%lld", narrow);
        }
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.text;
    }
}


//-------------------------------------------------------------------------
// What java answers of a system property read by getLong.
//
// getLong is not valueOf: it reads a property by decode's rules, and what it
// cannot read it answers null instead of throwing. The second answer is the
// shape that takes a value to answer instead of null.
//-------------------------------------------------------------------------

/** One property value and what java answered of it. */
struct AnsweredOfAGetLong {
    const char* value;
    const char* answer;
    const char* answerWithDefault;
};

static const AnsweredOfAGetLong JAVA_ANSWERED_OF_A_GET_LONG[] = {
    { "10", "10", "10" },
    { "0x10", "16", "16" },
    { "#10", "16", "16" },
    { "010", "8", "8" },
    { " 10 ", "null", "7" },
    { "abc", "null", "7" },
    { "", "null", "7" },
    { "-0x10", "-16", "-16" },
    { "0x100000000", "4294967296", "4294967296" },
    { "9223372036854775808", "null", "7" },
    { "0x7fffffffffffffff", "9223372036854775807", "9223372036854775807" },
    { "(absent)", "null", "7" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_GET_LONG \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_GET_LONG) / \
               sizeof(JAVA_ANSWERED_OF_A_GET_LONG[0])))

TEST(LongTest, WhatJavaAnswersOfEachPropertyReadByGetLong)
{
    AutoPtr<LongStatic::Class> cls = NewLong(0);

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_GET_LONG;  i++) {
        const AnsweredOfAGetLong& row = JAVA_ANSWERED_OF_A_GET_LONG[i];
        String name = String::Format("como.getlong.%d", i);
        System::SetUnchangeableSystemProperty(name, String(row.value));

        AutoPtr<ILong> one;
        ECode ec = cls->GetLong(name, one);
        String got;
        if (FAILED(ec) || (one == nullptr)) {
            got = String("null");
        }
        else {
            Long wide = 0;
            one->LongValue(wide);
            got = String::Format("%lld", wide);
        }

        AutoPtr<ILong> other;
        ec = cls->GetLong(name, (Long)7, other);
        got += String("|");
        if (FAILED(ec) || (other == nullptr)) {
            got += String("null");
        }
        else {
            Long wide = 0;
            other->LongValue(wide);
            got += String::Format("%lld", wide);
        }

        String expected = String(row.answer) + String("|") + String(row.answerWithDefault);
        EXPECT_STREQ(expected.string(), got.string()) << "the property value: " << row.value;
    }
}

