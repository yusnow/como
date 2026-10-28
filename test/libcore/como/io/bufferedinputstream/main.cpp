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

#include "como.io.CBufferedInputStream.h"
#include "como.io.CByteArrayInputStream.h"
#include "como.io.IBufferedInputStream.h"
#include "como.io.ICloseable.h"
#include "como.io.IInputStream.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CBufferedInputStream;
using como::io::CByteArrayInputStream;
using como::io::E_IO_EXCEPTION;
using como::io::IBufferedInputStream;
using como::io::ICloseable;
using como::io::IID_IBufferedInputStream;
using como::io::IID_IInputStream;
using como::io::IInputStream;

static const Integer kSourceLength = 64;

static Array<Byte> MakeSource()
{
    Array<Byte> bytes(kSourceLength);
    if (bytes.IsNull()) {
        return bytes;
    }
    for (Integer i = 0;  i < kSourceLength;  i++) {
        // Spanning the whole 0..255 range keeps the negative Byte values in
        // play, which is where a missing zero extension would show up.
        bytes[i] = (Byte)(i * 7 % 256);
    }
    return bytes;
}

/**
 * Wraps a fresh ByteArrayInputStream holding kSourceLength bytes.
 */
static AutoPtr<IInputStream> MakeBuffered(Integer size, Boolean withSize = true)
{
    Array<Byte> source = MakeSource();
    if (source.IsNull()) {
        return nullptr;
    }

    AutoPtr<IInputStream> raw;
    if (FAILED(CByteArrayInputStream::New(source, IID_IInputStream, (IInterface**)&raw))) {
        return nullptr;
    }

    AutoPtr<IInputStream> in;
    ECode ec = withSize
            ? CBufferedInputStream::New(raw, size, IID_IInputStream, (IInterface**)&in)
            : CBufferedInputStream::New(raw, IID_IInputStream, (IInterface**)&in);
    if (FAILED(ec)) {
        return nullptr;
    }
    return in;
}

static Integer Expected(Integer index)
{
    return (index * 7) % 256;
}

TEST(BufferedInputStreamTest, ReadOneByteAtATime)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    for (Integer i = 0;  i < kSourceLength;  i++) {
        Integer value = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(BufferedInputStreamTest, DefaultBufferSize)
{
    AutoPtr<IInputStream> in = MakeBuffered(0, false);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(16);
    Integer total = 0;
    for (;;) {
        Integer n = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
        if (n <= 0) {
            break;
        }
        for (Integer i = 0;  i < n;  i++) {
            EXPECT_EQ(Expected(total + i), (Integer)(buffer[i] & 0xff));
        }
        total += n;
    }
    EXPECT_EQ(kSourceLength, total);
}

TEST(BufferedInputStreamTest, ReadIntoBuffer)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(5);
    Integer total = 0;
    for (;;) {
        Integer n = 0;
        ASSERT_TRUE(SUCCEEDED(in->Read(buffer, n)));
        if (n <= 0) {
            break;
        }
        ASSERT_LE(n, 5);
        for (Integer i = 0;  i < n;  i++) {
            EXPECT_EQ(Expected(total + i), (Integer)(buffer[i] & 0xff));
        }
        total += n;
    }
    EXPECT_EQ(kSourceLength, total);
}

TEST(BufferedInputStreamTest, ReadWithOffset)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(12);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 4, 6, n)));
    EXPECT_EQ(6, n);
    for (Integer i = 0;  i < 6;  i++) {
        EXPECT_EQ(Expected(i), (Integer)(buffer[4 + i] & 0xff)) << "byte at index " << i;
    }
}

