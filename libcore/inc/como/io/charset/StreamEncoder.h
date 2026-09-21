//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#ifndef COMO_IO_CHARSET_STREAMENCODER_H_
#define COMO_IO_CHARSET_STREAMENCODER_H_

#include "como/io/Writer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.ICharBuffer.h"
#include "como.io.IOutputStream.h"
#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetEncoder.h"
#include "como.io.charset.IStreamEncoder.h"

using como::core::ISynchronize;
using como::io::IOutputStream;

namespace como {
namespace io {
namespace charset {

/**
 * The COMO counterpart of sun.nio.cs.StreamEncoder: it bridges an IWriter (a
 * character stream) to an IOutputStream (a byte stream) by running every
 * character through an ICharsetEncoder.
 *
 * It is used by java.io.OutputStreamWriter the same way StreamDecoder is used
 * by java.io.InputStreamReader.
 */
class COM_PUBLIC StreamEncoder
    : public Writer
    , public IStreamEncoder
{
public:
    COMO_INTERFACE_DECL();

    static ECode ForOutputStreamWriter(
        /* [in] */ IOutputStream* out,
        /* [in] */ ISynchronize* lock,
        /* [in] */ const String& charsetName,
        /* [out] */ IStreamEncoder** encoder);

    static ECode ForOutputStreamWriter(
        /* [in] */ IOutputStream* out,
        /* [in] */ ISynchronize* lock,
        /* [in] */ ICharset* cs,
        /* [out] */ IStreamEncoder** encoder);

    static ECode ForOutputStreamWriter(
        /* [in] */ IOutputStream* out,
        /* [in] */ ISynchronize* lock,
        /* [in] */ ICharsetEncoder* enc,
        /* [out] */ IStreamEncoder** encoder);

    ECode FlushBuffer() override;

    ECode GetEncoding(
        /* [out] */ String& str) override;

protected:
    ECode Write(
        /* [in] */ Integer c) override;

    ECode Write(
        /* [in] */ const Array<Char>& cbuf,
        /* [in] */ Integer offset,
        /* [in] */ Integer length) override;

    ECode Write(
        /* [in] */ const String& str,
        /* [in] */ Integer offset,
        /* [in] */ Integer length) override;

    ECode Flush() override;

    ECode Close() override;

    using Writer::Write;

private:
    ECode Constructor(
        /* [in] */ IOutputStream* out,
        /* [in] */ ISynchronize* lock,
        /* [in] */ ICharsetEncoder* enc);

    ECode EnsureOpen();

    ECode ImplWrite(
        /* [in] */ ICharBuffer* cb);

    /**
     * Hands the bytes the encoder has produced so far to the underlying
     * stream and frees the staging area for the next round.
     */
    ECode WriteBytes();

    /**
     * Feeds the character that could not be consumed by the previous write,
     * plus the first character of cb when there is one, back to the encoder.
     */
    ECode FlushLeftoverChar(
        /* [in] */ ICharBuffer* cb,
        /* [in] */ Boolean endOfInput);

    ECode ImplFlushBuffer();

    ECode ImplClose();

    String EncodingName();

private:
    static constexpr Integer DEFAULT_BYTE_BUFFER_SIZE = 8192;

    Boolean mIsOpen = true;

    /*
     * An encoder may end a write with a character it could not consume, a high
     * surrogate for instance. That character is carried over to the next write
     * here, exactly like the Java implementation does.
     */
    Boolean mHaveLeftoverChar = false;
    Char mLeftoverChar = 0;
    AutoPtr<ICharBuffer> mLcb;

    AutoPtr<ICharset> mCs;
    AutoPtr<ICharsetEncoder> mEncoder;

    AutoPtr<IOutputStream> mOut;

    /*
     * Staging area for the encoded bytes: the encoder fills the first
     * position bytes of mBb and WriteBytes() passes them on. This plays the
     * role that ByteBuffer#flip()/clear() plays in the Java version.
     */
    Array<Byte> mBytes;
    AutoPtr<IByteBuffer> mBb;
};

}  // namespace charset
}  // namespace io
}  // namespace como

#endif  // COMO_IO_CHARSET_STREAMENCODER_H_
