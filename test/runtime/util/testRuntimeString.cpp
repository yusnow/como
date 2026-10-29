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
//
// String, when the source of an assignment or an append is the String's own
// bytes.
//
// `str += str`, `str = str.string()` and `str += str.string()` all make the
// operator read from the buffer it is about to resize, move or release:
//
//   operator+=(const String&) asked other.GetByteLength() AFTER LockBuffer()
//   had already grown the buffer, so it appended twice as many bytes as it
//   owned (memcpy-param-overlap, and 63 bytes past the end of a 153-byte
//   region for a 64-character String);
//
//   operator=(const char*) released the buffer first and then called
//   strlen() on the pointer into it (heap-use-after-free, READ of size 9).
//
// Both answer the right characters only by accident once the bytes have been
// freed or moved, which is why what these cases assert is not only the value:
// under AddressSanitizer each of them failed by aborting the process before
// the fix.  See docs/ai/known-issues.md.

#include <gtest/gtest.h>

#include <comosp.h>
#include <comostring.h>

#include <string>

using namespace como;

static std::string Repeated(
    /* [in] */ const char* what,
    /* [in] */ int times)
{
    std::string s;
    for (int i = 0;  i < times;  i++) {
        s += what;
    }
    return s;
}

// str += str: the source IS the destination.
TEST(StringSelfReference, AStringAppendedToItselfComesOutTwice)
{
    String str("abcdefgh");

    str += str;

    EXPECT_EQ(16, str.GetByteLength());
    EXPECT_STREQ("abcdefghabcdefgh", str.string());
}

// A String long enough that LockBuffer() has to move or grow the buffer.
TEST(StringSelfReference, ALongStringAppendedToItselfComesOutTwice)
{
    std::string text(64, 'x');
    String str(text.c_str());

    str += str;

    EXPECT_EQ(128, str.GetByteLength());
    EXPECT_STREQ(Repeated(text.c_str(), 2).c_str(), str.string());
}

// Doing it twice in a row: the second append reads a buffer that the first
// one has just built.
TEST(StringSelfReference, AStringAppendedToItselfTwiceComesOutFourTimes)
{
    String str("abc");

    str += str;
    str += str;

    EXPECT_EQ(12, str.GetByteLength());
    EXPECT_STREQ("abcabcabcabc", str.string());
}

// str = str.string(): the bytes are released before they are read.
TEST(StringSelfReference, AStringAssignedItsOwnBytesKeepsThem)
{
    String str("abcdefgh");

    str = str.string();

    EXPECT_EQ(8, str.GetByteLength());
    EXPECT_STREQ("abcdefgh", str.string());
}

// str += str.string(): LockBuffer() may move the buffer the pointer points
// into.
TEST(StringSelfReference, AStringAppendedItsOwnBytesComesOutTwice)
{
    String str("abcdefgh");

    str += str.string();

    EXPECT_EQ(16, str.GetByteLength());
    EXPECT_STREQ("abcdefghabcdefgh", str.string());
}

// A pointer that points into the middle of our own buffer rather than at its
// first byte.  The assignment must copy those bytes out before releasing.
TEST(StringSelfReference, AStringAssignedAPointerIntoItsOwnBytesKeepsWhatItPointsAt)
{
    String str("abcdefgh");

    str = str.string() + 3;

    EXPECT_EQ(5, str.GetByteLength());
    EXPECT_STREQ("defgh", str.string());
}

// The same through an append.
TEST(StringSelfReference, AStringAppendedAPointerIntoItsOwnBytesKeepsWhatItPointsAt)
{
    String str("abcdefgh");

    str += (str.string() + 3);

    EXPECT_EQ(13, str.GetByteLength());
    EXPECT_STREQ("abcdefghdefgh", str.string());
}

// Guard against the fix itself: appending somebody else's String, and
// assigning a literal, must still do what they always did.
TEST(StringSelfReference, AStringThatIsNotItsOwnSourceIsUnchanged)
{
    String str("abc");
    String other("def");

    str += other;
    EXPECT_STREQ("abcdef", str.string());

    str = "ghi";
    EXPECT_STREQ("ghi", str.string());

    const char* literal = "jkl";
    str += literal;
    EXPECT_STREQ("ghijkl", str.string());
}

