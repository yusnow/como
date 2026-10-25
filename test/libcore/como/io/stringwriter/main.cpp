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
#include "como.core.IAppendable.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuffer.h"
#include "como.io.CStringWriter.h"
#include "como.io.IStringWriter.h"
#include "como.io.IWriter.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::IAppendable;
using como::core::ICharSequence;
using como::core::IStringBuffer;
using como::io::CStringWriter;
using como::io::IID_IStringWriter;
using como::io::IStringWriter;
using como::io::IWriter;

/**
 * The writer under test seen through the faces the tests need: the buffer
 * accessors live on IStringWriter, the character methods on IWriter and the
 * appending ones on IAppendable.
 */
struct UnderTest
{
    AutoPtr<IStringWriter> mSw;
    AutoPtr<IWriter> mWriter;
    AutoPtr<IAppendable> mAppendable;

    Boolean IsNull() const
    {
        return mSw == nullptr || mWriter == nullptr || mAppendable == nullptr;
    }
};

static UnderTest MakeWriter(Integer initialSize)
{
    UnderTest under;

    AutoPtr<IInterface> obj;
    ECode ec = initialSize < 0
            ? CStringWriter::New(IID_IStringWriter, (IInterface**)&obj)
            : CStringWriter::New(
                    initialSize, IID_IStringWriter, (IInterface**)&obj);
    if (FAILED(ec)) {
        return under;
    }

    under.mSw = IStringWriter::Probe(obj);
    under.mWriter = IWriter::Probe(obj);
    under.mAppendable = IAppendable::Probe(obj);
    return under;
}

static UnderTest MakeWriter()
{
    return MakeWriter(-1);
}

/**
 * The characters collected so far, which is exactly what ToString reports.
 */
static String Collected(IStringWriter* sw)
{
    String text;
    EXPECT_TRUE(SUCCEEDED(sw->ToString(text)));
    return text;
}

static void ExpectCollected(IStringWriter* sw, const char* expected)
{
    EXPECT_STREQ(expected, Collected(sw).string());
}

TEST(StringWriterTest, BufferStartsEmpty)
{
    UnderTest under = MakeWriter();
    ASSERT_FALSE(under.IsNull());

    EXPECT_TRUE(Collected(under.mSw).IsEmpty());

    // The initial size is only a hint for the buffer, it does not put anything
    // into it.
    UnderTest sized = MakeWriter(64);
    ASSERT_FALSE(sized.IsNull());
    EXPECT_TRUE(Collected(sized.mSw).IsEmpty());
}

TEST(StringWriterTest, WritesAllTheWriteOverloads)
{
    UnderTest under = MakeWriter();
    ASSERT_FALSE(under.IsNull());
    IWriter* writer = under.mWriter;

    // A character, given as its code point, and a whole string.
    ASSERT_TRUE(SUCCEEDED(writer->Write((Integer)'a')));
    ASSERT_TRUE(SUCCEEDED(writer->Write(String("bcd"))));
    ExpectCollected(under.mSw, "abcd");

    // A whole character array and a window of one.
    Array<Char> buffer(4);
    buffer[0] = 'x';
    buffer[1] = 'e';
    buffer[2] = 'f';
    buffer[3] = 'y';
    ASSERT_TRUE(SUCCEEDED(writer->Write(buffer)));
    ExpectCollected(under.mSw, "abcdxefy");
    ASSERT_TRUE(SUCCEEDED(writer->Write(buffer, 1, 2)));
    ExpectCollected(under.mSw, "abcdxefyef");

    // A window of a string.
    ASSERT_TRUE(SUCCEEDED(writer->Write(String("0123456"), 2, 3)));
    ExpectCollected(under.mSw, "abcdxefyef234");
}

TEST(StringWriterTest, EveryWriteIsCumulative)
{
    UnderTest under = MakeWriter();
    ASSERT_FALSE(under.IsNull());

    // Unlike the file oriented writers there is no buffer to flush and no
    // close to worry about, the text is simply collected.
    for (Integer i = 0;  i < 5;  i++) {
        ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("ab"))));
        EXPECT_EQ((i + 1) * 2, Collected(under.mSw).GetLength());
    }
    ExpectCollected(under.mSw, "ababababab");
}

TEST(StringWriterTest, FlushAndCloseAreNoOpsAndWritingContinues)
{
    UnderTest under = MakeWriter();
    ASSERT_FALSE(under.IsNull());

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("kept"))));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectCollected(under.mSw, "kept");

    // Closing a StringWriter has no effect in java either: the buffer stays
    // reachable through ToString and further writes still land in it.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Close()));
    ExpectCollected(under.mSw, "kept");

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String(" more"))));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Flush()));
    ExpectCollected(under.mSw, "kept more");

    // Closing twice is harmless.
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Close()));
}

