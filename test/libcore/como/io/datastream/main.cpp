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
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.CDataInputStream.h"
#include "como.io.CDataOutputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.IDataInput.h"
#include "como.io.IDataInputStream.h"
#include "como.io.IDataOutput.h"
#include "como.io.IDataOutputStream.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como/core/Math.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <cstdlib>
#include <initializer_list>
#include <vector>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Math;
using como::io::CByteArrayInputStream;
using como::io::CByteArrayOutputStream;
using como::io::CDataInputStream;
using como::io::CDataOutputStream;
using como::io::E_EOF_EXCEPTION;
using como::io::E_UTF_DATA_FORMAT_EXCEPTION;
using como::io::IByteArrayOutputStream;
using como::io::IDataInput;
using como::io::IDataInputStream;
using como::io::IDataOutput;
using como::io::IDataOutputStream;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IDataInputStream;
using como::io::IID_IDataOutputStream;
using como::io::IID_IInputStream;
using como::io::IInputStream;
using como::io::IOutputStream;

/**
 * Wires a DataOutputStream to an in memory sink so a test can inspect the
 * exact bytes the stream produced.
 */
class DataOut
{
public:
    Boolean Make()
    {
        if (FAILED(CByteArrayOutputStream::New(
                IID_IByteArrayOutputStream, (IInterface**)&mSink))) {
            return false;
        }

        IByteArrayOutputStream* rawSink = mSink;
        IOutputStream* sinkOut = IOutputStream::Probe(rawSink);
        if (sinkOut == nullptr) {
            return false;
        }
        if (FAILED(CDataOutputStream::New(
                sinkOut, IID_IDataOutputStream, (IInterface**)&mStream))) {
            return false;
        }

        mOut = IDataOutput::Probe(mStream);
        return mOut != nullptr;
    }

    Array<Byte> Bytes()
    {
        Array<Byte> bytes;
        Array<Byte>* bytesHeld = nullptr;
        EXPECT_TRUE(SUCCEEDED(mSink->ToByteArray(&bytesHeld)));
        if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
        return bytes;
    }

    Integer Size()
    {
        Integer size = -1;
        EXPECT_TRUE(SUCCEEDED(mStream->Size(size)));
        return size;
    }

    AutoPtr<IByteArrayOutputStream> mSink;
    AutoPtr<IDataOutputStream> mStream;
    IDataOutput* mOut = nullptr;
};

/**
 * Builds a String from a list of code points, which is the only way to put a
 * character above U+007F into a String without spelling out UTF-8 bytes.
 */
static String FromChars(std::initializer_list<Char> chars)
{
    Array<Char> buffer((Integer)chars.size());
    if (buffer.IsNull()) {
        return String("");
    }

    Integer i = 0;
    for (Char c : chars) {
        buffer[i++] = c;
    }
    return String(buffer, 0, i);
}

static Array<Byte> MakeBytes(std::initializer_list<Integer> raw)
{
    Array<Byte> bytes((Integer)raw.size());
    if (bytes.IsNull()) {
        return bytes;
    }

    Integer i = 0;
    for (Integer value : raw) {
        bytes[i++] = (Byte)value;
    }
    return bytes;
}

/**
 * Wraps an explicit byte sequence in a DataInputStream, which lets a test feed
 * the reader a stream that a well behaved writer would never produce.
 */
static IDataInput* Open(
    /* [in] */ const Array<Byte>& bytes,
    /* [out] */ AutoPtr<IDataInputStream>& stream)
{
    AutoPtr<IInputStream> raw;
    if (FAILED(CByteArrayInputStream::New(
            bytes, IID_IInputStream, (IInterface**)&raw))) {
        return nullptr;
    }

    if (FAILED(CDataInputStream::New(
            raw, IID_IDataInputStream, (IInterface**)&stream))) {
        return nullptr;
    }
    return IDataInput::Probe(stream);
}

static IDataInput* Rewind(
    /* [in] */ DataOut& out,
    /* [out] */ AutoPtr<IDataInputStream>& stream)
{
    Array<Byte> bytes = out.Bytes();
    if (bytes.IsNull()) {
        return nullptr;
    }
    return Open(bytes, stream);
}

static void ExpectBytes(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ const Integer* expected,
    /* [in] */ Integer count)
{
    ASSERT_EQ(count, (Integer)bytes.GetLength());
    for (Integer i = 0;  i < count;  i++) {
        EXPECT_EQ(expected[i], (Integer)(bytes[i] & 0xff))
                << "byte at index " << i;
    }
}

//-------------------------------------------------------------------------
// DataOutputStream
//-------------------------------------------------------------------------

TEST(DataStreamTest, WriteBooleanAndByte)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteBoolean(true)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteBoolean(false)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteByte(0x7f)));
    // Only the low eight bits are kept, exactly as in Java.
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteByte(0x1234)));

    const Integer expected[] = { 0x01, 0x00, 0x7f, 0x34 };
    ExpectBytes(out.Bytes(), expected, 4);
    EXPECT_EQ(4, out.Size());
}

TEST(DataStreamTest, WriteShortAndChar)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteShort(0x1234)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteShort(-1)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteChar(0x0041)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteChar(0xffff)));

    const Integer expected[] = {
        0x12, 0x34, 0xff, 0xff, 0x00, 0x41, 0xff, 0xff
    };
    ExpectBytes(out.Bytes(), expected, 8);
    EXPECT_EQ(8, out.Size());
}

TEST(DataStreamTest, WriteIntAndLong)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteInt(0x01020304)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteLong(0x0102030405060708LL)));

    const Integer expected[] = {
        0x01, 0x02, 0x03, 0x04,
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08
    };
    ExpectBytes(out.Bytes(), expected, 12);
    EXPECT_EQ(12, out.Size());
}

