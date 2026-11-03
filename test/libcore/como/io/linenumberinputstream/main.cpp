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
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;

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

namespace {

/** What a single-byte read is expected to hand out, byte by byte. */
Array<Integer> WantedOf(
    /* [in] */ const Integer* bytes,
    /* [in] */ Integer count)
{
    Array<Integer> wanted(count);
    for (Integer i = 0; i < count; i++) {
        wanted[i] = bytes[i];
    }
    return wanted;
}

/** Reads the whole stream one byte at a time and asks for every byte it got. */
void ReadOneByOne(
    /* [in] */ IInputStream* stream,
    /* [in] */ const Array<Integer>& wanted,
    /* [out] */ Integer& lines)
{
    Integer one = 0;
    for (Integer i = 0; i < wanted.GetLength(); i++) {
        EXPECT_EQ(NOERROR, stream->Read(one));
        EXPECT_EQ(wanted[i], one) << "byte " << i;
    }
    EXPECT_EQ(NOERROR, stream->Read(one));
    EXPECT_EQ(-1, one);
    EXPECT_EQ(NOERROR, ILineNumberInputStream::Probe(stream)->GetLineNumber(lines));
}

/** Reads the whole stream in runs of cap bytes and asks for every byte it got. */
void ReadInRuns(
    /* [in] */ IInputStream* stream,
    /* [in] */ Integer cap,
    /* [in] */ const Array<Integer>& wanted)
{
    Array<Byte> room(cap);
    ASSERT_FALSE(room.IsNull());
    Integer at = 0;
    while (true) {
        Integer number = -2;
        EXPECT_EQ(NOERROR, stream->Read(room, 0, cap, number));
        if (number < 0) {
            break;
        }
        EXPECT_GT(number, 0);
        for (Integer i = 0; i < number; i++) {
            ASSERT_LT(at, wanted.GetLength());
            EXPECT_EQ(wanted[at], (Integer)(Byte)room[i]) << "byte " << at;
            at++;
        }
    }
    EXPECT_EQ(wanted.GetLength(), at);
}

}  // namespace

/**
 * A '\r' and a "\r\n" are both handed out as one '\n': that is what the JVM
 * answers (B188), and it is why the class counts a "\r\n" once.
 */
TEST(LineNumberInputStreamTest, WhatIsReadComesBackTranslated)
{
    AutoPtr<ILineNumberInputStream> lone = AStreamOf("a\rb");
    const Integer loneWanted[] = {97, 10, 98};
    Integer lines = -1;
    ReadOneByOne(IInputStream::Probe(lone.Get()), WantedOf(loneWanted, 3), lines);
    EXPECT_EQ(1, lines);

    // The two halves of a "\r\n" come out as one '\n'.
    AutoPtr<ILineNumberInputStream> pair = AStreamOf("a\r\nb");
    const Integer pairWanted[] = {97, 10, 98};
    ReadOneByOne(IInputStream::Probe(pair.Get()), WantedOf(pairWanted, 3), lines);
    EXPECT_EQ(1, lines);

    // Two '\r' in a row are two endings, each handed out as a '\n'.
    AutoPtr<ILineNumberInputStream> twice = AStreamOf("a\r\rb");
    const Integer twiceWanted[] = {97, 10, 10, 98};
    ReadOneByOne(IInputStream::Probe(twice.Get()), WantedOf(twiceWanted, 4), lines);
    EXPECT_EQ(2, lines);

    // A '\n' of its own comes out as it stands.
    AutoPtr<ILineNumberInputStream> feed = AStreamOf("a\nb");
    const Integer feedWanted[] = {97, 10, 98};
    ReadOneByOne(IInputStream::Probe(feed.Get()), WantedOf(feedWanted, 3), lines);
    EXPECT_EQ(1, lines);

    // A '\r' at the end of the stream is still handed out as a '\n'.
    AutoPtr<ILineNumberInputStream> last = AStreamOf("x\r");
    const Integer lastWanted[] = {120, 10};
    ReadOneByOne(IInputStream::Probe(last.Get()), WantedOf(lastWanted, 2), lines);
    EXPECT_EQ(1, lines);
}

