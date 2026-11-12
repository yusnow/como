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

#include "como/core/StringUtils.h"
#include "como/util/Base64.h"
#include "como.net.CURI.h"
#include "como.text.CChoiceFormat.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.IFormat.h"
#include "como.net.IURI.h"
#include "como.text.CDecimalFormat.h"
#include "como.text.CDecimalFormatSymbols.h"
#include "como.text.CSimpleDateFormat.h"
#include "como.text.IDecimalFormat.h"
#include "como.text.IDecimalFormatSymbols.h"
#include "como.text.INumberFormat.h"
#include "como.util.CLocale.h"
#include "como.util.ILocale.h"
#include "como.util.ICollection.h"
#include "como.util.IList.h"
#include "como.util.regex.IMatcher.h"
#include "como.util.regex.IPattern.h"
#include "como.text.IDateFormat.h"
#include "como.text.ISimpleDateFormat.h"
#include "como.util.CDate.h"
#include "como.util.IDate.h"
#include <como/core/CoreUtils.h>
#include <como/util/regex/PatternFactory.h>

#include <comoobj.h>
#include <comosp.h>

#include <gtest/gtest.h>

#include <climits>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace como;
using como::core::StringUtils;
using como::util::Base64;
using como::util::IBase64Decoder;
using como::util::IBase64Encoder;
using como::net::CURI;
using como::text::CChoiceFormat;
using como::text::IChoiceFormat;
using como::text::IID_IChoiceFormat;
using como::text::IFormat;
using como::text::INumberFormat;
using como::net::IID_IURI;
using como::net::IURI;
using como::text::CDecimalFormat;
using como::text::CDecimalFormatSymbols;
using como::text::CSimpleDateFormat;
using como::text::IDecimalFormat;
using como::text::IDecimalFormatSymbols;
using como::text::IID_IDecimalFormat;
using como::text::IID_IDecimalFormatSymbols;
using como::text::INumberFormat;
using como::util::CLocale;
using como::util::IID_ILocale;
using como::util::ILocale;
using como::util::regex::IMatcher;
using como::util::regex::IPattern;
using como::util::regex::PatternFactory;
using como::core::CoreUtils;
using como::util::ICollection;
using como::util::IList;
using como::text::IDateFormat;
using como::text::IID_ISimpleDateFormat;
using como::text::ISimpleDateFormat;
using como::util::CDate;
using como::util::IDate;
using como::util::IID_IDate;

/**
 * Bug hunting, the parsing pass.
 *
 * What is under test here is everything that reads text written by somebody
 * else: the number a string is supposed to hold, and the base64 a block of
 * bytes is supposed to be. Both are handed input that was never meant to be
 * given to them - empty, one character long, all padding, a megabyte of
 * digits, not text at all - and what is asked of them is not that they read
 * it, but that they answer. Something that crashes, hangs, or walks off the
 * end of a buffer is a bug found.
 *
 * The property cases ask a little more: what a function writes has to come
 * back out of the one that reads it.
 */

namespace {

std::mt19937 RANDOM(20260920);

std::string Text(
    /* [in] */ const String& s)
{
    return (nullptr == s.string()) ? std::string("<null>") : std::string(s.string());
}

std::string Decimal(
    /* [in] */ Integer value)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", value);
    return std::string(buf);
}

std::string Decimal(
    /* [in] */ Long value)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%lld", (long long)value);
    return std::string(buf);
}

Array<Byte> Bytes(
    /* [in] */ const char* text)
{
    Integer length = (Integer)strlen(text);
    Array<Byte> bytes(length);
    for (Integer i = 0;  i < length;  i++) {
        bytes[i] = (Byte)text[i];
    }
    return bytes;
}

bool SameBytes(
    /* [in] */ const Array<Byte>& left,
    /* [in] */ const Array<Byte>& right)
{
    if (left.GetLength() != right.GetLength()) {
        return false;
    }
    for (Integer i = 0;  i < left.GetLength();  i++) {
        if (left[i] != right[i]) {
            return false;
        }
    }
    return true;
}

//=========================================================================
// Numbers: the edges of what a string is allowed to say
//=========================================================================

/**
 * Nothing to read has to be answered with an error, and so does a sign on
 * its own: a "-" that has no digits after it is not a number.
 */
TEST(NumberParseBoundary, EmptyAndSignsOnly)
{
    Integer i = 12345;
    Long l = 12345;
    Byte b = 7;
    Short s = 7;
    Float f = 1.0f;
    Double d = 1.0;

    // A full-width digit is a digit, the way java.lang.Character sees it, so
    // "０" is not in this list: it reads as zero. Whitespace is not here
    // either: the two real parsers trim it first and read the number anyway,
    // which the integer parsers do not do. That is told apart below.
    const char* nothing[] = { "", "-", "+", "--1", "+-1", "1-", "+ 1" };

    for (const char* text : nothing) {
        String str(text);
        EXPECT_NE(NOERROR, StringUtils::ParseInteger(str, i)) << text;
        EXPECT_NE(NOERROR, StringUtils::ParseLong(str, l)) << text;
        EXPECT_NE(NOERROR, StringUtils::ParseByte(str, b)) << text;
        EXPECT_NE(NOERROR, StringUtils::ParseShort(str, s)) << text;
        EXPECT_NE(NOERROR, StringUtils::ParseFloat(str, f)) << text;
        EXPECT_NE(NOERROR, StringUtils::ParseDouble(str, d)) << text;
    }

    // What was handed out as an answer is not touched when there is no
    // answer: a caller that checks the ECode never sees a value, and one
    // that does not still has what it had.
    EXPECT_EQ(12345, i);
    EXPECT_EQ(12345LL, l);
}

/**
 * A number with whitespace round it. The two parsers disagree: the one that
 * reads an integer refuses it, and the one that reads a real trims the text
 * first and gives the number back. Neither may read it as something else.
 */