TEST(DataStreamTest, WriteFloatAndDouble)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteFloat(1.0f)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteDouble(1.0)));

    const Integer expected[] = {
        0x3f, 0x80, 0x00, 0x00,
        0x3f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    ExpectBytes(out.Bytes(), expected, 12);
}

TEST(DataStreamTest, WriteBytesDropsHighBits)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteBytes(String("Az"))));

    const Integer expected[] = { 0x41, 0x7a };
    ExpectBytes(out.Bytes(), expected, 2);
    EXPECT_EQ(2, out.Size());
}

TEST(DataStreamTest, WriteCharsEmitsUtf16)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteChars(String("AB"))));

    const Integer expected[] = { 0x00, 0x41, 0x00, 0x42 };
    ExpectBytes(out.Bytes(), expected, 4);
    EXPECT_EQ(4, out.Size());
}

TEST(DataStreamTest, WriteUTFShortForm)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(String("hello"))));

    // Two length bytes plus one byte per ASCII character.
    const Integer expected[] = { 0x00, 0x05, 0x68, 0x65, 0x6c, 0x6c, 0x6f };
    ExpectBytes(out.Bytes(), expected, 7);
    EXPECT_EQ(7, out.Size());
}

TEST(DataStreamTest, WriteUTFTwoByteForm)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    // U+00A9, above U+007F, so it takes the two byte form.
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(FromChars({ 0x00a9 }))));

    const Integer expected[] = { 0x00, 0x02, 0xc2, 0xa9 };
    ExpectBytes(out.Bytes(), expected, 4);
}

TEST(DataStreamTest, WriteUTFThreeByteForm)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    // U+4E2D, above U+07FF, so it takes the three byte form.
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(FromChars({ 0x4e2d }))));

    const Integer expected[] = { 0x00, 0x03, 0xe4, 0xb8, 0xad };
    ExpectBytes(out.Bytes(), expected, 5);
}

TEST(DataStreamTest, WriteUTFEmptyString)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(String(""))));

    // An empty string is just a zero length, no payload bytes.
    const Integer expected[] = { 0x00, 0x00 };
    ExpectBytes(out.Bytes(), expected, 2);
}

TEST(DataStreamTest, WriteUTFSupplementaryForm)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    // U+1F600 needs six bytes: the surrogate pair D83D DE00, each half in its
    // own three byte sequence.
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(FromChars({ 0x1f600 }))));

    const Integer expected[] = {
        0x00, 0x06, 0xed, 0xa0, 0xbd, 0xed, 0xb8, 0x80
    };
    ExpectBytes(out.Bytes(), expected, 8);
}

TEST(DataStreamTest, SizeCountsWrittenBytes)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    EXPECT_EQ(0, out.Size());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteBoolean(true)));
    EXPECT_EQ(1, out.Size());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteInt(7)));
    EXPECT_EQ(5, out.Size());

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(String("ab"))));
    EXPECT_EQ(9, out.Size());
}

TEST(DataStreamTest, NullStringIsRejected)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    // A default constructed String holds no buffer at all.
    String nullString;
    ASSERT_TRUE(nullString.IsNull());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, out.mOut->WriteUTF(nullString));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, out.mOut->WriteBytes(nullString));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, out.mOut->WriteChars(nullString));
}

//-------------------------------------------------------------------------
// DataInputStream
//-------------------------------------------------------------------------

TEST(DataStreamTest, ReadBooleanAndByte)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteBoolean(true)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteBoolean(false)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteByte(0xff)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteByte(0x7f)));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Boolean flag = false;
    ASSERT_TRUE(SUCCEEDED(in->ReadBoolean(flag)));
    EXPECT_TRUE(flag);

    ASSERT_TRUE(SUCCEEDED(in->ReadBoolean(flag)));
    EXPECT_FALSE(flag);

    // A Byte is signed, so 0xff comes back as -1.
    Byte byte = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadByte(byte)));
    EXPECT_EQ(-1, (Integer)byte);

    ASSERT_TRUE(SUCCEEDED(in->ReadByte(byte)));
    EXPECT_EQ(0x7f, (Integer)byte);
}

TEST(DataStreamTest, ReadUnsignedValues)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteByte(0xff)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteShort(-1)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteShort(0x0102)));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Integer unsignedByte = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadUnsignedByte(unsignedByte)));
    EXPECT_EQ(255, unsignedByte);

    Integer unsignedShort = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadUnsignedShort(unsignedShort)));
    EXPECT_EQ(65535, unsignedShort);

    ASSERT_TRUE(SUCCEEDED(in->ReadUnsignedShort(unsignedShort)));
    EXPECT_EQ(0x0102, unsignedShort);
}

TEST(DataStreamTest, ReadShortCharIntLong)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteShort(-2)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteChar(0x4e2d)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteInt(-123456)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteLong(-0x0102030405060708LL)));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Short shortValue = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadShort(shortValue)));
    EXPECT_EQ(-2, (Integer)shortValue);

    Char charValue = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadChar(charValue)));
    EXPECT_EQ((Integer)0x4e2d, (Integer)charValue);

    Integer intValue = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadInt(intValue)));
    EXPECT_EQ(-123456, intValue);

    Long longValue = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadLong(longValue)));
    EXPECT_EQ(-0x0102030405060708LL, longValue);
}

TEST(DataStreamTest, ReadFloatAndDouble)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteFloat(-2.5f)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteDouble(3.5)));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Float floatValue = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadFloat(floatValue)));
    EXPECT_FLOAT_EQ(-2.5f, floatValue);

    Double doubleValue = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadDouble(doubleValue)));
    EXPECT_DOUBLE_EQ(3.5, doubleValue);
}

