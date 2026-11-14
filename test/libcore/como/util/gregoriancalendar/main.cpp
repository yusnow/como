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

#include "como.core.ICloneable.h"
#include "como.core.IComparable.h"
#include "como.util.CGregorianCalendar.h"
#include "como.util.CDate.h"
#include "como.util.CLocale.h"
#include "como.util.CSimpleTimeZone.h"
#include "como.util.ICalendar.h"
#include "como.util.IDate.h"
#include "como.util.IGregorianCalendar.h"
#include "como.util.ILocale.h"
#include "como.util.ISimpleTimeZone.h"
#include "como.util.ITimeZone.h"
#include <comoobj.h>
#include <comosp.h>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::ICloneable;
using como::core::IComparable;
using como::util::CGregorianCalendar;
using como::util::CDate;
using como::util::CLocale;
using como::util::CSimpleTimeZone;
using como::util::ICalendar;
using como::util::CSimpleTimeZone;
using como::util::ITimeZone;
using como::util::IID_ITimeZone;
using como::util::IID_ICalendar;
using como::util::IID_IGregorianCalendar;
using como::util::IDate;
using como::util::IID_IDate;
using como::util::IGregorianCalendar;
using como::util::IID_ISimpleTimeZone;
using como::util::ISimpleTimeZone;
using como::util::IID_ILocale;
using como::util::IID_ITimeZone;
using como::util::ILocale;
using como::util::ITimeZone;

static AutoPtr<ICalendar> NewCalendar()
{
    AutoPtr<IGregorianCalendar> calendar;
    CGregorianCalendar::New(IID_IGregorianCalendar, (IInterface**)&calendar);
    return ICalendar::Probe(calendar);
}

static Integer Get(
    /* [in] */ ICalendar* calendar,
    /* [in] */ Integer field)
{
    Integer value = 0;
    EXPECT_EQ(NOERROR, calendar->Get(field, value));
    return value;
}

TEST(GregorianCalendarTest, TestIsRegisteredAsGregorianCalendar)
{
    AutoPtr<IGregorianCalendar> calendar;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(IID_IGregorianCalendar,
            (IInterface**)&calendar));
    ASSERT_NE(nullptr, calendar.Get());

    // A Gregorian calendar is a plain calendar.
    EXPECT_NE(nullptr, ICalendar::Probe(calendar.Get()));
}

TEST(GregorianCalendarTest, TestEveryConstructor)
{
    AutoPtr<IGregorianCalendar> plain;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(IID_IGregorianCalendar,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());

    // The calendar of a stated year, month and day of the month.
    AutoPtr<IGregorianCalendar> dated;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(2026, ICalendar::FEBRUARY, 28,
            IID_IGregorianCalendar, (IInterface**)&dated));
    ASSERT_NE(nullptr, dated.Get());
    AutoPtr<ICalendar> asCalendar = ICalendar::Probe(dated);
    EXPECT_EQ(2026, Get(asCalendar, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::FEBRUARY, Get(asCalendar, ICalendar::MONTH));
    EXPECT_EQ(28, Get(asCalendar, ICalendar::DAY_OF_MONTH));

    // The same, of a stated hour and minute, and of a stated second too.
    AutoPtr<IGregorianCalendar> timed;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(2026, ICalendar::FEBRUARY, 28,
            13, 45, IID_IGregorianCalendar, (IInterface**)&timed));
    ASSERT_NE(nullptr, timed.Get());
    AutoPtr<ICalendar> timedCal = ICalendar::Probe(timed);
    EXPECT_EQ(13, Get(timedCal, ICalendar::HOUR_OF_DAY));
    EXPECT_EQ(45, Get(timedCal, ICalendar::MINUTE));

    AutoPtr<IGregorianCalendar> seconded;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(2026, ICalendar::FEBRUARY, 28,
            13, 45, 30, IID_IGregorianCalendar, (IInterface**)&seconded));
    ASSERT_NE(nullptr, seconded.Get());
    EXPECT_EQ(30, Get(ICalendar::Probe(seconded), ICalendar::SECOND));

    // The calendar of a stated zone, of a stated locale, and of both.
    AutoPtr<ITimeZone> zone;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(0, String("UTC"), IID_ITimeZone,
            (IInterface**)&zone));
    AutoPtr<IGregorianCalendar> zoned;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(zone, IID_IGregorianCalendar,
            (IInterface**)&zoned));
    ASSERT_NE(nullptr, zoned.Get());

    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, CLocale::New(String("en"), String("US"), IID_ILocale,
            (IInterface**)&locale));
    AutoPtr<IGregorianCalendar> localed;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(locale, IID_IGregorianCalendar,
            (IInterface**)&localed));
    ASSERT_NE(nullptr, localed.Get());

    AutoPtr<IGregorianCalendar> both;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(zone, locale,
            IID_IGregorianCalendar, (IInterface**)&both));
    ASSERT_NE(nullptr, both.Get());
}

TEST(GregorianCalendarTest, TestFieldsAreSetAndGot)
{
    AutoPtr<ICalendar> calendar = NewCalendar();
    ASSERT_NE(nullptr, calendar.Get());

    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JUNE, 15));
    EXPECT_EQ(2026, Get(calendar, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::JUNE, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(15, Get(calendar, ICalendar::DAY_OF_MONTH));

    EXPECT_EQ(NOERROR, calendar->Set(ICalendar::HOUR_OF_DAY, 8));
    EXPECT_EQ(NOERROR, calendar->Set(ICalendar::MINUTE, 30));
    EXPECT_EQ(8, Get(calendar, ICalendar::HOUR_OF_DAY));
    EXPECT_EQ(30, Get(calendar, ICalendar::MINUTE));

    // A calendar of a given year is a calendar of the era it is in.
    EXPECT_EQ(1, Get(calendar, ICalendar::ERA));
}

TEST(GregorianCalendarTest, TestTimeInMillisIsTheSameMoment)
{
    AutoPtr<ICalendar> one = NewCalendar();
    AutoPtr<ICalendar> two = NewCalendar();
    EXPECT_EQ(NOERROR, one->Set(2026, ICalendar::JUNE, 15));

    Long time;
    EXPECT_EQ(NOERROR, one->GetTimeInMillis(time));

    // The moment of one calendar is the moment of the other once it is put
    // to the other.
    EXPECT_EQ(NOERROR, two->SetTimeInMillis(time));
    EXPECT_EQ(2026, Get(two, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::JUNE, Get(two, ICalendar::MONTH));
    EXPECT_EQ(15, Get(two, ICalendar::DAY_OF_MONTH));

    Long timeTwo;
    EXPECT_EQ(NOERROR, two->GetTimeInMillis(timeTwo));
    EXPECT_EQ(time, timeTwo);
}

TEST(GregorianCalendarTest, TestAddCrossesTheMonths)
{
    AutoPtr<ICalendar> calendar = NewCalendar();
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JANUARY, 31));

    // A day added to the last day of a month is the first day of the next.
    EXPECT_EQ(NOERROR, calendar->Add(ICalendar::DAY_OF_MONTH, 1));
    EXPECT_EQ(ICalendar::FEBRUARY, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(1, Get(calendar, ICalendar::DAY_OF_MONTH));
    EXPECT_EQ(2026, Get(calendar, ICalendar::YEAR));

    // A month added to the last day of January is the last day of February.
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JANUARY, 31));
    EXPECT_EQ(NOERROR, calendar->Add(ICalendar::MONTH, 1));
    EXPECT_EQ(ICalendar::FEBRUARY, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(28, Get(calendar, ICalendar::DAY_OF_MONTH));

    // And a year added to a leap day is the day before the first of March.
    EXPECT_EQ(NOERROR, calendar->Set(2024, ICalendar::FEBRUARY, 29));
    EXPECT_EQ(NOERROR, calendar->Add(ICalendar::YEAR, 1));
    EXPECT_EQ(2025, Get(calendar, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::FEBRUARY, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(28, Get(calendar, ICalendar::DAY_OF_MONTH));
}

TEST(GregorianCalendarTest, TestRollStaysInTheField)
{
    AutoPtr<ICalendar> calendar = NewCalendar();
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JANUARY, 31));

    // A day rolled from the last day of a month stays in that month.
    EXPECT_EQ(NOERROR, calendar->Roll(ICalendar::DAY_OF_MONTH, 1));
    EXPECT_EQ(ICalendar::JANUARY, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(1, Get(calendar, ICalendar::DAY_OF_MONTH));
    EXPECT_EQ(2026, Get(calendar, ICalendar::YEAR));
}

TEST(GregorianCalendarTest, TestBeforeAndAfter)
{
    AutoPtr<ICalendar> early = NewCalendar();
    AutoPtr<ICalendar> late = NewCalendar();
    EXPECT_EQ(NOERROR, early->Set(2026, ICalendar::JANUARY, 1));
    EXPECT_EQ(NOERROR, late->Set(2026, ICalendar::DECEMBER, 31));

    Boolean result;
    EXPECT_EQ(NOERROR, early->Before(late, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, late->Before(early, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, late->After(early, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, early->After(early, result));
    EXPECT_FALSE(result);
}

TEST(GregorianCalendarTest, TestCloneEqualsAndCompareTo)
{
    AutoPtr<ICalendar> calendar = NewCalendar();
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JUNE, 15));

    AutoPtr<ICalendar> asCalendar;
    EXPECT_EQ(NOERROR, ICloneable::Probe(calendar)->Clone(IID_ICalendar,
            (IInterface**)&asCalendar));
    ASSERT_NE(nullptr, asCalendar.Get());
    AutoPtr<IInterface> clone = asCalendar;

    EXPECT_TRUE(Object::Equals(calendar, clone));

    Integer order;
    EXPECT_EQ(NOERROR, IComparable::Probe(calendar)->CompareTo(asCalendar, order));
    EXPECT_EQ(0, order);

    // The clone is its own calendar: the one it was made of is not changed
    // by it.
    EXPECT_EQ(NOERROR, asCalendar->Add(ICalendar::YEAR, 1));
    EXPECT_FALSE(Object::Equals(calendar, clone));
    EXPECT_EQ(NOERROR, IComparable::Probe(calendar)->CompareTo(asCalendar, order));
    EXPECT_EQ(-1, order);

    EXPECT_EQ(2026, Get(calendar, ICalendar::YEAR));
    EXPECT_EQ(2027, Get(asCalendar, ICalendar::YEAR));

    // The clone is a calendar of its own, and it answers for itself.
    EXPECT_NE(calendar.Get(), asCalendar.Get());
    EXPECT_FALSE(Object::ToString(calendar).IsEmpty());
}

TEST(GregorianCalendarTest, TestTimeZoneIsSetAndGot)
{
    AutoPtr<ICalendar> calendar = NewCalendar();

    AutoPtr<ITimeZone> zone;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(3600000, String("One"),
            IID_ITimeZone, (IInterface**)&zone));
    EXPECT_EQ(NOERROR, calendar->SetTimeZone(zone));

    AutoPtr<ITimeZone> got;
    EXPECT_EQ(NOERROR, calendar->GetTimeZone(got));
    EXPECT_EQ(zone.Get(), got.Get());
}

TEST(GregorianCalendarTest, TestActualMaximumAndMinimum)
{
    AutoPtr<ICalendar> calendar = NewCalendar();
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::FEBRUARY, 1));

    // The month of February of a year that is not a leap year is eight and
    // twenty days long.
    Integer value;
    EXPECT_EQ(NOERROR, calendar->GetActualMaximum(ICalendar::DAY_OF_MONTH,
            value));
    EXPECT_EQ(28, value);
    EXPECT_EQ(NOERROR, calendar->GetActualMinimum(ICalendar::DAY_OF_MONTH,
            value));
    EXPECT_EQ(1, value);

    // The month of February of a leap year is nine and twenty days long.
    EXPECT_EQ(NOERROR, calendar->Set(2024, ICalendar::FEBRUARY, 1));
    EXPECT_EQ(NOERROR, calendar->GetActualMaximum(ICalendar::DAY_OF_MONTH,
            value));
    EXPECT_EQ(29, value);
}

TEST(GregorianCalendarTest, TestLargeScaleDateWalking)
{
    const Integer days = 2000;
    AutoPtr<ICalendar> calendar = NewCalendar();
    EXPECT_EQ(NOERROR, calendar->Set(2020, ICalendar::JANUARY, 1));

    Long start;
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(start));

    // Every day of two thousand is met in turn, and every one of them is a
    // day later than the one before it.
    for (Integer i = 1;  i <= days;  ++i) {
        EXPECT_EQ(NOERROR, calendar->Add(ICalendar::DAY_OF_MONTH, 1));
        Long time;
        EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(time));
        EXPECT_EQ(start + i * 86400000LL, time) << "day " << i;
    }

    EXPECT_EQ(2025, Get(calendar, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::JUNE, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(23, Get(calendar, ICalendar::DAY_OF_MONTH));
}

TEST(GregorianCalendarTest, TestIsLeapYear)
{
    AutoPtr<IGregorianCalendar> calendar;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(IID_IGregorianCalendar,
            (IInterface**)&calendar));
    ASSERT_NE(nullptr, calendar.Get());

    // A year that is divided by four is a leap year, but a year of a
    // hundred is one only when it is divided by four hundred as well.
    const Integer years[] = { 1900, 1996, 2000, 2024, 2026, 2100 };
    const Boolean leap[] = { false, true, true, true, false, false };

    for (Integer i = 0;  i < 6;  i++) {
        Boolean value = !leap[i];
        EXPECT_EQ(NOERROR, calendar->IsLeapYear(years[i], value)) << years[i];
        EXPECT_EQ(leap[i], value) << years[i];
    }
}

