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

// The ways between channels and streams, asked for the first time: what
// harmony's java/nio/channels/ChannelsTest asks of the six factories. What is
// answered is a view and not a copy, and closing one end closes the other.

#include "como/io/Channels.h"
#include "como/io/ByteBufferFactory.h"
#include "como.io.CByteArrayInputStream.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CPipe.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IByteArrayInputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IReader.h"
#include "como.io.IWriter.h"
#include "como.io.channels.IPipe.h"
#include "como.io.channels.IReadableByteChannel.h"
#include "como.io.channels.IWritableByteChannel.h"
#include "como/io/charset/CharsetFactory.h"
#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetDecoder.h"
#include "como.io.charset.ICharsetEncoder.h"
#include <gtest/gtest.h>
#include <string>

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::ByteBufferFactory;
using como::io::Channels;
using como::io::CByteArrayInputStream;
using como::io::CByteArrayOutputStream;
using como::io::CPipe;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::io::IByteArrayInputStream;
using como::io::IByteArrayOutputStream;
using como::io::IID_IByteArrayInputStream;
using como::io::IID_IByteArrayOutputStream;
using como::io::IInputStream;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IOutputStream;
using como::io::IID_IReader;
using como::io::IID_IWriter;
using como::io::IReader;
using como::io::IWriter;
using como::io::channels::IPipe;
using como::io::channels::IID_IPipe;
using como::io::channels::IReadableByteChannel;
using como::io::channels::IWritableByteChannel;
using como::io::charset::CharsetFactory;
using como::io::charset::ICharset;
using como::io::charset::ICharsetDecoder;
using como::io::charset::ICharsetEncoder;

namespace {

/** A pipe whose two ends are used as channels. */
AutoPtr<IPipe> APipe()
{
    AutoPtr<IPipe> pipe;
    if (FAILED(CPipe::New(IID_IPipe, (IInterface**)&pipe))) {
        return nullptr;
    }
    return pipe;
}

AutoPtr<IByteBuffer> RoomFor(Integer capacity)
{
    IByteBuffer* made = nullptr;
    if (FAILED(ByteBufferFactory::Allocate(capacity, &made)) || nullptr == made) {
        return nullptr;
    }
    AutoPtr<IByteBuffer> buffer = made;
    made->Release();
    return buffer;
}

/** What a byte buffer holds from its start to its position. */
std::string WrittenIn(IByteBuffer* buffer)
{
    Integer pos = 0;
    IBuffer::Probe(buffer)->GetPosition(pos);
    std::string out;
    for (Integer i = 0; i < pos; i++) {
        Byte b = 0;
        if (FAILED(buffer->Get(i, b))) {
            return "<no byte>";
        }
        out += (char)b;
    }
    return out;
}

AutoPtr<ICharsetDecoder> ADecoderOf(const char* name)
{
    AutoPtr<ICharset> cs;
    if (FAILED(CharsetFactory::ForName(String(name), cs)) || cs == nullptr) {
        return nullptr;
    }
    AutoPtr<ICharsetDecoder> decoder;
    if (FAILED(cs->NewDecoder(decoder))) {
        return nullptr;
    }
    return decoder;
}

AutoPtr<ICharsetEncoder> AnEncoderOf(const char* name)
{
    AutoPtr<ICharset> cs;
    if (FAILED(CharsetFactory::ForName(String(name), cs)) || cs == nullptr) {
        return nullptr;
    }
    AutoPtr<ICharsetEncoder> encoder;
    if (FAILED(cs->NewEncoder(encoder))) {
        return nullptr;
    }
    return encoder;
}

}  // namespace

TEST(ChannelsTest, AStreamIsTheChannelItWasMadeOver)
{
    AutoPtr<IPipe> pipe = APipe();
    ASSERT_TRUE(pipe != nullptr);
    AutoPtr<IReadableByteChannel> source;
    AutoPtr<IWritableByteChannel> sink;
    ASSERT_EQ(NOERROR, pipe->GetSource(source));
    ASSERT_EQ(NOERROR, pipe->GetSink(sink));

    AutoPtr<IOutputStream> out;
    ASSERT_EQ(NOERROR, Channels::NewOutputStream(sink.Get(), out));
    ASSERT_TRUE(out != nullptr);
    AutoPtr<IInputStream> in;
    ASSERT_EQ(NOERROR, Channels::NewInputStream(source.Get(), in));
    ASSERT_TRUE(in != nullptr);

    Array<Byte> text(5);
    const char* said = "hello";
    for (Integer i = 0; i < 5; i++) {
        text[i] = (Byte)said[i];
    }
    ASSERT_EQ(NOERROR, out->Write(text, 0, 5));

    Array<Byte> got(8);
    Integer n = 0;
    ASSERT_EQ(NOERROR, in->Read(got, 0, 5, n));
    EXPECT_EQ(5, n);
    std::string what;
    for (Integer i = 0; i < n; i++) {
        what += (char)got[i];
    }
    EXPECT_STREQ("hello", what.c_str());

    // Closing the stream closes the channel behind it, and then nothing more
    // is coming (java's stream answers -1 as well).
    ASSERT_EQ(NOERROR, out->Close());
    Array<Byte> more(4);
    ASSERT_EQ(NOERROR, in->Read(more, 0, 4, n));
    EXPECT_EQ(-1, n);
    ASSERT_EQ(NOERROR, in->Close());
}

