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

#include "como/core/CoreUtils.h"
#include "como/util/Currency.h"
#include "como.util.CLocale.h"
#include "como.util.ICurrency.h"
#include "como.util.ILocale.h"
#include "como.util.ISet.h"
#include "como.util.IIterator.h"
#include <comosp.h>
#include <gtest/gtest.h>

#include <string>

using namespace como;
using como::core::CoreUtils;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;
using como::IObject;
using como::util::CLocale;
using como::util::Currency;
using como::util::ICurrency;
using como::util::IID_ILocale;
using como::util::IIterator;
using como::util::ILocale;
using como::util::ISet;

static AutoPtr<ICurrency> CurrencyNamed(const char* code)
{
    return Currency::GetInstance(String(code));
}

static AutoPtr<ILocale> LocaleOf(const char* language, const char* country)
{
    AutoPtr<ILocale> locale;
    if (FAILED(CLocale::New(String(language), String(country), IID_ILocale,
                            (IInterface**)&locale))) {
        return nullptr;
    }
    return locale;
}

/*
 * What follows is taken from the Android libcore suite:
 *
 *   harmony-tests/src/test/java/org/apache/harmony/tests/java/util/
 *   CurrencyTest.java
 *
 * (Apache Harmony, Apache License 2.0.) The Java test method each case was
 * migrated from stands above it, and the answers are those of the desktop
 * JDK 17 where they are not a matter of CLDR data (see the note on symbols).
 */

// test_getInstanceLjava_lang_String, test_getInstanceLjava_util_Locale: the
// currency of a code, its numbers, and the same currency from the locales that
// use it.
TEST(CurrencyTest, TheCurrencyOfACode)
{
    AutoPtr<ICurrency> usd = CurrencyNamed("USD");
    ASSERT_TRUE(usd != nullptr);

    String code;
    ASSERT_EQ(NOERROR, usd->GetCurrencyCode(code));
    EXPECT_STREQ("USD", code.string());

    String description;
    ASSERT_EQ(NOERROR, IObject::Probe(usd)->ToString(description));
    EXPECT_STREQ("USD", description.string());

    Integer digits = -1;
    ASSERT_EQ(NOERROR, usd->GetDefaultFractionDigits(digits));
    EXPECT_EQ(2, digits);

    Integer numeric = -1;
    ASSERT_EQ(NOERROR, usd->GetNumericCode(numeric));
    EXPECT_EQ(840, numeric);

    // A currency with no minor unit, and the one that stands for "none".
    AutoPtr<ICurrency> jpy = CurrencyNamed("JPY");
    ASSERT_TRUE(jpy != nullptr);
    ASSERT_EQ(NOERROR, jpy->GetDefaultFractionDigits(digits));
    EXPECT_EQ(0, digits);

    AutoPtr<ICurrency> xxx = CurrencyNamed("XXX");
    ASSERT_TRUE(xxx != nullptr);
    ASSERT_EQ(NOERROR, xxx->GetDefaultFractionDigits(digits));
    EXPECT_EQ(-1, digits);

    // The same currency is the same object, which is what java promises and
    // what lets a caller compare what it is handed by the two calls.
    EXPECT_EQ(usd.Get(), CurrencyNamed("USD").Get());
    AutoPtr<ICurrency> fromUs = Currency::GetInstance(LocaleOf("en", "US"));
    ASSERT_TRUE(fromUs != nullptr);
    EXPECT_EQ(usd.Get(), fromUs.Get());

    // The language and the variant of a locale are not the currency: only the
    // country is.
    AutoPtr<ICurrency> cad = CurrencyNamed("CAD");
    ASSERT_TRUE(cad != nullptr);
    static const char* CANADA_LANGUAGES[] = { "", "en", "fr", "bogus" };
    for (const char* language : CANADA_LANGUAGES) {
        AutoPtr<ICurrency> fromCanada = Currency::GetInstance(LocaleOf(language, "CA"));
        ASSERT_TRUE(fromCanada != nullptr) << language;
        EXPECT_EQ(cad.Get(), fromCanada.Get()) << language;
    }
    AutoPtr<ICurrency> eur = CurrencyNamed("EUR");
    ASSERT_TRUE(eur != nullptr);
    AutoPtr<ICurrency> fromGermany = Currency::GetInstance(LocaleOf("de", "DE"));
    ASSERT_TRUE(fromGermany != nullptr);
    EXPECT_EQ(eur.Get(), fromGermany.Get());
    AutoPtr<ICurrency> fromFrance = Currency::GetInstance(LocaleOf("fr", "FR"));
    ASSERT_TRUE(fromFrance != nullptr);
    EXPECT_EQ(eur.Get(), fromFrance.Get());

    // A country with no currency of its own: java answers null for it.
    EXPECT_TRUE(Currency::GetInstance(LocaleOf("", "AQ")) == nullptr);

    // Nothing is not a locale, and the answer is no currency rather than a
    // read of nothing (java raises NullPointerException here, which this call
    // cannot: it has no way of answering an error).
    EXPECT_TRUE(Currency::GetInstance((ILocale*)nullptr) == nullptr);
}

