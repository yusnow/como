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
#include "como.core.LongStatic.Class.h"
#include "como.core.IComparable.h"
#include "como.core.ILong.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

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

    EXPECT_EQ(NOERROR, large->CompareTo(nullptr, result));
    EXPECT_EQ(-1, result);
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
    EXPECT_EQ(NOERROR, object->GetHashCode(twinHash));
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
