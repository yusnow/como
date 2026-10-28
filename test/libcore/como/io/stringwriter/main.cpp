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
#include <vector>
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

//-------------------------------------------------------------------------
// What java answers to a run of writes and appends into one StringWriter: the
// steps in the order the row says, and after each `n` the figures of what the
// writer holds.
//
// What is being asked here is that the two doors lead into the same room: what
// is written and what is appended land in one buffer, in the order they came,
// and a closing does not shut either door -- a string writer has nothing to
// close.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfAWritingRun111 {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep111(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** The characters a step names, written as their numbers split by commas. */
static String TextOfTheStep111(
    /* [in] */ const String& text)
{
    String out = String("");
    Integer at = 0;
    while (at < text.GetLength()) {
        Integer comma = text.IndexOf(",", at);
        if (comma < 0) {
            comma = text.GetLength();
        }
        out += String::ValueOf((Char)NumberInTheStep111(text.Substring(at, comma)));
        at = comma + 1;
    }
    return out;
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal111(
    /* [in] */ ECode ec)
{
    if (ec == como::io::E_IO_EXCEPTION) {
        return String("!IOException");
    }
    if (ec == como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!StringIndexOutOfBoundsException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** What the writer holds, as java writes it. */
static String WhatTheWriterHolds(
    /* [in] */ IStringWriter* writer)
{
    String said;
    if (FAILED(writer->ToString(said))) {
        return String("!NoSuchElementException");
    }
    // GetChar reads a character; said[i] would read a byte of the utf-8 the
    // String is kept in, which is only the same thing while it is all ascii
    String out = String::Format("%d:", said.GetLength());
    for (Integer i = 0;  i < said.GetLength();  i++) {
        out += String::Format("%d,", (Integer)said.GetChar(i));
    }
    return out;
}

/** One step of the run. */
static String StepOfAWritingRun111(
    /* [in] */ IWriter* cur,
    /* [in] */ IAppendable* appender,
    /* [in] */ IStringWriter* writer,
    /* [in] */ const String& step)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (cur == nullptr) {
        return String("!NullPointerException");
    }

    ECode ec = NOERROR;

    if (op.Equals("c")) {
        ec = cur->Write(NumberInTheStep111(rest));
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal111(ec);
    }
    else if (op.Equals("s")) {
        Integer first = rest.IndexOf(":");
        if (first < 0) {
            String text = TextOfTheStep111(rest);
            ec = cur->Write(text);
        }
        else {
            Integer second = rest.IndexOf(":", first + 1);
            String text = TextOfTheStep111(rest.Substring(0, first));
            Integer offset = NumberInTheStep111(rest.Substring(first + 1, second));
            Integer size = NumberInTheStep111(
                    rest.Substring(second + 1, rest.GetLength()));
            ec = cur->Write(text, offset, size);
        }
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal111(ec);
    }
    else if (op.Equals("a")) {
        Integer first = rest.IndexOf(":");
        AutoPtr<ICharSequence> seq;
        String text = TextOfTheStep111(
                (first < 0) ? rest : rest.Substring(0, first));
        seq = CoreUtils::Box(text);
        if (first < 0) {
            ec = appender->Append(seq);
        }
        else {
            Integer second = rest.IndexOf(":", first + 1);
            Integer start = NumberInTheStep111(rest.Substring(first + 1, second));
            Integer end = NumberInTheStep111(
                    rest.Substring(second + 1, rest.GetLength()));
            ec = appender->Append(seq, start, end);
        }
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal111(ec);
    }
    else if (op.Equals("ac")) {
        ec = appender->Append((Char)NumberInTheStep111(rest));
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal111(ec);
    }
    else if (op.Equals("an")) {
        ec = appender->Append((ICharSequence*)nullptr);
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal111(ec);
    }
    else if (op.Equals("n")) {
        return WhatTheWriterHolds(writer);
    }
    else if (op.Equals("f")) {
        ec = cur->Flush();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal111(ec);
    }
    else if (op.Equals("cl")) {
        ec = cur->Close();
        return SUCCEEDED(ec) ? String("-") : NameOfTheRefusal111(ec);
    }

    return String("!RuntimeException");
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAWritingRun111(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    AutoPtr<IStringWriter> writer;
    ECode ec = CStringWriter::New(IID_IStringWriter, (IInterface**)&writer);
    if (FAILED(ec)) {
        return NameOfTheRefusal111(ec);
    }
    AutoPtr<IWriter> cur = IWriter::Probe(writer.Get());
    AutoPtr<IAppendable> appender = IAppendable::Probe(writer.Get());

    Boolean firstAnswer = true;
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        String answer = StepOfAWritingRun111(cur, appender, writer.Get(), step);

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }
    return out;
}

static const AnsweredOfAWritingRun111 JAVA_ANSWERED_OF_A_WRITING_RUN111[] = {
    { "c:97;n;c:98;n", "-|1:97,|-|2:97,98," },
    { "s:97,98,99;n", "-|3:97,98,99," },
    { "s:97,98,99:1:2;n", "-|2:98,99," },
    { "s:97,98,99:0:4;n", "!IndexOutOfBoundsException|0:" },
    { "s:97,98,99:-1:1;n", "!IndexOutOfBoundsException|0:" },
    { "s:;n", "-|0:" },
    { "a:97,98;n", "-|2:97,98," },
    { "a:97,98:0:1;n", "-|1:97," },
    { "a:97,98:1:5;n", "!StringIndexOutOfBoundsException|0:" },
    { "ac:90;n;ac:122", "-|1:90,|-" },
    { "an;n", "-|4:110,117,108,108," },
    { "c:97;a:98;ac:99;s:100;n", "-|-|-|-|4:97,98,99,100," },
    { "c:97;f;n", "-|-|1:97," },
    { "cl;c:97;n", "-|-|1:97," },
    { "c:97;cl;n", "-|-|1:97," },
    { "cl;cl;c:97", "-|-|-" },
    { "cl;f;c:97;n", "-|-|-|1:97," },
    { "s:20013,25991;n", "-|2:20013,25991," },
    { "c:97;n;s:98;n;c:99;n", "-|1:97,|-|2:97,98,|-|3:97,98,99," },
    { "a:;n", "-|0:" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_WRITING_RUN111 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_WRITING_RUN111) / \
               sizeof(JAVA_ANSWERED_OF_A_WRITING_RUN111[0])))

TEST(StringWriterTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_WRITING_RUN111;  i++) {
        String got = AskOfAWritingRun111(
                JAVA_ANSWERED_OF_A_WRITING_RUN111[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_WRITING_RUN111[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_WRITING_RUN111[i].spec;
    }
}

