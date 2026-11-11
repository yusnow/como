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

#include "como.core.CInteger.h"
#include "como/core/Math.h"
#include "como.core.IntegerStatic.Class.h"
#include "como.core.IComparable.h"
#include "como.core.IInteger.h"
#include "libcore.h"
#include "como/core/System.h"
#include <comoapi.h>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include <cstring>

#include "como.core.ILong.h"
#include "como.core.CLong.h"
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

static AutoPtr<IInteger> NewInteger(
    /* [in] */ Integer value)
{
    AutoPtr<IInteger> integer;
    ECode ec = CInteger::New(value, IID_IInteger, (IInterface**)&integer);
    EXPECT_EQ(NOERROR, ec);
    return integer;
}

/**
 * CInteger is the boxed form of an Integer. The factory the code
 * generator emits for the coclass is the only way a client has to
 * create one, and the object it returns has to answer to the
 * interface of the contract.
 */
TEST(IntegerTest, TestIsRegisteredAsInteger)
{
    AutoPtr<IInteger> integer = NewInteger(42);
    ASSERT_NE(nullptr, integer.Get());

    // The boxed value is comparable, the CompareTo() of the contract is
    // what implements IComparable.
    EXPECT_NE(nullptr, IComparable::Probe(integer.Get()));
}

/**
 * A boxed Integer widens to every other number without losing the
 * value, and narrows the way a C++ cast does.
 */
TEST(IntegerTest, TestValueAndConversions)
{
    AutoPtr<IInteger> integer = NewInteger(0x12345678);
    ASSERT_NE(nullptr, integer.Get());

    Integer value = 0;
    EXPECT_EQ(NOERROR, integer->GetValue(value));
    EXPECT_EQ(0x12345678, value);

    Byte b = 0;
    EXPECT_EQ(NOERROR, integer->ByteValue(b));
    EXPECT_EQ(0x78, (Integer)b);

    Short s = 0;
    EXPECT_EQ(NOERROR, integer->ShortValue(s));
    EXPECT_EQ(0x5678, (Integer)s);

    EXPECT_EQ(NOERROR, integer->IntegerValue(value));
    EXPECT_EQ(0x12345678, value);

    Long l = 0;
    EXPECT_EQ(NOERROR, integer->LongValue(l));
    EXPECT_EQ(0x12345678LL, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, integer->FloatValue(f));
    EXPECT_FLOAT_EQ(305419896.0f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, integer->DoubleValue(d));
    EXPECT_DOUBLE_EQ(305419896.0, d);
}

/**
 * The limits of the type are values of their own: they have to survive
 * the round trip through the box, and a negative number has to stay
 * negative in every widening conversion.
 */
TEST(IntegerTest, TestBoundaryValues)
{
    struct Case {
        Integer mValue;
        Long mLong;
    };
    static const Case CASES[] = {
        { 0, 0LL },
        { 1, 1LL },
        { -1, -1LL },
        { IInteger::MIN_VALUE, -2147483648LL },
        { IInteger::MAX_VALUE, 2147483647LL },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IInteger> integer = NewInteger(CASES[i].mValue);
        ASSERT_NE(nullptr, integer.Get()) << "value: " << CASES[i].mValue;

        Integer value = 0;
        EXPECT_EQ(NOERROR, integer->GetValue(value)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mValue, value) << "value: " << CASES[i].mValue;

        Long l = 0;
        EXPECT_EQ(NOERROR, integer->LongValue(l)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mLong, l) << "value: " << CASES[i].mValue;

        Double d = 0.0;
        EXPECT_EQ(NOERROR, integer->DoubleValue(d)) << "value: " << CASES[i].mValue;
        EXPECT_DOUBLE_EQ((Double)CASES[i].mLong, d) << "value: " << CASES[i].mValue;
    }
}

/**
 * The three ways out of a comparison: less, equal and greater. An
 * object that is not a boxed Integer is not comparable, and the
 * contract answers with "less" instead of an error.
 */
TEST(IntegerTest, TestCompareTo)
{
    AutoPtr<IInteger> small = NewInteger(-7);
    AutoPtr<IInteger> large = NewInteger(7);
    ASSERT_NE(nullptr, small.Get());
    ASSERT_NE(nullptr, large.Get());

    Integer result = 0;

    EXPECT_EQ(NOERROR, small->CompareTo(small, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, small->CompareTo(large, result));
    EXPECT_EQ(-1, result);

    EXPECT_EQ(NOERROR, large->CompareTo(small, result));
    EXPECT_EQ(1, result);

    AutoPtr<IInteger> twin = NewInteger(-7);
    ASSERT_NE(nullptr, twin.Get());
    EXPECT_EQ(NOERROR, small->CompareTo(twin, result));
    EXPECT_EQ(0, result);

    // nobody to compare with
    // Nothing is not something to compare with: java answers a
    // NullPointerException there, and so does this library.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            small->CompareTo(nullptr, result));
}

/**
 * The metadata of the interface is what a dynamic client - the FFI,
 * the ArkTS bridge, the RPC - resolves a call against: every method of
 * the contract has to be there, with its signature.
 */
TEST(IntegerTest, TestMetadataDescribesTheInterface)
{
    static const char* DECLARED_METHODS[] = {
        "ByteValue", "CompareTo", "DoubleValue", "FloatValue", "GetValue",
        "IntegerValue", "LongValue", "ShortValue",
    };
    static const Integer DECLARED_METHOD_NUMBER =
            sizeof(DECLARED_METHODS) / sizeof(DECLARED_METHODS[0]);

    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    ASSERT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IInteger") != 0) {
            continue;
        }
        found = true;

        Integer declaredNumber = 0;
        interfaces[i]->GetDeclaredMethodNumber(declaredNumber);
        EXPECT_GE(declaredNumber, DECLARED_METHOD_NUMBER);

        Array<IMetaMethod*> methods(declaredNumber);
        interfaces[i]->GetDeclaredMethods(methods);
        ASSERT_EQ(declaredNumber, methods.GetLength());

        Integer matched = 0;
        for (Integer m = 0; m < methods.GetLength(); m++) {
            String methodName;
            methods[m]->GetName(methodName);
            for (Integer d = 0; d < DECLARED_METHOD_NUMBER; d++) {
                if (strcmp(methodName.string(), DECLARED_METHODS[d]) == 0) {
                    matched++;
                    break;
                }
            }

            String signature;
            methods[m]->GetSignature(signature);
            EXPECT_TRUE(signature.string() != nullptr && signature.GetLength() > 0)
                    << "method without signature: " << methodName.string();
        }
        EXPECT_EQ(DECLARED_METHOD_NUMBER, matched);
    }
    EXPECT_TRUE(found);
}

