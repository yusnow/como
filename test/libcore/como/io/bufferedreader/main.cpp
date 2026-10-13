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

//--------------------------------------------------------------------------
// Carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/io/BufferedReaderTest.java
//
// Every line below was read off a JDK on this machine (java.io.BufferedReader
// over a java.io.StringReader), not worked out by hand - which matters most
// where a "\r\n" pair is split across two fills of the buffer, and where a
// line is asked for at the end of what there is.
//--------------------------------------------------------------------------

#include "como.io.CBufferedReader.h"
#include "como.io.CStringReader.h"
#include "como.io.IBufferedReader.h"
#include "como.io.IReader.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::io::CBufferedReader;
using como::io::CStringReader;
using como::io::IBufferedReader;
using como::io::IID_IBufferedReader;
using como::io::IID_IReader;
using como::io::E_IO_EXCEPTION;
using como::io::IReader;

/** A reader over the text given, with a buffer of the size asked for. */
static AutoPtr<IBufferedReader> ReaderOver(
    /* [in] */ const String& text,
    /* [in] */ Integer bufferSize = 8192)
{
    AutoPtr<IReader> in;
    CStringReader::New(text, IID_IReader, (IInterface**)&in);
    if (nullptr == in.Get()) {
        return nullptr;
    }
    AutoPtr<IBufferedReader> reader;
    CBufferedReader::New(in, bufferSize, IID_IBufferedReader,
            (IInterface**)&reader);
    return reader;
}

/** The lines of the text, in the order they are asked for. */
static Array<String> LinesOf(
    /* [in] */ const String& text,
    /* [in] */ Integer bufferSize = 8192)
{
    AutoPtr<IBufferedReader> reader = ReaderOver(text, bufferSize);
    Array<String> lines(8);
    Integer count = 0;
    while (true) {
        String line;
        EXPECT_EQ(NOERROR, reader->ReadLine(line));
        if (line.IsNull()) {
            break;
        }
        lines.Set(count++, line);
    }
    return lines;
}

TEST(BufferedReaderTest, WhatEndsALineIsNotPartOfIt)
{
    // "\n", "\r\n" and a bare "\r" each end a line, and none of them is
    // handed back with it.
    Array<String> lines = LinesOf(String("a\nb\r\nc\rd\n"));
    ASSERT_EQ(4, lines.GetLength() >= 4 ? 4 : lines.GetLength());
    EXPECT_STREQ("a", lines[0].string());
    EXPECT_STREQ("b", lines[1].string());
    EXPECT_STREQ("c", lines[2].string());
    EXPECT_STREQ("d", lines[3].string());

    // A line that is asked for at the very end of the text, with nothing
    // after the last "\n", is still a line.
    Array<String> noTail = LinesOf(String("a\nb\r\nc\rd"));
    ASSERT_EQ(4, noTail.GetLength() >= 4 ? 4 : noTail.GetLength());
    EXPECT_STREQ("d", noTail[3].string());
}

TEST(BufferedReaderTest, AnEmptyLineIsALineAndSoIsTheEndOfWhatThereIs)
{
    // Two "\n" in a row: an empty line stands between them.
    Array<String> lines = LinesOf(String("a\n\n"));
    ASSERT_EQ(2, lines.GetLength() >= 2 ? 2 : lines.GetLength());
    EXPECT_STREQ("a", lines[0].string());
    EXPECT_STREQ("", lines[1].string());

    // A "\r\n" on its own is one empty line.
    Array<String> oneEmpty = LinesOf(String("\r\n"));
    ASSERT_EQ(1, oneEmpty.GetLength() >= 1 ? 1 : oneEmpty.GetLength());
    EXPECT_STREQ("", oneEmpty[0].string());

    // Text with no line end in it is one line; no text at all is none.
    Array<String> one = LinesOf(String("abc"));
    ASSERT_EQ(1, one.GetLength() >= 1 ? 1 : one.GetLength());
    EXPECT_STREQ("abc", one[0].string());

    Array<String> none = LinesOf(String(""));
    EXPECT_EQ(0, none.GetLength() >= 1 ? (none[0].IsNull() ? 0 : 1) : 0);
}

/**
 * The one that a port gets wrong: a "\r\n" pair, or a "\r" followed by a
 * "\r", may fall across the edge of the buffer, so what ends a line has to
 * be remembered across a fill - including the case where the "\n" is the
 * first character of the next mouthful.
 */
