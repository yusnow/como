//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#include "como/core/CoreUtils.h"
#include "como/core/Math.h"
#include "como/core/StringUtils.h"
#include "como.util.CFormatter.h"
#include "como.util.IFormatter.h"
#include "como/text/NumberFormatFactory.h"
#include "como/util/CalendarFactory.h"
#include "como/util/LocaleFactory.h"
#include "como/util/TimeZoneFactory.h"
#include "como.core.IBoolean.h"
#include "como.core.IChar.h"
#include "como.math.CBigDecimal.h"
#include "como.math.IBigDecimal.h"
#include "como.text.IDecimalFormat.h"
#include "como.text.IDecimalFormatSymbols.h"
#include "como.text.CDecimalFormatSymbols.h"
#include "como.text.INumberFormat.h"
#include "como.util.CLocale.h"
#include "como.util.ICalendar.h"
#include "como.util.ILocale.h"
#include "como.util.ITimeZone.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::StringUtils;
using como::math::CBigDecimal;
using como::math::IBigDecimal;
using como::math::IID_IBigDecimal;
using como::text::IDecimalFormat;
using como::text::IDecimalFormatSymbols;
using como::text::INumberFormat;
using como::text::NumberFormatFactory;
using como::util::CalendarFactory;
using como::util::CLocale;
using como::util::CFormatter;
using como::util::IFormatter;
using como::util::IID_IFormatter;
using como::util::IID_ILocale;
using como::util::ICalendar;
using como::util::ILocale;
using como::util::LocaleFactory;
using como::util::ITimeZone;
using como::util::TimeZoneFactory;

static Char ArabicExponentFirstChar(ILocale* locale)
{
    AutoPtr<IDecimalFormatSymbols> symbols;
    EXPECT_EQ(NOERROR, como::text::CDecimalFormatSymbols::New(
            locale, como::text::IID_IDecimalFormatSymbols, (IInterface**)&symbols));
    if (symbols == nullptr) return 0;
    String separator;
    EXPECT_EQ(NOERROR, symbols->GetExponentSeparator(separator));
    EXPECT_EQ(2, separator.GetLength());
    EXPECT_EQ(0x0633, separator.GetChar(1));
    return separator.GetChar(0);
}

