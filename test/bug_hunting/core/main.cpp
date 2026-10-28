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

#include <comoobj.h>
#include <comosp.h>

#include <gtest/gtest.h>

#include "como/core/CoreUtils.h"
#include "como.core.CBoolean.h"
#include "como.core.CChar.h"
#include "como.core.CDouble.h"
#include "como.core.CInteger.h"
#include "como.core.CLong.h"
#include "como.core.CMath.h"
#include "como.core.CStringBuilder.h"
#include "como.core.CThread.h"
#include "como.core.CThreadGroup.h"
#include "como.core.IInteger.h"
#include "como.core.IMath.h"
#include "como.core.MathStatic.Class.h"
#include "como.core.IStringBuilder.h"
#include "como.core.IThread.h"
#include "como.core.IThreadGroup.h"
#include "como.security.CSecureRandom.h"
#include "como.util.CStringJoiner.h"
#include "como.util.IStringJoiner.h"
#include "como.security.ISecureRandom.h"
#include "como.text.CDateFormatField.h"
#include "como.text.IDateFormatField.h"
#include "como.util.CSimpleTimeZone.h"
#include "como.util.ISet.h"
#include "como.util.ITimeZone.h"
#include "como.util.CTreeSet.h"
#include "como.core.CStringBuffer.h"
#include "como.core.CStackTrace.h"
#include "como.core.CString.h"
#include "como.core.IStackTrace.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CPrintStream.h"
#include "como.io.CPrintWriter.h"
#include "como.io.IOutputStream.h"
#include "como.io.IPrintStream.h"
#include "como.io.IPrintWriter.h"
#include "como.core.CStringBuilder.h"
#include "como.core.IStringBuffer.h"
#include "como.core.IStringBuilder.h"
#include "como.core.ICharSequence.h"
#include "como.math.CBigInteger.h"
#include "como.net.CURI.h"
#include "como.net.IURI.h"
#include "como.math.IBigInteger.h"
#include "como.text.CDateFormatSymbols.h"
#include "como.text.CDecimalFormatSymbols.h"
#include "como.text.CDecimalFormatSymbols.h"
#include "como.text.IDateFormatSymbols.h"
#include "como.text.IDecimalFormatSymbols.h"
#include "como.util.CBitSet.h"
#include "como.util.CLocale.h"

#include "como.util.CUUID.h"
#include "como.util.IBitSet.h"
#include "como.util.ILocale.h"
#include "como.util.IUUID.h"

#include <comoreflapi.h>

#include <math.h>
#include <stdio.h>
#include <atomic>
#include <thread>
#include <vector>

using namespace como;
using como::security::CSecureRandom;
using como::util::CStringJoiner;
using como::util::IID_IStringJoiner;
using como::util::IStringJoiner;
using como::security::IID_ISecureRandom;
using como::text::CDateFormatField;
using como::text::IID_IDateFormatField;
using como::util::CSimpleTimeZone;
using como::util::CTreeSet;
using como::util::IID_ISet;
using como::util::IID_ITimeZone;
using como::core::CStackTrace;
using como::core::CString;
using como::core::IID_IStackTrace;
using como::core::IStackTrace;
using como::io::CByteArrayOutputStream;
using como::io::CPrintStream;
using como::io::CPrintWriter;
using como::io::IID_IOutputStream;
using como::io::IID_IPrintStream;
using como::io::IID_IPrintWriter;
using como::io::IOutputStream;
using como::io::IPrintStream;
using como::io::IPrintWriter;
using como::core::CStringBuffer;
using como::core::CStringBuilder;
using como::core::IID_IStringBuffer;
using como::core::IID_IStringBuilder;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::math::CBigInteger;
using como::net::CURI;
using como::net::IID_IURI;
using como::net::IURI;
using como::math::IID_IBigInteger;
using como::text::CDateFormatSymbols;
using como::text::CDecimalFormatSymbols;
using como::text::IDateFormatSymbols;
using como::text::IID_IDateFormatSymbols;
using como::text::IID_IDecimalFormatSymbols;
using como::text::IDecimalFormatSymbols;
using como::util::CLocale;
using como::util::ILocale;
using como::util::IID_ILocale;
using como::core::CoreUtils;
using como::core::IBoolean;
using como::core::IChar;
using como::core::IDouble;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::ILong;

/**
 * Bug hunting, the boundary pass.
 *
 * What is tested here is the edge of what the runtime and libcore take: the
 * index that is one past the end, the string that is empty or not text at all,
 * the number that overflows, the uuid that is not one. None of these are
 * supposed to work. What they are supposed to do is answer - with an error
 * code, with an empty result, with something a caller can look at - and not
 * take the process down.
 *
 * A case that crashes is a bug found, and the first thing it becomes is a
 * regression test of its own.
 */

static AutoPtr<core::IStringBuilder> MakeBuilder()
{
    AutoPtr<core::IStringBuilder> builder;
    ECode ec = core::CStringBuilder::New(core::IID_IStringBuilder,
                                         (IInterface**)&builder);
    if (FAILED(ec)) {
        return nullptr;
    }
    return builder;
}

static std::string BuiltText(
    /* [in] */ core::IStringBuilder* builder)
{
    String text;
    builder->ToString(text);
    return (nullptr == text.string()) ? std::string("") : std::string(text.string());
}

//=========================================================================
// String: the edges of the text
//=========================================================================

TEST(StringBoundary, SubstringWholeAndEmpty)
{
    String text("abcde");

    // The end index is where the piece stops, and the character there is not
    // taken: (2, 4) is the two characters "cd", and (2, 2) is none at all.
    // An end index past the last character stops the piece at the end of the
    // text, which is what the 5 in (0, 5) does to text of five characters.
    EXPECT_STREQ("abcde", text.Substring(0, 5).string());
    EXPECT_STREQ("abcde", text.Substring(0).string());
    EXPECT_STREQ("", text.Substring(5).string());
    EXPECT_STREQ("", text.Substring(5, 5).string());
    EXPECT_STREQ("", text.Substring(2, 2).string());
    EXPECT_STREQ("cd", text.Substring(2, 4).string());
}

// What the end index means is what every caller in libcore relies on: it is
// the index the caller already has - the separator it looked for - and the
// piece is everything in front of it. Java's substring reads the same way,
// and most of libcore is written as a translation of it.
TEST(StringBoundary, SubstringUpToAnIndexOfStopsBeforeThatCharacter)
{
    String path("como/util/ArrayList.cpp");
    Integer slash = path.IndexOf(U'/');

    ASSERT_EQ(4, slash);
    EXPECT_STREQ("como", path.Substring(0, slash).string());
    EXPECT_STREQ("util/ArrayList.cpp", path.Substring(slash + 1).string());

    String last = path.Substring(path.LastIndexOf(U'/') + 1);
    EXPECT_STREQ("ArrayList.cpp", last.string());

    // A piece that goes up to the dot keeps the dot out of it, and the
    // number of characters in it is the difference of the two indexes.
    Integer dot = path.LastIndexOf(U'.');
    ASSERT_EQ(19, dot);
    EXPECT_STREQ("ArrayList", path.Substring(path.LastIndexOf(U'/') + 1, dot).string());
}

