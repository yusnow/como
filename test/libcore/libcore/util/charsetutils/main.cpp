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

/**
 * What the two charset decoders answer for a window of bytes: US-ASCII turns
 * every byte from 0x80 up into U+FFFD, ISO-8859-1 answers the byte's low eight
 * bits.
 *
 * Both are over a window of the bytes and write that many chars, so three
 * things are kept in view. The first is the answer itself, taken from a table
 * the two Java charsets produce (US-ASCII and ISO-8859-1 decode exactly as the
 * Android natives document, one byte at a time, in order). The second is that a
 * window is a window: what stands after it in the char array is left alone. The
 * third is that a window off the end of either array is refused as a window and
 * not answered, which is what the Java natives do by throwing.
 */
#include "como/core/StringFactory.h"
#include "como/io/charset/CharsetFactory.h"
#include "como.io.charset.ICharset.h"
#include "libcore/util/CharsetUtils.h"
#include <comosp.h>
#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::StringFactory;
using como::io::charset::CharsetFactory;
using como::io::charset::ICharset;
using libcore::util::CharsetUtils;

//-------------------------------------------------------------------------
// Table of what the two decoders answer for the window (offset, length) of the
// bytes 0x00..0xff, one row per (decoder, window). Every row is the chars the
// decoder writes, in order, each as lowercase hex and a comma.
//-------------------------------------------------------------------------

struct CuRow {
    const char* mWhich;
    const char* mName;
    Integer mOffset;
    Integer mLength;
    const char* mExpected;
};

static const CuRow CU_ROWS[] = {
    { "ascii", "all", 0, 256,
      "0,1,2,3,4,5,6,7,8,9,a,b,c,d,e,f,10,11,12,13,14,15,16,17,18,19,1a,1b,1c,1d,1e,1f,20,21,22,23,24,25,26,27,28,29,2a,2b,2c,2d,2e,2f,30,31,32,33,34,35,36,37,38,39,3a,3b,3c,3d,3e,3f,40,41,42,43,44,45,46,47,48,49,4a,4b,4c,4d,4e,4f,50,51,52,53,54,55,56,57,58,59,5a,5b,5c,5d,5e,5f,60,61,62,63,64,65,66,67,68,69,6a,6b,6c,6d,6e,6f,70,71,72,73,74,75,76,77,78,79,7a,7b,7c,7d,7e,7f,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd," },
    { "latin1", "all", 0, 256,
      "0,1,2,3,4,5,6,7,8,9,a,b,c,d,e,f,10,11,12,13,14,15,16,17,18,19,1a,1b,1c,1d,1e,1f,20,21,22,23,24,25,26,27,28,29,2a,2b,2c,2d,2e,2f,30,31,32,33,34,35,36,37,38,39,3a,3b,3c,3d,3e,3f,40,41,42,43,44,45,46,47,48,49,4a,4b,4c,4d,4e,4f,50,51,52,53,54,55,56,57,58,59,5a,5b,5c,5d,5e,5f,60,61,62,63,64,65,66,67,68,69,6a,6b,6c,6d,6e,6f,70,71,72,73,74,75,76,77,78,79,7a,7b,7c,7d,7e,7f,80,81,82,83,84,85,86,87,88,89,8a,8b,8c,8d,8e,8f,90,91,92,93,94,95,96,97,98,99,9a,9b,9c,9d,9e,9f,a0,a1,a2,a3,a4,a5,a6,a7,a8,a9,aa,ab,ac,ad,ae,af,b0,b1,b2,b3,b4,b5,b6,b7,b8,b9,ba,bb,bc,bd,be,bf,c0,c1,c2,c3,c4,c5,c6,c7,c8,c9,ca,cb,cc,cd,ce,cf,d0,d1,d2,d3,d4,d5,d6,d7,d8,d9,da,db,dc,dd,de,df,e0,e1,e2,e3,e4,e5,e6,e7,e8,e9,ea,eb,ec,ed,ee,ef,f0,f1,f2,f3,f4,f5,f6,f7,f8,f9,fa,fb,fc,fd,fe,ff," },
    { "ascii", "low", 0, 128,
      "0,1,2,3,4,5,6,7,8,9,a,b,c,d,e,f,10,11,12,13,14,15,16,17,18,19,1a,1b,1c,1d,1e,1f,20,21,22,23,24,25,26,27,28,29,2a,2b,2c,2d,2e,2f,30,31,32,33,34,35,36,37,38,39,3a,3b,3c,3d,3e,3f,40,41,42,43,44,45,46,47,48,49,4a,4b,4c,4d,4e,4f,50,51,52,53,54,55,56,57,58,59,5a,5b,5c,5d,5e,5f,60,61,62,63,64,65,66,67,68,69,6a,6b,6c,6d,6e,6f,70,71,72,73,74,75,76,77,78,79,7a,7b,7c,7d,7e,7f," },
    { "latin1", "low", 0, 128,
      "0,1,2,3,4,5,6,7,8,9,a,b,c,d,e,f,10,11,12,13,14,15,16,17,18,19,1a,1b,1c,1d,1e,1f,20,21,22,23,24,25,26,27,28,29,2a,2b,2c,2d,2e,2f,30,31,32,33,34,35,36,37,38,39,3a,3b,3c,3d,3e,3f,40,41,42,43,44,45,46,47,48,49,4a,4b,4c,4d,4e,4f,50,51,52,53,54,55,56,57,58,59,5a,5b,5c,5d,5e,5f,60,61,62,63,64,65,66,67,68,69,6a,6b,6c,6d,6e,6f,70,71,72,73,74,75,76,77,78,79,7a,7b,7c,7d,7e,7f," },
    { "ascii", "high", 128, 128,
      "fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd,fffd," },
    { "latin1", "high", 128, 128,
      "80,81,82,83,84,85,86,87,88,89,8a,8b,8c,8d,8e,8f,90,91,92,93,94,95,96,97,98,99,9a,9b,9c,9d,9e,9f,a0,a1,a2,a3,a4,a5,a6,a7,a8,a9,aa,ab,ac,ad,ae,af,b0,b1,b2,b3,b4,b5,b6,b7,b8,b9,ba,bb,bc,bd,be,bf,c0,c1,c2,c3,c4,c5,c6,c7,c8,c9,ca,cb,cc,cd,ce,cf,d0,d1,d2,d3,d4,d5,d6,d7,d8,d9,da,db,dc,dd,de,df,e0,e1,e2,e3,e4,e5,e6,e7,e8,e9,ea,eb,ec,ed,ee,ef,f0,f1,f2,f3,f4,f5,f6,f7,f8,f9,fa,fb,fc,fd,fe,ff," },
    { "ascii", "window", 5, 10,
      "5,6,7,8,9,a,b,c,d,e," },
    { "latin1", "window", 5, 10,
      "5,6,7,8,9,a,b,c,d,e," },
    { "ascii", "tail", 250, 6,
      "fffd,fffd,fffd,fffd,fffd,fffd," },
    { "latin1", "tail", 250, 6,
      "fa,fb,fc,fd,fe,ff," },
    { "ascii", "one-7f", 127, 1,
      "7f," },
    { "latin1", "one-7f", 127, 1,
      "7f," },
    { "ascii", "one-80", 128, 1,
      "fffd," },
    { "latin1", "one-80", 128, 1,
      "80," },
    { "ascii", "one-ff", 255, 1,
      "fffd," },
    { "latin1", "one-ff", 255, 1,
      "ff," },
    { "ascii", "empty", 0, 0,
      "" },
    { "latin1", "empty", 0, 0,
      "" },
    { "ascii", "end", 256, 0,
      "" },
    { "latin1", "end", 256, 0,
      "" },
    { "ascii", "nul-only", 0, 1,
      "0," },
    { "latin1", "nul-only", 0, 1,
      "0," },
    { "ascii", "nul-then-a", 0, 2,
      "0,1," },
    { "latin1", "nul-then-a", 0, 2,
      "0,1," },
};

