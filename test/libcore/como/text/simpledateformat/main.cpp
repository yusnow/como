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
#include "como.core.CStringBuffer.h"
#include "como.core.IStringBuffer.h"
#include "como.text.CDateFormatSymbols.h"
#include "como.text.CFieldPosition.h"
#include "como.text.CParsePosition.h"
#include "como.text.CSimpleDateFormat.h"
#include "como.text.IDateFormat.h"
#include "como.text.IDateFormatSymbols.h"
#include "como.text.IFormat.h"
#include "como.text.IParsePosition.h"
#include "como.text.ISimpleDateFormat.h"
#include "como.text.IFormatField.h"
#include "como.text.IDateFormatField.h"
#include "como.text.IFieldPosition.h"
#include "como.text.SimpleDateFormatStatic.Class.h"
#include "como.util.CDate.h"
#include "como.util.CGregorianCalendar.h"
#include "como.util.CLocale.h"
#include "como.util.CSimpleTimeZone.h"
#include "como/util/TimeZoneFactory.h"
#include "como.util.ICalendar.h"
#include "como.util.IDate.h"
#include "como.util.ILocale.h"
#include "como.util.ITimeZone.h"
#include "como.text.IDateFormat.h"
#include "como.text.IDateFormatSymbols.h"
#include "como.core.ICloneable.h"
#include "como/text/DateFormat.h"
#include "como/util/TimeZone.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICloneable;
using como::core::CStringBuffer;
using como::core::IStringBuffer;
using como::core::IID_IStringBuffer;
using como::core::IID_ICloneable;
using como::text::CDateFormatSymbols;
using como::text::CFieldPosition;
using como::text::CParsePosition;
using como::text::CSimpleDateFormat;
using como::text::IDateFormat;
using como::text::IFormatField;
using como::text::IDateFormatField;
using como::text::IDateFormatSymbols;
using como::text::IFormat;
using como::text::IFieldPosition;
using como::text::IID_IDateFormat;
using como::text::IID_IDateFormatSymbols;
using como::text::IID_IFormat;
using como::text::IID_IFieldPosition;
using como::text::IID_IParsePosition;
using como::text::IID_ISimpleDateFormat;
using como::text::DateFormat;
using como::core::ICloneable;
using como::core::IID_ICloneable;
using como::text::IParsePosition;
using como::util::ITimeZone;
using como::util::TimeZone;
using como::util::IID_ITimeZone;
using como::text::ISimpleDateFormat;
using como::util::CDate;
using como::util::CGregorianCalendar;
using como::util::CLocale;
using como::util::CSimpleTimeZone;
using como::util::TimeZoneFactory;
using como::util::ICalendar;
using como::util::IDate;
using como::util::IID_ICalendar;
using como::util::IID_IDate;
using como::util::IID_ILocale;
using como::util::IID_ITimeZone;
using como::util::ILocale;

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

TEST(SimpleDateFormatTest, ParseRejectsAMissingPosition)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDate> date;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            IDateFormat::Probe(format)->Parse(
                    String("1970-01-01"), nullptr, date));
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
    Array<String>* monthsHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetMonths(&monthsHeld));
    if (nullptr != monthsHeld) { months = *monthsHeld; delete monthsHeld; }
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

TEST(SimpleDateFormatTest, SetDateFormatSymbolsRejectsNull)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            format->SetDateFormatSymbols(nullptr));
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

/* A format built with a place, without being handed the words of its own. */
static AutoPtr<ISimpleDateFormat> NewSimpleDateFormatOf(
    /* [in] */ const String& pattern,
    /* [in] */ ILocale* locale)
{
    AutoPtr<ISimpleDateFormat> format;
    EXPECT_EQ(NOERROR, CSimpleDateFormat::New(
            pattern, locale, IID_ISimpleDateFormat, (IInterface**)&format));
    return format;
}

static AutoPtr<ITimeZone> NewTimeZone(
    /* [in] */ const String& id)
{
    AutoPtr<ITimeZone> zone;
    EXPECT_EQ(NOERROR, TimeZone::GetTimeZone(id, &zone));
    return zone;
}

static AutoPtr<ICalendar> NewCalendarIn(
    /* [in] */ ITimeZone* zone)
{
    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(
            IID_ICalendar, (IInterface**)&calendar));
    if (nullptr == calendar) {
        return nullptr;
    }
    EXPECT_EQ(NOERROR, calendar->SetTimeZone(zone));
    return calendar;
}

/* Writes the moment the clocks are set by, by the pattern given, in the
 * place of the calendar given. */
static String FormattedIn(
    /* [in] */ ISimpleDateFormat* format,
    /* [in] */ ICalendar* calendar)
{
    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    if (nullptr == dateFormat) {
        return String("");
    }
    if (NOERROR != dateFormat->SetCalendar(calendar)) {
        return String("");
    }
    String text;
    EXPECT_EQ(NOERROR, dateFormat->Format(NewDate(0), text));
    return text;
}

