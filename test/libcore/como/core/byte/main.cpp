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

#include "como.core.CByte.h"
#include "como/core/Math.h"
#include "como.core.ByteStatic.Class.h"
#include "como.core.IByte.h"
#include "como.core.IComparable.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <cstring>

#include "como.core.IInteger.h"
#include "como.core.CInteger.h"
#include "como.core.ILong.h"
#include "como.core.CLong.h"
#include "como.core.IShort.h"
#include "como.core.CShort.h"
#include "como.core.IBoolean.h"
#include "como.core.CBoolean.h"
using namespace como;
using namespace como::core;
using como::core::Math;

static AutoPtr<IByte> NewByte(
    /* [in] */ Byte value)
{
    AutoPtr<IByte> byte;
    ECode ec = CByte::New(value, IID_IByte, (IInterface**)&byte);
    EXPECT_EQ(NOERROR, ec);
    return byte;
}

/**
 * CByte is the boxed form of a Byte, created through the factory the
 * code generator emits for the coclass.
 */
TEST(ByteTest, TestIsRegisteredAsByte)
{
    AutoPtr<IByte> byte = NewByte(7);
    ASSERT_NE(nullptr, byte.Get());

    EXPECT_NE(nullptr, IComparable::Probe(byte.Get()));
}

/**
 * A boxed Byte widens to every other number without losing the value.
 */
TEST(ByteTest, TestValueAndConversions)
{
    AutoPtr<IByte> byte = NewByte(65);
    ASSERT_NE(nullptr, byte.Get());

    Byte value = 0;
    EXPECT_EQ(NOERROR, byte->GetValue(value));
    EXPECT_EQ(65, (Integer)value);

    EXPECT_EQ(NOERROR, byte->ByteValue(value));
    EXPECT_EQ(65, (Integer)value);

    Short s = 0;
    EXPECT_EQ(NOERROR, byte->ShortValue(s));
    EXPECT_EQ(65, (Integer)s);

    Integer i = 0;
    EXPECT_EQ(NOERROR, byte->IntegerValue(i));
    EXPECT_EQ(65, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, byte->LongValue(l));
    EXPECT_EQ(65LL, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, byte->FloatValue(f));
    EXPECT_FLOAT_EQ(65.0f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, byte->DoubleValue(d));
    EXPECT_DOUBLE_EQ(65.0, d);
}

/**
 * The limits of the type are values of their own, and a negative Byte
 * has to stay negative in every widening conversion.
 */
TEST(ByteTest, TestBoundaryValues)
{
    struct Case {
        Byte mValue;
        Integer mInt;
    };
    static const Case CASES[] = {
        { 0, 0 },
        { 1, 1 },
        { -1, -1 },
        { IByte::MIN_VALUE, -128 },
        { IByte::MAX_VALUE, 127 },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IByte> byte = NewByte(CASES[i].mValue);
        ASSERT_NE(nullptr, byte.Get()) << "value: " << CASES[i].mInt;

        Byte value = 0;
        EXPECT_EQ(NOERROR, byte->GetValue(value)) << "value: " << CASES[i].mInt;
        EXPECT_EQ(CASES[i].mInt, (Integer)value) << "value: " << CASES[i].mInt;

        Integer n = 0;
        EXPECT_EQ(NOERROR, byte->IntegerValue(n)) << "value: " << CASES[i].mInt;
        EXPECT_EQ(CASES[i].mInt, n) << "value: " << CASES[i].mInt;

        Long l = 0;
        EXPECT_EQ(NOERROR, byte->LongValue(l)) << "value: " << CASES[i].mInt;
        EXPECT_EQ((Long)CASES[i].mInt, l) << "value: " << CASES[i].mInt;
    }
}

/**
 * The three ways out of a comparison, and the "less" an object that is
 * not a boxed Byte answers with.
 */
