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
//
// The two readers whose characters are all in hand already - what a text holds
// and what an array holds - ported from harmony's StringReaderTest and
// CharArrayReaderTest. They share a contract, so they are asked the same
// questions in one binary: what comes out of them, what a mark takes reading
// back to, and what is refused once they are closed.
//=========================================================================

#include <gtest/gtest.h>
#include "como.io.CCharArrayReader.h"
#include "como.io.CStringReader.h"
#include "como.io.IReader.h"
#include <comoobj.h>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Char;
using como::Double;
using como::IInterface;
using como::Integer;
using como::Long;
using como::String;
using como::io::CCharArrayReader;
using como::io::CStringReader;
using como::io::IReader;
using como::io::IID_IReader;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace {

/** A reader over the text given. */
AutoPtr<IReader> AReaderOf(
    /* [in] */ const String& text)
{
    AutoPtr<IReader> reader;
    EXPECT_EQ(NOERROR, CStringReader::New(text, IID_IReader, (IInterface**)&reader));
    return reader;
}

/** A reader over the characters given. */
AutoPtr<IReader> AReaderOf(
    /* [in] */ const Array<Char>& chars,
    /* [in] */ Integer offset,
    /* [in] */ Integer length)
{
    AutoPtr<IReader> reader;
    EXPECT_EQ(NOERROR, CCharArrayReader::New(chars, offset, length, IID_IReader,
            (IInterface**)&reader));
    return reader;
}

/** Reads one character, answering it as a plain value. */
Integer ReadOne(
    /* [in] */ IReader* reader)
{
    Integer c = -2;
    EXPECT_EQ(NOERROR, reader->Read(c));
    return c;
}

}  // namespace

//-------------------------------------------------------------------------
// What a text is read out of.
//-------------------------------------------------------------------------

TEST(StringReaderTest, WhatIsReadComesOutUntilTheEnd)
{
    AutoPtr<IReader> reader = AReaderOf(String("abc"));
    ASSERT_TRUE(reader != nullptr);

    EXPECT_EQ((Integer)U'a', ReadOne(reader.Get()));
    EXPECT_EQ((Integer)U'b', ReadOne(reader.Get()));
    EXPECT_EQ((Integer)U'c', ReadOne(reader.Get()));
    // What is not there any more is answered as the end.
    EXPECT_EQ(-1, ReadOne(reader.Get()));
    EXPECT_EQ(-1, ReadOne(reader.Get()));
}

TEST(StringReaderTest, WhatIsReadIntoABufferFillsOnlyWhatThereIs)
{
    AutoPtr<IReader> reader = AReaderOf(String("abc"));
    Array<Char> buffer(5);
    Integer number = -2;

    // What is asked for goes in where it was asked to go.
    ASSERT_EQ(NOERROR, reader->Read(buffer, 1, 3, number));
    EXPECT_EQ(3, number);
    EXPECT_EQ((Char)U'a', buffer[1]);
    EXPECT_EQ((Char)U'b', buffer[2]);
    EXPECT_EQ((Char)U'c', buffer[3]);

    // Nothing more stands, and nothing asked for is answered as nothing read.
    ASSERT_EQ(NOERROR, reader->Read(buffer, 0, 5, number));
    EXPECT_EQ(-1, number);
    // A run of nothing is not a read at all.
    ASSERT_EQ(NOERROR, reader->Read(buffer, 0, 0, number));
    EXPECT_EQ(0, number);

    // A run that is not inside the buffer is refused before anything is read.
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reader->Read(buffer, -1, 1, number));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reader->Read(buffer, 0, 6, number));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reader->Read(buffer, 4, 2, number));
}

TEST(StringReaderTest, WhatIsSkippedIsNotRead)
{
    AutoPtr<IReader> reader = AReaderOf(String("abcdef"));

    Long skipped = -1;
    ASSERT_EQ(NOERROR, reader->Skip(2, skipped));
    EXPECT_EQ(2L, skipped);
    EXPECT_EQ((Integer)U'c', ReadOne(reader.Get()));

    // What is skipped past the end is what was there.
    ASSERT_EQ(NOERROR, reader->Skip(100, skipped));
    EXPECT_EQ(3L, skipped);
    EXPECT_EQ(-1, ReadOne(reader.Get()));

    // A skip of less than nothing is no skip, which is what java answers.
    AutoPtr<IReader> other = AReaderOf(String("xy"));
    ASSERT_EQ(NOERROR, other->Skip(-1, skipped));
    EXPECT_EQ(0L, skipped);
    EXPECT_EQ((Integer)U'x', ReadOne(other.Get()));
}