TEST(GregorianCalendarTest, TestTheChangeFromTheJulianCalendar)
{
    AutoPtr<IGregorianCalendar> calendar;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(IID_IGregorianCalendar,
            (IInterface**)&calendar));
    ASSERT_NE(nullptr, calendar.Get());

    // The Julian calendar is left behind at the fifteenth of October of
    // 1582, which is the fourth of October of the Julian calendar: the
    // change is answered as that very moment, counted from the beginning
    // of 1970.
    AutoPtr<IDate> change;
    EXPECT_EQ(NOERROR, calendar->GetGregorianChange(change));
    ASSERT_NE(nullptr, change.Get());

    Long time;
    EXPECT_EQ(NOERROR, change->GetTime(time));
    EXPECT_EQ(-12219292800000LL, time);

    // What is given to the calendar as the change is what it answers with.
    AutoPtr<IDate> epoch;
    EXPECT_EQ(NOERROR, CDate::New(0, IID_IDate, (IInterface**)&epoch));
    EXPECT_EQ(NOERROR, calendar->SetGregorianChange(epoch));

    AutoPtr<IDate> got;
    EXPECT_EQ(NOERROR, calendar->GetGregorianChange(got));
    ASSERT_NE(nullptr, got.Get());
    EXPECT_EQ(NOERROR, got->GetTime(time));
    EXPECT_EQ(0LL, time);
}

TEST(GregorianCalendarTest, TestClearAndIsSet)
{
    AutoPtr<ICalendar> calendar = NewCalendar();
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::MARCH, 15));

    // Every field that has been given a value is one that is known to have
    // been set.
    Boolean isSet;
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::YEAR, isSet));
    EXPECT_TRUE(isSet);
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::MONTH, isSet));
    EXPECT_TRUE(isSet);
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::DAY_OF_MONTH, isSet));
    EXPECT_TRUE(isSet);

    // What one field is cleared of is that field alone.
    EXPECT_EQ(NOERROR, calendar->Clear(ICalendar::YEAR));
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::YEAR, isSet));
    EXPECT_FALSE(isSet);
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::MONTH, isSet));
    EXPECT_TRUE(isSet);

    // Clearing the whole of the calendar leaves nothing set.
    EXPECT_EQ(NOERROR, calendar->Clear());
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::MONTH, isSet));
    EXPECT_FALSE(isSet);
}

TEST(GregorianCalendarTest, TestTheBoundsOfTheFields)
{
    AutoPtr<ICalendar> calendar = NewCalendar();

    // A day of the month is one at the least, and the greatest of the
    // least of them is that one, while the least of the greatest of them
    // is eight and twenty: the length of the shortest month.
    Integer value;
    EXPECT_EQ(NOERROR, calendar->GetMinimum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(1, value);
    EXPECT_EQ(NOERROR, calendar->GetGreatestMinimum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(1, value);
    EXPECT_EQ(NOERROR, calendar->GetLeastMaximum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(28, value);
    EXPECT_EQ(NOERROR, calendar->GetMaximum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(31, value);

    // An hour of the day is nothing to three and twenty.
    EXPECT_EQ(NOERROR, calendar->GetMinimum(ICalendar::HOUR_OF_DAY, value));
    EXPECT_EQ(0, value);
    EXPECT_EQ(NOERROR, calendar->GetMaximum(ICalendar::HOUR_OF_DAY, value));
    EXPECT_EQ(23, value);

    // A field that is not one of the calendar is not answered for.
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, calendar->GetMaximum(1234, value));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, calendar->GetActualMaximum(1234, value));
}

TEST(GregorianCalendarTest, TestLenientAndStrict)
{
    AutoPtr<ICalendar> calendar = NewCalendar();

    // A calendar is lenient until it is told not to be.
    Boolean lenient;
    EXPECT_EQ(NOERROR, calendar->IsLenient(lenient));
    EXPECT_TRUE(lenient);

    EXPECT_EQ(NOERROR, calendar->SetLenient(false));
    EXPECT_EQ(NOERROR, calendar->IsLenient(lenient));
    EXPECT_FALSE(lenient);

    // A day that is not in the month is one that a strict calendar does
    // not read a moment out of.
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::FEBRUARY, 30));
    Long time;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, calendar->GetTimeInMillis(time));

    // The same day is one that a lenient calendar walks into the month
    // that follows it with.
    EXPECT_EQ(NOERROR, calendar->SetLenient(true));
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(time));
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::FEBRUARY, 30));
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(time));
    EXPECT_EQ(ICalendar::MARCH, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(2, Get(calendar, ICalendar::DAY_OF_MONTH));
}

TEST(GregorianCalendarTest, TestTheFieldsAreReadInTheTimeZone)
{
    // A zone that is one hour ahead of the one of Greenwich is one that
    // the fields are read in.
    AutoPtr<ITimeZone> zone;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(3600000, String("One"),
            IID_ITimeZone, (IInterface**)&zone));

    AutoPtr<IGregorianCalendar> calendar;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(zone, IID_IGregorianCalendar,
            (IInterface**)&calendar));
    ASSERT_NE(nullptr, calendar.Get());

    AutoPtr<ICalendar> asCalendar = ICalendar::Probe(calendar);
    ASSERT_NE(nullptr, asCalendar.Get());

    // The beginning of 1970 in Greenwich is one in the morning there.
    EXPECT_EQ(NOERROR, asCalendar->SetTimeInMillis(0));
    EXPECT_EQ(1970, Get(asCalendar, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::JANUARY, Get(asCalendar, ICalendar::MONTH));
    EXPECT_EQ(1, Get(asCalendar, ICalendar::DAY_OF_MONTH));
    EXPECT_EQ(1, Get(asCalendar, ICalendar::HOUR_OF_DAY));
    EXPECT_EQ(0, Get(asCalendar, ICalendar::MINUTE));
}

TEST(GregorianCalendarTest, TestAddAndRollOfAmountsThatGoBack)
{
    AutoPtr<ICalendar> calendar = NewCalendar();
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JANUARY, 15));

    // Adding a month that goes back is a month that the year goes back
    // with.
    EXPECT_EQ(NOERROR, calendar->Add(ICalendar::MONTH, -1));
    EXPECT_EQ(2025, Get(calendar, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::DECEMBER, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(15, Get(calendar, ICalendar::DAY_OF_MONTH));

    // Rolling a month that goes back is one that the year does not go
    // back with: it goes round inside the year alone.
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JANUARY, 15));
    EXPECT_EQ(NOERROR, calendar->Roll(ICalendar::MONTH, -1));
    EXPECT_EQ(2026, Get(calendar, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::DECEMBER, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(15, Get(calendar, ICalendar::DAY_OF_MONTH));

    // Rolling the day of the month that goes back goes round inside the
    // month alone.
    EXPECT_EQ(NOERROR, calendar->Roll(ICalendar::DAY_OF_MONTH, -14));
    EXPECT_EQ(2026, Get(calendar, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::DECEMBER, Get(calendar, ICalendar::MONTH));
    EXPECT_EQ(1, Get(calendar, ICalendar::DAY_OF_MONTH));
}

TEST(GregorianCalendarTest, TestTheWeekThatTheYearBeginsIn)
{
    AutoPtr<ICalendar> calendar = NewCalendar();

    EXPECT_EQ(NOERROR, calendar->SetFirstDayOfWeek(ICalendar::SUNDAY));
    Integer first;
    EXPECT_EQ(NOERROR, calendar->GetFirstDayOfWeek(first));
    EXPECT_EQ(ICalendar::SUNDAY, first);

    EXPECT_EQ(NOERROR, calendar->SetMinimalDaysInFirstWeek(1));
    Integer minimal;
    EXPECT_EQ(NOERROR, calendar->GetMinimalDaysInFirstWeek(minimal));
    EXPECT_EQ(1, minimal);

    // The first of January of 2026 is a Thursday, and a week of one day is
    // enough for the week it is in to be the first week of the year.
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JANUARY, 1));
    EXPECT_EQ(1, Get(calendar, ICalendar::WEEK_OF_YEAR));

    // Four days of the year are asked for instead, and the week of the
    // first of January holds three of them: it is the last week of the
    // year before it.
    EXPECT_EQ(NOERROR, calendar->SetMinimalDaysInFirstWeek(4));
    EXPECT_EQ(53, Get(calendar, ICalendar::WEEK_OF_YEAR));
}
// ---- Oracle 12: table driven for Calendar / GregorianCalendar ----
struct ZoneSpecG32 { Integer kind; Integer raw; String id; String args; };

static Long LongOf(const String& s)
{
    return (Long)strtoll(s.string(), nullptr, 10);
}

static std::vector<Integer> NumbersOf(const String& s);

static ECode BuildZone(const ZoneSpecG32* zones, Integer len, Integer i,
                       const InterfaceID& iid, IInterface** obj)
{
    if (i < 0 || i >= len) return E_ILLEGAL_ARGUMENT_EXCEPTION;
    const ZoneSpecG32& z = zones[i];
    std::vector<Integer> a = NumbersOf(z.args);
    AutoPtr<ISimpleTimeZone> stz;
    switch (z.kind) {
    case 0:
        EXPECT_EQ(NOERROR, CSimpleTimeZone::New(z.raw, z.id,
                IID_ISimpleTimeZone, (IInterface**)&stz));
        break;
    case 1:
        EXPECT_EQ(NOERROR, CSimpleTimeZone::New(z.raw, z.id, a[0], a[1], a[2],
                a[3], a[4], a[5], a[6], a[7], IID_ISimpleTimeZone,
                (IInterface**)&stz));
        break;
    case 2:
        EXPECT_EQ(NOERROR, CSimpleTimeZone::New(z.raw, z.id, a[0], a[1], a[2],
                a[3], a[4], a[5], a[6], a[7], a[8], IID_ISimpleTimeZone,
                (IInterface**)&stz));
        break;
    default:
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *obj = ITimeZone::Probe(stz.Get());
    (*obj)->AddRef();
    return NOERROR;
}


static std::vector<Integer> NumbersOf(const String& s)
{
    std::vector<Integer> out;
    if (s.GetLength() == 0) return out;
    String rest = s;
    while (rest.GetLength() > 0) {
        Integer c = rest.IndexOf(U',');
        String token = c < 0 ? rest : rest.Substring(0, c);
        out.push_back((Integer)std::atoi(token.string()));
        if (c < 0) break;
        rest = rest.Substring(c + 1, rest.GetLength());
    }
    return out;
}

static const ZoneSpecG32 GC_ZONES[] = {
    { 0, 0, String("GMT"), String("") },
    { 0, 3600000, String("One"), String("") },
    { 1, -18000000, String("EST"), String("2,2,1,7200000,10,1,1,7200000") },
    { 0, 28800000, String("East"), String("") },
    { 2, -28800000, String("West"), String("2,2,1,7200000,10,1,1,7200000,7200000") },
};

static const char* PROBE_SPECS[] = {
    "k0|z0|l0|ot:0;t:946684800000",
    "k0|z0|l0|ot:0;t:951782400000",
    "k0|z2|l0|ot:0;t:952830000000",
    "k0|z3|l2|ot:0;t:1000000000000",
    "k0|z0|l1|ot:0;sy:1582,9,4",
    "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4",
    "k1|z0|l0|ot:0;t:946684800000",
};
static const Integer PROBE_SPECS_LEN = sizeof(PROBE_SPECS)/sizeof(PROBE_SPECS[0]);

static ECode ZoneOfG32(Integer i, const InterfaceID& iid, IInterface** obj)
{
    return BuildZone(GC_ZONES, sizeof(GC_ZONES)/sizeof(GC_ZONES[0]),
                     i, IID_ITimeZone, (IInterface**)obj);
}

static ECode LocaleOfG32(Integer i, const InterfaceID& iid, IInterface** obj)
{
    AutoPtr<ILocale> loc;
    ECode ec = NOERROR;
    switch (i) {
    case 0: ec = CLocale::New(String("en"), String("US"), IID_ILocale, (IInterface**)&loc); break;
    case 1: ec = CLocale::New(String("fr"), String("FR"), IID_ILocale, (IInterface**)&loc); break;
    case 2: ec = CLocale::New(String("zh"), String("CN"), IID_ILocale, (IInterface**)&loc); break;
    case 3: ec = CLocale::New(String("ja"), String("JP"), IID_ILocale, (IInterface**)&loc); break;
    case 4: ec = CLocale::New(String("en"), String("GB"), IID_ILocale, (IInterface**)&loc); break;
    default: return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (FAILED(ec)) return ec;
    *obj = loc.Get(); loc->AddRef(); return NOERROR;
}

static String ExceptionName(ECode ec);


static AutoPtr<ICalendar> BuildCalWithZone(Integer z)
{
    AutoPtr<ICalendar> cal;
    AutoPtr<ITimeZone> zone;
    EXPECT_EQ(NOERROR, ZoneOfG32(z, IID_ITimeZone, (IInterface**)&zone));
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(ITimeZone::Probe(zone.Get()),
            IID_ICalendar, (IInterface**)&cal));
    return cal;
}

static AutoPtr<ICalendar> BuildCalWithZoneLocale(Integer z, Integer l)
{
    AutoPtr<ICalendar> cal;
    AutoPtr<ITimeZone> zone;
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, ZoneOfG32(z, IID_ITimeZone, (IInterface**)&zone));
    EXPECT_EQ(NOERROR, LocaleOfG32(l, IID_ILocale, (IInterface**)&locale));
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(ITimeZone::Probe(zone.Get()),
            ILocale::Probe(locale.Get()), IID_ICalendar, (IInterface**)&cal));
    return cal;
}