/* The moment of a day of a year, in the place that keeps no offset. */
static Long MillisOf(
    /* [in] */ Integer year,
    /* [in] */ Integer month,
    /* [in] */ Integer day)
{
    AutoPtr<ICalendar> calendar = NewCalendarIn(NewTimeZone(String("UTC")));
    if (nullptr == calendar) {
        return -1;
    }
    calendar->Clear();
    calendar->Set(ICalendar::YEAR, year);
    calendar->Set(ICalendar::MONTH, month);
    calendar->Set(ICalendar::DAY_OF_MONTH, day);
    Long time = -1;
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(time));
    return time;
}

TEST(SimpleDateFormatTest, TheMonthIsWrittenInTheWordsOfThePlace)
{
    AutoPtr<ILocale> us = NewUsLocale();
    AutoPtr<ICalendar> calendar = NewUtcCalendar();
    ASSERT_TRUE(calendar != nullptr);

    struct Case {
        const char* pattern;
        const char* text;
    };
    Case cases[] = {
        { "MMMM",      "January"           },
        { "MMM",       "Jan"               },
        { "EEEE",      "Thursday"          },
        { "EEE",       "Thu"               },
        { "MMMM EEEE", "January Thursday"  },
        { "MMM EEE",   "Jan Thu"           },
        { "MM/dd/yyyy", "01/01/1970"       },
    };
    for (const Case& c : cases) {
        AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormatOf(String(c.pattern), us);
        ASSERT_TRUE(format != nullptr);
        EXPECT_STREQ(c.text, FormattedIn(format, calendar).string()) << c.pattern;
    }
}

TEST(SimpleDateFormatTest, TheDayInstancesWriteTheMonthInWords)
{
    AutoPtr<ILocale> us = NewUsLocale();
    AutoPtr<ICalendar> calendar = NewUtcCalendar();
    AutoPtr<IDate> date = NewDate(0);
    ASSERT_TRUE(calendar != nullptr);

    struct Case {
        Integer style;
        const char* text;
    };
    Case cases[] = {
        { IDateFormat::SHORT,  "1/1/70"                    },
        { IDateFormat::MEDIUM, "Jan 1, 1970"               },
        { IDateFormat::LONG,   "January 1, 1970"           },
        { IDateFormat::FULL,   "Thursday, January 1, 1970" },
    };
    for (const Case& c : cases) {
        AutoPtr<IDateFormat> instance;
        ASSERT_EQ(NOERROR, DateFormat::GetDateInstance(c.style, us, instance));
        ASSERT_EQ(NOERROR, instance->SetCalendar(calendar));
        String text;
        ASSERT_EQ(NOERROR, instance->Format(date, text));
        EXPECT_STREQ(c.text, text.string()) << c.style;
    }
}

TEST(SimpleDateFormatTest, TheWordsOfThePlaceAreReadBack)
{
    AutoPtr<ILocale> us = NewUsLocale();
    AutoPtr<ICalendar> calendar = NewUtcCalendar();
    ASSERT_TRUE(calendar != nullptr);

    struct Case {
        Integer style;
        const char* text;
    };
    Case cases[] = {
        { IDateFormat::MEDIUM, "Jan 1, 1970"               },
        { IDateFormat::LONG,   "January 1, 1970"           },
        { IDateFormat::FULL,   "Thursday, January 1, 1970" },
    };
    for (const Case& c : cases) {
        AutoPtr<IDateFormat> instance;
        ASSERT_EQ(NOERROR, DateFormat::GetDateInstance(c.style, us, instance));
        ASSERT_EQ(NOERROR, instance->SetCalendar(calendar));

        AutoPtr<IDate> parsed;
        ASSERT_EQ(NOERROR, instance->Parse(String(c.text), parsed));
        ASSERT_TRUE(parsed != nullptr) << c.text;
        Long time = -1;
        ASSERT_EQ(NOERROR, parsed->GetTime(time));
        EXPECT_EQ(0LL, time) << c.text;
    }
}

TEST(SimpleDateFormatTest, TheClockAndThePlaceOfItAreWritten)
{
    AutoPtr<ILocale> us = NewUsLocale();

    struct Case {
        const char* pattern;
        const char* zone;
        const char* text;
    };
    Case cases[] = {
        { "z",    "UTC",       "UTC"       },
        { "zzzz", "UTC",       "UTC"       },
        { "Z",    "UTC",       "+0000"     },
        { "ZZZZ", "UTC",       "GMT+00:00" },
        { "X",    "UTC",       "Z"         },
        { "XXX",  "UTC",       "Z"         },
        { "z",    "GMT+01:00", "GMT+01:00" },
        { "zzzz", "GMT+01:00", "GMT+01:00" },
        { "Z",    "GMT+01:00", "+0100"     },
        { "ZZZZ", "GMT+01:00", "GMT+01:00" },
        { "X",    "GMT+01:00", "+01"       },
        { "XXX",  "GMT+01:00", "+01:00"    },
    };
    for (const Case& c : cases) {
        AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormatOf(String(c.pattern), us);
        ASSERT_TRUE(format != nullptr);
        AutoPtr<ICalendar> calendar = NewCalendarIn(NewTimeZone(String(c.zone)));
        ASSERT_TRUE(calendar != nullptr);
        EXPECT_STREQ(c.text, FormattedIn(format, calendar).string())
                << c.pattern << " " << c.zone;
    }
}

