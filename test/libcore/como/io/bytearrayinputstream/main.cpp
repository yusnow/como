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
#include "como.io.IByteArrayInputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IInputStream.h"
#include <comosp.h>
#include <vector>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::CByteArrayInputStream;
using como::io::IByteArrayInputStream;
using como::io::ICloseable;
using como::io::IID_IInputStream;
using como::io::IInputStream;

/*
 * 0x80 and 0xFF are negative when held in a signed Byte, so they are the
 * cases that catch a missing zero extension in read().
 */
static const Integer kRaw[] = { 0x00, 0x41, 0x7F, 0x80, 0xFE, 0xFF };
static const Integer kRawLength = (Integer)(sizeof(kRaw) / sizeof(kRaw[0]));

static Array<Byte> MakeBytes()
{
    Array<Byte> bytes(kRawLength);
    if (bytes.IsNull()) {
        return bytes;
    }
    for (Integer i = 0;  i < kRawLength;  i++) {
        bytes[i] = (Byte)kRaw[i];
    }
    return bytes;
}

static Array<Byte> MakeRange()
{
    Array<Byte> bytes(10);
    if (bytes.IsNull()) {
        return bytes;
    }
    for (Integer i = 0;  i < 10;  i++) {
        bytes[i] = (Byte)i;
    }
    return bytes;
}

TEST(ByteArrayInputStreamTest, ReadOneByteAtATime)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    for (Integer i = 0;  i < kRawLength;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(kRaw[i], value) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(ByteArrayInputStreamTest, ReadIntoBuffer)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Array<Byte> buffer(4);
    Array<Byte> collected(kRawLength + 8);
    Integer total = 0;
    for (;;) {
        Integer n = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
        if (n <= 0) {
            break;
        }
        for (Integer i = 0;  i < n;  i++) {
            collected[total++] = buffer[i];
        }
    }

    ASSERT_EQ(kRawLength, total);
    for (Integer i = 0;  i < total;  i++) {
        EXPECT_EQ(kRaw[i], (Integer)(collected[i] & 0xff)) << "byte at index " << i;
    }
}

TEST(ByteArrayInputStreamTest, ReadWithOffset)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Array<Byte> buffer(8);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 3, 3, n)));
    EXPECT_EQ(3, n);
    EXPECT_EQ(0x00, (Integer)(buffer[3] & 0xff));
    EXPECT_EQ(0x41, (Integer)(buffer[4] & 0xff));
    EXPECT_EQ(0x7F, (Integer)(buffer[5] & 0xff));

    // A size larger than what is left is clamped instead of failing.
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, 8, n)));
    EXPECT_EQ(3, n);
    EXPECT_EQ(0x80, (Integer)(buffer[0] & 0xff));
    EXPECT_EQ(0xFE, (Integer)(buffer[1] & 0xff));
    EXPECT_EQ(0xFF, (Integer)(buffer[2] & 0xff));

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, 8, n)));
    EXPECT_EQ(-1, n);
}

TEST(ByteArrayInputStreamTest, ReadOutOfBounds)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Array<Byte> buffer(4);
    Integer n = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, -1, 2, n));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 0, -1, n));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->Read(buffer, 2, 3, n));
}

TEST(ByteArrayInputStreamTest, ConstructorWithOffsetAndLength)
{
    Array<Byte> bytes = MakeRange();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, 3, 4, IID_IInputStream, (IInterface**)&in)));

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(4, available);

    Array<Byte> buffer(8);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    ASSERT_EQ(4, n);
    for (Integer i = 0;  i < 4;  i++) {
        EXPECT_EQ(3 + i, (Integer)(buffer[i] & 0xff)) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
    EXPECT_EQ(-1, n);
}

TEST(ByteArrayInputStreamTest, ConstructorLengthIsClamped)
{
    Array<Byte> bytes = MakeRange();
    ASSERT_FALSE(bytes.IsNull());

    // offset 8 plus length 100 goes past the end of a ten byte array.
    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, 8, 100, IID_IInputStream, (IInterface**)&in)));

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(2, available);
}

