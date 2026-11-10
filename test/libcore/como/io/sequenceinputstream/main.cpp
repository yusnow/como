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
//
// ported from harmony's SequenceInputStreamTest: two streams read as if they
// were one - what the first holds comes out before what the second holds.
//=========================================================================

#include <gtest/gtest.h>
#include "como.io.CByteArrayInputStream.h"
#include "como.io.CSequenceInputStream.h"
#include "como.io.IInputStream.h"
#include <como/core/SyncObject.h>
#include <comoobj.h>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Byte;
using como::IInterface;
using como::Integer;
using como::Long;
using como::String;
using como::io::CByteArrayInputStream;
using como::io::CSequenceInputStream;
using como::io::IInputStream;
using como::io::IID_IInputStream;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::SyncObject;
using como::io::E_IO_EXCEPTION;

namespace {

/** A stream over the bytes of the text given. */
AutoPtr<IInputStream> AStreamOf(
    /* [in] */ const char* text)
{
    Integer length = 0;
    while (text[length] != '\0') {
        length++;
    }
    Array<Byte> bytes(length);
    for (Integer i = 0; i < length; i++) {
        bytes[i] = (Byte)text[i];
    }
    AutoPtr<IInputStream> stream;
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(bytes, IID_IInputStream,
            (IInterface**)&stream));
    return stream;
}

/** Joins the two streams given. */
AutoPtr<IInputStream> AJoinedStream(
    /* [in] */ IInputStream* first,
    /* [in] */ IInputStream* second)
{
    AutoPtr<IInputStream> joined;
    EXPECT_EQ(NOERROR, CSequenceInputStream::New(first, second, IID_IInputStream,
            (IInterface**)&joined));
    return joined;
}

/** Reads one byte, answering it as a plain value. */
Integer ReadOne(
    /* [in] */ IInputStream* stream)
{
    Integer one = -2;
    EXPECT_EQ(NOERROR, stream->Read(one));
    return one;
}

/** The text that stands in the buffer given. */
String TextOf(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer length)
{
    std::string text;
    for (Integer i = 0; i < length; i++) {
        text += (char)(int)buffer[i];
    }
    return String(text.c_str());
}

/**
 * A stream over the bytes of the text given that remembers being closed, which
 * is how what a join does with the streams it was given is seen from outside:
 * java closes each of them as it runs out and both of them when the join is
 * closed.
 */
