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

// CSimpleDateFormat writes a point in time out as a text, and reads one back
// out of a text, the way one place writes it: a pattern says which part of the
// time goes where. The tests keep to one time of the world and one place, so
// that what is written is known beforehand.
#include "como.core.ICloneable.h"
#include "como.text.CDateFormatSymbols.h"
#include "como.text.CParsePosition.h"
#include "como.text.CSimpleDateFormat.h"
#include "como.text.IDateFormat.h"
#include "como.text.IDateFormatSymbols.h"
#include "como.text.IFormat.h"
#include "como.text.IParsePosition.h"
#include "como.text.ISimpleDateFormat.h"
#include "como.util.CDate.h"
#include "como.util.CGregorianCalendar.h"
#include "como.util.CLocale.h"
#include "como.util.CSimpleTimeZone.h"
#include "como.util.ICalendar.h"
#include "como.util.IDate.h"
#include "como.util.ILocale.h"
#include "como.util.ITimeZone.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICloneable;
using como::core::IID_ICloneable;
using como::text::CDateFormatSymbols;
using como::text::CParsePosition;
using como::text::CSimpleDateFormat;
using como::text::IDateFormat;
using como::text::IDateFormatSymbols;
using como::text::IFormat;
using como::text::IID_IDateFormat;
using como::text::IID_IDateFormatSymbols;
using como::text::IID_IFormat;
using como::text::IID_IParsePosition;
using como::text::IID_ISimpleDateFormat;
using como::text::IParsePosition;
using como::text::ISimpleDateFormat;
using como::util::CDate;
using como::util::CGregorianCalendar;
using como::util::CLocale;
using como::util::CSimpleTimeZone;
using como::util::ICalendar;
using como::util::IDate;
using como::util::IID_ICalendar;
using como::util::IID_IDate;
using como::util::IID_ILocale;
using como::util::IID_ITimeZone;
using como::util::ILocale;
using como::util::ITimeZone;

/* The time of the world that is neither before nor after the one the clocks
 * are set by, and the place whose words the tests ask for. */
static AutoPtr<ITimeZone> NewUtcTimeZone()
{
    AutoPtr<ITimeZone> timezone;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(
            0, String("UTC"), IID_ITimeZone, (IInterface**)&timezone));
    return timezone;
}

static AutoPtr<ILocale> NewUsLocale()
{
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, CLocale::New(
            String("en"), String("US"), IID_ILocale, (IInterface**)&locale));
    return locale;
}

static AutoPtr<ICalendar> NewUtcCalendar()
{
    AutoPtr<ITimeZone> timezone = NewUtcTimeZone();
    AutoPtr<ILocale> locale = NewUsLocale();
    if (nullptr == timezone || nullptr == locale) {
        return nullptr;
    }

    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(
            timezone, locale, IID_ICalendar, (IInterface**)&calendar));
    return calendar;
}

static AutoPtr<IDateFormatSymbols> NewUsSymbols()
{
    AutoPtr<ILocale> locale = NewUsLocale();

    AutoPtr<IDateFormatSymbols> symbols;
    EXPECT_EQ(NOERROR, CDateFormatSymbols::New(
            locale, IID_IDateFormatSymbols, (IInterface**)&symbols));
    return symbols;
}

/* A simple format of one time of the world and one place. */
static AutoPtr<ISimpleDateFormat> NewSimpleDateFormat(
    /* [in] */ const String& pattern)
{
    AutoPtr<ISimpleDateFormat> format;
    EXPECT_EQ(NOERROR, CSimpleDateFormat::New(
            pattern, IID_ISimpleDateFormat, (IInterface**)&format));
    if (nullptr == format) {
        return format;
    }

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    EXPECT_TRUE(dateFormat != nullptr);
    if (nullptr == dateFormat) {
        return format;
    }
    EXPECT_EQ(NOERROR, dateFormat->SetCalendar(NewUtcCalendar()));
    EXPECT_EQ(NOERROR, format->SetDateFormatSymbols(NewUsSymbols()));
    return format;
}

static AutoPtr<IDate> NewDate(
    /* [in] */ Long time)
{
    AutoPtr<IDate> date;
    EXPECT_EQ(NOERROR, CDate::New(
            time, IID_IDate, (IInterface**)&date));
    return date;
}

