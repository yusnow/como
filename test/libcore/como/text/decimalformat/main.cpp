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

// CDecimalFormat writes a number out the way a place writes it: how many
// digits before the point, how many after, whether the digits are gathered in
// groups, and what is put before and after. A pattern says all of that in one
// line, and it may be asked for back again.
#include "como.core.ICloneable.h"
#include "como.core.INumber.h"
#include "como.text.CDecimalFormat.h"
#include "como.text.CDecimalFormatSymbols.h"
#include "como.text.CParsePosition.h"
#include "como.text.IDecimalFormat.h"
#include "como.text.IDecimalFormatSymbols.h"
#include "como.text.INumberFormat.h"
#include "como.text.IParsePosition.h"
#include "como.util.CLocale.h"
#include "como.util.ILocale.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::ICloneable;
using como::core::IID_ICloneable;
using como::core::IID_INumber;
using como::core::INumber;
using como::text::CDecimalFormat;
using como::text::CDecimalFormatSymbols;
using como::text::CParsePosition;
using como::text::IDecimalFormat;
using como::text::IDecimalFormatSymbols;
using como::text::IID_IDecimalFormat;
using como::text::IID_IDecimalFormatSymbols;
using como::text::IID_INumberFormat;
using como::text::IID_IParsePosition;
using como::text::INumberFormat;
using como::text::IParsePosition;
using como::util::CLocale;
using como::util::IID_ILocale;
using como::util::ILocale;

/* The marks of a place that writes its numbers as the united states do, which
 * it is: the point, the mark that gathers the digits and the money. */
static AutoPtr<IDecimalFormatSymbols> NewUsSymbols()
{
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, CLocale::New(
            String("en"), String("US"), IID_ILocale, (IInterface**)&locale));

    AutoPtr<IDecimalFormatSymbols> symbols;
    EXPECT_EQ(NOERROR, CDecimalFormatSymbols::New(
            locale, IID_IDecimalFormatSymbols, (IInterface**)&symbols));
    return symbols;
}

static AutoPtr<IDecimalFormat> NewDecimalFormat(
    /* [in] */ const String& pattern)
{
    AutoPtr<IDecimalFormatSymbols> symbols = NewUsSymbols();

    AutoPtr<IDecimalFormat> format;
    EXPECT_EQ(NOERROR, CDecimalFormat::New(
            pattern, symbols, IID_IDecimalFormat, (IInterface**)&format));
    return format;
}

TEST(DecimalFormatTest, ConstructorKeepsThePattern)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("#,##0.###"));
    ASSERT_TRUE(format != nullptr);

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("#,##0.###", pattern.string());
}

TEST(DecimalFormatTest, ApplyPatternReplacesThePattern)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("#,##0.###"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_EQ(NOERROR, format->ApplyPattern(String("0.00")));

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("0.00", pattern.string());
}

TEST(DecimalFormatTest, FormatWritesTheDigitsThePatternAsksFor)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    // Two digits after the point, and no more
    String text;
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)3.14159, text));
    EXPECT_STREQ("3.14", text.string());

    EXPECT_EQ(NOERROR, format->ApplyPattern(String("0")));
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)3.14159, text));
    EXPECT_STREQ("3", text.string());

    // A number that is less than one keeps the digit before the point
    EXPECT_EQ(NOERROR, format->ApplyPattern(String("0.000")));
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)0.5, text));
    EXPECT_STREQ("0.500", text.string());
}

