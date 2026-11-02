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
// ported from harmony's LineNumberInputStreamTest. What is counted is what the
// JVM was measured to count (see §6.195): a '\n' counts, a '\r' counts, the
// '\n' of a "\r\n" does not count again, and what stands after the last ending
// is not counted even at the end of the stream.
//=========================================================================

#include <gtest/gtest.h>
#include "como.io.CByteArrayInputStream.h"
#include "como.io.CLineNumberInputStream.h"
#include "como.io.IInputStream.h"
#include "como.io.ILineNumberInputStream.h"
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
using como::io::CLineNumberInputStream;
using como::io::IInputStream;
using como::io::IID_IInputStream;
using como::io::ILineNumberInputStream;
using como::io::IID_ILineNumberInputStream;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace {

/** A counting stream over the bytes of the text given. */
AutoPtr<ILineNumberInputStream> AStreamOf(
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
    AutoPtr<IInputStream> behind;
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(bytes, IID_IInputStream,
            (IInterface**)&behind));
    AutoPtr<ILineNumberInputStream> counting;
    EXPECT_EQ(NOERROR, CLineNumberInputStream::New(behind.Get(), IID_ILineNumberInputStream,
            (IInterface**)&counting));
    return counting;
}

/** Reads the whole of a stream one byte at a time. */
void ReadAll(
    /* [in] */ IInputStream* stream)
{
    Integer one = 0;
    while (true) {
        ECode ec = stream->Read(one);
        ASSERT_EQ(NOERROR, ec);
        if (one < 0) {
            break;
        }
    }
}

}  // namespace

TEST(LineNumberInputStreamTest, WhatIsReadCountsTheLinesItPassed)
{
    AutoPtr<ILineNumberInputStream> counting = AStreamOf("a\nb\nc");
    ASSERT_TRUE(counting != nullptr);
    Integer number = -1;
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(0, number);

    // What stands after the last ending is not counted, even when the end is
    // reached: this is where the stream and the reader of the same name part.
    ReadAll(IInputStream::Probe(counting.Get()));
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(2, number);

    // A text that ends at an ending counts them all.
    AutoPtr<ILineNumberInputStream> ended = AStreamOf("a\nb\nc\n");
    ReadAll(IInputStream::Probe(ended.Get()));
    ASSERT_EQ(NOERROR, ended->GetLineNumber(number));
    EXPECT_EQ(3, number);
}

TEST(LineNumberInputStreamTest, ACarriageReturnAndItsNewlineCountOnce)
{
    // The two halves of a "\r\n" are one ending.
    AutoPtr<ILineNumberInputStream> pair = AStreamOf("a\r\nb");
    ReadAll(IInputStream::Probe(pair.Get()));
    Integer number = -1;
    ASSERT_EQ(NOERROR, pair->GetLineNumber(number));
    EXPECT_EQ(1, number);

    // A '\r' that stands on its own is an ending of its own here, which is
    // what the JVM answers as well.
    AutoPtr<ILineNumberInputStream> lone = AStreamOf("a\rb");
    ReadAll(IInputStream::Probe(lone.Get()));
    ASSERT_EQ(NOERROR, lone->GetLineNumber(number));
    EXPECT_EQ(1, number);
}

TEST(LineNumberInputStreamTest, WhatIsReadAsARunCountsTheSame)
{
    AutoPtr<ILineNumberInputStream> counting = AStreamOf("x\ny\nz");
    Array<Byte> room(8);
    Integer number = -1;
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(room, 0, 8, number));
    EXPECT_EQ(5, number);
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(2, number);

    // The end of the stream counts nothing more.
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(room, 0, 8, number));
    EXPECT_EQ(-1, number);
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(2, number);
}

TEST(LineNumberInputStreamTest, WhatIsSetOrMarkedIsWhereCountingGoesOn)
{
    AutoPtr<ILineNumberInputStream> counting = AStreamOf("x\ny\nz");
    Integer one = 0;
    Integer number = -1;

    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(one));
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(one));
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(1, number);

    // What the count is set to is where counting goes on from.
    ASSERT_EQ(NOERROR, counting->SetLineNumber(100));
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(one));
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(100, number);

    // A mark takes the count with it and a reset takes it back.
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Mark(16));
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(one));
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(101, number);
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Reset());
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(100, number);
}

TEST(LineNumberInputStreamTest, WhatIsSkippedIsCountedAsRead)
{
    AutoPtr<ILineNumberInputStream> counting = AStreamOf("a\nb\nc");
    Long skipped = 0;
    Integer number = -1;

    // What is passed over is read and let go of, so what it held is counted.
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Skip(2, skipped));
    EXPECT_EQ(2L, skipped);
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(1, number);
}

TEST(LineNumberInputStreamTest, WhatIsNotAStreamIsNotACountingStream)
{
    AutoPtr<ILineNumberInputStream> none;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            CLineNumberInputStream::New(nullptr, IID_ILineNumberInputStream,
                    (IInterface**)&none));
    EXPECT_TRUE(none == nullptr);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
