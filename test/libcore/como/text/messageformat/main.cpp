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

// CMessageFormat writes the things it is given into the places a text keeps
// for them: the pattern says there the first thing goes, there the second, and
// if it likes, how the thing is to be written out. The same pattern is read
// the other way about to pick the things back out of a text.
#include "como/core/CoreUtils.h"
#include "como.core.CStringBuffer.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuffer.h"
#include "como.text.CChoiceFormat.h"
#include "como/text/NumberFormatFactory.h"
#include "como.text.CMessageFormat.h"
#include "como.text.CParsePosition.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.IFormat.h"
#include "como.text.IMessageFormat.h"
#include "como.util.IMap.h"
#include "como.util.ISet.h"
#include "como.text.ICharacterIterator.h"
#include "como.text.IAttributedCharacterIterator.h"
#include "como.text.IParsePosition.h"
#include "como.util.CLocale.h"
#include "como.util.ILocale.h"
#include "como.text.CChoiceFormat.h"
#include "como.core.ILong.h"
#include "como.text.IDateFormat.h"
#include "como.text.INumberFormat.h"
#include "como.util.CDate.h"
#include "como.util.IDate.h"
#include "como/text/DateFormat.h"
#include "como/text/NumberFormat.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <stdlib.h>
#include "como.core.IDouble.h"
#include "como.core.IInteger.h"

using namespace como;
using como::core::CoreUtils;
using como::core::CStringBuffer;

using como::core::ICharSequence;
using como::core::IID_IStringBuffer;
using como::core::IStringBuffer;
using como::text::CChoiceFormat;
using como::text::CMessageFormat;
using como::text::CParsePosition;
using como::text::IChoiceFormat;
using como::text::IFormat;
using como::text::IID_IChoiceFormat;
using como::text::IID_IFormat;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::text::DateFormat;
using como::text::IDateFormat;
using como::text::INumberFormat;
using como::text::NumberFormat;
using como::util::CDate;
using como::util::IDate;
using como::util::IID_IDate;
using como::text::IID_IMessageFormat;
using como::text::IID_IParsePosition;
using como::text::IMessageFormat;
using como::util::IMap;
using como::util::ISet;
using como::text::ICharacterIterator;
using como::text::IAttributedCharacterIterator;
using como::text::NumberFormatFactory;
using como::text::IParsePosition;
using como::util::CLocale;
using como::util::IID_ILocale;
using como::util::ILocale;

static AutoPtr<IMessageFormat> NewMessageFormat(
    /* [in] */ const String& pattern)
{
    AutoPtr<IMessageFormat> format;
    EXPECT_EQ(NOERROR, CMessageFormat::New(
            pattern, IID_IMessageFormat, (IInterface**)&format));
    return format;
}

static AutoPtr<IStringBuffer> NewStringBuffer()
{
    AutoPtr<IStringBuffer> buffer;
    EXPECT_EQ(NOERROR, CStringBuffer::New(
            IID_IStringBuffer, (IInterface**)&buffer));
    return buffer;
}

TEST(MessageFormatTest, ConstructorKeepsThePattern)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(
            String("There are {0} files on {1}"));
    ASSERT_TRUE(format != nullptr);

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("There are {0} files on {1}", pattern.string());
}

TEST(MessageFormatTest, ApplyPatternRefusesWhatItCannotRead)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    // A mark that is opened and never closed
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, format->ApplyPattern(String("There are {0 files")));

    // A place that is named by something that is not a number
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, format->ApplyPattern(String("There are {x} files")));

    // A place that is named by a number before the first one
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, format->ApplyPattern(String("There are {-1} files")));

    // A way of writing that is not one of the ones known
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, format->ApplyPattern(String("There are {0,xyz} files")));

    // A pattern that can be read is taken in, and read back out as it was
    String pattern;
    EXPECT_EQ(NOERROR, format->ApplyPattern(String("On {1} there are {0} files")));
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));
    EXPECT_STREQ("On {1} there are {0} files", pattern.string());
}

TEST(MessageFormatTest, ApplyPatternRejectsAnUnclosedNestedPlaceholder)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    // The outer placeholder closes neither its nested placeholder nor itself.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            format->ApplyPattern(String("{0,choice,0#{1")));
}

TEST(MessageFormatTest, RejectedPatternDoesNotCorruptTheWorkingPattern)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            format->ApplyPattern(String("On {0} there are {1,unknown}")));

    Array<IInterface*> arguments = { CoreUtils::Box(String("3")) };
    AutoPtr<IStringBuffer> buffer = NewStringBuffer();
    ASSERT_TRUE(buffer != nullptr);
    ASSERT_EQ(NOERROR, format->Format(arguments, buffer, nullptr));

    String message;
    ASSERT_EQ(NOERROR, buffer->ToString(message));
    EXPECT_STREQ("There are 3 files", message.string());
}

TEST(MessageFormatTest, FormatWritesTheThingsIntoTheirPlaces)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(
            String("There are {0} files on {1}"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IStringBuffer> buffer = NewStringBuffer();
    ASSERT_TRUE(buffer != nullptr);

    Array<IInterface*> arguments = {
        CoreUtils::Box(String("3")),
        CoreUtils::Box(String("disk"))
    };
    ASSERT_EQ(NOERROR, format->Format(arguments, buffer, nullptr));

    String message;
    ASSERT_EQ(NOERROR, buffer->ToString(message));
    EXPECT_STREQ("There are 3 files on disk", message.string());

    // The same things may be written in the other order
    AutoPtr<IStringBuffer> anotherBuffer = NewStringBuffer();
    Array<IInterface*> reordered = {
        CoreUtils::Box(String("many")),
        CoreUtils::Box(String("the shelf"))
    };
    ASSERT_EQ(NOERROR, format->Format(reordered, anotherBuffer, nullptr));
    ASSERT_EQ(NOERROR, anotherBuffer->ToString(message));
    EXPECT_STREQ("There are many files on the shelf", message.string());
}

TEST(MessageFormatTest, ParsePicksTheThingsBackOut)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(
            String("There are {0} files on {1}"));
    ASSERT_TRUE(format != nullptr);

    Array<IInterface*> results;
    Array<IInterface*>* resultsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->Parse(
            String("There are 3 files on disk"), &resultsHeld));
            if (nullptr != resultsHeld) { results = *resultsHeld; delete resultsHeld; }
    ASSERT_TRUE(!results.IsNull());
    ASSERT_EQ(2, results.GetLength());
    EXPECT_STREQ("3", CoreUtils::Unbox(ICharSequence::Probe(results[0])).string());
    EXPECT_STREQ("disk", CoreUtils::Unbox(ICharSequence::Probe(results[1])).string());
}

TEST(MessageFormatTest, ParseSaysWhereItCouldNotGoOn)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(
            String("There are {0} files on {1}"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IParsePosition> position;
    ASSERT_EQ(NOERROR, CParsePosition::New(
            0, IID_IParsePosition, (IInterface**)&position));

    // A text that does not follow the pattern is not read
    Array<IInterface*> results;
    Array<IInterface*>* resultsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->Parse(
            String("Nothing here of the kind"), position, &resultsHeld));
            if (nullptr != resultsHeld) { results = *resultsHeld; delete resultsHeld; }

    Integer index = -1;
    ASSERT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(0, index);

    Integer errorIndex = 0;
    ASSERT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_EQ(0, errorIndex);
}

