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
#include "como/core/CoreUtils.h"
#include "como/util/CHashSet.h"
#include "como/util/CLocale.h"
#include "como/util/Currency.h"
#include "como/util/concurrent/CConcurrentHashMap.h"
#include "como.util.IMap.h"
#include "libcore/icu/ICU.h"
#include "libcore/icu/LocaleData.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::CoreUtils;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::IID_ISerializable;
using como::util::CHashSet;
using como::util::CLocale;
using como::util::IID_ISet;
using como::util::IMap;
using como::util::concurrent::CConcurrentHashMap;
using como::util::concurrent::IID_IConcurrentMap;
using libcore::icu::ICU;
using libcore::icu::LocaleData;

namespace como {
namespace util {

AutoPtr<IHashSet> Currency::sAvailable;
SyncObject Currency::sLock;

static AutoPtr<IConcurrentMap> CreateConcurrentHashMap()
{
    AutoPtr<IConcurrentMap> map;
    CConcurrentHashMap::New(7, IID_IConcurrentMap, (IInterface**)&map);
    return map;
}

AutoPtr<IConcurrentMap> Currency::GetInstances()
{
    static AutoPtr<IConcurrentMap> sInstances = CreateConcurrentHashMap();
    return sInstances;
}

COMO_INTERFACE_IMPL_2(Currency, SyncObject, ICurrency, ISerializable);

namespace {

/*
 * A currency code is three upper case letters and nothing else - java refuses
 * anything that is not that shape before it even looks the code up.
 */
Boolean IsCurrencyCode(
    /* [in] */ const String& code)
{
    if (code.IsNull() || code.GetLength() != 3) {
        return false;
    }
    for (Integer i = 0;  i < 3;  i++) {
        Char c = code.GetChar(i);
        if (c < U'A' || c > U'Z') {
            return false;
        }
    }
    return ICU::IsKnownCurrency(code);
}

} // anonymous namespace

ECode Currency::Constructor(
    /* [in] */ const String& currencyCode)
{
    mCurrencyCode = currencyCode;
    return NOERROR;
}

AutoPtr<ICurrency> Currency::GetInstance(
    /* [in] */ const String& currencyCode)
{
    // java answers a currency only for a code that is one: three upper case
    // letters naming a currency of the ISO 4217 table, with "XXX" - the code
    // for "no currency" - among them. Anything else is answered with no
    // currency rather than with a currency named after the caller's mistake,
    // which is what the old code did (and ICU then answered nothing for it,
    // one call later).
    if (!IsCurrencyCode(currencyCode)) {
        return nullptr;
    }

    IMap* instances = IMap::Probe(GetInstances());

    AutoPtr<IInterface> v;
    instances->Get(CoreUtils::Box(currencyCode), v);
    AutoPtr<ICurrency> instance = std::move(v);
    if (nullptr != instance) {
        return instance;
    }
    AutoPtr<Currency> currency = new Currency();
    currency->Constructor(currencyCode);
    instances->PutIfAbsent(CoreUtils::Box(currencyCode), (ICurrency*)currency.Get(),
                           (IInterface**)&instance);
    return (nullptr != instance ? instance.Get() : (ICurrency*)currency.Get());
}

AutoPtr<ICurrency> Currency::GetInstance(
    /* [in] */ ILocale* locale)
{
    if (nullptr == locale) {
        return nullptr;
    }

    String variant;
    String country;
    locale->GetCountry(country);
    locale->GetVariant(variant);
    if (!variant.IsEmpty() &&
        (variant.Equals("EURO") || variant.Equals("HK") || variant.Equals("PREEURO"))) {
        country = country + String("_") + variant;
    }

    String currencyCode = ICU::GetCurrencyCode(country);
    if (currencyCode.IsNull()) {
        // A country with no currency of its own (Antarctica, for one) is
        // answered with no currency, which is what java answers for it as
        // well; a country whose code is not one at all is answered the same
        // way here rather than with IllegalArgumentException, because this
        // call has no way of saying which of the two it was. The ICU resource
        // data (icudt*.dat) may also be missing in an embedded environment, and
        // callers handle a null currency already - degrading here is the same
        // answer as above rather than a reason to abort.
        return nullptr;
    }
    if (currencyCode.Equals("XXX")) {
        return nullptr;
    }
    return GetInstance(currencyCode);
}

AutoPtr<ISet> Currency::GetAvailableCurrencies()
{
    {
        AutoLock lock(sLock);
        if (nullptr == sAvailable) {
            CHashSet::New(IID_IHashSet, (IInterface**)&sAvailable);
            Array<String> currencyCodes = ICU::GetAvailableCurrencyCodes();
            for (String currencyCode : currencyCodes) {
                AutoPtr<ICurrency> currency = GetInstance(currencyCode);
                sAvailable->Add(currency);
            }
        }
    }

    return (ISet*)CoreUtils::Clone(sAvailable, IID_ISet).Get();
}

ECode Currency::GetCurrencyCode(
    /* [out] */ String& currencyCode)
{
    currencyCode = mCurrencyCode;
    return NOERROR;
}

ECode Currency::GetSymbol(
    /* [out] */ String& symbol)
{
    return GetSymbol(CLocale::GetDefault(CLocale::Category::GetDISPLAY()), symbol);
}

ECode Currency::GetSymbol(
    /* [in] */ ILocale* locale,
    /* [out] */ String& symbol)
{
    if (nullptr == locale) {
        return E_NULL_POINTER_EXCEPTION;
    }

    String country;
    locale->GetCountry(country);
    if (country.IsEmpty()) {
        symbol = mCurrencyCode;
        return NOERROR;
    }

    // Check the locale first, in case the locale has the same currency.
    AutoPtr<ILocaleData> localeData;
    FAIL_RETURN(LocaleData::Get(locale, &localeData));
    if (nullptr == localeData) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    String intlCurrencySymbol;
    localeData->GetInternationalCurrencySymbol(&intlCurrencySymbol);
    if (intlCurrencySymbol.Equals(mCurrencyCode)) {
        return localeData->GetCurrencySymbol(&symbol);
    }

    // Try ICU, and fall back to the currency code if ICU has nothing.
    symbol = ICU::GetCurrencySymbol(locale, mCurrencyCode);
    if (!symbol.IsNull()) {
        return NOERROR;
    }

    symbol = mCurrencyCode;
    return NOERROR;
}

ECode Currency::GetDefaultFractionDigits(
    /* [out] */ Integer& digits)
{
    if (mCurrencyCode.Equals("XXX")) {
        digits = -1;
        return NOERROR;
    }
    digits = ICU::GetCurrencyFractionDigits(mCurrencyCode);
    return NOERROR;
}

ECode Currency::GetNumericCode(
    /* [out] */ Integer& numericCode)
{
    numericCode = ICU::GetCurrencyNumericCode(mCurrencyCode);
    return NOERROR;
}

ECode Currency::GetDisplayName(
    /* [out] */ String& displayName)
{
    return GetDisplayName(CLocale::GetDefault(CLocale::Category::GetDISPLAY()), displayName);
}

ECode Currency::GetDisplayName(
    /* [in] */ ILocale* locale,
    /* [out] */ String& displayName)
{
    // java answers NullPointerException for a locale that is not there, and
    // ICU would read it as "no locale at all" and answer the default one.
    if (nullptr == locale) {
        return E_NULL_POINTER_EXCEPTION;
    }
    displayName = ICU::GetCurrencyDisplayName(locale, mCurrencyCode);
    return NOERROR;
}

ECode Currency::ToString(
    /* [out] */ String& desc)
{
    desc = mCurrencyCode;
    return NOERROR;
}

}  // namespace util
}  // namespace como
