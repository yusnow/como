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

#include "como.io.CBufferedReader.h"
#include "como.io.CCharArrayReader.h"
#include "como.io.CFile.h"
#include "como.io.CFileInputStream.h"
#include "como.io.CFileOutputStream.h"
#include "como.io.CInputStreamReader.h"
#include "como.io.CStringReader.h"
#include "como.io.IBufferedReader.h"
#include "como.io.ICloseable.h"
#include "como.io.IFile.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IReader.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <string.h>
#include <vector>

using namespace como;
using como::io::CBufferedReader;
using como::io::CCharArrayReader;
using como::io::CFile;
using como::io::CFileInputStream;
using como::io::CFileOutputStream;
using como::io::CInputStreamReader;
using como::io::CStringReader;
using como::io::E_IO_EXCEPTION;
using como::io::IBufferedReader;
using como::io::ICloseable;
using como::io::IFile;
using como::io::IID_IBufferedReader;
using como::io::IID_IFile;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IID_IReader;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IReader;
using como::io::CStringReader;

static Array<Char> Chars(const char* text)
{
    Integer length = (Integer)strlen(text);
    Array<Char> chars(length);
    for (Integer i = 0;  i < length;  i++) {
        chars[i] = (Char)text[i];
    }
    return chars;
}

/*
 * The file backed tests below build their input themselves, so they depend on
 * nothing checked into the tree. /tmp is used because the tests are started
 * from the binary directory, which the build system owns.
 */
static const char* kTestFile = "/tmp/como_reader_test.txt";

static void RemoveTestFile()
{
    AutoPtr<IFile> file;
    if (SUCCEEDED(CFile::New(String(kTestFile), IID_IFile, (IInterface**)&file))) {
        Boolean deleted = false;
        file->Delete(&deleted);
    }
}

static ECode WriteTestFile(const Byte* bytes, Integer length)
{
    AutoPtr<IOutputStream> out;
    ECode ec = CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out);
    if (FAILED(ec)) {
        return ec;
    }

    Array<Byte> buffer(length);
    if (buffer.IsNull() && length > 0) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0;  i < length;  i++) {
        buffer[i] = bytes[i];
    }

    ec = out->Write(buffer, 0, length);
    if (FAILED(ec)) {
        return ec;
    }
    return out->Close();
}

static AutoPtr<IInputStream> OpenTestFile()
{
    AutoPtr<IInputStream> in;
    CFileInputStream::New(String(kTestFile), IID_IInputStream, (IInterface**)&in);
    return in;
}

/**
 * The reader chain this file is about: an InputStreamReader over a file stream,
 * which is the COMO spelling of Android's FileReader, optionally wrapped into a
 * BufferedReader.
 */
static AutoPtr<IBufferedReader> MakeFileReader(IInputStream* in, Integer bufferSize)
{
    AutoPtr<IReader> reader;
    ECode ec = CInputStreamReader::New(
            in, String("UTF-8"), IID_IReader, (IInterface**)&reader);
    if (FAILED(ec)) {
        return nullptr;
    }

    AutoPtr<IBufferedReader> buffered;
    ec = CBufferedReader::New(
            (IReader*)reader.Get(), bufferSize, IID_IBufferedReader,
            (IInterface**)&buffered);
    if (FAILED(ec)) {
        return nullptr;
    }
    return buffered;
}

TEST(ReaderTest, StringReaderReadChar)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("hello"), IID_IReader, (IInterface**)&reader)));

    const char* expected = "hello";
    for (Integer i = 0;  i < 5;  i++) {
        Integer c = 0;
        ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
        EXPECT_EQ((Integer)expected[i], c);
    }

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ(-1, c);
}

TEST(ReaderTest, StringReaderReadBuffer)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdef"), IID_IReader, (IInterface**)&reader)));

    Array<Char> buffer(4);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(4, n);
    EXPECT_EQ((Char)'a', buffer[0]);
    EXPECT_EQ((Char)'d', buffer[3]);

    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(2, n);
    EXPECT_EQ((Char)'e', buffer[0]);
    EXPECT_EQ((Char)'f', buffer[1]);

    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(-1, n);
}