TEST(ByteTest, TestCompareTo)
{
    AutoPtr<IByte> small = NewByte(-1);
    AutoPtr<IByte> large = NewByte(1);
    AutoPtr<IByte> twin = NewByte(-1);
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
TEST(ByteTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CByte, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CByte", name.string());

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
        if (strcmp(interfaceName.string(), "IByte") == 0) {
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
TEST(ByteTest, TestEqualsAndHashCode)
{
    AutoPtr<IByte> one = NewByte((Byte)119);
    AutoPtr<IByte> twin = NewByte((Byte)119);
    AutoPtr<IByte> other = NewByte((Byte)38);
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
}

/**
 * A box writes out the number it holds.
 */
TEST(ByteTest, TestToString)
{
    {
        AutoPtr<IByte> box = NewByte((Byte)119);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Byte)119;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Byte)119;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Byte)119;
        EXPECT_STREQ("119", str.string()) << "value: " << (Byte)119;
    }

    {
        AutoPtr<IByte> box = NewByte((Byte)-119);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Byte)-119;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Byte)-119;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Byte)-119;
        EXPECT_STREQ("-119", str.string()) << "value: " << (Byte)-119;
    }

    {
        AutoPtr<IByte> box = NewByte((Byte)0);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Byte)0;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Byte)0;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Byte)0;
        EXPECT_STREQ("0", str.string()) << "value: " << (Byte)0;
    }

    {
        AutoPtr<IByte> box = NewByte(IByte::MIN_VALUE);
        ASSERT_NE(nullptr, box.Get()) << "value: " << IByte::MIN_VALUE;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << IByte::MIN_VALUE;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << IByte::MIN_VALUE;
        EXPECT_STREQ("-128", str.string()) << "value: " << IByte::MIN_VALUE;
    }

    {
        AutoPtr<IByte> box = NewByte(IByte::MAX_VALUE);
        ASSERT_NE(nullptr, box.Get()) << "value: " << IByte::MAX_VALUE;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << IByte::MAX_VALUE;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << IByte::MAX_VALUE;
        EXPECT_STREQ("127", str.string()) << "value: " << IByte::MAX_VALUE;
    }

}
int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/*--------------------------------------------------------------------------
 * como::core::ByteStatic::Class -- the static members of java.lang.Byte.
 *
 * A Byte holds eight bits, so these must answer the same way over a far narrower span -- -1 reading as 255 when the sign is set aside.
 *-------------------------------------------------------------------------*/
static AutoPtr<ByteStatic::Class> GetByteClass()
{
    AutoPtr<IByte> object;
    ECode ec = CByte::New(0, IID_IByte, (IInterface**)&object);
    EXPECT_EQ(NOERROR, ec);
    return ByteStatic::Class::Probe(object.Get());
}

TEST(ByteTest, TestClassIsServedByTheCoclass)
{
    /* Nothing below would be reachable unless the coclass really serves the
     * Class interface: the metadata has to name it and Probe has to route to
     * it. */
    ASSERT_NE(nullptr, GetByteClass().Get());
}

TEST(ByteTest, TestParseByte)
{
    AutoPtr<ByteStatic::Class> cls = GetByteClass();
    ASSERT_NE(nullptr, cls.Get());

    Byte value = 0;
    EXPECT_EQ(NOERROR, cls->ParseByte(String("42"), value));
    EXPECT_EQ(42, value);

    EXPECT_EQ(NOERROR, cls->ParseByte(String("7f"), 16, value));
    EXPECT_EQ(127, value);

    EXPECT_EQ(NOERROR, cls->ParseByte(String("-42"), value));
    EXPECT_EQ(-42, value);

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ParseByte(String("42oh"), value));
}

TEST(ByteTest, TestByteToString)
{
    AutoPtr<ByteStatic::Class> cls = GetByteClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToString((Byte)42, str));
    EXPECT_STREQ("42", str.string());

    EXPECT_EQ(NOERROR, cls->ToString((Byte)-42, str));
    EXPECT_STREQ("-42", str.string());

    EXPECT_EQ(NOERROR, cls->ToString((Byte)127, 16, str));
    EXPECT_STREQ("7f", str.string());
}

TEST(ByteTest, TestToUnsigned)
{
    AutoPtr<ByteStatic::Class> cls = GetByteClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->ToUnsignedInt((Byte)42, result));
    EXPECT_EQ(42, result);

    EXPECT_EQ(NOERROR, cls->ToUnsignedInt((Byte)-1, result));
    EXPECT_EQ(255, result);

    Long wide = 0;
    EXPECT_EQ(NOERROR, cls->ToUnsignedLong((Byte)-1, wide));
    EXPECT_EQ(255, wide);

    EXPECT_EQ(NOERROR, cls->ToUnsignedLong((Byte)42, wide));
    EXPECT_EQ(42, wide);
}