// Empty and one-character Strings take the early-return paths of both
// operators; make sure self-reference there is harmless too.
TEST(StringSelfReference, AnEmptyStringGivenItselfStaysEmpty)
{
    String empty("");

    empty += empty;
    EXPECT_TRUE(empty.IsEmpty());

    empty = empty.string();
    EXPECT_TRUE(empty.IsEmpty());

    String one("z");
    one += one;
    EXPECT_STREQ("zz", one.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/*--------------------------------------------------------------------------
 * The searching family: indexOf, lastIndexOf, startsWith, endsWith, contains.
 *
 * The rows are java's own answers, with the text "abcabc", and they single out
 * the two places where a search is not a plain comparison of characters:
 *
 *   - the needle that is nothing at all. java answers 0 for indexOf(""), 6 for
 *     lastIndexOf(""), true for startsWith("") and contains(""), and it puts
 *     the answer of indexOf("", n) at n or at the end of the text, whichever
 *     comes first - so "abcabc".indexOf("", 9) is 6, not -1;
 *   - a place before the start. java reads indexOf(c, -5) as indexOf(c, 0),
 *     while lastIndexOf(c, -1) is -1 and startsWith("", -1) is false.
 *
 * Both were answered the other way round here: a needle of nothing was "not
 * found", and a place before the start answered "not found" as well.
 *------------------------------------------------------------------------*/

/** One text, one needle, and what java answers for each of the six questions. */
struct ASearch {
    const char* mText;
    const char* mNeedle;
    Integer mIndexOf;
    Integer mLastIndexOf;
    Boolean mStartsWith;
    Boolean mEndsWith;
    Boolean mContains;
};

static const ASearch THE_SEARCHES[] = {
    { "abcabc", "",     0,  6, true,  true,  true  },
    { "abcabc", "abc",  0,  3, true,  true,  true  },
    { "abcabc", "cab",  2,  2, false, false, true  },
    { "abcabc", "bc",   1,  4, false, true,  true  },
    { "abcabc", "zz",  -1, -1, false, false, false },
    { "abcabc", "abcabc", 0, 0, true, true, true  },
    { "abcabc", "abcabcx", -1, -1, false, false, false },
    { "",       "",     0,  0, true,  true,  true  },
    { "",       "a",   -1, -1, false, false, false },
};

TEST(StringSearch, WhatJavaAnswersForEachNeedle)
{
    const size_t rows = sizeof(THE_SEARCHES) / sizeof(THE_SEARCHES[0]);
    for (size_t row = 0;  row < rows;  row++) {
        const ASearch& one = THE_SEARCHES[row];
        String text(one.mText);
        String needle(one.mNeedle);

        EXPECT_EQ(one.mIndexOf, text.IndexOf(needle))
                << "indexOf(\"" << one.mNeedle << "\") of \"" << one.mText << "\"";
        EXPECT_EQ(one.mLastIndexOf, text.LastIndexOf(needle))
                << "lastIndexOf(\"" << one.mNeedle << "\") of \"" << one.mText << "\"";
        EXPECT_EQ(one.mStartsWith, text.StartsWith(needle))
                << "startsWith(\"" << one.mNeedle << "\") of \"" << one.mText << "\"";
        EXPECT_EQ(one.mEndsWith, text.EndsWith(needle))
                << "endsWith(\"" << one.mNeedle << "\") of \"" << one.mText << "\"";
        EXPECT_EQ(one.mContains, text.Contains(needle))
                << "contains(\"" << one.mNeedle << "\") of \"" << one.mText << "\"";
    }
}

/**
 * A place before the start, and a place past the end.
 *
 * java reads a negative place as the start of the text for indexOf, so
 * "abcabc".indexOf('b', -5) is 1; for lastIndexOf a place before the start is
 * -1, because there is nothing before the start to search back from.
 */
TEST(StringSearch, WhatJavaAnswersForAPlaceBeforeTheStart)
{
    String text("abcabc");

    EXPECT_EQ(1, text.IndexOf('b', -5)) << "indexOf('b', -5)";
    EXPECT_EQ(-1, text.IndexOf('b', 9)) << "indexOf('b', 9)";
    EXPECT_EQ(-1, text.LastIndexOf('b', -1)) << "lastIndexOf('b', -1)";
    EXPECT_EQ(4, text.LastIndexOf('b', 9)) << "lastIndexOf('b', 9)";

    /* The needle that is nothing follows the same rule. */
    EXPECT_EQ(0, text.IndexOf(String(""), -5)) << "indexOf(\"\", -5)";
    EXPECT_EQ(6, text.IndexOf(String(""), 9)) << "indexOf(\"\", 9)";
    EXPECT_EQ(-1, text.LastIndexOf(String(""), -1)) << "lastIndexOf(\"\", -1)";
    EXPECT_EQ(6, text.LastIndexOf(String(""), 9)) << "lastIndexOf(\"\", 9)";

    /* Past the end is past the end, even for a needle of nothing. */
    EXPECT_FALSE(text.StartsWith(String(""), 9)) << "startsWith(\"\", 9)";
    EXPECT_FALSE(text.StartsWith(String(""), -1)) << "startsWith(\"\", -1)";
    EXPECT_TRUE(text.StartsWith(String(""), 6)) << "startsWith(\"\", 6)";
}

/**
 * Places are counted in characters, not in bytes, which is where a search that
 * walked the bytes instead would answer something else: the text below is
 * six characters and ten bytes.
 */
static const char THE_IDEOGRAPHS[] = "\xe4\xb8\xad\xe6\x96\x87";   /* U+4E2D U+6587 */
static const char THE_WHOLE_TEXT[] = "ab\xe4\xb8\xad\xe6\x96\x87" "cd";

TEST(StringSearch, APlaceIsCountedInCharactersNotBytes)
{
    String text(THE_WHOLE_TEXT);
    String ideographs(THE_IDEOGRAPHS);

    EXPECT_EQ(6, text.GetLength());
    EXPECT_EQ(10, text.GetByteLength());

    EXPECT_EQ(2, text.IndexOf(ideographs)) << "indexOf of the first ideograph";
    EXPECT_EQ(4, text.IndexOf('c')) << "indexOf('c')";
    EXPECT_EQ(5, text.LastIndexOf('d')) << "lastIndexOf('d')";
    EXPECT_EQ(6, text.IndexOf(String(""), 99)) << "indexOf(\"\", 99)";
    EXPECT_TRUE(text.Contains(ideographs));
    EXPECT_TRUE(text.StartsWith(ideographs, 2));
    EXPECT_FALSE(text.StartsWith(ideographs));
}

/*--------------------------------------------------------------------------
 * The rest of what java's String promises, ported from the cases Android
 * carries for it: libcore/harmony-tests/src/test/java/org/apache/harmony/
 * tests/java/lang/String2Test.java.
 *
 * The assertions are the ones in that file, kept as they are - including the
 * two that are about case beyond ASCII ("\u00df" uppercases to "SS" in java,
 * and the Greek capital sigma lowercases to a final form at the end of a
 * word). What is not ported is listed at the end of this comment.
 *
 * Not ported, with the reason:
 *   - `substring(0) == this` and `concat` returning a new object: java is
 *     allowed to answer the same object, and this one always makes a new one.
 *     The assertions in String2Test that say "not identical" are about an
 *     optimization, not about a promise, so what is kept is the characters.
 *   - the cases that expect an exception for a place out of range: this side
 *     clamps instead of throwing (see docs/ai/known-issues.md B111 and the
 *     StringWriter note), which is a deliberate difference.
 *   - `hashCode`: java's is 31-based over the UTF-16 code units, this one is a
 *     byte-wise hash - two different promises, so nothing to compare.
 *   - `getBytes`/`getBytes(String)`: they are about a charset, which is a
 *     question for the charset codeless tests, not for String.
 *   - the `Locale` overloads of toLowerCase/toUpperCase and the tr locale
 *     block of compareToIgnoreCase: this one has no locale in the signature.
 *------------------------------------------------------------------------*/

TEST(StringTheWayJavaHasIt, ComparingTwoOfThem)
{
    /* test_compareToLjava_lang_String, assertion for assertion. */
    EXPECT_LT(String("aaaaab").Compare(String("aaaaac")), 0) << "first < second";
    EXPECT_EQ(0, String("aaaaac").Compare(String("aaaaac"))) << "first = second";
    EXPECT_GT(String("aaaaac").Compare(String("aaaaab")), 0) << "first > second";
    EXPECT_NE(0, String("A").Compare(String("a"))) << "case does not matter?";
}

TEST(StringTheWayJavaHasIt, ComparingWithoutCase)
{
    /* test_compareToIgnoreCaseLjava_lang_String. */
    EXPECT_LT(String("aaaaab").CompareIgnoreCase(String("aaaaac")), 0);
    EXPECT_EQ(0, String("aaaaac").CompareIgnoreCase(String("aaaaac")));
    EXPECT_GT(String("aaaaac").CompareIgnoreCase(String("aaaaab")), 0);
    EXPECT_EQ(0, String("A").CompareIgnoreCase(String("a")))
            << "case is not to matter here";
}

TEST(StringTheWayJavaHasIt, ChangingOneCharacterEverywhere)
{
    /* test_replaceCC: every one of them, not the first. */
    EXPECT_STREQ("HezzoWorzd",
            String("HelloWorld").Replace((Char)'l', (Char)'z').string());
    EXPECT_STREQ("HelloWorld",
            String("HelloWorld").Replace((Char)'q', (Char)'z').string())
            << "a character that is not there changes nothing";
    EXPECT_STREQ("Hezzo Worzd",
            String("Hello World").Replace((Char)'l', (Char)'z').string())
            << "a space is not the character being changed";
}

TEST(StringTheWayJavaHasIt, TrimmingWhatIsAtTheEnds)
{
    /* test_trim: " HelloWorld ".trim() is "Hello World" in that file, which is
       its own typo; what java trims is every character up to a space. */
    EXPECT_STREQ("Hello World", String(" Hello World ").Trim().string());
    EXPECT_STREQ("Hello World", String("\t\n Hello World \r\n").Trim().string());
    EXPECT_STREQ("", String("   ").Trim().string());
    EXPECT_STREQ("a b", String("a b").Trim().string())
            << "a space inside is not at an end";
}

TEST(StringTheWayJavaHasIt, BothCases)
{
    /* test_toLowerCase and test_toUpperCase, the ASCII part. */
    EXPECT_STREQ("hello world", String("HELLO WORLD").ToLowerCase().string());
    EXPECT_STREQ("HELLO WORLD", String("hello world").ToUpperCase().string());
    EXPECT_STREQ("", String("").ToLowerCase().string());
    EXPECT_STREQ("", String("").ToUpperCase().string());
}

TEST(StringTheWayJavaHasIt, TakingItApartByCharacter)
{
    /* test_charAtI, plus the substring assertions that are about characters.
       The fixture in that file is "HelloWorld", without the space. */
    String text("HelloWorld");

    EXPECT_EQ((Char)'H', text.GetChar(0));
    EXPECT_EQ((Char)'W', text.GetChar(5));
    EXPECT_EQ((Char)'d', text.GetChar(9));

    EXPECT_STREQ("World", text.Substring(5).string());
    EXPECT_STREQ("Hello", text.Substring(0, 5).string());
    EXPECT_STREQ("World", text.Substring(5, 10).string());
    EXPECT_STREQ("", text.Substring(10).string()) << "at the end is nothing";
    EXPECT_EQ(10, text.GetLength());
}

/**
 * Case beyond ASCII, where the simple mapping is not the answer.
 *
 * java's toUpperCase is not Character.toUpperCase applied char by char: a
 * hundred or so code points answer something else - the German sharp s
 * answers two letters, the fi ligature answers two, the dotted capital I
 * lowercases to two - and the Greek capital sigma answers differently
 * depending on the word it stands in. The rows are java's own answers (the
 * probe over every code point is test/libcore/probes/core/string/SC145.java,
 * and its 103 rows are asked of the boxed form in test/libcore/como/core/
 * string), plus the five sigma contexts, which no single code point can show.
 */
TEST(StringTheWayJavaHasIt, WhatCaseBeyondAsciiAnswers)
{
    String sharpS("\xc3\x9f");                       /* U+00DF */
    EXPECT_STREQ("SS", sharpS.ToUpperCase().string())
            << "the sharp s uppercases to two letters in java";
    EXPECT_STREQ("\xc3\x9f", sharpS.ToLowerCase().string())
            << "and lowercases to itself";

    String ligature("\xef\xac\x81");                /* U+FB01, fi */
    EXPECT_STREQ("FI", ligature.ToUpperCase().string());

    String dottedI("\xc4\xb0");                      /* U+0130 */
    EXPECT_STREQ("i\xcc\x87", dottedI.ToLowerCase().string())
            << "a dotted capital I lowercases to two chars";

    String sigma("\xce\xa3");                        /* U+03A3 */
    EXPECT_STREQ("\xcf\x83", sigma.ToLowerCase().string())
            << "a capital sigma on its own lowercases to a sigma";

    /* The final form: after a cased char and not before one. */
    EXPECT_STREQ("\xce\xb1\xcf\x82", String("\xce\x91\xce\xa3")
            .ToLowerCase().string()) << "ALPHA SIGMA: the end of a word";
    EXPECT_STREQ("\xcf\x83\xce\xb1", String("\xce\xa3\xce\x91")
            .ToLowerCase().string()) << "SIGMA ALPHA: the start of one";
    EXPECT_STREQ("\xce\xb1\xcf\x83\xce\xb1", String("\xce\x91\xce\xa3\xce\x91")
            .ToLowerCase().string()) << "ALPHA SIGMA ALPHA: the middle";
    EXPECT_STREQ("\xce\xb1\xcf\x83\xcf\x82", String("\xce\x91\xce\xa3\xce\xa3")
            .ToLowerCase().string())
            << "ALPHA SIGMA SIGMA: only the last one is final";

    /* A text with nothing to change answers itself, byte for byte. */
    EXPECT_STREQ("hello world", String("hello world").ToUpperCase()
            .ToLowerCase().string());
}

/*--------------------------------------------------------------------------
 * Replacing a run of text by another: java's replace(CharSequence,
 * CharSequence), every occurrence, left to right, without overlapping.
 *
 * The rows are java's own answers, and two of them are the reason this case
 * exists: a target of nothing stands between every two chars and at both ends
 * ("abc" with "" and "-" is "-a-b-c-", and the empty text answers "-"), which
 * this side used to answer unchanged; and a multi-byte char must be found and
 * replaced as a char, not as bytes.
 *------------------------------------------------------------------------*/
TEST(StringSearch, ReplacingARunOfText)
{
    EXPECT_STREQ("aXaX", String("abcabc").Replace(String("bc"), String("X")).string());
    EXPECT_STREQ("abcabc", String("abcabc").Replace(String("zz"), String("X")).string())
            << "a target that is not there changes nothing";
    EXPECT_STREQ("", String("abc").Replace(String("abc"), String("")).string())
            << "everything can be taken away";
    EXPECT_STREQ("abc", String("aXbXc").Replace(String("X"), String("")).string());

    EXPECT_STREQ("-a-b-c-", String("abc").Replace(String(""), String("-")).string())
            << "a target of nothing is between every two chars, and at both ends";
    EXPECT_STREQ("-", String("").Replace(String(""), String("-")).string())
            << "the empty text is one place for a target of nothing";
    EXPECT_STREQ("abc", String("abc").Replace(String(""), String("")).string())
            << "replacing nothing by nothing changes nothing";

    EXPECT_STREQ("a--b--", String("a\u4e2db\u4e2d")
            .Replace(String("\u4e2d"), String("--")).string())
            << "a char is found as a char, not as bytes";
    EXPECT_STREQ("bb", String("aaaa").Replace(String("aa"), String("b")).string())
            << "occurrences do not overlap";
    EXPECT_STREQ("bANANa", String("banana").Replace(String("an"), String("AN")).string());
}
