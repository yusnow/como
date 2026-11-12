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

// An array that is not there, handed to a stream.
//
// java asks such an array for its length before it asks anything else about
// it - `Reader.read(char[] cbuf)` is `read(cbuf, 0, cbuf.length)`, and the
// length of an array that is not there is a NullPointerException. Answering
// "nothing was read" or "nothing was written" instead leaves the caller with a
// silent no-op where java tells it what went wrong, and a caller that keeps
// going believes the stream is at its end.
//
// Every entry point below answered NOERROR with a count of nothing before this
// batch; each asks now, at the place java asks: after the state questions the
// method asks at its door (an open stream, a window inside the array) and
// before anything is read or written.
#include "como.io.CByteArrayInputStream.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CBufferedInputStream.h"
#include "como.io.CBufferedOutputStream.h"
#include "como.io.CBufferedReader.h"
#include "como.io.CBufferedWriter.h"
#include "como.io.CCharArrayReader.h"
#include "como.io.CCharArrayWriter.h"
#include "como.io.CLineNumberReader.h"
#include "como.io.CPrintWriter.h"
#include "como.io.CPushbackReader.h"
#include "como.io.CSequenceInputStream.h"
#include "como.io.CStringReader.h"
#include "como.io.CStringWriter.h"
#include "como.io.IByteBuffer.h"
#include "como.io.ICharBuffer.h"
#include "como/io/ByteBufferFactory.h"
#include "como/io/CharBufferFactory.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteArrayInputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.ICharArrayWriter.h"
#include "como.io.IStringWriter.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IReader.h"
#include "como.io.IWriter.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CByteArrayInputStream;
using como::io::CByteArrayOutputStream;
using como::io::CBufferedInputStream;
using como::io::CBufferedOutputStream;
using como::io::CBufferedReader;
using como::io::CBufferedWriter;
using como::io::CCharArrayReader;
using como::io::CCharArrayWriter;
using como::io::CLineNumberReader;
using como::io::CPrintWriter;
using como::io::CPushbackReader;
using como::io::CSequenceInputStream;
using como::io::CStringReader;
using como::io::CStringWriter;
using como::io::ByteBufferFactory;
using como::io::CharBufferFactory;
using como::io::IByteBuffer;
using como::io::ICharBuffer;
using como::io::IInputStream;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IID_IReader;
using como::io::IID_IStringWriter;
using como::io::IID_IWriter;
using como::io::ByteBufferFactory;
using como::io::CharBufferFactory;
using como::io::IByteBuffer;
using como::io::ICharBuffer;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IReader;
using como::io::ICharArrayWriter;
using como::io::IID_ICharArrayWriter;
using como::io::IStringWriter;
using como::io::IBuffer;
using como::io::IWriter;

/** A stream that holds four bytes, one for each of the letters of "abcd". */
static AutoPtr<IInputStream> ASourceOfFourBytes()
{
    Array<Byte> bytes(4);
    for (Integer i = 0; i < 4; i++) {
        bytes[i] = (Byte)('a' + i);
    }
    AutoPtr<IInputStream> in;
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in));
    return in;
}

/** A sink that keeps what is written into it. */
static AutoPtr<IOutputStream> ASinkForBytes()
{
    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(
            IID_IOutputStream, (IInterface**)&out));
    return out;
}

/** A reader over four characters, one for each of the letters of "abcd". */
static AutoPtr<IReader> ASourceOfFourChars()
{
    AutoPtr<IReader> in;
    EXPECT_EQ(NOERROR, CStringReader::New(
            String("abcd"), IID_IReader, (IInterface**)&in));
    return in;
}

/** A writer whose text can be asked for afterwards. */
static AutoPtr<IWriter> AWriterThatKeepsItsText(AutoPtr<IStringWriter>& sw)
{
    EXPECT_EQ(NOERROR, CStringWriter::New(IID_IStringWriter, (IInterface**)&sw));
    AutoPtr<IWriter> writer = IWriter::Probe(sw.Get());
    return writer;
}

TEST(NullArrayTest, AReaderHandedNoArrayRefusesRatherThanAnsweringTheEnd)
{
    Array<Char> absent;
    Integer number = 12345;

    // The base class: read(char[]) asks the array for its length first.
    {
        AutoPtr<IReader> in = ASourceOfFourChars();
        ASSERT_TRUE(in != nullptr);
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, in->Read(absent, number));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, in->Read(absent, 0, 0, number));

        // And the stream is where it was: the same four characters are still
        // there to be read.
        Array<Char> four(4);
        Integer got = -1;
        ASSERT_EQ(NOERROR, in->Read(four, got));
        ASSERT_EQ(4, got);
        EXPECT_EQ(U'a', four[0]);
    }

    // A reader that answers the window itself, over the same text.
    {
        AutoPtr<IReader> in = ASourceOfFourChars();
        AutoPtr<IReader> buffered;
        ASSERT_EQ(NOERROR, CBufferedReader::New(
                in.Get(), IID_IReader, (IInterface**)&buffered));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffered->Read(absent, 0, 0, number));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffered->Read(absent, number));
    }
    {
        AutoPtr<IReader> in = ASourceOfFourChars();
        AutoPtr<IReader> counting;
        ASSERT_EQ(NOERROR, CLineNumberReader::New(
                in.Get(), IID_IReader, (IInterface**)&counting));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, counting->Read(absent, 0, 0, number));
    }
    {
        AutoPtr<IReader> in = ASourceOfFourChars();
        AutoPtr<IReader> pushing;
        ASSERT_EQ(NOERROR, CPushbackReader::New(
                in.Get(), 8, IID_IReader, (IInterface**)&pushing));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, pushing->Read(absent, 0, 0, number));
    }
    {
        AutoPtr<IReader> in;
        ASSERT_EQ(NOERROR, CCharArrayReader::New(
                Array<Char>(0), IID_IReader, (IInterface**)&in));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, in->Read(absent, 0, 0, number));
    }
}

