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

#include "como.io.CByteArrayOutputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IFlushable.h"
#include "como.io.IOutputStream.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CByteArrayOutputStream;
using como::io::IByteArrayOutputStream;
using como::io::ICloseable;
using como::io::IFlushable;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IOutputStream;
using como::io::IOutputStream;

/*
 * 0x80 and 0xFF are negative when held in a signed Byte, so they are the
 * bytes that catch a missing zero extension on the way out.
 */
static const Integer kRaw[] = { 0x00, 0x41, 0x7F, 0x80, 0xFE, 0xFF };
static const Integer kRawLength = (Integer)(sizeof(kRaw) / sizeof(kRaw[0]));

static AutoPtr<IByteArrayOutputStream> MakeStream(
    Integer initialSize, Boolean withSize = true)
{
    AutoPtr<IByteArrayOutputStream> stream;
    ECode ec = withSize
            ? CByteArrayOutputStream::New(
                    initialSize, IID_IByteArrayOutputStream, (IInterface**)&stream)
            : CByteArrayOutputStream::New(
                    IID_IByteArrayOutputStream, (IInterface**)&stream);
    if (FAILED(ec)) {
        return nullptr;
    }
    return stream;
}

static AutoPtr<IByteArrayOutputStream> MakeStream()
{
    return MakeStream(0, false);
}

static Integer SizeOf(IByteArrayOutputStream* stream)
{
    Integer size = -1;
    EXPECT_TRUE(SUCCEEDED(stream->GetSize(size)));
    return size;
}

static void ExpectBytes(
    IByteArrayOutputStream* stream, const Integer* expected, Integer length)
{
    ASSERT_EQ(length, SizeOf(stream));

    Array<Byte> actual;
    Array<Byte>* actualHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(stream->ToByteArray(&actualHeld)));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(length, (Integer)actual.GetLength());
    for (Integer i = 0;  i < length;  i++) {
        EXPECT_EQ(expected[i], (Integer)(actual[i] & 0xff)) << "byte at index " << i;
    }
}

TEST(ByteArrayOutputStreamTest, StartsEmpty)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    EXPECT_EQ(0, SizeOf(stream));

    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(stream->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    EXPECT_EQ(0, (Integer)bytes.GetLength());

    // An empty String is the one that holds no byte at all, which is what
    // COMO answers for a stream nothing was written to yet.
    String text;
    ASSERT_TRUE(SUCCEEDED(stream->ToString(text)));
    EXPECT_EQ(0, text.GetByteLength());
}

TEST(ByteArrayOutputStreamTest, WriteOneByteAtATime)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    for (Integer i = 0;  i < kRawLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(kRaw[i])));
        EXPECT_EQ(i + 1, SizeOf(stream));
    }

    ExpectBytes(stream, kRaw, kRawLength);
}

TEST(ByteArrayOutputStreamTest, WriteAnArray)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> bytes(kRawLength);
    ASSERT_FALSE(bytes.IsNull());
    for (Integer i = 0;  i < kRawLength;  i++) {
        bytes[i] = (Byte)kRaw[i];
    }

    ASSERT_TRUE(SUCCEEDED(out->Write(bytes)));
    ExpectBytes(stream, kRaw, kRawLength);
}

TEST(ByteArrayOutputStreamTest, WriteAWindowOfAnArray)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> bytes(10);
    ASSERT_FALSE(bytes.IsNull());
    for (Integer i = 0;  i < 10;  i++) {
        bytes[i] = (Byte)i;
    }

    ASSERT_TRUE(SUCCEEDED(out->Write(bytes, 3, 4)));
    const Integer expected[] = { 3, 4, 5, 6 };
    ExpectBytes(stream, expected, 4);
}

TEST(ByteArrayOutputStreamTest, WriteRejectsAWindowOutsideTheArray)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> bytes(4);
    ASSERT_FALSE(bytes.IsNull());

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(bytes, -1, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(bytes, 5, 0));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(bytes, 0, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(bytes, 2, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            out->Write(bytes, 1, 0x7fffffff));
    EXPECT_EQ(0, SizeOf(stream));
}

TEST(ByteArrayOutputStreamTest, TheCollectedBytesGrowPastTheInitialSize)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream(4);
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    const Integer length = 200;
    for (Integer i = 0;  i < length;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(i % 251)));
    }

    ASSERT_EQ(length, SizeOf(stream));
    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(stream->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    ASSERT_EQ(length, (Integer)bytes.GetLength());
    for (Integer i = 0;  i < length;  i++) {
        ASSERT_EQ(i % 251, (Integer)(bytes[i] & 0xff)) << "byte at index " << i;
    }
}

TEST(ByteArrayOutputStreamTest, AnInitialSizeOfZeroStillCollectsBytes)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream(0);
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    ASSERT_TRUE(SUCCEEDED(out->Write(0x41)));
    EXPECT_EQ(1, SizeOf(stream));
}

TEST(ByteArrayOutputStreamTest, ANegativeInitialSizeIsRefused)
{
    AutoPtr<IByteArrayOutputStream> stream;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CByteArrayOutputStream::New(
                    -1, IID_IByteArrayOutputStream, (IInterface**)&stream));
    EXPECT_TRUE(stream == nullptr);
}

