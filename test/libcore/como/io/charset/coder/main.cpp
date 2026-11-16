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

/**
 * What a charset decoder answers, taken from the Android suite:
 *
 *   harmony-tests/src/test/java/org/apache/harmony/tests/java/nio/charset/
 *   CharsetDecoderTest.java
 *
 * (Apache Harmony, Apache License 2.0.) The class there is abstract and every
 * one of its concrete subclasses (UTFCharsetDecoderTest and the ones built on
 * it) only supplies the charset and a sample of bytes; the questions
 * themselves are the same. This file asks them of "UTF-8", which is the
 * subclass the Android suite runs most often.
 *
 * What is asked is the container contract rather than the mapping of any one
 * charset: the defaults a decoder starts with, what it refuses when the
 * actions and the replacement are set, what a whole decode answers, what a
 * step of a decode answers (underflow, overflow, and the chars written so
 * far), and which calls are in an illegal state at each point of a run.
 */
#include "como/core/CoreUtils.h"
#include "como/io/ByteBufferFactory.h"
#include "como/io/CharBufferFactory.h"
#include "como/io/charset/CharsetFactory.h"
#include "como/io/charset/CodingErrorAction.h"
#include "como/io/charset/CoderResult.h"
#include "como/io/charset/CharsetDecoder.h"
#include "como/io/charset/CharsetEncoder.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.ICharBuffer.h"
#include "como.io.charset.ICoderResult.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include "como.io.charset.ICoderResult.h"
#include "como.io.charset.ICodingErrorAction.h"
#include "como.io.charset.ICharset.h"
#include "como/io/charset/Charset.h"
#include "como.io.charset.ICharsetDecoder.h"
#include "como.io.charset.ICharsetEncoder.h"
#include <comosp.h>
#include <como/core/StringFactory.h>
#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace como;
using como::core::CoreUtils;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::io::ByteBufferFactory;
using como::io::CharBufferFactory;
using como::io::charset::CharsetFactory;
using como::io::charset::CodingErrorAction;
using como::io::charset::CharsetDecoder;
using como::io::charset::CharsetEncoder;
using como::io::charset::CoderResult;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::E_IO_EXCEPTION;
using como::core::StringFactory;
using como::io::E_READ_ONLY_BUFFER_EXCEPTION;
using como::io::charset::IID_ICharsetDecoder;
using como::io::charset::IID_ICharsetEncoder;
using como::io::charset::ICharset;
using como::io::charset::IID_ICharset;
using como::io::charset::ICharsetDecoder;
using como::io::charset::ICharsetEncoder;
using como::io::charset::ICoderResult;
using como::io::charset::ICodingErrorAction;
using como::io::E_MALFORMED_INPUT_EXCEPTION;
using como::io::IByteBuffer;
using como::io::IBuffer;
using como::io::ICharBuffer;

namespace {

Integer NibbleOf(Char c)
{
    if (c >= U'0' && c <= U'9') {
        return c - U'0';
    }
    if (c >= U'a' && c <= U'f') {
        return c - U'a' + 10;
    }
    return c - U'A' + 10;
}

/** A byte buffer over the bytes written as lowercase hex. */
AutoPtr<IByteBuffer> BytesOfHex(const char* hex)
{
    Integer n = (Integer)strlen(hex) / 2;
    Array<Byte> bytes(n);
    for (Integer i = 0; i < n; i++) {
        bytes[i] = (Byte)((NibbleOf(hex[2 * i]) << 4) | NibbleOf(hex[2 * i + 1]));
    }
    AutoPtr<IByteBuffer> bb;
    ByteBufferFactory::Wrap(bytes, &bb);
    return bb;
}

AutoPtr<ICharBuffer> CharsOf(Integer capacity)
{
    ICharBuffer* buffer = nullptr;
    if (FAILED(CharBufferFactory::Allocate(capacity, &buffer))) {
        return nullptr;
    }
    return buffer;
}

/** The chars between the position and the limit. */
String CharsLeftIn(ICharBuffer* cb)
{
    String text;
    if (nullptr != cb) {
        cb->ToString(text);
    }
    return text;
}

ECode RewindOf(IBuffer* buffer)
{
    if (nullptr == buffer) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return buffer->Rewind();
}

ECode ClearOf(IBuffer* buffer)
{
    if (nullptr == buffer) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return buffer->Clear();
}

Integer RemainingOf(IBuffer* buffer)
{
    Integer remaining = -1;
    buffer->Remaining(remaining);
    return remaining;
}

Integer PositionOf(IBuffer* buffer)
{
    Integer position = -1;
    buffer->GetPosition(position);
    return position;
}

/** The chars that were written into a buffer, from its start to its position.
 *
 * A step of a decode does not flip the buffer the way the whole buffer decode
 * does, so what it wrote stands before the position and ToString (which reads
 * from the position to the limit) would answer nothing.
 */
String WrittenIn(ICharBuffer* cb)
{
    String text;
    if (nullptr != cb) {
        cb->ToString(0, PositionOf(IBuffer::Probe(cb)), text);
    }
    return text;
}


Integer LimitOf(IBuffer* buffer)
{
    Integer limit = -1;
    buffer->GetLimit(limit);
    return limit;
}

Integer CapacityOf(IBuffer* buffer)
{
    Integer capacity = -1;
    buffer->GetCapacity(capacity);
    return capacity;
}

AutoPtr<ICharsetDecoder> DecoderOf(const char* charsetName)
{
    AutoPtr<ICharset> cs;
    if (FAILED(CharsetFactory::ForName(charsetName, cs)) || nullptr == cs) {
        return nullptr;
    }
    AutoPtr<ICharsetDecoder> decoder;
    if (FAILED(cs->NewDecoder(decoder))) {
        return nullptr;
    }
    return decoder;
}

/** "abc" followed by U+4E2D, which is three bytes in UTF-8. */
String SampleText()
{
    return String("abc") + String::ValueOf((Char)0x4e2d) + String("de");
}

/** The bytes of the sample text: three ASCII chars, one three byte char, two. */
const char* SAMPLE_BYTES = "616263" "e4b8ad" "6465";

} // anonymous namespace

// testDefaultValues.
TEST(CharsetDecoderTest, TheDefaultsOfADecoder)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
    AutoPtr<ICharsetDecoder> decoder;
    ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));
    ASSERT_TRUE(decoder != nullptr);

    AutoPtr<ICharset> answered;
    ASSERT_EQ(NOERROR, decoder->GetCharset(answered));
    EXPECT_EQ(cs.Get(), answered.Get());

    // A decoder that does not detect its charset says so rather than
    // answering nothing.
    AutoPtr<ICharset> detected;
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION, decoder->GetDetectedCharset(detected));
    Boolean detected2 = true;
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION, decoder->IsCharsetDetected(detected2));
    Boolean autoDetecting = true;
    ASSERT_EQ(NOERROR, decoder->IsAutoDetecting(autoDetecting));
    EXPECT_FALSE(autoDetecting);

    AutoPtr<ICodingErrorAction> action;
    ASSERT_EQ(NOERROR, decoder->GetMalformedInputAction(action));
    EXPECT_EQ(CodingErrorAction::GetREPORT().Get(), action.Get());
    ASSERT_EQ(NOERROR, decoder->GetUnmappableCharacterAction(action));
    EXPECT_EQ(CodingErrorAction::GetREPORT().Get(), action.Get());

    String replacement;
    ASSERT_EQ(NOERROR, decoder->GetReplacement(replacement));
    EXPECT_STREQ("\xef\xbf\xbd", replacement.string());

    // The two numbers are the ones Android's CharsetDecoderICU hands its base
    // class: the average ICU reports for the converter (a third of a char per
    // byte for UTF-8, whose sequences are one to three bytes) and the constant
    // 2 for the most, which is MAX_CHARS_PER_BYTE there. The desktop JDK
    // answers 1 and 1 for its own UTF-8 decoder, which does not go through
    // ICU - so what is asserted here is Android's answer, not the JDK's.
    Float average = -1.0f, most = -1.0f;
    ASSERT_EQ(NOERROR, decoder->GetAverageCharsPerByte(average));
    ASSERT_EQ(NOERROR, decoder->GetMaxCharsPerByte(most));
    EXPECT_LT(0.0f, average);
    EXPECT_GE(1.0f, average);
    EXPECT_FLOAT_EQ(2.0f, most);
    EXPECT_LE(average, most);
}

// testOnMalformedInput, testOnUnmappableCharacter.
TEST(CharsetDecoderTest, WhatIsRefusedWhenTheActionsAreSet)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->OnMalformedInput(nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->OnUnmappableCharacter(nullptr));

    AutoPtr<ICodingErrorAction> action;
    ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetIGNORE()));
    ASSERT_EQ(NOERROR, decoder->GetMalformedInputAction(action));
    EXPECT_EQ(CodingErrorAction::GetIGNORE().Get(), action.Get());

    ASSERT_EQ(NOERROR, decoder->OnUnmappableCharacter(CodingErrorAction::GetREPLACE()));
    ASSERT_EQ(NOERROR, decoder->GetUnmappableCharacterAction(action));
    EXPECT_EQ(CodingErrorAction::GetREPLACE().Get(), action.Get());

    // The other one is left as it was.
    ASSERT_EQ(NOERROR, decoder->GetMalformedInputAction(action));
    EXPECT_EQ(CodingErrorAction::GetIGNORE().Get(), action.Get());
}

// testReplaceWith: a replacement is one char (no more than maxCharsPerByte)
// and it is not nothing.
TEST(CharsetDecoderTest, WhatIsRefusedWhenTheReplacementIsSet)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->ReplaceWith(String()));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->ReplaceWith(String("")));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->ReplaceWith(String("testReplaceWith")));

    ASSERT_EQ(NOERROR, decoder->ReplaceWith(String("a")));
    String replacement;
    ASSERT_EQ(NOERROR, decoder->GetReplacement(replacement));
    EXPECT_STREQ("a", replacement.string());
}

// CharBuffer decode(ByteBuffer): the whole buffer at once.
TEST(CharsetDecoderTest, DecodingAWholeBuffer)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);

    // Nothing is not an empty buffer.
    AutoPtr<ICharBuffer> out;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, decoder->Decode(nullptr, out));
    EXPECT_TRUE(out == nullptr);

    // An empty buffer answers an empty buffer, not nothing.
    AutoPtr<IByteBuffer> empty = BytesOfHex("");
    ASSERT_TRUE(empty != nullptr);
    ASSERT_EQ(NOERROR, decoder->Decode(empty, out));
    ASSERT_TRUE(out != nullptr);
    EXPECT_EQ(0, RemainingOf(IBuffer::Probe(out)));
    EXPECT_STREQ("", CharsLeftIn(out).string());

    // The whole sample, and the position and limit of what is answered: the
    // whole of it is left to read.
    AutoPtr<IByteBuffer> in = BytesOfHex(SAMPLE_BYTES);
    ASSERT_TRUE(in != nullptr);
    ASSERT_EQ(NOERROR, decoder->Decode(in, out));
    ASSERT_TRUE(out != nullptr);
    EXPECT_EQ(0, PositionOf(IBuffer::Probe(out)));
    EXPECT_EQ(SampleText().GetLength(), LimitOf(IBuffer::Probe(out)));
    EXPECT_EQ(SampleText().GetLength(), RemainingOf(IBuffer::Probe(out)));
    EXPECT_STREQ(SampleText().string(), CharsLeftIn(out).string());
    // The bytes were all read.
    EXPECT_EQ(0, RemainingOf(IBuffer::Probe(in)));

    // The same over a read only buffer.
    AutoPtr<IByteBuffer> plain = BytesOfHex(SAMPLE_BYTES);
    AutoPtr<IByteBuffer> readOnly;
    ASSERT_EQ(NOERROR, plain->AsReadOnlyBuffer(readOnly));
    ASSERT_TRUE(readOnly != nullptr);
    AutoPtr<ICharBuffer> out2;
    ASSERT_EQ(NOERROR, decoder->Decode(readOnly, out2));
    ASSERT_TRUE(out2 != nullptr);
    EXPECT_STREQ(SampleText().string(), CharsLeftIn(out2).string());
}

// testDecodeByteBufferException, the malformed half: the same bad byte is
// refused, skipped or replaced according to the action.
TEST(CharsetDecoderTest, MalformedInputIsRefusedSkippedOrReplaced)
{
    // "a" then a byte that begins nothing in UTF-8, then "b".
    const char* MALFORMED = "61" "c0" "62";

    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
        ASSERT_TRUE(decoder != nullptr);
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPORT()));
        AutoPtr<IByteBuffer> in = BytesOfHex(MALFORMED);
        AutoPtr<ICharBuffer> out;
        EXPECT_EQ(E_MALFORMED_INPUT_EXCEPTION, decoder->Decode(in, out));
    }
    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
        ASSERT_TRUE(decoder != nullptr);
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetIGNORE()));
        AutoPtr<IByteBuffer> in = BytesOfHex(MALFORMED);
        AutoPtr<ICharBuffer> out;
        ASSERT_EQ(NOERROR, decoder->Decode(in, out));
        ASSERT_TRUE(out != nullptr);
        EXPECT_STREQ("ab", CharsLeftIn(out).string());
    }
    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
        ASSERT_TRUE(decoder != nullptr);
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPLACE()));
        AutoPtr<IByteBuffer> in = BytesOfHex(MALFORMED);
        AutoPtr<ICharBuffer> out;
        ASSERT_EQ(NOERROR, decoder->Decode(in, out));
        ASSERT_TRUE(out != nullptr);
        String expected = String("a") + String::ValueOf((Char)0xfffd) + String("b");
        EXPECT_STREQ(expected.string(), CharsLeftIn(out).string());
    }
    {
        // The replacement is the one that was asked for.
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
        ASSERT_TRUE(decoder != nullptr);
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPLACE()));
        ASSERT_EQ(NOERROR, decoder->ReplaceWith(String("?")));
        AutoPtr<IByteBuffer> in = BytesOfHex(MALFORMED);
        AutoPtr<ICharBuffer> out;
        ASSERT_EQ(NOERROR, decoder->Decode(in, out));
        ASSERT_TRUE(out != nullptr);
        EXPECT_STREQ("a?b", CharsLeftIn(out).string());
    }
}

// CoderResult decode(ByteBuffer, CharBuffer, boolean): one step at a time,
// into a buffer the caller brings.
TEST(CharsetDecoderTest, SteppingThroughADecodeAnswersUnderflowAndOverflow)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);

    // Nothing is not an empty buffer, either way round.
    AutoPtr<ICharBuffer> out = CharsOf(100);
    ASSERT_TRUE(out != nullptr);
    AutoPtr<ICoderResult> result;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              decoder->Decode(nullptr, out, true, result));
    AutoPtr<IByteBuffer> in = BytesOfHex(SAMPLE_BYTES);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              decoder->Decode(in, nullptr, true, result));

    // One complete step: the whole sample read, underflow answered, and the
    // position of the output where the chars were written end.
    ASSERT_EQ(NOERROR, decoder->Reset());
    RewindOf(IBuffer::Probe(in));
    ASSERT_EQ(NOERROR, RewindOf(IBuffer::Probe(out)));
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, result));
    ASSERT_TRUE(result != nullptr);
    Boolean underflow = false;
    ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);
    EXPECT_EQ(100, LimitOf(IBuffer::Probe(out)));
    EXPECT_EQ(SampleText().GetLength(), PositionOf(IBuffer::Probe(out)));
    EXPECT_EQ(100 - SampleText().GetLength(), RemainingOf(IBuffer::Probe(out)));
    EXPECT_EQ(100, CapacityOf(IBuffer::Probe(out)));
    EXPECT_STREQ(SampleText().string(), WrittenIn(out).string());

    // A step that does not end the input answers underflow as well, and the
    // input is all read.
    ASSERT_EQ(NOERROR, decoder->Reset());
    RewindOf(IBuffer::Probe(in));
    ClearOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, false, result));
    ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);
    EXPECT_STREQ(SampleText().string(), WrittenIn(out).string());
    EXPECT_EQ(0, RemainingOf(IBuffer::Probe(in)));

    // A buffer too small for the next char: overflow, and no more read than
    // fits. The sample is six chars, and three of them are ASCII, so a
    // buffer of three is filled exactly and then the three byte char does
    // not fit.
    ASSERT_EQ(NOERROR, decoder->Reset());
    AutoPtr<IByteBuffer> again = BytesOfHex(SAMPLE_BYTES);
    AutoPtr<ICharBuffer> small = CharsOf(3);
    ASSERT_TRUE(small != nullptr);
    AutoPtr<ICoderResult> overflowResult;
    ASSERT_EQ(NOERROR, decoder->Decode(again, small, false, overflowResult));
    Boolean overflow = false;
    ASSERT_EQ(NOERROR, overflowResult->IsOverflow(overflow));
    EXPECT_TRUE(overflow);
    EXPECT_STREQ("abc", WrittenIn(small).string());
    EXPECT_EQ(0, RemainingOf(IBuffer::Probe(small)));
    // The bytes have been read even though not everything they hold was
    // handed over: the decoder keeps the chars that did not fit (java's
    // CharsetDecoderICU carries the same overflow over in its `output`
    // array), so the next step delivers them without reading the input
    // again. What a caller that drives the decoder relies on is that the
    // chars arrive in order and once, which is what is asked below.
    EXPECT_EQ(0, RemainingOf(IBuffer::Probe(again)));

    // The rest of it, into a buffer big enough.
    AutoPtr<ICharBuffer> rest = CharsOf(100);
    ASSERT_TRUE(rest != nullptr);
    ASSERT_EQ(NOERROR, decoder->Decode(again, rest, false, overflowResult));
    ASSERT_EQ(NOERROR, overflowResult->IsUnderflow(overflow));
    EXPECT_TRUE(overflow);
    String expected = String::ValueOf((Char)0x4e2d) + String("de");
    EXPECT_STREQ(expected.string(), WrittenIn(rest).string());
}