TEST(DataStreamTest, ReadFloatAndDoubleSpecialValues)
{
    // +infinity, -infinity and a quiet NaN, tested through their bit patterns
    // so a sign flip or a lost payload bit cannot slip through unnoticed.
    const Integer kFloatBits[] = {
        (Integer)0x7f800000U, (Integer)0xff800000U, (Integer)0x7fc00000U
    };
    const Long kDoubleBits[] = {
        (Long)0x7ff0000000000000ULL, (Long)0xfff0000000000000ULL,
        (Long)0x7ff8000000000000ULL
    };

    DataOut out;
    ASSERT_TRUE(out.Make());
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_TRUE(SUCCEEDED(out.mOut->WriteFloat(
                Math::IntegerBitsToFloat(kFloatBits[i]))));
        ASSERT_TRUE(SUCCEEDED(out.mOut->WriteDouble(
                Math::LongBitsToDouble(kDoubleBits[i]))));
    }

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    for (Integer i = 0;  i < 3;  i++) {
        Float floatValue = 0;
        ASSERT_TRUE(SUCCEEDED(in->ReadFloat(floatValue)));
        EXPECT_EQ(kFloatBits[i], Math::FloatToIntegerBits(floatValue))
                << "float at index " << i;

        Double doubleValue = 0;
        ASSERT_TRUE(SUCCEEDED(in->ReadDouble(doubleValue)));
        EXPECT_EQ(kDoubleBits[i], Math::DoubleToLongBits(doubleValue))
                << "double at index " << i;
    }
}

TEST(DataStreamTest, RoundTripUTF)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    String ascii("hello");
    String twoByte = FromChars({ 0x00a9 });
    String threeByte = FromChars({ 0x4e2d });
    String fourByte = FromChars({ 0x1f600 });
    String mixed = FromChars({ 'a', 0x00a9, 0x4e2d, 0x1f600, 'z' });

    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(ascii)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(twoByte)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(threeByte)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(fourByte)));
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(mixed)));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    String value;
    ASSERT_TRUE(SUCCEEDED(in->ReadUTF(value)));
    EXPECT_TRUE(value.Equals(ascii)) << "ascii: " << value.string();

    ASSERT_TRUE(SUCCEEDED(in->ReadUTF(value)));
    EXPECT_TRUE(value.Equals(twoByte)) << "two byte: " << value.string();

    ASSERT_TRUE(SUCCEEDED(in->ReadUTF(value)));
    EXPECT_TRUE(value.Equals(threeByte)) << "three byte: " << value.string();

    ASSERT_TRUE(SUCCEEDED(in->ReadUTF(value)));
    // The surrogate pair is folded back into the single code point.
    EXPECT_EQ(1, value.GetLength());
    EXPECT_EQ((Integer)0x1f600, (Integer)value.GetChar(0));
    EXPECT_TRUE(value.Equals(fourByte)) << "four byte: " << value.string();

    ASSERT_TRUE(SUCCEEDED(in->ReadUTF(value)));
    EXPECT_TRUE(value.Equals(mixed)) << "mixed: " << value.string();

    // The stream is exhausted now.
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadUTF(value));
}

TEST(DataStreamTest, ReadUTFEmptyString)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteUTF(String(""))));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    String value;
    ASSERT_TRUE(SUCCEEDED(in->ReadUTF(value)));
    EXPECT_TRUE(value.IsEmpty());
    EXPECT_EQ(0, value.GetLength());
}

TEST(DataStreamTest, ReadUTFRejectsMalformedInput)
{
    // A lone continuation byte: the leading 0x80 is neither a valid one byte
    // character nor a valid prefix.
    Array<Byte> loneContinuation = MakeBytes({ 0x00, 0x01, 0x80 });
    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Open(loneContinuation, stream);
    ASSERT_TRUE(in != nullptr);
    String value;
    EXPECT_EQ(E_UTF_DATA_FORMAT_EXCEPTION, in->ReadUTF(value));

    // A truncated two byte sequence: length says one byte, the prefix needs two.
    Array<Byte> truncated = MakeBytes({ 0x00, 0x01, 0xc2 });
    in = Open(truncated, stream);
    ASSERT_TRUE(in != nullptr);
    EXPECT_EQ(E_UTF_DATA_FORMAT_EXCEPTION, in->ReadUTF(value));

    // A two byte sequence whose second byte is not a continuation byte.
    Array<Byte> badContinuation = MakeBytes({ 0x00, 0x02, 0xc2, 0x20 });
    in = Open(badContinuation, stream);
    ASSERT_TRUE(in != nullptr);
    EXPECT_EQ(E_UTF_DATA_FORMAT_EXCEPTION, in->ReadUTF(value));

    // A three byte sequence whose second byte is not a continuation byte.
    Array<Byte> badThird = MakeBytes({ 0x00, 0x03, 0xe4, 0x20, 0xad });
    in = Open(badThird, stream);
    ASSERT_TRUE(in != nullptr);
    EXPECT_EQ(E_UTF_DATA_FORMAT_EXCEPTION, in->ReadUTF(value));

    // 0xff can never start a character.
    Array<Byte> illegalLead = MakeBytes({ 0x00, 0x01, 0xff });
    in = Open(illegalLead, stream);
    ASSERT_TRUE(in != nullptr);
    EXPECT_EQ(E_UTF_DATA_FORMAT_EXCEPTION, in->ReadUTF(value));
}

TEST(DataStreamTest, ReadFullyFillsBuffer)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteInt(0x01020304)));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(4);
    ASSERT_TRUE(SUCCEEDED(in->ReadFully(buffer)));
    EXPECT_EQ(0x01, (Integer)(buffer[0] & 0xff));
    EXPECT_EQ(0x02, (Integer)(buffer[1] & 0xff));
    EXPECT_EQ(0x03, (Integer)(buffer[2] & 0xff));
    EXPECT_EQ(0x04, (Integer)(buffer[3] & 0xff));
}

TEST(DataStreamTest, ReadFullyReportsEndOfStream)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteShort(0x0102)));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    // Only two bytes are available for a five byte request.
    Array<Byte> buffer(5);
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadFully(buffer));

    // The two bytes that were there still landed in the buffer.
    EXPECT_EQ(0x01, (Integer)(buffer[0] & 0xff));
    EXPECT_EQ(0x02, (Integer)(buffer[1] & 0xff));
}