TEST(ByteArrayInputStreamTest, ConstructorLengthCannotOverflowTheEndPosition)
{
    Array<Byte> bytes = MakeRange();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, 8, 0x7fffffff, IID_IInputStream, (IInterface**)&in)));

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(2, available);
}

TEST(ByteArrayInputStreamTest, AvailableAndSkip)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kRawLength, available);

    Long skipped = 0;
    ASSERT_TRUE(SUCCEEDED(in->Skip(2, skipped)));
    EXPECT_EQ(2, skipped);

    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kRawLength - 2, available);

    // Skipping past the end only consumes what is left.
    ASSERT_TRUE(SUCCEEDED(in->Skip(1000, skipped)));
    EXPECT_EQ(kRawLength - 2, skipped);

    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(0, available);

    // A negative count skips nothing.
    ASSERT_TRUE(SUCCEEDED(in->Skip(-5, skipped)));
    EXPECT_EQ(0, skipped);
}

TEST(ByteArrayInputStreamTest, MarkAndReset)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(in->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(0x00, value);

    ASSERT_TRUE(SUCCEEDED(in->Mark(0)));
    for (Integer i = 1;  i < kRawLength;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(kRaw[i], value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(0x41, value);

    // A stream is marked at zero by default, so reset() with no mark()
    // rewinds all the way to the beginning.
    AutoPtr<IInputStream> fresh;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&fresh)));
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_TRUE(SUCCEEDED(fresh->Read(value)));
    }
    ASSERT_TRUE(SUCCEEDED(fresh->Reset()));
    ASSERT_TRUE(SUCCEEDED(fresh->Read(value)));
    EXPECT_EQ(0x00, value);
}

TEST(ByteArrayInputStreamTest, MarkResetWithConstructorOffset)
{
    Array<Byte> bytes = MakeRange();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, 3, 4, IID_IInputStream, (IInterface**)&in)));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(3, value);

    // reset() rewinds to the offset given to the constructor.
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(4, value);
    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(3, value);
}

TEST(ByteArrayInputStreamTest, CloseHasNoEffect)
{
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(0x00, value);

    ICloseable* closeable = ICloseable::Probe(in);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    // Reading after close still works, as in Java.
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(0x41, value);
}

TEST(ByteArrayInputStreamTest, EmptyStream)
{
    Array<Byte> bytes(0);
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(0, available);
}

