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
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CSystem;
using como::core::ISystem;
using como::core::IID_ISystem;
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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
