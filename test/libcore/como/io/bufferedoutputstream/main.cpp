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

#include "como.io.CBufferedOutputStream.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CFileOutputStream.h"
#include "como.io.IBufferedOutputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IOutputStream.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CBufferedOutputStream;
using como::io::CFileOutputStream;
using como::io::IByteArrayOutputStream;
using como::io::IID_IBufferedOutputStream;
using como::io::IID_IByteArrayOutputStream;
using como::io::CByteArrayOutputStream;
using como::io::E_IO_EXCEPTION;
using como::io::IBufferedOutputStream;
using como::io::IByteArrayOutputStream;
using como::io::ICloseable;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IOutputStream;
using como::io::IOutputStream;

static Integer Expected(Integer index)
{
    return (index * 7) % 256;
}

static Array<Byte> MakeBytes(Integer length)
{
    Array<Byte> bytes(length);
    if (bytes.IsNull()) {
        return bytes;
    }
    for (Integer i = 0;  i < length;  i++) {
        bytes[i] = (Byte)Expected(i);
    }
    return bytes;
}

static AutoPtr<IByteArrayOutputStream> MakeSink()
{
    AutoPtr<IByteArrayOutputStream> sink;
    if (FAILED(CByteArrayOutputStream::New(
            IID_IByteArrayOutputStream, (IInterface**)&sink))) {
        return nullptr;
    }
    return sink;
}

static AutoPtr<IOutputStream> MakeBuffered(
    IByteArrayOutputStream* sink, Integer size, Boolean withSize = true)
{
    IOutputStream* sinkOut = IOutputStream::Probe(sink);
    if (sinkOut == nullptr) {
        return nullptr;
    }

    AutoPtr<IOutputStream> out;
    ECode ec = withSize
            ? CBufferedOutputStream::New(sinkOut, size, IID_IOutputStream, (IInterface**)&out)
            : CBufferedOutputStream::New(sinkOut, IID_IOutputStream, (IInterface**)&out);
    if (FAILED(ec)) {
        return nullptr;
    }
    return out;
}

static Integer SinkSize(IByteArrayOutputStream* sink)
{
    Integer size = -1;
    EXPECT_TRUE(SUCCEEDED(sink->GetSize(size)));
    return size;
}

static void ExpectSink(
    IByteArrayOutputStream* sink, const Array<Byte>& expected, Integer length)
{
    ASSERT_EQ(length, SinkSize(sink));

    Array<Byte> actual;
    Array<Byte>* actualHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(sink->ToByteArray(&actualHeld)));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(length, (Integer)actual.GetLength());
    for (Integer i = 0;  i < length;  i++) {
        EXPECT_EQ((Integer)(expected[i] & 0xff), (Integer)(actual[i] & 0xff))
                << "byte at index " << i;
    }
}

TEST(BufferedOutputStreamTest, NothingReachesSinkBeforeFlush)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    // Writes only fill the internal buffer, the sink is untouched.
    for (Integer i = 0;  i < 7;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(Expected(i))));
    }
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    EXPECT_EQ(7, SinkSize(sink));

    Array<Byte> expected = MakeBytes(7);
    ExpectSink(sink, expected, 7);
}

TEST(BufferedOutputStreamTest, WriteOneByteAtATime)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> expected = MakeBytes(20);
    for (Integer i = 0;  i < 20;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(expected[i])));
    }

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, expected, 20);
}

TEST(BufferedOutputStreamTest, BufferAutoFlushesWhenFull)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 4);
    ASSERT_TRUE(out != nullptr);

    // Filling the buffer exactly does not push anything out; the drain
    // happens at the start of the write that would overflow it.
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(Expected(i))));
    }
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Write(Expected(4))));
    EXPECT_EQ(4, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    Array<Byte> expected = MakeBytes(5);
    ExpectSink(sink, expected, 5);
}

TEST(BufferedOutputStreamTest, WriteArrayOverloadIsBuffered)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 16);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> buffer = MakeBytes(6);
    ASSERT_TRUE(SUCCEEDED(out->Write(buffer)));
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, buffer, 6);
}

