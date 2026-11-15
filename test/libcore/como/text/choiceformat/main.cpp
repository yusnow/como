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
#include "como.core.ICloneable.h"
#include "como.core.IStringBuffer.h"
#include "como.text.CChoiceFormat.h"
#include "como.text.CParsePosition.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.IFormat.h"
#include "como.text.INumberFormat.h"
#include "como/core/Math.h"
#include "como.text.ChoiceFormatStatic.Class.h"
#include "como.text.IParsePosition.h"
#include <comosp.h>
#include <stdio.h>
#include <stdlib.h>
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
using como::core::ICloneable;
using como::core::Math;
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

    // A limit that is not a number at all is java's NumberFormatException,
    // which is a different refusal from a pattern that does not rise (B272)
    EXPECT_EQ(como::core::E_NUMBER_FORMAT_EXCEPTION,
              format->ApplyPattern(String("x#one file")));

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


//--------------------------------------------------------------------------
// Held against the java.text.ChoiceFormat of Android's libcore: what every
// pattern is read as and written back as, what every number is written as,
// what every text is read back as, the numbers that stand next to the one
// given, when two workings are the same working, the number of a working, and
// what a copy of one is. The answers are printed by
// /home/xilong/hd8t/tmp/jprobe/C26.java on this machine, which runs Android's
// own java.text.ChoiceFormat, compiled on its own from
// libcore/ojluni/src/main/java/java/text/ChoiceFormat.java (it asks for
// nothing outside the java of the machine; the one thing it reads that is not
// open to it - the place of a reading - is answered here by the calls that
// stand in its place).
//
// A number is written by its bits here and there alike, so that what is
// compared is the number and not the text of it.
//--------------------------------------------------------------------------

/** The bits of the number, written the way java writes them. */
static String BitsOf(
    /* [in] */ Double d)
{
    char text[32];
    snprintf(text, sizeof(text), "%llx",
            (unsigned long long)Math::DoubleToLongBits(d));
    return String(text);
}

/** The number whose bits are written so, and nothing else of it. */
static Double NumberOf(
    /* [in] */ const char* bits)
{
    return Math::LongBitsToDouble((Long)strtoull(bits, nullptr, 16));
}

/** The texts this working picks between, one behind the other. */
static String TextsOf(
    /* [in] */ const Array<String>& formats)
{
    String texts = String("");
    for (Integer i = 0;  i < formats.GetLength();  i++) {
        if (i > 0) {
            texts += String("\001");
        }
        texts += formats[i];
    }
    return texts;
}

/** The limits this working picks by, one behind the other, by their bits. */
static String LimitsOf(
    /* [in] */ const Array<Double>& limits)
{
    String texts = String("");
    for (Integer i = 0;  i < limits.GetLength();  i++) {
        if (i > 0) {
            texts += String(",");
        }
        texts += BitsOf(limits[i]);
    }
    return texts;
}

/** The name java gives to the thing that went wrong. */
static const char* NameOf(
    /* [in] */ ECode ec)
{
    if (ec == E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return "IllegalArgumentException";
    }
    if (ec == como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return "ArrayIndexOutOfBoundsException";
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return "NullPointerException";
    }
    if (ec == como::core::E_NUMBER_FORMAT_EXCEPTION) {
        return "NumberFormatException";
    }
    return "SomethingElse";
}

static AutoPtr<IChoiceFormat> NewChoiceFormat(
    /* [in] */ const char* pattern)
{
    AutoPtr<IChoiceFormat> format;
    ECode ec = CChoiceFormat::New(String(pattern), IID_IChoiceFormat,
            (IInterface**)&format);
    if (FAILED(ec)) {
        return nullptr;
    }
    return format;
}

/**
 * What every pattern is read as, and what it is written back as: the limits
 * and the texts in it, and the one text that holds both again. A pattern whose
 * limits do not rise, or that does not come apart at the number sign, is
 * refused.
 */
TEST(ChoiceFormatTest, WhatEveryPatternIsReadAsAndWrittenBackAs)
{
    struct {
        const char* pattern;
        const char* how;
        const char* written;
        const char* limits;
        const char* texts;
    }
     CASES[] = {
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "ok", "0.0#f0|1.0#f1|2.0#f2|3.0#f3|4.0#f4|5.0#f5|6.0#f6|7.0#f7|8.0#f8|9.0#f9|10.0#f10|11.0#f11|12.0#f12|13.0#f13|14.0#f14|15.0#f15|16.0#f16|17.0#f17|18.0#f18|19.0#f19|20.0#f20|21.0#f21|22.0#f22|23.0#f23|24.0#f24|25.0#f25|26.0#f26|27.0#f27|28.0#f28|29.0#f29|30.0#f30|31.0#f31|32.0#f32", "0,3ff0000000000000,4000000000000000,4008000000000000,4010000000000000,4014000000000000,4018000000000000,401c000000000000,4020000000000000,4022000000000000,4024000000000000,4026000000000000,4028000000000000,402a000000000000,402c000000000000,402e000000000000,4030000000000000,4031000000000000,4032000000000000,4033000000000000,4034000000000000,4035000000000000,4036000000000000,4037000000000000,4038000000000000,4039000000000000,403a000000000000,403b000000000000,403c000000000000,403d000000000000,403e000000000000,403f000000000000,4040000000000000", "f0\001f1\001f2\001f3\001f4\001f5\001f6\001f7\001f8\001f9\001f10\001f11\001f12\001f13\001f14\001f15\001f16\001f17\001f18\001f19\001f20\001f21\001f22\001f23\001f24\001f25\001f26\001f27\001f28\001f29\001f30\001f31\001f32" },
        { "0#a", "ok", "0.0#a", "0", "a" },
        { "1#one", "ok", "1.0#one", "3ff0000000000000", "one" },
        { "0#none|1#one|2#many", "ok", "0.0#none|1.0#one|2.0#many", "0,3ff0000000000000,4000000000000000", "none\001one\001many" },
        { "-1#neg|0#zero|1#pos", "ok", "-1.0#neg|0.0#zero|1.0#pos", "bff0000000000000,0,3ff0000000000000", "neg\001zero\001pos" },
        { "0<less|1#one", "ok", "0.0<less|1.0#one", "1,3ff0000000000000", "less\001one" },
        { "0\u2264less|1#one", "ok", "0.0#less|1.0#one", "0,3ff0000000000000", "less\001one" },
        { "0#a|0.5#b|1#c|1.5#d", "ok", "0.0#a|0.49999999999999994<b|1.0#c|1.4999999999999998<d", "0,3fe0000000000000,3ff0000000000000,3ff8000000000000", "a\001b\001c\001d" },
        { "0#a|1#b|", "ok", "0.0#a|1.0#b", "0,3ff0000000000000", "a\001b" },
        { "'#'#hash", "!NumberFormatException", "", "", "" },
        { "0#'a|b'", "ok", "0.0#'a|b'", "0", "a|b" },
        { "0#''", "ok", "0.0#''", "0", "'" },
        { "\u221e#inf", "ok", "\u221e<inf", "7ff0000000000000", "inf" },
        { "-\u221e#ninf|0#zero", "ok", "-\u221e<ninf|0.0#zero", "fff0000000000000,0", "ninf\001zero" },
        { "1e2#x|2e2#y", "ok", "100.0#x|200.0#y", "4059000000000000,4069000000000000", "x\001y" },
        { "0.5#half|1.5#onehalf", "ok", "0.49999999999999994<half|1.4999999999999998<onehalf", "3fe0000000000000,3ff8000000000000", "half\001onehalf" },
        { "-5#m5|0#zero|5#p5", "ok", "-5.0#m5|0.0#zero|5.0#p5", "c014000000000000,0,4014000000000000", "m5\001zero\001p5" },
        { "0#|1#x", "ok", "0.0#|1.0#x", "0,3ff0000000000000", "\001x" },
        { "0#", "ok", "0.0#", "0", "" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "ok", "0.0#a|1.0#b|2.0#c|3.0#d|4.0#e|5.0#f|6.0#g|7.0#h|8.0#i|9.0#j|10.0#k", "0,3ff0000000000000,4000000000000000,4008000000000000,4010000000000000,4014000000000000,4018000000000000,401c000000000000,4020000000000000,4022000000000000,4024000000000000", "a\001b\001c\001d\001e\001f\001g\001h\001i\001j\001k" },
        { "100#a|200#b", "ok", "100.0#a|200.0#b", "4059000000000000,4069000000000000", "a\001b" },
        { "0#a|0#b", "!IllegalArgumentException", "", "", "" },
        { "2#a|1#b", "!IllegalArgumentException", "", "", "" },
        { "#b", "!IllegalArgumentException", "", "", "" },
        { "a#b", "!NumberFormatException", "", "", "" },
        { "|", "ok", "0.0#", "0", "" },
        { "0#a|1#b|2#c", "ok", "0.0#a|1.0#b|2.0#c", "0,3ff0000000000000,4000000000000000", "a\001b\001c" },
        { "0#a|0.0001#b|10000#c", "ok", "0.0#a|9.999999999999999E-5<b|10000.0#c", "0,3f1a36e2eb1c432d,40c3880000000000", "a\001b\001c" },
        { "-1#neg|-0.5#halfneg|0#zero", "ok", "-1.0#neg|-0.5000000000000001<halfneg|0.0#zero", "bff0000000000000,bfe0000000000000,0", "neg\001halfneg\001zero" },
        { "0#'it''s'|1#one", "ok", "0.0#it''s|1.0#one", "0,3ff0000000000000", "it's\001one" },
        { "0#\u221e|1#one", "ok", "0.0#\u221e|1.0#one", "0,3ff0000000000000", "\u221e\001one" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IChoiceFormat> format = NewChoiceFormat(c.pattern);
        if (c.how[0] == '!') {
            AutoPtr<IChoiceFormat> none;
            ECode ec = CChoiceFormat::New(String(c.pattern), IID_IChoiceFormat,
                    (IInterface**)&none);
            EXPECT_TRUE(FAILED(ec)) << c.pattern;
            EXPECT_STREQ(c.how + 1, NameOf(ec)) << c.pattern;
            EXPECT_TRUE(none == nullptr) << c.pattern;
            continue;
        }
        EXPECT_TRUE(format != nullptr) << c.pattern;

        String written;
        EXPECT_EQ(NOERROR, format->ToPattern(written)) << c.pattern;
        EXPECT_STREQ(c.written, written.string()) << c.pattern;

        /**
         * What is asked for comes back as an array the caller owns (the CDL
         * says [out, callee]): not letting go of it leaves one array behind for
         * every row of the table, which is what a leak check of this binary
         * found.
         */
        Array<Double>* limits = nullptr;
        EXPECT_EQ(NOERROR, format->GetLimits(&limits)) << c.pattern;
        EXPECT_TRUE(limits != nullptr) << c.pattern;
        if (nullptr != limits) {
            EXPECT_STREQ(c.limits, LimitsOf(*limits).string()) << c.pattern;
            delete limits;
        }

        Array<String>* texts = nullptr;
        EXPECT_EQ(NOERROR, format->GetFormats(&texts)) << c.pattern;
        EXPECT_TRUE(texts != nullptr) << c.pattern;
        if (nullptr != texts) {
            EXPECT_STREQ(c.texts, TextsOf(*texts).string()) << c.pattern;
            delete texts;
        }
    }
}

/**
 * What a number is written as: the text of the greatest limit the number has
 * reached. A number that is not a number has reached no limit at all, and
 * takes the first text, for it is not greater than any of them.
 */
