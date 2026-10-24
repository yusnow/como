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
#include <comoobj.h>
#include <cstdlib>
#include <string>
#include <vector>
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

    // And there is nothing to put in order with either: java answers a
    // NullPointerException there.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            earlierOrder->CompareTo(nullptr, result));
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

/**
 * One moment, and what the Android date says its parts are in one zone:
 * the year counted from 1900, the month counted from 0, the day of the
 * month, the day of the week counted from Sunday, the hour, the minute,
 * the second, and how far the zone of the process stands from Greenwich
 * at that moment, in minutes and eastward.
 */
struct FieldsCase
{
    Long millis;
    const char* zone;
    const char* parts;
};

static const FieldsCase FIELDS_OF_A_MOMENT[] = {
    { 0LL, "GMT", "70,0,1,4,0,0,0,0" },
    { -1LL, "GMT", "69,11,31,3,23,59,59,0" },
    { 1LL, "GMT", "70,0,1,4,0,0,0,0" },
    { 1000LL, "GMT", "70,0,1,4,0,0,1,0" },
    { -1000LL, "GMT", "69,11,31,3,23,59,59,0" },
    { 86399000LL, "GMT", "70,0,1,4,23,59,59,0" },
    { 951782400000LL, "GMT", "100,1,29,2,0,0,0,0" },
    { 1234567890123LL, "GMT", "109,1,13,5,23,31,30,0" },
    { -2208988800000LL, "GMT", "0,0,1,1,0,0,0,0" },
    { 253402300799999LL, "GMT", "8099,11,31,5,23,59,59,0" },
    { -62135596800000LL, "GMT", "-1899,0,3,1,0,0,0,0" },
    { 4102444800000LL, "GMT", "200,0,1,5,0,0,0,0" },
    { 0LL, "America/New_York", "69,11,31,3,19,0,0,300" },
    { -1LL, "America/New_York", "69,11,31,3,18,59,59,300" },
    { 1LL, "America/New_York", "69,11,31,3,19,0,0,300" },
    { 1000LL, "America/New_York", "69,11,31,3,19,0,1,300" },
    { -1000LL, "America/New_York", "69,11,31,3,18,59,59,300" },
    { 86399000LL, "America/New_York", "70,0,1,4,18,59,59,300" },
    { 951782400000LL, "America/New_York", "100,1,28,1,19,0,0,300" },
    { 1234567890123LL, "America/New_York", "109,1,13,5,18,31,30,300" },
    { -2208988800000LL, "America/New_York", "-1,11,31,0,19,0,0,300" },
    { 253402300799999LL, "America/New_York", "8099,11,31,5,18,59,59,300" },
    { -62135596800000LL, "America/New_York", "-1899,0,2,0,19,0,0,300" },
    { 4102444800000LL, "America/New_York", "199,11,31,4,19,0,0,300" },
    { 0LL, "Asia/Shanghai", "70,0,1,4,8,0,0,-480" },
    { -1LL, "Asia/Shanghai", "70,0,1,4,7,59,59,-480" },
    { 1LL, "Asia/Shanghai", "70,0,1,4,8,0,0,-480" },
    { 1000LL, "Asia/Shanghai", "70,0,1,4,8,0,1,-480" },
    { -1000LL, "Asia/Shanghai", "70,0,1,4,7,59,59,-480" },
    { 86399000LL, "Asia/Shanghai", "70,0,2,5,7,59,59,-480" },
    { 951782400000LL, "Asia/Shanghai", "100,1,29,2,8,0,0,-480" },
    { 1234567890123LL, "Asia/Shanghai", "109,1,14,6,7,31,30,-480" },
    { 253402300799999LL, "Asia/Shanghai", "8100,0,1,6,7,59,59,-480" },
    { -62135596800000LL, "Asia/Shanghai", "-1899,0,3,1,8,0,0,-480" },
    { 4102444800000LL, "Asia/Shanghai", "200,0,1,5,8,0,0,-480" },
};

/** One part of a moment set to a value, and the moment that makes. */
struct SettersCase
{
    const char* spec;
    Long millis;
    const char* zone;
    Long time;
    const char* parts;
};

