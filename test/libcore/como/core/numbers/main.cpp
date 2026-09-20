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

#include <como/core/Math.h>
#include <como/core/StringUtils.h>
#include <gtest/gtest.h>
#include <limits.h>
#include <math.h>

using namespace como;
using namespace como::core;

static const Integer INT_MIN_VALUE = (Integer)INT_MIN;
static const Integer INT_MAX_VALUE = (Integer)INT_MAX;
static const Long LONG_MIN_VALUE = (Long)LLONG_MIN;
static const Long LONG_MAX_VALUE = (Long)LLONG_MAX;

//-------------------------------------------------------------------------
// Reading a whole number out of a string
//-------------------------------------------------------------------------

static ECode ReadInteger(
    /* [in] */ const char* s,
    /* [in] */ Integer radix,
    /* [out] */ Integer& value)
{
    return StringUtils::ParseInteger(String(s), radix, value);
}

static ECode ReadLong(
    /* [in] */ const char* s,
    /* [in] */ Integer radix,
    /* [out] */ Long& value)
{
    return StringUtils::ParseLong(String(s), radix, value);
}

/**
 * A whole number is read the way Java reads it: an optional sign, then the
 * digits of the radix it was asked for, and nothing else.
 */
TEST(Numbers, AnIntegerIsReadInAnyRadix)
{
    struct Case {
        const char* mText;
        Integer mRadix;
        Integer mValue;
    };
    static const Case CASES[] = {
        { "0", 10, 0 },
        { "42", 10, 42 },
        { "-42", 10, -42 },
        { "+42", 10, 42 },
        { "00042", 10, 42 },
        { "2a", 16, 42 },
        { "2A", 16, 42 },
        { "-2a", 16, -42 },
        { "101010", 2, 42 },
        { "52", 8, 42 },
        { "zz", 36, 1295 },
        { "2147483647", 10, INT_MAX_VALUE },
        { "-2147483648", 10, INT_MIN_VALUE },
        // In a radix the whole width of the type is written out: the most
        // negative value is read with its sign, as it is in Java, while
        // the same digits without a sign are a value one past the greatest
        // one and are refused.
        { "7fffffff", 16, INT_MAX_VALUE },
        { "-80000000", 16, INT_MIN_VALUE },
    };
    static const Integer CASE_NUMBER = sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        Integer value = 0;
        EXPECT_EQ(NOERROR, ReadInteger(CASES[i].mText, CASES[i].mRadix, value))
                << CASES[i].mText << " radix " << CASES[i].mRadix;
        EXPECT_EQ(CASES[i].mValue, value)
                << CASES[i].mText << " radix " << CASES[i].mRadix;
    }
}

/**
 * What is not a whole number, or is one that does not fit, is refused with
 * E_NUMBER_FORMAT_EXCEPTION and leaves the out value alone.
 */
TEST(Numbers, AnIntegerThatIsNotOneIsRefused)
{
    struct Case {
        const char* mText;
        Integer mRadix;
    };
    static const Case CASES[] = {
        { "", 10 },
        { "+", 10 },
        { "-", 10 },
        { " 42", 10 },
        { "42 ", 10 },
        { "4 2", 10 },
        { "42abc", 10 },
        { "abc", 10 },
        { "1.5", 10 },
        { "--42", 10 },
        { "2147483648", 10 },
        { "-2147483649", 10 },
        { "80000001", 16 },
        { "80000000", 16 },
        { "99999999999999999999", 10 },
    };
    static const Integer CASE_NUMBER = sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        Integer value = 12345;
        EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                ReadInteger(CASES[i].mText, CASES[i].mRadix, value))
                << CASES[i].mText << " radix " << CASES[i].mRadix;
        EXPECT_EQ(12345, value) << CASES[i].mText;
    }

    // A radix is between Character::MIN_RADIX and Character::MAX_RADIX.
    Integer value = 0;
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ReadInteger("42", 1, value));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ReadInteger("42", 37, value));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ReadInteger("42", 0, value));

    // There is no string to read at all.
    value = 0;
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
            StringUtils::ParseInteger(String(nullptr), 10, value));
}

/**
 * A Long is read the same way, with the room of eight bytes.
 */
