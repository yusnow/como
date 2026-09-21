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
#include "como.core.CSystem.h"
#include "como.core.ICloneable.h"
#include "como.core.IComparable.h"
#include "como.core.ISystem.h"
#include "como.util.CDate.h"
#include "como.util.IDate.h"
#include "como.util.ITimeZone.h"
#include "como/util/TimeZone.h"
#include "libcore.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::CSystem;
using como::core::ICloneable;
using como::core::IComparable;
using como::core::ISystem;
using como::util::CDate;
using como::util::IDate;
using como::util::IID_IDate;
using como::util::ITimeZone;
using como::util::TimeZone;

static AutoPtr<IObject> AsObject(
    /* [in] */ IDate* date)
{
    return IObject::Probe(date);
}

static AutoPtr<IDate> NewDate()
{
    AutoPtr<IDate> date;
    ECode ec = CDate::New(IID_IDate, (IInterface**)&date);
    EXPECT_EQ(NOERROR, ec);
    return date;
}

static AutoPtr<IDate> NewDate(
    /* [in] */ Long time)
{
    AutoPtr<IDate> date;
    ECode ec = CDate::New(time, IID_IDate, (IInterface**)&date);
    EXPECT_EQ(NOERROR, ec);
    return date;
}

static AutoPtr<IDate> NewDate(
    /* [in] */ Integer year,
    /* [in] */ Integer month,
    /* [in] */ Integer date)
{
    AutoPtr<IDate> newDate;
    ECode ec = CDate::New(year, month, date, IID_IDate, (IInterface**)&newDate);
    EXPECT_EQ(NOERROR, ec);
    return newDate;
}

static AutoPtr<IDate> NewDate(
    /* [in] */ Integer year,
    /* [in] */ Integer month,
    /* [in] */ Integer date,
    /* [in] */ Integer hrs,
    /* [in] */ Integer min,
    /* [in] */ Integer sec)
{
    AutoPtr<IDate> newDate;
    ECode ec = CDate::New(year, month, date, hrs, min, sec, IID_IDate,
            (IInterface**)&newDate);
    EXPECT_EQ(NOERROR, ec);
    return newDate;
}

/**
 * The metadata of the component must be able to describe the coclass: it
 * is what the FFI and the RPC resolve a method against. A date made with
 * no time stated is the moment it is made, and one made out of a number of
 * milliseconds is that number.
 */
TEST(DateTest, TestIsRegisteredAsDate)
{
    AutoPtr<ISystem> system;
    ASSERT_EQ(NOERROR, CSystem::New(como::core::IID_ISystem,
            (IInterface**)&system));
    Long before = -1, after = -1;
    EXPECT_EQ(NOERROR, system->GetCurrentTimeMillis(before));
    AutoPtr<IDate> date = NewDate();
    ASSERT_NE(nullptr, date.Get());
    EXPECT_EQ(NOERROR, system->GetCurrentTimeMillis(after));

    Long time = -1;
    EXPECT_EQ(NOERROR, date->GetTime(time));
    EXPECT_GE(time, before);
    EXPECT_LE(time, after);

    // A date made out of a number of milliseconds holds that number, and
    // answers it again.
    AutoPtr<IDate> epoch = NewDate(0);
    ASSERT_NE(nullptr, epoch.Get());
    Long epochTime = -1;
    EXPECT_EQ(NOERROR, epoch->GetTime(epochTime));
    EXPECT_EQ(0, epochTime);

    AutoPtr<IDate> some = NewDate(1234567890123ll);
    ASSERT_NE(nullptr, some.Get());
    Long someTime = -1;
    EXPECT_EQ(NOERROR, some->GetTime(someTime));
    EXPECT_EQ(1234567890123ll, someTime);

    // A date made out of the fields of a day is that day, and it is not
    // the moment it is made.
    AutoPtr<IDate> day = NewDate(126, 1, 15);
    ASSERT_NE(nullptr, day.Get());
    Long dayTime = -1;
    EXPECT_EQ(NOERROR, day->GetTime(dayTime));
    EXPECT_NE(0, dayTime);

    Integer hour = -1, minute = -1, second = -1;
    EXPECT_EQ(NOERROR, day->GetHours(hour));
    EXPECT_EQ(0, hour);
    EXPECT_EQ(NOERROR, day->GetMinutes(minute));
    EXPECT_EQ(0, minute);
    EXPECT_EQ(NOERROR, day->GetSeconds(second));
    EXPECT_EQ(0, second);
}