static const SettersCase WHEN_A_PART_IS_SET[] = {
    { "setYear:100", 951782400000LL, "GMT", 951782400000LL, "100,1,29,2,0,0,0,0" },
    { "setYear:100", -2208988800000LL, "GMT", 946684800000LL, "100,0,1,6,0,0,0,0" },
    { "setMonth:0", 951782400000LL, "GMT", 949104000000LL, "100,0,29,6,0,0,0,0" },
    { "setMonth:0", -2208988800000LL, "GMT", -2208988800000LL, "0,0,1,1,0,0,0,0" },
    { "setMonth:11", 951782400000LL, "GMT", 978048000000LL, "100,11,29,5,0,0,0,0" },
    { "setMonth:11", -2208988800000LL, "GMT", -2180131200000LL, "0,11,1,6,0,0,0,0" },
    { "setDate:1", 951782400000LL, "GMT", 949363200000LL, "100,1,1,2,0,0,0,0" },
    { "setDate:1", -2208988800000LL, "GMT", -2208988800000LL, "0,0,1,1,0,0,0,0" },
    { "setDate:31", 951782400000LL, "GMT", 951955200000LL, "100,2,2,4,0,0,0,0" },
    { "setDate:31", -2208988800000LL, "GMT", -2206396800000LL, "0,0,31,3,0,0,0,0" },
    { "setHours:0", 951782400000LL, "GMT", 951782400000LL, "100,1,29,2,0,0,0,0" },
    { "setHours:0", -2208988800000LL, "GMT", -2208988800000LL, "0,0,1,1,0,0,0,0" },
    { "setHours:23", 951782400000LL, "GMT", 951865200000LL, "100,1,29,2,23,0,0,0" },
    { "setHours:23", -2208988800000LL, "GMT", -2208906000000LL, "0,0,1,1,23,0,0,0" },
    { "setMinutes:0", 951782400000LL, "GMT", 951782400000LL, "100,1,29,2,0,0,0,0" },
    { "setMinutes:0", -2208988800000LL, "GMT", -2208988800000LL, "0,0,1,1,0,0,0,0" },
    { "setMinutes:59", 951782400000LL, "GMT", 951785940000LL, "100,1,29,2,0,59,0,0" },
    { "setMinutes:59", -2208988800000LL, "GMT", -2208985260000LL, "0,0,1,1,0,59,0,0" },
    { "setSeconds:0", 951782400000LL, "GMT", 951782400000LL, "100,1,29,2,0,0,0,0" },
    { "setSeconds:0", -2208988800000LL, "GMT", -2208988800000LL, "0,0,1,1,0,0,0,0" },
    { "setSeconds:59", 951782400000LL, "GMT", 951782459000LL, "100,1,29,2,0,0,59,0" },
    { "setSeconds:59", -2208988800000LL, "GMT", -2208988741000LL, "0,0,1,1,0,0,59,0" },
    { "setYear:0_setMonth:0_setDate:1_setHours:0_setMinutes:0_setSeconds:0", 951782400000LL, "GMT", -2208988800000LL, "0,0,1,1,0,0,0,0" },
    { "setYear:0_setMonth:0_setDate:1_setHours:0_setMinutes:0_setSeconds:0", -2208988800000LL, "GMT", -2208988800000LL, "0,0,1,1,0,0,0,0" },
    { "setYear:100", 951782400000LL, "America/New_York", 951782400000LL, "100,1,28,1,19,0,0,300" },
    { "setYear:100", -2208988800000LL, "America/New_York", 978307200000LL, "100,11,31,0,19,0,0,300" },
    { "setMonth:0", 951782400000LL, "America/New_York", 949104000000LL, "100,0,28,5,19,0,0,300" },
    { "setMonth:0", -2208988800000LL, "America/New_York", -2237846400000LL, "-1,0,31,2,19,0,0,300" },
    { "setMonth:11", 951782400000LL, "America/New_York", 978048000000LL, "100,11,28,4,19,0,0,300" },
    { "setMonth:11", -2208988800000LL, "America/New_York", -2208988800000LL, "-1,11,31,0,19,0,0,300" },
    { "setDate:1", 951782400000LL, "America/New_York", 949449600000LL, "100,1,1,2,19,0,0,300" },
    { "setDate:1", -2208988800000LL, "America/New_York", -2211580800000LL, "-1,11,1,5,19,0,0,300" },
    { "setDate:31", 951782400000LL, "America/New_York", 952041600000LL, "100,2,2,4,19,0,0,300" },
    { "setDate:31", -2208988800000LL, "America/New_York", -2208988800000LL, "-1,11,31,0,19,0,0,300" },
    { "setHours:0", 951782400000LL, "America/New_York", 951714000000LL, "100,1,28,1,0,0,0,300" },
    { "setHours:0", -2208988800000LL, "America/New_York", -2209057200000LL, "-1,11,31,0,0,0,0,300" },
    { "setHours:23", 951782400000LL, "America/New_York", 951796800000LL, "100,1,28,1,23,0,0,300" },
    { "setHours:23", -2208988800000LL, "America/New_York", -2208974400000LL, "-1,11,31,0,23,0,0,300" },
    { "setMinutes:0", 951782400000LL, "America/New_York", 951782400000LL, "100,1,28,1,19,0,0,300" },
    { "setMinutes:0", -2208988800000LL, "America/New_York", -2208988800000LL, "-1,11,31,0,19,0,0,300" },
    { "setMinutes:59", 951782400000LL, "America/New_York", 951785940000LL, "100,1,28,1,19,59,0,300" },
    { "setMinutes:59", -2208988800000LL, "America/New_York", -2208985260000LL, "-1,11,31,0,19,59,0,300" },
    { "setSeconds:0", 951782400000LL, "America/New_York", 951782400000LL, "100,1,28,1,19,0,0,300" },
    { "setSeconds:0", -2208988800000LL, "America/New_York", -2208988800000LL, "-1,11,31,0,19,0,0,300" },
    { "setSeconds:59", 951782400000LL, "America/New_York", 951782459000LL, "100,1,28,1,19,0,59,300" },
    { "setSeconds:59", -2208988800000LL, "America/New_York", -2208988741000LL, "-1,11,31,0,19,0,59,300" },
    { "setYear:0_setMonth:0_setDate:1_setHours:0_setMinutes:0_setSeconds:0", 951782400000LL, "America/New_York", -2208970800000LL, "0,0,1,1,0,0,0,300" },
    { "setYear:0_setMonth:0_setDate:1_setHours:0_setMinutes:0_setSeconds:0", -2208988800000LL, "America/New_York", -2208970800000LL, "0,0,1,1,0,0,0,300" },
    { "setYear:100", 951782400000LL, "Asia/Shanghai", 951782400000LL, "100,1,29,2,8,0,0,-480" },
    { "setMonth:0", 951782400000LL, "Asia/Shanghai", 949104000000LL, "100,0,29,6,8,0,0,-480" },
    { "setMonth:11", 951782400000LL, "Asia/Shanghai", 978048000000LL, "100,11,29,5,8,0,0,-480" },
    { "setDate:1", 951782400000LL, "Asia/Shanghai", 949363200000LL, "100,1,1,2,8,0,0,-480" },
    { "setDate:31", 951782400000LL, "Asia/Shanghai", 951955200000LL, "100,2,2,4,8,0,0,-480" },
    { "setHours:0", 951782400000LL, "Asia/Shanghai", 951753600000LL, "100,1,29,2,0,0,0,-480" },
    { "setHours:23", 951782400000LL, "Asia/Shanghai", 951836400000LL, "100,1,29,2,23,0,0,-480" },
    { "setMinutes:0", 951782400000LL, "Asia/Shanghai", 951782400000LL, "100,1,29,2,8,0,0,-480" },
    { "setMinutes:59", 951782400000LL, "Asia/Shanghai", 951785940000LL, "100,1,29,2,8,59,0,-480" },
    { "setSeconds:0", 951782400000LL, "Asia/Shanghai", 951782400000LL, "100,1,29,2,8,0,0,-480" },
    { "setSeconds:59", 951782400000LL, "Asia/Shanghai", 951782459000LL, "100,1,29,2,8,0,59,-480" },
    { "setYear:0_setMonth:0_setDate:1_setHours:0_setMinutes:0_setSeconds:0", 951782400000LL, "Asia/Shanghai", -2209017600000LL, "0,0,1,1,0,0,0,-480" },
};