TEST(MessageFormatTest, ThePlaceCanBeGivenAWayOfWritingOfItsOwn)
{
    // The choice writes the word "files" out itself, so it is not in the text
    AutoPtr<IMessageFormat> format = NewMessageFormat(
            String("There are {0} on {1}"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IChoiceFormat> choiceFormat;
    ASSERT_EQ(NOERROR, CChoiceFormat::New(
            String("0#no files|1#one file|2#many files"),
            IID_IChoiceFormat, (IInterface**)&choiceFormat));

    AutoPtr<IFormat> argumentFormat = IFormat::Probe(choiceFormat);
    ASSERT_TRUE(argumentFormat != nullptr);

    EXPECT_EQ(NOERROR, format->SetFormatByArgumentIndex(0, argumentFormat));

    Array<IFormat*> formats;
    Array<IFormat*>* formatsHeld = nullptr;
    ASSERT_EQ(NOERROR, format->GetFormatsByArgumentIndex(&formatsHeld));
    if (nullptr != formatsHeld) { formats = *formatsHeld; delete formatsHeld; }
    ASSERT_LE(1, formats.GetLength());
    EXPECT_TRUE(IChoiceFormat::Probe(formats[0]) != nullptr);

    // The place is written out by the way of writing it was given
    AutoPtr<IStringBuffer> buffer = NewStringBuffer();
    Array<IInterface*> arguments = {
        CoreUtils::Box((Integer)2),
        CoreUtils::Box(String("disk"))
    };
    ASSERT_EQ(NOERROR, format->Format(arguments, buffer, nullptr));

    String message;
    ASSERT_EQ(NOERROR, buffer->ToString(message));
    EXPECT_STREQ("There are many files on disk", message.string());
}

TEST(MessageFormatTest, SetFormatRejectsAnIndexOutsideThePattern)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            format->SetFormat(-1, nullptr));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            format->SetFormat(1, nullptr));
}

TEST(MessageFormatTest, ParseRejectsAMissingPosition)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    Array<IInterface*> results;
    Array<IInterface*>* resultsHeld = nullptr;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            format->Parse(String("There are 3 files"), nullptr, &resultsHeld));
            if (nullptr != resultsHeld) { results = *resultsHeld; delete resultsHeld; }
}

TEST(MessageFormatTest, ParseObjectPropagatesAMissingPositionError)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IInterface> result;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            IFormat::Probe(format)->ParseObject(
                    String("There are 3 files"), nullptr, result));
}

TEST(MessageFormatTest, ParseObjectReturnsNullWhenTheTextDoesNotMatch)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IParsePosition> position;
    ASSERT_EQ(NOERROR, CParsePosition::New(
            0, IID_IParsePosition, (IInterface**)&position));
    AutoPtr<IInterface> result;
    ASSERT_EQ(NOERROR, IFormat::Probe(format)->ParseObject(
            String("not a matching message"), position, result));
    EXPECT_TRUE(result == nullptr);
}

TEST(MessageFormatTest, ThePlaceOfTheTextCanBeStated)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    // No place was asked for at first, the one the program runs in is taken
    AutoPtr<ILocale> atFirst;
    ASSERT_EQ(NOERROR, format->GetLocale(atFirst));
    EXPECT_TRUE(atFirst != nullptr);

    AutoPtr<ILocale> germany;
    ASSERT_EQ(NOERROR, CLocale::New(
            String("de"), String("DE"), IID_ILocale, (IInterface**)&germany));
    EXPECT_EQ(NOERROR, format->SetLocale(germany));

    AutoPtr<ILocale> actual;
    ASSERT_EQ(NOERROR, format->GetLocale(actual));
    EXPECT_TRUE(actual.Get() == germany.Get());
}

TEST(MessageFormatTest, EqualsComparesThePattern)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    AutoPtr<IMessageFormat> samePattern = NewMessageFormat(String("There are {0} files"));
    AutoPtr<IMessageFormat> otherPattern = NewMessageFormat(String("There is {0} file"));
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

TEST(MessageFormatTest, CloneKeepsThePatternAndLocale)
{
    AutoPtr<ILocale> locale;
    ASSERT_EQ(NOERROR, CLocale::New(
            String("en"), String("US"), IID_ILocale, (IInterface**)&locale));
    ASSERT_TRUE(locale != nullptr);

    AutoPtr<IMessageFormat> format;
    ASSERT_EQ(NOERROR, CMessageFormat::New(
            String("There are {0,number,integer} files"), locale,
            IID_IMessageFormat, (IInterface**)&format));

    AutoPtr<IMessageFormat> copy = IMessageFormat::Probe(
            CoreUtils::Clone(format, IID_IMessageFormat));
    ASSERT_TRUE(copy != nullptr);

    String pattern;
    ASSERT_EQ(NOERROR, copy->ToPattern(pattern));
    EXPECT_STREQ("There are {0,number,integer} files", pattern.string());

    AutoPtr<ILocale> copiedLocale;
    ASSERT_EQ(NOERROR, copy->GetLocale(copiedLocale));
    EXPECT_TRUE(locale.Get() == copiedLocale.Get());
}

TEST(MessageFormatTest, InterfacesAreProbeable)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("There are {0} files"));
    ASSERT_TRUE(format != nullptr);

    EXPECT_TRUE(IMessageFormat::Probe(format) != nullptr);
    EXPECT_TRUE(format->Probe(IID_IMessageFormat) != nullptr);
    EXPECT_TRUE(format->Probe(IID_IFormat) != nullptr);
    EXPECT_TRUE(IMessageFormat::Probe(nullptr) == nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(format)->ToString(desc));
    EXPECT_FALSE(desc.IsNull());
}

/* The time of the world that is neither before nor after the one the clocks
 * are set by, and the place whose words the tests ask for. */
static AutoPtr<IDate> NewEpochDate()
{
    AutoPtr<IDate> date;
    EXPECT_EQ(NOERROR, CDate::New(
            0LL, IID_IDate, (IInterface**)&date));
    return date;
}

static AutoPtr<ILocale> NewUsLocale()
{
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, CLocale::New(
            String("en"), String("US"), IID_ILocale, (IInterface**)&locale));
    return locale;
}

/* What one of the ready-made ways of writing a day makes of the time above,
 * in the place above. */
static String WrittenAsADay(
    /* [in] */ Integer style,
    /* [in] */ ILocale* locale,
    /* [in] */ IDate* date)
{
    AutoPtr<IDateFormat> format;
    EXPECT_EQ(NOERROR, DateFormat::GetDateInstance(style, locale, format));
    if (nullptr == format) {
        return String("");
    }
    String text;
    EXPECT_EQ(NOERROR, format->Format(date, text));
    return text;
}

/* What one of the ready-made ways of writing a clock makes of the time above,
 * in the place above. */
static String WrittenAsAClock(
    /* [in] */ Integer style,
    /* [in] */ ILocale* locale,
    /* [in] */ IDate* date)
{
    AutoPtr<IDateFormat> format;
    EXPECT_EQ(NOERROR, DateFormat::GetTimeInstance(style, locale, format));
    if (nullptr == format) {
        return String("");
    }
    String text;
    EXPECT_EQ(NOERROR, format->Format(date, text));
    return text;
}

/* What one of the ready-made ways of writing a number makes of the amount,
 * in the place above. */