TEST(DataStreamTest, ReadFullyRejectsBadRange)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    ASSERT_TRUE(SUCCEEDED(out.mOut->WriteInt(1)));

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Array<Byte> buffer(4);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->ReadFully(buffer, -1, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->ReadFully(buffer, 0, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->ReadFully(buffer, 2, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, in->ReadFully(buffer, 5, 0));
}

TEST(DataStreamTest, SkipBytesWithinStream)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    for (Integer i = 0;  i < 10;  i++) {
        ASSERT_TRUE(SUCCEEDED(out.mOut->WriteByte(i)));
    }

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Byte byte = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadByte(byte)));
    EXPECT_EQ(0, (Integer)byte);

    Integer skipped = 0;
    ASSERT_TRUE(SUCCEEDED(in->SkipBytes(3, skipped)));
    EXPECT_EQ(3, skipped);

    ASSERT_TRUE(SUCCEEDED(in->ReadByte(byte)));
    EXPECT_EQ(4, (Integer)byte);
}

TEST(DataStreamTest, SkipBytesStopsAtEndOfStream)
{
    DataOut out;
    ASSERT_TRUE(out.Make());
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_TRUE(SUCCEEDED(out.mOut->WriteByte(i)));
    }

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Byte byte = 0;
    ASSERT_TRUE(SUCCEEDED(in->ReadByte(byte)));
    ASSERT_TRUE(SUCCEEDED(in->ReadByte(byte)));

    // Only one byte is left, so a request for five skips one and stops.
    Integer skipped = -1;
    ASSERT_TRUE(SUCCEEDED(in->SkipBytes(5, skipped)));
    EXPECT_EQ(1, skipped);

    // Nothing is left at all now.
    ASSERT_TRUE(SUCCEEDED(in->SkipBytes(5, skipped)));
    EXPECT_EQ(0, skipped);
}

TEST(DataStreamTest, ReadPastEndOfStreamReportsEOF)
{
    DataOut out;
    ASSERT_TRUE(out.Make());

    AutoPtr<IDataInputStream> stream;
    IDataInput* in = Rewind(out, stream);
    ASSERT_TRUE(in != nullptr);

    Boolean booleanValue = false;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadBoolean(booleanValue));

    Byte byteValue = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadByte(byteValue));

    Integer intValue = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadUnsignedByte(intValue));

    Short shortValue = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadShort(shortValue));

    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadUnsignedShort(intValue));

    Char charValue = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadChar(charValue));

    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadInt(intValue));

    Long longValue = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadLong(longValue));

    Float floatValue = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadFloat(floatValue));

    Double doubleValue = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadDouble(doubleValue));

    String stringValue;
    EXPECT_EQ(E_EOF_EXCEPTION, in->ReadUTF(stringValue));
}

TEST(DataStreamTest, InputStreamInterfaceExposesDataInputMethods)
{
    // IDataInputStream declares the whole IDataInput contract a second time,
    // so the values can be read through it without probing for IDataInput.
    Array<Byte> bytes = MakeBytes({ 0x01, 0x80, 0x00, 0x00, 0x00, 0x2A });
    ASSERT_FALSE(bytes.IsNull());

    AutoPtr<IDataInputStream> stream;
    ASSERT_TRUE(Open(bytes, stream) != nullptr);

    Boolean flag = false;
    ASSERT_TRUE(SUCCEEDED(stream->ReadBoolean(flag)));
    EXPECT_TRUE(flag);

    Byte signedByte = 0;
    ASSERT_TRUE(SUCCEEDED(stream->ReadByte(signedByte)));
    EXPECT_EQ(-128, (Integer)signedByte);

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(stream->ReadInt(value)));
    EXPECT_EQ(42, value);

    // Reading past the end reports end of stream through the same interface.
    Char c = 0;
    EXPECT_EQ(E_EOF_EXCEPTION, stream->ReadChar(c));
}


//-------------------------------------------------------------------------
// What java answers to one scripted run over a DataOutputStream and a
// DataInputStream: the bytes the writer puts on the wire, what each read
// answers, and which of them is refused.
//-------------------------------------------------------------------------

/** One row of the table below. */
struct WhatJavaAnsweredOfADataStream {
    const char* spec;
    const char* answers;
};

/** The bytes a field names, written as pairs of hexadecimal digits. */
static Array<Byte> BytesWrittenInHex(
    /* [in] */ const String& written)
{
    Array<Byte> bytes(written.GetLength() / 2);
    if (bytes.IsNull()) {
        return bytes;
    }

    for (Integer i = 0;  i < (Integer)bytes.GetLength();  i++) {
        String pair = written.Substring(2 * i, 2 * i + 2);
        bytes[i] = (Byte)strtol(pair.string(), nullptr, 16);
    }
    return bytes;
}

/** A text made of the given code points, which may be above U+FFFF. */
static String StringOfCodePoints(
    /* [in] */ const std::vector<Integer>& points)
{
    /**
     * Here a Char is a code point, not half of one: a String built from these
     * writes each of them out as its own UTF-8 sequence, and a point above
     * U+FFFF takes four bytes rather than a pair of surrogates.
     */
    Array<Char> units((Integer)points.size());
    for (size_t i = 0;  i < points.size();  i++) {
        units[(Integer)i] = (Char)points[i];
    }
    return String(units, 0, (Integer)points.size());
}

/** The numbers a field names, separated by commas. */
static void NumbersInAField(
    /* [in] */ const String& written,
    /* [out] */ std::vector<Long>& all)
{
    all.clear();

    Integer from = 0;
    while (from <= written.GetLength()) {
        Integer comma = written.IndexOf(",", from);
        if (comma < 0) {
            comma = written.GetLength();
        }
        String piece = written.Substring(from, comma);
        from = comma + 1;
        if (piece.GetLength() > 0) {
            all.push_back(strtoll(piece.string(), nullptr, 10));
        }
    }
}