// testFlush, testFlushIllegalState, testResetIllegalState: flush answers
// underflow, is only allowed once the end of the input was handed over, and
// reset puts the decoder back to where a decode may be started again.
TEST(CharsetDecoderTest, FlushIsOnlyAllowedAfterTheEndOfTheInput)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);

    AutoPtr<ICharBuffer> out = CharsOf(10);
    AutoPtr<IByteBuffer> in = BytesOfHex("6262");   // "bb"
    ASSERT_TRUE(out != nullptr && in != nullptr);
    AutoPtr<ICoderResult> result;

    // Illegal state: nothing was decoded at all.
    ASSERT_EQ(NOERROR, decoder->Reset());
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, decoder->Flush(out, result));
    // And flushing into nothing is refused whatever the state is.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, decoder->Flush(nullptr, result));

    // Normal case: after a decode that was told the input ended.
    ASSERT_EQ(NOERROR, decoder->Reset());
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, result));
    ASSERT_EQ(NOERROR, RewindOf(IBuffer::Probe(out)));
    ASSERT_EQ(NOERROR, decoder->Flush(out, result));
    Boolean underflow = false;
    ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);

    // Good state: flushing twice is not an error either.
    EXPECT_EQ(NOERROR, decoder->Flush(out, result));

    // Illegal state: flush after a decode that was not told the input ended.
    ASSERT_EQ(NOERROR, decoder->Reset());
    RewindOf(IBuffer::Probe(in));
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, false, result));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, decoder->Flush(out, result));

    // Reset is allowed from every one of those states.
    ASSERT_EQ(NOERROR, decoder->Reset());
    ASSERT_EQ(NOERROR, decoder->Reset());
}

// testDecodeTrueIllegalState, testDecodeFalseIllegalState,
// testDecodeFacadeIllegalState: which step may follow which.
TEST(CharsetDecoderTest, WhichStepMayFollowWhich)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);

    AutoPtr<IByteBuffer> in = BytesOfHex("6262");
    AutoPtr<ICharBuffer> out = CharsOf(5);
    ASSERT_TRUE(in != nullptr && out != nullptr);
    AutoPtr<ICoderResult> result;

    // Just made: both kinds of step are allowed.
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, false, result));
    RewindOf(IBuffer::Probe(in));
    RewindOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, result));

    // A step that ends the input may follow one that did not.
    ASSERT_EQ(NOERROR, decoder->Reset());
    RewindOf(IBuffer::Probe(in));
    RewindOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, false, result));
    RewindOf(IBuffer::Probe(in));
    RewindOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, result));

    // After the end of the input was handed over a streaming step is in an
    // illegal state, and so is the whole buffer decode after a flush.
    ASSERT_EQ(NOERROR, decoder->Reset());
    RewindOf(IBuffer::Probe(in));
    RewindOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, result));
    RewindOf(IBuffer::Probe(in));
    RewindOf(IBuffer::Probe(out));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
              decoder->Decode(in, out, false, result));

    ASSERT_EQ(NOERROR, decoder->Reset());
    RewindOf(IBuffer::Probe(in));
    RewindOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, result));
    AutoPtr<ICharBuffer> flushed = CharsOf(10);
    ASSERT_EQ(NOERROR, decoder->Flush(flushed, result));
    RewindOf(IBuffer::Probe(in));
    RewindOf(IBuffer::Probe(out));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
              decoder->Decode(in, out, true, result));

    // The whole buffer decode is allowed from every state: it resets first.
    ASSERT_EQ(NOERROR, decoder->Reset());
    AutoPtr<ICharBuffer> whole;
    ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6262"), whole));
    ASSERT_TRUE(whole != nullptr);
    EXPECT_STREQ("bb", CharsLeftIn(whole).string());
    ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6262"), whole));
    ASSERT_TRUE(whole != nullptr);
    EXPECT_STREQ("bb", CharsLeftIn(whole).string());
}

//-------------------------------------------------------------------------
// The same questions of an encoder, from
//   harmony-tests/src/test/java/org/apache/harmony/tests/java/nio/charset/
//   CharsetEncoderTest.java
// asked of "UTF-8" again: what it starts with, what it refuses, what a whole
// encode answers, what a step of one answers, and which step may follow which.
//-------------------------------------------------------------------------

namespace {

AutoPtr<IByteBuffer> ByteSpaceOf(Integer capacity)
{
    IByteBuffer* buffer = nullptr;
    if (FAILED(ByteBufferFactory::Allocate(capacity, &buffer))) {
        return nullptr;
    }
    return buffer;
}

/** The bytes that were written into a buffer, from its start to its position. */
std::string BytesWrittenIn(IByteBuffer* bb)
{
    std::string out;
    if (nullptr == bb) {
        return out;
    }
    Integer written = PositionOf(IBuffer::Probe(bb));
    char pair[3];
    for (Integer i = 0; i < written; i++) {
        Byte b = 0;
        if (FAILED(bb->Get(i, b))) {
            break;
        }
        snprintf(pair, sizeof(pair), "%02x", (unsigned char)b);
        out += pair;
    }
    return out;
}

std::string HexOfBytes(IByteBuffer* bb)
{
    std::string out;
    if (nullptr == bb) {
        return out;
    }
    Integer remaining = 0;
    IBuffer::Probe(bb)->Remaining(remaining);
    char pair[3];
    for (Integer i = 0; i < remaining; i++) {
        Byte b = 0;
        if (FAILED(bb->Get(i, b))) {
            break;
        }
        snprintf(pair, sizeof(pair), "%02x", (unsigned char)b);
        out += pair;
    }
    return out;
}

std::string HexOf(const Array<Byte>& bytes)
{
    std::string out;
    char pair[3];
    for (Integer i = 0; i < bytes.GetLength(); i++) {
        snprintf(pair, sizeof(pair), "%02x", (unsigned char)bytes[i]);
        out += pair;
    }
    return out;
}

AutoPtr<ICharsetEncoder> EncoderOf(const char* charsetName)
{
    AutoPtr<ICharset> cs;
    if (FAILED(CharsetFactory::ForName(charsetName, cs)) || nullptr == cs) {
        return nullptr;
    }
    AutoPtr<ICharsetEncoder> encoder;
    if (FAILED(cs->NewEncoder(encoder))) {
        return nullptr;
    }
    return encoder;
}

AutoPtr<ICharBuffer> CharsOfText(const char* text)
{
    ICharBuffer* buffer = nullptr;
    if (FAILED(CharBufferFactory::Wrap(
            ICharSequence::Probe(CoreUtils::Box(String(text))), &buffer))) {
        return nullptr;
    }
    return buffer;
}

/** A char buffer over the text it was given, code point 0 included. */
AutoPtr<ICharBuffer> CharsOfString(const String& text)
{
    ICharBuffer* buffer = nullptr;
    if (FAILED(CharBufferFactory::Wrap(
            ICharSequence::Probe(CoreUtils::Box(text)), &buffer))) {
        return nullptr;
    }
    return buffer;
}

} // anonymous namespace

// testSpecificDefaultValue, testDefaultValue, testCharset.
TEST(CharsetEncoderTest, TheDefaultsOfAnEncoder)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
    AutoPtr<ICharsetEncoder> encoder;
    ASSERT_EQ(NOERROR, cs->NewEncoder(encoder));
    ASSERT_TRUE(encoder != nullptr);

    AutoPtr<ICharset> answered;
    ASSERT_EQ(NOERROR, encoder->GetCharset(answered));
    EXPECT_EQ(cs.Get(), answered.Get());

    AutoPtr<ICodingErrorAction> action;
    ASSERT_EQ(NOERROR, encoder->GetMalformedInputAction(action));
    EXPECT_EQ(CodingErrorAction::GetREPORT().Get(), action.Get());
    ASSERT_EQ(NOERROR, encoder->GetUnmappableCharacterAction(action));
    EXPECT_EQ(CodingErrorAction::GetREPORT().Get(), action.Get());

    // What is written for a char the charset cannot hold is "?" here, which
    // is the one byte Android's makeReplacement gives the ICU encoders.
    Array<Byte>* replacement = nullptr;
    ASSERT_EQ(NOERROR, encoder->GetReplacement(&replacement));
    ASSERT_TRUE(replacement != nullptr);
    Array<Byte> held = *replacement;
    delete replacement;
    EXPECT_EQ(std::string("3f"), HexOf(held));

    Float average = -1.0f, most = -1.0f;
    ASSERT_EQ(NOERROR, encoder->GetAverageBytesPerChar(average));
    ASSERT_EQ(NOERROR, encoder->GetMaxBytesPerChar(most));
    EXPECT_LT(0.0f, average);
    EXPECT_LE(average, most);
    // Three bytes for one char is what both the JDK and ICU answer for UTF-8
    // (its sequences are one to three bytes; a four byte sequence is a single
    // code point that this library counts as one char).
    EXPECT_FLOAT_EQ(3.0f, most);
}

// testOnMalformedInput, testOnUnmappableCharacter, testReplacement,
// test_isLegalReplacement_*.
TEST(CharsetEncoderTest, WhatIsRefusedWhenTheEncoderIsSetUp)
{
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->OnMalformedInput(nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->OnUnmappableCharacter(nullptr));

    AutoPtr<ICodingErrorAction> action;
    ASSERT_EQ(NOERROR, encoder->OnMalformedInput(CodingErrorAction::GetIGNORE()));
    ASSERT_EQ(NOERROR, encoder->GetMalformedInputAction(action));
    EXPECT_EQ(CodingErrorAction::GetIGNORE().Get(), action.Get());
    ASSERT_EQ(NOERROR, encoder->OnUnmappableCharacter(CodingErrorAction::GetREPLACE()));
    ASSERT_EQ(NOERROR, encoder->GetUnmappableCharacterAction(action));
    EXPECT_EQ(CodingErrorAction::GetREPLACE().Get(), action.Get());

    // The replacement is a sequence of this charset, one char at most.
    Array<Byte> nothing(0);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->ReplaceWith(nothing));
    Array<Byte> tooMany(26);
    for (Integer i = 0; i < tooMany.GetLength(); i++) {
        tooMany[i] = (Byte)'a';
    }
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->ReplaceWith(tooMany));
    // 0xFF never stands in UTF-8, so it is not a replacement a reader would
    // read back as the same char.
    Array<Byte> notASequence(1);
    notASequence[0] = (Byte)0xff;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->ReplaceWith(notASequence));

    Array<Byte> one(1);
    one[0] = (Byte)'a';
    ASSERT_EQ(NOERROR, encoder->ReplaceWith(one));
    Array<Byte>* replacement = nullptr;
    ASSERT_EQ(NOERROR, encoder->GetReplacement(&replacement));
    ASSERT_TRUE(replacement != nullptr);
    Array<Byte> held = *replacement;
    delete replacement;
    EXPECT_EQ(std::string("61"), HexOf(held));

    // The same questions asked without setting anything. What is not there is
    // refused; the empty sequence and a longer one are legal as long as every
    // byte of them is a sequence of this charset (that is what the JDK 17
    // answers, and what this library answers).
    Boolean legal = false;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              encoder->IsLegalReplacement(Array<Byte>(), legal));
    ASSERT_EQ(NOERROR, encoder->IsLegalReplacement(nothing, legal));
    EXPECT_TRUE(legal);
    Array<Byte> question(1);
    question[0] = (Byte)'?';
    ASSERT_EQ(NOERROR, encoder->IsLegalReplacement(question, legal));
    EXPECT_TRUE(legal);
    ASSERT_EQ(NOERROR, encoder->IsLegalReplacement(notASequence, legal));
    EXPECT_FALSE(legal);
}

// testEncodeCharBuffer: the whole buffer at once.
TEST(CharsetEncoderTest, EncodingAWholeBuffer)
{
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);

    // Nothing is not an empty buffer.
    AutoPtr<IByteBuffer> out;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, encoder->Encode(nullptr, out));
    EXPECT_TRUE(out == nullptr);

    AutoPtr<ICharBuffer> empty = CharsOfText("");
    ASSERT_TRUE(empty != nullptr);
    ASSERT_EQ(NOERROR, encoder->Encode(empty, out));
    ASSERT_TRUE(out != nullptr);
    EXPECT_EQ(0, RemainingOf(IBuffer::Probe(out)));

    AutoPtr<ICharBuffer> text = CharsOfText("abc\xe4\xb8\xad" "de");
    ASSERT_TRUE(text != nullptr);
    AutoPtr<IByteBuffer> encoded;
    ASSERT_EQ(NOERROR, encoder->Encode(text, encoded));
    ASSERT_TRUE(encoded != nullptr);
    EXPECT_EQ(std::string("616263e4b8ad6465"), HexOfBytes(encoded));
}

// testEncodeCharBufferByteBufferboolean: one step at a time, into a buffer the
// caller brings.
TEST(CharsetEncoderTest, SteppingThroughAnEncodeAnswersUnderflowAndOverflow)
{
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);

    AutoPtr<ICharBuffer> in = CharsOfText("abc\xe4\xb8\xad" "de");
    ASSERT_TRUE(in != nullptr);
    AutoPtr<IByteBuffer> out = ByteSpaceOf(16);
    ASSERT_TRUE(out != nullptr);
    AutoPtr<ICoderResult> result;

    // Nothing is not an empty buffer, either way round.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, encoder->Encode(nullptr, out, true, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, encoder->Encode(in, nullptr, true, result));

    // One complete step.
    ASSERT_EQ(NOERROR, encoder->Reset());
    RewindOf(IBuffer::Probe(in));
    ClearOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, encoder->Encode(in, out, true, result));
    ASSERT_TRUE(result != nullptr);
    Boolean underflow = false;
    ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);
    EXPECT_EQ(std::string("616263e4b8ad6465"), BytesWrittenIn(out));
    EXPECT_EQ(0, RemainingOf(IBuffer::Probe(in)));

    // A buffer too small for the next char: overflow, and what fits is
    // written while the rest stays in the input.
    ASSERT_EQ(NOERROR, encoder->Reset());
    AutoPtr<ICharBuffer> again = CharsOfText("abc\xe4\xb8\xad");
    AutoPtr<IByteBuffer> small = ByteSpaceOf(3);
    AutoPtr<ICoderResult> overflowResult;
    ASSERT_EQ(NOERROR, encoder->Encode(again, small, false, overflowResult));
    Boolean overflow = false;
    ASSERT_EQ(NOERROR, overflowResult->IsOverflow(overflow));
    EXPECT_TRUE(overflow);
    EXPECT_EQ(std::string("616263"), BytesWrittenIn(small));
    EXPECT_GT(RemainingOf(IBuffer::Probe(again)), 0);

    AutoPtr<IByteBuffer> rest = ByteSpaceOf(16);
    ASSERT_EQ(NOERROR, encoder->Encode(again, rest, true, overflowResult));
    ASSERT_EQ(NOERROR, overflowResult->IsUnderflow(overflow));
    EXPECT_TRUE(overflow);
    EXPECT_EQ(std::string("e4b8ad"), BytesWrittenIn(rest));
}

// testFlushAfterConstructing, testFlush, testFlushIllegalState,
// testResetIllegalState, testEncodeFacadeIllegalState, testEncodeTrueIllegalState,
// testEncodeFalseIllegalState: which call is in an illegal state at each point.
TEST(CharsetEncoderTest, WhichEncodeStepMayFollowWhich)
{
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);

    AutoPtr<IByteBuffer> out = ByteSpaceOf(16);
    AutoPtr<ICharBuffer> in = CharsOfText("bb");
    ASSERT_TRUE(out != nullptr && in != nullptr);
    AutoPtr<ICoderResult> result;

    // Illegal state: nothing was encoded at all.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, encoder->Flush(out, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, encoder->Flush(nullptr, result));

    // Normal case: after a step that was told the input ended. Flushing twice
    // is not an error either.
    ASSERT_EQ(NOERROR, encoder->Reset());
    ASSERT_EQ(NOERROR, encoder->Encode(in, out, true, result));
    ClearOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, encoder->Flush(out, result));
    Boolean underflow = false;
    ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);
    EXPECT_EQ(NOERROR, encoder->Flush(out, result));

    // Illegal state: flush after a step that was not told the input ended.
    ASSERT_EQ(NOERROR, encoder->Reset());
    RewindOf(IBuffer::Probe(in));
    ClearOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, encoder->Encode(in, out, false, result));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, encoder->Flush(out, result));

    // After the end of the input was handed over, a streaming step is in an
    // illegal state; a step that ends the input may follow one that did not.
    ASSERT_EQ(NOERROR, encoder->Reset());
    RewindOf(IBuffer::Probe(in));
    ClearOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, encoder->Encode(in, out, true, result));
    RewindOf(IBuffer::Probe(in));
    ClearOf(IBuffer::Probe(out));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, encoder->Encode(in, out, false, result));

    ASSERT_EQ(NOERROR, encoder->Reset());
    RewindOf(IBuffer::Probe(in));
    ClearOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, encoder->Encode(in, out, false, result));
    RewindOf(IBuffer::Probe(in));
    ClearOf(IBuffer::Probe(out));
    ASSERT_EQ(NOERROR, encoder->Encode(in, out, true, result));

    // The whole buffer encode is allowed from every state: it resets first.
    ASSERT_EQ(NOERROR, encoder->Reset());
    AutoPtr<IByteBuffer> whole;
    ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("bb"), whole));
    ASSERT_TRUE(whole != nullptr);
    EXPECT_EQ(std::string("6262"), HexOfBytes(whole));
    ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("bb"), whole));
    ASSERT_TRUE(whole != nullptr);
    EXPECT_EQ(std::string("6262"), HexOfBytes(whole));
}

