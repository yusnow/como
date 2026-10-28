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


//-------------------------------------------------------------------------
// What java answers to a run of asks over one PushbackInputStream: the room
// its pushback buffer has, the bytes of the stream underneath, and then the
// reading, pushing back, skipping and closing in the order the row says. The
// interesting cases are the interleavings, which the hand-written cases
// beside this one cannot walk through.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfAPushbackRun {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep96(
    /* [in] */ const String& text,
    /* [in] */ Integer radix)
{
    return (Integer)strtol(text.string(), nullptr, radix);
}

/** The bytes a row names, written as hexadecimal figures split by commas. */
static Array<Byte> BytesOfTheRow(
    /* [in] */ const String& text)
{
    if (text.GetLength() == 0) {
        return Array<Byte>(0);
    }
    Integer count = 1;
    for (Integer i = 0;  i < text.GetLength();  i++) {
        if (text[i] == ',') {
            count++;
        }
    }
    Array<Byte> all(count);
    Integer at = 0;
    Integer put = 0;
    while (at < text.GetLength()) {
        Integer comma = text.IndexOf(",", at);
        if (comma < 0) {
            comma = text.GetLength();
        }
        all[put++] = (Byte)strtol(text.Substring(at, comma).string(), nullptr, 16);
        at = comma + 1;
    }
    return all;
}