TEST(BufferedOutputStreamTest, WriteAcrossBufferBoundary)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> first = MakeBytes(5);
    ASSERT_TRUE(SUCCEEDED(out->Write(first, 0, 5)));
    EXPECT_EQ(0, SinkSize(sink));

    // Six more bytes do not fit behind the five already buffered, so the
    // buffer is drained first and the block takes its place.
    Array<Byte> all = MakeBytes(11);
    ASSERT_TRUE(SUCCEEDED(out->Write(all, 5, 6)));
    EXPECT_EQ(5, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, all, 11);
}

TEST(BufferedOutputStreamTest, LargeBlockBypassesBuffer)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 4);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> small = MakeBytes(3);
    ASSERT_TRUE(SUCCEEDED(out->Write(small, 0, 3)));
    EXPECT_EQ(0, SinkSize(sink));

    // A block at least as large as the buffer skips it entirely, but the
    // pending bytes go out first so the ordering is preserved.
    Array<Byte> all = MakeBytes(13);
    ASSERT_TRUE(SUCCEEDED(out->Write(all, 3, 10)));
    EXPECT_EQ(13, SinkSize(sink));

    ExpectSink(sink, all, 13);
}

TEST(BufferedOutputStreamTest, ZeroLengthWrite)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> buffer = MakeBytes(4);
    ASSERT_TRUE(SUCCEEDED(out->Write(buffer, 0, 0)));
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    EXPECT_EQ(0, SinkSize(sink));
}

TEST(BufferedOutputStreamTest, WriteOutOfBounds)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> buffer = MakeBytes(4);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(buffer, -1, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(buffer, 0, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(buffer, 2, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(buffer, 5, 0));
}

TEST(BufferedOutputStreamTest, FlushIsIdempotent)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> expected = MakeBytes(3);
    ASSERT_TRUE(SUCCEEDED(out->Write(expected, 0, 3)));

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, expected, 3);
}

TEST(BufferedOutputStreamTest, CloseFlushes)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> expected = MakeBytes(5);
    ASSERT_TRUE(SUCCEEDED(out->Write(expected, 0, 5)));
    EXPECT_EQ(0, SinkSize(sink));

    ICloseable* closeable = ICloseable::Probe(out);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    ExpectSink(sink, expected, 5);
}

TEST(BufferedOutputStreamTest, ClosedStreamRejectsFurtherWrites)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    ASSERT_TRUE(SUCCEEDED(out->Write(Expected(0))));

    ICloseable* closeable = ICloseable::Probe(out);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    EXPECT_EQ(E_IO_EXCEPTION, out->Write(Expected(1)));

    Array<Byte> buffer = MakeBytes(4);
    EXPECT_EQ(E_IO_EXCEPTION, out->Write(buffer, 0, 2));

    EXPECT_EQ(E_IO_EXCEPTION, out->Flush());

    // Closing twice is harmless.
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));
}

TEST(BufferedOutputStreamTest, DefaultBufferSize)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 0, false);
    ASSERT_TRUE(out != nullptr);

    // Chunks small enough to be buffered, but far more of them than the
    // default buffer holds, so it has to drain on the way through.
    Array<Byte> expected = MakeBytes(20000);
    for (Integer offset = 0;  offset < 20000;  offset += 9) {
        Integer size = ((20000 - offset) < 9) ? (20000 - offset) : 9;
        ASSERT_TRUE(SUCCEEDED(out->Write(expected, offset, size)));
    }
    // The buffer drained along the way without any explicit flush, but the
    // tail is still held back.
    Integer drained = SinkSize(sink);
    EXPECT_GT(drained, 0);
    EXPECT_LT(drained, 20000);

    ASSERT_TRUE(SUCCEEDED(out->Flush()));
    ExpectSink(sink, expected, 20000);
}

