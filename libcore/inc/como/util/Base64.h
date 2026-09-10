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

#ifndef __COMO_UTIL_BASE64_H__
#define __COMO_UTIL_BASE64_H__

#include "como/io/FilterOutputStream.h"
#include "como/io/InputStream.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.util.IBase64Decoder.h"
#include "como.util.IBase64Encoder.h"
#include <comoref.h>
#include <comosp.h>

namespace como {
namespace util {

/**
 * Static factories for the Base64 schemes described by RFC 4648 (Basic and URL
 * and Filename safe) and RFC 2045 (MIME), the COMO counterpart of
 * java.util.Base64.
 *
 * Java nests Encoder and Decoder inside Base64. COMO metadata cannot nest
 * types, so each one is backed by a top-level interface (IBase64Encoder /
 * IBase64Decoder) and the concrete classes stay nested here, the same shape
 * como::util::Locale::Category uses.
 *
 * The encoder and decoder instances handed out by the factories are shared and
 * immutable, so they are safe to use from several threads, like the Java ones.
 *
 * Not ported yet: encode(ByteBuffer) and decode(ByteBuffer), the ByteBuffer
 * flavours of the encode and decode methods.
 */
class COM_PUBLIC Base64
{
public:
    class Encoder
        : public LightRefBase
        , public IBase64Encoder
    {
    public:
        COMO_INTERFACE_DECL();

        inline Encoder(
            /* [in] */ Boolean isURL,
            /* [in] */ const Array<Byte>& newline,
            /* [in] */ Integer lineMax,
            /* [in] */ Boolean doPadding)
            : mIsURL(isURL)
            , mNewline(newline)
            , mLineMax(lineMax)
            , mDoPadding(doPadding)
        {}

        ECode Encode(
            /* [in] */ const Array<Byte>& src,
            /* [out] */ Array<Byte>& dst) override;

        ECode Encode(
            /* [in] */ const Array<Byte>& src,
            /* [in] */ const Array<Byte>& dst,
            /* [out] */ Integer& number) override;

        ECode EncodeToString(
            /* [in] */ const Array<Byte>& src,
            /* [out] */ String& dst) override;

        ECode WithoutPadding(
            /* [out] */ AutoPtr<IBase64Encoder>& encoder) override;

        ECode Wrap(
            /* [in] */ io::IOutputStream* os,
            /* [out] */ AutoPtr<io::IOutputStream>& stream) override;

    private:
        Integer OutLength(
            /* [in] */ Integer srcLength) const;

        ECode Encode0(
            /* [in] */ const Array<Byte>& src,
            /* [in] */ Integer off,
            /* [in] */ Integer end,
            /* [in] */ const Array<Byte>& dst,
            /* [out] */ Integer& number) const;

        Boolean mIsURL;
        Array<Byte> mNewline;
        Integer mLineMax;
        Boolean mDoPadding;
    };

    class Decoder
        : public LightRefBase
        , public IBase64Decoder
    {
    public:
        COMO_INTERFACE_DECL();

        inline Decoder(
            /* [in] */ Boolean isURL,
            /* [in] */ Boolean isMIME)
            : mIsURL(isURL)
            , mIsMIME(isMIME)
        {}

        ECode Decode(
            /* [in] */ const Array<Byte>& src,
            /* [out] */ Array<Byte>& dst) override;

        ECode Decode(
            /* [in] */ const String& src,
            /* [out] */ Array<Byte>& dst) override;

        ECode Decode(
            /* [in] */ const Array<Byte>& src,
            /* [in] */ const Array<Byte>& dst,
            /* [out] */ Integer& number) override;

        ECode Wrap(
            /* [in] */ io::IInputStream* is,
            /* [out] */ AutoPtr<io::IInputStream>& stream) override;

        /**
         * Lookup table that maps a byte of "The Base64 Alphabet" to its 6-bit
         * value. Bytes outside the alphabet map to -1 and the padding byte '='
         * maps to -2, so the decoder can tell the two cases apart.
         */
        static const Array<Integer>& FromBase64();

        /**
         * Lookup table for "URL and Filename safe Base64 Alphabet".
         */
        static const Array<Integer>& FromBase64URL();

    private:
        const Array<Integer>& Table() const;

        ECode OutLength(
            /* [in] */ const Array<Byte>& src,
            /* [in] */ Integer sp,
            /* [in] */ Integer sl,
            /* [out] */ Integer& length) const;

        ECode Decode0(
            /* [in] */ const Array<Byte>& src,
            /* [in] */ Integer sp,
            /* [in] */ Integer sl,
            /* [in] */ const Array<Byte>& dst,
            /* [out] */ Integer& number) const;

        Boolean mIsURL;
        Boolean mIsMIME;
    };