TEST(BufferedInputStreamTest, LargeReadBypassesBuffer)
{
    // A request at least as large as the buffer, with no mark in effect, is
    // served straight from the underlying stream.
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(kSourceLength);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, kSourceLength, n)));
    EXPECT_EQ(kSourceLength, n);
    for (Integer i = 0;  i < n;  i++) {
        EXPECT_EQ(Expected(i), (Integer)(buffer[i] & 0xff)) << "byte at index " << i;
    }

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(BufferedInputStreamTest, ReadZeroLength)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(4);
    Integer n = -1;
    ASSERT_TRUE(SUCCEEDED(in->Read(buffer, 0, 0, n)));
    EXPECT_EQ(0, n);
}

TEST(BufferedInputStreamTest, MarkAndResetInsideBuffer)
{
    AutoPtr<IInputStream> in = MakeBuffered(16);
    ASSERT_TRUE(in != nullptr);

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(in->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    Integer value = 0;
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    }
    EXPECT_EQ(Expected(2), value);

    ASSERT_TRUE(SUCCEEDED(in->Mark(100)));

    for (Integer i = 3;  i < 6;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(3), value);
}

TEST(BufferedInputStreamTest, MarkSurvivesBufferGrowth)
{
    // The mark sits at the front of a full buffer, so fill() has to enlarge
    // the buffer rather than slide it.
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    ASSERT_TRUE(SUCCEEDED(in->Mark(1000)));

    Integer value = 0;
    for (Integer i = 0;  i < 40;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);
}

TEST(BufferedInputStreamTest, MarkSurvivesBufferSlide)
{
    // The mark sits past the front of a full buffer, so fill() has to slide
    // the bytes it still needs down to offset zero.
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Integer value = 0;
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    }
    ASSERT_TRUE(SUCCEEDED(in->Mark(1000)));

    for (Integer i = 3;  i < 20;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(in->Reset()));
    for (Integer i = 3;  i < 10;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }
}

TEST(BufferedInputStreamTest, MarkDroppedPastReadLimit)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    ASSERT_TRUE(SUCCEEDED(in->Mark(2)));

    Integer value = 0;
    // Reading more than the read ahead limit invalidates the mark, which
    // makes reset() fail rather than silently rewind to the wrong place.
    for (Integer i = 0;  i < 12;  i++) {
        ASSERT_TRUE(SUCCEEDED(in->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());
}

TEST(BufferedInputStreamTest, ResetWithoutMarkFails)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));

    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());
}

TEST(BufferedInputStreamTest, SkipInsideBuffer)
{
    AutoPtr<IInputStream> in = MakeBuffered(16);
    ASSERT_TRUE(in != nullptr);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    // The buffer already holds the following bytes, so the skip stays local.
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(2, skipped)));
    EXPECT_EQ(2, skipped);

    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(3), value);
}

TEST(BufferedInputStreamTest, SkipDelegatesToUnderlyingStream)
{
    AutoPtr<IInputStream> in = MakeBuffered(16);
    ASSERT_TRUE(in != nullptr);

    // Nothing buffered yet and no mark in effect, so the skip is forwarded.
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(5, skipped)));
    EXPECT_EQ(5, skipped);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(5), value);

    Long zero = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(0, zero)));
    EXPECT_EQ(0, zero);

    Long negative = -1;
    ASSERT_TRUE(SUCCEEDED(in->Skip(-3, negative)));
    EXPECT_EQ(0, negative);
}

TEST(BufferedInputStreamTest, AvailableCountsBufferAndStream)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kSourceLength, available);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));

    // One byte consumed, the rest is still reachable.
    ASSERT_TRUE(SUCCEEDED(in->Available(available)));
    EXPECT_EQ(kSourceLength - 1, available);
}

TEST(BufferedInputStreamTest, CloseReleasesStream)
{
    AutoPtr<IInputStream> in = MakeBuffered(8);
    ASSERT_TRUE(in != nullptr);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(in->Read(value)));
    EXPECT_EQ(Expected(0), value);

    ICloseable* closeable = ICloseable::Probe(in);
    ASSERT_TRUE(closeable != nullptr);
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));

    EXPECT_EQ(E_IO_EXCEPTION, in->Read(value));

    Long skipped = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Skip(1, skipped));

    Integer available = 0;
    EXPECT_EQ(E_IO_EXCEPTION, in->Available(available));

    EXPECT_EQ(E_IO_EXCEPTION, in->Reset());

    // Closing twice is harmless.
    ASSERT_TRUE(SUCCEEDED(closeable->Close()));
}

