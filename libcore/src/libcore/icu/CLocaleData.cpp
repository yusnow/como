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

#include "libcore/icu/CLocaleData.h"
#include "libcore.h"

namespace libcore {
namespace icu {

/* The macro takes an interface by plain name, so bring the one it needs - the
 * interface and its InterfaceID - into scope unqualified. */
using libcore::icu::LocaleDataStatic::Class;
using libcore::icu::LocaleDataStatic::IID_Class;

COMO_INTERFACE_IMPL_2(CLocaleData, LocaleData, ILocaleData, Class);

COMO_OBJECT_IMPL(CLocaleData);

ECode CLocaleData::Get(
    /* [in] */ como::util::ILocale* locale,
    /* [out] */ AutoPtr<ILocaleData>& data)
{
    /* Qualified by the class it is on: the coclass answers a Get of its own
     * for LocaleDataStatic::Class, which would otherwise be the one found. */
    AutoPtr<ILocaleData> got;
    FAIL_RETURN(LocaleData::Get(locale, &got));
    data = got;
    return NOERROR;
}

ECode CLocaleData::MapInvalidAndNullLocales(
    /* [in] */ como::util::ILocale* locale,
    /* [out] */ AutoPtr<como::util::ILocale>& mapped)
{
    AutoPtr<como::util::ILocale> got = LocaleData::MapInvalidAndNullLocales(locale);
    mapped = got;
    return NOERROR;
}

}  // namespace icu
}  // namespace libcore
