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

#include "como.core.CShort.h"
#include "como/core/Math.h"
#include "como.core.ShortStatic.Class.h"
#include "como.core.IComparable.h"
#include "como.core.IShort.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <cstring>

#include "como.core.IInteger.h"
#include "como.core.CInteger.h"
#include "como.core.ILong.h"
#include "como.core.CLong.h"
#include "como.core.IByte.h"
#include "como.core.CByte.h"
#include "como.core.IBoolean.h"
#include "como.core.CBoolean.h"
using namespace como;
using namespace como::core;
using como::core::Math;

static AutoPtr<IShort> NewShort(
    /* [in] */ Short value)
{
    AutoPtr<IShort> sh;
    ECode ec = CShort::New(value, IID_IShort, (IInterface**)&sh);
    EXPECT_EQ(NOERROR, ec);
    return sh;
}

/**
 * CShort is the boxed form of a Short, created through the factory the
 * code generator emits for the coclass.
 */
TEST(ShortTest, TestIsRegisteredAsShort)
{
    AutoPtr<IShort> sh = NewShort(1234);
    ASSERT_NE(nullptr, sh.Get());

    EXPECT_NE(nullptr, IComparable::Probe(sh.Get()));
}

/**
 * A boxed Short widens to every other number without losing the value,
 * and narrows the way a C++ cast does.
 */
TEST(ShortTest, TestValueAndConversions)
{
    AutoPtr<IShort> sh = NewShort(0x1234);
    ASSERT_NE(nullptr, sh.Get());

    Short value = 0;
    EXPECT_EQ(NOERROR, sh->GetValue(value));
    EXPECT_EQ(0x1234, (Integer)value);

    Byte b = 0;
    EXPECT_EQ(NOERROR, sh->ByteValue(b));
    EXPECT_EQ(0x34, (Integer)b);

    EXPECT_EQ(NOERROR, sh->ShortValue(value));
    EXPECT_EQ(0x1234, (Integer)value);

    Integer i = 0;
    EXPECT_EQ(NOERROR, sh->IntegerValue(i));
    EXPECT_EQ(0x1234, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, sh->LongValue(l));
    EXPECT_EQ(4660LL, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, sh->FloatValue(f));
    EXPECT_FLOAT_EQ(4660.0f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, sh->DoubleValue(d));
    EXPECT_DOUBLE_EQ(4660.0, d);
}

/**
 * The limits of the type are values of their own, and a negative Short
 * has to stay negative in every widening conversion.
 */
TEST(ShortTest, TestBoundaryValues)
{
    struct Case {
        Short mValue;
        Integer mInt;
    };
    static const Case CASES[] = {
        { 0, 0 },
        { 1, 1 },
        { -1, -1 },
        { IShort::MIN_VALUE, -32768 },
        { IShort::MAX_VALUE, 32767 },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IShort> sh = NewShort(CASES[i].mValue);
        ASSERT_NE(nullptr, sh.Get()) << "value: " << CASES[i].mInt;

        Short value = 0;
        EXPECT_EQ(NOERROR, sh->GetValue(value)) << "value: " << CASES[i].mInt;
        EXPECT_EQ(CASES[i].mInt, (Integer)value) << "value: " << CASES[i].mInt;

        Integer n = 0;
        EXPECT_EQ(NOERROR, sh->IntegerValue(n)) << "value: " << CASES[i].mInt;
        EXPECT_EQ(CASES[i].mInt, n) << "value: " << CASES[i].mInt;

        Long l = 0;
        EXPECT_EQ(NOERROR, sh->LongValue(l)) << "value: " << CASES[i].mInt;
        EXPECT_EQ((Long)CASES[i].mInt, l) << "value: " << CASES[i].mInt;
    }
}

/**
 * The three ways out of a comparison, and the "less" an object that is
 * not a boxed Short answers with.
 */