/** A moment, and what the Android date writes it as. */
struct TextCase
{
    Long millis;
    const char* zone;
    const char* text;
};

static const TextCase HOW_A_MOMENT_IS_WRITTEN[] = {
    { 0LL, "America/New_York", "Wed Dec 31 19:00:00 EST 1969" },
    { -1LL, "America/New_York", "Wed Dec 31 18:59:59 EST 1969" },
    { 1LL, "America/New_York", "Wed Dec 31 19:00:00 EST 1969" },
    { 1000LL, "America/New_York", "Wed Dec 31 19:00:01 EST 1969" },
    { -1000LL, "America/New_York", "Wed Dec 31 18:59:59 EST 1969" },
    { 86399000LL, "America/New_York", "Thu Jan 01 18:59:59 EST 1970" },
    { 951782400000LL, "America/New_York", "Mon Feb 28 19:00:00 EST 2000" },
    { 1234567890123LL, "America/New_York", "Fri Feb 13 18:31:30 EST 2009" },
    { -2208988800000LL, "America/New_York", "Sun Dec 31 19:00:00 EST 1899" },
    { 253402300799999LL, "America/New_York", "Fri Dec 31 18:59:59 EST 9999" },
    { -62135596800000LL, "America/New_York", "Sun Jan 02 19:00:00 EST 1" },
    { 4102444800000LL, "America/New_York", "Thu Dec 31 19:00:00 EST 2099" },
};

