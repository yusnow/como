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
#include "como.io.CPushbackInputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IInputStream.h"
#include "como.io.IPushbackInputStream.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CPushbackInputStream;
using como::io::CByteArrayInputStream;
using como::io::E_IO_EXCEPTION;
using como::io::ICloseable;
using como::io::IID_IInputStream;
using como::io::IID_IPushbackInputStream;
using como::io::IInputStream;
using como::io::IPushbackInputStream;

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

static Integer Expected(Integer index)
{
    return (index * 7) % 256;
}

/**
 * The stream under test seen through the two interfaces the tests need: the
 * pushback behaviour lives on IPushbackInputStream, the inherited byte
 * oriented behaviour on IInputStream.
 */
struct UnderTest
{
    AutoPtr<IInputStream> mIn;
    AutoPtr<IPushbackInputStream> mPb;

    Boolean IsNull() const
    {
        return mIn == nullptr || mPb == nullptr;
    }
};

static UnderTest MakePushback(Integer size, Boolean withSize = true)
{
    UnderTest under;

    Array<Byte> source = MakeSource();
    if (source.IsNull()) {
        return under;
    }

    AutoPtr<IInputStream> raw;
    if (FAILED(CByteArrayInputStream::New(
            source, IID_IInputStream, (IInterface**)&raw))) {
        return under;
    }

    AutoPtr<IInterface> obj;
    ECode ec = withSize
            ? CPushbackInputStream::New(
                    raw, size, IID_IPushbackInputStream, (IInterface**)&obj)
            : CPushbackInputStream::New(
                    raw, IID_IPushbackInputStream, (IInterface**)&obj);
    if (FAILED(ec)) {
        return under;
    }

    under.mPb = IPushbackInputStream::Probe(obj);
    under.mIn = IInputStream::Probe(obj);
    return under;
}

TEST(PushbackInputStreamTest, ReadOneByteAtATime)
{
    UnderTest under = MakePushback(1);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    for (Integer i = 0;  i < kSourceLength;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(PushbackInputStreamTest, DefaultBufferSizeIsOneByte)
{
    // The no size constructor gets a pushback buffer of exactly one byte.
    UnderTest under = MakePushback(0, false);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(0))));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    // Only one byte fits, so a second one has to be refused.
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(0))));
    EXPECT_EQ(E_IO_EXCEPTION, pb->Unread(Expected(0)));
}

TEST(PushbackInputStreamTest, UnreadByteIsReadBackFirst)
{
    UnderTest under = MakePushback(4);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(0))));

    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(1), value);
}

TEST(PushbackInputStreamTest, UnreadKeepsMostRecentByteFirst)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    for (Integer i = 0;  i < 4;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value);
    }

    // Pushing back in reverse restores indices 1, 2 and 3 in that order.
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(3))));
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(2))));
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(1))));

    for (Integer i = 1;  i < 4;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(4), value);
}

TEST(PushbackInputStreamTest, UnreadArrayStaysInOrder)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    // Read four bytes, then push the middle two back as one array.
    for (Integer i = 0;  i < 4;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value);
    }

    Array<Byte> pushed(2);
    ASSERT_FALSE(pushed.IsNull());
    pushed[0] = (Byte)Expected(1);
    pushed[1] = (Byte)Expected(2);

    ASSERT_TRUE(SUCCEEDED(pb->Unread(pushed)));

    // The two pushed back bytes come out in the order they had in the array.
    for (Integer i = 1;  i < 3;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    // Nothing else was pushed back, so the stream resumes where it left off.
    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(4), value);
}

TEST(PushbackInputStreamTest, UnreadArrayWithOffset)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    for (Integer i = 0;  i < 3;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value);
    }

    // Only the middle of the array is pushed back, and it keeps its order.
    Array<Byte> spare(6);
    ASSERT_FALSE(spare.IsNull());
    spare[2] = (Byte)Expected(0);
    spare[3] = (Byte)Expected(1);
    spare[4] = (Byte)Expected(2);

    ASSERT_TRUE(SUCCEEDED(pb->Unread(spare, 2, 3)));

    for (Integer i = 0;  i < 3;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    // The pushback buffer is drained, the underlying stream takes over.
    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(3), value);
}