static const Integer CU_ROWS_LEN = sizeof(CU_ROWS) / sizeof(CU_ROWS[0]);

static Array<Byte> AllTheBytes()
{
    Array<Byte> bytes(256);
    for (Integer i = 0; i < 256; i++) {
        bytes[i] = (Byte)i;
    }
    return bytes;
}

static String HexOfChars(
    /* [in] */ Array<Char>& chars,
    /* [in] */ Integer length)
{
    String out = String("");
    for (Integer i = 0; i < length; i++) {
        char text[16];
        snprintf(text, sizeof(text), "%x,", (unsigned int)chars[i]);
        out += String(text);
    }
    return out;
}

static ECode Decode(
    /* [in] */ const char* which,
    /* [in] */ Array<Byte>& bytes,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [in] */ Array<Char>& chars)
{
    if (0 == strcmp("ascii", which)) {
        return CharsetUtils::AsciiBytesToChars(bytes, offset, length, chars);
    }
    return CharsetUtils::IsoLatin1BytesToChars(bytes, offset, length, chars);
}

static Array<Char> NewChars(
    /* [in] */ Integer length,
    /* [in] */ Char filler)
{
    Array<Char> chars(length > 0 ? length : 0);
    for (Integer i = 0; i < chars.GetLength(); i++) {
        chars[i] = filler;
    }
    return chars;
}

static Boolean NothingWritten(
    /* [in] */ Array<Char>& chars,
    /* [in] */ Char filler)
{
    for (Integer i = 0; i < chars.GetLength(); i++) {
        if (chars[i] != filler) {
            return false;
        }
    }
    return true;
}

