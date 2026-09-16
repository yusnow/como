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
#include "como.util.calendar.ICalendarDate.h"
#include "como.util.calendar.ICalendarSystem.h"
#include "como.util.CLocale.h"
#include "como.util.ICalendar.h"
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
using como::util::CalendarFactory;
using como::util::CLocale;
using como::util::IID_ILocale;
using como::util::ICalendar;
using como::util::ILocale;
using como::util::IMap;
using como::util::LocaleFactory;
using como::util::calendar::CalendarSystemFactory;
using como::util::calendar::ICalendarDate;
using como::util::calendar::ICalendarSystem;
using como::util::calendar::IID_ICalendarSystem;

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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