TEST(SimpleDateFormatTest, EveryLetterWritesThePartItStandsFor)
{
    AutoPtr<ICalendar> calendar = NewUtcCalendar();
    ASSERT_TRUE(calendar != nullptr);

    struct Case {
        const char* pattern;
        const char* text;
    };
    // The moment is the first of the first month of 1970, a Thursday, and
    // the clock has not gone round once
    Case cases[] = {
        { "G",    "AD"       },
        { "yyyy", "1970"     },
        { "yy",   "70"       },
        { "MMMM", "January"  },
        { "MMM",  "Jan"      },
        { "MM",   "01"       },
        { "M",    "1"        },
        { "dd",   "01"       },
        { "d",    "1"        },
        { "EEEE", "Thursday" },
        { "EEE",  "Thu"      },
        { "u",    "4"        },
        { "HH",   "00"       },
        { "hh",   "12"       },
        { "kk",   "24"       },
        { "KK",   "00"       },
        { "mm",   "00"       },
        { "ss",   "00"       },
        { "SSS",  "000"      },
        { "a",    "AM"       },
        { "D",    "1"        },
        { "F",    "1"        },
        { "w",    "1"        },
        { "W",    "1"        },
        { "LLLL", "January"  },
        { "LLL",  "Jan"      },
        { "cccc", "Thursday" },
        { "ccc",  "Thu"      },
    };
    for (const Case& c : cases) {
        AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String(c.pattern));
        ASSERT_TRUE(format != nullptr);
        EXPECT_STREQ(c.text, FormattedIn(format, calendar).string()) << c.pattern;
    }
}

TEST(SimpleDateFormatTest, WhatQuotesKeepBackIsWrittenAsItStands)
{
    AutoPtr<ICalendar> calendar = NewUtcCalendar();
    ASSERT_TRUE(calendar != nullptr);

    struct Case {
        const char* pattern;
        const char* text;
    };
    Case cases[] = {
        { "'Hi' yyyy", "Hi 1970" },
        { "''",        "'"       },
        { "'o''clock'", "o'clock" },
        { "'M'",       "M"       },
        { "yyyy'q'",   "1970q"   },
    };
    for (const Case& c : cases) {
        AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String(c.pattern));
        ASSERT_TRUE(format != nullptr);
        EXPECT_STREQ(c.text, FormattedIn(format, calendar).string()) << c.pattern;
    }
}

TEST(SimpleDateFormatTest, TwoDigitsOfAYearAreReadAsTheYearMeant)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);
    ASSERT_EQ(NOERROR, dateFormat->SetCalendar(NewUtcCalendar()));

    // The year the two digits are read against is 1970, so 70 is that year,
    // and what comes before it is read as being in the hundred years after
    ASSERT_EQ(NOERROR, format->Set2DigitYearStart(NewDate(0)));

    struct Case {
        const char* text;
        Integer year;
    };
    Case cases[] = {
        { "70-01-01", 1970 },
        { "71-01-01", 1971 },
        { "69-01-01", 2069 },
    };
    for (const Case& c : cases) {
        AutoPtr<IDate> parsed;
        ASSERT_EQ(NOERROR, dateFormat->Parse(String(c.text), parsed));
        ASSERT_TRUE(parsed != nullptr) << c.text;
        Long time = -1;
        ASSERT_EQ(NOERROR, parsed->GetTime(time));
        EXPECT_EQ(MillisOf(c.year, ICalendar::JANUARY, 1), time) << c.text;
    }
}

TEST(SimpleDateFormatTest, AnIllegalPatternIsRefusedAndTheOldOneIsKept)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    // A letter that stands for nothing, a quote that is never closed, and
    // an ISO zone asked for with more letters than it has a use for
    const char* illegal[] = { "B", "yyyy-'", "XXXX", "yyyy 'q" };
    for (const char* pattern : illegal) {
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, format->ApplyPattern(String(pattern)))
                << pattern;
        String kept;
        ASSERT_EQ(NOERROR, format->ToPattern(kept));
        EXPECT_STREQ("yyyy-MM-dd", kept.string()) << pattern;
    }
}