//-------------------------------------------------------------------------
// The samples the per-charset subclasses of the Android suite hand their base
// class, asked of the decoder and the encoder here:
//
//   UTFCharsetDecoderTest / UTF8CharsetDecoderTest: " buffer " + four Cyrillic
//     chars + " " + U+611B, and the same bytes with 0xD8 put in front of them
//     as the malformed sample;
//   ISOCharsetDecoderTest, ASCCharsetDecoderTest, UTF16*CharsetTest: the same
//     text, and (for the two single byte charsets) the whole byte range,
//     which is where the mapping itself shows.
//-------------------------------------------------------------------------

namespace {

/** " buffer " + "Маcюля" + " " + U+611B, the sample of the UTF tests. */
const char* CYRILLIC_SAMPLE = " buffer \xd0\x9c\xd0\xb0\xd1\x81\xd1\x8e\xd0\xbb\xd1\x8f \xe6\x84\x9b";

std::string HexOfText(const String& text)
{
    std::string out;
    Integer length = text.GetLength();
    /**
     * A char is a code point, which needs at most six hex digits (U+10FFFF),
     * and the room has to be for that many plus the end of the string: the
     * three bytes this stood at cut every one of them down to two digits.
     * Six of them, always, so that the answer can be read back in pieces.
     */
    char pair[16] = {0};
    for (Integer i = 0; i < length; i++) {
        snprintf(pair, sizeof(pair), "%06x", (unsigned int)text.GetChar(i));
        out += pair;
    }
    return out;
}

/** The chars a buffer holds between the start and the position it reached. */
std::string HexOfWrittenIn(ICharBuffer* cb)
{
    String text = WrittenIn(cb);
    return HexOfText(text);
}

AutoPtr<ICharBuffer> DecodedBy(const char* charsetName, const char* bytesHex,
                              Integer* errorCode = nullptr)
{
    AutoPtr<ICharset> cs;
    if (FAILED(CharsetFactory::ForName(charsetName, cs)) || nullptr == cs) {
        return nullptr;
    }
    AutoPtr<IByteBuffer> in = BytesOfHex(bytesHex);
    AutoPtr<ICharBuffer> out;
    ECode ec = cs->Decode(in, out);
    if (nullptr != errorCode) {
        *errorCode = ec;
    }
    return (FAILED(ec)) ? nullptr : out;
}

} // anonymous namespace

// testDecodeByteBuffer / testEncodeCharBuffer of UTFCharsetDecoderTest and
// UTF8CharsetDecoderTest.
TEST(CharsetDecoderTest, WhatTheUtf8DecoderAnswersForTheAndroidSample)
{
    AutoPtr<ICharBuffer> out = DecodedBy("UTF-8",
            "2062756666657220d09cd0b0d181d18ed0bbd18f20e6849b");
    ASSERT_TRUE(out != nullptr);
    EXPECT_STREQ(CYRILLIC_SAMPLE, CharsLeftIn(out).string());

    // The same text, encoded back with the encoder of the same charset.
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);
    AutoPtr<ICharBuffer> in = CharsOfText(CYRILLIC_SAMPLE);
    ASSERT_TRUE(in != nullptr);
    AutoPtr<IByteBuffer> encoded;
    ASSERT_EQ(NOERROR, encoder->Encode(in, encoded));
    ASSERT_TRUE(encoded != nullptr);
    EXPECT_EQ(std::string("2062756666657220d09cd0b0d181d18ed0bbd18f20e6849b"),
              HexOfBytes(encoded));
}

// getMalformedByteBuffer of the UTF decoder tests: the same sample with 0xD8 in
// front of it, which begins nothing in UTF-8.
TEST(CharsetDecoderTest, WhatTheUtf8DecoderAnswersForTheMalformedAndroidSample)
{
    const char* MALFORMED =
            "d820627566666572" "20d09cd0b0d181d18ed0bbd18f20e6849b";

    {
        AutoPtr<ICharset> cs;
        ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
        AutoPtr<ICharsetDecoder> decoder;
        ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPORT()));
        AutoPtr<ICharBuffer> out;
        EXPECT_EQ(E_MALFORMED_INPUT_EXCEPTION, decoder->Decode(BytesOfHex(MALFORMED), out));
    }

    {
        AutoPtr<ICharset> cs;
        ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
        AutoPtr<ICharsetDecoder> decoder;
        ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetIGNORE()));
        AutoPtr<ICharBuffer> out;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex(MALFORMED), out));
        ASSERT_TRUE(out != nullptr);
        EXPECT_STREQ(CYRILLIC_SAMPLE, CharsLeftIn(out).string());
    }
    {
        AutoPtr<ICharset> cs;
        ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
        AutoPtr<ICharsetDecoder> decoder;
        ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPLACE()));
        AutoPtr<ICharBuffer> out;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex(MALFORMED), out));
        ASSERT_TRUE(out != nullptr);
        String expected = String::ValueOf((Char)0xfffd) + String(CYRILLIC_SAMPLE);
        EXPECT_STREQ(expected.string(), CharsLeftIn(out).string());
    }
}

// ISOCharsetDecoderTest / ASCCharsetDecoderTest: the whole byte range, which is
// where the mapping of a single byte charset shows. ISO-8859-1 answers the low
// eight bits of every byte; US-ASCII cannot hold any byte from 0x80 up and
// replaces (or refuses) them.
TEST(CharsetDecoderTest, WhatTheSingleByteDecodersAnswerForEveryByte)
{
    {
        AutoPtr<ICharBuffer> out = DecodedBy("ISO-8859-1",
                "000102030405060708090a0b0c0d0e0f"
                "101112131415161718191a1b1c1d1e1f"
                "202122232425262728292a2b2c2d2e2f"
                "303132333435363738393a3b3c3d3e3f"
                "404142434445464748494a4b4c4d4e4f"
                "505152535455565758595a5b5c5d5e5f"
                "606162636465666768696a6b6c6d6e6f"
                "707172737475767778797a7b7c7d7e7f"
                "808182838485868788898a8b8c8d8e8f"
                "909192939495969798999a9b9c9d9e9f"
                "a0a1a2a3a4a5a6a7a8a9aaabacadaeaf"
                "b0b1b2b3b4b5b6b7b8b9babbbcbdbebf"
                "c0c1c2c3c4c5c6c7c8c9cacbcccdcecf"
                "d0d1d2d3d4d5d6d7d8d9dadbdcdddedf"
                "e0e1e2e3e4e5e6e7e8e9eaebecedeeef"
                "f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff");
        ASSERT_TRUE(out != nullptr);
        String answered = CharsLeftIn(out);
        ASSERT_EQ(256, answered.GetLength());
        Boolean allAsTheByte = true;
        for (Integer i = 0; i < 256; i++) {
            if (answered.GetChar(i) != (Char)i) {
                allAsTheByte = false;
                EXPECT_EQ((unsigned int)i, (unsigned int)answered.GetChar(i)) << "byte " << i;
            }
        }
        EXPECT_TRUE(allAsTheByte);
    }
    {
        // US-ASCII holds the first half and nothing else: with REPLACE, which
        // is what the convenience decode sets, everything from 0x80 up is one
        // U+FFFD each.
        AutoPtr<ICharBuffer> out = DecodedBy("US-ASCII",
                "4142437f8081ff");
        ASSERT_TRUE(out != nullptr);
        String answered = CharsLeftIn(out);
        String expected = String("ABC") + String::ValueOf((Char)0x7f) +
                          String::ValueOf((Char)0xfffd) +
                          String::ValueOf((Char)0xfffd) +
                          String::ValueOf((Char)0xfffd);
        EXPECT_STREQ(expected.string(), answered.string());
    }
    {
        // With REPORT the first byte it cannot hold is refused. It has to be
        // asked of a decoder of its own: the convenience decode of a charset
        // sets both actions to REPLACE, so it never answers this way.
        AutoPtr<ICharset> cs;
        ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));
        AutoPtr<ICharsetDecoder> decoder;
        ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPORT()));
        AutoPtr<ICharBuffer> out;
        EXPECT_EQ(E_MALFORMED_INPUT_EXCEPTION, decoder->Decode(BytesOfHex("41424380"), out));
    }
}

// The UTF-16 family round trip: what the encoder writes, the decoder of the
// same charset reads back.
TEST(CharsetDecoderTest, WhatTheSixteenBitDecodersReadBackFromWhatTheEncodersWrite)
{
    static const char* NAMES[] = { "UTF-16", "UTF-16BE", "UTF-16LE", "x-UTF-16LE-BOM" };
    for (const char* name : NAMES) {
        SCOPED_TRACE(name);
        AutoPtr<ICharset> cs;
        ASSERT_EQ(NOERROR, CharsetFactory::ForName(name, cs));
        ASSERT_TRUE(cs != nullptr);

        AutoPtr<ICharsetEncoder> encoder;
        ASSERT_EQ(NOERROR, cs->NewEncoder(encoder));
        ASSERT_TRUE(encoder != nullptr);
        AutoPtr<ICharBuffer> text = CharsOfText(CYRILLIC_SAMPLE);
        ASSERT_TRUE(text != nullptr);
        AutoPtr<IByteBuffer> encoded;
        ASSERT_EQ(NOERROR, encoder->Encode(text, encoded));
        ASSERT_TRUE(encoded != nullptr);

        AutoPtr<IByteBuffer> copy;
        ASSERT_EQ(NOERROR, encoded->Duplicate(copy));
        ASSERT_TRUE(copy != nullptr);
        AutoPtr<ICharBuffer> decoded;
        ASSERT_EQ(NOERROR, cs->Decode(copy, decoded));
        ASSERT_TRUE(decoded != nullptr);
        EXPECT_STREQ(CYRILLIC_SAMPLE, CharsLeftIn(decoded).string());
    }
}

// GBCharsetDecoderTest: the fixture of the GB18030 decoder. The bytes of
// " buffer" are the same as in a single byte charset, a lone 0xd8 in front
// of them begins nothing in GB18030, and a two byte and a four byte
// sequence each come back as one whole char.
TEST(CharsetDecoderTest, WhatTheGb18030DecoderAnswersForTheAndroidFixture)
{
    {
        AutoPtr<ICharBuffer> out = DecodedBy("GB18030", "20627566666572");
        ASSERT_TRUE(out != nullptr);
        EXPECT_STREQ(" buffer", CharsLeftIn(out).string());
    }
    // getMalformedByteBuffer: the sample with 0xd8 in front of it.
    const char* MALFORMED = "d8" "20627566666572";
    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("GB18030");
        ASSERT_TRUE(decoder != nullptr);
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPORT()));
        AutoPtr<ICharBuffer> out;
        EXPECT_EQ(E_MALFORMED_INPUT_EXCEPTION, decoder->Decode(BytesOfHex(MALFORMED), out));
    }
    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("GB18030");
        ASSERT_TRUE(decoder != nullptr);
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetIGNORE()));
        AutoPtr<ICharBuffer> out;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex(MALFORMED), out));
        ASSERT_TRUE(out != nullptr);
        EXPECT_STREQ(" buffer", CharsLeftIn(out).string());
    }
    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("GB18030");
        ASSERT_TRUE(decoder != nullptr);
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPLACE()));
        AutoPtr<ICharBuffer> out;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex(MALFORMED), out));
        ASSERT_TRUE(out != nullptr);
        String expected = String::ValueOf((Char)0xfffd) + String(" buffer");
        EXPECT_STREQ(expected.string(), CharsLeftIn(out).string());
    }
    // U+611B is two bytes (90 db) and U+9FA6 is four (82 35 8f 33) in
    // GB18030; both are one char here, which is what the length of the
    // answer says as well.
    {
        AutoPtr<ICharBuffer> out = DecodedBy("GB18030", "90db");
        ASSERT_TRUE(out != nullptr);
        String expected = String::ValueOf((Char)0x611b);
        EXPECT_STREQ(expected.string(), CharsLeftIn(out).string());
    }
    {
        AutoPtr<ICharBuffer> out = DecodedBy("GB18030", "82358f33");
        ASSERT_TRUE(out != nullptr);
        String expected = String::ValueOf((Char)0x9fa6);
        EXPECT_STREQ(expected.string(), CharsLeftIn(out).string());
    }
}

// GBCharsetEncoderTest: what the encoder of GB18030 writes for the sample,
// for the two byte char of the decoder test above and for the four byte one.
TEST(CharsetEncoderTest, WhatTheGb18030EncoderWrites)
{
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("GB18030");
        ASSERT_TRUE(encoder != nullptr);
        AutoPtr<IByteBuffer> out;
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText(" buffer"), out));
        ASSERT_TRUE(out != nullptr);
        EXPECT_EQ(std::string("20627566666572"), HexOfBytes(out));
    }
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("GB18030");
        ASSERT_TRUE(encoder != nullptr);
        AutoPtr<IByteBuffer> out;
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfString(String::ValueOf((Char)0x611b)), out));
        ASSERT_TRUE(out != nullptr);
        EXPECT_EQ(std::string("90db"), HexOfBytes(out));
    }
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("GB18030");
        ASSERT_TRUE(encoder != nullptr);
        AutoPtr<IByteBuffer> out;
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfString(String::ValueOf((Char)0x9fa6)), out));
        ASSERT_TRUE(out != nullptr);
        EXPECT_EQ(std::string("82358f33"), HexOfBytes(out));
    }
}

// testEncodeMapping of ASCIICharsetEncoderTest: every code point a single
// byte charset holds is written as its own byte, and the first one it does
// not hold is refused as unmappable by an encoder set to report (the
// convenience encode of the charset replaces it, which the test of the
// charset itself already holds).
TEST(CharsetEncoderTest, WhatTheSingleByteEncodersWriteForEveryChar)
{
    struct Range { const char* mCharset; Integer mLastHeld; Integer mFirstNotHeld; };
    static const Range RANGES[] = {
        { "US-ASCII", 0x7f, 0x80 },
        { "ISO-8859-1", 0xff, 0x100 },
    };
    for (const Range& range : RANGES) {
        SCOPED_TRACE(range.mCharset);
        AutoPtr<ICharsetEncoder> encoder = EncoderOf(range.mCharset);
        ASSERT_TRUE(encoder != nullptr);
        Boolean allAsTheCodePoint = true;
        for (Integer i = 0; i <= range.mLastHeld; i++) {
            AutoPtr<ICharBuffer> in = CharsOfString(String::ValueOf((Char)i));
            ASSERT_TRUE(in != nullptr);
            AutoPtr<IByteBuffer> out;
            ECode ec = encoder->Encode(in, out);
            // The buffer holds the widest an unsigned int renders in hex, so
            // that a code point beyond what these charsets hold is spelled
            // out in full (and so fails the comparison) instead of being cut.
            char expected[16];
            snprintf(expected, sizeof(expected), "%02x", (unsigned int)i);
            if (NOERROR != ec || nullptr == out || HexOfBytes(out) != std::string(expected)) {
                allAsTheCodePoint = false;
                EXPECT_EQ(NOERROR, ec) << "code point " << i;
                if (nullptr != out) {
                    EXPECT_EQ(std::string(expected), HexOfBytes(out)) << "code point " << i;
                }
            }
        }
        EXPECT_TRUE(allAsTheCodePoint);
        // The first char the charset does not hold is unmappable, not
        // malformed: what it says about the input is "I know this one and
        // it is not mine".
        AutoPtr<ICharBuffer> in = CharsOfString(String::ValueOf((Char)range.mFirstNotHeld));
        ASSERT_TRUE(in != nullptr);
        AutoPtr<IByteBuffer> out;
        EXPECT_EQ(como::io::E_UNMAPPABLE_CHARACTER_EXCEPTION,
                  encoder->Encode(in, out));
    }
}

// testSpecificDefaultValue of the charset encoder tests: how many bytes one
// char takes in each charset. A single byte charset is one byte a char, a
// sixteen bit one two, and a char of this library is a whole code point,
// which is what UTF-16 being two bytes says.
TEST(CharsetEncoderTest, TheSizesOneCharTakesInEachCharset)
{
    struct SizeRow { const char* mCharset; Float mAverage; Float mMost; };
    static const SizeRow ROWS[] = {
        { "US-ASCII", 1.0f, 1.0f },
        { "ISO-8859-1", 1.0f, 1.0f },
        { "UTF-16", 2.0f, 2.0f },
        { "UTF-16BE", 2.0f, 2.0f },
        { "UTF-16LE", 2.0f, 2.0f },
    };
    for (const SizeRow& row : ROWS) {
        SCOPED_TRACE(row.mCharset);
        AutoPtr<ICharsetEncoder> encoder = EncoderOf(row.mCharset);
        ASSERT_TRUE(encoder != nullptr);
        Float average = -1.0f, most = -1.0f;
        ASSERT_EQ(NOERROR, encoder->GetAverageBytesPerChar(average));
        ASSERT_EQ(NOERROR, encoder->GetMaxBytesPerChar(most));
        EXPECT_FLOAT_EQ(row.mAverage, average);
        EXPECT_FLOAT_EQ(row.mMost, most);
    }
    // What UTF-8 and GB18030 answer here comes from the ICU converter
    // rather than from a rule the charset names: the three bytes of UTF-8
    // and the four of GB18030 are already held by the tests above, so this
    // only writes the averages down where they can be told apart.
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
        ASSERT_TRUE(encoder != nullptr);
        Float average = -1.0f, most = -1.0f;
        ASSERT_EQ(NOERROR, encoder->GetAverageBytesPerChar(average));
        ASSERT_EQ(NOERROR, encoder->GetMaxBytesPerChar(most));
        EXPECT_FLOAT_EQ(3.0f, most);
        EXPECT_LE(1.0f, average);
        EXPECT_LE(average, most);
    }
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("GB18030");
        ASSERT_TRUE(encoder != nullptr);
        Float average = -1.0f, most = -1.0f;
        ASSERT_EQ(NOERROR, encoder->GetAverageBytesPerChar(average));
        ASSERT_EQ(NOERROR, encoder->GetMaxBytesPerChar(most));
        EXPECT_LE(1.0f, average);
        EXPECT_LE(average, most);
    }
}