/**
 * What the date is made of is answered back as it was stated: the year is
 * the years since 1900, the month is a number from nought, and the hour,
 * the minute and the second are of the day.
 */
TEST(DateTest, TestTheFieldsOfTheDateAreAnsweredBack)
{
    AutoPtr<IDate> date = NewDate(126, 1, 15, 13, 45, 30);
    ASSERT_NE(nullptr, date.Get());

    Integer year = -1, month = -1, dayOfMonth = -1;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(126, year);
    EXPECT_EQ(NOERROR, date->GetMonth(month));
    EXPECT_EQ(1, month);
    EXPECT_EQ(NOERROR, date->GetDate(dayOfMonth));
    EXPECT_EQ(15, dayOfMonth);

    Integer hours = -1, minutes = -1, seconds = -1;
    EXPECT_EQ(NOERROR, date->GetHours(hours));
    EXPECT_EQ(13, hours);
    EXPECT_EQ(NOERROR, date->GetMinutes(minutes));
    EXPECT_EQ(45, minutes);
    EXPECT_EQ(NOERROR, date->GetSeconds(seconds));
    EXPECT_EQ(30, seconds);

    // The day of the week is answered as a number from nought, which is
    // Sunday: the fifteenth of February, 2026 is one.
    Integer day = -1;
    EXPECT_EQ(NOERROR, date->GetDay(day));
    EXPECT_EQ(0, day);

    // A month that is past the twelfth of them is the months of the years
    // that follow, and the year is answered along with it.
    AutoPtr<IDate> rolled = NewDate(126, 13, 5);
    ASSERT_NE(nullptr, rolled.Get());
    EXPECT_EQ(NOERROR, rolled->GetYear(year));
    EXPECT_EQ(127, year);
    EXPECT_EQ(NOERROR, rolled->GetMonth(month));
    EXPECT_EQ(1, month);
    EXPECT_EQ(NOERROR, rolled->GetDate(dayOfMonth));
    EXPECT_EQ(5, dayOfMonth);

    // And a month before the first of them is the months of the years
    // before.
    AutoPtr<IDate> back = NewDate(126, -1, 5);
    ASSERT_NE(nullptr, back.Get());
    EXPECT_EQ(NOERROR, back->GetYear(year));
    EXPECT_EQ(125, year);
    EXPECT_EQ(NOERROR, back->GetMonth(month));
    EXPECT_EQ(11, month);
}

/**
 * The fields are set one by one, and what is set is answered back; the
 * time of the date is made out of them again.
 */
TEST(DateTest, TestTheFieldsAreSetOneByOne)
{
    AutoPtr<IDate> date = NewDate(126, 1, 15, 13, 45, 30);
    ASSERT_NE(nullptr, date.Get());

    Long before = -1;
    EXPECT_EQ(NOERROR, date->GetTime(before));

    EXPECT_EQ(NOERROR, date->SetHours(7));
    Integer hours = -1;
    EXPECT_EQ(NOERROR, date->GetHours(hours));
    EXPECT_EQ(7, hours);

    EXPECT_EQ(NOERROR, date->SetMinutes(8));
    Integer minutes = -1;
    EXPECT_EQ(NOERROR, date->GetMinutes(minutes));
    EXPECT_EQ(8, minutes);

    EXPECT_EQ(NOERROR, date->SetSeconds(9));
    Integer seconds = -1;
    EXPECT_EQ(NOERROR, date->GetSeconds(seconds));
    EXPECT_EQ(9, seconds);

    // The time of the date is made out of what was set, and it is an
    // earlier one than it was.
    Long after = -1;
    EXPECT_EQ(NOERROR, date->GetTime(after));
    EXPECT_LT(after, before);

    EXPECT_EQ(NOERROR, date->SetYear(100));
    Integer year = -1;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(100, year);

    EXPECT_EQ(NOERROR, date->SetMonth(11));
    Integer month = -1;
    EXPECT_EQ(NOERROR, date->GetMonth(month));
    EXPECT_EQ(11, month);

    EXPECT_EQ(NOERROR, date->SetDate(25));
    Integer dayOfMonth = -1;
    EXPECT_EQ(NOERROR, date->GetDate(dayOfMonth));
    EXPECT_EQ(25, dayOfMonth);
}