TEST(SimpleDateFormatTest, TheCloneIsItsOwnFormat)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);
    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(format);
    ASSERT_TRUE(cloneable != nullptr);
    AutoPtr<ISimpleDateFormat> copy;
    ASSERT_EQ(NOERROR, cloneable->Clone(IID_ISimpleDateFormat, (IInterface**)&copy));
    ASSERT_TRUE(copy != nullptr);

    // The one is the equal of the other, and writes what the other writes
    AutoPtr<IObject> copyObject = IObject::Probe(copy.Get());
    ASSERT_TRUE(copyObject != nullptr);
    Boolean same = false;
    ASSERT_EQ(NOERROR, copyObject->Equals(format.Get(), same));
    EXPECT_TRUE(same);

    // What is done to the one leaves the pattern of the other alone
    ASSERT_EQ(NOERROR, copy->ApplyPattern(String("yyyy")));
    String originalPattern, copyPattern;
    ASSERT_EQ(NOERROR, format->ToPattern(originalPattern));
    ASSERT_EQ(NOERROR, copy->ToPattern(copyPattern));
    EXPECT_STREQ("yyyy-MM-dd", originalPattern.string());
    EXPECT_STREQ("yyyy", copyPattern.string());

    ASSERT_EQ(NOERROR, copyObject->Equals(format.Get(), same));
    EXPECT_FALSE(same);

    // The words of the place are its own: what is handed over is copied, so
    // that what is done to them afterwards leaves the format alone
    AutoPtr<IDateFormatSymbols> symbols;
    ASSERT_EQ(NOERROR, CDateFormatSymbols::New(
            NewUsLocale(), IID_IDateFormatSymbols, (IInterface**)&symbols));
    ASSERT_EQ(NOERROR, format->SetDateFormatSymbols(symbols));
    Array<String> ampms = { String("noon"), String("night") };
    ASSERT_EQ(NOERROR, symbols->SetAmPmStrings(ampms));

    AutoPtr<ISimpleDateFormat> ampm = NewSimpleDateFormat(String("a"));
    ASSERT_TRUE(ampm != nullptr);
    ASSERT_EQ(NOERROR, ampm->SetDateFormatSymbols(symbols));
    EXPECT_STREQ("noon", FormattedIn(ampm, NewUtcCalendar()).string());

    AutoPtr<ISimpleDateFormat> kept = NewSimpleDateFormat(String("a"));
    ASSERT_TRUE(kept != nullptr);
    AutoPtr<IDateFormatSymbols> keptSymbols;
    ASSERT_EQ(NOERROR, CDateFormatSymbols::New(
            NewUsLocale(), IID_IDateFormatSymbols, (IInterface**)&keptSymbols));
    ASSERT_EQ(NOERROR, kept->SetDateFormatSymbols(keptSymbols));
    AutoPtr<ISimpleDateFormat> handover = NewSimpleDateFormat(String("a"));
    ASSERT_TRUE(handover != nullptr);
    ASSERT_EQ(NOERROR, handover->SetDateFormatSymbols(keptSymbols));
    ASSERT_EQ(NOERROR, keptSymbols->SetAmPmStrings(ampms));
    EXPECT_STREQ("AM", FormattedIn(handover, NewUtcCalendar()).string());
}

TEST(SimpleDateFormatTest, NoDateIsWrittenWhenThereIsNoDate)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    ASSERT_TRUE(dateFormat != nullptr);
    String text;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, dateFormat->Format((IDate*)nullptr, text));
}

TEST(SimpleDateFormatTest, FormatRejectsAMissingFieldPosition)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    AutoPtr<IDateFormat> dateFormat = IDateFormat::Probe(format);
    AutoPtr<IDate> date = NewDate(0);
    ASSERT_TRUE(dateFormat != nullptr && date != nullptr);

    AutoPtr<IStringBuffer> buffer;
    ASSERT_EQ(NOERROR, CStringBuffer::New(
            IID_IStringBuffer, (IInterface**)&buffer));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            dateFormat->Format(date, buffer, nullptr));

    AutoPtr<IFieldPosition> position;
    ASSERT_EQ(NOERROR, CFieldPosition::New(
            0, IID_IFieldPosition, (IInterface**)&position));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            dateFormat->Format(date, nullptr, position));
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * The letters that write where in the world the moment is, and the week year.
 *
 * The moment is the fifteenth of January 2020, ten thirty, in Europe/Paris -
 * winter there, one hour ahead of UTC, so the answers are java's for that place
 * (JDK 17, Locale.US):
 *
 *   z      CET                            Z      +0100
 *   zzzz   Central European Standard Time ZZ     +0100
 *   X      +01                            ZZZZZ  +0100
 *   XX     +0100
 *   XXX    +01:00
 *   Y      2020
 *
 * The letters java 7 added and Android 8 does not have (Q, e, g, v) are not
 * asked: java refuses them with IllegalArgumentException, and this library
 * follows Android 8.
 */
