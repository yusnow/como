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

#include "como.io.CBufferedOutputStream.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.IBufferedOutputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IOutputStream.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CBufferedOutputStream;
using como::io::CByteArrayOutputStream;
using como::io::E_IO_EXCEPTION;
using como::io::IBufferedOutputStream;
using como::io::IByteArrayOutputStream;
using como::io::ICloseable;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IOutputStream;
using como::io::IOutputStream;

static Integer Expected(Integer index)
{
    return (index * 7) % 256;
}

static Array<Byte> MakeBytes(Integer length)
{
    Array<Byte> bytes(length);
    if (bytes.IsNull()) {
        return bytes;
    }
    for (Integer i = 0;  i < length;  i++) {
        bytes[i] = (Byte)Expected(i);
    }
    return bytes;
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

static AutoPtr<IOutputStream> MakeBuffered(
    IByteArrayOutputStream* sink, Integer size, Boolean withSize = true)
{
    IOutputStream* sinkOut = IOutputStream::Probe(sink);
    if (sinkOut == nullptr) {
        return nullptr;
    }

    AutoPtr<IOutputStream> out;
    ECode ec = withSize
            ? CBufferedOutputStream::New(sinkOut, size, IID_IOutputStream, (IInterface**)&out)
            : CBufferedOutputStream::New(sinkOut, IID_IOutputStream, (IInterface**)&out);
    if (FAILED(ec)) {
        return nullptr;
    }
    return out;
}

static Integer SinkSize(IByteArrayOutputStream* sink)
{
    Integer size = -1;
    EXPECT_TRUE(SUCCEEDED(sink->GetSize(size)));
    return size;
}

static void ExpectSink(
    IByteArrayOutputStream* sink, const Array<Byte>& expected, Integer length)
{
    ASSERT_EQ(length, SinkSize(sink));

    Array<Byte> actual;
    Array<Byte>* actualHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(sink->ToByteArray(&actualHeld)));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(length, (Integer)actual.GetLength());
    for (Integer i = 0;  i < length;  i++) {
        EXPECT_EQ((Integer)(expected[i] & 0xff), (Integer)(actual[i] & 0xff))
                << "byte at index " << i;
    }
}

TEST(BufferedOutputStreamTest, NothingReachesSinkBeforeFlush)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    // Writes only fill the internal buffer, the sink is untouched.
    for (Integer i = 0;  i < 7;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(Expected(i))));
    }
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    EXPECT_EQ(7, SinkSize(sink));

    Array<Byte> expected = MakeBytes(7);
    ExpectSink(sink, expected, 7);
}

TEST(BufferedOutputStreamTest, WriteOneByteAtATime)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> expected = MakeBytes(20);
    for (Integer i = 0;  i < 20;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(expected[i])));
    }

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, expected, 20);
}

TEST(BufferedOutputStreamTest, BufferAutoFlushesWhenFull)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 4);
    ASSERT_TRUE(out != nullptr);

    // Filling the buffer exactly does not push anything out; the drain
    // happens at the start of the write that would overflow it.
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(Expected(i))));
    }
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Write(Expected(4))));
    EXPECT_EQ(4, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    Array<Byte> expected = MakeBytes(5);
    ExpectSink(sink, expected, 5);
}

TEST(BufferedOutputStreamTest, WriteArrayOverloadIsBuffered)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 16);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> buffer = MakeBytes(6);
    ASSERT_TRUE(SUCCEEDED(out->Write(buffer)));
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, buffer, 6);
}

TEST(BufferedOutputStreamTest, WriteAcrossBufferBoundary)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> first = MakeBytes(5);
    ASSERT_TRUE(SUCCEEDED(out->Write(first, 0, 5)));
    EXPECT_EQ(0, SinkSize(sink));

    // Six more bytes do not fit behind the five already buffered, so the
    // buffer is drained first and the block takes its place.
    Array<Byte> all = MakeBytes(11);
    ASSERT_TRUE(SUCCEEDED(out->Write(all, 5, 6)));
    EXPECT_EQ(5, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, all, 11);
}

TEST(BufferedOutputStreamTest, LargeBlockBypassesBuffer)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 4);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> small = MakeBytes(3);
    ASSERT_TRUE(SUCCEEDED(out->Write(small, 0, 3)));
    EXPECT_EQ(0, SinkSize(sink));

    // A block at least as large as the buffer skips it entirely, but the
    // pending bytes go out first so the ordering is preserved.
    Array<Byte> all = MakeBytes(13);
    ASSERT_TRUE(SUCCEEDED(out->Write(all, 3, 10)));
    EXPECT_EQ(13, SinkSize(sink));

    ExpectSink(sink, all, 13);
}

