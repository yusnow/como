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

#include "como.core.CString.h"
#include "como.core.CStringBuilder.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuilder.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <limits>
#include <string.h>

using namespace como;
using namespace como::core;

static AutoPtr<IStringBuilder> NewStringBuilder()
{
    AutoPtr<IStringBuilder> sb;
    ECode ec = CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb);
    EXPECT_EQ(NOERROR, ec);
    return sb;
}

/** The text a string builder holds. */
static String TextOf(
    /* [in] */ IStringBuilder* sb)
{
    String str;
    EXPECT_EQ(NOERROR, sb->ToString(str));
    return str;
}

static Integer LengthOf(
    /* [in] */ IStringBuilder* sb)
{
    Integer length = -1;
    EXPECT_EQ(NOERROR, sb->GetLength(length));
    return length;
}

/**
 * CStringBuilder is created through the factory the code generator
 * emits for the coclass, and it starts out empty.
 */
TEST(StringBuilderTest, TestIsRegisteredAsStringBuilder)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(0, LengthOf(sb));
    EXPECT_STREQ("", TextOf(sb).string());
}

/**
 * Every constructor of the contract: the empty one, the one that
 * reserves a capacity, and the two that start out with a text.
 */
TEST(StringBuilderTest, TestEveryConstructor)
{
    AutoPtr<IStringBuilder> plain;
    EXPECT_EQ(NOERROR, CStringBuilder::New(IID_IStringBuilder,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(0, LengthOf(plain));

    AutoPtr<IStringBuilder> sized;
    EXPECT_EQ(NOERROR, CStringBuilder::New(64, IID_IStringBuilder,
            (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(0, LengthOf(sized));

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, sized->GetCapacity(capacity));
    EXPECT_GE(capacity, 0);

    AutoPtr<IStringBuilder> fromString;
    EXPECT_EQ(NOERROR, CStringBuilder::New(String("como"), IID_IStringBuilder,
            (IInterface**)&fromString));
    ASSERT_NE(nullptr, fromString.Get());
    EXPECT_EQ(4, LengthOf(fromString));
    EXPECT_STREQ("como", TextOf(fromString).string());

    AutoPtr<ICharSequence> csq;
    EXPECT_EQ(NOERROR, CString::New(String("como"), IID_ICharSequence,
            (IInterface**)&csq));
    ASSERT_NE(nullptr, csq.Get());

    AutoPtr<IStringBuilder> fromSequence;
    EXPECT_EQ(NOERROR, CStringBuilder::New(csq, IID_IStringBuilder,
            (IInterface**)&fromSequence));
    ASSERT_NE(nullptr, fromSequence.Get());
    EXPECT_STREQ("como", TextOf(fromSequence).string());
}

/**
 * A builder grows as it is appended to, whatever the type of what is
 * appended.
 */
TEST(StringBuilderTest, TestAppend)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(NOERROR, sb->Append(String("como")));
    EXPECT_EQ(4, LengthOf(sb));

    EXPECT_EQ(NOERROR, sb->Append(String(" is ")));
    EXPECT_EQ(NOERROR, sb->Append((Char)'a'));
    EXPECT_EQ(NOERROR, sb->Append((Boolean)true));
    EXPECT_EQ(NOERROR, sb->Append((Integer)42));
    EXPECT_EQ(NOERROR, sb->Append((Long)7LL));
    EXPECT_EQ(16, LengthOf(sb));
    EXPECT_STREQ("como is atrue427", TextOf(sb).string());

    // a char sequence can be appended as a whole
    AutoPtr<ICharSequence> csq;
    ASSERT_EQ(NOERROR, CString::New(String("-como"), IID_ICharSequence,
            (IInterface**)&csq));
    EXPECT_EQ(NOERROR, sb->Append(csq));
    EXPECT_EQ(21, LengthOf(sb));
    EXPECT_STREQ("como is atrue427-como", TextOf(sb).string());
}

/**
 * A builder can be changed in the middle: what is inserted pushes the
 * rest to the right, and a deleted char closes the gap.
 */
TEST(StringBuilderTest, TestInsertAndDeleteCharAt)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("como"), IID_IStringBuilder,
            (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(NOERROR, sb->Insert(0, String("The ")));
    EXPECT_STREQ("The como", TextOf(sb).string());

    EXPECT_EQ(NOERROR, sb->Insert(8, (Char)'!'));
    EXPECT_STREQ("The como!", TextOf(sb).string());
    EXPECT_EQ(9, LengthOf(sb));

    EXPECT_EQ(NOERROR, sb->DeleteCharAt(0));
    EXPECT_STREQ("he como!", TextOf(sb).string());
    EXPECT_EQ(8, LengthOf(sb));
}

/**
 * The text of a builder is readable and writable one char at a time.
 */
TEST(StringBuilderTest, TestGetCharAtAndSetCharAt)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("abcdef"),
            IID_IStringBuilder, (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    Char c = 0;
    EXPECT_EQ(NOERROR, sb->GetCharAt(0, c));
    EXPECT_EQ((Integer)'a', (Integer)c);

    EXPECT_EQ(NOERROR, sb->GetCharAt(5, c));
    EXPECT_EQ((Integer)'f', (Integer)c);

    EXPECT_EQ(NOERROR, sb->SetCharAt(0, (Char)'x'));
    EXPECT_STREQ("xbcdef", TextOf(sb).string());

    EXPECT_EQ(NOERROR, sb->GetCharAt(0, c));
    EXPECT_EQ((Integer)'x', (Integer)c);

    // an index outside of the text is a bug of the caller
    EXPECT_NE(NOERROR, sb->GetCharAt(-1, c));
    EXPECT_NE(NOERROR, sb->GetCharAt(6, c));
}

/**
 * The text of a builder is searchable from both of its ends, and a
 * text that is not in it is answered with -1.
 */
TEST(StringBuilderTest, TestIndexOf)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("como como"),
            IID_IStringBuilder, (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    Integer idx = -1;
    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), idx));
    EXPECT_EQ(0, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("java"), idx));
    EXPECT_EQ(-1, idx);

    // a search may start at the index a client gives
    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 1, idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 5, idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 6, idx));
    EXPECT_EQ(-1, idx);

    // and the text is searchable from its end, too
    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("como"), idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("como"), 4, idx));
    EXPECT_EQ(0, idx);

    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("java"), idx));
    EXPECT_EQ(-1, idx);
}