static String WrittenAsANumber(
    /* [in] */ Integer kind,
    /* [in] */ ILocale* locale,
    /* [in] */ Long amount)
{
    AutoPtr<INumberFormat> format;
    switch (kind) {
        case 0:
            EXPECT_EQ(NOERROR, NumberFormat::NewInstance(locale, format));
            break;
        case 1:
            EXPECT_EQ(NOERROR, NumberFormat::NewIntegerInstance(locale, format));
            break;
        case 2:
            EXPECT_EQ(NOERROR, NumberFormat::NewPercentInstance(locale, format));
            break;
        default:
            EXPECT_EQ(NOERROR, NumberFormat::NewCurrencyInstance(locale, format));
            break;
    }
    if (nullptr == format) {
        return String("");
    }
    String text;
    EXPECT_EQ(NOERROR, format->Format(amount, text));
    return text;
}

/* Writes the things into the places the pattern keeps for them, and hands
 * back what was written. */
static String FormattedMessage(
    /* [in] */ IMessageFormat* format,
    /* [in] */ const Array<IInterface*>& arguments)
{
    AutoPtr<IStringBuffer> buffer = NewStringBuffer();
    if (nullptr == buffer) {
        return String("");
    }
    if (NOERROR != format->Format(arguments, buffer, nullptr)) {
        return String("");
    }
    String message;
    EXPECT_EQ(NOERROR, buffer->ToString(message));
    return message;
}

TEST(MessageFormatTest, TheDayAndTheClockAreEachWrittenByItsOwnWay)
{
    AutoPtr<ILocale> us = NewUsLocale();
    AutoPtr<IDate> date = NewEpochDate();
    ASSERT_TRUE(us != nullptr);
    ASSERT_TRUE(date != nullptr);

    Array<IInterface*> arguments = { date };

    struct KindCase {
        const char* pattern;
        Integer style;
    };

    // A place that asks for a day is written by the way of writing a day
    KindCase days[] = {
        { "{0,date}",        IDateFormat::DEFAULT },
        { "{0,date,short}",  IDateFormat::SHORT   },
        { "{0,date,medium}", IDateFormat::MEDIUM  },
        { "{0,date,long}",   IDateFormat::LONG    },
        { "{0,date,full}",   IDateFormat::FULL    },
    };
    for (const KindCase& c : days) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(
                String(c.pattern), us, IID_IMessageFormat, (IInterface**)&format));
        String wanted = WrittenAsADay(c.style, us, date);
        ASSERT_FALSE(wanted.IsEmpty()) << c.pattern;
        EXPECT_STREQ(wanted.string(), FormattedMessage(format, arguments).string())
                << c.pattern;
    }

    // A place that asks for a clock is written by the way of writing a clock
    KindCase clocks[] = {
        { "{0,time}",        IDateFormat::DEFAULT },
        { "{0,time,short}",  IDateFormat::SHORT   },
        { "{0,time,medium}", IDateFormat::MEDIUM  },
        { "{0,time,long}",   IDateFormat::LONG    },
        { "{0,time,full}",   IDateFormat::FULL    },
    };
    for (const KindCase& c : clocks) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(
                String(c.pattern), us, IID_IMessageFormat, (IInterface**)&format));
        String wanted = WrittenAsAClock(c.style, us, date);
        ASSERT_FALSE(wanted.IsEmpty()) << c.pattern;
        EXPECT_STREQ(wanted.string(), FormattedMessage(format, arguments).string())
                << c.pattern;

        // The one thing that is surely not asked for here is the day
        String notWanted = WrittenAsADay(c.style, us, date);
        if (!notWanted.Equals(wanted)) {
            EXPECT_STRNE(notWanted.string(), FormattedMessage(format, arguments).string())
                    << c.pattern;
        }
    }
}

TEST(MessageFormatTest, EveryPlaceIsGivenTheWayOfWritingMeantForIt)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("{0} and {1} and {2}"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IChoiceFormat> first, second, third;
    ASSERT_EQ(NOERROR, CChoiceFormat::New(
            String("0#nothing|1#one"), IID_IChoiceFormat, (IInterface**)&first));
    ASSERT_EQ(NOERROR, CChoiceFormat::New(
            String("0#nothing|1#two"), IID_IChoiceFormat, (IInterface**)&second));
    ASSERT_EQ(NOERROR, CChoiceFormat::New(
            String("0#nothing|1#three"), IID_IChoiceFormat, (IInterface**)&third));

    // The way of writing is handed over place by place, and every one of them
    // is to keep the one meant for it, the last as well as the first
    Array<IFormat*> byArgument = {
        IFormat::Probe(first), IFormat::Probe(second), IFormat::Probe(third)
    };
    EXPECT_EQ(NOERROR, format->SetFormatsByArgumentIndex(byArgument));

    Array<IFormat*> stored;
    Array<IFormat*>* storedHeld = nullptr;
    ASSERT_EQ(NOERROR, format->GetFormats(&storedHeld));
    if (nullptr != storedHeld) { stored = *storedHeld; delete storedHeld; }
    ASSERT_EQ(3, stored.GetLength());
    EXPECT_TRUE(stored[0] == byArgument[0]);
    EXPECT_TRUE(stored[1] == byArgument[1]);
    EXPECT_TRUE(stored[2] == byArgument[2]);

    // And each place is written out by the one it was given
    Array<IInterface*> arguments = {
        CoreUtils::Box((Integer)1),
        CoreUtils::Box((Integer)1),
        CoreUtils::Box((Integer)1)
    };
    EXPECT_STREQ("one and two and three", FormattedMessage(format, arguments).string());

    // A place that is not in the pattern at all is refused
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              format->SetFormat(3, IFormat::Probe(first)));
}

TEST(MessageFormatTest, TheWayOfWritingAnAmountComesBackOutOfThePattern)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("The sum is {0,number,#.##}"));
    ASSERT_TRUE(format != nullptr);

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));

    // The way of writing the amount comes back out whole, not as one letter
    // of it
    EXPECT_TRUE(pattern.IndexOf(String(",number,")) > 0) << pattern.string();
    EXPECT_TRUE(pattern.GetLength() > String("The sum is {0,number,}").GetLength())
            << pattern.string();

    // What is handed back out is to be read back in, and to write the amount
    // out in the same way
    AutoPtr<IMessageFormat> again = NewMessageFormat(pattern);
    ASSERT_TRUE(again != nullptr);

    Array<IInterface*> arguments = { CoreUtils::Box((Double)1234.5678) };
    EXPECT_STREQ("The sum is 1234.57", FormattedMessage(again, arguments).string());
}

TEST(MessageFormatTest, TheChoiceComesBackOutOfThePattern)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(
            String("There are {0,choice,0#no files|1#one file}"));
    ASSERT_TRUE(format != nullptr);

    String pattern;
    ASSERT_EQ(NOERROR, format->ToPattern(pattern));

    // What is handed back out is to be read back in, and to pick the same
    // words for the amount
    AutoPtr<IMessageFormat> again = NewMessageFormat(pattern);
    ASSERT_TRUE(again != nullptr);

    Array<IInterface*> arguments = { CoreUtils::Box((Integer)1) };
    EXPECT_STREQ("There are one file", FormattedMessage(again, arguments).string());
}