TEST(StringBoundary, SubstringPastTheEnd)
{
    String text("abc");

    // One past the end is asked for in loops often enough to matter.
    String past = text.Substring(3, 3);
    EXPECT_STREQ("", past.string());

    String wayPast = text.Substring(10, 12);
    EXPECT_TRUE(wayPast.IsEmpty() || (nullptr != wayPast.string()));

    // An end index past the last character is not a character that is there,
    // and asking for it stops the piece at the end of the text.
    String clamped = text.Substring(2, 9);
    EXPECT_STREQ("c", clamped.string());

    String reversed = text.Substring(2, 1);
    EXPECT_TRUE(reversed.IsEmpty() || (nullptr != reversed.string()));
}

TEST(StringBoundary, SubstringMultibyte)
{
    // Four characters, nine bytes: an index is an index of characters here,
    // and not of bytes. A substring that ends in the middle of a character
    // is not a string at all, and it is what this used to give.
    String text("a中文b");

    EXPECT_EQ(4, text.GetLength());
    EXPECT_STREQ("a", text.Substring(0, 1).string());
    EXPECT_STREQ("", text.Substring(1, 1).string());
    EXPECT_STREQ("中", text.Substring(1, 2).string());
    EXPECT_STREQ("中文", text.Substring(1, 3).string());
    EXPECT_STREQ("文b", text.Substring(2, 4).string());
    EXPECT_STREQ("b", text.Substring(3).string());
    EXPECT_STREQ("a中文b", text.Substring(0, 4).string());

    // Every piece of it has to be text that is whole.
    const Integer len = text.GetLength();
    for (Integer start = 0;  start <= len;  start++) {
        for (Integer finish = start;  finish <= len;  finish++) {
            String piece = text.Substring(start, finish);
            ASSERT_TRUE(nullptr != piece.string()) << start << " " << finish;

            // The piece is the characters from start up to finish, and not
            // the character at finish: an end index past the last character
            // stops at the end of the text, and a start that is at the end
            // of the text is no characters at all.
            const Integer stop = (finish < len) ? finish : len;
            const Integer want = (start >= len) ? 0 : (stop - start);
            EXPECT_EQ(want, piece.GetLength()) << start << " " << finish;
        }
    }
}

TEST(StringBoundary, IndexOfEmptyAndMissing)
{
    String text("abc");

    /*
     * A needle of nothing is at every place, which is what java answers: 0 for
     * the start of the text, and the end of it for a place past it. This case
     * used to hold -1 here - the answer this side gave, not the one java
     * gives - and was changed when the search was brought in line with it.
     */
    EXPECT_EQ(0, text.IndexOf(""));
    EXPECT_EQ(3, text.IndexOf("", 9));
    EXPECT_EQ(-1, text.IndexOf("abcd"));
    EXPECT_EQ(-1, text.IndexOf("z"));
    EXPECT_EQ(1, text.IndexOf("b"));
    EXPECT_EQ(-1, text.IndexOf("b", 5));
}

TEST(StringBoundary, IndexOfMultibyte)
{
    String text("a中b");

    EXPECT_EQ(1, text.IndexOf("中"));
    EXPECT_EQ(2, text.IndexOf("b"));
}

TEST(StringBoundary, EmptyStringOperations)
{
    String empty("");

    EXPECT_EQ(0, empty.GetLength());
    EXPECT_STREQ("", empty.Substring(0).string());

    // A character of a string that has none: asked for, not taken.
    Char c = empty.GetChar(0);
    (void)c;

    EXPECT_STREQ("", empty.ToUpperCase().string());
    EXPECT_STREQ("", empty.ToLowerCase().string());

    // A string with nothing in it is still a string: what comes out of the
    // trims is not nothing, and a caller can print it and ask its length.
    EXPECT_STREQ("", empty.Trim().string());
    EXPECT_STREQ("", empty.TrimStart().string());
    EXPECT_STREQ("", empty.TrimEnd().string());
    EXPECT_EQ(0, empty.Compare(String("")));
}

TEST(StringBoundary, TrimOfNothingButSpace)
{
    // There is nothing left of these. What they have to give back is a
    // string that is empty, and not one that is not there at all.
    const char* allSpace[] = { " ", "   ", "\t", "\n", " \t\n " };

    for (size_t i = 0;  i < sizeof(allSpace) / sizeof(allSpace[0]);  i++) {
        String text(allSpace[i]);

        String trimmed = text.Trim();
        EXPECT_STREQ("", trimmed.string()) << allSpace[i];
        EXPECT_EQ(0, trimmed.GetLength()) << allSpace[i];

        EXPECT_STREQ("", text.TrimStart().string()) << allSpace[i];
        EXPECT_STREQ("", text.TrimEnd().string()) << allSpace[i];
    }
}

TEST(StringBoundary, NotTextAtAll)
{
    // Bytes that are not UTF-8. Everything here has to answer and not read
    // past them.
    String broken("\xFF\xFE\x80");

    Integer length = broken.GetLength();
    EXPECT_GE(length, 0);

    Char c = broken.GetChar(0);
    (void)c;

    String head = broken.Substring(0, 1);
    EXPECT_TRUE(nullptr != head.string() || head.IsNull());

    Integer at = broken.IndexOf("\x80");
    (void)at;
}

TEST(StringBoundary, CaseOfTextThatHasNoCase)
{
    String text("中文abc");

    String upper = text.ToUpperCase();
    String lower = text.ToLowerCase();

    EXPECT_STREQ("中文ABC", upper.string());
    EXPECT_STREQ("中文abc", lower.string());
}

TEST(StringBoundary, ReplaceAndTrim)
{
    String text("  a b  ");

    EXPECT_STREQ("a b", text.Trim().string());
    EXPECT_STREQ("a-b", String("a b").Replace(" ", "-").string());
    EXPECT_STREQ("abc", String("abc").Replace("z", "-").string());
}

TEST(StringBoundary, EndsWithSaysNoToWhatIsLonger)
{
    // A text does not end with something longer than itself. It used to say
    // it did whenever the ending asked for was one character longer than
    // the text, because the index before the start was compared with the -1
    // of a search that found nothing, and the two were equal.
    EXPECT_TRUE(String("abc").EndsWith("bc"));
    EXPECT_TRUE(String("abc").EndsWith("abc"));
    EXPECT_TRUE(String("abc").EndsWith(""));

    EXPECT_FALSE(String("abc").EndsWith("abcd"));
    EXPECT_FALSE(String("ab").EndsWith("xyz"));
    EXPECT_FALSE(String("abc").EndsWith("z"));
    EXPECT_FALSE(String("").EndsWith("a"));

    EXPECT_TRUE(String("中文").EndsWith("文"));
    EXPECT_FALSE(String("中文").EndsWith("中"));
    EXPECT_FALSE(String("中文").EndsWith("中文a"));
}

