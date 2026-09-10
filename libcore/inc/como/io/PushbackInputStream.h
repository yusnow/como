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

#ifndef __COMO_IO_PUSHBACKINPUTSTREAM_H__
#define __COMO_IO_PUSHBACKINPUTSTREAM_H__

#include "como/io/FilterInputStream.h"
#include "como.io.IPushbackInputStream.h"
#include <comosp.h>

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.PushbackInputStream: an input stream that
 * lets a caller put bytes back so the next read returns them again.
 *
 * The pushback buffer is a plain byte array used from the end backwards, so
 * mPos points at the next byte to hand out and equals its length when nothing
 * has been pushed back.
 *
 * As in Java, this stream does not support mark and reset: Mark() does
 * nothing and Reset() reports E_IO_EXCEPTION.
 */
class PushbackInputStream
    : public FilterInputStream
    , public IPushbackInputStream
{
public:
    COMO_INTERFACE_DECL();

    inline PushbackInputStream()
        : FilterInputStream(nullptr)
    {}

    ECode Constructor(
        /* [in] */ IInputStream* inputStream);

    ECode Constructor(
        /* [in] */ IInputStream* inputStream,
        /* [in] */ Integer size);

    ECode Read(
        /* [out] */ Integer& value) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode Unread(
        /* [in] */ Integer b) override;

    ECode Unread(
        /* [in] */ const Array<Byte>& buffer) override;

    ECode Unread(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override;

    ECode Available(
        /* [out] */ Integer& number) override;

    ECode Skip(
        /* [in] */ Long byteCount,
        /* [out] */ Long& number) override;

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override;

    ECode Mark(
        /* [in] */ Integer readLimit) override;

    ECode Reset() override;

    ECode Close() override;

    using FilterInputStream::Read;

private:
    /**
     * Tells whether the stream is still usable, reporting the same error the
     * original throws once it has been closed.
     */
    Boolean EnsureOpen();

protected:
    /**
     * The pushback buffer, read from mPos up to its end.
     */
    Array<Byte> mBuf;

    /**
     * The index of the next pushed back byte; equal to mBuf's length when the
     * buffer is empty.
     */
    Integer mPos = 0;
};

} // namespace io
} // namespace como

#endif // __COMO_IO_PUSHBACKINPUTSTREAM_H__
