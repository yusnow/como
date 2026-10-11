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
#include "como.core.ShortStatic.Class.h"
#include "como.core.IComparable.h"
#include "como.core.IShort.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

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

    EXPECT_EQ(NOERROR, large->CompareTo(nullptr, result));
    EXPECT_EQ(-1, result);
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
    EXPECT_EQ(NOERROR, object->GetHashCode(twinHash));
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
