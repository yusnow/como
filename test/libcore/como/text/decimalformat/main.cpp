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
#include "como.core.CStringBuffer.h"
#include "como.core.ILong.h"
#include "como.core.IStringBuffer.h"
#include "como.core.INumber.h"
#include "como.math.CBigDecimal.h"
#include "como.math.CBigInteger.h"
#include "como.math.IBigDecimal.h"
#include "como.math.IBigInteger.h"
#include "como.text.CDecimalFormat.h"
#include "como.text.CFieldPosition.h"
#include "como.text.IFormat.h"
#include "como.text.IFieldPosition.h"
#include "como/core/CoreUtils.h"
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
#include <string.h>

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
using como::math::CBigDecimal;
using como::math::CBigInteger;
using como::math::IBigDecimal;
using como::math::IBigInteger;
using como::math::IID_IBigDecimal;
using como::math::IID_IBigInteger;
using como::text::CFieldPosition;
using como::text::IID_IFieldPosition;
using como::text::IFieldPosition;
using como::text::IFormat;
using como::core::CStringBuffer;
using como::core::IID_IStringBuffer;
using como::core::IStringBuffer;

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

//-------------------------------------------------------------------------
// The two counts of digits hold each other in bounds.
//
// How many digits are written before and after the point is four counts, and
// they are not four free numbers: each pair is a low mark and a high one, and
// the low must never sit above the high. java/util/../text/DecimalFormat
// resolves that by moving the other one rather than by refusing the call --
// setMinimum above the maximum and the maximum is lifted to meet it,
// setMaximum below the minimum and the minimum is pushed down.
//
// These counts are also themselves clamped, first to nothing below and then
// to MAXIMUM_INTEGER_DIGITS / MAXIMUM_FRACTION_DIGITS, which in
// java/text/DecimalFormat:1717 both ARE Integer.MAX_VALUE -- not, as one
// might well suppose, the 309 and 340 that the NumberFormat underneath is
// given. So asking for a thousand digits before the point is not an error and
// is not folded down; it is simply accepted. Worth saying out loud, since the
// two constants sit three lines apart in that file and only one pair of them
// reaches NumberFormat.
//-------------------------------------------------------------------------