TEST(BufferedOutputStreamTest, ConstructorRejectsBadArguments)
{
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    IOutputStream* sinkOut = IOutputStream::Probe(sink);
    ASSERT_TRUE(sinkOut != nullptr);

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CBufferedOutputStream::New(
            nullptr, IID_IOutputStream, (IInterface**)&out));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedOutputStream::New(
            sinkOut, 0, IID_IOutputStream, (IInterface**)&out));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedOutputStream::New(
            sinkOut, -8, IID_IOutputStream, (IInterface**)&out));
}

TEST(BufferedOutputStreamTest, InterfaceExposesStreamMethods)
{
    // IBufferedOutputStream declares the byte oriented methods a second time,
    // so a caller holding that interface must not have to probe for
    // IOutputStream; this walks the whole surface through the interface.
    AutoPtr<IByteArrayOutputStream> sink = MakeSink();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> out = MakeBuffered(sink, 8);
    ASSERT_TRUE(out != nullptr);

    IBufferedOutputStream* buffered = IBufferedOutputStream::Probe(out);
    ASSERT_TRUE(buffered != nullptr);

    Array<Byte> expected(7);
    ASSERT_FALSE(expected.IsNull());
    for (Integer i = 0;  i < 3;  i++) {
        expected[i] = (Byte)Expected(i);
        ASSERT_TRUE(SUCCEEDED(buffered->Write(expected[i])));
    }
    EXPECT_EQ(0, SinkSize(sink));

    ASSERT_TRUE(SUCCEEDED(buffered->Flush()));
    EXPECT_EQ(3, SinkSize(sink));

    // Write(buffer) is the overload the class inherits instead of overriding,
    // so it is the one that depends on the new declaration.
    Array<Byte> block = MakeBytes(4);
    ASSERT_TRUE(SUCCEEDED(buffered->Write(block)));
    for (Integer i = 0;  i < 4;  i++) {
        expected[3 + i] = block[i];
    }

    ASSERT_TRUE(SUCCEEDED(buffered->Close()));
    ExpectSink(sink, expected, 7);
    EXPECT_EQ(E_IO_EXCEPTION, buffered->Write(Expected(9)));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers to a run of writes through one BufferedOutputStream: the
// room the buffer has, then the writes, flushes and closing in the order the
// row says, and after each of them the figures of what has reached the stream
// underneath. What these rows are for is that moment: a write may go into the
// buffer, or through it, or be held until the buffer is full, and the same
// sequence of writes gives a different answer for each room.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfAWritingRun {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep99(
    /* [in] */ const String& text,
    /* [in] */ Integer radix)
{
    return (Integer)strtol(text.string(), nullptr, radix);
}

