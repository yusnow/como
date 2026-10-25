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

#include "como.util.CDate.h"
#include "como.util.CSimpleTimeZone.h"
#include "como.util.ICalendar.h"
#include "como.util.IDate.h"
#include "como.util.ISimpleTimeZone.h"
#include "como.util.ITimeZone.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <vector>

using namespace como;
using como::util::CDate;
using como::util::CSimpleTimeZone;
using como::util::ICalendar;
using como::util::IID_IDate;
using como::util::IID_ISimpleTimeZone;
using como::util::IID_ITimeZone;
using como::util::IDate;
using como::util::ISimpleTimeZone;
using como::util::ITimeZone;

static AutoPtr<ISimpleTimeZone> NewSimpleTimeZone(
    /* [in] */ Integer rawOffset,
    /* [in] */ const String& id)
{
    AutoPtr<ISimpleTimeZone> zone;
    CSimpleTimeZone::New(rawOffset, id, IID_ISimpleTimeZone,
            (IInterface**)&zone);
    return zone;
}

/** The strings of the answers are compared by what they say, not by where
 * they are held. */
static void ExpectSameString(
    /* [in] */ const String& expected,
    /* [in] */ const String& actual)
{
    EXPECT_TRUE(actual.Equals(expected)) << "was asked for ["
            << expected.string() << "] but answered [" << actual.string() << "]";
}

TEST(SimpleTimeZoneTest, TestIsRegisteredAsSimpleTimeZone)
{
    AutoPtr<ISimpleTimeZone> zone = NewSimpleTimeZone(0, String("UTC"));
    ASSERT_NE(nullptr, zone.Get());

    // A zone is a plain time zone as well as a simple one.
    EXPECT_NE(nullptr, ITimeZone::Probe(zone.Get()));
}

TEST(SimpleTimeZoneTest, TestEveryConstructor)
{
    // The zone of a stated offset from the mean time and a stated name.
    AutoPtr<ISimpleTimeZone> plain;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(3600000, String("One"),
            IID_ISimpleTimeZone, (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());

    // The zone whose daylight time starts and ends at stated points.
    AutoPtr<ISimpleTimeZone> ruled;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(3600000, String("One"),
            ICalendar::MARCH, 1, ICalendar::SUNDAY, 3600000,
            ICalendar::NOVEMBER, 1, ICalendar::SUNDAY, 3600000,
            IID_ISimpleTimeZone, (IInterface**)&ruled));
    ASSERT_NE(nullptr, ruled.Get());
    Boolean result;
    EXPECT_EQ(NOERROR, ITimeZone::Probe(ruled)->UseDaylightTime(result));
    EXPECT_TRUE(result);
}