TEST(StringWriterTest, GetBufferIsTheLiveBuffer)
{
    UnderTest under = MakeWriter();
    ASSERT_FALSE(under.IsNull());

    AutoPtr<IStringBuffer> buf;
    ASSERT_TRUE(SUCCEEDED(under.mSw->GetBuffer(buf)));
    ASSERT_TRUE(buf != nullptr);

    // Text appended through the buffer shows up in ToString, and text written
    // through the writer shows up in the buffer: the two share one buffer.
    ASSERT_TRUE(SUCCEEDED(buf->Append(String("xyz"))));
    ExpectCollected(under.mSw, "xyz");

    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("!"))));
    Integer length = -1;
    ASSERT_TRUE(SUCCEEDED(buf->GetLength(length)));
    EXPECT_EQ(4, length);

    String all;
    ASSERT_TRUE(SUCCEEDED(buf->ToString(all)));
    EXPECT_STREQ("xyz!", all.string());

    // Asking for the buffer twice hands out the same object.
    AutoPtr<IStringBuffer> again;
    ASSERT_TRUE(SUCCEEDED(under.mSw->GetBuffer(again)));
    EXPECT_TRUE(again.Get() == buf.Get());
}

TEST(StringWriterTest, AppendsCharSequences)
{
    UnderTest under = MakeWriter();
    ASSERT_FALSE(under.IsNull());
    IAppendable* appender = under.mAppendable;

    AutoPtr<ICharSequence> csq = CoreUtils::Box(String("abcdef"));

    ASSERT_TRUE(SUCCEEDED(appender->Append(csq)));
    ExpectCollected(under.mSw, "abcdef");

    // Only the requested window of the sequence is appended.
    ASSERT_TRUE(SUCCEEDED(appender->Append(csq, 1, 4)));
    ExpectCollected(under.mSw, "abcdefbcd");

    ASSERT_TRUE(SUCCEEDED(appender->Append('Z')));
    ExpectCollected(under.mSw, "abcdefbcdZ");

    // A null sequence appends the same four letters appending "null" would.
    ASSERT_TRUE(SUCCEEDED(appender->Append((ICharSequence*)nullptr)));
    ExpectCollected(under.mSw, "abcdefbcdZnull");
}

TEST(StringWriterTest, RejectsAWindowOutsideACharacterArray)
{
    UnderTest under = MakeWriter();
    ASSERT_FALSE(under.IsNull());

    Array<Char> buffer(3);
    buffer[0] = 'a';
    buffer[1] = 'b';
    buffer[2] = 'c';

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(buffer, 2, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(buffer, -1, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(buffer, 0, -1));
    EXPECT_TRUE(Collected(under.mSw).IsEmpty());

    // An array that is not there is not an array of no characters.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            under.mWriter->Write(Array<Char>(), 0, 0));

    // An empty window is not an error and adds nothing.
    EXPECT_TRUE(SUCCEEDED(under.mWriter->Write(buffer, 1, 0)));
    EXPECT_TRUE(Collected(under.mSw).IsEmpty());
}

TEST(StringWriterTest, AWindowOutsideAStringIsRefused)
{
    /**
     * java.io.StringWriter takes the window through append(CharSequence,from,to),
     * so a window that is not inside the text is an IndexOutOfBoundsException
     * and nothing is written. It used to be clamped here - a window of "abcde"
     * from 3 of 5 characters wrote "de" and answered that it was done, which is
     * a part of what was asked for passed off as the whole of it.
     */
    UnderTest under = MakeWriter();
    ASSERT_FALSE(under.IsNull());

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String("abcde"), 3, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String("abcde"), 6, 1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String("abcde"), -1, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String("abcde"), 2, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String("abcde"), 6, 0));
    EXPECT_TRUE(Collected(under.mSw).IsEmpty()) << "none of them wrote anything";

    // a window that is inside it, up to the whole of it and the empty one
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("abcde"), 3, 2)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("abcde"), 5, 0)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String("abcde"), 0, 5)));
    ExpectCollected(under.mSw, "deabcde");

    /**
     * A text that is not there is the four characters "null", the way appending
     * one is, and the window is taken inside those.
     */
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String(), 0, 0)));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String(), 0, 2)));
    ExpectCollected(under.mSw, "deabcdenu");
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            under.mWriter->Write(String(), 0, 5));
    ASSERT_TRUE(SUCCEEDED(under.mWriter->Write(String(), 1, 3)));
    ExpectCollected(under.mSw, "deabcdenuull");
}

TEST(StringWriterTest, NegativeInitialSizeIsRefused)
{
    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CStringWriter::New(
            -1, IID_IStringWriter, (IInterface**)&obj));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
