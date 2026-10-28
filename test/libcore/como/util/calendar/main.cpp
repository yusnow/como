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

#include "como/util/calendar/CalendarSystemFactory.h"
#include "como.core.CSystem.h"
#include "como.core.ISystem.h"
#include "como.util.calendar.CEra.h"
#include "como.util.calendar.CGregorian.h"
#include "como.util.calendar.CJulianCalendar.h"
#include "como.util.calendar.CLocalGregorianCalendar.h"
#include "como.util.calendar.ICalendarDate.h"
#include "como.util.calendar.ICalendarSystem.h"
#include "como.util.calendar.IEra.h"
#include "como.util.calendar.IGregorian.h"
#include "como.util.calendar.IJulianCalendar.h"
#include "como.util.calendar.ILocalGregorianCalendar.h"
#include "como.util.CLocale.h"
#include "como.core.ICloneable.h"
#include "como.core.CString.h"
#include "como.core.ICharSequence.h"
#include "como.core.IComparable.h"
#include "como.core.IInteger.h"
#include "como.util.ICalendar.h"
#include "como.util.IDate.h"
#include "como.util.ILocale.h"
#include "como.util.IMap.h"
#include "como.util.ITimeZone.h"
#include <como/core/CoreUtils.h>
#include <comoobj.h>
#include <comosp.h>
#include <vector>
#include "como.util.CGregorianCalendar.h"
#include "como.util.CSimpleTimeZone.h"
#include <gtest/gtest.h>
#include <como/util/Calendar.h>
#include <como/util/CalendarFactory.h>
#include <como/util/LocaleFactory.h>
#include <como/util/TimeZone.h>

using namespace como;
using como::core::CoreUtils;
using como::core::CSystem;
using como::core::ISystem;
using como::core::IID_ISystem;
using como::core::CString;
using como::core::ICharSequence;
using como::core::ICloneable;
using como::core::IComparable;
using como::core::IID_ICharSequence;
using como::core::IInteger;
using como::util::Calendar;
using como::util::CGregorianCalendar;
using como::util::CSimpleTimeZone;
using como::util::IID_ITimeZone;
using como::util::CalendarFactory;
using como::util::CLocale;
using como::util::IID_ILocale;
using como::util::ICalendar;
using como::util::IID_ICalendar;
using como::util::IDate;
using como::util::ILocale;
using como::util::IMap;
using como::util::ITimeZone;
using como::util::LocaleFactory;
using como::util::TimeZone;
using como::util::calendar::CalendarSystemFactory;
using como::util::calendar::CEra;
using como::util::calendar::CGregorian;
using como::util::calendar::CJulianCalendar;
using como::util::calendar::CLocalGregorianCalendar;
using como::util::calendar::ICalendarDate;
using como::util::calendar::ICalendarSystem;
using como::util::calendar::IEra;
using como::util::calendar::IGregorian;
using como::util::calendar::IID_ICalendarSystem;
using como::util::calendar::IID_IEra;
using como::util::calendar::IID_IGregorian;
using como::util::calendar::IID_IJulianCalendar;
using como::util::calendar::IID_ILocalGregorianCalendar;
using como::util::calendar::IJulianCalendar;
using como::util::calendar::ILocalGregorianCalendar;

TEST(CalendarTest, TestCGregorian)
{
    AutoPtr<ICalendarSystem> gcal;
    CalendarSystemFactory::ForName("gregorian", gcal);

    // Use a fixed instant so that the result does not depend on the wall clock.
    Long millis = 1500000000000LL;
    AutoPtr<ICalendarDate> date;
    ECode ec = gcal->GetCalendarDate(millis, date);
    EXPECT_TRUE(ec == NOERROR && date != nullptr);
    String dateStr = Object::ToString(date);

    // Re-computing the very same instant into the very same date must be
    // idempotent. Note that the one argument overload
    // GetCalendarDate(AutoPtr<ICalendarDate>&) fills the date with the current
    // time, so the two argument overload has to be used here.
    ec = gcal->GetCalendarDate(millis, (ICalendarDate*)date);
    EXPECT_TRUE(ec == NOERROR && date != nullptr);
    EXPECT_STREQ(dateStr.string(), Object::ToString(date).string());
}

TEST(CalendarTest, TestTheNamesThatAreShownForTheMonths)
{
    // libcore/src/como/util/locale/provider/CalendarDataUtility is the one
    // class of libcore/src/como/util/locale that ILocale has no way into: it
    // answers the names a calendar shows for its fields. It is reached from
    // here instead, and ALL_STYLES is the style that sends the question of
    // every name of a field to it.
    AutoPtr<ILocale> us;
    EXPECT_EQ(NOERROR, LocaleFactory::GetUS(&us));
    ASSERT_NE(nullptr, us.Get());

    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(us, &calendar));
    ASSERT_NE(nullptr, calendar.Get());

    // Calendar.MONTH and Calendar.ALL_STYLES.
    const Integer month = 2;
    const Integer allStyles = 0;

    AutoPtr<IMap> names;
    EXPECT_EQ(NOERROR, calendar->GetDisplayNames(month, allStyles, us, names));
    ASSERT_NE(nullptr, names.Get());

    // Every month under the name that is written at length and under the one
    // that is written shortly: twelve of each of them, and the month of May is
    // written the same way either way, so three and twenty names in all.
    Integer size;
    EXPECT_EQ(NOERROR, names->GetSize(size));
    EXPECT_EQ(23, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, names->Get(CoreUtils::Box(String("January")), value));
    EXPECT_NE(nullptr, value.Get());
    AutoPtr<IInterface> shortValue;
    EXPECT_EQ(NOERROR, names->Get(CoreUtils::Box(String("Jan")), shortValue));
    EXPECT_NE(nullptr, shortValue.Get());
    EXPECT_EQ(0, CoreUtils::Unbox(IInteger::Probe(value)));
    EXPECT_EQ(0, CoreUtils::Unbox(IInteger::Probe(shortValue)));
}

namespace {

// 2017-07-14T02:40:00Z. Every date below is built without a time zone (see
// NewCalendarDate(nullptr, ...)), so the expectations hold whatever the local
// time zone and whatever the wall clock reads when the test runs.
const Long kMillis = 1500000000000LL;

// 2017-07-01T00:00:00Z. It is far enough from a year boundary for the year
// derived from it to be 2017 in every time zone.
const Long kEraSince = 1498867200000LL;

// 2016-12-13, i.e. before the era the local Gregorian calendar below starts
// with.
const Long kMillisBeforeEras = kEraSince - 200LL * 86400000LL;

AutoPtr<IEra> NewEra(
    /* [in] */ const String& name,
    /* [in] */ const String& abbr,
    /* [in] */ Long since,
    /* [in] */ Boolean localTime)
{
    AutoPtr<IEra> era;
    CEra::New(name, abbr, since, localTime, IID_IEra, (IInterface**)&era);
    return era;
}

}  // namespace

//-------------------------------------------------------------------------
// CGregorian
//-------------------------------------------------------------------------

TEST(CCalendarCGregorianTest, NewAndGetNameTest)
{
    AutoPtr<IGregorian> gregorian;
    EXPECT_EQ(NOERROR, CGregorian::New(IID_IGregorian, (IInterface**)&gregorian));
    ASSERT_NE(nullptr, gregorian.Get());

    ICalendarSystem* cal = ICalendarSystem::Probe(gregorian);
    ASSERT_NE(nullptr, cal);

    String name;
    EXPECT_EQ(NOERROR, cal->GetName(name));
    EXPECT_STREQ("gregorian", name.string());

    // The Gregorian calendar itself carries no era.
    Array<IEra*> eras;
    Array<IEra*>* erasHeld = nullptr;
    EXPECT_EQ(NOERROR, cal->GetEras(&erasHeld));
    if (nullptr != erasHeld) { eras = *erasHeld; delete erasHeld; }
    EXPECT_TRUE(eras.IsNull());

    AutoPtr<IEra> era;
    EXPECT_EQ(NOERROR, cal->GetEra(String("CommonEra"), era));
    EXPECT_EQ(nullptr, era.Get());
}

TEST(CCalendarCGregorianTest, GetCalendarDateTest)
{
    AutoPtr<IGregorian> gregorian;
    ASSERT_EQ(NOERROR, CGregorian::New(IID_IGregorian, (IInterface**)&gregorian));
    ICalendarSystem* cal = ICalendarSystem::Probe(gregorian);
    ASSERT_NE(nullptr, cal);

    AutoPtr<ICalendarDate> date;
    EXPECT_EQ(NOERROR, cal->NewCalendarDate(nullptr, date));
    ASSERT_NE(nullptr, date.Get());
    EXPECT_EQ(NOERROR, cal->GetCalendarDate(kMillis, (ICalendarDate*)date.Get()));

    Integer year, month, dom, hours, minutes;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(2017, year);
    EXPECT_EQ(NOERROR, date->GetMonth(month));
    EXPECT_EQ(7, month);
    EXPECT_EQ(NOERROR, date->GetDayOfMonth(dom));
    EXPECT_EQ(14, dom);
    EXPECT_EQ(NOERROR, date->GetHours(hours));
    EXPECT_EQ(2, hours);
    EXPECT_EQ(NOERROR, date->GetMinutes(minutes));
    EXPECT_EQ(40, minutes);

    Boolean leapYear = true;
    EXPECT_EQ(NOERROR, date->IsLeapYear(leapYear));
    EXPECT_FALSE(leapYear);

    // Turning the date back into an instant must give the one it came from.
    Long time = 0;
    EXPECT_EQ(NOERROR, cal->GetTime(date, &time));
    EXPECT_EQ(kMillis, time);

    Integer monthLength, yearLength;
    EXPECT_EQ(NOERROR, cal->GetMonthLength(date, monthLength));
    EXPECT_EQ(31, monthLength);
    EXPECT_EQ(NOERROR, cal->GetYearLength(date, yearLength));
    EXPECT_EQ(365, yearLength);

    Integer weekLength;
    EXPECT_EQ(NOERROR, cal->GetWeekLength(weekLength));
    EXPECT_EQ(7, weekLength);
}