/**
 * The metadata of the component must be able to describe the coclass
 * even for the objects a client can not create without an argument:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(IntegerTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CInteger", name.string());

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
        if (strcmp(interfaceName.string(), "IInteger") == 0) {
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
TEST(IntegerTest, TestEqualsAndHashCode)
{
    AutoPtr<IInteger> one = NewInteger((Integer)42);
    AutoPtr<IInteger> twin = NewInteger((Integer)42);
    AutoPtr<IInteger> other = NewInteger((Integer)43);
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
TEST(IntegerTest, TestToString)
{
    {
        AutoPtr<IInteger> box = NewInteger((Integer)42);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Integer)42;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Integer)42;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Integer)42;
        EXPECT_STREQ("42", str.string()) << "value: " << (Integer)42;
    }

    {
        AutoPtr<IInteger> box = NewInteger((Integer)-42);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Integer)-42;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Integer)-42;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Integer)-42;
        EXPECT_STREQ("-42", str.string()) << "value: " << (Integer)-42;
    }

    {
        AutoPtr<IInteger> box = NewInteger((Integer)0);
        ASSERT_NE(nullptr, box.Get()) << "value: " << (Integer)0;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << (Integer)0;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << (Integer)0;
        EXPECT_STREQ("0", str.string()) << "value: " << (Integer)0;
    }

    {
        AutoPtr<IInteger> box = NewInteger(IInteger::MIN_VALUE);
        ASSERT_NE(nullptr, box.Get()) << "value: " << IInteger::MIN_VALUE;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << IInteger::MIN_VALUE;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << IInteger::MIN_VALUE;
        EXPECT_STREQ("-2147483648", str.string()) << "value: " << IInteger::MIN_VALUE;
    }

    {
        AutoPtr<IInteger> box = NewInteger(IInteger::MAX_VALUE);
        ASSERT_NE(nullptr, box.Get()) << "value: " << IInteger::MAX_VALUE;
        AutoPtr<IObject> object = IObject::Probe(box.Get());
        ASSERT_NE(nullptr, object.Get()) << "value: " << IInteger::MAX_VALUE;
        String str;
        EXPECT_EQ(NOERROR, object->ToString(str)) << "value: " << IInteger::MAX_VALUE;
        EXPECT_STREQ("2147483647", str.string()) << "value: " << IInteger::MAX_VALUE;
    }

}
int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/*--------------------------------------------------------------------------
 * como::core::IntegerStatic::Class -- the static members of java.lang.Integer.
 *
 * What these prove is not that the methods compile, but that they can be
 * reached: an object serving the coclass has to hand over the Class
 * interface, and each answer has to be the one java.lang.Integer gives.
 *-------------------------------------------------------------------------*/
static AutoPtr<IntegerStatic::Class> GetIntegerClass()
{
    AutoPtr<IInteger> integer = NewInteger(0);
    EXPECT_NE(nullptr, integer.Get());
    return IntegerStatic::Class::Probe(integer.Get());
}

TEST(IntegerTest, TestClassIsServedByTheCoclass)
{
    /* Nothing below would be reachable unless the coclass really serves the
     * Class interface: its metadata has to name it and Probe has to route to
     * it. The shell the generator emits compiles whether this works or not. */
    ASSERT_NE(nullptr, GetIntegerClass().Get());
}

TEST(IntegerTest, TestParseInt)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer value = 0;
    EXPECT_EQ(NOERROR, cls->ParseInt(String("42"), value));
    EXPECT_EQ(42, value);

    EXPECT_EQ(NOERROR, cls->ParseInt(String("42"), 10, value));
    EXPECT_EQ(42, value);

    EXPECT_EQ(NOERROR, cls->ParseInt(String("ff"), 16, value));
    EXPECT_EQ(255, value);

    EXPECT_EQ(NOERROR, cls->ParseInt(String("Kona"), 27, value));
    EXPECT_EQ(411787, value);

    EXPECT_EQ(NOERROR, cls->ParseInt(String("-42"), value));
    EXPECT_EQ(-42, value);

    EXPECT_EQ(NOERROR, cls->ParseInt(String("+42"), value));
    EXPECT_EQ(42, value);

    /* A digit the radix does not have */
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ParseInt(String("42oh"), value));
    /* And radices nobody counts in: below MIN_RADIX and above MAX_RADIX */
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ParseInt(String("7"), 1, value));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ParseInt(String("7"), 37, value));

    /* One past MAX_VALUE, which java.lang.Integer refuses as well */
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ParseInt(String("2147483648"), value));
}

TEST(IntegerTest, TestToStringInRadix)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToString(42, str));
    EXPECT_STREQ("42", str.string());

    EXPECT_EQ(NOERROR, cls->ToString(-42, str));
    EXPECT_STREQ("-42", str.string());

    EXPECT_EQ(NOERROR, cls->ToString(0, str));
    EXPECT_STREQ("0", str.string());

    EXPECT_EQ(NOERROR, cls->ToString(255, 16, str));
    EXPECT_STREQ("ff", str.string());

    EXPECT_EQ(NOERROR, cls->ToString(42, 2, str));
    EXPECT_STREQ("101010", str.string());

    /* A radix nobody counts in is treated as ten, as java.lang.Integer does */
    EXPECT_EQ(NOERROR, cls->ToString(42, 1, str));
    EXPECT_STREQ("42", str.string());
}

TEST(IntegerTest, TestBitCount)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->BitCount(0, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->BitCount(1, result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, cls->BitCount((Integer)0xf0f0f0f0, result));
    EXPECT_EQ(16, result);

    /* Every bit of it, the sign bit included */
    EXPECT_EQ(NOERROR, cls->BitCount(-1, result));
    EXPECT_EQ(32, result);
}

TEST(IntegerTest, TestHighestOneBit)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->HighestOneBit(0, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->HighestOneBit(1, result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, cls->HighestOneBit(17, result));
    EXPECT_EQ(16, result);

    EXPECT_EQ(NOERROR, cls->HighestOneBit(-1, result));
    EXPECT_EQ((Integer)0x80000000, result);
}

TEST(IntegerTest, TestSignum)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->Signum(42, result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, cls->Signum(-42, result));
    EXPECT_EQ(-1, result);

    EXPECT_EQ(NOERROR, cls->Signum(0, result));
    EXPECT_EQ(0, result);
}


TEST(IntegerTest, TestLowestOneBit)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->LowestOneBit(0, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->LowestOneBit(12, result));
    EXPECT_EQ(4, result);

    /* Every bit set, so the lowest of them stands alone */
    EXPECT_EQ(NOERROR, cls->LowestOneBit(-1, result));
    EXPECT_EQ(1, result);
}

TEST(IntegerTest, TestNumberOfZeros)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->NumberOfLeadingZeros(0, result));
    EXPECT_EQ(32, result);

    EXPECT_EQ(NOERROR, cls->NumberOfLeadingZeros(1, result));
    EXPECT_EQ(31, result);

    EXPECT_EQ(NOERROR, cls->NumberOfLeadingZeros(-1, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->NumberOfTrailingZeros(0, result));
    EXPECT_EQ(32, result);

    EXPECT_EQ(NOERROR, cls->NumberOfTrailingZeros(8, result));
    EXPECT_EQ(3, result);

    EXPECT_EQ(NOERROR, cls->NumberOfTrailingZeros((Integer)0x100, result));
    EXPECT_EQ(8, result);
}