TEST(StringBoundary, StartsWithItsOwnStartAndNothing)
{
    EXPECT_TRUE(String("abc").StartsWith("a"));
    EXPECT_TRUE(String("abc").StartsWith("ab"));
    EXPECT_TRUE(String("abc").StartsWith("abc"));

    EXPECT_FALSE(String("abc").StartsWith("abcd"));
    EXPECT_FALSE(String("abc").StartsWith("b"));
    EXPECT_FALSE(String("").StartsWith("a"));

    EXPECT_TRUE(String("中文").StartsWith("中"));
    EXPECT_FALSE(String("中文").StartsWith("文"));
}

TEST(StringBoundary, AStringThatIsNotThere)
{
    String nothing(nullptr);

    // A string that is not there is asked these questions all the time, by
    // callers that did not get an answer. None of them may take the process
    // down, and this used to: reading the first character of nothing.
    EXPECT_TRUE(nothing.IsNull());
    EXPECT_EQ(0, nothing.GetLength());

    EXPECT_TRUE(nothing.Substring(0).IsNull() || nothing.Substring(0).IsEmpty());
    EXPECT_TRUE(nothing.ToUpperCase().IsNull() || nothing.ToUpperCase().IsEmpty());
    EXPECT_TRUE(nothing.ToLowerCase().IsNull() || nothing.ToLowerCase().IsEmpty());
    EXPECT_TRUE(nothing.Trim().IsNull() || nothing.Trim().IsEmpty());
    EXPECT_TRUE(nothing.TrimStart().IsNull() || nothing.TrimStart().IsEmpty());
    EXPECT_TRUE(nothing.TrimEnd().IsNull() || nothing.TrimEnd().IsEmpty());

    // What is at an index of a string that is not there is not a character,
    // and asking for it is allowed to say so rather than to fall over.
    Char c = nothing.GetChar(0);
    (void)c;
    EXPECT_TRUE(nothing.IndexOf("a") < 0);
    EXPECT_TRUE(nothing.IndexOf('a') < 0);
    EXPECT_TRUE(nothing.LastIndexOf("a") < 0);
    EXPECT_TRUE(nothing.Replace("a", "b").IsNull());
    EXPECT_TRUE(nothing.Replace('a', 'b').IsNull());
    EXPECT_FALSE(nothing.Contains("a"));
    EXPECT_FALSE(nothing.StartsWith("a"));
    EXPECT_FALSE(nothing.EndsWith("a"));

    EXPECT_EQ(0, nothing.GetUTF16Length());
    EXPECT_EQ(0, nothing.GetChars().GetLength());
    EXPECT_EQ(0, nothing.GetUTF16Chars().GetLength());

    EXPECT_TRUE(nothing.ToByteIndex(0) < 0);
    EXPECT_TRUE(nothing.ToByteIndex(1) < 0);
    EXPECT_TRUE(nothing.ToCharIndex(0) < 0);
    EXPECT_TRUE(nothing.ToCharIndex(1) < 0);

    nothing.GetHashCode();
}

TEST(StringBoundary, FormatWithNothingToFormat)
{
    // A format that is not there: what comes out is nothing, and not a
    // read of an address that is not there either.
    String formatted = String::Format(nullptr);
    EXPECT_TRUE(formatted.IsNull() || (0 == formatted.GetLength()));
}

TEST(StringBoundary, FormatSomethingLong)
{
    std::string big(4000, 'x');
    String formatted = String::Format("%s", big.c_str());

    EXPECT_EQ(4000, formatted.GetLength());
    EXPECT_STREQ(big.c_str(), formatted.string());
}

//=========================================================================
// StringBuilder: the edges of the buffer
//=========================================================================

TEST(BuilderBoundary, ReverseAscii)
{
    AutoPtr<core::IStringBuilder> builder = MakeBuilder();
    ASSERT_TRUE(nullptr != builder);

    builder->Append(String("abc"));
    EXPECT_EQ(NOERROR, builder->Reverse());
    EXPECT_STREQ("cba", BuiltText(builder).c_str());
}

TEST(BuilderBoundary, ReverseMultibyte)
{
    // Every one of these has characters of more than one byte in them, and
    // the last character of each ends where the text ends.
    const char* texts[] = { "中a", "a中", "中文abc", "a中文b", "中文", "a中b文c" };
    const char* wanted[] = { "a中", "中a", "cba文中", "b文中a", "文中", "c文b中a" };

    for (size_t i = 0;  i < sizeof(texts) / sizeof(texts[0]);  i++) {
        AutoPtr<core::IStringBuilder> builder = MakeBuilder();
        ASSERT_TRUE(nullptr != builder);
        builder->Append(String(texts[i]));
        EXPECT_EQ(NOERROR, builder->Reverse());
        EXPECT_STREQ(wanted[i], BuiltText(builder).c_str()) << texts[i];
    }
}

TEST(BuilderBoundary, ReverseEmptyAndOne)
{
    AutoPtr<core::IStringBuilder> builder = MakeBuilder();
    ASSERT_TRUE(nullptr != builder);

    EXPECT_EQ(NOERROR, builder->Reverse());
    EXPECT_STREQ("", BuiltText(builder).c_str());

    builder->Append(String("中"));
    EXPECT_EQ(NOERROR, builder->Reverse());
    EXPECT_STREQ("中", BuiltText(builder).c_str());
}

TEST(BuilderBoundary, DeleteToTheEndTakesTheRest)
{
    AutoPtr<core::IStringBuilder> builder = MakeBuilder();
    ASSERT_TRUE(nullptr != builder);
    builder->Append(String("abcde"));

    // An end past the last character means the end of the text, and that is
    // what is taken: "abcd" is left, and not "abcde" and not a failure.
    EXPECT_EQ(NOERROR, builder->Delete(4, 10));
    EXPECT_STREQ("abcd", BuiltText(builder).c_str());
}

TEST(BuilderBoundary, DeleteOutOfRangeLeavesTheTextAlone)
{
    // Before the start, and the wrong way round: neither of them is a range
    // this buffer has, so nothing is taken and the text stays as it was.
    const char* text = "abcde";

    AutoPtr<core::IStringBuilder> before = MakeBuilder();
    ASSERT_TRUE(nullptr != before);
    before->Append(String(text));
    ECode ec = before->Delete(-1, 2);
    EXPECT_TRUE(FAILED(ec) || (0 == strcmp(text, BuiltText(before).c_str())));

    AutoPtr<core::IStringBuilder> backwards = MakeBuilder();
    ASSERT_TRUE(nullptr != backwards);
    backwards->Append(String(text));
    ec = backwards->Delete(3, 1);
    EXPECT_TRUE(FAILED(ec) ||
                (0 == strcmp(text, BuiltText(backwards).c_str())));
}

TEST(BuilderBoundary, DeleteCharAtOutOfRange)
{
    AutoPtr<core::IStringBuilder> builder = MakeBuilder();
    ASSERT_TRUE(nullptr != builder);
    builder->Append(String("abc"));

    builder->DeleteCharAt(-1);
    builder->DeleteCharAt(3);
    builder->DeleteCharAt(100);

    EXPECT_STREQ("abc", BuiltText(builder).c_str());
}

