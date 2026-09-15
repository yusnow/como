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
#include "como.util.CLocale.h"
#include "como.util.CSimpleTimeZone.h"
#include "como.util.ICalendar.h"
#include "como.util.IGregorianCalendar.h"
#include "como.util.ILocale.h"
#include "como.util.ITimeZone.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::ICloneable;
using como::core::IComparable;
using como::util::CGregorianCalendar;
using como::util::CLocale;
using como::util::CSimpleTimeZone;
using como::util::ICalendar;
using como::util::IID_ICalendar;
using como::util::IID_IGregorianCalendar;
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
