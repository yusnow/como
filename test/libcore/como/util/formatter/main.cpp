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
#include <como/util/AbstractList.h>
#include "como.util.CFormatter.h"
#include "como.util.IFormatter.h"
#include "como/text/NumberFormatFactory.h"
#include "como/util/CalendarFactory.h"
#include "como/util/LocaleFactory.h"
#include "como/util/TimeZoneFactory.h"
#include "como.core.IBoolean.h"
#include "como.core.ILong.h"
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

using como::core::IID_IIterable;
using como::util::IID_IList;
using como::util::IList;
using como::util::AbstractList;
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


struct OtherConversionCase
{
    const char* spec;
    char kind;
    const char* arg;
    const char* expected;
};

static const OtherConversionCase THE_OTHER_CONVERSIONS[] = {
    { "%d", 'I', "0", "0" },
    { "%+d", 'I', "0", "+0" },
    { "% d", 'I', "0", " 0" },
    { "%(d", 'I', "0", "0" },
    { "%,d", 'I', "0", "0" },
    { "%08d", 'I', "0", "00000000" },
    { "%-8d", 'I', "0", "0       " },
    { "%8d", 'I', "0", "       0" },
    { "%+08d", 'I', "0", "+0000000" },
    { "%010d", 'I', "0", "0000000000" },
    { "%+,d", 'I', "0", "+0" },
    { "%(,d", 'I', "0", "0" },
    { "%x", 'I', "0", "0" },
    { "%X", 'I', "0", "0" },
    { "%#x", 'I', "0", "0x0" },
    { "%#X", 'I', "0", "0X0" },
    { "%08x", 'I', "0", "00000000" },
    { "%o", 'I', "0", "0" },
    { "%#o", 'I', "0", "00" },
    { "%.3d", 'I', "0", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "0", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "0", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "1", "1" },
    { "%+d", 'I', "1", "+1" },
    { "% d", 'I', "1", " 1" },
    { "%(d", 'I', "1", "1" },
    { "%,d", 'I', "1", "1" },
    { "%08d", 'I', "1", "00000001" },
    { "%-8d", 'I', "1", "1       " },
    { "%8d", 'I', "1", "       1" },
    { "%+08d", 'I', "1", "+0000001" },
    { "%010d", 'I', "1", "0000000001" },
    { "%+,d", 'I', "1", "+1" },
    { "%(,d", 'I', "1", "1" },
    { "%x", 'I', "1", "1" },
    { "%X", 'I', "1", "1" },
    { "%#x", 'I', "1", "0x1" },
    { "%#X", 'I', "1", "0X1" },
    { "%08x", 'I', "1", "00000001" },
    { "%o", 'I', "1", "1" },
    { "%#o", 'I', "1", "01" },
    { "%.3d", 'I', "1", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "1", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "1", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "-1", "-1" },
    { "%+d", 'I', "-1", "-1" },
    { "% d", 'I', "-1", "-1" },
    { "%(d", 'I', "-1", "(1)" },
    { "%,d", 'I', "-1", "-1" },
    { "%08d", 'I', "-1", "-0000001" },
    { "%-8d", 'I', "-1", "-1      " },
    { "%8d", 'I', "-1", "      -1" },
    { "%+08d", 'I', "-1", "-0000001" },
    { "%010d", 'I', "-1", "-000000001" },
    { "%+,d", 'I', "-1", "-1" },
    { "%(,d", 'I', "-1", "(1)" },
    { "%x", 'I', "-1", "ffffffff" },
    { "%X", 'I', "-1", "FFFFFFFF" },
    { "%#x", 'I', "-1", "0xffffffff" },
    { "%#X", 'I', "-1", "0XFFFFFFFF" },
    { "%08x", 'I', "-1", "ffffffff" },
    { "%o", 'I', "-1", "37777777777" },
    { "%#o", 'I', "-1", "037777777777" },
    { "%.3d", 'I', "-1", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "-1", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "-1", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "42", "42" },
    { "%+d", 'I', "42", "+42" },
    { "% d", 'I', "42", " 42" },
    { "%(d", 'I', "42", "42" },
    { "%,d", 'I', "42", "42" },
    { "%08d", 'I', "42", "00000042" },
    { "%-8d", 'I', "42", "42      " },
    { "%8d", 'I', "42", "      42" },
    { "%+08d", 'I', "42", "+0000042" },
    { "%010d", 'I', "42", "0000000042" },
    { "%+,d", 'I', "42", "+42" },
    { "%(,d", 'I', "42", "42" },
    { "%x", 'I', "42", "2a" },
    { "%X", 'I', "42", "2A" },
    { "%#x", 'I', "42", "0x2a" },
    { "%#X", 'I', "42", "0X2A" },
    { "%08x", 'I', "42", "0000002a" },
    { "%o", 'I', "42", "52" },
    { "%#o", 'I', "42", "052" },
    { "%.3d", 'I', "42", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "42", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "42", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "-42", "-42" },
    { "%+d", 'I', "-42", "-42" },
    { "% d", 'I', "-42", "-42" },
    { "%(d", 'I', "-42", "(42)" },
    { "%,d", 'I', "-42", "-42" },
    { "%08d", 'I', "-42", "-0000042" },
    { "%-8d", 'I', "-42", "-42     " },
    { "%8d", 'I', "-42", "     -42" },
    { "%+08d", 'I', "-42", "-0000042" },
    { "%010d", 'I', "-42", "-000000042" },
    { "%+,d", 'I', "-42", "-42" },
    { "%(,d", 'I', "-42", "(42)" },
    { "%x", 'I', "-42", "ffffffd6" },
    { "%X", 'I', "-42", "FFFFFFD6" },
    { "%#x", 'I', "-42", "0xffffffd6" },
    { "%#X", 'I', "-42", "0XFFFFFFD6" },
    { "%08x", 'I', "-42", "ffffffd6" },
    { "%o", 'I', "-42", "37777777726" },
    { "%#o", 'I', "-42", "037777777726" },
    { "%.3d", 'I', "-42", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "-42", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "-42", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "255", "255" },
    { "%+d", 'I', "255", "+255" },
    { "% d", 'I', "255", " 255" },
    { "%(d", 'I', "255", "255" },
    { "%,d", 'I', "255", "255" },
    { "%08d", 'I', "255", "00000255" },
    { "%-8d", 'I', "255", "255     " },
    { "%8d", 'I', "255", "     255" },
    { "%+08d", 'I', "255", "+0000255" },
    { "%010d", 'I', "255", "0000000255" },
    { "%+,d", 'I', "255", "+255" },
    { "%(,d", 'I', "255", "255" },
    { "%x", 'I', "255", "ff" },
    { "%X", 'I', "255", "FF" },
    { "%#x", 'I', "255", "0xff" },
    { "%#X", 'I', "255", "0XFF" },
    { "%08x", 'I', "255", "000000ff" },
    { "%o", 'I', "255", "377" },
    { "%#o", 'I', "255", "0377" },
    { "%.3d", 'I', "255", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "255", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "255", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "-255", "-255" },
    { "%+d", 'I', "-255", "-255" },
    { "% d", 'I', "-255", "-255" },
    { "%(d", 'I', "-255", "(255)" },
    { "%,d", 'I', "-255", "-255" },
    { "%08d", 'I', "-255", "-0000255" },
    { "%-8d", 'I', "-255", "-255    " },
    { "%8d", 'I', "-255", "    -255" },
    { "%+08d", 'I', "-255", "-0000255" },
    { "%010d", 'I', "-255", "-000000255" },
    { "%+,d", 'I', "-255", "-255" },
    { "%(,d", 'I', "-255", "(255)" },
    { "%x", 'I', "-255", "ffffff01" },
    { "%X", 'I', "-255", "FFFFFF01" },
    { "%#x", 'I', "-255", "0xffffff01" },
    { "%#X", 'I', "-255", "0XFFFFFF01" },
    { "%08x", 'I', "-255", "ffffff01" },
    { "%o", 'I', "-255", "37777777401" },
    { "%#o", 'I', "-255", "037777777401" },
    { "%.3d", 'I', "-255", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "-255", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "-255", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "1000", "1000" },
    { "%+d", 'I', "1000", "+1000" },
    { "% d", 'I', "1000", " 1000" },
    { "%(d", 'I', "1000", "1000" },
    { "%,d", 'I', "1000", "1,000" },
    { "%08d", 'I', "1000", "00001000" },
    { "%-8d", 'I', "1000", "1000    " },
    { "%8d", 'I', "1000", "    1000" },
    { "%+08d", 'I', "1000", "+0001000" },
    { "%010d", 'I', "1000", "0000001000" },
    { "%+,d", 'I', "1000", "+1,000" },
    { "%(,d", 'I', "1000", "1,000" },
    { "%x", 'I', "1000", "3e8" },
    { "%X", 'I', "1000", "3E8" },
    { "%#x", 'I', "1000", "0x3e8" },
    { "%#X", 'I', "1000", "0X3E8" },
    { "%08x", 'I', "1000", "000003e8" },
    { "%o", 'I', "1000", "1750" },
    { "%#o", 'I', "1000", "01750" },
    { "%.3d", 'I', "1000", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "1000", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "1000", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "1234567", "1234567" },
    { "%+d", 'I', "1234567", "+1234567" },
    { "% d", 'I', "1234567", " 1234567" },
    { "%(d", 'I', "1234567", "1234567" },
    { "%,d", 'I', "1234567", "1,234,567" },
    { "%08d", 'I', "1234567", "01234567" },
    { "%-8d", 'I', "1234567", "1234567 " },
    { "%8d", 'I', "1234567", " 1234567" },
    { "%+08d", 'I', "1234567", "+1234567" },
    { "%010d", 'I', "1234567", "0001234567" },
    { "%+,d", 'I', "1234567", "+1,234,567" },
    { "%(,d", 'I', "1234567", "1,234,567" },
    { "%x", 'I', "1234567", "12d687" },
    { "%X", 'I', "1234567", "12D687" },
    { "%#x", 'I', "1234567", "0x12d687" },
    { "%#X", 'I', "1234567", "0X12D687" },
    { "%08x", 'I', "1234567", "0012d687" },
    { "%o", 'I', "1234567", "4553207" },
    { "%#o", 'I', "1234567", "04553207" },
    { "%.3d", 'I', "1234567", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "1234567", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "1234567", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "-1234567", "-1234567" },
    { "%+d", 'I', "-1234567", "-1234567" },
    { "% d", 'I', "-1234567", "-1234567" },
    { "%(d", 'I', "-1234567", "(1234567)" },
    { "%,d", 'I', "-1234567", "-1,234,567" },
    { "%08d", 'I', "-1234567", "-1234567" },
    { "%-8d", 'I', "-1234567", "-1234567" },
    { "%8d", 'I', "-1234567", "-1234567" },
    { "%+08d", 'I', "-1234567", "-1234567" },
    { "%010d", 'I', "-1234567", "-001234567" },
    { "%+,d", 'I', "-1234567", "-1,234,567" },
    { "%(,d", 'I', "-1234567", "(1,234,567)" },
    { "%x", 'I', "-1234567", "ffed2979" },
    { "%X", 'I', "-1234567", "FFED2979" },
    { "%#x", 'I', "-1234567", "0xffed2979" },
    { "%#X", 'I', "-1234567", "0XFFED2979" },
    { "%08x", 'I', "-1234567", "ffed2979" },
    { "%o", 'I', "-1234567", "37773224571" },
    { "%#o", 'I', "-1234567", "037773224571" },
    { "%.3d", 'I', "-1234567", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "-1234567", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "-1234567", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "2147483647", "2147483647" },
    { "%+d", 'I', "2147483647", "+2147483647" },
    { "% d", 'I', "2147483647", " 2147483647" },
    { "%(d", 'I', "2147483647", "2147483647" },
    { "%,d", 'I', "2147483647", "2,147,483,647" },
    { "%08d", 'I', "2147483647", "2147483647" },
    { "%-8d", 'I', "2147483647", "2147483647" },
    { "%8d", 'I', "2147483647", "2147483647" },
    { "%+08d", 'I', "2147483647", "+2147483647" },
    { "%010d", 'I', "2147483647", "2147483647" },
    { "%+,d", 'I', "2147483647", "+2,147,483,647" },
    { "%(,d", 'I', "2147483647", "2,147,483,647" },
    { "%x", 'I', "2147483647", "7fffffff" },
    { "%X", 'I', "2147483647", "7FFFFFFF" },
    { "%#x", 'I', "2147483647", "0x7fffffff" },
    { "%#X", 'I', "2147483647", "0X7FFFFFFF" },
    { "%08x", 'I', "2147483647", "7fffffff" },
    { "%o", 'I', "2147483647", "17777777777" },
    { "%#o", 'I', "2147483647", "017777777777" },
    { "%.3d", 'I', "2147483647", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "2147483647", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "2147483647", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "-2147483648", "-2147483648" },
    { "%+d", 'I', "-2147483648", "-2147483648" },
    { "% d", 'I', "-2147483648", "-2147483648" },
    { "%(d", 'I', "-2147483648", "(2147483648)" },
    { "%,d", 'I', "-2147483648", "-2,147,483,648" },
    { "%08d", 'I', "-2147483648", "-2147483648" },
    { "%-8d", 'I', "-2147483648", "-2147483648" },
    { "%8d", 'I', "-2147483648", "-2147483648" },
    { "%+08d", 'I', "-2147483648", "-2147483648" },
    { "%010d", 'I', "-2147483648", "-2147483648" },
    { "%+,d", 'I', "-2147483648", "-2,147,483,648" },
    { "%(,d", 'I', "-2147483648", "(2,147,483,648)" },
    { "%x", 'I', "-2147483648", "80000000" },
    { "%X", 'I', "-2147483648", "80000000" },
    { "%#x", 'I', "-2147483648", "0x80000000" },
    { "%#X", 'I', "-2147483648", "0X80000000" },
    { "%08x", 'I', "-2147483648", "80000000" },
    { "%o", 'I', "-2147483648", "20000000000" },
    { "%#o", 'I', "-2147483648", "020000000000" },
    { "%.3d", 'I', "-2147483648", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "-2147483648", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "-2147483648", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "7", "7" },
    { "%+d", 'I', "7", "+7" },
    { "% d", 'I', "7", " 7" },
    { "%(d", 'I', "7", "7" },
    { "%,d", 'I', "7", "7" },
    { "%08d", 'I', "7", "00000007" },
    { "%-8d", 'I', "7", "7       " },
    { "%8d", 'I', "7", "       7" },
    { "%+08d", 'I', "7", "+0000007" },
    { "%010d", 'I', "7", "0000000007" },
    { "%+,d", 'I', "7", "+7" },
    { "%(,d", 'I', "7", "7" },
    { "%x", 'I', "7", "7" },
    { "%X", 'I', "7", "7" },
    { "%#x", 'I', "7", "0x7" },
    { "%#X", 'I', "7", "0X7" },
    { "%08x", 'I', "7", "00000007" },
    { "%o", 'I', "7", "7" },
    { "%#o", 'I', "7", "07" },
    { "%.3d", 'I', "7", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "7", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "7", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "100", "100" },
    { "%+d", 'I', "100", "+100" },
    { "% d", 'I', "100", " 100" },
    { "%(d", 'I', "100", "100" },
    { "%,d", 'I', "100", "100" },
    { "%08d", 'I', "100", "00000100" },
    { "%-8d", 'I', "100", "100     " },
    { "%8d", 'I', "100", "     100" },
    { "%+08d", 'I', "100", "+0000100" },
    { "%010d", 'I', "100", "0000000100" },
    { "%+,d", 'I', "100", "+100" },
    { "%(,d", 'I', "100", "100" },
    { "%x", 'I', "100", "64" },
    { "%X", 'I', "100", "64" },
    { "%#x", 'I', "100", "0x64" },
    { "%#X", 'I', "100", "0X64" },
    { "%08x", 'I', "100", "00000064" },
    { "%o", 'I', "100", "144" },
    { "%#o", 'I', "100", "0144" },
    { "%.3d", 'I', "100", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "100", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "100", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "999", "999" },
    { "%+d", 'I', "999", "+999" },
    { "% d", 'I', "999", " 999" },
    { "%(d", 'I', "999", "999" },
    { "%,d", 'I', "999", "999" },
    { "%08d", 'I', "999", "00000999" },
    { "%-8d", 'I', "999", "999     " },
    { "%8d", 'I', "999", "     999" },
    { "%+08d", 'I', "999", "+0000999" },
    { "%010d", 'I', "999", "0000000999" },
    { "%+,d", 'I', "999", "+999" },
    { "%(,d", 'I', "999", "999" },
    { "%x", 'I', "999", "3e7" },
    { "%X", 'I', "999", "3E7" },
    { "%#x", 'I', "999", "0x3e7" },
    { "%#X", 'I', "999", "0X3E7" },
    { "%08x", 'I', "999", "000003e7" },
    { "%o", 'I', "999", "1747" },
    { "%#o", 'I', "999", "01747" },
    { "%.3d", 'I', "999", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "999", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "999", "!FormatFlagsConversionMismatchException" },
    { "%d", 'I', "-1000", "-1000" },
    { "%+d", 'I', "-1000", "-1000" },
    { "% d", 'I', "-1000", "-1000" },
    { "%(d", 'I', "-1000", "(1000)" },
    { "%,d", 'I', "-1000", "-1,000" },
    { "%08d", 'I', "-1000", "-0001000" },
    { "%-8d", 'I', "-1000", "-1000   " },
    { "%8d", 'I', "-1000", "   -1000" },
    { "%+08d", 'I', "-1000", "-0001000" },
    { "%010d", 'I', "-1000", "-000001000" },
    { "%+,d", 'I', "-1000", "-1,000" },
    { "%(,d", 'I', "-1000", "(1,000)" },
    { "%x", 'I', "-1000", "fffffc18" },
    { "%X", 'I', "-1000", "FFFFFC18" },
    { "%#x", 'I', "-1000", "0xfffffc18" },
    { "%#X", 'I', "-1000", "0XFFFFFC18" },
    { "%08x", 'I', "-1000", "fffffc18" },
    { "%o", 'I', "-1000", "37777776030" },
    { "%#o", 'I', "-1000", "037777776030" },
    { "%.3d", 'I', "-1000", "!IllegalFormatPrecisionException" },
    { "%-08d", 'I', "-1000", "!IllegalFormatFlagsException" },
    { "%+x", 'I', "-1000", "!FormatFlagsConversionMismatchException" },
    { "%d", 'L', "0", "0" },
    { "%,d", 'L', "0", "0" },
    { "%x", 'L', "0", "0" },
    { "%+d", 'L', "0", "+0" },
    { "%(d", 'L', "0", "0" },
    { "%d", 'L', "-1", "-1" },
    { "%,d", 'L', "-1", "-1" },
    { "%x", 'L', "-1", "ffffffffffffffff" },
    { "%+d", 'L', "-1", "-1" },
    { "%(d", 'L', "-1", "(1)" },
    { "%d", 'L', "9223372036854775807", "9223372036854775807" },
    { "%,d", 'L', "9223372036854775807", "9,223,372,036,854,775,807" },
    { "%x", 'L', "9223372036854775807", "7fffffffffffffff" },
    { "%+d", 'L', "9223372036854775807", "+9223372036854775807" },
    { "%(d", 'L', "9223372036854775807", "9223372036854775807" },
    { "%d", 'L', "-9223372036854775808", "-9223372036854775808" },
    { "%,d", 'L', "-9223372036854775808", "-9,223,372,036,854,775,808" },
    { "%x", 'L', "-9223372036854775808", "8000000000000000" },
    { "%+d", 'L', "-9223372036854775808", "-9223372036854775808" },
    { "%(d", 'L', "-9223372036854775808", "(9223372036854775808)" },
    { "%d", 'L', "1234567890123", "1234567890123" },
    { "%,d", 'L', "1234567890123", "1,234,567,890,123" },
    { "%x", 'L', "1234567890123", "11f71fb04cb" },
    { "%+d", 'L', "1234567890123", "+1234567890123" },
    { "%(d", 'L', "1234567890123", "1234567890123" },
    { "%s", 'S', "", "" },
    { "%S", 'S', "", "" },
    { "%.2s", 'S', "", "" },
    { "%10s", 'S', "", "          " },
    { "%-10s", 'S', "", "          " },
    { "%.0s", 'S', "", "" },
    { "%5.2s", 'S', "", "     " },
    { "%.20s", 'S', "", "" },
    { "%s", 'S', "como", "como" },
    { "%S", 'S', "como", "COMO" },
    { "%.2s", 'S', "como", "co" },
    { "%10s", 'S', "como", "      como" },
    { "%-10s", 'S', "como", "como      " },
    { "%.0s", 'S', "como", "" },
    { "%5.2s", 'S', "como", "   co" },
    { "%.20s", 'S', "como", "como" },
    { "%s", 'S', "COMO", "COMO" },
    { "%S", 'S', "COMO", "COMO" },
    { "%.2s", 'S', "COMO", "CO" },
    { "%10s", 'S', "COMO", "      COMO" },
    { "%-10s", 'S', "COMO", "COMO      " },
    { "%.0s", 'S', "COMO", "" },
    { "%5.2s", 'S', "COMO", "   CO" },
    { "%.20s", 'S', "COMO", "COMO" },
    { "%s", 'S', "a b", "a b" },
    { "%S", 'S', "a b", "A B" },
    { "%.2s", 'S', "a b", "a " },
    { "%10s", 'S', "a b", "       a b" },
    { "%-10s", 'S', "a b", "a b       " },
    { "%.0s", 'S', "a b", "" },
    { "%5.2s", 'S', "a b", "   a " },
    { "%.20s", 'S', "a b", "a b" },
    { "%s", 'S', "0123456789", "0123456789" },
    { "%S", 'S', "0123456789", "0123456789" },
    { "%.2s", 'S', "0123456789", "01" },
    { "%10s", 'S', "0123456789", "0123456789" },
    { "%-10s", 'S', "0123456789", "0123456789" },
    { "%.0s", 'S', "0123456789", "" },
    { "%5.2s", 'S', "0123456789", "   01" },
    { "%.20s", 'S', "0123456789", "0123456789" },
    { "%c", 'C', "97", "a" },
    { "%C", 'C', "97", "A" },
    { "%5c", 'C', "97", "    a" },
    { "%-5c", 'C', "97", "a    " },
    { "%c", 'C', "90", "Z" },
    { "%C", 'C', "90", "Z" },
    { "%5c", 'C', "90", "    Z" },
    { "%-5c", 'C', "90", "Z    " },
    { "%c", 'C', "48", "0" },
    { "%C", 'C', "48", "0" },
    { "%5c", 'C', "48", "    0" },
    { "%-5c", 'C', "48", "0    " },
    { "%c", 'C', "32", " " },
    { "%C", 'C', "32", " " },
    { "%5c", 'C', "32", "     " },
    { "%-5c", 'C', "32", "     " },
    { "%b", 'B', "true", "true" },
    { "%B", 'B', "true", "TRUE" },
    { "%10b", 'B', "true", "      true" },
    { "%b", 'B', "false", "false" },
    { "%B", 'B', "false", "FALSE" },
    { "%10b", 'B', "false", "     false" },
    { "%s", 'N', "", "null" },
    { "%b", 'N', "", "false" },
    { "%h", 'N', "", "null" },
    { "%d", 'N', "", "null" },
    { "%c", 'N', "", "null" },
    { "%s", 'M', "", "null" },
    { "%b", 'M', "", "false" },
    { "%d", 'M', "", "null" },
    { "%x", 'M', "", "null" },
    { "%c", 'M', "", "null" },
    { "%h", 'M', "", "null" },
    { "%s %s", 'S', "como", "!MissingFormatArgumentException" },
    { "%2$s %1$s", 'S', "como", "!MissingFormatArgumentException" },
    { "%1$s %1$s", 'S', "como", "como como" },
    { "%2$s %1$s", 'P', "como,x", "x como" },
    { "%1$s %1$s", 'P', "como,x", "como como" },
    { "%s %2$s", 'P', "a,b", "a b" },
    { "%2$s %s", 'P', "a,b", "b a" },
    { "%3$s", 'P', "a,b", "!MissingFormatArgumentException" },
    { "%<s", 'S', "a", "!MissingFormatArgumentException" },
    { "%s %<s", 'S', "a", "a a" },
    { "% x", 'I', "255", "!FormatFlagsConversionMismatchException" },
    { "%(x", 'I', "255", "!FormatFlagsConversionMismatchException" },
    { "%+o", 'I', "255", "!FormatFlagsConversionMismatchException" },
    { "% o", 'I', "255", "!FormatFlagsConversionMismatchException" },
    { "%(o", 'I', "255", "!FormatFlagsConversionMismatchException" },
    { "%,x", 'I', "1000", "!FormatFlagsConversionMismatchException" },
    { "%,o", 'I', "1000", "!FormatFlagsConversionMismatchException" },
    { "%%", 'N', "", "%" },
};

