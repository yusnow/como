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

#include "libcore/icu/CTimeZoneNames.h"
#include "libcore/icu/TimeZoneNames.h"
#include "libcore.h"
#include <comolog.h>

using como::core::E_NULL_POINTER_EXCEPTION;
using como::util::ILocale;

namespace libcore {
namespace icu {

/* The macro takes an interface by plain name, so bring the one it needs - the
 * interface and its InterfaceID - into scope unqualified. */
using libcore::icu::TimeZoneNamesStatic::Class;
using libcore::icu::TimeZoneNamesStatic::IID_Class;

COMO_INTERFACE_IMPL_2(CTimeZoneNames, como::core::SyncObject, ITimeZoneNames, Class);

COMO_OBJECT_IMPL(CTimeZoneNames);

CTimeZoneNames::CTimeZoneNames()
{
}

ECode CTimeZoneNames::GetDisplayName(
    /* [in] */ const String& id,
    /* [in] */ Boolean daylight,
    /* [in] */ Integer style,
    /* [out] */ String& name)
{
    /* The names of one zone are read out of the whole table of them, which is
     * the same table GetZoneStrings answers - it is kept per place, so asking
     * for it here costs no more than asking for the one row would. */
    Array<Array<String>>* zoneStrings = nullptr;
    FAIL_RETURN(TimeZoneNames::GetZoneStrings(mLocale, &zoneStrings));
    if (nullptr == zoneStrings) {
        name = nullptr;
        return NOERROR;
    }

    ECode ec = TimeZoneNames::GetDisplayName(*zoneStrings, id, daylight, style, &name);
    delete zoneStrings;
    return ec;
}

ECode CTimeZoneNames::GetZoneStrings(
    /* [out, callee] */ Array<Array<String>>** zoneStrings)
{
    return TimeZoneNames::GetZoneStrings(mLocale, zoneStrings);
}

ECode CTimeZoneNames::ForLocale(
    /* [in] */ ILocale* locale,
    /* [out] */ AutoPtr<ITimeZoneNames>& names)
{
    if (nullptr == locale) {
        Logger::E("TimeZoneNames", "locale == null");
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<CTimeZoneNames> made = new CTimeZoneNames();
    made->mLocale = locale;
    names = made;
    return NOERROR;
}

ECode CTimeZoneNames::ForDefault(
    /* [out] */ AutoPtr<ITimeZoneNames>& names)
{
    AutoPtr<CTimeZoneNames> made = new CTimeZoneNames();
    names = made;
    return NOERROR;
}

}  // namespace icu
}  // namespace libcore