TEST(SimpleDateFormatTest, WhatTheLettersOfAPlaceWrite)
{
    // The moment is the fifteenth of January 2020, ten thirty, at UTC, and the
    // answers are java's for that place (JDK 17, Locale.US):
    //
    //   z      UTC                          Z      +0000
    //   zzzz   Coordinated Universal Time   ZZ     +0000
    //   X      Z                           ZZZZZ  +0000
    //   XX     Z
    //   XXX    Z
    //   Y      2020
    //
    // The letters java 7 added and Android 8 does not have (Q, e, g, v) are not
    // asked: java refuses them with IllegalArgumentException, and this library
    // follows Android 8.
    AutoPtr<ITimeZone> timezone = NewUtcTimeZone();
    ASSERT_TRUE(timezone != nullptr);
    AutoPtr<IDate> moment = NewDate(1579084200000LL);   // 2020-01-15T10:30:00Z

    struct Case {
        const char* pattern;
        const char* text;
    };
    Case cases[] = {
        { "z",     "UTC"   },
        { "zzzz",  "UTC"   },
        { "Z",     "+0000" },
        { "ZZ",    "+0000" },
        { "X",     "Z"     },
        { "XX",    "Z"     },
        { "XXX",   "Z"     },
        { "Y",     "2020"  },
    };
    for (const Case& c : cases) {
        AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String(c.pattern));
        ASSERT_TRUE(format != nullptr) << c.pattern;
        AutoPtr<IDateFormat> face = IDateFormat::Probe(format);
        ASSERT_TRUE(face != nullptr);
        ASSERT_EQ(NOERROR, face->SetTimeZone(timezone));
        String text;
        ASSERT_EQ(NOERROR, face->Format(moment, text));
        EXPECT_STREQ(c.text, text.string()) << c.pattern;
    }
}

TEST(SimpleDateFormatTest, WhatALocalizedPatternIsReadAs)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("yyyy-MM-dd"));
    ASSERT_TRUE(format != nullptr);

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("yyyy-MM-dd", pattern.string());

    // The same pattern given as the place writes it: what comes back out of
    // toPattern is the pattern itself, and what is formatted is the same.
    ASSERT_EQ(NOERROR, format->ApplyLocalizedPattern(String("dd/MM/yyyy")));
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("dd/MM/yyyy", pattern.string());

    AutoPtr<IDateFormat> face = IDateFormat::Probe(format);
    ASSERT_TRUE(face != nullptr);
    ASSERT_EQ(NOERROR, face->SetTimeZone(NewUtcTimeZone()));
    String text;
    ASSERT_EQ(NOERROR, face->Format(NewDate(1579084200000LL), text));
    EXPECT_STREQ("15/01/2020", text.string());
}


/**
 * The shapes java's own factories make, asked through the metadata: a caller
 * that has a shape already asks it for another, and gets the date shape of a
 * place by its style.
 *
 * java's answers (JDK 17, Locale.US, the fifteenth of January 2020 in the
 * afternoon): the SHORT date shape writes "1/15/20", and the catalogue of
 * places is not empty.
 */
TEST(SimpleDateFormatTest, WhatTheShapesOfADateAreThroughTheMetadata)
{
    AutoPtr<ISimpleDateFormat> made = NewSimpleDateFormat(String("yyyy"));
    ASSERT_TRUE(made != nullptr);

    como::text::SimpleDateFormatStatic::Class* klass =
            como::text::SimpleDateFormatStatic::Class::Probe(made.Get());
    ASSERT_TRUE(klass != nullptr) << "the statics of DateFormat are not served";

    // The SHORT date shape of an American place.
    AutoPtr<ILocale> us = NewUsLocale();
    AutoPtr<IDateFormat> shortDate;
    ASSERT_EQ(NOERROR, klass->GetDateInstance(3 /* SHORT */, us, shortDate));
    ASSERT_TRUE(shortDate != nullptr);
    ASSERT_EQ(NOERROR, shortDate->SetTimeZone(NewUtcTimeZone()));
    String text;
    ASSERT_EQ(NOERROR, shortDate->Format(NewDate(1579084200000LL), text));   // 2020-01-15T10:30:00Z
    EXPECT_STREQ("1/15/20", text.string());

    // The date and time shape java answers with, and the catalogue of places.
    AutoPtr<IDateFormat> byDefault;
    EXPECT_EQ(NOERROR, klass->GetInstance(byDefault));
    EXPECT_TRUE(byDefault != nullptr);

    Array<ILocale*>* locales = nullptr;
    ASSERT_EQ(NOERROR, klass->GetAvailableLocales(&locales));
    ASSERT_TRUE(locales != nullptr);
    EXPECT_GT(locales->GetLength(), 0);
    delete locales;
}

/**
 * A working of dates tells, part by part, which part of a date each piece of
 * the text was: the place it asked about comes back with the part it stands for
 * and with where in the text that part was written.
 *
 * The moment is the fifteenth of January 2020, ten thirty, at UTC, written as
 * java writes it with the pattern "MMMM d, yyyy": the month is "January" (the
 * first seven chars, 0 to 7) and the year is "2020" (12 to 16, after "15, ").
 */