TEST(DecimalFormatTest, TheDigitCountsHoldEachOtherInBounds)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> nf = INumberFormat::Probe(format);
    ASSERT_TRUE(nf != nullptr);

    Integer maxI, minI, maxF, minF;

    // Asked for less than nothing, the count is nothing: it is folded up to
    // zero (Math.max(0, newValue)) rather than refused.
    EXPECT_EQ(NOERROR, nf->SetMaximumIntegerDigits(-5));
    ASSERT_EQ(NOERROR, nf->GetMaximumIntegerDigits(maxI));
    EXPECT_EQ(0, maxI) << " asked for fewer than none, none is what it is";

    // And the low mark the pattern had asked for comes down with it: it was
    // one, one may not sit above zero, so zero is where it lands.
    ASSERT_EQ(NOERROR, nf->GetMinimumIntegerDigits(minI));
    EXPECT_EQ(0, minI) << " the low mark came down with the high one";

    EXPECT_EQ(NOERROR, nf->SetMinimumFractionDigits(-1));
    ASSERT_EQ(NOERROR, nf->GetMinimumFractionDigits(minF));
    EXPECT_EQ(0, minF);

    // The ceiling being Integer.MAX_VALUE, a plain large ask is taken as it
    // comes -- it is neither refused nor folded down to 309.
    EXPECT_EQ(NOERROR, nf->SetMaximumIntegerDigits(1000));
    ASSERT_EQ(NOERROR, nf->GetMaximumIntegerDigits(maxI));
    EXPECT_EQ(1000, maxI) << " the ceiling here is Integer.MAX_VALUE";

    // After the point: the low mark set above the high one lifts the high
    // one to meet it, rather than being refused or silently ignored.
    EXPECT_EQ(NOERROR, nf->SetMaximumFractionDigits(3));
    EXPECT_EQ(NOERROR, nf->SetMinimumFractionDigits(7));
    ASSERT_EQ(NOERROR, nf->GetMaximumFractionDigits(maxF));
    EXPECT_EQ(7, maxF) << " a low mark above the high one lifts the high one";

    // And the other way round: the high mark set below the low one pushes
    // the low one down with it.
    EXPECT_EQ(NOERROR, nf->SetMaximumFractionDigits(2));
    ASSERT_EQ(NOERROR, nf->GetMinimumFractionDigits(minF));
    EXPECT_EQ(2, minF) << " a high mark below the low one pushes it down";
    ASSERT_EQ(NOERROR, nf->GetMaximumFractionDigits(maxF));
    EXPECT_EQ(2, maxF);

    // The same two rules before the point, asked in the other order: the low
    // mark goes up first, and it stays put because the high mark (a thousand
    // digits, set above) is already above it.
    EXPECT_EQ(NOERROR, nf->SetMinimumIntegerDigits(6));
    ASSERT_EQ(NOERROR, nf->GetMinimumIntegerDigits(minI));
    EXPECT_EQ(6, minI) << " the low mark went up, nothing to lift";

    // Then the high mark comes down underneath it, and the low mark follows
    // it down rather than being left high and dry above its ceiling.
    EXPECT_EQ(NOERROR, nf->SetMaximumIntegerDigits(2));
    ASSERT_EQ(NOERROR, nf->GetMinimumIntegerDigits(minI));
    EXPECT_EQ(2, minI) << " it came down with the high mark";
    ASSERT_EQ(NOERROR, nf->GetMaximumIntegerDigits(maxI));
    EXPECT_EQ(2, maxI);

    // And back the other way: the low mark going up takes the high one with
    // it.
    EXPECT_EQ(NOERROR, nf->SetMinimumIntegerDigits(9));
    ASSERT_EQ(NOERROR, nf->GetMaximumIntegerDigits(maxI));
    EXPECT_EQ(9, maxI) << " a low mark above the high one lifts the high one";
    ASSERT_EQ(NOERROR, nf->GetMinimumIntegerDigits(minI));
    EXPECT_EQ(9, minI);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * How the last digit kept is settled: the eight rules of java.math.RoundingMode
 * over a table of numbers that sit exactly on a half, in both signs, plus one
 * that does not need settling at all.
 *
 * The answers are those of JDK 17 for DecimalFormat("0.0", Locale.US):
 *
 *             2.25  2.35  -2.25  -2.35   2.4
 *   UP         2.3   2.4   -2.3   -2.4    2.4
 *   DOWN       2.2   2.3   -2.2   -2.3    2.4
 *   CEILING    2.3   2.4   -2.2   -2.3    2.4
 *   FLOOR      2.2   2.3   -2.3   -2.4    2.4
 *   HALF_UP    2.3   2.4   -2.3   -2.4    2.4
 *   HALF_DOWN  2.2   2.4   -2.2   -2.4    2.4
 *   HALF_EVEN  2.2   2.4   -2.2   -2.4    2.4
 *   UNNECESSARY  ArithmeticException for every one that needs settling.
 *
 * The rules are named by the number java's BigDecimal gives them (UP 0, DOWN 1,
 * CEILING 2, FLOOR 3, HALF_UP 4, HALF_DOWN 5, HALF_EVEN 6, UNNECESSARY 7): the
 * enumeration is not declared in this translation unit - the interface carries
 * it as an opaque type - so the numbers are written where the names would be.
 */