TEST(Numbers, ALongIsReadInAnyRadix)
{
    struct Case {
        const char* mText;
        Integer mRadix;
        Long mValue;
    };
    static const Case CASES[] = {
        { "0", 10, 0LL },
        { "42", 10, 42LL },
        { "-42", 10, -42LL },
        { "+42", 10, 42LL },
        { "2a", 16, 42LL },
        { "2147483648", 10, 2147483648LL },
        { "9223372036854775807", 10, LONG_MAX_VALUE },
        { "-9223372036854775808", 10, LONG_MIN_VALUE },
        { "7fffffffffffffff", 16, LONG_MAX_VALUE },
        { "-8000000000000000", 16, LONG_MIN_VALUE },
    };
    static const Integer CASE_NUMBER = sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        Long value = 0;
        EXPECT_EQ(NOERROR, ReadLong(CASES[i].mText, CASES[i].mRadix, value))
                << CASES[i].mText << " radix " << CASES[i].mRadix;
        EXPECT_EQ(CASES[i].mValue, value)
                << CASES[i].mText << " radix " << CASES[i].mRadix;
    }
}

/**
 * What does not fit in eight bytes is refused as well, and so is what is
 * not a whole number at all.
 */
TEST(Numbers, ALongThatIsNotOneIsRefused)
{
    static const char* CASES[] = {
        "", "+", "-", " 42", "42abc", "1.5",
        "9223372036854775808", "-9223372036854775809",
    };
    static const Integer CASE_NUMBER = sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        Long value = 12345;
        EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ReadLong(CASES[i], 10, value))
                << CASES[i];
        EXPECT_EQ(12345, value) << CASES[i];
    }

    // A value one past the most negative one, in the radix the whole
    // width of the type is written in.
    Long value = 0;
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ReadLong("8000000000000001", 16, value));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ReadLong("8000000000000000", 16, value));

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ReadLong("42", 1, value));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ReadLong("42", 37, value));
}

/**
 * A Byte and a Short are read as a whole number first, and then have to be
 * inside the range of the narrow type they are asked for.
 */
TEST(Numbers, AByteAndAShortAreReadWithinTheirRange)
{
    Byte b = 0;
    EXPECT_EQ(NOERROR, StringUtils::ParseByte(String("127"), 10, b));
    EXPECT_EQ(127, (Integer)b);
    EXPECT_EQ(NOERROR, StringUtils::ParseByte(String("-128"), 10, b));
    EXPECT_EQ(-128, (Integer)b);
    EXPECT_EQ(NOERROR, StringUtils::ParseByte(String("7f"), 16, b));
    EXPECT_EQ(127, (Integer)b);

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
            StringUtils::ParseByte(String("128"), 10, b));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
            StringUtils::ParseByte(String("-129"), 10, b));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
            StringUtils::ParseByte(String("80"), 16, b));

    Short s = 0;
    EXPECT_EQ(NOERROR, StringUtils::ParseShort(String("32767"), 10, s));
    EXPECT_EQ(32767, (Integer)s);
    EXPECT_EQ(NOERROR, StringUtils::ParseShort(String("-32768"), 10, s));
    EXPECT_EQ(-32768, (Integer)s);

    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
            StringUtils::ParseShort(String("32768"), 10, s));
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
            StringUtils::ParseShort(String("-32769"), 10, s));
}

//-------------------------------------------------------------------------
// Reading a real number out of a string
//-------------------------------------------------------------------------

/**
 * A real number is read in decimal and in hexadecimal notation, and the
 * three named values - infinity on either side and NaN - are read as well.
 */