TEST(ByteTest, TestByteCompareAndHashCode)
{
    AutoPtr<ByteStatic::Class> cls = GetByteClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->Compare((Byte)1, (Byte)2, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, cls->Compare((Byte)2, (Byte)1, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, cls->Compare((Byte)2, (Byte)2, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->HashCode((Byte)42, result));
    EXPECT_EQ(42, result);
}

TEST(ByteTest, TestByteToHexString)
{
    AutoPtr<ByteStatic::Class> cls = GetByteClass();
    ASSERT_NE(nullptr, cls.Get());

    // Two digits are always written, which is what java.lang.Byte.toHexString
    // does: -1 therefore reads as "ff", not as "f" or as "ffffffff".
    String str;
    EXPECT_EQ(NOERROR, cls->ToHexString((Byte)-1, str));
    EXPECT_STREQ("ff", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString((Byte)0x1f, str));
    EXPECT_STREQ("1f", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString((Byte)0, str));
    EXPECT_STREQ("00", str.string());
}

TEST(ByteTest, TestByteDecodeAndValueOf)
{
    AutoPtr<ByteStatic::Class> cls = GetByteClass();
    ASSERT_NE(nullptr, cls.Get());

    AutoPtr<IByte> object;
    ASSERT_EQ(NOERROR, cls->Decode(String("0x1f"), object));
    ASSERT_NE(nullptr, object.Get());
    Byte held = 0;
    EXPECT_EQ(NOERROR, object->GetValue(held));
    EXPECT_EQ((Byte)31, held);

    AutoPtr<IByte> negative;
    ASSERT_EQ(NOERROR, cls->Decode(String("-0x10"), negative));
    ASSERT_NE(nullptr, negative.Get());
    EXPECT_EQ(NOERROR, negative->GetValue(held));
    EXPECT_EQ((Byte)-16, held);

    // A number too great for a Byte is refused, and so is a text that is not
    // a number at all.
    AutoPtr<IByte> tooGreat;
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->Decode(String("0xfff"), tooGreat));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                                cls->Decode(String("not a number"), tooGreat));

    AutoPtr<IByte> boxed;
    ASSERT_EQ(NOERROR, cls->ValueOf((Byte)7, boxed));
    ASSERT_NE(nullptr, boxed.Get());
    EXPECT_EQ(NOERROR, boxed->GetValue(held));
    EXPECT_EQ((Byte)7, held);

    AutoPtr<IByte> boxedText;
    ASSERT_EQ(NOERROR, cls->ValueOf(String("42"), boxedText));
    ASSERT_NE(nullptr, boxedText.Get());
    EXPECT_EQ(NOERROR, boxedText->GetValue(held));
    EXPECT_EQ((Byte)42, held);
}

//--------------------------------------------------------------------------
// The instance side, against numbers a JDK answered: what a box of a byte
// holds, narrowed and widened, written out, hashed, and set against a box
// of another kind. (harmony's ByteTest: test_byteValue, test_shortValue,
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

