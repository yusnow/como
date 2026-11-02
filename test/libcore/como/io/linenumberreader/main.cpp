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
// ported from harmony's LineNumberReaderTest. What is counted is what the JVM
// was measured to count (see the doc of §6.188): a line ends at a '\n', and a
// last line that ends without one is counted when the end is reached.
//=========================================================================

#include <gtest/gtest.h>
#include "como.io.CLineNumberReader.h"
#include "como.io.CStringReader.h"
#include "como.io.IBufferedReader.h"
#include "como.io.ILineNumberReader.h"
#include "como.io.IReader.h"
#include <comoobj.h>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Char;
using como::IInterface;
using como::Integer;
using como::Long;
using como::String;
using como::io::CStringReader;
using como::io::CLineNumberReader;
using como::io::IBufferedReader;
using como::io::ILineNumberReader;
using como::io::IID_ILineNumberReader;
using como::io::IReader;
using como::io::IID_IReader;
using como::io::E_IO_EXCEPTION;

namespace {

/** A counting reader over the text given. */
AutoPtr<ILineNumberReader> AReaderOf(
    /* [in] */ const String& text)
{
    AutoPtr<IReader> source;
    EXPECT_EQ(NOERROR, CStringReader::New(text, IID_IReader, (IInterface**)&source));
    AutoPtr<ILineNumberReader> reader;
    EXPECT_EQ(NOERROR, CLineNumberReader::New(source.Get(), IID_ILineNumberReader,
            (IInterface**)&reader));
    return reader;
}

/** Reads the whole of a reader one char at a time. */
void ReadAllChars(
    /* [in] */ IReader* reader)
{
    Integer c = 0;
    while (true) {
        ECode ec = reader->Read(c);
        ASSERT_EQ(NOERROR, ec);
        if (c < 0) {
            break;
        }
    }
}

}  // namespace

TEST(LineNumberReaderTest, WhatIsReadCountsTheLinesItPassed)
{
    AutoPtr<ILineNumberReader> reader = AReaderOf(String("a\nb\nc"));
    ASSERT_TRUE(reader != nullptr);

    Integer number = -1;
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(0, number);

    // The count goes up at each line end as it is read, and the last line -
    // which stands without one - is counted when the end is reached.
    ReadAllChars(IReader::Probe(reader.Get()));
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(3, number);

    // A text that ends at a line end counts the lines it holds, not one more.
    AutoPtr<ILineNumberReader> ended = AReaderOf(String("a\nb\nc\n"));
    ReadAllChars(IReader::Probe(ended.Get()));
    ASSERT_EQ(NOERROR, ended->GetLineNumber(number));
    EXPECT_EQ(3, number);
}

TEST(LineNumberReaderTest, ALoneCarriageReturnIsNotALineEndHere)
{
    // What java counts as a line end and this reader does not, told straight:
    // a '\r' that stands on its own is content here (see the cdl note).
    AutoPtr<ILineNumberReader> lone = AReaderOf(String("a\rb"));
    ReadAllChars(IReader::Probe(lone.Get()));
    Integer number = -1;
    ASSERT_EQ(NOERROR, lone->GetLineNumber(number));
    EXPECT_EQ(1, number);

    // What a "\r\n" ends is one line, the same as a '\n' does.
    AutoPtr<ILineNumberReader> pair = AReaderOf(String("a\r\nb\r\nc"));
    ReadAllChars(IReader::Probe(pair.Get()));
    ASSERT_EQ(NOERROR, pair->GetLineNumber(number));
    EXPECT_EQ(3, number);
}

TEST(LineNumberReaderTest, ARunCountsTheLinesInIt)
{
    AutoPtr<ILineNumberReader> reader = AReaderOf(String("x\ny\nz"));
    Array<Char> room(16);
    Integer number = -1;

    // What one read takes in, it counts.
    ASSERT_EQ(NOERROR, IReader::Probe(reader.Get())->Read(room, 0, 16, number));
    EXPECT_EQ(5, number);
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(2, number);

    // And the last line is counted when the end is reached.
    ASSERT_EQ(NOERROR, IReader::Probe(reader.Get())->Read(room, 0, 16, number));
    EXPECT_EQ(-1, number);
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(3, number);
}

TEST(LineNumberReaderTest, WhatIsReadAsALineCountsOnce)
{
    AutoPtr<ILineNumberReader> reader = AReaderOf(String("one\ntwo\nthree"));
    String line;
    Integer number = -1;

    for (Integer i = 0; i < 3; i++) {
        ASSERT_EQ(NOERROR, IBufferedReader::Probe(reader.Get())->ReadLine(line));
        ASSERT_FALSE(line.IsNull());
    }
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(3, number);

    // Nothing more stands, and what was counted stays counted.
    ASSERT_EQ(NOERROR, IBufferedReader::Probe(reader.Get())->ReadLine(line));
    EXPECT_TRUE(line.IsNull());
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(3, number);
}

TEST(LineNumberReaderTest, WhatIsSetOrMarkedIsWhereCountingGoesOn)
{
    AutoPtr<ILineNumberReader> reader = AReaderOf(String("a\nb\nc\nd"));
    String line;
    Integer number = -1;

    ASSERT_EQ(NOERROR, IBufferedReader::Probe(reader.Get())->ReadLine(line));
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(1, number);

    // What the count is set to is where counting goes on from.
    ASSERT_EQ(NOERROR, reader->SetLineNumber(100));
    ASSERT_EQ(NOERROR, IBufferedReader::Probe(reader.Get())->ReadLine(line));
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(101, number);

    // A mark takes the count with it, and a reset takes it back.
    ASSERT_EQ(NOERROR, IReader::Probe(reader.Get())->Mark(64));
    ASSERT_EQ(NOERROR, IBufferedReader::Probe(reader.Get())->ReadLine(line));
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(102, number);
    ASSERT_EQ(NOERROR, IReader::Probe(reader.Get())->Reset());
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(101, number);

    // And skipping reads what it passes, so it counts as well.
    Long skipped = 0;
    ASSERT_EQ(NOERROR, IReader::Probe(reader.Get())->Skip(1, skipped));
    EXPECT_EQ(1L, skipped);
}

TEST(LineNumberReaderTest, WhatIsClosedAnswersNoMore)
{
    AutoPtr<ILineNumberReader> reader = AReaderOf(String("a\nb"));
    ASSERT_EQ(NOERROR, IReader::Probe(reader.Get())->Close());
    Integer c = 0;
    EXPECT_EQ(E_IO_EXCEPTION, IReader::Probe(reader.Get())->Read(c));
    // The count it stood at is still answered: what is closed is the reading,
    // not the bookkeeping.
    Integer number = -1;
    ASSERT_EQ(NOERROR, reader->GetLineNumber(number));
    EXPECT_EQ(0, number);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
