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

// CDecimalFormatSymbols holds the marks a number is written with in one
// place - the point, the mark that groups the digits, the sign, the signs of
// the hundredth and the thousandth, the money of the place and the texts for
// the numbers that are not numbers. A working out of numbers asks for these
// rather than writing them into its pattern.
#include "como.core.ICloneable.h"
#include "como.text.CDecimalFormatSymbols.h"
#include "como.text.IDecimalFormatSymbols.h"
#include "como.util.ICurrency.h"
#include "como.util.CLocale.h"
#include "como.util.ILocale.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::ICloneable;
using como::core::IID_ICloneable;
using como::text::CDecimalFormatSymbols;
using como::text::IDecimalFormatSymbols;
using como::text::IID_IDecimalFormatSymbols;
using como::util::CLocale;
using como::util::IID_ILocale;
using como::util::ICurrency;
using como::util::ILocale;

static AutoPtr<ILocale> NewLocale(
    /* [in] */ const String& language,
    /* [in] */ const String& country)
{
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, CLocale::New(
            language, country, IID_ILocale, (IInterface**)&locale));
    return locale;
}

static AutoPtr<IDecimalFormatSymbols> NewSymbols(
    /* [in] */ ILocale* locale)
{
    AutoPtr<IDecimalFormatSymbols> symbols;
    EXPECT_EQ(NOERROR, CDecimalFormatSymbols::New(
            locale, IID_IDecimalFormatSymbols, (IInterface**)&symbols));
    return symbols;
}

TEST(DecimalFormatSymbolsTest, SymbolsOfThePlaceAreAnswered)
{
    AutoPtr<ILocale> locale = NewLocale(String("en"), String("US"));
    ASSERT_TRUE(locale != nullptr);

    AutoPtr<IDecimalFormatSymbols> symbols = NewSymbols(locale);
    ASSERT_TRUE(symbols != nullptr);

    Char decimalSeparator = 0;
    ASSERT_EQ(NOERROR, symbols->GetDecimalSeparator(decimalSeparator));
    EXPECT_EQ(U'.', decimalSeparator);

    Char groupingSeparator = 0;
    ASSERT_EQ(NOERROR, symbols->GetGroupingSeparator(groupingSeparator));
    EXPECT_EQ(U',', groupingSeparator);

    Char zeroDigit = 0;
    ASSERT_EQ(NOERROR, symbols->GetZeroDigit(zeroDigit));
    EXPECT_EQ(U'0', zeroDigit);

    Char minusSign = 0;
    ASSERT_EQ(NOERROR, symbols->GetMinusSign(minusSign));
    EXPECT_EQ(U'-', minusSign);

    Char percent = 0;
    ASSERT_EQ(NOERROR, symbols->GetPercent(percent));
    EXPECT_EQ(U'%', percent);

    String currencySymbol;
    ASSERT_EQ(NOERROR, symbols->GetCurrencySymbol(currencySymbol));
    EXPECT_STREQ("$", currencySymbol.string());

    String intlCurrencySymbol;
    ASSERT_EQ(NOERROR, symbols->GetInternationalCurrencySymbol(intlCurrencySymbol));
    EXPECT_STREQ("USD", intlCurrencySymbol.string());

    // The two numbers that are not numbers each have a text of their own
    String naN, infinity;
    ASSERT_EQ(NOERROR, symbols->GetNaN(naN));
    ASSERT_EQ(NOERROR, symbols->GetInfinity(infinity));
    EXPECT_FALSE(naN.IsEmpty());
    EXPECT_FALSE(infinity.IsEmpty());
}