TEST(FormatterTest, TestNumberLocalization)
{
    AutoPtr<ILocale> arabic;
    CLocale::New(String("ar"), IID_ILocale, (IInterface**)&arabic);

    Array<IInterface*> args{ CoreUtils::Box(1234567890) };
    String arabicStr = StringUtils::Format(arabic, String("12 %d 34"), &args);
    Array<Char> arabicChars{
        U'1', U'2', U' ',
        0x0661, 0x0662, 0x0663, 0x0664, 0x0665, 0x0666, 0x0667, 0x0668, 0x0669, 0x0660,
        U' ', U'3', U'4'
    };
    EXPECT_STREQ(arabicStr.string(), String(arabicChars).string());

    arabicStr = StringUtils::Format(arabic, String("12 %,d 34"), &args);
    arabicChars = {
        U'1', U'2', U' ',
        0x0661, 0x066c, 0x0662, 0x0663, 0x0664, 0x066c, 0x0665, 0x0666, 0x0667, 0x066c, 0x0668, 0x0669, 0x0660,
        U' ', U'3', U'4'
    };
    EXPECT_STREQ(arabicStr.string(), String(arabicChars).string());

    args = { CoreUtils::Box(1.23) };
    arabicStr = StringUtils::Format(arabic, String("12 %.3e 34"), &args);
    // ICU locale data can choose either alef or alef with hamza here.
    // Check the symbol against DecimalFormatSymbols for this locale.
    arabicChars = {
        U'1', U'2', U' ',
        0x0661, 0x066b, 0x0662, 0x0663, 0x0660, ArabicExponentFirstChar(arabic), 0x0633, U'+', 0x0660, 0x0660,
        U' ', U'3', U'4'
    };
    EXPECT_STREQ(arabicStr.string(), String(arabicChars).string());

    arabicStr = StringUtils::Format(arabic, String("12 %.3f 34"), &args);
    arabicChars = {
        U'1', U'2', U' ',
        0x0661, 0x066b, 0x0662, 0x0663, 0x0660,
        U' ', U'3', U'4'
    };
    EXPECT_STREQ(arabicStr.string(), String(arabicChars).string());

    arabicStr = StringUtils::Format(arabic, String("12 %.3g 34"), &args);
    arabicChars = {
        U'1', U'2', U' ',
        0x0661, 0x066b, 0x0662, 0x0663,
        U' ', U'3', U'4'
    };
    EXPECT_STREQ(arabicStr.string(), String(arabicChars).string());
    // And date/time formatting (we assume that all time/date number formatting is done by the
    // same code, so this is representative):
    AutoPtr<ITimeZone> tz;
    TimeZoneFactory::GetTimeZone(String("GMT-08:00"), &tz);
    AutoPtr<ICalendar> c;
    CalendarFactory::GetInstance(tz, &c);
    c->SetTimeInMillis(0);
    args = { c };
    arabicStr = StringUtils::Format(arabic, String("12 %tT 34"), &args);
    arabicChars = {
        U'1', U'2', U' ',
        0x0661, 0x0666, U':', 0x0660, 0x0660, U':', 0x0660, 0x0660,
        U' ', U'3', U'4'
    };
    EXPECT_STREQ(arabicStr.string(), String(arabicChars).string());
    // These shouldn't get localized:
    arabicStr = StringUtils::Format(arabic, String("1234"), nullptr);
    EXPECT_STREQ(arabicStr.string(), "1234");
    args = { CoreUtils::Box(String("1234")) };
    arabicStr = StringUtils::Format(arabic, String("%s"), &args);
    EXPECT_STREQ(arabicStr.string(), "1234");
    args = { CoreUtils::Box(1234) };
    arabicStr = StringUtils::Format(arabic, String("%s"), &args);
    EXPECT_STREQ(arabicStr.string(), "1234");
    args = { CoreUtils::Box(1234) };
    arabicStr = StringUtils::Format(arabic, String("%o"), &args);
    EXPECT_STREQ(arabicStr.string(), "2322");
    args = { CoreUtils::Box(1234) };
    arabicStr = StringUtils::Format(arabic, String("%x"), &args);
    EXPECT_STREQ(arabicStr.string(), "4d2");
    args = { CoreUtils::Box(1.0) };
    arabicStr = StringUtils::Format(arabic, String("%a"), &args);
    EXPECT_STREQ(arabicStr.string(), "0x1.0p0");
}

TEST(FormatterTest, TestInternationalizedExponent)
{
    AutoPtr<ILocale> eng;
    LocaleFactory::GetENGLISH(&eng);

    Array<IInterface*> args{ CoreUtils::Box(100.0) };
    String engStr = StringUtils::Format(eng, String("%.0E"), &args);
    EXPECT_STREQ(engStr.string(), "1E+02");

    engStr = StringUtils::Format(eng, String("%.0e"), &args);
    EXPECT_STREQ(engStr.string(), "1e+02");

    AutoPtr<ILocale> arabic;
    CLocale::New(String("ar"), IID_ILocale, (IInterface**)&arabic);

    String arabicStr = StringUtils::Format(arabic, String("%.0E"), &args);
    Array<Char> arabicChars{
        0x0661, ArabicExponentFirstChar(arabic), 0x0633, U'+', 0x0660, 0x0662
    };
    EXPECT_STREQ(arabicStr.string(), String(arabicChars).string());

    arabicStr = StringUtils::Format(arabic, String("%.0e"), &args);
    arabicChars = {
        0x0661, ArabicExponentFirstChar(arabic), 0x0633, U'+', 0x0660, 0x0662
    };
    EXPECT_STREQ(arabicStr.string(), String(arabicChars).string());

    AutoPtr<ILocale> et;
    CLocale::New(String("et"), IID_ILocale, (IInterface**)&et);

    String etStr = StringUtils::Format(et, String("%.0E"), &args);
    Array<Char> etChars = {
        U'1', 0x00d7, U'1', U'0', U'^', U'+', U'0', U'2'
    };
    EXPECT_STREQ(etStr.string(), String(etChars).string());

    etStr = StringUtils::Format(et, String("%.0e"), &args);
    etChars = {
        U'1', 0x00d7, U'1', U'0', U'^', U'+', U'0', U'2'
    };
    EXPECT_STREQ(etStr.string(), String(etChars).string());
}