/**
 * The time is what the date is made of underneath: it is answered, it is
 * set, and setting it is what the fields are read out of afterwards.
 */
TEST(DateTest, TestTheTimeIsSetAndAnswered)
{
    // The fields of a date are read out in the zone of the machine, so the
    // machine is stood in Greenwich for the length of this test: the answer
    // does not wander with whichever zone this machine happens to keep.
    AutoPtr<ITimeZone> greenwich;
    TimeZone::GetTimeZone(String("GMT"), &greenwich);
    ASSERT_NE(nullptr, greenwich.Get());
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(greenwich));

    AutoPtr<IDate> date = NewDate();
    ASSERT_NE(nullptr, date.Get());

    EXPECT_EQ(NOERROR, date->SetTime(0));
    Long time = -1;
    EXPECT_EQ(NOERROR, date->GetTime(time));
    EXPECT_EQ(0, time);

    // A date of the same time is the same date, and the fields are read
    // out of the time that was set.
    AutoPtr<IDate> same = NewDate(0);
    ASSERT_NE(nullptr, same.Get());
    AutoPtr<IObject> object = AsObject(date);
    ASSERT_NE(nullptr, object.Get());
    Boolean equal = false;
    EXPECT_EQ(NOERROR, object->Equals(same.Get(), equal));
    EXPECT_TRUE(equal);

    Integer year = -1, month = -1, dayOfMonth = -1;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(NOERROR, date->GetMonth(month));
    EXPECT_EQ(NOERROR, date->GetDate(dayOfMonth));
    EXPECT_EQ(70, year);
    EXPECT_EQ(0, month);
    EXPECT_EQ(1, dayOfMonth);

    // Setting the time is what throws away a field that was set but not
    // read out yet.
    AutoPtr<IDate> changed = NewDate(126, 1, 15, 13, 45, 30);
    ASSERT_NE(nullptr, changed.Get());
    EXPECT_EQ(NOERROR, changed->SetHours(1));
    EXPECT_EQ(NOERROR, changed->SetTime(0));
    EXPECT_EQ(NOERROR, changed->GetTime(time));
    EXPECT_EQ(0, time);

    Integer hours = -1;
    EXPECT_EQ(NOERROR, changed->GetHours(hours));
    EXPECT_EQ(0, hours);

    // The zone of the machine is given back again.
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
}

/**
 * One date is before another one, or after it, or the same moment as it,
 * and a date of nothing is neither before nor after.
 */
TEST(DateTest, TestOneDateIsBeforeOrAfterAnother)
{
    AutoPtr<IDate> earlier = NewDate(1000);
    AutoPtr<IDate> later = NewDate(2000);
    ASSERT_NE(nullptr, earlier.Get());
    ASSERT_NE(nullptr, later.Get());

    Boolean before = false, after = false;
    EXPECT_EQ(NOERROR, earlier->Before(later, before));
    EXPECT_TRUE(before);
    EXPECT_EQ(NOERROR, later->Before(earlier, before));
    EXPECT_FALSE(before);

    EXPECT_EQ(NOERROR, later->After(earlier, after));
    EXPECT_TRUE(after);
    EXPECT_EQ(NOERROR, earlier->After(later, after));
    EXPECT_FALSE(after);

    // The same moment is neither before nor after, and a date of nothing
    // is not one to be compared with.
    AutoPtr<IDate> twin = NewDate(1000);
    ASSERT_NE(nullptr, twin.Get());
    EXPECT_EQ(NOERROR, earlier->Before(twin, before));
    EXPECT_FALSE(before);
    EXPECT_EQ(NOERROR, earlier->After(twin, after));
    EXPECT_FALSE(after);

    AutoPtr<IObject> object = AsObject(earlier);
    ASSERT_NE(nullptr, object.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, object->Equals(twin.Get(), same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, object->Equals(later.Get(), same));
    EXPECT_FALSE(same);

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, earlier->Before(nullptr,
            before));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, earlier->After(nullptr,
            after));

    // What is put in order is told by the moment it holds: -1 for the
    // earlier one, 1 for the later one and nought for the same moment.
    AutoPtr<IComparable> earlierOrder = IComparable::Probe(earlier);
    AutoPtr<IComparable> laterOrder = IComparable::Probe(later);
    ASSERT_NE(nullptr, earlierOrder.Get());
    ASSERT_NE(nullptr, laterOrder.Get());

    Integer result = -2;
    EXPECT_EQ(NOERROR, earlierOrder->CompareTo(later.Get(), result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, laterOrder->CompareTo(earlier.Get(), result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, earlierOrder->CompareTo(twin.Get(), result));
    EXPECT_EQ(0, result);

    // Something that is not a date at all is not put in order with one.
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            earlierOrder->CompareTo(CoreUtils::Box(String("not a date")),
                    result));
}

