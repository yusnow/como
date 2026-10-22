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

#ifndef LIBCORE_ICU_CLOCALEDATA_H_
#define LIBCORE_ICU_CLOCALEDATA_H_

#include "libcore.icu.ILocaleData.h"
#include "libcore.icu.LocaleDataStatic.Class.h"
#include "libcore/icu/LocaleData.h"
#include "_libcore_icu_CLocaleData.h"

namespace libcore {
namespace icu {

/**
 * The coclass face of libcore.icu.LocaleData, the counterpart of
 * libcore.icu.LocaleData, see libcore/luni libcore/icu/LocaleData.java.
 *
 * Nothing is put in front of the getters: they are the ones LocaleData already
 * answers, taken over as they stand, so that what a place writes its days and
 * its sums with is read from one place. What the coclass adds is the reach
 * through metadata - the two statics of the class, declared on
 * LocaleDataStatic::Class, and an object the two interfaces can be reached on.
 *
 * In java one of these is not made by a caller either: LocaleData.get answers
 * the data of a place and keeps what it has already read, so an object comes
 * from there rather than from being built. An object made through this coclass
 * directly is therefore the one that has not been given a place yet: it holds
 * nothing, and its getters answer what it holds.
 */
Coclass(CLocaleData)
    , public LocaleData
    , public LocaleDataStatic::Class
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Get(
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ AutoPtr<ILocaleData>& data) override;

    ECode MapInvalidAndNullLocales(
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ AutoPtr<como::util::ILocale>& mapped) override;
};

}  // namespace icu
}  // namespace libcore

#endif  // LIBCORE_ICU_CLOCALEDATA_H_