// test_getInstance_illegal_currency_code: java refuses a code that is not one
// with IllegalArgumentException - three upper case letters naming a currency of
// the ISO 4217 table, "XXX" - the code for "no currency" - among them. This
// call has no way of answering an error, so what it answers for those is no
// currency.
TEST(CurrencyTest, ACodeThatIsNotOneIsNoCurrency)
{
    static const char* NOT_CURRENCIES[] = {
        "", "bogus", "usd", "UsD", "US", "USDX", "U5D", "AAA", "XYZ", "  ", "\u4e2d",
    };
    for (const char* code : NOT_CURRENCIES) {
        SCOPED_TRACE(code);
        EXPECT_TRUE(CurrencyNamed(code) == nullptr) << code;
    }
    // And nothing is not a code either.
    EXPECT_TRUE(Currency::GetInstance(String()) == nullptr);
}

// test_getSymbol, test_getSymbolLjava_util_Locale, test_getSymbol_38622: the
// symbol of a currency in a locale. What a locale answers is CLDR data, so
// each row allows the few forms java and Android are known to answer between
// them (the same shapes the harmony test allows).
TEST(CurrencyTest, TheSymbolOfACurrencyInALocale)
{
    struct SymbolRow {
        const char* mCurrency;
        const char* mLanguage;
        const char* mCountry;
        const char* mAllowed[4];
    };
    static const SymbolRow ROWS[] = {
        // The currency the locale itself uses answers its symbol.
        { "USD", "en", "US", { "$", (const char*)nullptr } },
        { "EUR", "de", "DE", { "\xe2\x82\xac", "EUR", (const char*)nullptr } },
        { "JPY", "ja", "JP", { "\xc2\xa5", "\xef\xbf\xa5", "JPY", (const char*)nullptr } },
        // A currency the locale does not use answers one of the forms of the
        // symbol, or the code itself when there is no symbol to answer.
        { "USD", "de", "DE", { "$", "US$", "USD", (const char*)nullptr } },
        { "CHF", "de", "DE", { "CHF", "SFr.", "Fr.", (const char*)nullptr } },
        // A locale with no country answers the code.
        { "USD", "en", "", { "USD", "$", (const char*)nullptr } },
    };

    for (const SymbolRow& row : ROWS) {
        AutoPtr<ICurrency> currency = CurrencyNamed(row.mCurrency);
        ASSERT_TRUE(currency != nullptr) << row.mCurrency;
        AutoPtr<ILocale> locale = LocaleOf(row.mLanguage, row.mCountry);
        ASSERT_TRUE(locale != nullptr);
        SCOPED_TRACE(std::string(row.mCurrency) + " in " + row.mLanguage + "_" + row.mCountry);

        String symbol;
        ASSERT_EQ(NOERROR, currency->GetSymbol(locale, symbol));
        std::string got(symbol.string() == nullptr ? "" : symbol.string());
        Boolean allowed = false;
        for (const char* candidate : row.mAllowed) {
            if (nullptr != candidate && got == candidate) {
                allowed = true;
                break;
            }
        }
        EXPECT_TRUE(allowed) << "answered \"" << got << "\"";
    }

    // A locale that is not there is refused rather than read through.
    AutoPtr<ICurrency> usd = CurrencyNamed("USD");
    ASSERT_TRUE(usd != nullptr);
    String symbol;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, usd->GetSymbol((ILocale*)nullptr, symbol));
}

