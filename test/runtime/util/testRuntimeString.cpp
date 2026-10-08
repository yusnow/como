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