static const TextCase HOW_A_MOMENT_IS_WRITTEN_IN_GREENWICH[] = {
    { 0LL, nullptr, "1 Jan 1970 00:00:00 GMT" },
    { -1LL, nullptr, "31 Dec 1969 23:59:59 GMT" },
    { 1LL, nullptr, "1 Jan 1970 00:00:00 GMT" },
    { 1000LL, nullptr, "1 Jan 1970 00:00:01 GMT" },
    { -1000LL, nullptr, "31 Dec 1969 23:59:59 GMT" },
    { 86399000LL, nullptr, "1 Jan 1970 23:59:59 GMT" },
    { 951782400000LL, nullptr, "29 Feb 2000 00:00:00 GMT" },
    { 1234567890123LL, nullptr, "13 Feb 2009 23:31:30 GMT" },
    { -2208988800000LL, nullptr, "1 Jan 1900 00:00:00 GMT" },
    { 253402300799999LL, nullptr, "31 Dec 9999 23:59:59 GMT" },
    { -62135596800000LL, nullptr, "3 Jan 1 00:00:00 GMT" },
    { 4102444800000LL, nullptr, "1 Jan 2100 00:00:00 GMT" },
};

/** Two moments, and how they stand against each other. */
struct CompareCase
{
    Long left;
    Long right;
    Boolean before;
    Boolean after;
    Boolean equal;
    Integer compare;
    Integer hashLeft;
    Integer hashRight;
};

static const CompareCase TWO_MOMENTS[] = {
    { 0LL, 0LL, false, false, true, 0, 0, 0 },
    { 0LL, 1LL, true, false, false, -1, 0, 1 },
    { 1LL, 0LL, false, true, false, 1, 1, 0 },
    { -1LL, 1LL, true, false, false, -1, 0, 1 },
    { 951782400000LL, 951782400000LL, false, false, true, 0, -1700339491, -1700339491 },
    { 951782400000LL, 951782400001LL, true, false, false, -1, -1700339491, -1700339492 },
};

/** A moment, and the hash the Android date makes of it. */
struct HashCase
{
    Long millis;
    Integer hash;
};

static const HashCase THE_HASH_OF_A_MOMENT[] = {
    { 0LL, 0 },
    { -1LL, 0 },
    { 1LL, 1 },
    { 1000LL, 1000 },
    { -1000LL, 999 },
    { 86399000LL, 86399000 },
    { 951782400000LL, -1700339491 },
    { 1234567890123LL, 1912276436 },
    { -2208988800000LL, 1375609341 },
    { 253402300799999LL, -769704568 },
    { -62135596800000LL, 304934780 },
    { 4102444800000LL, 751033275 },
};