class TracedStream
    : public SyncObject
    , public IInputStream
{
public:
    COMO_INTERFACE_DECL();

    TracedStream(
        /* [in] */ const char* text)
    {
        Integer length = 0;
        while (text[length] != '\0') {
            length++;
        }
        mBytes = Array<Byte>(length);
        for (Integer i = 0; i < length; i++) {
            mBytes[i] = (Byte)text[i];
        }
    }

    ECode Read(
        /* [out] */ Integer& byte) override
    {
        if (mAt >= (Integer)mBytes.GetLength()) {
            byte = -1;
            return NOERROR;
        }
        byte = mBytes[mAt++];
        return NOERROR;
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [out] */ Integer& number) override
    {
        return Read(buffer, 0, (Integer)buffer.GetLength(), number);
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override
    {
        Integer left = (Integer)mBytes.GetLength() - mAt;
        if (left <= 0) {
            number = -1;
            return NOERROR;
        }
        Integer taken = (size < left) ? size : left;
        for (Integer i = 0; i < taken; i++) {
            buffer[offset + i] = mBytes[mAt + i];
        }
        mAt += taken;
        number = taken;
        return NOERROR;
    }

    ECode Available(
        /* [out] */ Integer& number) override
    {
        number = (Integer)mBytes.GetLength() - mAt;
        return NOERROR;
    }

    ECode Close() override
    {
        mClosed = true;
        return NOERROR;
    }

    ECode Skip(
        /* [in] */ Long byteCount,
        /* [out] */ Long& number) override
    {
        Integer left = (Integer)mBytes.GetLength() - mAt;
        Integer taken = ((Long)left < byteCount) ? left : (Integer)byteCount;
        if (taken < 0) {
            taken = 0;
        }
        mAt += taken;
        number = taken;
        return NOERROR;
    }

    ECode Mark(
        /* [in] */ Integer readLimit) override
    {
        return NOERROR;
    }

    ECode Reset() override
    {
        return E_IO_EXCEPTION;
    }

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override
    {
        supported = false;
        return NOERROR;
    }

    Boolean WasClosed() const
    {
        return mClosed;
    }

private:
    Array<Byte> mBytes;
    Integer mAt = 0;
    Boolean mClosed = false;
};

COMO_INTERFACE_IMPL_1(TracedStream, SyncObject, IInputStream);

/**
 * A stream that answers an empty run rather than the end for as long as it is
 * asked, which is what java's own join moves on from: an answer of nothing is
 * not the end of it, so the stream behind is asked next.
 */
class EmptyRunStream
    : public SyncObject
    , public IInputStream
{
public:
    COMO_INTERFACE_DECL();

    ECode Read(
        /* [out] */ Integer& byte) override
    {
        byte = -1;
        return NOERROR;
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [out] */ Integer& number) override
    {
        return Read(buffer, 0, (Integer)buffer.GetLength(), number);
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override
    {
        mRunsAsked++;
        number = 0;
        return NOERROR;
    }

    ECode Available(
        /* [out] */ Integer& number) override
    {
        number = 7;
        return NOERROR;
    }

    ECode Close() override
    {
        mClosed = true;
        return NOERROR;
    }

    ECode Skip(
        /* [in] */ Long byteCount,
        /* [out] */ Long& number) override
    {
        number = 0;
        return NOERROR;
    }

    ECode Mark(
        /* [in] */ Integer readLimit) override
    {
        return NOERROR;
    }

    ECode Reset() override
    {
        return E_IO_EXCEPTION;
    }

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override
    {
        supported = false;
        return NOERROR;
    }

    Integer HowManyRunsWereAsked() const
    {
        return mRunsAsked;
    }

    Boolean WasClosed() const
    {
        return mClosed;
    }

private:
    Integer mRunsAsked = 0;
    Boolean mClosed = false;
};

COMO_INTERFACE_IMPL_1(EmptyRunStream, SyncObject, IInputStream);

/**
 * A stream over the bytes of the text given that refuses to be closed, which
 * is what java's own join stops at: what closing it refused with comes out of
 * the join, and what stands behind it is not closed at all.
 */
class RefusingCloseStream
    : public SyncObject
    , public IInputStream
{
public:
    COMO_INTERFACE_DECL();

    RefusingCloseStream(
        /* [in] */ const char* text)
    {
        Integer length = 0;
        while (text[length] != '\0') {
            length++;
        }
        mBytes = Array<Byte>(length);
        for (Integer i = 0; i < length; i++) {
            mBytes[i] = (Byte)text[i];
        }
    }

    ECode Read(
        /* [out] */ Integer& byte) override
    {
        if (mAt >= (Integer)mBytes.GetLength()) {
            byte = -1;
            return NOERROR;
        }
        byte = mBytes[mAt++];
        return NOERROR;
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [out] */ Integer& number) override
    {
        return Read(buffer, 0, (Integer)buffer.GetLength(), number);
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override
    {
        Integer left = (Integer)mBytes.GetLength() - mAt;
        if (left <= 0) {
            number = -1;
            return NOERROR;
        }
        Integer taken = (size < left) ? size : left;
        for (Integer i = 0; i < taken; i++) {
            buffer[offset + i] = mBytes[mAt + i];
        }
        mAt += taken;
        number = taken;
        return NOERROR;
    }

    ECode Available(
        /* [out] */ Integer& number) override
    {
        number = (Integer)mBytes.GetLength() - mAt;
        return NOERROR;
    }

    ECode Close() override
    {
        mClosesAsked++;
        return E_IO_EXCEPTION;
    }

    ECode Skip(
        /* [in] */ Long byteCount,
        /* [out] */ Long& number) override
    {
        number = 0;
        return NOERROR;
    }

    ECode Mark(
        /* [in] */ Integer readLimit) override
    {
        return NOERROR;
    }

    ECode Reset() override
    {
        return E_IO_EXCEPTION;
    }

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override
    {
        supported = false;
        return NOERROR;
    }

    Integer HowManyClosesWereAsked() const
    {
        return mClosesAsked;
    }

private:
    Array<Byte> mBytes;
    Integer mAt = 0;
    Integer mClosesAsked = 0;
};

COMO_INTERFACE_IMPL_1(RefusingCloseStream, SyncObject, IInputStream);

}  // namespace

TEST(SequenceInputStreamTest, WhatOneStreamHoldsComesOutBeforeTheNext)
{
    AutoPtr<IInputStream> joined = AJoinedStream(
            AStreamOf("abc").Get(), AStreamOf("de").Get());
    ASSERT_TRUE(joined != nullptr);

    // The whole of the first comes out, then the whole of the second, and then
    // the end.
    EXPECT_EQ((Integer)'a', ReadOne(joined.Get()));
    EXPECT_EQ((Integer)'b', ReadOne(joined.Get()));
    EXPECT_EQ((Integer)'c', ReadOne(joined.Get()));
    EXPECT_EQ((Integer)'d', ReadOne(joined.Get()));
    EXPECT_EQ((Integer)'e', ReadOne(joined.Get()));
    EXPECT_EQ(-1, ReadOne(joined.Get()));
    EXPECT_EQ(-1, ReadOne(joined.Get()));
}

TEST(SequenceInputStreamTest, ARunIsFilledFromTheFirstAndThenTheSecond)
{
    AutoPtr<IInputStream> joined = AJoinedStream(
            AStreamOf("abc").Get(), AStreamOf("de").Get());
    Array<Byte> buffer(4);
    Integer number = -2;

    // What the first stream has to give is given before the second is asked.
    ASSERT_EQ(NOERROR, joined->Read(buffer, 0, 3, number));
    EXPECT_EQ(3, number);
    EXPECT_STREQ("abc", TextOf(buffer, number).string());

    // And then the rest of the run comes from the second.
    ASSERT_EQ(NOERROR, joined->Read(buffer, 0, 4, number));
    EXPECT_EQ(2, number);
    EXPECT_STREQ("de", TextOf(buffer, number).string());

    ASSERT_EQ(NOERROR, joined->Read(buffer, 0, 4, number));
    EXPECT_EQ(-1, number);
}

TEST(SequenceInputStreamTest, WhatIsAnsweredIsWhatIsBeingRead)
{
    AutoPtr<IInputStream> first = AStreamOf("abc");
    AutoPtr<IInputStream> second = AStreamOf("de");
    AutoPtr<IInputStream> joined = AJoinedStream(first.Get(), second.Get());

    // What stands in the first is what is answered while it is the one read.
    Integer available = -1;
    ASSERT_EQ(NOERROR, joined->Available(available));
    EXPECT_EQ(3, available);

    Integer one = 0;
    ASSERT_EQ(NOERROR, joined->Read(one));
    ASSERT_EQ(NOERROR, joined->Available(available));
    EXPECT_EQ(2, available);

    // Once it runs out the second is the one read, and asks of itself.
    ASSERT_EQ(NOERROR, joined->Read(one));
    ASSERT_EQ(NOERROR, joined->Read(one));
    ASSERT_EQ(NOERROR, joined->Read(one));
    ASSERT_EQ(NOERROR, joined->Available(available));
    EXPECT_EQ(1, available);
}

TEST(SequenceInputStreamTest, WhatIsClosedIsClosedWhole)
{
    AutoPtr<TracedStream> first = new TracedStream("abc");
    AutoPtr<TracedStream> second = new TracedStream("de");
    AutoPtr<IInputStream> joined = AJoinedStream(first.Get(), second.Get());

    ASSERT_EQ(NOERROR, joined->Close());
    EXPECT_TRUE(first->WasClosed());
    EXPECT_TRUE(second->WasClosed());

    // What a join that holds nothing answers is the end, which is what java
    // answers: its close lets go of both streams, and a read of a stream it
    // has nothing to hand over is answered -1 rather than refused. So is
    // what it has to give - nothing.
    Integer one = 7;
    EXPECT_EQ(NOERROR, joined->Read(one));
    EXPECT_EQ(-1, one);
    Array<Byte> buffer(2);
    Integer number = 7;
    EXPECT_EQ(NOERROR, joined->Read(buffer, 0, 2, number));
    EXPECT_EQ(-1, number);
    number = 7;
    EXPECT_EQ(NOERROR, joined->Read(buffer, number));
    EXPECT_EQ(-1, number);
    Integer available = 7;
    EXPECT_EQ(NOERROR, joined->Available(available));
    EXPECT_EQ(0, available);
    // And closing it again is no error.
    EXPECT_EQ(NOERROR, joined->Close());
}

TEST(SequenceInputStreamTest, TheSecondIsClosedWhenWhatItHoldsHasBeenRead)
{
    // java closes each of the streams it was given as it runs out, so reading
    // the join to the end closes the second one too. A join that kept it open
    // would hold whatever stands behind it - a file - until the join itself
    // was closed, which a caller that read it to the end need not do.
    AutoPtr<TracedStream> first = new TracedStream("ab");
    AutoPtr<TracedStream> second = new TracedStream("cd");
    AutoPtr<IInputStream> joined = AJoinedStream(first.Get(), second.Get());

    Integer one = 0;
    ASSERT_EQ(NOERROR, joined->Read(one));
    EXPECT_EQ((Integer)'a', one);
    EXPECT_FALSE(first->WasClosed());
    ASSERT_EQ(NOERROR, joined->Read(one));
    ASSERT_EQ(NOERROR, joined->Read(one));
    EXPECT_EQ((Integer)'c', one);
    // The first has run out and is closed; the second is being read.
    EXPECT_TRUE(first->WasClosed());
    EXPECT_FALSE(second->WasClosed());

    ASSERT_EQ(NOERROR, joined->Read(one));
    EXPECT_EQ((Integer)'d', one);
    EXPECT_FALSE(second->WasClosed());
    // The end of the last one is the end of the join, and closes it.
    ASSERT_EQ(NOERROR, joined->Read(one));
    EXPECT_EQ(-1, one);
    EXPECT_TRUE(second->WasClosed());

    // What is asked after that is still the end, and closing it once more is
    // no error either.
    ASSERT_EQ(NOERROR, joined->Read(one));
    EXPECT_EQ(-1, one);
    EXPECT_EQ(NOERROR, joined->Close());
}

TEST(SequenceInputStreamTest, AStreamThatAnswersAnEmptyRunIsMovedOnFrom)
{
    // An answer of nothing is not the end: java asks the stream behind for
    // the rest of the run, and so the bytes of the second stream come out
    // rather than an empty run being handed to the caller.
    AutoPtr<EmptyRunStream> first = new EmptyRunStream();
    AutoPtr<TracedStream> second = new TracedStream("hi");
    AutoPtr<IInputStream> joined = AJoinedStream(first.Get(), second.Get());

    Array<Byte> buffer(4);
    Integer number = -1;
    ASSERT_EQ(NOERROR, joined->Read(buffer, 0, 4, number));
    EXPECT_EQ(2, number);
    EXPECT_STREQ("hi", TextOf(buffer, number).string());
    EXPECT_EQ(1, first->HowManyRunsWereAsked());
    EXPECT_TRUE(first->WasClosed());
}

TEST(SequenceInputStreamTest, AStreamThatWillNotCloseStopsTheClosingAndIsStillRead)
{
    // java's close closes what it holds in turn, so what the first refuses
    // with comes out of the close: what stands behind it is not closed at all,
    // and the one that refused is still the one being read.
    AutoPtr<RefusingCloseStream> first = new RefusingCloseStream("ab");
    AutoPtr<TracedStream> second = new TracedStream("cd");
    AutoPtr<IInputStream> joined = AJoinedStream(first.Get(), second.Get());

    EXPECT_EQ(E_IO_EXCEPTION, joined->Close());
    EXPECT_EQ(1, first->HowManyClosesWereAsked());
    EXPECT_FALSE(second->WasClosed());

    Integer one = 0;
    ASSERT_EQ(NOERROR, joined->Read(one));
    EXPECT_EQ((Integer)'a', one);
}

TEST(SequenceInputStreamTest, WhatIsNotAStreamIsRefused)
{
    AutoPtr<IInputStream> one = AStreamOf("abc");
    AutoPtr<IInputStream> joined;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            CSequenceInputStream::New(nullptr, one.Get(), IID_IInputStream, (IInterface**)&joined));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            CSequenceInputStream::New(one.Get(), nullptr, IID_IInputStream, (IInterface**)&joined));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