//-------------------------------------------------------------------------
// testImplFlush, testImplOnMalformedInput, testImplOnUnmappableCharacter,
// testImplReplaceWith, testImplReset of CharsetDecoderTest and
// CharsetEncoderTest. The harmony test derives a mock and checks the hooks
// answer at all; the two here record what the base class hands to each hook
// while it is driven through its public face, which is the part that keeps
// the machinery honest.
//-------------------------------------------------------------------------

/** A decoder of the test's own: every byte is one char, and every hook
 * writes down what it was handed. */
class RecordingDecoder
    : public CharsetDecoder
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ICharset* cs)
    {
        return CharsetDecoder::Constructor(cs, 1.0f, 1.0f);
    }

    ECode Constructor(
        /* [in] */ ICharset* cs,
        /* [in] */ Float averageCharsPerByte,
        /* [in] */ Float maxCharsPerByte)
    {
        return CharsetDecoder::Constructor(cs, averageCharsPerByte, maxCharsPerByte);
    }

    std::string mLog;

    /** How the loop answers: "" is one byte to one char; "unmap" answers
     * unmappable for the byte 0x01 without taking it; "malfunction" answers
     * an error for the byte 0x03; "lazy" answers underflow with the input
     * untouched. */
    String mLoopMode;

    void ImplReplaceWith(
        /* [in] */ const String& newReplacement) override
    {
        mLog += "R" + std::string(newReplacement.string()) + ";";
    }

    void ImplOnMalformedInput(
        /* [in] */ ICodingErrorAction* newAction) override
    {
        mLog += (CodingErrorAction::GetIGNORE().Get() == newAction) ? "Mi;" : "M?;";
    }

    void ImplOnUnmappableCharacter(
        /* [in] */ ICodingErrorAction* newAction) override
    {
        mLog += (CodingErrorAction::GetREPLACE().Get() == newAction) ? "Ur;" : "U?;";
    }

    ECode ImplFlush(
        /* [out] */ ICharBuffer* cb,
        /* [out] */ AutoPtr<ICoderResult>& result) override
    {
        mLog += "f;";
        result = CoderResult::GetUNDERFLOW();
        return NOERROR;
    }

    void ImplReset() override
    {
        mLog += "z;";
    }

    ECode DecodeLoop(
        /* [in] */ IByteBuffer* bb,
        /* [out] */ ICharBuffer* cb,
        /* [in] */ Boolean endOfInput,
        /* [out] */ AutoPtr<ICoderResult>& result) override
    {
        mLog += endOfInput ? "l1;" : "l0;";
        if (mLoopMode.Equals("lazy")) {
            result = CoderResult::GetUNDERFLOW();
            return NOERROR;
        }
        Boolean has = false;
        while ((IBuffer::Probe(bb)->HasRemaining(has), has)) {
            Boolean room = true;
            if (IBuffer::Probe(cb)->HasRemaining(room), !room) {
                result = CoderResult::GetOVERFLOW();
                return NOERROR;
            }
            // The next byte is looked at before it is taken, so that an
            // answer that is about it leaves it for the driver to skip.
            Integer pos = 0;
            IBuffer::Probe(bb)->GetPosition(pos);
            Byte b = 0;
            FAIL_RETURN(bb->Get(pos, b));
            if (mLoopMode.Equals("unmap") && (Byte)0x01 == b) {
                result = CoderResult::UnmappableForLength(1);
                return NOERROR;
            }
            if (mLoopMode.Equals("malfunction") && (Byte)0x03 == b) {
                return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
            FAIL_RETURN(bb->Get(b));
            FAIL_RETURN(cb->Put((Char)(unsigned char)b));
        }
        result = CoderResult::GetUNDERFLOW();
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(RecordingDecoder, CharsetDecoder, ICharsetDecoder);

/** The encoder of the same kind: every char is one byte. */
class RecordingEncoder
    : public CharsetEncoder
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ICharset* cs)
    {
        return CharsetEncoder::Constructor(cs, 1.0f, 1.0f);
    }

    ECode Constructor(
        /* [in] */ ICharset* cs,
        /* [in] */ Float averageBytesPerChar,
        /* [in] */ Float maxBytesPerChar,
        /* [in] */ const Array<Byte>& replacement)
    {
        return CharsetEncoder::Constructor(cs, averageBytesPerChar, maxBytesPerChar, replacement);
    }

    ECode Constructor(
        /* [in] */ ICharset* cs,
        /* [in] */ Float averageBytesPerChar,
        /* [in] */ Float maxBytesPerChar)
    {
        return CharsetEncoder::Constructor(cs, averageBytesPerChar, maxBytesPerChar);
    }

    std::string mLog;

    void ImplReplaceWith(
        /* [in] */ const Array<Byte>& newReplacement) override
    {
        mLog += "R" + HexOf(newReplacement) + ";";
    }

    void ImplOnMalformedInput(
        /* [in] */ ICodingErrorAction* newAction) override
    {
        mLog += (CodingErrorAction::GetREPORT().Get() == newAction) ? "Mi;" : "M?;";
    }

    void ImplOnUnmappableCharacter(
        /* [in] */ ICodingErrorAction* newAction) override
    {
        mLog += (CodingErrorAction::GetIGNORE().Get() == newAction) ? "Ui;" : "U?;";
    }

    ECode ImplFlush(
        /* [out] */ IByteBuffer* bb,
        /* [out] */ AutoPtr<ICoderResult>& cr) override
    {
        mLog += "f;";
        cr = CoderResult::GetUNDERFLOW();
        return NOERROR;
    }

    void ImplReset() override
    {
        mLog += "z;";
    }

    ECode EncodeLoop(
        /* [in] */ ICharBuffer* cb,
        /* [out] */ IByteBuffer* bb,
        /* [in] */ Boolean endOfInput,
        /* [out] */ AutoPtr<ICoderResult>& result) override
    {
        mLog += endOfInput ? "l1;" : "l0;";
        Boolean has = false;
        while ((IBuffer::Probe(cb)->HasRemaining(has), has)) {
            Boolean room = true;
            if (IBuffer::Probe(bb)->HasRemaining(room), !room) {
                result = CoderResult::GetOVERFLOW();
                return NOERROR;
            }
            Char c = 0;
            FAIL_RETURN(cb->Get(c));
            FAIL_RETURN(bb->Put((Byte)(unsigned char)c));
        }
        result = CoderResult::GetUNDERFLOW();
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(RecordingEncoder, CharsetEncoder, ICharsetEncoder);

TEST(CharsetDecoderTest, TheHooksOfADecoderOfOnesOwnAreCalledAsItIsDriven)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));
    AutoPtr<RecordingDecoder> decoder = new RecordingDecoder();
    ASSERT_EQ(NOERROR, decoder->Constructor(cs));

    // Setting the replacement and the two actions is what hands them to the
    // hooks, and what the decoder answers afterwards is the new one of each.
    ASSERT_EQ(NOERROR, decoder->ReplaceWith("%"));
    ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetIGNORE()));
    ASSERT_EQ(NOERROR, decoder->OnUnmappableCharacter(CodingErrorAction::GetREPLACE()));
    String replacement;
    ASSERT_EQ(NOERROR, decoder->GetReplacement(replacement));
    EXPECT_STREQ("%", replacement.string());
    AutoPtr<ICodingErrorAction> action;
    ASSERT_EQ(NOERROR, decoder->GetMalformedInputAction(action));
    EXPECT_EQ(CodingErrorAction::GetIGNORE().Get(), action.Get());
    ASSERT_EQ(NOERROR, decoder->GetUnmappableCharacterAction(action));
    EXPECT_EQ(CodingErrorAction::GetREPLACE().Get(), action.Get());

    // One step over two bytes, a flush and a reset, in that order.
    AutoPtr<IByteBuffer> in = BytesOfHex("6162");
    AutoPtr<ICharBuffer> out = CharsOf(8);
    AutoPtr<ICoderResult> cr;
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, cr));
    Boolean underflow = false;
    ASSERT_EQ(NOERROR, cr->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);
    EXPECT_STREQ("ab", WrittenIn(out).string());
    ASSERT_EQ(NOERROR, decoder->Flush(out, cr));
    ASSERT_EQ(NOERROR, decoder->Reset());
    // Unlike the encoder, the constructor of a decoder sets its default
    // replacement straight into the field without the hook, which is what
    // java does as well (the decoder default is U+FFFD, the encoder default
    // goes through replaceWith).
    EXPECT_EQ(std::string("R%;Mi;Ur;l1;f;z;"), decoder->mLog);
}

// testCharsetDecoder and testCharsetEncoderCharsetfloatfloat(byteArray) of the
// two harmony test classes: what a decoder and an encoder refuse to be built
// with, and what they accept.
TEST(CharsetDecoderTest, WhatADecoderRefusesToBeBuiltWith)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));

    // The numbers it was given are the numbers it answers with, and a decoder
    // may be told that one byte is worth more chars than the average.
    {
        AutoPtr<RecordingDecoder> decoder = new RecordingDecoder();
        ASSERT_EQ(NOERROR, decoder->Constructor(cs, 1.0f, 3.0f));
        AutoPtr<ICharset> got;
        ASSERT_EQ(NOERROR, decoder->GetCharset(got));
        EXPECT_EQ(cs.Get(), got.Get());
        Float average = -1.0f, most = -1.0f;
        ASSERT_EQ(NOERROR, decoder->GetAverageCharsPerByte(average));
        ASSERT_EQ(NOERROR, decoder->GetMaxCharsPerByte(most));
        EXPECT_FLOAT_EQ(1.0f, average);
        EXPECT_FLOAT_EQ(3.0f, most);
    }
    // A decoder without a charset is a decoder java answers questions about
    // as well; only what needs the charset is refused later.
    {
        AutoPtr<RecordingDecoder> decoder = new RecordingDecoder();
        ASSERT_EQ(NOERROR, decoder->Constructor(nullptr, 1.0f, 3.0f));
        AutoPtr<ICharset> got;
        ASSERT_EQ(NOERROR, decoder->GetCharset(got));
        EXPECT_EQ(nullptr, got.Get());
    }
    // The average and the maximum have to be positive; java refuses the very
    // same four.
    AutoPtr<RecordingDecoder> decoder;
    decoder = new RecordingDecoder();
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->Constructor(cs, 0.0f, 3.0f));
    decoder = new RecordingDecoder();
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->Constructor(cs, 1.0f, 0.0f));
    decoder = new RecordingDecoder();
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->Constructor(cs, -1.0f, 3.0f));
    decoder = new RecordingDecoder();
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->Constructor(cs, 1.0f, -1.0f));
}

TEST(CharsetEncoderTest, WhatAnEncoderRefusesToBeBuiltWith)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));

    // The numbers and the replacement it was given are what it answers with.
    {
        Array<Byte> repl{'#'};
        AutoPtr<RecordingEncoder> encoder = new RecordingEncoder();
        ASSERT_EQ(NOERROR, encoder->Constructor(cs, 1.0f, 3.0f, repl));
        AutoPtr<ICharset> got;
        ASSERT_EQ(NOERROR, encoder->GetCharset(got));
        EXPECT_EQ(cs.Get(), got.Get());
        Float average = -1.0f, most = -1.0f;
        ASSERT_EQ(NOERROR, encoder->GetAverageBytesPerChar(average));
        ASSERT_EQ(NOERROR, encoder->GetMaxBytesPerChar(most));
        EXPECT_FLOAT_EQ(1.0f, average);
        EXPECT_FLOAT_EQ(3.0f, most);
        Array<Byte>* held = nullptr;
        ASSERT_EQ(NOERROR, encoder->GetReplacement(&held));
        ASSERT_TRUE(held != nullptr);
        Array<Byte> answered = *held;
        delete held;
        ASSERT_EQ(1, answered.GetLength());
        EXPECT_EQ('#', (char)answered[0]);
    }
    // A replacement that is not there, empty, or longer than the maximum is
    // refused, exactly the three java refuses.
    {
        Array<Byte> nullRepl;
        AutoPtr<RecordingEncoder> encoder = new RecordingEncoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->Constructor(cs, 1.0f, 3.0f, nullRepl));
        Array<Byte> empty((Long)0);
        encoder = new RecordingEncoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->Constructor(cs, 1.0f, 3.0f, empty));
        Array<Byte> tooLong{'1', '2', '3', '4'};
        encoder = new RecordingEncoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->Constructor(cs, 1.0f, 3.0f, tooLong));
    }
    // The average and the maximum have to be positive.
    {
        AutoPtr<RecordingEncoder> encoder = new RecordingEncoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->Constructor(cs, 0.0f, 3.0f));
        encoder = new RecordingEncoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->Constructor(cs, 1.0f, 0.0f));
        encoder = new RecordingEncoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->Constructor(cs, -1.0f, 3.0f));
        encoder = new RecordingEncoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, encoder->Constructor(cs, 1.0f, -1.0f));
    }
    // An encoder without a charset is refused where java's is: the check of
    // the replacement needs a decoder of the charset to ask, and asking the
    // absent one is the null pointer java answers here.
    {
        AutoPtr<RecordingEncoder> encoder = new RecordingEncoder();
        EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, encoder->Constructor(nullptr, 1.0f, 3.0f));
    }
}

// The testDecodeCharBufferByteBuffer* family of CharsetDecoderTest: an
// unmappable step, a loop that answers an error, an input that runs out
// midway, and an input buffer that refuses to be written to.
TEST(CharsetDecoderTest, AnUnmappableStepIsRefusedSkippedOrReplaced)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));

    // REPORT: the step answers unmappable and keeps what it had written.
    {
        AutoPtr<RecordingDecoder> decoder = new RecordingDecoder();
        ASSERT_EQ(NOERROR, decoder->Constructor(cs));
        decoder->mLoopMode = "unmap";
        ASSERT_EQ(NOERROR, decoder->OnUnmappableCharacter(CodingErrorAction::GetREPORT()));
        AutoPtr<IByteBuffer> in = BytesOfHex("610162");
        AutoPtr<ICharBuffer> out = CharsOf(8);
        AutoPtr<ICoderResult> cr;
        ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, cr));
        Boolean unmappable = false;
        ASSERT_EQ(NOERROR, cr->IsUnmappable(unmappable));
        EXPECT_TRUE(unmappable);
        EXPECT_STREQ("a", WrittenIn(out).string());
    }
    // IGNORE, from an input buffer that is read-only: the byte is skipped,
    // the rest is written, and nothing ever writes into the input.
    {
        AutoPtr<RecordingDecoder> decoder = new RecordingDecoder();
        ASSERT_EQ(NOERROR, decoder->Constructor(cs));
        decoder->mLoopMode = "unmap";
        ASSERT_EQ(NOERROR, decoder->OnUnmappableCharacter(CodingErrorAction::GetIGNORE()));
        AutoPtr<IByteBuffer> writable = BytesOfHex("610162");
        AutoPtr<IByteBuffer> in;
        ASSERT_EQ(NOERROR, writable->AsReadOnlyBuffer(in));
        Boolean readOnly = false;
        ASSERT_EQ(NOERROR, IBuffer::Probe(in)->IsReadOnly(readOnly));
        EXPECT_TRUE(readOnly);
        AutoPtr<ICharBuffer> out = CharsOf(8);
        AutoPtr<ICoderResult> cr;
        ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, cr));
        Boolean underflow = false;
        ASSERT_EQ(NOERROR, cr->IsUnderflow(underflow));
        EXPECT_TRUE(underflow);
        EXPECT_STREQ("ab", WrittenIn(out).string());
    }
    // REPLACE: the replacement is written where the byte was.
    {
        AutoPtr<RecordingDecoder> decoder = new RecordingDecoder();
        ASSERT_EQ(NOERROR, decoder->Constructor(cs));
        decoder->mLoopMode = "unmap";
        ASSERT_EQ(NOERROR, decoder->ReplaceWith("%"));
        ASSERT_EQ(NOERROR, decoder->OnUnmappableCharacter(CodingErrorAction::GetREPLACE()));
        AutoPtr<IByteBuffer> in = BytesOfHex("610162");
        AutoPtr<ICharBuffer> out = CharsOf(8);
        AutoPtr<ICoderResult> cr;
        ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, cr));
        Boolean underflow = false;
        ASSERT_EQ(NOERROR, cr->IsUnderflow(underflow));
        EXPECT_TRUE(underflow);
        EXPECT_STREQ("a%b", WrittenIn(out).string());
    }
}

TEST(CharsetDecoderTest, ALoopThatAnswersAnErrorIsAMalfunction)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));
    AutoPtr<RecordingDecoder> decoder = new RecordingDecoder();
    ASSERT_EQ(NOERROR, decoder->Constructor(cs));
    decoder->mLoopMode = "malfunction";
    AutoPtr<IByteBuffer> in = BytesOfHex("610362");
    AutoPtr<ICharBuffer> out = CharsOf(8);
    AutoPtr<ICoderResult> cr;
    EXPECT_EQ(como::io::E_CODER_MALFUNCTION_ERROR, decoder->Decode(in, out, true, cr));
}

