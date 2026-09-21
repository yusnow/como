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

#ifndef COMO_IO_BYTEARRAYINPUTSTREAM_H_
#define COMO_IO_BYTEARRAYINPUTSTREAM_H_

#include "como/io/InputStream.h"
#include "como.core.IInteger.h"
#include "como.io.IByteArrayInputStream.h"

using como::core::IInteger;

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.ByteArrayInputStream: an input stream whose
 * source is a byte array held in memory. The array is shared, not copied, and
 * the stream is marked at position zero by default.
 *
 * As in Java, closing a ByteArrayInputStream has no effect: the stream stays
 * readable afterwards, so Close() deliberately does not drop the array.
 */
class COM_PUBLIC ByteArrayInputStream
    : public InputStream
    , public IByteArrayInputStream
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ const Array<Byte>& buffer);

    ECode Constructor(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer length);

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

    using InputStream::Read;

protected:
    /**
     * The array that supplies the bytes, shared with the caller.
     */
    Array<Byte> mBuf;

    /**
     * The index of the next byte to read, always within [0, mCount].
     */
    Integer mPos = 0;

    /**
     * The position reset() rewinds to; an offset given to the constructor
     * unless mark() moved it.
     */
    Integer mMark = 0;

    /**
     * One past the last readable byte: min(offset + length, mBuf length).
     */
    Integer mCount = 0;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_BYTEARRAYINPUTSTREAM_H_