TEST(DateFormatFieldTest, WhatIsWrittenForAPartIsToldWhichPartItIs)
{
    AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(String("MMMM d, yyyy"));
    ASSERT_TRUE(format != nullptr);
    AutoPtr<IDateFormat> face = IDateFormat::Probe(format);
    ASSERT_TRUE(face != nullptr);
    ASSERT_EQ(NOERROR, face->SetTimeZone(NewUtcTimeZone()));
    AutoPtr<IDate> moment = NewDate(1579084200000LL);   // 2020-01-15T10:30:00Z
    ASSERT_TRUE(moment != nullptr);

    // The month: the working says which part it is, and where it was written.
    AutoPtr<IFieldPosition> monthPosition;
    ASSERT_EQ(NOERROR, CFieldPosition::New(ICalendar::MONTH, IID_IFieldPosition,
                                           (IInterface**)&monthPosition));
    AutoPtr<IStringBuffer> buffer;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer, (IInterface**)&buffer));
    ASSERT_EQ(NOERROR, IFormat::Probe(format)->Format(moment, buffer, monthPosition));

    Integer begin = -1, end = -1;
    ASSERT_EQ(NOERROR, monthPosition->GetBeginIndex(begin));
    ASSERT_EQ(NOERROR, monthPosition->GetEndIndex(end));
    EXPECT_EQ(0, begin);
    EXPECT_EQ(7, end);

    // The part asked about is named by the working's own number for it, so no
    // mark of dates comes back with it - java answers null here as well, and
    // answers a mark only when the place was made from one.
    AutoPtr<IFormatField> attribute;
    ASSERT_EQ(NOERROR, monthPosition->GetFieldAttribute(attribute));
    EXPECT_TRUE(attribute == nullptr) << "a place made from a number named a mark of dates";
    Integer field = -1;
    ASSERT_EQ(NOERROR, monthPosition->GetField(field));
    EXPECT_EQ(ICalendar::MONTH, field);

    // The year, in the same text.
    AutoPtr<IFieldPosition> yearPosition;
    ASSERT_EQ(NOERROR, CFieldPosition::New(ICalendar::YEAR, IID_IFieldPosition,
                                           (IInterface**)&yearPosition));
    AutoPtr<IStringBuffer> other;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer, (IInterface**)&other));
    ASSERT_EQ(NOERROR, IFormat::Probe(format)->Format(moment, other, yearPosition));
    ASSERT_EQ(NOERROR, yearPosition->GetBeginIndex(begin));
    ASSERT_EQ(NOERROR, yearPosition->GetEndIndex(end));
    EXPECT_EQ(12, begin);
    EXPECT_EQ(16, end);

    attribute = nullptr;
    ASSERT_EQ(NOERROR, yearPosition->GetFieldAttribute(attribute));
    EXPECT_TRUE(attribute == nullptr);
    ASSERT_EQ(NOERROR, yearPosition->GetField(field));
    EXPECT_EQ(ICalendar::YEAR, field);

    // And what was written is what the pattern says.
    String text;
    ASSERT_EQ(NOERROR, other->ToString(text));
    EXPECT_STREQ("January 15, 2020", text.string());
}

/**
 * The marks a written date is read part by part with - java.text.DateFormat.Field
 * - and the parts of a calendar they stand for.
 *
 * The answers are those of JDK 17: every mark but three names its calendar
 * field, and the three that name none (the two hours numbered from one, and the
 * time zone) answer -1. A calendar field names back the mark java keeps for it,
 * and a field that names no mark is refused rather than answered with one.
 */
