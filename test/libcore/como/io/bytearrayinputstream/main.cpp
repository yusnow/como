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

#include "como.io.CByteArrayInputStream.h"
#include "como.io.IByteArrayInputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IInputStream.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::CByteArrayInputStream;
using como::io::IByteArrayInputStream;
using como::io::ICloseable;
using como::io::IID_IInputStream;
using como::io::IInputStream;

/*
 * 0x80 and 0xFF are negative when held in a signed Byte, so they are the
 * cases that catch a missing zero extension in read().
 */
static const Integer kRaw[] = { 0x00, 0x41, 0x7F, 0x80, 0xFE, 0xFF };
static const Integer kRawLength = (Integer)(sizeof(kRaw) / sizeof(kRaw[0]));

static Array<Byte> MakeBytes()
{
    Array<Byte> bytes(kRawLength);
    if (bytes.IsNull()) {
        return bytes;
    }
    for (Integer i = 0;  i < kRawLength;  i++) {
        bytes[i] = (Byte)kRaw[i];
    }
    return bytes;
}

static Array<Byte> MakeRange()
{
    Array<Byte> bytes(10);
    if (bytes.IsNull()) {
        return bytes;
    }
    for (Integer i = 0;  i < 10;  i++) {
        bytes[i] = (Byte)i;
    }
    return bytes;
}

TEST(ByteArrayInputStreamTest, ReadOneByteAtATime)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    for (Integer i = 0;  i < kRawLength;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(kRaw[i], value) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(ByteArrayInputStreamTest, ReadIntoBuffer)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Array<Byte> buffer(4);
    Array<Byte> collected(kRawLength + 8);
    Integer total = 0;
    for (;;) {
        Integer n = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
        if (n <= 0) {
            break;
        }
        for (Integer i = 0;  i < n;  i++) {
            collected[total++] = buffer[i];
        }
    }

    ASSERT_EQ(kRawLength, total);
    for (Integer i = 0;  i < total;  i++) {
        EXPECT_EQ(kRaw[i], (Integer)(collected[i] & 0xff)) << "byte at index " << i;
    }
}

TEST(ByteArrayInputStreamTest, ReadWithOffset)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Array<Byte> buffer(8);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 3, 3, n)));
    EXPECT_EQ(3, n);
    EXPECT_EQ(0x00, (Integer)(buffer[3] & 0xff));
    EXPECT_EQ(0x41, (Integer)(buffer[4] & 0xff));
    EXPECT_EQ(0x7F, (Integer)(buffer[5] & 0xff));

    // A size larger than what is left is clamped instead of failing.
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, 8, n)));
    EXPECT_EQ(3, n);
    EXPECT_EQ(0x80, (Integer)(buffer[0] & 0xff));
    EXPECT_EQ(0xFE, (Integer)(buffer[1] & 0xff));
    EXPECT_EQ(0xFF, (Integer)(buffer[2] & 0xff));

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, 8, n)));
    EXPECT_EQ(-1, n);
}

TEST(ByteArrayInputStreamTest, ReadOutOfBounds)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Array<Byte> buffer(4);
    Integer n = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, -1, 2, n));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 0, -1, n));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 2, 3, n));
}

TEST(ByteArrayInputStreamTest, ConstructorWithOffsetAndLength)
{
    Array<Byte> bytes = MakeRange();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, 3, 4, IID_IInputStream, (IInterface**)&in)));

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(4, available);

    Array<Byte> buffer(8);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    ASSERT_EQ(4, n);
    for (Integer i = 0;  i < 4;  i++) {
        EXPECT_EQ(3 + i, (Integer)(buffer[i] & 0xff)) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(-1, n);
}

TEST(ByteArrayInputStreamTest, ConstructorLengthIsClamped)
{
    Array<Byte> bytes = MakeRange();
    ASSERT_FALSE(bytes.IsNull());

    // offset 8 plus length 100 goes past the end of a ten byte array.
    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, 8, 100, IID_IInputStream, (IInterface**)&in)));

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(2, available);
}

