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
#include "como/io/BufferedInputStream.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(BufferedInputStream, FilterInputStream, IBufferedInputStream);

ECode BufferedInputStream::Constructor(
    /* [in] */ IInputStream* inputStream)
{
    return Constructor(inputStream, DEFAULT_BUFFER_SIZE);
}

ECode BufferedInputStream::Constructor(
    /* [in] */ IInputStream* inputStream,
    /* [in] */ Integer size)
{
    if (nullptr == inputStream) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (size <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mIn = inputStream;
    mBuf = Array<Byte>(size);
    if (mBuf.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mCount = 0;
    mPos = 0;
    mMarkPos = -1;
    mMarkLimit = 0;
    return NOERROR;
}

ECode BufferedInputStream::EnsureOpen()
{
    if (mBuf.IsNull() || (nullptr == mIn)) {
        Logger::E("BufferedInputStream", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode BufferedInputStream::Fill()
{
    FAIL_RETURN(EnsureOpen());

    Integer bufferLength = (Integer)mBuf.GetLength();
    if (mMarkPos < 0) {
        // No mark in effect, the bytes already handed out are of no use.
        mPos = 0;
    } else if (mPos >= bufferLength) {
        if (mMarkPos > 0) {
            // Slide the bytes the mark still needs down to the front.
            Integer sz = mPos - mMarkPos;
            mBuf.Copy(0, mBuf, mMarkPos, sz);
            mPos = sz;
            mMarkPos = 0;
        } else if (bufferLength >= mMarkLimit) {
            // The mark has outlived the read ahead limit.
            mMarkPos = -1;
            mPos = 0;
        } else {
            // The mark sits at the very front and the buffer is full but
            // still inside the limit, so make it bigger.
            Integer nsz = (bufferLength <= (MAX_BUFFER_SIZE - bufferLength)) ? bufferLength * 2
                                                                             : MAX_BUFFER_SIZE;
            if (nsz > mMarkLimit) {
                nsz = mMarkLimit;
            }
            Array<Byte> nbuf(nsz);
            if (nbuf.IsNull()) {
                return E_OUT_OF_MEMORY_ERROR;
            }
            nbuf.Copy(0, mBuf, 0, mPos);
            mBuf = nbuf;
        }
    }

    // Read as much as the buffer can take; mCount == mPos means nothing was
    // available, which is how the callers detect end of stream.
    mCount = mPos;
    Integer n = 0;
    FAIL_RETURN(mIn->Read(mBuf, mPos, (Integer)mBuf.GetLength() - mPos, n));
    if (n > 0) {
        mCount = n + mPos;
    }
    return NOERROR;
}

ECode BufferedInputStream::Read(
    /* [out] */ Integer& value)
{
    AutoLock lock(this);

    // mCount still describes the buffer that Close() has already dropped, so
    // the closed check has to happen before the position is trusted.
    FAIL_RETURN(EnsureOpen());

    if (mPos >= mCount) {
        FAIL_RETURN(Fill());
        if (mPos >= mCount) {
            value = -1;
            return NOERROR;
        }
    }

    value = mBuf[mPos++] & 0xff;
    return NOERROR;
}

ECode BufferedInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [out] */ Integer& number)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // The whole array read belongs to InputStream, so the loop lives there and
    // dispatches back into the buffered Read(buffer, offset, size, number).
    return FilterInputStream::Read(buffer, number);
}

ECode BufferedInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    AutoLock lock(this);

    if (mBuf.IsNull()) {
        return E_IO_EXCEPTION;
    }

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
    } else if (size == 0) {
        number = 0;
        return NOERROR;
    }

    Integer total = 0;
    for (;;) {
        Integer nread = 0;
        FAIL_RETURN(Read1(buffer, offset + total, size - total, nread));
        if (nread <= 0) {
            number = (total == 0) ? nread : total;
            return NOERROR;
        }
        total += nread;
        if (total >= size) {
            number = total;
            return NOERROR;
        }

        // Only loop when the underlying stream cannot supply a byte right
        // now, otherwise a short read is reported as such.
        Integer avail = 0;
        FAIL_RETURN(mIn->Available(avail));
        if (avail <= 0) {
            number = total;
            return NOERROR;
        }
    }
}

ECode BufferedInputStream::Read1(
    /* [in] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    Integer avail = mCount - mPos;
    if (avail <= 0) {
        // An empty buffer plus no mark means the underlying stream can be
        // read into directly, saving a copy.
        if ((size >= (Integer)mBuf.GetLength()) && (mMarkPos < 0)) {
            return mIn->Read(buffer, offset, size, number);
        }

        FAIL_RETURN(Fill());
        avail = mCount - mPos;
        if (avail <= 0) {
            number = -1;
            return NOERROR;
        }
    }

    Integer cnt = (avail < size) ? avail : size;
    buffer.Copy(offset, mBuf, mPos, cnt);
    mPos += cnt;
    number = cnt;
    return NOERROR;
}

ECode BufferedInputStream::Skip(
    /* [in] */ Long byteCount,
    /* [out] */ Long& number)
{
    AutoLock lock(this);
    FAIL_RETURN(EnsureOpen());

    if (byteCount <= 0) {
        number = 0;
        return NOERROR;
    }

    Long avail = mCount - mPos;
    if (avail <= 0) {
        // No mark to protect the buffered bytes, so the underlying stream
        // can be asked to skip, which may be far cheaper.
        if (mMarkPos < 0) {
            return mIn->Skip(byteCount, number);
        }

        FAIL_RETURN(Fill());
        avail = mCount - mPos;
        if (avail <= 0) {
            number = 0;
            return NOERROR;
        }
    }

    Long skipped = (avail < byteCount) ? avail : byteCount;
    mPos += (Integer)skipped;
    number = skipped;
    return NOERROR;
}

ECode BufferedInputStream::Available(
    /* [out] */ Integer& number)
{
    AutoLock lock(this);
    FAIL_RETURN(EnsureOpen());

    Integer n = mCount - mPos;
    Integer avail = 0;
    FAIL_RETURN(mIn->Available(avail));
    number = (n > (IInteger::MAX_VALUE - avail)) ? IInteger::MAX_VALUE : n + avail;
    return NOERROR;
}

ECode BufferedInputStream::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    supported = true;
    return NOERROR;
}

ECode BufferedInputStream::Mark(
    /* [in] */ Integer readLimit)
{
    AutoLock lock(this);

    mMarkLimit = readLimit;
    mMarkPos = mPos;
    return NOERROR;
}

ECode BufferedInputStream::Reset()
{
    AutoLock lock(this);
    FAIL_RETURN(EnsureOpen());

    if (mMarkPos < 0) {
        Logger::E("BufferedInputStream", "Resetting to invalid mark");
        return E_IO_EXCEPTION;
    }

    mPos = mMarkPos;
    return NOERROR;
}

ECode BufferedInputStream::Close()
{
    AutoLock lock(this);

    // Dropping the buffer is what makes every later operation fail, the
    // underlying stream is closed exactly once.
    mBuf = Array<Byte>();
    AutoPtr<IInputStream> in = mIn;
    mIn = nullptr;
    if (nullptr != in) {
        return in->Close();
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
