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

#ifndef COMO_IO_CHARSET_STREAMDECODER_H_
#define COMO_IO_CHARSET_STREAMDECODER_H_

#include "como/io/Reader.h"
#include "como.io.IInputStream.h"
#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetDecoder.h"
#include "como.io.charset.IStreamDecoder.h"

using como::core::ISynchronize;
using como::io::IInputStream;

namespace como {
namespace io {
namespace charset {

/**
 * The COMO counterpart of sun.nio.cs.StreamDecoder: it bridges an
 * IInputStream (a byte stream) to an IReader (a character stream) by running
 * every byte through an ICharsetDecoder.
 *
 * It is used by java.io.InputStreamReader the same way StreamEncoder is used
 * by java.io.OutputStreamWriter.
 */
class COM_PUBLIC StreamDecoder
    : public Reader
    , public IStreamDecoder
{
public:
    COMO_INTERFACE_DECL();

    static ECode ForInputStreamReader(
        /* [in] */ IInputStream* in,
        /* [in] */ ISynchronize* lock,
        /* [in] */ const String& charsetName,
        /* [out] */ IStreamDecoder** decoder);

    static ECode ForInputStreamReader(
        /* [in] */ IInputStream* in,
        /* [in] */ ISynchronize* lock,
        /* [in] */ ICharset* cs,
        /* [out] */ IStreamDecoder** decoder);

    static ECode ForInputStreamReader(
        /* [in] */ IInputStream* in,
        /* [in] */ ISynchronize* lock,
        /* [in] */ ICharsetDecoder* dec,
        /* [out] */ IStreamDecoder** decoder);

    ECode GetEncoding(
        /* [out] */ String& str) override;

protected:
    ECode Read(
        /* [out] */ Integer& c) override;

    ECode Read(
        /* [out] */ Array<Char>& cbuf,
        /* [in] */ Integer offset,
        /* [in] */ Integer length,
        /* [out] */ Integer& number) override;

    ECode IsReady(
        /* [out] */ Boolean& ready) override;

    ECode Close() override;

    using Reader::Read;

private:
    ECode Constructor(
        /* [in] */ IInputStream* in,
        /* [in] */ ISynchronize* lock,
        /* [in] */ ICharsetDecoder* dec);

    ECode EnsureOpen();

    ECode Read0(
        /* [out] */ Integer& c);

    ECode ImplRead(
        /* [out] */ Array<Char>& cbuf,
        /* [in] */ Integer off,
        /* [in] */ Integer end,
        /* [out] */ Integer& number);

    ECode ReadBytes(
        /* [out] */ Integer& number);

    ECode InReady(
        /* [out] */ Boolean& ready);

    ECode ImplReady(
        /* [out] */ Boolean& ready);

    ECode ImplClose();

    String EncodingName();

    /**
     * Drops the first `count` bytes of the staging area, moving whatever is
     * left to the front so that more bytes can be appended after it.
     */
    void ConsumeBytes(
        /* [in] */ Integer count);

private:
    static constexpr Integer MIN_BYTE_BUFFER_SIZE = 32;
    static constexpr Integer DEFAULT_BYTE_BUFFER_SIZE = 8192;

    Boolean mIsOpen = true;

    /*
     * In order to handle surrogates properly we must never try to produce
     * fewer than two characters at a time. If we're only asked to return one
     * character then the other is saved here to be returned later.
     */
    Boolean mHaveLeftoverChar = false;
    Char mLeftoverChar = 0;

    Boolean mNeedsFlush = false;

    AutoPtr<ICharset> mCs;
    AutoPtr<ICharsetDecoder> mDecoder;

    AutoPtr<IInputStream> mIn;

    /*
     * Staging area for the bytes read from the underlying stream; the first
     * mBytesCount bytes have not been consumed by the decoder yet. This plays
     * the role that ByteBuffer#compact()/flip() plays in the Java version.
     */
    Array<Byte> mBytes;
    Integer mBytesCount = 0;
};

}  // namespace charset
}  // namespace io
}  // namespace como

#endif  // COMO_IO_CHARSET_STREAMDECODER_H_