TEST(ByteArrayInputStreamTest, ConstructorLengthCannotOverflowTheEndPosition)
{
    Array<Byte> bytes = MakeRange();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, 8, 0x7fffffff, IID_IInputStream, (IInterface**)&in)));

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(2, available);
}

TEST(ByteArrayInputStreamTest, AvailableAndSkip)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kRawLength, available);

    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(in->Skip(2, skipped)));
    EXPECT_EQ(2, skipped);

    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kRawLength - 2, available);

    // Skipping past the end only consumes what is left.
    ASSERT_TRUE(SUCCEEDED(in->Skip(1000, skipped)));
    EXPECT_EQ(kRawLength - 2, skipped);

    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(0, available);

    // A negative count skips nothing.
    ASSERT_TRUE(SUCCEEDED(in->Skip(-5, skipped)));
    EXPECT_EQ(0, skipped);
}

TEST(ByteArrayInputStreamTest, MarkAndReset)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(in->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(0x00, value);

    ASSERT_TRUE(SUCCEEDED(in->Mark(0)));
    for (Integer i = 1;  i < kRawLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(kRaw[i], value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(0x41, value);

    // A stream is marked at zero by default, so reset() with no mark()
    // rewinds all the way to the beginning.
    AutoPtr<IInputStream> fresh;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&fresh)));
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_TRUE(SUCCEEDED(fresh->Read(value)));
    }
    ASSERT_TRUE(SUCCEEDED(fresh->Reset()));
    ASSERT_TRUE(SUCCEEDED(fresh->Read(value)));
    EXPECT_EQ(0x00, value);
}

TEST(ByteArrayInputStreamTest, MarkResetWithConstructorOffset)
{
    Array<Byte> bytes = MakeRange();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, 3, 4, IID_IInputStream, (IInterface**)&in)));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(3, value);

    // reset() rewinds to the offset given to the constructor.
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(4, value);
    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(3, value);
}

TEST(ByteArrayInputStreamTest, CloseHasNoEffect)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(0x00, value);

    ICloseable* closeable = ICloseable::Probe(in);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    // Reading after close still works, as in Java.
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(0x41, value);
}

TEST(ByteArrayInputStreamTest, EmptyStream)
{
    Array<Byte> bytes(0);
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(0, available);
}

TEST(ByteArrayInputStreamTest, InterfaceExposesStreamMethods)
{
    // IByteArrayInputStream declares the byte oriented methods a second time,
    // so a caller holding that interface must not have to probe for
    // IInputStream; this walks the whole surface through the interface.
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    IByteArrayInputStream* array = IByteArrayInputStream::Probe(in);
    ASSERT_TRUE(array != nullptr);

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(array->Available(available)));
    EXPECT_EQ(kRawLength, available);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(array->Read(value)));
    EXPECT_EQ(0x00, value);

    // Read(buffer, number) is the overload the class inherits instead of
    // overriding, so it is the one that depends on the new declaration.
    Array<Byte> buffer(3);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(array->Read(buffer, n)));
    ASSERT_EQ(3, n);
    EXPECT_EQ(0x41, (Integer)(buffer[0] & 0xff));
    EXPECT_EQ(0x7F, (Integer)(buffer[1] & 0xff));
    EXPECT_EQ(0x80, (Integer)(buffer[2] & 0xff));

    ASSERT_TRUE(SUCCEEDED(array->Mark(0)));
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(array->Skip(1, skipped)));
    EXPECT_EQ(1, skipped);

    ASSERT_TRUE(SUCCEEDED(array->Reset()));
    ASSERT_TRUE(SUCCEEDED(array->Read(value)));
    EXPECT_EQ(0xFE, value);

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(array->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    ASSERT_TRUE(SUCCEEDED(array->Close()));
    // Closing a ByteArrayInputStream has no effect, as in Java.
    ASSERT_TRUE(SUCCEEDED(array->Read(value)));
    EXPECT_EQ(0xFF, value);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