TEST(FormatterTest, TestUppercaseConversiont)
{
    AutoPtr<ILocale> us;
    LocaleFactory::GetENGLISH(&us);

    Array<IInterface*> args{ CoreUtils::Box(String("jakob arjouni")) };
    String usStr = StringUtils::Format(us, String("%S"), &args);
    EXPECT_STREQ(usStr.string(), "JAKOB ARJOUNI");

#ifdef __aarch64__
    AutoPtr<ILocale> tr;
    CLocale::New(String("tr"), String("TR"), IID_ILocale, (IInterface**)&tr);
    String trStr = StringUtils::Format(tr, String("%S"), &args);
    Array<Char> trChars{ 0x0130 };
    EXPECT_STREQ(trStr.string(), (String("JAKOB ARJOUN") + String(trChars)).string());
#endif
}

TEST(FormatterTest, TestNumberFormatReuse)
{
    Array<IInterface*> args{ CoreUtils::Box(7.0), CoreUtils::Box(7) };
    String usStr = StringUtils::Format(String("%.6f %d"), &args);
    EXPECT_STREQ(usStr.string(), "7.000000 7");
}

TEST(FormatterTest, TestGrouping)
{
    // The interesting case is -123, where you might naively output "-,123" if you're just
    // inserting a separator every three characters. The cases where there are three digits
    // before the first separator may also be interesting.
    Array<IInterface*> args{ CoreUtils::Box(-1) };
    String usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-1");

    args = { CoreUtils::Box(-12) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-12");

    args = { CoreUtils::Box(-123) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-123");

    args = { CoreUtils::Box(-1234) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-1,234");

    args = { CoreUtils::Box(-12345) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-12,345");

    args = { CoreUtils::Box(-123456) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-123,456");

    args = { CoreUtils::Box(-1234567) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-1,234,567");

    args = { CoreUtils::Box(-12345678) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-12,345,678");

    args = { CoreUtils::Box(-123456789) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "-123,456,789");

    args = { CoreUtils::Box(1) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "1");

    args = { CoreUtils::Box(12) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "12");

    args = { CoreUtils::Box(123) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "123");

    args = { CoreUtils::Box(1234) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "1,234");

    args = { CoreUtils::Box(12345) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "12,345");

    args = { CoreUtils::Box(123456) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "123,456");

    args = { CoreUtils::Box(1234567) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "1,234,567");

    args = { CoreUtils::Box(12345678) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "12,345,678");

    args = { CoreUtils::Box(123456789) };
    usStr = StringUtils::Format(String("%,d"), &args);
    EXPECT_STREQ(usStr.string(), "123,456,789");
}

TEST(FormatterTest, TestFormatNull)
{
    // We fast-path %s and %d (with no configuration) but need to make sure we handle the
    // special case of the null argument...
    AutoPtr<ILocale> us;
    LocaleFactory::GetENGLISH(&us);

    String usStr = StringUtils::Format(us, String("%s"), nullptr);
    EXPECT_STREQ(usStr.string(), "null");

    usStr = StringUtils::Format(us, String("%d"), nullptr);
    EXPECT_STREQ(usStr.string(), "null");

    usStr = StringUtils::Format(us, String("%%"), nullptr);
    EXPECT_STREQ(usStr.string(), "%");
}

TEST(FormatterTest, TestBigDecimalFormatting)
{
    AutoPtr<IBigDecimal> bd;
    CBigDecimal::New(String("20.00000"), IID_IBigDecimal, (IInterface**)&bd);
    Array<IInterface*> args{ bd };
    String result = StringUtils::Format(String("%.2f"), &args);
    EXPECT_STREQ(result.string(), "20.00");

    bd = nullptr;
    CBigDecimal::New(String("20.000000"), IID_IBigDecimal, (IInterface**)&bd);
    args = { bd };
    result = StringUtils::Format(String("%.2f"), &args);
    EXPECT_STREQ(result.string(), "20.00");

    bd = nullptr;
    CBigDecimal::New(String(".2"), IID_IBigDecimal, (IInterface**)&bd);
    args = { bd };
    result = StringUtils::Format(String("%.2f"), &args);
    EXPECT_STREQ(result.string(), "0.20");

    bd = nullptr;
    CBigDecimal::New(String("2"), IID_IBigDecimal, (IInterface**)&bd);
    args = { bd };
    result = StringUtils::Format(String("%.2f"), &args);
    EXPECT_STREQ(result.string(), "2.00");

    bd = nullptr;
    CBigDecimal::New(String("-2"), IID_IBigDecimal, (IInterface**)&bd);
    args = { bd };
    result = StringUtils::Format(String("%.2f"), &args);
    EXPECT_STREQ(result.string(), "-2.00");

    bd = nullptr;
    CBigDecimal::New(String("200000000000000000000000"), IID_IBigDecimal, (IInterface**)&bd);
    args = { bd };
    result = StringUtils::Format(String("%.2f"), &args);
    EXPECT_STREQ(result.string(), "200000000000000000000000.00");

    bd = nullptr;
    CBigDecimal::New(String("2000000000000000000000000000000000000000000000000"), IID_IBigDecimal, (IInterface**)&bd);
    args = { bd };
    result = StringUtils::Format(String("%.2f"), &args);
    EXPECT_STREQ(result.string(), "2000000000000000000000000000000000000000000000000.00");
}

TEST(FormatterTest, Test42936)
{
    Array<IInterface*> args{ CoreUtils::Box(0.0) };
    String result = StringUtils::Format(String("%.15g"), &args);
    EXPECT_STREQ(result.string(), "0.00000000000000");
}

TEST(FormatterTest, TestGroupingSizeZero)
{
#ifdef __aarch64__
    AutoPtr<ILocale> localeWithoutGrouping;
    CLocale::New(String("en"), String("US"), String("POSIX"), IID_ILocale, (IInterface**)&localeWithoutGrouping);
    AutoPtr<INumberFormat> nf;
    NumberFormatFactory::GetInstance(localeWithoutGrouping, nf);
    IDecimalFormat* decimalFormat = IDecimalFormat::Probe(nf);

    // Confirm the locale is still a good example: it has a group separator, but no grouping in
    // the default decimal format.
    Integer groupingSize;
    decimalFormat->GetGroupingSize(groupingSize);
    EXPECT_EQ(0, groupingSize);
    Boolean groupingUsed;
    decimalFormat->IsGroupingUsed(groupingUsed);
    EXPECT_FALSE(groupingUsed);
    AutoPtr<IDecimalFormatSymbols> symbols;
    decimalFormat->GetDecimalFormatSymbols(symbols);
    Char separator;
    symbols->GetGroupingSeparator(separator);
    EXPECT_TRUE(separator != U'\0');
#endif
}

TEST(FormatterTest, TestBooleanAndCharacterConversions)
{
    Array<IInterface*> args{ CoreUtils::Box((Boolean)true) };
    EXPECT_STREQ("true", StringUtils::Format(String("%b"), &args).string());

    args = { CoreUtils::Box((Boolean)false) };
    EXPECT_STREQ("false", StringUtils::Format(String("%b"), &args).string());

    // Anything that is there is true, and nothing at all is false.
    args = { CoreUtils::Box(String("como")) };
    EXPECT_STREQ("true", StringUtils::Format(String("%b"), &args).string());
    EXPECT_STREQ("false", StringUtils::Format(String("%b"), nullptr).string());

    // A character is written out as it is, and in uppercase when that is
    // what is asked for.
    args = { CoreUtils::Box((Char)U'a') };
    EXPECT_STREQ("a", StringUtils::Format(String("%c"), &args).string());
    EXPECT_STREQ("A", StringUtils::Format(String("%C"), &args).string());
}

TEST(FormatterTest, TestStringPrecisionAndCase)
{
    // A precision cuts a string down to that many characters, and the
    // uppercase of a string is written out when that is asked for.
    Array<IInterface*> args{ CoreUtils::Box(String("como")) };
    EXPECT_STREQ("como", StringUtils::Format(String("%s"), &args).string());
    EXPECT_STREQ("COMO", StringUtils::Format(String("%S"), &args).string());
    EXPECT_STREQ("co", StringUtils::Format(String("%.2s"), &args).string());
}

TEST(FormatterTest, TestWidthAndFlags)
{
    Array<IInterface*> args{ CoreUtils::Box(42) };

    // A width is filled out with spaces, and to the right of the number
    // when that is asked for.
    EXPECT_STREQ("  42", StringUtils::Format(String("%4d"), &args).string());
    EXPECT_STREQ("42  ", StringUtils::Format(String("%-4d"), &args).string());

    // Zeros, a sign, and a space in the place of the sign of a number
    // that is not a negative one.
    EXPECT_STREQ("0042", StringUtils::Format(String("%04d"), &args).string());
    EXPECT_STREQ("+42", StringUtils::Format(String("%+d"), &args).string());
    EXPECT_STREQ(" 42", StringUtils::Format(String("% d"), &args).string());

    // A negative number is written in brackets when that is asked for.
    args = { CoreUtils::Box(-42) };
    EXPECT_STREQ("(42)", StringUtils::Format(String("%(d"), &args).string());

    // The base of a number is written out with it when that is asked for.
    args = { CoreUtils::Box(255) };
    EXPECT_STREQ("0xff", StringUtils::Format(String("%#x"), &args).string());
    EXPECT_STREQ("0XFF", StringUtils::Format(String("%#X"), &args).string());
    EXPECT_STREQ("0377", StringUtils::Format(String("%#o"), &args).string());
    EXPECT_STREQ("FF", StringUtils::Format(String("%X"), &args).string());

    // A negative number is written out as the bits of it are.
    args = { CoreUtils::Box(-1) };
    EXPECT_STREQ("ffffffff", StringUtils::Format(String("%x"), &args).string());
}

TEST(FormatterTest, TestTheArgumentThatIsAskedFor)
{
    // The argument of a stated place is the one that is written out, and
    // the same one is written out as often as it is asked for.
    Array<IInterface*> args{ CoreUtils::Box(String("one")),
                             CoreUtils::Box(String("two")) };
    EXPECT_STREQ("two one", StringUtils::Format(String("%2$s %1$s"), &args).string());
    EXPECT_STREQ("two one two", StringUtils::Format(String("%2$s %1$s %2$s"), &args).string());
}

TEST(FormatterTest, TestTheHashOfAnArgument)
{
    // The hash of a string of one letter is the one of that letter, and it
    // is written out in hexadecimal.
    Array<IInterface*> args{ CoreUtils::Box(String("a")) };
    EXPECT_STREQ("61", StringUtils::Format(String("%h"), &args).string());
    EXPECT_STREQ("61", StringUtils::Format(String("%H"), &args).string());
}

TEST(FormatterTest, TestTheEndOfTheLineAndThePercentSign)
{
    // The end of a line is written out as one, and so is a percent sign.
    EXPECT_STREQ("a\nb", StringUtils::Format(String("a%nb"), nullptr).string());
    EXPECT_STREQ("100%", StringUtils::Format(String("100%%"), nullptr).string());
}

TEST(FormatterTest, TestTheDateAndTheTime)
{
    AutoPtr<ITimeZone> tz;
    TimeZoneFactory::GetTimeZone(String("GMT"), &tz);
    AutoPtr<ICalendar> calendar;
    CalendarFactory::GetInstance(tz, &calendar);
    calendar->SetTimeInMillis(0);

    // The beginning of 1970 in Greenwich is the first of January, at
    // midnight of a Thursday.
    Array<IInterface*> args{ calendar };
    EXPECT_STREQ("1970-01-01", StringUtils::Format(String("%tF"), &args).string());
    EXPECT_STREQ("00:00:00", StringUtils::Format(String("%tT"), &args).string());
    EXPECT_STREQ("00:00", StringUtils::Format(String("%tR"), &args).string());
    EXPECT_STREQ("1970", StringUtils::Format(String("%tY"), &args).string());
    EXPECT_STREQ("01", StringUtils::Format(String("%tm"), &args).string());
    EXPECT_STREQ("01", StringUtils::Format(String("%td"), &args).string());
    EXPECT_STREQ("00", StringUtils::Format(String("%tH"), &args).string());
}

/**
 * A width is how wide the whole conversion comes out, and the exponent of a
 * scientific conversion is part of that width: the figures are filled out to
 * what is left of it once the exponent has taken its own room. Padding them
 * to the whole width instead puts out a line longer than the width asked for.
 *
 * What java.util.Formatter answers for each of these, from
 * String.format(Locale.US, spec, value).
 */
struct ZeroPaddedFloatCase
{
    const char* spec;
    Long bits;
    const char* expected;
};

static const ZeroPaddedFloatCase THE_ZERO_PADDED_FLOATS[] = {
    { "%+012.4e", (Long)0x0ULL, "+00.0000e+00" },
    { "%012.4e", (Long)0x0ULL, "000.0000e+00" },
    { "% 012.4e", (Long)0x0ULL, " 00.0000e+00" },
    { "%016.4e", (Long)0x0ULL, "0000000.0000e+00" },
    { "%012.4E", (Long)0x0ULL, "000.0000E+00" },
    { "%+013.4e", (Long)0x0ULL, "+000.0000e+00" },
    { "%013.4g", (Long)0x0ULL, "000000000.000" },
    { "%+012.4e", (Long)0x8000000000000000ULL, "-00.0000e+00" },
    { "%012.4e", (Long)0x8000000000000000ULL, "-00.0000e+00" },
    { "% 012.4e", (Long)0x8000000000000000ULL, "-00.0000e+00" },
    { "%016.4e", (Long)0x8000000000000000ULL, "-000000.0000e+00" },
    { "%012.4E", (Long)0x8000000000000000ULL, "-00.0000E+00" },
    { "%+013.4e", (Long)0x8000000000000000ULL, "-000.0000e+00" },
    { "%013.4g", (Long)0x8000000000000000ULL, "-00000000.000" },
    { "%+012.4e", (Long)0x3ff0000000000000ULL, "+01.0000e+00" },
    { "%012.4e", (Long)0x3ff0000000000000ULL, "001.0000e+00" },
    { "% 012.4e", (Long)0x3ff0000000000000ULL, " 01.0000e+00" },
    { "%016.4e", (Long)0x3ff0000000000000ULL, "0000001.0000e+00" },
    { "%012.4E", (Long)0x3ff0000000000000ULL, "001.0000E+00" },
    { "%+013.4e", (Long)0x3ff0000000000000ULL, "+001.0000e+00" },
    { "%013.4g", (Long)0x3ff0000000000000ULL, "000000001.000" },
    { "%+012.4e", (Long)0xbff0000000000000ULL, "-01.0000e+00" },
    { "%012.4e", (Long)0xbff0000000000000ULL, "-01.0000e+00" },
    { "% 012.4e", (Long)0xbff0000000000000ULL, "-01.0000e+00" },
    { "%016.4e", (Long)0xbff0000000000000ULL, "-000001.0000e+00" },
    { "%012.4E", (Long)0xbff0000000000000ULL, "-01.0000E+00" },
    { "%+013.4e", (Long)0xbff0000000000000ULL, "-001.0000e+00" },
    { "%013.4g", (Long)0xbff0000000000000ULL, "-00000001.000" },
    { "%+012.4e", (Long)0x3fe0000000000000ULL, "+05.0000e-01" },
    { "%012.4e", (Long)0x3fe0000000000000ULL, "005.0000e-01" },
    { "% 012.4e", (Long)0x3fe0000000000000ULL, " 05.0000e-01" },
    { "%016.4e", (Long)0x3fe0000000000000ULL, "0000005.0000e-01" },
    { "%012.4E", (Long)0x3fe0000000000000ULL, "005.0000E-01" },
    { "%+013.4e", (Long)0x3fe0000000000000ULL, "+005.0000e-01" },
    { "%013.4g", (Long)0x3fe0000000000000ULL, "00000000.5000" },
    { "%+012.4e", (Long)0x3ff0147ae147ae14ULL, "+01.0050e+00" },
    { "%012.4e", (Long)0x3ff0147ae147ae14ULL, "001.0050e+00" },
    { "% 012.4e", (Long)0x3ff0147ae147ae14ULL, " 01.0050e+00" },
    { "%016.4e", (Long)0x3ff0147ae147ae14ULL, "0000001.0050e+00" },
    { "%012.4E", (Long)0x3ff0147ae147ae14ULL, "001.0050E+00" },
    { "%+013.4e", (Long)0x3ff0147ae147ae14ULL, "+001.0050e+00" },
    { "%013.4g", (Long)0x3ff0147ae147ae14ULL, "000000001.005" },
    { "%+012.4e", (Long)0x4023ffbe76c8b439ULL, "+09.9995e+00" },
    { "%012.4e", (Long)0x4023ffbe76c8b439ULL, "009.9995e+00" },
    { "% 012.4e", (Long)0x4023ffbe76c8b439ULL, " 09.9995e+00" },
    { "%016.4e", (Long)0x4023ffbe76c8b439ULL, "0000009.9995e+00" },
    { "%012.4E", (Long)0x4023ffbe76c8b439ULL, "009.9995E+00" },
    { "%+013.4e", (Long)0x4023ffbe76c8b439ULL, "+009.9995e+00" },
    { "%013.4g", (Long)0x4023ffbe76c8b439ULL, "0000000010.00" },
    { "%+012.4e", (Long)0x3e80823f71155233ULL, "+01.2300e-07" },
    { "%012.4e", (Long)0x3e80823f71155233ULL, "001.2300e-07" },
    { "% 012.4e", (Long)0x3e80823f71155233ULL, " 01.2300e-07" },
    { "%016.4e", (Long)0x3e80823f71155233ULL, "0000001.2300e-07" },
    { "%012.4E", (Long)0x3e80823f71155233ULL, "001.2300E-07" },
    { "%+013.4e", (Long)0x3e80823f71155233ULL, "+001.2300e-07" },
    { "%013.4g", (Long)0x3e80823f71155233ULL, "00001.230e-07" },
    { "%+012.4e", (Long)0x7e37e43c8800759cULL, "+1.0000e+300" },
    { "%012.4e", (Long)0x7e37e43c8800759cULL, "01.0000e+300" },
    { "% 012.4e", (Long)0x7e37e43c8800759cULL, " 1.0000e+300" },
    { "%016.4e", (Long)0x7e37e43c8800759cULL, "000001.0000e+300" },
    { "%012.4E", (Long)0x7e37e43c8800759cULL, "01.0000E+300" },
    { "%+013.4e", (Long)0x7e37e43c8800759cULL, "+01.0000e+300" },
    { "%013.4g", (Long)0x7e37e43c8800759cULL, "0001.000e+300" },
    { "%+012.4e", (Long)0x1ULL, "+4.9000e-324" },
    { "%012.4e", (Long)0x1ULL, "04.9000e-324" },
    { "% 012.4e", (Long)0x1ULL, " 4.9000e-324" },
    { "%016.4e", (Long)0x1ULL, "000004.9000e-324" },
    { "%012.4E", (Long)0x1ULL, "04.9000E-324" },
    { "%+013.4e", (Long)0x1ULL, "+04.9000e-324" },
    { "%013.4g", (Long)0x1ULL, "0004.900e-324" },
    { "%+012.4e", (Long)0x7fefffffffffffffULL, "+1.7977e+308" },
    { "%012.4e", (Long)0x7fefffffffffffffULL, "01.7977e+308" },
    { "% 012.4e", (Long)0x7fefffffffffffffULL, " 1.7977e+308" },
    { "%016.4e", (Long)0x7fefffffffffffffULL, "000001.7977e+308" },
    { "%012.4E", (Long)0x7fefffffffffffffULL, "01.7977E+308" },
    { "%+013.4e", (Long)0x7fefffffffffffffULL, "+01.7977e+308" },
    { "%013.4g", (Long)0x7fefffffffffffffULL, "0001.798e+308" },
    { "%+012.4e", (Long)0x4341c37937e08000ULL, "+01.0000e+16" },
    { "%012.4e", (Long)0x4341c37937e08000ULL, "001.0000e+16" },
    { "% 012.4e", (Long)0x4341c37937e08000ULL, " 01.0000e+16" },
    { "%016.4e", (Long)0x4341c37937e08000ULL, "0000001.0000e+16" },
    { "%012.4E", (Long)0x4341c37937e08000ULL, "001.0000E+16" },
    { "%+013.4e", (Long)0x4341c37937e08000ULL, "+001.0000e+16" },
    { "%013.4g", (Long)0x4341c37937e08000ULL, "00001.000e+16" },
};

TEST(FormatterTest, TheWidthOfAScientificConversionIncludesItsExponent)
{
    AutoPtr<ILocale> us;
    CLocale::New(String("en"), String("US"), IID_ILocale, (IInterface**)&us);

    for (const ZeroPaddedFloatCase& c : THE_ZERO_PADDED_FLOATS) {
        Array<IInterface*> args{ CoreUtils::Box(
                como::core::Math::LongBitsToDouble(c.bits)) };

        AutoPtr<IFormatter> fmt;
        ASSERT_EQ(NOERROR, CFormatter::New(us, IID_IFormatter, (IInterface**)&fmt));
        ASSERT_EQ(NOERROR, fmt->Format(String(c.spec), &args));
        String got;
        fmt->ToString(got);

        // A conversion that is wider than the width asked for is the defect
        // itself, so the length is compared first and on its own.
        EXPECT_EQ((Long)strlen(c.expected), (Long)got.GetLength())
                << c.spec << " " << c.bits << " got [" << got.string() << "]";
        EXPECT_STREQ(c.expected, got.string()) << c.spec << " " << c.bits;
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