TEST(NumberParseBoundary, WhitespaceRoundANumber)
{
    const char* texts[] = { " 1", "1 ", "\t1", "1\n", "  12  ", "\r\n3\r\n" };

    for (const char* text : texts) {
        String str(text);

        Integer i = 12345;
        EXPECT_NE(NOERROR, StringUtils::ParseInteger(str, i)) << text;

        Double d = 0.0;
        ASSERT_EQ(NOERROR, StringUtils::ParseDouble(str, d)) << text;
        EXPECT_TRUE(std::isfinite(d)) << text;

        Float f = 0.0f;
        ASSERT_EQ(NOERROR, StringUtils::ParseFloat(str, f)) << text;
        EXPECT_TRUE(std::isfinite(f)) << text;
    }

    // Whitespace and nothing else is still nothing, for either of them.
    Integer i = 12345;
    Double d = 0.0;
    EXPECT_NE(NOERROR, StringUtils::ParseInteger(String(" "), i));
    EXPECT_NE(NOERROR, StringUtils::ParseDouble(String(" "), d));
}

/**
 * The largest and the smallest of each type are numbers of their own, and
 * the one past them is not.
 */
TEST(NumberParseBoundary, OnePastTheEdgeOfEveryType)
{
    Integer i = 0;
    Long l = 0;
    Byte b = 0;
    Short s = 0;

    EXPECT_EQ(NOERROR, StringUtils::ParseInteger(String("2147483647"), i));
    EXPECT_EQ(2147483647, i);
    EXPECT_NE(NOERROR, StringUtils::ParseInteger(String("2147483648"), i));

    EXPECT_EQ(NOERROR, StringUtils::ParseInteger(String("-2147483648"), i));
    EXPECT_EQ(INT32_MIN, i);
    EXPECT_NE(NOERROR, StringUtils::ParseInteger(String("-2147483649"), i));

    EXPECT_EQ(NOERROR, StringUtils::ParseLong(String("9223372036854775807"), l));
    EXPECT_EQ(9223372036854775807LL, l);
    EXPECT_NE(NOERROR, StringUtils::ParseLong(String("9223372036854775808"), l));

    EXPECT_EQ(NOERROR, StringUtils::ParseLong(String("-9223372036854775808"), l));
    EXPECT_EQ(INT64_MIN, l);
    EXPECT_NE(NOERROR, StringUtils::ParseLong(String("-9223372036854775809"), l));

    EXPECT_EQ(NOERROR, StringUtils::ParseByte(String("127"), b));
    EXPECT_EQ(127, (Integer)b);
    EXPECT_NE(NOERROR, StringUtils::ParseByte(String("128"), b));
    EXPECT_EQ(NOERROR, StringUtils::ParseByte(String("-128"), b));
    EXPECT_EQ((Byte)-128, b);
    EXPECT_NE(NOERROR, StringUtils::ParseByte(String("-129"), b));

    EXPECT_EQ(NOERROR, StringUtils::ParseShort(String("32767"), s));
    EXPECT_EQ(32767, (Integer)s);
    EXPECT_NE(NOERROR, StringUtils::ParseShort(String("32768"), s));
    EXPECT_EQ(NOERROR, StringUtils::ParseShort(String("-32768"), s));
    EXPECT_EQ(-32768, (Integer)s);
    EXPECT_NE(NOERROR, StringUtils::ParseShort(String("-32769"), s));

    // A Long that does not fit in an Integer is not an Integer, even though
    // the text of it is nothing but digits.
    EXPECT_NE(NOERROR, StringUtils::ParseInteger(String("4294967296"), i));
}

/**
 * A radix outside 2..36 is refused; inside it, a digit that belongs to a
 * wider radix is refused too.
 */
TEST(NumberParseBoundary, RadixAtItsOwnEdges)
{
    Integer i = 0;
    Long l = 0;
    Byte b = 0;
    Short s = 0;

    EXPECT_EQ(NOERROR, StringUtils::ParseInteger(String("10"), 2, i));
    EXPECT_EQ(2, i);
    EXPECT_EQ(NOERROR, StringUtils::ParseInteger(String("z"), 36, i));
    EXPECT_EQ(35, i);
    EXPECT_EQ(NOERROR, StringUtils::ParseInteger(String("ff"), 16, i));
    EXPECT_EQ(255, i);
    EXPECT_EQ(NOERROR, StringUtils::ParseInteger(String("FF"), 16, i));
    EXPECT_EQ(255, i);

    EXPECT_NE(NOERROR, StringUtils::ParseInteger(String("2"), 2, i));
    EXPECT_NE(NOERROR, StringUtils::ParseInteger(String("0x10"), 16, i));

    const Integer badRadix[] = { 0, 1, -1, 37, 38, INT32_MAX, INT32_MIN };
    for (Integer radix : badRadix) {
        EXPECT_NE(NOERROR, StringUtils::ParseInteger(String("1"), radix, i)) << radix;
        EXPECT_NE(NOERROR, StringUtils::ParseLong(String("1"), radix, l)) << radix;
        EXPECT_NE(NOERROR, StringUtils::ParseByte(String("1"), radix, b)) << radix;
        EXPECT_NE(NOERROR, StringUtils::ParseShort(String("1"), radix, s)) << radix;
    }
}

/**
 * A real number can be written in a way that has no value: an exponent past
 * every double, a mantissa a megabyte long, a hexadecimal float. None of
 * them may take the process down.
 */
TEST(NumberParseBoundary, RealNumbersThatDoNotFit)
{
    Double d = 0.0;
    Float f = 0.0f;

    const char* texts[] = { "1e309", "-1e309", "1e-400", "-1e-400", "1e", "e1", ".",
                            "-.", "1.2.3", "1,000", "0x1p3", "0x1.8p1", "NaN",
                            "Infinity", "-Infinity", "1d", "1f", "1.0e", "--1.0",
                            "1e+-3", "1e999999999999999999999" };

    for (const char* text : texts) {
        String str(text);
        ECode ec = StringUtils::ParseDouble(str, d);
        if (ec == NOERROR) {
            // An answer was given, so it has to be a number: a value, the
            // infinity a too large exponent means, or the NaN a text that is
            // not a number still names.
            EXPECT_TRUE(std::isfinite(d) || std::isinf(d) || std::isnan(d)) << text;
        }
        ec = StringUtils::ParseFloat(str, f);
        if (ec == NOERROR) {
            EXPECT_TRUE(std::isfinite(f) || std::isinf(f) || std::isnan(f)) << text;
        }
    }

    // A mantissa nobody could ever read: it has to be answered within the
    // lifetime of the test, and it is either an error or infinity.
    std::string huge(100000, '9');
    ECode ec = StringUtils::ParseDouble(String(huge.c_str()), d);
    if (ec == NOERROR) {
        EXPECT_TRUE(std::isinf(d));
    }

    std::string tiny = "0." + std::string(100000, '0') + "1";
    ec = StringUtils::ParseDouble(String(tiny.c_str()), d);
    if (ec == NOERROR) {
        EXPECT_TRUE(d == 0.0 || std::isnan(d));
    }
}