TEST(CharsetDecoderTest, AStepThatRunsOutMidwayWaitsThenAnswersMalformed)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);
    ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPORT()));
    // "a" and then the first byte of a three byte character that never comes.
    AutoPtr<IByteBuffer> in = BytesOfHex("61e0");
    AutoPtr<ICharBuffer> out = CharsOf(8);
    AutoPtr<ICoderResult> cr;
    // In the middle of the input the answer is to wait for the rest.
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, false, cr));
    Boolean underflow = false;
    ASSERT_EQ(NOERROR, cr->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);
    EXPECT_STREQ("a", WrittenIn(out).string());
    // At the end of the input the same byte is malformed.
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, cr));
    Boolean malformed = false;
    ASSERT_EQ(NOERROR, cr->IsMalformed(malformed));
    EXPECT_TRUE(malformed);
    // A loop that answers underflow with bytes still left is told so at the
    // end: what it left behind is malformed. That judgment is the driver's
    // own, not the ICU one above.
    {
        AutoPtr<ICharset> cs;
        ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));
        AutoPtr<RecordingDecoder> lazy = new RecordingDecoder();
        ASSERT_EQ(NOERROR, lazy->Constructor(cs));
        lazy->mLoopMode = "lazy";
        AutoPtr<IByteBuffer> lazyIn = BytesOfHex("e0");
        AutoPtr<ICharBuffer> lazyOut = CharsOf(8);
        AutoPtr<ICoderResult> lazyCr;
        ASSERT_EQ(NOERROR, lazy->Decode(lazyIn, lazyOut, true, lazyCr));
        Boolean lazyMalformed = false;
        ASSERT_EQ(NOERROR, lazyCr->IsMalformed(lazyMalformed));
        EXPECT_TRUE(lazyMalformed);
        Integer len = 0;
        ASSERT_EQ(NOERROR, lazyCr->GetLength(len));
        EXPECT_EQ(1, len);
    }
}

// The testDecodeFacadeIllegalState / testDecodeTrueIllegalState /
// testDecodeFalseIllegalState of CharsetDecoderTest: when a step may be
// taken after what.
TEST(CharsetDecoderTest, WhenAStepMayBeTakenAfterWhat)
{
    // The facade may be asked from anywhere: it starts by resetting.
    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("US-ASCII");
        AutoPtr<ICharBuffer> out = CharsOf(30);
        AutoPtr<ICoderResult> cr;
        // Just after a step that ended the input.
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        AutoPtr<ICharBuffer> facade;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), facade));
        ASSERT_TRUE(facade != nullptr);
        // Just after a flush.
        ASSERT_EQ(NOERROR, decoder->Reset());
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        ASSERT_EQ(NOERROR, decoder->Flush(out, cr));
        AutoPtr<ICharBuffer> again;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), again));
    }
    // A step that ends the input may follow a fresh decoder, a step that
    // ended it and a step that did not; only a flush is in the way.
    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("US-ASCII");
        AutoPtr<ICharBuffer> out = CharsOf(30);
        AutoPtr<ICoderResult> cr;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        ASSERT_EQ(NOERROR, decoder->Reset());
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        ASSERT_EQ(NOERROR, decoder->Reset());
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, false, cr));
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        ASSERT_EQ(NOERROR, decoder->Reset());
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        ASSERT_EQ(NOERROR, decoder->Flush(out, cr));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  decoder->Decode(BytesOfHex("6162"), out, true, cr));
    }
    // A step that does not end the input may follow a fresh decoder and
    // another such step; the facade, a step that ended it and a flush are
    // all in the way.
    {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("US-ASCII");
        AutoPtr<ICharBuffer> out = CharsOf(30);
        AutoPtr<ICoderResult> cr;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, false, cr));
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, false, cr));

        AutoPtr<ICharBuffer> facade;
        ASSERT_EQ(NOERROR, decoder->Reset());
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), facade));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  decoder->Decode(BytesOfHex("6162"), out, false, cr));

        ASSERT_EQ(NOERROR, decoder->Reset());
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  decoder->Decode(BytesOfHex("6162"), out, false, cr));

        ASSERT_EQ(NOERROR, decoder->Reset());
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("6162"), out, true, cr));
        ASSERT_EQ(NOERROR, decoder->Flush(out, cr));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  decoder->Decode(BytesOfHex("6162"), out, false, cr));
    }
}

TEST(CharsetEncoderTest, WhenAStepMayBeTakenAfterWhat)
{
    // The facade may be asked from anywhere: it starts by resetting.
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("US-ASCII");
        AutoPtr<IByteBuffer> out = ByteSpaceOf(30);
        AutoPtr<ICoderResult> cr;
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        AutoPtr<IByteBuffer> facade;
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), facade));
        ASSERT_TRUE(facade != nullptr);
        ASSERT_EQ(NOERROR, encoder->Reset());
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        ASSERT_EQ(NOERROR, encoder->Flush(out, cr));
        AutoPtr<IByteBuffer> again;
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), again));
    }
    // A step that ends the input may follow a fresh encoder, a step that
    // ended it and a step that did not; only a flush is in the way.
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("US-ASCII");
        AutoPtr<IByteBuffer> out = ByteSpaceOf(30);
        AutoPtr<ICoderResult> cr;
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        ASSERT_EQ(NOERROR, encoder->Reset());
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        ASSERT_EQ(NOERROR, encoder->Reset());
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, false, cr));
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        ASSERT_EQ(NOERROR, encoder->Reset());
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        ASSERT_EQ(NOERROR, encoder->Flush(out, cr));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  encoder->Encode(CharsOfText("ab"), out, true, cr));
    }
    // A step that does not end the input may follow a fresh encoder and
    // another such step; the facade, a step that ended it and a flush are
    // all in the way.
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("US-ASCII");
        AutoPtr<IByteBuffer> out = ByteSpaceOf(30);
        AutoPtr<ICoderResult> cr;
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, false, cr));
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, false, cr));

        AutoPtr<IByteBuffer> facade;
        ASSERT_EQ(NOERROR, encoder->Reset());
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), facade));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  encoder->Encode(CharsOfText("ab"), out, false, cr));

        ASSERT_EQ(NOERROR, encoder->Reset());
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  encoder->Encode(CharsOfText("ab"), out, false, cr));

        ASSERT_EQ(NOERROR, encoder->Reset());
        ASSERT_EQ(NOERROR, encoder->Encode(CharsOfText("ab"), out, true, cr));
        ASSERT_EQ(NOERROR, encoder->Flush(out, cr));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  encoder->Encode(CharsOfText("ab"), out, false, cr));
    }
}

TEST(CharsetEncoderTest, TheHooksOfAnEncoderOfOnesOwnAreCalledAsItIsDriven)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));
    AutoPtr<RecordingEncoder> encoder = new RecordingEncoder();
    ASSERT_EQ(NOERROR, encoder->Constructor(cs));

    Array<Byte> percent{'%'};
    ASSERT_EQ(NOERROR, encoder->ReplaceWith(percent));
    ASSERT_EQ(NOERROR, encoder->OnMalformedInput(CodingErrorAction::GetREPORT()));
    ASSERT_EQ(NOERROR, encoder->OnUnmappableCharacter(CodingErrorAction::GetIGNORE()));
    Array<Byte>* replacement = nullptr;
    ASSERT_EQ(NOERROR, encoder->GetReplacement(&replacement));
    ASSERT_TRUE(replacement != nullptr);
    Array<Byte> held = *replacement;
    delete replacement;
    EXPECT_EQ(std::string("25"), HexOf(held));
    AutoPtr<ICodingErrorAction> action;
    ASSERT_EQ(NOERROR, encoder->GetMalformedInputAction(action));
    EXPECT_EQ(CodingErrorAction::GetREPORT().Get(), action.Get());
    ASSERT_EQ(NOERROR, encoder->GetUnmappableCharacterAction(action));
    EXPECT_EQ(CodingErrorAction::GetIGNORE().Get(), action.Get());

    AutoPtr<ICharBuffer> in = CharsOfText("ab");
    AutoPtr<IByteBuffer> out = ByteSpaceOf(8);
    AutoPtr<ICoderResult> cr;
    ASSERT_EQ(NOERROR, encoder->Encode(in, out, true, cr));
    Boolean underflow = false;
    ASSERT_EQ(NOERROR, cr->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);
    // A step does not flip the buffer the way the whole encode does, so what
    // was written stands before the position.
    EXPECT_EQ(std::string("6162"), BytesWrittenIn(out));
    ASSERT_EQ(NOERROR, encoder->Flush(out, cr));
    ASSERT_EQ(NOERROR, encoder->Reset());
    // The leading R3f is the hook being handed the default replacement "?"
    // while the constructor sets it, which is what java's constructor does
    // through replaceWith as well.
    EXPECT_EQ(std::string("R3f;R25;Mi;Ui;l1;f;z;"), encoder->mLog);
}




//-------------------------------------------------------------------------
// testCanEncodechar, testCanEncodeCharSequence, test_canEncode_empty,
// test_canEncode_null, testCanEncodeIllegalState of CharsetEncoderTest.
//
// The truth here is Android's ojluni CharsetEncoder, not the desktop JDK 17:
// Android's canEncode(CharBuffer) throws an IllegalStateException while an
// encoding operation is in progress (`else if (state != ST_RESET)
// throwIllegalStateException(state, ST_CODING)`), and JDK 17 does not. This
// library is the counterpart of Android's class.
//-------------------------------------------------------------------------
TEST(CharsetEncoderTest, WhatCanBeEncodedAndWhatIsInAnIllegalState)
{
    // A fresh encoder may be asked about anything.
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("ISO-8859-1");
        ASSERT_TRUE(encoder != nullptr);
        Boolean canEncode = false;
        ASSERT_EQ(NOERROR, encoder->CanEncode((Char)'a', canEncode));
        EXPECT_TRUE(canEncode);
        // U+4E2D has no byte in ISO-8859-1.
        ASSERT_EQ(NOERROR, encoder->CanEncode((Char)0x4e2d, canEncode));
        EXPECT_FALSE(canEncode);
        // The empty sequence is encodable by definition.
        ASSERT_EQ(NOERROR, encoder->CanEncode(
                ICharSequence::Probe(CoreUtils::Box(String(""))), canEncode));
        EXPECT_TRUE(canEncode);
        // Nothing is not an empty sequence.
        EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
                  encoder->CanEncode((ICharSequence*)nullptr, canEncode));
    }

    // While an encoding operation is in progress the question is refused, and
    // it is refused whether the last step ended the input or not.
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
        ASSERT_TRUE(encoder != nullptr);
        AutoPtr<IByteBuffer> out = ByteSpaceOf(30);
        AutoPtr<ICharBuffer> in = CharsOfText("abc");
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, encoder->Encode(in, out, false, result));
        Boolean canEncode = true;
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  encoder->CanEncode((Char)'a', canEncode));

        ASSERT_EQ(NOERROR, encoder->Reset());
        RewindOf(IBuffer::Probe(in));
        ClearOf(IBuffer::Probe(out));
        ASSERT_EQ(NOERROR, encoder->Encode(in, out, true, result));
        EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
                  encoder->CanEncode((Char)'a', canEncode));
    }

    // After a flush the question is answered again, because a flush that
    // completed puts the encoder back where a new run may start.
    {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
        ASSERT_TRUE(encoder != nullptr);
        AutoPtr<IByteBuffer> out = ByteSpaceOf(30);
        AutoPtr<ICharBuffer> in = CharsOfText("abc");
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, encoder->Encode(in, out, true, result));
        ClearOf(IBuffer::Probe(out));
        ASSERT_EQ(NOERROR, encoder->Flush(out, result));
        Boolean canEncode = false;
        ASSERT_EQ(NOERROR, encoder->CanEncode((Char)'a', canEncode));
        EXPECT_TRUE(canEncode);
    }
}

// A code point above the basic plane is one Char here, and two code units to
// ICU: what it is written as (four bytes in UTF-8) and read back as, and the
// same the other way round. java spells it as two chars (a surrogate pair),
// which is the one place the two answers differ by design.
//
// Source: harmony-tests .../java/nio/charset/UTF8CharsetDecoderTest.java and
// UTFCharsetDecoderTest.java, which test the basic plane only; what is asked
// here is the rest of the range.
TEST(CharsetDecoderTest, ACodePointAboveThePlaneIsOneChar)
{
    // U+1D11E is f0 9d 84 9e in UTF-8.
    AutoPtr<ICharBuffer> out = DecodedBy("UTF-8", "f09d849e");
    ASSERT_TRUE(out != nullptr);
    String answered = CharsLeftIn(out);
    ASSERT_EQ(1, answered.GetLength());
    EXPECT_EQ((unsigned int)0x1d11e, (unsigned int)answered.GetChar(0));

    // And it is written back as the same four bytes.
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);
    AutoPtr<ICharBuffer> in = CharsOfText("\xf0\x9d\x84\x9e");
    ASSERT_TRUE(in != nullptr);
    AutoPtr<IByteBuffer> encoded;
    ASSERT_EQ(NOERROR, encoder->Encode(in, encoded));
    ASSERT_TRUE(encoded != nullptr);
    EXPECT_EQ(std::string("f09d849e"), HexOfBytes(encoded));

    // A text of nothing but those, decoded through a buffer that holds one
    // char at a time: every step delivers one char and the chars arrive in
    // order and once - what did not fit is kept by the decoder, not dropped.
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
    AutoPtr<ICharsetDecoder> decoder;
    ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));
    AutoPtr<IByteBuffer> many = BytesOfHex("f09d849ef09d849ef09d849e");
    const Integer COUNT = 3;
    for (Integer i = 0; i < COUNT; i++) {
        AutoPtr<ICharBuffer> one = CharsOf(1);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, decoder->Decode(many, one, true, result));
        Boolean underflow = false;
        result->IsUnderflow(underflow);
        // A one char buffer cannot hold more than one of them, so every step
        // but the last is told the buffer is full.
        EXPECT_EQ(i + 1 == COUNT, underflow) << i;
        String got = WrittenIn(one);
        ASSERT_EQ(1, got.GetLength()) << i;
        EXPECT_EQ((unsigned int)0x1d11e, (unsigned int)got.GetChar(0)) << i;
    }
    EXPECT_EQ(0, RemainingOf(IBuffer::Probe(many)));
}

// testConstants, testIsError, testIsMalformed, testIsUnmappable, testIsOverflow,
// testIsUnderflow, testLength, testThrowException, testToString of
// CoderResultTest, asked of the results a decoder and an encoder hand back.
//
// The two that carry no length (UNDERFLOW and OVERFLOW) answer no length at
// all - java's CoderResult.length() throws UnsupportedOperationException for
// them - and each of the four kinds answers its own exception when asked to
// throw one.
TEST(CharsetDecoderTest, WhatAResultSaysAboutItself)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
    AutoPtr<ICharsetDecoder> decoder;
    ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));

    // Underflow: the two empty bytes.
    {
        AutoPtr<ICharBuffer> out = CharsOf(10);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex(""), out, false, result));
        ASSERT_TRUE(result != nullptr);
        Boolean underflow = false, overflow = true, malformed = true, unmappable = true;
        Boolean error = true;
        ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
        ASSERT_EQ(NOERROR, result->IsOverflow(overflow));
        ASSERT_EQ(NOERROR, result->IsMalformed(malformed));
        ASSERT_EQ(NOERROR, result->IsUnmappable(unmappable));
        ASSERT_EQ(NOERROR, result->IsError(error));
        EXPECT_TRUE(underflow);
        EXPECT_FALSE(overflow);
        EXPECT_FALSE(malformed);
        EXPECT_FALSE(unmappable);
        EXPECT_FALSE(error);
        // No length is a length of nothing to answer.
        Integer length = -1;
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, result->GetLength(length));
        String text;
        ASSERT_EQ(NOERROR, IObject::Probe(result)->ToString(text));
        EXPECT_STREQ("UNDERFLOW", text.string());
    }

    // A malformed byte in the middle: one byte is what it is about.
    {
        ASSERT_EQ(NOERROR, decoder->Reset());
        ASSERT_EQ(NOERROR, decoder->OnMalformedInput(CodingErrorAction::GetREPORT()));
        AutoPtr<ICharBuffer> out = CharsOf(10);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("61c062"), out, false, result));
        ASSERT_TRUE(result != nullptr);
        Boolean malformed = false, error = false;
        ASSERT_EQ(NOERROR, result->IsMalformed(malformed));
        ASSERT_EQ(NOERROR, result->IsError(error));
        EXPECT_TRUE(malformed);
        EXPECT_TRUE(error);
        Integer length = -1;
        ASSERT_EQ(NOERROR, result->GetLength(length));
        EXPECT_EQ(1, length);
        String text;
        ASSERT_EQ(NOERROR, IObject::Probe(result)->ToString(text));
        EXPECT_STREQ("MALFORMED[1]", text.string());
        EXPECT_EQ(E_MALFORMED_INPUT_EXCEPTION, result->ThrowException());
    }

    // A tail that stops in the middle of a char, with the end of the input
    // declared: the bytes that are there are what it is about (java answers
    // MALFORMED[2] for this one).
    {
        ASSERT_EQ(NOERROR, decoder->Reset());
        AutoPtr<ICharBuffer> out = CharsOf(10);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, decoder->Decode(BytesOfHex("e4b8"), out, true, result));
        ASSERT_TRUE(result != nullptr);
        Boolean malformed = false;
        ASSERT_EQ(NOERROR, result->IsMalformed(malformed));
        EXPECT_TRUE(malformed);
        Integer length = -1;
        ASSERT_EQ(NOERROR, result->GetLength(length));
        EXPECT_EQ(2, length);
    }

    // An unmappable char: one char is what it is about.
    {
        AutoPtr<ICharset> latin;
        ASSERT_EQ(NOERROR, CharsetFactory::ForName("ISO-8859-1", latin));
        AutoPtr<ICharsetEncoder> encoder;
        ASSERT_EQ(NOERROR, latin->NewEncoder(encoder));
        ASSERT_EQ(NOERROR, encoder->OnUnmappableCharacter(CodingErrorAction::GetREPORT()));
        AutoPtr<ICharBuffer> in = CharsOfText("\xe4\xb8\xad");
        AutoPtr<IByteBuffer> out = ByteSpaceOf(10);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, encoder->Encode(in, out, false, result));
        ASSERT_TRUE(result != nullptr);
        Boolean unmappable = false;
        ASSERT_EQ(NOERROR, result->IsUnmappable(unmappable));
        EXPECT_TRUE(unmappable);
        Integer length = -1;
        ASSERT_EQ(NOERROR, result->GetLength(length));
        EXPECT_EQ(1, length);
        EXPECT_EQ(como::io::E_UNMAPPABLE_CHARACTER_EXCEPTION, result->ThrowException());
    }
}





