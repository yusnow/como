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

#include "como/core/AutoLock.h"
#include "como/core/Math.h"
#include "como/io/DataOutputStream.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Math;

namespace como {
namespace io {

namespace {

// Appends the three byte modified UTF-8 form of one UTF-16 code unit and
// returns the position just past it.
inline Integer PutThreeByteUTF(
    /* [in] */ Array<Byte>& encoded,
    /* [in] */ Integer at,
    /* [in] */ Integer value)
{
    encoded[at++] = (Byte)(0xe0 | ((value >> 12) & 0x0f));
    encoded[at++] = (Byte)(0x80 | ((value >> 6) & 0x3f));
    encoded[at++] = (Byte)(0x80 | (value & 0x3f));
    return at;
}

}  // namespace

COMO_INTERFACE_IMPL_2(DataOutputStream, FilterOutputStream, IDataOutputStream, IDataOutput);

ECode DataOutputStream::Constructor(
    /* [in] */ IOutputStream* outputStream)
{
    if (nullptr == outputStream) {
        return E_NULL_POINTER_EXCEPTION;
    }

    mOut = outputStream;
    mWriteBuffer = Array<Byte>(8);
    if (mWriteBuffer.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mWritten = 0;
    return NOERROR;
}

void DataOutputStream::IncCount(
    /* [in] */ Integer value)
{
    // Widened so the addition itself cannot overflow; the counter then
    // saturates the way the original does rather than turning negative.
    Long sum = (Long)mWritten + (Long)value;
    mWritten = (sum > 0x7fffffffLL) ? 0x7fffffff : (Integer)sum;
}

ECode DataOutputStream::Write(
    /* [in] */ Integer byte)
{
    AutoLock lock(this);

    FAIL_RETURN(mOut->Write(byte));
    IncCount(1);
    return NOERROR;
}

ECode DataOutputStream::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    AutoLock lock(this);

    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    /* Asked without asking a signed sum to overflow: `offset + size`
       does not fit in an Integer for the widest of each, and what comes
       out is negative - which a compiler is free to suppose never
       happens, and does, so that asking about it asks about nothing. */
    if ((offset < 0) || (size < 0) || (offset > length) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    FAIL_RETURN(mOut->Write(buffer, offset, size));
    IncCount(size);
    return NOERROR;
}

ECode DataOutputStream::Size(
    /* [out] */ Integer& size)
{
    size = mWritten;
    return NOERROR;
}

ECode DataOutputStream::WriteBoolean(
    /* [in] */ Boolean value)
{
    FAIL_RETURN(mOut->Write(value ? 1 : 0));
    IncCount(1);
    return NOERROR;
}

ECode DataOutputStream::WriteByte(
    /* [in] */ Integer value)
{
    FAIL_RETURN(mOut->Write(value));
    IncCount(1);
    return NOERROR;
}

ECode DataOutputStream::WriteShort(
    /* [in] */ Integer value)
{
    // The low eight bits survive masking no matter whether the shift above
    // them sign extends, so `>>` is safe in place of the original `>>>`.
    FAIL_RETURN(mOut->Write((value >> 8) & 0xff));
    FAIL_RETURN(mOut->Write(value & 0xff));
    IncCount(2);
    return NOERROR;
}

ECode DataOutputStream::WriteChar(
    /* [in] */ Integer value)
{
    FAIL_RETURN(mOut->Write((value >> 8) & 0xff));
    FAIL_RETURN(mOut->Write(value & 0xff));
    IncCount(2);
    return NOERROR;
}

ECode DataOutputStream::WriteInt(
    /* [in] */ Integer value)
{
    FAIL_RETURN(mOut->Write((value >> 24) & 0xff));
    FAIL_RETURN(mOut->Write((value >> 16) & 0xff));
    FAIL_RETURN(mOut->Write((value >> 8) & 0xff));
    FAIL_RETURN(mOut->Write(value & 0xff));
    IncCount(4);
    return NOERROR;
}

ECode DataOutputStream::WriteLong(
    /* [in] */ Long value)
{
    for (Integer i = 0; i < 8; i++) {
        mWriteBuffer[i] = (Byte)((value >> ((7 - i) * 8)) & 0xff);
    }

    FAIL_RETURN(mOut->Write(mWriteBuffer, 0, 8));
    IncCount(8);
    return NOERROR;
}

ECode DataOutputStream::WriteFloat(
    /* [in] */ Float value)
{
    return WriteInt(Math::FloatToIntegerBits(value));
}

ECode DataOutputStream::WriteDouble(
    /* [in] */ Double value)
{
    return WriteLong(Math::DoubleToLongBits(value));
}

ECode DataOutputStream::WriteBytes(
    /* [in] */ const String& s)
{
    if (s.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // One byte per character, the high eight bits discarded. A character here
    // is a unit of sixteen bits rather than a code point: a point above U+FFFF
    // is two characters and so gives two bytes, which is what java writes when
    // the same text is handed to it.
    Array<Short> units = s.GetUTF16Chars();
    Integer length = (Integer)units.GetLength();
    for (Integer i = 0; i < length; i++) {
        FAIL_RETURN(mOut->Write((Integer)(units[i] & 0xff)));
    }

    IncCount(length);
    return NOERROR;
}

ECode DataOutputStream::WriteChars(
    /* [in] */ const String& s)
{
    if (s.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // Sixteen bits per character, as two bytes the high one first; a code point
    // above U+FFFF is the two units it is written as in java, so it takes four
    // bytes here as it does there.
    Array<Short> units = s.GetUTF16Chars();
    Integer length = (Integer)units.GetLength();
    for (Integer i = 0; i < length; i++) {
        Integer c = (Integer)(units[i] & 0xffff);
        FAIL_RETURN(mOut->Write((c >> 8) & 0xff));
        FAIL_RETURN(mOut->Write(c & 0xff));
    }

    IncCount(length * 2);
    return NOERROR;
}

ECode DataOutputStream::EncodeUTF(
    /* [in] */ const String& s,
    /* [out] */ Array<Byte>& encoded)
{
    Integer length = s.GetLength();
    Integer utfLength = 0;

    // Sizing pass: u0000 falls into the two byte branch on purpose, which is
    // what makes this modified UTF-8 rather than plain UTF-8. A code point
    // above uffff is carried by its two UTF-16 surrogates, so it costs twice
    // as much as a character that already fits in one.
    for (Integer i = 0; i < length; i++) {
        Char c = s.GetChar(i);
        if ((c >= 0x0001) && (c <= 0x007f)) {
            utfLength += 1;
        } else if (c > 0x07ff) {
            utfLength += (c > 0xffff) ? 6 : 3;
        } else {
            utfLength += 2;
        }
    }

    if (utfLength > 65535) {
        Logger::E("DataOutputStream", "encoded string too long");
        return E_UTF_DATA_FORMAT_EXCEPTION;
    }

    encoded = Array<Byte>(utfLength + 2);
    if (encoded.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    encoded[0] = (Byte)((utfLength >> 8) & 0xff);
    encoded[1] = (Byte)(utfLength & 0xff);

    Integer count = 2;
    for (Integer i = 0; i < length; i++) {
        Char c = s.GetChar(i);
        if ((c >= 0x0001) && (c <= 0x007f)) {
            encoded[count++] = (Byte)c;
        } else if (c > 0x07ff) {
            if (c > 0xffff) {
                // Same idea as the original's charAt pair: write the high
                // surrogate, then the low one, each in three byte form.
                Integer supplementary = c - 0x10000;
                count = PutThreeByteUTF(encoded, count, 0xd800 + (supplementary >> 10));
                count = PutThreeByteUTF(encoded, count, 0xdc00 + (supplementary & 0x3ff));
            } else {
                count = PutThreeByteUTF(encoded, count, c);
            }
        } else {
            encoded[count++] = (Byte)(0xc0 | ((c >> 6) & 0x1f));
            encoded[count++] = (Byte)(0x80 | (c & 0x3f));
        }
    }

    return NOERROR;
}

ECode DataOutputStream::WriteUTF(
    /* [in] */ const String& s)
{
    if (s.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Array<Byte> encoded;
    FAIL_RETURN(EncodeUTF(s, encoded));

    // Going through the buffer aware override keeps the counter in step.
    return Write(encoded, 0, (Integer)encoded.GetLength());
}

}  // namespace io
}  // namespace como
