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

    /**
     * A text that *begins* with a NUL is a text like any other too: it is one
     * character long, not nothing, and what is there is a U+0000.
     */
    std::string leadingNul("\0ab", 3);
    String startsWithNul(leadingNul, 3);
    EXPECT_FALSE(startsWithNul.IsEmpty()) << "one character is not nothing";
    EXPECT_EQ(3, startsWithNul.GetByteLength());
    EXPECT_EQ(3, startsWithNul.GetLength());
    EXPECT_EQ((Char)0, startsWithNul.GetChar(0));
    EXPECT_EQ((Char)U'a', startsWithNul.GetChar(1));

    // And a part of it is taken by the count, the same way.
    String head(raw, 3);
    EXPECT_EQ(3, head.GetByteLength());
    EXPECT_EQ(3, head.GetLength());
    EXPECT_EQ(0, memcmp(head.string(), raw.data(), 3));
}

/**
 * A text with a NUL in it is a text like any other: the NUL is a character of
 * it, where it is, and every question java answers about a text is answered
 * over the characters it holds rather than up to the first NUL.
 */
TEST(StringTest, ATextWithANulInItIsATextLikeAnyOther)
{
    std::string raw("ab\0cd", 5);
    String text(raw, 5);
    ASSERT_EQ(5, text.GetLength());

    // the character at 2 is a NUL, and it is a character
    EXPECT_EQ((Char)0, text.GetChar(2));
    EXPECT_EQ((Char)U'a', text.GetChar(0));
    EXPECT_EQ((Char)U'd', text.GetChar(4));

    // a part of it keeps what it holds, the NUL among it
    String part = text.Substring(1, 4);
    EXPECT_EQ(3, part.GetLength());
    ASSERT_NE(nullptr, part.string());
    EXPECT_EQ(0, memcmp(part.string(), raw.data() + 1, 3));

    // finding a text or a character goes past the NUL
    EXPECT_EQ(3, text.IndexOf(String("cd")));
    EXPECT_EQ(2, text.IndexOf((Char)0));
    EXPECT_EQ(3, text.LastIndexOf(String("cd")));
    EXPECT_TRUE(text.StartsWith(String("ab")));
    EXPECT_TRUE(text.EndsWith(String("cd")));
    EXPECT_TRUE(text.EndsWith(String("d")));

    // equality and hashing are over what it holds
    EXPECT_TRUE(text.Equals(String(raw, 5)));
    EXPECT_FALSE(text.Equals(String("ab")));
    EXPECT_NE(String("ab").GetHashCode(), text.GetHashCode());

    // order: it is greater than the prefix it begins with
    EXPECT_GT(text.Compare(String("ab")), 0);

    // the case of every character, the NUL among them
    String upper = text.ToUpperCase();
    EXPECT_EQ(5, upper.GetLength());
    ASSERT_NE(nullptr, upper.string());
    EXPECT_EQ(0, memcmp(upper.string(), "AB\0CD", 5));

    // replacing something that comes after the NUL
    String replaced = text.Replace(String("cd"), String("xy"));
    EXPECT_EQ(5, replaced.GetLength());
    ASSERT_NE(nullptr, replaced.string());
    EXPECT_EQ(0, memcmp(replaced.string(), "ab\0xy", 5));
}

/**
 * A text handed to a search is read by the bytes it holds rather than as a C
 * string: a needle, a prefix, a suffix, or the other side of a comparison may
 * have a NUL in it, and a C string stops at the first one - which answers that
 * a text is there when it is not, and that a text ends with something it does
 * not.
 */
TEST(StringTest, ATextHandedToASearchIsReadByWhatItHolds)
{
    std::string raw("ab\0cd", 5);
    String text(raw, 5);
    ASSERT_EQ(5, text.GetLength());

    // the same text, made a second time, is the same text
    String same(raw, 5);
    EXPECT_EQ(0, text.Compare(same)) << "both hold five bytes";
    EXPECT_EQ(0, text.CompareIgnoreCase(String(std::string("AB\0CD", 5), 5)));

    // order is taken over all of both, the NUL among them
    EXPECT_GT(text.Compare(String(raw, 4)), 0) << "one byte more than the other";
    EXPECT_LT(text.Compare(String(std::string("ab\0ce", 5), 5)), 0);

    // a needle that is there, NUL and all
    String needle(std::string("b\0c", 3), 3);
    EXPECT_EQ(1, text.IndexOf(needle));
    EXPECT_TRUE(text.Contains(needle));
    EXPECT_EQ(1, text.LastIndexOf(needle));

    // a needle that is not there, though what is up to its NUL is
    String notThere(std::string("b\0x", 3), 3);
    EXPECT_EQ(-1, text.IndexOf(notThere)) << "the NUL is part of the needle";
    EXPECT_FALSE(text.Contains(notThere));
    EXPECT_EQ(-1, text.LastIndexOf(notThere));
    EXPECT_EQ(-1, text.LastIndexOf(notThere, 4));

    // a prefix, and a suffix, with a NUL in them
    EXPECT_TRUE(text.StartsWith(String(std::string("ab\0c", 4), 4)));
    EXPECT_FALSE(text.StartsWith(String(std::string("ab\0x", 4), 4)));
    EXPECT_TRUE(text.EndsWith(String(std::string("\0cd", 3), 3)));
    EXPECT_FALSE(text.EndsWith(String(std::string("\0cx", 3), 3)));

    // a search that begins at a given character, read the same way
    EXPECT_EQ(1, text.IndexOf(needle, 1));
    EXPECT_EQ(-1, text.IndexOf(needle, 2));
    EXPECT_EQ(1, text.LastIndexOf(needle, 4));

    // a target and a replacement with a NUL in them
    String swapped = text.Replace(needle, String(std::string("X\0Y", 3), 3));
    EXPECT_EQ(5, swapped.GetByteLength());
    ASSERT_NE(nullptr, swapped.string());
    EXPECT_EQ(0, memcmp(swapped.string(), "aX\0Yd", 5));

    String untouched = text.Replace(notThere, String("Z"));
    EXPECT_EQ(5, untouched.GetByteLength());
    ASSERT_NE(nullptr, untouched.string());
    EXPECT_EQ(0, memcmp(untouched.string(), raw.data(), 5))
            << "the NUL is part of the target";
}