TEST(DecimalFormatTest, HowTheLastDigitKeptIsSettled)
{
    // The four numbers are the ones a double can hold exactly (2.25, 2.75 and
    // their negatives), so the tie is a tie and only the rule decides it. A
    // double whose decimal is a tie but whose value is not - 2.35, which is
    // held as 2.34999... - is settled differently by java and by this library
    // and is written down in the migration document rather than asserted here.
    struct {
        Integer mode;
        const char* answers[4];
        Boolean refused;
    } rules[] = {
        { 0, { "2.3", "-2.3", "2.8", "-2.8" }, false },   // UP
        { 1, { "2.2", "-2.2", "2.7", "-2.7" }, false },   // DOWN
        { 2, { "2.3", "-2.2", "2.8", "-2.7" }, false },   // CEILING
        { 3, { "2.2", "-2.3", "2.7", "-2.8" }, false },   // FLOOR
        { 4, { "2.3", "-2.3", "2.8", "-2.8" }, false },   // HALF_UP
        { 5, { "2.2", "-2.2", "2.7", "-2.7" }, false },   // HALF_DOWN
        { 6, { "2.2", "-2.2", "2.8", "-2.8" }, false },   // HALF_EVEN
        { 7, { nullptr, nullptr, nullptr, nullptr }, true },  // UNNECESSARY
    };
    const Double numbers[4] = { 2.25, -2.25, 2.75, -2.75 };

    for (const auto& rule : rules) {
        AutoPtr<IDecimalFormatSymbols> symbols = NewUsSymbols();
        AutoPtr<IDecimalFormat> format;
        ASSERT_EQ(NOERROR, CDecimalFormat::New(String("0.0"), symbols,
                                               IID_IDecimalFormat, (IInterface**)&format));
        ASSERT_TRUE(format != nullptr);
        AutoPtr<INumberFormat> face = INumberFormat::Probe(format);
        ASSERT_TRUE(face != nullptr);
        ASSERT_EQ(NOERROR, face->SetRoundingMode((como::math::RoundingMode)rule.mode));

        for (Integer i = 0;  i < 4;  i++) {
            SCOPED_TRACE(String::Format("mode %d over %.2f", rule.mode, numbers[i]).string());
            String text;
            ECode ec = face->Format(numbers[i], text);
            if (rule.refused) {
                EXPECT_TRUE(FAILED(ec))
                        << "a number that needs settling was kept in full: " << text.string();
            }
            else {
                ASSERT_EQ(NOERROR, ec);
                EXPECT_STREQ(rule.answers[i], text.string());
            }
        }

        // A number that fits the pattern exactly needs no settling, and is
        // written whatever the rule is - UNNECESSARY among them.
        String settled;
        ASSERT_EQ(NOERROR, face->Format((Double)2.4, settled));
        EXPECT_STREQ("2.4", settled.string()) << "mode " << rule.mode;
    }
}

/**
 * What the whole-number shape settles to on its own: ties to the even digit,
 * which is java's default rule, and what it settles to once the rule is stated.
 */
TEST(DecimalFormatTest, WhatTheWholeNumberShapeSettlesToOnItsOwn)
{
    AutoPtr<IDecimalFormatSymbols> symbols = NewUsSymbols();
    AutoPtr<IDecimalFormat> format;
    ASSERT_EQ(NOERROR, CDecimalFormat::New(String("#,##0"), symbols,
                                           IID_IDecimalFormat, (IInterface**)&format));
    ASSERT_TRUE(format != nullptr);
    AutoPtr<INumberFormat> face = INumberFormat::Probe(format);
    ASSERT_TRUE(face != nullptr);

    String text;
    ASSERT_EQ(NOERROR, face->Format((Double)2.5, text));
    EXPECT_STREQ("2", text.string());
    ASSERT_EQ(NOERROR, face->Format((Double)3.5, text));
    EXPECT_STREQ("4", text.string());
    ASSERT_EQ(NOERROR, face->Format((Double)-2.5, text));
    EXPECT_STREQ("-2", text.string());

    // Stated as half up, the same numbers settle away from zero.
    ASSERT_EQ(NOERROR, face->SetRoundingMode((como::math::RoundingMode)4));
    ASSERT_EQ(NOERROR, face->Format((Double)2.5, text));
    EXPECT_STREQ("3", text.string());
    ASSERT_EQ(NOERROR, face->Format((Double)-2.5, text));
    EXPECT_STREQ("-3", text.string());
}

/**
 * The three marks a pattern can ask for: the point kept when there is nothing
 * after it, the size of the groups, and the pattern asked back.
 */