TEST(MessageFormatTest, WhatQuotesKeepBackIsWrittenAsItStands)
{
    // A brace that quotes keep back is not a place for a thing to go
    AutoPtr<IMessageFormat> quoted = NewMessageFormat(String("'{0}'"));
    ASSERT_TRUE(quoted != nullptr);

    Array<IInterface*> arguments = { CoreUtils::Box(String("three")) };
    EXPECT_STREQ("{0}", FormattedMessage(quoted, arguments).string());

    // And it comes back out of the pattern, kept back by quotes the way a
    // brace is kept back: the one that opens a place, not the one that closes
    // it
    String pattern;
    ASSERT_EQ(NOERROR, quoted->ToPattern(pattern));
    EXPECT_STREQ("'{'0}", pattern.string());

    // What comes back out is read back in as the text that was written out
    AutoPtr<IMessageFormat> again = NewMessageFormat(pattern);
    ASSERT_TRUE(again != nullptr);
    EXPECT_STREQ("{0}", FormattedMessage(again, arguments).string());

    // Two quotes stand for the one that is written out
    AutoPtr<IMessageFormat> doubled = NewMessageFormat(String("''"));
    ASSERT_TRUE(doubled != nullptr);
    EXPECT_STREQ("'", FormattedMessage(doubled, Array<IInterface*>()).string());

    String doubledPattern;
    ASSERT_EQ(NOERROR, doubled->ToPattern(doubledPattern));
    EXPECT_STREQ("''", doubledPattern.string());
}

TEST(MessageFormatTest, TheAmountIsWrittenTheWayItsKindIsWritten)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    Long amount = 1234567;

    const char* patterns[] = {
        "{0,number}", "{0,number,integer}", "{0,number,percent}", "{0,number,currency}"
    };
    for (Integer kind = 0; kind < 4; ++kind) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(
                String(patterns[kind]), us, IID_IMessageFormat, (IInterface**)&format));

        Array<IInterface*> arguments = { CoreUtils::Box(amount) };
        String wanted = WrittenAsANumber(kind, us, amount);
        ASSERT_FALSE(wanted.IsEmpty()) << patterns[kind];
        EXPECT_STREQ(wanted.string(), FormattedMessage(format, arguments).string())
                << patterns[kind];
    }
}

//--------------------------------------------------------------------------
// Held against the java.text.MessageFormat of Android's libcore: what every
// pattern writes, what every text is read as, what the pattern comes back as,
// what is handed out for each place, what a place can be given, and whether
// two workings are the same working. The answers are printed by
// /home/xilong/hd8t/tmp/jprobe/M23.java on this machine, which runs Android's
// own MessageFormat, compiled on its own from
// /home/xilong/Android80/libcore/ojluni/src/main/java/java/text/MessageFormat.java
// with three adaptations that touch nothing it writes: an Android only two
// argument exception constructor, the four helpers java.text.Format keeps for
// its subclasses, and the package private fields of ParsePosition. What fills
// the places is the NumberFormat, the DateFormat and the ChoiceFormat of the
// JDK it runs on, so a pattern that asks for a number or a day says in the
// pattern itself how it is to be written, and the place is always the US one.
// (harmony's MessageFormatTest: test_ConstructorLjava_lang_String,
// test_formatLjava_lang_Object, test_formatToCharacterIteratorLjava_lang_Object,
// test_parseLjava_lang_String, test_parseLjava_lang_StringLjava_text_ParsePosition,
// test_getFormats, test_getFormatsByArgumentIndex, test_setFormat,
// test_setFormatByArgumentIndex, test_toPattern, test_equalsLjava_lang_Object,
// test_hashCode and test_clone.)
//--------------------------------------------------------------------------

using como::core::IInteger;
using como::core::ILong;
using como::core::IDouble;
using como::text::E_PARSE_EXCEPTION;

/**
 * The things a pattern is given, written the way the truth file writes them:
 * i:5 is an Integer, l:5 a Long, d:1.5 a Double, s:abc a String, t:123 is a
 * Date that many milliseconds after the beginning of 1970, and n: is nothing
 * at all.
 */
static Array<IInterface*> ArgumentsFrom(
    /* [in] */ const char* encoded)
{
    if ('\0' == encoded[0]) {
        return Array<IInterface*>(0);
    }

    Integer count = 1;
    for (const char* p = encoded; *p != '\0'; p++) {
        if ('|' == *p) {
            count++;
        }
    }

    Array<IInterface*> args(count);
    String all(encoded);
    Integer start = 0;
    Integer at = 0;
    for (Integer i = 0; i <= all.GetLength(); i++) {
        if (i < all.GetLength() && all.GetChar(i) != '|') {
            continue;
        }

        String one = all.Substring(start, i);
        start = i + 1;
        String rest = one.GetLength() > 2 ? one.Substring(2) : String("");
        const char* text = rest.string();
        switch (one.GetChar(0)) {
            case 'i': {
                AutoPtr<IInteger> boxed =
                        CoreUtils::Box((Integer)strtoll(text, nullptr, 10));
                args.Set(at++, boxed.Get());
                break;
            }
            case 'l': {
                AutoPtr<ILong> boxed = CoreUtils::Box((Long)strtoll(text, nullptr, 10));
                args.Set(at++, boxed.Get());
                break;
            }
            case 'd': {
                AutoPtr<IDouble> boxed = CoreUtils::Box((Double)strtod(text, nullptr));
                args.Set(at++, boxed.Get());
                break;
            }
            case 's': {
                AutoPtr<ICharSequence> boxed = CoreUtils::Box(text);
                args.Set(at++, boxed.Get());
                break;
            }
            case 't': {
                AutoPtr<IDate> date;
                CDate::New(strtoll(text, nullptr, 10),
                        IID_IDate, (IInterface**)&date);
                args.Set(at++, date.Get());
                break;
            }
            default:
                args.Set(at++, nullptr);
                break;
        }
    }
    return args;
}

/**
 * One thing that came out of a reading, written the way the truth file writes
 * it: the kind of it, then what it holds.
 */
static String ValueOf(
    /* [in] */ IInterface* value)
{
    if (nullptr == value) {
        return String("null");
    }

    AutoPtr<ICharSequence> asText = ICharSequence::Probe(value);
    if (asText != nullptr) {
        String written;
        asText->ToString(written);
        return String("String:") + written;
    }

    String written;
    IObject::Probe(value)->ToString(written);
    if (IInteger::Probe(value) != nullptr) {
        return String("Integer:") + written;
    }
    if (ILong::Probe(value) != nullptr) {
        return String("Long:") + written;
    }
    if (IDouble::Probe(value) != nullptr) {
        return String("Double:") + written;
    }
    return String("?") + written;
}

/**
 * All that came out of a reading, written one after the other.
 */
static String ValuesOf(
    /* [in] */ Array<IInterface*>& values)
{
    String written("");
    for (Integer i = 0; i < values.GetLength(); i++) {
        if (i > 0) {
            written += String("|");
        }
        written += ValueOf(values[i]);
    }
    return written;
}

/**
 * What a way of writing is, in the word the truth file uses for it.
 */
static String KindOfFormat(
    /* [in] */ IFormat* format)
{
    if (nullptr == format) {
        return String("-");
    }
    if (IChoiceFormat::Probe(format) != nullptr) {
        return String("choice");
    }
    if (INumberFormat::Probe(format) != nullptr) {
        return String("number");
    }
    if (IDateFormat::Probe(format) != nullptr) {
        return String("date");
    }
    return String("other");
}