/**
 * The hash is made out of the moment the date holds: two dates of the same
 * moment answer the same hash, and two of different moments do not.
 */
TEST(DateTest, TestTheHashIsMadeOfTheMoment)
{
    AutoPtr<IDate> date = NewDate(1234567890123ll);
    AutoPtr<IDate> twin = NewDate(1234567890123ll);
    AutoPtr<IDate> other = NewDate(1234567890124ll);
    ASSERT_NE(nullptr, date.Get());
    ASSERT_NE(nullptr, twin.Get());
    ASSERT_NE(nullptr, other.Get());

    AutoPtr<IObject> object = AsObject(date);
    AutoPtr<IObject> twinObject = AsObject(twin);
    AutoPtr<IObject> otherObject = AsObject(other);
    ASSERT_NE(nullptr, object.Get());
    ASSERT_NE(nullptr, twinObject.Get());
    ASSERT_NE(nullptr, otherObject.Get());

    Long hash = 0, twinHash = 0, otherHash = 0;
    EXPECT_EQ(NOERROR, object->GetHashCode(hash));
    EXPECT_EQ(NOERROR, twinObject->GetHashCode(twinHash));
    EXPECT_EQ(NOERROR, otherObject->GetHashCode(otherHash));
    EXPECT_EQ(hash, twinHash);
    EXPECT_NE(hash, otherHash);

    // The hash is made out of the whole of the moment, and not out of the
    // part of it that fits in an Integer: a moment that is the same in that
    // part alone does not answer the same hash.
    AutoPtr<IDate> lowHalf = NewDate(0);
    AutoPtr<IDate> highHalf = NewDate(4294967296ll);
    ASSERT_NE(nullptr, lowHalf.Get());
    ASSERT_NE(nullptr, highHalf.Get());
    Long lowHash = 0, highHash = 0;
    EXPECT_EQ(NOERROR, AsObject(lowHalf)->GetHashCode(lowHash));
    EXPECT_EQ(NOERROR, AsObject(highHalf)->GetHashCode(highHash));
    EXPECT_NE(lowHash, highHash);
}

/**
 * A date is read out of a string, which is the way the older form of the
 * component states one; a string that is not a date is not read at all.
 */
TEST(DateTest, TestTheDateIsReadOutOfAString)
{
    AutoPtr<IDate> date;
    ECode ec = CDate::New(String("Sat, 12 Aug 1995 13:30:00 GMT"), IID_IDate,
            (IInterface**)&date);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_NE(nullptr, date.Get());

    Long time = -1;
    EXPECT_EQ(NOERROR, date->GetTime(time));
    EXPECT_EQ(808234200000ll, time);

    // The mark of the time zone is read as well, and a date without one is
    // read as one of the time zone this machine stands in.
    AutoPtr<IDate> gmt;
    EXPECT_EQ(NOERROR, CDate::New(String("12 Aug 1995 13:30:00 GMT"),
            IID_IDate, (IInterface**)&gmt));
    ASSERT_NE(nullptr, gmt.Get());
    Long gmtTime = -1;
    EXPECT_EQ(NOERROR, gmt->GetTime(gmtTime));
    EXPECT_EQ(808234200000ll, gmtTime);

    // A string that is not a date, and one of nothing at all, are not read.
    AutoPtr<IDate> refused;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, CDate::New(
            String("not a date at all"), IID_IDate, (IInterface**)&refused));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, CDate::New(String(""),
            IID_IDate, (IInterface**)&refused));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, CDate::New(String(nullptr),
            IID_IDate, (IInterface**)&refused));
}

/**
 * The clone of a date is a date of its own: it holds the same moment, and
 * a moment set in it is not set in the date it was made from.
 */