TEST(DecimalFormatTest, TheMarksOfTheShapeThatThePatternDoesNotHold)
{
    AutoPtr<IDecimalFormatSymbols> symbols = NewUsSymbols();
    AutoPtr<IDecimalFormat> format;
    ASSERT_EQ(NOERROR, CDecimalFormat::New(String("0.###"), symbols,
                                           IID_IDecimalFormat, (IInterface**)&format));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> face = INumberFormat::Probe(format);
    ASSERT_TRUE(face != nullptr);

    // A whole number with the point kept after it.
    ASSERT_EQ(NOERROR, format->SetDecimalSeparatorAlwaysShown(true));
    String text;
    ASSERT_EQ(NOERROR, face->Format((Double)2, text));
    EXPECT_STREQ("2.", text.string());
    ASSERT_EQ(NOERROR, face->Format((Double)2.5, text));
    EXPECT_STREQ("2.5", text.string());
    ASSERT_EQ(NOERROR, format->SetDecimalSeparatorAlwaysShown(false));
    ASSERT_EQ(NOERROR, face->Format((Double)2, text));
    EXPECT_STREQ("2", text.string());

    // The size of the groups, and a number written with them.
    AutoPtr<IDecimalFormat> grouped;
    ASSERT_EQ(NOERROR, CDecimalFormat::New(String("#,##0.###"), symbols,
                                           IID_IDecimalFormat, (IInterface**)&grouped));
    ASSERT_TRUE(grouped != nullptr);
    ASSERT_EQ(NOERROR, grouped->SetGroupingSize(3));
    Integer size = -1;
    ASSERT_EQ(NOERROR, grouped->GetGroupingSize(size));
    EXPECT_EQ(3, size);
    ASSERT_EQ(NOERROR, INumberFormat::Probe(grouped)->Format((Double)1234567, text));
    EXPECT_STREQ("1,234,567", text.string());

    // And the pattern it was made of, asked back.
    String pattern;
    ASSERT_EQ(NOERROR, grouped->ToPattern(pattern));
    EXPECT_STREQ("#,##0.###", pattern.string());
}

/** What came out of a read: which kind of number, and by its bits. */
static String NumberRead(
    /* [in] */ INumber* number)
{
    if (nullptr == number) {
        return String("~");
    }
    if (nullptr != como::core::ILong::Probe(number)) {
        Long value = 0;
        como::core::ILong::Probe(number)->LongValue(value);
        return String::Format("L%lld", (long long)value);
    }
    Double value = 0;
    number->DoubleValue(value);
    unsigned long long bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return String::Format("D%llx", bits);
}

/**
 * What java answers of a text that is only half a number, or none of one: what
 * is read, where reading stopped, and where it went wrong. A read that comes
 * out with nothing leaves the position at nothing and says nothing about an
 * error, which is java's ParsePosition.
 */
TEST(DecimalFormatTest, WhatJavaAnswersOfAReadThatStopsHalfWay)
{
    struct {
        const char* pattern;
        const char* text;
        const char* read;       // ~ for nothing at all, L<long>, D<bits>
        Integer index;
        Integer errorIndex;
    }
    CASES[] = {
        { "#,##0.###", "1.25", "D3ff4000000000000", 4, -1 },
        { "#,##0.###", "1.2x", "D3ff3333333333333", 3, -1 },
        { "#,##0.###", "x1.2", "~", 0, 0 },
        { "#,##0.###", "1,234.5", "D40934a0000000000", 7, -1 },
        { "#,##0.###", "1234.5x", "D40934a0000000000", 6, -1 },
        { "#,##0.###", "50%", "L50", 2, -1 },
        { "#,##0.###", "-1.25", "Dbff4000000000000", 5, -1 },
        { "#,##0.###", "(1.25)", "~", 0, 0 },
        { "#,##0.###", "1.25E3", "L1250", 6, -1 },
        { "#,##0.###", "NaN", "D7ff8000000000000", 3, -1 },
        { "#,##0.###", "Infinity", "~", 0, 0 },
        { "#,##0.###", " ", "~", 0, 0 },
        { "#,##0.###", ".5", "D3fe0000000000000", 2, -1 },
        { "#,##0.###", "5.", "L5", 2, -1 },
        { "#,##0.###", "", "~", 0, 0 },
        { "#,##0.###", "+1.5", "~", 0, 0 },
        { "#,##0.###", "0", "L0", 1, -1 },
        { "#,##0.###", "-0", "D8000000000000000", 2, -1 },
        { "#,##0.###", "00.5", "D3fe0000000000000", 4, -1 },
        { "0%", "50%", "D3fe0000000000000", 3, -1 },
        { "0%", "0.5%", "D3f747ae147ae147b", 4, -1 },
        { "0.00;(0.00)", "(1.25)", "Dbff4000000000000", 6, -1 },
        { "0.00;(0.00)", "-1.25", "~", 0, 0 }
    };

    for (Integer i = 0; i < (Integer)(sizeof(CASES) / sizeof(CASES[0])); i++) {
        AutoPtr<IDecimalFormat> format = NewDecimalFormat(String(CASES[i].pattern));
        ASSERT_TRUE(format != nullptr) << CASES[i].pattern;

        AutoPtr<IParsePosition> at;
        ASSERT_EQ(NOERROR, CParsePosition::New(0, IID_IParsePosition, (IInterface**)&at));
        AutoPtr<INumber> number;
        ASSERT_EQ(NOERROR, INumberFormat::Probe(format)->Parse(
                String(CASES[i].text), at, number)) << CASES[i].text;

        Integer index = -1;
        Integer errorIndex = -1;
        ASSERT_EQ(NOERROR, at->GetIndex(index)) << CASES[i].text;
        ASSERT_EQ(NOERROR, at->GetErrorIndex(errorIndex)) << CASES[i].text;

        EXPECT_STREQ(CASES[i].read, NumberRead(number).string())
                << CASES[i].pattern << " [" << CASES[i].text << "]";
        EXPECT_EQ(CASES[i].index, index) << CASES[i].pattern << " [" << CASES[i].text << "]";
        EXPECT_EQ(CASES[i].errorIndex, errorIndex)
                << CASES[i].pattern << " [" << CASES[i].text << "]";
    }
}