TEST(NullArrayTest, AWriterHandedNoArrayRefusesRatherThanWritingNothing)
{
    Array<Char> absent;

    {
        AutoPtr<ICharArrayWriter> kept;
        ASSERT_EQ(NOERROR, CCharArrayWriter::New(
                IID_ICharArrayWriter, (IInterface**)&kept));
        AutoPtr<IWriter> out = IWriter::Probe(kept.Get());
        ASSERT_TRUE(out != nullptr);
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, out->Write(absent, 0, 0));
        // Nothing was written: the text is still empty.
        String text;
        ASSERT_EQ(NOERROR, kept->ToString(text));
        EXPECT_STREQ("", text.string());
    }
    {
        AutoPtr<IStringWriter> sw;
        AutoPtr<IWriter> writer = AWriterThatKeepsItsText(sw);
        ASSERT_TRUE(writer != nullptr);
        AutoPtr<IWriter> buffered;
        ASSERT_EQ(NOERROR, CBufferedWriter::New(
                writer.Get(), IID_IWriter, (IInterface**)&buffered));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffered->Write(absent, 0, 0));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffered->Write(absent));
    }
    {
        AutoPtr<IStringWriter> sw;
        AutoPtr<IWriter> writer = AWriterThatKeepsItsText(sw);
        ASSERT_TRUE(writer != nullptr);
        AutoPtr<IWriter> printing;
        ASSERT_EQ(NOERROR, CPrintWriter::New(
                writer.Get(), IID_IWriter, (IInterface**)&printing));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, printing->Write(absent));
    }
}

TEST(NullArrayTest, AByteStreamHandedNoArrayRefusesRatherThanAnsweringNothing)
{
    Array<Byte> absent;
    Integer number = 12345;

    {
        AutoPtr<IInputStream> in = ASourceOfFourBytes();
        ASSERT_TRUE(in != nullptr);
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, in->Read(absent, number));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, in->Read(absent, 0, 0, number));

        // The four bytes are still there.
        Array<Byte> four(4);
        Integer got = -1;
        ASSERT_EQ(NOERROR, in->Read(four, got));
        ASSERT_EQ(4, got);
        EXPECT_EQ((Byte)'a', four[0]);
    }
    {
        AutoPtr<IInputStream> in = ASourceOfFourBytes();
        AutoPtr<IInputStream> buffering;
        ASSERT_EQ(NOERROR, CBufferedInputStream::New(
                in.Get(), IID_IInputStream, (IInterface**)&buffering));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffering->Read(absent, number));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffering->Read(absent, 0, 0, number));
    }
    {
        AutoPtr<IInputStream> one = ASourceOfFourBytes();
        AutoPtr<IInputStream> two = ASourceOfFourBytes();
        AutoPtr<IInputStream> joined;
        ASSERT_EQ(NOERROR, CSequenceInputStream::New(one.Get(), two.Get(),
                IID_IInputStream, (IInterface**)&joined));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, joined->Read(absent, number));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, joined->Read(absent, 0, 0, number));
    }
    {
        AutoPtr<IOutputStream> out = ASinkForBytes();
        ASSERT_TRUE(out != nullptr);
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, out->Write(absent));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, out->Write(absent, 0, 0));
    }
    {
        AutoPtr<IOutputStream> sink = ASinkForBytes();
        AutoPtr<IOutputStream> buffering;
        ASSERT_EQ(NOERROR, CBufferedOutputStream::New(
                sink.Get(), IID_IOutputStream, (IInterface**)&buffering));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffering->Write(absent));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, buffering->Write(absent, 0, 0));
    }
}

/**
 * The same question asked of a buffer. `ByteBuffer.get(byte[] dst)` is
 * `get(dst, 0, dst.length)` in java, and an array that is not there has no
 * length to ask for; the window check of this tree passes for an offset of
 * nothing and a length of nothing, so the call was answered with a silent
 * no-op. All eight ways (get/put, whole array and window) are asked here.
 */
TEST(NullArrayTest, ABufferHandedNoArrayRefusesRatherThanAnsweringNothing)
{
    Array<Byte> noBytes;
    Array<Char> noChars;

    AutoPtr<IByteBuffer> bytes;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Allocate(8, (IByteBuffer**)&bytes));
    ASSERT_TRUE(bytes != nullptr);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, bytes->Get(noBytes));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, bytes->Get(noBytes, 0, 0));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, bytes->Put(noBytes));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, bytes->Put(noBytes, 0, 0));

    // And the buffer is where it was: eight bytes can still be put in and
    // asked for.
    Array<Byte> eight(8);
    for (Integer i = 0; i < 8; i++) {
        eight[i] = (Byte)i;
    }
    ASSERT_EQ(NOERROR, bytes->Put(eight));
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(bytes.Get());
    ASSERT_TRUE(asBuffer != nullptr);
    ASSERT_EQ(NOERROR, asBuffer->Flip());
    Array<Byte> back(8);
    ASSERT_EQ(NOERROR, bytes->Get(back));
    EXPECT_EQ((Byte)7, back[7]);

    AutoPtr<ICharBuffer> chars;
    ASSERT_EQ(NOERROR, CharBufferFactory::Allocate(4, (ICharBuffer**)&chars));
    ASSERT_TRUE(chars != nullptr);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, chars->Get(noChars));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, chars->Get(noChars, 0, 0));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, chars->Put(noChars));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, chars->Put(noChars, 0, 0));
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