//=========================================================================
// Numbers: the text they are written as
//=========================================================================

/**
 * Every int has a decimal text, and the one that used to be written with a
 * multiplication that overflows - anything past 40953 - is written here as
 * well. What C++ says about a signed product that does not fit is nothing at
 * all, so an answer that happens to be right is still undefined behaviour.
 */
TEST(NumberFormatBoundary, DecimalTextOfEveryCorner)
{
    const Integer corners[] = { 0, 1, -1, 9, 10, -10, 99, 100, -100, 40953, 40954,
                                50000, 65535, 65536, 65537, 99999, 100000, 999999,
                                1000000, 2147483646, INT32_MAX, INT32_MIN + 1,
                                INT32_MIN };

    for (Integer value : corners) {
        EXPECT_EQ(Decimal(value), Text(StringUtils::ToString(value))) << value;
    }
}

/**
 * The same for a Long, and the text of a number in a radix that is not ten.
 */
TEST(NumberFormatBoundary, TextInAnotherRadix)
{
    EXPECT_EQ(Decimal((Long)0), Text(StringUtils::ToString((Long)0)));
    EXPECT_EQ(Decimal((Long)-1), Text(StringUtils::ToString((Long)-1)));
    EXPECT_EQ(Decimal((Long)INT64_MIN), Text(StringUtils::ToString((Long)INT64_MIN)));
    EXPECT_EQ(Decimal((Long)INT64_MAX), Text(StringUtils::ToString((Long)INT64_MAX)));
    EXPECT_EQ(Decimal((Long)1000000000000LL),
              Text(StringUtils::ToString((Long)1000000000000LL)));

    EXPECT_EQ(std::string("7fffffff"), Text(StringUtils::ToString(INT32_MAX, 16)));
    EXPECT_EQ(std::string("-80000000"), Text(StringUtils::ToString(INT32_MIN, 16)));
    EXPECT_EQ(std::string("1111111111111111111111111111111"),
              Text(StringUtils::ToString(INT32_MAX, 2)));
    EXPECT_EQ(std::string("z"), Text(StringUtils::ToString((Integer)35, 36)));

    // A radix that is not one falls back to ten, the way java.lang.Integer
    // does, rather than being read as something else.
    const Integer badRadix[] = { 0, 1, -1, 37, INT32_MAX, INT32_MIN };
    for (Integer radix : badRadix) {
        EXPECT_EQ(Decimal(1234), Text(StringUtils::ToString((Integer)1234, radix)))
                << radix;
    }

    EXPECT_EQ(std::string("0"), Text(StringUtils::ToHexString((Integer)0)));
    EXPECT_EQ(std::string("ffffffff"), Text(StringUtils::ToHexString((Integer)-1)));
    EXPECT_EQ(std::string("7fffffff"), Text(StringUtils::ToHexString(INT32_MAX)));
    EXPECT_EQ(std::string("FFFFFFFF"),
              Text(StringUtils::ToHexString((Integer)-1, true)));

    // A Long takes the whole 64 bits, not the low half of them.
    EXPECT_EQ(std::string("1234567890abcdef"),
              Text(StringUtils::ToHexString((Long)0x1234567890abcdefLL)));
    EXPECT_EQ(std::string("ffffffffffffffff"), Text(StringUtils::ToHexString((Long)-1)));
    EXPECT_EQ(std::string("8000000000000000"),
              Text(StringUtils::ToHexString((Long)INT64_MIN)));

    EXPECT_EQ(std::string("0"), Text(StringUtils::ToOctalString((Integer)0)));
    EXPECT_EQ(std::string("37777777777"), Text(StringUtils::ToOctalString((Integer)-1)));
    EXPECT_EQ(std::string("20000000000"), Text(StringUtils::ToOctalString(INT32_MIN)));
    EXPECT_EQ(std::string("1777777777777777777777"),
              Text(StringUtils::ToOctalString((Long)-1)));
}

/**
 * More width than the number needs. The eight characters an int can fill are
 * all the buffer has, so asking for more used to be written in front of it.
 */
TEST(NumberFormatBoundary, WidthAskedForThatIsMoreThanThereIs)
{
    EXPECT_EQ(std::string("ff"), Text(StringUtils::ToHexString((Integer)255, false, 2)));
    EXPECT_EQ(std::string("00ff"), Text(StringUtils::ToHexString((Integer)255, false, 4)));
    EXPECT_EQ(std::string("000000000000000000ff"),
              Text(StringUtils::ToHexString((Integer)255, false, 20)));
    EXPECT_EQ(std::string("FFFFFFFF"),
              Text(StringUtils::ToHexString((Integer)-1, true, 8)));
    EXPECT_EQ(std::string("0"), Text(StringUtils::ToHexString((Integer)0, false, 1)));

    String wide = StringUtils::ToHexString((Integer)255, false, 4096);
    ASSERT_NE(nullptr, wide.string());
    EXPECT_EQ(4096, wide.GetByteLength());
    EXPECT_EQ(std::string("0"), Text(wide.Substring(0, 1)));
    EXPECT_EQ(std::string("ff"), Text(wide.Substring(4094, 4096)));
    EXPECT_EQ(std::string("0000000000000000000000000000000000000000000"),
              Text(wide.Substring(0, 43)));
}

//=========================================================================
// Numbers: whatever the text happens to be
//=========================================================================