/**
 * And what java writes for the numbers that are not ordinary ones: a nothing,
 * a nothing with a sign, the infinities, and a number too small to show.
 */
TEST(DecimalFormatTest, WhatJavaWritesOfTheNumbersThatAreNotOrdinaryOnes)
{
    struct {
        unsigned long long bits;
        const char* written;
    }
    CASES[] = {
        { 0x0000000000000000ULL, "0" },
        { 0x8000000000000000ULL, "-0" },
        { 0x3ff4000000000000ULL, "1.25" },
        { 0xbff4000000000000ULL, "-1.25" },
        { 0x40934a456d5cfaadULL, "1,234.568" },
        { 0x3fe0000000000000ULL, "0.5" },
        { 0x01a56e1fc2f8f359ULL, "0" },
        { 0x7ff8000000000000ULL, "NaN" },
        { 0x7ff0000000000000ULL, "\xe2\x88\x9e" },
        { 0xfff0000000000000ULL, "-\xe2\x88\x9e" }
    };

    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("#,##0.###"));
    ASSERT_TRUE(format != nullptr);

    for (Integer i = 0; i < (Integer)(sizeof(CASES) / sizeof(CASES[0])); i++) {
        Double value = 0;
        memcpy(&value, &CASES[i].bits, sizeof(value));
        AutoPtr<como::core::IStringBuffer> buffer;
        ASSERT_EQ(NOERROR, como::core::CStringBuffer::New(como::core::IID_IStringBuffer, (IInterface**)&buffer));
        ASSERT_EQ(NOERROR, INumberFormat::Probe(format)->Format(value, buffer, nullptr))
                << CASES[i].bits;
        String written;
        ASSERT_EQ(NOERROR, buffer->ToString(written));
        EXPECT_STREQ(CASES[i].written, written.string()) << CASES[i].bits;
    }
}


/**
 * The readings of that table that this tree answers differently from java,
 * kept apart so that what is not java's is not mistaken for java's: what is
 * asserted here is what this tree answers today, and what java answers is what
 * the comment beside it says. They come from the ICU parse underneath, which
 * takes an irregular grouping and a lower-case exponent the way java does not,
 * and says the error stands one place further for a sign with nothing after it.
 * Written up as B274.
 */