TEST(Numbers, ARealIsReadFromDecimalAndHexadecimal)
{
    Float f = 0.0f;
    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("1.5"), f));
    EXPECT_FLOAT_EQ(1.5f, f);

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("-1.5"), f));
    EXPECT_FLOAT_EQ(-1.5f, f);

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String(".5"), f));
    EXPECT_FLOAT_EQ(0.5f, f);

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("5."), f));
    EXPECT_FLOAT_EQ(5.0f, f);

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("1e3"), f));
    EXPECT_FLOAT_EQ(1000.0f, f);

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("1.5E-2"), f));
    EXPECT_FLOAT_EQ(0.015f, f);

    // The hexadecimal notation of the Java class library: a hexadecimal
    // significand and a binary exponent.
    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("0x1.8p1"), f));
    EXPECT_FLOAT_EQ(3.0f, f);

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("0x1p4"), f));
    EXPECT_FLOAT_EQ(16.0f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("0.056789e-23"), d));
    EXPECT_DOUBLE_EQ(0.056789e-23, d);

    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("0x1.8p1"), d));
    EXPECT_DOUBLE_EQ(3.0, d);

    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("-0x0p0"), d));
    EXPECT_DOUBLE_EQ(0.0, d);
    EXPECT_EQ(1, signbit(d));

    // The three named values.
    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("Infinity"), f));
    EXPECT_TRUE(isinf(f));
    EXPECT_EQ(0, signbit(f));

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("-Infinity"), f));
    EXPECT_TRUE(isinf(f));
    EXPECT_EQ(1, signbit(f));

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("NaN"), f));
    EXPECT_TRUE(isnan(f));

    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("Infinity"), d));
    EXPECT_TRUE(isinf(d));
    EXPECT_EQ(0, signbit(d));

    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("-Infinity"), d));
    EXPECT_TRUE(isinf(d));
    EXPECT_EQ(1, signbit(d));

    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("NaN"), d));
    EXPECT_TRUE(isnan(d));

    // A named value is read with a sign in front of it as well: the name
    // starts after the sign, and the sign is what it says.
    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("+Infinity"), f));
    EXPECT_TRUE(isinf(f));
    EXPECT_EQ(0, signbit(f));

    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("-NaN"), f));
    EXPECT_TRUE(isnan(f));

    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("+Infinity"), d));
    EXPECT_TRUE(isinf(d));
    EXPECT_EQ(0, signbit(d));

    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("-NaN"), d));
    EXPECT_TRUE(isnan(d));

    // A negative zero is a value of its own, and the sign is kept.
    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("-0.0"), d));
    EXPECT_DOUBLE_EQ(0.0, d);
    EXPECT_EQ(1, signbit(d));
}

/**
 * What is not a real number is refused.
 */
TEST(Numbers, ARealThatIsNotOneIsRefused)
{
    static const char* CASES[] = {
        "", "   ", "abc", "1.2.3", "--1", "1e", "0x", "0xp1", "+",
    };
    static const Integer CASE_NUMBER = sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        Float f = 12345.0f;
        EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                StringUtils::ParseFloat(String(CASES[i]), f)) << CASES[i];
        EXPECT_FLOAT_EQ(12345.0f, f) << CASES[i];

        Double d = 12345.0;
        EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION,
                StringUtils::ParseDouble(String(CASES[i]), d)) << CASES[i];
        EXPECT_DOUBLE_EQ(12345.0, d) << CASES[i];
    }
}

//-------------------------------------------------------------------------
// Writing a number out
//-------------------------------------------------------------------------

/**
 * A whole number is written in decimal as it is, and in another radix
 * without the sign of the two's complement: the digits carry the sign.
 */
TEST(Numbers, AnIntegerIsWrittenInAnyRadix)
{
    EXPECT_STREQ("0", StringUtils::ToString((Integer)0).string());
    EXPECT_STREQ("42", StringUtils::ToString((Integer)42).string());
    EXPECT_STREQ("-42", StringUtils::ToString((Integer)-42).string());
    EXPECT_STREQ("2147483647", StringUtils::ToString(INT_MAX_VALUE).string());
    EXPECT_STREQ("-2147483648", StringUtils::ToString(INT_MIN_VALUE).string());

    EXPECT_STREQ("2a", StringUtils::ToString((Integer)42, 16).string());
    EXPECT_STREQ("-2a", StringUtils::ToString((Integer)-42, 16).string());
    EXPECT_STREQ("101010", StringUtils::ToString((Integer)42, 2).string());
    EXPECT_STREQ("52", StringUtils::ToString((Integer)42, 8).string());
    EXPECT_STREQ("z", StringUtils::ToString((Integer)35, 36).string());
    EXPECT_STREQ("7fffffff", StringUtils::ToString(INT_MAX_VALUE, 16).string());
    EXPECT_STREQ("-80000000", StringUtils::ToString(INT_MIN_VALUE, 16).string());

    // A radix outside of the one Character allows is written in decimal.
    EXPECT_STREQ("42", StringUtils::ToString((Integer)42, 1).string());
    EXPECT_STREQ("42", StringUtils::ToString((Integer)42, 37).string());
}

/**
 * A whole number is written as the bits it is: in octal and in
 * hexadecimal every bit of the width counts, sign included.
 */