static ECode WantedForTheAnswer(const char* expected)
{
    struct Named { const char* name; ECode code; };
    static const Named NAMES[] = {
        { "!IllegalFormatConversionException", como::util::E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION },
        { "!IllegalFormatFlagsException", como::util::E_ILLEGAL_FORMAT_FLAGS_EXCEPTION },
        { "!IllegalFormatPrecisionException", como::util::E_ILLEGAL_FORMAT_PRECISION_EXCEPTION },
        { "!IllegalFormatWidthException", como::util::E_ILLEGAL_FORMAT_WIDTH_EXCEPTION },
        { "!FormatFlagsConversionMismatchException", como::util::E_FORMAT_FLAGS_CONVERSION_MISMATCH_EXCEPTION },
        { "!MissingFormatArgumentException", como::util::E_MISSING_FORMAT_ARGUMENT_EXCEPTION },
        { "!UnknownFormatConversionException", como::util::E_UNKNOWN_FORMAT_CONVERSION_EXCEPTION },
        { "!DuplicateFormatFlagsException", como::util::E_DUPLICATE_FORMAT_FLAGS_EXCEPTION },
    };
    for (const Named& n : NAMES) {
        if (strcmp(expected, n.name) == 0) {
            return n.code;
        }
    }
    return NOERROR;
}