TEST(CCalendarCGregorianTest, NormalizeAndValidateTest)
{
    AutoPtr<IGregorian> gregorian;
    ASSERT_EQ(NOERROR, CGregorian::New(IID_IGregorian, (IInterface**)&gregorian));
    ICalendarSystem* cal = ICalendarSystem::Probe(gregorian);
    ASSERT_NE(nullptr, cal);

    // 2016 is a leap year, so its February has 29 days.
    AutoPtr<ICalendarDate> date;
    cal->NewCalendarDate(nullptr, date);
    cal->GetCalendarDate(kMillis, (ICalendarDate*)date.Get());
    EXPECT_EQ(NOERROR, date->SetDate(2016, 2, 29));
    EXPECT_EQ(NOERROR, cal->Normalize(date));

    Integer year, month, dom;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(2016, year);
    EXPECT_EQ(NOERROR, date->GetMonth(month));
    EXPECT_EQ(2, month);
    EXPECT_EQ(NOERROR, date->GetDayOfMonth(dom));
    EXPECT_EQ(29, dom);

    Boolean leapYear = false;
    EXPECT_EQ(NOERROR, date->IsLeapYear(leapYear));
    EXPECT_TRUE(leapYear);

    Integer monthLength, yearLength;
    EXPECT_EQ(NOERROR, cal->GetMonthLength(date, monthLength));
    EXPECT_EQ(29, monthLength);
    EXPECT_EQ(NOERROR, cal->GetYearLength(date, yearLength));
    EXPECT_EQ(366, yearLength);

    Boolean valid = false;
    EXPECT_EQ(NOERROR, cal->Validate(date, valid));
    EXPECT_TRUE(valid);

    // 2017 is not, so the 29th of February is out of range.
    AutoPtr<ICalendarDate> invalid;
    cal->NewCalendarDate(nullptr, invalid);
    cal->GetCalendarDate(kMillis, (ICalendarDate*)invalid.Get());
    EXPECT_EQ(NOERROR, invalid->SetDate(2017, 2, 29));
    valid = true;
    EXPECT_EQ(NOERROR, cal->Validate(invalid, valid));
    EXPECT_FALSE(valid);

    // Normalizing rolls the 30th of February over into the 2nd of March.
    AutoPtr<ICalendarDate> rolled;
    cal->NewCalendarDate(nullptr, rolled);
    cal->GetCalendarDate(kMillis, (ICalendarDate*)rolled.Get());
    EXPECT_EQ(NOERROR, rolled->SetDate(2017, 2, 30));
    EXPECT_EQ(NOERROR, cal->Normalize(rolled));
    EXPECT_EQ(NOERROR, rolled->GetMonth(month));
    EXPECT_EQ(3, month);
    EXPECT_EQ(NOERROR, rolled->GetDayOfMonth(dom));
    EXPECT_EQ(2, dom);
}

TEST(CCalendarCGregorianTest, SetTimeOfDayTest)
{
    AutoPtr<IGregorian> gregorian;
    ASSERT_EQ(NOERROR, CGregorian::New(IID_IGregorian, (IInterface**)&gregorian));
    ICalendarSystem* cal = ICalendarSystem::Probe(gregorian);
    ASSERT_NE(nullptr, cal);

    AutoPtr<ICalendarDate> date;
    cal->NewCalendarDate(nullptr, date);
    cal->GetCalendarDate(kMillis, (ICalendarDate*)date.Get());

    Long timeOfDay = 0;
    EXPECT_EQ(NOERROR, date->GetTimeOfDay(timeOfDay));
    EXPECT_EQ((2 * 60 + 40) * 60 * 1000LL, timeOfDay);

    EXPECT_EQ(NOERROR, cal->SetTimeOfDay(date, 12 * 60 * 60 * 1000));
    EXPECT_EQ(NOERROR, date->GetTimeOfDay(timeOfDay));
    EXPECT_EQ(12 * 60 * 60 * 1000LL, timeOfDay);
    Integer hours;
    EXPECT_EQ(NOERROR, date->GetHours(hours));
    EXPECT_EQ(12, hours);

    EXPECT_EQ(NOERROR, cal->SetTimeOfDay(date, 0));
    EXPECT_EQ(NOERROR, date->GetTimeOfDay(timeOfDay));
    EXPECT_EQ(0, timeOfDay);
}

TEST(CCalendarCGregorianTest, GetNthDayOfWeekTest)
{
    AutoPtr<IGregorian> gregorian;
    ASSERT_EQ(NOERROR, CGregorian::New(IID_IGregorian, (IInterface**)&gregorian));
    ICalendarSystem* cal = ICalendarSystem::Probe(gregorian);
    ASSERT_NE(nullptr, cal);

    AutoPtr<ICalendarDate> date;
    cal->NewCalendarDate(nullptr, date);
    cal->GetCalendarDate(kMillis, (ICalendarDate*)date.Get());

    // MONDAY is 2. `nth' counts the Mondays from the given date on: 1 is the
    // first Monday on or after 2017-07-14, which is the 17th, and 2 the one
    // after that, the 24th. A negative `nth' counts back: -1 is the last
    // Monday on or before the date, the 10th, and -2 the one before that,
    // the 3rd, i.e. the first Monday of that July.
    Integer month, dom;
    AutoPtr<ICalendarDate> first;
    EXPECT_EQ(NOERROR, cal->GetNthDayOfWeek(1, 2, date, first));
    EXPECT_EQ(NOERROR, first->GetMonth(month));
    EXPECT_EQ(7, month);
    EXPECT_EQ(NOERROR, first->GetDayOfMonth(dom));
    EXPECT_EQ(17, dom);

    AutoPtr<ICalendarDate> second;
    EXPECT_EQ(NOERROR, cal->GetNthDayOfWeek(2, 2, date, second));
    EXPECT_EQ(NOERROR, second->GetMonth(month));
    EXPECT_EQ(7, month);
    EXPECT_EQ(NOERROR, second->GetDayOfMonth(dom));
    EXPECT_EQ(24, dom);

    AutoPtr<ICalendarDate> last;
    EXPECT_EQ(NOERROR, cal->GetNthDayOfWeek(-1, 2, date, last));
    EXPECT_EQ(NOERROR, last->GetMonth(month));
    EXPECT_EQ(7, month);
    EXPECT_EQ(NOERROR, last->GetDayOfMonth(dom));
    EXPECT_EQ(10, dom);

    AutoPtr<ICalendarDate> firstOfMonth;
    EXPECT_EQ(NOERROR, cal->GetNthDayOfWeek(-2, 2, date, firstOfMonth));
    EXPECT_EQ(NOERROR, firstOfMonth->GetMonth(month));
    EXPECT_EQ(7, month);
    EXPECT_EQ(NOERROR, firstOfMonth->GetDayOfMonth(dom));
    EXPECT_EQ(3, dom);

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, cal->GetNthDayOfWeek(1, 2, nullptr, last));
}

//-------------------------------------------------------------------------
// CEra
//-------------------------------------------------------------------------

TEST(CCalendarCEraTest, AccessorsTest)
{
    AutoPtr<IEra> era;
    EXPECT_EQ(NOERROR, CEra::New(String("TestEra"), String("T.E."), kEraSince, true,
                                 IID_IEra, (IInterface**)&era));
    ASSERT_NE(nullptr, era.Get());

    String name, abbr;
    EXPECT_EQ(NOERROR, era->GetName(name));
    EXPECT_STREQ("TestEra", name.string());
    EXPECT_EQ(NOERROR, era->GetAbbreviation(abbr));
    EXPECT_STREQ("T.E.", abbr.string());

    // No localized name is provided yet: the name and the abbreviation the
    // era was built with come back whatever the locale is.
    String localeName, localeAbbr;
    EXPECT_EQ(NOERROR, era->GetDisplayName(nullptr, localeName));
    EXPECT_STREQ("TestEra", localeName.string());
    EXPECT_EQ(NOERROR, era->GetDiaplayAbbreviation(nullptr, localeAbbr));
    EXPECT_STREQ("T.E.", localeAbbr.string());

    Long since = 0;
    EXPECT_EQ(NOERROR, era->GetSince(nullptr, since));
    EXPECT_EQ(kEraSince, since);

    Boolean localTime = false;
    EXPECT_EQ(NOERROR, era->IsLocalTime(localTime));
    EXPECT_TRUE(localTime);

    // The date the era starts at is derived from `since' at construction time.
    AutoPtr<ICalendarDate> sinceDate;
    EXPECT_EQ(NOERROR, era->GetSinceDate(sinceDate));
    ASSERT_NE(nullptr, sinceDate.Get());
    Integer year;
    EXPECT_EQ(NOERROR, sinceDate->GetYear(year));
    EXPECT_EQ(2017, year);
}

TEST(CCalendarCEraTest, GetSinceOfAnEraThatIsNotLocalTimeTest)
{
    AutoPtr<IEra> era = NewEra(String("UtcEra"), String("U.E."), kEraSince, false);
    ASSERT_NE(nullptr, era.Get());

    Boolean localTime = true;
    EXPECT_EQ(NOERROR, era->IsLocalTime(localTime));
    EXPECT_FALSE(localTime);

    // An era that does not start at local time ignores the time zone.
    Long since = 0;
    EXPECT_EQ(NOERROR, era->GetSince(nullptr, since));
    EXPECT_EQ(kEraSince, since);
}

TEST(CCalendarCEraTest, EqualsAndGetHashCodeTest)
{
    AutoPtr<IEra> era = NewEra(String("TestEra"), String("T.E."), kEraSince, true);
    AutoPtr<IEra> same = NewEra(String("TestEra"), String("T.E."), kEraSince, true);
    AutoPtr<IEra> otherName = NewEra(String("OtherEra"), String("T.E."), kEraSince, true);
    AutoPtr<IEra> otherSince = NewEra(String("TestEra"), String("T.E."), 0LL, true);
    AutoPtr<IEra> otherLocalTime = NewEra(String("TestEra"), String("T.E."), kEraSince, false);
    ASSERT_NE(nullptr, era.Get());

    // Equals and GetHashCode are not part of IEra, they are reached through
    // IObject, which every coclass object implements.
    IObject* object = IObject::Probe(era);
    ASSERT_NE(nullptr, object);

    Boolean sameValue = false;
    EXPECT_EQ(NOERROR, object->Equals(same, sameValue));
    EXPECT_TRUE(sameValue);

    EXPECT_EQ(NOERROR, object->Equals(otherName, sameValue));
    EXPECT_FALSE(sameValue);
    EXPECT_EQ(NOERROR, object->Equals(otherSince, sameValue));
    EXPECT_FALSE(sameValue);
    EXPECT_EQ(NOERROR, object->Equals(otherLocalTime, sameValue));
    EXPECT_FALSE(sameValue);

    // Anything that is not an era is not equal either.
    EXPECT_EQ(NOERROR, object->Equals(nullptr, sameValue));
    EXPECT_FALSE(sameValue);
    EXPECT_EQ(NOERROR, object->Equals(CoreUtils::Box(String("TestEra")), sameValue));
    EXPECT_FALSE(sameValue);

    Long hash = 0, sameHash = 0;
    EXPECT_EQ(NOERROR, object->GetHashCode(hash));
    EXPECT_EQ(NOERROR, IObject::Probe(same)->GetHashCode(sameHash));
    EXPECT_EQ(hash, sameHash);
    EXPECT_TRUE(hash != 0);
}

//-------------------------------------------------------------------------
// CJulianCalendar
//-------------------------------------------------------------------------

TEST(CCalendarCJulianCalendarTest, NewAndGetNameTest)
{
    AutoPtr<IJulianCalendar> julian;
    EXPECT_EQ(NOERROR, CJulianCalendar::New(IID_IJulianCalendar, (IInterface**)&julian));
    ASSERT_NE(nullptr, julian.Get());

    ICalendarSystem* cal = ICalendarSystem::Probe(julian);
    ASSERT_NE(nullptr, cal);

    String name;
    EXPECT_EQ(NOERROR, cal->GetName(name));
    EXPECT_STREQ("julian", name.string());
}