static AutoPtr<ICalendar> BuildCalYmd(Integer y, Integer m, Integer d)
{
    AutoPtr<ICalendar> cal;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(y, m, d, IID_ICalendar,
            (IInterface**)&cal));
    return cal;
}

static AutoPtr<ICalendar> BuildCalYmdHm(Integer y, Integer m, Integer d,
                                        Integer h, Integer mi)
{
    AutoPtr<ICalendar> cal;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(y, m, d, h, mi, IID_ICalendar,
            (IInterface**)&cal));
    return cal;
}

static AutoPtr<ICalendar> BuildCalYmdHms(Integer y, Integer m, Integer d,
                                         Integer h, Integer mi, Integer s)
{
    AutoPtr<ICalendar> cal;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(y, m, d, h, mi, s,
            IID_ICalendar, (IInterface**)&cal));
    return cal;
}

static AutoPtr<ICalendar> BuildCalDefaultZone()
{
    AutoPtr<ICalendar> cal;
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(IID_ICalendar,
            (IInterface**)&cal));
    return cal;
}

static AutoPtr<ICalendar> BuildCalDefaultZoneWithLocale(Integer l)
{
    AutoPtr<ICalendar> cal;
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, LocaleOfG32(l, IID_ILocale, (IInterface**)&locale));
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(ILocale::Probe(locale.Get()),
            IID_ICalendar, (IInterface**)&cal));
    return cal;
}

static void ApplyOp(ICalendar* cal, const String& op)
{
    Integer colon = op.IndexOf(U':');
    if (colon < 0) {
        if (op.Equals(String("cl0"))) {
            cal->Clear();
        }
        return;
    }
    String head = op.Substring(0, colon);
    String tail = op.Substring(colon + 1, op.GetLength());
    std::vector<Integer> n = NumbersOf(tail);
    if (head.Equals(String("t"))) {
        cal->SetTimeInMillis(LongOf(tail));
    }
    else if (head.Equals(String("d"))) {
        AutoPtr<IDate> d;
        EXPECT_EQ(NOERROR, CDate::New(LongOf(tail), IID_IDate,
                (IInterface**)&d));
        cal->SetTime(IDate::Probe(d.Get()));
    }
    else if (head.Equals(String("s"))) {
        cal->Set(n[0], n[1]);
    }
    else if (head.Equals(String("sy"))) {
        if (n.size() == 3) {
            cal->Set(n[0], n[1], n[2]);
        }
        else if (n.size() == 5) {
            cal->Set(n[0], n[1], n[2], n[3], n[4]);
        }
        else {
            cal->Set(n[0], n[1], n[2], n[3], n[4], n[5]);
        }
    }
    else if (head.Equals(String("add"))) {
        cal->Add(n[0], n[1]);
    }
    else if (head.Equals(String("roll"))) {
        cal->Roll(n[0], n[1]);
    }
    else if (head.Equals(String("rollb"))) {
        cal->Roll(n[0], n[1] != 0);
    }
    else if (head.Equals(String("cl"))) {
        cal->Clear(n[0]);
    }
    else if (head.Equals(String("fdw"))) {
        cal->SetFirstDayOfWeek(n[0]);
    }
    else if (head.Equals(String("mdfw"))) {
        cal->SetMinimalDaysInFirstWeek(n[0]);
    }
    else if (head.Equals(String("len"))) {
        cal->SetLenient(n[0] != 0);
    }
    else if (head.Equals(String("gc"))) {
        AutoPtr<IDate> d;
        EXPECT_EQ(NOERROR, CDate::New(LongOf(tail), IID_IDate,
                (IInterface**)&d));
        IGregorianCalendar::Probe(cal)->SetGregorianChange(IDate::Probe(d.Get()));
    }
    else if (head.Equals(String("tz"))) {
        AutoPtr<ITimeZone> z;
        EXPECT_EQ(NOERROR, ZoneOfG32(n[0], IID_ITimeZone, (IInterface**)&z));
        cal->SetTimeZone(ITimeZone::Probe(z.Get()));
    }
}

/** Builds the calendar a spec stands for, and says to it what the spec says. */
static AutoPtr<ICalendar> BuildFromSpec(const String& spec)
{
    Integer p1 = spec.IndexOf(U'|');
    Integer p2 = spec.IndexOf(U'|', p1 + 1);
    Integer p3 = spec.IndexOf(U'|', p2 + 1);
    String sk = spec.Substring(1, p1);
    String sz = spec.Substring(p1 + 2, p2);
    String sl = spec.Substring(p2 + 2, p3);
    Integer kind = std::atoi(sk.string());
    Integer zid  = std::atoi(sz.string());
    Integer lid  = std::atoi(sl.string());
    String rest = spec.Substring(p3 + 1, spec.GetLength());
    AutoPtr<ICalendar> cal;
    if (kind == 0) cal = BuildCalWithZone(zid);
    else if (kind == 1) cal = BuildCalWithZoneLocale(zid, lid);
    else if (kind == 2) {
        String sy = rest.Substring(1, rest.IndexOf(U'|'));
        std::vector<Integer> yn = NumbersOf(sy);
        cal = BuildCalYmd(yn[0], yn[1], yn[2]);
    }
    else if (kind == 3) {
        String sy = rest.Substring(1, rest.IndexOf(U'|'));
        std::vector<Integer> yn = NumbersOf(sy);
        cal = BuildCalYmdHm(yn[0], yn[1], yn[2], yn[3], yn[4]);
    }
    else if (kind == 4) {
        String sy = rest.Substring(1, rest.IndexOf(U'|'));
        std::vector<Integer> yn = NumbersOf(sy);
        cal = BuildCalYmdHms(yn[0], yn[1], yn[2], yn[3], yn[4], yn[5]);
    }
    else if (kind == 5) cal = BuildCalDefaultZone();
    else if (kind == 6) cal = BuildCalDefaultZoneWithLocale(lid);
    if (cal.Get() == nullptr) {
        fprintf(stderr, "could not build: %s\n", spec.string());
        return cal;
    }
    String tail = rest;
    if (tail.IndexOf(U'|') >= 0)
        tail = tail.Substring(tail.IndexOf(U'|') + 1, tail.GetLength());
    if (tail.IndexOf(U'o') == 0)
        tail = tail.Substring(1, tail.GetLength());
    while (tail.GetLength() > 0) {
        Integer sc = tail.IndexOf(U';');
        String op = sc < 0 ? tail : tail.Substring(0, sc);
        ApplyOp(cal.Get(), op);
        if (sc < 0) break;
        tail = tail.Substring(sc + 1, tail.GetLength());
    }
    return cal;
}

static AutoPtr<ICalendar> CalendarAtSameZoneAs(ICalendar* cal, Long millis)
{
    AutoPtr<ICalendar> other;
    AutoPtr<ITimeZone> z;
    cal->GetTimeZone(z);
    AutoPtr<ICloneable> c = ICloneable::Probe(z.Get());
    if (c != nullptr) {
        AutoPtr<IInterface> c2;
        EXPECT_EQ(NOERROR, c->Clone(IID_ITimeZone, (IInterface**)&c2));
        z = ITimeZone::Probe(c2.Get());
    }
    EXPECT_EQ(NOERROR, CGregorianCalendar::New(ITimeZone::Probe(z.Get()),
            IID_ICalendar, (IInterface**)&other));
    other->SetTimeInMillis(millis);
    return other;
}

static Boolean Ask(ICalendar* cal, const String& question, String& out)
{
    Integer colon = question.IndexOf(U':');
    String head = colon < 0 ? question : question.Substring(0, colon);
    String tail = colon < 0 ? String() : question.Substring(colon + 1,
            question.GetLength());
    std::vector<Integer> n = NumbersOf(tail);
    if (head.Equals(String("g"))) {
        Integer v = -1; ECode ec = cal->Get(n[0], v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("millis"))) {
        Long m = 0; ECode ec = cal->GetTimeInMillis(m);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(m).c_str()); return true;
    }
    if (head.Equals(String("am"))) {
        Integer v = -1; ECode ec = cal->GetActualMaximum(n[0], v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("im"))) {
        Integer v = -1; ECode ec = cal->GetActualMinimum(n[0], v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("gm"))) {
        Integer v = -1; ECode ec = cal->GetGreatestMinimum(n[0], v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("lm"))) {
        Integer v = -1; ECode ec = cal->GetLeastMaximum(n[0], v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("mx"))) {
        Integer v = -1; ECode ec = cal->GetMaximum(n[0], v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("mn"))) {
        Integer v = -1; ECode ec = cal->GetMinimum(n[0], v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("isset"))) {
        Boolean b = false; ECode ec = cal->IsSet(n[0], b);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(b ? "true" : "false"); return true;
    }
    if (head.Equals(String("leap"))) {
        Boolean b = false;
        ECode ec = IGregorianCalendar::Probe(cal)->IsLeapYear(n[0], b);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(b ? "true" : "false"); return true;
    }
    if (head.Equals(String("gc"))) {
        AutoPtr<IDate> d;
        ECode ec = IGregorianCalendar::Probe(cal)->GetGregorianChange(d);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        Long m = 0; IDate::Probe(d.Get())->GetTime(m);
        out = String(std::to_string(m).c_str()); return true;
    }
    if (head.Equals(String("fdw"))) {
        Integer v = -1; ECode ec = cal->GetFirstDayOfWeek(v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("mdfw"))) {
        Integer v = -1; ECode ec = cal->GetMinimalDaysInFirstWeek(v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("type"))) {
        String t; ECode ec = cal->GetCalendarType(t);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = t; return true;
    }
    if (head.Equals(String("lenient"))) {
        Boolean b = false; ECode ec = cal->IsLenient(b);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(b ? "true" : "false"); return true;
    }
    if (head.Equals(String("wk"))) {
        Integer v = -1; ECode ec = cal->GetWeekYear(v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("wks"))) {
        Integer v = -1; ECode ec = cal->GetWeeksInWeekYear(v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("before")) || head.Equals(String("after"))) {
        Long when = LongOf(tail);
        AutoPtr<ICalendar> other = CalendarAtSameZoneAs(cal, when);
        Boolean b = false;
        ECode ec = head.Equals(String("before")) ?
                cal->Before(ICalendar::Probe(other.Get()), b) :
                cal->After(ICalendar::Probe(other.Get()), b);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(b ? "true" : "false"); return true;
    }
    if (head.Equals(String("eq")) || head.Equals(String("cmp"))) {
        Integer j = n[0];
        if (j < 0 || j >= PROBE_SPECS_LEN) { out = String("?"); return true; }
        AutoPtr<ICalendar> other = BuildFromSpec(String(PROBE_SPECS[j]));
        if (head.Equals(String("eq"))) {
            Boolean b = false;
            ECode ec = IObject::Probe(cal)->Equals(other, b);
            if (FAILED(ec)) { out = ExceptionName(ec); return false; }
            out = String(b ? "true" : "false"); return true;
        }
        Integer v = 0;
        ECode ec = IComparable::Probe(cal)->CompareTo(other, v);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("clonemillis"))) {
        AutoPtr<IInterface> c2;
        EXPECT_EQ(NOERROR, ICloneable::Probe(cal)->
                Clone(IID_ICalendar, (IInterface**)&c2));
        AutoPtr<ICalendar> cp = ICalendar::Probe(c2.Get());
        Long m = 0; cp->GetTimeInMillis(m);
        out = String(std::to_string(m).c_str()); return true;
    }
    if (head.Equals(String("cloneg"))) {
        AutoPtr<IInterface> c2;
        EXPECT_EQ(NOERROR, ICloneable::Probe(cal)->
                Clone(IID_ICalendar, (IInterface**)&c2));
        AutoPtr<ICalendar> cp = ICalendar::Probe(c2.Get());
        Integer v = -1; cp->Get(n[0], v);
        out = String(std::to_string(v).c_str()); return true;
    }
    if (head.Equals(String("cloneeq"))) {
        AutoPtr<IInterface> c2;
        EXPECT_EQ(NOERROR, ICloneable::Probe(cal)->
                Clone(IID_ICalendar, (IInterface**)&c2));
        AutoPtr<ICalendar> cp = ICalendar::Probe(c2.Get());
        Boolean b = false; ECode ec = IObject::Probe(cp.Get())->Equals(cal, b);
        if (FAILED(ec)) { out = ExceptionName(ec); return false; }
        out = String(b ? "true" : "false"); return true;
    }
    out = String("?");
    return true;
}