    /**
     * The COMO counterpart of java.util.Base64.EncOutputStream: a
     * FilterOutputStream that base64 encodes everything written to it. It is
     * handed out by Encoder::Wrap and is not meant to be used directly.
     *
     * The class is public only because COMO cannot express a private nested
     * class; treat it as an implementation detail.
     */
    class EncOutputStream
        : public io::FilterOutputStream
    {
    public:
        inline EncOutputStream(
            /* [in] */ io::IOutputStream* os,
            /* [in] */ Boolean isURL,
            /* [in] */ const Array<Byte>& newline,
            /* [in] */ Integer lineMax,
            /* [in] */ Boolean doPadding)
            : FilterOutputStream(os)
            , mSingle(1)
            , mIsURL(isURL)
            , mNewline(newline)
            , mLineMax(lineMax)
            , mDoPadding(doPadding)
        {}

        ECode Write(
            /* [in] */ Integer byte) override;

        ECode Write(
            /* [in] */ const Array<Byte>& buffer,
            /* [in] */ Integer offset,
            /* [in] */ Integer size) override;

        ECode Close() override;

        using io::OutputStream::Write;

    private:
        ECode CheckNewline();

        /**
         * Scratch buffer that Write(Integer) hands to
         * Write(Array, Integer, Integer), so a byte at a time does not allocate.
         */
        Array<Byte> mSingle;

        Boolean mIsURL;
        Array<Byte> mNewline;
        Integer mLineMax;
        Boolean mDoPadding;

        Integer mLeftover = 0;
        Integer mB0 = 0;
        Integer mB1 = 0;
        Integer mB2 = 0;
        Boolean mClosed = false;
        Integer mLinePos = 0;
    };

    /**
     * The COMO counterpart of java.util.Base64.DecInputStream: an InputStream
     * that base64 decodes the bytes read from an underlying stream. It is
     * handed out by Decoder::Wrap and is not meant to be used directly.
     *
     * Unlike EncOutputStream this does not extend FilterInputStream, because it
     * does not simply forward reads, it decodes them.
     *
     * The class is public only because COMO cannot express a private nested
     * class; treat it as an implementation detail.
     */
    class DecInputStream
        : public io::InputStream
    {
    public:
        inline DecInputStream(
            /* [in] */ io::IInputStream* is,
            /* [in] */ Boolean isURL,
            /* [in] */ Boolean isMIME)
            : mSingle(1)
            , mIsURL(isURL)
            , mIsMIME(isMIME)
            , mIn(is)
        {}

        ECode Read(
            /* [out] */ Integer& value) override;

        ECode Read(
            /* [out] */ Array<Byte>& buffer,
            /* [in] */ Integer offset,
            /* [in] */ Integer size,
            /* [out] */ Integer& number) override;

        ECode Available(
            /* [out] */ Integer& number) override;

        ECode Close() override;

        using io::InputStream::Read;

    private:
        const Array<Integer>& Table() const;

        /**
         * Scratch buffer that Read(Integer) hands to
         * Read(Array, Integer, Integer, Integer), so a byte at a time does not
         * allocate.
         */
        Array<Byte> mSingle;

        Boolean mIsURL;
        Boolean mIsMIME;
        AutoPtr<io::IInputStream> mIn;

        Integer mBits = 0;              // 24-bit buffer for decoding
        Integer mNextIn = 18;           // next free "off" in mBits for input
                                        // -> 18, 12, 6, 0
        Integer mNextOut = -8;          // next free "off" in mBits for output
                                        // -> 8, 0, -8 (no byte for output)
        Boolean mEof = false;
        Boolean mClosed = false;
    };

    /**
     * Returns an encoder using the Basic type base64 encoding scheme.
     */
    static AutoPtr<IBase64Encoder> GetEncoder();

    /**
     * Returns an encoder using the URL and Filename safe type base64 encoding
     * scheme.
     */
    static AutoPtr<IBase64Encoder> GetUrlEncoder();

    /**
     * Returns an encoder using the MIME type base64 encoding scheme.
     */
    static AutoPtr<IBase64Encoder> GetMimeEncoder();

    /**
     * Returns an encoder using the MIME type base64 encoding scheme with the
     * given line length and line separators. Fails with
     * E_ILLEGAL_ARGUMENT_EXCEPTION if lineSeparator contains a byte of "The
     * Base64 Alphabet"; a non-positive lineLength means no line separation.
     */
    static ECode GetMimeEncoder(
        /* [in] */ Integer lineLength,
        /* [in] */ const Array<Byte>& lineSeparator,
        /* [out] */ AutoPtr<IBase64Encoder>& encoder);

    /**
     * Returns a decoder using the Basic type base64 encoding scheme.
     */
    static AutoPtr<IBase64Decoder> GetDecoder();

    /**
     * Returns a decoder using the URL and Filename safe type base64 encoding
     * scheme.
     */
    static AutoPtr<IBase64Decoder> GetUrlDecoder();

    /**
     * Returns a decoder using the MIME type base64 decoding scheme.
     */
    static AutoPtr<IBase64Decoder> GetMimeDecoder();

private:
    Base64();
};

} // namespace util
} // namespace como

#endif // __COMO_UTIL_BASE64_H__
