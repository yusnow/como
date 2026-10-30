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

#include "como/core/CoreUtils.h"
#include "como.core.IAppendable.h"
#include "como.core.ICharSequence.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CFile.h"
#include "como.io.CFileInputStream.h"
#include "como.io.CFileOutputStream.h"
#include "como.io.COutputStreamWriter.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.IFile.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IOutputStreamWriter.h"
#include "como.io.IWriter.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::IAppendable;
using como::core::ICharSequence;
using como::io::CByteArrayOutputStream;
using como::io::CFile;
using como::io::CFileInputStream;
using como::io::CFileOutputStream;
using como::io::COutputStreamWriter;
using como::io::E_IO_EXCEPTION;
using como::io::E_UNSUPPORTED_ENCODING_EXCEPTION;
using como::io::IByteArrayOutputStream;
using como::io::IFile;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IFile;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IID_IOutputStreamWriter;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IOutputStreamWriter;
using como::io::IWriter;

static const char* kTestFile = "/tmp/como_osw_test.txt";

/*
 * "Hello \u4E2D\u6587 caf\u00E9 \uD83D\uDE00": ASCII, two 3-byte sequences,
 * one 2-byte sequence and one surrogate pair, so that every branch of the
 * encoder is exercised.
 */
static const Char kText[] = {
    'H', 'e', 'l', 'l', 'o', ' ',
    0x4E2D, 0x6587,
    ' ', 'c', 'a', 'f',
    0x00E9,
    ' ',
    0xD83D, 0xDE00,
};

/*
 * The same text without the trailing surrogate pair. Only BMP text can be put
 * into a String: como::core::String counts the characters of its UTF-8 buffer,
 * so it reports 15 for kText even though 16 UTF-16 code units are needed, and
 * String(Array<Char>) drops surrogates altogether. Writing a String is
 * therefore only covered for BMP text, while the non-BMP cases are driven
 * through the character array, which is the interface that does not depend on
 * those limitations.
 */
static const char kUtf8BmpText[] = {
    'H', 'e', 'l', 'l', 'o', ' ',
    (char)0xE4, (char)0xB8, (char)0xAD,             // U+4E2D
    (char)0xE6, (char)0x96, (char)0x87,             // U+6587
    ' ', 'c', 'a', 'f',
    (char)0xC3, (char)0xA9,                         // U+00E9
    ' ',
    '\0',
};

static const Byte kUtf8[] = {
    (Byte)'H', (Byte)'e', (Byte)'l', (Byte)'l', (Byte)'o', (Byte)' ',
    (Byte)0xE4, (Byte)0xB8, (Byte)0xAD,             // U+4E2D
    (Byte)0xE6, (Byte)0x96, (Byte)0x87,             // U+6587
    (Byte)' ', (Byte)'c', (Byte)'a', (Byte)'f',
    (Byte)0xC3, (Byte)0xA9,                         // U+00E9
    (Byte)' ',
    (Byte)0xF0, (Byte)0x9F, (Byte)0x98, (Byte)0x80, // U+1F600
};

static const Integer kTextLength = (Integer)(sizeof(kText) / sizeof(kText[0]));
static const Integer kUtf8Length = (Integer)(sizeof(kUtf8) / sizeof(kUtf8[0]));
static const Integer kBmpUtf8Length =
        (Integer)(sizeof(kUtf8BmpText) / sizeof(kUtf8BmpText[0])) - 1;

static void MakeTextChars(Array<Char>& chars)
{
    chars = Array<Char>(kTextLength);
    for (Integer i = 0;  i < kTextLength;  i++) {
        chars[i] = kText[i];
    }
}

static AutoPtr<IByteArrayOutputStream> MakeSink()
{
    AutoPtr<IByteArrayOutputStream> sink;
    if (FAILED(CByteArrayOutputStream::New(
            IID_IByteArrayOutputStream, (IInterface**)&sink))) {
        return nullptr;
    }
    return sink;
}