TEST(DateTest, TestTheCloneIsADateOfItsOwn)
{
    AutoPtr<IDate> date = NewDate(1234567890123ll);
    ASSERT_NE(nullptr, date.Get());

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(date);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_IDate, &cloned));
    IDate* clone = IDate::Probe(cloned);
    ASSERT_NE(nullptr, clone);
    EXPECT_NE(clone, date.Get());

    Long time = -1, clonedTime = -1;
    EXPECT_EQ(NOERROR, date->GetTime(time));
    EXPECT_EQ(NOERROR, clone->GetTime(clonedTime));
    EXPECT_EQ(time, clonedTime);

    Boolean same = false;
    EXPECT_EQ(NOERROR, AsObject(date)->Equals(clone, same));
    EXPECT_TRUE(same);

    // A moment set in the clone is not set in the date it was made from,
    // nor the other way round.
    EXPECT_EQ(NOERROR, clone->SetTime(0));
    EXPECT_EQ(NOERROR, clone->GetTime(clonedTime));
    EXPECT_EQ(0, clonedTime);
    EXPECT_EQ(NOERROR, date->GetTime(time));
    EXPECT_EQ(1234567890123ll, time);

    EXPECT_EQ(NOERROR, date->SetTime(1));
    EXPECT_EQ(NOERROR, clone->GetTime(clonedTime));
    EXPECT_EQ(0, clonedTime);

    // The fields of the clone are its own as well.
    AutoPtr<IDate> fields = NewDate(126, 1, 15, 13, 45, 30);
    ASSERT_NE(nullptr, fields.Get());
    AutoPtr<IInterface> fieldsCloned;
    EXPECT_EQ(NOERROR, ICloneable::Probe(fields)->Clone(IID_IDate,
            &fieldsCloned));
    IDate* twin = IDate::Probe(fieldsCloned);
    ASSERT_NE(nullptr, twin);
    EXPECT_EQ(NOERROR, twin->SetHours(1));

    Integer hours = -1;
    EXPECT_EQ(NOERROR, twin->GetHours(hours));
    EXPECT_EQ(1, hours);
    EXPECT_EQ(NOERROR, fields->GetHours(hours));
    EXPECT_EQ(13, hours);
}

/**
 * The date is described in words: the moment of the beginning of the count
 * is the first of January of 1970, whichever time zone this machine stands
 * in.
 */
TEST(DateTest, TestTheDateIsDescribed)
{
    AutoPtr<IDate> epoch = NewDate(0);
    ASSERT_NE(nullptr, epoch.Get());

    // The description in the time of Greenwich is the one that does not
    // depend on the time zone of this machine.
    String gmt;
    EXPECT_EQ(NOERROR, epoch->ToGMTString(gmt));
    EXPECT_STREQ("1 Jan 1970 00:00:00 GMT", gmt.string());

    // The description in the time zone of this machine holds the year, the
    // month and the day of the week of the moment.
    String desc;
    EXPECT_EQ(NOERROR, AsObject(epoch)->ToString(desc));
    EXPECT_GE(desc.IndexOf(String("1970")), 0) << desc.string();
    EXPECT_GE(desc.IndexOf(String("Jan")), 0) << desc.string();

    Integer day = -1;
    EXPECT_EQ(NOERROR, epoch->GetDay(day));
    String dayName = day == 0 ? String("Sun") :
            day == 1 ? String("Mon") :
            day == 2 ? String("Tue") :
            day == 3 ? String("Wed") :
            day == 4 ? String("Thu") :
            day == 5 ? String("Fri") : String("Sat");
    EXPECT_GE(desc.IndexOf(dayName), 0) << desc.string();

    // The time zone of this machine is part of the description as well.
    Integer offset = 0;
    EXPECT_EQ(NOERROR, epoch->GetTimezoneOffset(offset));
    EXPECT_EQ(0, offset % 60);

    // A date of a later moment is described with the year of that moment.
    AutoPtr<IDate> later = NewDate(808234200000ll);
    ASSERT_NE(nullptr, later.Get());
    String laterGmt;
    EXPECT_EQ(NOERROR, later->ToGMTString(laterGmt));
    EXPECT_STREQ("12 Aug 1995 13:30:00 GMT", laterGmt.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
