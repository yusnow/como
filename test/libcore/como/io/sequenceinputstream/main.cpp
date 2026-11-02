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
    AutoPtr<IInputStream> first = AStreamOf("abc");
    AutoPtr<IInputStream> second = AStreamOf("de");
    AutoPtr<IInputStream> joined = AJoinedStream(first.Get(), second.Get());

    ASSERT_EQ(NOERROR, joined->Close());
    // Closing the join closes what it joins, and answers nothing more.
    Integer one = 0;
    EXPECT_EQ(E_IO_EXCEPTION, joined->Read(one));
    Array<Byte> buffer(2);
    Integer number = 0;
    EXPECT_EQ(E_IO_EXCEPTION, joined->Read(buffer, 0, 2, number));
    Integer available = -1;
    EXPECT_EQ(E_IO_EXCEPTION, joined->Available(available));
    // And closing it again is no error.
    EXPECT_EQ(NOERROR, joined->Close());

    // What was joined is asked to close as well - and whether that shuts it
    // is its own business: a stream whose characters are all in hand stays
    // readable after a close, which is what java answers for a byte array
    // stream. What the join promises is only that it lets go of both.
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