TEST(BuilderBoundary, InsertOutOfRange)
{
    AutoPtr<core::IStringBuilder> builder = MakeBuilder();
    ASSERT_TRUE(nullptr != builder);
    builder->Append(String("abc"));

    builder->Insert(-1, String("x"));
    builder->Insert(4, String("x"));
    builder->Insert(100, String("x"));

    EXPECT_STREQ("abc", BuiltText(builder).c_str());
}

TEST(BuilderBoundary, GetAndSetCharOutOfRange)
{
    AutoPtr<core::IStringBuilder> builder = MakeBuilder();
    ASSERT_TRUE(nullptr != builder);
    builder->Append(String("abc"));

    Char c = 0;
    builder->GetCharAt(-1, c);
    builder->GetCharAt(3, c);

    builder->SetCharAt(-1, Char('z'));
    builder->SetCharAt(3, Char('z'));

    EXPECT_STREQ("abc", BuiltText(builder).c_str());
}

TEST(BuilderBoundary, SetLengthAndCapacity)
{
    AutoPtr<core::IStringBuilder> builder = MakeBuilder();
    ASSERT_TRUE(nullptr != builder);
    builder->Append(String("abc"));

    // A length that is not one: negative, and one that would ask for more
    // than there is.
    builder->SetLength(-1);
    EXPECT_STREQ("abc", BuiltText(builder).c_str());

    builder->SetLength(2);
    EXPECT_STREQ("ab", BuiltText(builder).c_str());

    builder->EnsureCapacity(-1);

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, builder->GetCapacity(capacity));
    EXPECT_GE(capacity, 2);
}

TEST(BuilderBoundary, AppendEmptyAndNothing)
{
    AutoPtr<core::IStringBuilder> builder = MakeBuilder();
    ASSERT_TRUE(nullptr != builder);

    EXPECT_EQ(NOERROR, builder->Append(String("")));
    EXPECT_STREQ("", BuiltText(builder).c_str());
    EXPECT_EQ(0, (Integer)BuiltText(builder).size());

    builder->Append(String("a"));
    builder->Append(String(""));
    EXPECT_STREQ("a", BuiltText(builder).c_str());
}

//=========================================================================
// Fuzz: bytes that are not text, given to everything that reads text
//=========================================================================

TEST(StringFuzz, RandomBytesGivenToEverythingThatReadsThem)
{
    // Bytes that are not text at all: cut short in the middle of a
    // character, continuation bytes with nothing to continue, bytes that
    // are not allowed anywhere. Whatever they are, reading them may not
    // read past the end of them, and may not take the process.
    unsigned int seed = 20260919;
    srand(seed);

    char buf[64];
    for (Integer round = 0;  round < 20000;  round++) {
        Integer len = rand() % 48;
        for (Integer i = 0;  i < len;  i++) {
            buf[i] = (char)(rand() & 0xFF);
        }
        buf[len] = '\0';

        String text(buf);
        Integer length = text.GetLength();

        text.Substring(0, length);
        if (length > 1) {
            text.Substring(1, length - 1);
            text.Substring(0, 1);
        }
        text.Substring(length);
        text.GetChar(length / 2);
        text.GetChar(length);
        text.IndexOf("a");
        text.IndexOf("中");
        text.LastIndexOf("a");
        text.Trim();
        text.TrimStart();
        text.TrimEnd();
        text.ToUpperCase();
        text.ToLowerCase();
        text.GetChars();
        text.GetUTF16Chars();
        text.Replace("a", "b");
        text.Contains("ab");
        text.StartsWith("a");
        text.EndsWith("b");
    }
}

TEST(StringFuzz, RandomBytesInABuilder)
{
    unsigned int seed = 20260919;
    srand(seed);

    char buf[32];
    for (Integer round = 0;  round < 5000;  round++) {
        Integer len = rand() % 24;
        for (Integer i = 0;  i < len;  i++) {
            buf[i] = (char)(rand() & 0xFF);
        }
        buf[len] = '\0';

        AutoPtr<core::IStringBuilder> builder;
        ASSERT_EQ(NOERROR, core::CStringBuilder::New(core::IID_IStringBuilder,
                                                     (IInterface**)&builder));
        ASSERT_TRUE(nullptr != builder);

        builder->Append(String(buf));
        builder->Append(String(buf));

        Integer length = 0;
        builder->GetLength(length);

        builder->Reverse();
        builder->Reverse();
        builder->Reverse();

        // Reversing three times is the same as reversing once, and that has
        // to be the text backwards and of the same length.
        Integer afterLength = 0;
        builder->GetLength(afterLength);
        EXPECT_EQ(length, afterLength);

        builder->DeleteCharAt(length / 2);
        builder->Insert(0, String("x"));
        builder->Replace(0, 1, String("y"));

        String text;
        builder->ToString(text);
        text.GetLength();
    }
}

TEST(UuidFuzz, RandomTextGivenToSomethingThatReadsUuids)
{
    unsigned int seed = 20260919;
    srand(seed);

    const char* alphabet = "0123456789abcdef-ABCDEFxyz{}/\\ ";

    char buf[64];
    for (Integer round = 0;  round < 5000;  round++) {
        Integer len = rand() % 48;
        for (Integer i = 0;  i < len;  i++) {
            buf[i] = alphabet[rand() % 30];
        }
        buf[len] = '\0';

        // Whatever it is, it is either a uuid or it is not: what it may not
        // do is be taken for one when it is not, or take the process.
        AutoPtr<util::IUUID> uuid;
        ECode ec = util::CUUID::New(String(buf), util::IID_IUUID,
                                    (IInterface**)&uuid);
        if (SUCCEEDED(ec) && (nullptr != uuid)) {
            String back;
            uuid->ToString(back);
            EXPECT_EQ(36, back.GetLength()) << buf;
        }
    }
}

//=========================================================================
// Math: the numbers where the numbers stop
//=========================================================================

TEST(MathBoundary, AbsOfTheSmallestInteger)
{
    AutoPtr<core::IMath> mathObject;
    ASSERT_EQ(NOERROR,
            core::CMath::New(core::IID_IMath, (IInterface**)&mathObject));
    AutoPtr<core::MathStatic::Class> math =
            core::MathStatic::Class::Probe(mathObject);
    ASSERT_TRUE(nullptr != math);

    Integer absolute = 0;
    ECode ec = math->Abs(core::IInteger::MIN_VALUE, absolute);
    EXPECT_EQ(NOERROR, ec);

    // Of MIN_VALUE there is no positive counterpart in 32 bits, so the
    // answer has to be either MIN_VALUE itself or a reported failure - and
    // not a number that says the absolute of something is below zero.
    Boolean plausible = (absolute == core::IInteger::MIN_VALUE) ||
            (absolute > 0) || FAILED(ec);
    EXPECT_TRUE(plausible) << (int)absolute;
}