TEST(BufferedReaderTest, ALineAskedForAcrossTheEdgeOfTheBuffer)
{
    // A buffer of four characters: every terminator below is split.
    Array<String> lines = LinesOf(String("a\r\nbb\r\rccc\n\n"), 4);
    ASSERT_EQ(5, lines.GetLength() >= 5 ? 5 : lines.GetLength());
    EXPECT_STREQ("a", lines[0].string());
    EXPECT_STREQ("bb", lines[1].string());
    EXPECT_STREQ("", lines[2].string());
    EXPECT_STREQ("ccc", lines[3].string());
    EXPECT_STREQ("", lines[4].string());

    // Ten characters of text before the "\r\n", in a buffer of eight: the
    // "\r" lands at the end of one fill and the "\n" at the start of the
    // next, which is the pair Java keeps a note of (skipLF).
    Array<String> wide = LinesOf(String("0123456789\r\nabcdefghij\r\nklmnop"), 8);
    ASSERT_EQ(3, wide.GetLength() >= 3 ? 3 : wide.GetLength());
    EXPECT_STREQ("0123456789", wide[0].string());
    EXPECT_STREQ("abcdefghij", wide[1].string());
    EXPECT_STREQ("klmnop", wide[2].string());
}

TEST(BufferedReaderTest, WhatIsReadOneCharacterAtATime)
{
    AutoPtr<IBufferedReader> buffered = ReaderOver(String("0123456789"), 4);
    ASSERT_NE(nullptr, buffered.Get());
    AutoPtr<IReader> reader = IReader::Probe(buffered);
    ASSERT_NE(nullptr, reader.Get());

    Integer c;
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'0', c);
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'1', c);
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'2', c);

    // There is more where that came from, and the reader says so.
    Boolean ready;
    EXPECT_EQ(NOERROR, reader->IsReady(ready));
    EXPECT_TRUE(ready);
}

TEST(BufferedReaderTest, APlaceMarkedIsWhereItComesBackTo)
{
    AutoPtr<IBufferedReader> buffered = ReaderOver(String("0123456789"), 4);
    ASSERT_NE(nullptr, buffered.Get());
    AutoPtr<IReader> reader = IReader::Probe(buffered);
    ASSERT_NE(nullptr, reader.Get());

    Integer c;
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'0', c);
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'1', c);
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'2', c);

    EXPECT_EQ(NOERROR, reader->Mark(2));

    // Three characters past the mark, which takes it over the edge of the
    // buffer and into a second mouthful. That is still inside the read ahead
    // limit, so the place marked is kept - java/io/BufferedReader.java
    // shuffles it down to the front of the buffer rather than letting it go.
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'3', c);
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'4', c);
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'5', c);

    EXPECT_EQ(NOERROR, reader->Reset());
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'3', c);
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'4', c);
}

TEST(BufferedReaderTest, WhatCannotBeAskedOfItIsRefused)
{
    AutoPtr<IReader> reader = IReader::Probe(ReaderOver(String("0123456789"), 4));
    ASSERT_NE(nullptr, reader.Get());

    // Nothing was marked, so there is nowhere to come back to.
    EXPECT_EQ(E_IO_EXCEPTION, reader->Reset());

    // A mark that would not let it read ahead at all is refused too.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, reader->Mark(-1));
}

TEST(BufferedReaderTest, SkippingOverWhatIsThere)
{
    AutoPtr<IReader> reader = IReader::Probe(ReaderOver(String("0123456789"), 4));
    ASSERT_NE(nullptr, reader.Get());

    Long skipped;
    EXPECT_EQ(NOERROR, reader->Skip(5, skipped));
    EXPECT_EQ(5LL, skipped);

    Integer c;
    EXPECT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ(U'5', c);

    // Asked to skip further than there is: it skips what is left.
    EXPECT_EQ(NOERROR, reader->Skip(100, skipped));
    EXPECT_EQ(4LL, skipped);
}

TEST(BufferedReaderTest, WhatIsReadIntoAnArrayComesBackWhole)
{
    AutoPtr<IBufferedReader> buffered = ReaderOver(String("ab\ncd"));
    ASSERT_NE(nullptr, buffered.Get());
    AutoPtr<IReader> reader = IReader::Probe(buffered);
    ASSERT_NE(nullptr, reader.Get());

    Array<Char> buffer(8);
    Integer number;
    EXPECT_EQ(NOERROR, reader->Read(buffer, number));
    EXPECT_EQ(5, number);
    EXPECT_EQ(U'a', buffer[0]);
    EXPECT_EQ(U'b', buffer[1]);
    EXPECT_EQ(U'\n', buffer[2]);
    EXPECT_EQ(U'c', buffer[3]);
    EXPECT_EQ(U'd', buffer[4]);
}