TEST(CCalendarCJulianCalendarTest, IsLeapYearTest)
{
    AutoPtr<IJulianCalendar> julian;
    ASSERT_EQ(NOERROR, CJulianCalendar::New(IID_IJulianCalendar, (IInterface**)&julian));

    // Every multiple of four is a leap year in the Julian calendar, which is
    // why 1900 is one here while it is not in the Gregorian one.
    Boolean leapYear = false;
    EXPECT_EQ(NOERROR, julian->IsLeapYear(1900, leapYear));
    EXPECT_TRUE(leapYear);
    EXPECT_EQ(NOERROR, julian->IsLeapYear(2000, leapYear));
    EXPECT_TRUE(leapYear);
    EXPECT_EQ(NOERROR, julian->IsLeapYear(2016, leapYear));
    EXPECT_TRUE(leapYear);
    EXPECT_EQ(NOERROR, julian->IsLeapYear(2017, leapYear));
    EXPECT_FALSE(leapYear);
}

TEST(CCalendarCJulianCalendarTest, GetCalendarDateTest)
{
    AutoPtr<IJulianCalendar> julian;
    ASSERT_EQ(NOERROR, CJulianCalendar::New(IID_IJulianCalendar, (IInterface**)&julian));
    ICalendarSystem* cal = ICalendarSystem::Probe(julian);
    ASSERT_NE(nullptr, cal);

    AutoPtr<ICalendarDate> date;
    EXPECT_EQ(NOERROR, cal->NewCalendarDate(nullptr, date));
    ASSERT_NE(nullptr, date.Get());
    EXPECT_EQ(NOERROR, cal->GetCalendarDate(kMillis, (ICalendarDate*)date.Get()));

    // The Julian calendar is 13 days behind the Gregorian one in the 21st
    // century: 2017-07-14 Gregorian is 2017-07-01 Julian.
    Integer year, month, dom;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(2017, year);
    EXPECT_EQ(NOERROR, date->GetMonth(month));
    EXPECT_EQ(7, month);
    EXPECT_EQ(NOERROR, date->GetDayOfMonth(dom));
    EXPECT_EQ(1, dom);

    Boolean leapYear = true;
    EXPECT_EQ(NOERROR, date->IsLeapYear(leapYear));
    EXPECT_FALSE(leapYear);

    Long time = 0;
    EXPECT_EQ(NOERROR, cal->GetTime(date, &time));
    EXPECT_EQ(kMillis, time);
}

TEST(CCalendarCJulianCalendarTest, GetErasAndSetEraTest)
{
    AutoPtr<IJulianCalendar> julian;
    ASSERT_EQ(NOERROR, CJulianCalendar::New(IID_IJulianCalendar, (IInterface**)&julian));
    ICalendarSystem* cal = ICalendarSystem::Probe(julian);
    ASSERT_NE(nullptr, cal);

    Array<IEra*> eras;
    Array<IEra*>* erasHeld = nullptr;
    EXPECT_EQ(NOERROR, cal->GetEras(&erasHeld));
    if (nullptr != erasHeld) { eras = *erasHeld; delete erasHeld; }
    ASSERT_EQ(2, eras.GetLength());

    String name, abbr;
    EXPECT_EQ(NOERROR, eras[0]->GetName(name));
    EXPECT_STREQ("BeforeCommonEra", name.string());
    EXPECT_EQ(NOERROR, eras[0]->GetAbbreviation(abbr));
    EXPECT_STREQ("B.C.E.", abbr.string());
    Boolean localTime = true;
    EXPECT_EQ(NOERROR, eras[0]->IsLocalTime(localTime));
    EXPECT_FALSE(localTime);

    EXPECT_EQ(NOERROR, eras[1]->GetName(name));
    EXPECT_STREQ("CommonEra", name.string());
    EXPECT_EQ(NOERROR, eras[1]->GetAbbreviation(abbr));
    EXPECT_STREQ("C.E.", abbr.string());
    EXPECT_EQ(NOERROR, eras[1]->IsLocalTime(localTime));
    EXPECT_TRUE(localTime);

    // The eras can be asked for by name as well.
    AutoPtr<IEra> era;
    EXPECT_EQ(NOERROR, cal->GetEra(String("CommonEra"), era));
    EXPECT_EQ(eras[1], era.Get());

    // A date of the Julian calendar accepts either of the two eras only.
    AutoPtr<ICalendarDate> date;
    EXPECT_EQ(NOERROR, cal->NewCalendarDate(nullptr, date));
    EXPECT_EQ(NOERROR, date->SetEra(eras[1]));
    AutoPtr<IEra> dateEra;
    EXPECT_EQ(NOERROR, date->GetEra(dateEra));
    EXPECT_EQ(eras[1], dateEra.Get());
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, date->SetEra(nullptr));
}

//-------------------------------------------------------------------------
// CLocalGregorianCalendar
//-------------------------------------------------------------------------

static AutoPtr<ILocalGregorianCalendar> NewLocalGregorianCalendar(
    /* [out] */ Array<IEra*>& eras,
    /* [out] */ AutoPtr<IEra>& firstEra,
    /* [out] */ AutoPtr<IEra>& secondEra)
{
    firstEra = NewEra(String("FirstEra"), String("F.E."), kEraSince, true);
    secondEra = NewEra(String("SecondEra"), String("S.E."), kMillis + 86400000LL, false);
    eras = Array<IEra*>(2);
    eras.Set(0, firstEra);
    eras.Set(1, secondEra);

    AutoPtr<ILocalGregorianCalendar> calendar;
    CLocalGregorianCalendar::New(String("test"), eras, IID_ILocalGregorianCalendar,
                                 (IInterface**)&calendar);
    return calendar;
}

TEST(CCalendarCLocalGregorianCalendarTest, NewAndGetNameTest)
{
    Array<IEra*> eras;
    AutoPtr<IEra> firstEra, secondEra;
    AutoPtr<ILocalGregorianCalendar> lgcal =
        NewLocalGregorianCalendar(eras, firstEra, secondEra);
    ASSERT_NE(nullptr, lgcal.Get());

    ICalendarSystem* cal = ICalendarSystem::Probe(lgcal);
    ASSERT_NE(nullptr, cal);

    String name;
    EXPECT_EQ(NOERROR, cal->GetName(name));
    EXPECT_STREQ("test", name.string());

    Array<IEra*> calendarEras;
    Array<IEra*>* calendarErasHeld = nullptr;
    EXPECT_EQ(NOERROR, cal->GetEras(&calendarErasHeld));
    if (nullptr != calendarErasHeld) { calendarEras = *calendarErasHeld; delete calendarErasHeld; }
    ASSERT_EQ(2, calendarEras.GetLength());
    EXPECT_EQ(firstEra.Get(), calendarEras[0]);
    EXPECT_EQ(secondEra.Get(), calendarEras[1]);

    AutoPtr<IEra> era;
    EXPECT_EQ(NOERROR, cal->GetEra(String("SecondEra"), era));
    EXPECT_EQ(secondEra.Get(), era.Get());
}

TEST(CCalendarCLocalGregorianCalendarTest, IsLeapYearTest)
{
    Array<IEra*> eras;
    AutoPtr<IEra> firstEra, secondEra;
    AutoPtr<ILocalGregorianCalendar> lgcal =
        NewLocalGregorianCalendar(eras, firstEra, secondEra);
    ASSERT_NE(nullptr, lgcal.Get());

    // The Gregorian rule applies: 1900 is not a leap year, 2000 is.
    Boolean leapYear = false;
    EXPECT_EQ(NOERROR, lgcal->IsLeapYear(1900, leapYear));
    EXPECT_FALSE(leapYear);
    EXPECT_EQ(NOERROR, lgcal->IsLeapYear(2000, leapYear));
    EXPECT_TRUE(leapYear);
    EXPECT_EQ(NOERROR, lgcal->IsLeapYear(2016, leapYear));
    EXPECT_TRUE(leapYear);

    // Without an era the year is taken as a Gregorian one.
    EXPECT_EQ(NOERROR, lgcal->IsLeapYear(nullptr, 2016, leapYear));
    EXPECT_TRUE(leapYear);

    // With an era the year counts from the year the era starts at: the first
    // era starts in 2017, so its year 32 is 2048, a leap year.
    EXPECT_EQ(NOERROR, lgcal->IsLeapYear(firstEra, 32, leapYear));
    EXPECT_TRUE(leapYear);
    EXPECT_EQ(NOERROR, lgcal->IsLeapYear(firstEra, 1, leapYear));
    EXPECT_FALSE(leapYear);
}

TEST(CCalendarCLocalGregorianCalendarTest, GetCalendarDateTest)
{
    Array<IEra*> eras;
    AutoPtr<IEra> firstEra, secondEra;
    AutoPtr<ILocalGregorianCalendar> lgcal =
        NewLocalGregorianCalendar(eras, firstEra, secondEra);
    ASSERT_NE(nullptr, lgcal.Get());
    ICalendarSystem* cal = ICalendarSystem::Probe(lgcal);
    ASSERT_NE(nullptr, cal);

    AutoPtr<ICalendarDate> date;
    EXPECT_EQ(NOERROR, cal->NewCalendarDate(nullptr, date));
    ASSERT_NE(nullptr, date.Get());
    EXPECT_EQ(NOERROR, cal->GetCalendarDate(kMillis, (ICalendarDate*)date.Get()));

    // 2017-07-14 falls into the first era, which starts in 2017, so it is the
    // first year of that era.
    AutoPtr<IEra> era;
    EXPECT_EQ(NOERROR, date->GetEra(era));
    EXPECT_EQ(firstEra.Get(), era.Get());

    Integer year, month, dom;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(1, year);
    EXPECT_EQ(NOERROR, date->GetMonth(month));
    EXPECT_EQ(7, month);
    EXPECT_EQ(NOERROR, date->GetDayOfMonth(dom));
    EXPECT_EQ(14, dom);
}

TEST(CCalendarCLocalGregorianCalendarTest, GetCalendarDateBeforeAnyEraTest)
{
    Array<IEra*> eras;
    AutoPtr<IEra> firstEra, secondEra;
    AutoPtr<ILocalGregorianCalendar> lgcal =
        NewLocalGregorianCalendar(eras, firstEra, secondEra);
    ASSERT_NE(nullptr, lgcal.Get());
    ICalendarSystem* cal = ICalendarSystem::Probe(lgcal);
    ASSERT_NE(nullptr, cal);

    AutoPtr<ICalendarDate> date;
    EXPECT_EQ(NOERROR, cal->NewCalendarDate(nullptr, date));
    EXPECT_EQ(NOERROR, cal->GetCalendarDate(kMillisBeforeEras, (ICalendarDate*)date.Get()));

    // The instant is before the first era starts, so the date has no era and
    // counts the years the Gregorian way.
    AutoPtr<IEra> era;
    EXPECT_EQ(NOERROR, date->GetEra(era));
    EXPECT_EQ(nullptr, era.Get());

    Integer year;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(2016, year);
}

static Integer GetField(
    /* [in] */ ICalendar* calendar,
    /* [in] */ Integer field)
{
    Integer value = 0;
    EXPECT_EQ(NOERROR, calendar->Get(field, value));
    return value;
}