TEST(DecimalFormatTest, DigitsAreGatheredInGroupsWhenAsked)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("#,##0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    String text;
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)1234567.891, text));
    EXPECT_STREQ("1,234,567.89", text.string());

    Boolean used = false;
    ASSERT_EQ(NOERROR, format->IsGroupingUsed(used));
    EXPECT_TRUE(used);

    // How many digits a group holds may be asked for, and may be set
    Integer size = 0;
    ASSERT_EQ(NOERROR, format->GetGroupingSize(size));
    EXPECT_EQ(3, size);
    EXPECT_EQ(NOERROR, format->SetGroupingSize(4));
    ASSERT_EQ(NOERROR, format->GetGroupingSize(size));
    EXPECT_EQ(4, size);

    // Without the gathering the digits are written one by one
    EXPECT_EQ(NOERROR, format->SetGroupingUsed(false));
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)1234567.891, text));
    EXPECT_STREQ("1234567.89", text.string());

    ASSERT_EQ(NOERROR, format->IsGroupingUsed(used));
    EXPECT_FALSE(used);

    // Asked for while the gathering is off, no group is held
    ASSERT_EQ(NOERROR, format->GetGroupingSize(size));
    EXPECT_EQ(0, size);
}

TEST(DecimalFormatTest, ANumberMayBeWrittenAsSoManyOfAKind)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    Integer multiplier = 0;
    ASSERT_EQ(NOERROR, format->GetMultiplier(multiplier));
    EXPECT_EQ(1, multiplier);

    // A hundredth of a whole, written as a hundred
    EXPECT_EQ(NOERROR, format->SetMultiplier(100));
    ASSERT_EQ(NOERROR, format->GetMultiplier(multiplier));
    EXPECT_EQ(100, multiplier);

    String text;
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)1.5, text));
    EXPECT_STREQ("150.00", text.string());
}

TEST(DecimalFormatTest, WhatGoesBeforeAndAfterTheNumberCanBeStated)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    String prefix, suffix;
    ASSERT_EQ(NOERROR, format->GetNegativePrefix(prefix));
    EXPECT_STREQ("-", prefix.string());

    EXPECT_EQ(NOERROR, format->SetPositivePrefix(String("+")));
    EXPECT_EQ(NOERROR, format->SetPositiveSuffix(String("!")));
    EXPECT_EQ(NOERROR, format->SetNegativeSuffix(String("?")));

    ASSERT_EQ(NOERROR, format->GetPositivePrefix(prefix));
    EXPECT_STREQ("+", prefix.string());
    ASSERT_EQ(NOERROR, format->GetPositiveSuffix(suffix));
    EXPECT_STREQ("!", suffix.string());
    ASSERT_EQ(NOERROR, format->GetNegativeSuffix(suffix));
    EXPECT_STREQ("?", suffix.string());

    String text;
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)5.0, text));
    EXPECT_STREQ("+5.00!", text.string());

    ASSERT_EQ(NOERROR, numberFormat->Format((Double)(-5.0), text));
    EXPECT_STREQ("-5.00?", text.string());
}

TEST(DecimalFormatTest, ParseReadsTheNumberBack)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("#,##0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    AutoPtr<IParsePosition> position;
    ASSERT_EQ(NOERROR, CParsePosition::New(
            0, IID_IParsePosition, (IInterface**)&position));

    AutoPtr<INumber> number;
    ASSERT_EQ(NOERROR, numberFormat->Parse(String("1,234.56"), position, number));
    ASSERT_TRUE(number != nullptr);

    Double value = 0;
    ASSERT_EQ(NOERROR, number->DoubleValue(value));
    EXPECT_DOUBLE_EQ(1234.56, value);

    Integer index = -1;
    ASSERT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(8, index);
}

TEST(DecimalFormatTest, ParseMayBeAskedForWholeNumbersOnly)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    Boolean value = true;
    ASSERT_EQ(NOERROR, format->IsParseIntegerOnly(value));
    EXPECT_FALSE(value);

    EXPECT_EQ(NOERROR, format->SetParseIntegerOnly(true));
    ASSERT_EQ(NOERROR, format->IsParseIntegerOnly(value));
    EXPECT_TRUE(value);

    AutoPtr<IParsePosition> position;
    ASSERT_EQ(NOERROR, CParsePosition::New(
            0, IID_IParsePosition, (IInterface**)&position));

    AutoPtr<INumber> number;
    ASSERT_EQ(NOERROR, numberFormat->Parse(String("3.14"), position, number));
    ASSERT_TRUE(number != nullptr);

    Long whole = 0;
    ASSERT_EQ(NOERROR, number->LongValue(whole));
    EXPECT_EQ(3, whole);
}

