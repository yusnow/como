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

#include "como.io.CByteArrayOutputStream.h"
#include <vector>
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IFlushable.h"
#include "como.io.IOutputStream.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CByteArrayOutputStream;
using como::io::IByteArrayOutputStream;
using como::io::ICloseable;
using como::io::IFlushable;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IOutputStream;
using como::io::IOutputStream;

/*
 * 0x80 and 0xFF are negative when held in a signed Byte, so they are the
 * bytes that catch a missing zero extension on the way out.
 */
static const Integer kRaw[] = { 0x00, 0x41, 0x7F, 0x80, 0xFE, 0xFF };
static const Integer kRawLength = (Integer)(sizeof(kRaw) / sizeof(kRaw[0]));

static AutoPtr<IByteArrayOutputStream> MakeStream(
    Integer initialSize, Boolean withSize = true)
{
    AutoPtr<IByteArrayOutputStream> stream;
    ECode ec = withSize
            ? CByteArrayOutputStream::New(
                    initialSize, IID_IByteArrayOutputStream, (IInterface**)&stream)
            : CByteArrayOutputStream::New(
                    IID_IByteArrayOutputStream, (IInterface**)&stream);
    if (FAILED(ec)) {
        return nullptr;
    }
    return stream;
}

static AutoPtr<IByteArrayOutputStream> MakeStream()
{
    return MakeStream(0, false);
}

static Integer SizeOf(IByteArrayOutputStream* stream)
{
    Integer size = -1;
    EXPECT_TRUE(SUCCEEDED(stream->GetSize(size)));
    return size;
}

static void ExpectBytes(
    IByteArrayOutputStream* stream, const Integer* expected, Integer length)
{
    ASSERT_EQ(length, SizeOf(stream));

    Array<Byte> actual;
    Array<Byte>* actualHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(stream->ToByteArray(&actualHeld)));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(length, (Integer)actual.GetLength());
    for (Integer i = 0;  i < length;  i++) {
        EXPECT_EQ(expected[i], (Integer)(actual[i] & 0xff)) << "byte at index " << i;
    }
}

TEST(ByteArrayOutputStreamTest, StartsEmpty)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    EXPECT_EQ(0, SizeOf(stream));

    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(stream->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    EXPECT_EQ(0, (Integer)bytes.GetLength());

    // An empty String is the one that holds no byte at all, which is what
    // COMO answers for a stream nothing was written to yet.
    String text;
    ASSERT_TRUE(SUCCEEDED(stream->ToString(text)));
    EXPECT_EQ(0, text.GetByteLength());
}

TEST(ByteArrayOutputStreamTest, WriteOneByteAtATime)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    for (Integer i = 0;  i < kRawLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(kRaw[i])));
        EXPECT_EQ(i + 1, SizeOf(stream));
    }

    ExpectBytes(stream, kRaw, kRawLength);
}

TEST(ByteArrayOutputStreamTest, WriteAnArray)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> bytes(kRawLength);
    ASSERT_FALSE(bytes.IsNull());
    for (Integer i = 0;  i < kRawLength;  i++) {
        bytes[i] = (Byte)kRaw[i];
    }

    ASSERT_TRUE(SUCCEEDED(out->Write(bytes)));
    ExpectBytes(stream, kRaw, kRawLength);
}

TEST(ByteArrayOutputStreamTest, WriteAWindowOfAnArray)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> bytes(10);
    ASSERT_FALSE(bytes.IsNull());
    for (Integer i = 0;  i < 10;  i++) {
        bytes[i] = (Byte)i;
    }

    ASSERT_TRUE(SUCCEEDED(out->Write(bytes, 3, 4)));
    const Integer expected[] = { 3, 4, 5, 6 };
    ExpectBytes(stream, expected, 4);
}

TEST(ByteArrayOutputStreamTest, WriteRejectsAWindowOutsideTheArray)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    Array<Byte> bytes(4);
    ASSERT_FALSE(bytes.IsNull());

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(bytes, -1, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(bytes, 5, 0));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(bytes, 0, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, out->Write(bytes, 2, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            out->Write(bytes, 1, 0x7fffffff));
    EXPECT_EQ(0, SizeOf(stream));
}