TEST(ReaderTest, StringReaderSkipMarkReset)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdef"), IID_IReader, (IInterface**)&reader)));

    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Skip(2, skipped)));
    EXPECT_EQ(2, skipped);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'c', c);

    ASSERT_TRUE(SUCCEEDED(reader->Mark(0)));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'d', c);

    ASSERT_TRUE(SUCCEEDED(reader->Reset()));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'d', c);

    Boolean ready = false;
    ASSERT_TRUE(SUCCEEDED(reader->IsReady(ready)));
    EXPECT_TRUE(ready);

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(reader->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);
}

TEST(ReaderTest, StringReaderReadAfterClose)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abc"), IID_IReader, (IInterface**)&reader)));

    ICloseable* closeable = ICloseable::Probe(reader);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    Array<Char> buffer(1);
    Integer n = 0;
    EXPECT_EQ(como::io::E_IO_EXCEPTION, reader->Read(buffer, n));
}

TEST(ReaderTest, CharArrayReaderBasic)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CCharArrayReader::New(
            Chars("abcde"), IID_IReader, (IInterface**)&reader)));

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(reader->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'a', c);

    ASSERT_TRUE(SUCCEEDED(reader->Mark(0)));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'b', c);

    ASSERT_TRUE(SUCCEEDED(reader->Reset()));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'b', c);

    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Skip(1, skipped)));
    EXPECT_EQ(1, skipped);

    Array<Char> buffer(2);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(2, n);
    EXPECT_EQ((Char)'d', buffer[0]);
    EXPECT_EQ((Char)'e', buffer[1]);

    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(-1, n);
}

TEST(ReaderTest, CharArrayReaderOffsetLength)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CCharArrayReader::New(
            Chars("abcde"), 1, 3, IID_IReader, (IInterface**)&reader)));

    Array<Char> buffer(4);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(3, n);
    EXPECT_EQ((Char)'b', buffer[0]);
    EXPECT_EQ((Char)'c', buffer[1]);
    EXPECT_EQ((Char)'d', buffer[2]);
}

TEST(ReaderTest, BufferedReaderReadLine)
{
    AutoPtr<IReader> src;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("one\ntwo\r\nthree\rfour"), IID_IReader, (IInterface**)&src)));

    AutoPtr<IBufferedReader> reader;
    ASSERT_TRUE(SUCCEEDED(CBufferedReader::New(
            (IReader*)src.Get(), IID_IBufferedReader, (IInterface**)&reader)));

    String line;

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("one"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("two"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("three"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("four"));

    // At end of input readLine() reports the end of stream with a null string.
    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.IsNull());
}

TEST(ReaderTest, BufferedReaderReadBuffer)
{
    AutoPtr<IReader> src;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdefgh"), IID_IReader, (IInterface**)&src)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CBufferedReader::New(
            (IReader*)src.Get(), 4, IID_IReader, (IInterface**)&reader)));

    Array<Char> buffer(6);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(buffer, n)));
    EXPECT_EQ(6, n);
    EXPECT_EQ((Char)'a', buffer[0]);
    EXPECT_EQ((Char)'f', buffer[5]);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'g', c);

    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'h', c);

    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ(-1, c);
}

TEST(ReaderTest, BufferedReaderMarkReset)
{
    AutoPtr<IReader> src;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdef"), IID_IReader, (IInterface**)&src)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CBufferedReader::New(
            (IReader*)src.Get(), IID_IReader, (IInterface**)&reader)));

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'a', c);

    ASSERT_TRUE(SUCCEEDED(reader->Mark(4)));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'b', c);
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'c', c);

    ASSERT_TRUE(SUCCEEDED(reader->Reset()));
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'b', c);
}

TEST(ReaderTest, BufferedReaderSkipAndClose)
{
    AutoPtr<IReader> src;
    ASSERT_TRUE(SUCCEEDED(CStringReader::New(
            String("abcdef"), IID_IReader, (IInterface**)&src)));

    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CBufferedReader::New(
            (IReader*)src.Get(), IID_IReader, (IInterface**)&reader)));

    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Skip(4, skipped)));
    EXPECT_EQ(4, skipped);

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(c)));
    EXPECT_EQ((Integer)'e', c);

    ICloseable* closeable = ICloseable::Probe(reader);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    EXPECT_EQ(como::io::E_IO_EXCEPTION, reader->Read(c));
}

