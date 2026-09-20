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
#include "como.util.ITimeZone.h"
#include <comoobj.h>
#include <comosp.h>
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
using como::util::IID_ICalendar;
using como::util::IID_IGregorianCalendar;
using como::util::IDate;
using como::util::IID_IDate;
using como::util::IGregorianCalendar;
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
