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

#include <gtest/gtest.h>

#include "como.core.INumber.h"
#include "como/text/NumberFormatFactory.h"
#include "como.text.NumberFormatStatic.Class.h"
#include "como.text.CDecimalFormat.h"
#include "como.text.CDecimalFormatSymbols.h"
#include "como.text.IDecimalFormat.h"
#include "como.text.IDecimalFormatSymbols.h"
#include "como.text.INumberFormat.h"
#include "como.text.IParsePosition.h"
#include "como.util.CLocale.h"
#include "como.util.ILocale.h"
#include <comosp.h>

using namespace como;
using namespace como::core;
using namespace como::text;
using namespace como::util;

//--------------------------------------------------------------------------
// java.text.NumberFormat, asked through the shape this runtime builds it with:
// a DecimalFormat made of a pattern. What the four shapes of java's factory are
// in a pattern is the first table here, and the answers are those of JDK 17 in
// Locale.US:
//
//   number    "#,##0.###"   1234.5 -> "1,234.5",  1234 -> "1,234"
//   integer   "#,##0"       1234.5 -> "1,234" (ties to the even one),
//                           1234.9 -> "1,235",  -1234.5 -> "-1,234"
//   percent   "0%"          0.5 -> "50%",  1.234 -> "123%"
//   currency  "¤#,##0.00"  1234.5 -> "$1,234.50",  -1234.5 -> "-$1,234.50"
//   min 3 / max 5 fraction digits   1.5 -> "1.500",  1.23456789 -> "1.23457"
//
// The factories themselves (NumberFormat.getNumberInstance and the three that
// go with it) are C++ statics that no cdl declares, so a caller with only the
// metadata cannot make one of these - recorded in the migration document.
//--------------------------------------------------------------------------

static AutoPtr<ILocale> Us()
{
    AutoPtr<ILocale> locale;
    CLocale::New(String("en"), String("US"), IID_ILocale, (IInterface**)&locale);
    return locale;
}

TEST(NumberFormatTest, WhatTheFourShapesOfANumberAreWrittenAs)
{
    AutoPtr<ILocale> us = Us();
    ASSERT_TRUE(us != nullptr);

    AutoPtr<INumberFormat> number;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetNumberInstance(us, number));
    ASSERT_TRUE(number != nullptr);
    String text;
    ASSERT_EQ(NOERROR, number->Format((Double)1234.5, text));
    EXPECT_STREQ("1,234.5", text.string());
    ASSERT_EQ(NOERROR, number->Format((Long)1234, text));
    EXPECT_STREQ("1,234", text.string());

    // The marks of the shape: java's number instance has three fraction digits
    // at most, none at least, and groups its digits.
    Integer digits = -1;
    ASSERT_EQ(NOERROR, number->GetMaximumFractionDigits(digits));
    EXPECT_EQ(3, digits);
    ASSERT_EQ(NOERROR, number->GetMinimumFractionDigits(digits));
    EXPECT_EQ(0, digits);
    Boolean grouping = false;
    ASSERT_EQ(NOERROR, number->IsGroupingUsed(grouping));
    EXPECT_TRUE(grouping);

    // Without the grouping the same number is written as it stands.
    ASSERT_EQ(NOERROR, number->SetGroupingUsed(false));
    ASSERT_EQ(NOERROR, number->Format((Double)1234.5, text));
    EXPECT_STREQ("1234.5", text.string());

    // The integer shape rounds to the nearest whole, ties to the even one.
    AutoPtr<INumberFormat> integer;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetIntegerInstance(us, integer));
    ASSERT_TRUE(integer != nullptr);
    ASSERT_EQ(NOERROR, integer->Format((Double)1234.5, text));
    EXPECT_STREQ("1,234", text.string());
    ASSERT_EQ(NOERROR, integer->Format((Double)1234.9, text));
    EXPECT_STREQ("1,235", text.string());
    ASSERT_EQ(NOERROR, integer->Format((Double)-1234.5, text));
    EXPECT_STREQ("-1,234", text.string());

    // The percent shape writes a hundred times the number with a mark after it.
    AutoPtr<INumberFormat> percent;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetPercentInstance(us, percent));
    ASSERT_TRUE(percent != nullptr);
    ASSERT_EQ(NOERROR, percent->Format((Double)0.5, text));
    EXPECT_STREQ("50%", text.string());
    ASSERT_EQ(NOERROR, percent->Format((Double)1.234, text));
    EXPECT_STREQ("123%", text.string());

    // And the currency shape writes the money of the place, with the sign in
    // front of the mark when the number is below zero.
    AutoPtr<INumberFormat> currency;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetCurrencyInstance(us, currency));
    ASSERT_TRUE(currency != nullptr);
    ASSERT_EQ(NOERROR, currency->Format((Double)1234.5, text));
    EXPECT_STREQ("$1,234.50", text.string());
    ASSERT_EQ(NOERROR, currency->Format((Double)-1234.5, text));
    EXPECT_STREQ("-$1,234.50", text.string());
}