/** The bytes of an array, written as pairs of hexadecimal digits. */
static String HexOfBytes(
    /* [in] */ const Array<Byte>& bytes)
{
    String hex("");
    for (Integer i = 0;  i < (Integer)bytes.GetLength();  i++) {
        hex += String::Format("%02x", (Integer)(bytes[i] & 0xff));
    }
    return hex;
}

/** The units a text is made of, written the way java writes a char array. */
static String UnitsOfText(
    /* [in] */ const String& text)
{
    String units("");
    Array<Short> all = text.GetUTF16Chars();
    for (Integer i = 0;  i < (Integer)all.GetLength();  i++) {
        if (i > 0) {
            units += String(",");
        }
        units += String::Format("%x", (Integer)(all[i] & 0xffff));
    }
    return units;
}

/** What java calls the exception this side answers with. */
static String NameOfRefusal(
    /* [in] */ ECode ec)
{
    if (ec == E_EOF_EXCEPTION) {
        return String("!EOFException");
    }
    if (ec == E_UTF_DATA_FORMAT_EXCEPTION) {
        return String("!UTFDataFormatException");
    }
    if (ec == E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    return String::Format("!%d", ec);
}

/**
 * One scripted run: the steps are the ones the java probe takes, in the same
 * order, and every answer is added after a bar.
 */
static String AskOfADataStream(
    /* [in] */ const char* row)
{
    DataOut written;
    AutoPtr<IDataInputStream> stream;
    IDataInput* reader = nullptr;
    String out;

    auto answer = [&out](const String& said) {
        if (out.GetLength() > 0) {
            out += String("|");
        }
        out += said;
    };
    auto gave = [&answer](ECode ec) {
        if (FAILED(ec)) {
            answer(NameOfRefusal(ec));
            return false;
        }
        return true;
    };

    String all(row);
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

        Integer colon = step.IndexOf(":");
        String op = (colon < 0) ? step : step.Substring(0, colon);
        String rest = (colon < 0) ? String("")
                                  : step.Substring(colon + 1, step.GetLength());

        if (op.Equals("n")) {
            reader = nullptr;
            stream = nullptr;
            answer(written.Make() ? String("-") : String("!NullPointerException"));
            continue;
        }
        if (op.Equals("rs")) {
            stream = nullptr;
            reader = Open(BytesWrittenInHex(rest), stream);
            answer(reader != nullptr ? String("-") : String("!NullPointerException"));
            continue;
        }
        if (op.Equals("rw")) {
            stream = nullptr;
            reader = Rewind(written, stream);
            answer(reader != nullptr ? String("-") : String("!NullPointerException"));
            continue;
        }

        if (op.Equals("sz")) {
            answer(written.mStream != nullptr
                    ? String::Format("%d", written.Size())
                    : String("!NullPointerException"));
            continue;
        }
        if (op.Equals("hex")) {
            answer(HexOfBytes(written.Bytes()));
            continue;
        }

        if (op.GetLength() > 1 && op.GetChar(0) == U'w') {
            if (written.mOut == nullptr) {
                answer(String("!NullPointerException"));
                continue;
            }

            std::vector<Long> numbers;
            NumbersInAField(rest, numbers);
            std::vector<Integer> points;
            for (size_t i = 0;  i < numbers.size();  i++) {
                points.push_back((Integer)numbers[i]);
            }

            ECode ec = NOERROR;
            if (op.Equals("wb")) {
                ec = written.mOut->WriteBoolean(numbers.size() > 0 && numbers[0] != 0);
            }
            else if (op.Equals("wy")) {
                ec = written.mOut->WriteByte((Byte)numbers[0]);
            }
            else if (op.Equals("ws")) {
                ec = written.mOut->WriteShort((Short)numbers[0]);
            }
            else if (op.Equals("wc")) {
                ec = written.mOut->WriteChar((Char)numbers[0]);
            }
            else if (op.Equals("wi")) {
                ec = written.mOut->WriteInt((Integer)numbers[0]);
            }
            else if (op.Equals("wl")) {
                ec = written.mOut->WriteLong(numbers[0]);
            }
            else if (op.Equals("wf")) {
                ec = written.mOut->WriteFloat(Math::IntegerBitsToFloat(
                        (Integer)strtoll(rest.string(), nullptr, 16)));
            }
            else if (op.Equals("wd")) {
                ec = written.mOut->WriteDouble(Math::LongBitsToDouble(
                        (Long)strtoull(rest.string(), nullptr, 16)));
            }
            else if (op.Equals("wys")) {
                ec = written.mOut->WriteBytes(StringOfCodePoints(points));
            }
            else if (op.Equals("wcs")) {
                ec = written.mOut->WriteChars(StringOfCodePoints(points));
            }
            else if (op.Equals("wu")) {
                ec = written.mOut->WriteUTF(StringOfCodePoints(points));
            }
            else if (op.Equals("wur")) {
                std::vector<Integer> repeated;
                Integer copies = (Integer)numbers[0];
                for (Integer i = 0;  i < copies;  i++) {
                    repeated.push_back((Integer)numbers[1]);
                }
                ec = written.mOut->WriteUTF(StringOfCodePoints(repeated));
            }
            else {
                answer(String("!RuntimeException"));
                continue;
            }

            if (gave(ec)) {
                answer(String("-"));
            }
            continue;
        }

        if (reader == nullptr) {
            answer(String("!NullPointerException"));
            continue;
        }

        if (op.Equals("rb")) {
            Boolean value = false;
            ECode ec = reader->ReadBoolean(value);
            if (gave(ec)) {
                answer(value ? String("true") : String("false"));
            }
        }
        else if (op.Equals("ruy")) {
            Integer value = 0;
            ECode ec = reader->ReadUnsignedByte(value);
            if (gave(ec)) {
                answer(String::Format("%d", value));
            }
        }
        else if (op.Equals("rsh")) {
            Short value = 0;
            ECode ec = reader->ReadShort(value);
            if (gave(ec)) {
                answer(String::Format("%d", (Integer)value));
            }
        }
        else if (op.Equals("ruc")) {
            Integer value = 0;
            ECode ec = reader->ReadUnsignedShort(value);
            if (gave(ec)) {
                answer(String::Format("%d", value));
            }
        }
        else if (op.Equals("rch")) {
            Char value = 0;
            ECode ec = reader->ReadChar(value);
            if (gave(ec)) {
                answer(String::Format("%d", (Integer)value));
            }
        }
        else if (op.Equals("ri")) {
            Integer value = 0;
            ECode ec = reader->ReadInt(value);
            if (gave(ec)) {
                answer(String::Format("%d", value));
            }
        }
        else if (op.Equals("rl")) {
            Long value = 0;
            ECode ec = reader->ReadLong(value);
            if (gave(ec)) {
                answer(String::Format("%lld", value));
            }
        }
        else if (op.Equals("rf")) {
            Float value = 0;
            ECode ec = reader->ReadFloat(value);
            if (gave(ec)) {
                answer(String::Format("%x", Math::FloatToIntegerBits(value)));
            }
        }
        else if (op.Equals("rd")) {
            Double value = 0;
            ECode ec = reader->ReadDouble(value);
            if (gave(ec)) {
                answer(String::Format("%llx", Math::DoubleToLongBits(value)));
            }
        }
        else if (op.Equals("rut")) {
            String value;
            ECode ec = reader->ReadUTF(value);
            if (gave(ec)) {
                answer(UnitsOfText(value));
            }
        }
        else if (op.Equals("rfu")) {
            Array<Byte> buffer(atoi(rest.string()));
            ECode ec = reader->ReadFully(buffer);
            if (gave(ec)) {
                answer(HexOfBytes(buffer));
            }
        }
        else if (op.Equals("sk")) {
            Integer skipped = 0;
            ECode ec = reader->SkipBytes(atoi(rest.string()), skipped);
            if (gave(ec)) {
                answer(String::Format("%d", skipped));
            }
        }
        else {
            answer(String("!RuntimeException"));
        }
    }

    return out;
}

