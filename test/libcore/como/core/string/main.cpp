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
#include "como.core.ICharSequence.h"
#include "como.core.IString.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string>
#include <string.h>

using namespace como;
using namespace como::core;

static AutoPtr<IString> NewString(
    /* [in] */ const String& str)
{
    AutoPtr<IString> string;
    ECode ec = CString::New(str, IID_IString, (IInterface**)&string);
    EXPECT_EQ(NOERROR, ec);
    return string;
}

/** The text a char sequence holds. */
static String TextOf(
    /* [in] */ ICharSequence* csq)
{
    String str;
    EXPECT_EQ(NOERROR, csq->ToString(str));
    return str;
}

/**
 * CString is the boxed form of a String: the factory the code
 * generator emits for the coclass is the only way a client has to
 * create one, and the object it returns is a char sequence.
 */
TEST(StringTest, TestIsRegisteredAsString)
{
    AutoPtr<IString> string = NewString(String("como"));
    ASSERT_NE(nullptr, string.Get());

    EXPECT_NE(nullptr, ICharSequence::Probe(string.Get()));
}

/**
 * The text of the box is the text it was created with, and it is
 * readable one char at a time.
 */
TEST(StringTest, TestLengthAndCharAt)
{
    AutoPtr<IString> string = NewString(String("como"));
    ASSERT_NE(nullptr, string.Get());

    Integer length = -1;
    EXPECT_EQ(NOERROR, string->GetLength(length));
    EXPECT_EQ(4, length);

    static const Char EXPECTED[] = { 'c', 'o', 'm', 'o' };
    for (Integer i = 0; i < length; i++) {
        Char c = 0;
        EXPECT_EQ(NOERROR, string->GetCharAt(i, c)) << "index: " << i;
        EXPECT_EQ((Integer)EXPECTED[i], (Integer)c) << "index: " << i;
    }

    // the empty string is a string of its own
    AutoPtr<IString> empty = NewString(String(""));
    ASSERT_NE(nullptr, empty.Get());
    EXPECT_EQ(NOERROR, empty->GetLength(length));
    EXPECT_EQ(0, length);
}

/**
 * An index outside of the text is a bug of the caller, not a char the
 * box can answer with.
 */
TEST(StringTest, TestCharAtOutOfBounds)
{
    AutoPtr<IString> string = NewString(String("como"));
    ASSERT_NE(nullptr, string.Get());

    Char c = 0;
    EXPECT_NE(NOERROR, string->GetCharAt(-1, c));
    EXPECT_NE(NOERROR, string->GetCharAt(4, c));
    EXPECT_NE(NOERROR, string->GetCharAt(100, c));
}

/**
 * A subsequence is a char sequence of its own: it holds a copy of the
 * text it was cut out of, so the box it came from keeps its text.
 */
TEST(StringTest, TestSubSequence)
{
    AutoPtr<IString> string = NewString(String("como"));
    ASSERT_NE(nullptr, string.Get());

    AutoPtr<ICharSequence> subcsq;
    EXPECT_EQ(NOERROR, string->SubSequence(1, 3, subcsq));
    ASSERT_NE(nullptr, subcsq.Get());
    EXPECT_STREQ("om", TextOf(subcsq).string());

    Integer length = -1;
    EXPECT_EQ(NOERROR, subcsq->GetLength(length));
    EXPECT_EQ(2, length);

    // the whole text is a subsequence of itself
    AutoPtr<ICharSequence> whole;
    EXPECT_EQ(NOERROR, string->SubSequence(0, 4, whole));
    ASSERT_NE(nullptr, whole.Get());
    EXPECT_STREQ("como", TextOf(whole).string());

    // the box the subsequence was cut out of is untouched
    String str;
    EXPECT_EQ(NOERROR, string->ToString(str));
    EXPECT_STREQ("como", str.string());
}

/**
 * A subsequence that is not inside of the text is an error, and the
 * answer must not be a char sequence a client could use.
 */
TEST(StringTest, TestSubSequenceOutOfBounds)
{
    AutoPtr<IString> string = NewString(String("como"));
    ASSERT_NE(nullptr, string.Get());

    AutoPtr<ICharSequence> subcsq;
    EXPECT_NE(NOERROR, string->SubSequence(-1, 2, subcsq));
    EXPECT_EQ(nullptr, subcsq.Get());

    EXPECT_NE(NOERROR, string->SubSequence(2, 1, subcsq));
    EXPECT_EQ(nullptr, subcsq.Get());

    EXPECT_NE(NOERROR, string->SubSequence(0, 5, subcsq));
    EXPECT_EQ(nullptr, subcsq.Get());
}