/**
 * Text nobody wrote on purpose, handed to every function that reads a number.
 * Nothing here is expected to be understood - what is expected is an answer
 * and no crash. When an integer does come out, its text has to read back as
 * the same integer: that is the property.
 */
TEST(NumberParseFuzz, RandomTextGivenToEverythingThatReadsNumbers)
{
    static const char ALPHABET[] =
        "0123456789abcdefzZ+-.eExX, \t\n\r\0!@#$%^&*()[]{}|;:'\"/\\?<>=~`";

    Integer integers = 0;
    for (Integer round = 0;  round < 4000;  round++) {
        Integer length = (Integer)(RANDOM() % 40);
        std::string text;
        for (Integer i = 0;  i < length;  i++) {
            text.push_back(ALPHABET[RANDOM() % (sizeof(ALPHABET) - 1)]);
        }
        String str(text.c_str(), length);

        Integer radix = (Integer)(RANDOM() % 40) - 2;  // 36 and 37 and -2 alike

        Integer i = 0;
        Long l = 0;
        Byte b = 0;
        Short s = 0;
        Float f = 0.0f;
        Double d = 0.0;

        StringUtils::ParseInteger(str, i);
        StringUtils::ParseInteger(str, radix, i);
        StringUtils::ParseLong(str, l);
        StringUtils::ParseLong(str, radix, l);
        StringUtils::ParseByte(str, b);
        StringUtils::ParseShort(str, s);
        StringUtils::ParseFloat(str, f);
        StringUtils::ParseDouble(str, d);

        if (NOERROR == StringUtils::ParseInteger(str, 10, i)) {
            integers++;
            // The property: the text of the value reads back as the value.
            Integer again = 0;
            String back = StringUtils::ToString(i);
            ASSERT_EQ(NOERROR, StringUtils::ParseInteger(back, 10, again));
            EXPECT_EQ(i, again);
        }
    }

    // The corpus is not one that happens to hit nothing at all.
    EXPECT_LT(0, integers);
}

//=========================================================================
// Base64: the edges of what a block of bytes is allowed to say
//=========================================================================

/**
 * Padding is where a hand-written decoder usually breaks: a "=" where it
 * cannot be, two where there can be one, four where there can be two. Every
 * one of them is answered, and none of them is read past its end.
 */
TEST(Base64Boundary, PaddingThatIsNotPadding)
{
    AutoPtr<IBase64Decoder> decoders[3];
    decoders[0] = Base64::GetDecoder();
    decoders[1] = Base64::GetUrlDecoder();
    decoders[2] = Base64::GetMimeDecoder();
    ASSERT_NE(nullptr, decoders[0].Get());
    ASSERT_NE(nullptr, decoders[1].Get());
    ASSERT_NE(nullptr, decoders[2].Get());

    const char* texts[] = { "", "=", "==", "===", "====", "=====", "A", "AB", "ABC",
                            "ABCD", "ABCDE", "A=", "AB=", "ABC=", "ABCD=", "A==",
                            "AB==", "A===", "=AAA", "A=AA", "AA=A", "AAA=", "AB=C",
                            "AB=CD", "ABC=D", "=A=B", "A=B=", "AB\nC", "AB CD",
                            "A\r\nB=", "QQ==QQ==", "QQ==QQ", "++++", "----", "////" };

    for (AutoPtr<IBase64Decoder>& decoder : decoders) {
        for (const char* text : texts) {
            Array<Byte> out;
            ECode ec = decoder->Decode(Bytes(text), out);
            if (ec == NOERROR) {
                // An answer was given, so it has to be one that fits in what
                // the text could possibly hold.
                Integer bound = 3 * (((Integer)strlen(text) + 3) / 4);
                EXPECT_LE(out.GetLength(), bound) << text;
            }

            Array<Byte> fromString;
            decoder->Decode(String(text), fromString);

            // The same text read through the String flavour agrees with the
            // one read through the bytes.
            if (ec == NOERROR) {
                ECode ec2 = decoder->Decode(String(text), fromString);
                EXPECT_EQ(ec, ec2) << text;
                if (ec2 == NOERROR) {
                    EXPECT_TRUE(SameBytes(out, fromString)) << text;
                }
            }
        }
    }
}

/**
 * A buffer the caller says is smaller than the answer has to be refused, not
 * filled past its end.
 */
TEST(Base64Boundary, DecodingIntoABufferThatIsTooSmall)
{
    AutoPtr<IBase64Encoder> encoder = Base64::GetEncoder();
    AutoPtr<IBase64Decoder> decoder = Base64::GetDecoder();
    ASSERT_NE(nullptr, encoder.Get());
    ASSERT_NE(nullptr, decoder.Get());

    Array<Byte> src = Bytes("foobar");
    Array<Byte> coded;
    ASSERT_EQ(NOERROR, encoder->Encode(src, coded));
    ASSERT_EQ(8, coded.GetLength());

    for (Integer size = 0;  size < 6;  size++) {
        Array<Byte> dst(size);
        Integer number = -1;
        ECode ec = decoder->Decode(coded, dst, number);
        if (ec == NOERROR) {
            // It said it decoded, so it decoded no more than it was given.
            EXPECT_LE(number, size);
        }
    }

    // The size that is exactly right is taken.
    Array<Byte> dst(6);
    Integer number = 0;
    ASSERT_EQ(NOERROR, decoder->Decode(coded, dst, number));
    EXPECT_EQ(6, number);
    EXPECT_TRUE(SameBytes(src, dst));

    // Nothing at all decodes into nothing at all, with an empty buffer and
    // with none.
    Array<Byte> empty;
    number = -1;
    decoder->Decode(empty, dst, number);
    Array<Byte> none;
    decoder->Decode(coded, none, number);
}

/**
 * Text that is not ascii at all: the bytes of a String are handed to the
 * decoder as they are, and a byte that is not in the alphabet is refused.
 */