TEST(ShortTest, TestCompareTo)
{
    AutoPtr<IShort> small = NewShort(-7);
    AutoPtr<IShort> large = NewShort(7);
    AutoPtr<IShort> twin = NewShort(-7);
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
TEST(ShortTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CShort, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CShort", name.string());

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
        if (strcmp(interfaceName.string(), "IShort") == 0) {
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
TEST(ShortTest, TestEqualsAndHashCode)
{
    AutoPtr<IShort> one = NewShort((Short)12345);
    AutoPtr<IShort> twin = NewShort((Short)12345);
    AutoPtr<IShort> other = NewShort((Short)5432);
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
TEST(ShortTest, TestToString)
{
    {
        AutoPtr<IShort> box = NewShort((Short)12345);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Short)12345;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Short)12345;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Short)12345;
        EXPECT_STREQ("12345", str.string()) << "value: " << (Short)12345;
    }

    {
        AutoPtr<IShort> box = NewShort((Short)-12345);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Short)-12345;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Short)-12345;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Short)-12345;
        EXPECT_STREQ("-12345", str.string()) << "value: " << (Short)-12345;
    }

    {
        AutoPtr<IShort> box = NewShort((Short)0);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Short)0;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Short)0;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Short)0;
        EXPECT_STREQ("0", str.string()) << "value: " << (Short)0;
    }

    {
        AutoPtr<IShort> box = NewShort(IShort::MIN_VALUE);
        ASSERT_NE(nullptr, box.Get()) << "value: " << IShort::MIN_VALUE;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << IShort::MIN_VALUE;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << IShort::MIN_VALUE;
        EXPECT_STREQ("-32768", str.string()) << "value: " << IShort::MIN_VALUE;
    }

    {
        AutoPtr<IShort> box = NewShort(IShort::MAX_VALUE);
        ASSERT_NE(nullptr, box.Get()) << "value: " << IShort::MAX_VALUE;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << IShort::MAX_VALUE;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << IShort::MAX_VALUE;
        EXPECT_STREQ("32767", str.string()) << "value: " << IShort::MAX_VALUE;
    }

}
int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/*--------------------------------------------------------------------------
 * como::core::ShortStatic::Class -- the static members of java.lang.Short.
 *
 * A Short holds sixteen bits, and answers over that span -- the two halves changing places when the bytes are turned about.
 *-------------------------------------------------------------------------*/
static AutoPtr<ShortStatic::Class> GetShortClass()
{
    AutoPtr<IShort> object;
    ECode ec = CShort::New(0, IID_IShort, (IInterface**)&object);
    EXPECT_EQ(NOERROR, ec);
    return ShortStatic::Class::Probe(object.Get());
}

TEST(ShortTest, TestClassIsServedByTheCoclass)
{
    /* Nothing below would be reachable unless the coclass really serves the
     * Class interface: the metadata has to name it and Probe has to route to
     * it. */
    ASSERT_NE(nullptr, GetShortClass().Get());
}

TEST(ShortTest, TestParseShort)
{
    AutoPtr<ShortStatic::Class> cls = GetShortClass();
    ASSERT_NE(nullptr, cls.Get());

    Short value = 0;
    EXPECT_EQ(NOERROR, cls->ParseShort(String("1234"), value));
    EXPECT_EQ(1234, value);

    EXPECT_EQ(NOERROR, cls->ParseShort(String("7fff"), 16, value));
    EXPECT_EQ(32767, value);

    EXPECT_EQ(NOERROR, cls->ParseShort(String("-1234"), value));
    EXPECT_EQ(-1234, value);

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ParseShort(String("1234oh"), value));
}

TEST(ShortTest, TestShortToString)
{
    AutoPtr<ShortStatic::Class> cls = GetShortClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToString((Short)1234, str));
    EXPECT_STREQ("1234", str.string());

    EXPECT_EQ(NOERROR, cls->ToString((Short)-1234, str));
    EXPECT_STREQ("-1234", str.string());

    EXPECT_EQ(NOERROR, cls->ToString((Short)32767, 16, str));
    EXPECT_STREQ("7fff", str.string());
}