TEST(FormatterTest, ProbeOtherConversions)
{
    AutoPtr<ILocale> us;
    CLocale::New(String("en"), String("US"), IID_ILocale, (IInterface**)&us);

    Integer rows = 0, bad = 0;
    for (const OtherConversionCase& c : THE_OTHER_CONVERSIONS) {
        AutoPtr<IInterface> theArgument;
        switch (c.kind) {
            case 'I': theArgument = CoreUtils::Box((Integer)atoi(c.arg)); break;
            case 'L': theArgument = CoreUtils::Box((Long)strtoll(c.arg, nullptr, 10)); break;
            case 'S': theArgument = CoreUtils::Box(String(c.arg)); break;
            case 'C': theArgument = CoreUtils::Box((Char)atoi(c.arg)); break;
            case 'B': theArgument = CoreUtils::Box(
                    (Boolean)(strcmp(c.arg, "true") == 0)); break;
            default: break;
        }

        /**
         * 'M' is "no array at all", 'N' is "an array holding nothing", and
         * 'P' is two strings, one on each side of the comma in arg.
         */
        Array<IInterface*> one(1);
        Array<IInterface*> two(2);
        AutoPtr<IInterface> theSecondArgument;
        Array<IInterface*>* args = nullptr;
        if ('M' != c.kind) {
            if ('P' == c.kind) {
                String both(c.arg);
                Integer comma = both.IndexOf(U',');
                theArgument = CoreUtils::Box(both.Substring(0, comma));
                theSecondArgument = CoreUtils::Box(both.Substring(comma + 1));
                two.Set(0, theArgument.Get());
                two.Set(1, theSecondArgument.Get());
                args = &two;
            } else {
                if ('N' != c.kind) {
                    one.Set(0, theArgument.Get());
                }
                args = &one;
            }
        }

        AutoPtr<IFormatter> fmt;
        ECode ec = CFormatter::New(us, IID_IFormatter, (IInterface**)&fmt);
        String got;
        if (SUCCEEDED(ec)) {
            ec = fmt->Format(String(c.spec), args);
            fmt->ToString(got);
        }
        rows++;
        const char* g = (got.string() != nullptr) ? got.string() : "";
        ECode wanted = WantedForTheAnswer(c.expected);
        /**
         * What was written before a conversion was refused is not part of
         * the answer: the format is refused, and what had been appended
         * until then is not said to be anything.
         */
        Boolean refused = (NOERROR != wanted);
        if (ec != wanted || (!refused && strcmp(g, c.expected) != 0)) {
            bad++;
            if (bad <= 60) {
                printf("OCMISMATCH spec=%s kind=%c arg=%s want=[%s] got=[%s] ec=0x%x\n",
                        c.spec, c.kind, c.arg, c.expected, g, ec);
            }
        }
    }
    printf("OCPROBE rows=%d mismatches=%d\n", rows, bad);
    EXPECT_EQ(0, bad);
}


