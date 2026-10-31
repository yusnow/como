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
#include "como.util.CGregorianCalendar.h"
#include "como.util.CSimpleTimeZone.h"
#include "como.util.ICalendar.h"
#include "como.util.IDate.h"
#include "como.util.ILocale.h"
#include "como.util.ISimpleTimeZone.h"
#include "como.util.ITimeZone.h"
#include "como/util/Locale.h"
#include "como/util/TimeZone.h"
#include <comoobj.h>
#include <comoreflapi.h>
#include <comosp.h>
#include "libcore/util/CZoneInfoWallTime.h"
#include "libcore.util.IZoneInfo.h"
#include <atomic>
#include <string.h>
#include "como/core/Thread.h"
#include <gtest/gtest.h>
#include <fstream>
#include <string>

using como::core::IID_IThread;
using como::core::IThread;
using como::core::Thread;
using como::String;
using namespace como;
using como::IMetaCoclass;
using como::IMetaComponent;
using libcore::util::IZoneInfo;
using libcore::util::IID_IZoneInfoWallTime;
using libcore::util::IZoneInfoWallTime;
using como::IMetaCoclass;
using como::IMetaComponent;
using libcore::util::IZoneInfo;
using como::util::CDate;
using como::util::CGregorianCalendar;
using como::util::CSimpleTimeZone;
using como::util::ICalendar;
using como::util::IID_ICalendar;
using como::util::IID_IDate;
using como::util::IDate;
using como::util::IID_ISimpleTimeZone;
using como::util::IID_ITimeZone;
using como::util::ILocale;
using como::util::ISimpleTimeZone;
using como::util::ITimeZone;
using como::util::Locale;
using como::util::TimeZone;

static AutoPtr<ITimeZone> ZoneOf(
    /* [in] */ const String& id)
{
    AutoPtr<ITimeZone> zone;
    EXPECT_EQ(NOERROR, TimeZone::GetTimeZone(id, &zone));
    return zone;
}

static AutoPtr<IDate> NewDateOf(
    /* [in] */ Integer year,
    /* [in] */ Integer month,
    /* [in] */ Integer day)
{
    AutoPtr<ICalendar> calendar;
    CGregorianCalendar::New(year, month, day, IID_ICalendar, (IInterface**)&calendar);
    Long time = 0;
    calendar->GetTimeInMillis(time);
    AutoPtr<IDate> date;
    CDate::New(time, IID_IDate, (IInterface**)&date);
    return date;
}

static Long MillisOf(
    /* [in] */ Integer year,
    /* [in] */ Integer month,
    /* [in] */ Integer day)
{
    AutoPtr<ICalendar> calendar;
    CGregorianCalendar::New(year, month, day, IID_ICalendar, (IInterface**)&calendar);
    Long time = 0;
    calendar->GetTimeInMillis(time);
    return time;
}

static String IdOf(
    /* [in] */ ITimeZone* zone)
{
    String id;
    EXPECT_EQ(NOERROR, zone->GetID(id));
    return id;
}

static Integer RawOf(
    /* [in] */ ITimeZone* zone)
{
    Integer raw = -1;
    EXPECT_EQ(NOERROR, zone->GetRawOffset(raw));
    return raw;
}

static Boolean Contains(
    /* [in] */ const Array<String>& ids,
    /* [in] */ const String& id)
{
    for (String i : ids) {
        if (i.Equals(id)) return true;
    }
    return false;
}

static void ExpectSameString(
    /* [in] */ const String& expected,
    /* [in] */ const String& actual)
{
    EXPECT_TRUE(actual.Equals(expected)) << "was asked for ["
            << expected.string() << "] but answered [" << actual.string() << "]";
}

TEST(TimeZoneTest, TestGMTAndUTCAreAnsweredAsThemselves)
{
    // The two three letter names are answered as the zones they stand for
    AutoPtr<ITimeZone> gmt = ZoneOf(String("GMT"));
    ASSERT_TRUE(gmt != nullptr);
    ExpectSameString(String("GMT"), IdOf(gmt));
    EXPECT_EQ(0, RawOf(gmt));

    AutoPtr<ITimeZone> utc = ZoneOf(String("UTC"));
    ASSERT_TRUE(utc != nullptr);
    ExpectSameString(String("UTC"), IdOf(utc));
    EXPECT_EQ(0, RawOf(utc));

    // And each ask hands back a zone of its own, so that what is done to
    // one of them leaves the others alone
    AutoPtr<ITimeZone> gmtAgain = ZoneOf(String("GMT"));
    ASSERT_TRUE(gmtAgain != nullptr);
    EXPECT_TRUE(gmt.Get() != gmtAgain.Get());
    EXPECT_EQ(NOERROR, gmtAgain->SetID(String("Renamed")));
    EXPECT_EQ(NOERROR, gmtAgain->SetRawOffset(3600000));
    AutoPtr<ITimeZone> gmtThird = ZoneOf(String("GMT"));
    ExpectSameString(String("GMT"), IdOf(gmtThird));
    EXPECT_EQ(0, RawOf(gmtThird));
}