TEST(ByteArrayOutputStreamTest, TheCollectedBytesGrowPastTheInitialSize)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream(4);
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    const Integer length = 200;
    for (Integer i = 0;  i < length;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(i % 251)));
    }

    ASSERT_EQ(length, SizeOf(stream));
    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(stream->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    ASSERT_EQ(length, (Integer)bytes.GetLength());
    for (Integer i = 0;  i < length;  i++) {
        ASSERT_EQ(i % 251, (Integer)(bytes[i] & 0xff)) << "byte at index " << i;
    }
}

TEST(ByteArrayOutputStreamTest, AnInitialSizeOfZeroStillCollectsBytes)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream(0);
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    ASSERT_TRUE(SUCCEEDED(out->Write(0x41)));
    EXPECT_EQ(1, SizeOf(stream));
}

TEST(ByteArrayOutputStreamTest, ANegativeInitialSizeIsRefused)
{
    AutoPtr<IByteArrayOutputStream> stream;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CByteArrayOutputStream::New(
                    -1, IID_IByteArrayOutputStream, (IInterface**)&stream));
    EXPECT_TRUE(stream == nullptr);
}

TEST(ByteArrayOutputStreamTest, ToStringDecodesTheCollectedBytes)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    const char* text = "como ByteArrayOutputStream";
    for (Integer i = 0;  text[i] != '\0';  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write((Integer)(text[i] & 0xff))));
    }

    String desc;
    ASSERT_TRUE(SUCCEEDED(stream->ToString(desc)));
    EXPECT_STREQ(text, desc.string());

    // The overload that names a charset is not implemented yet. It goes
    // through StringUtils::ToString, which is a stub that answers
    // E_UNSUPPORTED_OPERATION_EXCEPTION for every charset. Routing it to
    // Charset::Decode does not help either: Decode answers NOERROR and leaves
    // the CharBuffer empty whenever ThreadLocalCoders has no decoder for the
    // charset, and that is the case today, so the caller would dereference an
    // empty CharBuffer and crash. Left as a comment, so that the day a decoder
    // exists the test does not stand in the way.
}

TEST(ByteArrayOutputStreamTest, ResetStartsTheCollectionOver)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);

    for (Integer i = 0;  i < kRawLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(kRaw[i])));
    }
    ASSERT_EQ(kRawLength, SizeOf(stream));

    ASSERT_TRUE(SUCCEEDED(stream->Reset()));
    EXPECT_EQ(0, SizeOf(stream));

    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(stream->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    EXPECT_EQ(0, (Integer)bytes.GetLength());

    // The array is kept for reuse, so collecting starts from zero again.
    ASSERT_TRUE(SUCCEEDED(out->Write(0x41)));
    const Integer expected[] = { 0x41 };
    ExpectBytes(stream, expected, 1);
}

TEST(ByteArrayOutputStreamTest, WriteToHandsTheContentToAnotherStream)
{
    AutoPtr<IByteArrayOutputStream> source = MakeStream();
    ASSERT_TRUE(source != nullptr);
    AutoPtr<IOutputStream> out = IOutputStream::Probe(source);
    ASSERT_TRUE(out != nullptr);
    for (Integer i = 0;  i < kRawLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(out->Write(kRaw[i])));
    }

    AutoPtr<IByteArrayOutputStream> sink = MakeStream();
    ASSERT_TRUE(sink != nullptr);
    AutoPtr<IOutputStream> sinkOut = IOutputStream::Probe(sink);
    ASSERT_TRUE(sinkOut != nullptr);

    ASSERT_TRUE(SUCCEEDED(source->WriteTo(sinkOut)));
    ExpectBytes(sink, kRaw, kRawLength);
    // Writing the content out leaves it where it was.
    EXPECT_EQ(kRawLength, SizeOf(source));
}

TEST(ByteArrayOutputStreamTest, WriteToRefusesANullStream)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, stream->WriteTo(nullptr));
}

