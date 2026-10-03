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
#include <initializer_list>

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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