TEST(MathBoundary, RoundHalfWay)
{
    AutoPtr<core::IMath> mathObject;
    ASSERT_EQ(NOERROR,
            core::CMath::New(core::IID_IMath, (IInterface**)&mathObject));
    AutoPtr<core::MathStatic::Class> math =
            core::MathStatic::Class::Probe(mathObject);
    ASSERT_TRUE(nullptr != math);

    Long rounded = 0;
    EXPECT_EQ(NOERROR, math->Round(Double(2.5), rounded));
    EXPECT_EQ(3, rounded);

    EXPECT_EQ(NOERROR, math->Round(Double(-2.5), rounded));
    EXPECT_EQ(-2, rounded);

    EXPECT_EQ(NOERROR, math->Round(Double(-2.6), rounded));
    EXPECT_EQ(-3, rounded);
}

TEST(MathBoundary, FloorAndCeilOfNegative)
{
    AutoPtr<core::IMath> mathObject;
    ASSERT_EQ(NOERROR,
            core::CMath::New(core::IID_IMath, (IInterface**)&mathObject));
    AutoPtr<core::MathStatic::Class> math =
            core::MathStatic::Class::Probe(mathObject);
    ASSERT_TRUE(nullptr != math);

    Double floored = 0.0;
    EXPECT_EQ(NOERROR, math->Floor(Double(-2.1), floored));
    EXPECT_DOUBLE_EQ(-3.0, floored);

    Double ceiling = 0.0;
    EXPECT_EQ(NOERROR, math->Ceil(Double(-2.1), ceiling));
    EXPECT_DOUBLE_EQ(-2.0, ceiling);
}

TEST(MathBoundary, SqrtOfNegativeIsNotANumber)
{
    AutoPtr<core::IMath> mathObject;
    ASSERT_EQ(NOERROR,
            core::CMath::New(core::IID_IMath, (IInterface**)&mathObject));
    AutoPtr<core::MathStatic::Class> math =
            core::MathStatic::Class::Probe(mathObject);
    ASSERT_TRUE(nullptr != math);

    Double root = 0.0;
    ECode ec = math->Sqrt(Double(-1.0), root);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(isnan(root)) << root;
}

TEST(MathBoundary, PowCorners)
{
    AutoPtr<core::IMath> mathObject;
    ASSERT_EQ(NOERROR,
            core::CMath::New(core::IID_IMath, (IInterface**)&mathObject));
    AutoPtr<core::MathStatic::Class> math =
            core::MathStatic::Class::Probe(mathObject);
    ASSERT_TRUE(nullptr != math);

    Double power = 0.0;
    EXPECT_EQ(NOERROR, math->Pow(Double(0.0), Double(0.0), power));
    EXPECT_DOUBLE_EQ(1.0, power);

    EXPECT_EQ(NOERROR, math->Pow(Double(-1.0), Double(0.5), power));
    EXPECT_TRUE(isnan(power)) << power;
}

//=========================================================================
// BitSet: the bits that are not there
//=========================================================================

TEST(BitSetBoundary, NegativeBitIsRefusedAndTheSetGrowsOtherwise)
{
    AutoPtr<util::IBitSet> bits;
    ASSERT_EQ(NOERROR, util::CBitSet::New(Integer(64), util::IID_IBitSet,
                                          (IInterface**)&bits));
    ASSERT_TRUE(nullptr != bits);

    // A bit before the first one is not a bit. Ones past the end are what a
    // set of bits does: it grows to hold them.
    EXPECT_TRUE(FAILED(bits->Set(Integer(-1))));
    EXPECT_TRUE(FAILED(bits->Clear(Integer(-1))));
    EXPECT_TRUE(FAILED(bits->Flip(Integer(-1))));

    Boolean bit = false;
    EXPECT_TRUE(FAILED(bits->Get(Integer(-1), bit)));

    EXPECT_EQ(NOERROR, bits->Set(Integer(64)));
    EXPECT_EQ(NOERROR, bits->Set(Integer(1000)));

    Integer count = 0;
    EXPECT_EQ(NOERROR, bits->Cardinality(count));
    EXPECT_EQ(2, count);

    EXPECT_EQ(NOERROR, bits->Get(Integer(64), bit));
    EXPECT_TRUE(bit);
    EXPECT_EQ(NOERROR, bits->Get(Integer(1000), bit));
    EXPECT_TRUE(bit);

    // And what was set is what is not set after being cleared.
    EXPECT_EQ(NOERROR, bits->Clear(Integer(1000)));
    EXPECT_EQ(NOERROR, bits->Cardinality(count));
    EXPECT_EQ(1, count);
}

TEST(BitSetBoundary, EmptySet)
{
    AutoPtr<util::IBitSet> bits;
    ECode ec = util::CBitSet::New(Integer(0), util::IID_IBitSet,
                                  (IInterface**)&bits);
    if (FAILED(ec) || (nullptr == bits)) {
        // A set of no bits is not a thing this has to make; saying so is
        // enough.
        return;
    }

    Boolean bit = true;
    bits->Get(Integer(0), bit);

    Integer count = -1;
    EXPECT_EQ(NOERROR, bits->Cardinality(count));
    EXPECT_EQ(0, count);
}

//=========================================================================
// UUID: the strings that are not one
//=========================================================================

TEST(UuidBoundary, FromStringRejectsWhatIsNotAUuid)
{
    // A group of another width is not one of these: java takes the text apart
    // at the dashes and reads each of the five pieces, so a piece of eleven or
    // thirteen digits is read, and so is a text with a dash behind its last
    // piece. What is not read is a text that does not come apart into five
    // pieces, or one whose pieces are no hexadecimal numbers.
    const char* notUuids[] = {
        "",
        "-",
        "not-a-uuid",
        "00000000-0000-0000-0000-00000000000g",     // not a hex digit
        "0000000000000000000000000000000000",        // no dashes
        "{00000000-0000-0000-0000-000000000000}",    // braces
        "00000000-0000-0000-0000-000000000000 extra",
        "------------------------------------",
        "ZZZZZZZZ-ZZZZ-ZZZZ-ZZZZ-ZZZZZZZZZZZZ",
    };

    for (size_t i = 0;  i < sizeof(notUuids) / sizeof(notUuids[0]);  i++) {
        AutoPtr<util::IUUID> uuid;
        ECode ec = util::CUUID::New(String(notUuids[i]), util::IID_IUUID,
                                    (IInterface**)&uuid);
        EXPECT_TRUE(FAILED(ec) || (nullptr == uuid)) << notUuids[i];
    }
}

TEST(UuidBoundary, FromStringTakesOneAndGivesItBack)
{
    const char* text = "01234567-89ab-cdef-0123-456789abcdef";

    AutoPtr<util::IUUID> uuid;
    ASSERT_EQ(NOERROR, util::CUUID::New(String(text), util::IID_IUUID,
                                        (IInterface**)&uuid));
    ASSERT_TRUE(nullptr != uuid);

    String back;
    ASSERT_EQ(NOERROR, uuid->ToString(back));
    EXPECT_STREQ(text, back.string());
}