/** What a run read hands out is translated in the same way, however the run
 *  falls upon the "\r\n": a '\r' that stands at the end of one run peeks at
 *  the '\n' that stands in the next one. */
TEST(LineNumberInputStreamTest, WhatIsReadAsARunComesBackTranslated)
{
    const Integer pairWanted[] = {97, 10, 98};
    Integer lines = -1;

    AutoPtr<ILineNumberInputStream> whole = AStreamOf("a\r\nb");
    ReadInRuns(IInputStream::Probe(whole.Get()), 8, WantedOf(pairWanted, 3));
    ASSERT_EQ(NOERROR, whole->GetLineNumber(lines));
    EXPECT_EQ(1, lines);

    // One byte at a time: every read is a run of its own.
    AutoPtr<ILineNumberInputStream> ones = AStreamOf("a\r\nb");
    ReadInRuns(IInputStream::Probe(ones.Get()), 1, WantedOf(pairWanted, 3));
    ASSERT_EQ(NOERROR, ones->GetLineNumber(lines));
    EXPECT_EQ(1, lines);

    // The "\r" is the last byte of the first run and the "\n" stands in the
    // second one: they are still one ending.
    AutoPtr<ILineNumberInputStream> split = AStreamOf("a\r\nb");
    ReadInRuns(IInputStream::Probe(split.Get()), 2, WantedOf(pairWanted, 3));
    ASSERT_EQ(NOERROR, split->GetLineNumber(lines));
    EXPECT_EQ(1, lines);

    // The "\r" is the last byte of the first run and what stands behind it is
    // not a "\n": that byte waits in the register and comes out in the next
    // run, it is not lost.
    AutoPtr<ILineNumberInputStream> waiting = AStreamOf("a\rb");
    const Integer loneWanted2[] = {97, 10, 98};
    ReadInRuns(IInputStream::Probe(waiting.Get()), 2, WantedOf(loneWanted2, 3));
    ASSERT_EQ(NOERROR, waiting->GetLineNumber(lines));
    EXPECT_EQ(1, lines);

    // Two '\r' in a row, the last one at the end of the stream.
    AutoPtr<ILineNumberInputStream> twice = AStreamOf("a\r\r");
    const Integer twiceWanted[] = {97, 10, 10};
    ReadInRuns(IInputStream::Probe(twice.Get()), 8, WantedOf(twiceWanted, 3));
    ASSERT_EQ(NOERROR, twice->GetLineNumber(lines));
    EXPECT_EQ(2, lines);

    // A '\r' at the end of the stream comes out as a '\n' in a run too.
    AutoPtr<ILineNumberInputStream> last = AStreamOf("ab\r");
    const Integer lastWanted[] = {97, 98, 10};
    ReadInRuns(IInputStream::Probe(last.Get()), 8, WantedOf(lastWanted, 3));
    ASSERT_EQ(NOERROR, last->GetLineNumber(lines));
    EXPECT_EQ(1, lines);
}

/** What the stream says it can give without blocking is a half of what stands
 *  behind it, because two of its bytes may be one ending (B188). */
TEST(LineNumberInputStreamTest, WhatItSaysItHoldsIsAHalfOfWhatIsBehind)
{
    AutoPtr<ILineNumberInputStream> counting = AStreamOf("a\r\nb");
    Integer number = -1;
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Available(number));
    EXPECT_EQ(2, number);

    // One byte read, three raw bytes behind: still a half.
    Integer one = 0;
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(one));
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Available(number));
    EXPECT_EQ(1, number);
}

/** A mark takes the count and the byte it peeked at with it, and a reset takes
 *  both back: the byte a '\r' peeked at comes out once, not twice. */
