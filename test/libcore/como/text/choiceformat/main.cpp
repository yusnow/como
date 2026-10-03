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

// CChoiceFormat picks one text out of several by the size of a number: a row
// of limits and a row of texts, the text of the greatest limit the number has
// reached being the one answered. Both rows may be given at once, or written
// in one text with the number sign between each limit and its text.
#include "como.core.CStringBuffer.h"
#include "como.core.INumber.h"
#include "como.core.IStringBuffer.h"
#include "como.text.CChoiceFormat.h"
#include "como.text.CParsePosition.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.IFormat.h"
#include "como.text.INumberFormat.h"
#include "como.text.IParsePosition.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CStringBuffer;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IID_IStringBuffer;
using como::core::INumber;
using como::core::IStringBuffer;
using como::text::CChoiceFormat;
using como::text::CParsePosition;
using como::text::IChoiceFormat;
using como::text::IFormat;
using como::text::IID_IChoiceFormat;
using como::text::IID_IFormat;
using como::text::IID_INumberFormat;
using como::text::IID_IParsePosition;
using como::text::INumberFormat;
using como::text::IParsePosition;

static AutoPtr<IChoiceFormat> NewChoiceFormat(
    /* [in] */ const String& pattern)
{
    AutoPtr<IChoiceFormat> format;
    EXPECT_EQ(NOERROR, CChoiceFormat::New(
            pattern, IID_IChoiceFormat, (IInterface**)&format));
    return format;
}

static AutoPtr<IStringBuffer> NewStringBuffer()
{
    AutoPtr<IStringBuffer> buffer;
    EXPECT_EQ(NOERROR, CStringBuffer::New(
            IID_IStringBuffer, (IInterface**)&buffer));
    return buffer;
}

TEST(ChoiceFormatTest, ConstructorFromAPatternKeepsTheLimitsAndTexts)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(
            String("0#no files|1#one file|2#many files"));
    ASSERT_TRUE(format != nullptr);

    Array<Double> limits;
    Array<Double>* limitsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->GetLimits(&limitsHeld));
    if (nullptr != limitsHeld) { limits = *limitsHeld; delete limitsHeld; }
    ASSERT_EQ(3, limits.GetLength());
    EXPECT_DOUBLE_EQ(0.0, limits[0]);
    EXPECT_DOUBLE_EQ(1.0, limits[1]);
    EXPECT_DOUBLE_EQ(2.0, limits[2]);

    Array<String> formats;
    Array<String>* formatsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->GetFormats(&formatsHeld));
    if (nullptr != formatsHeld) { formats = *formatsHeld; delete formatsHeld; }
    ASSERT_EQ(3, formats.GetLength());
    EXPECT_STREQ("no files", formats[0].string());
    EXPECT_STREQ("one file", formats[1].string());
    EXPECT_STREQ("many files", formats[2].string());
}

TEST(ChoiceFormatTest, ConstructorFromLimitsAndTextsKeepsThem)
{
    Array<Double> limits = { 1.0, 10.0 };
    Array<String> formats = { String("few"), String("many") };

    AutoPtr<IChoiceFormat> format;
    EXPECT_EQ(NOERROR, CChoiceFormat::New(
            limits, formats, IID_IChoiceFormat, (IInterface**)&format));
    ASSERT_TRUE(format != nullptr);

    Array<Double> actualLimits;
    Array<Double>* actualLimitsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->GetLimits(&actualLimitsHeld));
    if (nullptr != actualLimitsHeld) { actualLimits = *actualLimitsHeld; delete actualLimitsHeld; }
    ASSERT_EQ(2, actualLimits.GetLength());
    EXPECT_DOUBLE_EQ(1.0, actualLimits[0]);
    EXPECT_DOUBLE_EQ(10.0, actualLimits[1]);

    Array<String> actualFormats;
    Array<String>* actualFormatsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->GetFormats(&actualFormatsHeld));
    if (nullptr != actualFormatsHeld) { actualFormats = *actualFormatsHeld; delete actualFormatsHeld; }
    ASSERT_EQ(2, actualFormats.GetLength());
    EXPECT_STREQ("few", actualFormats[0].string());
    EXPECT_STREQ("many", actualFormats[1].string());
}

TEST(ChoiceFormatTest, SetChoicesAsksForTwoRowsOfTheSameLength)
{
    Array<Double> twoLimits = { 1.0, 10.0 };
    Array<String> threeFormats = { String("one"), String("few"), String("many") };

    AutoPtr<IChoiceFormat> format = NewChoiceFormat(String("0#none"));
    ASSERT_TRUE(format != nullptr);

    // A limit without its text, or a text without its limit, is not a choice
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, format->SetChoices(twoLimits, threeFormats));

    Array<String> twoFormats = { String("few"), String("many") };
    EXPECT_EQ(NOERROR, format->SetChoices(twoLimits, twoFormats));

    Array<Double> limits;
    Array<Double>* limitsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->GetLimits(&limitsHeld));
    if (nullptr != limitsHeld) { limits = *limitsHeld; delete limitsHeld; }
    EXPECT_EQ(2, limits.GetLength());

    // Two rows that are both empty are of the same length, so they are taken
    EXPECT_EQ(NOERROR, format->SetChoices(Array<Double>(), Array<String>()));
    ASSERT_EQ(NOERROR, format->GetLimits(&limitsHeld));
    if (nullptr != limitsHeld) { limits = *limitsHeld; delete limitsHeld; }
    EXPECT_EQ(0, limits.GetLength());
}