static String KindsOfFormats(
    /* [in] */ Array<IFormat*>& formats)
{
    String written("");
    for (Integer i = 0; i < formats.GetLength(); i++) {
        if (i > 0) {
            written += String(",");
        }
        written += KindOfFormat(formats[i]);
    }
    return written;
}

/**
 * Every pattern writes what Android's MessageFormat writes for it: the same
 * places, filled in the same order, with the quoted parts standing for
 * themselves and a place that is given nothing written as "null".
 */
TEST(MessageFormatTest, EveryPatternWritesWhatTheJavaOneWrites)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* pattern;
        const char* arguments;
        const char* written;
    }
     CASES[] = {
        { "noargs", "", "noargs" },
        { "{0}", "s:abc", "abc" },
        { "{0}", "i:5", "5" },
        { "{0}", "n:", "null" },
        { "{0}", "d:1.5", "1.5" },
        { "{0}", "l:123456789012", "123,456,789,012" },
        { "There are {0} files", "i:5", "There are 5 files" },
        { "{0}; {0}; {0}", "i:1", "1; 1; 1" },
        { "a{0}b", "s:x", "axb" },
        { "{1} {0}", "s:a|s:b", "b a" },
        { "{0} and {1}", "s:one|s:two", "one and two" },
        { "{1,number} {0}", "i:7|i:8", "8 7" },
        { "{0,number,#.##}", "d:1234.5678", "1234.57" },
        { "{0,number,#.##}", "d:1234.5", "1234.5" },
        { "{0,number,#,##}", "d:1234.5678", "12,35" },
        { "{0,number,#.0}", "d:1.0", "1.0" },
        { "{0,number,percent}", "d:0.456", "46%" },
        { "{0,number,integer}", "d:1234.56", "1,235" },
        { "{0,number,currency}", "d:1234.5", "$1,234.50" },
        { "{0,choice,0#none|1#one|1<many}", "i:0", "none" },
        { "{0,choice,0#none|1#one|1<many}", "i:1", "one" },
        { "{0,choice,0#none|1#one|1<many}", "i:3", "many" },
        { "{0,choice,-1#negative|0#zero|1#positive}", "i:-5", "negative" },
        { "a''b", "", "a'b" },
        { "'{'{0}'}'", "i:1", "{1}" },
        { "Don't", "", "Dont" },
        { "'{0}'", "i:1", "{0}" },
        { "'{0}' {1}", "i:1|s:x", "{0} x" },
        { "{0,date,yyyy-MM-dd}", "t:1234567890000", "2009-02-14" },
        { "{0,time,HH:mm:ss}", "t:1234567890000", "07:31:30" },
        { "{0,date,yyyy-MM-dd} {1,time,HH:mm:ss}", "t:1234567890000|t:0", "2009-02-14 08:00:00" },
        { "{0} {1}", "i:1", "1 {1}" },
        { "{0}-{1}-{2}", "s:a|s:b|s:c", "a-b-c" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.pattern), us,
                IID_IMessageFormat, (IInterface**)&format));

        Array<IInterface*> arguments = ArgumentsFrom(c.arguments);
        EXPECT_STREQ(c.written, FormattedMessage(format, arguments).string())
                << c.pattern;
    }
}

/**
 * What the pattern is comes back the way Android's MessageFormat puts it back,
 * and what it is holding for each place is handed out - once in the order the
 * places stand in the text, once in the order of the things they are given.
 */
TEST(MessageFormatTest, ThePatternAndWhatIsHeldForEachPlaceComeBackAsJavaPutsThem)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* pattern;
        const char* comesBackAs;
        Integer numberInOrder;
        const char* kindsInOrder;
        Integer numberByArgument;
        const char* kindsByArgument;
    }
     CASES[] = {
        { "{0}", "{0}", 1, "-", 1, "-" },
        { "{0,number}", "{0,number}", 1, "number", 1, "number" },
        { "{0,number,percent}", "{0,number,percent}", 1, "number", 1, "number" },
        { "{0,number,integer}", "{0,number,integer}", 1, "number", 1, "number" },
        { "{0,number,currency}", "{0,number,currency}", 1, "number", 1, "number" },
        { "{0,date}", "{0,date}", 1, "date", 1, "date" },
        { "{0,time}", "{0,time}", 1, "date", 1, "date" },
        { "{0,date,short}", "{0,date,short}", 1, "date", 1, "date" },
        { "{0,time,full}", "{0,time,full}", 1, "date", 1, "date" },
        { "{0,choice,0#none|1#one}", "{0,choice,0.0#none|1.0#one}", 1, "choice", 1, "choice" },
        { "a''b", "a''b", 0, "", 0, "" },
        { "'{'{0}", "'{'{0}", 1, "-", 1, "-" },
        { "{1} {0}", "{1} {0}", 2, "-,-", 2, "-,-" },
        { "{0}; {0}; {0}", "{0}; {0}; {0}", 3, "-,-,-", 1, "-" },
        { "noargs", "noargs", 0, "", 0, "" },
        { "{0,date,yyyy-MM-dd}", "{0,date,yyyy-MM-dd}", 1, "date", 1, "date" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.pattern), us,
                IID_IMessageFormat, (IInterface**)&format));

        String pattern;
        ASSERT_EQ(NOERROR, format->ToPattern(pattern));
        EXPECT_STREQ(c.comesBackAs, pattern.string()) << c.pattern;

        Array<IFormat*>* inOrder = nullptr;
        EXPECT_EQ(NOERROR, format->GetFormats(&inOrder));
        Array<IFormat*> formats;
        if (nullptr != inOrder) {
            formats = *inOrder;
            delete inOrder;
        }
        EXPECT_EQ(c.numberInOrder, formats.GetLength()) << c.pattern;
        EXPECT_STREQ(c.kindsInOrder, KindsOfFormats(formats).string())
                << c.pattern;

        Array<IFormat*>* byArgument = nullptr;
        EXPECT_EQ(NOERROR, format->GetFormatsByArgumentIndex(&byArgument));
        Array<IFormat*> byArgumentFormats;
        if (nullptr != byArgument) {
            byArgumentFormats = *byArgument;
            delete byArgument;
        }
        EXPECT_EQ(c.numberByArgument, byArgumentFormats.GetLength()) << c.pattern;
        EXPECT_STREQ(c.kindsByArgument, KindsOfFormats(byArgumentFormats).string())
                << c.pattern;
    }
}

/**
 * What is read out of a text is what Android's MessageFormat reads out of it:
 * the same things, of the same kinds (a number read through a plain place
 * comes out as text, one read through a number place comes out as a Long, and
 * what a choice place reads is the very next number above the limit it stood
 * on), and the reading stops and starts at the same place.
 */