// Encoding a text that holds a code point above the basic plane through
// buffers too small for it: a four byte char may be handed out in pieces (ICU
// keeps the rest of it between calls), so what is asked here is that the pieces
// put together are the whole encoding, with nothing lost and nothing written
// twice. It is the encoding side of what ACodePointAboveThePlaneIsOneChar asks
// of the decoder.
TEST(CharsetEncoderTest, ACodePointAboveThePlaneComesOutWholeThroughSmallBuffers)
{
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);

    // "a", U+1D11E (four bytes), "b", written through buffers of 1, 3 and 2
    // bytes in turn.
    AutoPtr<ICharBuffer> in = CharsOfText("a" "\xf0\x9d\x84\x9e" "b");
    ASSERT_TRUE(in != nullptr);
    static const Integer ROOMS[] = { 1, 3, 2 };
    std::string allHex;
    Integer rounds = 0;
    Boolean lastWasUnderflow = false;

    for (;;) {
        AutoPtr<IByteBuffer> out = ByteSpaceOf(ROOMS[rounds % 3]);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, encoder->Encode(in, out, false, result));
        ASSERT_TRUE(result != nullptr);
        Boolean overflow = false, underflow = false;
        ASSERT_EQ(NOERROR, result->IsOverflow(overflow));
        ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
        ASSERT_EQ(NOERROR, IBuffer::Probe(out)->Flip());
        allHex += HexOfBytes(out);
        rounds++;
        ASSERT_LT(rounds, 40) << "no progress: " << allHex;
        if (underflow) {
            lastWasUnderflow = true;
            break;
        }
        ASSERT_TRUE(overflow) << "round " << rounds;
    }

    EXPECT_TRUE(lastWasUnderflow);
    EXPECT_EQ(std::string("61" "f09d849e" "62"), allHex);
    EXPECT_EQ(3, PositionOf(IBuffer::Probe(in)));

    // The last of the input declared, with one byte of room: what is left of
    // the char comes out and the result is the underflow of a finished run.
    AutoPtr<ICharBuffer> tail = CharsOfText("\xf0\x9d\x84\x9e");
    ASSERT_TRUE(tail != nullptr);
    std::string tailHex;
    for (Integer i = 0;  i < 10;  i++) {
        AutoPtr<IByteBuffer> out = ByteSpaceOf(1);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, encoder->Encode(tail, out, true, result));
        ASSERT_EQ(NOERROR, IBuffer::Probe(out)->Flip());
        tailHex += HexOfBytes(out);
        Boolean underflow = false;
        ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
        if (underflow) {
            break;
        }
    }
    EXPECT_EQ(std::string("f09d849e"), tailHex);
}

// testDecodeByteBufferCharBufferReadOnly of CharsetDecoderTest: a result may
// not be written through a buffer that refuses writing. Java answers a
// ReadOnlyBufferException; here the buffer refuses the write and the answer is
// the refusal, not a crash and not a silent success.
TEST(CharsetDecoderTest, AReadOnlyResultIsRefusedRatherThanWrittenThrough)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
    AutoPtr<ICharsetDecoder> decoder;
    ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));

    AutoPtr<ICharBuffer> plain = CharsOf(8);
    ASSERT_TRUE(plain != nullptr);
    AutoPtr<ICharBuffer> readOnly;
    ASSERT_EQ(NOERROR, plain->AsReadOnlyBuffer(readOnly));
    ASSERT_TRUE(readOnly != nullptr);
    Boolean readOnly2 = false;
    ASSERT_EQ(NOERROR, IBuffer::Probe(readOnly)->IsReadOnly(readOnly2));
    EXPECT_TRUE(readOnly2);

    AutoPtr<IByteBuffer> in = BytesOfHex("616263");
    AutoPtr<ICoderResult> result;
    ECode ec = decoder->Decode(in, readOnly.Get(), false, result);
    EXPECT_TRUE(FAILED(ec)) << "a read only buffer took a write";
}



// The encoding side of the same question: a byte buffer that refuses writing
// takes no bytes, and says so.
TEST(CharsetEncoderTest, AReadOnlyResultIsRefusedRatherThanWrittenThrough)
{
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("UTF-8");
    ASSERT_TRUE(encoder != nullptr);
    AutoPtr<IByteBuffer> plain = ByteSpaceOf(16);
    ASSERT_TRUE(plain != nullptr);
    AutoPtr<IByteBuffer> readOnly;
    ASSERT_EQ(NOERROR, plain->AsReadOnlyBuffer(readOnly));
    ASSERT_TRUE(readOnly != nullptr);

    AutoPtr<ICharBuffer> in = CharsOfText("abc");
    AutoPtr<ICoderResult> result;
    EXPECT_EQ(como::io::E_READ_ONLY_BUFFER_EXCEPTION,
              encoder->Encode(in, readOnly.Get(), false, result));

    AutoPtr<IByteBuffer> readOnlyForFlush;
    ASSERT_EQ(NOERROR, plain->AsReadOnlyBuffer(readOnlyForFlush));
    ASSERT_EQ(NOERROR, encoder->Reset());
    EXPECT_EQ(como::io::E_READ_ONLY_BUFFER_EXCEPTION, encoder->Flush(readOnlyForFlush.Get(), result));
}




// Decoding a text of chars above the plane through buffers that hold one char
// at a time: every step either hands over one char or asks for a bigger buffer,
// and the chars put together are the whole text. A code point is one Char here,
// so one char of room is enough for it - the step that overflows is the one
// that finds the next one already waiting.
TEST(CharsetDecoderTest, ACodePointAboveThePlaneComesOutWholeThroughSmallBuffers)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
    AutoPtr<ICharsetDecoder> decoder;
    ASSERT_EQ(NOERROR, cs->NewDecoder(decoder));

    AutoPtr<IByteBuffer> in = BytesOfHex("f09d849e" "f09d849e" "f09d849e");
    ASSERT_TRUE(in != nullptr);
    std::string got;
    std::string allHex;
    for (Integer round = 0;  round < 10;  round++) {
        AutoPtr<ICharBuffer> one = CharsOf(1);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, decoder->Decode(in, one.Get(), false, result));
        ASSERT_TRUE(result != nullptr);
        Integer position = 0;
        ASSERT_EQ(NOERROR, IBuffer::Probe(one)->GetPosition(position));
        if (position > 0) {
            String piece;
            ASSERT_EQ(NOERROR, one->ToString(0, position, piece));
            // A code point needs more than the two bytes a %04x of a Char
            // would write into a three byte buffer.
            char digits[16];
            for (Integer i = 0;  i < piece.GetLength();  i++) {
                snprintf(digits, sizeof(digits), "%04x", (unsigned int)piece.GetChar(i));
                allHex += digits;
            }
        }
        Boolean underflow = false, overflow = false;
        ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
        ASSERT_EQ(NOERROR, result->IsOverflow(overflow));
        if (underflow) {
            break;
        }
        ASSERT_TRUE(overflow) << "round " << round;
    }
    // Three of U+1D11E.
    EXPECT_EQ(std::string("1d11e1d11e1d11e"), allHex);
    Integer left = -1;
    ASSERT_EQ(NOERROR, IBuffer::Probe(in)->Remaining(left));
    EXPECT_EQ(0, left);
}


//-------------------------------------------------------------------------
// B292: the three places this tree answers differently from the desktop JDK,
// with the answer Android gives. Every one of them was checked against
// Android's own sources, and each is deliberate: what is pinned here is the
// difference itself, so that a later pass does not "correct" one of them.
//-------------------------------------------------------------------------

namespace {

Integer B292PositionOf(IBuffer* buffer)
{
    Integer position = -1;
    buffer->GetPosition(position);
    return position;
}

Integer B292RemainingOf(IBuffer* buffer)
{
    Integer remaining = -1;
    buffer->Remaining(remaining);
    return remaining;
}

std::string B292CharsIn(ICharBuffer* cb)
{
    std::string out;
    Integer written = B292PositionOf(IBuffer::Probe(cb));
    for (Integer i = 0; i < written; i++) {
        Char c = 0;
        cb->Get(i, c);
        char digits[16];
        snprintf(digits, sizeof(digits), "%04x", (unsigned int)c);
        out += digits;
    }
    return out;
}

} // anonymous namespace

// Android answers the average as (maxCharSize + minCharSize) / 2
// (libcore/luni/src/main/native/libcore_icu_NativeConverter.cpp,
// NativeConverter_getAveBytesPerChar), which for UTF-8 is (3 + 1) / 2 = 2.0
// and not the 1.1 the desktop JDK's UTF_8.Encoder passes. What is asked here
// is the Android number.
TEST(CharsetEncoderTest, TheAverageIsTheOneTheConverterAnswers)
{
    struct EncoderCase {
        const char* name;
        Float max;
        Float average;
    };
    static const EncoderCase CASES[] = {
        { "UTF-8",    3.0f, 2.0f },
        { "US-ASCII", 1.0f, 1.0f },
        { "UTF-16LE", 2.0f, 2.0f },
    };
    for (Integer i = 0;  i < 3;  i++) {
        const EncoderCase& one = CASES[i];
        SCOPED_TRACE(one.name);
        AutoPtr<ICharsetEncoder> encoder = EncoderOf(one.name);
        ASSERT_TRUE(encoder != nullptr);

        Float max = 0;
        ASSERT_EQ(NOERROR, encoder->GetMaxBytesPerChar(max));
        EXPECT_FLOAT_EQ(one.max, max);

        Float average = 0;
        ASSERT_EQ(NOERROR, encoder->GetAverageBytesPerChar(average));
        EXPECT_FLOAT_EQ(one.average, average);
    }
}

// A Char of this tree is a code point, so the converter is given two UTF-16
// units for every char the caller has room for (one code point above the
// basic plane is two units and one char). A step therefore reads more input
// than it hands over and keeps the rest of the chars for the next step, which
// is what an OVERFLOW says: the input position is the end of what was read,
// not the first byte that was not turned into a char. java, whose char is a
// UTF-16 unit, leaves the position at the byte it stopped before.
//
// What a caller relies on either way is that the chars arrive in order and
// once, which is the second half of what is asked here.
TEST(CharsetDecoderTest, TheInputIsReadBeforeWhatItHoldsIsHandedOver)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);

    AutoPtr<IByteBuffer> in = BytesOfHex("61626364");
    AutoPtr<ICharBuffer> out = CharsOf(2);
    AutoPtr<ICoderResult> result;
    ASSERT_EQ(NOERROR, decoder->Decode(in, out.Get(), false, result));

    Boolean overflow = false;
    ASSERT_EQ(NOERROR, result->IsOverflow(overflow));
    EXPECT_TRUE(overflow);
    EXPECT_STREQ("00610062", B292CharsIn(out).c_str());
    // All four bytes were read, though only two chars were handed over.
    EXPECT_EQ(0, B292RemainingOf(IBuffer::Probe(in)));

    // The rest arrives on the next step, from what was kept and not from the
    // input again.
    IBuffer::Probe(out)->Clear();
    AutoPtr<ICoderResult> next;
    ASSERT_EQ(NOERROR, decoder->Decode(in, out.Get(), false, next));
    Boolean underflow = false;
    ASSERT_EQ(NOERROR, next->IsUnderflow(underflow));
    EXPECT_TRUE(underflow);
    EXPECT_STREQ("00630064", B292CharsIn(out).c_str());
    EXPECT_EQ(0, B292RemainingOf(IBuffer::Probe(in)));
}

// The malformed bytes are read and counted before the result is answered:
// what the position says is the end of them, and the length says how many
// there were. java leaves the position at the first of them and leaves the
// skipping to the caller; Android's native decoder writes the position back
// the same way this tree does (a delta, in
// libcore_icu_NativeConverter.cpp, NativeConverter_decode).
TEST(CharsetDecoderTest, AMalformedByteIsBehindThePositionThatIsAnswered)
{
    struct MalformedCase {
        const char* bytes;
        Integer length;
        Integer position;
    };
    static const MalformedCase CASES[] = {
        { "ff",            1, 1 },
        { "e4b8",          2, 2 },
        { "4142ff43",      1, 3 },
    };
    for (Integer i = 0;  i < 3;  i++) {
        const MalformedCase& one = CASES[i];
        SCOPED_TRACE(one.bytes);
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
        ASSERT_TRUE(decoder != nullptr);
        AutoPtr<IByteBuffer> in = BytesOfHex(one.bytes);
        AutoPtr<ICharBuffer> out = CharsOf(16);
        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, decoder->Decode(in, out.Get(), true, result));

        Boolean malformed = false;
        ASSERT_EQ(NOERROR, result->IsMalformed(malformed));
        EXPECT_TRUE(malformed);

        Integer length = -1;
        ASSERT_EQ(NOERROR, result->GetLength(length));
        EXPECT_EQ(one.length, length);
        EXPECT_EQ(one.position, B292PositionOf(IBuffer::Probe(in)));
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// testCharsetDecoder / testCharsetEncoderCharsetfloatfloat of the harmony
// tests: what a working is made with, and what it refuses to be made with.
// The truth is Android's ojluni CharsetDecoder.java and CharsetEncoder.java.
//-------------------------------------------------------------------------

TEST(CharsetDecoderTest, WhatADecoderIsMadeWith)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));

    AutoPtr<RecordingDecoder> decoder = new RecordingDecoder();
    ASSERT_EQ(NOERROR, decoder->Constructor(cs, 1.0f, 3.0f));
    AutoPtr<ICharset> asked;
    ASSERT_EQ(NOERROR, decoder->GetCharset(asked));
    EXPECT_EQ(cs.Get(), asked.Get());
    Float average = -1.0f, most = -1.0f;
    ASSERT_EQ(NOERROR, decoder->GetAverageCharsPerByte(average));
    EXPECT_EQ(1.0f, average);
    ASSERT_EQ(NOERROR, decoder->GetMaxCharsPerByte(most));
    EXPECT_EQ(3.0f, most);
    // A decoder starts out replacing with one U+FFFD.
    String replacement;
    ASSERT_EQ(NOERROR, decoder->GetReplacement(replacement));
    ASSERT_EQ(1, replacement.GetLength());
    EXPECT_EQ((Char)0xFFFD, replacement.GetChar(0));

    // java takes a decoder that names no charset at all: nothing a decoder
    // does at this point needs one (the encoder below does not).
    AutoPtr<RecordingDecoder> none = new RecordingDecoder();
    ASSERT_EQ(NOERROR, none->Constructor(nullptr, 1.0f, 3.0f));
    AutoPtr<ICharset> noCharset;
    ASSERT_EQ(NOERROR, none->GetCharset(noCharset));
    EXPECT_TRUE(noCharset == nullptr);

    // Zero and negative values are refused, and so is an average above the
    // maximum - the last one was missing until it was asked for (B176).
    struct Refused { Float mAverage; Float mMost; };
    for (const Refused& one : { Refused{0.0f, 3.0f}, Refused{1.0f, 0.0f},
            Refused{-1.0f, 3.0f}, Refused{1.0f, -1.0f}, Refused{3.0f, 1.0f} }) {
        AutoPtr<RecordingDecoder> bad = new RecordingDecoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                bad->Constructor(cs, one.mAverage, one.mMost))
                << one.mAverage << " / " << one.mMost;
    }
}

TEST(CharsetEncoderTest, WhatAnEncoderIsMadeWith)
{
    AutoPtr<ICharset> cs;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("US-ASCII", cs));

    AutoPtr<RecordingEncoder> encoder = new RecordingEncoder();
    ASSERT_EQ(NOERROR, encoder->Constructor(cs, 1.0f, 3.0f));
    AutoPtr<ICharset> asked;
    ASSERT_EQ(NOERROR, encoder->GetCharset(asked));
    EXPECT_EQ(cs.Get(), asked.Get());
    Float average = -1.0f, most = -1.0f;
    ASSERT_EQ(NOERROR, encoder->GetAverageBytesPerChar(average));
    EXPECT_EQ(1.0f, average);
    ASSERT_EQ(NOERROR, encoder->GetMaxBytesPerChar(most));
    EXPECT_EQ(3.0f, most);

    // Unlike a decoder, an encoder that names no charset is refused: what it
    // replaces with is checked as it is made, and a working of no charset
    // has no decoder to check it with (java answers the same NPE).
    AutoPtr<RecordingEncoder> none = new RecordingEncoder();
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, none->Constructor(nullptr, 1.0f, 3.0f));

    struct Refused { Float mAverage; Float mMost; };
    for (const Refused& one : { Refused{0.0f, 3.0f}, Refused{1.0f, 0.0f},
            Refused{-1.0f, 3.0f}, Refused{1.0f, -1.0f}, Refused{3.0f, 1.0f} }) {
        AutoPtr<RecordingEncoder> bad = new RecordingEncoder();
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                bad->Constructor(cs, one.mAverage, one.mMost))
                << one.mAverage << " / " << one.mMost;
    }
}