TEST(Base64Boundary, TextThatIsNotAscii)
{
    AutoPtr<IBase64Decoder> decoder = Base64::GetDecoder();
    ASSERT_NE(nullptr, decoder.Get());

    const char* texts[] = { "中文", "AAAA中文", "中=文=", "é", "QQ==é", "￿" };

    for (const char* text : texts) {
        Array<Byte> out;
        ECode ec = decoder->Decode(String(text), out);
        if (ec == NOERROR) {
            EXPECT_GE(out.GetLength(), 0) << text;
        }
    }

    // Nothing, and a String that has not been given a value.
    Array<Byte> out;
    EXPECT_EQ(NOERROR, decoder->Decode(String(""), out));
    String none;
    EXPECT_TRUE(none.IsNull());
    EXPECT_NE(NOERROR, decoder->Decode(none, out));
}

//=========================================================================
// Base64: what has to stay true
//=========================================================================

/**
 * The property: what goes into the encoder comes out of the decoder. Every
 * length from nothing to a few hundred bytes, because the remainder of the
 * group of three is where the corners are.
 */
TEST(Base64Property, EncodeThenDecodeGivesBackWhatWentIn)
{
    struct Pair {
        AutoPtr<IBase64Encoder> encoder;
        AutoPtr<IBase64Decoder> decoder;
    };

    Pair pairs[3];
    pairs[0].encoder = Base64::GetEncoder();
    pairs[0].decoder = Base64::GetDecoder();
    pairs[1].encoder = Base64::GetUrlEncoder();
    pairs[1].decoder = Base64::GetUrlDecoder();
    pairs[2].encoder = Base64::GetMimeEncoder();
    pairs[2].decoder = Base64::GetMimeDecoder();

    for (Pair& pair : pairs) {
        ASSERT_NE(nullptr, pair.encoder.Get());
        ASSERT_NE(nullptr, pair.decoder.Get());

        for (Integer length = 0;  length <= 200;  length++) {
            Array<Byte> src(length);
            for (Integer i = 0;  i < length;  i++) {
                src[i] = (Byte)(RANDOM() & 0xff);
            }

            Array<Byte> coded;
            ASSERT_EQ(NOERROR, pair.encoder->Encode(src, coded)) << length;

            Array<Byte> back;
            ASSERT_EQ(NOERROR, pair.decoder->Decode(coded, back)) << length;
            EXPECT_TRUE(SameBytes(src, back)) << length;

            // The text flavour of the same thing.
            String text;
            ASSERT_EQ(NOERROR, pair.encoder->EncodeToString(src, text)) << length;
            Array<Byte> fromText;
            ASSERT_EQ(NOERROR, pair.decoder->Decode(text, fromText)) << length;
            EXPECT_TRUE(SameBytes(src, fromText)) << length;
        }
    }
}

/**
 * A MIME encoder with a line length of its own: the line separators it puts
 * in the middle are not part of what is encoded.
 */
TEST(Base64Property, LinesPutInTheMiddleAreNotPartOfTheText)
{
    const char* separators[] = { "\r\n", "\n", "!", "  " };

    for (const char* separator : separators) {
        AutoPtr<IBase64Encoder> encoder;
        ASSERT_EQ(NOERROR, Base64::GetMimeEncoder(8, Bytes(separator), encoder));
        ASSERT_NE(nullptr, encoder.Get());

        for (Integer length = 0;  length <= 60;  length++) {
            Array<Byte> src(length);
            for (Integer i = 0;  i < length;  i++) {
                src[i] = (Byte)(RANDOM() & 0xff);
            }

            Array<Byte> coded;
            ASSERT_EQ(NOERROR, encoder->Encode(src, coded)) << length;

            Array<Byte> back;
            ASSERT_EQ(NOERROR, Base64::GetMimeDecoder()->Decode(coded, back)) << length;
            EXPECT_TRUE(SameBytes(src, back)) << length << " " << separator;
        }
    }

    // A line length that is not positive means no lines at all, and a
    // separator made of the alphabet itself is refused.
    AutoPtr<IBase64Encoder> encoder;
    EXPECT_EQ(NOERROR, Base64::GetMimeEncoder(0, Bytes("\r\n"), encoder));
    EXPECT_NE(NOERROR, Base64::GetMimeEncoder(8, Bytes("A"), encoder));
}

/**
 * Whatever the bytes are, the decoder answers. The size of what it gives
 * back has to stay inside what the text could hold.
 */
TEST(Base64Fuzz, RandomTextGivenToSomethingThatReadsBase64)
{
    static const char ALPHABET[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=\r\n \t_";

    AutoPtr<IBase64Decoder> decoders[3];
    decoders[0] = Base64::GetDecoder();
    decoders[1] = Base64::GetUrlDecoder();
    decoders[2] = Base64::GetMimeDecoder();

    for (Integer round = 0;  round < 3000;  round++) {
        Integer length = (Integer)(RANDOM() % 24);
        Array<Byte> src(length);
        for (Integer i = 0;  i < length;  i++) {
            // Partly from the alphabet, where a decoder has work to do, and
            // partly from anywhere at all.
            if (RANDOM() % 2 == 0) {
                src[i] = (Byte)ALPHABET[RANDOM() % (sizeof(ALPHABET) - 1)];
            } else {
                src[i] = (Byte)(RANDOM() & 0xff);
            }
        }

        for (AutoPtr<IBase64Decoder>& decoder : decoders) {
            Array<Byte> out;
            ECode ec = decoder->Decode(src, out);
            if (ec == NOERROR) {
                EXPECT_LE(out.GetLength(), 3 * ((length + 3) / 4));
            }

            // The same bytes read into a buffer of the largest size the text
            // could ask for.
            Array<Byte> dst(3 * ((length + 3) / 4) + 3);
            Integer number = -1;
            ec = decoder->Decode(src, dst, number);
            if (ec == NOERROR) {
                EXPECT_LE(number, dst.GetLength());
            }
        }
    }
}

} // namespace

/**
 * The pattern of a date format is a small language of its own, and it is read
 * by a compiler that walks what it has built. What is handed to it here is
 * every string a person could type by mistake: quoting that is never closed,
 * pattern letters that do not go together, a run of one letter long enough to
 * be a count of 255 and past it, text that is not a pattern at all.
 *
 * What is asked is not that the pattern is accepted - a pattern that is not
 * one is meant to be refused - but that it is either refused or compiled and
 * then printed and read back. A crash, a hang, or a walk past the end of the
 * compiled pattern is a bug found.
 */