// test_getDisplayName_locale_us, test_getDisplayName_locale_de,
// test_getDisplayName_null: the name of a currency in a locale is CLDR text;
// what is asked here is that each locale is answered its own text and that a
// locale that is not there is refused.
TEST(CurrencyTest, TheNameOfACurrencyInALocale)
{
    AutoPtr<ICurrency> usd = CurrencyNamed("USD");
    ASSERT_TRUE(usd != nullptr);

    String inUs;
    ASSERT_EQ(NOERROR, usd->GetDisplayName(LocaleOf("en", "US"), inUs));
    EXPECT_NE(std::string::npos, std::string(inUs.string()).find("US")) << inUs.string();
    EXPECT_NE(std::string::npos, std::string(inUs.string()).find("Dollar")) << inUs.string();

    String inGermany;
    ASSERT_EQ(NOERROR, usd->GetDisplayName(LocaleOf("de", "DE"), inGermany));
    EXPECT_NE(std::string::npos, std::string(inGermany.string()).find("Dollar"))
            << inGermany.string();
    // The two locales answer different text.
    EXPECT_NE(std::string(inUs.string()), std::string(inGermany.string()));

    // Nothing is not a locale.
    String name;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, usd->GetDisplayName((ILocale*)nullptr, name));
}

// testGetAvailableCurrencies: every currency the process knows can be asked
// for by the code it answers, and the dollar is one of them.
TEST(CurrencyTest, TheCurrenciesThatAreThereCanAllBeAskedFor)
{
    AutoPtr<ISet> available = Currency::GetAvailableCurrencies();
    ASSERT_TRUE(available != nullptr);
    Integer size = 0;
    ASSERT_EQ(NOERROR, available->GetSize(size));
    EXPECT_GT(size, 100);

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, available->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    Integer asked = 0;
    Boolean sawDollar = false;
    Boolean hasNext = false;
    while (it->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> element;
        ASSERT_EQ(NOERROR, it->Next(element));
        ICurrency* currency = ICurrency::Probe(element);
        ASSERT_TRUE(currency != nullptr);
        String code;
        ASSERT_EQ(NOERROR, currency->GetCurrencyCode(code));
        SCOPED_TRACE(code.string());
        AutoPtr<ICurrency> byCode = CurrencyNamed(code.string());
        ASSERT_TRUE(byCode != nullptr) << code.string();
        EXPECT_EQ(currency, byCode.Get());
        if (code.Equals("USD")) {
            sawDollar = true;
        }
        asked++;
    }
    EXPECT_TRUE(sawDollar);
    EXPECT_LE(asked, size);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * The currencies whose minor unit is not one hundredth: java answers three
 * digits for the dinar of Kuwait and Bahrain, and this tree does too. The
 * table of what a code is worth is CLDR data, which is why the four-digit
 * Chilean unit (CLF, four digits in java 17) is not asked here: the ICU data
 * this tree carries (60) predates it. That is a difference in the data, not
 * in what is done with it.
 */
TEST(CurrencyTest, TheCurrenciesWithThreeDecimals)
{
    struct Row {
        const char* code;
        Integer digits;
    };
    static const Row ROWS[] = {
        { "KWD", 3 },
        { "BHD", 3 },
        { "EUR", 2 },
    };
    for (Integer i = 0;  i < 3;  i++) {
        SCOPED_TRACE(ROWS[i].code);
        AutoPtr<ICurrency> currency = CurrencyNamed(ROWS[i].code);
        ASSERT_TRUE(currency != nullptr);
        Integer digits = -1;
        ASSERT_EQ(NOERROR, currency->GetDefaultFractionDigits(digits));
        EXPECT_EQ(ROWS[i].digits, digits);
    }
}