TEST(StringReaderTest, AMarkIsWhereReadingGoesBackTo)
{
    AutoPtr<IReader> reader = AReaderOf(String("abcdef"));

    Boolean supported = false;
    ASSERT_EQ(NOERROR, reader->IsMarkSupported(supported));
    EXPECT_TRUE(supported);

    ASSERT_EQ(NOERROR, reader->Mark(2));
    EXPECT_EQ((Integer)U'a', ReadOne(reader.Get()));
    EXPECT_EQ((Integer)U'b', ReadOne(reader.Get()));
    ASSERT_EQ(NOERROR, reader->Reset());
    // What was read after the mark is read again.
    EXPECT_EQ((Integer)U'a', ReadOne(reader.Get()));
    EXPECT_EQ((Integer)U'b', ReadOne(reader.Get()));

    // A mark of less than nothing is not a mark.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, reader->Mark(-1));

    Boolean ready = false;
    ASSERT_EQ(NOERROR, reader->IsReady(ready));
    EXPECT_TRUE(ready);
}

TEST(StringReaderTest, WhatIsClosedAnswersNoMore)
{
    AutoPtr<IReader> reader = AReaderOf(String("abc"));
    ASSERT_EQ(NOERROR, reader->Close());
    // Closing a reader shuts every door, and what is answered afterwards is
    // that it is shut.
    Integer c = 0;
    EXPECT_EQ(E_IO_EXCEPTION, reader->Read(c));
    Boolean ready = true;
    EXPECT_EQ(E_IO_EXCEPTION, reader->IsReady(ready));
    EXPECT_EQ(E_IO_EXCEPTION, reader->Reset());
    Long skipped = -1;
    EXPECT_EQ(E_IO_EXCEPTION, reader->Skip(1, skipped));
    // And closing it again is no error.
    EXPECT_EQ(NOERROR, reader->Close());
}

//-------------------------------------------------------------------------
// What an array of characters is read out of.
//-------------------------------------------------------------------------

TEST(CharArrayReaderTest, WhatStandsInTheArrayIsRead)
{
    Array<Char> chars(3);
    chars[0] = U'a';
    chars[1] = U'b';
    chars[2] = U'c';
    AutoPtr<IReader> reader = AReaderOf(chars, 0, 3);
    ASSERT_TRUE(reader != nullptr);

    EXPECT_EQ((Integer)U'a', ReadOne(reader.Get()));
    EXPECT_EQ((Integer)U'b', ReadOne(reader.Get()));
    EXPECT_EQ((Integer)U'c', ReadOne(reader.Get()));
    EXPECT_EQ(-1, ReadOne(reader.Get()));
}

TEST(CharArrayReaderTest, ARunOfTheArrayIsRead)
{
    Array<Char> chars(5);
    chars[0] = U'a';
    chars[1] = U'b';
    chars[2] = U'c';
    chars[3] = U'd';
    chars[4] = U'e';

    // What is asked for is the run from the place given.
    AutoPtr<IReader> middle = AReaderOf(chars, 1, 2);
    EXPECT_EQ((Integer)U'b', ReadOne(middle.Get()));
    EXPECT_EQ((Integer)U'c', ReadOne(middle.Get()));
    EXPECT_EQ(-1, ReadOne(middle.Get()));

    // A run that does not fit in the array is answered with the chars that do
    // stand - this is what this reader does and what its constructor says.
    AutoPtr<IReader> longer = AReaderOf(chars, 3, 100);
    EXPECT_EQ((Integer)U'd', ReadOne(longer.Get()));
    EXPECT_EQ((Integer)U'e', ReadOne(longer.Get()));
    EXPECT_EQ(-1, ReadOne(longer.Get()));

    // A run that is not a run at all is refused.
    AutoPtr<IReader> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CCharArrayReader::New(chars, -1, 1, IID_IReader, (IInterface**)&none));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CCharArrayReader::New(chars, 0, -1, IID_IReader, (IInterface**)&none));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CCharArrayReader::New(chars, 6, 1, IID_IReader, (IInterface**)&none));
}

TEST(CharArrayReaderTest, WhatIsSkippedMarkedAndClosed)
{
    Array<Char> chars(4);
    chars[0] = U'a';
    chars[1] = U'b';
    chars[2] = U'c';
    chars[3] = U'd';
    AutoPtr<IReader> reader = AReaderOf(chars, 0, 4);

    Long skipped = -1;
    ASSERT_EQ(NOERROR, reader->Skip(3, skipped));
    EXPECT_EQ(3L, skipped);
    EXPECT_EQ((Integer)U'd', ReadOne(reader.Get()));

    // What is marked is where the reading goes back to.
    ASSERT_EQ(NOERROR, reader->Reset());
    ASSERT_EQ(NOERROR, reader->Mark(1));
    EXPECT_EQ((Integer)U'a', ReadOne(reader.Get()));
    ASSERT_EQ(NOERROR, reader->Reset());
    EXPECT_EQ((Integer)U'a', ReadOne(reader.Get()));

    Boolean supported = false;
    ASSERT_EQ(NOERROR, reader->IsMarkSupported(supported));
    EXPECT_TRUE(supported);

    // And closing it shuts every door, as it does for a reader over a text.
    ASSERT_EQ(NOERROR, reader->Close());
    Integer c = 0;
    EXPECT_EQ(E_IO_EXCEPTION, reader->Read(c));
    EXPECT_EQ(E_IO_EXCEPTION, reader->Reset());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