TEST(CalendarTest, TestTheCalendarThatIsAnsweredForEveryone)
{
    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(&calendar));
    ASSERT_TRUE(calendar != nullptr);

    // The calendar that is answered is the Gregorian one, and it is a
    // lenient one.
    String type;
    EXPECT_EQ(NOERROR, calendar->GetCalendarType(type));
    EXPECT_STREQ("gregory", type.string());

    Boolean lenient = false;
    EXPECT_EQ(NOERROR, calendar->IsLenient(lenient));
    EXPECT_TRUE(lenient);

    // The week of it begins on a day that is one of the seven.
    Integer first = -1;
    EXPECT_EQ(NOERROR, calendar->GetFirstDayOfWeek(first));
    EXPECT_TRUE(first >= ICalendar::SUNDAY && first <= ICalendar::SATURDAY);

    // The moment it stands for is one that is not before itself, and not
    // after itself either.
    Boolean result = true;
    EXPECT_EQ(NOERROR, calendar->Before(calendar, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, calendar->After(calendar, result));
    EXPECT_FALSE(result);
}

TEST(CalendarTest, TestTheFieldsThatAreSetAndReadBack)
{
    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(&calendar));
    ASSERT_TRUE(calendar != nullptr);

    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::MARCH, 15, 12, 30, 45));

    // Every field that was given a value is read back out of it, and the
    // day of the week is read out of the date as well.
    Integer value;
    EXPECT_EQ(NOERROR, calendar->Get(ICalendar::YEAR, value));
    EXPECT_EQ(2026, value);
    EXPECT_EQ(NOERROR, calendar->Get(ICalendar::MONTH, value));
    EXPECT_EQ(ICalendar::MARCH, value);
    EXPECT_EQ(NOERROR, calendar->Get(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(15, value);
    EXPECT_EQ(NOERROR, calendar->Get(ICalendar::HOUR_OF_DAY, value));
    EXPECT_EQ(12, value);
    EXPECT_EQ(NOERROR, calendar->Get(ICalendar::MINUTE, value));
    EXPECT_EQ(30, value);
    EXPECT_EQ(NOERROR, calendar->Get(ICalendar::SECOND, value));
    EXPECT_EQ(45, value);

    // The month of March is the third one of the year, and the day of the
    // month is the seventy-fourth day of it.
    EXPECT_EQ(NOERROR, calendar->Get(ICalendar::DAY_OF_YEAR, value));
    EXPECT_EQ(74, value);
}

TEST(CalendarTest, TestTheMomentThatIsReadAndWrittenAsADate)
{
    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(&calendar));
    ASSERT_TRUE(calendar != nullptr);
    EXPECT_EQ(NOERROR, calendar->SetTimeInMillis(1465824388653LL));

    AutoPtr<IDate> date;
    EXPECT_EQ(NOERROR, calendar->GetTime(date));
    ASSERT_TRUE(date != nullptr);

    // The moment that is read out of one calendar is the one that is read
    // back into another one.
    AutoPtr<ICalendar> other;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(&other));
    ASSERT_TRUE(other != nullptr);
    EXPECT_EQ(NOERROR, other->SetTime(date));

    Long thisTime = -1, otherTime = -1;
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(thisTime));
    EXPECT_EQ(NOERROR, other->GetTimeInMillis(otherTime));
    EXPECT_EQ(1465824388653LL, otherTime);
    EXPECT_EQ(thisTime, otherTime);
}

TEST(CalendarTest, TestTheCloneStandsForItsOwnMoment)
{
    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(&calendar));
    ASSERT_TRUE(calendar != nullptr);
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JUNE, 15));

    AutoPtr<ICalendar> clone;
    EXPECT_EQ(NOERROR, ICloneable::Probe(calendar)->Clone(IID_ICalendar,
            (IInterface**)&clone));
    ASSERT_TRUE(clone != nullptr);

    // The clone is the same moment as the one it was made of.
    Long thisTime = -1, cloneTime = -1;
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(thisTime));
    EXPECT_EQ(NOERROR, clone->GetTimeInMillis(cloneTime));
    EXPECT_EQ(thisTime, cloneTime);

    // It is its own calendar: what is added to it is not added to the one
    // it was made of.
    EXPECT_EQ(NOERROR, clone->Add(ICalendar::DAY_OF_MONTH, 1));
    EXPECT_EQ(NOERROR, clone->GetTimeInMillis(cloneTime));
    EXPECT_EQ(thisTime + 86400000LL, cloneTime);

    Boolean result = true;
    EXPECT_EQ(NOERROR, clone->After(calendar, result));
    EXPECT_TRUE(result);
}

TEST(CalendarTest, TestTheWeekOfTheYearAndTheYearOfTheWeek)
{
    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(&calendar));
    ASSERT_TRUE(calendar != nullptr);

    // The Gregorian calendar is one that a week date is asked of.
    Boolean supported = false;
    EXPECT_EQ(NOERROR, calendar->IsWeekDateSupported(supported));
    EXPECT_TRUE(supported);

    // The week begins on the Sunday, and one day of the year is enough
    // for a week to be the first week of it.
    EXPECT_EQ(NOERROR, calendar->SetFirstDayOfWeek(ICalendar::SUNDAY));
    EXPECT_EQ(NOERROR, calendar->SetMinimalDaysInFirstWeek(1));
    EXPECT_EQ(NOERROR, calendar->Set(2026, ICalendar::JANUARY, 1));

    EXPECT_EQ(1, GetField(calendar, ICalendar::WEEK_OF_YEAR));

    Integer weekYear = -1;
    EXPECT_EQ(NOERROR, calendar->GetWeekYear(weekYear));
    EXPECT_EQ(2026, weekYear);

    // The year holds two and fifty weeks, or three and fifty of them.
    Integer weeks = -1;
    EXPECT_EQ(NOERROR, calendar->GetWeeksInWeekYear(weeks));
    EXPECT_TRUE(weeks == 52 || weeks == 53) << weeks;
}

TEST(CalendarTest, TestTheWeekDateThatIsAskedFor)
{
    AutoPtr<ICalendar> calendar;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(&calendar));
    ASSERT_TRUE(calendar != nullptr);

    // A day of a week of a year is asked for, and it is read back out of
    // the fields of the calendar.
    EXPECT_EQ(NOERROR, calendar->SetWeekDate(2026, 10, ICalendar::THURSDAY));
    EXPECT_EQ(2026, GetField(calendar, ICalendar::YEAR));
    EXPECT_EQ(10, GetField(calendar, ICalendar::WEEK_OF_YEAR));
    EXPECT_EQ(ICalendar::THURSDAY, GetField(calendar, ICalendar::DAY_OF_WEEK));

    // A week that is not a week of the year is one that a calendar that is
    // not lenient does not read a date out of.
    EXPECT_EQ(NOERROR, calendar->SetLenient(false));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->SetWeekDate(2026, 0, ICalendar::THURSDAY));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->SetWeekDate(2026, 54, ICalendar::THURSDAY));
}


//--------------------------------------------------------------------------
// The Calendar that every test below asks for is a Gregorian one that stands
// in Greenwich and reads English: the answers do not wander with the zone or
// the language of the machine that runs them.
//--------------------------------------------------------------------------

static AutoPtr<ITimeZone> ZoneOfGmt()
{
    AutoPtr<ITimeZone> zone;
    TimeZone::GetTimeZone(String("GMT"), &zone);
    return zone;
}

static AutoPtr<ILocale> LocaleOfUs()
{
    AutoPtr<ILocale> locale;
    LocaleFactory::GetUS(&locale);
    return locale;
}

static AutoPtr<ICalendar> NewCalendar()
{
    AutoPtr<ICalendar> calendar;
    CalendarFactory::GetInstance(ZoneOfGmt(), LocaleOfUs(), &calendar);
    return calendar;
}

/**
 * The zone of the machine is what a calendar made without one stands in, and
 * two of these tests ask about Greenwich - so that is what is made the default
 * for them. A machine whose own zone is New York answers "the same zone" to
 * both of them otherwise. Putting nullptr back afterwards means "the zone of
 * the machine again".
 */
static void MakeTheDefaultZoneGreenwich()
{
    AutoPtr<ITimeZone> greenwich;
    TimeZone::GetTimeZone(String("GMT"), &greenwich);
    ASSERT_NE(nullptr, greenwich.Get());
    ASSERT_EQ(NOERROR, TimeZone::SetDefault(greenwich));
}

static AutoPtr<ICalendar> NewCalendarOn(
    /* [in] */ Integer year,
    /* [in] */ Integer month,
    /* [in] */ Integer dayOfMonth)
{
    AutoPtr<ICalendar> calendar = NewCalendar();
    if (nullptr != calendar) {
        calendar->Clear();
        calendar->Set(year, month, dayOfMonth);
    }
    return calendar;
}

/**
 * The bounds that are answered for every field: the least and the greatest
 * value that the field is ever given, and the least and the greatest of the
 * greatest and the least that a date ever answers for it.
 */