TEST(ByteArrayOutputStreamTest, CloseAndFlushChangeNothing)
{
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out = IOutputStream::Probe(stream);
    ASSERT_TRUE(out != nullptr);
    ASSERT_TRUE(SUCCEEDED(out->Write(0x41)));

    ICloseable* closeable = ICloseable::Probe(stream);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    IFlushable* flushable = IFlushable::Probe(stream);
    ASSERT_TRUE(flushable != nullptr);
    ASSERT_TRUE(SUCCEEDED(flushable->Flush()));

    // A ByteArrayOutputStream goes on collecting after close, as in Java.
    ASSERT_TRUE(SUCCEEDED(out->Write(0x42)));
    String desc;
    ASSERT_TRUE(SUCCEEDED(stream->ToString(desc)));
    EXPECT_STREQ("AB", desc.string());
}

TEST(ByteArrayOutputStreamTest, InterfaceExposesTheStreamMethods)
{
    // IByteArrayOutputStream declares the accessors of the buffer a second
    // time, so a caller holding that interface must not have to probe for
    // another one; this walks the whole surface through the interface.
    AutoPtr<IByteArrayOutputStream> stream = MakeStream();
    ASSERT_TRUE(stream != nullptr);

    AutoPtr<IOutputStream> out;
    ASSERT_TRUE(SUCCEEDED(CByteArrayOutputStream::New(
            IID_IOutputStream, (IInterface**)&out)));
    IByteArrayOutputStream* array = IByteArrayOutputStream::Probe(out);
    ASSERT_TRUE(array != nullptr);

    ASSERT_TRUE(SUCCEEDED(out->Write(0x63)));
    ASSERT_TRUE(SUCCEEDED(out->Write(0x6F)));
    ASSERT_TRUE(SUCCEEDED(out->Write(0x6D)));
    ASSERT_TRUE(SUCCEEDED(out->Write(0x6F)));

    EXPECT_EQ(4, SizeOf(array));

    String desc;
    ASSERT_TRUE(SUCCEEDED(array->ToString(desc)));
    EXPECT_STREQ("como", desc.string());

    ASSERT_TRUE(SUCCEEDED(array->Reset()));
    EXPECT_EQ(0, SizeOf(array));

    // WriteTo through the interface itself, into a second stream.
    ASSERT_TRUE(SUCCEEDED(out->Write(0x21)));
    ASSERT_TRUE(SUCCEEDED(array->WriteTo(out)));
    EXPECT_EQ(2, SizeOf(array));

    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(array->ToByteArray(&bytesHeld)));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    ASSERT_EQ(2, (Integer)bytes.GetLength());
    EXPECT_EQ(0x21, (Integer)(bytes[0] & 0xff));
    EXPECT_EQ(0x21, (Integer)(bytes[1] & 0xff));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers to a run of writes into one ByteArrayOutputStream: the
// room it starts with, then the writes, resets, snapshots and hand-overs in
// the order the row says.
//
// The interesting half is the snapshot: toByteArray hands back a copy, so what
// was taken must not change when the stream goes on being written to, and a
// reset must leave the stream empty without touching what was already taken.

//-------------------------------------------------------------------------
// What java answers to a run of writes into one ByteArrayOutputStream: the
// room it starts with, then the writes, resets, snapshots and hand-overs in
// the order the row says.
//
// The interesting half is the snapshot: toByteArray hands back a copy, so what
// was taken must not change when the stream goes on being written to, and a
// reset must leave the stream empty without touching what was already taken.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfACollectingRun {
    const char* spec;
    const char* answers;
};

/** The bytes of a row, as hexadecimal figures. */
static String HexOfTheRow106(
    /* [in] */ const Array<Byte>& all,
    /* [in] */ Integer count)
{
    String out = String("");
    for (Integer i = 0;  (i < count) && (i < all.GetLength());  i++) {
        out += String::Format("%02x", (unsigned int)(all[i] & 0xff));
    }
    return out;
}

/** A number read from the text of a step. */
static Integer NumberInTheStep106(
    /* [in] */ const String& text,
    /* [in] */ Integer radix)
{
    return (Integer)strtol(text.string(), nullptr, radix);
}

