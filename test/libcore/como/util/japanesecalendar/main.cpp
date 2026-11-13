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

#include "como/util/CalendarFactory.h"
#include "como/util/LocaleFactory.h"
#include "como/util/TimeZone.h"
#include "como.util.ICalendar.h"
#include "como.util.ILocale.h"
#include "como.util.ITimeZone.h"
#include <gtest/gtest.h>

using namespace como;
using namespace como::util;

// What java answers for these moments is what these cases hold. The eras this
// machine carries are the four the resource names - Meiji, Taisho, Showa and
// Heisei - so a moment after the first of May of 2019 is still Heisei 31 here,
// which is what Android 8 answers as well.
namespace {

constexpr Long ONE_JAPANESE_DAY = 86400000L;
// The era transitions are written in the resource as the local midnight of the
// day, so the moment a day begins in Tokyo is that many milliseconds before it.
constexpr Long TOKYO_OFFSET = 32400000L;

// 1868-01-01T00:00:00 local time, the first day of Meiji.
constexpr Long SINCE_MEIJI = -3218832000000L;
// 1912-07-30T00:00:00 local time, the first day of Taisho.
constexpr Long SINCE_TAISHO = -1812153600000L;
// 1926-12-25T00:00:00 local time, the first day of Showa.
constexpr Long SINCE_SHOWA = -1357603200000L;
// 1989-01-08T00:00:00 local time, the first day of Heisei.
constexpr Long SINCE_HEISEI = 600220800000L;

class ACalendarOfJapan {
public:
    ACalendarOfJapan()
    {
        AutoPtr<ITimeZone> zone;
        TimeZone::GetTimeZone(String("Asia/Tokyo"), &zone);
        AutoPtr<ILocale> japan;
        LocaleFactory::GetJAPAN(&japan);
        mEc = CalendarFactory::GetJapaneseImperialInstance(zone, japan, &mCalendar);
    }

    ECode GetEc()
    {
        return mEc;
    }

    ICalendar* Get()
    {
        return mCalendar.Get();
    }

private:
    ECode mEc = E_RUNTIME_EXCEPTION;
    AutoPtr<ICalendar> mCalendar;
};

// The zone of Tokyo is what the eras are read in: without the database of
// zones (DATA_PATH) the calendar falls back to GMT, and every moment of the
// day is nine hours away from what java answers. A machine that does not carry
// it is told so rather than failed.
Boolean TheZoneOfTokyoIsKnown()
{
    AutoPtr<ITimeZone> zone;
    TimeZone::GetTimeZone(String("Asia/Tokyo"), &zone);
    if (nullptr == zone) {
        return false;
    }
    Integer raw = 0;
    if (FAILED(zone->GetRawOffset(raw))) {
        return false;
    }
    return raw == 32400000;
}

Integer FieldOf(
    /* [in] */ ICalendar* calendar,
    /* [in] */ Integer field)
{
    Integer value = -12345;
    ECode ec = calendar->Get(field, value);
    if (FAILED(ec)) {
        return -1;
    }
    return value;
}

Long TimeOf(
    /* [in] */ ICalendar* calendar)
{
    Long value = -1;
    ECode ec = calendar->GetTimeInMillis(value);
    if (FAILED(ec)) {
        return -1;
    }
    return value;
}

// The six bounds of a field, as java answers them, in one row.
struct Bounds {
    Integer mActualMaximum;
    Integer mActualMinimum;
    Integer mMaximum;
    Integer mMinimum;
    Integer mLeastMaximum;
    Integer mGreatestMinimum;
};

Bounds BoundsOf(
    /* [in] */ ICalendar* calendar,
    /* [in] */ Integer field)
{
    Bounds bounds = {-12345, -12345, -12345, -12345, -12345, -12345};
    calendar->GetActualMaximum(field, bounds.mActualMaximum);
    calendar->GetActualMinimum(field, bounds.mActualMinimum);
    calendar->GetMaximum(field, bounds.mMaximum);
    calendar->GetMinimum(field, bounds.mMinimum);
    calendar->GetLeastMaximum(field, bounds.mLeastMaximum);
    calendar->GetGreatestMinimum(field, bounds.mGreatestMinimum);
    return bounds;
}

}  // namespace