static void SinkBytes(IByteArrayOutputStream* sink, Array<Byte>& bytes)
{
    ASSERT_TRUE(sink != nullptr);
    Array<Byte>* bytesHeld = nullptr;
    EXPECT_TRUE(SUCCEEDED(sink->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
}

static Integer SinkSize(IByteArrayOutputStream* sink)
{
    Integer size = -1;
    EXPECT_TRUE(SUCCEEDED(sink->GetSize(size)));
    return size;
}

/**
 * Checks that the sink holds exactly the given byte sequence.
 */
static void ExpectBytes(
    IByteArrayOutputStream* sink, const Byte* expected, Integer length)
{
    Array<Byte> actual;
    SinkBytes(sink, actual);
    ASSERT_EQ(length, actual.GetLength());
    for (Integer i = 0;  i < length;  i++) {
        EXPECT_EQ((Integer)(expected[i] & 0xff), (Integer)(actual[i] & 0xff))
                << "byte at index " << i;
    }
}

/**
 * Checks that the sink holds exactly the characters of the given ASCII text.
 */
static void ExpectAscii(IByteArrayOutputStream* sink, const char* expected)
{
    ASSERT_TRUE(sink != nullptr);
    ASSERT_TRUE(expected != nullptr);
    String text;
    ASSERT_TRUE(SUCCEEDED(sink->ToString(text)));
    EXPECT_STREQ(expected, text.string());
}

/**
 * Reads a whole small file and reports how many bytes it held, or -1 when the
 * file could not be opened.
 */
static Integer ReadFileBytes(Array<Byte>& buffer)
{
    buffer = Array<Byte>(128);
    if (buffer.IsNull()) {
        return -1;
    }

    AutoPtr<IInputStream> in;
    if (FAILED(CFileInputStream::New(
            String(kTestFile), IID_IInputStream, (IInterface**)&in))) {
        return -1;
    }

    Integer n = -1;
    if (FAILED(in->Read(buffer, n))) {
        return -1;
    }
    in->Close();
    return n;
}

static void DeleteTestFile()
{
    AutoPtr<IFile> file;
    if (SUCCEEDED(CFile::New(String(kTestFile), IID_IFile, (IInterface**)&file))) {
        Boolean deleted = false;
        file->Delete(&deleted);
    }
}

/**
 * The writer under test seen through the faces the tests need: the character
 * methods live on IWriter, the encoding on IOutputStreamWriter and the
 * appending ones on IAppendable.
 */
struct UnderTest
{
    AutoPtr<IWriter> mWriter;
    AutoPtr<IOutputStreamWriter> mOsw;
    AutoPtr<IAppendable> mAppendable;

    Boolean IsNull() const
    {
        return mWriter == nullptr || mOsw == nullptr || mAppendable == nullptr;
    }
};

static UnderTest MakeWriter(IOutputStream* out, const String& encoding)
{
    UnderTest under;

    AutoPtr<IInterface> obj;
    ECode ec = encoding.IsNull()
            ? COutputStreamWriter::New(
                    out, IID_IOutputStreamWriter, (IInterface**)&obj)
            : COutputStreamWriter::New(
                    out, encoding, IID_IOutputStreamWriter, (IInterface**)&obj);
    if (FAILED(ec)) {
        return under;
    }

    under.mWriter = IWriter::Probe(obj);
    under.mOsw = IOutputStreamWriter::Probe(obj);
    under.mAppendable = IAppendable::Probe(obj);
    return under;
}

TEST(OutputStreamWriterTest, WritesStringAsUtf8Bytes)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String(kUtf8BmpText))));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));

    ExpectBytes(sink, kUtf8, kBmpUtf8Length);
}

TEST(OutputStreamWriterTest, WritesCharacterArrayAsUtf8Bytes)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    Array<Char> text;
    MakeTextChars(text);
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(text, 0, kTextLength)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));

    ExpectBytes(sink, kUtf8, kUtf8Length);
}

TEST(OutputStreamWriterTest, WritesEveryCharacterOneAtATime)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    // The high surrogate of U+1F600 cannot be encoded on its own, so it has to
    // be carried over to the next write, where the low surrogate completes it.
    for (Integer i = 0;  i < kTextLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)kText[i])))
                << "char at index " << i;
    }
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));

    ExpectBytes(sink, kUtf8, kUtf8Length);
}

TEST(OutputStreamWriterTest, WritesAWindowOfACharacterArray)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    Array<Char> buffer(4);
    buffer[0] = 'x';
    buffer[1] = 'H';
    buffer[2] = 'i';
    buffer[3] = 'z';

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(buffer, 1, 2)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectAscii(sink, "Hi");
}

