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

#include "como.io.CBufferedInputStream.h"
#include "como.io.CByteArrayInputStream.h"
#include "como.io.IBufferedInputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IInputStream.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CBufferedInputStream;
using como::io::CByteArrayInputStream;
using como::io::E_IO_EXCEPTION;
using como::io::IBufferedInputStream;
using como::io::ICloseable;
using como::io::IID_IInputStream;
using como::io::IInputStream;

static const Integer kSourceLength = 64;

static Array<Byte> MakeSource()
{
    Array<Byte> bytes(kSourceLength);
    if (bytes.IsNull()) {
        return bytes;
    }
    for (Integer i = 0;  i < kSourceLength;  i++) {
        // Spanning the whole 0..255 range keeps the negative Byte values in
        // play, which is where a missing zero extension would show up.
        bytes[i] = (Byte)(i * 7 % 256);
    }
    return bytes;
}

/**
 * Wraps a fresh ByteArrayInputStream holding kSourceLength bytes.
 */
static AutoPtr<IInputStream> MakeBuffered(Integer size, Boolean withSize = true)
{
    Array<Byte> source = MakeSource();
    if (source.IsNull()) {
        return nullptr;
    }

    AutoPtr<IInputStream> raw;
    if (FAILED(CByteArrayInputStream::New(source, IID_IInputStream, (IInterface**)&raw))) {
        return nullptr;
    }

    AutoPtr<IInputStream> in;
    ECode ec = withSize
            ? CBufferedInputStream::New(raw, size, IID_IInputStream, (IInterface**)&in)
            : CBufferedInputStream::New(raw, IID_IInputStream, (IInterface**)&in);
    if (FAILED(ec)) {
        return nullptr;
    }
    return in;
}

static Integer Expected(Integer index)
{
    return (index * 7) % 256;
}

TEST(BufferedInputStreamTest, ReadOneByteAtATime)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    for (Integer i = 0;  i < kSourceLength;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(BufferedInputStreamTest, DefaultBufferSize)
{
    AutoPtr<IInputStream> in = MakeBuffered(0, false);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(16);
    Integer total = 0;
    for (;;) {
        Integer n = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
        if (n <= 0) {
            break;
        }
        for (Integer i = 0;  i < n;  i++) {
            EXPECT_EQ(Expected(total + i), (Integer)(buffer[i] & 0xff));
        }
        total += n;
    }
    EXPECT_EQ(kSourceLength, total);
}

TEST(BufferedInputStreamTest, ReadIntoBuffer)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(5);
    Integer total = 0;
    for (;;) {
        Integer n = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
        if (n <= 0) {
            break;
        }
        ASSERT_LE(n, 5);
        for (Integer i = 0;  i < n;  i++) {
            EXPECT_EQ(Expected(total + i), (Integer)(buffer[i] & 0xff));
        }
        total += n;
    }
    EXPECT_EQ(kSourceLength, total);
}

TEST(BufferedInputStreamTest, ReadWithOffset)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(12);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 4, 6, n)));
    EXPECT_EQ(6, n);
    for (Integer i = 0;  i < 6;  i++) {
        EXPECT_EQ(Expected(i), (Integer)(buffer[4 + i] & 0xff)) << "byte at index " << i;
    }
}

TEST(BufferedInputStreamTest, LargeReadBypassesBuffer)
{
    // A request at least as large as the buffer, with no mark in effect, is
    // served straight from the underlying stream.
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(kSourceLength);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, kSourceLength, n)));
    EXPECT_EQ(kSourceLength, n);
    for (Integer i = 0;  i < n;  i++) {
        EXPECT_EQ(Expected(i), (Integer)(buffer[i] & 0xff)) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(BufferedInputStreamTest, ReadZeroLength)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(4);
    Integer n = -1;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, 0, n)));
    EXPECT_EQ(0, n);
}

TEST(BufferedInputStreamTest, MarkAndResetInsideBuffer)
{
    AutoPtr<IInputStream> in = MakeBuffered(16);
    ASSERT_TRUE(in != nullptr);

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(in->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    Integer value = 0;
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    }
    EXPECT_EQ(Expected(2), value);

    ASSERT_TRUE(SUCCEEDED(in->Mark(100)));

    for (Integer i = 3;  i < 6;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(3), value);
}

TEST(BufferedInputStreamTest, MarkSurvivesBufferGrowth)
{
    // The mark sits at the front of a full buffer, so fill() has to enlarge
    // the buffer rather than slide it.
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    ASSERT_TRUE(SUCCEEDED(in->Mark(1000)));

    Integer value = 0;
    for (Integer i = 0;  i < 40;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);
}