TEST(IntegerTest, TestReverse)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->Reverse(0, result));
    EXPECT_EQ(0, result);

    /* The bit that stood first stands last -- which reads back negative,
     * the sign bit being what it is */
    EXPECT_EQ(NOERROR, cls->Reverse(1, result));
    EXPECT_EQ((Integer)0x80000000, result);

    EXPECT_EQ(NOERROR, cls->Reverse(3, result));
    EXPECT_EQ((Integer)0xc0000000, result);

    EXPECT_EQ(NOERROR, cls->ReverseBytes((Integer)0x01020304, result));
    EXPECT_EQ((Integer)0x04030201, result);
}

TEST(IntegerTest, TestRotate)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->RotateLeft(1, 1, result));
    EXPECT_EQ(2, result);

    EXPECT_EQ(NOERROR, cls->RotateLeft(1, 31, result));
    EXPECT_EQ((Integer)0x80000000, result);

    EXPECT_EQ(NOERROR, cls->RotateRight(1, 1, result));
    EXPECT_EQ((Integer)0x80000000, result);

    EXPECT_EQ(NOERROR, cls->RotateRight(2, 1, result));
    EXPECT_EQ(1, result);

    /* Rolling by nothing leaves the number as it was: the distance is taken
     * modulo SIZE, and SIZE of nothing is nothing */
    EXPECT_EQ(NOERROR, cls->RotateLeft(42, 0, result));
    EXPECT_EQ(42, result);

    EXPECT_EQ(NOERROR, cls->RotateRight(42, 32, result));
    EXPECT_EQ(42, result);
}


TEST(IntegerTest, TestIntegerCompareMaxMinSum)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->Compare(1, 2, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, cls->Compare(2, 1, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, cls->Compare(2, 2, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, cls->Max(1, 2, result));
    EXPECT_EQ(2, result);
    EXPECT_EQ(NOERROR, cls->Min(1, 2, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, cls->Sum(1, 2, result));
    EXPECT_EQ(3, result);

    EXPECT_EQ(NOERROR, cls->HashCode(42, result));
    EXPECT_EQ(42, result);
}

TEST(IntegerTest, TestIntegerRadixWritings)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToBinaryString(-1, str));
    EXPECT_STREQ("11111111111111111111111111111111", str.string());

    EXPECT_EQ(NOERROR, cls->ToOctalString(-1, str));
    EXPECT_STREQ("37777777777", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString(-1, str));
    EXPECT_STREQ("ffffffff", str.string());

    EXPECT_EQ(NOERROR, cls->ToHexString(255, str));
    EXPECT_STREQ("ff", str.string());
}

TEST(IntegerTest, TestIntegerToUnsigned)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToUnsignedString(-1, str));
    EXPECT_STREQ("4294967295", str.string());

    EXPECT_EQ(NOERROR, cls->ToUnsignedString(-1, 16, str));
    EXPECT_STREQ("ffffffff", str.string());

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, cls->ToUnsignedString(-1, 1, str));

    Long wide = 0;
    EXPECT_EQ(NOERROR, cls->ToUnsignedLong(-1, wide));
    EXPECT_EQ(4294967295LL, wide);
}

TEST(IntegerTest, TestIntegerDecodeAndValueOf)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    AutoPtr<IInteger> object;
    ASSERT_EQ(NOERROR, cls->Decode(String("0x1f"), object));
    ASSERT_NE(nullptr, object.Get());
    Integer held = 0;
    EXPECT_EQ(NOERROR, object->GetValue(held));
    EXPECT_EQ(31, held);

    AutoPtr<IInteger> fromHash;
    ASSERT_EQ(NOERROR, cls->Decode(String("#1f"), fromHash));
    ASSERT_NE(nullptr, fromHash.Get());
    EXPECT_EQ(NOERROR, fromHash->GetValue(held));
    EXPECT_EQ(31, held);

    AutoPtr<IInteger> octal;
    ASSERT_EQ(NOERROR, cls->Decode(String("-010"), octal));
    ASSERT_NE(nullptr, octal.Get());
    EXPECT_EQ(NOERROR, octal->GetValue(held));
    EXPECT_EQ(-8, held);

    AutoPtr<IInteger> notANumber;
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                            cls->Decode(String("not a number"), notANumber));

    AutoPtr<IInteger> boxed;
    ASSERT_EQ(NOERROR, cls->ValueOf(42, boxed));
    ASSERT_NE(nullptr, boxed.Get());
    EXPECT_EQ(NOERROR, boxed->GetValue(held));
    EXPECT_EQ(42, held);

    AutoPtr<IInteger> boxedText;
    ASSERT_EQ(NOERROR, cls->ValueOf(String("42"), boxedText));
    ASSERT_NE(nullptr, boxedText.Get());
    EXPECT_EQ(NOERROR, boxedText->GetValue(held));
    EXPECT_EQ(42, held);
}

//--------------------------------------------------------------------------
// The instance side, against numbers a JDK answered: what a box of an int
// holds, narrowed and widened, written out, hashed, and set against a box
// of another kind. (harmony's IntegerTest: test_byteValue, test_shortValue,
// test_intValue, test_longValue, test_floatValue, test_doubleValue,
// test_toString, test_hashCode, test_equalsLjava_lang_Object and
// test_compareTo.) The numbers are printed by
// /home/xilong/hd8t/tmp/jprobe/St14.java on this machine: a Float and a
// Double are given as the bits they are made of, because that is the only
// way to say one of them exactly.
//--------------------------------------------------------------------------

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
TEST(IntegerTest, EveryConversionOfEveryValue)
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
        { (-2147483647 - 1), 0, 0, (-2147483647 - 1), -2147483648LL, (Integer)0xcf000000u, (Long)0xc1e0000000000000ull, "-2147483648" },
        { -65536LL, 0, 0, -65536, -65536LL, (Integer)0xc7800000u, (Long)0xc0f0000000000000ull, "-65536" },
        { -1LL, -1, -1, -1, -1LL, (Integer)0xbf800000u, (Long)0xbff0000000000000ull, "-1" },
        { 0LL, 0, 0, 0, 0LL, (Integer)0x00000000u, (Long)0x0000000000000000ull, "0" },
        { 1LL, 1, 1, 1, 1LL, (Integer)0x3f800000u, (Long)0x3ff0000000000000ull, "1" },
        { 42LL, 42, 42, 42, 42LL, (Integer)0x42280000u, (Long)0x4045000000000000ull, "42" },
        { 127LL, 127, 127, 127, 127LL, (Integer)0x42fe0000u, (Long)0x405fc00000000000ull, "127" },
        { 128LL, -128, 128, 128, 128LL, (Integer)0x43000000u, (Long)0x4060000000000000ull, "128" },
        { 65535LL, -1, -1, 65535, 65535LL, (Integer)0x477fff00u, (Long)0x40efffe000000000ull, "65535" },
        { 305419896LL, 120, 22136, 305419896, 305419896LL, (Integer)0x4d91a2b4u, (Long)0x41b2345678000000ull, "305419896" },
        { 2147483647LL, -1, -1, 2147483647, 2147483647LL, (Integer)0x4f000000u, (Long)0x41dfffffffc00000ull, "2147483647" }
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IInteger> box = NewInteger((Integer)CASES[i].mValue);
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
 * which for a boxed int is the number itself, and for a boxed Long is the
 * high half of it folded into the low one - so that a Long(-1) answers 0
 * and a Long that is 1 shifted 32 places answers 1.
 */