TEST(OutputStreamWriterTest, WritesAWindowOfAString)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("Hello"), 1, 3)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectAscii(sink, "ell");
}

TEST(OutputStreamWriterTest, RejectsAWindowOutsideTheInput)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    Array<Char> buffer(3);
    buffer[0] = 'a';
    buffer[1] = 'b';
    buffer[2] = 'c';

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(buffer, 2, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(buffer, -1, 2));

    // A negative length is rejected as well.
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String("abc"), 0, -1));

    // An empty window is not an error, and no byte reaches the sink.
    EXPECT_TRUE(SUCCEEDED(under.mWriter->Write(String("abc"), 1, 0)));
    EXPECT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    EXPECT_EQ(0, SinkSize(sink));
}

TEST(OutputStreamWriterTest, AppendsCharSequences)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    AutoPtr<ICharSequence> csq = CoreUtils::Box(String("abcdef"));

    ASSERT_TRUE(SUCCEEDED(under.mAppendable->Append(csq)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectAscii(sink, "abcdef");
    ASSERT_TRUE(SUCCEEDED(sink->Reset()));

    // Only the requested window of the sequence is appended.
    ASSERT_TRUE(SUCCEEDED(under.mAppendable->Append(csq, 1, 4)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectAscii(sink, "bcd");
    ASSERT_TRUE(SUCCEEDED(sink->Reset()));

    ASSERT_TRUE(SUCCEEDED(under.mAppendable->Append('Z')));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectAscii(sink, "Z");
    ASSERT_TRUE(SUCCEEDED(sink->Reset()));

    // A null sequence appends the same four letters appending "null" would.
    ASSERT_TRUE(SUCCEEDED(under.mAppendable->Append((ICharSequence*)nullptr)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectAscii(sink, "null");
}

TEST(OutputStreamWriterTest, GetEncoding)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    String encoding;
    ASSERT_TRUE(SUCCEEDED(under.mOsw->GetEncoding(encoding)));
    EXPECT_TRUE(encoding.Equals("UTF-8"));

    // An alias resolves to the canonical name of the charset.
    UnderTest aliased = MakeWriter(IOutputStream::Probe(sink), String("utf-8"));
    ASSERT_FALSE(aliased.IsNull());
    ASSERT_TRUE(SUCCEEDED(aliased.mOsw->GetEncoding(encoding)));
    EXPECT_TRUE(encoding.Equals("UTF-8"));
}

TEST(OutputStreamWriterTest, FlushHandsTheBytesOverWithoutClosing)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("abc"))));

    // The characters are still held by the encoder at this point.
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    EXPECT_EQ(3, SinkSize(sink));
    ExpectAscii(sink, "abc");
}

TEST(OutputStreamWriterTest, CloseFlushesAndThenRefusesWrites)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("abc"))));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Close()));
    ExpectAscii(sink, "abc");

    EXPECT_EQ(E_IO_EXCEPTION, under.mWriter->Write(String("more")));
    EXPECT_EQ(E_IO_EXCEPTION, under.mWriter->Write((Integer)'x'));
    EXPECT_EQ(E_IO_EXCEPTION, under.mWriter->Flush());
}

TEST(OutputStreamWriterTest, UnsupportedEncoding)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);

    AutoPtr<IOutputStreamWriter> writer;
    ECode ec = COutputStreamWriter::New(
            IOutputStream::Probe(sink), String("no-such-charset-xyz"),
            IID_IOutputStreamWriter, (IInterface**)&writer);
    EXPECT_EQ(E_UNSUPPORTED_ENCODING_EXCEPTION, ec);
}

TEST(OutputStreamWriterTest, WritesLatin1AsSingleBytes)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("ISO-8859-1"));
    ASSERT_FALSE(under.IsNull());

    Array<Char> buffer(4);
    buffer[0] = 'c';
    buffer[1] = 'a';
    buffer[2] = 'f';
    buffer[3] = 0x00E9;

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(buffer, 0, 4)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));

    const Byte expected[] = { (Byte)'c', (Byte)'a', (Byte)'f', (Byte)0xE9 };
    ExpectBytes(sink, expected, 4);
}