static const WhatJavaAnsweredOfADataStream JAVA_ANSWERED_OF_A_DATA_STREAM[] = {
    { "n;wb:1;wb:0;wb:7;wy:65;sz;hex", "-|-|-|-|-|4|01000141" },
    { "n;wy:255;wy:-1;wy:128;sz;hex", "-|-|-|-|3|ffff80" },
    { "n;ws:258;ws:-1;ws:-32768;sz;hex", "-|-|-|-|6|0102ffff8000" },
    { "n;wc:65;wc:65535;wc:0;sz;hex", "-|-|-|-|6|0041ffff0000" },
    { "n;wi:1;wi:-1;wi:-2147483648;sz;hex", "-|-|-|-|12|00000001ffffffff80000000" },
    { "n;wl:1;wl:-1;wl:-9223372036854775808;sz;hex", "-|-|-|-|24|0000000000000001ffffffffffffffff8000000000000000" },
    { "n;wf:3fc00000;wf:80000000;wf:7fc00000;wf:7f800000;sz;hex", "-|-|-|-|-|16|3fc00000800000007fc000007f800000" },
    { "n;wd:3ff8000000000000;wd:8000000000000000;wd:7ff8000000000000;sz;hex", "-|-|-|-|24|3ff800000000000080000000000000007ff8000000000000" },
    { "n;wys:65,66,67;sz;hex", "-|-|3|414243" },
    { "n;wys:256,321;sz;hex", "-|-|2|0041" },
    { "n;wcs:65,66;sz;hex", "-|-|4|00410042" },
    { "n;wcs:256;sz;hex", "-|-|2|0100" },
    { "n;wu:;sz;hex", "-|-|2|0000" },
    { "n;wu:65,66,67;sz;hex", "-|-|5|0003414243" },
    { "n;wu:0;sz;hex", "-|-|4|0002c080" },
    { "n;wu:127,128;sz;hex", "-|-|5|00037fc280" },
    { "n;wu:2047,2048;sz;hex", "-|-|7|0005dfbfe0a080" },
    { "n;wu:65535;sz;hex", "-|-|5|0003efbfbf" },
    { "n;wu:65536,128512;sz;hex", "-|-|14|000ceda080edb080eda0bdedb880" },
    { "n;wu:0,65,0;sz;hex", "-|-|7|0005c08041c080" },
    { "n;wur:3,65;sz;hex", "-|-|5|0003414141" },
    { "n;wur:65535,65;sz", "-|-|65537" },
    { "n;wur:65536,65;sz;hex", "-|!UTFDataFormatException|0|" },
    { "rs:01;rb", "-|true" },
    { "rs:00;rb", "-|false" },
    { "rs:02;rb", "-|true" },
    { "rs:;rb", "-|!EOFException" },
    { "rs:ff;ruy", "-|255" },
    { "rs:80;ruy", "-|128" },
    { "rs:00;ruy", "-|0" },
    { "rs:ffff;ruc", "-|65535" },
    { "rs:8000;ruc", "-|32768" },
    { "rs:ffff;rsh", "-|-1" },
    { "rs:8000;rsh", "-|-32768" },
    { "rs:ffff;rch", "-|65535" },
    { "rs:0041;rch", "-|65" },
    { "rs:ffffffff;ri", "-|-1" },
    { "rs:80000000;ri", "-|-2147483648" },
    { "rs:ffffffffffffffff;rl", "-|-1" },
    { "rs:8000000000000000;rl", "-|-9223372036854775808" },
    { "rs:3fc00000;rf", "-|3fc00000" },
    { "rs:7fc00000;rf", "-|7fc00000" },
    { "rs:80000000;rf", "-|80000000" },
    { "rs:7f800000;rf", "-|7f800000" },
    { "rs:3ff8000000000000;rd", "-|3ff8000000000000" },
    { "rs:8000000000000000;rd", "-|8000000000000000" },
    { "rs:7ff8000000000000;rd", "-|7ff8000000000000" },
    { "rs:0000;rut", "-|" },
    { "rs:00014142;rut", "-|41" },
    { "rs:0001c080;rut", "-|!UTFDataFormatException" },
    { "rs:0003e4b8ad;rut", "-|4e2d" },
    { "rs:0006eda080edb080;rut", "-|d800,dc00" },
    { "rs:0002c080c080;rut", "-|0" },
    { "rs:00;rut", "-|!EOFException" },
    { "rs:0002c0;rut", "-|!EOFException" },
    { "rs:0002c1bf;rut", "-|7f" },
    { "rs:0001ed;rut", "-|!UTFDataFormatException" },
    { "rs:0001ff;rut", "-|!UTFDataFormatException" },
    { "rs:0102;rut", "-|!EOFException" },
    { "rs:0005c0;rut", "-|!EOFException" },
    { "rs:0102030405;rfu:3;rfu:2", "-|010203|0405" },
    { "rs:0102030405;rfu:5", "-|0102030405" },
    { "rs:0102030405;rfu:6", "-|!EOFException" },
    { "rs:0102030405;sk:2;rb;sk:5;sk:1", "-|2|true|2|0" },
    { "rs:;sk:0", "-|0" },
    { "rs:0102;ri", "-|!EOFException" },
    { "rs:01;rfu:2", "-|!EOFException" },
    { "n;wcs:65536;sz;hex", "-|-|4|d800dc00" },
    { "n;wys:65536;sz;hex", "-|-|2|0000" },
    { "n;wcs:1114111;sz;hex", "-|-|4|dbffdfff" },
    { "n;wys:233,65536;sz;hex", "-|-|3|e90000" },
    { "rs:0102;sk:-1;rb", "-|0|true" },
    { "rs:0102;rfu:0;rb", "-||true" },
    { "rs:0004f0908080;rut", "-|!UTFDataFormatException" },
    { "rs:0002c2a9;rut", "-|a9" },
    { "rs:000100;rut", "-|0" },
    { "rs:000180;rut", "-|!UTFDataFormatException" },
    { "n;wi:257;wl:4294967296;wu:65;sz;rw;ri;rl;rut", "-|-|-|-|15|-|257|4294967296|41" },
    { "n;wd:400921fb54442d18;rw;rd", "-|-|-|400921fb54442d18" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_DATA_STREAM \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_DATA_STREAM) / \
               sizeof(JAVA_ANSWERED_OF_A_DATA_STREAM[0])))