/**
 * The coclass around a text answers the same way: equality and order are over
 * the characters it holds, the NUL among them, and a piece of it keeps them.
 */
TEST(StringTest, AStringWithANulInItComparesAndEqualsLikeAnyOther)
{
    std::string raw("ab\0cd", 5);
    AutoPtr<IString> one = NewString(String(raw, 5));
    AutoPtr<IString> same = NewString(String(raw, 5));
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, same.Get());

    Integer order = 100;
    ASSERT_EQ(NOERROR, one->CompareTo(same.Get(), order));
    EXPECT_EQ(0, order) << "both hold the same five characters";

    AutoPtr<IString> shorter = NewString(String("ab"));
    ASSERT_EQ(NOERROR, one->CompareTo(shorter.Get(), order));
    EXPECT_GT(order, 0) << "what is up to the NUL is not the whole text";

    Integer length = -1;
    ASSERT_EQ(NOERROR, one->GetLength(length));
    EXPECT_EQ(5, length);
    Char c = U'x';
    ASSERT_EQ(NOERROR, one->GetCharAt(2, c));
    EXPECT_EQ((Char)0, c);

    AutoPtr<ICharSequence> piece;
    ASSERT_EQ(NOERROR, one->SubSequence(1, 4, piece));
    ASSERT_NE(nullptr, piece.Get());
    String pieceText;
    ASSERT_EQ(NOERROR, piece->ToString(pieceText));
    EXPECT_EQ(3, pieceText.GetByteLength());
    ASSERT_NE(nullptr, pieceText.string());
    EXPECT_EQ(0, memcmp(pieceText.string(), raw.data() + 1, 3));
}



/**
 * Java's trim() takes away every character up to and including ' ' (U+0020) -
 * the NUL and the other control characters are among them - while a control
 * character with text on both sides of it is a character of the text and
 * stays. What is not a space in that sense (U+00A0 among them) stays too.
 */
TEST(StringTest, ATextIsTrimmedTheWayJavaTrimsIt)
{
    String edged(std::string("\0\0ab\0\0", 6), 6);
    String trimmed = edged.Trim();
    EXPECT_EQ(2, trimmed.GetByteLength()) << "the NULs at both ends go";
    ASSERT_NE(nullptr, trimmed.string());
    EXPECT_EQ(0, memcmp(trimmed.string(), "ab", 2));

    String head = String(std::string("\x01\tab", 4), 4).TrimStart();
    EXPECT_EQ(2, head.GetByteLength());
    ASSERT_NE(nullptr, head.string());
    EXPECT_EQ(0, memcmp(head.string(), "ab", 2));

    String tail = String(std::string("ab\0\x1f", 4), 4).TrimEnd();
    EXPECT_EQ(2, tail.GetByteLength());
    ASSERT_NE(nullptr, tail.string());
    EXPECT_EQ(0, memcmp(tail.string(), "ab", 2));

    // a NUL with text on both sides of it is inside the text, not at an end
    String middle(std::string("a\0b", 3), 3);
    String kept = middle.Trim();
    EXPECT_EQ(3, kept.GetByteLength());
    ASSERT_NE(nullptr, kept.string());
    EXPECT_EQ(0, memcmp(kept.string(), "a\0b", 3));

    // U+00A0 is not a space to trim(), and it is not cut in half either
    String nbsp(std::string("\xc2\xa0" "ab", 4), 4);
    String left = nbsp.Trim();
    EXPECT_EQ(4, left.GetByteLength());
    ASSERT_NE(nullptr, left.string());
    EXPECT_EQ(0, memcmp(left.string(), "\xc2\xa0" "ab", 4));
}