TEST(ShortTest, TestShortReverseAndUnsigned)
{
    AutoPtr<ShortStatic::Class> cls = GetShortClass();
    ASSERT_NE(nullptr, cls.Get());

    Short result = 0;
    EXPECT_EQ(NOERROR, cls->ReverseBytes((Short)0x0102, result));
    EXPECT_EQ((Short)0x0201, result);

    EXPECT_EQ(NOERROR, cls->ReverseBytes((Short)0x1234, result));
    EXPECT_EQ((Short)0x3412, result);

    Integer wide = 0;
    EXPECT_EQ(NOERROR, cls->ToUnsignedInt((Short)-1, wide));
    EXPECT_EQ(65535, wide);

    Long longer = 0;
    EXPECT_EQ(NOERROR, cls->ToUnsignedLong((Short)-1, longer));
    EXPECT_EQ(65535, longer);

    EXPECT_EQ(NOERROR, cls->ToUnsignedInt((Short)1234, wide));
    EXPECT_EQ(1234, wide);
}


TEST(ShortTest, TestShortCompareAndHashCode)
{
    AutoPtr<ShortStatic::Class> cls = GetShortClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->Compare((Short)1, (Short)2, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, cls->Compare((Short)2, (Short)1, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, cls->Compare((Short)2, (Short)2, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->HashCode((Short)42, result));
    EXPECT_EQ(42, result);
}

TEST(ShortTest, TestShortDecodeAndValueOf)
{
    AutoPtr<ShortStatic::Class> cls = GetShortClass();
    ASSERT_NE(nullptr, cls.Get());

    AutoPtr<IShort> object;
    ASSERT_EQ(NOERROR, cls->Decode(String("0x1f"), object));
    ASSERT_NE(nullptr, object.Get());
    Short held = 0;
    EXPECT_EQ(NOERROR, object->GetValue(held));
    EXPECT_EQ((Short)31, held);

    AutoPtr<IShort> decimal;
    ASSERT_EQ(NOERROR, cls->Decode(String("777"), decimal));
    ASSERT_NE(nullptr, decimal.Get());
    EXPECT_EQ(NOERROR, decimal->GetValue(held));
    EXPECT_EQ((Short)777, held);

    AutoPtr<IShort> notANumber;
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                            cls->Decode(String("not a number"), notANumber));

    AutoPtr<IShort> boxed;
    ASSERT_EQ(NOERROR, cls->ValueOf((Short)7, boxed));
    ASSERT_NE(nullptr, boxed.Get());
    EXPECT_EQ(NOERROR, boxed->GetValue(held));
    EXPECT_EQ((Short)7, held);

    AutoPtr<IShort> boxedText;
    ASSERT_EQ(NOERROR, cls->ValueOf(String("42"), boxedText));
    ASSERT_NE(nullptr, boxedText.Get());
    EXPECT_EQ(NOERROR, boxedText->GetValue(held));
    EXPECT_EQ((Short)42, held);
}

//--------------------------------------------------------------------------
// The instance side, against numbers a JDK answered: what a box of a short
// holds, narrowed and widened, written out, hashed, and set against a box
// of another kind. (harmony's ShortTest: test_byteValue, test_shortValue,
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

static AutoPtr<IByte> NewByteOther(
    /* [in] */ Byte value)
{
    AutoPtr<IByte> box;
    CByte::New(value, IID_IByte, (IInterface**)&box);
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
TEST(ShortTest, EveryConversionOfEveryValue)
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
        { -32768LL, 0, -32768, -32768, -32768LL, (Integer)0xc7000000u, (Long)0xc0e0000000000000ull, "-32768" },
        { -129LL, 127, -129, -129, -129LL, (Integer)0xc3010000u, (Long)0xc060200000000000ull, "-129" },
        { -1LL, -1, -1, -1, -1LL, (Integer)0xbf800000u, (Long)0xbff0000000000000ull, "-1" },
        { 0LL, 0, 0, 0, 0LL, (Integer)0x00000000u, (Long)0x0000000000000000ull, "0" },
        { 1LL, 1, 1, 1, 1LL, (Integer)0x3f800000u, (Long)0x3ff0000000000000ull, "1" },
        { 255LL, -1, 255, 255, 255LL, (Integer)0x437f0000u, (Long)0x406fe00000000000ull, "255" },
        { 32767LL, -1, 32767, 32767, 32767LL, (Integer)0x46fffe00u, (Long)0x40dfffc000000000ull, "32767" }
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IShort> box = NewShort((Short)CASES[i].mValue);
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
 * which for a boxed short is the number itself, and for a boxed Long is the
 * high half of it folded into the low one - so that a Long(-1) answers 0
 * and a Long that is 1 shifted 32 places answers 1.
 */
TEST(ShortTest, TheHashItAnswersIsTheOneJavaAnswers)
{
    struct Case {
        Long mValue;
        Long mHash;
    };
    static const Case CASES[] = {
        { -32768LL, -32768LL },
        { -129LL, -129LL },
        { -1LL, -1LL },
        { 0LL, 0LL },
        { 1LL, 1LL },
        { 255LL, 255LL },
        { 32767LL, 32767LL }
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IShort> box = NewShort((Short)CASES[i].mValue);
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
TEST(ShortTest, ABoxOfAnotherKindIsNotTheSameBox)
{
    AutoPtr<IInteger> anInteger = NewIntegerOther((Integer)1);
    AutoPtr<ILong> aLong = NewLongOther(1LL);
    AutoPtr<IByte> aByte = NewByteOther((Byte)1);
    AutoPtr<IBoolean> yes = NewBooleanOther(true);

    AutoPtr<IShort> box = NewShort((Short)1);
    ASSERT_NE(nullptr, box.Get());

    AutoPtr<IObject> object = IObject::Probe(box.Get());
    ASSERT_NE(nullptr, object.Get());

    AutoPtr<IShort> twin = NewShort((Short)1);
    ASSERT_NE(nullptr, twin.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, object->Equals(twin.Get(), same));
    EXPECT_TRUE(same) << "a box of its own kind holding the same number";

    EXPECT_EQ(NOERROR, object->Equals(anInteger.Get(), same));
    EXPECT_FALSE(same) << "anInteger";
    EXPECT_EQ(NOERROR, object->Equals(aLong.Get(), same));
    EXPECT_FALSE(same) << "aLong";
    EXPECT_EQ(NOERROR, object->Equals(aByte.Get(), same));
    EXPECT_FALSE(same) << "aByte";
    EXPECT_EQ(NOERROR, object->Equals(yes.Get(), same));
    EXPECT_FALSE(same) << "yes";

    Integer result = 0;
    EXPECT_EQ(NOERROR, box->CompareTo(anInteger.Get(), result));
    EXPECT_EQ(-1, result) << "anInteger";
    EXPECT_EQ(NOERROR, box->CompareTo(aLong.Get(), result));
    EXPECT_EQ(-1, result) << "aLong";
    EXPECT_EQ(NOERROR, box->CompareTo(aByte.Get(), result));
    EXPECT_EQ(-1, result) << "aByte";
    EXPECT_EQ(NOERROR, box->CompareTo(yes.Get(), result));
    EXPECT_EQ(-1, result) << "yes";
}

/*--------------------------------------------------------------------------
 * What java answers of a short, of its box, and of a text read as one.
 *
 * The kind is the narrow one of the two whole kinds, so the answers here are
 * mostly about how its bits are read wide: the unsigned readings, the two
 * narrowings of the box, and the texts that do and do not fit.
 *------------------------------------------------------------------------*/

/** One value and what java answers of it. */
struct AnsweredOfAShort {
    const char* figures;
    const char* answers;
};

/** One text, the base it is read in, and what java answers. */
struct AnsweredOfAShortText {
    const char* spec;
    const char* answers;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal102(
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
static String AskOfOneShort(
    /* [in] */ Short value)
{
    AutoPtr<ShortStatic::Class> cls = GetShortClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }
    AutoPtr<IShort> box;
    if (FAILED(CShort::New(value, IID_IShort, (IInterface**)&box))) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    String said;
    Integer number = 0;
    Long word = 0;
    Short reversed = 0;
    Byte small = 0;
    Short shorter = 0;
    Integer narrow = 0;
    Float single = 0.0f;
    Double wide = 0.0;

    ec = cls->ToString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal102(ec));
    answers.push_back(String::Format("%x", (unsigned int)(value & 0xffff)));

    ec = cls->ToUnsignedInt(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal102(ec));
    ec = cls->ToUnsignedLong(value, word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal102(ec));
    ec = cls->ReverseBytes(value, reversed);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)reversed)
            : NameOfTheRefusal102(ec));
    ec = cls->Compare(value, 0, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal102(ec));
    ec = cls->HashCode(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal102(ec));

    ec = box->ByteValue(small);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)small)
            : NameOfTheRefusal102(ec));
    ec = box->ShortValue(shorter);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)shorter)
            : NameOfTheRefusal102(ec));
    ec = box->IntegerValue(narrow);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", narrow)
            : NameOfTheRefusal102(ec));
    ec = box->LongValue(word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal102(ec));

    AutoPtr<IObject> face = IObject::Probe(box.Get());
    ec = face->GetHashCode(word);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", word)
            : NameOfTheRefusal102(ec));

    ec = box->FloatValue(single);
    answers.push_back(SUCCEEDED(ec)
            ? String::Format("%x", (unsigned int)Math::FloatToRawIntegerBits(single))
            : NameOfTheRefusal102(ec));
    ec = box->DoubleValue(wide);
    answers.push_back(SUCCEEDED(ec)
            ? String::Format("%llx", (unsigned long long)Math::DoubleToRawLongBits(wide))
            : NameOfTheRefusal102(ec));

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
static String AskOfAShortText(
    /* [in] */ const String& spec)
{
    AutoPtr<ShortStatic::Class> cls = GetShortClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    Integer bar = spec.IndexOf("|");
    String text = spec.Substring(0, bar);
    Integer radix = (Integer)strtol(
            spec.Substring(bar + 1, spec.GetLength()).string(), nullptr, 10);

    std::vector<String> answers;
    Short value = 0;
    ECode ec = cls->ParseShort(text, value);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)value)
            : NameOfTheRefusal102(ec));

    value = 0;
    ec = cls->ParseShort(text, radix, value);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)value)
            : NameOfTheRefusal102(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfAShort ANSWERED_OF_EACH_SHORT[] = {
    { "0", "0|0|0|0|0|0|0|0|0|0|0|0|0|0" },
    { "1", "1|1|1|1|256|1|1|1|1|1|1|1|3f800000|3ff0000000000000" },
    { "ffff", "-1|ffff|65535|65535|-1|-1|-1|-1|-1|-1|-1|-1|bf800000|bff0000000000000" },
    { "2", "2|2|2|2|512|2|2|2|2|2|2|2|40000000|4000000000000000" },
    { "fffe", "-2|fffe|65534|65534|-257|-2|-2|-2|-2|-2|-2|-2|c0000000|c000000000000000" },
    { "7fff", "32767|7fff|32767|32767|-129|32767|32767|-1|32767|32767|32767|32767|46fffe00|40dfffc000000000" },
    { "8000", "-32768|8000|32768|32768|128|-32768|-32768|0|-32768|-32768|-32768|-32768|c7000000|c0e0000000000000" },
    { "7f", "127|7f|127|127|32512|127|127|127|127|127|127|127|42fe0000|405fc00000000000" },
    { "80", "128|80|128|128|-32768|128|128|-128|128|128|128|128|43000000|4060000000000000" },
    { "ff", "255|ff|255|255|-256|255|255|-1|255|255|255|255|437f0000|406fe00000000000" },
    { "100", "256|100|256|256|1|256|256|0|256|256|256|256|43800000|4070000000000000" },
    { "7f00", "32512|7f00|32512|32512|127|32512|32512|0|32512|32512|32512|32512|46fe0000|40dfc00000000000" },
    { "aa", "170|aa|170|170|-22016|170|170|-86|170|170|170|170|432a0000|4065400000000000" },
    { "5555", "21845|5555|21845|21845|21845|21845|21845|85|21845|21845|21845|21845|46aaaa00|40d5554000000000" },
    { "aaaa", "-21846|aaaa|43690|43690|-21846|-21846|-21846|-86|-21846|-21846|-21846|-21846|c6aaac00|c0d5558000000000" },
    { "f0f", "3855|f0f|3855|3855|3855|3855|3855|15|3855|3855|3855|3855|4570f000|40ae1e0000000000" },
    { "1234", "4660|1234|4660|4660|13330|4660|4660|52|4660|4660|4660|4660|4591a000|40b2340000000000" },
    { "a", "10|a|10|10|2560|10|10|10|10|10|10|10|41200000|4024000000000000" },
    { "64", "100|64|100|100|25600|100|100|100|100|100|100|100|42c80000|4059000000000000" },
    { "4000", "16384|4000|16384|16384|64|16384|16384|0|16384|16384|16384|16384|46800000|40d0000000000000" },
    { "7ffe", "32766|7ffe|32766|32766|-385|32766|32766|-2|32766|32766|32766|32766|46fffc00|40dfff8000000000" },
    { "8001", "-32767|8001|32769|32769|384|-32767|-32767|1|-32767|-32767|-32767|-32767|c6fffe00|c0dfffc000000000" },
    { "fe", "254|fe|254|254|-512|254|254|-2|254|254|254|254|437e0000|406fc00000000000" },
    { "81", "129|81|129|129|-32512|129|129|-127|129|129|129|129|43010000|4060200000000000" },
};

static const AnsweredOfAShortText ANSWERED_OF_EACH_SHORT_TEXT[] = {
    { "0|10", "0|0" },
    { "+0|10", "0|0" },
    { "-0|10", "0|0" },
    { "1|10", "1|1" },
    { "-1|10", "-1|-1" },
    { "32767|10", "32767|32767" },
    { "-32768|10", "-32768|-32768" },
    { "32768|10", "!NumberFormatException|!NumberFormatException" },
    { "-32769|10", "!NumberFormatException|!NumberFormatException" },
    { "|10", "!NumberFormatException|!NumberFormatException" },
    { "+|10", "!NumberFormatException|!NumberFormatException" },
    { "-|10", "!NumberFormatException|!NumberFormatException" },
    { " 1|10", "!NumberFormatException|!NumberFormatException" },
    { "1 |10", "!NumberFormatException|!NumberFormatException" },
    { "1a|10", "!NumberFormatException|!NumberFormatException" },
    { "1a|16", "!NumberFormatException|26" },
    { "ff|16", "!NumberFormatException|255" },
    { "-ff|16", "!NumberFormatException|-255" },
    { "z|36", "!NumberFormatException|35" },
    { "10|2", "10|2" },
    { "10|8", "10|8" },
    { "777|8", "777|511" },
    { "7fff|16", "!NumberFormatException|32767" },
    { "-8000|16", "-8000|-32768" },
    { "zzzz|36", "!NumberFormatException|!NumberFormatException" },
    { "1|1", "1|!NumberFormatException" },
    { "1|0", "1|!NumberFormatException" },
    { "1|37", "1|!NumberFormatException" },
    { "+32767|10", "32767|32767" },
    { "--1|10", "!NumberFormatException|!NumberFormatException" },
    { "0x10|10", "!NumberFormatException|!NumberFormatException" },
    { "0x10|16", "!NumberFormatException|!NumberFormatException" },
    { "65535|10", "!NumberFormatException|!NumberFormatException" },
};

#define HOW_MANY_ANSWERED_OF_A_SHORT \
    ((Integer)(sizeof(ANSWERED_OF_EACH_SHORT) / sizeof(ANSWERED_OF_EACH_SHORT[0])))

#define HOW_MANY_ANSWERED_OF_A_SHORT_TEXT \
    ((Integer)(sizeof(ANSWERED_OF_EACH_SHORT_TEXT) / \
               sizeof(ANSWERED_OF_EACH_SHORT_TEXT[0])))

TEST(ShortTest, WhatJavaAnswersOfEachShortAndOfEachText)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_SHORT;  i++) {
        const AnsweredOfAShort& row = ANSWERED_OF_EACH_SHORT[i];
        Short value = (Short)strtol(row.figures, nullptr, 16);
        String got = AskOfOneShort(value);
        EXPECT_STREQ(row.answers, got.string()) << "the value: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_SHORT_TEXT;  i++) {
        const AnsweredOfAShortText& row = ANSWERED_OF_EACH_SHORT_TEXT[i];
        String got = AskOfAShortText(String(row.spec));
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.spec;
    }
}