TEST(PushbackInputStreamTest, UnreadZeroLengthArray)
{
    UnderTest under = MakePushback(4);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Array<Byte> pushed(3);
    ASSERT_FALSE(pushed.IsNull());

    ASSERT_TRUE(SUCCEEDED(pb->Unread(pushed, 0, 0)));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);
}

TEST(PushbackInputStreamTest, ReadIntoBufferMixesPushbackAndStream)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Array<Byte> buffer(5);
    ASSERT_FALSE(buffer.IsNull());
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(5, n);
    for (Integer i = 0;  i < 5;  i++) {
        EXPECT_EQ(Expected(i), (Integer)(buffer[i] & 0xff)) << "byte at index " << i;
    }

    // Hand the last two bytes back, then ask for four: the first two come from
    // the pushback buffer, the rest straight from the underlying stream.
    ASSERT_TRUE(SUCCEEDED(pb->Unread(buffer, 3, 2)));

    Array<Byte> mixed(4);
    ASSERT_FALSE(mixed.IsNull());
    ASSERT_TRUE(SUCCEEDED(in->Read(mixed, 0, 4, n)));
    EXPECT_EQ(4, n);
    for (Integer i = 0;  i < 4;  i++) {
        EXPECT_EQ(Expected(3 + i), (Integer)(mixed[i] & 0xff)) << "byte at index " << i;
    }
}

TEST(PushbackInputStreamTest, ReadIntoBufferAtEndOfStreamReturnsPushbackOnly)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Integer value = 0;
    for (Integer i = 0;  i < kSourceLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);

    // Two bytes are pushed back after the stream is exhausted; a read that
    // covers more than they do must report them instead of end of stream.
    // Unreading is last in first out, so the reverse order restores them.
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(kSourceLength - 1))));
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(kSourceLength - 2))));

    Array<Byte> buffer(8);
    ASSERT_FALSE(buffer.IsNull());
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(2, n);
    EXPECT_EQ(Expected(kSourceLength - 2), (Integer)(buffer[0] & 0xff));
    EXPECT_EQ(Expected(kSourceLength - 1), (Integer)(buffer[1] & 0xff));

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(-1, n);

    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(PushbackInputStreamTest, ReadIntoBufferWithOffset)
{
    UnderTest under = MakePushback(4);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(11))));
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(10))));

    Array<Byte> buffer(12);
    ASSERT_FALSE(buffer.IsNull());
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 4, 6, n)));
    EXPECT_EQ(6, n);
    EXPECT_EQ(Expected(10), (Integer)(buffer[4] & 0xff));
    EXPECT_EQ(Expected(11), (Integer)(buffer[5] & 0xff));
    for (Integer i = 2;  i < 6;  i++) {
        EXPECT_EQ(Expected(i - 2), (Integer)(buffer[4 + i] & 0xff)) << "byte at index " << i;
    }
}

TEST(PushbackInputStreamTest, ReadZeroLength)
{
    UnderTest under = MakePushback(4);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(0))));

    Array<Byte> buffer(4);
    ASSERT_FALSE(buffer.IsNull());
    Integer n = -1;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, 0, n)));
    EXPECT_EQ(0, n);

    // A zero length read must not touch the pushback buffer.
    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);
}

TEST(PushbackInputStreamTest, ReadIntoBufferRejectsBadRange)
{
    UnderTest under = MakePushback(4);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;

    Array<Byte> buffer(4);
    ASSERT_FALSE(buffer.IsNull());
    Integer n = 0;

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, -1, 2, n));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 0, -2, n));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 3, 2, n));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 5, 0, n));
}

TEST(PushbackInputStreamTest, UnreadFailsWhenBufferIsFull)
{
    UnderTest under = MakePushback(2);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    ASSERT_TRUE(SUCCEEDED(pb->Unread(1)));
    ASSERT_TRUE(SUCCEEDED(pb->Unread(2)));
    EXPECT_EQ(E_IO_EXCEPTION, pb->Unread(3));

    // The two that did fit are still there, newest first.
    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(2, value);
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(1, value);
}