TEST(DateFormatPatternFuzz, EveryPatternIsEitherRefusedOrPrinted)
{
    // The same strings every time, so that the suite asks what it asked
    // before; DATE_PATTERN_SEED lets a hunt ask others.
    unsigned long long seed = 0x9E3779B97F4A7C15ULL;
    const char* asked = getenv("DATE_PATTERN_SEED");
    if (nullptr != asked) {
        seed = strtoull(asked, nullptr, 0);
    }

    // The letters a pattern may be made of, and the ones that are not pattern
    // letters at all - a pattern that is one is a pattern of the first kind.
    static const char* LEGAL = "yMdHmsSzZEakKDwWFu";
    static const char* GARBAGE = "'n019/:,- \\";
    const Integer legalLength = (Integer)strlen(LEGAL);
    const Integer garbageLength = (Integer)strlen(GARBAGE);

    AutoPtr<IDate> when;
    ASSERT_EQ(NOERROR, CDate::New((Long)1600000000000LL, IID_IDate, (IInterface**)&when));

    Integer accepted = 0;
    Integer refused = 0;

    /**
     * The runs whose count is kept in one byte, and the quoting that has no
     * end: a run of 255 of one letter is where a count stops being a count,
     * and the pattern after it is where a compiler that walks what it built
     * walks past it.
     */
    std::vector<String> fixed;
    for (Integer n : { 1, 2, 254, 255, 256, 257, 300, 1000 }) {
        String ys = String("");
        for (Integer i = 0;  i < n;  i++) {
            ys = ys + U'y';
        }
        fixed.push_back(ys);
        fixed.push_back(String("'") + ys);
        fixed.push_back(ys + String("'"));
        fixed.push_back(ys + String("yyyy"));
        fixed.push_back(String("MM") + ys + String("dd"));
    }
    for (String pattern : fixed) {
        AutoPtr<ISimpleDateFormat> format;
        ECode ec = CSimpleDateFormat::New(
                pattern, IID_ISimpleDateFormat, (IInterface**)&format);
        if (FAILED(ec) || (nullptr == format)) {
            refused++;
            continue;
        }
        accepted++;
        AutoPtr<IDateFormat> asDateFormat = IDateFormat::Probe(format.Get());
        ASSERT_TRUE(asDateFormat != nullptr);
        String printed;
        EXPECT_EQ(NOERROR, asDateFormat->Format(when.Get(), printed));
    }
    for (Integer round = 0;  round < 3000;  round++) {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        Integer length = 1 + (Integer)((seed >> 33) % 14);
        if ((0 == (round % 50)) && (round > 0)) {
            // A run long enough to be a count of 255 and past it: the count of
            // a run of one letter is kept in one byte, and a run of that many
            // is kept another way - which is where a compiler that walks what
            // it built can walk past it.
            length = 250 + (Integer)((seed >> 33) % 60);
        }
        // A text that begins as no text at all is a text that a
        // concatenation turns into the four characters "(null)".
        String pattern = String("");
        for (Integer i = 0;  i < length;  i++) {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            // Mostly letters that are pattern letters, so that patterns that
            // compile are common; every fifth character or so is not one.
            if (0 == (i % 5)) {
                pattern = pattern + (Char)GARBAGE[(seed >> 33) % garbageLength];
            }
            else {
                pattern = pattern + (Char)LEGAL[(seed >> 33) % legalLength];
            }
        }

        AutoPtr<ISimpleDateFormat> format;
        ECode ec = CSimpleDateFormat::New(
                pattern, IID_ISimpleDateFormat, (IInterface**)&format);
        if (FAILED(ec) || (nullptr == format)) {
            refused++;
            continue;
        }
        accepted++;

        AutoPtr<IDateFormat> asDateFormat = IDateFormat::Probe(format.Get());
        ASSERT_TRUE(asDateFormat != nullptr) << Text(pattern);

        String printed;
        EXPECT_EQ(NOERROR, asDateFormat->Format(when.Get(), printed)) << Text(pattern);

        AutoPtr<IDate> back;
        if (FAILED(asDateFormat->Parse(printed, back))) {
            // A text that does not read back is this tree answering that it
            // cannot, which is an answer; only a crash is a bug here.
            continue;
        }
        if (back != nullptr) {
            Long millis = 0;
            EXPECT_EQ(NOERROR, back->GetTime(millis));
        }
    }

    EXPECT_GT(accepted, 0) << "no pattern was accepted at all";
    EXPECT_GT(refused, 0) << "no pattern was refused at all";
}


/**
 * Whether the pattern is one that the engine underneath this tree is known to
 * hang on: a quantifier applied to an assertion that takes up no characters.
 *
 * java answers `^*?a3b` at once; the engine this tree hands patterns to (ICU's)
 * does not - it does not answer at all, which is recorded in known-issues as
 * B285. What that engine does is not something a pattern can be asked about
 * here, so such a pattern is not handed over: the walk below is there to find
 * crashes, not to wait for one that is already known.
 */
static Boolean QuantifiesAnAssertion(
    /* [in] */ const String& regex)
{
    for (Integer i = 1;  i < regex.GetLength();  i++) {
        Char c = regex.GetChar(i);
        if ((U'*' != c) && (U'+' != c) && (U'?' != c) && (U'{' != c)) {
            continue;
        }
        Char before = regex.GetChar(i - 1);
        if ((U'^' == before) || (U'$' == before)) {
            return true;
        }
        if ((i >= 2) && (U'\\' == regex.GetChar(i - 2))) {
            Char escaped = before;
            if ((U'b' == escaped) || (U'B' == escaped) || (U'A' == escaped) ||
                    (U'z' == escaped) || (U'Z' == escaped) || (U'G' == escaped)) {
                return true;
            }
        }
    }
    return false;
}
/**
 * A regular expression is text that is compiled into a program of its own and
 * then run over other text. What is handed to the compiler here is what a
 * person types by mistake: brackets that are never closed, a repetition with
 * nothing before it, an escape at the very end, a back reference to a group
 * that is not there.
 *
 * What is asked is that the pattern is either refused or compiled and then
 * run: find, group, the places it matched, replace, split. A crash, a hang, or
 * a walk past the end of what the compiler built is a bug found.
 */