/**
 * What a format error leaves behind: the error is the answer of the call, and
 * it is not remembered as an io failure - java keeps the two apart (only an
 * IOException is what ioException() answers). What had been appended before
 * the refusal is still there; java writes up to the specifier that failed too.
 */
TEST(FormatterTest, AFormatErrorIsAnsweredAndIsNotAnIoFailure)
{
    AutoPtr<ILocale> us;
    ASSERT_EQ(NOERROR, CLocale::New(String("en"), String("US"), IID_ILocale,
                                    (IInterface**)&us));
    AutoPtr<IFormatter> fmt;
    ASSERT_EQ(NOERROR, CFormatter::New(us, IID_IFormatter, (IInterface**)&fmt));

    // "%d" with a text is a conversion that does not fit.
    AutoPtr<IInterface> argument = CoreUtils::Box(String("x"));
    Array<IInterface*> args(1);
    args.Set(0, argument.Get());
    EXPECT_EQ(como::util::E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION,
              fmt->Format(String("%d"), &args));

    // It was a format error, so nothing was remembered as an io failure.
    ECode remembered = como::io::E_IO_EXCEPTION;
    ASSERT_EQ(NOERROR, fmt->GetIoException(remembered));
    EXPECT_EQ(NOERROR, remembered);

    // The formatter still works, and what it writes is what was asked for.
    Array<IInterface*> numbers(2);
    AutoPtr<IInterface> one = CoreUtils::Box(Integer(1));
    AutoPtr<IInterface> two = CoreUtils::Box(Integer(2));
    numbers.Set(0, one.Get());
    numbers.Set(1, two.Get());
    ASSERT_EQ(NOERROR, fmt->Format(String("%d-%d"), &numbers));
    String text;
    ASSERT_EQ(NOERROR, fmt->ToString(text));
    EXPECT_NE(std::string::npos, std::string(text.string()).find("1-2"));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

namespace {

class RefusingHashCode235
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        str = "R";
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(RefusingHashCode235, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(FormatterTest, WhatAnArgumentRefusesComesOutOfTheHashMark)
{
    AutoPtr<IFormatter> formatter;
    ASSERT_EQ(NOERROR, CFormatter::New(IID_IFormatter, (IInterface**)&formatter));
    Array<IInterface*> args{ static_cast<IInterface*>(
            static_cast<IList*>(new RefusingHashCode235())) };
    ECode ec = formatter->Format(String("%h"), &args);
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, ec);
}
/**
 * An argument that refuses to say what text it is.
 */
class RefusingText248
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        element = nullptr;
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingText248, como::util::AbstractList, IList,
        IIterable);

/**
 * B248: java's %s is String.valueOf(arg), and what the argument refuses
 * comes out of the format. What this one answered was a text of nothing
 * while the answer was being dropped on the floor.
 */
TEST(FormatterTest, WhatAnArgumentRefusesComesOutOfTheEssMark)
{
    AutoPtr<IFormatter> formatter;
    ASSERT_EQ(NOERROR, CFormatter::New(IID_IFormatter, (IInterface**)&formatter));
    Array<IInterface*> args{ static_cast<IInterface*>(
            static_cast<IList*>(new RefusingText248())) };
    ECode ec = formatter->Format(String("%s"), &args);
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, ec);
}