// The calendar of the emperors is the one that is read out of the eras the
// resource names: a machine that cannot read the resource has no calendar at
// all, and this one has to hand one over.
TEST(JapaneseImperialCalendarTest, ACalendarIsBuiltOutOfTheErasTheResourceNames)
{
    ACalendarOfJapan held;
    ASSERT_EQ(NOERROR, held.GetEc());
    ASSERT_NE(nullptr, held.Get());

    String type;
    EXPECT_EQ(NOERROR, held.Get()->GetCalendarType(type));
    EXPECT_STREQ("japanese", type.string());
}

// The moment 1970-01-01T09:00:00 in Tokyo is Showa 45, the first day of
// January, a Thursday, the first day of the year: every field of it is what
// java answers for that moment.
TEST(JapaneseImperialCalendarTest, EveryFieldOfAKnownMomentIsTheOneJavaAnswers)
{
    if (!TheZoneOfTokyoIsKnown()) {
        GTEST_SKIP() << "the database of zones is not there (DATA_PATH)";
    }

    ACalendarOfJapan held;
    ASSERT_EQ(NOERROR, held.GetEc());
    ICalendar* calendar = held.Get();

    calendar->SetTimeInMillis(0);
    EXPECT_EQ(3, FieldOf(calendar, ICalendar::ERA));             // SHOWA
    EXPECT_EQ(45, FieldOf(calendar, ICalendar::YEAR));
    EXPECT_EQ(0, FieldOf(calendar, ICalendar::MONTH));
    EXPECT_EQ(1, FieldOf(calendar, ICalendar::DAY_OF_MONTH));
    EXPECT_EQ(5, FieldOf(calendar, ICalendar::DAY_OF_WEEK));     // Thursday
    EXPECT_EQ(1, FieldOf(calendar, ICalendar::DAY_OF_YEAR));
    EXPECT_EQ(1, FieldOf(calendar, ICalendar::WEEK_OF_YEAR));
    EXPECT_EQ(9, FieldOf(calendar, ICalendar::HOUR_OF_DAY));
    EXPECT_EQ(32400000, FieldOf(calendar, ICalendar::ZONE_OFFSET));
}

// An era begins on the day the resource names, and the moment before that day
// is the last one of the era before it.
TEST(JapaneseImperialCalendarTest, TheDayAnEraBeginsIsTheFirstDayOfThatEra)
{
    if (!TheZoneOfTokyoIsKnown()) {
        GTEST_SKIP() << "the database of zones is not there (DATA_PATH)";
    }

    ACalendarOfJapan held;
    ASSERT_EQ(NOERROR, held.GetEc());
    ICalendar* calendar = held.Get();

    struct Moment {
        Long mMillis;
        Integer mEra;
        Integer mYear;
        Integer mMonth;
        Integer mDay;
    };
    const Moment moments[] = {
        // The last moment of the era before, and the first of the era.
        {SINCE_TAISHO - TOKYO_OFFSET - 1, 1, 45, 6, 29},   // Meiji 45 July 29
        {SINCE_TAISHO - TOKYO_OFFSET,     2, 1,  6, 30},   // Taisho 1 July 30
        {SINCE_SHOWA - TOKYO_OFFSET - 1,  2, 15, 11, 24},  // Taisho 15 December 24
        {SINCE_SHOWA - TOKYO_OFFSET,      3, 1,  11, 25},  // Showa 1 December 25
        {SINCE_HEISEI - TOKYO_OFFSET - 1, 3, 64, 0,  7},   // Showa 64 January 7
        {SINCE_HEISEI - TOKYO_OFFSET,     4, 1,  0,  8},   // Heisei 1 January 8
    };
    for (const Moment& moment : moments) {
        calendar->SetTimeInMillis(moment.mMillis);
        EXPECT_EQ(moment.mEra, FieldOf(calendar, ICalendar::ERA)) << moment.mMillis;
        EXPECT_EQ(moment.mYear, FieldOf(calendar, ICalendar::YEAR)) << moment.mMillis;
        EXPECT_EQ(moment.mMonth, FieldOf(calendar, ICalendar::MONTH)) << moment.mMillis;
        EXPECT_EQ(moment.mDay, FieldOf(calendar, ICalendar::DAY_OF_MONTH)) << moment.mMillis;
    }

    // Before the first era the Gregorian year is the year of the date.
    calendar->SetTimeInMillis(-5364662400000L);   // 1800-01-01T09:00 in Tokyo
    EXPECT_EQ(0, FieldOf(calendar, ICalendar::ERA));   // BEFORE_MEIJI
    EXPECT_EQ(1800, FieldOf(calendar, ICalendar::YEAR));
}