TEST(MessageFormatTest, WhatIsReadOutOfATextIsWhatTheJavaOneReads)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* pattern;
        const char* text;
        const char* read;
        Boolean refused;
    }
     CASES[] = {
        { "There are {0} files", "There are 5 files", "String:5", false },
        { "{0}", "abc", "String:abc", false },
        { "{0,number,#.##}", "1234.57", "Double:1234.57", false },
        { "{0,number}", "1234", "Long:1234", false },
        { "a{0}b", "axyb", "String:xy", false },
        { "{1} {0}", "b a", "String:a|String:b", false },
        { "{0,choice,0#none|1#one|1<many}", "many", "Double:1.0000000000000002", false },
        { "{0,choice,0#none|1#one|1<many}", "none", "Double:0.0", false },
        { "noargs", "noargs", "", false },
        { "{0}x", "5y", "<ParseException>", true },
        { "{0}", "", "<ParseException>", true },
        { "{0,number,integer}", "1,235", "Long:1235", false },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.pattern), us,
                IID_IMessageFormat, (IInterface**)&format));

        Array<IInterface*>* resultsHeld = nullptr;
        ECode ec = format->Parse(String(c.text), &resultsHeld);
        if (c.refused) {
            // A text that does not follow the pattern is not read, and that is
            // said in the answer, not in an empty answer
            EXPECT_EQ(E_PARSE_EXCEPTION, ec) << c.pattern;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.pattern;
        Array<IInterface*> results;
        if (nullptr != resultsHeld) {
            results = *resultsHeld;
            delete resultsHeld;
        }
        EXPECT_STREQ(c.read, ValuesOf(results).string()) << c.pattern;
    }
}

TEST(MessageFormatTest, TheReadingStopsAndStartsWhereTheJavaOneStopsAndStarts)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* pattern;
        const char* text;
        const char* read;
        Boolean nothingRead;
        Integer index;
        Integer errorIndex;
    }
     CASES[] = {
        { "There are {0} files", "There are 5 files", "String:5", false, 17, -1 },
        { "{0}", "abc", "String:abc", false, 3, -1 },
        { "{0,number,#.##}", "1234.57", "Double:1234.57", false, 7, -1 },
        { "{0,number}", "1234", "Long:1234", false, 4, -1 },
        { "a{0}b", "axyb", "String:xy", false, 4, -1 },
        { "{1} {0}", "b a", "String:a|String:b", false, 3, -1 },
        { "{0,choice,0#none|1#one|1<many}", "many", "Double:1.0000000000000002", false, 4, -1 },
        { "{0,choice,0#none|1#one|1<many}", "none", "Double:0.0", false, 4, -1 },
        { "noargs", "noargs", "", false, 6, -1 },
        { "{0}x", "5y", "null", true, 0, 0 },
        { "{0}", "", "String:", false, 0, -1 },
        { "{0,number,integer}", "1,235", "Long:1235", false, 5, -1 },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.pattern), us,
                IID_IMessageFormat, (IInterface**)&format));

        AutoPtr<IParsePosition> position;
        ASSERT_EQ(NOERROR, CParsePosition::New(
                0, IID_IParsePosition, (IInterface**)&position));

        Array<IInterface*>* resultsHeld = nullptr;
        ASSERT_EQ(NOERROR, format->Parse(String(c.text), position, &resultsHeld));
        Array<IInterface*> results;
        if (nullptr != resultsHeld) {
            results = *resultsHeld;
            delete resultsHeld;
        }
        if (c.nothingRead) {
            // Nothing was read, and that is said by handing back an array
            // that is not there, not by an answer that is not NOERROR
            EXPECT_TRUE(results.IsNull()) << c.pattern;
        }
        else {
            EXPECT_STREQ(c.read, ValuesOf(results).string()) << c.pattern;
        }

        Integer index = -1;
        ASSERT_EQ(NOERROR, position->GetIndex(index));
        EXPECT_EQ(c.index, index) << c.pattern;

        Integer errorIndex = 0;
        ASSERT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
        EXPECT_EQ(c.errorIndex, errorIndex) << c.pattern;
    }
}

/**
 * A place can be given a way of writing of its own, either by the place it
 * stands in or by the number of the thing it is given, and what is written is
 * what Android's MessageFormat writes - a way of writing given by the number
 * follows the place wherever it stands.
 */
TEST(MessageFormatTest, APlaceIsGivenItsWayOfWritingByItsPlace)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* pattern;
        Integer place;
        const char* wayOfWriting;
        const char* arguments;
        const char* written;
    }
     CASES[] = {
        { "{0}", 0, "0#none|1#one|1<many", "i:1", "one" },
        { "{0}", 0, "0#none|1#one|1<many", "i:0", "none" },
        { "{0} {1}", 0, "0#none|1#one|1<many", "i:1|s:x", "one x" },
        { "{0} {1}", 1, "0#none|1#one|1<many", "s:x|i:1", "x one" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.pattern), us,
                IID_IMessageFormat, (IInterface**)&format));

        // Asked for by the face a place is given (IFormat), not by the face
        // of a choice: asking for one face and holding it by another leaves a
        // pointer that is not the thing it is held as
        AutoPtr<IFormat> way;
        ASSERT_EQ(NOERROR, CChoiceFormat::New(String(c.wayOfWriting),
                IID_IFormat, (IInterface**)&way));
        ASSERT_EQ(NOERROR, format->SetFormat(c.place, way));

        Array<IInterface*> arguments = ArgumentsFrom(c.arguments);
        EXPECT_STREQ(c.written, FormattedMessage(format, arguments).string())
                << c.pattern;
    }
}

TEST(MessageFormatTest, APlaceIsGivenItsWayOfWritingByTheThingItIsGiven)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* pattern;
        Integer thing;
        const char* wayOfWriting;
        const char* arguments;
        const char* written;
    }
     CASES[] = {
        { "{1} {0}", 1, "0#none|1#one|1<many", "s:a|i:1", "one a" },
        { "{1} {0}", 0, "0#none|1#one|1<many", "i:1|s:a", "a one" },
        { "{0,number,#.##}", 0, "0#none|1#one|1<many", "i:1", "one" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.pattern), us,
                IID_IMessageFormat, (IInterface**)&format));

        // Asked for by the face a place is given (IFormat), not by the face
        // of a choice: asking for one face and holding it by another leaves a
        // pointer that is not the thing it is held as
        AutoPtr<IFormat> way;
        ASSERT_EQ(NOERROR, CChoiceFormat::New(String(c.wayOfWriting),
                IID_IFormat, (IInterface**)&way));
        ASSERT_EQ(NOERROR, format->SetFormatByArgumentIndex(c.thing, way));

        Array<IInterface*> arguments = ArgumentsFrom(c.arguments);
        EXPECT_STREQ(c.written, FormattedMessage(format, arguments).string())
                << c.pattern;
    }
}

/**
 * Two workings of the same pattern are the same working and two of different
 * patterns are not, and the number a working answers is the one Android's
 * MessageFormat answers - which is the number of the text that is left when
 * the places are taken out of the pattern, not of the pattern as it was
 * written.
 */
TEST(MessageFormatTest, TwoWorkingsOfOnePatternAreTheSameWorking)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* one;
        const char* other;
        Boolean same;
    }
     CASES[] = {
        { "{0}", "{0}", true },
        { "{0}", "{1}", false },
        { "{0}", "noargs", false },
        { "{0,number}", "{0,number}", true },
        { "{0,number}", "{0}", false },
        { "a''b", "a''b", true },
        { "{0}; {0}", "{0}; {0}; {0}", false },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.one), us,
                IID_IMessageFormat, (IInterface**)&format));
        AutoPtr<IMessageFormat> other;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.other), us,
                IID_IMessageFormat, (IInterface**)&other));

        Boolean same = false;
        ASSERT_EQ(NOERROR, IObject::Probe(format)->Equals(other, same));
        EXPECT_EQ(c.same, same) << c.one << " against " << c.other;
    }
}