TEST(CharsetUtilsTest, WhatIsAnsweredOfEveryRowOfTheTable)
{
    Array<Byte> bytes = AllTheBytes();

    for (Integer i = 0; i < CU_ROWS_LEN; i++) {
        const CuRow& row = CU_ROWS[i];
        Array<Char> chars = NewChars(row.mLength, 0x5a5a);

        ECode ec = Decode(row.mWhich, bytes, row.mOffset, row.mLength, chars);
        EXPECT_EQ(NOERROR, ec) << row.mWhich << ":" << row.mName;
        if (FAILED(ec)) {
            continue;
        }

        EXPECT_STREQ(row.mExpected, HexOfChars(chars, row.mLength).string())
                << row.mWhich << ":" << row.mName;
    }
}

TEST(CharsetUtilsTest, WhatStandsAfterTheWindowIsLeftAlone)
{
    Array<Byte> bytes = AllTheBytes();
    const Integer WINDOW = 4;
    const Char FILLER = 0x5a5a;

    for (Integer which = 0; which < 2; which++) {
        const char* decoder = (0 == which) ? "ascii" : "latin1";
        Array<Char> roomy = NewChars(8, FILLER);
        Array<Char> exact = NewChars(WINDOW, FILLER);

        ASSERT_EQ(NOERROR, Decode(decoder, bytes, 0, WINDOW, roomy));
        ASSERT_EQ(NOERROR, Decode(decoder, bytes, 0, WINDOW, exact));

        for (Integer i = 0; i < WINDOW; i++) {
            EXPECT_EQ(exact[i], roomy[i]) << "which=" << which << " i=" << i;
        }
        for (Integer i = WINDOW; i < roomy.GetLength(); i++) {
            EXPECT_EQ(FILLER, roomy[i]) << "which=" << which << " i=" << i;
        }
    }
}

TEST(CharsetUtilsTest, AWindowThatIsNotOverTheBytesIsRefused)
{
    Array<Byte> bytes = AllTheBytes();
    const Char FILLER = 0x5a5a;

    struct Window {
        Integer mOffset;
        Integer mLength;
    } windows[] = {
        { -1, 4 },
        { 0, -1 },
        { 256, 1 },
        { 257, 0 },
        { 250, 7 },
        { 0, 257 },
    };

    for (Integer which = 0; which < 2; which++) {
        const char* decoder = (0 == which) ? "ascii" : "latin1";
        for (const Window& window : windows) {
            Array<Char> chars = NewChars(512, FILLER);

            ECode ec = Decode(decoder, bytes,
                    window.mOffset, window.mLength, chars);
            EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec)
                    << "which=" << which << " offset=" << window.mOffset
                    << " length=" << window.mLength;
            EXPECT_TRUE(NothingWritten(chars, FILLER))
                    << "which=" << which << " offset=" << window.mOffset
                    << " length=" << window.mLength;
        }
    }
}

TEST(CharsetUtilsTest, ACharsArrayShorterThanTheWindowIsRefused)
{
    Array<Byte> bytes = AllTheBytes();
    const Char FILLER = 0x5a5a;

    for (Integer which = 0; which < 2; which++) {
        const char* decoder = (0 == which) ? "ascii" : "latin1";
        Array<Char> chars = NewChars(3, FILLER);

        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                Decode(decoder, bytes, 0, 4, chars)) << "which=" << which;
        EXPECT_TRUE(NothingWritten(chars, FILLER)) << "which=" << which;
    }
}

TEST(CharsetUtilsTest, NothingInHandIsRefused)
{
    Array<Byte> bytes = AllTheBytes();
    Array<Byte> noBytes;
    Array<Char> chars = NewChars(4, 0x5a5a);
    Array<Char> noChars;

    for (Integer which = 0; which < 2; which++) {
        const char* decoder = (0 == which) ? "ascii" : "latin1";

        EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
                Decode(decoder, noBytes, 0, 0, chars)) << "which=" << which;
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
                Decode(decoder, bytes, 0, 4, noChars)) << "which=" << which;
    }

    EXPECT_TRUE(NothingWritten(chars, 0x5a5a));
}

/**
 * The public face of the same decoder: a String built out of ISO-8859-1 bytes
 * holds U+0000..U+00FF, one code point per byte. This is the shape the sign of
 * `Byte` used to break, every byte from 0x80 up having come out as
 * 0xffffff80..0xffffffff instead.
 */
TEST(CharsetUtilsTest, WhatAFreshStringOfLatin1BytesHolds)
{
    Array<Byte> bytes = AllTheBytes();

    AutoPtr<ICharset> latin1;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("ISO-8859-1", latin1));
    ASSERT_TRUE(latin1 != nullptr);

    String text;
    ASSERT_EQ(NOERROR, StringFactory::NewStringFromBytes(
            bytes, 0, 256, latin1, &text));

    ASSERT_EQ(256, text.GetLength());
    for (Integer i = 0; i < 256; i++) {
        EXPECT_EQ((Char)i, text.GetChar(i)) << "i=" << i;
    }
}