TEST(IntegerTest, TheHashItAnswersIsTheOneJavaAnswers)
{
    struct Case {
        Long mValue;
        Long mHash;
    };
    static const Case CASES[] = {
        { (-2147483647 - 1), -2147483648LL },
        { -65536LL, -65536LL },
        { -1LL, -1LL },
        { 0LL, 0LL },
        { 1LL, 1LL },
        { 42LL, 42LL },
        { 128LL, 128LL },
        { 65535LL, 65535LL },
        { 2147483647LL, 2147483647LL }
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IInteger> box = NewInteger((Integer)CASES[i].mValue);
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
TEST(IntegerTest, ABoxOfAnotherKindIsNotTheSameBox)
{
    AutoPtr<ILong> aLong = NewLongOther(1LL);
    AutoPtr<IShort> aShort = NewShortOther((Short)1);
    AutoPtr<IByte> aByte = NewByteOther((Byte)1);
    AutoPtr<IBoolean> yes = NewBooleanOther(true);

    AutoPtr<IInteger> box = NewInteger((Integer)1);
    ASSERT_NE(nullptr, box.Get());

    AutoPtr<IObject> object = IObject::Probe(box.Get());
    ASSERT_NE(nullptr, object.Get());

    AutoPtr<IInteger> twin = NewInteger((Integer)1);
    ASSERT_NE(nullptr, twin.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, object->Equals(twin.Get(), same));
    EXPECT_TRUE(same) << "a box of its own kind holding the same number";

    EXPECT_EQ(NOERROR, object->Equals(aLong.Get(), same));
    EXPECT_FALSE(same) << "aLong";
    EXPECT_EQ(NOERROR, object->Equals(aShort.Get(), same));
    EXPECT_FALSE(same) << "aShort";
    EXPECT_EQ(NOERROR, object->Equals(aByte.Get(), same));
    EXPECT_FALSE(same) << "aByte";
    EXPECT_EQ(NOERROR, object->Equals(yes.Get(), same));
    EXPECT_FALSE(same) << "yes";

    Integer result = 0;
    EXPECT_EQ(NOERROR, box->CompareTo(aLong.Get(), result));
    EXPECT_EQ(-1, result) << "aLong";
    EXPECT_EQ(NOERROR, box->CompareTo(aShort.Get(), result));
    EXPECT_EQ(-1, result) << "aShort";
    EXPECT_EQ(NOERROR, box->CompareTo(aByte.Get(), result));
    EXPECT_EQ(-1, result) << "aByte";
    EXPECT_EQ(NOERROR, box->CompareTo(yes.Get(), result));
    EXPECT_EQ(-1, result) << "yes";
}


/**
 * The read-as-unsigned helpers java.lang.Integer grew in Java 8, asked in one
 * run against the answers of /home/xilong/hd8t/tmp/jprobe/U67.java:
 * compareUnsigned, divideUnsigned, remainderUnsigned and the two
 * parseUnsignedInt forms. A divisor of nothing has no answer in this library
 * (java raises ArithmeticException, which it has no code for), so what is
 * asked of it is that the call is refused and says which way.
 */
TEST(IntegerTest, WhatTheUnsignedHelpersAnswerAsJavaDoes)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    std::vector<std::string> got;
    Integer v = 0;
    ECode ec = NOERROR;
    auto say = [&got](const char* tag, ECode code, Integer value) {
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

    ec = cls->CompareUnsigned(-1, 1, v);
    say("i-compare(-1,1)", ec, v);
    ec = cls->CompareUnsigned(1, -1, v);
    say("i-compare(1,-1)", ec, v);
    ec = cls->CompareUnsigned(0, 0, v);
    say("i-compare(0,0)", ec, v);
    ec = cls->CompareUnsigned(IInteger::MIN_VALUE, IInteger::MAX_VALUE, v);
    say("i-compare(MIN,MAX)", ec, v);
    ec = cls->CompareUnsigned(-2, -1, v);
    say("i-compare(-2,-1)", ec, v);
    ec = cls->DivideUnsigned(-1, 2, v);
    say("i-divide(-1,2)", ec, v);
    ec = cls->DivideUnsigned(-1, -1, v);
    say("i-divide(-1,-1)", ec, v);
    ec = cls->DivideUnsigned(100, 7, v);
    say("i-divide(100,7)", ec, v);
    ec = cls->DivideUnsigned(IInteger::MIN_VALUE, 2, v);
    say("i-divide(MIN,2)", ec, v);
    ec = cls->DivideUnsigned(1, 0, v);
    say("i-divide(1,0)", ec, v);
    ec = cls->RemainderUnsigned(-1, 2, v);
    say("i-remainder(-1,2)", ec, v);
    ec = cls->RemainderUnsigned(100, 7, v);
    say("i-remainder(100,7)", ec, v);
    ec = cls->RemainderUnsigned(-1, -1, v);
    say("i-remainder(-1,-1)", ec, v);
    ec = cls->RemainderUnsigned(1, 0, v);
    say("i-remainder(1,0)", ec, v);
    ec = cls->ParseUnsignedInt(String("4294967295"), v);
    say("i-parse(4294967295)", ec, v);
    ec = cls->ParseUnsignedInt(String("0"), v);
    say("i-parse(0)", ec, v);
    ec = cls->ParseUnsignedInt(String("2147483648"), v);
    say("i-parse(2147483648)", ec, v);
    ec = cls->ParseUnsignedInt(String("+7"), v);
    say("i-parse(+7)", ec, v);
    ec = cls->ParseUnsignedInt(String("-1"), v);
    say("i-parse(-1)", ec, v);
    ec = cls->ParseUnsignedInt(String("4294967296"), v);
    say("i-parse(4294967296)", ec, v);
    ec = cls->ParseUnsignedInt(String("0x10"), v);
    say("i-parse(0x10)", ec, v);
    ec = cls->ParseUnsignedInt(String(""), v);
    say("i-parse(empty)", ec, v);
    ec = cls->ParseUnsignedInt(String("ff"), 16, v);
    say("i-parse(ff,16)", ec, v);
    ec = cls->ParseUnsignedInt(String("FFFFFFFF"), 16, v);
    say("i-parse(FFFFFFFF,16)", ec, v);
    ec = cls->ParseUnsignedInt(String("z"), 36, v);
    say("i-parse(z,36)", ec, v);
    ec = cls->ParseUnsignedInt(String("7"), 1, v);
    say("i-parse(7,1)", ec, v);
    ec = cls->ParseUnsignedInt(String("7"), 37, v);
    say("i-parse(7,37)", ec, v);
    ec = cls->ParseUnsignedInt(String(" 7"), v);
    say("i-parse( 7)", ec, v);

    static const char* JDK[] = {
        "i-compare(-1,1)="                       "1",
        "i-compare(1,-1)="                       "-1",
        "i-compare(0,0)="                        "0",
        "i-compare(MIN,MAX)="                    "1",
        "i-compare(-2,-1)="                      "-1",
        "i-divide(-1,2)="                        "2147483647",
        "i-divide(-1,-1)="                       "1",
        "i-divide(100,7)="                       "14",
        "i-divide(MIN,2)="                       "1073741824",
        "i-divide(1,0)="                         "!ArithmeticException",
        "i-remainder(-1,2)="                     "1",
        "i-remainder(100,7)="                    "2",
        "i-remainder(-1,-1)="                    "0",
        "i-remainder(1,0)="                      "!ArithmeticException",
        "i-parse(4294967295)="                   "-1",
        "i-parse(0)="                            "0",
        "i-parse(2147483648)="                   "-2147483648",
        "i-parse(+7)="                           "7",
        "i-parse(-1)="                           "!NumberFormatException",
        "i-parse(4294967296)="                   "!NumberFormatException",
        "i-parse(0x10)="                         "!NumberFormatException",
        "i-parse(empty)="                        "!NumberFormatException",
        "i-parse(ff,16)="                        "255",
        "i-parse(FFFFFFFF,16)="                  "-1",
        "i-parse(z,36)="                         "35",
        "i-parse(7,1)="                          "!NumberFormatException",
        "i-parse(7,37)="                         "!NumberFormatException",
        "i-parse( 7)="                           "!NumberFormatException",
    };
    ASSERT_EQ(sizeof(JDK) / sizeof(JDK[0]), got.size())
            << "fewer answers came back than java was asked for";
    for (size_t i = 0; i < got.size(); i++) {
        EXPECT_EQ(std::string(JDK[i]), got[i]) << "line " << i + 1;
    }
}

/**
 * What is read of the system properties, against the answers of
 * /home/xilong/hd8t/tmp/jprobe/G67.java: a property written the way a Java
 * source writes a number is read with Decode (so "0x10" is sixteen and "010"
 * is eight), one that is not there and one that is not such a number answer
 * nothing at all, and so does a null name; the form that is given a default
 * answers it when nothing was read.
 */
TEST(IntegerTest, WhatIsReadOfTheSystemPropertiesAsJavaDoes)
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

    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    std::vector<std::string> got;
    auto say = [&got](const char* tag, ECode code, const AutoPtr<IInteger>& value) {
        if (NOERROR != code) {
            got.push_back(std::string(tag) + "=!ECode " + std::to_string(code));
        }
        else if (nullptr == value.Get()) {
            got.push_back(std::string(tag) + "=~");
        }
        else {
            Integer number = -1;
            EXPECT_EQ(NOERROR, value->IntegerValue(number));
            got.push_back(std::string(tag) + "=" + std::to_string(number));
        }
    };

    AutoPtr<IInteger> read;
    say("plain", cls->GetInteger(String("t67.plain"), read), read);
    say("hex", cls->GetInteger(String("t67.hex"), read), read);
    say("oct", cls->GetInteger(String("t67.oct"), read), read);
    say("hash", cls->GetInteger(String("t67.hash"), read), read);
    say("plus", cls->GetInteger(String("t67.plus"), read), read);
    say("minus", cls->GetInteger(String("t67.minus"), read), read);
    say("bad", cls->GetInteger(String("t67.bad"), read), read);
    say("space", cls->GetInteger(String("t67.space"), read), read);
    say("empty", cls->GetInteger(String("t67.empty"), read), read);
    say("big", cls->GetInteger(String("t67.big"), read), read);
    say("absent", cls->GetInteger(String("t67.nothere"), read), read);
    say("null-name", cls->GetInteger(String(), read), read);

    say("plain-default", cls->GetInteger(String("t67.plain"), 5, read), read);
    say("absent-default", cls->GetInteger(String("t67.nothere"), 5, read), read);
    say("bad-default", cls->GetInteger(String("t67.bad"), 5, read), read);
    say("hex-default", cls->GetInteger(String("t67.hex"), 5, read), read);

    static const char* JDK[] = {
        "plain=42",
        "hex=16",
        "oct=8",
        "hash=17",
        "plus=7",
        "minus=-7",
        "bad=~",
        "space=~",
        "empty=~",
        "big=~",
        "absent=~",
        "null-name=~",
        "plain-default=42",
        "absent-default=5",
        "bad-default=5",
        "hex-default=16",
    };
    ASSERT_EQ(sizeof(JDK) / sizeof(JDK[0]), got.size());
    for (size_t i = 0; i < got.size(); i++) {
        EXPECT_EQ(std::string(JDK[i]), got[i]) << "line " << i + 1;
    }
}

/*--------------------------------------------------------------------------
 * What java answers of an int, of its box, and of a text read as one.
 *
 * Every answer here is one java decides: the writings in four bases, the
 * unsigned readings of the same bits, the bit tricks, the narrowings of the
 * box, and what a text does when it is read in a base. The values are the ends
 * of the int kind and the shapes a bit trick is easiest to get wrong on.
 *------------------------------------------------------------------------*/

/** One value and what java answers of it. */
struct AnsweredOfAnInt {
    const char* figures;
    const char* answers;
};

/** One text, the base it is read in, and what java answers. */
struct AnsweredOfAText {
    const char* spec;
    const char* answers;
};

/** The figures of a word, as java writes them. */
static String HexOfAWord100(
    /* [in] */ Integer word)
{
    return String::Format("%x", (unsigned int)word);
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal100(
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
static String AskOfOneInt(
    /* [in] */ Integer value)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    AutoPtr<IInteger> box;
    if (FAILED(CInteger::New(value, IID_IInteger, (IInterface**)&box))) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    String said;
    Integer number = 0;
    Long wide = 0;
    Byte small = 0;
    Short shorter = 0;
    Float single = 0.0f;
    Double wide2 = 0.0;

    ec = cls->ToString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal100(ec));
    ec = cls->ToBinaryString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal100(ec));
    ec = cls->ToOctalString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal100(ec));
    ec = cls->ToHexString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal100(ec));

    ec = cls->ToUnsignedString(value, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal100(ec));
    ec = cls->ToUnsignedString(value, 16, said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal100(ec));
    ec = cls->ToUnsignedLong(value, wide);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", wide)
            : NameOfTheRefusal100(ec));

    ec = cls->BitCount(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->HighestOneBit(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->LowestOneBit(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->NumberOfLeadingZeros(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->NumberOfTrailingZeros(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->Signum(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->Reverse(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->ReverseBytes(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->RotateLeft(value, 4, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->RotateRight(value, 4, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->Compare(value, 0, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = cls->HashCode(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));

    ec = box->ByteValue(small);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)small)
            : NameOfTheRefusal100(ec));
    ec = box->ShortValue(shorter);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)shorter)
            : NameOfTheRefusal100(ec));
    ec = box->IntegerValue(number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal100(ec));
    ec = box->LongValue(wide);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", wide)
            : NameOfTheRefusal100(ec));
    AutoPtr<IObject> face = IObject::Probe(box.Get());
    ec = face->GetHashCode(wide);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", wide)
            : NameOfTheRefusal100(ec));

    ec = box->FloatValue(single);
    answers.push_back(SUCCEEDED(ec)
            ? String::Format("%x", (unsigned int)Math::FloatToRawIntegerBits(single))
            : NameOfTheRefusal100(ec));
    ec = box->DoubleValue(wide2);
    answers.push_back(SUCCEEDED(ec)
            ? String::Format("%llx", (unsigned long long)Math::DoubleToRawLongBits(wide2))
            : NameOfTheRefusal100(ec));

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
static String AskOfOneText(
    /* [in] */ const String& spec)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    Integer bar = spec.IndexOf("|");
    String text = spec.Substring(0, bar);
    Integer radix = (Integer)strtol(
            spec.Substring(bar + 1, spec.GetLength()).string(), nullptr, 10);

    std::vector<String> answers;
    Integer value = 0;
    ECode ec = cls->ParseInt(text, value);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", value)
            : NameOfTheRefusal100(ec));

    value = 0;
    ec = cls->ParseInt(text, radix, value);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", value)
            : NameOfTheRefusal100(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfAnInt ANSWERED_OF_EACH_INT[] = {
    { "0", "0|0|0|0|0|0|0|0|0|0|32|32|0|0|0|0|0|0|0|0|0|0|0|0|0|0" },
    { "1", "1|1|1|1|1|1|1|1|1|1|31|0|1|-2147483648|16777216|16|268435456|1|1|1|1|1|1|1|3f800000|3ff0000000000000" },
    { "ffffffff", "-1|11111111111111111111111111111111|37777777777|ffffffff|4294967295|ffffffff|4294967295|32|-2147483648|1|0|0|-1|-1|-1|-1|-1|-1|-1|-1|-1|-1|-1|-1|bf800000|bff0000000000000" },
    { "2", "2|10|2|2|2|2|2|1|2|2|30|1|1|1073741824|33554432|32|536870912|1|2|2|2|2|2|2|40000000|4000000000000000" },
    { "fffffffe", "-2|11111111111111111111111111111110|37777777776|fffffffe|4294967294|fffffffe|4294967294|31|-2147483648|2|0|1|-1|2147483647|-16777217|-17|-268435457|-1|-2|-2|-2|-2|-2|-2|c0000000|c000000000000000" },
    { "7fffffff", "2147483647|1111111111111111111111111111111|17777777777|7fffffff|2147483647|7fffffff|2147483647|31|1073741824|1|1|0|1|-2|-129|-9|-134217729|1|2147483647|-1|-1|2147483647|2147483647|2147483647|4f000000|41dfffffffc00000" },
    { "80000000", "-2147483648|10000000000000000000000000000000|20000000000|80000000|2147483648|80000000|2147483648|1|-2147483648|-2147483648|0|31|-1|1|128|8|134217728|-1|-2147483648|0|0|-2147483648|-2147483648|-2147483648|cf000000|c1e0000000000000" },
    { "7f", "127|1111111|177|7f|127|7f|127|7|64|1|25|0|1|-33554432|2130706432|2032|-268435449|1|127|127|127|127|127|127|42fe0000|405fc00000000000" },
    { "80", "128|10000000|200|80|128|80|128|1|128|128|24|7|1|16777216|-2147483648|2048|8|1|128|-128|128|128|128|128|43000000|4060000000000000" },
    { "ff", "255|11111111|377|ff|255|ff|255|8|128|1|24|0|1|-16777216|-16777216|4080|-268435441|1|255|-1|255|255|255|255|437f0000|406fe00000000000" },
    { "ffff", "65535|1111111111111111|177777|ffff|65535|ffff|65535|16|32768|1|16|0|1|-65536|-65536|1048560|-268431361|1|65535|-1|-1|65535|65535|65535|477fff00|40efffe000000000" },
    { "10000", "65536|10000000000000000|200000|10000|65536|10000|65536|1|65536|65536|15|16|1|32768|256|1048576|4096|1|65536|0|0|65536|65536|65536|47800000|40f0000000000000" },
    { "55555555", "1431655765|1010101010101010101010101010101|12525252525|55555555|1431655765|55555555|1431655765|16|1073741824|1|1|0|1|-1431655766|1431655765|1431655765|1431655765|1|1431655765|85|21845|1431655765|1431655765|1431655765|4eaaaaab|41d5555555400000" },
    { "aaaaaaaa", "-1431655766|10101010101010101010101010101010|25252525252|aaaaaaaa|2863311530|aaaaaaaa|2863311530|16|-2147483648|2|0|1|-1|1431655765|-1431655766|-1431655766|-1431655766|-1|-1431655766|-86|-21846|-1431655766|-1431655766|-1431655766|ceaaaaab|c1d5555555800000" },
    { "f0f0f0f", "252645135|1111000011110000111100001111|1703607417|f0f0f0f|252645135|f0f0f0f|252645135|16|134217728|1|4|0|1|-252645136|252645135|-252645136|-252645136|1|252645135|15|3855|252645135|252645135|252645135|4d70f0f1|41ae1e1e1e000000" },
    { "ff00ff", "16711935|111111110000000011111111|77600377|ff00ff|16711935|ff00ff|16711935|16|8388608|1|8|0|1|-16711936|-16711936|267390960|-267390961|1|16711935|-1|255|16711935|16711935|16711935|4b7f00ff|416fe01fe0000000" },
    { "12345678", "305419896|10010001101000101011001111000|2215053170|12345678|305419896|12345678|305419896|13|268435456|8|3|3|1|510274632|2018915346|591751041|-2128394905|1|305419896|120|22136|305419896|305419896|305419896|4d91a2b4|41b2345678000000" },
    { "a", "10|1010|12|a|10|a|10|2|8|2|28|1|1|1342177280|167772160|160|-1610612736|1|10|10|10|10|10|10|41200000|4024000000000000" },
    { "64", "100|1100100|144|64|100|64|100|3|64|4|25|2|1|637534208|1677721600|1600|1073741830|1|100|100|100|100|100|100|42c80000|4059000000000000" },
    { "40000000", "1073741824|1000000000000000000000000000000|10000000000|40000000|1073741824|40000000|1073741824|1|1073741824|1073741824|1|30|1|2|64|4|67108864|1|1073741824|0|0|1073741824|1073741824|1073741824|4e800000|41d0000000000000" },
    { "fffe", "65534|1111111111111110|177776|fffe|65534|fffe|65534|15|32768|2|16|1|1|2147418112|-16842752|1048544|-536866817|1|65534|-2|-2|65534|65534|65534|477ffe00|40efffc000000000" },
    { "7ffffff0", "2147483632|1111111111111111111111111110000|17777777760|7ffffff0|2147483632|7ffffff0|2147483632|27|1073741824|16|1|4|1|268435454|-251658369|-249|134217727|1|2147483632|-16|-16|2147483632|2147483632|2147483632|4f000000|41dffffffc000000" },
    { "ffffff80", "-128|11111111111111111111111110000000|37777777600|ffffff80|4294967168|ffffff80|4294967168|25|-2147483648|128|0|7|-1|33554431|-2130706433|-2033|268435448|-1|-128|-128|-128|-128|-128|-128|c3000000|c060000000000000" },
    { "80000001", "-2147483647|10000000000000000000000000000001|20000000001|80000001|2147483649|80000001|2147483649|2|-2147483648|1|0|0|-1|-2147483647|16777344|24|402653184|-1|-2147483647|1|1|-2147483647|-2147483647|-2147483647|cf000000|c1dfffffffc00000" },
};

static const AnsweredOfAText ANSWERED_OF_EACH_TEXT[] = {
    { "0|10", "0|0" },
    { "+0|10", "0|0" },
    { "-0|10", "0|0" },
    { "1|10", "1|1" },
    { "-1|10", "-1|-1" },
    { "2147483647|10", "2147483647|2147483647" },
    { "-2147483648|10", "-2147483648|-2147483648" },
    { "2147483648|10", "!NumberFormatException|!NumberFormatException" },
    { "-2147483649|10", "!NumberFormatException|!NumberFormatException" },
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
    { "7fffffff|16", "!NumberFormatException|2147483647" },
    { "-80000000|16", "-80000000|-2147483648" },
    { "zzzzzz|36", "!NumberFormatException|!NumberFormatException" },
    { "1|1", "1|!NumberFormatException" },
    { "1|0", "1|!NumberFormatException" },
    { "1|37", "1|!NumberFormatException" },
    { "1|36", "1|1" },
    { "+2147483647|10", "2147483647|2147483647" },
    { "--1|10", "!NumberFormatException|!NumberFormatException" },
    { "0x10|10", "!NumberFormatException|!NumberFormatException" },
    { "0x10|16", "!NumberFormatException|!NumberFormatException" },
};

#define HOW_MANY_ANSWERED_OF_AN_INT \
    ((Integer)(sizeof(ANSWERED_OF_EACH_INT) / sizeof(ANSWERED_OF_EACH_INT[0])))

#define HOW_MANY_ANSWERED_OF_A_TEXT \
    ((Integer)(sizeof(ANSWERED_OF_EACH_TEXT) / sizeof(ANSWERED_OF_EACH_TEXT[0])))

TEST(IntegerTest, WhatJavaAnswersOfEachIntAndOfEachText)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_AN_INT;  i++) {
        const AnsweredOfAnInt& row = ANSWERED_OF_EACH_INT[i];
        Integer value = (Integer)strtol(row.figures, nullptr, 16);
        String got = AskOfOneInt(value);
        EXPECT_STREQ(row.answers, got.string()) << "the value: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_TEXT;  i++) {
        const AnsweredOfAText& row = ANSWERED_OF_EACH_TEXT[i];
        String got = AskOfOneText(String(row.spec));
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.spec;
    }
}