TEST(MessageFormatTest, TheNumberOfAWorkingIsTheOneTheJavaOneAnswers)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* pattern;
        Long hash;
    }
     CASES[] = {
        { "{0}", 0 },
        { "{1}", 0 },
        { "noargs", -1040247266 },
        { "{0,number}", 0 },
        { "a''b", 94524 },
        { "{0}; {0}; {0}", 1790282 },
        { "{0,choice,0#none|1#one}", 0 },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ASSERT_EQ(NOERROR, CMessageFormat::New(String(c.pattern), us,
                IID_IMessageFormat, (IInterface**)&format));

        Long hash = 0;
        ASSERT_EQ(NOERROR, IObject::Probe(format)->GetHashCode(hash));
        EXPECT_EQ(c.hash, hash) << c.pattern;
    }
}

/**
 * What is no pattern at all is refused: a place that is opened and never shut,
 * a kind of writing there is no such thing as, and a place numbered below the
 * first. A lone closing brace and a choice with one number in it are no
 * pattern either, but they are let through.
 */
TEST(MessageFormatTest, WhatIsNoPatternAtAllIsRefused)
{
    AutoPtr<ILocale> us = NewUsLocale();
    ASSERT_TRUE(us != nullptr);

    struct {
        const char* pattern;
        Boolean accepted;
    }
     CASES[] = {
        { "{0", false },
        { "}", true },
        { "{0,number,integer", false },
        { "Invalid {1,foobar} format descriptor!", false },
        { "{0,foobar}", false },
        { "{0,choice,1}", true },
        { "{", false },
        { "{0,number,#.##", false },
        { "{-1}", false },
    };

    for (const auto& c : CASES) {
        AutoPtr<IMessageFormat> format;
        ECode ec = CMessageFormat::New(String(c.pattern), us,
                IID_IMessageFormat, (IInterface**)&format);
        if (c.accepted) {
            EXPECT_EQ(NOERROR, ec) << c.pattern;
        }
        else {
            EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec) << c.pattern;
        }
    }
}


int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * What each place of the pattern is given to write with, when the pattern itself
 * does not say.
 *
 * java keeps one working per place and answers them in the order the places
 * appear, with nothing (null) where the pattern said nothing. A place may be
 * given one by its position, or all of them at once by the order the values come
 * in, and a position that the pattern does not have is taken and forgotten
 * rather than refused.
 *
 * The answers are those of JDK 17 (Locale.US).
 */
TEST(MessageFormatTest, WhatEachPlaceIsGivenToWriteWith)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("{0} {1} {2}"));
    ASSERT_TRUE(format != nullptr);

    // Three places, and none of them given anything of its own yet.
    Array<IFormat*>* held = nullptr;
    ASSERT_EQ(NOERROR, format->GetFormats(&held));
    ASSERT_TRUE(held != nullptr);
    Array<IFormat*> formats = *held;
    delete held;
    ASSERT_EQ(3, formats.GetLength());
    EXPECT_EQ(nullptr, formats[0]);

    // The second place is given the percent shape: half of something is written
    // as fifty percent, and the two other places are written as they were.
    AutoPtr<ILocale> us;
    ASSERT_EQ(NOERROR, CLocale::New(String("en"), String("US"), IID_ILocale,
                                    (IInterface**)&us));
    AutoPtr<INumberFormat> percent;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetPercentInstance(us, percent));
    ASSERT_TRUE(percent != nullptr);
    ASSERT_EQ(NOERROR, format->SetFormatByArgumentIndex(1, IFormat::Probe(percent)));

    held = nullptr;
    ASSERT_EQ(NOERROR, format->GetFormats(&held));
    ASSERT_TRUE(held != nullptr);
    formats = *held;
    delete held;
    ASSERT_EQ(3, formats.GetLength());
    EXPECT_TRUE(formats[1] != nullptr) << "the place was not given its shape";

    Array<IInterface*> arguments = {
        CoreUtils::Box(Integer(1)),
        CoreUtils::Box(Double(0.5)),
        CoreUtils::Box(Integer(3))
    };
    AutoPtr<IStringBuffer> buffer = NewStringBuffer();
    ASSERT_EQ(NOERROR, format->Format(arguments, buffer, nullptr));
    String message;
    ASSERT_EQ(NOERROR, buffer->ToString(message));
    EXPECT_STREQ("1 50% 3", message.string());

    // A position the pattern does not have is taken and forgotten, which is what
    // java does - not refused.
    EXPECT_EQ(NOERROR, format->SetFormatByArgumentIndex(9, IFormat::Probe(percent)));

    // All of them at once, by the order the values come in.
    AutoPtr<IMessageFormat> both = NewMessageFormat(String("{0} {1}"));
    ASSERT_TRUE(both != nullptr);
    Array<IFormat*> two(2);
    two.Set(0, IFormat::Probe(percent));
    two[1] = nullptr;
    ASSERT_EQ(NOERROR, both->SetFormats(two));

    held = nullptr;
    ASSERT_EQ(NOERROR, both->GetFormats(&held));
    ASSERT_TRUE(held != nullptr);
    Array<IFormat*> given = *held;
    delete held;
    ASSERT_EQ(2, given.GetLength());
    EXPECT_TRUE(given[0] != nullptr);
    EXPECT_EQ(nullptr, given[1]) << "a place given nothing is not the same as a place written plainly";

    Array<IInterface*> pair = {
        CoreUtils::Box(Double(0.25)),
        CoreUtils::Box(String("x"))
    };
    AutoPtr<IStringBuffer> pairBuffer = NewStringBuffer();
    ASSERT_EQ(NOERROR, both->Format(pair, pairBuffer, nullptr));
    ASSERT_EQ(NOERROR, pairBuffer->ToString(message));
    EXPECT_STREQ("25% x", message.string());
}

/**
 * What a written text is marked up with, part by part: every character the
 * working wrote carries the marks of that working (the parts of a number), and
 * inside a message each of them also carries the place of the pattern it went
 * into - java puts the order of the value there as the value of the mark.
 *
 * The answers are those of JDK 17 (Locale.US) for "{0} {1}" over (1234, "x"):
 * the text is "1,234 x", the five chars of the number carry two marks each (one
 * of them the place, whose value is the order 0), and neither the space nor the
 * string passed in carries anything.
 */
TEST(MessageFormatTest, WhatIsWrittenIsMarkedUpPartByPart)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("{0} {1}"));
    ASSERT_TRUE(format != nullptr);

    Array<IInterface*> arguments = {
        CoreUtils::Box(Integer(1234)),
        CoreUtils::Box(String("x"))
    };
    AutoPtr<IAttributedCharacterIterator> it;
    ASSERT_EQ(NOERROR, format->FormatToCharacterIterator(arguments, it));
    ASSERT_TRUE(it != nullptr) << "nothing was marked up";
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
    ASSERT_TRUE(cit != nullptr);

    // The text is what the pattern writes, char by char.
    Char c = 0;
    const Char kText[] = { U'1', U',', U'2', U'3', U'4', U' ', U'x' };
    for (Integer i = 0;  i < 7;  i++) {
        ASSERT_EQ(NOERROR, cit->SetIndex(i));
        ASSERT_EQ(NOERROR, cit->Current(c));
        EXPECT_EQ(kText[i], c) << "at place " << i;
    }

    // The marks each char carries, as java has them: the digits carry the part
    // of the number and the place of the pattern (two), the grouping separator
    // carries three, the space carries nothing, and the string passed in carries
    // only the place it went into.
    const Integer kMarks[] = { 2, 3, 2, 2, 2, 0, 1 };
    for (Integer i = 0;  i < 7;  i++) {
        ASSERT_EQ(NOERROR, cit->SetIndex(i));
        AutoPtr<IMap> marks;
        ASSERT_EQ(NOERROR, it->GetAttributes(marks));
        ASSERT_TRUE(marks != nullptr);
        Integer size = -1;
        ASSERT_EQ(NOERROR, marks->GetSize(size));
        EXPECT_EQ(kMarks[i], size) << "at place " << i;
    }
}