TEST(TimeZoneTest, TestAZoneFromTheDatabase)
{
    AutoPtr<ITimeZone> ny = ZoneOf(String("America/New_York"));
    ASSERT_TRUE(ny != nullptr);
    ExpectSameString(String("America/New_York"), IdOf(ny));
    // The fifth hour west of Greenwich, without the saving of the clock
    EXPECT_EQ(-18000000, RawOf(ny));

    // The middle of January is on standard time, the middle of July on
    // daylight saving time
    Long jan = MillisOf(2026, ICalendar::JANUARY, 15);
    Long jul = MillisOf(2026, ICalendar::JULY, 15);
    Integer offJan = 0, offJul = 0;
    EXPECT_EQ(NOERROR, ny->GetOffset(jan, offJan));
    EXPECT_EQ(NOERROR, ny->GetOffset(jul, offJul));
    EXPECT_EQ(-18000000, offJan);
    EXPECT_EQ(-14400000, offJul);

    Boolean value;
    EXPECT_EQ(NOERROR, ny->InDaylightTime(NewDateOf(2026, ICalendar::JANUARY, 15).Get(), value));
    EXPECT_FALSE(value);
    EXPECT_EQ(NOERROR, ny->InDaylightTime(NewDateOf(2026, ICalendar::JULY, 15).Get(), value));
    EXPECT_TRUE(value);

    EXPECT_EQ(NOERROR, ny->UseDaylightTime(value));
    EXPECT_TRUE(value);
    EXPECT_EQ(NOERROR, ny->ObservesDaylightTime(value));
    EXPECT_TRUE(value);
    Integer savings = 0;
    EXPECT_EQ(NOERROR, ny->GetDSTSavings(savings));
    EXPECT_EQ(3600000, savings);
}

TEST(TimeZoneTest, TestAZoneHandedBackIsItsOwn)
{
    // What is answered is the zone of the asker's own, so that renaming it
    // does not leave the name of the zone behind changed
    AutoPtr<ITimeZone> first = ZoneOf(String("America/New_York"));
    AutoPtr<ITimeZone> second = ZoneOf(String("America/New_York"));
    ASSERT_TRUE(first != nullptr);
    ASSERT_TRUE(second != nullptr);
    EXPECT_TRUE(first.Get() != second.Get());

    EXPECT_EQ(NOERROR, first->SetID(String("Renamed")));
    AutoPtr<ITimeZone> third = ZoneOf(String("America/New_York"));
    ASSERT_TRUE(third != nullptr);
    ExpectSameString(String("America/New_York"), IdOf(third));
}

TEST(TimeZoneTest, TestAnUnknownZoneFallsBackToGMT)
{
    // A name that is neither in the database nor a custom one is answered
    // as GMT, quietly and without a mistake being made of it
    const char* unknown[] = { "Not/AZone", "GMT+99:00", "GMT+01:60", "GMT+" };
    for (const char* id : unknown) {
        AutoPtr<ITimeZone> zone = ZoneOf(String(id));
        ASSERT_TRUE(zone != nullptr) << id;
        ExpectSameString(String("GMT"), IdOf(zone));
        EXPECT_EQ(0, RawOf(zone));
    }
}

