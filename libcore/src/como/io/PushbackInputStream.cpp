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
#include "como/io/PushbackInputStream.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(PushbackInputStream, FilterInputStream, IPushbackInputStream);

Boolean PushbackInputStream::EnsureOpen()
{
    if (nullptr == mIn) {
        Logger::E("PushbackInputStream", "Stream closed");
        return false;
    }
    return true;
}

ECode PushbackInputStream::Constructor(
    /* [in] */ IInputStream* inputStream)
{
    return Constructor(inputStream, 1);
}

ECode PushbackInputStream::Constructor(
    /* [in] */ IInputStream* inputStream,
    /* [in] */ Integer size)
{
    if (size <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (nullptr == inputStream) {
        return E_NULL_POINTER_EXCEPTION;
    }

    mIn = inputStream;
    mBuf = Array<Byte>(size);
    if (mBuf.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    // An empty pushback buffer is one whose next byte sits one past its end.
    mPos = size;
    return NOERROR;
}

ECode PushbackInputStream::Read(
    /* [out] */ Integer& value)
{
    if (!EnsureOpen()) {
        return E_IO_EXCEPTION;
    }

    Integer length = (Integer)mBuf.GetLength();
    if (mPos < length) {
        value = mBuf[mPos++] & 0xff;
        return NOERROR;
    }

    return mIn->Read(value);
}

ECode PushbackInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    if (!EnsureOpen()) {
        return E_IO_EXCEPTION;
    }

    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    /**
     * The two together have to be asked about as well: the widest offset
     * there is plus the widest size there is does not fit in a signed one,
     * and what comes out of adding them is a negative number, which then
     * answers that it is within the buffer. Every other stream that is read
     * into a place asks about the sum as well.
     */
    /* Asked without asking a signed sum to overflow: `offset + size`
       does not fit in an Integer for the widest of each, and what comes
       out is negative - which a compiler is free to suppose never
       happens, and does, so that asking about it asks about nothing. */
    if ((offset < 0) || (size < 0) || (offset > length) ||
        (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        number = 0;
        return NOERROR;
    }

    // The pushed back bytes come first, then whatever the underlying stream
    // has to offer.
    Integer avail = (Integer)mBuf.GetLength() - mPos;
    if (avail > 0) {
        if (size < avail) {
            avail = size;
        }
        for (Integer i = 0; i < avail; i++) {
            buffer[offset + i] = mBuf[mPos + i];
        }
        mPos += avail;
        offset += avail;
        size -= avail;
    }

    if (size > 0) {
        Integer read = 0;
        FAIL_RETURN(mIn->Read(buffer, offset, size, read));
        if (read < 0) {
            // End of stream: the pushed back bytes still count as the result.
            number = (avail == 0) ? read : avail;
            return NOERROR;
        }
        number = avail + read;
        return NOERROR;
    }

    number = avail;
    return NOERROR;
}

ECode PushbackInputStream::Unread(
    /* [in] */ Integer b)
{
    if (!EnsureOpen()) {
        return E_IO_EXCEPTION;
    }

    if (mPos == 0) {
        Logger::E("PushbackInputStream", "Push back buffer is full");
        return E_IO_EXCEPTION;
    }

    mBuf[--mPos] = (Byte)b;
    return NOERROR;
}

ECode PushbackInputStream::Unread(
    /* [in] */ const Array<Byte>& buffer)
{
    return Unread(buffer, 0, (Integer)buffer.GetLength());
}

ECode PushbackInputStream::Unread(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    if (!EnsureOpen()) {
        return E_IO_EXCEPTION;
    }

    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (size < 0) || (offset > length) ||
        (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size > mPos) {
        Logger::E("PushbackInputStream", "Push back buffer is full");
        return E_IO_EXCEPTION;
    }

    // Filling backwards keeps the pushed back run in the same order it had in
    // the source array.
    mPos -= size;
    for (Integer i = 0; i < size; i++) {
        mBuf[mPos + i] = buffer[offset + i];
    }
    return NOERROR;
}

ECode PushbackInputStream::Available(
    /* [out] */ Integer& number)
{
    if (!EnsureOpen()) {
        return E_IO_EXCEPTION;
    }

    Integer pushedBack = (Integer)mBuf.GetLength() - mPos;

    Integer avail = 0;
    FAIL_RETURN(mIn->Available(avail));

    Long sum = (Long)pushedBack + (Long)avail;
    number = (sum > 0x7fffffffLL) ? 0x7fffffff : (Integer)sum;
    return NOERROR;
}

ECode PushbackInputStream::Skip(
    /* [in] */ Long byteCount,
    /* [out] */ Long& number)
{
    if (!EnsureOpen()) {
        return E_IO_EXCEPTION;
    }

    if (byteCount <= 0) {
        number = 0;
        return NOERROR;
    }

    // The pushback buffer is drained first, then the underlying stream is
    // asked for the remainder.
    Long pskip = (Long)mBuf.GetLength() - mPos;
    if (pskip > 0) {
        if (byteCount < pskip) {
            pskip = byteCount;
        }
        mPos += (Integer)pskip;
        byteCount -= pskip;
    }

    if (byteCount > 0) {
        Long skipped = 0;
        FAIL_RETURN(mIn->Skip(byteCount, skipped));
        pskip += skipped;
    }

    number = pskip;
    return NOERROR;
}

ECode PushbackInputStream::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    supported = false;
    return NOERROR;
}

ECode PushbackInputStream::Mark(
    /* [in] */ Integer readLimit)
{
    // Deliberately empty, exactly as the original.
    return NOERROR;
}

ECode PushbackInputStream::Reset()
{
    Logger::E("PushbackInputStream", "mark/reset not supported");
    return E_IO_EXCEPTION;
}

ECode PushbackInputStream::Close()
{
    AutoLock lock(this);

    if (nullptr == mIn) {
        return NOERROR;
    }

    FAIL_RETURN(mIn->Close());
    mIn = nullptr;
    mBuf = Array<Byte>();
    return NOERROR;
}

}  // namespace io
}  // namespace como