TEST(CalendarTest, TestTheBoundsThatAreAnsweredForTheFields)
{
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, calendar.Get());

    // The bounds as the calendar of a machine answers them, which are the
    // ones of a Gregorian calendar with the cutover of 1582.
    static const Integer ERA_MIN = 0, ERA_MAX = 1, ERA_LEAST_MAX = 1, ERA_GREATEST_MIN = 0;
    static const Integer YEAR_MIN = 1, YEAR_MAX = 292278994, YEAR_LEAST_MAX = 292269054;
    static const Integer MONTH_MIN = 0, MONTH_MAX = 11, MONTH_LEAST_MAX = 11;
    static const Integer WOY_MIN = 1, WOY_MAX = 53, WOY_LEAST_MAX = 50;
    static const Integer WOM_MIN = 0, WOM_MAX = 6, WOM_LEAST_MAX = 3;
    static const Integer DOM_MIN = 1, DOM_MAX = 31, DOM_LEAST_MAX = 28;
    static const Integer DOY_MIN = 1, DOY_MAX = 366, DOY_LEAST_MAX = 355;
    static const Integer DOW_MIN = 1, DOW_MAX = 7, DOW_LEAST_MAX = 7;
    static const Integer DOWIM_MIN = 1, DOWIM_MAX = 6, DOWIM_LEAST_MAX = 3;
    static const Integer AMPM_MIN = 0, AMPM_MAX = 1, AMPM_LEAST_MAX = 1;
    static const Integer HOUR_MIN = 0, HOUR_MAX = 11, HOUR_LEAST_MAX = 11;
    static const Integer HOD_MIN = 0, HOD_MAX = 23, HOD_LEAST_MAX = 23;
    static const Integer ONE_HOUR = 3600000;
    static const Integer ZONE_MIN = -13 * ONE_HOUR, ZONE_MAX = 14 * ONE_HOUR;
    static const Integer DST_MAX = 2 * ONE_HOUR, DST_LEAST_MAX = 20 * 60000;

    struct Bound {
        Integer field, min, max, leastMax, greatestMin;
    };
    static const Bound bound[] = {
        { ICalendar::ERA, ERA_MIN, ERA_MAX, ERA_LEAST_MAX, ERA_GREATEST_MIN },
        { ICalendar::YEAR, YEAR_MIN, YEAR_MAX, YEAR_LEAST_MAX, YEAR_MIN },
        { ICalendar::MONTH, MONTH_MIN, MONTH_MAX, MONTH_LEAST_MAX, MONTH_MIN },
        { ICalendar::WEEK_OF_YEAR, WOY_MIN, WOY_MAX, WOY_LEAST_MAX, WOY_MIN },
        { ICalendar::WEEK_OF_MONTH, WOM_MIN, WOM_MAX, WOM_LEAST_MAX, WOM_MIN },
        { ICalendar::DAY_OF_MONTH, DOM_MIN, DOM_MAX, DOM_LEAST_MAX, DOM_MIN },
        { ICalendar::DAY_OF_YEAR, DOY_MIN, DOY_MAX, DOY_LEAST_MAX, DOY_MIN },
        { ICalendar::DAY_OF_WEEK, DOW_MIN, DOW_MAX, DOW_LEAST_MAX, DOW_MIN },
        { ICalendar::DAY_OF_WEEK_IN_MONTH, DOWIM_MIN, DOWIM_MAX, DOWIM_LEAST_MAX, DOWIM_MIN },
        { ICalendar::AM_PM, AMPM_MIN, AMPM_MAX, AMPM_LEAST_MAX, AMPM_MIN },
        { ICalendar::HOUR, HOUR_MIN, HOUR_MAX, HOUR_LEAST_MAX, HOUR_MIN },
        { ICalendar::HOUR_OF_DAY, HOD_MIN, HOD_MAX, HOD_LEAST_MAX, HOD_MIN },
        { ICalendar::MINUTE, 0, 59, 59, 0 },
        { ICalendar::SECOND, 0, 59, 59, 0 },
        { ICalendar::MILLISECOND, 0, 999, 999, 0 },
        { ICalendar::ZONE_OFFSET, ZONE_MIN, ZONE_MAX, ZONE_MAX, ZONE_MIN },
        { ICalendar::DST_OFFSET, 0, DST_MAX, DST_LEAST_MAX, 0 },
    };

    for (Integer i = 0; i < ICalendar::FIELD_COUNT; i++) {
        EXPECT_EQ(i, bound[i].field);
        Integer value = -1;
        EXPECT_EQ(NOERROR, calendar->GetMinimum(bound[i].field, value)) << i;
        EXPECT_EQ(bound[i].min, value) << i;
        EXPECT_EQ(NOERROR, calendar->GetMaximum(bound[i].field, value)) << i;
        EXPECT_EQ(bound[i].max, value) << i;
        EXPECT_EQ(NOERROR, calendar->GetLeastMaximum(bound[i].field, value)) << i;
        EXPECT_EQ(bound[i].leastMax, value) << i;
        EXPECT_EQ(NOERROR, calendar->GetGreatestMinimum(bound[i].field, value)) << i;
        EXPECT_EQ(bound[i].greatestMin, value) << i;
    }

    // A field that is not a field of a calendar is not answered at all.
    Integer value = -1;
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              calendar->GetMinimum(ICalendar::FIELD_COUNT, value));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              calendar->GetMaximum(-1, value));
}

/**
 * The bounds that a date answers for its own fields: the month of February is
 * twenty-nine days long in a year that is a leap one and twenty-eight in one
 * that is not, and the year is three hundred and sixty-six days long or three
 * hundred and sixty and five of them.
 */
TEST(CalendarTest, TestTheBoundsThatAreAnsweredForADate)
{
    // 2024 is a leap year, 2023 is not one.
    AutoPtr<ICalendar> leap = NewCalendarOn(2024, ICalendar::FEBRUARY, 15);
    AutoPtr<ICalendar> common = NewCalendarOn(2023, ICalendar::FEBRUARY, 15);
    ASSERT_NE(nullptr, leap.Get());
    ASSERT_NE(nullptr, common.Get());

    Integer value = -1;
    EXPECT_EQ(NOERROR, leap->GetActualMaximum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(29, value);
    EXPECT_EQ(NOERROR, common->GetActualMaximum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(28, value);

    EXPECT_EQ(NOERROR, leap->GetActualMaximum(ICalendar::DAY_OF_YEAR, value));
    EXPECT_EQ(366, value);
    EXPECT_EQ(NOERROR, common->GetActualMaximum(ICalendar::DAY_OF_YEAR, value));
    EXPECT_EQ(365, value);

    // February is the last month but ten of the year, and the last week of it
    // is the fifth one.
    EXPECT_EQ(NOERROR, leap->GetActualMaximum(ICalendar::MONTH, value));
    EXPECT_EQ(ICalendar::DECEMBER, value);
    EXPECT_EQ(NOERROR, leap->GetActualMaximum(ICalendar::WEEK_OF_MONTH, value));
    EXPECT_EQ(5, value);
    EXPECT_EQ(NOERROR, leap->GetActualMaximum(ICalendar::DAY_OF_WEEK_IN_MONTH, value));
    EXPECT_EQ(5, value);
    EXPECT_EQ(NOERROR, leap->GetActualMaximum(ICalendar::WEEK_OF_YEAR, value));
    EXPECT_EQ(52, value);

    // The least of what is answered for a date is the least of the field: the
    // first day of the month, the first week of the year, the first month.
    EXPECT_EQ(NOERROR, leap->GetActualMinimum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(1, value);
    EXPECT_EQ(NOERROR, leap->GetActualMinimum(ICalendar::DAY_OF_YEAR, value));
    EXPECT_EQ(1, value);
    EXPECT_EQ(NOERROR, leap->GetActualMinimum(ICalendar::WEEK_OF_MONTH, value));
    EXPECT_EQ(0, value);
    EXPECT_EQ(NOERROR, leap->GetActualMinimum(ICalendar::MONTH, value));
    EXPECT_EQ(ICalendar::JANUARY, value);

    // A month of thirty days and one of thirty and one of them.
    AutoPtr<ICalendar> april = NewCalendarOn(2026, ICalendar::APRIL, 15);
    AutoPtr<ICalendar> january = NewCalendarOn(2026, ICalendar::JANUARY, 15);
    ASSERT_NE(nullptr, april.Get());
    ASSERT_NE(nullptr, january.Get());
    EXPECT_EQ(NOERROR, april->GetActualMaximum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(30, value);
    EXPECT_EQ(NOERROR, january->GetActualMaximum(ICalendar::DAY_OF_MONTH, value));
    EXPECT_EQ(31, value);

    // A field that is not one of a calendar is not answered for a date
    // either.
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              leap->GetActualMaximum(ICalendar::FIELD_COUNT, value));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              leap->GetActualMinimum(-1, value));
}

/**
 * The name that is shown for a field: the month of March is written at length
 * and written shortly, and so are the day of the week, the era and the half
 * of the day.
 */
TEST(CalendarTest, TestTheNameThatIsShownForAField)
{
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, calendar.Get());
    // The fifteenth of March of the year of 2026 is a Sunday, and the hour
    // that is put on it is one of the afternoon.
    EXPECT_EQ(NOERROR, calendar->Set(ICalendar::HOUR_OF_DAY, 13));

    AutoPtr<ILocale> us = LocaleOfUs();
    ASSERT_NE(nullptr, us.Get());
    String name;

    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::MONTH, ICalendar::LONG, us, name));
    EXPECT_STREQ("March", name.string());
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::MONTH, ICalendar::SHORT, us, name));
    EXPECT_STREQ("Mar", name.string());
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::DAY_OF_WEEK, ICalendar::LONG, us, name));
    EXPECT_STREQ("Sunday", name.string());
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::DAY_OF_WEEK, ICalendar::SHORT, us, name));
    EXPECT_STREQ("Sun", name.string());
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::ERA, ICalendar::LONG, us, name));
    EXPECT_STREQ("AD", name.string());
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::ERA, ICalendar::SHORT, us, name));
    EXPECT_STREQ("AD", name.string());
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::AM_PM, ICalendar::LONG, us, name));
    EXPECT_STREQ("PM", name.string());
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::AM_PM, ICalendar::SHORT, us, name));
    EXPECT_STREQ("PM", name.string());

    // A field that no name is shown for is answered with nothing at all.
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::YEAR, ICalendar::SHORT, us, name));
    EXPECT_TRUE(name.IsNull());
    EXPECT_EQ(NOERROR, calendar->GetDisplayName(ICalendar::HOUR, ICalendar::SHORT, us, name));
    EXPECT_TRUE(name.IsNull());
}

/**
 * The styles and the fields that are refused: a style that is not one of the
 * four that are written, a style of three, and a field that is not a field of
 * a calendar are all answered with the exception of an argument that is not
 * lawful, and a language that is nothing is answered with the exception of a
 * pointer that is nothing.
 */
TEST(CalendarTest, TestTheNamesThatAreRefused)
{
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, calendar.Get());
    AutoPtr<ILocale> us = LocaleOfUs();
    ASSERT_NE(nullptr, us.Get());

    String name;
    // Nothing and every style at once are not styles that a name is written
    // in; three is not one of them either, and five is past the last of them.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayName(ICalendar::MONTH, ICalendar::ALL_STYLES, us, name));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayName(ICalendar::MONTH, 0, us, name));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayName(ICalendar::MONTH, 3, us, name));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayName(ICalendar::MONTH, 5, us, name));

    // A field that is not one of the fields of a calendar, and one that is
    // before the first of them, are not answered.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayName(ICalendar::FIELD_COUNT, ICalendar::SHORT, us, name));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayName(-1, ICalendar::SHORT, us, name));

    // A language that is nothing is answered with the exception of a pointer
    // that is nothing.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              calendar->GetDisplayName(ICalendar::MONTH, ICalendar::SHORT, nullptr, name));

    // The whole of the names is asked of the very same things, and is
    // answered in the very same way.
    AutoPtr<IMap> names;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayNames(ICalendar::MONTH, 3, us, names));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayNames(ICalendar::FIELD_COUNT, ICalendar::ALL_STYLES, us, names));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              calendar->GetDisplayNames(-1, ICalendar::ALL_STYLES, us, names));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              calendar->GetDisplayNames(ICalendar::MONTH, ICalendar::ALL_STYLES, nullptr, names));
}

/**
 * All the names that are shown for a field: every name is answered with the
 * number of the value that it is the name of.
 */