/**
 * A single value is not the array java's formatToCharacterIterator takes: java
 * casts it and fails, and this library refuses it with E_NULL_POINTER_EXCEPTION.
 * Both refuse it, so what is asked here is only that it is refused.
 */
TEST(MessageFormatTest, AValueThatIsNotAnArrayIsRefused)
{
    AutoPtr<IMessageFormat> format = NewMessageFormat(String("{0}"));
    ASSERT_TRUE(format != nullptr);

    AutoPtr<IAttributedCharacterIterator> it;
    EXPECT_TRUE(FAILED(format->FormatToCharacterIterator(
            CoreUtils::Box(Integer(1234)), it)))
            << "a single value was taken where java takes an array of them";
    EXPECT_TRUE(it == nullptr);
}

/**
 * A working of numbers marks up what it writes with the parts of a number: every
 * char of "1,234.5" carries at least one mark, which is java's answer as well.
 */
TEST(MessageFormatTest, WhatAWorkingOfNumbersMarksUp)
{
    AutoPtr<ILocale> us;
    ASSERT_EQ(NOERROR, CLocale::New(String("en"), String("US"), IID_ILocale,
                                    (IInterface**)&us));
    AutoPtr<INumberFormat> number;
    ASSERT_EQ(NOERROR, NumberFormatFactory::GetNumberInstance(us, number));
    ASSERT_TRUE(number != nullptr);

    AutoPtr<IAttributedCharacterIterator> it;
    ASSERT_EQ(NOERROR, IFormat::Probe(number)->FormatToCharacterIterator(
            CoreUtils::Box(Double(1234.5)), it));
    ASSERT_TRUE(it != nullptr) << "a number was written without any marks";

    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
    ASSERT_TRUE(cit != nullptr);
    for (Integer i = 0;  i < 7;  i++) {
        ASSERT_EQ(NOERROR, cit->SetIndex(i));
        AutoPtr<IMap> marks;
        ASSERT_EQ(NOERROR, it->GetAttributes(marks));
        ASSERT_TRUE(marks != nullptr);
        Integer size = -1;
        ASSERT_EQ(NOERROR, marks->GetSize(size));
        EXPECT_LT(0, size) << "at place " << i << " of 1,234.5";
    }
}

/**
 * What java answers of the corners of the pattern language, taken from a JDK
 * run one pattern at a time: a quote that holds nothing back, a lone quote at
 * the end, a place for a thing that was not given, and the number of a place
 * that is beyond what was handed in. The words are the same whether a pattern
 * is read for writing or for reading back.
 */
TEST(MessageFormatTest, WhatJavaAnswersOfTheCornersOfThePattern)
{
    struct {
        const char* pattern;
        Integer place;          // which argument, or -1 for none at all
        const char* written;
    }
    WRITTEN[] = {
        { "''", -1, "'" },
        { "'", -1, "" },
        { "a''b", -1, "a'b" },
        { "a'{0}b'c", 0, "a{0}bc" },
        { "x{0}y{0}z", 0, "xxyxz" },
        { "{0} {1}", 0, "x {1}" },
        { "{9}", 0, "{9}" }
    };

    for (Integer i = 0; i < (Integer)(sizeof(WRITTEN) / sizeof(WRITTEN[0])); i++) {
        AutoPtr<IMessageFormat> format = NewMessageFormat(String(WRITTEN[i].pattern));
        ASSERT_TRUE(format != nullptr) << WRITTEN[i].pattern;

        Array<IInterface*> arguments(1);
        if (WRITTEN[i].place >= 0) {
            arguments.Set(0, CoreUtils::Box(String("x")));
        }
        EXPECT_STREQ(WRITTEN[i].written, FormattedMessage(format, arguments).string())
                << WRITTEN[i].pattern;
    }

    // A choice picks by the number it is given, and the nothing falls where
    // java puts it: with the first words.
    struct {
        const char* pattern;
        Double number;
        const char* written;
    }
    CHOICES[] = {
        { "{0,choice,0#none|1#one|1<many}", 0.0, "none" },
        { "{0,choice,0#none|1#one|1<many}", 1.0, "one" },
        { "{0,choice,0#none|1#one|1<many}", 2.0, "many" },
        { "{0,choice,0#none|1#one|1<many}", IDouble::NaN, "none" }
    };

    for (Integer i = 0; i < (Integer)(sizeof(CHOICES) / sizeof(CHOICES[0])); i++) {
        AutoPtr<IMessageFormat> format = NewMessageFormat(String(CHOICES[i].pattern));
        ASSERT_TRUE(format != nullptr) << CHOICES[i].pattern;
        Array<IInterface*> arguments = { CoreUtils::Box(CHOICES[i].number) };
        EXPECT_STREQ(CHOICES[i].written, FormattedMessage(format, arguments).string())
                << CHOICES[i].pattern << " " << CHOICES[i].number;
    }

    // A place inside the words of a choice is a place like any other.
    AutoPtr<IMessageFormat> nested = NewMessageFormat(
            String("{0,choice,0#none|1#{1}}"));
    ASSERT_TRUE(nested != nullptr);
    Array<IInterface*> two = { CoreUtils::Box((Integer)1), CoreUtils::Box(String("deep")) };
    EXPECT_STREQ("deep", FormattedMessage(nested, two).string());

    // What is not a place at all is refused.
    const char* refused[] = { "{}", "{0", "{0,foo}", "{-1}" };
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IMessageFormat> made;
        ECode ec = CMessageFormat::New(String(refused[i]), IID_IMessageFormat,
                (IInterface**)&made);
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec) << refused[i];
        EXPECT_TRUE(made == nullptr) << refused[i];
    }

    // And what was read is written back with the quotes java writes.
    struct {
        const char* pattern;
        const char* writtenBack;
    }
    BACK[] = {
        { "'{0}'", "'{'0}" },
        { "''", "''" },
        { "a''b", "a''b" },
        { "{0,choice,0#none|1#one|1<many}", "{0,choice,0.0#none|1.0#one|1.0<many}" }
    };

    for (Integer i = 0; i < (Integer)(sizeof(BACK) / sizeof(BACK[0])); i++) {
        AutoPtr<IMessageFormat> format = NewMessageFormat(String(BACK[i].pattern));
        ASSERT_TRUE(format != nullptr) << BACK[i].pattern;
        String pattern;
        ASSERT_EQ(NOERROR, format->ToPattern(pattern)) << BACK[i].pattern;
        EXPECT_STREQ(BACK[i].writtenBack, pattern.string()) << BACK[i].pattern;
    }
}

