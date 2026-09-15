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