TEST(SimpleTimeZoneTest, TestOffsetAndId)
{
    AutoPtr<ISimpleTimeZone> zone = NewSimpleTimeZone(3600000, String("One"));
    AutoPtr<ITimeZone> asZone = ITimeZone::Probe(zone);

    String id;
    EXPECT_EQ(NOERROR, asZone->GetID(id));
    ExpectSameString(String("One"), id);

    Integer rawOffset;
    EXPECT_EQ(NOERROR, asZone->GetRawOffset(rawOffset));
    EXPECT_EQ(3600000, rawOffset);

    EXPECT_EQ(NOERROR, asZone->SetRawOffset(7200000));
    EXPECT_EQ(NOERROR, asZone->GetRawOffset(rawOffset));
    EXPECT_EQ(7200000, rawOffset);

    // A zone that was given no rule for daylight time keeps none.
    Boolean result;
    EXPECT_EQ(NOERROR, asZone->UseDaylightTime(result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, asZone->ObservesDaylightTime(result));
    EXPECT_FALSE(result);

    // The offset of such a zone is its offset from the mean time.
    Integer offset;
    EXPECT_EQ(NOERROR, asZone->GetOffset(0LL, offset));
    EXPECT_EQ(7200000, offset);

    EXPECT_EQ(NOERROR, asZone->SetID(String("Two")));
    EXPECT_EQ(NOERROR, asZone->GetID(id));
    ExpectSameString(String("Two"), id);
}

TEST(SimpleTimeZoneTest, TestDaylightTimeOfARuledZone)
{
    // The zone whose daylight time starts on the first Sunday of April and
    // ends on the last Sunday of October, as the rule of the European Union
    // has it.
    AutoPtr<ISimpleTimeZone> zone;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(3600000, String("Europe/Brussels"),
            ICalendar::APRIL, 1, ICalendar::SUNDAY, 3600000,
            ICalendar::OCTOBER, -1, ICalendar::SUNDAY, 3600000,
            IID_ISimpleTimeZone, (IInterface**)&zone));
    ASSERT_NE(nullptr, zone.Get());
    AutoPtr<ITimeZone> asZone = ITimeZone::Probe(zone);

    EXPECT_EQ(NOERROR, zone->SetDSTSavings(3600000));

    Boolean result;
    EXPECT_EQ(NOERROR, asZone->UseDaylightTime(result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, asZone->ObservesDaylightTime(result));
    EXPECT_TRUE(result);

    Integer savings;
    EXPECT_EQ(NOERROR, asZone->GetDSTSavings(savings));
    EXPECT_EQ(3600000, savings);

    // The offset of the zone in the middle of the year is its offset from
    // the mean time and the daylight time of an hour on top of it.
    Integer offset;
    EXPECT_EQ(NOERROR, asZone->GetOffset(1, 2026, ICalendar::JULY, 1,
            ICalendar::WEDNESDAY, 0, offset));
    EXPECT_EQ(7200000, offset);

    // A day of the winter of the year nineteen seventy is not in the
    // daylight time of a zone of the northern half of the world, while a
    // day of its summer is.
    AutoPtr<IDate> winter, summer;
    EXPECT_EQ(NOERROR, CDate::New(2026 - 1900, ICalendar::JANUARY, 15,
            IID_IDate, (IInterface**)&winter));
    EXPECT_EQ(NOERROR, CDate::New(2026 - 1900, ICalendar::JULY, 15,
            IID_IDate, (IInterface**)&summer));

    Boolean inDaylight;
    EXPECT_EQ(NOERROR, asZone->InDaylightTime(winter, inDaylight));
    EXPECT_FALSE(inDaylight);
    EXPECT_EQ(NOERROR, asZone->InDaylightTime(summer, inDaylight));
    EXPECT_TRUE(inDaylight);
}

TEST(SimpleTimeZoneTest, TestRulesOfTwoZones)
{
    AutoPtr<ISimpleTimeZone> one = NewSimpleTimeZone(3600000, String("One"));
    AutoPtr<ISimpleTimeZone> same = NewSimpleTimeZone(3600000, String("Same"));
    AutoPtr<ISimpleTimeZone> other = NewSimpleTimeZone(7200000, String("Other"));

    // Two zones of one offset and no rule at all are of the same rules,
    // what their names are notwithstanding.
    Boolean result;
    EXPECT_EQ(NOERROR, ITimeZone::Probe(one)->HasSameRules(
            ITimeZone::Probe(same), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, ITimeZone::Probe(one)->HasSameRules(
            ITimeZone::Probe(other), result));
    EXPECT_FALSE(result);

    // The year the daylight time of a zone starts in is not of the rules
    // of a zone that has no daylight time at all.
    EXPECT_EQ(NOERROR, one->SetStartYear(2026));
    EXPECT_EQ(NOERROR, ITimeZone::Probe(one)->HasSameRules(
            ITimeZone::Probe(same), result));
    EXPECT_TRUE(result);

    // The start and the end of the daylight time of a zone.
    EXPECT_EQ(NOERROR, one->SetStartRule(ICalendar::APRIL, 1,
            ICalendar::SUNDAY, 3600000));
    EXPECT_EQ(NOERROR, one->SetEndRule(ICalendar::OCTOBER, -1,
            ICalendar::SUNDAY, 3600000));
    EXPECT_EQ(NOERROR, ITimeZone::Probe(one)->UseDaylightTime(result));
    EXPECT_TRUE(result);

    AutoPtr<ISimpleTimeZone> sameRules;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(3600000, String("Same Rules"),
            ICalendar::APRIL, 1, ICalendar::SUNDAY, 3600000,
            ICalendar::OCTOBER, -1, ICalendar::SUNDAY, 3600000,
            IID_ISimpleTimeZone, (IInterface**)&sameRules));
    ASSERT_NE(nullptr, sameRules.Get());

    // The year the daylight time of a zone starts in is of the rules of a
    // zone that has one, so the two are of the same rules only once it is
    // set to the same year on both of them.
    EXPECT_EQ(NOERROR, ITimeZone::Probe(one)->HasSameRules(
            ITimeZone::Probe(sameRules), result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, sameRules->SetStartYear(2026));
    EXPECT_EQ(NOERROR, ITimeZone::Probe(one)->HasSameRules(
            ITimeZone::Probe(sameRules), result));
    EXPECT_TRUE(result);
}

TEST(SimpleTimeZoneTest, TestManyZonesAreHeldAtOnce)
{
    const Integer count = 500;
    std::vector<AutoPtr<ITimeZone>> zones;
    zones.reserve(count);
    for (Integer i = 0;  i < count;  ++i) {
        AutoPtr<ISimpleTimeZone> zone = NewSimpleTimeZone(i * 60000,
                String::Format("Zone-%d", i));
        ASSERT_NE(nullptr, zone.Get());
        zones.push_back(ITimeZone::Probe(zone));
    }

    // Every one of them answered for the offset it was given.
    for (Integer i = 0;  i < count;  ++i) {
        Integer offset;
        EXPECT_EQ(NOERROR, zones[i]->GetRawOffset(offset));
        EXPECT_EQ(i * 60000, offset);
        String id;
        EXPECT_EQ(NOERROR, zones[i]->GetID(id));
        ExpectSameString(String::Format("Zone-%d", i), id);
    }
}
/**
 * One summer time rule, stated the way a caller states it: how the zone is
 * built, and what is said to it afterwards. The numbers are the ones the
 * rule is made of; the calls are the rules of the beginning and the end of
 * summer time, the year they begin to hold, and the hour that is saved.
 */
struct ZoneSpec
{
    Integer kind;
    Integer raw;
    const char* id;
    const char* args;
    const char* calls;
};

static const ZoneSpec ZONES[] = {
    { 0, 0, "GMT", "", "" },
    { 0, -18000000, "EST", "", "" },
    { 0, 3600000, "One", "", "" },
    { 1, -18000000, "EST", "2,2,1,7200000,10,1,1,7200000", "" },
    { 2, -18000000, "EST", "2,2,1,7200000,10,1,1,7200000,3600000", "" },
    { 2, -18000000, "EST", "2,2,1,7200000,10,1,1,7200000,7200000", "" },
    { 1, 3600000, "Dom", "2,1,0,0,10,1,0,0", "" },
    { 1, 3600000, "GeDom", "2,8,-1,0,10,1,-1,0", "" },
    { 1, 3600000, "LeDom", "2,-1,-1,0,10,-1,-1,0", "" },
    { 1, 3600000, "Last", "2,-1,1,0,10,-1,1,0", "" },
    { 3, -18000000, "Modes", "2,2,1,7200000,1,10,1,1,7200000,2,3600000", "" },
    { 3, -18000000, "Wall", "2,2,1,7200000,0,10,1,1,7200000,0,3600000", "" },
    { 1, 36000000, "South", "9,1,1,7200000,2,1,1,7200000", "" },
    { 0, -18000000, "EST", "", "s4,2,2,1,7200000;e4,10,1,1,7200000;sy,1990" },
    { 0, -18000000, "EST", "", "s4,2,2,1,7200000;e4,10,1,1,7200000;sy,2100" },
    { 1, 3600000, "SameDay", "2,1,0,0,2,1,0,0", "" },
    { 0, 0, "GMT", "", "raw,7200000;dst,1800000" },
};

/** One thing asked of one zone, and the answer the source gives. */
struct QuestionCase
{
    Integer zone;
    const char* question;
    const char* answer;
};

static const QuestionCase WHAT_A_ZONE_ANSWERS[] = {
    { 0, "uses", "false,false,0,0,GMT" },
    { 0, "offat:916401600000", "0" },
    { 0, "day:916401600000", "false" },
    { 0, "offat:932040000000", "0" },
    { 0, "day:932040000000", "false" },
    { 0, "offat:947937600000", "0" },
    { 0, "day:947937600000", "false" },
    { 0, "offat:952776000000", "0" },
    { 0, "day:952776000000", "false" },
    { 0, "offat:952830000000", "0" },
    { 0, "day:952830000000", "false" },
    { 0, "offat:963662400000", "0" },
    { 0, "day:963662400000", "false" },
    { 0, "offat:973339200000", "0" },
    { 0, "day:973339200000", "false" },
    { 0, "offat:973393200000", "0" },
    { 0, "day:973393200000", "false" },
    { 0, "offat:977745600000", "0" },
    { 0, "day:977745600000", "false" },
    { 0, "offat:1276603200000", "0" },
    { 0, "day:1276603200000", "false" },
    { 0, "offat:4116744000000", "0" },
    { 0, "day:4116744000000", "false" },
    { 0, "offat:613915200000", "0" },
    { 0, "day:613915200000", "false" },
    { 0, "off:1,1999,0,15,6,43200000", "0" },
    { 0, "off:1,1999,6,15,5,43200000", "0" },
    { 0, "off:1,2000,0,15,7,43200000", "0" },
    { 0, "off:1,2000,2,11,7,43200000", "0" },
    { 0, "off:1,2000,2,12,1,10800000", "0" },
    { 0, "off:1,2000,6,15,7,43200000", "0" },
    { 0, "off:1,2000,10,4,7,43200000", "0" },
    { 0, "off:1,2000,10,5,1,10800000", "0" },
    { 0, "off:1,2000,11,25,2,43200000", "0" },
    { 0, "off:1,2010,5,15,3,43200000", "0" },
    { 0, "off:1,2100,5,15,3,43200000", "0" },
    { 0, "off:1,1989,5,15,5,43200000", "0" },
    { 0, "off:0,2000,6,15,1,0", "0" },
    { 1, "uses", "false,false,-18000000,0,EST" },
    { 1, "offat:916401600000", "-18000000" },
    { 1, "day:916401600000", "false" },
    { 1, "offat:932040000000", "-18000000" },
    { 1, "day:932040000000", "false" },
    { 1, "offat:947937600000", "-18000000" },
    { 1, "day:947937600000", "false" },
    { 1, "offat:952776000000", "-18000000" },
    { 1, "day:952776000000", "false" },
    { 1, "offat:952830000000", "-18000000" },
    { 1, "day:952830000000", "false" },
    { 1, "offat:963662400000", "-18000000" },
    { 1, "day:963662400000", "false" },
    { 1, "offat:973339200000", "-18000000" },
    { 1, "day:973339200000", "false" },
    { 1, "offat:973393200000", "-18000000" },
    { 1, "day:973393200000", "false" },
    { 1, "offat:977745600000", "-18000000" },
    { 1, "day:977745600000", "false" },
    { 1, "offat:1276603200000", "-18000000" },
    { 1, "day:1276603200000", "false" },
    { 1, "offat:4116744000000", "-18000000" },
    { 1, "day:4116744000000", "false" },
    { 1, "offat:613915200000", "-18000000" },
    { 1, "day:613915200000", "false" },
    { 1, "off:1,1999,0,15,6,43200000", "-18000000" },
    { 1, "off:1,1999,6,15,5,43200000", "-18000000" },
    { 1, "off:1,2000,0,15,7,43200000", "-18000000" },
    { 1, "off:1,2000,2,11,7,43200000", "-18000000" },
    { 1, "off:1,2000,2,12,1,10800000", "-18000000" },
    { 1, "off:1,2000,6,15,7,43200000", "-18000000" },
    { 1, "off:1,2000,10,4,7,43200000", "-18000000" },
    { 1, "off:1,2000,10,5,1,10800000", "-18000000" },
    { 1, "off:1,2000,11,25,2,43200000", "-18000000" },
    { 1, "off:1,2010,5,15,3,43200000", "-18000000" },
    { 1, "off:1,2100,5,15,3,43200000", "-18000000" },
    { 1, "off:1,1989,5,15,5,43200000", "-18000000" },
    { 1, "off:0,2000,6,15,1,0", "-18000000" },
    { 2, "uses", "false,false,3600000,0,One" },
    { 2, "offat:916401600000", "3600000" },
    { 2, "day:916401600000", "false" },
    { 2, "offat:932040000000", "3600000" },
    { 2, "day:932040000000", "false" },
    { 2, "offat:947937600000", "3600000" },
    { 2, "day:947937600000", "false" },
    { 2, "offat:952776000000", "3600000" },
    { 2, "day:952776000000", "false" },
    { 2, "offat:952830000000", "3600000" },
    { 2, "day:952830000000", "false" },
    { 2, "offat:963662400000", "3600000" },
    { 2, "day:963662400000", "false" },
    { 2, "offat:973339200000", "3600000" },
    { 2, "day:973339200000", "false" },
    { 2, "offat:973393200000", "3600000" },
    { 2, "day:973393200000", "false" },
    { 2, "offat:977745600000", "3600000" },
    { 2, "day:977745600000", "false" },
    { 2, "offat:1276603200000", "3600000" },
    { 2, "day:1276603200000", "false" },
    { 2, "offat:4116744000000", "3600000" },
    { 2, "day:4116744000000", "false" },
    { 2, "offat:613915200000", "3600000" },
    { 2, "day:613915200000", "false" },
    { 2, "off:1,1999,0,15,6,43200000", "3600000" },
    { 2, "off:1,1999,6,15,5,43200000", "3600000" },
    { 2, "off:1,2000,0,15,7,43200000", "3600000" },
    { 2, "off:1,2000,2,11,7,43200000", "3600000" },
    { 2, "off:1,2000,2,12,1,10800000", "3600000" },
    { 2, "off:1,2000,6,15,7,43200000", "3600000" },
    { 2, "off:1,2000,10,4,7,43200000", "3600000" },
    { 2, "off:1,2000,10,5,1,10800000", "3600000" },
    { 2, "off:1,2000,11,25,2,43200000", "3600000" },
    { 2, "off:1,2010,5,15,3,43200000", "3600000" },
    { 2, "off:1,2100,5,15,3,43200000", "3600000" },
    { 2, "off:1,1989,5,15,5,43200000", "3600000" },
    { 2, "off:0,2000,6,15,1,0", "3600000" },
    { 3, "uses", "true,true,-18000000,3600000,EST" },
    { 3, "offat:916401600000", "-18000000" },
    { 3, "day:916401600000", "false" },
    { 3, "offat:932040000000", "-14400000" },
    { 3, "day:932040000000", "true" },
    { 3, "offat:947937600000", "-18000000" },
    { 3, "day:947937600000", "false" },
    { 3, "offat:952776000000", "-18000000" },
    { 3, "day:952776000000", "false" },
    { 3, "offat:952830000000", "-18000000" },
    { 3, "day:952830000000", "false" },
    { 3, "offat:963662400000", "-14400000" },
    { 3, "day:963662400000", "true" },
    { 3, "offat:973339200000", "-14400000" },
    { 3, "day:973339200000", "true" },
    { 3, "offat:973393200000", "-14400000" },
    { 3, "day:973393200000", "true" },
    { 3, "offat:977745600000", "-18000000" },
    { 3, "day:977745600000", "false" },
    { 3, "offat:1276603200000", "-14400000" },
    { 3, "day:1276603200000", "true" },
    { 3, "offat:4116744000000", "-14400000" },
    { 3, "day:4116744000000", "true" },
    { 3, "offat:613915200000", "-14400000" },
    { 3, "day:613915200000", "true" },
    { 3, "off:1,1999,0,15,6,43200000", "-18000000" },
    { 3, "off:1,1999,6,15,5,43200000", "-14400000" },
    { 3, "off:1,2000,0,15,7,43200000", "-18000000" },
    { 3, "off:1,2000,2,11,7,43200000", "-18000000" },
    { 3, "off:1,2000,2,12,1,10800000", "-14400000" },
    { 3, "off:1,2000,6,15,7,43200000", "-14400000" },
    { 3, "off:1,2000,10,4,7,43200000", "-14400000" },
    { 3, "off:1,2000,10,5,1,10800000", "-18000000" },
    { 3, "off:1,2000,11,25,2,43200000", "-18000000" },
    { 3, "off:1,2010,5,15,3,43200000", "-14400000" },
    { 3, "off:1,2100,5,15,3,43200000", "-14400000" },
    { 3, "off:1,1989,5,15,5,43200000", "-14400000" },
    { 3, "off:0,2000,6,15,1,0", "-18000000" },
    { 4, "uses", "true,true,-18000000,3600000,EST" },
    { 4, "offat:916401600000", "-18000000" },
    { 4, "day:916401600000", "false" },
    { 4, "offat:932040000000", "-14400000" },
    { 4, "day:932040000000", "true" },
    { 4, "offat:947937600000", "-18000000" },
    { 4, "day:947937600000", "false" },
    { 4, "offat:952776000000", "-18000000" },
    { 4, "day:952776000000", "false" },
    { 4, "offat:952830000000", "-18000000" },
    { 4, "day:952830000000", "false" },
    { 4, "offat:963662400000", "-14400000" },
    { 4, "day:963662400000", "true" },
    { 4, "offat:973339200000", "-14400000" },
    { 4, "day:973339200000", "true" },
    { 4, "offat:973393200000", "-14400000" },
    { 4, "day:973393200000", "true" },
    { 4, "offat:977745600000", "-18000000" },
    { 4, "day:977745600000", "false" },
    { 4, "offat:1276603200000", "-14400000" },
    { 4, "day:1276603200000", "true" },
    { 4, "offat:4116744000000", "-14400000" },
    { 4, "day:4116744000000", "true" },
    { 4, "offat:613915200000", "-14400000" },
    { 4, "day:613915200000", "true" },
    { 4, "off:1,1999,0,15,6,43200000", "-18000000" },
    { 4, "off:1,1999,6,15,5,43200000", "-14400000" },
    { 4, "off:1,2000,0,15,7,43200000", "-18000000" },
    { 4, "off:1,2000,2,11,7,43200000", "-18000000" },
    { 4, "off:1,2000,2,12,1,10800000", "-14400000" },
    { 4, "off:1,2000,6,15,7,43200000", "-14400000" },
    { 4, "off:1,2000,10,4,7,43200000", "-14400000" },
    { 4, "off:1,2000,10,5,1,10800000", "-18000000" },
    { 4, "off:1,2000,11,25,2,43200000", "-18000000" },
    { 4, "off:1,2010,5,15,3,43200000", "-14400000" },
    { 4, "off:1,2100,5,15,3,43200000", "-14400000" },
    { 4, "off:1,1989,5,15,5,43200000", "-14400000" },
    { 4, "off:0,2000,6,15,1,0", "-18000000" },
    { 5, "uses", "true,true,-18000000,7200000,EST" },
    { 5, "offat:916401600000", "-18000000" },
    { 5, "day:916401600000", "false" },
    { 5, "offat:932040000000", "-10800000" },
    { 5, "day:932040000000", "true" },
    { 5, "offat:947937600000", "-18000000" },
    { 5, "day:947937600000", "false" },
    { 5, "offat:952776000000", "-18000000" },
    { 5, "day:952776000000", "false" },
    { 5, "offat:952830000000", "-18000000" },
    { 5, "day:952830000000", "false" },
    { 5, "offat:963662400000", "-10800000" },
    { 5, "day:963662400000", "true" },
    { 5, "offat:973339200000", "-10800000" },
    { 5, "day:973339200000", "true" },
    { 5, "offat:973393200000", "-10800000" },
    { 5, "day:973393200000", "true" },
    { 5, "offat:977745600000", "-18000000" },
    { 5, "day:977745600000", "false" },
    { 5, "offat:1276603200000", "-10800000" },
    { 5, "day:1276603200000", "true" },
    { 5, "offat:4116744000000", "-10800000" },
    { 5, "day:4116744000000", "true" },
    { 5, "offat:613915200000", "-10800000" },
    { 5, "day:613915200000", "true" },
    { 5, "off:1,1999,0,15,6,43200000", "-18000000" },
    { 5, "off:1,1999,6,15,5,43200000", "-10800000" },
    { 5, "off:1,2000,0,15,7,43200000", "-18000000" },
    { 5, "off:1,2000,2,11,7,43200000", "-18000000" },
    { 5, "off:1,2000,2,12,1,10800000", "-10800000" },
    { 5, "off:1,2000,6,15,7,43200000", "-10800000" },
    { 5, "off:1,2000,10,4,7,43200000", "-10800000" },
    { 5, "off:1,2000,10,5,1,10800000", "-18000000" },
    { 5, "off:1,2000,11,25,2,43200000", "-18000000" },
    { 5, "off:1,2010,5,15,3,43200000", "-10800000" },
    { 5, "off:1,2100,5,15,3,43200000", "-10800000" },
    { 5, "off:1,1989,5,15,5,43200000", "-10800000" },
    { 5, "off:0,2000,6,15,1,0", "-18000000" },
    { 6, "uses", "true,true,3600000,3600000,Dom" },
    { 6, "offat:916401600000", "3600000" },
    { 6, "day:916401600000", "false" },
    { 6, "offat:932040000000", "7200000" },
    { 6, "day:932040000000", "true" },
    { 6, "offat:947937600000", "3600000" },
    { 6, "day:947937600000", "false" },
    { 6, "offat:952776000000", "7200000" },
    { 6, "day:952776000000", "true" },
    { 6, "offat:952830000000", "7200000" },
    { 6, "day:952830000000", "true" },
    { 6, "offat:963662400000", "7200000" },
    { 6, "day:963662400000", "true" },
    { 6, "offat:973339200000", "3600000" },
    { 6, "day:973339200000", "false" },
    { 6, "offat:973393200000", "3600000" },
    { 6, "day:973393200000", "false" },
    { 6, "offat:977745600000", "3600000" },
    { 6, "day:977745600000", "false" },
    { 6, "offat:1276603200000", "7200000" },
    { 6, "day:1276603200000", "true" },
    { 6, "offat:4116744000000", "7200000" },
    { 6, "day:4116744000000", "true" },
    { 6, "offat:613915200000", "7200000" },
    { 6, "day:613915200000", "true" },
    { 6, "off:1,1999,0,15,6,43200000", "3600000" },
    { 6, "off:1,1999,6,15,5,43200000", "7200000" },
    { 6, "off:1,2000,0,15,7,43200000", "3600000" },
    { 6, "off:1,2000,2,11,7,43200000", "7200000" },
    { 6, "off:1,2000,2,12,1,10800000", "7200000" },
    { 6, "off:1,2000,6,15,7,43200000", "7200000" },
    { 6, "off:1,2000,10,4,7,43200000", "3600000" },
    { 6, "off:1,2000,10,5,1,10800000", "3600000" },
    { 6, "off:1,2000,11,25,2,43200000", "3600000" },
    { 6, "off:1,2010,5,15,3,43200000", "7200000" },
    { 6, "off:1,2100,5,15,3,43200000", "7200000" },
    { 6, "off:1,1989,5,15,5,43200000", "7200000" },
    { 6, "off:0,2000,6,15,1,0", "3600000" },
    { 7, "uses", "true,true,3600000,3600000,GeDom" },
    { 7, "offat:916401600000", "3600000" },
    { 7, "day:916401600000", "false" },
    { 7, "offat:932040000000", "7200000" },
    { 7, "day:932040000000", "true" },
    { 7, "offat:947937600000", "3600000" },
    { 7, "day:947937600000", "false" },
    { 7, "offat:952776000000", "3600000" },
    { 7, "day:952776000000", "false" },
    { 7, "offat:952830000000", "7200000" },
    { 7, "day:952830000000", "true" },
    { 7, "offat:963662400000", "7200000" },
    { 7, "day:963662400000", "true" },
    { 7, "offat:973339200000", "7200000" },
    { 7, "day:973339200000", "true" },
    { 7, "offat:973393200000", "3600000" },
    { 7, "day:973393200000", "false" },
    { 7, "offat:977745600000", "3600000" },
    { 7, "day:977745600000", "false" },
    { 7, "offat:1276603200000", "7200000" },
    { 7, "day:1276603200000", "true" },
    { 7, "offat:4116744000000", "7200000" },
    { 7, "day:4116744000000", "true" },
    { 7, "offat:613915200000", "7200000" },
    { 7, "day:613915200000", "true" },
    { 7, "off:1,1999,0,15,6,43200000", "3600000" },
    { 7, "off:1,1999,6,15,5,43200000", "7200000" },
    { 7, "off:1,2000,0,15,7,43200000", "3600000" },
    { 7, "off:1,2000,2,11,7,43200000", "3600000" },
    { 7, "off:1,2000,2,12,1,10800000", "7200000" },
    { 7, "off:1,2000,6,15,7,43200000", "7200000" },
    { 7, "off:1,2000,10,4,7,43200000", "7200000" },
    { 7, "off:1,2000,10,5,1,10800000", "3600000" },
    { 7, "off:1,2000,11,25,2,43200000", "3600000" },
    { 7, "off:1,2010,5,15,3,43200000", "7200000" },
    { 7, "off:1,2100,5,15,3,43200000", "7200000" },
    { 7, "off:1,1989,5,15,5,43200000", "7200000" },
    { 7, "off:0,2000,6,15,1,0", "3600000" },
    { 8, "uses", "true,true,3600000,3600000,LeDom" },
    { 8, "offat:916401600000", "3600000" },
    { 8, "day:916401600000", "false" },
    { 8, "offat:932040000000", "7200000" },
    { 8, "day:932040000000", "true" },
    { 8, "offat:947937600000", "3600000" },
    { 8, "day:947937600000", "false" },
    { 8, "offat:952776000000", "7200000" },
    { 8, "day:952776000000", "true" },
    { 8, "offat:952830000000", "7200000" },
    { 8, "day:952830000000", "true" },
    { 8, "offat:963662400000", "7200000" },
    { 8, "day:963662400000", "true" },
    { 8, "offat:973339200000", "3600000" },
    { 8, "day:973339200000", "false" },
    { 8, "offat:973393200000", "3600000" },
    { 8, "day:973393200000", "false" },
    { 8, "offat:977745600000", "3600000" },
    { 8, "day:977745600000", "false" },
    { 8, "offat:1276603200000", "7200000" },
    { 8, "day:1276603200000", "true" },
    { 8, "offat:4116744000000", "7200000" },
    { 8, "day:4116744000000", "true" },
    { 8, "offat:613915200000", "7200000" },
    { 8, "day:613915200000", "true" },
    { 8, "off:1,1999,0,15,6,43200000", "3600000" },
    { 8, "off:1,1999,6,15,5,43200000", "7200000" },
    { 8, "off:1,2000,0,15,7,43200000", "3600000" },
    { 8, "off:1,2000,2,11,7,43200000", "7200000" },
    { 8, "off:1,2000,2,12,1,10800000", "7200000" },
    { 8, "off:1,2000,6,15,7,43200000", "7200000" },
    { 8, "off:1,2000,10,4,7,43200000", "3600000" },
    { 8, "off:1,2000,10,5,1,10800000", "3600000" },
    { 8, "off:1,2000,11,25,2,43200000", "3600000" },
    { 8, "off:1,2010,5,15,3,43200000", "7200000" },
    { 8, "off:1,2100,5,15,3,43200000", "7200000" },
    { 8, "off:1,1989,5,15,5,43200000", "7200000" },
    { 8, "off:0,2000,6,15,1,0", "3600000" },
    { 9, "uses", "true,true,3600000,3600000,Last" },
    { 9, "offat:916401600000", "3600000" },
    { 9, "day:916401600000", "false" },
    { 9, "offat:932040000000", "7200000" },
    { 9, "day:932040000000", "true" },
    { 9, "offat:947937600000", "3600000" },
    { 9, "day:947937600000", "false" },
    { 9, "offat:952776000000", "3600000" },
    { 9, "day:952776000000", "false" },
    { 9, "offat:952830000000", "3600000" },
    { 9, "day:952830000000", "false" },
    { 9, "offat:963662400000", "7200000" },
    { 9, "day:963662400000", "true" },
    { 9, "offat:973339200000", "7200000" },
    { 9, "day:973339200000", "true" },
    { 9, "offat:973393200000", "7200000" },
    { 9, "day:973393200000", "true" },
    { 9, "offat:977745600000", "3600000" },
    { 9, "day:977745600000", "false" },
    { 9, "offat:1276603200000", "7200000" },
    { 9, "day:1276603200000", "true" },
    { 9, "offat:4116744000000", "7200000" },
    { 9, "day:4116744000000", "true" },
    { 9, "offat:613915200000", "7200000" },
    { 9, "day:613915200000", "true" },
    { 9, "off:1,1999,0,15,6,43200000", "3600000" },
    { 9, "off:1,1999,6,15,5,43200000", "7200000" },
    { 9, "off:1,2000,0,15,7,43200000", "3600000" },
    { 9, "off:1,2000,2,11,7,43200000", "3600000" },
    { 9, "off:1,2000,2,12,1,10800000", "3600000" },
    { 9, "off:1,2000,6,15,7,43200000", "7200000" },
    { 9, "off:1,2000,10,4,7,43200000", "7200000" },
    { 9, "off:1,2000,10,5,1,10800000", "7200000" },
    { 9, "off:1,2000,11,25,2,43200000", "3600000" },
    { 9, "off:1,2010,5,15,3,43200000", "7200000" },
    { 9, "off:1,2100,5,15,3,43200000", "7200000" },
    { 9, "off:1,1989,5,15,5,43200000", "7200000" },
    { 9, "off:0,2000,6,15,1,0", "3600000" },
    { 10, "uses", "true,true,-18000000,3600000,Modes" },
    { 10, "offat:916401600000", "-18000000" },
    { 10, "day:916401600000", "false" },
    { 10, "offat:932040000000", "-14400000" },
    { 10, "day:932040000000", "true" },
    { 10, "offat:947937600000", "-18000000" },
    { 10, "day:947937600000", "false" },
    { 10, "offat:952776000000", "-18000000" },
    { 10, "day:952776000000", "false" },
    { 10, "offat:952830000000", "-18000000" },
    { 10, "day:952830000000", "false" },
    { 10, "offat:963662400000", "-14400000" },
    { 10, "day:963662400000", "true" },
    { 10, "offat:973339200000", "-14400000" },
    { 10, "day:973339200000", "true" },
    { 10, "offat:973393200000", "-18000000" },
    { 10, "day:973393200000", "false" },
    { 10, "offat:977745600000", "-18000000" },
    { 10, "day:977745600000", "false" },
    { 10, "offat:1276603200000", "-14400000" },
    { 10, "day:1276603200000", "true" },
    { 10, "offat:4116744000000", "-14400000" },
    { 10, "day:4116744000000", "true" },
    { 10, "offat:613915200000", "-14400000" },
    { 10, "day:613915200000", "true" },
    { 10, "off:1,1999,0,15,6,43200000", "-18000000" },
    { 10, "off:1,1999,6,15,5,43200000", "-14400000" },
    { 10, "off:1,2000,0,15,7,43200000", "-18000000" },
    { 10, "off:1,2000,2,11,7,43200000", "-18000000" },
    { 10, "off:1,2000,2,12,1,10800000", "-14400000" },
    { 10, "off:1,2000,6,15,7,43200000", "-14400000" },
    { 10, "off:1,2000,10,4,7,43200000", "-14400000" },
    { 10, "off:1,2000,10,5,1,10800000", "-18000000" },
    { 10, "off:1,2000,11,25,2,43200000", "-18000000" },
    { 10, "off:1,2010,5,15,3,43200000", "-14400000" },
    { 10, "off:1,2100,5,15,3,43200000", "-14400000" },
    { 10, "off:1,1989,5,15,5,43200000", "-14400000" },
    { 10, "off:0,2000,6,15,1,0", "-18000000" },
    { 11, "uses", "true,true,-18000000,3600000,Wall" },
    { 11, "offat:916401600000", "-18000000" },
    { 11, "day:916401600000", "false" },
    { 11, "offat:932040000000", "-14400000" },
    { 11, "day:932040000000", "true" },
    { 11, "offat:947937600000", "-18000000" },
    { 11, "day:947937600000", "false" },
    { 11, "offat:952776000000", "-18000000" },
    { 11, "day:952776000000", "false" },
    { 11, "offat:952830000000", "-18000000" },
    { 11, "day:952830000000", "false" },
    { 11, "offat:963662400000", "-14400000" },
    { 11, "day:963662400000", "true" },
    { 11, "offat:973339200000", "-14400000" },
    { 11, "day:973339200000", "true" },
    { 11, "offat:973393200000", "-14400000" },
    { 11, "day:973393200000", "true" },
    { 11, "offat:977745600000", "-18000000" },
    { 11, "day:977745600000", "false" },
    { 11, "offat:1276603200000", "-14400000" },
    { 11, "day:1276603200000", "true" },
    { 11, "offat:4116744000000", "-14400000" },
    { 11, "day:4116744000000", "true" },
    { 11, "offat:613915200000", "-14400000" },
    { 11, "day:613915200000", "true" },
    { 11, "off:1,1999,0,15,6,43200000", "-18000000" },
    { 11, "off:1,1999,6,15,5,43200000", "-14400000" },
    { 11, "off:1,2000,0,15,7,43200000", "-18000000" },
    { 11, "off:1,2000,2,11,7,43200000", "-18000000" },
    { 11, "off:1,2000,2,12,1,10800000", "-14400000" },
    { 11, "off:1,2000,6,15,7,43200000", "-14400000" },
    { 11, "off:1,2000,10,4,7,43200000", "-14400000" },
    { 11, "off:1,2000,10,5,1,10800000", "-18000000" },
    { 11, "off:1,2000,11,25,2,43200000", "-18000000" },
    { 11, "off:1,2010,5,15,3,43200000", "-14400000" },
    { 11, "off:1,2100,5,15,3,43200000", "-14400000" },
    { 11, "off:1,1989,5,15,5,43200000", "-14400000" },
    { 11, "off:0,2000,6,15,1,0", "-18000000" },
    { 12, "uses", "true,true,36000000,3600000,South" },
    { 12, "offat:916401600000", "39600000" },
    { 12, "day:916401600000", "true" },
    { 12, "offat:932040000000", "36000000" },
    { 12, "day:932040000000", "false" },
    { 12, "offat:947937600000", "39600000" },
    { 12, "day:947937600000", "true" },
    { 12, "offat:952776000000", "36000000" },
    { 12, "day:952776000000", "false" },
    { 12, "offat:952830000000", "36000000" },
    { 12, "day:952830000000", "false" },
    { 12, "offat:963662400000", "36000000" },
    { 12, "day:963662400000", "false" },
    { 12, "offat:973339200000", "39600000" },
    { 12, "day:973339200000", "true" },
    { 12, "offat:973393200000", "39600000" },
    { 12, "day:973393200000", "true" },
    { 12, "offat:977745600000", "39600000" },
    { 12, "day:977745600000", "true" },
    { 12, "offat:1276603200000", "36000000" },
    { 12, "day:1276603200000", "false" },
    { 12, "offat:4116744000000", "36000000" },
    { 12, "day:4116744000000", "false" },
    { 12, "offat:613915200000", "36000000" },
    { 12, "day:613915200000", "false" },
    { 12, "off:1,1999,0,15,6,43200000", "39600000" },
    { 12, "off:1,1999,6,15,5,43200000", "36000000" },
    { 12, "off:1,2000,0,15,7,43200000", "39600000" },
    { 12, "off:1,2000,2,11,7,43200000", "36000000" },
    { 12, "off:1,2000,2,12,1,10800000", "36000000" },
    { 12, "off:1,2000,6,15,7,43200000", "36000000" },
    { 12, "off:1,2000,10,4,7,43200000", "39600000" },
    { 12, "off:1,2000,10,5,1,10800000", "39600000" },
    { 12, "off:1,2000,11,25,2,43200000", "39600000" },
    { 12, "off:1,2010,5,15,3,43200000", "36000000" },
    { 12, "off:1,2100,5,15,3,43200000", "36000000" },
    { 12, "off:1,1989,5,15,5,43200000", "36000000" },
    { 12, "off:0,2000,6,15,1,0", "36000000" },
    { 13, "uses", "true,true,-18000000,3600000,EST" },
    { 13, "offat:916401600000", "-18000000" },
    { 13, "day:916401600000", "false" },
    { 13, "offat:932040000000", "-14400000" },
    { 13, "day:932040000000", "true" },
    { 13, "offat:947937600000", "-18000000" },
    { 13, "day:947937600000", "false" },
    { 13, "offat:952776000000", "-18000000" },
    { 13, "day:952776000000", "false" },
    { 13, "offat:952830000000", "-18000000" },
    { 13, "day:952830000000", "false" },
    { 13, "offat:963662400000", "-14400000" },
    { 13, "day:963662400000", "true" },
    { 13, "offat:973339200000", "-14400000" },
    { 13, "day:973339200000", "true" },
    { 13, "offat:973393200000", "-14400000" },
    { 13, "day:973393200000", "true" },
    { 13, "offat:977745600000", "-18000000" },
    { 13, "day:977745600000", "false" },
    { 13, "offat:1276603200000", "-14400000" },
    { 13, "day:1276603200000", "true" },
    { 13, "offat:4116744000000", "-14400000" },
    { 13, "day:4116744000000", "true" },
    { 13, "offat:613915200000", "-18000000" },
    { 13, "day:613915200000", "false" },
    { 13, "off:1,1999,0,15,6,43200000", "-18000000" },
    { 13, "off:1,1999,6,15,5,43200000", "-14400000" },
    { 13, "off:1,2000,0,15,7,43200000", "-18000000" },
    { 13, "off:1,2000,2,11,7,43200000", "-18000000" },
    { 13, "off:1,2000,2,12,1,10800000", "-14400000" },
    { 13, "off:1,2000,6,15,7,43200000", "-14400000" },
    { 13, "off:1,2000,10,4,7,43200000", "-14400000" },
    { 13, "off:1,2000,10,5,1,10800000", "-18000000" },
    { 13, "off:1,2000,11,25,2,43200000", "-18000000" },
    { 13, "off:1,2010,5,15,3,43200000", "-14400000" },
    { 13, "off:1,2100,5,15,3,43200000", "-14400000" },
    { 13, "off:1,1989,5,15,5,43200000", "-18000000" },
    { 13, "off:0,2000,6,15,1,0", "-18000000" },
    { 14, "uses", "true,true,-18000000,3600000,EST" },
    { 14, "offat:916401600000", "-18000000" },
    { 14, "day:916401600000", "false" },
    { 14, "offat:932040000000", "-18000000" },
    { 14, "day:932040000000", "false" },
    { 14, "offat:947937600000", "-18000000" },
    { 14, "day:947937600000", "false" },
    { 14, "offat:952776000000", "-18000000" },
    { 14, "day:952776000000", "false" },
    { 14, "offat:952830000000", "-18000000" },
    { 14, "day:952830000000", "false" },
    { 14, "offat:963662400000", "-18000000" },
    { 14, "day:963662400000", "false" },
    { 14, "offat:973339200000", "-18000000" },
    { 14, "day:973339200000", "false" },
    { 14, "offat:973393200000", "-18000000" },
    { 14, "day:973393200000", "false" },
    { 14, "offat:977745600000", "-18000000" },
    { 14, "day:977745600000", "false" },
    { 14, "offat:1276603200000", "-18000000" },
    { 14, "day:1276603200000", "false" },
    { 14, "offat:4116744000000", "-14400000" },
    { 14, "day:4116744000000", "true" },
    { 14, "offat:613915200000", "-18000000" },
    { 14, "day:613915200000", "false" },
    { 14, "off:1,1999,0,15,6,43200000", "-18000000" },
    { 14, "off:1,1999,6,15,5,43200000", "-18000000" },
    { 14, "off:1,2000,0,15,7,43200000", "-18000000" },
    { 14, "off:1,2000,2,11,7,43200000", "-18000000" },
    { 14, "off:1,2000,2,12,1,10800000", "-18000000" },
    { 14, "off:1,2000,6,15,7,43200000", "-18000000" },
    { 14, "off:1,2000,10,4,7,43200000", "-18000000" },
    { 14, "off:1,2000,10,5,1,10800000", "-18000000" },
    { 14, "off:1,2000,11,25,2,43200000", "-18000000" },
    { 14, "off:1,2010,5,15,3,43200000", "-18000000" },
    { 14, "off:1,2100,5,15,3,43200000", "-14400000" },
    { 14, "off:1,1989,5,15,5,43200000", "-18000000" },
    { 14, "off:0,2000,6,15,1,0", "-18000000" },
    { 15, "uses", "true,true,3600000,3600000,SameDay" },
    { 15, "offat:916401600000", "7200000" },
    { 15, "day:916401600000", "true" },
    { 15, "offat:932040000000", "7200000" },
    { 15, "day:932040000000", "true" },
    { 15, "offat:947937600000", "7200000" },
    { 15, "day:947937600000", "true" },
    { 15, "offat:952776000000", "7200000" },
    { 15, "day:952776000000", "true" },
    { 15, "offat:952830000000", "7200000" },
    { 15, "day:952830000000", "true" },
    { 15, "offat:963662400000", "7200000" },
    { 15, "day:963662400000", "true" },
    { 15, "offat:973339200000", "7200000" },
    { 15, "day:973339200000", "true" },
    { 15, "offat:973393200000", "7200000" },
    { 15, "day:973393200000", "true" },
    { 15, "offat:977745600000", "7200000" },
    { 15, "day:977745600000", "true" },
    { 15, "offat:1276603200000", "7200000" },
    { 15, "day:1276603200000", "true" },
    { 15, "offat:4116744000000", "7200000" },
    { 15, "day:4116744000000", "true" },
    { 15, "offat:613915200000", "7200000" },
    { 15, "day:613915200000", "true" },
    { 15, "off:1,1999,0,15,6,43200000", "7200000" },
    { 15, "off:1,1999,6,15,5,43200000", "7200000" },
    { 15, "off:1,2000,0,15,7,43200000", "7200000" },
    { 15, "off:1,2000,2,11,7,43200000", "7200000" },
    { 15, "off:1,2000,2,12,1,10800000", "7200000" },
    { 15, "off:1,2000,6,15,7,43200000", "7200000" },
    { 15, "off:1,2000,10,4,7,43200000", "7200000" },
    { 15, "off:1,2000,10,5,1,10800000", "7200000" },
    { 15, "off:1,2000,11,25,2,43200000", "7200000" },
    { 15, "off:1,2010,5,15,3,43200000", "7200000" },
    { 15, "off:1,2100,5,15,3,43200000", "7200000" },
    { 15, "off:1,1989,5,15,5,43200000", "7200000" },
    { 15, "off:0,2000,6,15,1,0", "3600000" },
    { 16, "uses", "false,false,7200000,0,GMT" },
    { 16, "offat:916401600000", "7200000" },
    { 16, "day:916401600000", "false" },
    { 16, "offat:932040000000", "7200000" },
    { 16, "day:932040000000", "false" },
    { 16, "offat:947937600000", "7200000" },
    { 16, "day:947937600000", "false" },
    { 16, "offat:952776000000", "7200000" },
    { 16, "day:952776000000", "false" },
    { 16, "offat:952830000000", "7200000" },
    { 16, "day:952830000000", "false" },
    { 16, "offat:963662400000", "7200000" },
    { 16, "day:963662400000", "false" },
    { 16, "offat:973339200000", "7200000" },
    { 16, "day:973339200000", "false" },
    { 16, "offat:973393200000", "7200000" },
    { 16, "day:973393200000", "false" },
    { 16, "offat:977745600000", "7200000" },
    { 16, "day:977745600000", "false" },
    { 16, "offat:1276603200000", "7200000" },
    { 16, "day:1276603200000", "false" },
    { 16, "offat:4116744000000", "7200000" },
    { 16, "day:4116744000000", "false" },
    { 16, "offat:613915200000", "7200000" },
    { 16, "day:613915200000", "false" },
    { 16, "off:1,1999,0,15,6,43200000", "7200000" },
    { 16, "off:1,1999,6,15,5,43200000", "7200000" },
    { 16, "off:1,2000,0,15,7,43200000", "7200000" },
    { 16, "off:1,2000,2,11,7,43200000", "7200000" },
    { 16, "off:1,2000,2,12,1,10800000", "7200000" },
    { 16, "off:1,2000,6,15,7,43200000", "7200000" },
    { 16, "off:1,2000,10,4,7,43200000", "7200000" },
    { 16, "off:1,2000,10,5,1,10800000", "7200000" },
    { 16, "off:1,2000,11,25,2,43200000", "7200000" },
    { 16, "off:1,2010,5,15,3,43200000", "7200000" },
    { 16, "off:1,2100,5,15,3,43200000", "7200000" },
    { 16, "off:1,1989,5,15,5,43200000", "7200000" },
    { 16, "off:0,2000,6,15,1,0", "7200000" },
    { 3, "offat:952844399999", "-18000000" },
    { 3, "day:952844399999", "false" },
    { 3, "offat:952844400000", "-14400000" },
    { 3, "day:952844400000", "true" },
    { 3, "offat:973403999999", "-14400000" },
    { 3, "day:973403999999", "true" },
    { 3, "offat:973404000000", "-18000000" },
    { 3, "day:973404000000", "false" },
    { 4, "offat:952844399999", "-18000000" },
    { 4, "day:952844399999", "false" },
    { 4, "offat:952844400000", "-14400000" },
    { 4, "day:952844400000", "true" },
    { 4, "offat:973403999999", "-14400000" },
    { 4, "day:973403999999", "true" },
    { 4, "offat:973404000000", "-18000000" },
    { 4, "day:973404000000", "false" },
    { 5, "offat:952844399999", "-18000000" },
    { 5, "day:952844399999", "false" },
    { 5, "offat:952844400000", "-10800000" },
    { 5, "day:952844400000", "true" },
    { 5, "offat:973400399999", "-10800000" },
    { 5, "day:973400399999", "true" },
    { 5, "offat:973400400000", "-18000000" },
    { 5, "day:973400400000", "false" },
    { 6, "offat:951865199999", "3600000" },
    { 6, "day:951865199999", "false" },
    { 6, "offat:951865200000", "7200000" },
    { 6, "day:951865200000", "true" },
    { 6, "offat:973029599999", "7200000" },
    { 6, "day:973029599999", "true" },
    { 6, "offat:973029600000", "3600000" },
    { 6, "day:973029600000", "false" },
    { 7, "offat:952815599999", "3600000" },
    { 7, "day:952815599999", "false" },
    { 7, "offat:952815600000", "7200000" },
    { 7, "day:952815600000", "true" },
    { 7, "offat:973375199999", "7200000" },
    { 7, "day:973375199999", "true" },
    { 7, "offat:973375200000", "3600000" },
    { 7, "day:973375200000", "false" },
    { 8, "offat:951605999999", "3600000" },
    { 8, "day:951605999999", "false" },
    { 8, "offat:951606000000", "7200000" },
    { 8, "day:951606000000", "true" },
    { 8, "offat:972770399999", "7200000" },
    { 8, "day:972770399999", "true" },
    { 8, "offat:972770400000", "3600000" },
    { 8, "day:972770400000", "false" },
    { 9, "offat:954025199999", "3600000" },
    { 9, "day:954025199999", "false" },
    { 9, "offat:954025200000", "7200000" },
    { 9, "day:954025200000", "true" },
    { 9, "offat:975189599999", "7200000" },
    { 9, "day:975189599999", "true" },
    { 9, "offat:975189600000", "3600000" },
    { 9, "day:975189600000", "false" },
    { 10, "offat:952844399999", "-18000000" },
    { 10, "day:952844399999", "false" },
    { 10, "offat:952844400000", "-14400000" },
    { 10, "day:952844400000", "true" },
    { 10, "offat:973389599999", "-14400000" },
    { 10, "day:973389599999", "true" },
    { 10, "offat:973389600000", "-18000000" },
    { 10, "day:973389600000", "false" },
    { 11, "offat:952844399999", "-18000000" },
    { 11, "day:952844399999", "false" },
    { 11, "offat:952844400000", "-14400000" },
    { 11, "day:952844400000", "true" },
    { 11, "offat:973403999999", "-14400000" },
    { 11, "day:973403999999", "true" },
    { 11, "offat:973404000000", "-18000000" },
    { 11, "day:973404000000", "false" },
    { 12, "offat:952181999999", "39600000" },
    { 12, "day:952181999999", "true" },
    { 12, "offat:952182000000", "36000000" },
    { 12, "day:952182000000", "false" },
    { 12, "offat:970329599999", "36000000" },
    { 12, "day:970329599999", "false" },
    { 12, "offat:970329600000", "39600000" },
    { 12, "day:970329600000", "true" },
    { 13, "offat:952844399999", "-18000000" },
    { 13, "day:952844399999", "false" },
    { 13, "offat:952844400000", "-14400000" },
    { 13, "day:952844400000", "true" },
    { 13, "offat:973403999999", "-14400000" },
    { 13, "day:973403999999", "true" },
    { 13, "offat:973404000000", "-18000000" },
    { 13, "day:973404000000", "false" },
    { 15, "offat:951861599999", "7200000" },
    { 15, "day:951861599999", "true" },
    { 15, "offat:951861600000", "3600000" },
    { 15, "day:951861600000", "false" },
    { 15, "offat:951865199999", "3600000" },
    { 15, "day:951865199999", "false" },
    { 15, "offat:951865200000", "7200000" },
    { 15, "day:951865200000", "true" },
    { 3, "same:4", "true" },
    { 4, "same:3", "true" },
    { 3, "same:5", "false" },
    { 5, "same:3", "false" },
    { 3, "same:6", "false" },
    { 6, "same:3", "false" },
    { 3, "same:7", "false" },
    { 7, "same:3", "false" },
    { 3, "same:13", "false" },
    { 13, "same:3", "false" },
    { 3, "same:14", "false" },
    { 14, "same:3", "false" },
    { 6, "same:7", "false" },
    { 7, "same:6", "false" },
    { 9, "same:10", "false" },
    { 10, "same:9", "false" },
    { 0, "same:1", "false" },
    { 1, "same:0", "false" },
    { 12, "same:3", "false" },
    { 3, "same:12", "false" },
    { 13, "same:14", "false" },
    { 14, "same:13", "false" },
    { 15, "same:3", "false" },
    { 3, "same:15", "false" },
};

/** One rule that is not a rule, and whether it is refused. */
struct RefusedCase
{
    const char* call;
    const char* answer;
};

static const RefusedCase WHAT_IS_REFUSED[] = {
    { "s3,12,1,0", "IllegalArgumentException" },
    { "s3,-1,1,0", "IllegalArgumentException" },
    { "s3,0,0,0", "ok:-18000000,0" },
    { "s3,0,32,0", "IllegalArgumentException" },
    { "s3,0,-32,0", "IllegalArgumentException" },
    { "s3,0,1,-1", "IllegalArgumentException" },
    { "s3,0,1,86400001", "IllegalArgumentException" },
    { "dst,0", "IllegalArgumentException" },
    { "dst,-1", "IllegalArgumentException" },
    { "s4,0,1,0,0", "ok:-18000000,0" },
    { "s4,0,1,8,0", "IllegalArgumentException" },
    { "s4,0,-1,1,0", "ok:-18000000,0" },
    { "s4,0,32,1,0", "IllegalArgumentException" },
    { "s5,0,1,1,0,true", "ok:-18000000,0" },
    { "s5,12,1,1,0,true", "IllegalArgumentException" },
    { "s5,0,0,1,0,true", "ok:-18000000,0" },
    { "e3,12,1,0", "IllegalArgumentException" },
    { "e3,0,0,0", "ok:-18000000,0" },
    { "e3,0,32,0", "IllegalArgumentException" },
    { "e4,0,1,0,0", "ok:-18000000,0" },
    { "e4,0,1,8,0", "IllegalArgumentException" },
    { "e5,0,-1,1,0,false", "ok:-18000000,0" },
    { "sy,0", "ok:-18000000,0" },
};

/** The numbers of a rule, written one behind the other. */
static std::vector<Integer> NumbersOf(const String& s)
{
    std::vector<Integer> numbers;
    if (s.GetLength() == 0) {
        return numbers;
    }
    String rest = s;
    while (true) {
        Integer at = rest.IndexOf(U',');
        if (at < 0) {
            numbers.push_back((Integer)strtol(rest.string(), nullptr, 10));
            break;
        }
        numbers.push_back(
                (Integer)strtol(rest.Substring(0, at).string(), nullptr, 10));
        rest = rest.Substring(at + 1, rest.GetLength());
    }
    return numbers;
}

/** The calls of a rule, one behind the other. */
static std::vector<String> CallsOf(const String& s)
{
    std::vector<String> calls;
    if (s.GetLength() == 0) {
        return calls;
    }
    String rest = s;
    while (true) {
        Integer at = rest.IndexOf(U';');
        if (at < 0) {
            calls.push_back(rest);
            break;
        }
        calls.push_back(rest.Substring(0, at));
        rest = rest.Substring(at + 1, rest.GetLength());
    }
    return calls;
}

/** A zone built out of the numbers of its rule. */
static AutoPtr<ISimpleTimeZone> ZoneOf(const ZoneSpec& c)
{
    AutoPtr<ISimpleTimeZone> zone;
    std::vector<Integer> a = NumbersOf(String(c.args));
    switch (c.kind) {
    case 0:
        EXPECT_EQ(NOERROR, CSimpleTimeZone::New(
                c.raw, String(c.id), IID_ISimpleTimeZone, (IInterface**)&zone));
        break;
    case 1:
        EXPECT_EQ(NOERROR, CSimpleTimeZone::New(
                c.raw, String(c.id), a[0], a[1], a[2], a[3], a[4], a[5], a[6],
                a[7], IID_ISimpleTimeZone, (IInterface**)&zone));
        break;
    case 2:
        EXPECT_EQ(NOERROR, CSimpleTimeZone::New(
                c.raw, String(c.id), a[0], a[1], a[2], a[3], a[4], a[5], a[6],
                a[7], a[8], IID_ISimpleTimeZone, (IInterface**)&zone));
        break;
    default:
        EXPECT_EQ(NOERROR, CSimpleTimeZone::New(
                c.raw, String(c.id), a[0], a[1], a[2], a[3], a[4], a[5], a[6],
                a[7], a[8], a[9], a[10], IID_ISimpleTimeZone,
                (IInterface**)&zone));
        break;
    }
    return zone;
}

/** One rule said to a zone, and whether the zone takes it. */
static ECode SayTo(ISimpleTimeZone* zone, const String& call)
{
    Integer at = call.IndexOf(U',');
    String head = at < 0 ? call : call.Substring(0, at);
    std::vector<Integer> rest = NumbersOf(
            at < 0 ? String() : call.Substring(at + 1, call.GetLength()));
    if (head.Equals(String("s3"))) {
        return zone->SetStartRule(rest[0], rest[1], rest[2]);
    }
    if (head.Equals(String("s4"))) {
        return zone->SetStartRule(rest[0], rest[1], rest[2], rest[3]);
    }
    if (head.Equals(String("s5"))) {
        return zone->SetStartRule(
                rest[0], rest[1], rest[2], rest[3], rest[4] != 0);
    }
    if (head.Equals(String("e3"))) {
        return zone->SetEndRule(rest[0], rest[1], rest[2]);
    }
    if (head.Equals(String("e4"))) {
        return zone->SetEndRule(rest[0], rest[1], rest[2], rest[3]);
    }
    if (head.Equals(String("e5"))) {
        return zone->SetEndRule(
                rest[0], rest[1], rest[2], rest[3], rest[4] != 0);
    }
    if (head.Equals(String("sy"))) {
        return zone->SetStartYear(rest[0]);
    }
    if (head.Equals(String("dst"))) {
        return zone->SetDSTSavings(rest[0]);
    }
    if (head.Equals(String("raw"))) {
        return ITimeZone::Probe(zone)->SetRawOffset(rest[0]);
    }
    return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
}

static void SayAll(ISimpleTimeZone* zone, const String& calls)
{
    std::vector<String> each = CallsOf(calls);
    for (const String& call : each) {
        EXPECT_EQ(NOERROR, SayTo(zone, call)) << call.string();
    }
}

/** A moment is measured in thousandths of a second, which is more than
   an Integer can hold, so it is read as a Long. */
static Long LongOf(const String& s)
{
    return (Long)strtoll(s.string(), nullptr, 10);
}

/** What a zone answers to one thing asked of it. */
static String OneAnswer(
    /* [in] */ ITimeZone* zone,
    /* [in] */ const String& question,
    /* [in] */ const std::vector<AutoPtr<ISimpleTimeZone>>& all,
    /* [out] */ Boolean& asked)
{
    asked = true;
    Integer at = question.IndexOf(U':');
    String kind = at < 0 ? question : question.Substring(0, at);
    std::vector<Integer> n = NumbersOf(
            at < 0 ? String() : question.Substring(at + 1, question.GetLength()));
    if (kind.Equals(String("uses"))) {
        Boolean uses = false, observes = false;
        Integer raw = -1, dst = -1;
        String id;
        EXPECT_EQ(NOERROR, zone->UseDaylightTime(uses));
        EXPECT_EQ(NOERROR, zone->ObservesDaylightTime(observes));
        EXPECT_EQ(NOERROR, zone->GetRawOffset(raw));
        EXPECT_EQ(NOERROR, ITimeZone::Probe(zone)->GetDSTSavings(dst));
        EXPECT_EQ(NOERROR, zone->GetID(id));
        std::string text;
        text += uses ? "true" : "false";
        text += ',';
        text += observes ? "true" : "false";
        text += ',';
        text += std::to_string(raw);
        text += ',';
        text += std::to_string(dst);
        text += ',';
        text += std::string(id.string());
        return String(text.c_str());
    }
    if (kind.Equals(String("offat"))) {
        Integer offset = -1;
        ECode ec = zone->GetOffset(
                LongOf(question.Substring(at + 1, question.GetLength())), offset);
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return String(std::to_string(offset).c_str());
    }
    if (kind.Equals(String("off"))) {
        Integer offset = -1;
        ECode ec = zone->GetOffset(n[0], n[1], n[2], n[3], n[4], n[5], offset);
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return String(std::to_string(offset).c_str());
    }
    if (kind.Equals(String("day"))) {
        AutoPtr<IDate> moment;
        EXPECT_EQ(NOERROR, CDate::New(
                LongOf(question.Substring(at + 1, question.GetLength())),
                IID_IDate, (IInterface**)&moment));
        Boolean daylight = false;
        ECode ec = zone->InDaylightTime(moment, daylight);
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return String(daylight ? "true" : "false");
    }
    if (kind.Equals(String("same"))) {
        Boolean same = false;
        ECode ec = zone->HasSameRules(ITimeZone::Probe(all[n[0]]), same);
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return String(same ? "true" : "false");
    }
    asked = false;
    return String();
}

/**
 * Each zone whose summer time rule a caller states itself, asked what it
 * says about itself and about a moment: how far it stands from the mean
 * time at that moment, whether that moment is in summer time, whether the
 * rule holds for a year, and whether two zones are one rule.
 */
TEST(SimpleTimeZoneTest, WhatAZoneSaysAboutItselfAndAboutMoments)
{
    std::vector<AutoPtr<ISimpleTimeZone>> all;
    for (const ZoneSpec& c : ZONES) {
        AutoPtr<ISimpleTimeZone> zone = ZoneOf(c);
        ASSERT_TRUE(zone != nullptr) << c.id;
        SayAll(zone, String(c.calls));
        all.push_back(zone);
    }
    for (const QuestionCase& c : WHAT_A_ZONE_ANSWERS) {
        Boolean asked = true;
        String answer = OneAnswer(ITimeZone::Probe(all[c.zone]),
                String(c.question), all, asked);
        if (!asked) {
            EXPECT_TRUE(asked) << c.zone << " / " << c.question;
            continue;
        }
        EXPECT_STREQ(c.answer, answer.string())
                << c.zone << " / " << c.question;
    }
}

/**
 * A month, a day of the month or a day of the week that is not one, and an
 * hour that saves nothing: a rule is refused rather than taken as a rule
 * that never begins.
 */
TEST(SimpleTimeZoneTest, WhatIsRefusedRatherThanTakenAsARule)
{
    for (const RefusedCase& c : WHAT_IS_REFUSED) {
        AutoPtr<ISimpleTimeZone> zone;
        ASSERT_EQ(NOERROR, CSimpleTimeZone::New(
                -18000000, String("EST"), IID_ISimpleTimeZone,
                (IInterface**)&zone));
        ASSERT_TRUE(zone != nullptr);
        ECode ec = SayTo(zone, String(c.call));
        String answer = String(c.answer);
        if (answer.Equals(String("IllegalArgumentException"))) {
            EXPECT_TRUE(FAILED(ec)) << c.call;
            EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, ec) << c.call;
            continue;
        }
        EXPECT_EQ(NOERROR, ec) << c.call;
        std::vector<Integer> n = NumbersOf(
                answer.Substring(3, answer.GetLength()));
        Integer raw = -1, dst = -1;
        EXPECT_EQ(NOERROR, ITimeZone::Probe(zone)->GetRawOffset(raw));
        EXPECT_EQ(NOERROR, ITimeZone::Probe(zone)->GetDSTSavings(dst));
        EXPECT_EQ(n[0], raw) << c.call;
        EXPECT_EQ(n[1], dst) << c.call;
    }
}

/**
 * Two zones of the same identifier, the same offset and the same rules are one
 * zone, which is what java answers: what a zone does to a moment is the zone,
 * and the object that carries it has no say. The hash is the one of the
 * identifier, made the way java makes the hash of a text.
 */
TEST(SimpleTimeZoneTest, TestTwoZonesOfOneKindAreOneZone)
{
    AutoPtr<ISimpleTimeZone> one = NewSimpleTimeZone(3600000, String("X"));
    AutoPtr<ISimpleTimeZone> same = NewSimpleTimeZone(3600000, String("X"));
    AutoPtr<ISimpleTimeZone> otherOffset = NewSimpleTimeZone(0, String("X"));
    AutoPtr<ISimpleTimeZone> otherName = NewSimpleTimeZone(3600000, String("Y"));
    ASSERT_TRUE(one != nullptr && same != nullptr &&
            otherOffset != nullptr && otherName != nullptr);

    AutoPtr<IObject> asObject = IObject::Probe(one.Get());
    ASSERT_TRUE(asObject != nullptr);

    Boolean equal = false;
    EXPECT_EQ(NOERROR, asObject->Equals(same.Get(), equal));
    EXPECT_TRUE(equal) << "one identifier, one offset, one zone";

    EXPECT_EQ(NOERROR, asObject->Equals(otherOffset.Get(), equal));
    EXPECT_FALSE(equal) << "another offset is another zone";

    EXPECT_EQ(NOERROR, asObject->Equals(otherName.Get(), equal));
    EXPECT_FALSE(equal) << "another identifier is another zone";

    EXPECT_EQ(NOERROR, asObject->Equals(nullptr, equal));
    EXPECT_FALSE(equal);

    /*
     * Two zones that are one answer the same hash. What that number is does not
     * follow java's: java chains the identifier with every field of the rule,
     * while what is answered here is the fields folded together - the contract
     * that equal zones hash alike is what a map needs, and it holds.
     */
    Long hash = 0, again = 0;
    EXPECT_EQ(NOERROR, asObject->GetHashCode(hash));
    EXPECT_EQ(NOERROR, IObject::Probe(same.Get())->GetHashCode(again));
    EXPECT_EQ(hash, again);

    // two zones of another day of the year are two zones
    AutoPtr<ISimpleTimeZone> rule = nullptr;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(0, String("R"),
            2, 1, 0, 0, 10, 1, 0, 0, 3600000, IID_ISimpleTimeZone,
            (IInterface**)&rule));
    ASSERT_TRUE(rule != nullptr);
    AutoPtr<ISimpleTimeZone> otherRule = nullptr;
    EXPECT_EQ(NOERROR, CSimpleTimeZone::New(0, String("R"),
            2, 2, 0, 0, 10, 1, 0, 0, 3600000, IID_ISimpleTimeZone,
            (IInterface**)&otherRule));
    ASSERT_TRUE(otherRule != nullptr);

    EXPECT_EQ(NOERROR, asObject->Equals(rule.Get(), equal));
    EXPECT_FALSE(equal);
    AutoPtr<IObject> ruleObject = IObject::Probe(rule.Get());
    ASSERT_TRUE(ruleObject != nullptr);
    EXPECT_EQ(NOERROR, ruleObject->Equals(rule.Get(), equal));
    EXPECT_TRUE(equal);
    EXPECT_EQ(NOERROR, ruleObject->Equals(otherRule.Get(), equal));
    EXPECT_FALSE(equal) << "another rule is another zone";
}