TEST(DecimalFormatSymbolsTest, MarksCanBeStatedAndReadBack)
{
    AutoPtr<IDecimalFormatSymbols> symbols = NewSymbols(nullptr);
    ASSERT_TRUE(symbols != nullptr);

    Char value = 0;
    ASSERT_EQ(NOERROR, symbols->SetZeroDigit(U'\xFF10'));
    ASSERT_EQ(NOERROR, symbols->GetZeroDigit(value));
    EXPECT_EQ(U'\xFF10', value);

    ASSERT_EQ(NOERROR, symbols->SetDigit(U'#'));
    ASSERT_EQ(NOERROR, symbols->GetDigit(value));
    EXPECT_EQ(U'#', value);

    ASSERT_EQ(NOERROR, symbols->SetDecimalSeparator(U','));
    ASSERT_EQ(NOERROR, symbols->GetDecimalSeparator(value));
    EXPECT_EQ(U',', value);

    ASSERT_EQ(NOERROR, symbols->SetGroupingSeparator(U'.'));
    ASSERT_EQ(NOERROR, symbols->GetGroupingSeparator(value));
    EXPECT_EQ(U'.', value);

    ASSERT_EQ(NOERROR, symbols->SetMinusSign(U'~'));
    ASSERT_EQ(NOERROR, symbols->GetMinusSign(value));
    EXPECT_EQ(U'~', value);

    ASSERT_EQ(NOERROR, symbols->SetPercent(U'!'));
    ASSERT_EQ(NOERROR, symbols->GetPercent(value));
    EXPECT_EQ(U'!', value);

    ASSERT_EQ(NOERROR, symbols->SetPerMill(U'\x2031'));
    ASSERT_EQ(NOERROR, symbols->GetPerMill(value));
    EXPECT_EQ(U'\x2031', value);

    ASSERT_EQ(NOERROR, symbols->SetPatternSeparator(U':'));
    ASSERT_EQ(NOERROR, symbols->GetPatternSeparator(value));
    EXPECT_EQ(U':', value);

    ASSERT_EQ(NOERROR, symbols->SetMonetaryDecimalSeparator(U';'));
    ASSERT_EQ(NOERROR, symbols->GetMonetaryDecimalSeparator(value));
    EXPECT_EQ(U';', value);
}

TEST(DecimalFormatSymbolsTest, TextsCanBeStatedAndReadBack)
{
    AutoPtr<IDecimalFormatSymbols> symbols = NewSymbols(nullptr);
    ASSERT_TRUE(symbols != nullptr);

    String text;
    ASSERT_EQ(NOERROR, symbols->SetCurrencySymbol(String("\xE2\x82\xAC")));
    ASSERT_EQ(NOERROR, symbols->GetCurrencySymbol(text));
    EXPECT_STREQ("\xE2\x82\xAC", text.string());

    ASSERT_EQ(NOERROR, symbols->SetInternationalCurrencySymbol(String("EUR")));
    ASSERT_EQ(NOERROR, symbols->GetInternationalCurrencySymbol(text));
    EXPECT_STREQ("EUR", text.string());

    ASSERT_EQ(NOERROR, symbols->SetNaN(String("not a number")));
    ASSERT_EQ(NOERROR, symbols->GetNaN(text));
    EXPECT_STREQ("not a number", text.string());

    ASSERT_EQ(NOERROR, symbols->SetInfinity(String("endless")));
    ASSERT_EQ(NOERROR, symbols->GetInfinity(text));
    EXPECT_STREQ("endless", text.string());

    ASSERT_EQ(NOERROR, symbols->SetExponentSeparator(String("x10^")));
    ASSERT_EQ(NOERROR, symbols->GetExponentSeparator(text));
    EXPECT_STREQ("x10^", text.string());
}

TEST(DecimalFormatSymbolsTest, TheSignAndTheHundredthHaveATextOfTheirOwn)
{
    AutoPtr<IDecimalFormatSymbols> symbols = NewSymbols(nullptr);
    ASSERT_TRUE(symbols != nullptr);

    // A mark that takes more than one letter where the place writes it so is
    // answered as the mark itself when it takes only one
    String minusSignStr, percentStr;
    ASSERT_EQ(NOERROR, symbols->GetMinusSignString(minusSignStr));
    ASSERT_EQ(NOERROR, symbols->GetPercentString(percentStr));
    EXPECT_STREQ("-", minusSignStr.string());
    EXPECT_STREQ("%", percentStr.string());

    ASSERT_EQ(NOERROR, symbols->SetMinusSign(U'@'));
    ASSERT_EQ(NOERROR, symbols->SetPercent(U'&'));

    ASSERT_EQ(NOERROR, symbols->GetMinusSignString(minusSignStr));
    ASSERT_EQ(NOERROR, symbols->GetPercentString(percentStr));
    EXPECT_STREQ("@", minusSignStr.string());
    EXPECT_STREQ("&", percentStr.string());
}

TEST(DecimalFormatSymbolsTest, EqualsComparesTheMarks)
{
    AutoPtr<ILocale> locale = NewLocale(String("en"), String("US"));
    ASSERT_TRUE(locale != nullptr);

    AutoPtr<IDecimalFormatSymbols> symbols = NewSymbols(locale);
    AutoPtr<IDecimalFormatSymbols> sameMarks = NewSymbols(locale);
    ASSERT_TRUE(symbols != nullptr && sameMarks != nullptr);

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->Equals(sameMarks, same));
    EXPECT_TRUE(same);

    // One mark is enough to make them two places, not one
    EXPECT_EQ(NOERROR, sameMarks->SetDecimalSeparator(U','));

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->Equals(sameMarks, same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    Long hash = 0, sameHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->GetHashCode(sameHash));
    EXPECT_EQ(hash, sameHash);
}