TEST(TimeZoneTest, TestCustomZones)
{
    struct Case {
        const char* asked;
        const char* id;
        Integer raw;
    };
    Case cases[] = {
        { "GMT+01:00", "GMT+01:00",  3600000  },
        { "GMT+1",     "GMT+01:00",  3600000  },
        { "GMT-05:30", "GMT-05:30", -19800000 },
        { "GMT+23:59", "GMT+23:59",  86340000 },
        // "GMT-0" is a zone of the database in its own right, and is
        // answered as it stands rather than being cleaned up
        { "GMT-0",     "GMT-0",      0        },
    };
    for (const Case& c : cases) {
        AutoPtr<ITimeZone> zone = ZoneOf(String(c.asked));
        ASSERT_TRUE(zone != nullptr) << c.asked;
        ExpectSameString(String(c.id), IdOf(zone));
        EXPECT_EQ(c.raw, RawOf(zone)) << c.asked;

        // A custom zone never saves daylight time
        Boolean value;
        EXPECT_EQ(NOERROR, zone->UseDaylightTime(value));
        EXPECT_FALSE(value);
        EXPECT_EQ(NOERROR, zone->ObservesDaylightTime(value));
        EXPECT_FALSE(value);
        Integer savings = -1;
        EXPECT_EQ(NOERROR, zone->GetDSTSavings(savings));
        EXPECT_EQ(0, savings);

        // Two zones with the same offset and the same saving stand by the
        // same rules
        AutoPtr<ITimeZone> twin = ZoneOf(String(c.id));
        Boolean same = false;
        EXPECT_EQ(NOERROR, zone->HasSameRules(twin, same));
        EXPECT_TRUE(same) << c.asked;
    }

    AutoPtr<ITimeZone> six = ZoneOf(String("GMT+06:00"));
    AutoPtr<ITimeZone> five = ZoneOf(String("GMT+05:00"));
    Boolean same = true;
    EXPECT_EQ(NOERROR, five->HasSameRules(six, same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, five->HasSameRules(nullptr, same));
    EXPECT_FALSE(same);
}

TEST(TimeZoneTest, TestTheNamesOfAZone)
{
    AutoPtr<ITimeZone> ny = ZoneOf(String("America/New_York"));
    ASSERT_TRUE(ny != nullptr);
    AutoPtr<ILocale> us = Locale::GetUS();

    String name;
    EXPECT_EQ(NOERROR, ny->GetDisplayName(false, ITimeZone::LONG, us, name));
    ExpectSameString(String("Eastern Standard Time"), name);
    EXPECT_EQ(NOERROR, ny->GetDisplayName(true, ITimeZone::LONG, us, name));
    ExpectSameString(String("Eastern Daylight Time"), name);
    EXPECT_EQ(NOERROR, ny->GetDisplayName(false, ITimeZone::SHORT, us, name));
    ExpectSameString(String("EST"), name);
    EXPECT_EQ(NOERROR, ny->GetDisplayName(true, ITimeZone::SHORT, us, name));
    ExpectSameString(String("EDT"), name);
    EXPECT_EQ(NOERROR, ny->GetDisplayName(us, name));
    ExpectSameString(String("Eastern Standard Time"), name);

    // A style that is neither short nor long is refused
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              ny->GetDisplayName(false, 42, us, name));
}

TEST(TimeZoneTest, TestTheZonesThatAreAvailable)
{
    Array<String> all = TimeZone::GetAvailableIDs();
    EXPECT_LT(0, all.GetLength());
    EXPECT_TRUE(Contains(all, String("America/New_York")));

    Array<String> fifthWest = TimeZone::GetAvailableIDs(-18000000);
    EXPECT_TRUE(Contains(fifthWest, String("America/New_York")));

    Array<String> greenwich = TimeZone::GetAvailableIDs(0);
    EXPECT_FALSE(Contains(greenwich, String("America/New_York")));
}

TEST(TimeZoneTest, TestSetDefaultAndTheCopyOfIt)
{
    // What is set as the default is copied, so that what is done to the
    // one that was handed over leaves the default alone
    AutoPtr<ISimpleTimeZone> custom;
    CSimpleTimeZone::New(10800000, String("GMT+03:00"), IID_ISimpleTimeZone,
                         (IInterface**)&custom);
    ASSERT_TRUE(custom != nullptr);
    AutoPtr<ITimeZone> handed = ITimeZone::Probe(custom);
    ASSERT_TRUE(handed != nullptr);
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(handed));
    EXPECT_EQ(NOERROR, handed->SetID(String("Renamed")));
    EXPECT_EQ(NOERROR, handed->SetRawOffset(-3600000));

    AutoPtr<ITimeZone> def = TimeZone::GetDefault();
    ASSERT_TRUE(def != nullptr);
    ExpectSameString(String("GMT+03:00"), IdOf(def));
    EXPECT_EQ(10800000, RawOf(def));

    // And the default that is handed back is a copy of its own
    EXPECT_EQ(NOERROR, def->SetID(String("Renamed")));
    AutoPtr<ITimeZone> again = TimeZone::GetDefault();
    ExpectSameString(String("GMT+03:00"), IdOf(again));

    // A null default is taken back, the one of the machine comes again
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
    AutoPtr<ITimeZone> redone = TimeZone::GetDefault();
    ASSERT_TRUE(redone != nullptr);
    EXPECT_FALSE(IdOf(redone).IsNull());
}