TEST(BufferedInputStreamTest, ConstructorRejectsBadArguments)
{
    Array<Byte> source = MakeSource();
    ASSERT_FALSE(source.IsNull());
    AutoPtr<IInputStream> raw;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            source, IID_IInputStream, (IInterface**)&raw)));

    AutoPtr<IInputStream> in;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CBufferedInputStream::New(
            nullptr, IID_IInputStream, (IInterface**)&in));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedInputStream::New(
            raw, 0, IID_IInputStream, (IInterface**)&in));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CBufferedInputStream::New(
            raw, -4, IID_IInputStream, (IInterface**)&in));
}

TEST(BufferedInputStreamTest, InterfaceExposesStreamMethods)
{
    // IBufferedInputStream declares the byte oriented methods a second time,
    // so a caller holding that interface must not have to probe for
    // IInputStream; this walks the whole surface through the interface.
    Array<Byte> source = MakeSource();
    ASSERT_FALSE(source.IsNull());

    AutoPtr<IInputStream> raw;
    ASSERT_TRUE(SUCCEEDED(CByteArrayInputStream::New(
            source, IID_IInputStream, (IInterface**)&raw)));

    AutoPtr<IInputStream> in;
    ASSERT_TRUE(SUCCEEDED(CBufferedInputStream::New(
            raw, 8, IID_IInputStream, (IInterface**)&in)));

    IBufferedInputStream* buffered = IBufferedInputStream::Probe(in);
    ASSERT_TRUE(buffered != nullptr);

    Boolean supported = false;
    ASSERT_TRUE(SUCCEEDED(buffered->IsMarkSupported(supported)));
    EXPECT_TRUE(supported);

    ASSERT_TRUE(SUCCEEDED(buffered->Mark(100)));

    Integer value = 0;
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(SUCCEEDED(buffered->Read(value)));
        EXPECT_EQ(Expected(i), value) << "byte at index " << i;
    }

    ASSERT_TRUE(SUCCEEDED(buffered->Reset()));
    ASSERT_TRUE(SUCCEEDED(buffered->Read(value)));
    EXPECT_EQ(Expected(0), value);

    // Read(buffer, number) is the overload the class inherits instead of
    // overriding, so it is the one that depends on the new declaration.
    Array<Byte> buffer(6);
    Integer n = 0;
    ASSERT_TRUE(SUCCEEDED(buffered->Read(buffer, n)));
    EXPECT_EQ(6, n);
    for (Integer i = 0;  i < 6;  i++) {
        EXPECT_EQ(Expected(1 + i), (Integer)(buffer[i] & 0xff)) << "byte at index " << i;
    }

    // A mark is still in effect, so Skip only consumes the single byte the
    // buffer still holds, exactly as java.io.BufferedInputStream does.
    Long skipped = -1;
    ASSERT_TRUE(SUCCEEDED(buffered->Skip(3, skipped)));
    EXPECT_EQ(1, skipped);

    // One byte before the reset, six after it and one skipped.
    Integer available = 0;
    ASSERT_TRUE(SUCCEEDED(buffered->Available(available)));
    EXPECT_EQ(kSourceLength - 8, available);

    ASSERT_TRUE(SUCCEEDED(buffered->Close()));
    EXPECT_EQ(E_IO_EXCEPTION, buffered->Read(value));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers to a run of asks over one BufferedInputStream: the room