TEST(CalendarTest, TestAllTheNamesThatAreShownForAField)
{
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, calendar.Get());
    AutoPtr<ILocale> us = LocaleOfUs();
    ASSERT_NE(nullptr, us.Get());

    // Every style of the month at once: the name that is written at length
    // and the one that is written shortly are both answered, and both of them
    // are answered with the number of the month that they are the name of.
    AutoPtr<IMap> names;
    EXPECT_EQ(NOERROR, calendar->GetDisplayNames(ICalendar::MONTH, ICalendar::ALL_STYLES,
                                                 us, names));
    ASSERT_NE(nullptr, names.Get());
    AutoPtr<IInterface> v;
    names->Get(CoreUtils::Box(String("March")), v);
    ASSERT_NE(nullptr, v.Get());
    EXPECT_EQ(ICalendar::MARCH, CoreUtils::Unbox(IInteger::Probe(v)));
    v = nullptr;
    names->Get(CoreUtils::Box(String("Mar")), v);
    ASSERT_NE(nullptr, v.Get());
    EXPECT_EQ(ICalendar::MARCH, CoreUtils::Unbox(IInteger::Probe(v)));

    // The days of the week that are written shortly: seven of them, and the
    // name of each of them is answered with the day that it is the name of.
    AutoPtr<IMap> weekdays;
    EXPECT_EQ(NOERROR, calendar->GetDisplayNames(ICalendar::DAY_OF_WEEK, ICalendar::SHORT,
                                                 us, weekdays));
    ASSERT_NE(nullptr, weekdays.Get());
    Integer size = -1;
    EXPECT_EQ(NOERROR, weekdays->GetSize(size));
    EXPECT_EQ(7, size);
    static const char* const day[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    for (Integer i = 0; i < 7; i++) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, weekdays->Get(CoreUtils::Box(String(day[i])), value)) << i;
        ASSERT_NE(nullptr, value.Get()) << i;
        EXPECT_EQ(ICalendar::SUNDAY + i, CoreUtils::Unbox(IInteger::Probe(value))) << i;
    }

    // The two halves of the day.
    AutoPtr<IMap> halves;
    EXPECT_EQ(NOERROR, calendar->GetDisplayNames(ICalendar::AM_PM, ICalendar::ALL_STYLES,
                                                 us, halves));
    ASSERT_NE(nullptr, halves.Get());
    AutoPtr<IInterface> am, pm;
    EXPECT_EQ(NOERROR, halves->Get(CoreUtils::Box(String("AM")), am));
    ASSERT_NE(nullptr, am.Get());
    EXPECT_EQ(ICalendar::AM, CoreUtils::Unbox(IInteger::Probe(am)));
    EXPECT_EQ(NOERROR, halves->Get(CoreUtils::Box(String("PM")), pm));
    ASSERT_NE(nullptr, pm.Get());
    EXPECT_EQ(ICalendar::PM, CoreUtils::Unbox(IInteger::Probe(pm)));

    // A field that no name is shown for is answered with nothing at all.
    AutoPtr<IMap> none;
    EXPECT_EQ(NOERROR, calendar->GetDisplayNames(ICalendar::YEAR, ICalendar::SHORT, us, none));
    EXPECT_EQ(nullptr, none.Get());
}

/**
 * The rolling of a field: it stays inside of the field that is rolled, and it
 * is the larger fields that are left alone.
 */
TEST(CalendarTest, TestTheRollThatStaysInItsField)
{
    // The one and thirtieth of January rolled a month on is the eight and
    // twentieth of February, for the year of 2026 is not a leap one.
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::JANUARY, 31);
    ASSERT_NE(nullptr, calendar.Get());
    EXPECT_EQ(NOERROR, calendar->Roll(ICalendar::MONTH, 1));
    EXPECT_EQ(ICalendar::FEBRUARY, GetField(calendar, ICalendar::MONTH));
    EXPECT_EQ(28, GetField(calendar, ICalendar::DAY_OF_MONTH));
    EXPECT_EQ(2026, GetField(calendar, ICalendar::YEAR));

    // The first of March rolled a day back is the one and thirtieth of March.
    AutoPtr<ICalendar> back = NewCalendarOn(2026, ICalendar::MARCH, 1);
    ASSERT_NE(nullptr, back.Get());
    EXPECT_EQ(NOERROR, back->Roll(ICalendar::DAY_OF_MONTH, -1));
    EXPECT_EQ(ICalendar::MARCH, GetField(back, ICalendar::MONTH));
    EXPECT_EQ(31, GetField(back, ICalendar::DAY_OF_MONTH));

    // Twelve months is a whole turn of the year, so the month is the one it
    // was, and thirteen of them backwards is one month back.
    AutoPtr<ICalendar> whole = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, whole.Get());
    EXPECT_EQ(NOERROR, whole->Roll(ICalendar::MONTH, 12));
    EXPECT_EQ(ICalendar::MARCH, GetField(whole, ICalendar::MONTH));
    EXPECT_EQ(NOERROR, whole->Roll(ICalendar::MONTH, -13));
    EXPECT_EQ(ICalendar::FEBRUARY, GetField(whole, ICalendar::MONTH));

    // The one and thirtieth of January rolled eleven months on is the one and
    // thirtieth of December: the day of the month is not the one that is
    // changed.
    AutoPtr<ICalendar> eleven = NewCalendarOn(2026, ICalendar::JANUARY, 31);
    ASSERT_NE(nullptr, eleven.Get());
    EXPECT_EQ(NOERROR, eleven->Roll(ICalendar::MONTH, 11));
    EXPECT_EQ(ICalendar::DECEMBER, GetField(eleven, ICalendar::MONTH));
    EXPECT_EQ(31, GetField(eleven, ICalendar::DAY_OF_MONTH));

    // An hour that is rolled back stays in the half of the day that it is in.
    AutoPtr<ICalendar> hour = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, hour.Get());
    EXPECT_EQ(NOERROR, hour->Set(ICalendar::HOUR_OF_DAY, 10));
    EXPECT_EQ(NOERROR, hour->Roll(ICalendar::HOUR, -1));
    EXPECT_EQ(9, GetField(hour, ICalendar::HOUR));
    EXPECT_EQ(ICalendar::AM, GetField(hour, ICalendar::AM_PM));

    // Nothing is rolled when there is nothing to roll, and a field that is
    // not one of the fields of a calendar is not rolled either, but it is not
    // answered with an exception when there is nothing to roll on it.
    AutoPtr<ICalendar> nothing = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, nothing.Get());
    EXPECT_EQ(NOERROR, nothing->Roll(ICalendar::DAY_OF_MONTH, 0));
    EXPECT_EQ(15, GetField(nothing, ICalendar::DAY_OF_MONTH));
    EXPECT_EQ(NOERROR, nothing->Roll(ICalendar::FIELD_COUNT, 0));

    // The offset of the zone and the one of the daylight saving are not
    // fields that are rolled, and neither is a field that is before the
    // first of them.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, nothing->Roll(ICalendar::ZONE_OFFSET, 1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, nothing->Roll(ICalendar::DST_OFFSET, 1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, nothing->Roll(-1, 1));
}

/**
 * A field that is cleared is one that is not set: it is answered as the
 * moment of the epoch once the calendar is asked for it again.
 */
TEST(CalendarTest, TestTheFieldThatIsCleared)
{
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, calendar.Get());

    Boolean set = false;
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::YEAR, set));
    EXPECT_TRUE(set);
    EXPECT_EQ(NOERROR, calendar->Clear(ICalendar::YEAR));
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::YEAR, set));
    EXPECT_FALSE(set);
    // The year that is read out of a calendar that has no year is the one of
    // the epoch, and asking for it is what sets it again.
    EXPECT_EQ(1970, GetField(calendar, ICalendar::YEAR));
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::YEAR, set));
    EXPECT_TRUE(set);

    // A calendar that is cleared of everything is the moment of the epoch.
    AutoPtr<ICalendar> cleared = NewCalendar();
    ASSERT_NE(nullptr, cleared.Get());
    cleared->Clear();
    EXPECT_EQ(NOERROR, cleared->IsSet(ICalendar::YEAR, set));
    EXPECT_FALSE(set);
    EXPECT_EQ(1970, GetField(cleared, ICalendar::YEAR));
    EXPECT_EQ(ICalendar::JANUARY, GetField(cleared, ICalendar::MONTH));
    EXPECT_EQ(1, GetField(cleared, ICalendar::DAY_OF_MONTH));
    EXPECT_EQ(0, GetField(cleared, ICalendar::HOUR_OF_DAY));
    Long time = -1;
    EXPECT_EQ(NOERROR, cleared->GetTimeInMillis(time));
    EXPECT_EQ(0, time);

    // A field that is not one of the fields of a calendar is not set, not
    // cleared and not asked whether it is set.
    Integer value = -1;
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              calendar->IsSet(ICalendar::FIELD_COUNT, set));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              calendar->Clear(ICalendar::FIELD_COUNT));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              calendar->Set(-1, value));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              calendar->Get(ICalendar::FIELD_COUNT, value));
}

/**
 * One calendar is before another one, or after it, or the same moment as it,
 * and it is the same calendar as another one when the moment, the zone, the
 * leniency and the count of the week are the same.
 */
TEST(CalendarTest, TestTheMomentThatIsCompared)
{
    MakeTheDefaultZoneGreenwich();
    AutoPtr<ICalendar> one = NewCalendarOn(2026, ICalendar::MARCH, 15);
    AutoPtr<ICalendar> other = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, other.Get());

    Integer result = -1;
    EXPECT_EQ(NOERROR, IComparable::Probe(one.Get())->CompareTo(other, result));
    EXPECT_EQ(0, result);
    Boolean before = true, after = true;
    EXPECT_EQ(NOERROR, one->Before(other, before));
    EXPECT_FALSE(before);
    EXPECT_EQ(NOERROR, one->After(other, after));
    EXPECT_FALSE(after);

    // One day on is one day after, and it is the other one that is before.
    EXPECT_EQ(NOERROR, other->Add(ICalendar::DAY_OF_MONTH, 1));
    EXPECT_EQ(NOERROR, IComparable::Probe(one.Get())->CompareTo(other, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, one->Before(other, before));
    EXPECT_TRUE(before);
    EXPECT_EQ(NOERROR, one->After(other, after));
    EXPECT_FALSE(after);

    // A thing that is not a calendar is neither before nor after, and it is
    // not compared to either.
    AutoPtr<ICharSequence> notACalendar;
    CString::New(String("not a calendar"), IID_ICharSequence, (IInterface**)&notACalendar);
    ASSERT_NE(nullptr, notACalendar.Get());
    EXPECT_EQ(NOERROR, one->Before(notACalendar, before));
    EXPECT_FALSE(before);
    EXPECT_EQ(NOERROR, one->After(notACalendar, after));
    EXPECT_FALSE(after);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              IComparable::Probe(one.Get())->CompareTo(notACalendar, result));

    // Nothing to compare with at all is refused the way java refuses it.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              IComparable::Probe(one.Get())->CompareTo(nullptr, result));

    // Two calendars of the same moment are the same calendar: the same zone,
    // the same leniency and the same count of the week are what it takes.
    AutoPtr<ICalendar> again = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, again.Get());
    AutoPtr<IObject> object = IObject::Probe(one.Get());
    ASSERT_NE(nullptr, object.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, object->Equals(again, same));
    EXPECT_TRUE(same);
    Long hash = -1, againHash = -1;
    EXPECT_EQ(NOERROR, IObject::Probe(one.Get())->GetHashCode(hash));
    EXPECT_EQ(NOERROR, IObject::Probe(again.Get())->GetHashCode(againHash));
    EXPECT_EQ(againHash, hash);

    // A calendar that does not take a date that is out of its range is not
    // the same calendar as one that does.
    EXPECT_EQ(NOERROR, again->SetLenient(false));
    EXPECT_EQ(NOERROR, object->Equals(again, same));
    EXPECT_FALSE(same);

    // Nor is a calendar that stands in another zone.
    AutoPtr<ITimeZone> newYork;
    TimeZone::GetTimeZone(String("America/New_York"), &newYork);
    ASSERT_NE(nullptr, newYork.Get());
    AutoPtr<ICalendar> there;
    CalendarFactory::GetInstance(newYork, LocaleOfUs(), &there);
    ASSERT_NE(nullptr, there.Get());
    there->Clear();
    there->Set(2026, ICalendar::MARCH, 15);
    EXPECT_EQ(NOERROR, object->Equals(there, same));
    EXPECT_FALSE(same);

    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
}

