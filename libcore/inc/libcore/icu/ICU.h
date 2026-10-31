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

#ifndef LIBCORE_ICU_ICU_H_
#define LIBCORE_ICU_ICU_H_

#include "como.util.ILocale.h"
#include "libcore/icu/LocaleData.h"
#include "libcore/util/BasicLruCache.h"

using como::util::ILocale;
using libcore::icu::LocaleData;
using libcore::util::BasicLruCache;

namespace libcore {
namespace icu {

class ICU {
public:
    static Array<String> GetISOLanguages();

    static Array<String> GetISOCountries();

    static AutoPtr<ILocale> LocaleFromIcuLocaleId(
        /* [in] */ const String& localeId);

    static Array<ILocale*> LocalesFromStrings(
        /* [in] */ const Array<String>& localeNames);

    static Array<ILocale*> GetAvailableLocales();

    static String GetBestDateTimePattern(
        /* [in] */ const String& skeleton,
        /* [in] */ ILocale* locale);

    static String GetBestDateTimePattern(
        /* [in] */ const String& skeleton,
        /* [in] */ const String& languageTag);

    inline static Boolean U_FAILURE(
        /* [in] */ Integer error);

    static Array<String> GetAvailableCurrencyCodes();

    static String GetCurrencyCode(
        /* [in] */ const String& countryCode);

    static String GetCurrencyDisplayName(
        /* [in] */ ILocale* locale,
        /* [in] */ const String& currencyCode);

    static String GetCurrencyDisplayName(
        /* [in] */ const String& languageTag,
        /* [in] */ const String& currencyCode);

    static Integer GetCurrencyFractionDigits(
        /* [in] */ const String& currencyCode);

    /**
     * Whether the code names a currency of the ISO 4217 table. "XXX", the code
     * for "no currency", is one of them for java even though ICU's table does
     * not list it, and is answered as one here.
     */
    static Boolean IsKnownCurrency(
        /* [in] */ const String& currencyCode);

    static Integer GetCurrencyNumericCode(
        /* [in] */ const String& currencyCode);

    static String GetCurrencySymbol(
        /* [in] */ ILocale* locale,
        /* [in] */ const String& currencyCode);

    static String GetCurrencySymbol(
        /* [in] */ const String& languageTag,
        /* [in] */ const String& currencyCode);

    static String GetDisplayCountry(
        /* [in] */ ILocale* targetLocale,
        /* [in] */ ILocale* locale);

    static String GetDisplayLanguage(
        /* [in] */ ILocale* targetLocale,
        /* [in] */ ILocale* locale);

    static String GetDisplayVariant(
        /* [in] */ ILocale* targetLocale,
        /* [in] */ ILocale* locale);

    static String GetDisplayScript(
        /* [in] */ ILocale* targetLocale,
        /* [in] */ ILocale* locale);

    static String GetISO3Country(
        /* [in] */ const String& languageTag);

    static String GetISO3Language(
        /* [in] */ const String& languageTag);

    static Boolean InitLocaleData(
        /* [in] */ const String& languageTag,
        /* [in] */ LocaleData* result);

    static ECode SetDefaultLocale(
        /* [in] */ const String& languageTag);

    /**
     * The versions of what the services are founded on, each written the way
     * the services write a version, such as 62.1 or 34.0 for the data.
     */
    static String GetCldrVersion();

    static String GetICUVersion();

    static String GetUnicodeVersion();

    static String GetTZDataVersion();

    /**
     * The place the program is running in, in the form the services use for
     * places - a name such as en_US rather than a language tag such as en-US.
     */
    static String GetDefaultLocale();

    /**
     * The given text with every letter made a small letter, the letters being
     * those of the given place; the place the program runs in when none is
     * given.
     */
    static String ToLowerCase(
        /* [in] */ const String& str,
        /* [in] */ ILocale* locale);

private:
    ICU();

    static void ParseLangScriptRegionAndVariants(
        /* [in] */ const String& string,
        /* [out] */ Array<String>& outputArray);

    static AutoPtr<BasicLruCache> GetCACHED_PATTERNS();

public:
    // Just the subset of error codes needed by CharsetDecoderICU/CharsetEncoderICU.
    static constexpr Integer U_ZERO_ERROR_ = 0;
    static constexpr Integer U_INVALID_CHAR_FOUND_ = 10;
    static constexpr Integer U_TRUNCATED_CHAR_FOUND_ = 11;
    static constexpr Integer U_ILLEGAL_CHAR_FOUND_ = 12;
    static constexpr Integer U_BUFFER_OVERFLOW_ERROR_ = 15;

private:
    static Array<ILocale*> sAvailableLocalesCache;
    static Array<String> sIsoCountries;
    static Array<String> sIsoLanguages;

    static constexpr Integer IDX_LANGUAGE = 0;
    static constexpr Integer IDX_SCRIPT = 1;
    static constexpr Integer IDX_REGION = 2;
    static constexpr Integer IDX_VARIANT = 3;
};

Boolean ICU::U_FAILURE(
    /* [in] */ Integer error) {
    return error > U_ZERO_ERROR_;
}

}  // namespace icu
}  // namespace libcore

#endif  // LIBCORE_ICU_ICU_H_