/** The bytes a step names, written as hexadecimal figures split by commas. */
static Array<Byte> BytesOfTheStep106(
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
static String NameOfTheRefusal106(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::io::E_IO_EXCEPTION) {
        return String("!IOException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** One step of the run, answering the stream the run has reached. */
static AutoPtr<IByteArrayOutputStream> StepOfACollectingRun(
    /* [in] */ AutoPtr<IByteArrayOutputStream> cur,
    /* [in, out] */ Array<Byte>& taken,
    /* [in, out] */ AutoPtr<IByteArrayOutputStream>& other,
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
    Integer number = 0;
    String said;

    if (op.Equals("b")) {
        ec = IOutputStream::Probe(cur.Get())->Write(
                NumberInTheStep106(rest, 16));
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal106(ec);
        return cur;
    }
    else if (op.Equals("w")) {
        Integer at = 0;
        Integer size = -1;
        Integer offset = 0;
        Integer commas = 0;
        for (Integer i = 0;  i < rest.GetLength();  i++) {
            if (rest[i] == ':') {
                commas++;
            }
        }
        String window = rest;
        if (commas == 2) {
            Integer first = rest.IndexOf(":");
            Integer second = rest.IndexOf(":", first + 1);
            window = rest.Substring(0, first);
            offset = NumberInTheStep106(rest.Substring(first + 1, second), 10);
            size = NumberInTheStep106(rest.Substring(second + 1, rest.GetLength()), 10);
        }
        Array<Byte> all = BytesOfTheStep106(window);
        if (size < 0) {
            ec = IOutputStream::Probe(cur.Get())->Write(all, 0, all.GetLength());
        }
        else {
            ec = IOutputStream::Probe(cur.Get())->Write(all, offset, size);
        }
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal106(ec);
        return cur;
    }
    else if (op.Equals("n")) {
        Array<Byte>* held = nullptr;
        ec = cur->ToByteArray(&held);
        if (FAILED(ec) || (held == nullptr)) {
            answer = NameOfTheRefusal106(ec);
            return cur;
        }
        cur->GetSize(number);
        answer = String::Format("%d:", number) + HexOfTheRow106(*held, held->GetLength());
        delete held;
        return cur;
    }
    else if (op.Equals("t")) {
        ec = cur->ToString(said);
        answer = SUCCEEDED(ec) ? said : NameOfTheRefusal106(ec);
        return cur;
    }
    else if (op.Equals("d")) {
        ec = cur->ToString(rest, said);
        answer = SUCCEEDED(ec) ? said : NameOfTheRefusal106(ec);
        return cur;
    }
    else if (op.Equals("r")) {
        ec = cur->Reset();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal106(ec);
        return cur;
    }
    else if (op.Equals("s")) {
        Array<Byte>* held = nullptr;
        ec = cur->ToByteArray(&held);
        if (FAILED(ec) || (held == nullptr)) {
            answer = NameOfTheRefusal106(ec);
            return cur;
        }
        taken = *held;
        delete held;
        answer = String("-");
        return cur;
    }
    else if (op.Equals("p")) {
        answer = HexOfTheRow106(taken, taken.GetLength());
        return cur;
    }
    else if (op.Equals("o")) {
        if (other == nullptr) {
            ec = CByteArrayOutputStream::New(IID_IByteArrayOutputStream,
                    (IInterface**)&other);
            if (FAILED(ec)) {
                answer = NameOfTheRefusal106(ec);
                return cur;
            }
        }
        ec = cur->WriteTo(IOutputStream::Probe(other.Get()));
        if (FAILED(ec)) {
            answer = NameOfTheRefusal106(ec);
            return cur;
        }
        Array<Byte>* held = nullptr;
        ec = other->ToByteArray(&held);
        if (FAILED(ec) || (held == nullptr)) {
            answer = NameOfTheRefusal106(ec);
            return cur;
        }
        other->GetSize(number);
        answer = String::Format("%d:", number) + HexOfTheRow106(*held, held->GetLength());
        delete held;
        return cur;
    }
    else if (op.Equals("c")) {
        ec = ICloseable::Probe(cur.Get())->Close();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal106(ec);
        return cur;
    }
    else if (op.Equals("f")) {
        ec = IFlushable::Probe(cur.Get())->Flush();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal106(ec);
        return cur;
    }

    answer = String("!RuntimeException");
    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfACollectingRun(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    Integer bar = all.IndexOf("|");
    Integer room = NumberInTheStep106(all.Substring(0, bar), 10);
    String rest = all.Substring(bar + 1, all.GetLength());

    AutoPtr<IByteArrayOutputStream> cur;
    ECode ec = CByteArrayOutputStream::New(room, IID_IByteArrayOutputStream,
            (IInterface**)&cur);
    // java refuses a room that is not positive when it is asked for one, and
    // then every step of the run is asked of nothing, so the run goes on
    out += SUCCEEDED(ec) ? String("-") : NameOfTheRefusal106(ec);

    Array<Byte> taken;
    AutoPtr<IByteArrayOutputStream> other;

    Boolean firstAnswer = false;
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
        cur = StepOfACollectingRun(cur, taken, other, step, answer);

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }
    return out;
}

static const AnsweredOfACollectingRun JAVA_ANSWERED_OF_A_COLLECTING_RUN[] = {
    { "32|n;t;b:61;n;t", "-|0:||-|1:61|a" },
    { "32|b:61;b:62;b:63;n;t", "-|-|-|-|3:616263|abc" },
    { "32|w:61,62,63;n;t", "-|-|3:616263|abc" },
    { "32|w:61,62,63,64:1:2;n;t", "-|-|2:6263|bc" },
    { "32|w:61,62,63:-1:1;n", "-|!IndexOutOfBoundsException|0:" },
    { "32|w:61,62,63:0:4;n", "-|!IndexOutOfBoundsException|0:" },
    { "1|b:61;b:62;b:63;b:64;n;t", "-|-|-|-|-|4:61626364|abcd" },
    { "0|b:61;n;t", "-|-|1:61|a" },
    { "32|b:61;b:62;r;n;t", "-|-|-|-|0:|" },
    { "32|b:61;r;b:62;n;t", "-|-|-|-|1:62|b" },
    { "32|b:61;s;b:62;p;n", "-|-|-|-|61|2:6162" },
    { "32|w:61,62,63;s;r;p;n", "-|-|-|-|616263|0:" },
    { "32|b:61;s;b:62;s;p", "-|-|-|-|-|6162" },
    { "32|w:68,65,6c,6c,6f;t", "-|-|hello" },
    { "32|w:68,65,6c,6c,6f;d:utf-8", "-|-|hello" },
    { "32|w:e4,b8,ad;t", "-|-|中" },
    { "32|w:e4,b8,ad;d:utf-8", "-|-|中" },
    { "32|w:e4,b8,ad;d:ascii", "-|-|���" },
    { "32|b:61;o;n", "-|-|1:61|1:61" },
    { "32|b:61;b:62;o;n", "-|-|-|2:6162|2:6162" },
    { "32|w:61,62,63;o;o;n", "-|-|3:616263|6:616263616263|3:616263" },
    { "32|b:61;c;n;c;f;b:62;n", "-|-|-|1:61|-|-|-|2:6162" },
    { "32|b:61;f;n", "-|-|-|1:61" },
    { "32|w:ff,80,00;n", "-|-|3:ff8000" },
    { "-1|b:61", "!IllegalArgumentException|!NullPointerException" },
    { "32|r;n;t", "-|-|0:|" },
    { "32|w:61,62;w:63,64;n;t", "-|-|-|4:61626364|abcd" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_COLLECTING_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_COLLECTING_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_COLLECTING_RUN[0])))

TEST(ByteArrayOutputStreamTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_COLLECTING_RUN;  i++) {
        String got = AskOfACollectingRun(JAVA_ANSWERED_OF_A_COLLECTING_RUN[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_COLLECTING_RUN[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_COLLECTING_RUN[i].spec;
    }
}