TEST(DecimalFormatTest, WhatIsReadDifferentlyFromJavaForNow)
{
    struct {
        const char* text;
        const char* read;       // what this tree answers
        Integer index;
        Integer errorIndex;
        const char* javas;      // what java answers instead
    }
    CASES[] = {
        // java reads 123 out of it: the group separators are skipped whatever
        // their places, and reading gets to 5 with no error.
        { "1,2,3", "~", 0, 0, "L123 idx 5" },
        // java answers nothing and puts the error at 0, not after the sign.
        { "-", "~", 0, 1, "~ idx 0 err 0" },
        // java stops before the lower-case e and reads 1: only an upper-case E
        // is an exponent to java.
        { "1e3", "L1000", 3, -1, "L1 idx 1" }
    };

    for (Integer i = 0; i < (Integer)(sizeof(CASES) / sizeof(CASES[0])); i++) {
        AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("#,##0.###"));
        ASSERT_TRUE(format != nullptr);

        AutoPtr<IParsePosition> at;
        ASSERT_EQ(NOERROR, CParsePosition::New(0, IID_IParsePosition, (IInterface**)&at));
        AutoPtr<INumber> number;
        ASSERT_EQ(NOERROR, INumberFormat::Probe(format)->Parse(
                String(CASES[i].text), at, number)) << CASES[i].text;

        Integer index = -1;
        Integer errorIndex = -1;
        ASSERT_EQ(NOERROR, at->GetIndex(index)) << CASES[i].text;
        ASSERT_EQ(NOERROR, at->GetErrorIndex(errorIndex)) << CASES[i].text;

        EXPECT_STREQ(CASES[i].read, NumberRead(number).string())
                << CASES[i].text << " (java: " << CASES[i].javas << ")";
        EXPECT_EQ(CASES[i].index, index) << CASES[i].text;
        EXPECT_EQ(CASES[i].errorIndex, errorIndex)
                << CASES[i].text << " (java: " << CASES[i].javas << ")";
    }
}

/**
 * java's format(..., StringBuffer, FieldPosition) answers a NullPointerException
 * when there is nowhere to write, on every one of the ways a number can be
 * handed over. This one used to write through the place that was not there, so
 * the process was gone instead of an error code coming back. The siblings that
 * write text into a buffer - ChoiceFormat, MessageFormat, SimpleDateFormat -
 * already ask first, and this is the same question.
 */
TEST(DecimalFormatTest, AFormatWithNowhereToWriteIsRefused)
{
    AutoPtr<IDecimalFormat> format = NewDecimalFormat(String("0.00"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IFieldPosition> pos;
    ASSERT_EQ(NOERROR, CFieldPosition::New(0, IID_IFieldPosition, (IInterface**)&pos));

    AutoPtr<INumberFormat> asNumber = INumberFormat::Probe(format.Get());
    AutoPtr<IFormat> asFormat = IFormat::Probe(format.Get());
    ASSERT_TRUE(asNumber != nullptr && asFormat != nullptr);

    // The two ways of handing over a number by value.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asNumber->Format(1.5, nullptr, pos.Get()));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asNumber->Format((Long)1, nullptr, pos.Get()));

    // And the way that goes through an object: these take two paths of their
    // own inside, one for each of the two kinds of number that do not fit in
    // the kinds above.
    AutoPtr<IInterface> integer = como::core::CoreUtils::Box((Integer)1);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asFormat->Format(integer.Get(), nullptr, pos.Get()));

    AutoPtr<IBigDecimal> decimal;
    ASSERT_EQ(NOERROR, CBigDecimal::New(
            String("1.5"), IID_IBigDecimal, (IInterface**)&decimal));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asFormat->Format((IInterface*)decimal.Get(), nullptr, pos.Get()));

    AutoPtr<IBigInteger> bigInteger;
    ASSERT_EQ(NOERROR, CBigInteger::New(
            String("123456789012345678901234567890"), IID_IBigInteger,
            (IInterface**)&bigInteger));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asFormat->Format((IInterface*)bigInteger.Get(), nullptr, pos.Get()));

    // Nowhere to write, but nothing else wrong: nothing was written anywhere.
    String written;
    AutoPtr<IStringBuffer> buffer;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer, (IInterface**)&buffer));
    ASSERT_EQ(NOERROR, asNumber->Format(1.5, buffer.Get(), pos.Get()));
    ASSERT_EQ(NOERROR, buffer->ToString(written));
    EXPECT_STREQ("1.50", written.string());
}