TEST(ByteArrayInputStreamTest, InterfaceExposesStreamMethods)
{
    // IByteArrayInputStream declares the byte oriented methods a second time,
    // so a caller holding that interface must not have to probe for
    // IInputStream; this walks the whole surface through the interface.
    Array<Byte> bytes = MakeBytes();
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&in)));

    IByteArrayInputStream* array = IByteArrayInputStream::Probe(in);
    ASSERT_TRUE(array != nullptr);

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(array->Available(available)));
    EXPECT_EQ(kRawLength, available);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(array->Read(value)));
    EXPECT_EQ(0x00, value);

    // Read(buffer, number) is the overload the class inherits instead of
    // overriding, so it is the one that depends on the new declaration.
    Array<Byte> buffer(3);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(array->Read(buffer, n)));
    ASSERT_EQ(3, n);
    EXPECT_EQ(0x41, (Integer)(buffer[0] & 0xff));
    EXPECT_EQ(0x7F, (Integer)(buffer[1] & 0xff));
    EXPECT_EQ(0x80, (Integer)(buffer[2] & 0xff));

    ASSERT_TRUE(SUCCEEDED(array->Mark(0)));
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(array->Skip(1, skipped)));
    EXPECT_EQ(1, skipped);

    ASSERT_TRUE(SUCCEEDED(array->Reset()));
    ASSERT_TRUE(SUCCEEDED(array->Read(value)));
    EXPECT_EQ(0xFE, value);

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(array->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    ASSERT_TRUE(SUCCEEDED(array->Close()));
    // Closing a ByteArrayInputStream has no effect, as in Java.
    ASSERT_TRUE(SUCCEEDED(array->Read(value)));
    EXPECT_EQ(0xFF, value);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers to a run of asks over one ByteArrayInputStream: the bytes
// it is made on, the window inside them, and then the reading, marking,
// resetting, skipping and closing in the order the row says.
//
// Two things here are easy to get wrong: a mark on this stream never stops
// being usable (the bytes are all there already), and a window that reaches
// past the bytes is not refused but cut short.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfAReadingRun108 {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep108(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** The bytes a row names, written as hexadecimal figures split by commas. */
static Array<Byte> BytesOfTheRow108(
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
static String NameOfTheRefusal108(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!ArrayIndexOutOfBoundsException");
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
static AutoPtr<IInputStream> StepOfAReadingRun108(
    /* [in] */ AutoPtr<IInputStream> cur,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer,
    /* [out] */ AutoPtr<IInputStream>& reached)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (op.IndexOf("|") >= 0) {
        return cur;
    }

    if (cur == nullptr) {
        answer = String("!NullPointerException");
        reached = nullptr;
        return nullptr;
    }

    ECode ec = NOERROR;
    Integer number = 0;
    Long skipped = 0;

    if (op.Equals("r")) {
        ec = cur->Read(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal108(ec);
    }
    else if (op.Equals("rb")) {
        Array<Byte> buffer(NumberInTheStep108(rest));
        ec = cur->Read(buffer, number);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal108(ec);
        }
        else {
            String said = String("");
            for (Integer i = 0;  (i < number) && (i < buffer.GetLength());  i++) {
                said += String::Format("%02x", (unsigned int)(buffer[i] & 0xff));
            }
            answer = String::Format("%d:", number) + said;
        }
    }
    else if (op.Equals("sk")) {
        ec = cur->Skip(NumberInTheStep108(rest), skipped);
        answer = SUCCEEDED(ec) ? String::Format("%lld", skipped)
                : NameOfTheRefusal108(ec);
    }
    else if (op.Equals("av")) {
        ec = cur->Available(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal108(ec);
    }
    else if (op.Equals("mk")) {
        ec = cur->Mark(NumberInTheStep108(rest));
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal108(ec);
    }
    else if (op.Equals("rs")) {
        ec = cur->Reset();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal108(ec);
    }
    else if (op.Equals("c")) {
        ec = cur->Close();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal108(ec);
    }
    else {
        answer = String("!RuntimeException");
    }

    reached = cur;
    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAReadingRun108(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    Integer firstBar = all.IndexOf("|");
    Integer secondBar = all.IndexOf("|", firstBar + 1);
    String body = all.Substring(0, firstBar);
    String window = all.Substring(firstBar + 1, secondBar);
    String rest = all.Substring(secondBar + 1, all.GetLength());

    Integer dash = window.IndexOf(":");
    Integer offset = NumberInTheStep108(window.Substring(0, dash));
    Integer length = NumberInTheStep108(
            window.Substring(dash + 1, window.GetLength()));

    Array<Byte> under = BytesOfTheRow108(body);
    if (length < 0) {
        length = (Integer)under.GetLength() - offset;
    }

    AutoPtr<IInputStream> cur;
    ECode ec = CByteArrayInputStream::New(under, offset, length,
            IID_IInputStream, (IInterface**)&cur);
    if (FAILED(ec)) {
        out += NameOfTheRefusal108(ec);
        cur = nullptr;
    }
    else {
        out += String("-");
    }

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
        AutoPtr<IInputStream> reached = cur;
        cur = StepOfAReadingRun108(cur, step, answer, reached);
        cur = reached;

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }
    return out;
}

static const AnsweredOfAReadingRun108 JAVA_ANSWERED_OF_A_READING_RUN108[] = {
    { "61,62,63,64|0:-1|r;r;r;r;r", "-|97|98|99|100|-1" },
    { "61,62,63,64|0:-1|rb:2;rb:2;rb:2", "-|2:6162|2:6364|-1:" },
    { "61,62,63,64|1:2|r;r;r;av", "-|98|99|-1|0" },
    { "61,62,63,64|1:0|r;av", "-|-1|0" },
    { "61,62,63,64|4:0|r;av", "-|-1|0" },
    { "61,62,63,64|0:-1|av;r;av;r;av", "-|4|97|3|98|2" },
    { "61,62,63,64|0:-1|mk:0;r;r;rs;r", "-|-|97|98|-|97" },
    { "61,62,63,64|0:-1|mk:0;rs;rs;r", "-|-|-|-|97" },
    { "61,62,63,64|0:-1|rs;r", "-|-|97" },
    { "61,62,63,64|0:-1|r;rs;r", "-|97|-|97" },
    { "61,62,63,64|0:-1|sk:2;r;sk:5;r", "-|2|99|1|-1" },
    { "61,62,63,64|0:-1|sk:0;sk:-1;r", "-|0|0|97" },
    { "61,62,63,64|0:-1|sk:9;av;r", "-|4|0|-1" },
    { "61,62,63,64|0:-1|c;r;av", "-|-|97|3" },
    { "61,62,63,64|0:-1|c;c;rs", "-|-|-|-" },
    { "61,62,63,64|0:-1|mk:2;r;r;r;rs;r;r", "-|-|97|98|99|-|97|98" },
    { "61,62,63,64|0:-1|mk:2;rb:3;rs;rb:3", "-|-|3:616263|-|3:616263" },
    { "61,62,63,64|0:-1|rb:0;rb:3;rb:3", "-|0:|3:616263|1:64" },
    { "61,62,63,64|0:-1|r;mk:1;sk:1;rs;r;r", "-|97|-|1|-|98|99" },
    { "|0:-1|r;av;sk:3", "-|-1|0|0" },
    { "61,62,63,64|0:9|r;av", "-|97|3" },
    { "61,62,63,64|0:-1|av;sk:1;av;sk:3;av", "-|4|1|3|3|0" },
    { "61,62,63,64|2:-1|r;r;r;av", "-|99|100|-1|0" },
    { "61,62,63,64|0:-1|mk:9;rs;r;r;r;r;r;rs", "-|-|-|97|98|99|100|-1|-" },
    { "61,62,63,64|0:-1|rb:4;rb:1;r", "-|4:61626364|-1:|-1" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_READING_RUN108 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_READING_RUN108) / \
               sizeof(JAVA_ANSWERED_OF_A_READING_RUN108[0])))

/**
 * A window that starts before the bytes: java does not look at it when the
 * stream is made -- it only records where to start and where to stop -- and
 * the first read then runs off the front of the bytes and throws an
 * ArrayIndexOutOfBoundsException. This side refuses the window at once with an
 * IllegalArgumentException. The row is therefore left out of the table above
 * and the choice is kept here; it is written up in the migration document.
 */
TEST(ByteArrayInputStreamTest, AWindowBeforeTheBytesIsRefusedAtOnceHere)
{
    Array<Byte> all(4);
    all[0] = (Byte)'a';
    all[1] = (Byte)'b';
    all[2] = (Byte)'c';
    all[3] = (Byte)'d';

    AutoPtr<IInputStream> made;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, CByteArrayInputStream::New(
            all, -1, 2, IID_IInputStream, (IInterface**)&made));

    AutoPtr<IInputStream> past(0);
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(
            all, 0, 9, IID_IInputStream, (IInterface**)&past));
    Integer number = 0;
    EXPECT_EQ(NOERROR, past->Read(number));
    EXPECT_EQ(97, number);
    EXPECT_EQ(NOERROR, past->Available(number));
    EXPECT_EQ(3, number);
}

TEST(ByteArrayInputStreamTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_READING_RUN108;  i++) {
        String got = AskOfAReadingRun108(
                JAVA_ANSWERED_OF_A_READING_RUN108[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_READING_RUN108[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_READING_RUN108[i].spec;
    }
}