TEST(SimpleDateFormatTest, ConstructorKeepsThePattern)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("yyyy-MM-dd", pattern.string());
}

TEST(SimpleDateFormatTest, ApplyPatternReplacesThePattern)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_EQ(NOERROR, format->ApplyPattern(String("dd.MM.yyyy")));

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("dd.MM.yyyy", pattern.string());
}

TEST(SimpleDateFormatTest, FormatWritesTheTimeAsThePatternSays)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(
            String("yyyy-MM-dd HH:mm:ss"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);

    AutoPtr<IDate> date = NewDate(0);
    ASSERT_TRUE(date != nullptr);

    String text;
    ASSERT_EQ(NOERROR, dateFormat->Format(date, text));
    EXPECT_STREQ("1970-01-01 00:00:00", text.string());
}

TEST(SimpleDateFormatTest, FormatWritesTheWordsOfThePlace)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("MMMM EEEE"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);

    AutoPtr<IDate> date = NewDate(0);
    ASSERT_TRUE(date != nullptr);

    String text;
    ASSERT_EQ(NOERROR, dateFormat->Format(date, text));
    EXPECT_STREQ("January Thursday", text.string());

    // The short words of the place are asked for with fewer letters
    EXPECT_EQ(NOERROR, format->ApplyPattern(String("MMM EEE")));
    ASSERT_EQ(NOERROR, dateFormat->Format(date, text));
    EXPECT_STREQ("Jan Thu", text.string());
}

TEST(SimpleDateFormatTest, ParseReadsTheTimeBack)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(
            String("yyyy-MM-dd HH:mm:ss"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);

    AutoPtr<IDate> date;
    ASSERT_EQ(NOERROR, dateFormat->Parse(
            String("1970-01-01 00:00:00"), date));
    ASSERT_TRUE(date != nullptr);

    Long time = -1;
    ASSERT_EQ(NOERROR, date->GetTime(time));
    EXPECT_EQ(0, time);

    // Another time, read out of the same pattern
    ASSERT_EQ(NOERROR, dateFormat->Parse(
            String("2026-09-16 12:34:56"), date));
    ASSERT_TRUE(date != nullptr);
    ASSERT_EQ(NOERROR, date->GetTime(time));
    EXPECT_NE(0, time);
}

TEST(SimpleDateFormatTest, ReadingMayBeAskedToBeStrict)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);

    Boolean lenient = false;
    ASSERT_EQ(NOERROR, dateFormat->IsLenient(lenient));
    EXPECT_TRUE(lenient);

    // A day that the month has not is taken as one of the days of the next
    // month while reading goes on without asking
    AutoPtr<IDate> date;
    ASSERT_EQ(NOERROR, dateFormat->Parse(String("1970-02-30"), date));
    EXPECT_TRUE(date != nullptr);

    // Asked to be strict, reading stops where the day cannot be
    EXPECT_EQ(NOERROR, dateFormat->SetLenient(false));
    ASSERT_EQ(NOERROR, dateFormat->IsLenient(lenient));
    EXPECT_FALSE(lenient);

    AutoPtr<IParsePosition> position;
    ASSERT_EQ(NOERROR, CParsePosition::New(
            0, IID_IParsePosition, (IInterface**)&position));

    AutoPtr<IDate> strict;
    ASSERT_EQ(NOERROR, dateFormat->Parse(String("1970-02-30"), position, strict));

    Integer errorIndex = -1;
    ASSERT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_LE(0, errorIndex);
}

TEST(SimpleDateFormatTest, TheTwoDigitYearHasAStart)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDate> start = NewDate(0);
    ASSERT_TRUE(start != nullptr);
    EXPECT_EQ(NOERROR, format->Set2DigitYearStart(start));

    AutoPtr<IDate> actual;
    ASSERT_EQ(NOERROR, format->Get2DigitYearStart(actual));
    ASSERT_TRUE(actual != nullptr);

    Long time = -1, actualTime = -1;
    ASSERT_EQ(NOERROR, start->GetTime(time));
    ASSERT_EQ(NOERROR, actual->GetTime(actualTime));
    EXPECT_EQ(time, actualTime);

    // There must be a time to start at
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, format->Set2DigitYearStart(nullptr));
}