//-------------------------------------------------------------------------
// What java answers of a text whose figures are not the ascii ones.
//
// A figure is a figure whichever block of the standard it comes from: java
// reads a text by asking, character by character, what figure that character
// stands for in the radix at hand, and the answer does not care whether the
// character was written in the latin block or the fullwidth one. What it does
// care about is the difference between "a character with a numeric value" and
// "a character that is a digit in this radix": the superscript two has a value
// and is still not a digit.
//-------------------------------------------------------------------------

/** One text and what java answered of it at three radixes. */
struct AnsweredOfATextInOtherDigits {
    const char* figures;
    const char* answers;
};

/** The characters a row names, written as their figures split by commas. */
static String TextOfTheRow129(
    /* [in] */ const String& text)
{
    Array<Char> chars(16);
    Integer count = 0;
    Integer at = 0;
    while ((at < text.GetLength()) && (count < chars.GetLength())) {
        Integer comma = text.IndexOf(",", at);
        if (comma < 0) {
            comma = text.GetLength();
        }
        chars[count++] = (Char)strtol(text.Substring(at, comma).string(),
                nullptr, 16);
        at = comma + 1;
    }
    return String(chars, 0, count);
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal129(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    return String::Format("!ECode 0x%x", ec);
}

static const AnsweredOfATextInOtherDigits JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS[] = {
    { "ff11,ff12,ff13", "123|291|1371" },
    { "0661,0662,0663", "123|291|1371" },
    { "0967,0968,0969", "123|291|1371" },
    { "06f1,06f2,06f3", "123|291|1371" },
    { "ff11", "1|1|1" },
    { "00b2", "!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "ff0b,ff11", "!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "ff11,20,ff12", "!NumberFormatException|!NumberFormatException|!NumberFormatException" },
    { "ff11,ff12", "12|18|38" },
    { "0031,0662", "12|18|38" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS) / \
               sizeof(JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS[0])))