TEST(PushbackInputStreamTest, UnreadArrayFailsWhenBufferIsTooSmall)
{
    UnderTest under = MakePushback(2);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Array<Byte> pushed(3);
    ASSERT_FALSE(pushed.IsNull());

    EXPECT_EQ(E_IO_EXCEPTION, pb->Unread(pushed));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);
}

TEST(PushbackInputStreamTest, UnreadArrayRejectsBadRange)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IPushbackInputStream* pb = under.mPb;

    Array<Byte> pushed(4);
    ASSERT_FALSE(pushed.IsNull());

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, pb->Unread(pushed, -1, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, pb->Unread(pushed, 0, -2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, pb->Unread(pushed, 3, 2));
}

TEST(PushbackInputStreamTest, AvailableCountsPushback)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kSourceLength, available);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kSourceLength - 1, available);

    // The pushed back byte counts as available again.
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(0))));
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kSourceLength, available);
}

TEST(PushbackInputStreamTest, SkipDrainsPushbackFirst)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    for (Integer i = 0;  i < 4;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value);
    }

    // Push indices 1..3 back; skipping five has to consume those three first
    // and then advance two more in the underlying stream.
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(3))));
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(2))));
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(1))));

    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(5, skipped)));
    EXPECT_EQ(5, skipped);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(6), value);
}

TEST(PushbackInputStreamTest, SkipStopsInsidePushback)
{
    UnderTest under = MakePushback(8);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(0))));

    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(1, skipped)));
    EXPECT_EQ(1, skipped);

    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(1), value);

    Long zero = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(0, zero)));
    EXPECT_EQ(0, zero);

    Long negative = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(-3, negative)));
    EXPECT_EQ(0, negative);
}

TEST(PushbackInputStreamTest, SkipAtEndOfStream)
{
    UnderTest under = MakePushback(4);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(kSourceLength, skipped)));
    EXPECT_EQ(kSourceLength, skipped);

    skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(8, skipped)));
    EXPECT_EQ(0, skipped);

    // Pushed back bytes are still skippable past the end of the stream.
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(0))));
    ASSERT_TRUE(SUCCEEDED(pb->Unread(Expected(1))));
    skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(4, skipped)));
    EXPECT_EQ(2, skipped);
}

TEST(PushbackInputStreamTest, MarkIsNotSupported)
{
    UnderTest under = MakePushback(4);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;

    Boolean supported = true;
    ASSERT_TRUE(SUCCEEDED(in->IsMarkSupported(supported)));
    EXPECT_FALSE(supported);

    // Marking is a no-op rather than an error, resetting always fails.
    ASSERT_TRUE(SUCCEEDED(in->Mark(16)));
    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());
}

TEST(PushbackInputStreamTest, CloseReleasesStream)
{
    UnderTest under = MakePushback(4);
    ASSERT_FALSE(under.IsNull());
    IInputStream* in = under.mIn;
    IPushbackInputStream* pb = under.mPb;

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    ICloseable* closeable = ICloseable::Probe(in);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    EXPECT_EQ(E_IO_EXCEPTION, in->Read(value));

    Array<Byte> buffer(4);
    ASSERT_FALSE(buffer.IsNull());
    Integer n = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(buffer, n));
    EXPECT_EQ(E_IO_EXCEPTION, in->Read(buffer, 0, 2, n));
    EXPECT_EQ(E_IO_EXCEPTION, pb->Unread(1));
    EXPECT_EQ(E_IO_EXCEPTION, pb->Unread(buffer));

    Long skipped = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Skip(1, skipped));

    Integer available = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Available(available));

    // Closing twice is harmless.
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));
}

TEST(PushbackInputStreamTest, ConstructorRejectsBadArguments)
{
    Array<Byte> source = MakeSource();
    ASSERT_FALSE(source.IsNull());
    AutoPtr<IInputStream> raw;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            source, IID_IInputStream, (IInterface**)&raw)));

    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CPushbackInputStream::New(
            nullptr, IID_IPushbackInputStream, (IInterface**)&obj));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CPushbackInputStream::New(
            raw, 0, IID_IPushbackInputStream, (IInterface**)&obj));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CPushbackInputStream::New(
            raw, -4, IID_IPushbackInputStream, (IInterface**)&obj));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
