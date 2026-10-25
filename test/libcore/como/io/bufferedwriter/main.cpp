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

#include "como/core/CoreUtils.h"
#include "como/core/System.h"
#include "como.core.IAppendable.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuffer.h"
#include "como.io.CBufferedWriter.h"
#include "como.io.CStringWriter.h"
#include "como.io.IBufferedWriter.h"
#include "como.io.IStringWriter.h"
#include "como.io.IWriter.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using como::core::CoreUtils;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::IAppendable;
using como::core::ICharSequence;
using como::core::System;
using como::io::CBufferedWriter;
using como::io::CStringWriter;
using como::io::E_IO_EXCEPTION;
using como::io::IBufferedWriter;
using como::io::IID_IBufferedWriter;
using como::io::IID_IStringWriter;
using como::io::IStringWriter;
using como::io::IWriter;

/**
 * The writer the buffered writer feeds. A StringWriter is used because it
 * collects everything it receives, which is what makes the buffering
 * observable: as long as the characters sit in the buffer of the writer under
 * test, this one is still empty.
 */
struct Downstream
{
    AutoPtr<IStringWriter> mSw;
    AutoPtr<IWriter> mWriter;
};

static Downstream MakeDownstream()
{
    Downstream down;

    AutoPtr<IInterface> obj;
    if (FAILED(CStringWriter::New(IID_IStringWriter, (IInterface**)&obj))) {
        return down;
    }

    down.mSw = IStringWriter::Probe(obj);
    down.mWriter = IWriter::Probe(obj);
    return down;
}

static String Received(Downstream& down)
{
    String text;
    EXPECT_TRUE(SUCCEEDED(down.mSw->ToString(text)));
    return text;
}

static void ExpectReceived(Downstream& down, const char* expected)
{
    EXPECT_STREQ(expected, Received(down).string());
}

/**
 * The writer under test seen through the faces the tests need: NewLine lives
 * on IBufferedWriter, the character methods on IWriter and the appending ones
 * on IAppendable.
 */
struct UnderTest
{
    AutoPtr<IBufferedWriter> mBw;
    AutoPtr<IWriter> mWriter;
    AutoPtr<IAppendable> mAppendable;

    Boolean IsNull() const
    {
        return mBw == nullptr || mWriter == nullptr || mAppendable == nullptr;
    }
};

static UnderTest MakeWriter(IWriter* out, Integer bufferSize)
{
    UnderTest under;

    AutoPtr<IInterface> obj;
    ECode ec = bufferSize < 0
            ? CBufferedWriter::New(out, IID_IBufferedWriter, (IInterface**)&obj)
            : CBufferedWriter::New(
                    out, bufferSize, IID_IBufferedWriter, (IInterface**)&obj);
    if (FAILED(ec)) {
        return under;
    }

    under.mBw = IBufferedWriter::Probe(obj);
    under.mWriter = IWriter::Probe(obj);
    under.mAppendable = IAppendable::Probe(obj);
    return under;
}

static Array<Char> MakeChars(const char* text)
{
    Integer length = (Integer)strlen(text);
    Array<Char> chars(length);
    for (Integer i = 0;  i < length;  i++) {
        chars[i] = (Char)text[i];
    }
    return chars;
}

TEST(BufferedWriterTest, CharactersWaitInTheBuffer)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 4);
    ASSERT_FALSE(under.IsNull());

    // Filling the buffer up to its last slot still sends nothing on.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)'a')));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)'b')));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)'c')));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)'d')));
    EXPECT_TRUE(Received(down).IsEmpty());

    // The write that finds the buffer full is what pushes it out first.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)'e')));
    ExpectReceived(down, "abcd");

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "abcde");
}

TEST(BufferedWriterTest, AChunkAtLeastTheBufferSizeGoesStraightThrough)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 4);
    ASSERT_FALSE(under.IsNull());

    Array<Char> chunk = MakeChars("abcdef");
    ASSERT_EQ(6, chunk.GetLength());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(chunk, 0, 6)));
    // Six characters do not fit in a buffer of four, so they skip it.
    ExpectReceived(down, "abcdef");
}

TEST(BufferedWriterTest, AStraightThroughChunkKeepsTheOrder)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 4);
    ASSERT_FALSE(under.IsNull());

    // Two characters are held back, then a chunk that bypasses the buffer: the
    // pending characters have to leave first.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("ab"))));
    EXPECT_TRUE(Received(down).IsEmpty());

    Array<Char> chunk = MakeChars("cdefgh");
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(chunk, 0, 6)));
    ExpectReceived(down, "abcdefgh");
}

TEST(BufferedWriterTest, WritesSpanningTheBufferBoundaryAreSplitUp)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 4);
    ASSERT_FALSE(under.IsNull());

    Array<Char> first = MakeChars("abc");
    Array<Char> second = MakeChars("def");

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(first, 0, 3)));
    EXPECT_TRUE(Received(down).IsEmpty());

    // The second chunk fills the last slot, which empties the buffer, and the
    // rest of it stays behind for the next flush.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(second, 0, 3)));
    ExpectReceived(down, "abcd");

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "abcdef");
}

TEST(BufferedWriterTest, FlushPushesThePendingCharactersDown)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 16);
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("pending"))));
    EXPECT_TRUE(Received(down).IsEmpty());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "pending");

    // Flushing an empty buffer is not an error either.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "pending");
}