// The bounds of the year are worked out of the eras: the least maximum of the
// year is the longest a year of the shortest era could be, which is 14 for the
// eras this resource names (Taisho began in its 15th year), and the greatest
// maximum is the year of the last moment the calendar holds - not the largest
// number an Integer holds, which is what a table left unwritten answers.
TEST(JapaneseImperialCalendarTest, TheBoundsOfTheYearAreWorkedOutOfTheEras)
{
    if (!TheZoneOfTokyoIsKnown()) {
        GTEST_SKIP() << "the database of zones is not there (DATA_PATH)";
    }

    ACalendarOfJapan held;
    ASSERT_EQ(NOERROR, held.GetEc());
    ICalendar* calendar = held.Get();
    calendar->SetTimeInMillis(0);

    Bounds bounds = BoundsOf(calendar, ICalendar::YEAR);
    EXPECT_EQ(14, bounds.mLeastMaximum);
    EXPECT_EQ(1, bounds.mGreatestMinimum);
    EXPECT_GT(bounds.mMaximum, 292000000);
    EXPECT_LT(bounds.mMaximum, 292300000);
    // The greatest maximum is never smaller than the least one.
    EXPECT_GE(bounds.mMaximum, bounds.mLeastMaximum);
}

// A month of a date that is not of the last year of the last era holds three,
// four or five weeks; java answers five for the first of January of 1970 and
// five for the day Heisei began, which is what Android 8 answers.
TEST(JapaneseImperialCalendarTest, TheWeeksOfAMonthAreCountedAsAndroidCountsThem)
{
    if (!TheZoneOfTokyoIsKnown()) {
        GTEST_SKIP() << "the database of zones is not there (DATA_PATH)";
    }

    ACalendarOfJapan held;
    ASSERT_EQ(NOERROR, held.GetEc());
    ICalendar* calendar = held.Get();

    struct WeeksOfAMoment {
        Long mMillis;
        Integer mWeeks;
    };
    const WeeksOfAMoment moments[] = {
        {0, 5},             // Showa 45 January
        {SINCE_HEISEI, 5},  // Heisei 1 January
        {SINCE_SHOWA, 5},   // Showa 1 December
    };
    for (const WeeksOfAMoment& moment : moments) {
        calendar->SetTimeInMillis(moment.mMillis);
        Integer weeks = -1;
        EXPECT_EQ(NOERROR, calendar->GetActualMaximum(ICalendar::WEEK_OF_MONTH, weeks));
        EXPECT_EQ(moment.mWeeks, weeks) << moment.mMillis;
    }
}

// Adding a year to the last day of an era lands in the era that follows it,
// the way java lands there.
TEST(JapaneseImperialCalendarTest, AYearAddedAcrossAnEraLandsInTheEraThatFollows)
{
    if (!TheZoneOfTokyoIsKnown()) {
        GTEST_SKIP() << "the database of zones is not there (DATA_PATH)";
    }

    ACalendarOfJapan held;
    ASSERT_EQ(NOERROR, held.GetEc());
    ICalendar* calendar = held.Get();

    // Showa 64 January 7, the last day of Showa.
    Long lastOfShowa = SINCE_HEISEI - TOKYO_OFFSET - 1;

    // A year taken away from it lands in Taisho, fifteen years before Showa.
    calendar->SetTimeInMillis(lastOfShowa);
    EXPECT_EQ(NOERROR, calendar->Add(ICalendar::YEAR, -63));
    EXPECT_EQ(2, FieldOf(calendar, ICalendar::ERA));      // TAISHO
    EXPECT_EQ(15, FieldOf(calendar, ICalendar::YEAR));

    // A year added to it lands in the era that follows, on the same day of it.
    calendar->SetTimeInMillis(lastOfShowa);
    EXPECT_EQ(NOERROR, calendar->Add(ICalendar::YEAR, 1));     // Heisei 2
    EXPECT_EQ(4, FieldOf(calendar, ICalendar::ERA));
    EXPECT_EQ(2, FieldOf(calendar, ICalendar::YEAR));
    EXPECT_EQ(0, FieldOf(calendar, ICalendar::MONTH));
    EXPECT_EQ(7, FieldOf(calendar, ICalendar::DAY_OF_MONTH));

    // A month added to the eighth of January lands on the eighth of February,
    // which is thirty one days after it.
    calendar->SetTimeInMillis(SINCE_HEISEI - TOKYO_OFFSET);     // Heisei 1 Jan 8
    EXPECT_EQ(NOERROR, calendar->Add(ICalendar::MONTH, 1));     // February 8
    EXPECT_EQ(1, FieldOf(calendar, ICalendar::MONTH));
    EXPECT_EQ(8, FieldOf(calendar, ICalendar::DAY_OF_MONTH));
    EXPECT_EQ(SINCE_HEISEI - TOKYO_OFFSET + 31 * ONE_JAPANESE_DAY, TimeOf(calendar));
}