/**
 * The capacity is what the builder has room for: a client can ask for
 * more room, and can give the unused room back.
 */
TEST(StringBuilderTest, TestCapacity)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 16);

    EXPECT_EQ(NOERROR, sb->EnsureCapacity(128));
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 128);

    EXPECT_EQ(NOERROR, sb->Append(String("como")));
    EXPECT_EQ(NOERROR, sb->TrimToSize());
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 4);
    EXPECT_LE(capacity, 128);

    // the text is what it was, whatever the room around it is
    EXPECT_STREQ("como", TextOf(sb).string());
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(StringBuilderTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuilder, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CStringBuilder", name.string());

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
        if (strcmp(interfaceName.string(), "IStringBuilder") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}


//--------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/lang/StringBuilderTest.java
//--------------------------------------------------------------------------

/**
 * Android StringBuilderTest.test_appendF.
 *
 * What is put in is what `String.valueOf` says of the same number:
 * java/lang/StringBuilder.java hands a float to `Float.toString`, and it has
 * to, for `sb.append(1F)` and `"" + 1F` are asked to agree. So are the three
 * numbers that are not numbers at all, and the two ends of what a float can
 * hold - none of them is written out as a row of zeros after the point.
 */
TEST(StringBuilderTest, WhatIsAppendedOfAFloatIsTheNumberWrittenOut)
{
    Float values[] = {
        1.0f, 0.0f, -1.0f,
        std::numeric_limits<Float>::quiet_NaN(),
        -std::numeric_limits<Float>::infinity(),
        std::numeric_limits<Float>::infinity(),
        // Java's Float.MIN_VALUE is the smallest positive *subnormal*, which
        // is not what std::numeric_limits<Float>::min() is here: that one is
        // the smallest positive normal one (1.1754944E-38), and this is not.
        std::numeric_limits<Float>::denorm_min(),
        std::numeric_limits<Float>::max()
    };
    const String expected[] = {
        String("1.0"), String("0.0"), String("-1.0"),
        String("NaN"), String("-Infinity"), String("Infinity"),
        String("1.4E-45"), String("3.4028235E38")
    };

    for (Integer i = 0; i < 8; i++) {
        AutoPtr<IStringBuilder> sb = NewStringBuilder();
        ASSERT_NE(nullptr, sb.Get());
        EXPECT_EQ(NOERROR, sb->Append(values[i]));
        EXPECT_STREQ(expected[i].string(), TextOf(sb).string())
                << "number at index " << i;
    }
}

/**
 * Android StringBuilderTest.test_appendD, the double of the same question.
 */
TEST(StringBuilderTest, WhatIsAppendedOfADoubleIsTheNumberWrittenOut)
{
    Double values[] = {
        1.0, 0.0, -1.0,
        std::numeric_limits<Double>::quiet_NaN(),
        -std::numeric_limits<Double>::infinity(),
        std::numeric_limits<Double>::infinity(),
        // The same for Double: Double.MIN_VALUE is 4.9E-324, and
        // numeric_limits<Double>::min() is 2.2250738585072014E-308.
        std::numeric_limits<Double>::denorm_min(),
        std::numeric_limits<Double>::max()
    };
    const String expected[] = {
        String("1.0"), String("0.0"), String("-1.0"),
        String("NaN"), String("-Infinity"), String("Infinity"),
        String("4.9E-324"), String("1.7976931348623157E308")
    };

    for (Integer i = 0; i < 8; i++) {
        AutoPtr<IStringBuilder> sb = NewStringBuilder();
        ASSERT_NE(nullptr, sb.Get());
        EXPECT_EQ(NOERROR, sb->Append(values[i]));
        EXPECT_STREQ(expected[i].string(), TextOf(sb).string())
                << "number at index " << i;
    }
}

/**
 * Android StringBuilderTest.test_insertIF: a number pushed in the middle is
 * the same text it is at the end, and the rest closes over it.
 *
 * The four zeros of the fixture make some of these answers read like the
 * "%f" they used to be ("-1.0" pushed in front of "0000" is "-1.00000"), so
 * what tells them apart is the length asked for alongside it: eight
 * characters for that first one, seven for "0.0" and "00" + "1.0" + "00".
 */
TEST(StringBuilderTest, AFloatPushedInTheMiddleIsTheSameText)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Insert(0, (Float)-1.0f));
    EXPECT_STREQ("-1.00000", TextOf(sb).string());
    EXPECT_EQ(8, LengthOf(sb));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->Insert(0, (Float)0.0f));
    EXPECT_STREQ("0.00000", TextOf(sb).string());
    EXPECT_EQ(7, LengthOf(sb));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->Insert(2, (Float)1.0f));
    EXPECT_STREQ("001.000", TextOf(sb).string());
    EXPECT_EQ(7, LengthOf(sb));
}