TEST(BufferedWriterTest, FlushCascadesThroughTheWriterBehindIt)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);

    UnderTest inner = MakeWriter(down.mWriter, 16);
    ASSERT_FALSE(inner.IsNull());
    UnderTest outer = MakeWriter(inner.mWriter, 16);
    ASSERT_FALSE(outer.IsNull());

    ASSERT_TRUE(SUCCEEDED(outer.mWriter->Write(String("cascade"))));
    EXPECT_TRUE(Received(down).IsEmpty());

    // Flushing hands the characters to the writer behind this one and asks it
    // to flush in turn, so the text ends up at the far end of the chain.
    ASSERT_TRUE(SUCCEEDED(outer.mWriter->Flush()));
    ExpectReceived(down, "cascade");
}

TEST(BufferedWriterTest, NewLineWritesTheLineSeparator)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 16);
    ASSERT_FALSE(under.IsNull());

    // line.separator is hardcoded to "\n" in HardcodedSystemProperties, so it
    // is the same on every platform libcore runs on. Reading it instead of
    // hardcoding it also keeps the check on the property table itself.
    String separator;
    ASSERT_TRUE(SUCCEEDED(System::GetProperty(String("line.separator"), separator)));
    ASSERT_FALSE(separator.IsEmpty());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("line"))));
    ASSERT_TRUE(SUCCEEDED(under.mBw->NewLine()));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, String("line") + separator);

    // A newline on its own brings nothing else along.
    ASSERT_TRUE(SUCCEEDED(under.mBw->NewLine()));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, String("line") + separator + separator);
}

TEST(BufferedWriterTest, EveryWriteOverloadUsesTheBuffer)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 16);
    ASSERT_FALSE(under.IsNull());

    Array<Char> buffer = MakeChars("xy");
    Array<Char> window = MakeChars("0123456");

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write((Integer)'a')));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(buffer)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("cd"))));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(window, 2, 3)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("efgh"), 1, 2)));

    // None of them has reached the writer behind this one yet.
    EXPECT_TRUE(Received(down).IsEmpty());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "axycd234fg");
}

TEST(BufferedWriterTest, AppendsCharSequences)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 16);
    ASSERT_FALSE(under.IsNull());
    IAppendable* appender = under.mAppendable;

    AutoPtr<ICharSequence> csq = CoreUtils::Box(String("abcdef"));

    ASSERT_TRUE(SUCCEEDED(appender->Append(csq)));
    ASSERT_TRUE(SUCCEEDED(appender->Append(csq, 1, 4)));
    ASSERT_TRUE(SUCCEEDED(appender->Append('Z')));
    ASSERT_TRUE(SUCCEEDED(appender->Append((ICharSequence*)nullptr)));
    EXPECT_TRUE(Received(down).IsEmpty());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "abcdefbcdZnull");
}

/**
 * A window that is not in the text is refused, and refusing it must not put
 * anything in the buffer: what used to happen is that the characters asked for
 * were taken one piece at a time, the piece that was not there failed silently,
 * and the buffer kept what had been in it - which then went out as text.
 */
TEST(BufferedWriterTest, AWindowOutsideAStringIsRefusedAndNothingIsWritten)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 16);
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("abc"))));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String("abcdef"), 2, 10));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String("abcdef"), -1, 2));
    // an empty window at the very end of the text is not an error
    EXPECT_TRUE(SUCCEEDED(
            under.mWriter->Write(String("abcdef"), 6, 0)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "abc");

    // what is inside the text is written, after the refusal as before it
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("abcdef"), 1, 2)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "abcbc");
}


TEST(BufferedWriterTest, CloseFlushesAndThenRefusesWrites)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);
    UnderTest under = MakeWriter(down.mWriter, 16);
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("kept"))));
    EXPECT_TRUE(Received(down).IsEmpty());

    // Closing is what hands the pending characters over.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Close()));
    ExpectReceived(down, "kept");

    Array<Char> buffer = MakeChars("xy");
    EXPECT_EQ(E_IO_EXCEPTION, under.mWriter->Write(String("more")));
    EXPECT_EQ(E_IO_EXCEPTION, under.mWriter->Write((Integer)'x'));
    EXPECT_EQ(E_IO_EXCEPTION, under.mWriter->Write(buffer, 0, 2));
    EXPECT_EQ(E_IO_EXCEPTION, under.mWriter->Flush());
    ExpectReceived(down, "kept");

    // Closing an already closed writer is harmless.
    EXPECT_TRUE(SUCCEEDED(under.mWriter->Close()));
}

TEST(BufferedWriterTest, CloseClosesTheWriterBehindIt)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);

    UnderTest inner = MakeWriter(down.mWriter, 16);
    ASSERT_FALSE(inner.IsNull());
    UnderTest outer = MakeWriter(inner.mWriter, 16);
    ASSERT_FALSE(outer.IsNull());

    ASSERT_TRUE(SUCCEEDED(outer.mWriter->Write(String("cascade"))));
    ASSERT_TRUE(SUCCEEDED(outer.mWriter->Close()));

    // Close hands the text over and closes the writer behind in turn, so the
    // text has to reach the end of the chain without anyone flushing it.
    ExpectReceived(down, "cascade");

    // The writer behind was closed as well: it refuses further writes.
    EXPECT_EQ(E_IO_EXCEPTION, inner.mWriter->Write(String("nope")));
}

TEST(BufferedWriterTest, RejectsABadBufferSize)
{
    Downstream down = MakeDownstream();
    ASSERT_TRUE(down.mSw != nullptr);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedWriter::New(
            down.mWriter, 0, IID_IBufferedWriter, (IInterface**)&obj));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedWriter::New(
            down.mWriter, -1, IID_IBufferedWriter, (IInterface**)&obj));

    // The default size is used when none is asked for, and it is large enough
    // for these writes.
    UnderTest under = MakeWriter(down.mWriter, -1);
    ASSERT_FALSE(under.IsNull());
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("default"))));
    EXPECT_TRUE(Received(down).IsEmpty());
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectReceived(down, "default");
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