// the buffer has, the bytes of the stream underneath, then the reading,
// marking, resetting, skipping and closing in the order the row says. What
// these rows are for is the point where a mark stops being usable: java keeps
// it only as long as the bytes it stands on are still in the buffer, and how
// long that is depends on how much has been read past it.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfABufferedRun {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep98(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** The bytes a row names, written as hexadecimal figures split by commas. */
static Array<Byte> BytesOfTheRow98(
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

/** 1 or 0, the way java's booleans are written in the table. */
static String FlagOf98(
    /* [in] */ Boolean said)
{
    return said ? String("1") : String("0");
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal98(
    /* [in] */ ECode ec)
{
    if (ec == como::io::E_IO_EXCEPTION) {
        return String("!IOException");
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

/** One step of the run, answering the stream the run has reached. */
static AutoPtr<IInputStream> StepOfABufferedRun(
    /* [in] */ AutoPtr<IInputStream> cur,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (op.IndexOf("|") >= 0) {
        Integer bar = op.IndexOf("|");
        Integer room = NumberInTheStep98(op.Substring(0, bar));
        String body = step.Substring(bar + 1, step.GetLength());
        Array<Byte> under = BytesOfTheRow98(body);

        AutoPtr<IInputStream> raw;
        if (FAILED(CByteArrayInputStream::New(under, IID_IInputStream,
                (IInterface**)&raw))) {
            answer = String("!NoSuchElementException");
            return nullptr;
        }

        AutoPtr<IInterface> obj;
        ECode ec = CBufferedInputStream::New(raw, room,
                IID_IBufferedInputStream, (IInterface**)&obj);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal98(ec);
            return nullptr;
        }
        answer = String("-");
        return IInputStream::Probe(obj.Get());
    }

    if (cur == nullptr) {
        answer = String("!NullPointerException");
        return nullptr;
    }

    ECode ec = NOERROR;
    Integer number = 0;
    Long skipped = 0;
    Boolean said = false;

    if (op.Equals("r")) {
        ec = cur->Read(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal98(ec);
        return cur;
    }
    else if (op.Equals("rb")) {
        Array<Byte> buffer(NumberInTheStep98(rest));
        ec = cur->Read(buffer, number);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal98(ec);
            return cur;
        }
        String saidBytes = String("");
        for (Integer i = 0;  (i < number) && (i < buffer.GetLength());  i++) {
            saidBytes += String::Format("%02x", (unsigned int)(buffer[i] & 0xff));
        }
        answer = String::Format("%d:", number) + saidBytes;
        return cur;
    }
    else if (op.Equals("sk")) {
        ec = cur->Skip(NumberInTheStep98(rest), skipped);
        answer = SUCCEEDED(ec) ? String::Format("%lld", skipped)
                : NameOfTheRefusal98(ec);
        return cur;
    }
    else if (op.Equals("av")) {
        ec = cur->Available(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal98(ec);
        return cur;
    }
    else if (op.Equals("ms")) {
        ec = cur->IsMarkSupported(said);
        answer = SUCCEEDED(ec) ? FlagOf98(said) : NameOfTheRefusal98(ec);
        return cur;
    }
    else if (op.Equals("mk")) {
        ec = cur->Mark(NumberInTheStep98(rest));
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal98(ec);
        return cur;
    }
    else if (op.Equals("rs")) {
        ec = cur->Reset();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal98(ec);
        return cur;
    }
    else if (op.Equals("cl")) {
        ec = cur->Close();
        answer = SUCCEEDED(ec) ? String("-") : NameOfTheRefusal98(ec);
        return cur;
    }

    answer = String("!RuntimeException");
    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfABufferedRun(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    Integer bar = all.IndexOf("|");
    Integer secondBar = (bar < 0) ? -1 : all.IndexOf("|", bar + 1);
    String rest = all;
    AutoPtr<IInputStream> cur;
    if (secondBar > 0) {
        String headAnswer;
        cur = StepOfABufferedRun(cur, all.Substring(0, secondBar), headAnswer);
        out += headAnswer;
        rest = all.Substring(secondBar + 1, all.GetLength());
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
        cur = StepOfABufferedRun(cur, step, answer);

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }
    return out;
}

static const AnsweredOfABufferedRun JAVA_ANSWERED_OF_A_BUFFERED_RUN[] = {
    { "4|61,62,63,64,65,66|r;r;r;r;r;r;r", "-|97|98|99|100|101|102|-1" },
    { "2|61,62,63,64|rb:6;rb:6", "-|4:61626364|-1:" },
    { "2|61,62,63,64|rb:3;rb:3;rb:3", "-|3:616263|1:64|-1:" },
    { "2|61,62,63,64|mk:2;r;r;rs;r;r", "-|-|97|98|-|97|98" },
    { "2|61,62,63,64,65,66|mk:1;r;r;rs", "-|-|97|98|-" },
    { "2|61,62,63,64,65,66|mk:9;r;r;r;r;rs;r", "-|-|97|98|99|100|-|97" },
    { "8|61,62,63,64|mk:9;r;r;r;r;rs;r", "-|-|97|98|99|100|-|97" },
    { "2|61,62,63,64|rs;r", "-|!IOException|97" },
    { "2|61,62,63,64|ms", "-|1" },
    { "2|61,62,63,64|sk:1;r;sk:5;r", "-|1|98|1|100" },
    { "2|61,62,63,64|sk:0;sk:-1;r", "-|0|0|97" },
    { "2|61,62,63,64|av;r;av;r;av;r;av;r;av", "-|4|97|3|98|2|99|1|100|0" },
    { "2|61,62,63,64|cl;r", "-|-|!IOException" },
    { "2|61,62,63,64|cl;cl", "-|-|-" },
    { "0|61,62,63|r;av", "!IllegalArgumentException|!NullPointerException|!NullPointerException" },
    { "1|61,62,63,64,65|r;r;r;r;r;r", "-|97|98|99|100|101|-1" },
    { "3|61,62,63,64,65,66,67|rb:0;rb:4;rb:4", "-|0:|4:61626364|3:656667" },
    { "2|61,62,63,64|mk:0;rs;r;rs", "-|-|-|97|-" },
    { "4|61,62,63,64,65,66|mk:2;sk:1;rs;r;r;r", "-|-|1|-|97|98|99" },
    { "2|61,62,63,64|mk:2;cl;rs", "-|-|-|!IOException" },
    { "3|61,62,63,64,65|mk:2;rb:4;rs", "-|-|4:61626364|!IOException" },
    { "2|61,62,63,64|mk:2;rb:2;rs;rb:2", "-|-|2:6162|-|2:6162" },
    { "1|61|r;r;rs", "-|97|-1|!IOException" },
    { "2||r;av;sk:3", "-|-1|0|0" },
    { "2|61,62,63|r;mk:2;r;rs;r;r", "-|97|-|98|-|98|99" },
    { "4|61,62,63,64,65,66,67,68|sk:3;mk:4;r;rs;r", "-|3|-|100|-|100" },
    { "2|61,62,63,64|av;sk:2;av;sk:2;av", "-|4|2|2|2|0" },
    { "3|61,62,63,64,65,66|r;r;r;mk:3;r;r;r;rs;r", "-|97|98|99|-|100|101|102|-|100" },
    { "2|61,62,63,64,65,66|mk:1;r;r;r;rs;r", "-|-|97|98|99|!IOException|100" },
    { "4|61,62,63,64,65,66,67,68,69|rb:2;mk:2;rb:2;rs;rb:4", "-|2:6162|-|2:6364|-|4:63646566" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_BUFFERED_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_BUFFERED_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_BUFFERED_RUN[0])))

TEST(BufferedInputStreamTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_BUFFERED_RUN;  i++) {
        String got = AskOfABufferedRun(JAVA_ANSWERED_OF_A_BUFFERED_RUN[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_BUFFERED_RUN[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_BUFFERED_RUN[i].spec;
    }
}