TEST(Numbers, AnIntegerIsWrittenAsBits)
{
    EXPECT_STREQ("10", StringUtils::ToOctalString((Integer)8).string());
    EXPECT_STREQ("777", StringUtils::ToOctalString((Integer)511).string());
    EXPECT_STREQ("20000000000", StringUtils::ToOctalString(INT_MIN_VALUE).string());
    EXPECT_STREQ("17777777777", StringUtils::ToOctalString(INT_MAX_VALUE).string());

    EXPECT_STREQ("ff", StringUtils::ToHexString((Integer)255).string());
    EXPECT_STREQ("FF", StringUtils::ToHexString((Integer)255, true).string());
    EXPECT_STREQ("ffffffff", StringUtils::ToHexString((Integer)-1).string());
    EXPECT_STREQ("80000000", StringUtils::ToHexString(INT_MIN_VALUE).string());
    EXPECT_STREQ("7fffffff", StringUtils::ToHexString(INT_MAX_VALUE).string());
    EXPECT_STREQ("0", StringUtils::ToHexString((Integer)0).string());

    // Asking for more width than the number needs pads it on the left, and
    // no width of its own is ever lost.
    EXPECT_STREQ("00ff", StringUtils::ToHexString((Integer)255, false, 4).string());
    EXPECT_STREQ("ffffffff", StringUtils::ToHexString((Integer)-1, false, 8).string());
    EXPECT_STREQ("0000000000ff", StringUtils::ToHexString((Integer)255, false, 12).string());

    // A Long is written the same way over sixteen digits.
    EXPECT_STREQ("ff", StringUtils::ToHexString((Long)255).string());
    EXPECT_STREQ("ffffffffffffffff",
            StringUtils::ToHexString((Long)-1).string());
    EXPECT_STREQ("8000000000000000",
            StringUtils::ToHexString(LONG_MIN_VALUE).string());
    EXPECT_STREQ("1000000000000000000000",
            StringUtils::ToOctalString(LONG_MIN_VALUE).string());
}

/**
 * A Long is written out over the full width of eight bytes.
 */
TEST(Numbers, ALongIsWrittenInAnyRadix)
{
    EXPECT_STREQ("0", StringUtils::ToString((Long)0).string());
    EXPECT_STREQ("42", StringUtils::ToString((Long)42).string());
    EXPECT_STREQ("-42", StringUtils::ToString((Long)-42).string());
    EXPECT_STREQ("2147483648", StringUtils::ToString((Long)2147483648).string());
    EXPECT_STREQ("9223372036854775807", StringUtils::ToString(LONG_MAX_VALUE).string());
    EXPECT_STREQ("-9223372036854775808", StringUtils::ToString(LONG_MIN_VALUE).string());

    EXPECT_STREQ("2a", StringUtils::ToString((Long)42, 16).string());
    EXPECT_STREQ("-2a", StringUtils::ToString((Long)-42, 16).string());
    EXPECT_STREQ("7fffffffffffffff",
            StringUtils::ToString(LONG_MAX_VALUE, 16).string());

    // A radix outside of the one Character allows is written in decimal.
    EXPECT_STREQ("42", StringUtils::ToString((Long)42, 37).string());
}

/**
 * A real number is written the way the class library of Java writes it:
 * a decimal point, an exponent in the E notation, and the three named
 * values in words.
 */
TEST(Numbers, ARealIsWrittenTheWayJavaWritesIt)
{
    EXPECT_STREQ("1.5", StringUtils::ToString(1.5).string());
    EXPECT_STREQ("-2.25", StringUtils::ToString(-2.25).string());
    EXPECT_STREQ("0.0", StringUtils::ToString(0.0).string());
    EXPECT_STREQ("-0.0", StringUtils::ToString(-0.0).string());
    EXPECT_STREQ("1.0E20", StringUtils::ToString(1.0e20).string());
    EXPECT_STREQ("1.0", StringUtils::ToString(1.0f).string());
    EXPECT_STREQ("0.1", StringUtils::ToString(0.1f).string());

    EXPECT_STREQ("Infinity", StringUtils::ToString(1.0 / 0.0).string());
    EXPECT_STREQ("-Infinity", StringUtils::ToString(-1.0 / 0.0).string());
    EXPECT_STREQ("NaN", StringUtils::ToString(0.0 / 0.0).string());
}

//-------------------------------------------------------------------------
// The bits of a number
//-------------------------------------------------------------------------

/**
 * The bits of a number are counted the way Java counts them: a number
 * without a bit set has no highest one and answers the width of the type
 * in zero bits.
 */