TEST(NumberFormatTest, WhatTheNumberOfFractionDigitsComesTo)
{
    AutoPtr<ILocale> us = Us();
    AutoPtr<INumberFormat> format;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetNumberInstance(us, format));
    ASSERT_TRUE(format != nullptr);
    ASSERT_EQ(NOERROR, format->SetMinimumFractionDigits(3));
    ASSERT_EQ(NOERROR, format->SetMaximumFractionDigits(5));

    String text;
    ASSERT_EQ(NOERROR, format->Format((Double)1.5, text));
    EXPECT_STREQ("1.500", text.string());
    ASSERT_EQ(NOERROR, format->Format((Double)1.23456789, text));
    EXPECT_STREQ("1.23457", text.string());
}

TEST(NumberFormatTest, WhatTheCatalogueOfShapesHolds)
{
    Array<ILocale*>* locales = nullptr;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetAvailableLocales(&locales));
    ASSERT_TRUE(locales != nullptr);
    EXPECT_GT(locales->GetLength(), 0);
    delete locales;

    // And a shape made without a place is made for the default one.
    AutoPtr<INumberFormat> made;
    EXPECT_EQ(NOERROR, NumberFormatFactory::GetNumberInstance(made));
    EXPECT_TRUE(made != nullptr);
}

TEST(NumberFormatTest, WhatReadingANumberBackComesTo)
{
    AutoPtr<ILocale> us = Us();
    AutoPtr<INumberFormat> format;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetNumberInstance(us, format));
    ASSERT_TRUE(format != nullptr);

    // A number written the way this shape writes it is read back as it was.
    AutoPtr<INumber> read;
    ASSERT_EQ(NOERROR, format->Parse(String("1,234.5"), read));
    ASSERT_TRUE(read != nullptr);
    Double value = 0.0;
    ASSERT_EQ(NOERROR, read->DoubleValue(value));
    EXPECT_DOUBLE_EQ(1234.5, value);

    // What follows the number is not read.
    AutoPtr<INumber> partial;
    ASSERT_EQ(NOERROR, format->Parse(String("12x"), partial));
    ASSERT_TRUE(partial != nullptr);
    ASSERT_EQ(NOERROR, partial->DoubleValue(value));
    EXPECT_DOUBLE_EQ(12.0, value);

    // And a text that is not a number at all is refused rather than read as
    // zero.
    AutoPtr<INumber> none;
    EXPECT_TRUE(FAILED(format->Parse(String("xyz"), none)))
            << "a text that is not a number was read as one";
}


/**
 * The same four shapes, asked through the metadata rather than through the C++
 * facade: a caller that has nothing but the interfaces makes a shape of its own
 * and asks the Class of NumberFormat for the ones java's factories make.
 *
 * (Before this batch that caller could not: the factories were C++ statics that
 * no cdl declared. The facade NumberFormatFactory still answers for C++
 * callers, and both routes answer the same thing - which is what is asked
 * here.)
 */