TEST(DataStreamTest, WhatJavaAnswersToEachOfTheseRunsOverTheTwoStreams)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_DATA_STREAM;  i++) {
        String got = AskOfADataStream(JAVA_ANSWERED_OF_A_DATA_STREAM[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_DATA_STREAM[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_DATA_STREAM[i].spec;
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}


//-------------------------------------------------------------------------
// What java answers to a run of reads over one DataInputStream: the bytes of
// the stream underneath, and then the reads in the order the row says. The
// hand-written cases beside this one ask each read on its own; these ask what
// happens when one read is followed by another, which is where the end of a
// stream and a malformed text are met.
//-------------------------------------------------------------------------

/** One run and what java answered to its steps. */
struct AnsweredOfAReadingRun {
    const char* spec;
    const char* answers;
};

/** A number read from the text of a step. */
static Integer NumberInTheStep97(
    /* [in] */ const String& text,
    /* [in] */ Integer radix)
{
    return (Integer)strtol(text.string(), nullptr, radix);
}

/** The bytes a row names, written as hexadecimal figures split by commas. */
static Array<Byte> BytesOfTheRow97(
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

/** The bytes of a part of a run, as hexadecimal figures. */
static String HexOfTheRow(
    /* [in] */ const Array<Byte>& all,
    /* [in] */ Integer count)
{
    String out = String("");
    for (Integer i = 0;  (i < count) && (i < all.GetLength());  i++) {
        out += String::Format("%02x", (unsigned int)(all[i] & 0xff));
    }
    return out;
}

/** 1 or 0, the way java's booleans are written in the table. */
static String FlagOf97(
    /* [in] */ Boolean said)
{
    return said ? String("1") : String("0");
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal97(
    /* [in] */ ECode ec)
{
    if (ec == como::io::E_EOF_EXCEPTION) {
        return String("!EOFException");
    }
    if (ec == E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::io::E_UTF_DATA_FORMAT_EXCEPTION) {
        return String("!UTFDataFormatException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** One step of the run, answering the stream the run has read from. */
static AutoPtr<IDataInputStream> StepOfAReadingRun(
    /* [in] */ AutoPtr<IDataInputStream> cur,
    /* [in] */ AutoPtr<IInputStream> stream,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    ECode ec = NOERROR;
    Boolean said = false;
    Byte small = 0;
    Short shorter = 0;
    Char letter = 0;
    Integer number = 0;
    Long wide = 0;
    Float single = 0.0f;
    Double wide2 = 0.0;
    String textSaid;

    if (op.Equals("b")) {
        ec = cur->ReadBoolean(said);
        answer = SUCCEEDED(ec) ? FlagOf97(said) : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("bb")) {
        ec = cur->ReadByte(small);
        answer = SUCCEEDED(ec) ? String::Format("%d", (Integer)small)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("ub")) {
        ec = cur->ReadUnsignedByte(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("sh")) {
        ec = cur->ReadShort(shorter);
        answer = SUCCEEDED(ec) ? String::Format("%d", (Integer)shorter)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("us")) {
        ec = cur->ReadUnsignedShort(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("ch")) {
        ec = cur->ReadChar(letter);
        answer = SUCCEEDED(ec) ? String::Format("%d", (Integer)letter)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("i")) {
        ec = cur->ReadInt(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("ll")) {
        ec = cur->ReadLong(wide);
        answer = SUCCEEDED(ec) ? String::Format("%lld", wide)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("f")) {
        ec = cur->ReadFloat(single);
        answer = SUCCEEDED(ec)
                ? String::Format("%d", Math::FloatToRawIntegerBits(single))
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("d")) {
        ec = cur->ReadDouble(wide2);
        answer = SUCCEEDED(ec)
                ? String::Format("%llx", (unsigned long long)Math::DoubleToRawLongBits(wide2))
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("utf")) {
        ec = cur->ReadUTF(textSaid);
        answer = SUCCEEDED(ec) ? textSaid : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("sk")) {
        ec = cur->SkipBytes(NumberInTheStep97(rest, 10), number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("fl")) {
        Integer want = NumberInTheStep97(rest, 10);
        Array<Byte> buffer(want);
        ec = cur->ReadFully(buffer, 0, want);
        answer = SUCCEEDED(ec) ? HexOfTheRow(buffer, want)
                : NameOfTheRefusal97(ec);
        return cur;
    }
    else if (op.Equals("av")) {
        ec = stream->Available(number);
        answer = SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal97(ec);
        return cur;
    }

    answer = String("!RuntimeException");
    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAReadingRun(
    /* [in] */ const char* row)
{
    String out;
    String all(row);

    // the head of a row ends at its bar; what follows is the first step
    Integer bar = all.IndexOf("|");
    String head = all.Substring(0, bar);
    String rest = all.Substring(bar + 1, all.GetLength());

    Array<Byte> under = BytesOfTheRow97(head);
    AutoPtr<IInputStream> stream;
    if (FAILED(CByteArrayInputStream::New(under, IID_IInputStream,
            (IInterface**)&stream))) {
        return String("!NoSuchElementException");
    }

    AutoPtr<IDataInputStream> cur;
    if (FAILED(CDataInputStream::New(stream, IID_IDataInputStream,
            (IInterface**)&cur))) {
        return String("!NoSuchElementException");
    }

    Boolean firstAnswer = true;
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
        cur = StepOfAReadingRun(cur, stream, step, answer);

        if (!firstAnswer) {
            out += String("|");
        }
        out += answer;
        firstAnswer = false;
    }
    return out;
}

static const AnsweredOfAReadingRun JAVA_ANSWERED_OF_A_READING_RUN[] = {
    { "00,01,7f,80,ff|b;b;ub;ub;ub;ub;ub", "0|1|127|128|255|!EOFException|!EOFException" },
    { "00,00|b;b;b", "0|0|!EOFException" },
    { "01,02,03,04|bb;bb;ub;ub", "1|2|3|4" },
    { "7f,00,80,00,ff,ff|sh;sh;us;us;us;us", "32512|-32768|65535|!EOFException|!EOFException|!EOFException" },
    { "00,41|ch;ch", "65|!EOFException" },
    { "00,00,00,2a,ff,ff,ff,d6|i;i", "42|-42" },
    { "00,00,00,00,00,00,00,2a|ll;l", "42|!RuntimeException" },
    { "3f,80,00,00|f;d", "1065353216|!EOFException" },
    { "7f,c0,00,00|f;d", "2143289344|!EOFException" },
    { "7f,80,00,00|f;d", "2139095040|!EOFException" },
    { "ff,80,00,00|f;d", "-8388608|!EOFException" },
    { "7f,f0,00,00,00,00,00,00|d;f", "7ff0000000000000|!EOFException" },
    { "7f,f8,00,00,00,00,00,00|d;f", "7ff8000000000000|!EOFException" },
    { "00,03,61,62,63,00,02,61,64,00,00|utf;utf;utf", "abc|ad|" },
    { "00,02,c2,a9,c2,a9,c2,a9|utf;utf", "©|!EOFException" },
    { "00,03,e4,b8,ad|utf", "中" },
    { "00,01,ff|utf", "!UTFDataFormatException" },
    { "00,01,c2|utf", "!UTFDataFormatException" },
    { "00,02,c2,41|utf", "!UTFDataFormatException" },
    { "00,03,e4,b8|utf", "!EOFException" },
    { "00,02,ed,a0,80|utf", "!UTFDataFormatException" },
    { "00,00,ff|utf;ub", "|255" },
    { "01,02,03,04,05,06|fl:3;fl:3;fl:1", "010203|040506|!EOFException" },
    { "01,02,03|fl:4", "!EOFException" },
    { "01,02,03|sk:2;ub;sk:5;ub;av", "2|3|0|!EOFException|0" },
    { "01,02,03,04|sk:0;sk:-1;ub", "0|0|1" },
    { "01,02,03,04|av;ub;av;ub;av;ub;av;ub;av", "4|1|3|2|2|3|1|4|0" },
    { "00,00,00,01|i;i", "1|!EOFException" },
    { "80,00,00,00|i;f", "-2147483648|!EOFException" },
    { "00,05,61,00,00|utf;b;b", "!EOFException|!EOFException|!EOFException" },
    { "01,02,03,04,05|fl:5;av;fl:1", "0102030405|0|!EOFException" },
    { "00,03,61,62,63,00,03,61,62,63|utf;utf;av", "abc|abc|0" },
    { "7f,ff,ff,ff|f;f;av", "2147483647|!EOFException|0" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_READING_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_READING_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_READING_RUN[0])))

TEST(DataStreamTest, WhatJavaAnswersToEachOfTheseReadingRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_READING_RUN;  i++) {
        String got = AskOfAReadingRun(JAVA_ANSWERED_OF_A_READING_RUN[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_READING_RUN[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_READING_RUN[i].spec;
    }
}