TEST(IntegerTest, WhatJavaAnswersOfEachTextWrittenInOtherDigits)
{
    const Integer radixes[] = {10, 16, 36};

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS;  i++) {
        const AnsweredOfATextInOtherDigits& row =
                JAVA_ANSWERED_OF_A_TEXT_IN_OTHER_DIGITS[i];
        AutoPtr<IntegerStatic::Class> cls = IntegerStatic::Class::Probe(NewInteger(0));
        String text = TextOfTheRow129(String(row.figures));

        String got = String("");
        for (Integer k = 0;  k < 3;  k++) {
            Integer value = 0;
            ECode ec = cls->ParseInt(text, radixes[k], value);
            if (k > 0) {
                got += String("|");
            }
            got += SUCCEEDED(ec) ? String::Format("%d", value)
                    : NameOfTheRefusal129(ec);
        }
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.figures;
    }
}


//-------------------------------------------------------------------------
// What java answers of a text read by decode.
//
// decode is not parseInt with something added: it reads the prefixes parseInt
// refuses, and it reads a leading nought as the sign of an octal number, so
// "010" is eight and "0x10" is sixteen while "10" is ten. Three ways of
// writing a base and one way of writing a sign, and a text has to have the
// sign on the outside of the base to be taken at all.
//-------------------------------------------------------------------------