TEST(TimeZoneTest, TestTheDefaultZoneFollowsTheMachine)
{
    std::ifstream file("/etc/timezone");
    if (!file.is_open()) {
        SUCCEED() << "no /etc/timezone on this machine";
        return;
    }
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    const char* blanks = " \t\r\n";
    std::size_t begin = content.find_first_not_of(blanks);
    if (begin == std::string::npos) {
        SUCCEED() << "an empty /etc/timezone";
        return;
    }
    std::size_t end = content.find_last_not_of(blanks);
    std::string trimmed = content.substr(begin, end - begin + 1);

    AutoPtr<ITimeZone> expected = ZoneOf(String(trimmed.c_str()));
    ASSERT_TRUE(expected != nullptr);

    // Ask the default to be taken again from the machine
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));
    AutoPtr<ITimeZone> def = TimeZone::GetDefault();
    ASSERT_TRUE(def != nullptr);
    ExpectSameString(String(trimmed.c_str()), IdOf(def));
    EXPECT_EQ(RawOf(expected), RawOf(def));
}

TEST(TimeZoneTest, TestSetIDRejectsANullName)
{
    AutoPtr<ITimeZone> zone = ZoneOf(String("GMT"));
    ASSERT_TRUE(zone != nullptr);
    EXPECT_NE(NOERROR, zone->SetID(nullptr));

    // The name it stands by is kept
    ExpectSameString(String("GMT"), IdOf(zone));

    EXPECT_EQ(NOERROR, zone->SetID(String("Renamed")));
    ExpectSameString(String("Renamed"), IdOf(zone));
}

TEST(TimeZoneTest, TestCreateGmtOffsetString)
{
    ExpectSameString(String("GMT+01:00"), TimeZone::CreateGmtOffsetString(true, true, 3600000));
    ExpectSameString(String("GMT-05:30"), TimeZone::CreateGmtOffsetString(true, true, -19800000));
    ExpectSameString(String("GMT+0000"), TimeZone::CreateGmtOffsetString(true, false, 0));
    ExpectSameString(String("-01:00"), TimeZone::CreateGmtOffsetString(false, true, -3600000));
    // Without the separator the minutes are still written, only the colon
    // between the hours and them is left out
    ExpectSameString(String("+1400"), TimeZone::CreateGmtOffsetString(false, false, 14 * 3600000));
}

TEST(TimeZoneTest, ANowhereWhoseRulesToUseIsRefusedRatherThanRead)
{
    /**
     * This coclass keeps no New of its own for anybody outside to call: what
     * the metadata says about it is how a caller of this runtime makes one.
     */
    AutoPtr<IMetaComponent> comp;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(String("libcore.so"),
                                                      nullptr, comp));
    ASSERT_TRUE(nullptr != comp);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, comp->GetCoclassNumber(coclassNumber));
    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, comp->GetAllCoclasses(coclasses));

    AutoPtr<IInterface> made;
    for (Integer c = 0; c < coclassNumber; c++) {
        IMetaCoclass* klass = coclasses[c];
        if (nullptr == klass) {
            continue;
        }
        String name;
        (void)klass->GetName(name);
        if (name.Equals("CZoneInfoWallTime")) {
            IInterface* raw = nullptr;
            ASSERT_EQ(NOERROR, klass->CreateObject(IID_IZoneInfoWallTime,
                                                   &raw));
            made = raw;
            raw->Release();
            break;
        }
    }
    ASSERT_TRUE(nullptr != made);
    AutoPtr<IZoneInfoWallTime> wallTime = IZoneInfoWallTime::Probe(made);
    ASSERT_NE(nullptr, wallTime.Get());

    /**
     * Which place's rules are used is as much this call's business as where
     * it is to write what it works out: Localtime, which asks the same thing
     * the other way about, does ask whether its zone is there. Refused
     * rather than read, with nothing written.
     */
    Integer moment = -1;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              wallTime->Mktime((IZoneInfo*)nullptr, &moment));
    EXPECT_EQ(-1, moment);
}


// What the default time zone is asked while it is being given another one.
//
// GetDefaultRef reads sDefaultTimeZone with no lock (TimeZone.cpp:432) while
// SetDefault writes it under GetClassLock() (:461). The read is two steps, so
// a SetDefault that lets go of the zone that was standing there can come
// between them.
class ZoneSetter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sRounds; i++) {
            if (0 == (i & 1)) {
                TimeZone::SetDefault(mFirst.Get());
            }
            else {
                TimeZone::SetDefault(mSecond.Get());
            }
        }
        return NOERROR;
    }

    AutoPtr<ITimeZone> mFirst;
    AutoPtr<ITimeZone> mSecond;

    static Integer sRounds;
};