TEST(ChoiceFormatTest, ApplyPatternRefusesWhatItCannotRead)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(String("0#no files|1#one file"));
    ASSERT_TRUE(format != nullptr);

    // The limits must rise: reading would not know which text to pick
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              format->ApplyPattern(String("1#one file|0#no files")));

    // A limit that is not a number at all
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, format->ApplyPattern(String("x#one file")));

    // A limit that is missing
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, format->ApplyPattern(String("#one file")));

    // The pattern is left as it was when the new one is refused
    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("0.0#no files|1.0#one file", pattern.string());

    // A text with no limit in it is no refusal, it simply leaves no choice
    EXPECT_EQ(NOERROR, format->ApplyPattern(String("no files")));
    Array<String> formats;
    Array<String>* formatsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->GetFormats(&formatsHeld));
    if (nullptr != formatsHeld) { formats = *formatsHeld; delete formatsHeld; }
    EXPECT_EQ(0, formats.GetLength());
}

TEST(ChoiceFormatTest, ToPatternWritesBackWhatWasRead)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(String("0#no files|1#one file"));
    ASSERT_TRUE(format != nullptr);

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("0.0#no files|1.0#one file", pattern.string());

    // Whatever was read may be read again from what was written
    AutoPtr<IChoiceFormat> again = NewChoiceFormat(pattern);
    ASSERT_TRUE(again != nullptr);

    Array<String> formats;
    Array<String>* formatsHeld = nullptr;
    ASSERT_EQ(NOERROR, again->GetFormats(&formatsHeld));
    if (nullptr != formatsHeld) { formats = *formatsHeld; delete formatsHeld; }
    ASSERT_EQ(2, formats.GetLength());
    EXPECT_STREQ("no files", formats[0].string());
    EXPECT_STREQ("one file", formats[1].string());
}

TEST(ChoiceFormatTest, FormatPicksTheTextTheNumberReaches)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(
            String("0#no files|1#one file|2#many files"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    String text;
    ASSERT_EQ(NOERROR, numberFormat->Format((Long)1, text));
    EXPECT_STREQ("one file", text.string());

    ASSERT_EQ(NOERROR, numberFormat->Format((Double)2.5, text));
    EXPECT_STREQ("many files", text.string());

    // A number below the least limit takes the first text all the same, and
    // one beyond the greatest takes the last
    ASSERT_EQ(NOERROR, numberFormat->Format((Long)(-7), text));
    EXPECT_STREQ("no files", text.string());

    ASSERT_EQ(NOERROR, numberFormat->Format((Long)99, text));
    EXPECT_STREQ("many files", text.string());
}

TEST(ChoiceFormatTest, FormatWritesOntoTheTextItIsGiven)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(
            String("0#no files|1#one file|2#many files"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IStringBuffer> buffer = NewStringBuffer();
    ASSERT_TRUE(buffer != nullptr);

    ASSERT_EQ(NOERROR, format->Format(
            (Long)3, buffer, nullptr));
    ASSERT_EQ(NOERROR, buffer->Append(String(" left")));

    String text;
    ASSERT_EQ(NOERROR, buffer->ToString(text));
    EXPECT_STREQ("many files left", text.string());

    // There must be a text to write onto
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, format->Format((Long)1, nullptr, nullptr));
}

TEST(ChoiceFormatTest, ParseReadsTheTextBackIntoItsLimit)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(String("0#no files|1#one file"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    AutoPtr<IParsePosition> position;
    ASSERT_EQ(NOERROR, CParsePosition::New(
            0, IID_IParsePosition, (IInterface**)&position));

    AutoPtr<INumber> number;
    ASSERT_EQ(NOERROR, numberFormat->Parse(String("one file"), position, number));
    ASSERT_TRUE(number != nullptr);

    Double value = 0;
    ASSERT_EQ(NOERROR, number->DoubleValue(value));
    EXPECT_DOUBLE_EQ(1.0, value);

    // The place stands just past what was read
    Integer index = -1;
    ASSERT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(8, index);
}

TEST(ChoiceFormatTest, ParseLeavesThePlaceAloneWhenItCannotRead)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(String("0#no files|1#one file"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
    ASSERT_TRUE(numberFormat != nullptr);

    AutoPtr<IParsePosition> position;
    ASSERT_EQ(NOERROR, CParsePosition::New(
            0, IID_IParsePosition, (IInterface**)&position));

    AutoPtr<INumber> number;
    ASSERT_EQ(NOERROR, numberFormat->Parse(String("no such text"), position, number));

    Integer index = -1;
    ASSERT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(0, index);

    Integer errorIndex = 0;
    ASSERT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_EQ(0, errorIndex);
}

TEST(ChoiceFormatTest, EqualsComparesTheLimitsAndTexts)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(String("0#no files|1#one file"));
    AutoPtr<IChoiceFormat> sameChoices = NewChoiceFormat(String("0#no files|1#one file"));
    AutoPtr<IChoiceFormat> otherChoices = NewChoiceFormat(String("0#no files|1#a file"));
    ASSERT_TRUE(format != nullptr && sameChoices != nullptr && otherChoices != nullptr);

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(sameChoices, same));
    EXPECT_TRUE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(otherChoices, same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    Long hash = 0, sameHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(sameChoices)->GetHashCode(sameHash));
    EXPECT_EQ(hash, sameHash);
}

TEST(ChoiceFormatTest, InterfacesAreProbeable)
{
    AutoPtr<IChoiceFormat> format = NewChoiceFormat(String("0#no files|1#one file"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_TRUE(IChoiceFormat::Probe(format) != nullptr);
    EXPECT_TRUE(format->Probe(IID_IChoiceFormat) != nullptr);
    EXPECT_TRUE(format->Probe(IID_INumberFormat) != nullptr);
    EXPECT_TRUE(format->Probe(IID_IFormat) != nullptr);
    EXPECT_TRUE(IChoiceFormat::Probe(nullptr) == nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->ToString(desc));
    EXPECT_FALSE(desc.IsNull());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
