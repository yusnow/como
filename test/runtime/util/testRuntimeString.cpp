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
