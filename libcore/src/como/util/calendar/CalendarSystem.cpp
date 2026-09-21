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

#include "como/core/AutoLock.h"
#include "como/core/ClassLoader.h"
#include "como/core/CoreUtils.h"
#include "como/util/CHashMap.h"
#include "como/util/concurrent/CConcurrentHashMap.h"
#include "como/util/CProperties.h"
#include "como/util/calendar/CalendarSystem.h"
#include "como/util/calendar/CGregorian.h"
#include "como/util/calendar/LocalGregorianCalendar.h"
#include "como.util.IMap.h"
#include "como.util.calendar.ILocalGregorianCalendar.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::ClassLoader;
using como::core::CoreUtils;
using como::util::concurrent::CConcurrentHashMap;

namespace como {
namespace util {
namespace calendar {

INIT_PROI_3 AutoPtr<IMap> CalendarSystem::sNames;
INIT_PROI_3 AutoPtr<IConcurrentMap> CalendarSystem::sCalendars;
INIT_PROI_3 AutoPtr<IGregorian> CalendarSystem::GREGORIAN_INSTANCE;

COMO_INTERFACE_IMPL_1(CalendarSystem, SyncObject, ICalendarSystem);

ECode CalendarSystem::StaticInitialize()
{
    static Boolean sInitialized = false;
    static SyncObject sLock;

    if (!sInitialized) {
        AutoLock lock(sLock);
        if (!sInitialized) {
            AutoPtr<IClassLoader> loader = ClassLoader::GetSystemClassLoader();
            AutoPtr<IMetaCoclass> gregorianClass;
            loader->LoadCoclass(String("como::util::calendar::CGregorian"), gregorianClass);
            AutoPtr<IMetaCoclass> japaneseClass;
            loader->LoadCoclass(String("como::util::calendar::CLocalGregorianCalendar"),
                                japaneseClass);
            AutoPtr<IMetaCoclass> julianClass;
            loader->LoadCoclass(String("como::util::calendar::CJulianCalendar"), julianClass);
            CHashMap::New(IID_IMap, (IInterface**)&sNames);
            sNames->Put(CoreUtils::Box(String("gregorian")), gregorianClass);
            sNames->Put(CoreUtils::Box(String("japanese")), japaneseClass);
            sNames->Put(CoreUtils::Box(String("julian")), julianClass);

            // sCalendars is read (and written back) by ForName below; it used to
            // be left null, so the very first non-gregorian lookup crashed.
            CConcurrentHashMap::New(3, como::util::concurrent::IID_IConcurrentMap,
                                    (IInterface**)&sCalendars);

            CGregorian::New(IID_IGregorian, (IInterface**)&GREGORIAN_INSTANCE);

            sInitialized = true;
        }
    }

    return NOERROR;
}

AutoPtr<IGregorian> CalendarSystem::GetGregorianCalendar()
{
    StaticInitialize();
    return GREGORIAN_INSTANCE;
}

ECode CalendarSystem::ForName(
    /* [in] */ const String& calendarName,
    /* [out] */ AutoPtr<ICalendarSystem>& system)
{
    StaticInitialize();

    if (String("gregorian").Equals(calendarName)) {
        system = ICalendarSystem::Probe(GetGregorianCalendar());
        return NOERROR;
    }

    AutoPtr<IInterface> v;
    IMap::Probe(sCalendars)->Get(CoreUtils::Box(calendarName), v);
    AutoPtr<ICalendarSystem> cal = std::move(v);
    if (nullptr != cal) {
        system = std::move(cal);
        return NOERROR;
    }

    sNames->Get(CoreUtils::Box(calendarName), v);
    AutoPtr<IMetaCoclass> calendarClass = std::move(v);
    if (nullptr == calendarClass) {
        system = nullptr;
        return NOERROR;
    }

    Boolean contains;
    if (calendarClass->ContainsInterface(String("como::util::calendar::ILocalGregorianCalendar"),
                                         contains),
        contains) {
        AutoPtr<ILocalGregorianCalendar> lgCalendar;
        LocalGregorianCalendar::GetLocalGregorianCalendar(calendarName, lgCalendar);
        cal = ICalendarSystem::Probe(lgCalendar);
    } else {
        ECode ec = calendarClass->CreateObject(IID_ICalendarSystem, (IInterface**)&cal);
        if (FAILED(ec)) {
            Logger::E("CalendarSystem", "internal error");
            return E_RUNTIME_EXCEPTION;
        }
    }
    if (nullptr == cal) {
        system = nullptr;
        return NOERROR;
    }

    AutoPtr<ICalendarSystem> cs;
    sCalendars->PutIfAbsent(CoreUtils::Box(calendarName), cal, (IInterface**)&cs);
    if (nullptr == cs) {
        system = std::move(cal);
    } else {
        system = std::move(cs);
    }
    return NOERROR;
}

ECode CalendarSystem::GetCalendarProperties(
    /* [out] */ AutoPtr<IProperties>& prop)
{
    StaticInitialize();

    AutoPtr<IProperties> calendarProps;
    CProperties::New(IID_IProperties, (IInterface**)&calendarProps);
    AutoPtr<IInputStream> is =
        ClassLoader::GetSystemResourceAsStream(String("calendars.properties"));
    if (nullptr == is) {
        // The properties of the calendars are read out of a resource that this
        // machine does not carry: it is an error that is answered, not a
        // stream that is closed.
        return E_RUNTIME_EXCEPTION;
    }
    ECode ec = calendarProps->Load(is);
    is->Close();
    if (FAILED(ec))
        return ec;
    prop = std::move(calendarProps);
    return NOERROR;
}

}  // namespace calendar
}  // namespace util
}  // namespace como