//-------------------------------------------------------------------------
// What java answers of a text read by decode, at the three narrow widths and
// at the wide one, side by side.
//
// They are kept in one table because the branch between them is the point:
// decode reads the text as a wide number first and then narrows, so "0xffff"
// answers 65535 for a long, -1 for a short and -1 for a byte, while "0x10000"
// is a number a short cannot hold and is refused.
//-------------------------------------------------------------------------

/** One text and what java answered of it at the four widths. */
struct AnsweredOfADecodedTextAtThreeWidths {
    const char* text;
    const char* shortAnswer;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal131(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    return String::Format("!ECode 0x%x", ec);
}

static const AnsweredOfADecodedTextAtThreeWidths JAVA_ANSWERED_OF_A_DECODED_TEXT_AT_THREE_WIDTHS[] = {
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
    { "0x7fff", "32767" },
    { "0x8000", "!NumberFormatException" },
    { "0177777", "!NumberFormatException" },
    { "0x7f", "127" },
    { "0x80", "128" },
    { "0377", "255" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_TEXT_AT_THREE_WIDTHS \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_DECODED_TEXT_AT_THREE_WIDTHS) / \
               sizeof(JAVA_ANSWERED_OF_A_DECODED_TEXT_AT_THREE_WIDTHS[0])))