/** Puts the zone the process stands in where the truth was taken. */
static void InZone(const char* zone)
{
    AutoPtr<ITimeZone> tz;
    EXPECT_EQ(NOERROR, TimeZone::GetTimeZone(String(zone), &tz));
    ASSERT_TRUE(tz != nullptr) << zone;
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(tz));
}

/** The eight parts of a moment, in the order the table keeps them. */
static String PartsOf(
    /* [in] */ IDate* date)
{
    Integer year = -1, month = -1, day = -1, weekday = -1, hours = -1,
            minutes = -1, seconds = -1, offset = -1;
    EXPECT_EQ(NOERROR, date->GetYear(year));
    EXPECT_EQ(NOERROR, date->GetMonth(month));
    EXPECT_EQ(NOERROR, date->GetDate(day));
    EXPECT_EQ(NOERROR, date->GetDay(weekday));
    EXPECT_EQ(NOERROR, date->GetHours(hours));
    EXPECT_EQ(NOERROR, date->GetMinutes(minutes));
    EXPECT_EQ(NOERROR, date->GetSeconds(seconds));
    EXPECT_EQ(NOERROR, date->GetTimezoneOffset(offset));
    std::string parts;
    Integer all[] = { year, month, day, weekday, hours, minutes, seconds,
        offset };
    for (Integer i = 0;  i < 8;  i++) {
        if (i > 0) {
            parts += ',';
        }
        parts += std::to_string(all[i]);
    }
    return String(parts.c_str());
}

TEST(DateTest, WhatThePartsOfAMomentAre)
{
    for (const FieldsCase& c : FIELDS_OF_A_MOMENT) {
        InZone(c.zone);
        AutoPtr<IDate> date = NewDate(c.millis);
        ASSERT_TRUE(date != nullptr);
        EXPECT_STREQ(c.parts, PartsOf(date).string())
                << c.millis << " / " << c.zone;
    }
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
}

TEST(DateTest, WhatThePartsAreSetTo)
{
    for (const SettersCase& c : WHEN_A_PART_IS_SET) {
        InZone(c.zone);
        AutoPtr<IDate> date = NewDate(c.millis);
        ASSERT_TRUE(date != nullptr);
        String spec = String(c.spec);
        String rest = spec;
        while (rest.GetLength() > 0) {
            Integer at = rest.IndexOf(U'_');
            String part = at < 0 ? rest : rest.Substring(0, at);
            rest = at < 0 ? String() : rest.Substring(at + 1, rest.GetLength());
            Integer colon = part.IndexOf(U':');
            String name = part.Substring(0, colon);
            Integer value = (Integer)strtol(
                    part.Substring(colon + 1, part.GetLength()).string(),
                    nullptr, 10);
            ECode ec = NOERROR;
            if (name.Equals(String("setYear"))) ec = date->SetYear(value);
            else if (name.Equals(String("setMonth"))) ec = date->SetMonth(value);
            else if (name.Equals(String("setDate"))) ec = date->SetDate(value);
            else if (name.Equals(String("setHours"))) ec = date->SetHours(value);
            else if (name.Equals(String("setMinutes"))) ec = date->SetMinutes(value);
            else if (name.Equals(String("setSeconds"))) ec = date->SetSeconds(value);
            EXPECT_EQ(NOERROR, ec) << c.spec;
        }
        Long time = -1;
        EXPECT_EQ(NOERROR, date->GetTime(time));
        EXPECT_EQ(c.time, time) << c.spec << " / " << c.millis << " / " << c.zone;
        EXPECT_STREQ(c.parts, PartsOf(date).string())
                << c.spec << " / " << c.millis << " / " << c.zone;
    }
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
}

TEST(DateTest, WhatAMomentIsWrittenAs)
{
    for (const TextCase& c : HOW_A_MOMENT_IS_WRITTEN) {
        InZone(c.zone);
        AutoPtr<IDate> date = NewDate(c.millis);
        ASSERT_TRUE(date != nullptr);
        EXPECT_STREQ(c.text, Object::ToString(date).string())
                << c.millis << " / " << c.zone;
    }
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
}