TEST(Numbers, TheBitsOfANumberAreCounted)
{
    EXPECT_EQ(0, Math::HighestOneBit((Integer)0));
    EXPECT_EQ(1, Math::HighestOneBit((Integer)1));
    EXPECT_EQ(2, Math::HighestOneBit((Integer)3));
    EXPECT_EQ(0x40000000, Math::HighestOneBit(INT_MAX_VALUE));
    EXPECT_EQ((Integer)0x80000000, Math::HighestOneBit(INT_MIN_VALUE));
    EXPECT_EQ((Integer)0x80000000, Math::HighestOneBit((Integer)-1));

    EXPECT_EQ(32, Math::NumberOfLeadingZeros((Integer)0));
    EXPECT_EQ(31, Math::NumberOfLeadingZeros((Integer)1));
    EXPECT_EQ(0, Math::NumberOfLeadingZeros(INT_MIN_VALUE));
    EXPECT_EQ(0, Math::NumberOfLeadingZeros((Integer)-1));
    EXPECT_EQ(1, Math::NumberOfLeadingZeros(INT_MAX_VALUE));
    EXPECT_EQ(64, Math::NumberOfLeadingZeros((Long)0));
    EXPECT_EQ(63, Math::NumberOfLeadingZeros((Long)1));
    EXPECT_EQ(0, Math::NumberOfLeadingZeros(LONG_MIN_VALUE));

    EXPECT_EQ(32, Math::NumberOfTrailingZeros((Integer)0));
    EXPECT_EQ(0, Math::NumberOfTrailingZeros((Integer)1));
    EXPECT_EQ(3, Math::NumberOfTrailingZeros((Integer)8));
    EXPECT_EQ(31, Math::NumberOfTrailingZeros(INT_MIN_VALUE));
    EXPECT_EQ(0, Math::NumberOfTrailingZeros((Integer)-1));

    EXPECT_EQ(0, Math::BitCount((Integer)0));
    EXPECT_EQ(8, Math::BitCount((Integer)255));
    EXPECT_EQ(32, Math::BitCount((Integer)-1));
    EXPECT_EQ(31, Math::BitCount(INT_MAX_VALUE));
    EXPECT_EQ(1, Math::BitCount(INT_MIN_VALUE));
}

/**
 * The bytes of a number are reversed the way a little endian machine
 * reads them.
 */
TEST(Numbers, TheBytesOfANumberAreReversed)
{
    EXPECT_EQ(0x0201, (Integer)Math::ReverseBytes((Short)0x0102));
    EXPECT_EQ(0x04030201, Math::ReverseBytes((Integer)0x01020304));
    EXPECT_EQ(0x0807060504030201LL,
            Math::ReverseBytes((Long)0x0102030405060708LL));
    EXPECT_EQ(0, Math::ReverseBytes((Integer)0));
    EXPECT_EQ(-1, Math::ReverseBytes((Integer)-1));

    /**
     * Half of the values of a Short are negative ones, and the bytes of a
     * negative value are turned around out of the bits it is made of, not
     * out of the number: shifting a negative value is not a thing the
     * language answers for.
     */
    EXPECT_EQ((Short)-2, Math::ReverseBytes((Short)-257));
    EXPECT_EQ((Short)128, Math::ReverseBytes((Short)-32768));
    EXPECT_EQ((Short)-1, Math::ReverseBytes((Short)-1));
}

/**
 * A Float and the 32 bits it is made of agree both ways, and NaN is
 * answered in the one canonical form.
 */