TEST(ChoiceFormatTest, WhatANumberWithAPointInItIsWrittenAs)
{
    struct {
        const char* pattern;
        const char* number;
        const char* written;
    }
     CASES[] = {
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "7ff8000000000000", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "7ff0000000000000", "f32" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "fff0000000000000", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "8000000000000000", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "3fe0000000000000", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "3ff0000000000000", "f1" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "bff0000000000000", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "4000000000000000", "f2" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "3ff8000000000000", "f1" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "400c000000000000", "f3" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "c024000000000000", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "7e37e43c8800759c", "f32" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "1", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "7fefffffffffffff", "f32" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "10000000000000", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "3fb999999999999a", "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "4059000000000000", "f32" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "4062c00000000000", "f32" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "1a56e1fc2f8f359", "f0" },
        { "0#a", "7ff8000000000000", "a" },
        { "0#a", "7ff0000000000000", "a" },
        { "0#a", "fff0000000000000", "a" },
        { "0#a", "0", "a" },
        { "0#a", "8000000000000000", "a" },
        { "0#a", "3fe0000000000000", "a" },
        { "0#a", "3ff0000000000000", "a" },
        { "0#a", "bff0000000000000", "a" },
        { "0#a", "4000000000000000", "a" },
        { "0#a", "3ff8000000000000", "a" },
        { "0#a", "400c000000000000", "a" },
        { "0#a", "c024000000000000", "a" },
        { "0#a", "7e37e43c8800759c", "a" },
        { "0#a", "1", "a" },
        { "0#a", "7fefffffffffffff", "a" },
        { "0#a", "10000000000000", "a" },
        { "0#a", "3fb999999999999a", "a" },
        { "0#a", "4059000000000000", "a" },
        { "0#a", "4062c00000000000", "a" },
        { "0#a", "1a56e1fc2f8f359", "a" },
        { "1#one", "7ff8000000000000", "one" },
        { "1#one", "7ff0000000000000", "one" },
        { "1#one", "fff0000000000000", "one" },
        { "1#one", "0", "one" },
        { "1#one", "8000000000000000", "one" },
        { "1#one", "3fe0000000000000", "one" },
        { "1#one", "3ff0000000000000", "one" },
        { "1#one", "bff0000000000000", "one" },
        { "1#one", "4000000000000000", "one" },
        { "1#one", "3ff8000000000000", "one" },
        { "1#one", "400c000000000000", "one" },
        { "1#one", "c024000000000000", "one" },
        { "1#one", "7e37e43c8800759c", "one" },
        { "1#one", "1", "one" },
        { "1#one", "7fefffffffffffff", "one" },
        { "1#one", "10000000000000", "one" },
        { "1#one", "3fb999999999999a", "one" },
        { "1#one", "4059000000000000", "one" },
        { "1#one", "4062c00000000000", "one" },
        { "1#one", "1a56e1fc2f8f359", "one" },
        { "0#none|1#one|2#many", "7ff8000000000000", "none" },
        { "0#none|1#one|2#many", "7ff0000000000000", "many" },
        { "0#none|1#one|2#many", "fff0000000000000", "none" },
        { "0#none|1#one|2#many", "0", "none" },
        { "0#none|1#one|2#many", "8000000000000000", "none" },
        { "0#none|1#one|2#many", "3fe0000000000000", "none" },
        { "0#none|1#one|2#many", "3ff0000000000000", "one" },
        { "0#none|1#one|2#many", "bff0000000000000", "none" },
        { "0#none|1#one|2#many", "4000000000000000", "many" },
        { "0#none|1#one|2#many", "3ff8000000000000", "one" },
        { "0#none|1#one|2#many", "400c000000000000", "many" },
        { "0#none|1#one|2#many", "c024000000000000", "none" },
        { "0#none|1#one|2#many", "7e37e43c8800759c", "many" },
        { "0#none|1#one|2#many", "1", "none" },
        { "0#none|1#one|2#many", "7fefffffffffffff", "many" },
        { "0#none|1#one|2#many", "10000000000000", "none" },
        { "0#none|1#one|2#many", "3fb999999999999a", "none" },
        { "0#none|1#one|2#many", "4059000000000000", "many" },
        { "0#none|1#one|2#many", "4062c00000000000", "many" },
        { "0#none|1#one|2#many", "1a56e1fc2f8f359", "none" },
        { "-1#neg|0#zero|1#pos", "7ff8000000000000", "neg" },
        { "-1#neg|0#zero|1#pos", "7ff0000000000000", "pos" },
        { "-1#neg|0#zero|1#pos", "fff0000000000000", "neg" },
        { "-1#neg|0#zero|1#pos", "0", "zero" },
        { "-1#neg|0#zero|1#pos", "8000000000000000", "zero" },
        { "-1#neg|0#zero|1#pos", "3fe0000000000000", "zero" },
        { "-1#neg|0#zero|1#pos", "3ff0000000000000", "pos" },
        { "-1#neg|0#zero|1#pos", "bff0000000000000", "neg" },
        { "-1#neg|0#zero|1#pos", "4000000000000000", "pos" },
        { "-1#neg|0#zero|1#pos", "3ff8000000000000", "pos" },
        { "-1#neg|0#zero|1#pos", "400c000000000000", "pos" },
        { "-1#neg|0#zero|1#pos", "c024000000000000", "neg" },
        { "-1#neg|0#zero|1#pos", "7e37e43c8800759c", "pos" },
        { "-1#neg|0#zero|1#pos", "1", "zero" },
        { "-1#neg|0#zero|1#pos", "7fefffffffffffff", "pos" },
        { "-1#neg|0#zero|1#pos", "10000000000000", "zero" },
        { "-1#neg|0#zero|1#pos", "3fb999999999999a", "zero" },
        { "-1#neg|0#zero|1#pos", "4059000000000000", "pos" },
        { "-1#neg|0#zero|1#pos", "4062c00000000000", "pos" },
        { "-1#neg|0#zero|1#pos", "1a56e1fc2f8f359", "zero" },
        { "0<less|1#one", "7ff8000000000000", "less" },
        { "0<less|1#one", "7ff0000000000000", "one" },
        { "0<less|1#one", "fff0000000000000", "less" },
        { "0<less|1#one", "0", "less" },
        { "0<less|1#one", "8000000000000000", "less" },
        { "0<less|1#one", "3fe0000000000000", "less" },
        { "0<less|1#one", "3ff0000000000000", "one" },
        { "0<less|1#one", "bff0000000000000", "less" },
        { "0<less|1#one", "4000000000000000", "one" },
        { "0<less|1#one", "3ff8000000000000", "one" },
        { "0<less|1#one", "400c000000000000", "one" },
        { "0<less|1#one", "c024000000000000", "less" },
        { "0<less|1#one", "7e37e43c8800759c", "one" },
        { "0<less|1#one", "1", "less" },
        { "0<less|1#one", "7fefffffffffffff", "one" },
        { "0<less|1#one", "10000000000000", "less" },
        { "0<less|1#one", "3fb999999999999a", "less" },
        { "0<less|1#one", "4059000000000000", "one" },
        { "0<less|1#one", "4062c00000000000", "one" },
        { "0<less|1#one", "1a56e1fc2f8f359", "less" },
        { "0\u2264less|1#one", "7ff8000000000000", "less" },
        { "0\u2264less|1#one", "7ff0000000000000", "one" },
        { "0\u2264less|1#one", "fff0000000000000", "less" },
        { "0\u2264less|1#one", "0", "less" },
        { "0\u2264less|1#one", "8000000000000000", "less" },
        { "0\u2264less|1#one", "3fe0000000000000", "less" },
        { "0\u2264less|1#one", "3ff0000000000000", "one" },
        { "0\u2264less|1#one", "bff0000000000000", "less" },
        { "0\u2264less|1#one", "4000000000000000", "one" },
        { "0\u2264less|1#one", "3ff8000000000000", "one" },
        { "0\u2264less|1#one", "400c000000000000", "one" },
        { "0\u2264less|1#one", "c024000000000000", "less" },
        { "0\u2264less|1#one", "7e37e43c8800759c", "one" },
        { "0\u2264less|1#one", "1", "less" },
        { "0\u2264less|1#one", "7fefffffffffffff", "one" },
        { "0\u2264less|1#one", "10000000000000", "less" },
        { "0\u2264less|1#one", "3fb999999999999a", "less" },
        { "0\u2264less|1#one", "4059000000000000", "one" },
        { "0\u2264less|1#one", "4062c00000000000", "one" },
        { "0\u2264less|1#one", "1a56e1fc2f8f359", "less" },
        { "0#a|0.5#b|1#c|1.5#d", "7ff8000000000000", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "7ff0000000000000", "d" },
        { "0#a|0.5#b|1#c|1.5#d", "fff0000000000000", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "0", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "8000000000000000", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "3fe0000000000000", "b" },
        { "0#a|0.5#b|1#c|1.5#d", "3ff0000000000000", "c" },
        { "0#a|0.5#b|1#c|1.5#d", "bff0000000000000", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "4000000000000000", "d" },
        { "0#a|0.5#b|1#c|1.5#d", "3ff8000000000000", "d" },
        { "0#a|0.5#b|1#c|1.5#d", "400c000000000000", "d" },
        { "0#a|0.5#b|1#c|1.5#d", "c024000000000000", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "7e37e43c8800759c", "d" },
        { "0#a|0.5#b|1#c|1.5#d", "1", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "7fefffffffffffff", "d" },
        { "0#a|0.5#b|1#c|1.5#d", "10000000000000", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "3fb999999999999a", "a" },
        { "0#a|0.5#b|1#c|1.5#d", "4059000000000000", "d" },
        { "0#a|0.5#b|1#c|1.5#d", "4062c00000000000", "d" },
        { "0#a|0.5#b|1#c|1.5#d", "1a56e1fc2f8f359", "a" },
        { "0#a|1#b|", "7ff8000000000000", "a" },
        { "0#a|1#b|", "7ff0000000000000", "b" },
        { "0#a|1#b|", "fff0000000000000", "a" },
        { "0#a|1#b|", "0", "a" },
        { "0#a|1#b|", "8000000000000000", "a" },
        { "0#a|1#b|", "3fe0000000000000", "a" },
        { "0#a|1#b|", "3ff0000000000000", "b" },
        { "0#a|1#b|", "bff0000000000000", "a" },
        { "0#a|1#b|", "4000000000000000", "b" },
        { "0#a|1#b|", "3ff8000000000000", "b" },
        { "0#a|1#b|", "400c000000000000", "b" },
        { "0#a|1#b|", "c024000000000000", "a" },
        { "0#a|1#b|", "7e37e43c8800759c", "b" },
        { "0#a|1#b|", "1", "a" },
        { "0#a|1#b|", "7fefffffffffffff", "b" },
        { "0#a|1#b|", "10000000000000", "a" },
        { "0#a|1#b|", "3fb999999999999a", "a" },
        { "0#a|1#b|", "4059000000000000", "b" },
        { "0#a|1#b|", "4062c00000000000", "b" },
        { "0#a|1#b|", "1a56e1fc2f8f359", "a" },
        { "0#'a|b'", "7ff8000000000000", "a|b" },
        { "0#'a|b'", "7ff0000000000000", "a|b" },
        { "0#'a|b'", "fff0000000000000", "a|b" },
        { "0#'a|b'", "0", "a|b" },
        { "0#'a|b'", "8000000000000000", "a|b" },
        { "0#'a|b'", "3fe0000000000000", "a|b" },
        { "0#'a|b'", "3ff0000000000000", "a|b" },
        { "0#'a|b'", "bff0000000000000", "a|b" },
        { "0#'a|b'", "4000000000000000", "a|b" },
        { "0#'a|b'", "3ff8000000000000", "a|b" },
        { "0#'a|b'", "400c000000000000", "a|b" },
        { "0#'a|b'", "c024000000000000", "a|b" },
        { "0#'a|b'", "7e37e43c8800759c", "a|b" },
        { "0#'a|b'", "1", "a|b" },
        { "0#'a|b'", "7fefffffffffffff", "a|b" },
        { "0#'a|b'", "10000000000000", "a|b" },
        { "0#'a|b'", "3fb999999999999a", "a|b" },
        { "0#'a|b'", "4059000000000000", "a|b" },
        { "0#'a|b'", "4062c00000000000", "a|b" },
        { "0#'a|b'", "1a56e1fc2f8f359", "a|b" },
        { "0#''", "7ff8000000000000", "'" },
        { "0#''", "7ff0000000000000", "'" },
        { "0#''", "fff0000000000000", "'" },
        { "0#''", "0", "'" },
        { "0#''", "8000000000000000", "'" },
        { "0#''", "3fe0000000000000", "'" },
        { "0#''", "3ff0000000000000", "'" },
        { "0#''", "bff0000000000000", "'" },
        { "0#''", "4000000000000000", "'" },
        { "0#''", "3ff8000000000000", "'" },
        { "0#''", "400c000000000000", "'" },
        { "0#''", "c024000000000000", "'" },
        { "0#''", "7e37e43c8800759c", "'" },
        { "0#''", "1", "'" },
        { "0#''", "7fefffffffffffff", "'" },
        { "0#''", "10000000000000", "'" },
        { "0#''", "3fb999999999999a", "'" },
        { "0#''", "4059000000000000", "'" },
        { "0#''", "4062c00000000000", "'" },
        { "0#''", "1a56e1fc2f8f359", "'" },
        { "\u221e#inf", "7ff8000000000000", "inf" },
        { "\u221e#inf", "7ff0000000000000", "inf" },
        { "\u221e#inf", "fff0000000000000", "inf" },
        { "\u221e#inf", "0", "inf" },
        { "\u221e#inf", "8000000000000000", "inf" },
        { "\u221e#inf", "3fe0000000000000", "inf" },
        { "\u221e#inf", "3ff0000000000000", "inf" },
        { "\u221e#inf", "bff0000000000000", "inf" },
        { "\u221e#inf", "4000000000000000", "inf" },
        { "\u221e#inf", "3ff8000000000000", "inf" },
        { "\u221e#inf", "400c000000000000", "inf" },
        { "\u221e#inf", "c024000000000000", "inf" },
        { "\u221e#inf", "7e37e43c8800759c", "inf" },
        { "\u221e#inf", "1", "inf" },
        { "\u221e#inf", "7fefffffffffffff", "inf" },
        { "\u221e#inf", "10000000000000", "inf" },
        { "\u221e#inf", "3fb999999999999a", "inf" },
        { "\u221e#inf", "4059000000000000", "inf" },
        { "\u221e#inf", "4062c00000000000", "inf" },
        { "\u221e#inf", "1a56e1fc2f8f359", "inf" },
        { "-\u221e#ninf|0#zero", "7ff8000000000000", "ninf" },
        { "-\u221e#ninf|0#zero", "7ff0000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "fff0000000000000", "ninf" },
        { "-\u221e#ninf|0#zero", "0", "zero" },
        { "-\u221e#ninf|0#zero", "8000000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "3fe0000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "3ff0000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "bff0000000000000", "ninf" },
        { "-\u221e#ninf|0#zero", "4000000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "3ff8000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "400c000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "c024000000000000", "ninf" },
        { "-\u221e#ninf|0#zero", "7e37e43c8800759c", "zero" },
        { "-\u221e#ninf|0#zero", "1", "zero" },
        { "-\u221e#ninf|0#zero", "7fefffffffffffff", "zero" },
        { "-\u221e#ninf|0#zero", "10000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "3fb999999999999a", "zero" },
        { "-\u221e#ninf|0#zero", "4059000000000000", "zero" },
        { "-\u221e#ninf|0#zero", "4062c00000000000", "zero" },
        { "-\u221e#ninf|0#zero", "1a56e1fc2f8f359", "zero" },
        { "1e2#x|2e2#y", "7ff8000000000000", "x" },
        { "1e2#x|2e2#y", "7ff0000000000000", "y" },
        { "1e2#x|2e2#y", "fff0000000000000", "x" },
        { "1e2#x|2e2#y", "0", "x" },
        { "1e2#x|2e2#y", "8000000000000000", "x" },
        { "1e2#x|2e2#y", "3fe0000000000000", "x" },
        { "1e2#x|2e2#y", "3ff0000000000000", "x" },
        { "1e2#x|2e2#y", "bff0000000000000", "x" },
        { "1e2#x|2e2#y", "4000000000000000", "x" },
        { "1e2#x|2e2#y", "3ff8000000000000", "x" },
        { "1e2#x|2e2#y", "400c000000000000", "x" },
        { "1e2#x|2e2#y", "c024000000000000", "x" },
        { "1e2#x|2e2#y", "7e37e43c8800759c", "y" },
        { "1e2#x|2e2#y", "1", "x" },
        { "1e2#x|2e2#y", "7fefffffffffffff", "y" },
        { "1e2#x|2e2#y", "10000000000000", "x" },
        { "1e2#x|2e2#y", "3fb999999999999a", "x" },
        { "1e2#x|2e2#y", "4059000000000000", "x" },
        { "1e2#x|2e2#y", "4062c00000000000", "x" },
        { "1e2#x|2e2#y", "1a56e1fc2f8f359", "x" },
        { "0.5#half|1.5#onehalf", "7ff8000000000000", "half" },
        { "0.5#half|1.5#onehalf", "7ff0000000000000", "onehalf" },
        { "0.5#half|1.5#onehalf", "fff0000000000000", "half" },
        { "0.5#half|1.5#onehalf", "0", "half" },
        { "0.5#half|1.5#onehalf", "8000000000000000", "half" },
        { "0.5#half|1.5#onehalf", "3fe0000000000000", "half" },
        { "0.5#half|1.5#onehalf", "3ff0000000000000", "half" },
        { "0.5#half|1.5#onehalf", "bff0000000000000", "half" },
        { "0.5#half|1.5#onehalf", "4000000000000000", "onehalf" },
        { "0.5#half|1.5#onehalf", "3ff8000000000000", "onehalf" },
        { "0.5#half|1.5#onehalf", "400c000000000000", "onehalf" },
        { "0.5#half|1.5#onehalf", "c024000000000000", "half" },
        { "0.5#half|1.5#onehalf", "7e37e43c8800759c", "onehalf" },
        { "0.5#half|1.5#onehalf", "1", "half" },
        { "0.5#half|1.5#onehalf", "7fefffffffffffff", "onehalf" },
        { "0.5#half|1.5#onehalf", "10000000000000", "half" },
        { "0.5#half|1.5#onehalf", "3fb999999999999a", "half" },
        { "0.5#half|1.5#onehalf", "4059000000000000", "onehalf" },
        { "0.5#half|1.5#onehalf", "4062c00000000000", "onehalf" },
        { "0.5#half|1.5#onehalf", "1a56e1fc2f8f359", "half" },
        { "-5#m5|0#zero|5#p5", "7ff8000000000000", "m5" },
        { "-5#m5|0#zero|5#p5", "7ff0000000000000", "p5" },
        { "-5#m5|0#zero|5#p5", "fff0000000000000", "m5" },
        { "-5#m5|0#zero|5#p5", "0", "zero" },
        { "-5#m5|0#zero|5#p5", "8000000000000000", "zero" },
        { "-5#m5|0#zero|5#p5", "3fe0000000000000", "zero" },
        { "-5#m5|0#zero|5#p5", "3ff0000000000000", "zero" },
        { "-5#m5|0#zero|5#p5", "bff0000000000000", "m5" },
        { "-5#m5|0#zero|5#p5", "4000000000000000", "zero" },
        { "-5#m5|0#zero|5#p5", "3ff8000000000000", "zero" },
        { "-5#m5|0#zero|5#p5", "400c000000000000", "zero" },
        { "-5#m5|0#zero|5#p5", "c024000000000000", "m5" },
        { "-5#m5|0#zero|5#p5", "7e37e43c8800759c", "p5" },
        { "-5#m5|0#zero|5#p5", "1", "zero" },
        { "-5#m5|0#zero|5#p5", "7fefffffffffffff", "p5" },
        { "-5#m5|0#zero|5#p5", "10000000000000", "zero" },
        { "-5#m5|0#zero|5#p5", "3fb999999999999a", "zero" },
        { "-5#m5|0#zero|5#p5", "4059000000000000", "p5" },
        { "-5#m5|0#zero|5#p5", "4062c00000000000", "p5" },
        { "-5#m5|0#zero|5#p5", "1a56e1fc2f8f359", "zero" },
        { "0#|1#x", "7ff8000000000000", "" },
        { "0#|1#x", "7ff0000000000000", "x" },
        { "0#|1#x", "fff0000000000000", "" },
        { "0#|1#x", "0", "" },
        { "0#|1#x", "8000000000000000", "" },
        { "0#|1#x", "3fe0000000000000", "" },
        { "0#|1#x", "3ff0000000000000", "x" },
        { "0#|1#x", "bff0000000000000", "" },
        { "0#|1#x", "4000000000000000", "x" },
        { "0#|1#x", "3ff8000000000000", "x" },
        { "0#|1#x", "400c000000000000", "x" },
        { "0#|1#x", "c024000000000000", "" },
        { "0#|1#x", "7e37e43c8800759c", "x" },
        { "0#|1#x", "1", "" },
        { "0#|1#x", "7fefffffffffffff", "x" },
        { "0#|1#x", "10000000000000", "" },
        { "0#|1#x", "3fb999999999999a", "" },
        { "0#|1#x", "4059000000000000", "x" },
        { "0#|1#x", "4062c00000000000", "x" },
        { "0#|1#x", "1a56e1fc2f8f359", "" },
        { "0#", "7ff8000000000000", "" },
        { "0#", "7ff0000000000000", "" },
        { "0#", "fff0000000000000", "" },
        { "0#", "0", "" },
        { "0#", "8000000000000000", "" },
        { "0#", "3fe0000000000000", "" },
        { "0#", "3ff0000000000000", "" },
        { "0#", "bff0000000000000", "" },
        { "0#", "4000000000000000", "" },
        { "0#", "3ff8000000000000", "" },
        { "0#", "400c000000000000", "" },
        { "0#", "c024000000000000", "" },
        { "0#", "7e37e43c8800759c", "" },
        { "0#", "1", "" },
        { "0#", "7fefffffffffffff", "" },
        { "0#", "10000000000000", "" },
        { "0#", "3fb999999999999a", "" },
        { "0#", "4059000000000000", "" },
        { "0#", "4062c00000000000", "" },
        { "0#", "1a56e1fc2f8f359", "" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "7ff8000000000000", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "7ff0000000000000", "k" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "fff0000000000000", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "8000000000000000", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "3fe0000000000000", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "3ff0000000000000", "b" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "bff0000000000000", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "4000000000000000", "c" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "3ff8000000000000", "b" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "400c000000000000", "d" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "c024000000000000", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "7e37e43c8800759c", "k" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "1", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "7fefffffffffffff", "k" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "10000000000000", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "3fb999999999999a", "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "4059000000000000", "k" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "4062c00000000000", "k" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "1a56e1fc2f8f359", "a" },
        { "100#a|200#b", "7ff8000000000000", "a" },
        { "100#a|200#b", "7ff0000000000000", "b" },
        { "100#a|200#b", "fff0000000000000", "a" },
        { "100#a|200#b", "0", "a" },
        { "100#a|200#b", "8000000000000000", "a" },
        { "100#a|200#b", "3fe0000000000000", "a" },
        { "100#a|200#b", "3ff0000000000000", "a" },
        { "100#a|200#b", "bff0000000000000", "a" },
        { "100#a|200#b", "4000000000000000", "a" },
        { "100#a|200#b", "3ff8000000000000", "a" },
        { "100#a|200#b", "400c000000000000", "a" },
        { "100#a|200#b", "c024000000000000", "a" },
        { "100#a|200#b", "7e37e43c8800759c", "b" },
        { "100#a|200#b", "1", "a" },
        { "100#a|200#b", "7fefffffffffffff", "b" },
        { "100#a|200#b", "10000000000000", "a" },
        { "100#a|200#b", "3fb999999999999a", "a" },
        { "100#a|200#b", "4059000000000000", "a" },
        { "100#a|200#b", "4062c00000000000", "a" },
        { "100#a|200#b", "1a56e1fc2f8f359", "a" },
        { "|", "7ff8000000000000", "" },
        { "|", "7ff0000000000000", "" },
        { "|", "fff0000000000000", "" },
        { "|", "0", "" },
        { "|", "8000000000000000", "" },
        { "|", "3fe0000000000000", "" },
        { "|", "3ff0000000000000", "" },
        { "|", "bff0000000000000", "" },
        { "|", "4000000000000000", "" },
        { "|", "3ff8000000000000", "" },
        { "|", "400c000000000000", "" },
        { "|", "c024000000000000", "" },
        { "|", "7e37e43c8800759c", "" },
        { "|", "1", "" },
        { "|", "7fefffffffffffff", "" },
        { "|", "10000000000000", "" },
        { "|", "3fb999999999999a", "" },
        { "|", "4059000000000000", "" },
        { "|", "4062c00000000000", "" },
        { "|", "1a56e1fc2f8f359", "" },
        { "0#a|1#b|2#c", "7ff8000000000000", "a" },
        { "0#a|1#b|2#c", "7ff0000000000000", "c" },
        { "0#a|1#b|2#c", "fff0000000000000", "a" },
        { "0#a|1#b|2#c", "0", "a" },
        { "0#a|1#b|2#c", "8000000000000000", "a" },
        { "0#a|1#b|2#c", "3fe0000000000000", "a" },
        { "0#a|1#b|2#c", "3ff0000000000000", "b" },
        { "0#a|1#b|2#c", "bff0000000000000", "a" },
        { "0#a|1#b|2#c", "4000000000000000", "c" },
        { "0#a|1#b|2#c", "3ff8000000000000", "b" },
        { "0#a|1#b|2#c", "400c000000000000", "c" },
        { "0#a|1#b|2#c", "c024000000000000", "a" },
        { "0#a|1#b|2#c", "7e37e43c8800759c", "c" },
        { "0#a|1#b|2#c", "1", "a" },
        { "0#a|1#b|2#c", "7fefffffffffffff", "c" },
        { "0#a|1#b|2#c", "10000000000000", "a" },
        { "0#a|1#b|2#c", "3fb999999999999a", "a" },
        { "0#a|1#b|2#c", "4059000000000000", "c" },
        { "0#a|1#b|2#c", "4062c00000000000", "c" },
        { "0#a|1#b|2#c", "1a56e1fc2f8f359", "a" },
        { "0#a|0.0001#b|10000#c", "7ff8000000000000", "a" },
        { "0#a|0.0001#b|10000#c", "7ff0000000000000", "c" },
        { "0#a|0.0001#b|10000#c", "fff0000000000000", "a" },
        { "0#a|0.0001#b|10000#c", "0", "a" },
        { "0#a|0.0001#b|10000#c", "8000000000000000", "a" },
        { "0#a|0.0001#b|10000#c", "3fe0000000000000", "b" },
        { "0#a|0.0001#b|10000#c", "3ff0000000000000", "b" },
        { "0#a|0.0001#b|10000#c", "bff0000000000000", "a" },
        { "0#a|0.0001#b|10000#c", "4000000000000000", "b" },
        { "0#a|0.0001#b|10000#c", "3ff8000000000000", "b" },
        { "0#a|0.0001#b|10000#c", "400c000000000000", "b" },
        { "0#a|0.0001#b|10000#c", "c024000000000000", "a" },
        { "0#a|0.0001#b|10000#c", "7e37e43c8800759c", "c" },
        { "0#a|0.0001#b|10000#c", "1", "a" },
        { "0#a|0.0001#b|10000#c", "7fefffffffffffff", "c" },
        { "0#a|0.0001#b|10000#c", "10000000000000", "a" },
        { "0#a|0.0001#b|10000#c", "3fb999999999999a", "b" },
        { "0#a|0.0001#b|10000#c", "4059000000000000", "b" },
        { "0#a|0.0001#b|10000#c", "4062c00000000000", "b" },
        { "0#a|0.0001#b|10000#c", "1a56e1fc2f8f359", "a" },
        { "-1#neg|-0.5#halfneg|0#zero", "7ff8000000000000", "neg" },
        { "-1#neg|-0.5#halfneg|0#zero", "7ff0000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "fff0000000000000", "neg" },
        { "-1#neg|-0.5#halfneg|0#zero", "0", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "8000000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "3fe0000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "3ff0000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "bff0000000000000", "neg" },
        { "-1#neg|-0.5#halfneg|0#zero", "4000000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "3ff8000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "400c000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "c024000000000000", "neg" },
        { "-1#neg|-0.5#halfneg|0#zero", "7e37e43c8800759c", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "1", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "7fefffffffffffff", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "10000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "3fb999999999999a", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "4059000000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "4062c00000000000", "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", "1a56e1fc2f8f359", "zero" },
        { "0#'it''s'|1#one", "7ff8000000000000", "it's" },
        { "0#'it''s'|1#one", "7ff0000000000000", "one" },
        { "0#'it''s'|1#one", "fff0000000000000", "it's" },
        { "0#'it''s'|1#one", "0", "it's" },
        { "0#'it''s'|1#one", "8000000000000000", "it's" },
        { "0#'it''s'|1#one", "3fe0000000000000", "it's" },
        { "0#'it''s'|1#one", "3ff0000000000000", "one" },
        { "0#'it''s'|1#one", "bff0000000000000", "it's" },
        { "0#'it''s'|1#one", "4000000000000000", "one" },
        { "0#'it''s'|1#one", "3ff8000000000000", "one" },
        { "0#'it''s'|1#one", "400c000000000000", "one" },
        { "0#'it''s'|1#one", "c024000000000000", "it's" },
        { "0#'it''s'|1#one", "7e37e43c8800759c", "one" },
        { "0#'it''s'|1#one", "1", "it's" },
        { "0#'it''s'|1#one", "7fefffffffffffff", "one" },
        { "0#'it''s'|1#one", "10000000000000", "it's" },
        { "0#'it''s'|1#one", "3fb999999999999a", "it's" },
        { "0#'it''s'|1#one", "4059000000000000", "one" },
        { "0#'it''s'|1#one", "4062c00000000000", "one" },
        { "0#'it''s'|1#one", "1a56e1fc2f8f359", "it's" },
        { "0#\u221e|1#one", "7ff8000000000000", "\u221e" },
        { "0#\u221e|1#one", "7ff0000000000000", "one" },
        { "0#\u221e|1#one", "fff0000000000000", "\u221e" },
        { "0#\u221e|1#one", "0", "\u221e" },
        { "0#\u221e|1#one", "8000000000000000", "\u221e" },
        { "0#\u221e|1#one", "3fe0000000000000", "\u221e" },
        { "0#\u221e|1#one", "3ff0000000000000", "one" },
        { "0#\u221e|1#one", "bff0000000000000", "\u221e" },
        { "0#\u221e|1#one", "4000000000000000", "one" },
        { "0#\u221e|1#one", "3ff8000000000000", "one" },
        { "0#\u221e|1#one", "400c000000000000", "one" },
        { "0#\u221e|1#one", "c024000000000000", "\u221e" },
        { "0#\u221e|1#one", "7e37e43c8800759c", "one" },
        { "0#\u221e|1#one", "1", "\u221e" },
        { "0#\u221e|1#one", "7fefffffffffffff", "one" },
        { "0#\u221e|1#one", "10000000000000", "\u221e" },
        { "0#\u221e|1#one", "3fb999999999999a", "\u221e" },
        { "0#\u221e|1#one", "4059000000000000", "one" },
        { "0#\u221e|1#one", "4062c00000000000", "one" },
        { "0#\u221e|1#one", "1a56e1fc2f8f359", "\u221e" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IChoiceFormat> format = NewChoiceFormat(c.pattern);
        EXPECT_TRUE(format != nullptr) << c.pattern;
        if (format == nullptr) continue;

        AutoPtr<IStringBuffer> buffer = NewStringBuffer();
        EXPECT_TRUE(buffer != nullptr);

        ECode ec = format->Format(NumberOf(c.number), buffer, nullptr);
        if (c.written[0] == '!') {
            EXPECT_TRUE(FAILED(ec)) << c.pattern << " " << c.number;
            EXPECT_STREQ(c.written + 1, NameOf(ec)) << c.pattern << " " << c.number;
            continue;
        }
        EXPECT_EQ(NOERROR, ec) << c.pattern << " " << c.number;
        String written;
        EXPECT_EQ(NOERROR, buffer->ToString(written));
        EXPECT_STREQ(c.written, written.string()) << c.pattern << " " << c.number;
    }
}

/**
 * As above, the number being a whole one: java hands it to the same working,
 * the whole numbers it can hold being no more than those a number with a point
 * can hold.
 */
TEST(ChoiceFormatTest, WhatAWholeNumberIsWrittenAs)
{
    struct {
        const char* pattern;
        Long number;
        const char* written;
    }
     CASES[] = {
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", -10, "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", -1, "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", 0, "f0" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", 1, "f1" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", 2, "f2" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", 3, "f3" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", 10, "f10" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", 100, "f32" },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", 1000, "f32" },
        { "0#a", -10, "a" },
        { "0#a", -1, "a" },
        { "0#a", 0, "a" },
        { "0#a", 1, "a" },
        { "0#a", 2, "a" },
        { "0#a", 3, "a" },
        { "0#a", 10, "a" },
        { "0#a", 100, "a" },
        { "0#a", 1000, "a" },
        { "1#one", -10, "one" },
        { "1#one", -1, "one" },
        { "1#one", 0, "one" },
        { "1#one", 1, "one" },
        { "1#one", 2, "one" },
        { "1#one", 3, "one" },
        { "1#one", 10, "one" },
        { "1#one", 100, "one" },
        { "1#one", 1000, "one" },
        { "0#none|1#one|2#many", -10, "none" },
        { "0#none|1#one|2#many", -1, "none" },
        { "0#none|1#one|2#many", 0, "none" },
        { "0#none|1#one|2#many", 1, "one" },
        { "0#none|1#one|2#many", 2, "many" },
        { "0#none|1#one|2#many", 3, "many" },
        { "0#none|1#one|2#many", 10, "many" },
        { "0#none|1#one|2#many", 100, "many" },
        { "0#none|1#one|2#many", 1000, "many" },
        { "-1#neg|0#zero|1#pos", -10, "neg" },
        { "-1#neg|0#zero|1#pos", -1, "neg" },
        { "-1#neg|0#zero|1#pos", 0, "zero" },
        { "-1#neg|0#zero|1#pos", 1, "pos" },
        { "-1#neg|0#zero|1#pos", 2, "pos" },
        { "-1#neg|0#zero|1#pos", 3, "pos" },
        { "-1#neg|0#zero|1#pos", 10, "pos" },
        { "-1#neg|0#zero|1#pos", 100, "pos" },
        { "-1#neg|0#zero|1#pos", 1000, "pos" },
        { "0<less|1#one", -10, "less" },
        { "0<less|1#one", -1, "less" },
        { "0<less|1#one", 0, "less" },
        { "0<less|1#one", 1, "one" },
        { "0<less|1#one", 2, "one" },
        { "0<less|1#one", 3, "one" },
        { "0<less|1#one", 10, "one" },
        { "0<less|1#one", 100, "one" },
        { "0<less|1#one", 1000, "one" },
        { "0\u2264less|1#one", -10, "less" },
        { "0\u2264less|1#one", -1, "less" },
        { "0\u2264less|1#one", 0, "less" },
        { "0\u2264less|1#one", 1, "one" },
        { "0\u2264less|1#one", 2, "one" },
        { "0\u2264less|1#one", 3, "one" },
        { "0\u2264less|1#one", 10, "one" },
        { "0\u2264less|1#one", 100, "one" },
        { "0\u2264less|1#one", 1000, "one" },
        { "0#a|0.5#b|1#c|1.5#d", -10, "a" },
        { "0#a|0.5#b|1#c|1.5#d", -1, "a" },
        { "0#a|0.5#b|1#c|1.5#d", 0, "a" },
        { "0#a|0.5#b|1#c|1.5#d", 1, "c" },
        { "0#a|0.5#b|1#c|1.5#d", 2, "d" },
        { "0#a|0.5#b|1#c|1.5#d", 3, "d" },
        { "0#a|0.5#b|1#c|1.5#d", 10, "d" },
        { "0#a|0.5#b|1#c|1.5#d", 100, "d" },
        { "0#a|0.5#b|1#c|1.5#d", 1000, "d" },
        { "0#a|1#b|", -10, "a" },
        { "0#a|1#b|", -1, "a" },
        { "0#a|1#b|", 0, "a" },
        { "0#a|1#b|", 1, "b" },
        { "0#a|1#b|", 2, "b" },
        { "0#a|1#b|", 3, "b" },
        { "0#a|1#b|", 10, "b" },
        { "0#a|1#b|", 100, "b" },
        { "0#a|1#b|", 1000, "b" },
        { "0#'a|b'", -10, "a|b" },
        { "0#'a|b'", -1, "a|b" },
        { "0#'a|b'", 0, "a|b" },
        { "0#'a|b'", 1, "a|b" },
        { "0#'a|b'", 2, "a|b" },
        { "0#'a|b'", 3, "a|b" },
        { "0#'a|b'", 10, "a|b" },
        { "0#'a|b'", 100, "a|b" },
        { "0#'a|b'", 1000, "a|b" },
        { "0#''", -10, "'" },
        { "0#''", -1, "'" },
        { "0#''", 0, "'" },
        { "0#''", 1, "'" },
        { "0#''", 2, "'" },
        { "0#''", 3, "'" },
        { "0#''", 10, "'" },
        { "0#''", 100, "'" },
        { "0#''", 1000, "'" },
        { "\u221e#inf", -10, "inf" },
        { "\u221e#inf", -1, "inf" },
        { "\u221e#inf", 0, "inf" },
        { "\u221e#inf", 1, "inf" },
        { "\u221e#inf", 2, "inf" },
        { "\u221e#inf", 3, "inf" },
        { "\u221e#inf", 10, "inf" },
        { "\u221e#inf", 100, "inf" },
        { "\u221e#inf", 1000, "inf" },
        { "-\u221e#ninf|0#zero", -10, "ninf" },
        { "-\u221e#ninf|0#zero", -1, "ninf" },
        { "-\u221e#ninf|0#zero", 0, "zero" },
        { "-\u221e#ninf|0#zero", 1, "zero" },
        { "-\u221e#ninf|0#zero", 2, "zero" },
        { "-\u221e#ninf|0#zero", 3, "zero" },
        { "-\u221e#ninf|0#zero", 10, "zero" },
        { "-\u221e#ninf|0#zero", 100, "zero" },
        { "-\u221e#ninf|0#zero", 1000, "zero" },
        { "1e2#x|2e2#y", -10, "x" },
        { "1e2#x|2e2#y", -1, "x" },
        { "1e2#x|2e2#y", 0, "x" },
        { "1e2#x|2e2#y", 1, "x" },
        { "1e2#x|2e2#y", 2, "x" },
        { "1e2#x|2e2#y", 3, "x" },
        { "1e2#x|2e2#y", 10, "x" },
        { "1e2#x|2e2#y", 100, "x" },
        { "1e2#x|2e2#y", 1000, "y" },
        { "0.5#half|1.5#onehalf", -10, "half" },
        { "0.5#half|1.5#onehalf", -1, "half" },
        { "0.5#half|1.5#onehalf", 0, "half" },
        { "0.5#half|1.5#onehalf", 1, "half" },
        { "0.5#half|1.5#onehalf", 2, "onehalf" },
        { "0.5#half|1.5#onehalf", 3, "onehalf" },
        { "0.5#half|1.5#onehalf", 10, "onehalf" },
        { "0.5#half|1.5#onehalf", 100, "onehalf" },
        { "0.5#half|1.5#onehalf", 1000, "onehalf" },
        { "-5#m5|0#zero|5#p5", -10, "m5" },
        { "-5#m5|0#zero|5#p5", -1, "m5" },
        { "-5#m5|0#zero|5#p5", 0, "zero" },
        { "-5#m5|0#zero|5#p5", 1, "zero" },
        { "-5#m5|0#zero|5#p5", 2, "zero" },
        { "-5#m5|0#zero|5#p5", 3, "zero" },
        { "-5#m5|0#zero|5#p5", 10, "p5" },
        { "-5#m5|0#zero|5#p5", 100, "p5" },
        { "-5#m5|0#zero|5#p5", 1000, "p5" },
        { "0#|1#x", -10, "" },
        { "0#|1#x", -1, "" },
        { "0#|1#x", 0, "" },
        { "0#|1#x", 1, "x" },
        { "0#|1#x", 2, "x" },
        { "0#|1#x", 3, "x" },
        { "0#|1#x", 10, "x" },
        { "0#|1#x", 100, "x" },
        { "0#|1#x", 1000, "x" },
        { "0#", -10, "" },
        { "0#", -1, "" },
        { "0#", 0, "" },
        { "0#", 1, "" },
        { "0#", 2, "" },
        { "0#", 3, "" },
        { "0#", 10, "" },
        { "0#", 100, "" },
        { "0#", 1000, "" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", -10, "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", -1, "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", 0, "a" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", 1, "b" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", 2, "c" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", 3, "d" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", 10, "k" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", 100, "k" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", 1000, "k" },
        { "100#a|200#b", -10, "a" },
        { "100#a|200#b", -1, "a" },
        { "100#a|200#b", 0, "a" },
        { "100#a|200#b", 1, "a" },
        { "100#a|200#b", 2, "a" },
        { "100#a|200#b", 3, "a" },
        { "100#a|200#b", 10, "a" },
        { "100#a|200#b", 100, "a" },
        { "100#a|200#b", 1000, "b" },
        { "|", -10, "" },
        { "|", -1, "" },
        { "|", 0, "" },
        { "|", 1, "" },
        { "|", 2, "" },
        { "|", 3, "" },
        { "|", 10, "" },
        { "|", 100, "" },
        { "|", 1000, "" },
        { "0#a|1#b|2#c", -10, "a" },
        { "0#a|1#b|2#c", -1, "a" },
        { "0#a|1#b|2#c", 0, "a" },
        { "0#a|1#b|2#c", 1, "b" },
        { "0#a|1#b|2#c", 2, "c" },
        { "0#a|1#b|2#c", 3, "c" },
        { "0#a|1#b|2#c", 10, "c" },
        { "0#a|1#b|2#c", 100, "c" },
        { "0#a|1#b|2#c", 1000, "c" },
        { "0#a|0.0001#b|10000#c", -10, "a" },
        { "0#a|0.0001#b|10000#c", -1, "a" },
        { "0#a|0.0001#b|10000#c", 0, "a" },
        { "0#a|0.0001#b|10000#c", 1, "b" },
        { "0#a|0.0001#b|10000#c", 2, "b" },
        { "0#a|0.0001#b|10000#c", 3, "b" },
        { "0#a|0.0001#b|10000#c", 10, "b" },
        { "0#a|0.0001#b|10000#c", 100, "b" },
        { "0#a|0.0001#b|10000#c", 1000, "b" },
        { "-1#neg|-0.5#halfneg|0#zero", -10, "neg" },
        { "-1#neg|-0.5#halfneg|0#zero", -1, "neg" },
        { "-1#neg|-0.5#halfneg|0#zero", 0, "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", 1, "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", 2, "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", 3, "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", 10, "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", 100, "zero" },
        { "-1#neg|-0.5#halfneg|0#zero", 1000, "zero" },
        { "0#'it''s'|1#one", -10, "it's" },
        { "0#'it''s'|1#one", -1, "it's" },
        { "0#'it''s'|1#one", 0, "it's" },
        { "0#'it''s'|1#one", 1, "one" },
        { "0#'it''s'|1#one", 2, "one" },
        { "0#'it''s'|1#one", 3, "one" },
        { "0#'it''s'|1#one", 10, "one" },
        { "0#'it''s'|1#one", 100, "one" },
        { "0#'it''s'|1#one", 1000, "one" },
        { "0#\u221e|1#one", -10, "\u221e" },
        { "0#\u221e|1#one", -1, "\u221e" },
        { "0#\u221e|1#one", 0, "\u221e" },
        { "0#\u221e|1#one", 1, "one" },
        { "0#\u221e|1#one", 2, "one" },
        { "0#\u221e|1#one", 3, "one" },
        { "0#\u221e|1#one", 10, "one" },
        { "0#\u221e|1#one", 100, "one" },
        { "0#\u221e|1#one", 1000, "one" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IChoiceFormat> format = NewChoiceFormat(c.pattern);
        EXPECT_TRUE(format != nullptr) << c.pattern;
        if (format == nullptr) continue;

        AutoPtr<IStringBuffer> buffer = NewStringBuffer();
        EXPECT_TRUE(buffer != nullptr);

        ECode ec = format->Format(c.number, buffer, nullptr);
        if (c.written[0] == '!') {
            EXPECT_TRUE(FAILED(ec)) << c.pattern << " " << c.number;
            EXPECT_STREQ(c.written + 1, NameOf(ec)) << c.pattern << " " << c.number;
            continue;
        }
        EXPECT_EQ(NOERROR, ec) << c.pattern << " " << c.number;
        String written;
        EXPECT_EQ(NOERROR, buffer->ToString(written));
        EXPECT_STREQ(c.written, written.string()) << c.pattern << " " << c.number;
    }
}

/**
 * What a text is read back as: the limit of the longest text of this working
 * that stands at the place asked, the place being left just behind what was
 * read, and being told where the reading failed when nothing at all stood
 * there.
 */
TEST(ChoiceFormatTest, WhatATextIsReadBackAs)
{
    struct {
        const char* pattern;
        const char* text;
        Integer from;
        const char* number;
        Integer index;
        Integer errorIndex;
    }
     CASES[] = {
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f0", 0, "0", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f0", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f1", 0, "3ff0000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f1", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f2", 0, "4000000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f2", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f3", 0, "4008000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f3", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f4", 0, "4010000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f4", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f5", 0, "4014000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f5", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f6", 0, "4018000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f6", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f7", 0, "401c000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f7", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f8", 0, "4020000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f8", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f9", 0, "4022000000000000", 2, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f9", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f10", 0, "4024000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f10", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f11", 0, "4026000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f11", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f12", 0, "4028000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f12", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f13", 0, "402a000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f13", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f14", 0, "402c000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f14", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f15", 0, "402e000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f15", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f16", 0, "4030000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f16", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f17", 0, "4031000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f17", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f18", 0, "4032000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f18", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f19", 0, "4033000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f19", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f20", 0, "4034000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f20", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f21", 0, "4035000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f21", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f22", 0, "4036000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f22", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f23", 0, "4037000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f23", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f24", 0, "4038000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f24", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f25", 0, "4039000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f25", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f26", 0, "403a000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f26", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f27", 0, "403b000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f27", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f28", 0, "403c000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f28", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f29", 0, "403d000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f29", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f30", 0, "403e000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f30", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f31", 0, "403f000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f31", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f32", 0, "4040000000000000", 3, -1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "f32", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "", 0, "7ff8000000000000", 0, 0 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "", 1, "7ff8000000000000", 1, 1 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#a", "a", 0, "0", 1, -1 },
        { "0#a", "a", 1, "7ff8000000000000", 1, 1 },
        { "0#a", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#a", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#a", "", 0, "7ff8000000000000", 0, 0 },
        { "0#a", "", 1, "7ff8000000000000", 1, 1 },
        { "0#a", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#a", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "1#one", "one", 0, "3ff0000000000000", 3, -1 },
        { "1#one", "one", 1, "7ff8000000000000", 1, 1 },
        { "1#one", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "1#one", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "1#one", "", 0, "7ff8000000000000", 0, 0 },
        { "1#one", "", 1, "7ff8000000000000", 1, 1 },
        { "1#one", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "1#one", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#none|1#one|2#many", "none", 0, "0", 4, -1 },
        { "0#none|1#one|2#many", "none", 1, "3ff0000000000000", 4, -1 },
        { "0#none|1#one|2#many", "one", 0, "3ff0000000000000", 3, -1 },
        { "0#none|1#one|2#many", "one", 1, "7ff8000000000000", 1, 1 },
        { "0#none|1#one|2#many", "many", 0, "4000000000000000", 4, -1 },
        { "0#none|1#one|2#many", "many", 1, "7ff8000000000000", 1, 1 },
        { "0#none|1#one|2#many", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#none|1#one|2#many", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#none|1#one|2#many", "", 0, "7ff8000000000000", 0, 0 },
        { "0#none|1#one|2#many", "", 1, "7ff8000000000000", 1, 1 },
        { "0#none|1#one|2#many", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#none|1#one|2#many", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|0#zero|1#pos", "neg", 0, "bff0000000000000", 3, -1 },
        { "-1#neg|0#zero|1#pos", "neg", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|0#zero|1#pos", "zero", 0, "0", 4, -1 },
        { "-1#neg|0#zero|1#pos", "zero", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|0#zero|1#pos", "pos", 0, "3ff0000000000000", 3, -1 },
        { "-1#neg|0#zero|1#pos", "pos", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|0#zero|1#pos", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "-1#neg|0#zero|1#pos", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|0#zero|1#pos", "", 0, "7ff8000000000000", 0, 0 },
        { "-1#neg|0#zero|1#pos", "", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|0#zero|1#pos", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "-1#neg|0#zero|1#pos", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0<less|1#one", "less", 0, "1", 4, -1 },
        { "0<less|1#one", "less", 1, "7ff8000000000000", 1, 1 },
        { "0<less|1#one", "one", 0, "3ff0000000000000", 3, -1 },
        { "0<less|1#one", "one", 1, "7ff8000000000000", 1, 1 },
        { "0<less|1#one", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0<less|1#one", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0<less|1#one", "", 0, "7ff8000000000000", 0, 0 },
        { "0<less|1#one", "", 1, "7ff8000000000000", 1, 1 },
        { "0<less|1#one", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0<less|1#one", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0\u2264less|1#one", "less", 0, "0", 4, -1 },
        { "0\u2264less|1#one", "less", 1, "7ff8000000000000", 1, 1 },
        { "0\u2264less|1#one", "one", 0, "3ff0000000000000", 3, -1 },
        { "0\u2264less|1#one", "one", 1, "7ff8000000000000", 1, 1 },
        { "0\u2264less|1#one", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0\u2264less|1#one", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0\u2264less|1#one", "", 0, "7ff8000000000000", 0, 0 },
        { "0\u2264less|1#one", "", 1, "7ff8000000000000", 1, 1 },
        { "0\u2264less|1#one", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0\u2264less|1#one", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.5#b|1#c|1.5#d", "a", 0, "0", 1, -1 },
        { "0#a|0.5#b|1#c|1.5#d", "a", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.5#b|1#c|1.5#d", "b", 0, "3fe0000000000000", 1, -1 },
        { "0#a|0.5#b|1#c|1.5#d", "b", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.5#b|1#c|1.5#d", "c", 0, "3ff0000000000000", 1, -1 },
        { "0#a|0.5#b|1#c|1.5#d", "c", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.5#b|1#c|1.5#d", "d", 0, "3ff8000000000000", 1, -1 },
        { "0#a|0.5#b|1#c|1.5#d", "d", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.5#b|1#c|1.5#d", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#a|0.5#b|1#c|1.5#d", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.5#b|1#c|1.5#d", "", 0, "7ff8000000000000", 0, 0 },
        { "0#a|0.5#b|1#c|1.5#d", "", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.5#b|1#c|1.5#d", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#a|0.5#b|1#c|1.5#d", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|", "a", 0, "0", 1, -1 },
        { "0#a|1#b|", "a", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|", "b", 0, "3ff0000000000000", 1, -1 },
        { "0#a|1#b|", "b", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|", "", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|", "", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#'a|b'", "a|b", 0, "0", 3, -1 },
        { "0#'a|b'", "a|b", 1, "7ff8000000000000", 1, 1 },
        { "0#'a|b'", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#'a|b'", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#'a|b'", "", 0, "7ff8000000000000", 0, 0 },
        { "0#'a|b'", "", 1, "7ff8000000000000", 1, 1 },
        { "0#'a|b'", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#'a|b'", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#''", "'", 0, "0", 1, -1 },
        { "0#''", "'", 1, "7ff8000000000000", 1, 1 },
        { "0#''", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#''", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#''", "", 0, "7ff8000000000000", 0, 0 },
        { "0#''", "", 1, "7ff8000000000000", 1, 1 },
        { "0#''", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#''", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "\u221e#inf", "inf", 0, "7ff0000000000000", 3, -1 },
        { "\u221e#inf", "inf", 1, "7ff8000000000000", 1, 1 },
        { "\u221e#inf", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "\u221e#inf", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "\u221e#inf", "", 0, "7ff8000000000000", 0, 0 },
        { "\u221e#inf", "", 1, "7ff8000000000000", 1, 1 },
        { "\u221e#inf", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "\u221e#inf", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "-\u221e#ninf|0#zero", "ninf", 0, "fff0000000000000", 4, -1 },
        { "-\u221e#ninf|0#zero", "ninf", 1, "7ff8000000000000", 1, 1 },
        { "-\u221e#ninf|0#zero", "zero", 0, "0", 4, -1 },
        { "-\u221e#ninf|0#zero", "zero", 1, "7ff8000000000000", 1, 1 },
        { "-\u221e#ninf|0#zero", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "-\u221e#ninf|0#zero", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "-\u221e#ninf|0#zero", "", 0, "7ff8000000000000", 0, 0 },
        { "-\u221e#ninf|0#zero", "", 1, "7ff8000000000000", 1, 1 },
        { "-\u221e#ninf|0#zero", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "-\u221e#ninf|0#zero", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "1e2#x|2e2#y", "x", 0, "4059000000000000", 1, -1 },
        { "1e2#x|2e2#y", "x", 1, "7ff8000000000000", 1, 1 },
        { "1e2#x|2e2#y", "y", 0, "4069000000000000", 1, -1 },
        { "1e2#x|2e2#y", "y", 1, "7ff8000000000000", 1, 1 },
        { "1e2#x|2e2#y", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "1e2#x|2e2#y", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "1e2#x|2e2#y", "", 0, "7ff8000000000000", 0, 0 },
        { "1e2#x|2e2#y", "", 1, "7ff8000000000000", 1, 1 },
        { "1e2#x|2e2#y", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "1e2#x|2e2#y", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0.5#half|1.5#onehalf", "half", 0, "3fe0000000000000", 4, -1 },
        { "0.5#half|1.5#onehalf", "half", 1, "7ff8000000000000", 1, 1 },
        { "0.5#half|1.5#onehalf", "onehalf", 0, "3ff8000000000000", 7, -1 },
        { "0.5#half|1.5#onehalf", "onehalf", 1, "7ff8000000000000", 1, 1 },
        { "0.5#half|1.5#onehalf", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0.5#half|1.5#onehalf", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0.5#half|1.5#onehalf", "", 0, "7ff8000000000000", 0, 0 },
        { "0.5#half|1.5#onehalf", "", 1, "7ff8000000000000", 1, 1 },
        { "0.5#half|1.5#onehalf", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0.5#half|1.5#onehalf", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "-5#m5|0#zero|5#p5", "m5", 0, "c014000000000000", 2, -1 },
        { "-5#m5|0#zero|5#p5", "m5", 1, "7ff8000000000000", 1, 1 },
        { "-5#m5|0#zero|5#p5", "zero", 0, "0", 4, -1 },
        { "-5#m5|0#zero|5#p5", "zero", 1, "7ff8000000000000", 1, 1 },
        { "-5#m5|0#zero|5#p5", "p5", 0, "4014000000000000", 2, -1 },
        { "-5#m5|0#zero|5#p5", "p5", 1, "7ff8000000000000", 1, 1 },
        { "-5#m5|0#zero|5#p5", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "-5#m5|0#zero|5#p5", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "-5#m5|0#zero|5#p5", "", 0, "7ff8000000000000", 0, 0 },
        { "-5#m5|0#zero|5#p5", "", 1, "7ff8000000000000", 1, 1 },
        { "-5#m5|0#zero|5#p5", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "-5#m5|0#zero|5#p5", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#|1#x", "", 0, "7ff8000000000000", 0, 0 },
        { "0#|1#x", "", 1, "7ff8000000000000", 1, 1 },
        { "0#|1#x", "x", 0, "3ff0000000000000", 1, -1 },
        { "0#|1#x", "x", 1, "7ff8000000000000", 1, 1 },
        { "0#|1#x", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#|1#x", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#|1#x", "", 0, "7ff8000000000000", 0, 0 },
        { "0#|1#x", "", 1, "7ff8000000000000", 1, 1 },
        { "0#|1#x", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#|1#x", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#", "", 0, "7ff8000000000000", 0, 0 },
        { "0#", "", 1, "7ff8000000000000", 1, 1 },
        { "0#", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#", "", 0, "7ff8000000000000", 0, 0 },
        { "0#", "", 1, "7ff8000000000000", 1, 1 },
        { "0#", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "a", 0, "0", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "a", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "b", 0, "3ff0000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "b", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "c", 0, "4000000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "c", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "d", 0, "4008000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "d", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "e", 0, "4010000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "e", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "f", 0, "4014000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "f", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "g", 0, "4018000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "g", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "h", 0, "401c000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "h", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "i", 0, "4020000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "i", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "j", 0, "4022000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "j", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "k", 0, "4024000000000000", 1, -1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "k", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "100#a|200#b", "a", 0, "4059000000000000", 1, -1 },
        { "100#a|200#b", "a", 1, "7ff8000000000000", 1, 1 },
        { "100#a|200#b", "b", 0, "4069000000000000", 1, -1 },
        { "100#a|200#b", "b", 1, "7ff8000000000000", 1, 1 },
        { "100#a|200#b", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "100#a|200#b", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "100#a|200#b", "", 0, "7ff8000000000000", 0, 0 },
        { "100#a|200#b", "", 1, "7ff8000000000000", 1, 1 },
        { "100#a|200#b", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "100#a|200#b", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "|", "", 0, "7ff8000000000000", 0, 0 },
        { "|", "", 1, "7ff8000000000000", 1, 1 },
        { "|", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "|", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "|", "", 0, "7ff8000000000000", 0, 0 },
        { "|", "", 1, "7ff8000000000000", 1, 1 },
        { "|", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "|", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c", "a", 0, "0", 1, -1 },
        { "0#a|1#b|2#c", "a", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c", "b", 0, "3ff0000000000000", 1, -1 },
        { "0#a|1#b|2#c", "b", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c", "c", 0, "4000000000000000", 1, -1 },
        { "0#a|1#b|2#c", "c", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|2#c", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c", "", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|2#c", "", 1, "7ff8000000000000", 1, 1 },
        { "0#a|1#b|2#c", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#a|1#b|2#c", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.0001#b|10000#c", "a", 0, "0", 1, -1 },
        { "0#a|0.0001#b|10000#c", "a", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.0001#b|10000#c", "b", 0, "3f1a36e2eb1c432d", 1, -1 },
        { "0#a|0.0001#b|10000#c", "b", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.0001#b|10000#c", "c", 0, "40c3880000000000", 1, -1 },
        { "0#a|0.0001#b|10000#c", "c", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.0001#b|10000#c", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#a|0.0001#b|10000#c", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.0001#b|10000#c", "", 0, "7ff8000000000000", 0, 0 },
        { "0#a|0.0001#b|10000#c", "", 1, "7ff8000000000000", 1, 1 },
        { "0#a|0.0001#b|10000#c", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#a|0.0001#b|10000#c", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|-0.5#halfneg|0#zero", "neg", 0, "bff0000000000000", 3, -1 },
        { "-1#neg|-0.5#halfneg|0#zero", "neg", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|-0.5#halfneg|0#zero", "halfneg", 0, "bfe0000000000000", 7, -1 },
        { "-1#neg|-0.5#halfneg|0#zero", "halfneg", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|-0.5#halfneg|0#zero", "zero", 0, "0", 4, -1 },
        { "-1#neg|-0.5#halfneg|0#zero", "zero", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|-0.5#halfneg|0#zero", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "-1#neg|-0.5#halfneg|0#zero", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|-0.5#halfneg|0#zero", "", 0, "7ff8000000000000", 0, 0 },
        { "-1#neg|-0.5#halfneg|0#zero", "", 1, "7ff8000000000000", 1, 1 },
        { "-1#neg|-0.5#halfneg|0#zero", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "-1#neg|-0.5#halfneg|0#zero", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#'it''s'|1#one", "it's", 0, "0", 4, -1 },
        { "0#'it''s'|1#one", "it's", 1, "7ff8000000000000", 1, 1 },
        { "0#'it''s'|1#one", "one", 0, "3ff0000000000000", 3, -1 },
        { "0#'it''s'|1#one", "one", 1, "7ff8000000000000", 1, 1 },
        { "0#'it''s'|1#one", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#'it''s'|1#one", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#'it''s'|1#one", "", 0, "7ff8000000000000", 0, 0 },
        { "0#'it''s'|1#one", "", 1, "7ff8000000000000", 1, 1 },
        { "0#'it''s'|1#one", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#'it''s'|1#one", "no such text at all", 1, "7ff8000000000000", 1, 1 },
        { "0#\u221e|1#one", "\u221e", 0, "0", 1, -1 },
        { "0#\u221e|1#one", "\u221e", 1, "7ff8000000000000", 1, 1 },
        { "0#\u221e|1#one", "one", 0, "3ff0000000000000", 3, -1 },
        { "0#\u221e|1#one", "one", 1, "7ff8000000000000", 1, 1 },
        { "0#\u221e|1#one", "zzz", 0, "7ff8000000000000", 0, 0 },
        { "0#\u221e|1#one", "zzz", 1, "7ff8000000000000", 1, 1 },
        { "0#\u221e|1#one", "", 0, "7ff8000000000000", 0, 0 },
        { "0#\u221e|1#one", "", 1, "7ff8000000000000", 1, 1 },
        { "0#\u221e|1#one", "no such text at all", 0, "7ff8000000000000", 0, 0 },
        { "0#\u221e|1#one", "no such text at all", 1, "7ff8000000000000", 1, 1 },
    };

    for (const auto& c : CASES) {
        AutoPtr<IChoiceFormat> format = NewChoiceFormat(c.pattern);
        EXPECT_TRUE(format != nullptr) << c.pattern;
        if (format == nullptr) continue;

        AutoPtr<INumberFormat> numberFormat = INumberFormat::Probe(format);
        EXPECT_TRUE(numberFormat != nullptr) << c.pattern;

        AutoPtr<IParsePosition> position;
        EXPECT_EQ(NOERROR, CParsePosition::New(c.from, IID_IParsePosition,
                (IInterface**)&position));

        AutoPtr<INumber> number;
        ECode ec = numberFormat->Parse(String(c.text), position, number);
        if (c.number[0] == '!') {
            EXPECT_TRUE(FAILED(ec)) << c.pattern << " " << c.text;
            continue;
        }
        EXPECT_EQ(NOERROR, ec) << c.pattern << " " << c.text;

        String read;
        if (number == nullptr) {
            read = String("null");
        }
        else {
            Double value = 0;
            EXPECT_EQ(NOERROR, number->DoubleValue(value));
            read = BitsOf(value);
        }
        EXPECT_STREQ(c.number, read.string()) << c.pattern << " " << c.text;

        Integer index = -1;
        EXPECT_EQ(NOERROR, position->GetIndex(index));
        EXPECT_EQ(c.index, index) << c.pattern << " " << c.text;

        Integer errorIndex = -1;
        EXPECT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
        EXPECT_EQ(c.errorIndex, errorIndex) << c.pattern << " " << c.text;
    }
}

/**
 * The numbers that stand next to the one given: the least one greater than it,
 * the greatest one less than it, and both of those again when told which way
 * to go. A number that is not a number is answered with itself, and nothing at
 * all is answered with the least number greater than nothing - or the greatest
 * one less than it, when that is what was asked for.
 *
 * These are the statics of java.text.ChoiceFormat, given out on the interface
 * this library sets aside for the statics of a coclass.
 */
TEST(ChoiceFormatTest, TheNumbersThatStandNextToTheOneGiven)
{
    struct {
        const char* number;
        const char* greater;
        const char* less;
        const char* askedForLess;
        const char* askedForGreater;
    }
     CASES[] = {
        { "0", "1", "8000000000000001", "8000000000000001", "1" },
        { "8000000000000000", "1", "8000000000000001", "8000000000000001", "1" },
        { "3ff0000000000000", "3ff0000000000001", "3fefffffffffffff", "3fefffffffffffff", "3ff0000000000001" },
        { "bff0000000000000", "bfefffffffffffff", "bff0000000000001", "bff0000000000001", "bfefffffffffffff" },
        { "7ff8000000000000", "7ff8000000000000", "7ff8000000000000", "7ff8000000000000", "7ff8000000000000" },
        { "7ff0000000000000", "7ff0000000000000", "7fefffffffffffff", "7fefffffffffffff", "7ff0000000000000" },
        { "fff0000000000000", "ffefffffffffffff", "fff0000000000000", "fff0000000000000", "ffefffffffffffff" },
        { "7fefffffffffffff", "7ff0000000000000", "7feffffffffffffe", "7feffffffffffffe", "7ff0000000000000" },
        { "ffefffffffffffff", "ffeffffffffffffe", "fff0000000000000", "fff0000000000000", "ffeffffffffffffe" },
        { "1", "2", "0", "0", "2" },
        { "10000000000000", "10000000000001", "fffffffffffff", "fffffffffffff", "10000000000001" },
        { "1", "2", "0", "0", "2" },
        { "3fb999999999999a", "3fb999999999999b", "3fb9999999999999", "3fb9999999999999", "3fb999999999999b" },
        { "bfb999999999999a", "bfb9999999999999", "bfb999999999999b", "bfb999999999999b", "bfb9999999999999" },
        { "7e37e43c8800759c", "7e37e43c8800759d", "7e37e43c8800759b", "7e37e43c8800759b", "7e37e43c8800759d" },
        { "fe37e43c8800759c", "fe37e43c8800759b", "fe37e43c8800759d", "fe37e43c8800759d", "fe37e43c8800759b" },
        { "4008000000000000", "4008000000000001", "4007ffffffffffff", "4007ffffffffffff", "4008000000000001" },
        { "c008000000000000", "c007ffffffffffff", "c008000000000001", "c008000000000001", "c007ffffffffffff" },
        { "4330000000000000", "4330000000000001", "432fffffffffffff", "432fffffffffffff", "4330000000000001" },
        { "7fefffffffffffff", "7ff0000000000000", "7feffffffffffffe", "7feffffffffffffe", "7ff0000000000000" },
        { "1", "2", "0", "0", "2" },
        { "8000000000000001", "8000000000000000", "8000000000000002", "8000000000000002", "8000000000000000" },
        { "2", "3", "1", "1", "3" },
        { "4059000000000000", "4059000000000001", "4058ffffffffffff", "4058ffffffffffff", "4059000000000001" },
        { "c059000000000000", "c058ffffffffffff", "c059000000000001", "c059000000000001", "c058ffffffffffff" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IChoiceFormat> format = NewChoiceFormat("0#no|1#one");
        EXPECT_TRUE(format != nullptr);

        AutoPtr<como::text::ChoiceFormatStatic::Class> statics =
                como::text::ChoiceFormatStatic::Class::Probe(format);
        EXPECT_TRUE(statics != nullptr);

        Double greater = 0, less = 0, asAsked = 0;
        EXPECT_EQ(NOERROR, statics->NextDouble(NumberOf(c.number), greater));
        EXPECT_STREQ(c.greater, BitsOf(greater).string()) << c.number;

        EXPECT_EQ(NOERROR, statics->PreviousDouble(NumberOf(c.number), less));
        EXPECT_STREQ(c.less, BitsOf(less).string()) << c.number;

        EXPECT_EQ(NOERROR, statics->NextDouble(
                NumberOf(c.number), false, asAsked));
        EXPECT_STREQ(c.askedForLess, BitsOf(asAsked).string()) << c.number;

        EXPECT_EQ(NOERROR, statics->NextDouble(
                NumberOf(c.number), true, asAsked));
        EXPECT_STREQ(c.askedForGreater, BitsOf(asAsked).string()) << c.number;
    }
}

/**
 * When two workings are the same working: when they pick between the same
 * limits and the same texts, and not otherwise.
 */
TEST(ChoiceFormatTest, WhichWorkingsAreTheSameWorking)
{
    struct {
        const char* one;
        const char* other;
        Boolean same;
    }
     CASES[] = {
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", true },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#a", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "1#one", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#none|1#one|2#many", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "-1#neg|0#zero|1#pos", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0<less|1#one", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0\u2264less|1#one", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#a|1#b|", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#'a|b'", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#''", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "\u221e#inf", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "-\u221e#ninf|0#zero", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "1e2#x|2e2#y", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0.5#half|1.5#onehalf", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "-5#m5|0#zero|5#p5", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#|1#x", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "100#a|200#b", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "|", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#a|1#b|2#c", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#a|0.0001#b|10000#c", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#'it''s'|1#one", false },
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", "0#\u221e|1#one", false },
        { "0#a", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#a", "0#a", true },
        { "0#a", "1#one", false },
        { "0#a", "0#none|1#one|2#many", false },
        { "0#a", "-1#neg|0#zero|1#pos", false },
        { "0#a", "0<less|1#one", false },
        { "0#a", "0\u2264less|1#one", false },
        { "0#a", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#a", "0#a|1#b|", false },
        { "0#a", "0#'a|b'", false },
        { "0#a", "0#''", false },
        { "0#a", "\u221e#inf", false },
        { "0#a", "-\u221e#ninf|0#zero", false },
        { "0#a", "1e2#x|2e2#y", false },
        { "0#a", "0.5#half|1.5#onehalf", false },
        { "0#a", "-5#m5|0#zero|5#p5", false },
        { "0#a", "0#|1#x", false },
        { "0#a", "0#", false },
        { "0#a", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#a", "100#a|200#b", false },
        { "0#a", "|", false },
        { "0#a", "0#a|1#b|2#c", false },
        { "0#a", "0#a|0.0001#b|10000#c", false },
        { "0#a", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#a", "0#'it''s'|1#one", false },
        { "0#a", "0#\u221e|1#one", false },
        { "1#one", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "1#one", "0#a", false },
        { "1#one", "1#one", true },
        { "1#one", "0#none|1#one|2#many", false },
        { "1#one", "-1#neg|0#zero|1#pos", false },
        { "1#one", "0<less|1#one", false },
        { "1#one", "0\u2264less|1#one", false },
        { "1#one", "0#a|0.5#b|1#c|1.5#d", false },
        { "1#one", "0#a|1#b|", false },
        { "1#one", "0#'a|b'", false },
        { "1#one", "0#''", false },
        { "1#one", "\u221e#inf", false },
        { "1#one", "-\u221e#ninf|0#zero", false },
        { "1#one", "1e2#x|2e2#y", false },
        { "1#one", "0.5#half|1.5#onehalf", false },
        { "1#one", "-5#m5|0#zero|5#p5", false },
        { "1#one", "0#|1#x", false },
        { "1#one", "0#", false },
        { "1#one", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "1#one", "100#a|200#b", false },
        { "1#one", "|", false },
        { "1#one", "0#a|1#b|2#c", false },
        { "1#one", "0#a|0.0001#b|10000#c", false },
        { "1#one", "-1#neg|-0.5#halfneg|0#zero", false },
        { "1#one", "0#'it''s'|1#one", false },
        { "1#one", "0#\u221e|1#one", false },
        { "0#none|1#one|2#many", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#none|1#one|2#many", "0#a", false },
        { "0#none|1#one|2#many", "1#one", false },
        { "0#none|1#one|2#many", "0#none|1#one|2#many", true },
        { "0#none|1#one|2#many", "-1#neg|0#zero|1#pos", false },
        { "0#none|1#one|2#many", "0<less|1#one", false },
        { "0#none|1#one|2#many", "0\u2264less|1#one", false },
        { "0#none|1#one|2#many", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#none|1#one|2#many", "0#a|1#b|", false },
        { "0#none|1#one|2#many", "0#'a|b'", false },
        { "0#none|1#one|2#many", "0#''", false },
        { "0#none|1#one|2#many", "\u221e#inf", false },
        { "0#none|1#one|2#many", "-\u221e#ninf|0#zero", false },
        { "0#none|1#one|2#many", "1e2#x|2e2#y", false },
        { "0#none|1#one|2#many", "0.5#half|1.5#onehalf", false },
        { "0#none|1#one|2#many", "-5#m5|0#zero|5#p5", false },
        { "0#none|1#one|2#many", "0#|1#x", false },
        { "0#none|1#one|2#many", "0#", false },
        { "0#none|1#one|2#many", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#none|1#one|2#many", "100#a|200#b", false },
        { "0#none|1#one|2#many", "|", false },
        { "0#none|1#one|2#many", "0#a|1#b|2#c", false },
        { "0#none|1#one|2#many", "0#a|0.0001#b|10000#c", false },
        { "0#none|1#one|2#many", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#none|1#one|2#many", "0#'it''s'|1#one", false },
        { "0#none|1#one|2#many", "0#\u221e|1#one", false },
        { "-1#neg|0#zero|1#pos", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "-1#neg|0#zero|1#pos", "0#a", false },
        { "-1#neg|0#zero|1#pos", "1#one", false },
        { "-1#neg|0#zero|1#pos", "0#none|1#one|2#many", false },
        { "-1#neg|0#zero|1#pos", "-1#neg|0#zero|1#pos", true },
        { "-1#neg|0#zero|1#pos", "0<less|1#one", false },
        { "-1#neg|0#zero|1#pos", "0\u2264less|1#one", false },
        { "-1#neg|0#zero|1#pos", "0#a|0.5#b|1#c|1.5#d", false },
        { "-1#neg|0#zero|1#pos", "0#a|1#b|", false },
        { "-1#neg|0#zero|1#pos", "0#'a|b'", false },
        { "-1#neg|0#zero|1#pos", "0#''", false },
        { "-1#neg|0#zero|1#pos", "\u221e#inf", false },
        { "-1#neg|0#zero|1#pos", "-\u221e#ninf|0#zero", false },
        { "-1#neg|0#zero|1#pos", "1e2#x|2e2#y", false },
        { "-1#neg|0#zero|1#pos", "0.5#half|1.5#onehalf", false },
        { "-1#neg|0#zero|1#pos", "-5#m5|0#zero|5#p5", false },
        { "-1#neg|0#zero|1#pos", "0#|1#x", false },
        { "-1#neg|0#zero|1#pos", "0#", false },
        { "-1#neg|0#zero|1#pos", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "-1#neg|0#zero|1#pos", "100#a|200#b", false },
        { "-1#neg|0#zero|1#pos", "|", false },
        { "-1#neg|0#zero|1#pos", "0#a|1#b|2#c", false },
        { "-1#neg|0#zero|1#pos", "0#a|0.0001#b|10000#c", false },
        { "-1#neg|0#zero|1#pos", "-1#neg|-0.5#halfneg|0#zero", false },
        { "-1#neg|0#zero|1#pos", "0#'it''s'|1#one", false },
        { "-1#neg|0#zero|1#pos", "0#\u221e|1#one", false },
        { "0<less|1#one", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0<less|1#one", "0#a", false },
        { "0<less|1#one", "1#one", false },
        { "0<less|1#one", "0#none|1#one|2#many", false },
        { "0<less|1#one", "-1#neg|0#zero|1#pos", false },
        { "0<less|1#one", "0<less|1#one", true },
        { "0<less|1#one", "0\u2264less|1#one", false },
        { "0<less|1#one", "0#a|0.5#b|1#c|1.5#d", false },
        { "0<less|1#one", "0#a|1#b|", false },
        { "0<less|1#one", "0#'a|b'", false },
        { "0<less|1#one", "0#''", false },
        { "0<less|1#one", "\u221e#inf", false },
        { "0<less|1#one", "-\u221e#ninf|0#zero", false },
        { "0<less|1#one", "1e2#x|2e2#y", false },
        { "0<less|1#one", "0.5#half|1.5#onehalf", false },
        { "0<less|1#one", "-5#m5|0#zero|5#p5", false },
        { "0<less|1#one", "0#|1#x", false },
        { "0<less|1#one", "0#", false },
        { "0<less|1#one", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0<less|1#one", "100#a|200#b", false },
        { "0<less|1#one", "|", false },
        { "0<less|1#one", "0#a|1#b|2#c", false },
        { "0<less|1#one", "0#a|0.0001#b|10000#c", false },
        { "0<less|1#one", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0<less|1#one", "0#'it''s'|1#one", false },
        { "0<less|1#one", "0#\u221e|1#one", false },
        { "0\u2264less|1#one", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0\u2264less|1#one", "0#a", false },
        { "0\u2264less|1#one", "1#one", false },
        { "0\u2264less|1#one", "0#none|1#one|2#many", false },
        { "0\u2264less|1#one", "-1#neg|0#zero|1#pos", false },
        { "0\u2264less|1#one", "0<less|1#one", false },
        { "0\u2264less|1#one", "0\u2264less|1#one", true },
        { "0\u2264less|1#one", "0#a|0.5#b|1#c|1.5#d", false },
        { "0\u2264less|1#one", "0#a|1#b|", false },
        { "0\u2264less|1#one", "0#'a|b'", false },
        { "0\u2264less|1#one", "0#''", false },
        { "0\u2264less|1#one", "\u221e#inf", false },
        { "0\u2264less|1#one", "-\u221e#ninf|0#zero", false },
        { "0\u2264less|1#one", "1e2#x|2e2#y", false },
        { "0\u2264less|1#one", "0.5#half|1.5#onehalf", false },
        { "0\u2264less|1#one", "-5#m5|0#zero|5#p5", false },
        { "0\u2264less|1#one", "0#|1#x", false },
        { "0\u2264less|1#one", "0#", false },
        { "0\u2264less|1#one", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0\u2264less|1#one", "100#a|200#b", false },
        { "0\u2264less|1#one", "|", false },
        { "0\u2264less|1#one", "0#a|1#b|2#c", false },
        { "0\u2264less|1#one", "0#a|0.0001#b|10000#c", false },
        { "0\u2264less|1#one", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0\u2264less|1#one", "0#'it''s'|1#one", false },
        { "0\u2264less|1#one", "0#\u221e|1#one", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#a", false },
        { "0#a|0.5#b|1#c|1.5#d", "1#one", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#none|1#one|2#many", false },
        { "0#a|0.5#b|1#c|1.5#d", "-1#neg|0#zero|1#pos", false },
        { "0#a|0.5#b|1#c|1.5#d", "0<less|1#one", false },
        { "0#a|0.5#b|1#c|1.5#d", "0\u2264less|1#one", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#a|0.5#b|1#c|1.5#d", true },
        { "0#a|0.5#b|1#c|1.5#d", "0#a|1#b|", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#'a|b'", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#''", false },
        { "0#a|0.5#b|1#c|1.5#d", "\u221e#inf", false },
        { "0#a|0.5#b|1#c|1.5#d", "-\u221e#ninf|0#zero", false },
        { "0#a|0.5#b|1#c|1.5#d", "1e2#x|2e2#y", false },
        { "0#a|0.5#b|1#c|1.5#d", "0.5#half|1.5#onehalf", false },
        { "0#a|0.5#b|1#c|1.5#d", "-5#m5|0#zero|5#p5", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#|1#x", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#a|0.5#b|1#c|1.5#d", "100#a|200#b", false },
        { "0#a|0.5#b|1#c|1.5#d", "|", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#a|1#b|2#c", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#a|0.0001#b|10000#c", false },
        { "0#a|0.5#b|1#c|1.5#d", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#'it''s'|1#one", false },
        { "0#a|0.5#b|1#c|1.5#d", "0#\u221e|1#one", false },
        { "0#a|1#b|", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#a|1#b|", "0#a", false },
        { "0#a|1#b|", "1#one", false },
        { "0#a|1#b|", "0#none|1#one|2#many", false },
        { "0#a|1#b|", "-1#neg|0#zero|1#pos", false },
        { "0#a|1#b|", "0<less|1#one", false },
        { "0#a|1#b|", "0\u2264less|1#one", false },
        { "0#a|1#b|", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#a|1#b|", "0#a|1#b|", true },
        { "0#a|1#b|", "0#'a|b'", false },
        { "0#a|1#b|", "0#''", false },
        { "0#a|1#b|", "\u221e#inf", false },
        { "0#a|1#b|", "-\u221e#ninf|0#zero", false },
        { "0#a|1#b|", "1e2#x|2e2#y", false },
        { "0#a|1#b|", "0.5#half|1.5#onehalf", false },
        { "0#a|1#b|", "-5#m5|0#zero|5#p5", false },
        { "0#a|1#b|", "0#|1#x", false },
        { "0#a|1#b|", "0#", false },
        { "0#a|1#b|", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#a|1#b|", "100#a|200#b", false },
        { "0#a|1#b|", "|", false },
        { "0#a|1#b|", "0#a|1#b|2#c", false },
        { "0#a|1#b|", "0#a|0.0001#b|10000#c", false },
        { "0#a|1#b|", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#a|1#b|", "0#'it''s'|1#one", false },
        { "0#a|1#b|", "0#\u221e|1#one", false },
        { "0#'a|b'", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#'a|b'", "0#a", false },
        { "0#'a|b'", "1#one", false },
        { "0#'a|b'", "0#none|1#one|2#many", false },
        { "0#'a|b'", "-1#neg|0#zero|1#pos", false },
        { "0#'a|b'", "0<less|1#one", false },
        { "0#'a|b'", "0\u2264less|1#one", false },
        { "0#'a|b'", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#'a|b'", "0#a|1#b|", false },
        { "0#'a|b'", "0#'a|b'", true },
        { "0#'a|b'", "0#''", false },
        { "0#'a|b'", "\u221e#inf", false },
        { "0#'a|b'", "-\u221e#ninf|0#zero", false },
        { "0#'a|b'", "1e2#x|2e2#y", false },
        { "0#'a|b'", "0.5#half|1.5#onehalf", false },
        { "0#'a|b'", "-5#m5|0#zero|5#p5", false },
        { "0#'a|b'", "0#|1#x", false },
        { "0#'a|b'", "0#", false },
        { "0#'a|b'", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#'a|b'", "100#a|200#b", false },
        { "0#'a|b'", "|", false },
        { "0#'a|b'", "0#a|1#b|2#c", false },
        { "0#'a|b'", "0#a|0.0001#b|10000#c", false },
        { "0#'a|b'", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#'a|b'", "0#'it''s'|1#one", false },
        { "0#'a|b'", "0#\u221e|1#one", false },
        { "0#''", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#''", "0#a", false },
        { "0#''", "1#one", false },
        { "0#''", "0#none|1#one|2#many", false },
        { "0#''", "-1#neg|0#zero|1#pos", false },
        { "0#''", "0<less|1#one", false },
        { "0#''", "0\u2264less|1#one", false },
        { "0#''", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#''", "0#a|1#b|", false },
        { "0#''", "0#'a|b'", false },
        { "0#''", "0#''", true },
        { "0#''", "\u221e#inf", false },
        { "0#''", "-\u221e#ninf|0#zero", false },
        { "0#''", "1e2#x|2e2#y", false },
        { "0#''", "0.5#half|1.5#onehalf", false },
        { "0#''", "-5#m5|0#zero|5#p5", false },
        { "0#''", "0#|1#x", false },
        { "0#''", "0#", false },
        { "0#''", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#''", "100#a|200#b", false },
        { "0#''", "|", false },
        { "0#''", "0#a|1#b|2#c", false },
        { "0#''", "0#a|0.0001#b|10000#c", false },
        { "0#''", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#''", "0#'it''s'|1#one", false },
        { "0#''", "0#\u221e|1#one", false },
        { "\u221e#inf", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "\u221e#inf", "0#a", false },
        { "\u221e#inf", "1#one", false },
        { "\u221e#inf", "0#none|1#one|2#many", false },
        { "\u221e#inf", "-1#neg|0#zero|1#pos", false },
        { "\u221e#inf", "0<less|1#one", false },
        { "\u221e#inf", "0\u2264less|1#one", false },
        { "\u221e#inf", "0#a|0.5#b|1#c|1.5#d", false },
        { "\u221e#inf", "0#a|1#b|", false },
        { "\u221e#inf", "0#'a|b'", false },
        { "\u221e#inf", "0#''", false },
        { "\u221e#inf", "\u221e#inf", true },
        { "\u221e#inf", "-\u221e#ninf|0#zero", false },
        { "\u221e#inf", "1e2#x|2e2#y", false },
        { "\u221e#inf", "0.5#half|1.5#onehalf", false },
        { "\u221e#inf", "-5#m5|0#zero|5#p5", false },
        { "\u221e#inf", "0#|1#x", false },
        { "\u221e#inf", "0#", false },
        { "\u221e#inf", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "\u221e#inf", "100#a|200#b", false },
        { "\u221e#inf", "|", false },
        { "\u221e#inf", "0#a|1#b|2#c", false },
        { "\u221e#inf", "0#a|0.0001#b|10000#c", false },
        { "\u221e#inf", "-1#neg|-0.5#halfneg|0#zero", false },
        { "\u221e#inf", "0#'it''s'|1#one", false },
        { "\u221e#inf", "0#\u221e|1#one", false },
        { "-\u221e#ninf|0#zero", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "-\u221e#ninf|0#zero", "0#a", false },
        { "-\u221e#ninf|0#zero", "1#one", false },
        { "-\u221e#ninf|0#zero", "0#none|1#one|2#many", false },
        { "-\u221e#ninf|0#zero", "-1#neg|0#zero|1#pos", false },
        { "-\u221e#ninf|0#zero", "0<less|1#one", false },
        { "-\u221e#ninf|0#zero", "0\u2264less|1#one", false },
        { "-\u221e#ninf|0#zero", "0#a|0.5#b|1#c|1.5#d", false },
        { "-\u221e#ninf|0#zero", "0#a|1#b|", false },
        { "-\u221e#ninf|0#zero", "0#'a|b'", false },
        { "-\u221e#ninf|0#zero", "0#''", false },
        { "-\u221e#ninf|0#zero", "\u221e#inf", false },
        { "-\u221e#ninf|0#zero", "-\u221e#ninf|0#zero", true },
        { "-\u221e#ninf|0#zero", "1e2#x|2e2#y", false },
        { "-\u221e#ninf|0#zero", "0.5#half|1.5#onehalf", false },
        { "-\u221e#ninf|0#zero", "-5#m5|0#zero|5#p5", false },
        { "-\u221e#ninf|0#zero", "0#|1#x", false },
        { "-\u221e#ninf|0#zero", "0#", false },
        { "-\u221e#ninf|0#zero", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "-\u221e#ninf|0#zero", "100#a|200#b", false },
        { "-\u221e#ninf|0#zero", "|", false },
        { "-\u221e#ninf|0#zero", "0#a|1#b|2#c", false },
        { "-\u221e#ninf|0#zero", "0#a|0.0001#b|10000#c", false },
        { "-\u221e#ninf|0#zero", "-1#neg|-0.5#halfneg|0#zero", false },
        { "-\u221e#ninf|0#zero", "0#'it''s'|1#one", false },
        { "-\u221e#ninf|0#zero", "0#\u221e|1#one", false },
        { "1e2#x|2e2#y", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "1e2#x|2e2#y", "0#a", false },
        { "1e2#x|2e2#y", "1#one", false },
        { "1e2#x|2e2#y", "0#none|1#one|2#many", false },
        { "1e2#x|2e2#y", "-1#neg|0#zero|1#pos", false },
        { "1e2#x|2e2#y", "0<less|1#one", false },
        { "1e2#x|2e2#y", "0\u2264less|1#one", false },
        { "1e2#x|2e2#y", "0#a|0.5#b|1#c|1.5#d", false },
        { "1e2#x|2e2#y", "0#a|1#b|", false },
        { "1e2#x|2e2#y", "0#'a|b'", false },
        { "1e2#x|2e2#y", "0#''", false },
        { "1e2#x|2e2#y", "\u221e#inf", false },
        { "1e2#x|2e2#y", "-\u221e#ninf|0#zero", false },
        { "1e2#x|2e2#y", "1e2#x|2e2#y", true },
        { "1e2#x|2e2#y", "0.5#half|1.5#onehalf", false },
        { "1e2#x|2e2#y", "-5#m5|0#zero|5#p5", false },
        { "1e2#x|2e2#y", "0#|1#x", false },
        { "1e2#x|2e2#y", "0#", false },
        { "1e2#x|2e2#y", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "1e2#x|2e2#y", "100#a|200#b", false },
        { "1e2#x|2e2#y", "|", false },
        { "1e2#x|2e2#y", "0#a|1#b|2#c", false },
        { "1e2#x|2e2#y", "0#a|0.0001#b|10000#c", false },
        { "1e2#x|2e2#y", "-1#neg|-0.5#halfneg|0#zero", false },
        { "1e2#x|2e2#y", "0#'it''s'|1#one", false },
        { "1e2#x|2e2#y", "0#\u221e|1#one", false },
        { "0.5#half|1.5#onehalf", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0.5#half|1.5#onehalf", "0#a", false },
        { "0.5#half|1.5#onehalf", "1#one", false },
        { "0.5#half|1.5#onehalf", "0#none|1#one|2#many", false },
        { "0.5#half|1.5#onehalf", "-1#neg|0#zero|1#pos", false },
        { "0.5#half|1.5#onehalf", "0<less|1#one", false },
        { "0.5#half|1.5#onehalf", "0\u2264less|1#one", false },
        { "0.5#half|1.5#onehalf", "0#a|0.5#b|1#c|1.5#d", false },
        { "0.5#half|1.5#onehalf", "0#a|1#b|", false },
        { "0.5#half|1.5#onehalf", "0#'a|b'", false },
        { "0.5#half|1.5#onehalf", "0#''", false },
        { "0.5#half|1.5#onehalf", "\u221e#inf", false },
        { "0.5#half|1.5#onehalf", "-\u221e#ninf|0#zero", false },
        { "0.5#half|1.5#onehalf", "1e2#x|2e2#y", false },
        { "0.5#half|1.5#onehalf", "0.5#half|1.5#onehalf", true },
        { "0.5#half|1.5#onehalf", "-5#m5|0#zero|5#p5", false },
        { "0.5#half|1.5#onehalf", "0#|1#x", false },
        { "0.5#half|1.5#onehalf", "0#", false },
        { "0.5#half|1.5#onehalf", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0.5#half|1.5#onehalf", "100#a|200#b", false },
        { "0.5#half|1.5#onehalf", "|", false },
        { "0.5#half|1.5#onehalf", "0#a|1#b|2#c", false },
        { "0.5#half|1.5#onehalf", "0#a|0.0001#b|10000#c", false },
        { "0.5#half|1.5#onehalf", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0.5#half|1.5#onehalf", "0#'it''s'|1#one", false },
        { "0.5#half|1.5#onehalf", "0#\u221e|1#one", false },
        { "-5#m5|0#zero|5#p5", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "-5#m5|0#zero|5#p5", "0#a", false },
        { "-5#m5|0#zero|5#p5", "1#one", false },
        { "-5#m5|0#zero|5#p5", "0#none|1#one|2#many", false },
        { "-5#m5|0#zero|5#p5", "-1#neg|0#zero|1#pos", false },
        { "-5#m5|0#zero|5#p5", "0<less|1#one", false },
        { "-5#m5|0#zero|5#p5", "0\u2264less|1#one", false },
        { "-5#m5|0#zero|5#p5", "0#a|0.5#b|1#c|1.5#d", false },
        { "-5#m5|0#zero|5#p5", "0#a|1#b|", false },
        { "-5#m5|0#zero|5#p5", "0#'a|b'", false },
        { "-5#m5|0#zero|5#p5", "0#''", false },
        { "-5#m5|0#zero|5#p5", "\u221e#inf", false },
        { "-5#m5|0#zero|5#p5", "-\u221e#ninf|0#zero", false },
        { "-5#m5|0#zero|5#p5", "1e2#x|2e2#y", false },
        { "-5#m5|0#zero|5#p5", "0.5#half|1.5#onehalf", false },
        { "-5#m5|0#zero|5#p5", "-5#m5|0#zero|5#p5", true },
        { "-5#m5|0#zero|5#p5", "0#|1#x", false },
        { "-5#m5|0#zero|5#p5", "0#", false },
        { "-5#m5|0#zero|5#p5", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "-5#m5|0#zero|5#p5", "100#a|200#b", false },
        { "-5#m5|0#zero|5#p5", "|", false },
        { "-5#m5|0#zero|5#p5", "0#a|1#b|2#c", false },
        { "-5#m5|0#zero|5#p5", "0#a|0.0001#b|10000#c", false },
        { "-5#m5|0#zero|5#p5", "-1#neg|-0.5#halfneg|0#zero", false },
        { "-5#m5|0#zero|5#p5", "0#'it''s'|1#one", false },
        { "-5#m5|0#zero|5#p5", "0#\u221e|1#one", false },
        { "0#|1#x", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#|1#x", "0#a", false },
        { "0#|1#x", "1#one", false },
        { "0#|1#x", "0#none|1#one|2#many", false },
        { "0#|1#x", "-1#neg|0#zero|1#pos", false },
        { "0#|1#x", "0<less|1#one", false },
        { "0#|1#x", "0\u2264less|1#one", false },
        { "0#|1#x", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#|1#x", "0#a|1#b|", false },
        { "0#|1#x", "0#'a|b'", false },
        { "0#|1#x", "0#''", false },
        { "0#|1#x", "\u221e#inf", false },
        { "0#|1#x", "-\u221e#ninf|0#zero", false },
        { "0#|1#x", "1e2#x|2e2#y", false },
        { "0#|1#x", "0.5#half|1.5#onehalf", false },
        { "0#|1#x", "-5#m5|0#zero|5#p5", false },
        { "0#|1#x", "0#|1#x", true },
        { "0#|1#x", "0#", false },
        { "0#|1#x", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#|1#x", "100#a|200#b", false },
        { "0#|1#x", "|", false },
        { "0#|1#x", "0#a|1#b|2#c", false },
        { "0#|1#x", "0#a|0.0001#b|10000#c", false },
        { "0#|1#x", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#|1#x", "0#'it''s'|1#one", false },
        { "0#|1#x", "0#\u221e|1#one", false },
        { "0#", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#", "0#a", false },
        { "0#", "1#one", false },
        { "0#", "0#none|1#one|2#many", false },
        { "0#", "-1#neg|0#zero|1#pos", false },
        { "0#", "0<less|1#one", false },
        { "0#", "0\u2264less|1#one", false },
        { "0#", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#", "0#a|1#b|", false },
        { "0#", "0#'a|b'", false },
        { "0#", "0#''", false },
        { "0#", "\u221e#inf", false },
        { "0#", "-\u221e#ninf|0#zero", false },
        { "0#", "1e2#x|2e2#y", false },
        { "0#", "0.5#half|1.5#onehalf", false },
        { "0#", "-5#m5|0#zero|5#p5", false },
        { "0#", "0#|1#x", false },
        { "0#", "0#", true },
        { "0#", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#", "100#a|200#b", false },
        { "0#", "|", true },
        { "0#", "0#a|1#b|2#c", false },
        { "0#", "0#a|0.0001#b|10000#c", false },
        { "0#", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#", "0#'it''s'|1#one", false },
        { "0#", "0#\u221e|1#one", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#a", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "1#one", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#none|1#one|2#many", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "-1#neg|0#zero|1#pos", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0<less|1#one", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0\u2264less|1#one", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#a|1#b|", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#'a|b'", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#''", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "\u221e#inf", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "-\u221e#ninf|0#zero", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "1e2#x|2e2#y", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0.5#half|1.5#onehalf", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "-5#m5|0#zero|5#p5", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#|1#x", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", true },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "100#a|200#b", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "|", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#a|1#b|2#c", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#a|0.0001#b|10000#c", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#'it''s'|1#one", false },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", "0#\u221e|1#one", false },
        { "100#a|200#b", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "100#a|200#b", "0#a", false },
        { "100#a|200#b", "1#one", false },
        { "100#a|200#b", "0#none|1#one|2#many", false },
        { "100#a|200#b", "-1#neg|0#zero|1#pos", false },
        { "100#a|200#b", "0<less|1#one", false },
        { "100#a|200#b", "0\u2264less|1#one", false },
        { "100#a|200#b", "0#a|0.5#b|1#c|1.5#d", false },
        { "100#a|200#b", "0#a|1#b|", false },
        { "100#a|200#b", "0#'a|b'", false },
        { "100#a|200#b", "0#''", false },
        { "100#a|200#b", "\u221e#inf", false },
        { "100#a|200#b", "-\u221e#ninf|0#zero", false },
        { "100#a|200#b", "1e2#x|2e2#y", false },
        { "100#a|200#b", "0.5#half|1.5#onehalf", false },
        { "100#a|200#b", "-5#m5|0#zero|5#p5", false },
        { "100#a|200#b", "0#|1#x", false },
        { "100#a|200#b", "0#", false },
        { "100#a|200#b", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "100#a|200#b", "100#a|200#b", true },
        { "100#a|200#b", "|", false },
        { "100#a|200#b", "0#a|1#b|2#c", false },
        { "100#a|200#b", "0#a|0.0001#b|10000#c", false },
        { "100#a|200#b", "-1#neg|-0.5#halfneg|0#zero", false },
        { "100#a|200#b", "0#'it''s'|1#one", false },
        { "100#a|200#b", "0#\u221e|1#one", false },
        { "|", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "|", "0#a", false },
        { "|", "1#one", false },
        { "|", "0#none|1#one|2#many", false },
        { "|", "-1#neg|0#zero|1#pos", false },
        { "|", "0<less|1#one", false },
        { "|", "0\u2264less|1#one", false },
        { "|", "0#a|0.5#b|1#c|1.5#d", false },
        { "|", "0#a|1#b|", false },
        { "|", "0#'a|b'", false },
        { "|", "0#''", false },
        { "|", "\u221e#inf", false },
        { "|", "-\u221e#ninf|0#zero", false },
        { "|", "1e2#x|2e2#y", false },
        { "|", "0.5#half|1.5#onehalf", false },
        { "|", "-5#m5|0#zero|5#p5", false },
        { "|", "0#|1#x", false },
        { "|", "0#", true },
        { "|", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "|", "100#a|200#b", false },
        { "|", "|", true },
        { "|", "0#a|1#b|2#c", false },
        { "|", "0#a|0.0001#b|10000#c", false },
        { "|", "-1#neg|-0.5#halfneg|0#zero", false },
        { "|", "0#'it''s'|1#one", false },
        { "|", "0#\u221e|1#one", false },
        { "0#a|1#b|2#c", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#a|1#b|2#c", "0#a", false },
        { "0#a|1#b|2#c", "1#one", false },
        { "0#a|1#b|2#c", "0#none|1#one|2#many", false },
        { "0#a|1#b|2#c", "-1#neg|0#zero|1#pos", false },
        { "0#a|1#b|2#c", "0<less|1#one", false },
        { "0#a|1#b|2#c", "0\u2264less|1#one", false },
        { "0#a|1#b|2#c", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#a|1#b|2#c", "0#a|1#b|", false },
        { "0#a|1#b|2#c", "0#'a|b'", false },
        { "0#a|1#b|2#c", "0#''", false },
        { "0#a|1#b|2#c", "\u221e#inf", false },
        { "0#a|1#b|2#c", "-\u221e#ninf|0#zero", false },
        { "0#a|1#b|2#c", "1e2#x|2e2#y", false },
        { "0#a|1#b|2#c", "0.5#half|1.5#onehalf", false },
        { "0#a|1#b|2#c", "-5#m5|0#zero|5#p5", false },
        { "0#a|1#b|2#c", "0#|1#x", false },
        { "0#a|1#b|2#c", "0#", false },
        { "0#a|1#b|2#c", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#a|1#b|2#c", "100#a|200#b", false },
        { "0#a|1#b|2#c", "|", false },
        { "0#a|1#b|2#c", "0#a|1#b|2#c", true },
        { "0#a|1#b|2#c", "0#a|0.0001#b|10000#c", false },
        { "0#a|1#b|2#c", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#a|1#b|2#c", "0#'it''s'|1#one", false },
        { "0#a|1#b|2#c", "0#\u221e|1#one", false },
        { "0#a|0.0001#b|10000#c", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#a|0.0001#b|10000#c", "0#a", false },
        { "0#a|0.0001#b|10000#c", "1#one", false },
        { "0#a|0.0001#b|10000#c", "0#none|1#one|2#many", false },
        { "0#a|0.0001#b|10000#c", "-1#neg|0#zero|1#pos", false },
        { "0#a|0.0001#b|10000#c", "0<less|1#one", false },
        { "0#a|0.0001#b|10000#c", "0\u2264less|1#one", false },
        { "0#a|0.0001#b|10000#c", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#a|0.0001#b|10000#c", "0#a|1#b|", false },
        { "0#a|0.0001#b|10000#c", "0#'a|b'", false },
        { "0#a|0.0001#b|10000#c", "0#''", false },
        { "0#a|0.0001#b|10000#c", "\u221e#inf", false },
        { "0#a|0.0001#b|10000#c", "-\u221e#ninf|0#zero", false },
        { "0#a|0.0001#b|10000#c", "1e2#x|2e2#y", false },
        { "0#a|0.0001#b|10000#c", "0.5#half|1.5#onehalf", false },
        { "0#a|0.0001#b|10000#c", "-5#m5|0#zero|5#p5", false },
        { "0#a|0.0001#b|10000#c", "0#|1#x", false },
        { "0#a|0.0001#b|10000#c", "0#", false },
        { "0#a|0.0001#b|10000#c", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#a|0.0001#b|10000#c", "100#a|200#b", false },
        { "0#a|0.0001#b|10000#c", "|", false },
        { "0#a|0.0001#b|10000#c", "0#a|1#b|2#c", false },
        { "0#a|0.0001#b|10000#c", "0#a|0.0001#b|10000#c", true },
        { "0#a|0.0001#b|10000#c", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#a|0.0001#b|10000#c", "0#'it''s'|1#one", false },
        { "0#a|0.0001#b|10000#c", "0#\u221e|1#one", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#a", false },
        { "-1#neg|-0.5#halfneg|0#zero", "1#one", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#none|1#one|2#many", false },
        { "-1#neg|-0.5#halfneg|0#zero", "-1#neg|0#zero|1#pos", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0<less|1#one", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0\u2264less|1#one", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#a|0.5#b|1#c|1.5#d", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#a|1#b|", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#'a|b'", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#''", false },
        { "-1#neg|-0.5#halfneg|0#zero", "\u221e#inf", false },
        { "-1#neg|-0.5#halfneg|0#zero", "-\u221e#ninf|0#zero", false },
        { "-1#neg|-0.5#halfneg|0#zero", "1e2#x|2e2#y", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0.5#half|1.5#onehalf", false },
        { "-1#neg|-0.5#halfneg|0#zero", "-5#m5|0#zero|5#p5", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#|1#x", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "-1#neg|-0.5#halfneg|0#zero", "100#a|200#b", false },
        { "-1#neg|-0.5#halfneg|0#zero", "|", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#a|1#b|2#c", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#a|0.0001#b|10000#c", false },
        { "-1#neg|-0.5#halfneg|0#zero", "-1#neg|-0.5#halfneg|0#zero", true },
        { "-1#neg|-0.5#halfneg|0#zero", "0#'it''s'|1#one", false },
        { "-1#neg|-0.5#halfneg|0#zero", "0#\u221e|1#one", false },
        { "0#'it''s'|1#one", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#'it''s'|1#one", "0#a", false },
        { "0#'it''s'|1#one", "1#one", false },
        { "0#'it''s'|1#one", "0#none|1#one|2#many", false },
        { "0#'it''s'|1#one", "-1#neg|0#zero|1#pos", false },
        { "0#'it''s'|1#one", "0<less|1#one", false },
        { "0#'it''s'|1#one", "0\u2264less|1#one", false },
        { "0#'it''s'|1#one", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#'it''s'|1#one", "0#a|1#b|", false },
        { "0#'it''s'|1#one", "0#'a|b'", false },
        { "0#'it''s'|1#one", "0#''", false },
        { "0#'it''s'|1#one", "\u221e#inf", false },
        { "0#'it''s'|1#one", "-\u221e#ninf|0#zero", false },
        { "0#'it''s'|1#one", "1e2#x|2e2#y", false },
        { "0#'it''s'|1#one", "0.5#half|1.5#onehalf", false },
        { "0#'it''s'|1#one", "-5#m5|0#zero|5#p5", false },
        { "0#'it''s'|1#one", "0#|1#x", false },
        { "0#'it''s'|1#one", "0#", false },
        { "0#'it''s'|1#one", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#'it''s'|1#one", "100#a|200#b", false },
        { "0#'it''s'|1#one", "|", false },
        { "0#'it''s'|1#one", "0#a|1#b|2#c", false },
        { "0#'it''s'|1#one", "0#a|0.0001#b|10000#c", false },
        { "0#'it''s'|1#one", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#'it''s'|1#one", "0#'it''s'|1#one", true },
        { "0#'it''s'|1#one", "0#\u221e|1#one", false },
        { "0#\u221e|1#one", "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", false },
        { "0#\u221e|1#one", "0#a", false },
        { "0#\u221e|1#one", "1#one", false },
        { "0#\u221e|1#one", "0#none|1#one|2#many", false },
        { "0#\u221e|1#one", "-1#neg|0#zero|1#pos", false },
        { "0#\u221e|1#one", "0<less|1#one", false },
        { "0#\u221e|1#one", "0\u2264less|1#one", false },
        { "0#\u221e|1#one", "0#a|0.5#b|1#c|1.5#d", false },
        { "0#\u221e|1#one", "0#a|1#b|", false },
        { "0#\u221e|1#one", "0#'a|b'", false },
        { "0#\u221e|1#one", "0#''", false },
        { "0#\u221e|1#one", "\u221e#inf", false },
        { "0#\u221e|1#one", "-\u221e#ninf|0#zero", false },
        { "0#\u221e|1#one", "1e2#x|2e2#y", false },
        { "0#\u221e|1#one", "0.5#half|1.5#onehalf", false },
        { "0#\u221e|1#one", "-5#m5|0#zero|5#p5", false },
        { "0#\u221e|1#one", "0#|1#x", false },
        { "0#\u221e|1#one", "0#", false },
        { "0#\u221e|1#one", "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", false },
        { "0#\u221e|1#one", "100#a|200#b", false },
        { "0#\u221e|1#one", "|", false },
        { "0#\u221e|1#one", "0#a|1#b|2#c", false },
        { "0#\u221e|1#one", "0#a|0.0001#b|10000#c", false },
        { "0#\u221e|1#one", "-1#neg|-0.5#halfneg|0#zero", false },
        { "0#\u221e|1#one", "0#'it''s'|1#one", false },
        { "0#\u221e|1#one", "0#\u221e|1#one", true },
    };

    for (const auto& c : CASES) {
        AutoPtr<IChoiceFormat> one = NewChoiceFormat(c.one);
        AutoPtr<IChoiceFormat> other = NewChoiceFormat(c.other);
        EXPECT_TRUE(one != nullptr) << c.one;
        EXPECT_TRUE(other != nullptr) << c.other;
        if ((one == nullptr) || (other == nullptr)) continue;

        Boolean same = false;
        EXPECT_EQ(NOERROR, IObject::Probe(one)->Equals(other, same));
        EXPECT_EQ(c.same ? true : false, same) << c.one << " / " << c.other;
    }
}

/**
 * The number of a working: how many limits it picks by, put together with the
 * number of its last text, the way java does it - a java int, which wraps.
 */
TEST(ChoiceFormatTest, TheNumberOfAWorking)
{
    struct {
        const char* pattern;
        Long hash;
    }
     CASES[] = {
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", 99684 },
        { "0#a", 96 },
        { "1#one", 110183 },
        { "0#none|1#one|2#many", 3343964 },
        { "-1#neg|0#zero|1#pos", 111191 },
        { "0<less|1#one", 110180 },
        { "0\u2264less|1#one", 110180 },
        { "0#a|0.5#b|1#c|1.5#d", 96 },
        { "0#a|1#b|", 96 },
        { "0#'a|b'", 97158 },
        { "0#''", 38 },
        { "\u221e#inf", 104416 },
        { "-\u221e#ninf|0#zero", 3735210 },
        { "1e2#x|2e2#y", 123 },
        { "0.5#half|1.5#onehalf", -1320629349 },
        { "-5#m5|0#zero|5#p5", 3526 },
        { "0#|1#x", 122 },
        { "0#", 1 },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", 96 },
        { "100#a|200#b", 96 },
        { "|", 1 },
        { "0#a|1#b|2#c", 96 },
        { "0#a|0.0001#b|10000#c", 96 },
        { "-1#neg|-0.5#halfneg|0#zero", 3735211 },
        { "0#'it''s'|1#one", 110180 },
        { "0#\u221e|1#one", 110180 },
    };

    for (const auto& c : CASES) {
        AutoPtr<IChoiceFormat> format = NewChoiceFormat(c.pattern);
        EXPECT_TRUE(format != nullptr) << c.pattern;
        if (format == nullptr) continue;

        Long hash = -1;
        EXPECT_EQ(NOERROR, IObject::Probe(format)->GetHashCode(hash));
        EXPECT_EQ(c.hash, hash) << c.pattern;
    }
}

/**
 * A copy of a working is the same working: the same limits and the same texts,
 * of its own, so that changing one of them leaves the other alone.
 */
TEST(ChoiceFormatTest, ACopyOfAWorkingIsTheSameWorking)
{
    struct {
        const char* pattern;
        Boolean same;
        const char* written;
    }
     CASES[] = {
        { "0#f0|1#f1|2#f2|3#f3|4#f4|5#f5|6#f6|7#f7|8#f8|9#f9|10#f10|11#f11|12#f12|13#f13|14#f14|15#f15|16#f16|17#f17|18#f18|19#f19|20#f20|21#f21|22#f22|23#f23|24#f24|25#f25|26#f26|27#f27|28#f28|29#f29|30#f30|31#f31|32#f32", true, "0.0#f0|1.0#f1|2.0#f2|3.0#f3|4.0#f4|5.0#f5|6.0#f6|7.0#f7|8.0#f8|9.0#f9|10.0#f10|11.0#f11|12.0#f12|13.0#f13|14.0#f14|15.0#f15|16.0#f16|17.0#f17|18.0#f18|19.0#f19|20.0#f20|21.0#f21|22.0#f22|23.0#f23|24.0#f24|25.0#f25|26.0#f26|27.0#f27|28.0#f28|29.0#f29|30.0#f30|31.0#f31|32.0#f32" },
        { "0#a", true, "0.0#a" },
        { "1#one", true, "1.0#one" },
        { "0#none|1#one|2#many", true, "0.0#none|1.0#one|2.0#many" },
        { "-1#neg|0#zero|1#pos", true, "-1.0#neg|0.0#zero|1.0#pos" },
        { "0<less|1#one", true, "0.0<less|1.0#one" },
        { "0\u2264less|1#one", true, "0.0#less|1.0#one" },
        { "0#a|0.5#b|1#c|1.5#d", true, "0.0#a|0.49999999999999994<b|1.0#c|1.4999999999999998<d" },
        { "0#a|1#b|", true, "0.0#a|1.0#b" },
        { "0#'a|b'", true, "0.0#'a|b'" },
        { "0#''", true, "0.0#''" },
        { "\u221e#inf", true, "\u221e<inf" },
        { "-\u221e#ninf|0#zero", true, "-\u221e<ninf|0.0#zero" },
        { "1e2#x|2e2#y", true, "100.0#x|200.0#y" },
        { "0.5#half|1.5#onehalf", true, "0.49999999999999994<half|1.4999999999999998<onehalf" },
        { "-5#m5|0#zero|5#p5", true, "-5.0#m5|0.0#zero|5.0#p5" },
        { "0#|1#x", true, "0.0#|1.0#x" },
        { "0#", true, "0.0#" },
        { "0#a|1#b|2#c|3#d|4#e|5#f|6#g|7#h|8#i|9#j|10#k", true, "0.0#a|1.0#b|2.0#c|3.0#d|4.0#e|5.0#f|6.0#g|7.0#h|8.0#i|9.0#j|10.0#k" },
        { "100#a|200#b", true, "100.0#a|200.0#b" },
        { "|", true, "0.0#" },
        { "0#a|1#b|2#c", true, "0.0#a|1.0#b|2.0#c" },
        { "0#a|0.0001#b|10000#c", true, "0.0#a|9.999999999999999E-5<b|10000.0#c" },
        { "-1#neg|-0.5#halfneg|0#zero", true, "-1.0#neg|-0.5000000000000001<halfneg|0.0#zero" },
        { "0#'it''s'|1#one", true, "0.0#it''s|1.0#one" },
        { "0#\u221e|1#one", true, "0.0#\u221e|1.0#one" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IChoiceFormat> format = NewChoiceFormat(c.pattern);
        EXPECT_TRUE(format != nullptr) << c.pattern;
        if (format == nullptr) continue;

        AutoPtr<IInterface> copy;
        EXPECT_EQ(NOERROR, ICloneable::Probe(format)->Clone(
                IID_IChoiceFormat, &copy)) << c.pattern;
        EXPECT_TRUE(copy != nullptr) << c.pattern;

        Boolean same = false;
        EXPECT_EQ(NOERROR, IObject::Probe(format)->Equals(copy, same));
        EXPECT_EQ(c.same ? true : false, same) << c.pattern;

        String written;
        EXPECT_EQ(NOERROR, IChoiceFormat::Probe(copy)->ToPattern(written));
        EXPECT_STREQ(c.written, written.string()) << c.pattern;
    }
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * Which refusal a pattern gets, and which patterns are no refusal at all: java
 * answers NumberFormatException when what stands where a limit belongs is not a
 * number, and IllegalArgumentException when the limits do not rise (or a limit
 * is missing). A pattern with no separator in it is read as no choice at all
 * rather than refused, and the infinities and the nothing are limits like any
 * other.
 */
TEST(ChoiceFormatTest, WhatIsRefusedAsWhat)
{
    struct {
        const char* pattern;
        ECode ec;
    }
    REFUSED[] = {
        { "a#b", como::core::E_NUMBER_FORMAT_EXCEPTION },
        { "'#'#hash", como::core::E_NUMBER_FORMAT_EXCEPTION },
        { "1#a|a#b", como::core::E_NUMBER_FORMAT_EXCEPTION },
        { " #a", como::core::E_NUMBER_FORMAT_EXCEPTION },
        { "'x'#y", como::core::E_NUMBER_FORMAT_EXCEPTION },
        { "0#a|0#b", E_ILLEGAL_ARGUMENT_EXCEPTION },
        { "2#a|1#b", E_ILLEGAL_ARGUMENT_EXCEPTION },
        { "#b", E_ILLEGAL_ARGUMENT_EXCEPTION }
    };

    for (Integer i = 0; i < (Integer)(sizeof(REFUSED) / sizeof(REFUSED[0])); i++) {
        AutoPtr<IChoiceFormat> made;
        ECode ec = CChoiceFormat::New(String(REFUSED[i].pattern), IID_IChoiceFormat,
                (IInterface**)&made);
        EXPECT_EQ(REFUSED[i].ec, ec) << REFUSED[i].pattern;
        EXPECT_TRUE(made == nullptr) << REFUSED[i].pattern;
    }

    struct {
        const char* pattern;
        Integer choices;
    }
    TAKEN[] = {
        { "1#a|2#b|c", 2 },
        { "1", 0 },
        { "", 0 },
        { "1e999#x", 1 },
        { "Infinity#x", 1 },
        { "-Infinity#x", 1 },
        { "NaN#x", 1 }
    };

    for (Integer i = 0; i < (Integer)(sizeof(TAKEN) / sizeof(TAKEN[0])); i++) {
        AutoPtr<IChoiceFormat> made;
        ECode ec = CChoiceFormat::New(String(TAKEN[i].pattern), IID_IChoiceFormat,
                (IInterface**)&made);
        ASSERT_EQ(NOERROR, ec) << TAKEN[i].pattern;
        ASSERT_TRUE(made != nullptr) << TAKEN[i].pattern;
        Array<Double>* limits = nullptr;
        ASSERT_EQ(NOERROR, made->GetLimits(&limits)) << TAKEN[i].pattern;
        ASSERT_TRUE(limits != nullptr) << TAKEN[i].pattern;
        EXPECT_EQ(TAKEN[i].choices, limits->GetLength()) << TAKEN[i].pattern;
        delete limits;
    }
}