TEST(ShortTest, WhatJavaAnswersOfEachTextReadByDecodeAtThreeWidths)
{
    AutoPtr<ShortStatic::Class> shorts = NewShort(0);

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_TEXT_AT_THREE_WIDTHS;  i++) {
        const AnsweredOfADecodedTextAtThreeWidths& row =
                JAVA_ANSWERED_OF_A_DECODED_TEXT_AT_THREE_WIDTHS[i];

        AutoPtr<IShort> narrow;
        Short shortValue = 0;
        ECode ec = shorts->Decode(String(row.text), narrow);
        String got = (SUCCEEDED(ec) && (narrow != nullptr)
                && SUCCEEDED(narrow->ShortValue(shortValue)))
                ? String::Format("%d", (Integer)shortValue) : NameOfTheRefusal131(ec);

        EXPECT_STREQ(row.shortAnswer, got.string()) << "the text: " << row.text;
    }
}


//-------------------------------------------------------------------------
// What java answers of a text read by valueOf, at this width.
//
// valueOf is parseShort and a box around it: decimal only, and a number that
// does not fit the width is refused after it is read. It is beside decode, not
// above it: decode reads the bases, valueOf refuses them.
//-------------------------------------------------------------------------

/** One text and what java answered of it. */
struct AnsweredOfAValueOfText134 {
    const char* text;
    const char* answers;
};