/**
 * %b never asks the argument for its text (java takes the truth value), so
 * a refusing text says nothing about it: the same argument under %b is
 * answered as true.
 */
TEST(FormatterTest, WhatTheEssRefusalSaysNothingAboutTheBeeMark)
{
    AutoPtr<IFormatter> formatter;
    ASSERT_EQ(NOERROR, CFormatter::New(IID_IFormatter, (IInterface**)&formatter));
    Array<IInterface*> args{ static_cast<IInterface*>(
            static_cast<IList*>(new RefusingText248())) };
    ECode ec = formatter->Format(String("%b"), &args);
    EXPECT_EQ(NOERROR, ec);
    String out;
    EXPECT_EQ(NOERROR, IObject::Probe(formatter)->ToString(out));
    EXPECT_STREQ("true", out.string());
}
/**
 * The conversions themselves, in one table, against what java answers with
 * Locale.US (the Java truth is printed by /home/xilong/hd8t/tmp/jprobe/Fmt1.java).
 * The data-dependent ones (localized digits, month names) are asked in the
 * tests above; what is asked here is the shape: width, precision, the six
 * flags, the conversions, and the argument index.
 */
TEST(FormatterTest, WhatJavaAnswersToEachConversion)
{
    AutoPtr<ILocale> us;
    ASSERT_EQ(NOERROR, CLocale::New(String("en"), String("US"), IID_ILocale,
                                    (IInterface**)&us));

    struct Row {
        const char* pattern;
        Integer kind;      /* 0 none, 1 int, 2 text, 3 double, 4 true, 5 null,
                              6 two texts, 7 lone percent, 8 newline */
        Integer intArg;
        const char* textArg;
        Double doubleArg;
        const char* expected;
    };
    static const Row ROWS[] = {
        { "%d",             1, 42,           nullptr, 0,        "42" },
        { "%5d",            1, 42,           nullptr, 0,        "   42" },
        { "%-5d",           1, 42,           nullptr, 0,        "42   " },
        { "%05d",           1, 42,           nullptr, 0,        "00042" },
        { "%+d",            1, 42,           nullptr, 0,        "+42" },
        { "%+d",            1, -42,          nullptr, 0,        "-42" },
        { "% d",            1, 42,           nullptr, 0,        " 42" },
        { "%(d",            1, -42,          nullptr, 0,        "(42)" },
        { "%,d",            1, 1234567,      nullptr, 0,        "1,234,567" },
        { "%x",             1, 255,          nullptr, 0,        "ff" },
        { "%X",             1, 255,          nullptr, 0,        "FF" },
        { "%#x",            1, 255,          nullptr, 0,        "0xff" },
        { "%o",             1, 8,            nullptr, 0,        "10" },
        { "%#o",            1, 8,            nullptr, 0,        "010" },
        { "%e",             3, 0,            nullptr, 1.5,      "1.500000e+00" },
        { "%E",             3, 0,            nullptr, 1.5,      "1.500000E+00" },
        { "%f",             3, 0,            nullptr, 1.5,      "1.500000" },
        { "%.2f",           3, 0,            nullptr, 1.5,      "1.50" },
        { "%10.3f",         3, 0,            nullptr, 1.5,      "     1.500" },
        { "%g",             3, 0,            nullptr, 1.0,      "1.00000" },
        { "%g",             3, 0,            nullptr, 1e-5,     "1.00000e-05" },
        { "%.3g",           3, 0,            nullptr, 1234.5,   "1.23e+03" },
        { "%a",             3, 0,            nullptr, 1.5,      "0x1.8p0" },
        { "%s",             2, 0,            "abc",   0,        "abc" },
        { "%S",             2, 0,            "abc",   0,        "ABC" },
        { "%10s",           2, 0,            "abc",   0,        "       abc" },
        { "%-10s",          2, 0,            "abc",   0,        "abc       " },
        { "%.2s",           2, 0,            "abcde", 0,        "ab" },
        { "%b",             4, 0,            nullptr, 0,        "true" },
        { "%b",             5, 0,            nullptr, 0,        "false" },
        { "%b",             2, 0,            "x",     0,        "true" },
        { "%c",             1, 65,           nullptr, 0,        "A" },
        { "%s",             5, 0,            nullptr, 0,        "null" },
        { "%2$s %1$s",      6, 0,            nullptr, 0,        "b a" },
        { "%%",             7, 0,            nullptr, 0,        "%" },
        { "%n",             8, 0,            nullptr, 0,        "\n" },
        { "%d",             1, 2147483647,   nullptr, 0,        "2147483647" },
        { "%d",             1, -2147483647 - 1, nullptr, 0,     "-2147483648" },
        { "%08.3f",         3, 0,            nullptr, -3.14159, "-003.142" },
    };

    for (Integer i = 0;  i < 39;  i++) {
        const Row& one = ROWS[i];
        SCOPED_TRACE(one.pattern);
        Array<IInterface*> args(one.kind == 6 ? 2 : ((one.kind >= 1 && one.kind <= 5) ? 1 : 0));
        if (one.kind == 1) {
            args.Set(0, CoreUtils::Box(one.intArg).Get());
        } else if (one.kind == 2) {
            args.Set(0, CoreUtils::Box(String(one.textArg)).Get());
        } else if (one.kind == 3) {
            args.Set(0, CoreUtils::Box(one.doubleArg).Get());
        } else if (one.kind == 4) {
            args.Set(0, CoreUtils::Box(true).Get());
        } else if (one.kind == 5) {
            args.Set(0, (IInterface*)nullptr);
        } else if (one.kind == 6) {
            args.Set(0, CoreUtils::Box(String("a")).Get());
            args.Set(1, CoreUtils::Box(String("b")).Get());
        }

        AutoPtr<IFormatter> fmt;
        ASSERT_EQ(NOERROR, CFormatter::New(us, IID_IFormatter, (IInterface**)&fmt));
        ASSERT_EQ(NOERROR, fmt->Format(String(one.pattern), &args));
        String got;
        ASSERT_EQ(NOERROR, fmt->ToString(got));
        EXPECT_STREQ(one.expected, got.string());
    }
}