/** 1 or 0, the way java's booleans are written in the table. */
static String FlagOf96(
    /* [in] */ Boolean said)
{
    return said ? String("1") : String("0");
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal96(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == E_IO_EXCEPTION) {
        return String("!IOException");
    }
    if (ec == E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!ArrayIndexOutOfBoundsException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** One step of the run, answering the stream the run has reached. */
static AutoPtr<IInputStream> StepOfAPushbackRun(
    /* [in] */ AutoPtr<IInputStream> cur,
    /* [in] */ AutoPtr<IPushbackInputStream> push,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer,
    /* [out] */ AutoPtr<IPushbackInputStream>& reached)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (op.IndexOf("|") >= 0) {
        // the making of it: the room, then the bytes underneath
        Integer bar = op.IndexOf("|");
        Integer room = NumberInTheStep96(op.Substring(0, bar), 10);
        String body = step.Substring(bar + 1, step.GetLength());
        Array<Byte> under = BytesOfTheRow(body);

        AutoPtr<IInputStream> raw;
        if (FAILED(CByteArrayInputStream::New(under, IID_IInputStream,
                (IInterface**)&raw))) {
            answer = String("!NoSuchElementException");
            return nullptr;
        }

        AutoPtr<IInterface> obj;
        ECode ec = CPushbackInputStream::New(raw, room,
                IID_IPushbackInputStream, (IInterface**)&obj);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal96(ec);
            reached = nullptr;
            return nullptr;
        }
        answer = String("-");
        cur = IInputStream::Probe(obj.Get());
        reached = (IPushbackInputStream*)obj.Get();
        return cur;
    }

    if ((cur == nullptr) || (push == nullptr)) {
        answer = String("!NullPointerException");
        reached = nullptr;
        return nullptr;
    }

    ECode ec = NOERROR;
    Integer number = 0;
    Long skipped = 0;
    Boolean said = false;

    if (op.Equals("r")) {
        ec = cur->Read(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("rb")) {
        // java reads into the row the caller hands it
        Array<Byte> buffer(NumberInTheStep96(rest, 10));
        ec = cur->Read(buffer, number);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal96(ec);
            return cur;
        }
        String said_bytes = String("");
        for (Integer i = 0;  (i < number) && (i < buffer.GetLength());  i++) {
            said_bytes += String::Format("%02x", (unsigned int)(buffer[i] & 0xff));
        }
        answer = String::Format("%d:", number) + said_bytes;
        return cur;
    }
    else if (op.Equals("u")) {
        ec = push->Unread((Byte)NumberInTheStep96(rest, 16));
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("uv")) {
        Array<Byte> all = BytesOfTheRow(rest);
        ec = push->Unread(all);
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("uo")) {
        Integer at = 0;
        Integer firstComma = rest.IndexOf(":");
        Integer secondComma = rest.IndexOf(":", firstComma + 1);
        Array<Byte> all = BytesOfTheRow(rest.Substring(0, firstComma));
        Integer offset = NumberInTheStep96(
                rest.Substring(firstComma + 1, secondComma), 10);
        Integer size = NumberInTheStep96(
                rest.Substring(secondComma + 1, rest.GetLength()), 10);
        ec = push->Unread(all, offset, size);
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("sk")) {
        ec = cur->Skip(NumberInTheStep96(rest, 10), skipped);
        answer = SUCCEEDED(ec) ? String::Format("%lld", skipped)
                : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("av")) {
        ec = cur->Available(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("ms")) {
        ec = cur->IsMarkSupported(said);
        answer = SUCCEEDED(ec) ? FlagOf96(said) : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("mk")) {
        // java's pushback stream does not keep a mark, so this is a no-op
        ec = cur->Mark(NumberInTheStep96(rest, 10));
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("rs")) {
        ec = cur->Reset();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal96(ec);
        return cur;
    }
    else if (op.Equals("cl")) {
        ec = cur->Close();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal96(ec);
        return cur;
    }

    answer = String("!RuntimeException");
    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAPushbackRun(
    /* [in] */ const char* row)
{
    String out;
    String all(row);
    AutoPtr<IInputStream> cur;
    AutoPtr<IPushbackInputStream> push;

    // the head of a row ends at its second bar; what follows is the first step
    Integer bar = all.IndexOf("|");
    Integer secondBar = (bar < 0) ? -1 : all.IndexOf("|", bar + 1);
    String rest = all;
    if (secondBar > 0) {
        // the head makes the stream, and its answer comes first
        String headAnswer;
        AutoPtr<IPushbackInputStream> made = push;
        cur = StepOfAPushbackRun(cur, push, all.Substring(0, secondBar),
                                 headAnswer, made);
        push = made;
        out += headAnswer;
        rest = all.Substring(secondBar + 1, all.GetLength());
    }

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
        AutoPtr<IPushbackInputStream> reached = push;
        cur = StepOfAPushbackRun(cur, push, step, answer, reached);
        push = reached;

        if (out.GetLength() > 0) {
            out += String("|");
        }
        out += answer;
    }
    return out;
}

static const AnsweredOfAPushbackRun JAVA_ANSWERED_OF_A_PUSHBACK_RUN[] = {
    { "1|61,62,63|r;r;r;r;av;ms", "-|97|98|99|-1|0|0" },
    { "1|61,62,63|r;u:7a;r;r;r", "-|97|-|122|98|99" },
    { "2|61,62,63|u:31;u:32;r;r;r;r", "-|-|-|50|49|97|98" },
    { "1|61,62,63|u:31;u:32", "-|-|!IOException" },
    { "3|61,62,63|uv:31,32,33;r;r;r;r", "-|-|49|50|51|97" },
    { "2|61,62,63|uv:31,32,33", "-|!IOException" },
    { "4|61,62,63|uo:31,32,33:1:1;r;r", "-|-|50|97" },
    { "4|61,62,63|uo:31,32,33:0:4", "-|!ArrayIndexOutOfBoundsException" },
    { "4|61,62,63|uo:31,32,33:2:1;r;r", "-|-|51|97" },
    { "4|61,62,63|uo:31,32,33:-1:1", "-|!ArrayIndexOutOfBoundsException" },
    { "4|61,62,63|uo:31,32,33:0:-1", "-|!ArrayIndexOutOfBoundsException" },
    { "2|61,62,63|rb:5;rb:5;rb:5", "-|3:616263|-1:|-1:" },
    { "2|61,62,63|rb:1;u:7a;rb:5", "-|1:61|-|3:7a6263" },
    { "2|61,62,63|r;rb:4;r", "-|97|2:6263|-1" },
    { "2|61,62,63|sk:2;r;sk:5;r", "-|2|99|0|-1" },
    { "2|61,62,63|u:7a;sk:3;r", "-|-|3|99" },
    { "2|61,62,63|sk:0;av;sk:-1", "-|0|3|0" },
    { "2|61,62,63|av;r;av;u:31;av", "-|3|97|2|-|3" },
    { "2|61,62,63|ms;rs;r;mk:0;cl;r", "-|0|!IOException|97|-|-|!IOException" },
    { "2||r;av", "-|-1|0" },
    { "0|61,62,63|r;u:31", "!IllegalArgumentException|!NullPointerException|!NullPointerException" },
    { "2|61,62,63|cl;r", "-|-|!IOException" },
    { "2|61,62,63|cl;cl", "-|-|-" },
    { "2|61,62,63|rb:0;rb:2;rb:2", "-|0:|2:6162|1:63" },
    { "3|61,62,63,64|u:41;u:42;u:43;rb:6;rb:6", "-|-|-|-|6:434241616263|1:64" },
    { "1|61,62,63|r;u:31;u:32;r;r", "-|97|-|!IOException|49|98" },
    { "2|61,62,63|u:31;rb:3;r;r", "-|-|3:316162|99|-1" },
    { "4|61,62,63,64|uo:31,32,33,34:1:2;rb:4", "-|-|4:32336162" },
    { "2|61,62,63|sk:1;u:7a;sk:1;av;r", "-|1|-|1|2|98" },
    { "2|61,62,63|r;r;r;av;r;av", "-|97|98|99|0|-1|0" },
    { "8|61,62,63,64,65|uv:41,42,43,44,45;r;r;r;r;r;r", "-|-|65|66|67|68|69|97" },
    { "6|61,62,63|uo:31,32,33,34,35:2:2;uo:31,32,33,34:0:3;r;r;r;r;r", "-|-|-|49|50|51|51|52" },
    { "4|61,62,63|uo:31,32,33,34:1:3;uo:35,36:0:2;rb:6", "-|-|!IOException|6:323334616263" },
    { "8|61,62,63,64,65,66,67,68|uv:41,42,43,44,45,46,47,48;rb:10;av", "-|-|10:41424344454647486162|6" },
    { "2|61,62,63|cl;av;r", "-|-|!IOException|!IOException" },
    { "3|61,62,63|u:31;uv:32,33;r;r;r", "-|-|-|50|51|49" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_PUSHBACK_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_PUSHBACK_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_PUSHBACK_RUN[0])))

TEST(PushbackInputStreamTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_PUSHBACK_RUN;  i++) {
        String got = AskOfAPushbackRun(JAVA_ANSWERED_OF_A_PUSHBACK_RUN[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_PUSHBACK_RUN[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_PUSHBACK_RUN[i].spec;
    }
}