TEST(UuidBoundary, PrintingGives36CharactersAndReadsBack)
{
    const char* texts[] = {
        "00000000-0000-0000-0000-000000000001",
        "01234567-89ab-cdef-0123-456789abcdef",
        "ffffffff-ffff-ffff-ffff-ffffffffffff"
    };

    for (size_t i = 0;  i < sizeof(texts) / sizeof(texts[0]);  i++) {
        AutoPtr<util::IUUID> uuid;
        ASSERT_EQ(NOERROR, util::CUUID::New(String(texts[i]), util::IID_IUUID,
                                            (IInterface**)&uuid)) << texts[i];
        ASSERT_TRUE(nullptr != uuid);

        String back;
        ASSERT_EQ(NOERROR, uuid->ToString(back));
        EXPECT_EQ(36, back.GetLength()) << texts[i];
        EXPECT_STREQ(texts[i], back.string());

        // And what it printed is a uuid that can be made again.
        AutoPtr<util::IUUID> again;
        EXPECT_EQ(NOERROR, util::CUUID::New(back, util::IID_IUUID,
                                            (IInterface**)&again));
        EXPECT_TRUE(nullptr != again) << texts[i];
    }
}

//=========================================================================
// Metadata: what a component says about itself
//=========================================================================

// The metadata is asked for by component, and a coclass knows the component
// it belongs to: that is what is looked up here, and not the coclass itself.
static ComponentID ComponentIdOf(
    const CoclassID& cid)
{
    if (nullptr != cid.mCid) {
        return *cid.mCid;
    }

    ComponentID componentId;
    memcpy(&componentId.mUuid, &cid.mUuid, sizeof(UUID));
    componentId.mUri = nullptr;
    return componentId;
}

TEST(MetadataProperty, TheSameComponentSaysTheSameThingTwice)
{
    // Asked twice about the same component, the answer is the same: the
    // metadata is one thing that is found again, and not a thing that is
    // made anew each time and may differ from the last.
    AutoPtr<IMetaComponent> one;
    AutoPtr<IMetaComponent> two;
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(ComponentIdOf(core::CID_CStringBuilder), nullptr, one));
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(ComponentIdOf(core::CID_CStringBuilder), nullptr, two));
    ASSERT_TRUE(nullptr != one);
    ASSERT_TRUE(nullptr != two);

    String nameOne;
    String nameTwo;
    ASSERT_EQ(NOERROR, one->GetName(nameOne));
    ASSERT_EQ(NOERROR, two->GetName(nameTwo));
    EXPECT_STREQ(nameOne.string(), nameTwo.string());

    ComponentID cidOne;
    ComponentID cidTwo;
    ASSERT_EQ(NOERROR, one->GetComponentID(cidOne));
    ASSERT_EQ(NOERROR, two->GetComponentID(cidTwo));
    EXPECT_TRUE(cidOne == cidTwo);

    Integer numberOne = -1;
    Integer numberTwo = -2;
    ASSERT_EQ(NOERROR, one->GetCoclassNumber(numberOne));
    ASSERT_EQ(NOERROR, two->GetCoclassNumber(numberTwo));
    EXPECT_EQ(numberOne, numberTwo);
    EXPECT_GT(numberOne, 0);
}

TEST(MetadataBoundary, CoclassesCountedAndLookedUpBothWays)
{
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(ComponentIdOf(core::CID_CStringBuilder), nullptr,
                                              component));
    ASSERT_TRUE(nullptr != component);

    // What is counted is what is given: a number that says more than the
    // list holds, or fewer, is a list that cannot be walked to its end.
    Integer number = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(number));
    EXPECT_GT(number, 0);

    // The array is filled into what the caller hands over, so it is made
    // the size of what is said to be there.
    Array<IMetaCoclass*> all(number);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(all));
    EXPECT_EQ(number, all.GetLength());

    for (Integer i = 0;  i < all.GetLength();  i++) {
        EXPECT_TRUE(nullptr != all[i]) << i;
    }

    AutoPtr<IMetaCoclass> byCid;
    ASSERT_EQ(NOERROR, component->GetCoclass(core::CID_CStringBuilder, byCid));
    ASSERT_TRUE(nullptr != byCid);

    CoclassID cid;
    ASSERT_EQ(NOERROR, byCid->GetCoclassID(cid));
    EXPECT_TRUE(cid == core::CID_CStringBuilder);

    // And what it is called, together with where it lives, is what it
    // answers to.
    String name;
    String space;
    ASSERT_EQ(NOERROR, byCid->GetName(name));
    ASSERT_EQ(NOERROR, byCid->GetNamespace(space));
    ASSERT_TRUE(nullptr != name.string());
    ASSERT_TRUE(nullptr != space.string());

    String fullName = String::Format("%s::%s", space.string(), name.string());
    AutoPtr<IMetaCoclass> byName;
    ASSERT_EQ(NOERROR, component->GetCoclass(fullName, byName));
    ASSERT_TRUE(nullptr != byName) << fullName.string();

    CoclassID cidAgain;
    ASSERT_EQ(NOERROR, byName->GetCoclassID(cidAgain));
    EXPECT_TRUE(cidAgain == core::CID_CStringBuilder);

    // A coclass that is not there: not found, and not something else given
    // in its place.
    AutoPtr<IMetaCoclass> missing;
    ECode ec = component->GetCoclass(String("NoSuchCoclassAnywhere"), missing);
    EXPECT_TRUE(FAILED(ec) || (nullptr == missing));
}

TEST(MetadataConcurrent, MetadataAskedForFromManyThreads)
{
    std::atomic<Integer> wrong(0);

    std::vector<std::thread> workers;
    for (Integer t = 0;  t < 8;  t++) {
        workers.push_back(std::thread([&wrong]() {
            for (Integer i = 0;  i < 200;  i++) {
                AutoPtr<IMetaComponent> component;
                if (FAILED(CoGetComponentMetadata(ComponentIdOf(core::CID_CStringBuilder), nullptr,
                                                  component)) ||
                        (nullptr == component)) {
                    wrong.fetch_add(1);
                    continue;
                }
                String name;
                Integer number = 0;
                component->GetName(name);
                component->GetCoclassNumber(number);
                if (number <= 0) {
                    wrong.fetch_add(1);
                }
            }
        }));
    }
    for (size_t i = 0;  i < workers.size();  i++) {
        workers[i].join();
    }

    EXPECT_EQ(0, wrong.load());
}

TEST(CoreUtilsUnbox, NothingHandedOverIsAnsweredWithNothing)
{
    /**
     * Unboxing is what is done to a value that came back from somewhere a
     * caller cannot see into: out of a map, out of an argument list, out of
     * an array that was handed over. Whether there was anything there is
     * exactly what the caller does not know, and "there was nothing" has to
     * be answered with the value that is nothing - not by reading what is
     * not there.
     *
     * The two overloads that unbox a text and an array have always answered
     * it that way. The five that unbox a single value did not.
     */
    EXPECT_EQ(0, CoreUtils::Unbox((IChar*)nullptr));
    EXPECT_FALSE(CoreUtils::Unbox((IBoolean*)nullptr));
    EXPECT_EQ(0, CoreUtils::Unbox((IInteger*)nullptr));
    EXPECT_EQ(0L, CoreUtils::Unbox((ILong*)nullptr));
    EXPECT_EQ(0.0, CoreUtils::Unbox((IDouble*)nullptr));

    /**
     * And what was handed over still comes back out: the answer for nothing
     * is not an answer for everything.
     */
    AutoPtr<IInteger> seven;
    ASSERT_EQ(NOERROR, como::core::CInteger::New(7, IID_IInteger,
                                                 (IInterface**)&seven));
    ASSERT_TRUE(nullptr != seven);
    EXPECT_EQ(7, CoreUtils::Unbox((IInteger*)seven));
}