TEST(BufferedOutputStreamTest, ZeroLengthWrite)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> buffer = MakeBytes(4);
    ASSERT_TRUE(SUCCEEDED(out->Write(buffer, 0, 0)));
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    EXPECT_EQ(0, SinkSize(sink));
}

TEST(BufferedOutputStreamTest, WriteOutOfBounds)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> buffer = MakeBytes(4);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(buffer, -1, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(buffer, 0, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(buffer, 2, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(buffer, 5, 0));
}

TEST(BufferedOutputStreamTest, FlushIsIdempotent)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> expected = MakeBytes(3);
    ASSERT_TRUE(SUCCEEDED(out->Write(expected, 0, 3)));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, expected, 3);
}

TEST(BufferedOutputStreamTest, CloseFlushes)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> expected = MakeBytes(5);
    ASSERT_TRUE(SUCCEEDED(out->Write(expected, 0, 5)));
    EXPECT_EQ(0, SinkSize(sink));

    ICloseable* closeable = ICloseable::Probe(out);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    ExpectSink(sink, expected, 5);
}

TEST(BufferedOutputStreamTest, ClosedStreamRejectsFurtherWrites)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    ASSERT_TRUE(SUCCEEDED(out->Write(Expected(0))));

    ICloseable* closeable = ICloseable::Probe(out);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    EXPECT_EQ(E_IO_EXCEPTION, out->Write(Expected(1)));

    Array<Byte> buffer = MakeBytes(4);
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(buffer, 0, 2));

    EXPECT_EQ(E_IO_EXCEPTION, out->Flush());

    // Closing twice is harmless.
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));
}

TEST(BufferedOutputStreamTest, DefaultBufferSize)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 0, false);
    ASSERT_TRUE(out != nullptr);

    // Chunks small enough to be buffered, but far more of them than the
    // default buffer holds, so it has to drain on the way through.
    Array<Byte> expected = MakeBytes(20000);
    for (Integer offset = 0;  offset < 20000;  offset += 9) {
        Integer size = ((20000 - offset) < 9) ? (20000 - offset) : 9;
        ASSERT_TRUE(SUCCEEDED(out->Write(expected, offset, size)));
    }
    // The buffer drained along the way without any explicit flush, but the
    // tail is still held back.
    Integer drained = SinkSize(sink);
    EXPECT_GT(drained, 0);
    EXPECT_LT(drained, 20000);

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, expected, 20000);
}

TEST(BufferedOutputStreamTest, ConstructorRejectsBadArguments)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    IOutputStream* sinkOut = IOutputStream::Probe(sink);
    ASSERT_TRUE(sinkOut != nullptr);

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CBufferedOutputStream::New(
            nullptr, IID_IOutputStream, (IInterface**)&out));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedOutputStream::New(
            sinkOut, 0, IID_IOutputStream, (IInterface**)&out));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedOutputStream::New(
            sinkOut, -8, IID_IOutputStream, (IInterface**)&out));
}

TEST(BufferedOutputStreamTest, InterfaceExposesStreamMethods)
{
    // IBufferedOutputStream declares the byte oriented methods a second time,
    // so a caller holding that interface must not have to probe for
    // IOutputStream; this walks the whole surface through the interface.
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    IBufferedOutputStream* buffered = IBufferedOutputStream::Probe(out);
    ASSERT_TRUE(buffered != nullptr);

    Array<Byte> expected(7);
    ASSERT_FALSE(expected.IsNull());
    for (Integer i = 0;  i < 3;  i++) {
        expected[i] = (Byte)Expected(i);
        ASSERT_TRUE(SUCCEEDED(buffered->Write(expected[i])));
    }
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(buffered->Flush()));
    EXPECT_EQ(3, SinkSize(sink));

    // Write(buffer) is the overload the class inherits instead of overriding,
    // so it is the one that depends on the new declaration.
    Array<Byte> block = MakeBytes(4);
    ASSERT_TRUE(SUCCEEDED(buffered->Write(block)));
    for (Integer i = 0;  i < 4;  i++) {
        expected[3 + i] = block[i];
    }

    ASSERT_TRUE(SUCCEEDED(buffered->Close()));
    ExpectSink(sink, expected, 7);
    EXPECT_EQ(E_IO_EXCEPTION, buffered->Write(Expected(9)));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