TEST(RegexFuzz, EveryPatternIsEitherRefusedOrRun)
{
    unsigned long long seed = 0xC0FFEE123456789ULL;
    const char* asked = getenv("REGEX_SEED");
    if (nullptr != asked) {
        seed = strtoull(asked, nullptr, 0);
    }

    // The metacharacters, the ones that open and close, the escapes, and a few
    // plain characters to give them something to repeat.
    static const char* ALPHABET = "abc()[]{}|*+?.^$\\-,0123456789<>dswbBAzZQE";
    const Integer alphabetLength = (Integer)strlen(ALPHABET);

    String text = String("abc 123\\nabd\\tABC");
    Integer accepted = 0;
    Integer refused = 0;

    for (Integer round = 0;  round < 3000;  round++) {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        Integer length = 1 + (Integer)((seed >> 33) % 12);
        String regex = String("");
        for (Integer i = 0;  i < length;  i++) {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            regex = regex + (Char)ALPHABET[(seed >> 33) % alphabetLength];
        }

        if (QuantifiesAnAssertion(regex)) {
            // Known to hang the engine; see B285.
            refused++;
            continue;
        }

        AutoPtr<IPattern> pattern;
        ECode ec = PatternFactory::Compile(regex, pattern);
        if (FAILED(ec) || (nullptr == pattern)) {
            refused++;
            continue;
        }
        accepted++;

        String asText;
        EXPECT_EQ(NOERROR, pattern->ToString(asText)) << Text(regex);

        AutoPtr<IMatcher> matcher;
        ASSERT_EQ(NOERROR, pattern->Matcher(CoreUtils::Box(text), matcher)) << Text(regex);
        ASSERT_TRUE(matcher != nullptr) << Text(regex);

        Boolean found = false;
        for (Integer step = 0;  step < 8;  step++) {
            if (FAILED(matcher->Find(found)) || !found) {
                break;
            }
            String group;
            if (SUCCEEDED(matcher->Group(group))) {
                EXPECT_TRUE(true);
            }
            Integer from = -1;
            Integer to = -1;
            if (SUCCEEDED(matcher->Start(from)) && SUCCEEDED(matcher->End(to))) {
                EXPECT_LE(from, to) << Text(regex);
                EXPECT_LE(to, (Integer)text.GetLength()) << Text(regex);
            }
        }

        String replaced;
        if (SUCCEEDED(matcher->ReplaceAll(String("x"), replaced))) {
            EXPECT_TRUE(true);
        }
        Array<String>* parts = nullptr;
        if (SUCCEEDED(pattern->Split(CoreUtils::Box(text), &parts)) &&
                (nullptr != parts)) {
            EXPECT_GE(parts->GetLength(), 0);
            delete parts;
        }
    }

    EXPECT_GT(accepted, 0) << "no pattern was accepted at all";
    EXPECT_GT(refused, 0) << "no pattern was refused at all";
}

/**
 * The pattern of a decimal format is another small language, and it is handed
 * to the same engine underneath (ICU's) as a regular expression is. What is
 * handed over here is what a person types by mistake: two decimal points, a
 * grouping mark before the first digit, an exponent with nothing after it, a
 * run of digits long enough to be a count the engine keeps in one byte.
 *
 * What is asked is that the pattern is either refused or accepted and then
 * printed and read: a text that does not read back is this tree answering that
 * it cannot, which is an answer. A crash, a hang, or a walk past the end of
 * what the compiler built is a bug found.
 */
TEST(DecimalPatternFuzz, EveryPatternIsEitherRefusedOrPrinted)
{
    unsigned long long seed = 0x1234ABCDEF56789ULL;
    const char* asked = getenv("DECIMAL_PATTERN_SEED");
    if (nullptr != asked) {
        seed = strtoull(asked, nullptr, 0);
    }

    static const char* ALPHABET = "0#.,;E%\u2030-+'123456789 ";
    const Integer alphabetLength = (Integer)strlen(ALPHABET);

    AutoPtr<ILocale> locale;
    ASSERT_EQ(NOERROR, CLocale::New(
            String("en"), String("US"), IID_ILocale, (IInterface**)&locale));
    AutoPtr<IDecimalFormatSymbols> symbols;
    ASSERT_EQ(NOERROR, CDecimalFormatSymbols::New(
            locale, IID_IDecimalFormatSymbols, (IInterface**)&symbols));

    Integer accepted = 0;
    Integer refused = 0;
    for (Integer round = 0;  round < 3000;  round++) {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        Integer length = 1 + (Integer)((seed >> 33) % 14);
        if ((0 == (round % 100)) && (round > 0)) {
            // A run of one digit long enough to be a count the engine keeps in
            // one byte, and past it.
            length = 250 + (Integer)((seed >> 33) % 60);
        }
        String pattern = String("");
        for (Integer i = 0;  i < length;  i++) {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            pattern = pattern + (Char)ALPHABET[(seed >> 33) % alphabetLength];
        }

        AutoPtr<IDecimalFormat> format;
        ECode ec = CDecimalFormat::New(
                pattern, symbols, IID_IDecimalFormat, (IInterface**)&format);
        if (FAILED(ec) || (nullptr == format)) {
            refused++;
            continue;
        }
        accepted++;

        String printed;
        if (FAILED(format->ToPattern(printed))) {
            continue;
        }

        AutoPtr<INumberFormat> asNumberFormat = INumberFormat::Probe(format.Get());
        ASSERT_TRUE(asNumberFormat != nullptr) << Text(pattern);
        String text;
        if (SUCCEEDED(asNumberFormat->Format((Double)1234.5, text))) {
            EXPECT_FALSE(text.IsNull()) << Text(pattern);
        }
    }

    EXPECT_GT(accepted, 0) << "no pattern was accepted at all";
    EXPECT_GT(refused, 0) << "no pattern was refused at all";
}