TEST(ReaderTest, BufferedReaderReadsLinesFromAFile)
{
    RemoveTestFile();

    // "one\n" + "two\r\n" + "three\r" + "four\n": the three line terminators a
    // reader has to know about, in one file.
    const char* text = "one\ntwo\r\nthree\rfour\n";
    ASSERT_TRUE(SUCCEEDED(WriteTestFile((const Byte*)text, (Integer)strlen(text))));

    AutoPtr<IInputStream> in = OpenTestFile();
    ASSERT_TRUE(in != nullptr);

    AutoPtr<IBufferedReader> reader = MakeFileReader(in, 8);
    ASSERT_TRUE(reader != nullptr);

    String line;

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("one"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("two"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("three"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("four"));

    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.IsNull());

    RemoveTestFile();
}

TEST(ReaderTest, BufferedReaderKeepsMultiByteCharactersWhole)
{
    RemoveTestFile();

    // "abcd" followed by three U+4E2D and one U+6587. The buffer of four
    // characters is refilled in the middle of that text, so a decoder that did
    // not carry a half read character over would corrupt it.
    const Byte bytes[] = {
        (Byte)'a', (Byte)'b', (Byte)'c', (Byte)'d',
        (Byte)0xE4, (Byte)0xB8, (Byte)0xAD,     // U+4E2D
        (Byte)0xE4, (Byte)0xB8, (Byte)0xAD,     // U+4E2D
        (Byte)0xE4, (Byte)0xB8, (Byte)0xAD,     // U+4E2D
        (Byte)0xE6, (Byte)0x96, (Byte)0x87,     // U+6587
    };
    ASSERT_TRUE(SUCCEEDED(WriteTestFile(bytes, 16)));

    const Char expected[] = {
        'a', 'b', 'c', 'd', 0x4E2D, 0x4E2D, 0x4E2D, 0x6587,
    };
    const Integer expectedLength =
            (Integer)(sizeof(expected) / sizeof(expected[0]));

    AutoPtr<IInputStream> in = OpenTestFile();
    ASSERT_TRUE(in != nullptr);

    AutoPtr<IBufferedReader> reader = MakeFileReader(in, 4);
    ASSERT_TRUE(reader != nullptr);

    // IBufferedReader only carries ReadLine, the character methods live on
    // IReader, which is a separate interface on the same object.
    IReader* chars = IReader::Probe(reader);
    ASSERT_TRUE(chars != nullptr);

    for (Integer i = 0;  i < expectedLength;  i++) {
        Integer c = 0;
        ASSERT_TRUE(SUCCEEDED(chars->Read(c)));
        EXPECT_EQ((Integer)expected[i], c) << "char at index " << i;
    }

    Integer c = 0;
    ASSERT_TRUE(SUCCEEDED(chars->Read(c)));
    EXPECT_EQ(-1, c);

    RemoveTestFile();
}

TEST(ReaderTest, ClosingTheReaderClosesTheFile)
{
    RemoveTestFile();
    ASSERT_TRUE(SUCCEEDED(WriteTestFile((const Byte*)"abc", 3)));

    AutoPtr<IInputStream> in = OpenTestFile();
    ASSERT_TRUE(in != nullptr);

    AutoPtr<IBufferedReader> reader = MakeFileReader(in, 8);
    ASSERT_TRUE(reader != nullptr);

    String line;
    ASSERT_TRUE(SUCCEEDED(reader->ReadLine(line)));
    EXPECT_TRUE(line.Equals("abc"));

    ICloseable* closeable = ICloseable::Probe(reader);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    // Closing the reader has to reach the file stream underneath it, otherwise
    // the descriptor stays open until the process ends.
    Array<Byte> buffer(1);
    Integer n = 0;
    EXPECT_EQ(como::io::E_IO_EXCEPTION, in->Read(buffer, n));

    RemoveTestFile();
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers to a run of asks over one StringReader: the characters it
// is made on, then the reading, skipping, marking, resetting, asking whether
// it is ready, and closing in the order the row says.
//
// A reader of this kind keeps its own place among characters that are already
// in hand, so a mark never stops being usable, reset without a mark goes back
// to the first character, and closing shuts every door at once.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfAReadingRun109 {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep109(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** The characters a row names, written as their numbers split by commas. */
static String TextOfTheRow109(
    /* [in] */ const String& text)
{
    String out = String("");
    Integer at = 0;
    while (at < text.GetLength()) {
        Integer comma = text.IndexOf(",", at);
        if (comma < 0) {
            comma = text.GetLength();
        }
        Integer figure = NumberInTheStep109(text.Substring(at, comma));
        out += String::ValueOf((Char)figure);
        at = comma + 1;
    }
    return out;
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal109(
    /* [in] */ ECode ec)
{
    if (ec == como::io::E_IO_EXCEPTION) {
        return String("!IOException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** One step of the run, answering the reader the run has reached. */
static AutoPtr<IReader> StepOfAReadingRun109(
    /* [in] */ AutoPtr<IReader> cur,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (cur == nullptr) {
        answer = String("!NullPointerException");
        return nullptr;
    }

    ECode ec = NOERROR;
    Integer number = 0;
    Long skipped = 0;
    Boolean said = false;

    if (op.Equals("r")) {
        ec = cur->Read(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal109(ec);
        return cur;
    }
    else if (op.Equals("rb")) {
        Array<Char> buffer(NumberInTheStep109(rest));
        ec = cur->Read(buffer, number);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal109(ec);
            return cur;
        }
        String saidIt = String::Format("%d:", number);
        for (Integer i = 0;  (i < number) && (i < buffer.GetLength());  i++) {
            saidIt += String::Format("%d,", (Integer)buffer[i]);
        }
        answer = saidIt;
        return cur;
    }
    else if (op.Equals("sk")) {
        ec = cur->Skip(NumberInTheStep109(rest), skipped);
        answer = SUCCEEDED(ec) ? String::Format("%lld", skipped)
                : NameOfTheRefusal109(ec);
        return cur;
    }
    else if (op.Equals("rd")) {
        ec = cur->IsReady(said);
        answer = SUCCEEDED(ec) ? (said ? String("1") : String("0"))
                : NameOfTheRefusal109(ec);
        return cur;
    }
    else if (op.Equals("mk")) {
        ec = cur->Mark(NumberInTheStep109(rest));
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal109(ec);
        return cur;
    }
    else if (op.Equals("rs")) {
        ec = cur->Reset();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal109(ec);
        return cur;
    }
    else if (op.Equals("c")) {
        ec = cur->Close();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal109(ec);
        return cur;
    }

    answer = String("!RuntimeException");
    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAReadingRun109(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    Integer bar = all.IndexOf("|");
    String body = all.Substring(0, bar);
    String rest = all.Substring(bar + 1, all.GetLength());

    AutoPtr<IReader> cur;
    ECode ec = CStringReader::New(TextOfTheRow109(body), IID_IReader,
            (IInterface**)&cur);
    out += SUCCEEDED(ec) ? String("-") : NameOfTheRefusal109(ec);

    Boolean firstAnswer = false;
    Integer from = 0;
    while (from <= rest.GetLength()) {
        Integer semi = rest.IndexOf(";", from);
        if (semi < 0) {
            semi = rest.GetLength();
        }
        String step = rest.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        String answer;
        cur = StepOfAReadingRun109(cur, step, answer);

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }
    return out;
}

static const AnsweredOfAReadingRun109 JAVA_ANSWERED_OF_A_READING_RUN109[] = {
    { "97,98,99,100|r;r;r;r;r", "-|97|98|99|100|-1" },
    { "97,98,99,100|rb:2;rb:2;rb:2", "-|2:97,98,|2:99,100,|-1:" },
    { "97,98,99,100|rb:3;rb:3", "-|3:97,98,99,|1:100," },
    { "97,98,99,100|sk:2;r;sk:5;r", "-|2|99|1|-1" },
    { "97,98,99,100|sk:0;sk:-1;r", "-|0|0|97" },
    { "97,98,99,100|sk:9;r", "-|4|-1" },
    { "97,98,99,100|mk:0;r;r;rs;r", "-|-|97|98|-|97" },
    { "97,98,99,100|rs;r", "-|-|97" },
    { "97,98,99,100|r;rs;r", "-|97|-|97" },
    { "97,98,99,100|r;r;mk:1;r;r;rs;r;r", "-|97|98|-|99|100|-|99|100" },
    { "97,98,99,100|rd;r;rd;c;rd", "-|1|97|1|-|!IOException" },
    { "97,98,99,100|c;r", "-|-|!IOException" },
    { "97,98,99,100|c;c;rs", "-|-|-|!IOException" },
    { "97,98,99,100|c;sk:1", "-|-|!IOException" },
    { "|r;rb:2;rd;sk:1", "-|-1|-1:|1|0" },
    { "97|r;r;rb:2", "-|97|-1|-1:" },
    { "20013,25991,23383|r;r;rb:2", "-|20013|25991|1:23383," },
    { "97,98,99,100|rb:0;rb:3;rb:3", "-|0:|3:97,98,99,|1:100," },
    { "97,98,99,100|mk:9;r;r;r;r;r;rs", "-|-|97|98|99|100|-1|-" },
    { "97,98,99,100|rb:4;rb:1;r", "-|4:97,98,99,100,|-1:|-1" },
    { "97,98,99,100|mk:-1;r", "-|!IllegalArgumentException|97" },
    { "97,98,99,100|mk:2;c;mk:1;rs", "-|-|-|!IOException|!IOException" },
    { "97,98,99,100|r;c;sk:1;av", "-|97|-|!IOException|!RuntimeException" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_READING_RUN109 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_READING_RUN109) / \
               sizeof(JAVA_ANSWERED_OF_A_READING_RUN109[0])))

TEST(ReaderTest, WhatJavaAnswersToEachOfTheseStringReaderRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_READING_RUN109;  i++) {
        String got = AskOfAReadingRun109(
                JAVA_ANSWERED_OF_A_READING_RUN109[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_READING_RUN109[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_READING_RUN109[i].spec;
    }
}


/**
 * The corners of reading a span out of a reader that holds characters, taken
 * from a JDK run: a span of no length is no error even at the end of what
 * there is (it answers 0), a span that is longer than what is left answers -1
 * only when it is asked for more than nothing, a span that does not fit the
 * buffer is refused, a count that is not positive is nothing to skip, and a
 * reader that was closed answers nothing at all.
 */
TEST(ReaderTest, WhatJavaAnswersOfTheCornersOfACharArrayReader)
{
    AutoPtr<IReader> reader;
    ASSERT_TRUE(SUCCEEDED(CCharArrayReader::New(
            Chars("abc"), IID_IReader, (IInterface**)&reader)));

    // One character, and what stands around it.
    Integer one = 0;
    ASSERT_TRUE(SUCCEEDED(reader->Read(one)));
    EXPECT_EQ((Integer)'a', one);

    Boolean ready = false;
    ASSERT_TRUE(SUCCEEDED(reader->IsReady(ready)));
    EXPECT_TRUE(ready);

    // A count that is not positive skips nothing; one that is too big skips
    // what is there.
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(reader->Skip(-5, skipped)));
    EXPECT_EQ(0, skipped);
    ASSERT_TRUE(SUCCEEDED(reader->Skip(100, skipped)));
    EXPECT_EQ(2, skipped);

    // At the end there is nothing ready and nothing to skip.
    ASSERT_TRUE(SUCCEEDED(reader->IsReady(ready)));
    EXPECT_FALSE(ready);
    ASSERT_TRUE(SUCCEEDED(reader->Skip(5, skipped)));
    EXPECT_EQ(0, skipped);

    // Marking and going back to it: a reader of characters keeps its mark at
    // the beginning of what it was made of.
    Boolean marked = false;
    ASSERT_TRUE(SUCCEEDED(reader->IsMarkSupported(marked)));
    EXPECT_TRUE(marked);
    ASSERT_TRUE(SUCCEEDED(reader->Reset()));
    ASSERT_TRUE(SUCCEEDED(reader->Read(one)));
    EXPECT_EQ((Integer)'a', one);

    // Drain what is left, so that the two answers below are about the end.
    ASSERT_TRUE(SUCCEEDED(reader->Skip(100, skipped)));
    EXPECT_EQ(2, skipped);

    // A span of no length is 0, at the end as anywhere else.
    Array<Char> empty(0);
    Integer number = -2;
    ASSERT_TRUE(SUCCEEDED(reader->Read(empty, 0, 0, number)));
    EXPECT_EQ(0, number);

    // A span that asks for something when nothing is left is -1.
    Array<Char> room(5);
    ASSERT_TRUE(SUCCEEDED(reader->Read(room, 0, 5, number)));
    EXPECT_EQ(-1, number);

    // A span that does not fit what it is read into is refused, whichever end
    // of it is wrong.
    Array<Char> two(2);
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reader->Read(two, 1, 2, number));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reader->Read(two, -1, 1, number));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reader->Read(two, 3, 0, number));

    // And a reader that was closed answers nothing at all, while closing it
    // twice is no error.
    ASSERT_TRUE(SUCCEEDED(reader->Close()));
    EXPECT_EQ(como::io::E_IO_EXCEPTION, reader->Read(one));
    EXPECT_EQ(como::io::E_IO_EXCEPTION, reader->Read(room, 0, 5, number));
    EXPECT_TRUE(SUCCEEDED(reader->Close()));
}


/** Every line of a reader, written as [line] one after another, and N for the
 * end of them - which is java's null. */
static String LinesOf(
    /* [in] */ const char* text)
{
    AutoPtr<IReader> source;
    EXPECT_EQ(NOERROR, CStringReader::New(String(text), IID_IReader, (IInterface**)&source));
    AutoPtr<IBufferedReader> reader;
    EXPECT_EQ(NOERROR, CBufferedReader::New(
            source, IID_IBufferedReader, (IInterface**)&reader));
    if (nullptr == reader) {
        return String("!no reader");
    }

    String written;
    for (Integer i = 0; i < 8; i++) {
        String line;
        EXPECT_EQ(NOERROR, reader->ReadLine(line));
        if (line.IsNull()) {
            written += "N";
            return written;
        }
        written += String("[") + line + String("]");
    }
    written += String("...");
    return written;
}

/**
 * What java answers of the endings a text can have, taken from a JDK run: a
 * carriage return ends a line on its own, a carriage return and the line feed
 * after it are one ending, a line that is empty is a line and is answered as
 * one, and the end of the text is not a line at all.
 */
TEST(ReaderTest, WhatJavaAnswersOfTheEndingsOfAText)
{
    struct {
        const char* text;
        const char* lines;
    }
    CASES[] = {
        { "", "N" },
        { "\n", "[]N" },
        { "\r", "[]N" },
        { "\r\n", "[]N" },
        { "a", "[a]N" },
        { "a\n", "[a]N" },
        { "a\r", "[a]N" },
        { "a\r\n", "[a]N" },
        { "a\r\nb", "[a][b]N" },
        { "a\rb", "[a][b]N" },
        { "\r\r", "[][]N" },
        { "\n\n", "[][]N" },
        { "a\n\nb", "[a][][b]N" },
        { "\r\n\r\n", "[][]N" },
        { "a\r\n\r\nb", "[a][][b]N" }
    };

    for (Integer i = 0; i < (Integer)(sizeof(CASES) / sizeof(CASES[0])); i++) {
        EXPECT_STREQ(CASES[i].lines, LinesOf(CASES[i].text).string()) << CASES[i].text;
    }
}

/**
 * What a reader of a string answers when it is asked whether it is ready: java
 * answers that it is, wherever the reading stands - at the end as much as at
 * the beginning. And what it answers of a count that is not positive, or one
 * that is more than there is.
 */
TEST(ReaderTest, WhatAStringReaderIsReadyWith)
{
    AutoPtr<IReader> reader;
    ASSERT_EQ(NOERROR, CStringReader::New(String("ab"), IID_IReader, (IInterface**)&reader));

    Boolean ready = false;
    ASSERT_EQ(NOERROR, reader->IsReady(ready));
    EXPECT_TRUE(ready) << "at the beginning";

    Integer one = 0;
    ASSERT_EQ(NOERROR, reader->Read(one));
    ASSERT_EQ(NOERROR, reader->Read(one));
    ASSERT_EQ(NOERROR, reader->Read(one));
    EXPECT_EQ(-1, one) << "the end of it";
    ASSERT_EQ(NOERROR, reader->IsReady(ready));
    EXPECT_TRUE(ready) << "and still ready at the end, the way java answers";

    Long skipped = -1;
    ASSERT_EQ(NOERROR, reader->Skip(-3, skipped));
    EXPECT_EQ(0, skipped);
    ASSERT_EQ(NOERROR, reader->Skip(100, skipped));
    EXPECT_EQ(0, skipped) << "nothing is left to skip";
}