TEST(ChannelsTest, AChannelIsTheStreamItWasMadeOver)
{
    Array<Byte> held(3);
    held[0] = (Byte)'a';
    held[1] = (Byte)'b';
    held[2] = (Byte)'c';
    AutoPtr<IByteArrayInputStream> in;
    ASSERT_EQ(NOERROR, CByteArrayInputStream::New(held, IID_IByteArrayInputStream,
            (IInterface**)&in));
    ASSERT_TRUE(in != nullptr);
    AutoPtr<IReadableByteChannel> channel;
    ASSERT_EQ(NOERROR, Channels::NewChannel(IInputStream::Probe(in.Get()), channel));
    ASSERT_TRUE(channel != nullptr);

    AutoPtr<IByteBuffer> room = RoomFor(8);
    ASSERT_TRUE(room != nullptr);
    Integer n = 0;
    ASSERT_EQ(NOERROR, channel->Read(room.Get(), n));
    EXPECT_EQ(3, n);
    EXPECT_STREQ("abc", WrittenIn(room).c_str());

    // And a channel over an output stream writes what the stream holds.
    AutoPtr<IByteArrayOutputStream> sink;
    ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IByteArrayOutputStream,
            (IInterface**)&sink));
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IWritableByteChannel> writing;
    ASSERT_EQ(NOERROR, Channels::NewChannel(IOutputStream::Probe(sink.Get()), writing));
    ASSERT_TRUE(writing != nullptr);
    AutoPtr<IByteBuffer> toSend = RoomFor(2);
    ASSERT_TRUE(toSend != nullptr);
    ASSERT_EQ(NOERROR, toSend->Put((Byte)'o'));
    ASSERT_EQ(NOERROR, toSend->Put((Byte)'k'));
    ASSERT_EQ(NOERROR, IBuffer::Probe(toSend.Get())->Flip());
    ASSERT_EQ(NOERROR, writing->Write(toSend.Get(), n));
    EXPECT_EQ(2, n);
    Array<Byte>* all = nullptr;
    ASSERT_EQ(NOERROR, sink->ToByteArray(&all));
    ASSERT_TRUE(all != nullptr);
    ASSERT_EQ(2, all->GetLength());
    EXPECT_EQ((Byte)'o', (*all)[0]);
    EXPECT_EQ((Byte)'k', (*all)[1]);
    delete all;
}

TEST(ChannelsTest, AReaderAndAWriterOverAChannelCarryText)
{
    // A writer over a channel over a stream of bytes: what the writer writes
    // is what the stream holds. Then the same bytes back through a channel and
    // a reader - no pipe, so nothing waits.
    AutoPtr<IByteArrayOutputStream> sink;
    ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IByteArrayOutputStream,
            (IInterface**)&sink));
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IWritableByteChannel> writing;
    ASSERT_EQ(NOERROR, Channels::NewChannel(IOutputStream::Probe(sink.Get()), writing));
    ASSERT_TRUE(writing != nullptr);
    AutoPtr<ICharsetEncoder> encoder = AnEncoderOf("UTF-8");
    AutoPtr<ICharsetDecoder> decoder = ADecoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);
    ASSERT_TRUE(decoder != nullptr);
    AutoPtr<IWriter> writer;
    ASSERT_EQ(NOERROR, Channels::NewWriter(writing.Get(), encoder.Get(), 8, writer));
    ASSERT_TRUE(writer != nullptr);
    ASSERT_EQ(NOERROR, writer->Write((Integer)U'a'));
    ASSERT_EQ(NOERROR, writer->Write((Integer)U'b'));
    ASSERT_EQ(NOERROR, writer->Flush());

    Array<Byte>* held = nullptr;
    ASSERT_EQ(NOERROR, sink->ToByteArray(&held));
    ASSERT_TRUE(held != nullptr);
    ASSERT_EQ(2, held->GetLength());
    Array<Byte> bytes = *held;
    delete held;

    AutoPtr<IByteArrayInputStream> sourceStream;
    ASSERT_EQ(NOERROR, CByteArrayInputStream::New(bytes, IID_IByteArrayInputStream,
            (IInterface**)&sourceStream));
    ASSERT_TRUE(sourceStream != nullptr);
    AutoPtr<IReadableByteChannel> source;
    ASSERT_EQ(NOERROR, Channels::NewChannel(IInputStream::Probe(sourceStream.Get()), source));
    ASSERT_TRUE(source != nullptr);
    AutoPtr<IReader> reader;
    ASSERT_EQ(NOERROR, Channels::NewReader(source.Get(), decoder.Get(), 8, reader));
    ASSERT_TRUE(reader != nullptr);
    Integer c = -1;
    ASSERT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ((Integer)U'a', c);
    ASSERT_EQ(NOERROR, reader->Read(c));
    EXPECT_EQ((Integer)U'b', c);

    ASSERT_EQ(NOERROR, writer->Close());
    ASSERT_EQ(NOERROR, reader->Close());
}