COMO_INTERFACE_IMPL_1(ZoneSetter, Thread, IThread);

Integer ZoneSetter::sRounds = 0;

class ZoneAsker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < ZoneSetter::sRounds; i++) {
            AutoPtr<ITimeZone> zone = TimeZone::GetDefault();
            if (nullptr == zone) {
                sEmpty++;
                continue;
            }
            String id;
            if (FAILED(zone->GetID(id)) || nullptr == id.string() ||
                    (0 != strcmp(id.string(), "GMT+03:00") &&
                     0 != strcmp(id.string(), "GMT+05:00"))) {
                sOther++;
            }
        }
        return NOERROR;
    }

    static std::atomic<Integer> sEmpty;
    static std::atomic<Integer> sOther;
};

COMO_INTERFACE_IMPL_1(ZoneAsker, Thread, IThread);

std::atomic<Integer> ZoneAsker::sEmpty(0);
std::atomic<Integer> ZoneAsker::sOther(0);

TEST(TimeZoneTest, WhatIsAskedOfTheDefaultWhileItIsBeingGivenAnotherOne)
{
    AutoPtr<ISimpleTimeZone> firstZone;
    ASSERT_EQ(NOERROR, CSimpleTimeZone::New(10800000, String("GMT+03:00"),
            IID_ISimpleTimeZone, (IInterface**)&firstZone));
    AutoPtr<ISimpleTimeZone> secondZone;
    ASSERT_EQ(NOERROR, CSimpleTimeZone::New(18000000, String("GMT+05:00"),
            IID_ISimpleTimeZone, (IInterface**)&secondZone));

    // What the machine is set to is not one of the two this case is going to
    // alternate between, so it is told which one is the default before any of
    // the threads start.
    ASSERT_EQ(NOERROR, TimeZone::SetDefault(ITimeZone::Probe(firstZone)));
    ZoneSetter::sRounds = 200000;
    ZoneAsker::sEmpty = 0;
    ZoneAsker::sOther = 0;

    AutoPtr<ZoneSetter> setter = new ZoneSetter();
    setter->Constructor();
    setter->mFirst = ITimeZone::Probe(firstZone);
    setter->mSecond = ITimeZone::Probe(secondZone);
    ASSERT_EQ(NOERROR, setter->Start());

    const Integer ASKERS = 12;
    AutoPtr<ZoneAsker> askers[ASKERS];
    for (Integer i = 0; i < ASKERS; i++) {
        askers[i] = new ZoneAsker();
        askers[i]->Constructor();
        ASSERT_EQ(NOERROR, askers[i]->Start());
    }

    ASSERT_EQ(NOERROR, setter->Join(120000));
    for (Integer i = 0; i < ASKERS; i++) {
        ASSERT_EQ(NOERROR, askers[i]->Join(120000));
    }
    EXPECT_EQ(NOERROR, TimeZone::SetDefault(nullptr));

    EXPECT_EQ(0, ZoneAsker::sEmpty.load());
    EXPECT_EQ(0, ZoneAsker::sOther.load());
}

/**
 * What is written of a SimpleTimeZone: the fields of it, in the order and with
 * the names java writes them in. The parts after the class name are java's own
 * format; the class name in front is this library's own. (A literal written
 * without String() in that loop once turned the whole line into "true" while
 * every field after it still looked right - see known-issues B164.)
 */
TEST(TimeZoneTest, WhatIsWrittenOfASimpleTimeZone)
{
    AutoPtr<ISimpleTimeZone> zone;
    ASSERT_EQ(NOERROR, CSimpleTimeZone::New(3600000, String("Test/Zone"),
            IID_ISimpleTimeZone, (IInterface**)&zone));
    ASSERT_TRUE(zone != nullptr);

    String written;
    ASSERT_EQ(NOERROR, IObject::Probe(zone)->ToString(written));
    std::string text(written.string() == nullptr ? "" : written.string());
    // java: java.util.SimpleTimeZone[id=Test/Zone,offset=3600000,...]
    EXPECT_NE(std::string::npos,
              text.find("[id=Test/Zone,offset=3600000,dstSavings=3600000,useDaylight=false,"))
            << text;
    EXPECT_NE(std::string::npos, text.find("startYear=0,startMode=0,startMonth=0,startDay=0,"))
            << text;
    EXPECT_NE(std::string::npos, text.find("endTime=0,endTimeMode=0]")) << text;
    // Nothing of it is a "true" where a mark belongs.
    EXPECT_EQ(std::string::npos, text.find("true[")) << text;
    EXPECT_EQ(std::string::npos, text.find(",true,")) << text;
}