/** The bytes a step names, written as hexadecimal figures split by commas. */
static Array<Byte> BytesOfTheStep99(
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

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal99(
    /* [in] */ ECode ec)
{
    if (ec == como::io::E_IO_EXCEPTION) {
        return String("!IOException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** One step of the run, answering the stream the run has written into. */
static AutoPtr<IOutputStream> StepOfAWritingRun(
    /* [in] */ AutoPtr<IOutputStream> cur,
    /* [in, out] */ AutoPtr<IByteArrayOutputStream>& sink,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (cur == nullptr) {
        answer = String("!NullPointerException");
        return nullptr;
    }

    ECode ec = NOERROR;
    Integer byte = 0;

    if (op.Equals("w")) {
        Array<Byte> all = BytesOfTheStep99(rest);
        ec = cur->Write(all, 0, (Integer)all.GetLength());
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal99(ec);
        return cur;
    }
    else if (op.Equals("b")) {
        ec = cur->Write(NumberInTheStep99(rest, 16));
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal99(ec);
        return cur;
    }
    else if (op.Equals("f")) {
        ec = cur->Flush();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal99(ec);
        return cur;
    }
    else if (op.Equals("c")) {
        ec = cur->Close();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal99(ec);
        return cur;
    }
    else if (op.Equals("n")) {
        Array<Byte>* held = nullptr;
        ec = sink->ToByteArray(&held);
        if (FAILED(ec) || (held == nullptr)) {
            answer = NameOfTheRefusal99(ec);
            return cur;
        }
        String said = String("");
        for (Integer i = 0;  i < held->GetLength();  i++) {
            said += String::Format("%02x", (unsigned int)((*held)[i] & 0xff));
        }
        answer = String::Format("%d:", held->GetLength()) + said;
        delete held;
        return cur;
    }

    answer = String("!RuntimeException");
    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAWritingRun(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    Integer bar = all.IndexOf("|");
    String head = all.Substring(0, bar);
    String rest = all.Substring(bar + 1, all.GetLength());

    AutoPtr<IByteArrayOutputStream> sink;
    AutoPtr<IOutputStream> cur;
    if (FAILED(CByteArrayOutputStream::New(IID_IByteArrayOutputStream,
            (IInterface**)&sink))) {
        return String("!NoSuchElementException");
    }
    AutoPtr<IOutputStream> rawSink = IOutputStream::Probe(sink.Get());

    AutoPtr<IInterface> made;
    ECode ec = CBufferedOutputStream::New(rawSink,
            NumberInTheStep99(head, 10), IID_IBufferedOutputStream,
            (IInterface**)&made);
    if (FAILED(ec)) {
        out += NameOfTheRefusal99(ec);
        cur = nullptr;
    }
    else {
        out += String("-");
        cur = IOutputStream::Probe(made.Get());
    }

    Boolean first = false;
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
        cur = StepOfAWritingRun(cur, sink, step, answer);

        if (!first) {
            out += String("|");
        }
        out += answer;
        first = false;
    }
    return out;
}

static const AnsweredOfAWritingRun JAVA_ANSWERED_OF_A_WRITING_RUN[] = {
    { "4|b:61;n;b:62;n;f;n", "-|-|0:|-|0:|-|2:6162" },
    { "4|b:61;b:62;b:63;b:64;n;b:65;n", "-|-|-|-|-|0:|-|4:61626364" },
    { "4|w:61,62;n;w:63,64;n;w:65,66;n", "-|-|0:|-|0:|-|4:61626364" },
    { "2|w:61,62,63;n", "-|-|3:616263" },
    { "2|w:61;n;w:62;n;w:63;n", "-|-|0:|-|0:|-|2:6162" },
    { "8|w:61,62,63,64,65,66,67,68;n;w:69;n", "-|-|8:6162636465666768|-|8:6162636465666768" },
    { "4|w:;n;w:61;n", "-|-|0:|-|0:" },
    { "4|b:61;f;f;n", "-|-|-|-|1:61" },
    { "4|b:61;c;n", "-|-|-|1:61" },
    { "4|b:61;c;c", "-|-|-|-" },
    { "1|b:61;b:62;b:63;n", "-|-|-|-|2:6162" },
    { "1|w:61,62;n", "-|-|2:6162" },
    { "8|w:61,62,63;n;f;w:64,65,66,67,68,69,70,71,72;n", "-|-|0:|-|-|12:616263646566676869707172" },
    { "4|b:61;b:62;b:63;b:64;b:65;b:66;b:67;b:68;b:69;n", "-|-|-|-|-|-|-|-|-|-|8:6162636465666768" },
    { "3|w:61,62,63,64;n;w:65;n", "-|-|4:61626364|-|4:61626364" },
    { "3|w:61,62;w:63,64;n;f;n", "-|-|-|2:6162|-|4:61626364" },
    { "16|w:61,62,63,64,65,66,67,68,69,6a,6b,6c,6d,6e,6f,70;n;w:71;n;f;n", "-|-|16:6162636465666768696a6b6c6d6e6f70|-|16:6162636465666768696a6b6c6d6e6f70|-|17:6162636465666768696a6b6c6d6e6f7071" },
    { "2|w:61,62,63,64,65,66;n;n", "-|-|6:616263646566|6:616263646566" },
    { "4|b:ff;n;b:80;n;f;n", "-|-|0:|-|0:|-|2:ff80" },
    { "0|b:61;n", "!IllegalArgumentException|!NullPointerException|!NullPointerException" },
    { "4|b:61;b:62;c;n", "-|-|-|-|2:6162" },
    { "2|b:61;w:62,63,64;n", "-|-|-|4:61626364" },
    { "4|w:61,62,63;n;f;n;c;n", "-|-|0:|-|3:616263|-|3:616263" },
    { "2|b:61;b:62;b:63;f;n;b:64;n", "-|-|-|-|-|3:616263|-|3:616263" },
    { "4|w:61,62,63,64,65;n;f;n", "-|-|5:6162636465|-|5:6162636465" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_WRITING_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_WRITING_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_WRITING_RUN[0])))

/**
 * A write or a flush after the stream is closed is refused here, while java
 * lets both through in silence: java's BufferedOutputStream keeps no idea of
 * being closed, so a write only goes into the buffer and a flush of an empty
 * buffer only asks the stream underneath, which may well not mind. The three
 * runs that would show it are therefore left out of the table above, and the
 * choice this library makes is kept here instead. It is written up in the
 * migration document, in the section of things found but not changed.
 */
TEST(BufferedOutputStreamTest, AWriteAfterClosingIsRefusedHereThoughJavaTakesIt)
{
    AutoPtr<IByteArrayOutputStream> sink;
    ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IByteArrayOutputStream,
            (IInterface**)&sink));

    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, CBufferedOutputStream::New(
            IOutputStream::Probe(sink.Get()), 4, IID_IBufferedOutputStream, (IInterface**)&obj));
    AutoPtr<IOutputStream> stream = IOutputStream::Probe(obj.Get());

    EXPECT_EQ(NOERROR, stream->Write((Integer)'a'));
    EXPECT_EQ(NOERROR, stream->Close());
    EXPECT_EQ(NOERROR, stream->Close());
    EXPECT_EQ(como::io::E_IO_EXCEPTION, stream->Write((Integer)'b'));

    AutoPtr<IByteArrayOutputStream> sink2;
    ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IByteArrayOutputStream,
            (IInterface**)&sink2));
    AutoPtr<IInterface> obj2;
    ASSERT_EQ(NOERROR, CBufferedOutputStream::New(
            IOutputStream::Probe(sink2.Get()), 4, IID_IBufferedOutputStream, (IInterface**)&obj2));
    AutoPtr<IOutputStream> stream2 = IOutputStream::Probe(obj2.Get());
    EXPECT_EQ(NOERROR, stream2->Write((Integer)'a'));
    EXPECT_EQ(NOERROR, stream2->Close());
    EXPECT_EQ(como::io::E_IO_EXCEPTION, stream2->Flush());
}