TEST(DecimalFormatTest, TheMarksOfThePlaceCanBeAskedForAndGiven)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IDecimalFormatSymbols> symbols;
    ASSERT_EQ(NOERROR, format->GetDecimalFormatSymbols(symbols));
    ASSERT_TRUE(symbols != nullptr);

    Char decimalSeparator = 0;
    ASSERT_EQ(NOERROR, symbols->GetDecimalSeparator(decimalSeparator));
    EXPECT_EQ(U'.', decimalSeparator);

    // Another set of marks, and the number is written with them
    AutoPtr<IDecimalFormatSymbols> german;
    AutoPtr<ILocale> germany;
    ASSERT_EQ(NOERROR, CLocale::New(
            String("de"), String("DE"), IID_ILocale, (IInterface**)&germany));
    ASSERT_EQ(NOERROR, CDecimalFormatSymbols::New(
            germany, IID_IDecimalFormatSymbols, (IInterface**)&german));
    EXPECT_EQ(NOERROR, format->SetDecimalFormatSymbols(german));

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    String text;
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)3.14159, text));
    EXPECT_STREQ("3,14", text.string());
}

TEST(DecimalFormatTest, TheDigitsCanBeCounted)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    // The pattern asks for two digits after the point, and no more
    Integer maximumFraction = -1;
    ASSERT_EQ(NOERROR, numberFormat->GetMaximumFractionDigits(maximumFraction));
    EXPECT_EQ(2, maximumFraction);

    // Asked for one digit after the point, the rest are left out
    EXPECT_EQ(NOERROR, numberFormat->SetMaximumFractionDigits(1));
    ASSERT_EQ(NOERROR, numberFormat->GetMaximumFractionDigits(maximumFraction));
    EXPECT_EQ(1, maximumFraction);

    String text;
    ASSERT_EQ(NOERROR, numberFormat->Format((Double)3.14159, text));
    EXPECT_STREQ("3.1", text.string());

    // Asked for five digits before the point, the short ones are filled out
    Integer minimumInteger = -1;
    ASSERT_EQ(NOERROR, numberFormat->GetMinimumIntegerDigits(minimumInteger));
    EXPECT_EQ(1, minimumInteger);

    EXPECT_EQ(NOERROR, numberFormat->SetMinimumIntegerDigits(5));
    ASSERT_EQ(NOERROR, numberFormat->GetMinimumIntegerDigits(minimumInteger));
    EXPECT_EQ(5, minimumInteger);

    ASSERT_EQ(NOERROR, numberFormat->Format((Double)3.14159, text));
    EXPECT_STREQ("00003.1", text.string());
}

TEST(DecimalFormatTest, EqualsComparesThePattern)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    AutoPtr<IDecimalFormat> samePattern = NewDecimalFormat(String("0.00"));
    AutoPtr<IDecimalFormat> otherPattern = NewDecimalFormat(String("0.000"));
    ASSERT_TRUE(format != nullptr && samePattern != nullptr && otherPattern != nullptr);

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(samePattern, same));
    EXPECT_TRUE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(otherPattern, same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    Long hash = 0, sameHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(samePattern)->GetHashCode(sameHash));
    EXPECT_EQ(hash, sameHash);
}

TEST(DecimalFormatTest, InterfacesAreProbeable)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_TRUE(IDecimalFormat::Probe(format) != nullptr);
    EXPECT_TRUE(format->Probe(IID_IDecimalFormat) != nullptr);
    EXPECT_TRUE(format->Probe(IID_INumberFormat) != nullptr);
    EXPECT_TRUE(format->Probe(IID_ICloneable) != nullptr);
    EXPECT_TRUE(IDecimalFormat::Probe(nullptr) == nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->ToString(desc));
    EXPECT_FALSE(desc.IsNull());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