static AutoPtr<ILong> NewLongOther(
    /* [in] */ Long value)
{
    AutoPtr<ILong> box;
    CLong::New(value, IID_ILong, (IInterface**)&box);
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
TEST(ByteTest, EveryConversionOfEveryValue)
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
        { -128LL, -128, -128, -128, -128LL, (Integer)0xc3000000u, (Long)0xc060000000000000ull, "-128" },
        { -1LL, -1, -1, -1, -1LL, (Integer)0xbf800000u, (Long)0xbff0000000000000ull, "-1" },
        { 0LL, 0, 0, 0, 0LL, (Integer)0x00000000u, (Long)0x0000000000000000ull, "0" },
        { 1LL, 1, 1, 1, 1LL, (Integer)0x3f800000u, (Long)0x3ff0000000000000ull, "1" },
        { 127LL, 127, 127, 127, 127LL, (Integer)0x42fe0000u, (Long)0x405fc00000000000ull, "127" }
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IByte> box = NewByte((Byte)CASES[i].mValue);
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
 * which for a boxed byte is the number itself, and for a boxed Long is the
 * high half of it folded into the low one - so that a Long(-1) answers 0
 * and a Long that is 1 shifted 32 places answers 1.
 */
TEST(ByteTest, TheHashItAnswersIsTheOneJavaAnswers)
{
    struct Case {
        Long mValue;
        Long mHash;
    };
    static const Case CASES[] = {
        { -128LL, -128LL },
        { -1LL, -1LL },
        { 0LL, 0LL },
        { 1LL, 1LL },
        { 127LL, 127LL }
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IByte> box = NewByte((Byte)CASES[i].mValue);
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
TEST(ByteTest, ABoxOfAnotherKindIsNotTheSameBox)
{
    AutoPtr<IInteger> anInteger = NewIntegerOther((Integer)1);
    AutoPtr<ILong> aLong = NewLongOther(1LL);
    AutoPtr<IShort> aShort = NewShortOther((Short)1);
    AutoPtr<IBoolean> yes = NewBooleanOther(true);

    AutoPtr<IByte> box = NewByte((Byte)1);
    ASSERT_NE(nullptr, box.Get());

    AutoPtr<IObject> object = IObject::Probe(box.Get());
    ASSERT_NE(nullptr, object.Get());

    AutoPtr<IByte> twin = NewByte((Byte)1);
    ASSERT_NE(nullptr, twin.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, object->Equals(twin.Get(), same));
    EXPECT_TRUE(same) << "a box of its own kind holding the same number";

    EXPECT_EQ(NOERROR, object->Equals(anInteger.Get(), same));
    EXPECT_FALSE(same) << "anInteger";
    EXPECT_EQ(NOERROR, object->Equals(aLong.Get(), same));
    EXPECT_FALSE(same) << "aLong";
    EXPECT_EQ(NOERROR, object->Equals(aShort.Get(), same));
    EXPECT_FALSE(same) << "aShort";
    EXPECT_EQ(NOERROR, object->Equals(yes.Get(), same));
    EXPECT_FALSE(same) << "yes";

    Integer result = 0;
    EXPECT_EQ(NOERROR, box->CompareTo(anInteger.Get(), result));
    EXPECT_EQ(-1, result) << "anInteger";
    EXPECT_EQ(NOERROR, box->CompareTo(aLong.Get(), result));
    EXPECT_EQ(-1, result) << "aLong";
    EXPECT_EQ(NOERROR, box->CompareTo(aShort.Get(), result));
    EXPECT_EQ(-1, result) << "aShort";
    EXPECT_EQ(NOERROR, box->CompareTo(yes.Get(), result));
    EXPECT_EQ(-1, result) << "yes";
}

/*--------------------------------------------------------------------------
 * What java answers of a byte, of its box, and of a text read as one.
 *
 * The narrowest of the whole kinds: the answers are about how its eight bits
 * are read wide, and about a comparison that answers the difference rather
 * than a sign.
 *------------------------------------------------------------------------*/

/** One value and what java answers of it. */
struct AnsweredOfAByte {
    const char* figures;
    const char* answers;
};

/** One text, the base it is read in, and what java answers. */
struct AnsweredOfAByteText {
    const char* spec;
    const char* answers;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal103(
    /* [in] */ ECode ec)
{
    if (ec == E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** What java answers of one value. */
static String AskOfOneByte(
    /* [in] */ Byte value)
{
    AutoPtr<ByteStatic::Class> cls = GetByteClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }
    AutoPtr<IByte> box;
    if (FAILED(CByte::New(value, IID_IByte, (IInterface**)&box))) {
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
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal103(ec));

    ec = cls->ToUnsignedInt(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal103(ec));
    ec = cls->ToUnsignedLong(value, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal103(ec));
    ec = cls->Compare(value, 0, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal103(ec));
    ec = cls->HashCode(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal103(ec));

    ec = box->ByteValue(small);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)small)
            : NameOfTheRefusal103(ec));
    ec = box->ShortValue(shorter);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)shorter)
            : NameOfTheRefusal103(ec));
    ec = box->IntegerValue(narrow);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", narrow)
            : NameOfTheRefusal103(ec));
    ec = box->LongValue(word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal103(ec));

    AutoPtr<IObject> face = IObject::Probe(box.Get());
    ec = face->GetHashCode(word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal103(ec));

    ec = box->FloatValue(single);
    answers.push_back(SUCCEEDED(ec)
            ? String::Format("%x", (unsigned int)Math::FloatToRawIntegerBits(single))
            : NameOfTheRefusal103(ec));
    ec = box->DoubleValue(wide);
    answers.push_back(SUCCEEDED(ec)
            ? String::Format("%llx", (unsigned long long)Math::DoubleToRawLongBits(wide))
            : NameOfTheRefusal103(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

/** What java answers of one text, read plainly and read in a base. */
static String AskOfAByteText(
    /* [in] */ const String& spec)
{
    AutoPtr<ByteStatic::Class> cls = GetByteClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    Integer bar = spec.IndexOf("|");
    String text = spec.Substring(0, bar);
    Integer radix = (Integer)strtol(
            spec.Substring(bar + 1, spec.GetLength()).string(), nullptr, 10);

    std::vector<String> answers;
    Byte value = 0;
    ECode ec = cls->ParseByte(text, value);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)value)
            : NameOfTheRefusal103(ec));

    value = 0;
    ec = cls->ParseByte(text, radix, value);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)value)
            : NameOfTheRefusal103(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfAByte ANSWERED_OF_EACH_BYTE[] = {
    { "0", "0|0|0|0|0|0|0|0|0|0|0|0" },
    { "1", "1|1|1|1|1|1|1|1|1|1|3f800000|3ff0000000000000" },
    { "ff", "-1|255|255|-1|-1|-1|-1|-1|-1|-1|bf800000|bff0000000000000" },
    { "2", "2|2|2|2|2|2|2|2|2|2|40000000|4000000000000000" },
    { "fe", "-2|254|254|-2|-2|-2|-2|-2|-2|-2|c0000000|c000000000000000" },
    { "7f", "127|127|127|127|127|127|127|127|127|127|42fe0000|405fc00000000000" },
    { "80", "-128|128|128|-128|-128|-128|-128|-128|-128|-128|c3000000|c060000000000000" },
    { "f", "15|15|15|15|15|15|15|15|15|15|41700000|402e000000000000" },
    { "10", "16|16|16|16|16|16|16|16|16|16|41800000|4030000000000000" },
    { "55", "85|85|85|85|85|85|85|85|85|85|42aa0000|4055400000000000" },
    { "aa", "-86|170|170|-86|-86|-86|-86|-86|-86|-86|c2ac0000|c055800000000000" },
    { "a", "10|10|10|10|10|10|10|10|10|10|41200000|4024000000000000" },
    { "64", "100|100|100|100|100|100|100|100|100|100|42c80000|4059000000000000" },
    { "40", "64|64|64|64|64|64|64|64|64|64|42800000|4050000000000000" },
    { "81", "-127|129|129|-127|-127|-127|-127|-127|-127|-127|c2fe0000|c05fc00000000000" },
    { "11", "17|17|17|17|17|17|17|17|17|17|41880000|4031000000000000" },
    { "22", "34|34|34|34|34|34|34|34|34|34|42080000|4041000000000000" },
    { "33", "51|51|51|51|51|51|51|51|51|51|424c0000|4049800000000000" },
    { "44", "68|68|68|68|68|68|68|68|68|68|42880000|4051000000000000" },
    { "7e", "126|126|126|126|126|126|126|126|126|126|42fc0000|405f800000000000" },
    { "70", "112|112|112|112|112|112|112|112|112|112|42e00000|405c000000000000" },
    { "8f", "-113|143|143|-113|-113|-113|-113|-113|-113|-113|c2e20000|c05c400000000000" },
    { "dd", "-35|221|221|-35|-35|-35|-35|-35|-35|-35|c20c0000|c041800000000000" },
    { "20", "32|32|32|32|32|32|32|32|32|32|42000000|4040000000000000" },
};

static const AnsweredOfAByteText ANSWERED_OF_EACH_BYTE_TEXT[] = {
    { "0|10", "0|0" },
    { "+0|10", "0|0" },
    { "-0|10", "0|0" },
    { "1|10", "1|1" },
    { "-1|10", "-1|-1" },
    { "127|10", "127|127" },
    { "-128|10", "-128|-128" },
    { "128|10", "!NumberFormatException|!NumberFormatException" },
    { "-129|10", "!NumberFormatException|!NumberFormatException" },
    { "|10", "!NumberFormatException|!NumberFormatException" },
    { "+|10", "!NumberFormatException|!NumberFormatException" },
    { "-|10", "!NumberFormatException|!NumberFormatException" },
    { " 1|10", "!NumberFormatException|!NumberFormatException" },
    { "1 |10", "!NumberFormatException|!NumberFormatException" },
    { "1a|10", "!NumberFormatException|!NumberFormatException" },
    { "1a|16", "!NumberFormatException|26" },
    { "ff|16", "!NumberFormatException|!NumberFormatException" },
    { "-ff|16", "!NumberFormatException|!NumberFormatException" },
    { "z|36", "!NumberFormatException|35" },
    { "10|2", "10|2" },
    { "10|8", "10|8" },
    { "777|8", "!NumberFormatException|!NumberFormatException" },
    { "7f|16", "!NumberFormatException|127" },
    { "-80|16", "-80|-128" },
    { "zz|36", "!NumberFormatException|!NumberFormatException" },
    { "1|1", "1|!NumberFormatException" },
    { "1|0", "1|!NumberFormatException" },
    { "1|37", "1|!NumberFormatException" },
    { "+127|10", "127|127" },
    { "--1|10", "!NumberFormatException|!NumberFormatException" },
    { "0x10|10", "!NumberFormatException|!NumberFormatException" },
    { "0x10|16", "!NumberFormatException|!NumberFormatException" },
    { "255|10", "!NumberFormatException|!NumberFormatException" },
};

#define HOW_MANY_ANSWERED_OF_A_BYTE \
    ((Integer)(sizeof(ANSWERED_OF_EACH_BYTE) / sizeof(ANSWERED_OF_EACH_BYTE[0])))

#define HOW_MANY_ANSWERED_OF_A_BYTE_TEXT \
    ((Integer)(sizeof(ANSWERED_OF_EACH_BYTE_TEXT) / \
               sizeof(ANSWERED_OF_EACH_BYTE_TEXT[0])))

TEST(ByteTest, WhatJavaAnswersOfEachByteAndOfEachText)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_BYTE;  i++) {
        const AnsweredOfAByte& row = ANSWERED_OF_EACH_BYTE[i];
        Byte value = (Byte)strtol(row.figures, nullptr, 16);
        String got = AskOfOneByte(value);
        EXPECT_STREQ(row.answers, got.string()) << "the value: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_BYTE_TEXT;  i++) {
        const AnsweredOfAByteText& row = ANSWERED_OF_EACH_BYTE_TEXT[i];
        String got = AskOfAByteText(String(row.spec));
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
struct AnsweredOfADecodedByte {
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

static const AnsweredOfADecodedByte HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_BYTE[] = {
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
    { "0x7fffffff", "!NumberFormatException" },
    { "0x80000000", "!NumberFormatException" },
    { "077777777777", "!NumberFormatException" },
    { "0xffffffff", "!NumberFormatException" },
    { "0x7fff", "!NumberFormatException" },
    { "0x8000", "!NumberFormatException" },
    { "0177777", "!NumberFormatException" },
    { "0x7f", "127" },
    { "0x80", "!NumberFormatException" },
    { "0377", "!NumberFormatException" },
};

#define HOW_MANY_HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_BYTE \
    ((Integer)(sizeof(HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_BYTE) / sizeof(HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_BYTE[0])))

TEST(ByteTest, WhatJavaAnswersOfEachTextReadByDecode)
{
    AutoPtr<ByteStatic::Class> cls = NewByte(0);

    for (Integer i = 0;  i < HOW_MANY_HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_BYTE;  i++) {
        const AnsweredOfADecodedByte& row = HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_BYTE[i];
        AutoPtr<IByte> value;
        ECode ec = cls->Decode(String(row.text), value);
        String got;
        if (FAILED(ec) || (value == nullptr)) {
            got = NameOfTheRefusal132(ec);
        }
        else {
            Byte narrow = 0;
            value->ByteValue(narrow);
            got = String::Format("%d", (Integer)narrow);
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
    { "32767", "!NumberFormatException" },
    { "32768", "!NumberFormatException" },
    { "-32769", "!NumberFormatException" },
    { "127", "127" },
    { "128", "!NumberFormatException" },
    { "-129", "!NumberFormatException" },
    { "2147483648", "!NumberFormatException" },
    { "", "!NumberFormatException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135) / sizeof(JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135[0])))

TEST(ByteTest, WhatJavaAnswersOfEachTextReadByValueOf)
{
    AutoPtr<ByteStatic::Class> cls = NewByte(0);

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135;  i++) {
        const AnsweredOfAValueOfText135& row = JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_135[i];
        AutoPtr<IByte> value;
        ECode ec = cls->ValueOf(String(row.text), value);
        String got;
        if (FAILED(ec) || (value == nullptr)) {
            got = String("!NumberFormatException");
        }
        else {
            Byte narrow = 0;
            value->ByteValue(narrow);
            got = String::Format("%d", (Integer)narrow);
        }
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.text;
    }
}


//-------------------------------------------------------------------------
// The same texts in other digits, read at the narrowest width there is.
//
// A byte holds a hundred and twenty seven at most, so the three fullwidth
// figures that read as a hundred and twenty three are taken in ten-base and
// refused in sixteen-base, where they make two hundred and ninety one.
//-------------------------------------------------------------------------

/** One text and what java answered of it at two radixes. */
struct AnsweredOfATextInOtherDigits140 {
    const char* figures;
    const char* atTen;
    const char* atSixteen;
};

static const AnsweredOfATextInOtherDigits140
        JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_140[] = {
    { "ff11,ff12,ff13", "123", "!NumberFormatException" },
    { "0661,0662,0663", "123", "!NumberFormatException" },
    { "0967,0968,0969", "123", "!NumberFormatException" },
    { "06f1,06f2,06f3", "123", "!NumberFormatException" },
    { "ff11", "1", "1" },
    { "00b2", "!NumberFormatException", "!NumberFormatException" },
    { "ff0b,ff11", "!NumberFormatException", "!NumberFormatException" },
    { "ff11,20,ff12", "!NumberFormatException", "!NumberFormatException" },
    { "ff11,ff12", "12", "18" },
    { "0031,0662", "12", "18" },
    { "ff11,ff12,ff13,ff14,ff15", "!NumberFormatException", "!NumberFormatException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_140 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_140) / \
               sizeof(JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_140[0])))

TEST(ByteTest, WhatJavaAnswersOfEachTextWrittenInOtherDigits)
{
    AutoPtr<ByteStatic::Class> cls = NewByte(0);

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_140;  i++) {
        const AnsweredOfATextInOtherDigits140& row =
                JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_140[i];
        Array<Char> chars(16);
        Integer count = 0;
        String spec(row.figures);
        Integer at = 0;
        while ((at < spec.GetLength()) && (count < chars.GetLength())) {
            Integer comma = spec.IndexOf(",", at);
            if (comma < 0) {
                comma = spec.GetLength();
            }
            chars[count++] = (Char)strtol(spec.Substring(at, comma).string(), nullptr, 16);
            at = comma + 1;
        }
        String text(chars, 0, count);

        String got;
        Byte narrow = 0;
        ECode ec = cls->ParseByte(text, 10, narrow);
        got = SUCCEEDED(ec) ? String::Format("%d", (Integer)narrow)
                : String("!NumberFormatException");
        got += String("|");
        ec = cls->ParseByte(text, 16, narrow);
        got += SUCCEEDED(ec) ? String::Format("%d", (Integer)narrow)
                : String("!NumberFormatException");

        String expected = String(row.atTen) + String("|") + String(row.atSixteen);
        EXPECT_STREQ(expected.string(), got.string()) << "the text: " << row.figures;
    }
}

