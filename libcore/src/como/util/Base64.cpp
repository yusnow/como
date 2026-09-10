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

#include "como/util/Arrays.h"
#include "como/util/Base64.h"
#include <comolog.h>
#include <string.h>

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace util {

//--------------------------------------------------------------------------
// Lookup tables
//--------------------------------------------------------------------------

/**
 * "Table 1: The Base64 Alphabet" of RFC 4648, reused by RFC 2045.
 */
static const char TO_BASE64[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/**
 * "Table 2: The URL and Filename safe Base64 Alphabet" of RFC 4648, where '+'
 * and '/' are replaced by '-' and '_'.
 */
static const char TO_BASE64_URL[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

/**
 * RFC 2045 asks for lines of no more than 76 characters each.
 */
static const Integer MIME_LINE_MAX = 76;

static Array<Integer> MakeFromBase64(
    /* [in] */ const char* alphabet)
{
    Array<Integer> table(256);
    if (table.IsNull()) {
        return table;
    }

    Integer* values = table.GetPayload();
    for (Integer i = 0;  i < 256;  i++) {
        values[i] = -1;
    }
    for (Integer i = 0;  alphabet[i] != '\0';  i++) {
        values[(Integer)(Byte)alphabet[i]] = i;
    }
    // '=' maps to -2 so the decoder can tell padding apart from a byte that is
    // simply not in the alphabet, which maps to -1.
    values[(Integer)'='] = -2;

    return table;
}

static Array<Byte> MakeCRLF()
{
    Array<Byte> crlf(2);
    if (!crlf.IsNull()) {
        crlf.GetPayload()[0] = (Byte)'\r';
        crlf.GetPayload()[1] = (Byte)'\n';
    }
    return crlf;
}

static const Array<Byte>& CRLF()
{
    static const Array<Byte> crlf = MakeCRLF();
    return crlf;
}

const Array<Integer>& Base64::Decoder::FromBase64()
{
    static const Array<Integer> table = MakeFromBase64(TO_BASE64);
    return table;
}

const Array<Integer>& Base64::Decoder::FromBase64URL()
{
    static const Array<Integer> table = MakeFromBase64(TO_BASE64_URL);
    return table;
}

const Array<Integer>& Base64::Decoder::Table() const
{
    return mIsURL ? FromBase64URL() : FromBase64();
}

//--------------------------------------------------------------------------
// Base64::Encoder
//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(Base64::Encoder, LightRefBase, IBase64Encoder);

Integer Base64::Encoder::OutLength(
    /* [in] */ Integer srcLength) const
{
    Integer length;
    if (mDoPadding) {
        length = 4 * ((srcLength + 2) / 3);
    }
    else {
        Integer n = srcLength % 3;
        length = 4 * (srcLength / 3) + (n == 0 ? 0 : n + 1);
    }
    if (mLineMax > 0) {                             // line separators
        length += (length - 1) / mLineMax * (Integer)mNewline.GetLength();
    }
    return length;
}

ECode Base64::Encoder::Encode0(
    /* [in] */ const Array<Byte>& src,
    /* [in] */ Integer off,
    /* [in] */ Integer end,
    /* [in] */ const Array<Byte>& dst,
    /* [out] */ Integer& number) const
{
    const char* base64 = mIsURL ? TO_BASE64_URL : TO_BASE64;
    const Byte* in = src.GetPayload();
    Byte* out = dst.GetPayload();

    Integer sp = off;
    Integer slen = (end - off) / 3 * 3;
    Integer sl = off + slen;
    if ((mLineMax > 0) && (slen > mLineMax / 4 * 3)) {
        slen = mLineMax / 4 * 3;
    }

    Integer dp = 0;
    while (sp < sl) {
        Integer sl0 = (sp + slen < sl) ? (sp + slen) : sl;
        for (Integer sp0 = sp, dp0 = dp;  sp0 < sl0;  ) {
            Integer bits = (((Integer)in[sp0++] & 0xff) << 16)
                         | (((Integer)in[sp0++] & 0xff) << 8)
                         |  ((Integer)in[sp0++] & 0xff);
            out[dp0++] = (Byte)base64[(bits >> 18) & 0x3f];
            out[dp0++] = (Byte)base64[(bits >> 12) & 0x3f];
            out[dp0++] = (Byte)base64[(bits >> 6) & 0x3f];
            out[dp0++] = (Byte)base64[bits & 0x3f];
        }
        Integer dlen = (sl0 - sp) / 3 * 4;
        dp += dlen;
        sp = sl0;
        if ((dlen == mLineMax) && (sp < end)) {
            for (Integer i = 0;  i < (Integer)mNewline.GetLength();  i++) {
                out[dp++] = mNewline[i];
            }
        }
    }

    if (sp < end) {                                 // 1 or 2 leftover bytes
        Integer b0 = (Integer)in[sp++] & 0xff;
        out[dp++] = (Byte)base64[b0 >> 2];
        if (sp == end) {
            out[dp++] = (Byte)base64[(b0 << 4) & 0x3f];
            if (mDoPadding) {
                out[dp++] = (Byte)'=';
                out[dp++] = (Byte)'=';
            }
        }
        else {
            Integer b1 = (Integer)in[sp++] & 0xff;
            out[dp++] = (Byte)base64[(b0 << 4) & 0x3f | (b1 >> 4)];
            out[dp++] = (Byte)base64[(b1 << 2) & 0x3f];
            if (mDoPadding) {
                out[dp++] = (Byte)'=';
            }
        }
    }

    number = dp;
    return NOERROR;
}

ECode Base64::Encoder::Encode(
    /* [in] */ const Array<Byte>& src,
    /* [out] */ Array<Byte>& dst)
{
    if (src.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Integer length = OutLength((Integer)src.GetLength());
    Array<Byte> buffer;
    if (length > 0) {
        buffer = Array<Byte>(length);
        if (buffer.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
    }

    Integer number = 0;
    ECode ec = Encode0(src, 0, (Integer)src.GetLength(), buffer, number);
    if (FAILED(ec)) {
        return ec;
    }

    if (number == length) {
        dst = buffer;
        return NOERROR;
    }
    if (number == 0) {
        dst = Array<Byte>::Null();
        return NOERROR;
    }

    // Java: Arrays.copyOf(dst, ret)
    return Arrays::CopyOf(buffer, number, &dst);
}

ECode Base64::Encoder::Encode(
    /* [in] */ const Array<Byte>& src,
    /* [in] */ const Array<Byte>& dst,
    /* [out] */ Integer& number)
{
    if (src.IsNull() || dst.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    if (dst.GetLength() < OutLength((Integer)src.GetLength())) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return Encode0(src, 0, (Integer)src.GetLength(), dst, number);
}

ECode Base64::Encoder::EncodeToString(
    /* [in] */ const Array<Byte>& src,
    /* [out] */ String& dst)
{
    Array<Byte> encoded;
    ECode ec = Encode(src, encoded);
    if (FAILED(ec)) {
        return ec;
    }

    Integer length = (Integer)encoded.GetLength();
    if (length == 0) {
        dst = String("");
        return NOERROR;
    }

    // Java: new String(encoded, ISO_8859_1). The Base64 alphabet is pure
    // ASCII, so widening every byte to a Char is exact. Going through
    // String(Array<Byte>) instead would drop the last byte, because its bounds
    // check reserves one byte for a trailing zero.
    Array<Char> chars(length);
    if (chars.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    const Byte* bytes = encoded.GetPayload();
    Char* out = chars.GetPayload();
    for (Integer i = 0;  i < length;  i++) {
        out[i] = (Char)(bytes[i] & 0xff);
    }

    dst = String(chars, 0, length);
    return NOERROR;
}

ECode Base64::Encoder::WithoutPadding(
    /* [out] */ AutoPtr<IBase64Encoder>& encoder)
{
    if (!mDoPadding) {
        encoder = this;
        return NOERROR;
    }

    encoder = new Encoder(mIsURL, mNewline, mLineMax, false);
    return NOERROR;
}

ECode Base64::Encoder::Wrap(
    /* [in] */ io::IOutputStream* os,
    /* [out] */ AutoPtr<io::IOutputStream>& stream)
{
    if (os == nullptr) {
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<EncOutputStream> eos =
            new EncOutputStream(os, mIsURL, mNewline, mLineMax, mDoPadding);
    if (eos == nullptr) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    stream = (io::IOutputStream*)eos.Get();
    return NOERROR;
}

//--------------------------------------------------------------------------
// Base64::EncOutputStream
//--------------------------------------------------------------------------

ECode Base64::EncOutputStream::Write(
    /* [in] */ Integer byte)
{
    if (mSingle.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mSingle[0] = (Byte)(byte & 0xff);
    return Write(mSingle, 0, 1);
}

ECode Base64::EncOutputStream::CheckNewline()
{
    if (mLinePos == mLineMax) {
        FAIL_RETURN(mOut->Write(mNewline));
        mLinePos = 0;
    }
    return NOERROR;
}

ECode Base64::EncOutputStream::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    if (mClosed) {
        Logger::E("Base64", "Stream is closed");
        return E_IO_EXCEPTION;
    }
    if ((offset < 0) || (size < 0) || (size > buffer.GetLength() - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        return NOERROR;
    }

    const char* base64 = mIsURL ? TO_BASE64_URL : TO_BASE64;
    const Byte* in = buffer.GetPayload();
    Integer off = offset;
    Integer len = size;

    if (mLeftover != 0) {
        if (mLeftover == 1) {
            mB1 = (Integer)in[off++] & 0xff;
            len--;
            if (len == 0) {
                mLeftover++;
                return NOERROR;
            }
        }
        mB2 = (Integer)in[off++] & 0xff;
        len--;
        FAIL_RETURN(CheckNewline());
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[mB0 >> 2]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[(mB0 << 4) & 0x3f | (mB1 >> 4)]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[(mB1 << 2) & 0x3f | (mB2 >> 6)]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[mB2 & 0x3f]));
        mLinePos += 4;
    }

    Integer nBits24 = len / 3;
    mLeftover = len - (nBits24 * 3);
    while (nBits24-- > 0) {
        FAIL_RETURN(CheckNewline());
        Integer bits = (((Integer)in[off++] & 0xff) << 16)
                     | (((Integer)in[off++] & 0xff) << 8)
                     |  ((Integer)in[off++] & 0xff);
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[(bits >> 18) & 0x3f]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[(bits >> 12) & 0x3f]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[(bits >> 6) & 0x3f]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[bits & 0x3f]));
        mLinePos += 4;
    }

    if (mLeftover == 1) {
        mB0 = (Integer)in[off++] & 0xff;
    }
    else if (mLeftover == 2) {
        mB0 = (Integer)in[off++] & 0xff;
        mB1 = (Integer)in[off++] & 0xff;
    }

    return NOERROR;
}

ECode Base64::EncOutputStream::Close()
{
    if (mClosed) {
        return NOERROR;
    }

    mClosed = true;
    const char* base64 = mIsURL ? TO_BASE64_URL : TO_BASE64;
    if (mLeftover == 1) {
        FAIL_RETURN(CheckNewline());
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[mB0 >> 2]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[(mB0 << 4) & 0x3f]));
        if (mDoPadding) {
            FAIL_RETURN(mOut->Write((Integer)'='));
            FAIL_RETURN(mOut->Write((Integer)'='));
        }
    }
    else if (mLeftover == 2) {
        FAIL_RETURN(CheckNewline());
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[mB0 >> 2]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[(mB0 << 4) & 0x3f | (mB1 >> 4)]));
        FAIL_RETURN(mOut->Write((Integer)(Byte)base64[(mB1 << 2) & 0x3f]));
        if (mDoPadding) {
            FAIL_RETURN(mOut->Write((Integer)'='));
        }
    }
    mLeftover = 0;

    return mOut->Close();
}

//--------------------------------------------------------------------------
// Base64::Decoder
//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(Base64::Decoder, LightRefBase, IBase64Decoder);

ECode Base64::Decoder::OutLength(
    /* [in] */ const Array<Byte>& src,
    /* [in] */ Integer sp,
    /* [in] */ Integer sl,
    /* [out] */ Integer& length) const
{
    const Integer* values = Table().GetPayload();
    const Byte* in = src.GetPayload();

    Integer paddings = 0;
    Integer len = sl - sp;
    if (len == 0) {
        length = 0;
        return NOERROR;
    }
    if (len < 2) {
        if (mIsMIME && (values[0] == -1)) {
            length = 0;
            return NOERROR;
        }
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (mIsMIME) {
        // Scan all bytes to fill out all non-alphabet. A performance
        // trade-off of pre-scan or Arrays.copyOf.
        Integer n = 0;
        while (sp < sl) {
            Integer b = (Integer)in[sp++] & 0xff;
            if (b == '=') {
                len -= (sl - sp + 1);
                break;
            }
            if (values[b] == -1) {
                n++;
            }
        }
        len -= n;
    }
    else {
        if (in[sl - 1] == (Byte)'=') {
            paddings++;
            if (in[sl - 2] == (Byte)'=') {
                paddings++;
            }
        }
    }

    if ((paddings == 0) && ((len & 0x3) != 0)) {
        paddings = 4 - (len & 0x3);
    }
    length = 3 * ((len + 3) / 4) - paddings;
    return NOERROR;
}

ECode Base64::Decoder::Decode0(
    /* [in] */ const Array<Byte>& src,
    /* [in] */ Integer sp,
    /* [in] */ Integer sl,
    /* [in] */ const Array<Byte>& dst,
    /* [out] */ Integer& number) const
{
    const Integer* values = Table().GetPayload();
    const Byte* in = src.GetPayload();
    Byte* out = dst.GetPayload();

    Integer dp = 0;
    Integer bits = 0;
    Integer shiftto = 18;                   // pos of first byte of 4-byte atom
    while (sp < sl) {
        Integer b = values[(Integer)in[sp++] & 0xff];
        if (b < 0) {
            if (b == -2) {                  // padding byte '='
                // =     shiftto==18 unnecessary padding
                // x=    shiftto==12 a dangling single x
                // x     to be handled together with non-padding case
                // xx=   shiftto==6&&sp==sl missing last =
                // xx=y  shiftto==6 last is not =
                if (((shiftto == 6) && ((sp == sl) || (in[sp++] != (Byte)'=')))
                        || (shiftto == 18)) {
                    return E_ILLEGAL_ARGUMENT_EXCEPTION;
                }
                break;
            }
            if (mIsMIME) {                  // skip it for rfc2045
                continue;
            }
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        bits |= (b << shiftto);
        shiftto -= 6;
        if (shiftto < 0) {
            out[dp++] = (Byte)(bits >> 16);
            out[dp++] = (Byte)(bits >> 8);
            out[dp++] = (Byte)bits;
            shiftto = 18;
            bits = 0;
        }
    }

    // reached end of byte array or hit padding '=' characters.
    if (shiftto == 6) {
        out[dp++] = (Byte)(bits >> 16);
    }
    else if (shiftto == 0) {
        out[dp++] = (Byte)(bits >> 16);
        out[dp++] = (Byte)(bits >> 8);
    }
    else if (shiftto == 12) {
        // dangling single "x", incorrectly encoded.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // anything left is invalid, if is not MIME.
    // if MIME, ignore all non-base64 character
    while (sp < sl) {
        if (mIsMIME && (values[(Integer)in[sp++] & 0xff] < 0)) {
            continue;
        }
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    number = dp;
    return NOERROR;
}

ECode Base64::Decoder::Decode(
    /* [in] */ const Array<Byte>& src,
    /* [out] */ Array<Byte>& dst)
{
    if (src.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Integer length = 0;
    ECode ec = OutLength(src, 0, (Integer)src.GetLength(), length);
    if (FAILED(ec)) {
        return ec;
    }

    Array<Byte> buffer;
    if (length > 0) {
        buffer = Array<Byte>(length);
        if (buffer.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
    }

    Integer number = 0;
    ec = Decode0(src, 0, (Integer)src.GetLength(), buffer, number);
    if (FAILED(ec)) {
        return ec;
    }

    if (number == length) {
        dst = buffer;
        return NOERROR;
    }
    if (number == 0) {
        dst = Array<Byte>::Null();
        return NOERROR;
    }

    // Java: Arrays.copyOf(dst, ret)
    return Arrays::CopyOf(buffer, number, &dst);
}

ECode Base64::Decoder::Decode(
    /* [in] */ const String& src,
    /* [out] */ Array<Byte>& dst)
{
    if (src.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // Java: src.getBytes(StandardCharsets.ISO_8859_1). The Base64 alphabet is
    // pure ASCII, so the UTF-8 bytes String keeps internally are the same bytes.
    Integer length = src.GetByteLength();
    if (length == 0) {
        dst = Array<Byte>::Null();
        return NOERROR;
    }

    Array<Byte> bytes(length);
    if (bytes.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    memcpy(bytes.GetPayload(), src.string(), length);

    return Decode(bytes, dst);
}

ECode Base64::Decoder::Decode(
    /* [in] */ const Array<Byte>& src,
    /* [in] */ const Array<Byte>& dst,
    /* [out] */ Integer& number)
{
    if (src.IsNull() || dst.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Integer length = 0;
    ECode ec = OutLength(src, 0, (Integer)src.GetLength(), length);
    if (FAILED(ec)) {
        return ec;
    }
    if (dst.GetLength() < length) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return Decode0(src, 0, (Integer)src.GetLength(), dst, number);
}

ECode Base64::Decoder::Wrap(
    /* [in] */ io::IInputStream* is,
    /* [out] */ AutoPtr<io::IInputStream>& stream)
{
    if (is == nullptr) {
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<DecInputStream> dis = new DecInputStream(is, mIsURL, mIsMIME);
    if (dis == nullptr) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    stream = (io::IInputStream*)dis.Get();
    return NOERROR;
}

//--------------------------------------------------------------------------
// Base64::DecInputStream
//--------------------------------------------------------------------------

const Array<Integer>& Base64::DecInputStream::Table() const
{
    return mIsURL ? Decoder::FromBase64URL() : Decoder::FromBase64();
}

ECode Base64::DecInputStream::Read(
    /* [out] */ Integer& value)
{
    if (mSingle.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    Integer number;
    FAIL_RETURN(Read(mSingle, 0, 1, number));
    value = (number == -1) ? -1 : ((Integer)mSingle[0] & 0xff);
    return NOERROR;
}

ECode Base64::DecInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    if (mClosed) {
        Logger::E("Base64", "Stream is closed");
        return E_IO_EXCEPTION;
    }
    if (mEof && (mNextOut < 0)) {                   // eof and no leftover
        number = -1;
        return NOERROR;
    }
    if ((offset < 0) || (size < 0) || (size > buffer.GetLength() - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    const Integer* values = Table().GetPayload();
    Byte* out = buffer.GetPayload();
    Integer oldOff = offset;
    Integer off = offset;
    Integer len = size;

    if (mNextOut >= 0) {                            // leftover output byte(s)
        do {
            if (len == 0) {
                number = off - oldOff;
                return NOERROR;
            }
            out[off++] = (Byte)(mBits >> mNextOut);
            len--;
            mNextOut -= 8;
        } while (mNextOut >= 0);
        mBits = 0;
    }

    while (len > 0) {
        Integer v;
        FAIL_RETURN(mIn->Read(v));

        if (v == -1) {
            mEof = true;
            if (mNextIn != 18) {
                if (mNextIn == 12) {
                    Logger::E("Base64", "Base64 stream has one un-decoded dangling byte.");
                    return E_IO_EXCEPTION;
                }
                // treat ending xx/xxx without padding character legal.
                // same logic as v == '=' below
                out[off++] = (Byte)(mBits >> 16);
                len--;
                if (mNextIn == 0) {                 // only one padding byte
                    if (len == 0) {                 // no enough output space
                        mBits >>= 8;                // shift to lowest byte
                        mNextOut = 0;
                    }
                    else {
                        out[off++] = (Byte)(mBits >> 8);
                    }
                }
            }
            number = (off == oldOff) ? -1 : (off - oldOff);
            return NOERROR;
        }

        if (v == '=') {                             // padding byte(s)
            // =     nextin==18 unnecessary padding
            // x=    nextin==12 dangling x, invalid unit
            // xx=   nextin==6 && missing last '='
            // xx=y  or last is not '='
            Boolean illegal = (mNextIn == 18) || (mNextIn == 12);
            if (!illegal && (mNextIn == 6)) {
                Integer next;
                FAIL_RETURN(mIn->Read(next));
                illegal = (next != '=');
            }
            if (illegal) {
                Logger::E("Base64", "Illegal base64 ending sequence: %d", mNextIn);
                return E_IO_EXCEPTION;
            }
            out[off++] = (Byte)(mBits >> 16);
            len--;
            if (mNextIn == 0) {                     // only one padding byte
                if (len == 0) {                     // no enough output space
                    mBits >>= 8;                    // shift to lowest byte
                    mNextOut = 0;
                }
                else {
                    out[off++] = (Byte)(mBits >> 8);
                }
            }
            mEof = true;
            break;
        }

        Integer c = values[v];
        if (c == -1) {
            if (mIsMIME) {                          // skip it for rfc2045
                continue;
            }
            Logger::E("Base64", "Illegal base64 character %d", c);
            return E_IO_EXCEPTION;
        }
        mBits |= (c << mNextIn);
        if (mNextIn == 0) {
            mNextIn = 18;                           // clear for next
            mNextOut = 16;
            while (mNextOut >= 0) {
                out[off++] = (Byte)(mBits >> mNextOut);
                len--;
                mNextOut -= 8;
                if ((len == 0) && (mNextOut >= 0)) { // don't clean "mBits"
                    number = off - oldOff;
                    return NOERROR;
                }
            }
            mBits = 0;
        }
        else {
            mNextIn -= 6;
        }
    }

    number = off - oldOff;
    return NOERROR;
}

ECode Base64::DecInputStream::Available(
    /* [out] */ Integer& number)
{
    if (mClosed) {
        Logger::E("Base64", "Stream is closed");
        return E_IO_EXCEPTION;
    }
    return mIn->Available(number);
}

ECode Base64::DecInputStream::Close()
{
    if (mClosed) {
        return NOERROR;
    }

    mClosed = true;
    return mIn->Close();
}

//--------------------------------------------------------------------------
// Base64
//--------------------------------------------------------------------------

AutoPtr<IBase64Encoder> Base64::GetEncoder()
{
    static AutoPtr<IBase64Encoder> RFC4648 =
            new Encoder(false, Array<Byte>::Null(), -1, true);
    return RFC4648;
}

AutoPtr<IBase64Encoder> Base64::GetUrlEncoder()
{
    static AutoPtr<IBase64Encoder> RFC4648_URLSAFE =
            new Encoder(true, Array<Byte>::Null(), -1, true);
    return RFC4648_URLSAFE;
}

AutoPtr<IBase64Encoder> Base64::GetMimeEncoder()
{
    static AutoPtr<IBase64Encoder> RFC2045 =
            new Encoder(false, CRLF(), MIME_LINE_MAX, true);
    return RFC2045;
}

ECode Base64::GetMimeEncoder(
    /* [in] */ Integer lineLength,
    /* [in] */ const Array<Byte>& lineSeparator,
    /* [out] */ AutoPtr<IBase64Encoder>& encoder)
{
    if (lineSeparator.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    const Integer* values = Decoder::FromBase64().GetPayload();
    const Byte* separator = lineSeparator.GetPayload();
    for (Integer i = 0;  i < (Integer)lineSeparator.GetLength();  i++) {
        if (values[(Integer)separator[i] & 0xff] != -1) {
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
    }

    if (lineLength <= 0) {
        encoder = GetEncoder();
        return NOERROR;
    }

    encoder = new Encoder(false, lineSeparator, (lineLength >> 2) << 2, true);
    return NOERROR;
}

AutoPtr<IBase64Decoder> Base64::GetDecoder()
{
    static AutoPtr<IBase64Decoder> RFC4648 = new Decoder(false, false);
    return RFC4648;
}

AutoPtr<IBase64Decoder> Base64::GetUrlDecoder()
{
    static AutoPtr<IBase64Decoder> RFC4648_URLSAFE = new Decoder(true, false);
    return RFC4648_URLSAFE;
}

AutoPtr<IBase64Decoder> Base64::GetMimeDecoder()
{
    static AutoPtr<IBase64Decoder> RFC2045 = new Decoder(false, true);
    return RFC2045;
}

} // namespace util
} // namespace como