TEST(DateTest, WhatAMomentIsWrittenAsInGreenwich)
{
    AutoPtr<ITimeZone> keep = TimeZone::GetDefault();
    for (const TextCase& c : HOW_A_MOMENT_IS_WRITTEN_IN_GREENWICH) {
        AutoPtr<IDate> date = NewDate(c.millis);
        ASSERT_TRUE(date != nullptr);
        String text;
        EXPECT_EQ(NOERROR, date->ToGMTString(text));
        EXPECT_STREQ(c.text, text.string()) << c.millis;
    }
}

TEST(DateTest, HowTwoMomentsStandAgainstEachOther)
{
    for (const CompareCase& c : TWO_MOMENTS) {
        AutoPtr<IDate> left = NewDate(c.left);
        AutoPtr<IDate> right = NewDate(c.right);
        ASSERT_TRUE(left != nullptr);
        ASSERT_TRUE(right != nullptr);
        Boolean before = c.before, after = c.after;
        EXPECT_EQ(NOERROR, left->Before(right, before));
        EXPECT_EQ(NOERROR, left->After(right, after));
        EXPECT_EQ(c.before, before) << c.left << " / " << c.right;
        EXPECT_EQ(c.after, after) << c.left << " / " << c.right;
        Boolean equal = !c.equal;
        EXPECT_EQ(NOERROR, AsObject(left)->Equals(right, equal));
        EXPECT_EQ(c.equal, equal) << c.left << " / " << c.right;
        Long hash = -1;
        EXPECT_EQ(NOERROR, AsObject(left)->GetHashCode(hash));
        EXPECT_EQ((Long)c.hashLeft, hash) << c.left;
        EXPECT_EQ(NOERROR, AsObject(right)->GetHashCode(hash));
        EXPECT_EQ((Long)c.hashRight, hash) << c.right;
    }
}

TEST(DateTest, WhatTheHashIsMadeOf)
{
    for (const HashCase& c : THE_HASH_OF_A_MOMENT) {
        AutoPtr<IDate> date = NewDate(c.millis);
        ASSERT_TRUE(date != nullptr);
        Long hash = -1;
        EXPECT_EQ(NOERROR, AsObject(date)->GetHashCode(hash));
        EXPECT_EQ((Long)c.hash, hash) << c.millis;
    }
}
/**
 * A moment is one number, and what hour of the day it stands for depends on
 * the zone the fields are worked out in. java.util.Date keeps the date it
 * last worked out and, before answering a field, works it out again whenever
 * the default zone is not the one that date holds - so the answer follows the
 * zone as it is now, not as it was the first time it was asked.
 */
TEST(DateTest, TheFieldsFollowTheDefaultZoneWhenItChanges)
{
    AutoPtr<ITimeZone> greenwich;
    ASSERT_EQ(NOERROR, TimeZone::GetTimeZone(String("GMT"), &greenwich));
    AutoPtr<ITimeZone> east;
    ASSERT_EQ(NOERROR, TimeZone::GetTimeZone(String("GMT+08:00"), &east));
    ASSERT_NE(nullptr, greenwich.Get());
    ASSERT_NE(nullptr, east.Get());

    ASSERT_EQ(NOERROR, TimeZone::SetDefault(greenwich));

    AutoPtr<IDate> date = NewDate(0);
    ASSERT_NE(nullptr, date.Get());

    // Midnight at the common epoch, in Greenwich.
    Integer hours = -1;
    ASSERT_EQ(NOERROR, date->GetHours(hours));
    EXPECT_EQ(0, hours);

    // The same moment, once the default zone has been changed to one eight
    // hours to the east, is eight in the morning.
    ASSERT_EQ(NOERROR, TimeZone::SetDefault(east));
    EXPECT_EQ(NOERROR, date->GetHours(hours));
    EXPECT_EQ(8, hours);

    // And asking again is the same answer: the fields are in step with the
    // zone now.
    EXPECT_EQ(NOERROR, date->GetHours(hours));
    EXPECT_EQ(8, hours);

    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
