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
#include "como.text.CMessageFormat.h"
#include "como.text.CParsePosition.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.IFormat.h"
#include "como.text.IMessageFormat.h"
#include "como.text.IParsePosition.h"
#include "como.util.CLocale.h"
#include "como.util.ILocale.h"
#include <comosp.h>
#include <gtest/gtest.h>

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
using como::text::IID_IMessageFormat;
using como::text::IID_IParsePosition;
using como::text::IMessageFormat;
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
    ASSERT_EQ(NOERROR, format->Parse(
            String("There are 3 files on disk"), &results));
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
    ASSERT_EQ(NOERROR, format->Parse(
            String("Nothing here of the kind"), position, &results));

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
    ASSERT_EQ(NOERROR, format->GetFormatsByArgumentIndex(&formats));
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

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
