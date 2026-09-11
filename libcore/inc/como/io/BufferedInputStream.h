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

#ifndef __COMO_IO_BUFFEREDINPUTSTREAM_H__
#define __COMO_IO_BUFFEREDINPUTSTREAM_H__

#include "como/io/FilterInputStream.h"
#include "como.core.IInteger.h"
#include "como.io.IBufferedInputStream.h"

using como::core::IInteger;

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.BufferedInputStream: reads bytes from
 * another stream into an internal buffer so that small reads do not translate
 * into small reads on the underlying stream.
 *
 * mark()/reset() are supported. As in the Android implementation, the buffer
 * is grown on demand when a mark sits further back than the buffer size
 * allows, and the mark is dropped once more than readLimit bytes have been
 * consumed since it was taken.
 */
class BufferedInputStream
    : public FilterInputStream
    , public IBufferedInputStream
{
public:
    COMO_INTERFACE_DECL();

    /**
     * FilterInputStream has no default constructor, but the COMO object
     * factory needs one to instantiate a coclass before Constructor() runs.
     */
    inline BufferedInputStream()
        : FilterInputStream(nullptr)
    {}

    // `in` is a CDL keyword, so the parameter is named inputStream to keep
    // the C++ declaration and the coclass definition in step.
    ECode Constructor(
        /* [in] */ IInputStream* inputStream);

    ECode Constructor(
        /* [in] */ IInputStream* inputStream,
        /* [in] */ Integer size);

    ECode Read(
        /* [out] */ Integer& value) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [out] */ Integer& number) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode Skip(
        /* [in] */ Long byteCount,
        /* [out] */ Long& number) override;

    ECode Available(
        /* [out] */ Integer& number) override;

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override;

    ECode Mark(
        /* [in] */ Integer readLimit) override;

    ECode Reset() override;

    ECode Close() override;

    using FilterInputStream::Read;

private:
    /**
     * Reads once into the buffer, after making room for the bytes that a
     * pending mark still needs to see. Leaves mCount == mPos when the
     * underlying stream had nothing to offer.
     */
    ECode Fill();

    /**
     * The body of Read(byte[], int, int), reading from the underlying stream
     * at most once.
     */
    ECode Read1(
        /* [in] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number);

    /**
     * Fails with E_IO_EXCEPTION once the stream has been closed, since a
     * closed stream has neither a buffer nor an underlying stream.
     */
    ECode EnsureOpen();

    static constexpr Integer DEFAULT_BUFFER_SIZE = 8192;

    static constexpr Integer MAX_BUFFER_SIZE = IInteger::MAX_VALUE - 8;

protected:
    /**
     * The internal buffer, empty once the stream has been closed.
     */
    Array<Byte> mBuf;

    /**
     * One past the last valid byte in mBuf.
     */
    Integer mCount = 0;

    /**
     * The index of the next byte to hand out, always within [0, mCount].
     */
    Integer mPos = 0;

    /**
     * mPos at the time of the last mark(), or -1 when no mark is in effect.
     */
    Integer mMarkPos = -1;

    /**
     * How far past the mark the stream may read before the mark is dropped.
     */
    Integer mMarkLimit = 0;
};

} // namespace io
} // namespace como

#endif // __COMO_IO_BUFFEREDINPUTSTREAM_H__