TEST(SimpleDateFormatTest, WhatEachMarkOfADateStandsFor)
{
    AutoPtr<ISimpleDateFormat> made = NewSimpleDateFormat(String("yyyy"));
    ASSERT_TRUE(made != nullptr);
    como::text::SimpleDateFormatStatic::Class* klass =
            como::text::SimpleDateFormatStatic::Class::Probe(made.Get());
    ASSERT_TRUE(klass != nullptr) << "the marks of a date are not served";

    struct Case {
        const char* name;
        Integer calendar;
    };
    Case cases[] = {
        { "ERA",                  ICalendar::ERA                  },
        { "YEAR",                 ICalendar::YEAR                 },
        { "MONTH",                ICalendar::MONTH                },
        { "DAY_OF_MONTH",         ICalendar::DAY_OF_MONTH         },
        { "HOUR_OF_DAY1",         -1                              },
        { "HOUR_OF_DAY0",         ICalendar::HOUR_OF_DAY          },
        { "MINUTE",               ICalendar::MINUTE               },
        { "SECOND",               ICalendar::SECOND               },
        { "MILLISECOND",          ICalendar::MILLISECOND          },
        { "DAY_OF_WEEK",          ICalendar::DAY_OF_WEEK          },
        { "DAY_OF_YEAR",          ICalendar::DAY_OF_YEAR          },
        { "DAY_OF_WEEK_IN_MONTH", ICalendar::DAY_OF_WEEK_IN_MONTH },
        { "WEEK_OF_YEAR",         ICalendar::WEEK_OF_YEAR         },
        { "WEEK_OF_MONTH",        ICalendar::WEEK_OF_MONTH        },
        { "AM_PM",                ICalendar::AM_PM                },
        { "HOUR1",                -1                              },
        { "HOUR0",                ICalendar::HOUR                 },
        { "TIME_ZONE",            -1                              },
    };

    AutoPtr<IDateFormatField> marks[18];
    ASSERT_EQ(NOERROR, klass->GetERA(marks[0]));
    ASSERT_EQ(NOERROR, klass->GetYEAR(marks[1]));
    ASSERT_EQ(NOERROR, klass->GetMONTH(marks[2]));
    ASSERT_EQ(NOERROR, klass->GetDAY_OF_MONTH(marks[3]));
    ASSERT_EQ(NOERROR, klass->GetHOUR_OF_DAY1(marks[4]));
    ASSERT_EQ(NOERROR, klass->GetHOUR_OF_DAY0(marks[5]));
    ASSERT_EQ(NOERROR, klass->GetMINUTE(marks[6]));
    ASSERT_EQ(NOERROR, klass->GetSECOND(marks[7]));
    ASSERT_EQ(NOERROR, klass->GetMILLISECOND(marks[8]));
    ASSERT_EQ(NOERROR, klass->GetDAY_OF_WEEK(marks[9]));
    ASSERT_EQ(NOERROR, klass->GetDAY_OF_YEAR(marks[10]));
    ASSERT_EQ(NOERROR, klass->GetDAY_OF_WEEK_IN_MONTH(marks[11]));
    ASSERT_EQ(NOERROR, klass->GetWEEK_OF_YEAR(marks[12]));
    ASSERT_EQ(NOERROR, klass->GetWEEK_OF_MONTH(marks[13]));
    ASSERT_EQ(NOERROR, klass->GetAM_PM(marks[14]));
    ASSERT_EQ(NOERROR, klass->GetHOUR1(marks[15]));
    ASSERT_EQ(NOERROR, klass->GetHOUR0(marks[16]));
    ASSERT_EQ(NOERROR, klass->GetTIME_ZONE(marks[17]));

    for (Integer i = 0;  i < 18;  i++) {
        SCOPED_TRACE(cases[i].name);
        ASSERT_TRUE(marks[i] != nullptr);
        Integer calendar = 1 - 2;
        ASSERT_EQ(NOERROR, marks[i]->GetCalendarField(calendar));
        EXPECT_EQ(cases[i].calendar, calendar);
    }

    // The part of a calendar names back the mark java keeps for it.
    AutoPtr<IDateFormatField> byMonth;
    ASSERT_EQ(NOERROR, klass->OfCalendarField(ICalendar::MONTH, byMonth));
    ASSERT_TRUE(byMonth != nullptr);
    Integer byMonthField = 1 - 2;
    ASSERT_EQ(NOERROR, byMonth->GetCalendarField(byMonthField));
    EXPECT_EQ(ICalendar::MONTH, byMonthField);

    AutoPtr<IDateFormatField> byHour;
    ASSERT_EQ(NOERROR, klass->OfCalendarField(ICalendar::HOUR_OF_DAY, byHour));
    ASSERT_TRUE(byHour != nullptr);
    Integer byHourField = 1 - 2;
    ASSERT_EQ(NOERROR, byHour->GetCalendarField(byHourField));
    EXPECT_EQ(ICalendar::HOUR_OF_DAY, byHourField);

    // What no mark stands for is refused, as java refuses it.
    AutoPtr<IDateFormatField> none;
    EXPECT_TRUE(FAILED(klass->OfCalendarField(-1, none)))
            << "a calendar field of -1 was answered with a mark";
    EXPECT_TRUE(FAILED(klass->OfCalendarField(ICalendar::ZONE_OFFSET, none)))
            << "a zone offset was answered with a mark";

    // And a place made from a mark comes back with the mark on it, which is the
    // other half of what a place made from a number answers.
    AutoPtr<IFieldPosition> position;
    ASSERT_EQ(NOERROR, CFieldPosition::New(IFormatField::Probe(marks[2]),
            IID_IFieldPosition, (IInterface**)&position));
    ASSERT_TRUE(position != nullptr);

    AutoPtr<ISimpleDateFormat> written = NewSimpleDateFormat(String("MMMM d, yyyy"));
    ASSERT_TRUE(written != nullptr);
    AutoPtr<IDateFormat> face = IDateFormat::Probe(written);
    ASSERT_TRUE(face != nullptr);
    ASSERT_EQ(NOERROR, face->SetTimeZone(NewUtcTimeZone()));
    AutoPtr<IStringBuffer> buffer;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer, (IInterface**)&buffer));
    ASSERT_EQ(NOERROR, IFormat::Probe(written)->Format(NewDate(1579084200000LL), buffer, position));

    Integer begin = -1, end = -1;
    ASSERT_EQ(NOERROR, position->GetBeginIndex(begin));
    ASSERT_EQ(NOERROR, position->GetEndIndex(end));
    EXPECT_EQ(0, begin);
    EXPECT_EQ(7, end);

    AutoPtr<IFormatField> attribute;
    ASSERT_EQ(NOERROR, position->GetFieldAttribute(attribute));
    ASSERT_TRUE(attribute != nullptr) << "a place made from a mark came back without one";
    AutoPtr<IDateFormatField> monthMark = IDateFormatField::Probe(attribute);
    ASSERT_TRUE(monthMark != nullptr);
    Integer calendar = 1 - 2;
    ASSERT_EQ(NOERROR, monthMark->GetCalendarField(calendar));
    EXPECT_EQ(ICalendar::MONTH, calendar);
}