TEST(ChannelsTest, WhatIsNotThereIsRefused)
{
    AutoPtr<IInputStream> in;
    AutoPtr<IOutputStream> out;
    AutoPtr<IReadableByteChannel> reading;
    AutoPtr<IWritableByteChannel> writing;
    AutoPtr<IReader> reader;
    AutoPtr<IWriter> writer;
    AutoPtr<ICharsetDecoder> decoder = ADecoderOf("UTF-8");
    AutoPtr<ICharsetEncoder> encoder = AnEncoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr && encoder != nullptr);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Channels::NewInputStream(nullptr, in));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Channels::NewOutputStream(nullptr, out));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Channels::NewChannel((IInputStream*)nullptr, reading));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, Channels::NewChannel((IOutputStream*)nullptr, writing));
    EXPECT_TRUE(in == nullptr && out == nullptr);
    EXPECT_TRUE(reading == nullptr && writing == nullptr);

    // A reader or a writer of nothing, of no decoder, or of a run that is not
    // a run at all.
    AutoPtr<IPipe> pipe = APipe();
    ASSERT_TRUE(pipe != nullptr);
    AutoPtr<IReadableByteChannel> source;
    AutoPtr<IWritableByteChannel> sink;
    ASSERT_EQ(NOERROR, pipe->GetSource(source));
    ASSERT_EQ(NOERROR, pipe->GetSink(sink));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            Channels::NewReader(nullptr, decoder.Get(), 8, reader));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            Channels::NewReader(source.Get(), nullptr, 8, reader));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            Channels::NewReader(source.Get(), decoder.Get(), -1, reader));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            Channels::NewWriter(nullptr, encoder.Get(), 8, writer));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            Channels::NewWriter(sink.Get(), nullptr, 8, writer));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            Channels::NewWriter(sink.Get(), encoder.Get(), -1, writer));

    // A run of nothing is answered: this tree's reader reads what the text
    // needs, so a capacity of nothing is a hint and not a refusal.
    EXPECT_EQ(NOERROR, Channels::NewReader(source.Get(), decoder.Get(), 0, reader));
    EXPECT_TRUE(reader != nullptr);
    EXPECT_EQ(NOERROR, reader->Close());
}

/**
 * A window that is not over the array, asked for in numbers wide enough that
 * their sum does not fit in a signed Integer. The place and the number are
 * added together before the sum is compared with the length of the array, so
 * the sum of the two widest there are comes out negative and answers that the
 * window is inside the array: what is read into a place that is not in the
 * array is read and then lost, and answered as read. java refuses the window
 * whatever the sum would have been, and the contract of IInputStream and
 * IOutputStream says the same. An array that is not there is refused as well.
 */
TEST(ChannelsTest, AWindowThatIsNotOverTheArrayIsRefused)
{
    AutoPtr<IPipe> pipe = APipe();
    ASSERT_TRUE(pipe != nullptr);
    AutoPtr<IReadableByteChannel> source;
    AutoPtr<IWritableByteChannel> sink;
    ASSERT_EQ(NOERROR, pipe->GetSource(source));
    ASSERT_EQ(NOERROR, pipe->GetSink(sink));

    AutoPtr<IOutputStream> out;
    ASSERT_EQ(NOERROR, Channels::NewOutputStream(sink.Get(), out));
    ASSERT_TRUE(out != nullptr);
    AutoPtr<IInputStream> in;
    ASSERT_EQ(NOERROR, Channels::NewInputStream(source.Get(), in));
    ASSERT_TRUE(in != nullptr);

    Array<Byte> text(4);
    for (Integer i = 0; i < 4; i++) {
        text[i] = (Byte)('a' + i);
    }

    // The sum of 0x7FFFFFFE and 3 does not fit in an Integer.
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(text, 0x7FFFFFFE, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(text, 1, 0x7FFFFFFF));

    // There is something in the pipe, so the read below takes it and has a
    // place to put it - a place that is not in the array.
    ASSERT_EQ(NOERROR, out->Write(text, 0, 4));

    Array<Byte> got(8);
    for (Integer i = 0; i < 8; i++) {
        got[i] = (Byte)0xEE;
    }
    Integer n = -1;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(got, 0x7FFFFFFE, 3, n));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(got, 1, 0x7FFFFFFF, n));
    for (Integer i = 0; i < 8; i++) {
        EXPECT_EQ((Byte)0xEE, got[i]) << "the array was written into at " << (long long)i;
    }

    // An array that is not there is refused rather than taken as an array of
    // no bytes: java answers a null array with a NullPointerException.
    Array<Byte> absent;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, out->Write(absent, 0, 0));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, in->Read(absent, 0, 0, n));

    ASSERT_EQ(NOERROR, in->Close());
    ASSERT_EQ(NOERROR, out->Close());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