static const AnsweredOfAValueOfText134 JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_134[] = {
    { "10", "10" },
    { "-10", "-10" },
    { "010", "10" },
    { "0x10", "!NumberFormatException" },
    { "+10", "10" },
    { "32767", "32767" },
    { "32768", "!NumberFormatException" },
    { "-32769", "!NumberFormatException" },
    { "127", "127" },
    { "128", "128" },
    { "-129", "-129" },
    { "2147483648", "!NumberFormatException" },
    { "", "!NumberFormatException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_134 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_134) / \
               sizeof(JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_134[0])))

TEST(ShortTest, WhatJavaAnswersOfEachTextReadByValueOf)
{
    AutoPtr<ShortStatic::Class> cls = NewShort(0);

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_134;  i++) {
        const AnsweredOfAValueOfText134& row =
                JAVA_ANSWERED_OF_A_VALUE_OF_TEXT_134[i];
        AutoPtr<IShort> value;
        ECode ec = cls->ValueOf(String(row.text), value);
        String got;
        if (FAILED(ec) || (value == nullptr)) {
            got = String("!NumberFormatException");
        }
        else {
            Short narrow = 0;
            value->ShortValue(narrow);
            got = String::Format("%d", (Integer)narrow);
        }
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.text;
    }
}


//-------------------------------------------------------------------------
// The same texts in other digits, read at this width.
//
// The figures are figures whichever block they come from, and the width still
// answers for what the text adds up to: five fullwidth figures read as
// sixteen-base make 74565, which a short cannot hold.
//-------------------------------------------------------------------------

/** One text and what java answered of it at two radixes. */
struct AnsweredOfATextInOtherDigits139 {
    const char* figures;
    const char* atTen;
    const char* atSixteen;
};

static const AnsweredOfATextInOtherDigits139
        JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_139[] = {
    { "ff11,ff12,ff13", "123", "291" },
    { "0661,0662,0663", "123", "291" },
    { "0967,0968,0969", "123", "291" },
    { "06f1,06f2,06f3", "123", "291" },
    { "ff11", "1", "1" },
    { "00b2", "!NumberFormatException", "!NumberFormatException" },
    { "ff0b,ff11", "!NumberFormatException", "!NumberFormatException" },
    { "ff11,20,ff12", "!NumberFormatException", "!NumberFormatException" },
    { "ff11,ff12", "12", "18" },
    { "0031,0662", "12", "18" },
    { "ff11,ff12,ff13,ff14,ff15", "12345", "!NumberFormatException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_139 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_139) / \
               sizeof(JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_139[0])))

TEST(ShortTest, WhatJavaAnswersOfEachTextWrittenInOtherDigits)
{
    AutoPtr<ShortStatic::Class> cls = NewShort(0);

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_139;  i++) {
        const AnsweredOfATextInOtherDigits139& row =
                JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS_139[i];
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
        Short narrow = 0;
        ECode ec = cls->ParseShort(text, 10, narrow);
        got = SUCCEEDED(ec) ? String::Format("%d", (Integer)narrow)
                : String("!NumberFormatException");
        got += String("|");
        ec = cls->ParseShort(text, 16, narrow);
        got += SUCCEEDED(ec) ? String::Format("%d", (Integer)narrow)
                : String("!NumberFormatException");

        String expected = String(row.atTen) + String("|") + String(row.atSixteen);
        EXPECT_STREQ(expected.string(), got.string()) << "the text: " << row.figures;
    }
}