int main(
    int argc,
    char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * A thread made in a group that is not there, and a group made in a group
 * that is not there. A thread is counted in its group before it is started,
 * and a group is asked what its highest priority is and is added to the
 * group it is made in: none of that can be asked of a group that is not
 * there, and both used to ask before looking at whether there was one.
 */
TEST(ThreadBoundary, MadeInAGroupThatIsNotThere)
{
    AutoPtr<como::core::IThread> thread;
    EXPECT_NE(NOERROR, como::core::CThread::New(
            nullptr, String("t"), 5, false,
            como::core::IID_IThread, (IInterface**)&thread));
    EXPECT_EQ(nullptr, thread.Get());
}

TEST(ThreadGroupBoundary, MadeInAGroupThatIsNotThere)
{
    AutoPtr<como::core::IThreadGroup> group;
    EXPECT_NE(NOERROR, como::core::CThreadGroup::New(
            nullptr, String("g"),
            como::core::IID_IThreadGroup, (IInterface**)&group));
    EXPECT_EQ(nullptr, group.Get());
}

/**
 * What money a country uses is something asked of the country, not something
 * every country is assumed to share. It used to be answered without asking:
 * whatever country was named, the answer given was the same three letters,
 * because the answer had been written down and the asking left out - left out
 * on purpose, while looking into something else, and then kept.
 */
TEST(Currency, WhatEveryCountryIsAnsweredWithTheSameMoney)
{
    AutoPtr<ILocale> japan;
    ASSERT_EQ(NOERROR, CLocale::New(String("ja"), String("JP"), IID_ILocale,
                                    (IInterface**)&japan));
    ASSERT_NE(nullptr, japan.Get());

    AutoPtr<IDecimalFormatSymbols> dfs;
    ASSERT_EQ(NOERROR, CDecimalFormatSymbols::New(japan, IID_IDecimalFormatSymbols,
                                                 (IInterface**)&dfs));
    ASSERT_NE(nullptr, dfs.Get());

    String symbol;
    ASSERT_EQ(NOERROR, dfs->GetInternationalCurrencySymbol(symbol));

    ASSERT_FALSE(symbol.IsNull());
    EXPECT_STREQ("JPY", symbol.string());

    /**
     * One country answered rightly proves little: it would also be answered
     * rightly by an answer that never changes. What has to be shown is that
     * the answer changes with the country it is asked about.
     */
    static const char* const asked[][3] = {
        {"ja", "JP", "JPY"},
        {"en", "US", "USD"},
        {"de", "DE", "EUR"},
        {"en", "GB", "GBP"},
    };

    for (size_t i = 0; i < sizeof(asked) / sizeof(asked[0]); i++) {
        AutoPtr<ILocale> home;
        ASSERT_EQ(NOERROR, CLocale::New(String(asked[i][0]), String(asked[i][1]),
                                        IID_ILocale, (IInterface**)&home));
        ASSERT_NE(nullptr, home.Get());

        AutoPtr<IDecimalFormatSymbols> symbols;
        ASSERT_EQ(NOERROR, CDecimalFormatSymbols::New(home, IID_IDecimalFormatSymbols,
                                                     (IInterface**)&symbols));
        ASSERT_NE(nullptr, symbols.Get());

        String answer;
        ASSERT_EQ(NOERROR, symbols->GetInternationalCurrencySymbol(answer));
        ASSERT_FALSE(answer.IsNull());
        EXPECT_STREQ(asked[i][2], answer.string())
            << "asked about " << asked[i][1];
    }
}

/**
 * The names of the time zones are kept for five languages at a time, and are
 * made when a language asks rather than held for every language there is.
 * Two are made when the table is first set up - the language of the country
 * this was written in, and whatever the machine says it speaks - and the rest
 * are made on being asked for.
 *
 * More languages than can be kept are asked for here, which turns those first
 * two out. What comes back afterwards cannot, then, be what was put there at
 * the start: it has to be made again on the asking. What is asked of it is
 * that it answers whichever language is named, and names each zone.
 */
TEST(TimeZoneNames, ALanguageTheTableWasNotMadeWith)
{
    // Six languages: more than the five the table keeps, so that by the end
    // of it the two it was made with have been turned out.
    static const char* const asked[][2] = {
        {"ja", "JP"}, {"de", "DE"}, {"fr", "FR"},
        {"es", "ES"}, {"it", "IT"}, {"ru", "RU"},
    };

    for (size_t i = 0; i < sizeof(asked) / sizeof(asked[0]); i++) {
        AutoPtr<ILocale> home;
        ASSERT_EQ(NOERROR, CLocale::New(String(asked[i][0]), String(asked[i][1]),
                                        IID_ILocale, (IInterface**)&home));
        ASSERT_NE(nullptr, home.Get());

        AutoPtr<IDateFormatSymbols> symbols;
        ASSERT_EQ(NOERROR, CDateFormatSymbols::New(home, IID_IDateFormatSymbols,
                                                  (IInterface**)&symbols));
        ASSERT_NE(nullptr, symbols.Get());

        Array<Array<String>>* zoneStrings = nullptr;
        ASSERT_EQ(NOERROR, symbols->GetZoneStrings(&zoneStrings))
            << "asked about " << asked[i][1];
        ASSERT_NE(nullptr, zoneStrings) << "asked about " << asked[i][1];

        // Several hundred zones, each named by its Olson id in the first of
        // its five columns.
        EXPECT_LT(0, zoneStrings->GetLength()) << "asked about " << asked[i][1];
        if (zoneStrings->GetLength() > 0) {
            Array<String> first = (*zoneStrings)[0];
            ASSERT_LE(1, first.GetLength());
            EXPECT_LT(0, first[0].GetLength()) << "asked about " << asked[i][1];
        }
        delete zoneStrings;
    }
}

/**
 * Every coclass factory answers through the same last thing it is handed: a
 * place to put what it made. Fifty-five of them ask first whether there is
 * such a place; a handful do not, and write into it without looking. Being
 * handed no place at all is the plainest thing that can happen to such a
 * factory, and it has to be answered with an error - not with a crash.
 */
TEST(CoclassFactory, GivenNoPlaceToAnswerInto)
{
    // What is asked for here is an error and not a crash. Which error is not
    // pinned down: an output argument has no counterpart in Java, so nothing
    // there says what it ought to be, and the code returned for it lives in
    // more than one namespace under the same name.
    EXPECT_TRUE(FAILED(CBigInteger::New(String("123"), IID_IBigInteger,
                                        nullptr)));
    EXPECT_TRUE(FAILED(CLocale::New(String("ja"), String("JP"), IID_ILocale,
                                    nullptr)));

    // The same two, asked the ordinary way, still answer - so what is being
    // checked above is the refusing, not some other thing going wrong earlier.
    AutoPtr<IInterface> made;
    EXPECT_EQ(NOERROR, CBigInteger::New(String("123"), IID_IBigInteger,
                                        (IInterface**)&made));
    EXPECT_NE(nullptr, made.Get());

    AutoPtr<IInterface> home;
    EXPECT_EQ(NOERROR, CLocale::New(String("ja"), String("JP"), IID_ILocale,
                                    (IInterface**)&home));
    EXPECT_NE(nullptr, home.Get());
}

TEST(CoclassFactory, TheOtherFactoriesGivenNoPlaceToAnswerInto)
{
    EXPECT_TRUE(FAILED(CTreeSet::New(IID_ISet, nullptr)));
    EXPECT_TRUE(FAILED(CSecureRandom::New(IID_ISecureRandom, nullptr)));
    EXPECT_TRUE(FAILED(CDateFormatField::New(IID_IDateFormatField, nullptr)));
    EXPECT_TRUE(FAILED(CSimpleTimeZone::New(0, String("GMT"), IID_ITimeZone,
                                            nullptr)));
}

/**
 * What a null argument is answered with.
 *
 * Java answers a null argument with a NullPointerException, and these are
 * ports of methods that say so in so many words: URI.resolve and URI.relativize
 * both carry the comment "check if child if opaque first so that NPE is thrown
 * if child is null", and StringJoiner.merge opens with
 * Objects.requireNonNull(other). URI.compareTo simply reads the other one.
 *
 * What answered them here was a macro written for output arguments - places to
 * put the answer - where Java has no counterpart at all, and it answers
 * IllegalArgumentException. On an input that is the wrong thing to say.
 */
TEST(NullArgument, AnsweredWithTheRightRefusal)
{
    AutoPtr<IInterface> uriObj;
    ASSERT_EQ(NOERROR, CURI::New(String("http://host/a"), IID_IURI,
                                 (IInterface**)&uriObj));
    AutoPtr<IURI> uri = IURI::Probe(uriObj);
    ASSERT_TRUE(nullptr != uri.Get());

    Integer cmp = 0;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              uri->CompareTo(nullptr, cmp));

    AutoPtr<IURI> relative, resolved;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              uri->Relativize(nullptr, relative));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              uri->Resolve(nullptr, resolved));

    AutoPtr<IInterface> delimObj;
    ASSERT_EQ(NOERROR, CString::New(String(","), IID_ICharSequence,
                                    (IInterface**)&delimObj));
    AutoPtr<ICharSequence> delim = ICharSequence::Probe(delimObj);
    ASSERT_TRUE(nullptr != delim.Get());

    AutoPtr<IInterface> joinerObj;
    ASSERT_EQ(NOERROR, CStringJoiner::New(delim, IID_IStringJoiner,
                                          (IInterface**)&joinerObj));
    AutoPtr<IStringJoiner> joiner = IStringJoiner::Probe(joinerObj);
    ASSERT_TRUE(nullptr != joiner.Get());

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, joiner->Merge(nullptr));

    // And the same calls, made properly, are still answered: what was changed
    // is what a null is refused with, not that it is refused.
    EXPECT_EQ(NOERROR, uri->CompareTo(uri, cmp));
    EXPECT_EQ(0, cmp);
    EXPECT_EQ(NOERROR, joiner->Merge(joiner));
}