TEST(NumberFormatTest, WhatTheMetadataAnswersAboutTheFourShapes)
{
    AutoPtr<ILocale> us = Us();
    AutoPtr<IDecimalFormatSymbols> symbols;
    CDecimalFormatSymbols::New(us, IID_IDecimalFormatSymbols, (IInterface**)&symbols);
    AutoPtr<IDecimalFormat> made;
    ASSERT_EQ(NOERROR, CDecimalFormat::New(String("#,##0.###"), symbols,
                                           IID_IDecimalFormat, (IInterface**)&made));
    ASSERT_TRUE(made != nullptr);

    como::text::NumberFormatStatic::Class* klass =
            como::text::NumberFormatStatic::Class::Probe(made.Get());
    ASSERT_TRUE(klass != nullptr) << "the statics of NumberFormat are not served";

    // The plain number shape, made through the metadata.
    AutoPtr<INumberFormat> number;
    ASSERT_EQ(NOERROR, klass->GetNumberInstance(us, number));
    ASSERT_TRUE(number != nullptr);
    String text;
    ASSERT_EQ(NOERROR, number->Format((Double)1234.5, text));
    EXPECT_STREQ("1,234.5", text.string());

    // The integer shape rounds ties to the even one, the money shape writes
    // two fraction digits, and the percent shape writes a hundred times the
    // number.
    AutoPtr<INumberFormat> integer;
    ASSERT_EQ(NOERROR, klass->GetIntegerInstance(us, integer));
    ASSERT_TRUE(integer != nullptr);
    ASSERT_EQ(NOERROR, integer->Format((Double)1234.5, text));
    EXPECT_STREQ("1,234", text.string());

    AutoPtr<INumberFormat> money;
    ASSERT_EQ(NOERROR, klass->GetCurrencyInstance(us, money));
    ASSERT_TRUE(money != nullptr);
    ASSERT_EQ(NOERROR, money->Format((Double)1234.5, text));
    EXPECT_STREQ("$1,234.50", text.string());

    AutoPtr<INumberFormat> percent;
    ASSERT_EQ(NOERROR, klass->GetPercentInstance(us, percent));
    ASSERT_TRUE(percent != nullptr);
    ASSERT_EQ(NOERROR, percent->Format((Double)0.5, text));
    EXPECT_STREQ("50%", text.string());

    // And the catalogue of places, and the default shape.
    Array<ILocale*>* locales = nullptr;
    ASSERT_EQ(NOERROR, klass->GetAvailableLocales(&locales));
    ASSERT_TRUE(locales != nullptr);
    EXPECT_GT(locales->GetLength(), 0);
    delete locales;

    AutoPtr<INumberFormat> byDefault;
    EXPECT_EQ(NOERROR, klass->GetInstance(byDefault));
    EXPECT_TRUE(byDefault != nullptr);
}

/**
 * A format is a format of a locale: asked for one that is not there, java
 * answers NullPointerException. What used to happen here is that the cache
 * answered nothing for it, the locale data of it could not be read, and that
 * answer was read through - a null pointer dereference, not a format.
 */
TEST(NumberFormatTest, AFormatForNoLocaleIsRefused)
{
    AutoPtr<INumberFormat> number;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
              NumberFormatFactory::GetNumberInstance(nullptr, number));
    EXPECT_EQ(nullptr, number.Get());

    AutoPtr<INumberFormat> percent;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
              NumberFormatFactory::GetPercentInstance(nullptr, percent));
    EXPECT_EQ(nullptr, percent.Get());

    AutoPtr<INumberFormat> currency;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
              NumberFormatFactory::GetCurrencyInstance(nullptr, currency));
    EXPECT_EQ(nullptr, currency.Get());
}