/**
 * The three refusals: java names them IllegalFormatConversionException,
 * MissingFormatArgumentException and UnknownFormatConversionException, and
 * this tree answers with the codes that stand for them.
 */
TEST(FormatterTest, WhatIsRefusedNamesTheSameThreeFaultsAsJava)
{
    AutoPtr<ILocale> us;
    ASSERT_EQ(NOERROR, CLocale::New(String("en"), String("US"), IID_ILocale,
                                    (IInterface**)&us));

    {
        Array<IInterface*> args(1);
        args.Set(0, CoreUtils::Box(String("abc")).Get());
        AutoPtr<IFormatter> fmt;
        ASSERT_EQ(NOERROR, CFormatter::New(us, IID_IFormatter, (IInterface**)&fmt));
        EXPECT_EQ(como::util::E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION,
                  fmt->Format(String("%d"), &args));
    }
    {
        Array<IInterface*> args(0);
        AutoPtr<IFormatter> fmt;
        ASSERT_EQ(NOERROR, CFormatter::New(us, IID_IFormatter, (IInterface**)&fmt));
        EXPECT_EQ(como::util::E_MISSING_FORMAT_ARGUMENT_EXCEPTION,
                  fmt->Format(String("%d"), &args));
    }
    {
        Array<IInterface*> args(1);
        args.Set(0, CoreUtils::Box(1).Get());
        AutoPtr<IFormatter> fmt;
        ASSERT_EQ(NOERROR, CFormatter::New(us, IID_IFormatter, (IInterface**)&fmt));
        EXPECT_EQ(como::util::E_UNKNOWN_FORMAT_CONVERSION_EXCEPTION,
                  fmt->Format(String("%q"), &args));
    }
}