/**
 * StringBuffer and StringBuilder can be asked to start out as a copy of a
 * CharSequence. Java reads its length first thing - StringBuffer.java:157 and
 * StringBuilder.java:126 both say seq.length() - so being handed no sequence
 * at all is answered with a NullPointerException there.
 */
TEST(NullArgument, AskedToStartFromASequenceThatIsNotThere)
{
    AutoPtr<IInterface> bufferObj;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              CStringBuffer::New(nullptr, IID_IStringBuffer,
                                 (IInterface**)&bufferObj));

    AutoPtr<IInterface> builderObj;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              CStringBuilder::New(nullptr, IID_IStringBuilder,
                                  (IInterface**)&builderObj));

    // And starting from a sequence that is there still works.
    AutoPtr<IInterface> seqObj;
    ASSERT_EQ(NOERROR, CString::New(String("abc"), IID_ICharSequence,
                                    (IInterface**)&seqObj));
    AutoPtr<ICharSequence> seq = ICharSequence::Probe(seqObj);
    ASSERT_TRUE(nullptr != seq.Get());

    AutoPtr<IInterface> made;
    EXPECT_EQ(NOERROR, CStringBuffer::New(seq, IID_IStringBuffer,
                                          (IInterface**)&made));
    EXPECT_NE(nullptr, made.Get());
}

/**
 * printStackTrace is handed something to print to. Java locks on it -
 * Throwable.java:646 says synchronized (s.lock()), and WrappedPrintStream
 * answers with the stream itself - so being handed nothing at all is a
 * NullPointerException there.
 *
 * These two used to answer with E_POINTER_NULL_EXCEPTION, which is the
 * runtime's own code for a null pointer (como/runtime/comoerror.h:79, 0x12)
 * rather than the one libcore answers Java's NullPointerException with
 * (0x80010102). They are not the same number, and callers can tell.
 */
TEST(NullArgument, StackTraceHandedNothingToPrintTo)
{
    AutoPtr<IInterface> stObj;
    ASSERT_EQ(NOERROR, CStackTrace::New(String("boom"), IID_IStackTrace,
                                        (IInterface**)&stObj));
    AutoPtr<IStackTrace> st = IStackTrace::Probe(stObj);
    ASSERT_TRUE(nullptr != st.Get());

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              st->PrintStackTrace((IPrintStream*)nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              st->PrintStackTrace((IPrintWriter*)nullptr));

    // And given somewhere to print to, both still answer.
    AutoPtr<IInterface> bosObj;
    ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
                                                   (IInterface**)&bosObj));
    AutoPtr<IOutputStream> bos = IOutputStream::Probe(bosObj);
    ASSERT_TRUE(nullptr != bos.Get());

    AutoPtr<IInterface> psObj;
    ASSERT_EQ(NOERROR, CPrintStream::New(bos, IID_IPrintStream,
                                         (IInterface**)&psObj));
    AutoPtr<IPrintStream> ps = IPrintStream::Probe(psObj);
    ASSERT_TRUE(nullptr != ps.Get());
    EXPECT_EQ(NOERROR, st->PrintStackTrace(ps));

    AutoPtr<IInterface> pwObj;
    ASSERT_EQ(NOERROR, CPrintWriter::New(bos, IID_IPrintWriter,
                                         (IInterface**)&pwObj));
    AutoPtr<IPrintWriter> pw = IPrintWriter::Probe(pwObj);
    ASSERT_TRUE(nullptr != pw.Get());
    EXPECT_EQ(NOERROR, st->PrintStackTrace(pw));
}
