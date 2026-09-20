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
#include "como.util.ICalendar.h"
#include "como.util.IDate.h"
#include "como.util.ILocale.h"
#include "como.util.IMap.h"
#include <como/core/CoreUtils.h>
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>
#include <como/util/CalendarFactory.h>
#include <como/util/LocaleFactory.h>

using namespace como;
using como::core::CoreUtils;
using como::core::CSystem;
using como::core::ISystem;
using como::core::IID_ISystem;
using como::core::ICloneable;
using como::util::CalendarFactory;
using como::util::CLocale;
using como::util::IID_ILocale;
using como::util::ICalendar;
using como::util::IID_ICalendar;
using como::util::IDate;
using como::util::ILocale;
using como::util::IMap;
using como::util::LocaleFactory;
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

    // The twelve months, each of them keyed by the name it is shown with.
    Integer size;
    EXPECT_EQ(NOERROR, names->GetSize(size));
    EXPECT_EQ(12, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, names->Get(CoreUtils::Box(String("January")), value));
    EXPECT_NE(nullptr, value.Get());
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
    EXPECT_EQ(NOERROR, cal->GetEras(&eras));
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
    EXPECT_EQ(NOERROR, cal->GetEras(&eras));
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
    EXPECT_EQ(NOERROR, cal->GetEras(&calendarEras));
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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