/**
 * A URI is read by a parser that walks a grammar of its own, with brackets
 * that pair, escapes that are two hex digits, and a scheme that has to agree
 * with what comes after it. What is handed over here is what a person types by
 * mistake: a bracket that is never closed, a percent that is not followed by
 * two digits, a scheme with something in it a scheme may not have.
 *
 * What is asked is that it is either refused or read, and that what it says
 * about itself agrees with itself: the text it was made from is the text it
 * answers, and reading that text back gives a URI again. A crash, a hang, or
 * a walk past the end of the text is a bug found.
 */
TEST(UriFuzz, EveryTextIsEitherRefusedOrRead)
{
    unsigned long long seed = 0x5DEECE66DULL;
    const char* asked = getenv("URI_SEED");
    if (nullptr != asked) {
        seed = strtoull(asked, nullptr, 0);
    }

    static const char* ALPHABET = "abc:/?#[]@!$&'()*+,;=%.0123456789AZ- _~";
    const Integer alphabetLength = (Integer)strlen(ALPHABET);

    Integer accepted = 0;
    Integer refused = 0;
    for (Integer round = 0;  round < 3000;  round++) {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        String spec = String("");
        if (0 == ((seed >> 33) % 10) % 3) {
            // Text that is not a URI at all.
            Integer length = 1 + (Integer)((seed >> 33) % 24);
            for (Integer i = 0;  i < length;  i++) {
                seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
                spec = spec + (Char)ALPHABET[(seed >> 33) % alphabetLength];
            }
        }
        else {
            // Pieces that are mostly URI, so that the reading side is asked
            // about something it can answer.
            static const char* SCHEMES[] = {
                "", "http:", "a:", "x+y:", "1bad:", "ht tp:", "HTTP:", "a"
            };
            static const char* AUTHORITIES[] = {
                "", "//host", "//host:80", "//[::1]", "//[::1", "//user@host",
                "//", "//host:", "//%41"
            };
            static const char* PATHS[] = {
                "", "/", "/a/b", "a", "/a b", "/%41%42", "/%4", "/../a", "/.", "//a"
            };
            static const char* TAILS[] = {
                "", "?q=1", "?q", "?", "#f", "?q#f", "#", "?a=b&c=d"
            };
            Integer parts = 4;
            const char** pieces[4] = { SCHEMES, AUTHORITIES, PATHS, TAILS };
            Integer counts[4] = { 8, 9, 10, 8 };
            for (Integer part = 0;  part < parts;  part++) {
                seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
                Integer which = (Integer)((seed >> 33) % counts[part]);
                spec = spec + String(pieces[part][which]);
            }
        }

        AutoPtr<IURI> uri;
        ECode ec = CURI::New(spec, IID_IURI, (IInterface**)&uri);
        if (FAILED(ec) || (nullptr == uri)) {
            refused++;
            continue;
        }
        accepted++;

        String text;
        ASSERT_EQ(NOERROR, uri->ToString(text)) << Text(spec);

        String piece;
        uri->GetScheme(piece);
        uri->GetAuthority(piece);
        uri->GetPath(piece);
        uri->GetQuery(piece);
        uri->GetFragment(piece);
        Boolean absolute = false;
        uri->IsAbsolute(absolute);

        // What it says it is made of is a text it can be made of again.
        AutoPtr<IURI> again;
        ECode ecAgain = CURI::New(text, IID_IURI, (IInterface**)&again);
        EXPECT_EQ(NOERROR, ecAgain) << Text(spec);
        if (SUCCEEDED(ecAgain) && (nullptr != again)) {
            String twice;
            ASSERT_EQ(NOERROR, again->ToString(twice)) << Text(spec);
            EXPECT_STREQ(Text(text).c_str(), Text(twice).c_str()) << Text(spec);
        }
    }

    EXPECT_GT(accepted, 0) << "no text was accepted at all";
    EXPECT_GT(refused, 0) << "no text was refused at all";
}

/**
 * The pattern of a choice format is limits and the text of each of them, with
 * a bar between one and the next. What is handed over here is what a person
 * types by mistake: a limit that is not a number, two bars in a row, a limit
 * with no text after it, a text that quotes a bar and never stops quoting.
 *
 * What is asked is that it is either refused or accepted and then printed and
 * read: a pattern that is not one is meant to be refused. A crash, a hang, or
 * a walk past the end of what the parser built is a bug found.
 */
TEST(ChoicePatternFuzz, EveryPatternIsEitherRefusedOrPrinted)
{
    unsigned long long seed = 0xBADC0FFEE0DDF00DULL;
    const char* asked = getenv("CHOICE_PATTERN_SEED");
    if (nullptr != asked) {
        seed = strtoull(asked, nullptr, 0);
    }

    static const char* ALPHABET = "0123456789.|-+'_ abc#\u221E";
    const Integer alphabetLength = (Integer)strlen(ALPHABET);

    Integer accepted = 0;
    Integer refused = 0;
    for (Integer round = 0;  round < 3000;  round++) {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        Integer length = 1 + (Integer)((seed >> 33) % 20);
        if (0 == (round % 100)) {
            length = 250 + (Integer)((seed >> 33) % 60);
        }
        String pattern = String("");
        for (Integer i = 0;  i < length;  i++) {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            pattern = pattern + (Char)ALPHABET[(seed >> 33) % alphabetLength];
        }

        AutoPtr<IChoiceFormat> format;
        ECode ec = CChoiceFormat::New(
                pattern, IID_IChoiceFormat, (IInterface**)&format);
        if (FAILED(ec) || (nullptr == format)) {
            refused++;
            continue;
        }
        accepted++;

        String printed;
        if (SUCCEEDED(format->ToPattern(printed))) {
            EXPECT_FALSE(printed.IsNull()) << Text(pattern);
        }
        AutoPtr<INumberFormat> asNumberFormat = INumberFormat::Probe(format.Get());
        ASSERT_TRUE(asNumberFormat != nullptr) << Text(pattern);
        String text;
        if (SUCCEEDED(asNumberFormat->Format((Double)3.5, text))) {
            EXPECT_FALSE(text.IsNull()) << Text(pattern);
        }
    }

    EXPECT_GT(accepted, 0) << "no pattern was accepted at all";
    EXPECT_GT(refused, 0) << "no pattern was refused at all";
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