TEST(ByteArrayOutputStreamTest, ToStringDecodesTheCollectedBytes)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    const char* text = "como ByteArrayOutputStream";
    for (Integer i = 0;  text[i] != '\0';  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write((Integer)(text[i] & 0xff))));
    }

    String desc;
    ASSERT_TRUE(SUCCEEDED(stream->ToString(desc)));
    EXPECT_STREQ(text, desc.string());

    // The overload that names a charset is not implemented yet. It goes
    // through StringUtils::ToString, which is a stub that answers
    // E_UNSUPPORTED_OPERATION_EXCEPTION for every charset. Routing it to
    // Charset::Decode does not help either: Decode answers NOERROR and leaves
    // the CharBuffer empty whenever ThreadLocalCoders has no decoder for the
    // charset, and that is the case today, so the caller would dereference an
    // empty CharBuffer and crash. Left as a comment, so that the day a decoder
    // exists the test does not stand in the way.
}

TEST(ByteArrayOutputStreamTest, ResetStartsTheCollectionOver)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    for (Integer i = 0;  i < kRawLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(kRaw[i])));
    }
    ASSERT_EQ(kRawLength, SizeOf(stream));

    ASSERT_TRUE(SUCCEEDED(stream->Reset()));
    EXPECT_EQ(0, SizeOf(stream));

    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(stream->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    EXPECT_EQ(0, (Integer)bytes.GetLength());

    // The array is kept for reuse, so collecting starts from zero again.
    ASSERT_TRUE(SUCCEEDED(out->Write(0x41)));
    const Integer expected[] = { 0x41 };
    ExpectBytes(stream, expected, 1);
}

TEST(ByteArrayOutputStreamTest, WriteToHandsTheContentToAnotherStream)
{
    AutoPtr<IByteArrayOutputStream> source = MakeStream();
    ASSERT_TRUE(source != nullptr);
    AutoPtr<IOutputStream> out = IOutputStream::Probe(source);
    ASSERT_TRUE(out != nullptr);
    for (Integer i = 0;  i < kRawLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(kRaw[i])));
    }

    AutoPtr<IByteArrayOutputStream> sink = MakeStream();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> sinkOut = IOutputStream::Probe(sink);
    ASSERT_TRUE(sinkOut != nullptr);

    ASSERT_TRUE(SUCCEEDED(source->WriteTo(sinkOut)));
    ExpectBytes(sink, kRaw, kRawLength);
    // Writing the content out leaves it where it was.
    EXPECT_EQ(kRawLength, SizeOf(source));
}

TEST(ByteArrayOutputStreamTest, WriteToRefusesANullStream)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, stream->WriteTo(nullptr));
}

TEST(ByteArrayOutputStreamTest, CloseAndFlushChangeNothing)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);
    ASSERT_TRUE(SUCCEEDED(out->Write(0x41)));

    ICloseable* closeable = ICloseable::Probe(stream);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    IFlushable* flushable = IFlushable::Probe(stream);
    ASSERT_TRUE(flushable != nullptr);
    ASSERT_TRUE(SUCCEEDED(flushable->Flush()));

    // A ByteArrayOutputStream goes on collecting after close, as in Java.
    ASSERT_TRUE(SUCCEEDED(out->Write(0x42)));
    String desc;
    ASSERT_TRUE(SUCCEEDED(stream->ToString(desc)));
    EXPECT_STREQ("AB", desc.string());
}

TEST(ByteArrayOutputStreamTest, InterfaceExposesTheStreamMethods)
{
    // IByteArrayOutputStream declares the accessors of the buffer a second
    // time, so a caller holding that interface must not have to probe for
    // another one; this walks the whole surface through the interface.
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CByteArrayOutputStream::New(
            IID_IOutputStream, (IInterface**)&out)));
    IByteArrayOutputStream* array = IByteArrayOutputStream::Probe(out);
    ASSERT_TRUE(array != nullptr);

    ASSERT_TRUE(SUCCEEDED(out->Write(0x63)));
    ASSERT_TRUE(SUCCEEDED(out->Write(0x6F)));
    ASSERT_TRUE(SUCCEEDED(out->Write(0x6D)));
    ASSERT_TRUE(SUCCEEDED(out->Write(0x6F)));

    EXPECT_EQ(4, SizeOf(array));

    String desc;
    ASSERT_TRUE(SUCCEEDED(array->ToString(desc)));
    EXPECT_STREQ("como", desc.string());

    ASSERT_TRUE(SUCCEEDED(array->Reset()));
    EXPECT_EQ(0, SizeOf(array));

    // WriteTo through the interface itself, into a second stream.
    ASSERT_TRUE(SUCCEEDED(out->Write(0x21)));
    ASSERT_TRUE(SUCCEEDED(array->WriteTo(out)));
    EXPECT_EQ(2, SizeOf(array));

    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(array->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    ASSERT_EQ(2, (Integer)bytes.GetLength());
    EXPECT_EQ(0x21, (Integer)(bytes[0] & 0xff));
    EXPECT_EQ(0x21, (Integer)(bytes[1] & 0xff));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