/**
 * The zone that a calendar stands in: putting another one on it is what moves
 * the hour that is read out of it, not the moment that it stands for.
 */
TEST(CalendarTest, TestTheZoneThatIsKeptAndChanged)
{
    MakeTheDefaultZoneGreenwich();
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, calendar.Get());
    EXPECT_EQ(NOERROR, calendar->Set(ICalendar::HOUR_OF_DAY, 12));

    Long time = -1;
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(time));
    ASSERT_NE(0, time);

    AutoPtr<ITimeZone> newYork;
    TimeZone::GetTimeZone(String("America/New_York"), &newYork);
    ASSERT_NE(nullptr, newYork.Get());
    EXPECT_EQ(NOERROR, calendar->SetTimeZone(newYork));

    // The moment is the one it was, and it is the hour that has moved: noon
    // in Greenwich is the eighth hour of the morning in New York.
    Long moved = -1;
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(moved));
    EXPECT_EQ(time, moved);
    EXPECT_EQ(8, GetField(calendar, ICalendar::HOUR_OF_DAY));
    EXPECT_EQ(-5 * 3600000, GetField(calendar, ICalendar::ZONE_OFFSET));

    // The zone that is answered is the one that was put on it.
    AutoPtr<ITimeZone> zone;
    EXPECT_EQ(NOERROR, calendar->GetTimeZone(zone));
    ASSERT_NE(nullptr, zone.Get());
    AutoPtr<IObject> object = IObject::Probe(zone.Get());
    ASSERT_NE(nullptr, object.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, object->Equals(newYork, same));
    EXPECT_TRUE(same);

    // A calendar that is asked for in the zone of the machine is one that
    // keeps a zone of its own: what is answered is not the one that every
    // other calendar shares.
    AutoPtr<ICalendar> shared = NewCalendar();
    ASSERT_NE(nullptr, shared.Get());
    AutoPtr<ITimeZone> ofShared;
    EXPECT_EQ(NOERROR, shared->GetTimeZone(ofShared));
    ASSERT_NE(nullptr, ofShared.Get());
    AutoPtr<IObject> sharedObject = IObject::Probe(ofShared.Get());
    ASSERT_NE(nullptr, sharedObject.Get());
    EXPECT_EQ(NOERROR, sharedObject->Equals(ZoneOfGmt(), same));
    EXPECT_TRUE(same);

    // A zone that is nothing is not one that is put on a calendar, and the
    // calendar is left with the zone that it had.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, shared->SetTimeZone(nullptr));
    AutoPtr<ITimeZone> kept;
    EXPECT_EQ(NOERROR, shared->GetTimeZone(kept));
    ASSERT_NE(nullptr, kept.Get());
    AutoPtr<IObject> keptObject = IObject::Probe(kept.Get());
    ASSERT_NE(nullptr, keptObject.Get());
    EXPECT_EQ(NOERROR, keptObject->Equals(ZoneOfGmt(), same));
    EXPECT_TRUE(same);

    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
}

/**
 * The week that a calendar counts: the day that the week begins on and how
 * many days of it make a week of the year are what the number of the week is
 * counted out of.
 */
TEST(CalendarTest, TestTheWeekThatIsCounted)
{
    // The third of January of the year of 2026 is a Saturday: with the week
    // beginning on the Sunday and a single day of it making a week, it is the
    // first week of the year.
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::JANUARY, 3);
    ASSERT_NE(nullptr, calendar.Get());
    EXPECT_EQ(NOERROR, calendar->SetFirstDayOfWeek(ICalendar::SUNDAY));
    EXPECT_EQ(NOERROR, calendar->SetMinimalDaysInFirstWeek(1));
    EXPECT_EQ(1, GetField(calendar, ICalendar::WEEK_OF_YEAR));
    EXPECT_EQ(2026, GetField(calendar, ICalendar::YEAR));

    // Asking for the week is what sets it, so what is asked for is the week
    // of the year that it is counted out of.
    Integer firstDay = -1, minimalDays = -1;
    EXPECT_EQ(NOERROR, calendar->GetFirstDayOfWeek(firstDay));
    EXPECT_EQ(ICalendar::SUNDAY, firstDay);
    EXPECT_EQ(NOERROR, calendar->GetMinimalDaysInFirstWeek(minimalDays));
    EXPECT_EQ(1, minimalDays);

    // The first of January of the year of 2026 is a Thursday: with the week
    // beginning on the Monday and four days of it making a week, it is the
    // first week of the year as well, and the year of the week is the year
    // that it is in.
    AutoPtr<ICalendar> thursday = NewCalendarOn(2026, ICalendar::JANUARY, 1);
    ASSERT_NE(nullptr, thursday.Get());
    EXPECT_EQ(NOERROR, thursday->SetFirstDayOfWeek(ICalendar::SUNDAY));
    EXPECT_EQ(NOERROR, thursday->SetMinimalDaysInFirstWeek(1));
    EXPECT_EQ(1, GetField(thursday, ICalendar::WEEK_OF_YEAR));
    Integer weekYear = -1;
    EXPECT_EQ(NOERROR, thursday->GetWeekYear(weekYear));
    EXPECT_EQ(2026, weekYear);

    // The week that is begun on the Monday with four days of it making a week
    // is the week of the ISO: the year of 2026 is three and fifty weeks long
    // by that count.
    EXPECT_EQ(NOERROR, thursday->SetFirstDayOfWeek(ICalendar::MONDAY));
    EXPECT_EQ(NOERROR, thursday->SetMinimalDaysInFirstWeek(4));
    EXPECT_EQ(NOERROR, thursday->GetWeekYear(weekYear));
    EXPECT_EQ(2026, weekYear);
    Integer weeks = -1;
    EXPECT_EQ(NOERROR, thursday->GetWeeksInWeekYear(weeks));
    EXPECT_EQ(53, weeks);

    // The first of January of the year of 2027 is a Friday: by the count of
    // the Sunday it is the first week of that year, and by the count of the
    // ISO it is the last week of the year before it.
    AutoPtr<ICalendar> friday = NewCalendarOn(2027, ICalendar::JANUARY, 1);
    ASSERT_NE(nullptr, friday.Get());
    EXPECT_EQ(NOERROR, friday->SetFirstDayOfWeek(ICalendar::SUNDAY));
    EXPECT_EQ(NOERROR, friday->SetMinimalDaysInFirstWeek(1));
    EXPECT_EQ(1, GetField(friday, ICalendar::WEEK_OF_YEAR));
    EXPECT_EQ(NOERROR, friday->GetWeekYear(weekYear));
    EXPECT_EQ(2027, weekYear);

    // It is the week of the year that is counted again once the week is begun
    // on another day, even though the week of the year was asked for before.
    EXPECT_EQ(NOERROR, friday->SetFirstDayOfWeek(ICalendar::MONDAY));
    EXPECT_EQ(NOERROR, friday->SetMinimalDaysInFirstWeek(4));
    EXPECT_EQ(NOERROR, friday->GetWeekYear(weekYear));
    EXPECT_EQ(2026, weekYear);
    EXPECT_EQ(53, GetField(friday, ICalendar::WEEK_OF_YEAR));
}

/**
 * The description that a calendar gives of itself: the moment that it stands
 * for, whether its fields are set, the zone that it stands in, and every
 * field with the value that it holds or a mark of a question when it holds
 * none.
 */
TEST(CalendarTest, TestTheDescriptionThatIsGiven)
{
    AutoPtr<ICalendar> calendar = NewCalendarOn(2026, ICalendar::MARCH, 15);
    ASSERT_NE(nullptr, calendar.Get());

    String desc = Object::ToString(calendar);
    // The moment is not one that is set, for it is the fields that were put
    // on the calendar and the moment is still to be read out of them.
    EXPECT_TRUE(desc.StartsWith("CGregorianCalendar[time=?,areFieldsSet=false,"
                               "areAllFieldsSet=false,lenient=true,zone=")) << desc.string();
    EXPECT_TRUE(desc.EndsWith("]")) << desc.string();
    EXPECT_NE(-1, desc.IndexOf(",firstDayOfWeek=1,")) << desc.string();
    EXPECT_NE(-1, desc.IndexOf(",minimalDaysInFirstWeek=1,")) << desc.string();

    // The fields that were given a value are written with it, and the ones
    // that were not are written with a mark of a question.
    static const char* const name[] = {
        "ERA", "YEAR", "MONTH", "WEEK_OF_YEAR", "WEEK_OF_MONTH", "DAY_OF_MONTH",
        "DAY_OF_YEAR", "DAY_OF_WEEK", "DAY_OF_WEEK_IN_MONTH", "AM_PM", "HOUR",
        "HOUR_OF_DAY", "MINUTE", "SECOND", "MILLISECOND", "ZONE_OFFSET", "DST_OFFSET"
    };
    EXPECT_NE(-1, desc.IndexOf(",ERA=?,")) << desc.string();
    EXPECT_NE(-1, desc.IndexOf(",YEAR=2026,")) << desc.string();
    EXPECT_NE(-1, desc.IndexOf(",MONTH=2,")) << desc.string();
    EXPECT_NE(-1, desc.IndexOf(",DAY_OF_MONTH=15,")) << desc.string();
    EXPECT_NE(-1, desc.IndexOf(",WEEK_OF_YEAR=?,")) << desc.string();
    EXPECT_NE(-1, desc.IndexOf(",DST_OFFSET=?")) << desc.string();
    for (Integer i = 0; i < ICalendar::FIELD_COUNT; i++) {
        EXPECT_NE(-1, desc.IndexOf(String(name[i]))) << i;
    }

    // The name of a field is the name that the calendar writes for it.
    EXPECT_STREQ("ERA", Calendar::GetFieldName(ICalendar::ERA).string());
    EXPECT_STREQ("YEAR", Calendar::GetFieldName(ICalendar::YEAR).string());
    EXPECT_STREQ("MONTH", Calendar::GetFieldName(ICalendar::MONTH).string());
    EXPECT_STREQ("WEEK_OF_YEAR", Calendar::GetFieldName(ICalendar::WEEK_OF_YEAR).string());
    EXPECT_STREQ("DAY_OF_WEEK_IN_MONTH",
                 Calendar::GetFieldName(ICalendar::DAY_OF_WEEK_IN_MONTH).string());
    EXPECT_STREQ("ZONE_OFFSET", Calendar::GetFieldName(ICalendar::ZONE_OFFSET).string());
    EXPECT_STREQ("DST_OFFSET", Calendar::GetFieldName(ICalendar::DST_OFFSET).string());
}

/**
 * The calendars that are asked for: the one of the machine, the one of a zone,
 * the one of a language, and the one of the emperors of Japan.
 */