TEST(SimpleDateFormatTest, TheWordsOfThePlaceCanBeAskedForAndGiven)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("MMMM"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDateFormatSymbols> symbols = NewUsSymbols();
    ASSERT_TRUE(symbols != nullptr);

    Array<String> months;
    ASSERT_EQ(NOERROR, symbols->GetMonths(&months));
    ASSERT_LE(1, months.GetLength());
    EXPECT_STREQ("January", months[0].string());

    // Words of the caller's own, and they are the ones written
    Array<String> ownMonths = {
        String("First"), String("Second"), String("Third"), String("Fourth"),
        String("Fifth"), String("Sixth"), String("Seventh"), String("Eighth"),
        String("Ninth"), String("Tenth"), String("Eleventh"), String("Twelfth")
    };
    EXPECT_EQ(NOERROR, format->SetDateFormatSymbols(symbols));
    EXPECT_EQ(NOERROR, symbols->SetMonths(ownMonths));
    EXPECT_EQ(NOERROR, format->SetDateFormatSymbols(symbols));

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);

    AutoPtr<IDate> date = NewDate(0);
    String text;
    ASSERT_EQ(NOERROR, dateFormat->Format(date, text));
    EXPECT_STREQ("First", text.string());
}

TEST(SimpleDateFormatTest, TheCalendarAndTheTimeOfTheWorldCanBeAskedFor)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);

    AutoPtr<ICalendar> calendar;
    ASSERT_EQ(NOERROR, dateFormat->GetCalendar(calendar));
    ASSERT_TRUE(calendar != nullptr);

    AutoPtr<ITimeZone> timezone;
    ASSERT_EQ(NOERROR, dateFormat->GetTimeZone(timezone));
    ASSERT_TRUE(timezone != nullptr);

    String id;
    ASSERT_EQ(NOERROR, timezone->GetID(id));
    EXPECT_STREQ("UTC", id.string());

    // Another time of the world, and the hour is written as that place has it
    AutoPtr<ITimeZone> ahead;
    ASSERT_EQ(NOERROR, CSimpleTimeZone::New(
            3600000, String("Ahead"), IID_ITimeZone, (IInterface**)&ahead));
    ASSERT_TRUE(ahead != nullptr);

    AutoPtr<ICalendar> anotherCalendar;
    ASSERT_EQ(NOERROR, CGregorianCalendar::New(
            ahead, NewUsLocale(), IID_ICalendar, (IInterface**)&anotherCalendar));
    ASSERT_TRUE(anotherCalendar != nullptr);
    EXPECT_EQ(NOERROR, dateFormat->SetCalendar(anotherCalendar));

    ASSERT_EQ(NOERROR, dateFormat->GetTimeZone(timezone));
    ASSERT_EQ(NOERROR, timezone->GetID(id));
    EXPECT_STREQ("Ahead", id.string());

    EXPECT_EQ(NOERROR, format->ApplyPattern(String("HH:mm")));
    AutoPtr<IDate> date = NewDate(0);
    String text;
    ASSERT_EQ(NOERROR, dateFormat->Format(date, text));
    EXPECT_STREQ("01:00", text.string());
}

TEST(SimpleDateFormatTest, EqualsComparesThePattern)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    AutoPtr<ISimpleDateFormat> samePattern = NewSimpleDateFormat(String("yyyy-MM-dd"));
    AutoPtr<ISimpleDateFormat> otherPattern = NewSimpleDateFormat(String("dd.MM.yyyy"));
    ASSERT_TRUE(format != nullptr && samePattern != nullptr && otherPattern != nullptr);

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(samePattern, same));
    EXPECT_TRUE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(otherPattern, same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    Long hash = 0, sameHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(samePattern)->GetHashCode(sameHash));
    EXPECT_EQ(hash, sameHash);
}

TEST(SimpleDateFormatTest, InterfacesAreProbeable)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_TRUE(ISimpleDateFormat::Probe(format) != nullptr);
    EXPECT_TRUE(format->Probe(IID_ISimpleDateFormat) != nullptr);
    EXPECT_TRUE(format->Probe(IID_IDateFormat) != nullptr);
    EXPECT_TRUE(format->Probe(IID_IFormat) != nullptr);
    EXPECT_TRUE(format->Probe(IID_ICloneable) != nullptr);
    EXPECT_TRUE(ISimpleDateFormat::Probe(nullptr) == nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->ToString(desc));
    EXPECT_FALSE(desc.IsNull());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