TEST(LineNumberInputStreamTest, AMarkCarriesTheByteItPeekedAt)
{
    // A mark taken right after a '\r' whose next byte was peeked: the peeked
    // byte comes back after the reset and is not handed out twice.
    AutoPtr<ILineNumberInputStream> lone = AStreamOf("a\rb");
    IInputStream* stream = IInputStream::Probe(lone.Get());
    Integer one = 0;
    Integer number = -1;
    ASSERT_EQ(NOERROR, stream->Read(one));
    EXPECT_EQ(97, one);
    ASSERT_EQ(NOERROR, stream->Read(one));
    EXPECT_EQ(10, one);
    ASSERT_EQ(NOERROR, lone->GetLineNumber(number));
    EXPECT_EQ(1, number);
    ASSERT_EQ(NOERROR, stream->Mark(16));
    ASSERT_EQ(NOERROR, stream->Reset());
    ASSERT_EQ(NOERROR, lone->GetLineNumber(number));
    EXPECT_EQ(1, number);
    ASSERT_EQ(NOERROR, stream->Read(one));
    EXPECT_EQ(98, one);
    ASSERT_EQ(NOERROR, stream->Read(one));
    EXPECT_EQ(-1, one);
    ASSERT_EQ(NOERROR, lone->GetLineNumber(number));
    EXPECT_EQ(1, number);

    // A mark taken at the beginning: the whole run comes round again, the
    // same way it came round the first time.
    AutoPtr<ILineNumberInputStream> pair = AStreamOf("a\r\nb");
    IInputStream* again = IInputStream::Probe(pair.Get());
    const Integer wanted[] = {97, 10, 98};
    ASSERT_EQ(NOERROR, again->Mark(16));
    for (Integer i = 0; i < 3; i++) {
        ASSERT_EQ(NOERROR, again->Read(one));
        EXPECT_EQ(wanted[i], one) << "first pass byte " << i;
    }
    ASSERT_EQ(NOERROR, pair->GetLineNumber(number));
    EXPECT_EQ(1, number);
    ASSERT_EQ(NOERROR, again->Reset());
    for (Integer i = 0; i < 3; i++) {
        ASSERT_EQ(NOERROR, again->Read(one));
        EXPECT_EQ(wanted[i], one) << "second pass byte " << i;
    }
    ASSERT_EQ(NOERROR, pair->GetLineNumber(number));
    EXPECT_EQ(1, number);
}

/** What is skipped is read the way it is read, so the translated bytes are
 *  what is counted as skipped (the JVM answers 3 here, not 4). */
TEST(LineNumberInputStreamTest, WhatIsSkippedIsCountedTheWayItIsRead)
{
    AutoPtr<ILineNumberInputStream> counting = AStreamOf("a\r\nb\nc");
    Long skipped = -1;
    Integer number = -1;

    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Skip(3, skipped));
    EXPECT_EQ(3L, skipped);
    ASSERT_EQ(NOERROR, counting->GetLineNumber(number));
    EXPECT_EQ(1, number);
    ASSERT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(number));
    EXPECT_EQ(10, number);
}

/** A window that does not stand in the buffer is refused, the way java refuses
 *  it, before anything is read. */
TEST(LineNumberInputStreamTest, AWindowOutsideTheBufferIsRefused)
{
    AutoPtr<ILineNumberInputStream> counting = AStreamOf("a\nb\nc");
    Array<Byte> room(8);
    Integer number = -2;

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            IInputStream::Probe(counting.Get())->Read(room, -1, 2, number));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            IInputStream::Probe(counting.Get())->Read(room, 0, 9, number));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            IInputStream::Probe(counting.Get())->Read(room, 8, 1, number));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            IInputStream::Probe(counting.Get())->Read(room, 0, -1, number));

    // Nothing was read on the way: the count stands where it stood.
    Integer lines = -1;
    ASSERT_EQ(NOERROR, counting->GetLineNumber(lines));
    EXPECT_EQ(0, lines);

    // A run of no room at all is not an error and reads nothing.
    EXPECT_EQ(NOERROR, IInputStream::Probe(counting.Get())->Read(room, 0, 0, number));
    EXPECT_EQ(0, number);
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