/** One text and what java answered of it. */
struct AnsweredOfADecodedText {
    const char* text;
    const char* answers;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal130(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    return String::Format("!ECode 0x%x", ec);
}

static const AnsweredOfADecodedText JAVA_ANSWERED_OF_A_DECODED_TEXT[] = {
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
    { "0x80000000", "!NumberFormatException" },
    { "077777777777", "!NumberFormatException" },
    { "0xffffffff", "!NumberFormatException" },
    { "0x7fff", "32767" },
    { "0x8000", "32768" },
    { "0177777", "65535" },
    { "0x7f", "127" },
    { "0x80", "128" },
    { "0377", "255" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_TEXT \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_DECODED_TEXT) / \
               sizeof(JAVA_ANSWERED_OF_A_DECODED_TEXT[0])))

TEST(IntegerTest, WhatJavaAnswersOfEachTextReadByDecode)
{
    AutoPtr<IntegerStatic::Class> cls = IntegerStatic::Class::Probe(NewInteger(0));

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_DECODED_TEXT;  i++) {
        const AnsweredOfADecodedText& row = JAVA_ANSWERED_OF_A_DECODED_TEXT[i];
        AutoPtr<IInteger> value;
        ECode ec = cls->Decode(String(row.text), value);
        String got;
        if (FAILED(ec) || (value == nullptr)) {
            got = NameOfTheRefusal130(ec);
        }
        else {
            Integer narrow = 0;
            value->IntegerValue(narrow);
            got = String::Format("%d", narrow);
        }
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.text;
    }
}