TEST(DecimalFormatSymbolsTest, ObjectsAreIndependent)
{
    AutoPtr<IDecimalFormatSymbols> first = NewSymbols(nullptr);
    AutoPtr<IDecimalFormatSymbols> second = NewSymbols(nullptr);
    ASSERT_TRUE(first != nullptr && second != nullptr);

    Char value = 0;
    EXPECT_EQ(NOERROR, first->SetDecimalSeparator(U','));

    ASSERT_EQ(NOERROR, first->GetDecimalSeparator(value));
    EXPECT_EQ(U',', value);
    ASSERT_EQ(NOERROR, second->GetDecimalSeparator(value));
    EXPECT_EQ(U'.', value);
}

TEST(DecimalFormatSymbolsTest, InterfacesAreProbeable)
{
    AutoPtr<IDecimalFormatSymbols> symbols = NewSymbols(nullptr);
    ASSERT_TRUE(symbols != nullptr);

    EXPECT_TRUE(IDecimalFormatSymbols::Probe(symbols) != nullptr);
    EXPECT_TRUE(symbols->Probe(IID_IDecimalFormatSymbols) != nullptr);
    EXPECT_TRUE(symbols->Probe(IID_ICloneable) != nullptr);
    EXPECT_TRUE(IDecimalFormatSymbols::Probe(nullptr) == nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->ToString(desc));
    EXPECT_FALSE(desc.IsNull());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * The international currency symbol of java's DecimalFormatSymbols names a
 * currency: setting it to a code that stands for one sets that currency and its
 * symbol, and setting it to a code that stands for none leaves no currency
 * behind. jsr166/harmony ask this of setInternationalCurrencySymbol.
 */
TEST(DecimalFormatSymbolsTest, TheInternationalCurrencySymbolNamesTheCurrency)
{
    AutoPtr<IDecimalFormatSymbols> symbols = NewSymbols(NewLocale("en", "US"));
    ASSERT_TRUE(symbols != nullptr);

    // The place's own currency to begin with.
    String iso;
    ASSERT_EQ(NOERROR, symbols->GetInternationalCurrencySymbol(iso));
    EXPECT_STREQ("USD", iso.string());
    AutoPtr<ICurrency> currency;
    ASSERT_EQ(NOERROR, symbols->GetCurrency(currency));
    ASSERT_TRUE(currency != nullptr);
    String code;
    ASSERT_EQ(NOERROR, currency->GetCurrencyCode(code));
    EXPECT_STREQ("USD", code.string());

    // Another code that stands for a currency: that currency, and its symbol.
    ASSERT_EQ(NOERROR, symbols->SetInternationalCurrencySymbol(String("EUR")));
    ASSERT_EQ(NOERROR, symbols->GetInternationalCurrencySymbol(iso));
    EXPECT_STREQ("EUR", iso.string());
    ASSERT_EQ(NOERROR, symbols->GetCurrency(currency));
    ASSERT_TRUE(currency != nullptr) << "a code that names a currency left none";
    ASSERT_EQ(NOERROR, currency->GetCurrencyCode(code));
    EXPECT_STREQ("EUR", code.string());
    String symbol;
    ASSERT_EQ(NOERROR, symbols->GetCurrencySymbol(symbol));
    EXPECT_TRUE(std::string("\xe2\x82\xac") == symbol.string()
                || std::string("EUR") == symbol.string()) << symbol.string();

    // A code that stands for no currency leaves none behind, and the code it
    // was given is still what it answers as its international symbol.
    ASSERT_EQ(NOERROR, symbols->SetInternationalCurrencySymbol(String("XYZ")));
    ASSERT_EQ(NOERROR, symbols->GetInternationalCurrencySymbol(iso));
    EXPECT_STREQ("XYZ", iso.string());
    ASSERT_EQ(NOERROR, symbols->GetCurrency(currency));
    EXPECT_TRUE(currency == nullptr) << "a code that names no currency kept one";

    // A text that is not even a code is answered the same way.
    ASSERT_EQ(NOERROR, symbols->SetInternationalCurrencySymbol(String("bogus")));
    ASSERT_EQ(NOERROR, symbols->GetInternationalCurrencySymbol(iso));
    EXPECT_STREQ("bogus", iso.string());
    ASSERT_EQ(NOERROR, symbols->GetCurrency(currency));
    EXPECT_TRUE(currency == nullptr);

    // And a currency that is not there is refused, the way java refuses it.
    AutoPtr<ICurrency> none;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, symbols->SetCurrency(nullptr));
}