//-------------------------------------------------------------------------
// testDecodeCharBufferByteBuffer*Exception and
// testEncodeCharBufferByteBuffer*Exception of the harmony tests: a working
// is not allowed to write into a buffer that does not take writes. The
// harmony helper only asks that a RuntimeException comes out; java's answer
// is ReadOnlyBufferException, and this tree has the code that stands for it.
//-------------------------------------------------------------------------

TEST(CharsetDecoderTest, ADecoderRefusesToWriteIntoAReadOnlyBuffer)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("US-ASCII");
    ASSERT_TRUE(decoder != nullptr);
    AutoPtr<ICharBuffer> writable = CharsOf(8);
    ASSERT_TRUE(writable != nullptr);
    AutoPtr<ICharBuffer> readOnly;
    ASSERT_EQ(NOERROR, writable->AsReadOnlyBuffer(readOnly));
    ASSERT_TRUE(readOnly != nullptr);

    AutoPtr<IByteBuffer> in = BytesOfHex("6162");
    AutoPtr<ICoderResult> result;
    // A step into a buffer that takes no writes is refused before anything
    // is read, so the working is still where it was afterwards.
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION,
            decoder->Decode(in, readOnly.Get(), true, result));

    // And the same for the flush, once a step has been taken into a buffer
    // that does take them.
    ASSERT_EQ(NOERROR, decoder->Decode(in, writable.Get(), true, result));
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, decoder->Flush(readOnly.Get(), result));
}

TEST(CharsetEncoderTest, AnEncoderRefusesToWriteIntoAReadOnlyBuffer)
{
    AutoPtr<ICharsetEncoder> encoder = EncoderOf("US-ASCII");
    ASSERT_TRUE(encoder != nullptr);
    AutoPtr<IByteBuffer> writable = ByteSpaceOf(8);
    ASSERT_TRUE(writable != nullptr);
    AutoPtr<IByteBuffer> readOnly;
    ASSERT_EQ(NOERROR, writable->AsReadOnlyBuffer(readOnly));
    ASSERT_TRUE(readOnly != nullptr);

    AutoPtr<ICharBuffer> in = CharsOfText("ab");
    AutoPtr<ICoderResult> result;
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION,
            encoder->Encode(in, readOnly.Get(), true, result));

    ASSERT_EQ(NOERROR, encoder->Encode(in, writable.Get(), true, result));
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, encoder->Flush(readOnly.Get(), result));
}

//---- B192: a charset that breaks its contract is refused, not read through
//
// The String constructor that is not inlined asks the charset itself to
// turn the bytes into text. A charset that answers success without saying
// where the text stands, or one that refuses, used to be read past: the
// error was dropped and the buffer that was not there was asked for its
// length, which is how a crash is made of a failure.

namespace {

class StubCharset
    : public como::io::charset::Charset
{
public:
    COMO_INTERFACE_DECL();

    StubCharset(
        /* [in] */ Boolean answersNothing,
        /* [in] */ ECode answer)
        : mAnswersNothing(answersNothing)
        , mAnswer(answer)
    {}

    ECode Constructor()
    {
        Array<String> noAliases(0);
        return como::io::charset::Charset::Constructor(String("X-STUB"), noAliases);
    }

    ECode Decode(
        /* [in] */ IByteBuffer* bb,
        /* [out] */ AutoPtr<ICharBuffer>& cb) override
    {
        if (mAnswersNothing) {
            cb = nullptr;
            return NOERROR;
        }
        return mAnswer;
    }

    // The base leaves these three to the charsets that stand on it, the way
    // java keeps contains/newDecoder/newEncoder abstract and gives canEncode
    // a body. This one has no converter of its own, so the two asks go to a
    // real charset - and per the contract they are answered, never refused.
    ECode Contains(
        /* [in] */ ICharset* cs,
        /* [out] */ Boolean& contains) override
    {
        contains = false;
        return NOERROR;
    }

    ECode NewDecoder(
        /* [out] */ AutoPtr<ICharsetDecoder>& decoder) override
    {
        AutoPtr<ICharset> utf8;
        FAIL_RETURN(CharsetFactory::ForName(String("UTF-8"), utf8));
        return utf8->NewDecoder(decoder);
    }

    ECode NewEncoder(
        /* [out] */ AutoPtr<ICharsetEncoder>& encoder) override
    {
        AutoPtr<ICharset> utf8;
        FAIL_RETURN(CharsetFactory::ForName(String("UTF-8"), utf8));
        return utf8->NewEncoder(encoder);
    }

private:
    Boolean mAnswersNothing;
    ECode mAnswer;
};

COMO_INTERFACE_IMPL_1(StubCharset, como::io::charset::Charset, ICharset);

}  // namespace

TEST(CharsetTest, ACharsetThatAnswersNoBufferIsRefusedNotReadThrough)
{
    // The name is none of the three the String constructor inlines, so the
    // ask goes the way of the charset itself.
    StubCharset* stub = new StubCharset(true, NOERROR);
    ASSERT_EQ(NOERROR, stub->Constructor());
    AutoPtr<ICharset> asCharset = static_cast<ICharset*>(stub);
    ASSERT_TRUE(nullptr != asCharset.Get());

    Array<Byte> bytes(4);
    String str;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            StringFactory::NewStringFromBytes(bytes, 0, bytes.GetLength(),
                    asCharset.Get(), &str));
}

TEST(CharsetTest, WhatACharsetThatRefusesAnswersComesBack)
{
    StubCharset* stub = new StubCharset(false, E_IO_EXCEPTION);
    ASSERT_EQ(NOERROR, stub->Constructor());
    AutoPtr<ICharset> asCharset = static_cast<ICharset*>(stub);
    ASSERT_TRUE(nullptr != asCharset.Get());

    Array<Byte> bytes(4);
    String str;
    EXPECT_EQ(E_IO_EXCEPTION,
            StringFactory::NewStringFromBytes(bytes, 0, bytes.GetLength(),
                    asCharset.Get(), &str));
}

/**
 * Bytes that are not text at all, given to the decoders of seven charsets:
 * whatever comes of it, the answer is a text or a refusal. Nothing may crash,
 * nothing may hang, and a text that is answered may not hold more characters
 * than the bytes could carry - a decoder does not make characters out of thin
 * air (UTF-8 carries at most one character per byte, the sixteen bit charsets
 * one per two bytes, and a replacement character stands for at least one byte
 * it replaces).
 *
 * The seed is a fixed one and printed, so a run that finds something can be
 * run again with CHARSET_FUZZ_SEED; the sweep that found nothing is the same
 * number run over and over.
 */
TEST(CharsetCoderFuzz, RandomBytesGivenToADecoderAreEitherReadOrRefused)
{
    unsigned long long seed = 0x5EEDC0DEULL;
    const char* asked = ::getenv("CHARSET_FUZZ_SEED");
    if (nullptr != asked) {
        seed = ::strtoull(asked, nullptr, 10);
    }
    printf("CharsetCoderFuzz seed = %llu (CHARSET_FUZZ_SEED to run it again)\n", seed);
    std::mt19937_64 random(seed);

    struct Kind {
        const char* name;
        Integer bytesPerChar;
    };
    static const Kind KINDS[] = {
        { "UTF-8", 1 }, { "UTF-16", 2 }, { "UTF-16LE", 2 }, { "UTF-16BE", 2 },
        { "GB18030", 1 }, { "ISO-8859-1", 1 }, { "US-ASCII", 1 }
    };

    for (const Kind& kind : KINDS) {
        AutoPtr<ICharsetDecoder> decoder = DecoderOf(kind.name);
        ASSERT_TRUE(decoder != nullptr) << kind.name;
        for (Integer round = 0;  round < 200;  round++) {
            Integer length = (Integer)(random() % 65);
            Array<Byte> bytes(length);
            for (Integer i = 0;  i < length;  i++) {
                bytes[i] = (Byte)(random() & 0xFF);
            }
            AutoPtr<IByteBuffer> in;
            ASSERT_EQ(NOERROR, ByteBufferFactory::Wrap(bytes, &in)) << kind.name;

            AutoPtr<ICharBuffer> out;
            ECode ec = decoder->Decode(in, out);
            /**
             * A refusal may come with the text read up to the byte it refused
             * (the whole decode builds its buffer first and hands the refusal
             * back through the answer of the call), so what is asked of a
             * refusal is only that a text, if there is one, still obeys the
             * bound below - not that there is none.
             */
            if (FAILED(ec) && (nullptr == out)) {
                continue;
            }
            ASSERT_TRUE(out != nullptr) << kind.name << " round " << round
                                        << " (ec=0x" << std::hex << ec << ")";
            Integer chars = CharsLeftIn(out).GetLength();
            EXPECT_LE(chars * kind.bytesPerChar, length + kind.bytesPerChar)
                << kind.name << " round " << round << ": " << chars
                << " characters out of " << length << " bytes";
        }
    }
}

/**
 * The other direction: characters that are text given to the encoders of the
 * same seven charsets. What is asked is that the answer is bytes or a refusal,
 * and that the bytes it answers are no more than the character could take (six
 * at the very most, for the GB18030 sequences), and that reading them back
 * with the decoder of the same charset does not crash.
 */
TEST(CharsetCoderFuzz, RandomTextGivenToAnEncoderIsEitherWrittenOrRefused)
{
    unsigned long long seed = 0x5EEDF00DULL;
    const char* asked = ::getenv("CHARSET_FUZZ_SEED");
    if (nullptr != asked) {
        seed = ::strtoull(asked, nullptr, 10) + 1;
    }
    printf("CharsetCoderFuzz encode seed = %llu (CHARSET_FUZZ_SEED to run it again)\n", seed);
    std::mt19937_64 random(seed);

    static const char* NAMES[] = {
        "UTF-8", "UTF-16", "UTF-16LE", "UTF-16BE", "GB18030", "ISO-8859-1", "US-ASCII"
    };

    for (const char* name : NAMES) {
        AutoPtr<ICharsetEncoder> encoder = EncoderOf(name);
        ASSERT_TRUE(encoder != nullptr) << name;
        AutoPtr<ICharsetDecoder> decoder = DecoderOf(name);
        ASSERT_TRUE(decoder != nullptr) << name;

        for (Integer round = 0;  round < 200;  round++) {
            Integer length = (Integer)(random() % 33);
            // Characters a text can hold: below the surrogate range and above
            // it, but never a lone surrogate (that is not a character).
            Array<Char> chars(length);
            for (Integer i = 0;  i < length;  i++) {
                unsigned value = (unsigned)(random() % 0x10FFFF);
                if ((value >= 0xD800) && (value <= 0xDFFF)) {
                    value = 0x20;
                }
                chars[i] = (Char)value;
            }
            AutoPtr<ICharBuffer> cb;
            ASSERT_EQ(NOERROR, CharBufferFactory::Wrap(chars, &cb)) << name;

            AutoPtr<IByteBuffer> out;
            ECode ec = encoder->Encode(cb, out);
            if (FAILED(ec)) {
                continue;
            }
            ASSERT_TRUE(out != nullptr) << name << " round " << round;
            Integer written = RemainingOf(IBuffer::Probe(out));
            EXPECT_LE(written, length * 6 + 8)
                << name << " round " << round << ": " << written
                << " bytes out of " << length << " characters";

            // What was written, read back: bytes or a refusal, never a crash.
            AutoPtr<ICharBuffer> back;
            decoder->Decode(out, back);
        }
    }
}

//---- what java answers for bytes that are not text ----------------------
//
// The step-wise decode (ICharsetDecoder::Decode(bb, cb, true, result)) is the
// call java's CharsetDecoder.decode(bb, cb, true) is: one step, a CoderResult
// and the chars it wrote. That is where a port of the decoders goes wrong - a
// lone continuation counted as one bad byte instead of two, a surrogate half
// accepted, a truncated sequence answered underflow rather than malformed - so
// the table below is java's answer row by row
// (test/libcore/probes/io/coder/CoderDiff.java: seven charsets, 28 byte
// sequences, the answer of each step).
//
// One column of the probe is not asked here, and the reason is worth writing
// down: where the position of the input is left after a refusal. Desktop java
// leaves it at the first byte it would not read; Android's native decoder (and
// this tree, which follows it - see CharsetDecoderICU::SetPosition and
// AMalformedByteIsBehindThePositionThatIsAnswered below) has walked past the
// refused sequence by the time it reports, so the position is at its end. Both
// are pinned: the case below pins the Android answer, and this table pins what
// was decoded, which is the same on both sides.

