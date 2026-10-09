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

#include "como/core/Math.h"
#include "como/io/DataInputStream.h"
#include <comolog.h>

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Math;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_2(DataInputStream, FilterInputStream, IDataInputStream, IDataInput);

ECode DataInputStream::Constructor(
    /* [in] */ IInputStream* inputStream)
{
    if (nullptr == inputStream) {
        return E_NULL_POINTER_EXCEPTION;
    }

    mIn = inputStream;
    mReadBuffer = Array<Byte>(8);
    if (mReadBuffer.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode DataInputStream::ReadFully(
    /* [out] */ Array<Byte>& buffer)
{
    return ReadFully(buffer, 0, (Integer)buffer.GetLength());
}

ECode DataInputStream::ReadFully(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    if (size < 0) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer length = (Integer)buffer.GetLength();
    /* Asked without asking a signed sum to overflow: `offset + size`
       does not fit in an Integer for the widest of each, and what comes
       out is negative - which a compiler is free to suppose never
       happens, and does, so that asking about it asks about nothing. */
    if ((offset < 0) || (size < 0) || (offset > length) ||
        (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer n = 0;
    while (n < size) {
        Integer count = 0;
        FAIL_RETURN(mIn->Read(buffer, offset + n, size - n, count));

        // A stream reporting neither progress nor end of stream would spin
        // here forever, so anything short of real progress counts as end of
        // stream rather than being retried.
        if (count <= 0) {
            Logger::E("DataInputStream", "End of stream reached before filling the buffer");
            return E_EOF_EXCEPTION;
        }
        n += count;
    }

    return NOERROR;
}

ECode DataInputStream::SkipBytes(
    /* [in] */ Integer count,
    /* [out] */ Integer& number)
{
    Integer total = 0;
    number = 0;

    while (total < count) {
        Long skipped = 0;
        FAIL_RETURN(mIn->Skip((Long)(count - total), skipped));
        if (skipped <= 0) {
            break;
        }
        total += (Integer)skipped;
    }

    number = total;
    return NOERROR;
}

ECode DataInputStream::ReadBoolean(
    /* [out] */ Boolean& value)
{
    Integer ch = 0;
    FAIL_RETURN(mIn->Read(ch));
    if (ch < 0) {
        Logger::E("DataInputStream", "End of stream reached");
        return E_EOF_EXCEPTION;
    }

    value = (ch != 0);
    return NOERROR;
}

ECode DataInputStream::ReadByte(
    /* [out] */ Byte& value)
{
    Integer ch = 0;
    FAIL_RETURN(mIn->Read(ch));
    if (ch < 0) {
        Logger::E("DataInputStream", "End of stream reached");
        return E_EOF_EXCEPTION;
    }

    value = (Byte)ch;
    return NOERROR;
}

ECode DataInputStream::ReadUnsignedByte(
    /* [out] */ Integer& value)
{
    Integer ch = 0;
    FAIL_RETURN(mIn->Read(ch));
    if (ch < 0) {
        Logger::E("DataInputStream", "End of stream reached");
        return E_EOF_EXCEPTION;
    }

    value = ch;
    return NOERROR;
}

ECode DataInputStream::ReadShort(
    /* [out] */ Short& value)
{
    Integer ch1 = 0;
    Integer ch2 = 0;
    FAIL_RETURN(mIn->Read(ch1));
    FAIL_RETURN(mIn->Read(ch2));
    // Reading both bytes before testing keeps end of stream on the first one
    // from being mistaken for a legitimate value.
    if ((ch1 | ch2) < 0) {
        Logger::E("DataInputStream", "End of stream reached");
        return E_EOF_EXCEPTION;
    }

    value = (Short)((ch1 << 8) + ch2);
    return NOERROR;
}

ECode DataInputStream::ReadUnsignedShort(
    /* [out] */ Integer& value)
{
    Integer ch1 = 0;
    Integer ch2 = 0;
    FAIL_RETURN(mIn->Read(ch1));
    FAIL_RETURN(mIn->Read(ch2));
    if ((ch1 | ch2) < 0) {
        Logger::E("DataInputStream", "End of stream reached");
        return E_EOF_EXCEPTION;
    }

    value = (ch1 << 8) + ch2;
    return NOERROR;
}

ECode DataInputStream::ReadChar(
    /* [out] */ Char& value)
{
    Integer ch1 = 0;
    Integer ch2 = 0;
    FAIL_RETURN(mIn->Read(ch1));
    FAIL_RETURN(mIn->Read(ch2));
    if ((ch1 | ch2) < 0) {
        Logger::E("DataInputStream", "End of stream reached");
        return E_EOF_EXCEPTION;
    }

    value = (Char)((ch1 << 8) + ch2);
    return NOERROR;
}

ECode DataInputStream::ReadInt(
    /* [out] */ Integer& value)
{
    Integer ch1 = 0;
    Integer ch2 = 0;
    Integer ch3 = 0;
    Integer ch4 = 0;
    FAIL_RETURN(mIn->Read(ch1));
    FAIL_RETURN(mIn->Read(ch2));
    FAIL_RETURN(mIn->Read(ch3));
    FAIL_RETURN(mIn->Read(ch4));
    if ((ch1 | ch2 | ch3 | ch4) < 0) {
        Logger::E("DataInputStream", "End of stream reached");
        return E_EOF_EXCEPTION;
    }

    value = (ch1 << 24) + (ch2 << 16) + (ch3 << 8) + ch4;
    return NOERROR;
}

ECode DataInputStream::ReadLong(
    /* [out] */ Long& value)
{
    FAIL_RETURN(ReadFully(mReadBuffer, 0, 8));

    // Masking each byte keeps every shift operand non negative, which rules
    // out the undefined behaviour a signed left shift of a negative would be.
    value = ((Long)(mReadBuffer[0] & 0xff) << 56) | ((Long)(mReadBuffer[1] & 0xff) << 48) |
            ((Long)(mReadBuffer[2] & 0xff) << 40) | ((Long)(mReadBuffer[3] & 0xff) << 32) |
            ((Long)(mReadBuffer[4] & 0xff) << 24) | ((Long)(mReadBuffer[5] & 0xff) << 16) |
            ((Long)(mReadBuffer[6] & 0xff) << 8) | ((Long)(mReadBuffer[7] & 0xff));
    return NOERROR;
}

ECode DataInputStream::ReadFloat(
    /* [out] */ Float& value)
{
    Integer bits = 0;
    FAIL_RETURN(ReadInt(bits));

    value = Math::IntegerBitsToFloat(bits);
    return NOERROR;
}

ECode DataInputStream::ReadDouble(
    /* [out] */ Double& value)
{
    Long bits = 0;
    FAIL_RETURN(ReadLong(bits));

    value = Math::LongBitsToDouble(bits);
    return NOERROR;
}

ECode DataInputStream::ReadUTF(
    /* [out] */ String& value)
{
    Integer utfLength = 0;
    FAIL_RETURN(ReadUnsignedShort(utfLength));

    if (utfLength == 0) {
        value = String("");
        return NOERROR;
    }

    Array<Byte> bytes(utfLength);
    if (bytes.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(ReadFully(bytes, 0, utfLength));

    // A modified UTF-8 sequence never produces more characters than it has
    // bytes: one, two and three byte forms all yield exactly one character.
    Array<Char> chars(utfLength);
    if (chars.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    Integer count = 0;
    Integer produced = 0;

    // The one byte run is peeled off first, exactly as the original does.
    while (count < utfLength) {
        Integer c = bytes[count] & 0xff;
        if (c > 127) {
            break;
        }
        count++;
        chars[produced++] = (Char)c;
    }

    while (count < utfLength) {
        Integer c = bytes[count] & 0xff;
        Integer c2 = 0;
        Integer c3 = 0;

        if ((c >> 4) <= 7) {
            // 0xxxxxxx
            count++;
            chars[produced++] = (Char)c;
        } else if (((c >> 4) == 12) || ((c >> 4) == 13)) {
            // 110x xxxx  10xx xxxx
            count += 2;
            if (count > utfLength) {
                Logger::E("DataInputStream", "malformed input: partial character at end");
                return E_UTF_DATA_FORMAT_EXCEPTION;
            }
            c2 = bytes[count - 1];
            if ((c2 & 0xc0) != 0x80) {
                Logger::E("DataInputStream", "malformed input around byte");
                return E_UTF_DATA_FORMAT_EXCEPTION;
            }
            chars[produced++] = (Char)(((c & 0x1f) << 6) | (c2 & 0x3f));
        } else if ((c >> 4) == 14) {
            // 1110 xxxx  10xx xxxx  10xx xxxx
            count += 3;
            if (count > utfLength) {
                Logger::E("DataInputStream", "malformed input: partial character at end");
                return E_UTF_DATA_FORMAT_EXCEPTION;
            }
            c2 = bytes[count - 2];
            c3 = bytes[count - 1];
            if (((c2 & 0xc0) != 0x80) || ((c3 & 0xc0) != 0x80)) {
                Logger::E("DataInputStream", "malformed input around byte");
                return E_UTF_DATA_FORMAT_EXCEPTION;
            }
            Integer ch = ((c & 0x0f) << 12) | ((c2 & 0x3f) << 6) | (c3 & 0x3f);

            // A code point above uffff arrives as a surrogate pair, each half
            // in its own three byte sequence. A String holds whole code
            // points, so the pair is folded back into one character here.
            if ((ch >= 0xd800) && (ch <= 0xdbff) && ((count + 3) <= utfLength)) {
                Integer d = bytes[count] & 0xff;
                Integer d2 = bytes[count + 1] & 0xff;
                Integer d3 = bytes[count + 2] & 0xff;
                if (((d >> 4) == 14) && ((d2 & 0xc0) == 0x80) && ((d3 & 0xc0) == 0x80)) {
                    Integer low = ((d & 0x0f) << 12) | ((d2 & 0x3f) << 6) | (d3 & 0x3f);
                    if ((low >= 0xdc00) && (low <= 0xdfff)) {
                        ch = 0x10000 + ((ch - 0xd800) << 10) + (low - 0xdc00);
                        count += 3;
                    }
                }
            }
            chars[produced++] = (Char)ch;
        } else {
            // 10xx xxxx, 1111 xxxx
            Logger::E("DataInputStream", "malformed input around byte");
            return E_UTF_DATA_FORMAT_EXCEPTION;
        }
    }

    value = String(chars, 0, produced);
    return NOERROR;
}

}  // namespace io
}  // namespace como