// A strict calendar refuses a field that stands outside of what the month and
// the era give it, and says so rather than working the moment out anyway.
TEST(JapaneseImperialCalendarTest, AStrictCalendarRefusesAFieldOutsideOfWhatItHolds)
{
    ACalendarOfJapan held;
    ASSERT_EQ(NOERROR, held.GetEc());
    ICalendar* calendar = held.Get();
    calendar->SetLenient(false);

    struct ARefusal {
        Integer mField;
        Integer mValue;
    };
    const ARefusal refusals[] = {
        {ICalendar::YEAR, 0},
        {ICalendar::MONTH, 12},
        {ICalendar::MONTH, -1},
        {ICalendar::DAY_OF_MONTH, 0},
        {ICalendar::DAY_OF_MONTH, 32},
        {ICalendar::DAY_OF_YEAR, 0},
        {ICalendar::DAY_OF_YEAR, 367},
        {ICalendar::HOUR_OF_DAY, 24},
        {ICalendar::MINUTE, 60},
        {ICalendar::SECOND, 60},
    };
    for (const ARefusal& refusal : refusals) {
        calendar->SetTimeInMillis(0);
        EXPECT_EQ(NOERROR, calendar->Set(refusal.mField, refusal.mValue));
        Long moment = -1;
        EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, calendar->GetTimeInMillis(moment))
            << refusal.mField << " " << refusal.mValue;
    }

    // The same values are worked out when the calendar is not strict.
    calendar->SetLenient(true);
    calendar->SetTimeInMillis(0);
    EXPECT_EQ(NOERROR, calendar->Set(ICalendar::MONTH, 12));
    Long moment = -1;
    EXPECT_EQ(NOERROR, calendar->GetTimeInMillis(moment));
    EXPECT_EQ(3, FieldOf(calendar, ICalendar::ERA));    // Showa 46
    EXPECT_EQ(46, FieldOf(calendar, ICalendar::YEAR));
}

// Clearing a field takes it out of what the calendar was told and back to what
// the moment gives it, and clearing them all leaves every field unset.
TEST(JapaneseImperialCalendarTest, AClearedFieldIsTakenFromTheMomentAgain)
{
    ACalendarOfJapan held;
    ASSERT_EQ(NOERROR, held.GetEc());
    ICalendar* calendar = held.Get();

    calendar->SetTimeInMillis(0);
    EXPECT_EQ(NOERROR, calendar->Set(ICalendar::MONTH, 5));    // June
    Boolean isSet = false;
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::MONTH, isSet));
    EXPECT_TRUE(isSet);

    EXPECT_EQ(NOERROR, calendar->Clear(ICalendar::MONTH));
    EXPECT_EQ(NOERROR, calendar->IsSet(ICalendar::MONTH, isSet));
    EXPECT_FALSE(isSet);
    EXPECT_EQ(0, FieldOf(calendar, ICalendar::MONTH));

    EXPECT_EQ(NOERROR, calendar->Clear());
    for (Integer field = ICalendar::ERA; field < ICalendar::FIELD_COUNT; field++) {
        EXPECT_EQ(NOERROR, calendar->IsSet(field, isSet));
        EXPECT_FALSE(isSet) << field;
    }
}