namespace {

struct CoderDiffRow {
    const char* charset;
    const char* bytes;
    const char* kind;
    Integer consumed;
    const char* chars;
};

const CoderDiffRow CODER_DIFF_ROWS[] = {
    { "UTF-8", "", "underflow", 0, "" },
    { "UTF-8", "41", "underflow", 1, "41" },
    { "UTF-8", "e4b8ad", "underflow", 3, "4e2d" },
    { "UTF-8", "80", "malformed", 0, "" },
    { "UTF-8", "c0", "malformed", 0, "" },
    { "UTF-8", "c0af", "malformed", 0, "" },
    { "UTF-8", "e080af", "malformed", 0, "" },
    { "UTF-8", "f08080af", "malformed", 0, "" },
    { "UTF-8", "c2", "malformed", 0, "" },
    { "UTF-8", "e282", "malformed", 0, "" },
    { "UTF-8", "f09f92", "malformed", 0, "" },
    { "UTF-8", "eda080", "malformed", 0, "" },
    { "UTF-8", "edbfbf", "malformed", 0, "" },
    { "UTF-8", "f4908080", "malformed", 0, "" },
    { "UTF-8", "ff", "malformed", 0, "" },
    { "UTF-8", "feff", "malformed", 0, "" },
    { "UTF-8", "efbbbf", "underflow", 3, "feff" },
    { "UTF-8", "fffe", "malformed", 0, "" },
    { "UTF-8", "00", "underflow", 1, "0" },
    { "UTF-8", "d83d", "malformed", 0, "" },
    { "UTF-8", "8140", "malformed", 0, "" },
    { "UTF-8", "81308130", "malformed", 0, "" },
    { "UTF-8", "8130813", "malformed", 0, "" },
    { "UTF-8", "813081ff", "malformed", 0, "" },
    { "UTF-8", "a1a1", "malformed", 0, "" },
    { "UTF-8", "f8", "malformed", 0, "" },
    { "UTF-8", "e4b8ad41", "underflow", 4, "4e2d,41" },
    { "UTF-8", "41ff42", "malformed", 1, "41" },
    { "UTF-16", "", "underflow", 0, "" },
    { "UTF-16", "41", "malformed", 0, "" },
    { "UTF-16", "e4b8ad", "malformed", 2, "e4b8" },
    { "UTF-16", "80", "malformed", 0, "" },
    { "UTF-16", "c0", "malformed", 0, "" },
    { "UTF-16", "c0af", "underflow", 2, "c0af" },
    { "UTF-16", "e080af", "malformed", 2, "e080" },
    { "UTF-16", "f08080af", "underflow", 4, "f080,80af" },
    { "UTF-16", "c2", "malformed", 0, "" },
    { "UTF-16", "e282", "underflow", 2, "e282" },
    { "UTF-16", "f09f92", "malformed", 2, "f09f" },
    { "UTF-16", "eda080", "malformed", 2, "eda0" },
    { "UTF-16", "edbfbf", "malformed", 2, "edbf" },
    { "UTF-16", "f4908080", "underflow", 4, "f490,8080" },
    { "UTF-16", "ff", "malformed", 0, "" },
    { "UTF-16", "feff", "underflow", 2, "" },
    { "UTF-16", "efbbbf", "malformed", 2, "efbb" },
    { "UTF-16", "fffe", "underflow", 2, "" },
    { "UTF-16", "00", "malformed", 0, "" },
    { "UTF-16", "d83d", "malformed", 0, "" },
    { "UTF-16", "8140", "underflow", 2, "8140" },
    { "UTF-16", "81308130", "underflow", 4, "8130,8130" },
    { "UTF-16", "8130813", "malformed", 2, "8130" },
    { "UTF-16", "813081ff", "underflow", 4, "8130,81ff" },
    { "UTF-16", "a1a1", "underflow", 2, "a1a1" },
    { "UTF-16", "f8", "malformed", 0, "" },
    { "UTF-16", "e4b8ad41", "underflow", 4, "e4b8,ad41" },
    { "UTF-16", "41ff42", "malformed", 2, "41ff" },
    { "UTF-16LE", "", "underflow", 0, "" },
    { "UTF-16LE", "41", "malformed", 0, "" },
    { "UTF-16LE", "e4b8ad", "malformed", 2, "b8e4" },
    { "UTF-16LE", "80", "malformed", 0, "" },
    { "UTF-16LE", "c0", "malformed", 0, "" },
    { "UTF-16LE", "c0af", "underflow", 2, "afc0" },
    { "UTF-16LE", "e080af", "malformed", 2, "80e0" },
    { "UTF-16LE", "f08080af", "underflow", 4, "80f0,af80" },
    { "UTF-16LE", "c2", "malformed", 0, "" },
    { "UTF-16LE", "e282", "underflow", 2, "82e2" },
    { "UTF-16LE", "f09f92", "malformed", 2, "9ff0" },
    { "UTF-16LE", "eda080", "malformed", 2, "a0ed" },
    { "UTF-16LE", "edbfbf", "malformed", 2, "bfed" },
    { "UTF-16LE", "f4908080", "underflow", 4, "90f4,8080" },
    { "UTF-16LE", "ff", "malformed", 0, "" },
    { "UTF-16LE", "feff", "underflow", 2, "fffe" },
    { "UTF-16LE", "efbbbf", "malformed", 2, "bbef" },
    { "UTF-16LE", "fffe", "underflow", 2, "feff" },
    { "UTF-16LE", "00", "malformed", 0, "" },
    { "UTF-16LE", "d83d", "underflow", 2, "3dd8" },
    { "UTF-16LE", "8140", "underflow", 2, "4081" },
    { "UTF-16LE", "81308130", "underflow", 4, "3081,3081" },
    { "UTF-16LE", "8130813", "malformed", 2, "3081" },
    { "UTF-16LE", "813081ff", "underflow", 4, "3081,ff81" },
    { "UTF-16LE", "a1a1", "underflow", 2, "a1a1" },
    { "UTF-16LE", "f8", "malformed", 0, "" },
    { "UTF-16LE", "e4b8ad41", "underflow", 4, "b8e4,41ad" },
    { "UTF-16LE", "41ff42", "malformed", 2, "ff41" },
    { "UTF-16BE", "", "underflow", 0, "" },
    { "UTF-16BE", "41", "malformed", 0, "" },
    { "UTF-16BE", "e4b8ad", "malformed", 2, "e4b8" },
    { "UTF-16BE", "80", "malformed", 0, "" },
    { "UTF-16BE", "c0", "malformed", 0, "" },
    { "UTF-16BE", "c0af", "underflow", 2, "c0af" },
    { "UTF-16BE", "e080af", "malformed", 2, "e080" },
    { "UTF-16BE", "f08080af", "underflow", 4, "f080,80af" },
    { "UTF-16BE", "c2", "malformed", 0, "" },
    { "UTF-16BE", "e282", "underflow", 2, "e282" },
    { "UTF-16BE", "f09f92", "malformed", 2, "f09f" },
    { "UTF-16BE", "eda080", "malformed", 2, "eda0" },
    { "UTF-16BE", "edbfbf", "malformed", 2, "edbf" },
    { "UTF-16BE", "f4908080", "underflow", 4, "f490,8080" },
    { "UTF-16BE", "ff", "malformed", 0, "" },
    { "UTF-16BE", "feff", "underflow", 2, "feff" },
    { "UTF-16BE", "efbbbf", "malformed", 2, "efbb" },
    { "UTF-16BE", "fffe", "underflow", 2, "fffe" },
    { "UTF-16BE", "00", "malformed", 0, "" },
    { "UTF-16BE", "d83d", "malformed", 0, "" },
    { "UTF-16BE", "8140", "underflow", 2, "8140" },
    { "UTF-16BE", "81308130", "underflow", 4, "8130,8130" },
    { "UTF-16BE", "8130813", "malformed", 2, "8130" },
    { "UTF-16BE", "813081ff", "underflow", 4, "8130,81ff" },
    { "UTF-16BE", "a1a1", "underflow", 2, "a1a1" },
    { "UTF-16BE", "f8", "malformed", 0, "" },
    { "UTF-16BE", "e4b8ad41", "underflow", 4, "e4b8,ad41" },
    { "UTF-16BE", "41ff42", "malformed", 2, "41ff" },
    { "GB18030", "", "underflow", 0, "" },
    { "GB18030", "41", "underflow", 1, "41" },
    { "GB18030", "e4b8ad", "malformed", 2, "6d93" },
    { "GB18030", "80", "malformed", 0, "" },
    { "GB18030", "c0", "malformed", 0, "" },
    { "GB18030", "c0af", "underflow", 2, "8721" },
    { "GB18030", "e080af", "malformed", 2, "911d" },
    { "GB18030", "f08080af", "malformed", 2, "994a" },
    { "GB18030", "c2", "malformed", 0, "" },
    { "GB18030", "e282", "underflow", 2, "9227" },
    { "GB18030", "f09f92", "malformed", 2, "9983" },
    { "GB18030", "eda080", "malformed", 2, "980e" },
    { "GB18030", "edbfbf", "malformed", 2, "781c" },
    { "GB18030", "f4908080", "malformed", 2, "9b6b" },
    { "GB18030", "ff", "malformed", 0, "" },
    { "GB18030", "feff", "malformed", 0, "" },
    { "GB18030", "efbbbf", "malformed", 2, "9518" },
    { "GB18030", "fffe", "malformed", 0, "" },
    { "GB18030", "00", "underflow", 1, "0" },
    { "GB18030", "d83d", "malformed", 0, "" },
    { "GB18030", "8140", "underflow", 2, "4e02" },
    { "GB18030", "81308130", "underflow", 4, "80" },
    { "GB18030", "8130813", "malformed", 0, "" },
    { "GB18030", "813081ff", "malformed", 0, "" },
    { "GB18030", "a1a1", "underflow", 2, "3000" },
    { "GB18030", "f8", "malformed", 0, "" },
    { "GB18030", "e4b8ad41", "underflow", 4, "6d93,747c" },
    { "GB18030", "41ff42", "malformed", 1, "41" },
    { "ISO-8859-1", "", "underflow", 0, "" },
    { "ISO-8859-1", "41", "underflow", 1, "41" },
    { "ISO-8859-1", "e4b8ad", "underflow", 3, "e4,b8,ad" },
    { "ISO-8859-1", "80", "underflow", 1, "80" },
    { "ISO-8859-1", "c0", "underflow", 1, "c0" },
    { "ISO-8859-1", "c0af", "underflow", 2, "c0,af" },
    { "ISO-8859-1", "e080af", "underflow", 3, "e0,80,af" },
    { "ISO-8859-1", "f08080af", "underflow", 4, "f0,80,80,af" },
    { "ISO-8859-1", "c2", "underflow", 1, "c2" },
    { "ISO-8859-1", "e282", "underflow", 2, "e2,82" },
    { "ISO-8859-1", "f09f92", "underflow", 3, "f0,9f,92" },
    { "ISO-8859-1", "eda080", "underflow", 3, "ed,a0,80" },
    { "ISO-8859-1", "edbfbf", "underflow", 3, "ed,bf,bf" },
    { "ISO-8859-1", "f4908080", "underflow", 4, "f4,90,80,80" },
    { "ISO-8859-1", "ff", "underflow", 1, "ff" },
    { "ISO-8859-1", "feff", "underflow", 2, "fe,ff" },
    { "ISO-8859-1", "efbbbf", "underflow", 3, "ef,bb,bf" },
    { "ISO-8859-1", "fffe", "underflow", 2, "ff,fe" },
    { "ISO-8859-1", "00", "underflow", 1, "0" },
    { "ISO-8859-1", "d83d", "underflow", 2, "d8,3d" },
    { "ISO-8859-1", "8140", "underflow", 2, "81,40" },
    { "ISO-8859-1", "81308130", "underflow", 4, "81,30,81,30" },
    { "ISO-8859-1", "8130813", "underflow", 3, "81,30,81" },
    { "ISO-8859-1", "813081ff", "underflow", 4, "81,30,81,ff" },
    { "ISO-8859-1", "a1a1", "underflow", 2, "a1,a1" },
    { "ISO-8859-1", "f8", "underflow", 1, "f8" },
    { "ISO-8859-1", "e4b8ad41", "underflow", 4, "e4,b8,ad,41" },
    { "ISO-8859-1", "41ff42", "underflow", 3, "41,ff,42" },
    { "US-ASCII", "", "underflow", 0, "" },
    { "US-ASCII", "41", "underflow", 1, "41" },
    { "US-ASCII", "e4b8ad", "malformed", 0, "" },
    { "US-ASCII", "80", "malformed", 0, "" },
    { "US-ASCII", "c0", "malformed", 0, "" },
    { "US-ASCII", "c0af", "malformed", 0, "" },
    { "US-ASCII", "e080af", "malformed", 0, "" },
    { "US-ASCII", "f08080af", "malformed", 0, "" },
    { "US-ASCII", "c2", "malformed", 0, "" },
    { "US-ASCII", "e282", "malformed", 0, "" },
    { "US-ASCII", "f09f92", "malformed", 0, "" },
    { "US-ASCII", "eda080", "malformed", 0, "" },
    { "US-ASCII", "edbfbf", "malformed", 0, "" },
    { "US-ASCII", "f4908080", "malformed", 0, "" },
    { "US-ASCII", "ff", "malformed", 0, "" },
    { "US-ASCII", "feff", "malformed", 0, "" },
    { "US-ASCII", "efbbbf", "malformed", 0, "" },
    { "US-ASCII", "fffe", "malformed", 0, "" },
    { "US-ASCII", "00", "underflow", 1, "0" },
    { "US-ASCII", "d83d", "malformed", 0, "" },
    { "US-ASCII", "8140", "malformed", 0, "" },
    { "US-ASCII", "81308130", "malformed", 0, "" },
    { "US-ASCII", "8130813", "malformed", 0, "" },
    { "US-ASCII", "813081ff", "malformed", 0, "" },
    { "US-ASCII", "a1a1", "malformed", 0, "" },
    { "US-ASCII", "f8", "malformed", 0, "" },
    { "US-ASCII", "e4b8ad41", "malformed", 0, "" },
    { "US-ASCII", "41ff42", "malformed", 1, "41" },
};

const Integer CODER_DIFF_ROW_COUNT =
        (Integer)(sizeof(CODER_DIFF_ROWS) / sizeof(CODER_DIFF_ROWS[0]));

Array<Byte> BytesOfText(const char* hex)
{
    Integer length = (Integer)strlen(hex) / 2;
    Array<Byte> bytes(length);
    for (Integer i = 0;  i < length;  i++) {
        char two[3] = { hex[2 * i], hex[2 * i + 1], 0 };
        bytes[i] = (Byte)strtol(two, nullptr, 16);
    }
    return bytes;
}

const char* NameOfResult(ICoderResult* result)
{
    if (nullptr == result) {
        return "none";
    }
    Boolean flag = false;
    if (SUCCEEDED(result->IsMalformed(flag)) && flag) {
        return "malformed";
    }
    if (SUCCEEDED(result->IsUnmappable(flag)) && flag) {
        return "unmappable";
    }
    if (SUCCEEDED(result->IsUnderflow(flag)) && flag) {
        return "underflow";
    }
    if (SUCCEEDED(result->IsOverflow(flag)) && flag) {
        return "overflow";
    }
    return "ok";
}

String CodePointsOf(ICharBuffer* cb)
{
    String text = CharsLeftIn(cb);
    std::string written;
    char one[16];
    for (Integer i = 0;  i < text.GetLength();  i++) {
        Char ch = text.GetChar(i);
        snprintf(one, sizeof(one), "%x", (unsigned)(ch & 0xFFFF));
        if (!written.empty()) {
            written += ",";
        }
        written += one;
    }
    return String(written.c_str());
}

}  // namespace

TEST(CharsetCoderDiff, WhatJavaAnswersForBytesThatAreNotText)
{
    for (Integer i = 0;  i < CODER_DIFF_ROW_COUNT;  i++) {
        const CoderDiffRow& row = CODER_DIFF_ROWS[i];
        AutoPtr<ICharsetDecoder> decoder = DecoderOf(row.charset);
        ASSERT_TRUE(decoder != nullptr) << row.charset;

        Array<Byte> bytes = BytesOfText(row.bytes);
        AutoPtr<IByteBuffer> in;
        ASSERT_EQ(NOERROR, ByteBufferFactory::Wrap(bytes, &in)) << row.charset;
        AutoPtr<ICharBuffer> cb;
        ASSERT_EQ(NOERROR, CharBufferFactory::Allocate(64, &cb)) << row.charset;

        AutoPtr<ICoderResult> result;
        ECode ec = decoder->Decode(in, cb, true, result);
        ASSERT_EQ(NOERROR, ec) << row.charset << " " << row.bytes;

        IBuffer::Probe(cb)->Flip();
        String chars = CodePointsOf(cb);

        EXPECT_STREQ(row.kind, NameOfResult(result))
                << row.charset << " " << row.bytes << ": what stopped the step";
        EXPECT_STREQ(row.chars, chars.string())
                << row.charset << " " << row.bytes << ": chars written";
    }
}

//---- what java answers about an empty input and a cut sequence -------------
//
// The 196 rows of the table all go through the whole-input Decode, which reads
// to the end and flushes: they never ask what a step answers when there is
// nothing left to read, nor how long the sequence it refuses was (the table
// records the kind of the refusal, not its length). Two mutations of
// DecodeLoop left the whole binary green because of it: dropping the
// "not at the end" underflow, and answering a refused sequence as one byte
// long. The seven rows below are what the JDK answers for the same calls
// (a probe of java.nio.charset.CharsetDecoder.decode(ByteBuffer, CharBuffer,
// boolean) over the same inputs).

TEST(CharsetDecoderTest, WhatJavaAnswersAboutAnEmptyInputAndACutSequence)
{
    struct Row {
        const char* bytes;
        Boolean endOfInput;
        const char* kind;
        Integer length;
    };
    static const Row ROWS[] = {
        { "",       false, "underflow", 0 },
        { "",       true,  "underflow", 0 },
        { "e282",   true,  "malformed", 2 },
        { "e282",   false, "underflow", 0 },
        { "e28241", false, "malformed", 2 },
        { "ff",     false, "malformed", 1 },
        { "f09f92", true,  "malformed", 3 },
    };

    for (size_t i = 0;  i < sizeof(ROWS) / sizeof(ROWS[0]);  i++) {
        const Row& row = ROWS[i];
        SCOPED_TRACE(row.bytes);

        // A fresh decoder for each row: a step does not reset the one before it.
        AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
        ASSERT_TRUE(decoder != nullptr);

        AutoPtr<IByteBuffer> in = BytesOfHex(row.bytes);
        ASSERT_TRUE(in != nullptr);
        AutoPtr<ICharBuffer> out = CharsOf(8);
        ASSERT_TRUE(out != nullptr);

        AutoPtr<ICoderResult> result;
        ASSERT_EQ(NOERROR, decoder->Decode(in, out, row.endOfInput, result));
        ASSERT_TRUE(result != nullptr);

        Boolean underflow = false;
        Boolean malformed = false;
        ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
        ASSERT_EQ(NOERROR, result->IsMalformed(malformed));

        if (0 == strcmp(row.kind, "underflow")) {
            EXPECT_TRUE(underflow) << "java answers underflow here";
        }
        else {
            EXPECT_TRUE(malformed) << "java answers a malformed sequence here";
            Integer length = -1;
            ASSERT_EQ(NOERROR, result->GetLength(length));
            EXPECT_EQ(row.length, length) << "the length java puts on the refusal";
        }
    }
}

//---- what was decoded but did not fit waits for room ----------------------
//
// The decoder decodes into a scratch area that holds twice the caller's room
// and hands back whole chars; what does not fit stays in mPending and is
// delivered on the next call. A mutation that hands out mPending without
// looking at the room the caller has left went unseen: every call in the table
// brings a buffer with room to spare. Two chars read into a buffer of one
// place, then a call with no room at all, is what is asked here.

TEST(CharsetDecoderTest, WhatWasDecodedButDidNotFitWaitsForRoom)
{
    AutoPtr<ICharsetDecoder> decoder = DecoderOf("UTF-8");
    ASSERT_TRUE(decoder != nullptr);

    // "AB" is two chars; the buffer holds one.
    AutoPtr<IByteBuffer> in = BytesOfHex("4142");
    ASSERT_TRUE(in != nullptr);
    AutoPtr<ICharBuffer> out = CharsOf(1);
    ASSERT_TRUE(out != nullptr);

    AutoPtr<ICoderResult> result;
    ASSERT_EQ(NOERROR, decoder->Decode(in, out, true, result));
    ASSERT_TRUE(result != nullptr);
    Boolean overflow = false;
    Boolean underflow = true;
    ASSERT_EQ(NOERROR, result->IsOverflow(overflow));
    EXPECT_TRUE(overflow) << "the second char has nowhere to go, so half waits";
    EXPECT_EQ(1, PositionOf(IBuffer::Probe(out)));
    EXPECT_EQ(2, PositionOf(IBuffer::Probe(in)));

    // No room at all now: what is waiting must not be written anyway.
    IBuffer* room = IBuffer::Probe(out);
    ASSERT_TRUE(room != nullptr);
    ASSERT_EQ(NOERROR, ClearOf(room));
    ASSERT_EQ(NOERROR, room->SetLimit(0));

    EXPECT_EQ(NOERROR, decoder->Decode(in, out, true, result))
            << "a buffer with no room is not a refusal";
    ASSERT_TRUE(result != nullptr);
    ASSERT_EQ(NOERROR, result->IsOverflow(overflow));
    ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
    EXPECT_TRUE(overflow) << "with no room the answer is overflow, not underflow";
    EXPECT_EQ(0, PositionOf(room));

    /**
     * And when room comes back, the char that was decoded but did not fit is
     * handed over before anything is read: the input it came from has already
     * been read.
     */
    AutoPtr<ICharBuffer> later = CharsOf(2);
    ASSERT_TRUE(later != nullptr);
    ASSERT_EQ(NOERROR, decoder->Decode(in, later, true, result));
    ASSERT_TRUE(result != nullptr);
    ASSERT_EQ(NOERROR, result->IsUnderflow(underflow));
    EXPECT_TRUE(underflow) << "nothing is left once the waiting char is handed over";
    EXPECT_EQ(1, PositionOf(IBuffer::Probe(later)))
            << "the char that did not fit never arrived";
    EXPECT_STREQ("B", WrittenIn(later).string()) << "the wrong char was kept back";
}