static String ExceptionName(ECode ec)
{
    if (ec == E_ILLEGAL_ARGUMENT_EXCEPTION)
        return String("IllegalArgumentException");
    if (ec == E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION)
        return String("ArrayIndexOutOfBoundsException");
    if (ec == como::core::E_NULL_POINTER_EXCEPTION)
        return String("NullPointerException");
    if (ec == E_ILLEGAL_ARGUMENT_EXCEPTION)
        return String("IllegalArgumentException");
    return String("?");
}


static const struct { const char* spec; const char* ask; const char* answer; } GC_ROWS[] = {
    { "k0|z0|l0|ot:0;t:946684800000", "g:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:4", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:15", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "millis", "946684800000" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:1", "292278994" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:3", "53" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:3", "50" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:3", "53" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:4", "6" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:4", "3" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:4", "6" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:5", "31" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:5", "28" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:5", "31" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:6", "366" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:6", "355" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:6", "366" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:8", "5" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:8", "3" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:8", "6" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000", "am:16", "7200000" },
    { "k0|z0|l0|ot:0;t:946684800000", "im:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "gm:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "lm:16", "1200000" },
    { "k0|z0|l0|ot:0;t:946684800000", "mx:16", "7200000" },
    { "k0|z0|l0|ot:0;t:946684800000", "mn:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "wk", "2000" },
    { "k0|z0|l0|ot:0;t:946684800000", "wks", "53" },
    { "k0|z0|l0|ot:0;t:946684800000", "type", "gregory" },
    { "k0|z0|l0|ot:0;t:946684800000", "lenient", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "fdw", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "mdfw", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "gc", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:3", "10" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:4", "5" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:7", "3" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:8", "5" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:15", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "g:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:1", "292278994" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:3", "53" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:3", "50" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:3", "53" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:4", "5" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:4", "3" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:4", "6" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:6", "366" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:6", "355" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:6", "366" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:8", "5" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:8", "3" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:8", "6" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000", "am:16", "7200000" },
    { "k0|z0|l0|ot:0;t:951782400000", "im:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "gm:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "lm:16", "1200000" },
    { "k0|z0|l0|ot:0;t:951782400000", "mx:16", "7200000" },
    { "k0|z0|l0|ot:0;t:951782400000", "mn:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "wk", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000", "wks", "53" },
    { "k0|z0|l0|ot:0;t:951782400000", "type", "gregory" },
    { "k0|z0|l0|ot:0;t:951782400000", "lenient", "true" },
    { "k0|z0|l0|ot:0;t:951782400000", "fdw", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "mdfw", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "gc", "-12219292800000" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:0", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:1", "2000" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:2", "2" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:3", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:4", "2" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:5", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:6", "71" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:7", "7" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:8", "2" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:9", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:10", "10" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:11", "22" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:12", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:13", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:14", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:15", "-18000000" },
    { "k0|z2|l0|ot:0;t:952830000000", "g:16", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "millis", "952830000000" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:0", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:0", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:0", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:0", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:0", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:0", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:1", "292278994" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:1", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:1", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:1", "292269054" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:1", "292278994" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:1", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:2", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:2", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:2", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:2", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:2", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:2", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:3", "53" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:3", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:3", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:3", "50" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:3", "53" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:3", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:4", "5" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:4", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:4", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:4", "3" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:4", "6" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:4", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:5", "31" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:5", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:5", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:5", "28" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:5", "31" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:5", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:6", "366" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:6", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:6", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:6", "355" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:6", "366" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:6", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:7", "7" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:7", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:7", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:7", "7" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:7", "7" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:7", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:8", "4" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:8", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:8", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:8", "3" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:8", "6" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:8", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:9", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:9", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:9", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:9", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:9", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:9", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:10", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:10", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:10", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:10", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:10", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:10", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:11", "23" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:11", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:11", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:11", "23" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:11", "23" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:11", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:12", "59" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:12", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:12", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:12", "59" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:12", "59" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:12", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:13", "59" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:13", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:13", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:13", "59" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:13", "59" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:13", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:14", "999" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:14", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:14", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:14", "999" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:14", "999" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:14", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:15", "50400000" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:15", "-46800000" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:15", "-46800000" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:15", "50400000" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:15", "50400000" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:15", "-46800000" },
    { "k0|z2|l0|ot:0;t:952830000000", "am:16", "7200000" },
    { "k0|z2|l0|ot:0;t:952830000000", "im:16", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "gm:16", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "lm:16", "1200000" },
    { "k0|z2|l0|ot:0;t:952830000000", "mx:16", "7200000" },
    { "k0|z2|l0|ot:0;t:952830000000", "mn:16", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "wk", "2000" },
    { "k0|z2|l0|ot:0;t:952830000000", "wks", "53" },
    { "k0|z2|l0|ot:0;t:952830000000", "type", "gregory" },
    { "k0|z2|l0|ot:0;t:952830000000", "lenient", "true" },
    { "k0|z2|l0|ot:0;t:952830000000", "fdw", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "mdfw", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "gc", "-12219292800000" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:0", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:1", "2000" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:2", "10" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:3", "45" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:4", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:5", "4" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:6", "309" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:7", "7" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:8", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:9", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:10", "11" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:11", "23" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:12", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:13", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:14", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:15", "-18000000" },
    { "k1|z2|l0|ot:0;t:973393200000", "g:16", "3600000" },
    { "k1|z2|l0|ot:0;t:973393200000", "millis", "973393200000" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:0", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:0", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:0", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:0", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:0", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:0", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:1", "292278993" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:1", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:1", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:1", "292269054" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:1", "292278994" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:1", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:2", "11" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:2", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:2", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:2", "11" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:2", "11" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:2", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:3", "53" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:3", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:3", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:3", "50" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:3", "53" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:3", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:4", "5" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:4", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:4", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:4", "3" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:4", "6" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:4", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:5", "30" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:5", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:5", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:5", "28" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:5", "31" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:5", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:6", "366" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:6", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:6", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:6", "355" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:6", "366" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:6", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:7", "7" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:7", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:7", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:7", "7" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:7", "7" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:7", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:8", "4" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:8", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:8", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:8", "3" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:8", "6" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:8", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:9", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:9", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:9", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:9", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:9", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:9", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:10", "11" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:10", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:10", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:10", "11" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:10", "11" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:10", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:11", "23" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:11", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:11", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:11", "23" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:11", "23" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:11", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:12", "59" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:12", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:12", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:12", "59" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:12", "59" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:12", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:13", "59" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:13", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:13", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:13", "59" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:13", "59" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:13", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:14", "999" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:14", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:14", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:14", "999" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:14", "999" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:14", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:15", "50400000" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:15", "-46800000" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:15", "-46800000" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:15", "50400000" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:15", "50400000" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:15", "-46800000" },
    { "k1|z2|l0|ot:0;t:973393200000", "am:16", "7200000" },
    { "k1|z2|l0|ot:0;t:973393200000", "im:16", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "gm:16", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "lm:16", "1200000" },
    { "k1|z2|l0|ot:0;t:973393200000", "mx:16", "7200000" },
    { "k1|z2|l0|ot:0;t:973393200000", "mn:16", "0" },
    { "k1|z2|l0|ot:0;t:973393200000", "wk", "2000" },
    { "k1|z2|l0|ot:0;t:973393200000", "wks", "53" },
    { "k1|z2|l0|ot:0;t:973393200000", "type", "gregory" },
    { "k1|z2|l0|ot:0;t:973393200000", "lenient", "true" },
    { "k1|z2|l0|ot:0;t:973393200000", "fdw", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "mdfw", "1" },
    { "k1|z2|l0|ot:0;t:973393200000", "gc", "-12219292800000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:0", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:1", "2001" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:2", "8" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:3", "37" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:4", "3" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:5", "9" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:6", "252" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:7", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:8", "2" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:9", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:10", "9" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:11", "9" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:12", "46" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:13", "40" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:14", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:15", "28800000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "g:16", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "millis", "1000000000000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:0", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:0", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:0", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:0", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:0", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:0", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:1", "292278993" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:1", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:1", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:1", "292269054" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:1", "292278994" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:1", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:2", "11" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:2", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:2", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:2", "11" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:2", "11" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:2", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:3", "52" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:3", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:3", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:3", "50" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:3", "53" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:3", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:4", "6" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:4", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:4", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:4", "3" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:4", "6" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:4", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:5", "30" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:5", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:5", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:5", "28" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:5", "31" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:5", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:6", "365" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:6", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:6", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:6", "355" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:6", "366" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:6", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:7", "7" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:7", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:7", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:7", "7" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:7", "7" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:7", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:8", "5" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:8", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:8", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:8", "3" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:8", "6" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:8", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:9", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:9", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:9", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:9", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:9", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:9", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:10", "11" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:10", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:10", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:10", "11" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:10", "11" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:10", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:11", "23" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:11", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:11", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:11", "23" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:11", "23" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:11", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:12", "59" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:12", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:12", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:12", "59" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:12", "59" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:12", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:13", "59" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:13", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:13", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:13", "59" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:13", "59" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:13", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:14", "999" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:14", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:14", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:14", "999" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:14", "999" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:14", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:15", "50400000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:15", "-46800000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:15", "-46800000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:15", "50400000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:15", "50400000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:15", "-46800000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "am:16", "7200000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "im:16", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gm:16", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lm:16", "1200000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mx:16", "7200000" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mn:16", "0" },
    { "k1|z3|l2|ot:0;t:1000000000000", "wk", "2001" },
    { "k1|z3|l2|ot:0;t:1000000000000", "wks", "52" },
    { "k1|z3|l2|ot:0;t:1000000000000", "type", "gregory" },
    { "k1|z3|l2|ot:0;t:1000000000000", "lenient", "true" },
    { "k1|z3|l2|ot:0;t:1000000000000", "fdw", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "mdfw", "1" },
    { "k1|z3|l2|ot:0;t:1000000000000", "gc", "-12219292800000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:0", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:1", "2004" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:2", "10" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:3", "46" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:4", "2" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:5", "9" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:6", "314" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:7", "3" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:8", "2" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:9", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:10", "3" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:11", "3" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:12", "33" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:13", "20" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:14", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:15", "-28800000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "g:16", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "millis", "1100000000000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:0", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:0", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:0", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:0", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:0", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:0", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:1", "292278993" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:1", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:1", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:1", "292269054" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:1", "292278994" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:1", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:2", "11" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:2", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:2", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:2", "11" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:2", "11" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:2", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:3", "53" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:3", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:3", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:3", "51" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:3", "53" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:3", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:4", "5" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:4", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:4", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:4", "3" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:4", "6" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:4", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:5", "30" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:5", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:5", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:5", "28" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:5", "31" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:5", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:6", "366" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:6", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:6", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:6", "355" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:6", "366" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:6", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:7", "7" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:7", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:7", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:7", "7" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:7", "7" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:7", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:8", "5" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:8", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:8", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:8", "3" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:8", "6" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:8", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:9", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:9", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:9", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:9", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:9", "1" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:9", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:10", "11" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:10", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:10", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:10", "11" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:10", "11" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:10", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:11", "23" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:11", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:11", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:11", "23" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:11", "23" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:11", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:12", "59" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:12", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:12", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:12", "59" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:12", "59" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:12", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:13", "59" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:13", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:13", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:13", "59" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:13", "59" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:13", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:14", "999" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:14", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:14", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:14", "999" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:14", "999" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:14", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:15", "50400000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:15", "-46800000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:15", "-46800000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:15", "50400000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:15", "50400000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:15", "-46800000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "am:16", "7200000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "im:16", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gm:16", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lm:16", "1200000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mx:16", "7200000" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mn:16", "0" },
    { "k1|z4|l1|ot:0;t:1100000000000", "wk", "2004" },
    { "k1|z4|l1|ot:0;t:1100000000000", "wks", "53" },
    { "k1|z4|l1|ot:0;t:1100000000000", "type", "gregory" },
    { "k1|z4|l1|ot:0;t:1100000000000", "lenient", "true" },
    { "k1|z4|l1|ot:0;t:1100000000000", "fdw", "2" },
    { "k1|z4|l1|ot:0;t:1100000000000", "mdfw", "4" },
    { "k1|z4|l1|ot:0;t:1100000000000", "gc", "-12219292800000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:1", "1582" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:2", "9" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:3", "40" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:4", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:5", "4" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:6", "277" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:7", "5" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:15", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "g:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:0", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:0", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:0", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:1", "292278993" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:1", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:1", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:1", "292269054" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:1", "292278994" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:1", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:2", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:2", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:2", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:2", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:2", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:2", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:3", "50" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:3", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:3", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:3", "50" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:3", "53" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:3", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:4", "3" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:4", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:4", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:4", "3" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:4", "6" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:4", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:5", "31" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:5", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:5", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:5", "28" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:5", "31" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:5", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:6", "355" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:6", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:6", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:6", "355" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:6", "366" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:6", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:7", "7" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:7", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:7", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:7", "7" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:7", "7" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:7", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:8", "3" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:8", "3" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:8", "6" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:9", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:9", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:9", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:10", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:10", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:10", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:11", "23" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:11", "23" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:11", "23" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:12", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:12", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:12", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:13", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:13", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:13", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:14", "999" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:14", "999" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:14", "999" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "am:16", "7200000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "im:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gm:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lm:16", "1200000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mx:16", "7200000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mn:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "wk", "1582" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "wks", "50" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "type", "gregory" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "lenient", "true" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "fdw", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "mdfw", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "gc", "-12219292800000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:1", "1582" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:2", "9" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:3", "40" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:4", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:5", "15" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:6", "278" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:7", "6" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:15", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "g:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:0", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:0", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:0", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:1", "292278993" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:1", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:1", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:1", "292269054" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:1", "292278994" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:1", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:2", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:2", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:2", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:2", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:2", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:2", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:3", "50" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:3", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:3", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:3", "50" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:3", "53" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:3", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:4", "3" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:4", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:4", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:4", "3" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:4", "6" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:4", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:5", "31" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:5", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:5", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:5", "28" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:5", "31" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:5", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:6", "355" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:6", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:6", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:6", "355" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:6", "366" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:6", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:7", "7" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:7", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:7", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:7", "7" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:7", "7" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:7", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:8", "3" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:8", "3" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:8", "6" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:9", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:9", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:9", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:10", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:10", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:10", "11" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:11", "23" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:11", "23" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:11", "23" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:12", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:12", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:12", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:13", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:13", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:13", "59" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:14", "999" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:14", "999" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:14", "999" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "am:16", "7200000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "im:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gm:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lm:16", "1200000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mx:16", "7200000" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mn:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "wk", "1582" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "wks", "50" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "type", "gregory" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "lenient", "true" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "fdw", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "mdfw", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,15", "gc", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:3", "52" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:15", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "g:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "millis", "946684800000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:1", "292278994" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:3", "52" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:3", "51" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:3", "53" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:4", "5" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:4", "3" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:4", "6" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:5", "31" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:5", "28" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:5", "31" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:6", "366" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:6", "355" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:6", "366" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:8", "5" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:8", "3" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:8", "6" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "am:16", "7200000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "im:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gm:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lm:16", "1200000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mx:16", "7200000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mn:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "wk", "1999" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "wks", "52" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "type", "gregory" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "lenient", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "fdw", "2" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "mdfw", "4" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "gc", "-12219292800000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:0", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:1", "2001" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:2", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:3", "5" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:4", "5" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:5", "31" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:6", "31" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:7", "4" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:8", "5" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:9", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:10", "11" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:11", "23" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:12", "59" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:13", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:14", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:15", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "g:16", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "millis", "980985540000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:0", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:0", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:0", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:0", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:0", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:0", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:1", "292278994" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:1", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:1", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:1", "292269054" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:1", "292278994" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:1", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:2", "11" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:2", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:2", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:2", "11" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:2", "11" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:2", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:3", "52" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:3", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:3", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:3", "50" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:3", "53" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:3", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:4", "5" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:4", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:4", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:4", "3" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:4", "6" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:4", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:5", "31" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:5", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:5", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:5", "28" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:5", "31" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:5", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:6", "365" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:6", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:6", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:6", "355" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:6", "366" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:6", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:7", "7" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:7", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:7", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:7", "7" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:7", "7" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:7", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:8", "5" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:8", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:8", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:8", "3" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:8", "6" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:8", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:9", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:9", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:9", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:9", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:9", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:9", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:10", "11" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:10", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:10", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:10", "11" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:10", "11" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:10", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:11", "23" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:11", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:11", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:11", "23" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:11", "23" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:11", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:12", "59" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:12", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:12", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:12", "59" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:12", "59" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:12", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:13", "59" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:13", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:13", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:13", "59" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:13", "59" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:13", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:14", "999" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:14", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:14", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:14", "999" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:14", "999" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:14", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:15", "50400000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:15", "-46800000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "am:16", "7200000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "im:16", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gm:16", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lm:16", "1200000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mx:16", "7200000" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mn:16", "0" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "wk", "2001" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "wks", "52" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "type", "gregory" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "lenient", "true" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "fdw", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "mdfw", "1" },
    { "k0|z0|l1|ot:0;sy:2000,11,31,23,59;add:2,1", "gc", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:4", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:15", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "g:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "millis", "946684800000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:0", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:1", "292278994" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:1", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:2", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:3", "53" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:3", "50" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:3", "53" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:4", "6" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:4", "4" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:4", "6" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:5", "31" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:5", "21" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:5", "31" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:6", "366" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:6", "355" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:6", "366" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:7", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:8", "5" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:8", "3" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:8", "6" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:9", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:10", "11" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:11", "23" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:12", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:13", "59" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:14", "999" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:15", "50400000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "am:16", "7200000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "im:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gm:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lm:16", "1200000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mx:16", "7200000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mn:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "wk", "2000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "wks", "53" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "type", "gregory" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "lenient", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "fdw", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "mdfw", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gc", "-11676096000000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:0", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:1", "1582" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:2", "9" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:3", "40" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:4", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:5", "4" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:6", "277" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:7", "5" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:9", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:10", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:12", "59" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:13", "59" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:14", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:15", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "g:16", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:0", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:0", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:0", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:0", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:0", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:0", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:1", "292278993" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:1", "292278994" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:3", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:3", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:3", "53" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:4", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:4", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:4", "6" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:5", "31" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:5", "31" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:6", "355" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:6", "366" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:8", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:8", "6" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:9", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:9", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:9", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:9", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:9", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:9", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:10", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:10", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:10", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:10", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:10", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:10", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:11", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:11", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:12", "59" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:12", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:12", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:12", "59" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:12", "59" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:12", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:13", "59" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:13", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:13", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:13", "59" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:13", "59" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:13", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:14", "999" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:14", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:14", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:14", "999" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:14", "999" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:14", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:15", "50400000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:15", "-46800000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:15", "-46800000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:15", "50400000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:15", "50400000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:15", "-46800000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "am:16", "7200000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "im:16", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gm:16", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lm:16", "1200000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mx:16", "7200000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mn:16", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "wk", "1582" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "wks", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "type", "gregory" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "lenient", "true" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "fdw", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "mdfw", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4,23,59,59", "gc", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:3", "10" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:4", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:7", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:8", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:10", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:11", "19" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:15", "-18000000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "g:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:1", "292278994" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:3", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:3", "50" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:3", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:4", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:4", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:4", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:6", "366" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:6", "355" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:6", "366" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:8", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:8", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:8", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "am:16", "7200000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "im:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gm:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lm:16", "1200000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mx:16", "7200000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mn:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "wk", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "wks", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "type", "gregory" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "lenient", "true" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "fdw", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "mdfw", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;tz:2", "gc", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:1", "1600" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:4", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:15", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "g:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "millis", "-11676096000000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:1", "292278994" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:3", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:3", "50" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:3", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:4", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:4", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:4", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:6", "366" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:6", "355" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:6", "366" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:8", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:8", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:8", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "am:16", "7200000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "im:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gm:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lm:16", "1200000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mx:16", "7200000" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mn:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "wk", "1600" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "wks", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "type", "gregory" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "lenient", "true" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "fdw", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "mdfw", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;cl0;sy:1600,0,1", "gc", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:3", "10" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:4", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:7", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:15", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "g:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "millis", "920246400000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:1", "292278994" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:1", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:3", "52" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:3", "50" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:3", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:3", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:4", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:4", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:4", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:4", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:6", "365" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:6", "355" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:6", "366" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:6", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:7", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:7", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:8", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:8", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:8", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:15", "50400000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:15", "-46800000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "am:16", "7200000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "im:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gm:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lm:16", "1200000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mx:16", "7200000" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mn:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "wk", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "wks", "52" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "type", "gregory" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "lenient", "true" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "fdw", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "mdfw", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;s:1,1999;s:2,1", "gc", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-1", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,1", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,5", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-13", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-13", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,13", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-60", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-60", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-60", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:0,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-1", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,1", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,5", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,5", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,5", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-13", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-13", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,13", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,13", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:0,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:0,0", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:0,0", "g:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:0,1", "millis", "-125245872000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:0,1", "g:0", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-1", "millis", "920160000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-1", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,1", "millis", "983318400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,1", "g:1", "2001" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,5", "millis", "1109548800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,5", "g:1", "2005" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,5", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,5", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-13", "millis", "541468800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-13", "g:1", "1987" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-13", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,13", "millis", "1362009600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,13", "g:1", "2013" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,13", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-60", "millis", "-941673600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-60", "g:1", "1940" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,60", "millis", "2845238400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,60", "g:1", "2060" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:1,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-1", "millis", "920246400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-1", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,1", "millis", "983404800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,1", "g:1", "2001" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,5", "millis", "1109635200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,5", "g:1", "2005" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,5", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,5", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-13", "millis", "541555200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-13", "g:1", "1987" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-13", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,13", "millis", "1362096000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,13", "g:1", "2013" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,13", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-60", "millis", "-941673600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-60", "g:1", "1940" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,60", "millis", "2845238400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,60", "g:1", "2060" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:1,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:1,0", "millis", "920246400000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:1,0", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:1,1", "millis", "983404800000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:1,1", "g:1", "2001" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-1", "millis", "949104000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-1", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-1", "g:6", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,1", "millis", "954288000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,1", "g:6", "89" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,5", "millis", "964828800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,5", "g:2", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,5", "g:6", "211" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-13", "millis", "917568000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-13", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-13", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-13", "g:6", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,13", "millis", "985824000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,13", "g:1", "2001" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,13", "g:6", "88" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-60", "millis", "793929600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-60", "g:1", "1995" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-60", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-60", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,60", "millis", "1109548800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,60", "g:1", "2005" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,60", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,60", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:2,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-1", "millis", "949104000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-1", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-1", "g:6", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,1", "millis", "954288000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,1", "g:6", "89" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,5", "millis", "964828800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,5", "g:2", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,5", "g:6", "211" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-13", "millis", "949104000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-13", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-13", "g:6", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,13", "millis", "954288000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,13", "g:6", "89" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:2,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:2,0", "millis", "949104000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:2,0", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:2,1", "millis", "954288000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:2,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-1", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-1", "g:6", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,1", "millis", "952387200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,1", "g:5", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,1", "g:6", "67" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,5", "millis", "954806400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,5", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,5", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,5", "g:6", "95" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-13", "millis", "943920000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-13", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-13", "g:2", "10" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-13", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-13", "g:6", "334" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,13", "millis", "959644800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,13", "g:2", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,13", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,13", "g:6", "151" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-60", "millis", "915494400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-60", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-60", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-60", "g:5", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-60", "g:6", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,60", "millis", "988070400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,60", "g:1", "2001" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,60", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,60", "g:5", "24" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,60", "g:6", "114" },
    { "k0|z0|l0|ot:0;t:951782400000;add:3,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-1", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-1", "g:6", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,1", "millis", "952387200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,1", "g:5", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,1", "g:6", "67" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,5", "millis", "954806400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,5", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,5", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,5", "g:6", "95" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-13", "millis", "975369600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-13", "g:2", "10" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-13", "g:6", "333" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,13", "millis", "959644800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,13", "g:2", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,13", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,13", "g:6", "151" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-60", "millis", "946944000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-60", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-60", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-60", "g:6", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,60", "millis", "956620800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,60", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,60", "g:5", "25" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,60", "g:6", "116" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:3,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:3,0", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:3,0", "g:3", "9" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:3,1", "millis", "952387200000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:3,1", "g:3", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-1", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-1", "g:6", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,1", "millis", "952387200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,1", "g:5", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,1", "g:6", "67" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,5", "millis", "954806400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,5", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,5", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,5", "g:6", "95" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-13", "millis", "943920000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-13", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-13", "g:2", "10" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-13", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-13", "g:6", "334" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,13", "millis", "959644800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,13", "g:2", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,13", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,13", "g:6", "151" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-60", "millis", "915494400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-60", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-60", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-60", "g:5", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-60", "g:6", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,60", "millis", "988070400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,60", "g:1", "2001" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,60", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,60", "g:5", "24" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,60", "g:6", "114" },
    { "k0|z0|l0|ot:0;t:951782400000;add:4,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-1", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-1", "g:6", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,1", "millis", "949363200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,1", "g:6", "32" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,5", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-13", "millis", "949968000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-13", "g:5", "8" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-13", "g:6", "39" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,13", "millis", "950572800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,13", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,13", "g:6", "46" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:4,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:4,0", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:4,0", "g:4", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:4,1", "millis", "949363200000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:4,1", "g:4", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-1", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,1", "millis", "951868800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,1", "g:6", "61" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,5", "millis", "952214400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,5", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,5", "g:5", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,5", "g:6", "65" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-13", "millis", "950659200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-13", "g:5", "16" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-13", "g:6", "47" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,13", "millis", "952905600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,13", "g:5", "13" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,13", "g:6", "73" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-60", "millis", "946598400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-60", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-60", "g:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-60", "g:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-60", "g:6", "365" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,60", "millis", "956966400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,60", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,60", "g:6", "120" },
    { "k0|z0|l0|ot:0;t:951782400000;add:5,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-1", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,1", "millis", "949363200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,1", "g:6", "32" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,5", "millis", "949708800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,5", "g:5", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,5", "g:6", "36" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-13", "millis", "950659200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-13", "g:5", "16" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-13", "g:6", "47" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,13", "millis", "950400000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,13", "g:5", "13" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,13", "g:6", "44" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-60", "millis", "951609600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-60", "g:5", "27" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-60", "g:6", "58" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,60", "millis", "949449600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,60", "g:5", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,60", "g:6", "33" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:5,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:5,0", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:5,0", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:5,1", "millis", "949363200000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:5,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-1", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,1", "millis", "951868800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,1", "g:6", "61" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,5", "millis", "952214400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,5", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,5", "g:5", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,5", "g:6", "65" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-13", "millis", "950659200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-13", "g:5", "16" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-13", "g:6", "47" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,13", "millis", "952905600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,13", "g:5", "13" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,13", "g:6", "73" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-60", "millis", "946598400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-60", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-60", "g:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-60", "g:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-60", "g:6", "365" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,60", "millis", "956966400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,60", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,60", "g:6", "120" },
    { "k0|z0|l0|ot:0;t:951782400000;add:6,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-1", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,1", "millis", "951868800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,1", "g:6", "61" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,5", "millis", "952214400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,5", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,5", "g:5", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,5", "g:6", "65" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-13", "millis", "950659200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-13", "g:5", "16" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-13", "g:6", "47" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,13", "millis", "952905600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,13", "g:5", "13" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,13", "g:6", "73" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-60", "millis", "978220800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-60", "g:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-60", "g:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-60", "g:6", "366" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,60", "millis", "956966400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,60", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,60", "g:6", "120" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:6,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:6,0", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:6,0", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:6,1", "millis", "951868800000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:6,1", "g:6", "61" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-1", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,1", "millis", "951868800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,1", "g:6", "61" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,5", "millis", "952214400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,5", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,5", "g:5", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,5", "g:6", "65" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-13", "millis", "950659200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-13", "g:5", "16" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-13", "g:6", "47" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,13", "millis", "952905600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,13", "g:5", "13" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,13", "g:6", "73" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-60", "millis", "946598400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-60", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-60", "g:2", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-60", "g:5", "31" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-60", "g:6", "365" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,60", "millis", "956966400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,60", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,60", "g:6", "120" },
    { "k0|z0|l0|ot:0;t:951782400000;add:7,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-1", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,1", "millis", "951868800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,1", "g:6", "61" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,5", "millis", "951609600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,5", "g:5", "27" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,5", "g:6", "58" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-13", "millis", "951868800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-13", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-13", "g:6", "61" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,13", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,13", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-60", "millis", "952041600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-60", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-60", "g:5", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-60", "g:6", "63" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,60", "millis", "952128000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,60", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,60", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,60", "g:6", "64" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:7,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:7,0", "millis", "951696000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:7,0", "g:7", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:7,1", "millis", "951868800000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:7,1", "g:7", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-1", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-1", "g:6", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,1", "millis", "952387200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,1", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,1", "g:5", "7" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,1", "g:6", "67" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,5", "millis", "954806400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,5", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,5", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,5", "g:6", "95" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-13", "millis", "943920000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-13", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-13", "g:2", "10" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-13", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-13", "g:6", "334" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,13", "millis", "959644800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,13", "g:2", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,13", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,13", "g:6", "151" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-60", "millis", "915494400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-60", "g:1", "1999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-60", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-60", "g:5", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-60", "g:6", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,60", "millis", "988070400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,60", "g:1", "2001" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,60", "g:2", "3" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,60", "g:5", "24" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,60", "g:6", "114" },
    { "k0|z0|l0|ot:0;t:951782400000;add:8,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-1", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-1", "g:6", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,1", "millis", "949363200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,1", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,1", "g:6", "32" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,5", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-13", "millis", "949968000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-13", "g:5", "8" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-13", "g:6", "39" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,13", "millis", "950572800000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,13", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,13", "g:6", "46" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:8,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:8,0", "millis", "951177600000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:8,0", "g:8", "4" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:8,1", "millis", "949363200000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:8,1", "g:8", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-1", "millis", "951739200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-1", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,1", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,1", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,5", "millis", "951998400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,5", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,5", "g:5", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,5", "g:6", "62" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,5", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-13", "millis", "951220800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-13", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-13", "g:6", "53" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-13", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,13", "millis", "952344000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,13", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,13", "g:5", "6" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,13", "g:6", "66" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,13", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-60", "millis", "949190400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-60", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-60", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-60", "g:6", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,60", "millis", "954374400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,60", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,60", "g:5", "30" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,60", "g:6", "90" },
    { "k0|z0|l0|ot:0;t:951782400000;add:9,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-1", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-1", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,1", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,1", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,5", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,5", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-13", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-13", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,13", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,13", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:9,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:9,0", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:9,0", "g:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:9,1", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:9,1", "g:9", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-1", "millis", "951778800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-1", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,1", "millis", "951786000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,1", "g:11", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,5", "millis", "951800400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,5", "g:11", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-13", "millis", "951735600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-13", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-13", "g:11", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,13", "millis", "951829200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,13", "g:11", "13" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-60", "millis", "951566400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-60", "g:5", "26" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-60", "g:6", "57" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,-60", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,60", "millis", "951998400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,60", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,60", "g:5", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,60", "g:6", "62" },
    { "k0|z0|l0|ot:0;t:951782400000;add:10,60", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-1", "millis", "951822000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-1", "g:11", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,1", "millis", "951786000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,1", "g:11", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,5", "millis", "951800400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,5", "g:11", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-13", "millis", "951822000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-13", "g:11", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,13", "millis", "951786000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,13", "g:11", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:10,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:10,0", "millis", "951822000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:10,0", "g:10", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:10,1", "millis", "951786000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:10,1", "g:10", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-1", "millis", "951778800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-1", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,1", "millis", "951786000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,1", "g:11", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,5", "millis", "951800400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,5", "g:11", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-13", "millis", "951735600000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-13", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-13", "g:11", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,13", "millis", "951829200000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,13", "g:11", "13" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-60", "millis", "951566400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-60", "g:5", "26" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-60", "g:6", "57" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,-60", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,60", "millis", "951998400000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,60", "g:2", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,60", "g:5", "2" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,60", "g:6", "62" },
    { "k0|z0|l0|ot:0;t:951782400000;add:11,60", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-1", "millis", "951865200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-1", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,1", "millis", "951786000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,1", "g:11", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,5", "millis", "951800400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,5", "g:11", "5" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-13", "millis", "951822000000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-13", "g:11", "11" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,13", "millis", "951829200000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,13", "g:11", "13" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-60", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,-60", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,60", "millis", "951825600000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:11,60", "g:11", "12" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:11,0", "millis", "951865200000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:11,0", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:11,1", "millis", "951786000000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:11,1", "g:11", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-1", "millis", "951782340000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-1", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,1", "millis", "951782460000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,5", "millis", "951782700000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-13", "millis", "951781620000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-13", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-13", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,13", "millis", "951783180000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-60", "millis", "951778800000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-60", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-60", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,-60", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,60", "millis", "951786000000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:12,60", "g:11", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-1", "millis", "951785940000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,1", "millis", "951782460000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,5", "millis", "951782700000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-13", "millis", "951785220000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,13", "millis", "951783180000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:12,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:12,0", "millis", "951785940000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:12,0", "g:12", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:12,1", "millis", "951782460000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:12,1", "g:12", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-1", "millis", "951782399000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-1", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,1", "millis", "951782401000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,5", "millis", "951782405000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-13", "millis", "951782387000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-13", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-13", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,13", "millis", "951782413000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-60", "millis", "951782340000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-60", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-60", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,-60", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,60", "millis", "951782460000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:13,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-1", "millis", "951782459000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,1", "millis", "951782401000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,5", "millis", "951782405000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-13", "millis", "951782447000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,13", "millis", "951782413000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,60", "millis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:13,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:13,0", "millis", "951782459000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:13,0", "g:13", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:13,1", "millis", "951782401000" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:13,1", "g:13", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-1", "millis", "951782399999" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-1", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-1", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,1", "millis", "951782400001" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,5", "millis", "951782400005" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-13", "millis", "951782399987" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-13", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-13", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-13", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,13", "millis", "951782400013" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-60", "millis", "951782399940" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-60", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-60", "g:6", "59" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,-60", "g:11", "23" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,60", "millis", "951782400060" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;add:14,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-1", "millis", "951782400999" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,1", "millis", "951782400001" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,1", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,1", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,1", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,1", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,1", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,5", "millis", "951782400005" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,5", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,5", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,5", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,5", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,5", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-13", "millis", "951782400987" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,13", "millis", "951782400013" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,13", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,13", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,13", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,13", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,13", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-60", "millis", "951782400940" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,-60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,60", "millis", "951782400060" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,60", "g:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,60", "g:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,60", "g:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,60", "g:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000;roll:14,60", "g:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:14,0", "millis", "951782400999" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:14,0", "g:14", "999" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:14,1", "millis", "951782400001" },
    { "k0|z0|l0|ot:0;t:951782400000;rollb:14,1", "g:14", "1" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,-1", "millis", "-112035139200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,-1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,1", "millis", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,12", "millis", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:0,12", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,-1", "millis", "-12249964800000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,-1", "g:1", "1581" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,-1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,1", "millis", "-12187756800000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,1", "g:1", "1583" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,12", "millis", "-11840601600000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,12", "g:1", "1594" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:1,12", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,-1", "millis", "-12221020800000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,-1", "g:2", "8" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,-1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,1", "millis", "-12216614400000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,1", "g:2", "10" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,12", "millis", "-12187756800000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,12", "g:1", "1583" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:2,12", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,-1", "millis", "-12219897600000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,-1", "g:2", "8" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,1", "millis", "-12218688000000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,12", "millis", "-12212035200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,12", "g:1", "1583" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,12", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:3,12", "g:5", "7" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,-1", "millis", "-12219897600000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,-1", "g:2", "8" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,1", "millis", "-12218688000000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,12", "millis", "-12212035200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,12", "g:1", "1583" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,12", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:4,12", "g:5", "7" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,-1", "millis", "-12219379200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,1", "millis", "-12219206400000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,1", "g:5", "16" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,12", "millis", "-12218256000000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:5,12", "g:5", "27" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,-1", "millis", "-12219379200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,1", "millis", "-12219206400000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,1", "g:5", "16" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,12", "millis", "-12218256000000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:6,12", "g:5", "27" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,-1", "millis", "-12219379200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,1", "millis", "-12219206400000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,1", "g:5", "16" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,12", "millis", "-12218256000000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:7,12", "g:5", "27" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,-1", "millis", "-12219897600000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,-1", "g:2", "8" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,-1", "g:5", "28" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,1", "millis", "-12218688000000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,1", "g:5", "22" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,12", "millis", "-12212035200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,12", "g:1", "1583" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,12", "g:2", "0" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:8,12", "g:5", "7" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,-1", "millis", "-12219336000000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,1", "millis", "-12219249600000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,12", "millis", "-12218774400000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:9,12", "g:5", "21" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,-1", "millis", "-12219296400000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,1", "millis", "-12219289200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,12", "millis", "-12219249600000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:10,12", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,-1", "millis", "-12219296400000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,1", "millis", "-12219289200000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,12", "millis", "-12219249600000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:11,12", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,-1", "millis", "-12219292860000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,1", "millis", "-12219292740000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,12", "millis", "-12219292080000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:12,12", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,-1", "millis", "-12219292801000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,1", "millis", "-12219292799000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,12", "millis", "-12219292788000" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:13,12", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,-1", "millis", "-12219292800001" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,-1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,-1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,-1", "g:5", "4" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,1", "millis", "-12219292799999" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,1", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,1", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,1", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,12", "millis", "-12219292799988" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,12", "g:1", "1582" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,12", "g:2", "9" },
    { "k0|z0|l0|ot:0;t:-12219292800000;add:14,12", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:4", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:100", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:400", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1500", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1580", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1582", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1600", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1700", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1800", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1900", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:1996", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:2000", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:2004", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:2100", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:2400", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:0", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:-1", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:-4", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "leap:-100", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:4", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:100", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:400", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1500", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1580", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1582", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1600", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1700", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1800", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1900", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:1996", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:2000", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:2004", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:2100", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:2400", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:0", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:-1", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:-4", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "leap:-100", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "gc", "-12219292800000" },
    { "k0|z0|l0|ot:0;t:946684800000;gc:-11676096000000", "gc", "-11676096000000" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:1", "292278993" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:3", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:3", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:4", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:4", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:5", "31" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:6", "355" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:8", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,4", "gm:11", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:1", "292278993" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:3", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:3", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:4", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:4", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:5", "31" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:6", "355" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:8", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,15", "gm:11", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:1", "292278993" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:3", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:3", "50" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:4", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:4", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:5", "31" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:6", "355" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:8", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:1582,9,1", "gm:11", "0" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:3", "53" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:3", "50" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:4", "5" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:4", "3" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:5", "29" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:6", "366" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:8", "5" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:2000,1,1", "gm:11", "0" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:3", "52" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:3", "50" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:4", "5" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:4", "3" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:5", "31" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:6", "365" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:8", "5" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:1900,0,1", "gm:11", "0" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:1", "292278993" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:3", "53" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:3", "50" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:4", "6" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:4", "3" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:5", "31" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:6", "366" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:8", "5" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:2000,11,31", "gm:11", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:3", "52" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:3", "51" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:4", "5" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:4", "3" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:5", "31" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:6", "365" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:8", "5" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:2;mdfw:4", "gm:11", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:1", "292278994" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:1", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:1", "292269054" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:1", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:2", "11" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:2", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:2", "11" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:2", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:3", "52" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:3", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:3", "50" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:3", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:4", "4" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:4", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:4", "2" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:4", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:5", "31" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:5", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:5", "28" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:5", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:6", "365" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:6", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:6", "355" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:6", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:7", "7" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:7", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:7", "7" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:7", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:8", "5" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:8", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:8", "3" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:8", "1" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "am:11", "23" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "im:11", "0" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "lm:11", "23" },
    { "k0|z0|l0|ot:0;sy:2001,0,1;fdw:1;mdfw:7", "gm:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "before:946684800000", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "after:946684800000", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "before:951782400000", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "after:951782400000", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "before:946684799999", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "after:946684799999", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "before:0", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "after:0", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "before:-12219292800000", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "after:-12219292800000", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "wk", "2000" },
    { "k0|z0|l0|ot:0;t:946684800000", "wks", "53" },
    { "k0|z0|l0|ot:0;t:951782400000", "before:946684800000", "false" },
    { "k0|z0|l0|ot:0;t:951782400000", "after:946684800000", "true" },
    { "k0|z0|l0|ot:0;t:951782400000", "before:951782400000", "false" },
    { "k0|z0|l0|ot:0;t:951782400000", "after:951782400000", "false" },
    { "k0|z0|l0|ot:0;t:951782400000", "before:946684799999", "false" },
    { "k0|z0|l0|ot:0;t:951782400000", "after:946684799999", "true" },
    { "k0|z0|l0|ot:0;t:951782400000", "before:0", "false" },
    { "k0|z0|l0|ot:0;t:951782400000", "after:0", "true" },
    { "k0|z0|l0|ot:0;t:951782400000", "before:-12219292800000", "false" },
    { "k0|z0|l0|ot:0;t:951782400000", "after:-12219292800000", "true" },
    { "k0|z0|l0|ot:0;t:951782400000", "wk", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000", "wks", "53" },
    { "k0|z2|l0|ot:0;t:952830000000", "before:946684800000", "false" },
    { "k0|z2|l0|ot:0;t:952830000000", "after:946684800000", "true" },
    { "k0|z2|l0|ot:0;t:952830000000", "before:951782400000", "false" },
    { "k0|z2|l0|ot:0;t:952830000000", "after:951782400000", "true" },
    { "k0|z2|l0|ot:0;t:952830000000", "before:946684799999", "false" },
    { "k0|z2|l0|ot:0;t:952830000000", "after:946684799999", "true" },
    { "k0|z2|l0|ot:0;t:952830000000", "before:0", "false" },
    { "k0|z2|l0|ot:0;t:952830000000", "after:0", "true" },
    { "k0|z2|l0|ot:0;t:952830000000", "before:-12219292800000", "false" },
    { "k0|z2|l0|ot:0;t:952830000000", "after:-12219292800000", "true" },
    { "k0|z2|l0|ot:0;t:952830000000", "wk", "2000" },
    { "k0|z2|l0|ot:0;t:952830000000", "wks", "53" },
    { "k0|z3|l2|ot:0;t:1000000000000", "before:946684800000", "false" },
    { "k0|z3|l2|ot:0;t:1000000000000", "after:946684800000", "true" },
    { "k0|z3|l2|ot:0;t:1000000000000", "before:951782400000", "false" },
    { "k0|z3|l2|ot:0;t:1000000000000", "after:951782400000", "true" },
    { "k0|z3|l2|ot:0;t:1000000000000", "before:946684799999", "false" },
    { "k0|z3|l2|ot:0;t:1000000000000", "after:946684799999", "true" },
    { "k0|z3|l2|ot:0;t:1000000000000", "before:0", "false" },
    { "k0|z3|l2|ot:0;t:1000000000000", "after:0", "true" },
    { "k0|z3|l2|ot:0;t:1000000000000", "before:-12219292800000", "false" },
    { "k0|z3|l2|ot:0;t:1000000000000", "after:-12219292800000", "true" },
    { "k0|z3|l2|ot:0;t:1000000000000", "wk", "2001" },
    { "k0|z3|l2|ot:0;t:1000000000000", "wks", "52" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "before:946684800000", "true" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "after:946684800000", "false" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "before:951782400000", "true" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "after:951782400000", "false" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "before:946684799999", "true" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "after:946684799999", "false" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "before:0", "true" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "after:0", "false" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "before:-12219292800000", "true" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "after:-12219292800000", "false" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "wk", "1582" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "wks", "50" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "before:946684800000", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "after:946684800000", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "before:951782400000", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "after:951782400000", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "before:946684799999", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "after:946684799999", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "before:0", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "after:0", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "before:-12219292800000", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "after:-12219292800000", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "wk", "1999" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "wks", "52" },
    { "k1|z0|l0|ot:0;t:946684800000", "before:946684800000", "false" },
    { "k1|z0|l0|ot:0;t:946684800000", "after:946684800000", "false" },
    { "k1|z0|l0|ot:0;t:946684800000", "before:951782400000", "true" },
    { "k1|z0|l0|ot:0;t:946684800000", "after:951782400000", "false" },
    { "k1|z0|l0|ot:0;t:946684800000", "before:946684799999", "false" },
    { "k1|z0|l0|ot:0;t:946684800000", "after:946684799999", "true" },
    { "k1|z0|l0|ot:0;t:946684800000", "before:0", "false" },
    { "k1|z0|l0|ot:0;t:946684800000", "after:0", "true" },
    { "k1|z0|l0|ot:0;t:946684800000", "before:-12219292800000", "false" },
    { "k1|z0|l0|ot:0;t:946684800000", "after:-12219292800000", "true" },
    { "k1|z0|l0|ot:0;t:946684800000", "wk", "2000" },
    { "k1|z0|l0|ot:0;t:946684800000", "wks", "53" },
    { "k0|z0|l0|ot:0;t:946684800000", "eq:1", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "cmp:1", "-1" },
    { "k0|z0|l0|ot:0;t:946684800000", "eq:5", "false" },
    { "k0|z0|l0|ot:0;t:946684800000", "cmp:5", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "eq:6", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "cmp:6", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "eq:2", "true" },
    { "k0|z2|l0|ot:0;t:952830000000", "cmp:2", "0" },
    { "k0|z3|l2|ot:0;t:1000000000000", "eq:4", "false" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cmp:4", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "clonemillis", "946684800000" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:1", "2000" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:3", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:4", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:15", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneg:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000", "cloneeq", "true" },
    { "k0|z0|l0|ot:0;t:951782400000", "clonemillis", "951782400000" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:0", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:1", "2000" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:2", "1" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:3", "10" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:4", "5" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:5", "29" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:6", "60" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:7", "3" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:8", "5" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:9", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:10", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:11", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:12", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:13", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:14", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:15", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneg:16", "0" },
    { "k0|z0|l0|ot:0;t:951782400000", "cloneeq", "true" },
    { "k0|z2|l0|ot:0;t:952830000000", "clonemillis", "952830000000" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:0", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:1", "2000" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:2", "2" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:3", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:4", "2" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:5", "11" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:6", "71" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:7", "7" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:8", "2" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:9", "1" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:10", "10" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:11", "22" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:12", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:13", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:14", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:15", "-18000000" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneg:16", "0" },
    { "k0|z2|l0|ot:0;t:952830000000", "cloneeq", "true" },
    { "k0|z3|l2|ot:0;t:1000000000000", "clonemillis", "1000000000000" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:0", "1" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:1", "2001" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:2", "8" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:3", "37" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:4", "3" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:5", "9" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:6", "252" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:7", "1" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:8", "2" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:9", "0" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:10", "9" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:11", "9" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:12", "46" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:13", "40" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:14", "0" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:15", "28800000" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneg:16", "0" },
    { "k0|z3|l2|ot:0;t:1000000000000", "cloneeq", "true" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "clonemillis", "-12219379200000" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:0", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:1", "1582" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:2", "9" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:3", "40" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:4", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:5", "4" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:6", "277" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:7", "5" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:8", "1" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:9", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:10", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:11", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:12", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:13", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:14", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:15", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneg:16", "0" },
    { "k0|z0|l1|ot:0;sy:1582,9,4", "cloneeq", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "clonemillis", "946684800000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:0", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:1", "2000" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:2", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:3", "52" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:4", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:6", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:7", "7" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:8", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:9", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:10", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:11", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:12", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:13", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:14", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:15", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneg:16", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;fdw:2;mdfw:4", "cloneeq", "true" },
    { "k1|z0|l0|ot:0;t:946684800000", "clonemillis", "946684800000" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:0", "1" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:1", "2000" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:2", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:3", "1" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:4", "1" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:5", "1" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:6", "1" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:7", "7" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:8", "1" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:9", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:10", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:11", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:12", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:13", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:14", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:15", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneg:16", "0" },
    { "k1|z0|l0|ot:0;t:946684800000", "cloneeq", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:0", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:1", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:2", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:3", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:4", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:5", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:6", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:7", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:8", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:9", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:10", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:11", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:12", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:13", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:14", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:15", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "isset:16", "true" },
    { "k0|z0|l0|ot:0;t:946684800000", "millis", "946684800000" },
    { "k0|z0|l0|ot:0;t:946684800000", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:0", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:1", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:2", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:3", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:4", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:5", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:6", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:7", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:8", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:9", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:10", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:11", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:12", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:13", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:14", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:15", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "isset:16", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "millis", "0" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:0", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:1", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:2", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:3", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:4", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:5", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:6", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:7", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:8", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:9", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:10", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:11", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:12", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:13", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:14", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:15", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "isset:16", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "millis", "946684800000" },
    { "k0|z0|l0|ot:0;t:946684800000;cl:5", "g:5", "1" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:0", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:1", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:2", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:3", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:4", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:5", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:6", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:7", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:8", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:9", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:10", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:11", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:12", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:13", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:14", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:15", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "isset:16", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "millis", "947894400000" },
    { "k0|z0|l0|ot:0;t:946684800000;s:5,15", "g:5", "15" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:0", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:1", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:2", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:3", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:4", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:5", "true" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:6", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:7", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:8", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:9", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:10", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:11", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:12", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:13", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:14", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:15", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "isset:16", "false" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "millis", "992563200000" },
    { "k0|z0|l0|ot:0;t:946684800000;cl0;s:1,2001;s:2,5;s:5,15", "g:5", "15" },
    { "len:1|g:-1", "g:-1", "ArrayIndexOutOfBoundsException" },
    { "len:0|g:-1", "g:-1", "ArrayIndexOutOfBoundsException" },
    { "len:1|g:17", "g:17", "ArrayIndexOutOfBoundsException" },
    { "len:0|g:17", "g:17", "ArrayIndexOutOfBoundsException" },
    { "len:1|g:20", "g:20", "ArrayIndexOutOfBoundsException" },
    { "len:0|g:20", "g:20", "ArrayIndexOutOfBoundsException" },
    { "len:1|am:-1", "am:-1", "ArrayIndexOutOfBoundsException" },
    { "len:0|am:-1", "am:-1", "ArrayIndexOutOfBoundsException" },
    { "len:1|am:17", "am:17", "ArrayIndexOutOfBoundsException" },
    { "len:0|am:17", "am:17", "ArrayIndexOutOfBoundsException" },
    { "len:1|im:17", "im:17", "ArrayIndexOutOfBoundsException" },
    { "len:0|im:17", "im:17", "ArrayIndexOutOfBoundsException" },
    { "len:1|gm:17", "gm:17", "ArrayIndexOutOfBoundsException" },
    { "len:0|gm:17", "gm:17", "ArrayIndexOutOfBoundsException" },
    { "len:1|lm:17", "lm:17", "ArrayIndexOutOfBoundsException" },
    { "len:0|lm:17", "lm:17", "ArrayIndexOutOfBoundsException" },
    { "len:1|mx:17", "mx:17", "ArrayIndexOutOfBoundsException" },
    { "len:0|mx:17", "mx:17", "ArrayIndexOutOfBoundsException" },
    { "len:1|mn:17", "mn:17", "ArrayIndexOutOfBoundsException" },
    { "len:0|mn:17", "mn:17", "ArrayIndexOutOfBoundsException" },
    { "len:1|isset:17", "isset:17", "ArrayIndexOutOfBoundsException" },
    { "len:0|isset:17", "isset:17", "ArrayIndexOutOfBoundsException" },
};
static const Integer GC_ROWS_LEN = sizeof(GC_ROWS)/sizeof(GC_ROWS[0]);

TEST(GregorianCalendarTest, ReplaysTheTwelfthTruthMachine) {
    for (Integer i = 0; i < GC_ROWS_LEN; i++) {
        String spec(GC_ROWS[i].spec), ask(GC_ROWS[i].ask),
               expected(GC_ROWS[i].answer);
        AutoPtr<ICalendar> cal = BuildFromSpec(spec);
        String got;
        Boolean ok = Ask(cal.Get(), ask, got);
        Boolean isException =
            expected.Equals(String("IllegalArgumentException")) ||
            expected.Equals(String("NullPointerException")) ||
            expected.Equals(String("ArrayIndexOutOfBoundsException"));
        if (isException) {
            EXPECT_FALSE(ok)
                << "spec=" << GC_ROWS[i].spec << " ask=" << GC_ROWS[i].ask
                << " got=" << got.string();
        } else {
            EXPECT_TRUE(ok)
                << "spec=" << GC_ROWS[i].spec << " ask=" << GC_ROWS[i].ask;
            EXPECT_STREQ(expected.string(), got.string())
                << "spec=" << GC_ROWS[i].spec << " ask=" << GC_ROWS[i].ask;
        }
    }
}

//-------------------------------------------------------------------------
// What java answers to a run of settings and questions on one Gregorian
// calendar, the calendar being the same one every time: Greenwich, so that
// nothing here depends on the machine's own idea of a time zone.
//
// `f` reads the ten fields the run is about, in the order the java probe reads
// them, and `m` reads the moment the calendar stands at.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfACalendarRun118 {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep118(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal118(
    /* [in] */ ECode ec)
{
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** The ten fields a run reads, in the order the java probe reads them. */
static String PartsOfTheCalendar118(
    /* [in] */ ICalendar* calendar)
{
    const Integer fields[] = {1, 2, 5, 11, 12, 13, 14, 7, 6, 3};
    String out = String("");
    for (Integer i = 0;  i < 10;  i++) {
        Integer value = 0;
        if (FAILED(calendar->Get(fields[i], value))) {
            return String("!NoSuchElementException");
        }
        if (i > 0) {
            out += String(",");
        }
        out += String::Format("%d", value);
    }
    return out;
}

/** One step of the run. */
static String StepOfACalendarRun118(
    /* [in] */ ICalendar* calendar,
    /* [in] */ const String& step)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    ECode ec = NOERROR;
    Long wide = 0;

    if (op.Equals("t")) {
        ec = calendar->SetTimeInMillis((Long)strtoll(rest.string(), nullptr, 10));
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal118(ec);
    }
    if (op.Equals("l")) {
        ec = calendar->SetLenient(rest.Equals("1"));
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal118(ec);
    }
    if (op.Equals("c")) {
        ec = calendar->Clear();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal118(ec);
    }
    if (op.Equals("s") || op.Equals("a") || op.Equals("r")) {
        Integer bar = rest.IndexOf(":");
        Integer field = NumberInTheStep118(rest.Substring(0, bar));
        Integer amount = NumberInTheStep118(
                rest.Substring(bar + 1, rest.GetLength()));
        if (op.Equals("s")) {
            ec = calendar->Set(field, amount);
        }
        else if (op.Equals("a")) {
            ec = calendar->Add(field, amount);
        }
        else {
            ec = calendar->Roll(field, amount);
        }
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal118(ec);
    }
    if (op.Equals("m")) {
        ec = calendar->GetTimeInMillis(wide);
        return SUCCEEDED(ec) ? String::Format("%lld", wide) : NameOfTheRefusal118(ec);
    }
    if (op.Equals("f")) {
        return PartsOfTheCalendar118(calendar);
    }

    return String("!RuntimeException");
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfACalendarRun118(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    // Greenwich: a zone of no offset and no summer time, so that nothing here
    // depends on the machine's own idea of a zone
    AutoPtr<ITimeZone> zone;
    ECode ec = CSimpleTimeZone::New(0, String("UTC"), IID_ITimeZone,
            (IInterface**)&zone);
    AutoPtr<ICalendar> calendar;
    if (SUCCEEDED(ec)) {
        ec = CGregorianCalendar::New(zone.Get(), IID_ICalendar,
                (IInterface**)&calendar);
    }

    Boolean firstAnswer = true;
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        String answer = (calendar == nullptr)
                ? NameOfTheRefusal118(ec)
                : StepOfACalendarRun118(calendar.Get(), step);

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }
    return out;
}

static const AnsweredOfACalendarRun118 JAVA_ANSWERED_OF_A_CALENDAR_RUN[] = {
    { "c;s:1:2000;s:2:0;s:5:1;f;m", "-|-|-|-|2000,0,1,0,0,0,0,7,1,1|946684800000" },
    { "t:0;f;m", "-|1970,0,1,0,0,0,0,5,1,1|0" },
    { "t:1000000000000;f;m", "-|2001,8,9,1,46,40,0,1,252,37|1000000000000" },
    { "t:-1;f", "-|1969,11,31,23,59,59,999,4,365,1" },
    { "t:0;s:1:2000;s:2:1;s:5:29;m;f", "-|-|-|-|951782400000|2000,1,29,0,0,0,0,3,60,10" },
    { "t:0;s:1:2000;s:2:1;s:5:30;m;f", "-|-|-|-|951868800000|2000,2,1,0,0,0,0,4,61,10" },
    { "l:0;s:2:13;m", "-|-|!IllegalArgumentException" },
    { "l:0;s:1:2000;s:2:13;s:5:1;m", "-|-|-|-|!IllegalArgumentException" },
    { "t:0;a:1:1;a:2:1;f", "-|-|-|1971,1,1,0,0,0,0,2,32,6" },
    { "t:0;a:5:31;f", "-|-|1970,1,1,0,0,0,0,1,32,6" },
    { "t:0;a:5:-1;f", "-|-|1969,11,31,0,0,0,0,4,365,1" },
    { "t:0;r:2:13;f", "-|-|1970,1,1,0,0,0,0,1,32,6" },
    { "t:0;r:5:31;f", "-|-|1970,0,1,0,0,0,0,5,1,1" },
    { "t:0;c;s:1:1999;f;m", "-|-|-|1999,0,1,0,0,0,0,6,1,1|915148800000" },
    { "t:0;c;m", "-|-|0" },
    { "t:946684800000;s:11:0;s:12:0;s:13:0;f;m", "-|-|-|-|2000,0,1,0,0,0,0,7,1,1|946684800000" },
    { "t:0;a:6:365;f;m", "-|-|1971,0,1,0,0,0,0,6,1,1|31536000000" },
    { "t:0;r:3:5;f", "-|-|1970,1,5,0,0,0,0,5,36,6" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_CALENDAR_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_CALENDAR_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_CALENDAR_RUN[0])))

TEST(GregorianCalendarTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_CALENDAR_RUN;  i++) {
        const AnsweredOfACalendarRun118& row = JAVA_ANSWERED_OF_A_CALENDAR_RUN[i];
        String got = AskOfACalendarRun118(row.spec);
        EXPECT_STREQ(row.answers, got.string()) << "the run: " << row.spec;
    }
}


/**
 * The edge of a long: the moments a calendar can be asked about reach past the
 * point where `days * 86400000`, inside the calendar, runs out of a long.
 * java's long arithmetic wraps there and answers the moment that stands at the
 * wrapped value; the rows below are what the JDK's GMT GregorianCalendar says
 * of each of them, read with the probe next to this test
 * (test/libcore/probes/util/gregoriancalendar/EdgeOfALong.java). There
 * is nothing to refuse: java answers these moments, so does this calendar.
 *
 * The wrap is also what keeps that product out of undefined behaviour in C++
 * (AbstractCalendar::GetTime does the multiply unsigned and casts back), so an
 * aubsan build has something to say about a change here: saturating or checked
 * arithmetic would answer other numbers for these rows and report an overflow
 * above.
 */
TEST(GregorianCalendarTest, WhatTheCalendarAnswersAtTheEdgeOfALong)
{
    struct EdgeOfALong {
        Long millis;
        Integer era;
        Integer year;
        Integer month;
        Integer day;
        Integer hour;
        Integer minute;
        Integer second;
        Integer millisecond;
    };

    static const EdgeOfALong JAVA_ANSWERED[] = {
        {  9223372036854775807LL, 1, 292278994,  7, 17,  7, 12, 55, 807 },
        { -9223372036854775807LL - 1, 0, 292269055, 11,  2, 16, 47,  4, 192 },
        {  0,                     1,       1970,  0,  1,  0,  0,  0,   0 },
        {  1,                     1,       1970,  0,  1,  0,  0,  0,   1 },
        { -1,                     1,       1969, 11, 31, 23, 59, 59, 999 },
        {  9223372036828800000LL, 1, 292278994,  7, 17,  0,  0,  0,   0 },
        { -9223372036794351616LL, 0, 292269055, 11,  3,  9, 34,  8, 384 },
        { -9223372036828800000LL, 0, 292269055, 11,  3,  0,  0,  0,   0 },
        {  9223372036854775000LL, 1, 292278994,  7, 17,  7, 12, 55,   0 },
        { -9223372036854775000LL, 0, 292269055, 11,  2, 16, 47,  5,   0 }
    };

    for (Integer i = 0;
         i < (Integer)(sizeof(JAVA_ANSWERED) / sizeof(JAVA_ANSWERED[0]));  i++) {
        const EdgeOfALong& row = JAVA_ANSWERED[i];
        AutoPtr<ICalendar> calendar = NewCalendar();
        ASSERT_NE(nullptr, calendar.Get());

        // Everything below is read in GMT, the way the rows were taken.
        AutoPtr<ITimeZone> zone;
        EXPECT_EQ(NOERROR, CSimpleTimeZone::New(0, String("GMT"),
                IID_ITimeZone, (IInterface**)&zone));
        EXPECT_EQ(NOERROR, calendar->SetTimeZone(zone));

        EXPECT_EQ(NOERROR, calendar->SetTimeInMillis(row.millis)) << "row " << i;
        Long back = 0;
        EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(back));
        EXPECT_EQ(row.millis, back) << "the moment of row " << i;
        EXPECT_EQ(row.era,         Get(calendar, ICalendar::ERA))         << "era, row " << i;
        EXPECT_EQ(row.year,        Get(calendar, ICalendar::YEAR))        << "year, row " << i;
        EXPECT_EQ(row.month,       Get(calendar, ICalendar::MONTH))       << "month, row " << i;
        EXPECT_EQ(row.day,         Get(calendar, ICalendar::DAY_OF_MONTH))<< "day, row " << i;
        EXPECT_EQ(row.hour,        Get(calendar, ICalendar::HOUR_OF_DAY)) << "hour, row " << i;
        EXPECT_EQ(row.minute,      Get(calendar, ICalendar::MINUTE))      << "minute, row " << i;
        EXPECT_EQ(row.second,      Get(calendar, ICalendar::SECOND))      << "second, row " << i;
        EXPECT_EQ(row.millisecond, Get(calendar, ICalendar::MILLISECOND)) << "millisecond, row " << i;
    }
}