//-------------------------------------------------------------------------
// What java answers of a text read by valueOf, beside what decode answers of
// the same text.
//
// valueOf reads a decimal text and nothing else: "010" is ten, not eight, and
// "0x10" is refused. decode reads the same texts by its own rules, so the two
// disagree on exactly the two texts that carry a base.
//-------------------------------------------------------------------------

/** One text and what java answered of it. */
struct AnsweredOfAValueOfText {
    const char* text;
    const char* answers;
};

static const AnsweredOfAValueOfText JAVA_ANSWERED_OF_A_VALUE_OF_TEXT[] = {
    { "10", "10" },
    { "-10", "-10" },
    { "0x10", "!NumberFormatException" },
    { "010", "10" },
    { " 10", "!NumberFormatException" },
    { "10 ", "!NumberFormatException" },
    { "", "!NumberFormatException" },
    { "abc", "!NumberFormatException" },
    { "+10", "10" },
    { "2147483648", "!NumberFormatException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_VALUE_OF_TEXT \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_VALUE_OF_TEXT) / \
               sizeof(JAVA_ANSWERED_OF_A_VALUE_OF_TEXT[0])))

TEST(IntegerTest, WhatJavaAnswersOfEachTextReadByValueOf)
{
    AutoPtr<IntegerStatic::Class> cls = NewInteger(0);

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_VALUE_OF_TEXT;  i++) {
        const AnsweredOfAValueOfText& row = JAVA_ANSWERED_OF_A_VALUE_OF_TEXT[i];
        AutoPtr<IInteger> value;
        ECode ec = cls->ValueOf(String(row.text), value);
        String got;
        if (FAILED(ec) || (value == nullptr)) {
            got = String("!NumberFormatException");
        }
        else {
            Integer narrow = 0;
            value->IntegerValue(narrow);
            got = String::Format("%d", narrow);
        }
        EXPECT_STREQ(row.answers, got.string()) << "the text: " << row.text;
    }
}


/**
 * What java writes and reads of numbers in a base, taken from a JDK run: a
 * base that is not one of the thirty-five java has is no base at all and ten
 * is written instead, a negative number is written with a sign in front of its
 * digits, the smallest number of the type has no positive one to be mistaken
 * for, and what is read must be digits of the base alone - a leading `0x` is
 * not read even when the base is sixteen.
 */
TEST(IntegerTest, WhatJavaAnswersOfNumbersInABase)
{
    AutoPtr<IntegerStatic::Class> cls = GetIntegerClass();
    ASSERT_NE(nullptr, cls.Get());

    struct {
        Integer value;
        Integer radix;
        const char* written;
    }
    WRITTEN[] = {
        { 255, 16, "ff" },
        { 255, 36, "73" },
        { IInteger::MIN_VALUE, 16, "-80000000" },
        { 0, 2, "0" },
        { -1, 2, "-1" },
        { 10, 1, "10" },
        { 10, 37, "10" },
        { -255, 16, "-ff" }
    };

    for (Integer i = 0; i < (Integer)(sizeof(WRITTEN) / sizeof(WRITTEN[0])); i++) {
        String written;
        ASSERT_EQ(NOERROR, cls->ToString(WRITTEN[i].value, WRITTEN[i].radix, written))
                << WRITTEN[i].value << " in " << WRITTEN[i].radix;
        EXPECT_STREQ(WRITTEN[i].written, written.string())
                << WRITTEN[i].value << " in " << WRITTEN[i].radix;
    }

    // The three bases that have a name of their own.
    String written;
    ASSERT_EQ(NOERROR, cls->ToHexString(-1, written));
    EXPECT_STREQ("ffffffff", written.string());
    ASSERT_EQ(NOERROR, cls->ToOctalString(8, written));
    EXPECT_STREQ("10", written.string());
    ASSERT_EQ(NOERROR, cls->ToBinaryString(5, written));
    EXPECT_STREQ("101", written.string());

    // What is read has to be digits of the base and nothing else.
    struct {
        const char* text;
        Integer radix;
        Boolean read;
        Integer value;
    }
    READ[] = {
        { "+5", 10, true, 5 },
        { "-0", 10, true, 0 },
        { "7fffffff", 16, true, IInteger::MAX_VALUE },
        { "-80000000", 16, true, IInteger::MIN_VALUE },
        { "2147483648", 10, false, 0 },
        { "0x10", 16, false, 0 },
        { "-0x10", 16, false, 0 },
        { "5", 1, false, 0 },
        { "0x10", 10, false, 0 },
        { "", 10, false, 0 },
        { String(), 10, false, 0 }
    };

    for (Integer i = 0; i < (Integer)(sizeof(READ) / sizeof(READ[0])); i++) {
        Integer value = -1;
        ECode ec = cls->ParseInt(String(READ[i].text), READ[i].radix, value);
        if (READ[i].read) {
            EXPECT_EQ(NOERROR, ec) << READ[i].text;
            EXPECT_EQ(READ[i].value, value) << READ[i].text;
        }
        else {
            EXPECT_EQ(como::core::E_NUMBER_FORMAT_EXCEPTION, ec) << READ[i].text;
        }
    }
}