TEST(CalendarTest, TestTheCalendarsThatAreAskedFor)
{
    AutoPtr<ITimeZone> gmt = ZoneOfGmt();
    AutoPtr<ILocale> us = LocaleOfUs();
    AutoPtr<ILocale> germany;
    LocaleFactory::GetGERMANY(&germany);
    ASSERT_NE(nullptr, gmt.Get());
    ASSERT_NE(nullptr, us.Get());
    ASSERT_NE(nullptr, germany.Get());

    // Every one of them is the Gregorian calendar but the last of them.
    AutoPtr<ICalendar> ofZone, ofLocale, ofBoth;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(gmt, &ofZone));
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(germany, &ofLocale));
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(gmt, us, &ofBoth));
    ASSERT_NE(nullptr, ofZone.Get());
    ASSERT_NE(nullptr, ofLocale.Get());
    ASSERT_NE(nullptr, ofBoth.Get());

    String type;
    EXPECT_EQ(NOERROR, ofZone->GetCalendarType(type));
    EXPECT_STREQ("gregory", type.string());
    EXPECT_EQ(NOERROR, ofBoth->GetCalendarType(type));
    EXPECT_STREQ("gregory", type.string());

    // A calendar that is asked for the zone of the machine is one that is
    // asked for a zone that is not nothing.
    AutoPtr<ICalendar> ofMachine;
    EXPECT_EQ(NOERROR, CalendarFactory::GetInstance(&ofMachine));
    ASSERT_NE(nullptr, ofMachine.Get());

    // A calendar that stands in no zone at all is not one that is asked for:
    // the moment is read out of the fields through the zone, and a zone that
    // is nothing is answered with the exception of a pointer that is nothing
    // and with no calendar at all, not with the crashing of the machine.
    AutoPtr<ICalendar> ofNoZone;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              CalendarFactory::GetInstance((ITimeZone*)nullptr, us, &ofNoZone));
    EXPECT_EQ(nullptr, ofNoZone.Get());

    // The calendar of the emperors of Japan is the one that is not a Gregorian
    // one, when the machine carries the eras that it is read out of; the eras
    // are written in a resource, and a machine that carries none of it is
    // answered with an error and no calendar at all, not with a crash.
    AutoPtr<ICalendar> ofJapan;
    ECode ofJapanEc = CalendarFactory::GetJapaneseImperialInstance(gmt, us, &ofJapan);
    if (SUCCEEDED(ofJapanEc)) {
        ASSERT_NE(nullptr, ofJapan.Get());
        EXPECT_EQ(NOERROR, ofJapan->GetCalendarType(type));
        EXPECT_STREQ("japanese", type.string());
    } else {
        EXPECT_EQ(nullptr, ofJapan.Get());
    }

    // The week is begun on the day that the language of the calendar begins
    // it on: the Sunday in English, the Monday in German.
    Integer firstDay = -1;
    EXPECT_EQ(NOERROR, ofBoth->GetFirstDayOfWeek(firstDay));
    EXPECT_EQ(ICalendar::SUNDAY, firstDay);
    EXPECT_EQ(NOERROR, ofLocale->GetFirstDayOfWeek(firstDay));
    EXPECT_EQ(ICalendar::MONDAY, firstDay);

    // The zone that is asked for is the one that the calendar stands in.
    AutoPtr<ITimeZone> zone;
    EXPECT_EQ(NOERROR, ofZone->GetTimeZone(zone));
    ASSERT_NE(nullptr, zone.Get());
    String id;
    EXPECT_EQ(NOERROR, zone->GetID(id));
    EXPECT_STREQ("GMT", id.string());

    // Every language that a calendar is asked for is answered.
    Array<ILocale*> locales = Calendar::GetAvailableLocales();
    EXPECT_TRUE(locales.GetLength() > 0) << locales.GetLength();
    AutoPtr<IObject> usObject = IObject::Probe(us.Get());
    ASSERT_NE(nullptr, usObject.Get());
    Boolean found = false;
    for (Integer i = 0; i < locales.GetLength(); i++) {
        Boolean same = false;
        EXPECT_EQ(NOERROR, usObject->Equals(locales[i], same));
        if (same) {
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);
}


TEST(CalendarTest, ATimeAskedForWithoutAnywhereToPutItIsRefused)
{
    AutoPtr<ICalendarSystem> gcal;
    CalendarSystemFactory::ForName("gregorian", gcal);
    ASSERT_NE(nullptr, gcal.Get());

    /**
     * The date is what this one is asked to fill in, and there is nothing
     * anybody here can fill instead: half of it read before it stopped is
     * not an answer a caller can use. Refused before the first field of it
     * is read.
     */
    Long millis = 1500000000000LL;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              gcal->GetCalendarDate(millis, (ICalendarDate*)nullptr));

    /**
     * A date it was told about is still answered: the refusal changed
     * nothing of what this calendar knows.
     */
    AutoPtr<ICalendarDate> date;
    EXPECT_EQ(NOERROR, gcal->GetCalendarDate(millis, date));
    EXPECT_NE(nullptr, date.Get());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers of the least and the greatest a field may be, and of the
// weeks of a year.
//
// Every row stands on the same calendar: Greenwich, so that the answers do not
// depend on the machine's own idea of a zone. The six questions of a field are
// asked together because they only make sense together: the least a field may
// be, the greatest, the greatest of its least, the least of its greatest, and
// the two the field really takes at the moment the calendar stands at.
//-------------------------------------------------------------------------

/** One way of asking and what java answered. */
struct AnsweredOfAFieldRun {
    const char* kind;
    const char* spec;
    const char* answers;
};

/** A number read from the text of a spec. */
static Integer NumberInTheSpec119(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** The long of a spec, read whole. */
static Long LongInTheSpec119(
    /* [in] */ const String& text)
{
    return (Long)strtoll(text.string(), nullptr, 10);
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal119(
    /* [in] */ ECode ec)
{
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!ArrayIndexOutOfBoundsException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** A calendar standing at a moment, in Greenwich. */
static AutoPtr<ICalendar> CalendarAt119(
    /* [in] */ Long millis,
    /* [out] */ ECode& ec)
{
    AutoPtr<ITimeZone> zone;
    ec = CSimpleTimeZone::New(0, String("UTC"), IID_ITimeZone,
            (IInterface**)&zone);
    if (FAILED(ec)) {
        return nullptr;
    }
    AutoPtr<ICalendar> calendar;
    ec = CGregorianCalendar::New(zone.Get(), IID_ICalendar,
            (IInterface**)&calendar);
    if (FAILED(ec)) {
        return nullptr;
    }
    ec = calendar->SetTimeInMillis(millis);
    if (FAILED(ec)) {
        return nullptr;
    }
    return calendar;
}

/** One answer of a question, the field being read. */
static String Answered119(
    /* [in] */ ECode ec,
    /* [in] */ Integer value)
{
    return SUCCEEDED(ec) ? String::Format("%d", value) : NameOfTheRefusal119(ec);
}

/** What java answers of one row. */
static String AskOfAFieldRun119(
    /* [in] */ const char* kind,
    /* [in] */ const String& spec)
{
    ECode ec = NOERROR;
    Integer value = 0;
    std::vector<String> answers;

    if (String(kind).Equals("M")) {
        Integer bar = spec.IndexOf("|");
        AutoPtr<ICalendar> calendar = CalendarAt119(
                LongInTheSpec119(spec.Substring(0, bar)), ec);
        Integer field = NumberInTheSpec119(
                spec.Substring(bar + 1, spec.GetLength()));
        if (calendar == nullptr) {
            return NameOfTheRefusal119(ec);
        }
        ec = calendar->GetMinimum(field, value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetMaximum(field, value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetGreatestMinimum(field, value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetLeastMaximum(field, value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetActualMaximum(field, value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetActualMinimum(field, value);
        answers.push_back(Answered119(ec, value));
    }
    else {
        Integer first = spec.IndexOf("|");
        Integer second = spec.IndexOf("|", first + 1);
        Integer third = spec.IndexOf("|", second + 1);
        AutoPtr<ICalendar> calendar = CalendarAt119(
                LongInTheSpec119(spec.Substring(0, first)), ec);
        Integer firstDay = NumberInTheSpec119(
                spec.Substring(first + 1, second));
        Integer minimalDays = NumberInTheSpec119(
                spec.Substring(second + 1, third));
        if (calendar == nullptr) {
            return NameOfTheRefusal119(ec);
        }
        calendar->SetFirstDayOfWeek(firstDay);
        calendar->SetMinimalDaysInFirstWeek(minimalDays);

        ec = calendar->Get(3, value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetActualMaximum(3, value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetFirstDayOfWeek(value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetMinimalDaysInFirstWeek(value);
        answers.push_back(Answered119(ec, value));
        ec = calendar->GetWeekYear(value);
        answers.push_back(Answered119(ec, value));
    }

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfAFieldRun JAVA_ANSWERED_OF_A_FIELD_RUN[] = {
    { "M", "0|1", "1|292278994|1|292269054|292278994|1" },
    { "M", "0|2", "0|11|0|11|11|0" },
    { "M", "0|5", "1|31|1|28|31|1" },
    { "M", "0|7", "1|7|1|7|7|1" },
    { "M", "0|6", "1|366|1|355|365|1" },
    { "M", "0|3", "1|53|1|50|52|1" },
    { "M", "0|11", "0|23|0|23|23|0" },
    { "M", "0|13", "0|59|0|59|59|0" },
    { "M", "0|14", "0|999|0|999|999|0" },
    { "M", "0|0", "0|1|0|1|1|0" },
    { "M", "0|15", "-46800000|50400000|-46800000|50400000|50400000|-46800000" },
    { "M", "0|9", "0|1|0|1|1|0" },
    { "M", "0|16", "0|7200000|0|1200000|7200000|0" },
    { "M", "0|17", "!ArrayIndexOutOfBoundsException|!ArrayIndexOutOfBoundsException|!ArrayIndexOutOfBoundsException|!ArrayIndexOutOfBoundsException|!ArrayIndexOutOfBoundsException|!ArrayIndexOutOfBoundsException" },
    { "M", "0|4", "0|6|0|3|5|0" },
    { "M", "951782400000|2", "0|11|0|11|11|0" },
    { "M", "951782400000|5", "1|31|1|28|29|1" },
    { "M", "983750400000|2", "0|11|0|11|11|0" },
    { "M", "983750400000|5", "1|31|1|28|31|1" },
    { "M", "946684800000|3", "1|53|1|50|53|1" },
    { "M", "946684800000|6", "1|366|1|355|366|1" },
    { "M", "4102444800000|1", "1|292278994|1|292269054|292278994|1" },
    { "W", "946684800000|1|1|3", "1|53|1|1|2000" },
    { "W", "946684800000|1|7|3", "52|53|1|7|1999" },
    { "W", "946684800000|2|1|3", "1|53|2|1|2000" },
    { "W", "946684800000|2|7|3", "52|52|2|7|1999" },
    { "W", "946684800000|1|4|3", "52|52|1|4|1999" },
    { "W", "915148800000|1|1|3", "1|52|1|1|1999" },
    { "W", "915148800000|1|7|3", "52|52|1|7|1998" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_FIELD_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_FIELD_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_FIELD_RUN[0])))

TEST(CalendarTest, WhatJavaAnswersOfEachFieldAndOfEachWeekSetting)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_FIELD_RUN;  i++) {
        const AnsweredOfAFieldRun& row = JAVA_ANSWERED_OF_A_FIELD_RUN[i];
        String got = AskOfAFieldRun119(row.kind, String(row.spec));
        EXPECT_STREQ(row.answers, got.string())
                << "the run: " << row.kind << " " << row.spec;
    }
}