TEST(OutputStreamWriterTest, WritesGbkAsDoubleBytes)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("GBK"));
    ASSERT_FALSE(under.IsNull());

    Array<Char> buffer(2);
    buffer[0] = 0x4E2D;
    buffer[1] = 0x6587;

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(buffer, 0, 2)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));

    const Byte expected[] = {
        (Byte)0xD6, (Byte)0xD0,     // U+4E2D
        (Byte)0xCE, (Byte)0xC4,     // U+6587
    };
    ExpectBytes(sink, expected, 4);
}

TEST(OutputStreamWriterTest, WritesTheFileThroughAFileOutputStream)
{
    DeleteTestFile();

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(
            String(kTestFile), IID_IOutputStream, (IInterface**)&out)));

    {
        UnderTest under = MakeWriter(out, String("UTF-8"));
        ASSERT_FALSE(under.IsNull());

        Array<Char> text;
        MakeTextChars(text);
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(text, 0, kTextLength)));
        // Closing the writer is what hands the trailing bytes over.
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Close()));
    }

    Array<Byte> bytes;
    Integer n = ReadFileBytes(bytes);
    ASSERT_EQ(kUtf8Length, n);
    for (Integer i = 0;  i < kUtf8Length;  i++) {
        EXPECT_EQ((Integer)(kUtf8[i] & 0xff), (Integer)(bytes[i] & 0xff))
                << "byte at index " << i;
    }

    DeleteTestFile();
}

/*
 * A code point above the basic plane written through the writer: a String holds
 * it as one Char here (java spells it as two chars), and it leaves the writer as
 * the four bytes of its UTF-8 sequence.
 */
TEST(OutputStreamWriterTest, WritesACodePointAboveThePlane)
{
    static const Byte kExpected[] = {
        (Byte)'a', (Byte)0xF0, (Byte)0x9D, (Byte)0x84, (Byte)0x9E, (Byte)'b',
    };
    static const Integer kExpectedLength =
            (Integer)(sizeof(kExpected) / sizeof(kExpected[0]));

    {
        AutoPtr<IByteArrayOutputStream> sink = MakeSink();
        ASSERT_TRUE(sink != nullptr);
        UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
        ASSERT_FALSE(under.IsNull());

        // "a", U+1D11E, "b" as a String.
        String text = String("a") + String("\xf0\x9d\x84\x9e") + String("b");
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(text)));
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
        ExpectBytes(sink, kExpected, kExpectedLength);
    }

    {
        // The same three, one at a time: the writer hands the code point to the
        // encoder as one char, and the encoder splits it into the pair that
        // UTF-8 spells as four bytes.
        AutoPtr<IByteArrayOutputStream> sink = MakeSink();
        ASSERT_TRUE(sink != nullptr);
        UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
        ASSERT_FALSE(under.IsNull());

        ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)'a')));
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)0x1D11E)));
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)'b')));
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
        ExpectBytes(sink, kExpected, kExpectedLength);
    }

    {
        // And the same text written into a writer whose encoder is asked again
        // and again: the bytes of the plane char are not lost between the
        // writes.
        AutoPtr<IByteArrayOutputStream> sink = MakeSink();
        ASSERT_TRUE(sink != nullptr);
        UnderTest under = MakeWriter(IOutputStream::Probe(sink), String("UTF-8"));
        ASSERT_FALSE(under.IsNull());

        for (Integer i = 0;  i < 8;  i++) {
            ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)0x1D11E)));
        }
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));

        String text;
        ASSERT_TRUE(SUCCEEDED(sink->ToString(text)));
        // Eight of them, four bytes each, in UTF-8: what was written is what
        // comes back when it is read as UTF-8.
        Array<Byte>* held = nullptr;
        ASSERT_TRUE(SUCCEEDED(sink->ToByteArray(&held)));
        Array<Byte> bytes;
        if (nullptr != held) {
            bytes = *held;
            delete held;
        }
        EXPECT_EQ(32, bytes.GetLength());
        EXPECT_EQ((Byte)0xF0, bytes[0]);
        EXPECT_EQ((Byte)0x9D, bytes[1]);
        EXPECT_EQ((Byte)0x84, bytes[2]);
        EXPECT_EQ((Byte)0x9E, bytes[3]);
        EXPECT_EQ((Byte)0x9E, bytes[31]);
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
