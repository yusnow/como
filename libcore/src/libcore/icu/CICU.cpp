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

#include "libcore/icu/CICU.h"
#include "libcore/icu/ICU.h"
#include "libcore.h"

namespace libcore {
namespace icu {

/* The macro takes an interface by plain name, so bring the one it needs - the
 * interface and its InterfaceID - into scope unqualified. */
using libcore::icu::ICUStatic::Class;
using libcore::icu::ICUStatic::IID_Class;

COMO_INTERFACE_IMPL_2(CICU, Object, IICU, Class);

COMO_OBJECT_IMPL(CICU);

ECode CICU::GetAvailableCurrencyCodes(
    /* [out, callee] */ Array<String>** codes)
{
    *codes = new Array<String>(ICU::GetAvailableCurrencyCodes());
    return NOERROR;
}

ECode CICU::GetAvailableLocales(
    /* [out, callee] */ Array<como::util::ILocale*>** locales)
{
    *locales = new Array<como::util::ILocale*>(ICU::GetAvailableLocales());
    return NOERROR;
}

ECode CICU::GetBestDateTimePattern(
    /* [in] */ const String& skeleton,
    /* [in] */ como::util::ILocale* locale,
    /* [out] */ String& pattern)
{
    pattern = ICU::GetBestDateTimePattern(skeleton, locale);
    return NOERROR;
}

ECode CICU::GetBestDateTimePattern(
    /* [in] */ const String& skeleton,
    /* [in] */ const String& languageTag,
    /* [out] */ String& pattern)
{
    pattern = ICU::GetBestDateTimePattern(skeleton, languageTag);
    return NOERROR;
}

ECode CICU::GetCldrVersion(
    /* [out] */ String& ver)
{
    ver = ICU::GetCldrVersion();
    return NOERROR;
}

ECode CICU::GetCurrencyCode(
    /* [in] */ const String& countryCode,
    /* [out] */ String& code)
{
    code = ICU::GetCurrencyCode(countryCode);
    return NOERROR;
}

ECode CICU::GetCurrencyDisplayName(
    /* [in] */ como::util::ILocale* locale,
    /* [in] */ const String& currencyCode,
    /* [out] */ String& name)
{
    name = ICU::GetCurrencyDisplayName(locale, currencyCode);
    return NOERROR;
}

ECode CICU::GetCurrencyDisplayName(
    /* [in] */ const String& languageTag,
    /* [in] */ const String& currencyCode,
    /* [out] */ String& name)
{
    name = ICU::GetCurrencyDisplayName(languageTag, currencyCode);
    return NOERROR;
}

ECode CICU::GetCurrencyFractionDigits(
    /* [in] */ const String& currencyCode,
    /* [out] */ Integer& digits)
{
    digits = ICU::GetCurrencyFractionDigits(currencyCode);
    return NOERROR;
}

ECode CICU::GetCurrencyNumericCode(
    /* [in] */ const String& currencyCode,
    /* [out] */ Integer& code)
{
    code = ICU::GetCurrencyNumericCode(currencyCode);
    return NOERROR;
}

ECode CICU::GetCurrencySymbol(
    /* [in] */ como::util::ILocale* locale,
    /* [in] */ const String& currencyCode,
    /* [out] */ String& symbol)
{
    symbol = ICU::GetCurrencySymbol(locale, currencyCode);
    return NOERROR;
}

ECode CICU::GetCurrencySymbol(
    /* [in] */ const String& languageTag,
    /* [in] */ const String& currencyCode,
    /* [out] */ String& symbol)
{
    symbol = ICU::GetCurrencySymbol(languageTag, currencyCode);
    return NOERROR;
}

ECode CICU::GetDefaultLocale(
    /* [out] */ String& name)
{
    name = ICU::GetDefaultLocale();
    return NOERROR;
}

ECode CICU::GetDisplayCountry(
    /* [in] */ como::util::ILocale* targetLocale,
    /* [in] */ como::util::ILocale* locale,
    /* [out] */ String& name)
{
    name = ICU::GetDisplayCountry(targetLocale, locale);
    return NOERROR;
}

ECode CICU::GetDisplayLanguage(
    /* [in] */ como::util::ILocale* targetLocale,
    /* [in] */ como::util::ILocale* locale,
    /* [out] */ String& name)
{
    name = ICU::GetDisplayLanguage(targetLocale, locale);
    return NOERROR;
}

ECode CICU::GetDisplayScript(
    /* [in] */ como::util::ILocale* targetLocale,
    /* [in] */ como::util::ILocale* locale,
    /* [out] */ String& name)
{
    name = ICU::GetDisplayScript(targetLocale, locale);
    return NOERROR;
}

ECode CICU::GetDisplayVariant(
    /* [in] */ como::util::ILocale* targetLocale,
    /* [in] */ como::util::ILocale* locale,
    /* [out] */ String& name)
{
    name = ICU::GetDisplayVariant(targetLocale, locale);
    return NOERROR;
}

ECode CICU::GetICUVersion(
    /* [out] */ String& ver)
{
    ver = ICU::GetICUVersion();
    return NOERROR;
}

ECode CICU::GetISO3Country(
    /* [in] */ const String& languageTag,
    /* [out] */ String& code)
{
    code = ICU::GetISO3Country(languageTag);
    return NOERROR;
}

ECode CICU::GetISO3Language(
    /* [in] */ const String& languageTag,
    /* [out] */ String& code)
{
    code = ICU::GetISO3Language(languageTag);
    return NOERROR;
}

ECode CICU::GetISOCountries(
    /* [out, callee] */ Array<String>** countries)
{
    *countries = new Array<String>(ICU::GetISOCountries());
    return NOERROR;
}

ECode CICU::GetISOLanguages(
    /* [out, callee] */ Array<String>** languages)
{
    *languages = new Array<String>(ICU::GetISOLanguages());
    return NOERROR;
}

ECode CICU::GetTZDataVersion(
    /* [out] */ String& ver)
{
    ver = ICU::GetTZDataVersion();
    return NOERROR;
}

ECode CICU::GetUnicodeVersion(
    /* [out] */ String& ver)
{
    ver = ICU::GetUnicodeVersion();
    return NOERROR;
}

ECode CICU::InitLocaleData(
    /* [in] */ const String& languageTag,
    /* [in] */ libcore::icu::ILocaleData* localeData,
    /* [out] */ Boolean& initialized)
{
    initialized = ICU::InitLocaleData(languageTag,
                    static_cast<LocaleData*>(localeData));
    return NOERROR;
}

ECode CICU::LocaleFromIcuLocaleId(
    /* [in] */ const String& localeId,
    /* [out] */ AutoPtr<como::util::ILocale>& locale)
{
    AutoPtr<como::util::ILocale> got = ICU::LocaleFromIcuLocaleId(localeId);
    locale = got;
    return NOERROR;
}

ECode CICU::LocalesFromStrings(
    /* [in] */ const Array<String>& localeNames,
    /* [out, callee] */ Array<como::util::ILocale*>** locales)
{
    *locales = new Array<como::util::ILocale*>(ICU::LocalesFromStrings(localeNames));
    return NOERROR;
}

ECode CICU::SetDefaultLocale(
    /* [in] */ const String& languageTag)
{
    return ICU::SetDefaultLocale(languageTag);
}

ECode CICU::ToLowerCase(
    /* [in] */ const String& str,
    /* [in] */ como::util::ILocale* locale,
    /* [out] */ String& lower)
{
    lower = ICU::ToLowerCase(str, locale);
    return NOERROR;
}

ECode CICU::U_FAILURE(
    /* [in] */ Integer error,
    /* [out] */ Boolean& failure)
{
    failure = ICU::U_FAILURE(error);
    return NOERROR;
}

}  // namespace icu
}  // namespace libcore