/**
 * Android StringBuilderTest.test_insertID, the double of the same question.
 */
TEST(StringBuilderTest, ADoublePushedInTheMiddleIsTheSameText)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Insert(0, (Double)-1.0));
    EXPECT_STREQ("-1.00000", TextOf(sb).string());
    EXPECT_EQ(8, LengthOf(sb));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->Insert(0, (Double)0.0));
    EXPECT_STREQ("0.00000", TextOf(sb).string());
    EXPECT_EQ(7, LengthOf(sb));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->Insert(2, (Double)1.0));
    EXPECT_STREQ("001.000", TextOf(sb).string());
    EXPECT_EQ(7, LengthOf(sb));
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//--------------------------------------------------------------------------
// Carried over from Android harmony-tests StringBuilderTest.test_setLengthI:
// growing a builder past what was put into it.
//--------------------------------------------------------------------------
TEST(StringBuilderTest, ALengthAskedForBeyondTheTextIsFilledOutWithNothing)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0123456789"),
            IID_IStringBuilder, (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(NOERROR, sb->SetLength(5));
    EXPECT_EQ(5, LengthOf(sb));
    EXPECT_STREQ("01234", TextOf(sb).string());

    /**
     * Asked for a length past the text it holds, a builder answers for the
     * room it did not fill: java/lang/StringBuilder.java puts a NUL in every
     * character it grew by, and they are asked for like any other character.
     *
     * What it is when asked through ToString is another matter: COMO's own
     * String stops counting at a NUL, so the text coming out of one of these
     * still says five characters while the builder says six. That cannot be
     * helped here - it is the string type, not the builder - so what is
     * looked at below is what the builder itself answers for the character
     * it grew by, through GetCharAt and through GetChars.
     */
    EXPECT_EQ(NOERROR, sb->SetLength(6));
    EXPECT_EQ(6, LengthOf(sb));
    Char grown = U'x';
    EXPECT_EQ(NOERROR, sb->GetCharAt(5, grown));
    EXPECT_EQ(U'\0', grown) << "the character it grew by is a NUL";

    Array<Char> dst(6);
    for (Integer i = 0; i < 6; i++) {
        dst[i] = U'x';
    }
    EXPECT_EQ(NOERROR, sb->GetChars(0, 6, dst, 0));
    EXPECT_EQ((Char)U'0', dst[0]);
    EXPECT_EQ((Char)U'4', dst[4]);
    EXPECT_EQ((Char)U'\0', dst[5]) << "the last one is the NUL it grew by";

    EXPECT_EQ(NOERROR, sb->SetLength(0));
    EXPECT_EQ(0, LengthOf(sb));
    EXPECT_STREQ("", TextOf(sb).string());

    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            sb->SetLength(-1));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("abcdefg"),
            IID_IStringBuilder, (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->SetLength(2));
    EXPECT_EQ(NOERROR, sb->SetLength(5));
    EXPECT_EQ(5, LengthOf(sb));
    for (Integer i = 2; i < 5; i++) {
        Char c = U'x';
        EXPECT_EQ(NOERROR, sb->GetCharAt(i, c)) << "index " << i;
        EXPECT_EQ(U'\0', c) << "index " << i;
    }
}