TEST(BufferedOutputStreamTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_WRITING_RUN;  i++) {
        String got = AskOfAWritingRun(JAVA_ANSWERED_OF_A_WRITING_RUN[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_WRITING_RUN[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_WRITING_RUN[i].spec;
    }
}


//---- flushing onto a device that refuses every byte ----------------------
//
// The bytes of a buffered stream sit in its own array until the flush. A device
// that answers ENOSPC to every write cannot be told about them any earlier, so
// the flush is where the refusal has to come out: answering success there loses
// the bytes and tells the caller nothing.

TEST(BufferedOutputStreamTest, AFlushThatTheDeviceRefusesIsNotAnsweredSuccess)
{
    AutoPtr<IOutputStream> file;
    ASSERT_TRUE(SUCCEEDED(CFileOutputStream::New(String("/dev/full"),
            IID_IOutputStream, (IInterface**)&file)));

    AutoPtr<IOutputStream> buffered;
    ASSERT_TRUE(SUCCEEDED(CBufferedOutputStream::New(file,
            IID_IOutputStream, (IInterface**)&buffered)));

    Array<Byte> bytes(4);
    for (Integer i = 0;  i < 4;  i++) {
        bytes[i] = (Byte)('a' + i);
    }
    EXPECT_TRUE(SUCCEEDED(buffered->Write(bytes)))
            << "four bytes fit in the buffer of a stream of the default size";

    ECode ec = buffered->Flush();
    EXPECT_TRUE(FAILED(ec)) << "the device refused the bytes, the flush said success";

    buffered->Close();
}
