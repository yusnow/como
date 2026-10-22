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

#ifndef LIBCORE_ICU_CTIMEZONENAMES_H_
#define LIBCORE_ICU_CTIMEZONENAMES_H_

#include "como/core/SyncObject.h"
#include "como.util.ILocale.h"
#include "libcore.icu.ITimeZoneNames.h"
#include "libcore.icu.TimeZoneNamesStatic.Class.h"
#include "_libcore_icu_CTimeZoneNames.h"

namespace libcore {
namespace icu {

/**
 * The coclass face of libcore.icu.TimeZoneNames, the counterpart of
 * libcore.icu.TimeZoneNames, see libcore/luni libcore/icu/TimeZoneNames.java.
 *
 * What java hands out is an object rather than a set of static calls: one
 * object for the place whose manner of naming the zones is wanted. The making
 * is what is static on the class - ForLocale for a place stated, ForDefault for
 * the place the program runs in - and it is declared on
 * TimeZoneNamesStatic::Class. What an object answers is the names themselves,
 * the members of ITimeZoneNames.
 *
 * An object made through this coclass directly answers for the place the
 * program runs in, which is the place ForDefault asks for.
 */
Coclass(CTimeZoneNames)
    , public como::core::SyncObject
    , public ITimeZoneNames
    , public TimeZoneNamesStatic::Class
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    CTimeZoneNames();

    ECode GetDisplayName(
        /* [in] */ const String& id,
        /* [in] */ Boolean daylight,
        /* [in] */ Integer style,
        /* [out] */ String& name) override;

    ECode GetZoneStrings(
        /* [out, callee] */ Array<Array<String>>** zoneStrings) override;

    ECode ForLocale(
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ AutoPtr<ITimeZoneNames>& names) override;

    ECode ForDefault(
        /* [out] */ AutoPtr<ITimeZoneNames>& names) override;

private:
    /* The place whose manner of naming the zones is answered; nothing stands
     * for the place the program runs in. */
    AutoPtr<como::util::ILocale> mLocale;
};

}  // namespace icu
}  // namespace libcore

#endif  // LIBCORE_ICU_CTIMEZONENAMES_H_