TEST(Numbers, AFloatAndItsBitsAgree)
{
    EXPECT_EQ(0x3fc00000, Math::FloatToIntegerBits(1.5f));
    EXPECT_FLOAT_EQ(1.5f, Math::IntegerBitsToFloat(0x3fc00000));
    EXPECT_FLOAT_EQ(-1.5f, Math::IntegerBitsToFloat((Integer)0xbfc00000));

    EXPECT_EQ(0x7f800000, Math::FloatToIntegerBits(1.0f / 0.0f));
    EXPECT_EQ((Integer)0xff800000, Math::FloatToIntegerBits(-1.0f / 0.0f));
    EXPECT_EQ(0, Math::FloatToIntegerBits(0.0f));
    EXPECT_EQ((Integer)0x80000000, Math::FloatToIntegerBits(-0.0f));

    // Every NaN is answered as the one Java answers, whichever payload it
    // was made with.
    EXPECT_EQ(0x7fc00000, Math::FloatToIntegerBits(0.0f / 0.0f));
    EXPECT_EQ(0x7fc00000, Math::FloatToIntegerBits(Math::IntegerBitsToFloat(0x7fc00001)));

    // The raw bits are the bits as they are, NaN payload included.
    EXPECT_EQ(0x7fc00001, Math::FloatToRawIntegerBits(Math::IntegerBitsToFloat(0x7fc00001)));

    // Whatever the bits are, they come back out of the round trip as they
    // went in, NaN included.
    static const Integer BITS[] = { 0, 1, 0x3fc00000, 0x7f800000, 0x7fc00001,
            (Integer)0x80000000, (Integer)0xffffffff };
    static const Integer BIT_NUMBER = sizeof(BITS) / sizeof(BITS[0]);
    for (Integer i = 0; i < BIT_NUMBER; i++) {
        EXPECT_EQ(BITS[i], Math::FloatToRawIntegerBits(Math::IntegerBitsToFloat(BITS[i])))
                << "bits " << BITS[i];
    }
}

/**
 * A Double and the 64 bits it is made of agree both ways, and the raw
 * bits keep a NaN payload that the canonical form drops.
 */
TEST(Numbers, ADoubleAndItsBitsAgree)
{
    EXPECT_EQ(0x3ff8000000000000LL, Math::DoubleToLongBits(1.5));
    EXPECT_DOUBLE_EQ(1.5, Math::LongBitsToDouble(0x3ff8000000000000LL));
    EXPECT_DOUBLE_EQ(-1.5, Math::LongBitsToDouble((Long)0xbff8000000000000LL));

    EXPECT_EQ(0x7ff0000000000000LL, Math::DoubleToLongBits(1.0 / 0.0));
    EXPECT_EQ((Long)0xfff0000000000000LL, Math::DoubleToLongBits(-1.0 / 0.0));
    EXPECT_EQ(0LL, Math::DoubleToLongBits(0.0));
    EXPECT_EQ((Long)0x8000000000000000LL, Math::DoubleToLongBits(-0.0));

    EXPECT_EQ(0x7ff8000000000000LL, Math::DoubleToLongBits(0.0 / 0.0));
    EXPECT_EQ(0x7ff8000000000000LL,
            Math::DoubleToLongBits(Math::LongBitsToDouble(0x7ff8000000000001LL)));
    EXPECT_EQ(0x7ff8000000000001LL,
            Math::DoubleToRawLongBits(Math::LongBitsToDouble(0x7ff8000000000001LL)));

    static const Long BITS[] = { 0LL, 1LL, 0x3ff8000000000000LL,
            0x7ff0000000000000LL, 0x7ff8000000000001LL,
            (Long)0x8000000000000000LL, (Long)0xffffffffffffffffLL };
    static const Integer BIT_NUMBER = sizeof(BITS) / sizeof(BITS[0]);
    for (Integer i = 0; i < BIT_NUMBER; i++) {
        EXPECT_EQ(BITS[i], Math::DoubleToRawLongBits(Math::LongBitsToDouble(BITS[i])))
                << "bits " << BITS[i];
    }
}

/**
 * Two real numbers are ordered as numbers and not as bits: NaN is the
 * greatest of them, and a zero is greater than the zero of the other sign.
 */
TEST(Numbers, TwoRealNumbersAreOrdered)
{
    EXPECT_EQ(0, Math::Compare(1.5, 1.5));
    EXPECT_EQ(-1, Math::Compare(1.5, 2.5));
    EXPECT_EQ(1, Math::Compare(2.5, 1.5));

    EXPECT_EQ(1, Math::Compare(0.0, -0.0));
    EXPECT_EQ(-1, Math::Compare(-0.0, 0.0));
    EXPECT_EQ(0, Math::Compare(-0.0, -0.0));

    EXPECT_EQ(0, Math::Compare(0.0 / 0.0, 0.0 / 0.0));
    EXPECT_EQ(1, Math::Compare(0.0 / 0.0, 0.0));
    EXPECT_EQ(-1, Math::Compare(0.0, 0.0 / 0.0));

    EXPECT_EQ(-1, Math::Compare(-1.0 / 0.0, 0.0));
    EXPECT_EQ(1, Math::Compare(1.0 / 0.0, 0.0));
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