/**
 * The order of two texts is the order of their chars, and an object
 * that is not a char sequence is not comparable.
 */
TEST(StringTest, TestCompareTo)
{
    AutoPtr<IString> abc = NewString(String("abc"));
    AutoPtr<IString> abd = NewString(String("abd"));
    AutoPtr<IString> twin = NewString(String("abc"));
    ASSERT_NE(nullptr, abc.Get());
    ASSERT_NE(nullptr, abd.Get());
    ASSERT_NE(nullptr, twin.Get());

    Integer result = 0;

    EXPECT_EQ(NOERROR, abc->CompareTo(twin, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, abc->CompareTo(abd, result));
    EXPECT_LT(result, 0);

    EXPECT_EQ(NOERROR, abd->CompareTo(abc, result));
    EXPECT_GT(result, 0);

    // the empty text comes first
    AutoPtr<IString> empty = NewString(String(""));
    ASSERT_NE(nullptr, empty.Get());
    EXPECT_EQ(NOERROR, empty->CompareTo(abc, result));
    EXPECT_LT(result, 0);

    // Nothing is not something to compare with: java answers a
    // NullPointerException there, and so does this library.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            abc->CompareTo(nullptr, result));
}

/**
 * The text of the box is the text it was created with.
 */
TEST(StringTest, TestToString)
{
    static const char* TEXTS[] = {
        "", "a", "como", "The C++ Component Model", "\xE4\xB8\xAD\xE6\x96\x87"
    };
    static const Integer TEXT_NUMBER =
            sizeof(TEXTS) / sizeof(TEXTS[0]);

    for (Integer i = 0; i < TEXT_NUMBER; i++) {
        AutoPtr<IString> string = NewString(String(TEXTS[i]));
        ASSERT_NE(nullptr, string.Get()) << "text: " << TEXTS[i];

        String str;
        EXPECT_EQ(NOERROR, string->ToString(str)) << "text: " << TEXTS[i];
        EXPECT_STREQ(TEXTS[i], str.string()) << "text: " << TEXTS[i];
    }
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(StringTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CString, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CString", name.string());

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
        if (strcmp(interfaceName.string(), "IString") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * A text with a NUL in it. The constructor that takes a C string stops there,
 * the way a C string does; the one that takes a std::string and a count of
 * bytes takes the bytes as they are, NULs included, and keeps the count of
 * characters with them so that the length answers for all of them.
 */
TEST(StringTest, ATextThatHoldsANulIsTakenWholeFromAStdString)
{
    std::string raw("ab\0cd", 5);
    ASSERT_EQ(5, (Integer)raw.size());

    String fromTheCString(raw.c_str());
    EXPECT_EQ(2, fromTheCString.GetLength()) << "a C string stops at the NUL";
    EXPECT_EQ(2, fromTheCString.GetByteLength());

    String whole(raw, 5);
    EXPECT_EQ(5, whole.GetByteLength());
    EXPECT_EQ(5, whole.GetLength()) << "the NUL is counted among the characters";
    ASSERT_NE(nullptr, whole.string());
    EXPECT_EQ(0, memcmp(whole.string(), raw.data(), 5)) << "the bytes are the ones given";

    // A count of less than nothing, or one past the end, means every byte.
    String all(raw, -1);
    EXPECT_EQ(5, all.GetLength());
    String past(raw, 4096);
    EXPECT_EQ(5, past.GetLength());

    // A count of nothing is the empty text.
    String none(raw, 0);
    EXPECT_TRUE(none.IsEmpty());
    EXPECT_EQ(0, none.GetLength());

    // A character wider than a byte still counts as one.
    std::string mixed("a\0\xc3\xa9", 4);
    ASSERT_EQ(4, (Integer)mixed.size());
    String wider(mixed, 4);
    EXPECT_EQ(4, wider.GetByteLength());
    EXPECT_EQ(3, wider.GetLength()) << "a, the NUL, and one two-byte character";

    // And a part of it is taken by the count, the same way.
    String head(raw, 3);
    EXPECT_EQ(3, head.GetByteLength());
    EXPECT_EQ(3, head.GetLength());
    EXPECT_EQ(0, memcmp(head.string(), raw.data(), 3));
}
