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

#ifndef LIBCORE_ICU_CICU_H_
#define LIBCORE_ICU_CICU_H_

#include "libcore.icu.IICU.h"
#include "libcore.icu.ICUStatic.Class.h"
#include "_libcore_icu_CICU.h"
#include <comoobj.h>

namespace libcore {
namespace icu {

/**
 * The coclass face of libcore.icu.ICU, the counterpart of libcore.icu.ICU, see
 * libcore/luni libcore/icu/ICU.java.
 *
 * Every member of the Java class is static, so they are declared on the
 * interface COMO sets aside for that, ICUStatic::Class, and served here. What
 * this adds is the reach through metadata: nothing is put in front of the
 * calls, each method is the one the class behind this answers, given the shape
 * an interface needs. The error codes java keeps as constants stay on IICU.
 */
Coclass(CICU), public Object, public IICU, public ICUStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode GetAvailableCurrencyCodes(
        /* [out, callee] */ Array<String>** codes) override;

    ECode GetAvailableLocales(
        /* [out, callee] */ Array<como::util::ILocale*>** locales) override;

    ECode GetBestDateTimePattern(
        /* [in] */ const String& skeleton,
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ String& pattern) override;

    ECode GetBestDateTimePattern(
        /* [in] */ const String& skeleton,
        /* [in] */ const String& languageTag,
        /* [out] */ String& pattern) override;

    ECode GetCldrVersion(
        /* [out] */ String& ver) override;

    ECode GetCurrencyCode(
        /* [in] */ const String& countryCode,
        /* [out] */ String& code) override;

    ECode GetCurrencyDisplayName(
        /* [in] */ como::util::ILocale* locale,
        /* [in] */ const String& currencyCode,
        /* [out] */ String& name) override;

    ECode GetCurrencyDisplayName(
        /* [in] */ const String& languageTag,
        /* [in] */ const String& currencyCode,
        /* [out] */ String& name) override;

    ECode GetCurrencyFractionDigits(
        /* [in] */ const String& currencyCode,
        /* [out] */ Integer& digits) override;

    ECode GetCurrencyNumericCode(
        /* [in] */ const String& currencyCode,
        /* [out] */ Integer& code) override;

    ECode GetCurrencySymbol(
        /* [in] */ como::util::ILocale* locale,
        /* [in] */ const String& currencyCode,
        /* [out] */ String& symbol) override;

    ECode GetCurrencySymbol(
        /* [in] */ const String& languageTag,
        /* [in] */ const String& currencyCode,
        /* [out] */ String& symbol) override;

    ECode GetDefaultLocale(
        /* [out] */ String& name) override;

    ECode GetDisplayCountry(
        /* [in] */ como::util::ILocale* targetLocale,
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ String& name) override;

    ECode GetDisplayLanguage(
        /* [in] */ como::util::ILocale* targetLocale,
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ String& name) override;

    ECode GetDisplayScript(
        /* [in] */ como::util::ILocale* targetLocale,
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ String& name) override;

    ECode GetDisplayVariant(
        /* [in] */ como::util::ILocale* targetLocale,
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ String& name) override;

    ECode GetICUVersion(
        /* [out] */ String& ver) override;

    ECode GetISO3Country(
        /* [in] */ const String& languageTag,
        /* [out] */ String& code) override;

    ECode GetISO3Language(
        /* [in] */ const String& languageTag,
        /* [out] */ String& code) override;

    ECode GetISOCountries(
        /* [out, callee] */ Array<String>** countries) override;

    ECode GetISOLanguages(
        /* [out, callee] */ Array<String>** languages) override;

    ECode GetTZDataVersion(
        /* [out] */ String& ver) override;

    ECode GetUnicodeVersion(
        /* [out] */ String& ver) override;

    ECode InitLocaleData(
        /* [in] */ const String& languageTag,
        /* [in] */ libcore::icu::ILocaleData* localeData,
        /* [out] */ Boolean& initialized) override;

    ECode LocaleFromIcuLocaleId(
        /* [in] */ const String& localeId,
        /* [out] */ AutoPtr<como::util::ILocale>& locale) override;

    ECode LocalesFromStrings(
        /* [in] */ const Array<String>& localeNames,
        /* [out, callee] */ Array<como::util::ILocale*>** locales) override;

    ECode SetDefaultLocale(
        /* [in] */ const String& languageTag) override;

    ECode ToLowerCase(
        /* [in] */ const String& str,
        /* [in] */ como::util::ILocale* locale,
        /* [out] */ String& lower) override;

    ECode U_FAILURE(
        /* [in] */ Integer error,
        /* [out] */ Boolean& failure) override;
};

}  // namespace icu
}  // namespace libcore

#endif  // LIBCORE_ICU_CICU_H_