TEST(BufferedInputStreamTest, MarkSurvivesBufferSlide)
{
    // The mark sits past the front of a full buffer, so fill() has to slide
    // the bytes it still needs down to offset zero.
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Integer value = 0;
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    }
    ASSERT_TRUE(SUCCEEDED(in->Mark(1000)));

    for (Integer i = 3;  i < 20;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    for (Integer i = 3;  i < 10;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }
}

TEST(BufferedInputStreamTest, MarkDroppedPastReadLimit)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    ASSERT_TRUE(SUCCEEDED(in->Mark(2)));

    Integer value = 0;
    // Reading more than the read ahead limit invalidates the mark, which
    // makes reset() fail rather than silently rewind to the wrong place.
    for (Integer i = 0;  i < 12;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());
}

TEST(BufferedInputStreamTest, ResetWithoutMarkFails)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));

    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());
}

TEST(BufferedInputStreamTest, SkipInsideBuffer)
{
    AutoPtr<IInputStream> in = MakeBuffered(16);
    ASSERT_TRUE(in != nullptr);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    // The buffer already holds the following bytes, so the skip stays local.
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(2, skipped)));
    EXPECT_EQ(2, skipped);

    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(3), value);
}

TEST(BufferedInputStreamTest, SkipDelegatesToUnderlyingStream)
{
    AutoPtr<IInputStream> in = MakeBuffered(16);
    ASSERT_TRUE(in != nullptr);

    // Nothing buffered yet and no mark in effect, so the skip is forwarded.
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(5, skipped)));
    EXPECT_EQ(5, skipped);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(5), value);

    Long zero = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(0, zero)));
    EXPECT_EQ(0, zero);

    Long negative = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(-3, negative)));
    EXPECT_EQ(0, negative);
}

TEST(BufferedInputStreamTest, AvailableCountsBufferAndStream)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kSourceLength, available);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));

    // One byte consumed, the rest is still reachable.
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kSourceLength - 1, available);
}

TEST(BufferedInputStreamTest, CloseReleasesStream)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    ICloseable* closeable = ICloseable::Probe(in);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    EXPECT_EQ(E_IO_EXCEPTION, in->Read(value));

    Long skipped = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Skip(1, skipped));

    Integer available = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Available(available));

    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());

    // Closing twice is harmless.
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));
}

TEST(BufferedInputStreamTest, ConstructorRejectsBadArguments)
{
    Array<Byte> source = MakeSource();
    ASSERT_FALSE(source.IsNull());
    AutoPtr<IInputStream> raw;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            source, IID_IInputStream, (IInterface**)&raw)));

    AutoPtr<IInputStream> in;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CBufferedInputStream::New(
            nullptr, IID_IInputStream, (IInterface**)&in));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedInputStream::New(
            raw, 0, IID_IInputStream, (IInterface**)&in));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedInputStream::New(
            raw, -4, IID_IInputStream, (IInterface**)&in));
}

TEST(BufferedInputStreamTest, InterfaceExposesStreamMethods)
{
    // IBufferedInputStream declares the byte oriented methods a second time,
    // so a caller holding that interface must not have to probe for
    // IInputStream; this walks the whole surface through the interface.
    Array<Byte> source = MakeSource();
    ASSERT_FALSE(source.IsNull());

    AutoPtr<IInputStream> raw;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            source, IID_IInputStream, (IInterface**)&raw)));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CBufferedInputStream::New(
            raw, 8, IID_IInputStream, (IInterface**)&in)));

    IBufferedInputStream* buffered = IBufferedInputStream::Probe(in);
    ASSERT_TRUE(buffered != nullptr);

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(buffered->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    ASSERT_TRUE(SUCCEEDED(buffered->Mark(100)));

    Integer value = 0;
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(SUCCEEDED(buffered->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(buffered->Reset()));
    ASSERT_TRUE(SUCCEEDED(buffered->Read(value)));
    EXPECT_EQ(Expected(0), value);

    // Read(buffer, number) is the overload the class inherits instead of
    // overriding, so it is the one that depends on the new declaration.
    Array<Byte> buffer(6);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(buffered->Read(buffer, n)));
    EXPECT_EQ(6, n);
    for (Integer i = 0;  i < 6;  i++) {
        EXPECT_EQ(Expected(1 + i), (Integer)(buffer[i] & 0xff)) << "byte at index " << i;
    }

    // A mark is still in effect, so Skip only consumes the single byte the
    // buffer still holds, exactly as java.io.BufferedInputStream does.
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(buffered->Skip(3, skipped)));
    EXPECT_EQ(1, skipped);

    // One byte before the reset, six after it and one skipped.
    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(buffered->Available(available)));
    EXPECT_EQ(kSourceLength - 8, available);

    ASSERT_TRUE(SUCCEEDED(buffered->Close()));
    EXPECT_EQ(E_IO_EXCEPTION, buffered->Read(value));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