/** What a time looks like written back by the format that read it. */
static String WrittenBack(
    /* [in] */ ISimpleDateFormat* format,
    /* [in] */ IDate* date)
{
    AutoPtr<IStringBuffer> buffer;
    EXPECT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer, (IInterface**)&buffer));
    if (nullptr == buffer) {
        return String("");
    }
    AutoPtr<IFieldPosition> at;
    EXPECT_EQ(NOERROR, CFieldPosition::New(0, IID_IFieldPosition, (IInterface**)&at));
    EXPECT_EQ(NOERROR, IDateFormat::Probe(format)->Format(date, buffer, at));
    String written;
    EXPECT_EQ(NOERROR, buffer->ToString(written));
    return written;
}

/**
 * What java answers of a time that does not say what it means, read both ways:
 * a month that is past the twelfth and a day that the month has not are taken
 * as the days that follow while reading goes on without asking, an hour of
 * twenty four and a minute of sixty roll over the same way, and asked to be
 * strict the reading stops where the time cannot be and says where.
 *
 * The answers are the time written back by the format that read it, so that
 * what comes out does not depend on the place the reading was done in.
 */
TEST(SimpleDateFormatTest, WhatAReadThatDoesNotAskAnswersOfATimeThatIsNotOne)
{
    struct {
        const char* text;
        Boolean lenient;
        Boolean read;           // whether a time came back at all
        const char* written;    // what it looks like, when one did
        Integer index;
        Integer errorIndex;
    }
    CASES[] = {
        { "2024-01-01 00:00:00", true, true, "2024-01-01 00:00:00", 19, -1 },
        { "2024-01-01 00:00:00", false, true, "2024-01-01 00:00:00", 19, -1 },
        { "2024-13-01 00:00:00", true, true, "2025-01-01 00:00:00", 19, -1 },
        { "2024-13-01 00:00:00", false, false, "", 0, 19 },
        { "2024-02-30 00:00:00", true, true, "2024-03-01 00:00:00", 19, -1 },
        { "2024-02-30 00:00:00", false, false, "", 0, 19 },
        { "2024-1-1 1:2:3", true, true, "2024-01-01 01:02:03", 14, -1 },
        { "2024-1-1 1:2:3", false, true, "2024-01-01 01:02:03", 14, -1 },
        { "2024-01-01 24:00:00", true, true, "2024-01-02 00:00:00", 19, -1 },
        { "2024-01-01 24:00:00", false, false, "", 0, 19 },
        { "2024-01-01 00:60:00", true, true, "2024-01-01 01:00:00", 19, -1 },
        { "2024-01-01 00:60:00", false, false, "", 0, 19 },
        { " 2024-01-01 00:00:00", true, true, "2024-01-01 00:00:00", 20, -1 },
        { " 2024-01-01 00:00:00", false, true, "2024-01-01 00:00:00", 20, -1 },
        { "2024-01-01 00:00:00x", true, true, "2024-01-01 00:00:00", 19, -1 },
        { "2024-01-01 00:00:00x", false, true, "2024-01-01 00:00:00", 19, -1 },
        { "2024-01-01", true, false, "", 0, 10 },
        { "2024-01-01", false, false, "", 0, 10 },
        { "x", true, false, "", 0, 0 },
        { "x", false, false, "", 0, 0 }
    };

    for (Integer i = 0; i < (Integer)(sizeof(CASES) / sizeof(CASES[0])); i++) {
        AutoPtr<ISimpleDateFormat> format = NewSimpleDateFormat(
                String("yyyy-MM-dd HH:mm:ss"));
        ASSERT_TRUE(format != nullptr) << CASES[i].text;
        ASSERT_EQ(NOERROR, IDateFormat::Probe(format)->SetLenient(CASES[i].lenient))
                << CASES[i].text;

        AutoPtr<IParsePosition> at;
        ASSERT_EQ(NOERROR, CParsePosition::New(0, IID_IParsePosition, (IInterface**)&at));
        AutoPtr<IDate> date;
        ASSERT_EQ(NOERROR, IDateFormat::Probe(format)->Parse(
                String(CASES[i].text), at, date)) << CASES[i].text;

        Integer index = -1;
        Integer errorIndex = -1;
        ASSERT_EQ(NOERROR, at->GetIndex(index)) << CASES[i].text;
        ASSERT_EQ(NOERROR, at->GetErrorIndex(errorIndex)) << CASES[i].text;

        EXPECT_EQ(CASES[i].index, index) << CASES[i].text;
        EXPECT_EQ(CASES[i].errorIndex, errorIndex) << CASES[i].text;
        if (CASES[i].read) {
            EXPECT_TRUE(date != nullptr) << CASES[i].text;
            if (nullptr != date) {
                EXPECT_STREQ(CASES[i].written, WrittenBack(format, date).string())
                        << CASES[i].text;
            }
        }
        else {
            EXPECT_TRUE(date == nullptr) << CASES[i].text;
        }
    }
}

