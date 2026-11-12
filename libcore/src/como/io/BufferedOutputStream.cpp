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
#include "como/io/BufferedOutputStream.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(BufferedOutputStream, FilterOutputStream, IBufferedOutputStream);

ECode BufferedOutputStream::Constructor(
    /* [in] */ IOutputStream* outputStream)
{
    return Constructor(outputStream, DEFAULT_BUFFER_SIZE);
}

ECode BufferedOutputStream::Constructor(
    /* [in] */ IOutputStream* outputStream,
    /* [in] */ Integer size)
{
    if (nullptr == outputStream) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (size <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mOut = outputStream;
    mBuf = Array<Byte>(size);
    if (mBuf.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mCount = 0;
    return NOERROR;
}

ECode BufferedOutputStream::EnsureOpen()
{
    if (mBuf.IsNull() || (nullptr == mOut)) {
        Logger::E("BufferedOutputStream", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode BufferedOutputStream::FlushBuffer()
{
    if (mCount > 0) {
        FAIL_RETURN(mOut->Write(mBuf, 0, mCount));
        mCount = 0;
    }
    return NOERROR;
}

ECode BufferedOutputStream::Write(
    /* [in] */ Integer byte)
{
    AutoLock lock(this);
    FAIL_RETURN(EnsureOpen());

    if (mCount >= (Integer)mBuf.GetLength()) {
        FAIL_RETURN(FlushBuffer());
    }

    mBuf[mCount++] = (Byte)byte;
    return NOERROR;
}

ECode BufferedOutputStream::Write(
    /* [in] */ const Array<Byte>& buffer)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // The whole array write belongs to OutputStream, so the loop lives there
    // and dispatches back into the buffered Write(buffer, offset, size).
    return FilterOutputStream::Write(buffer);
}

ECode BufferedOutputStream::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    AutoLock lock(this);
    FAIL_RETURN(EnsureOpen());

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
    }

    Integer bufferSize = (Integer)mBuf.GetLength();
    if (size >= bufferSize) {
        // Too large to be worth copying through the buffer, so drain what is
        // pending and then hand the block straight to the underlying stream.
        FAIL_RETURN(FlushBuffer());
        return mOut->Write(buffer, offset, size);
    }

    if (size > (bufferSize - mCount)) {
        FAIL_RETURN(FlushBuffer());
    }

    mBuf.Copy(mCount, buffer, offset, size);
    mCount += size;
    return NOERROR;
}

ECode BufferedOutputStream::Flush()
{
    AutoLock lock(this);
    FAIL_RETURN(EnsureOpen());

    FAIL_RETURN(FlushBuffer());
    return mOut->Flush();
}

ECode BufferedOutputStream::Close()
{
    AutoLock lock(this);

    if (nullptr == mOut) {
        return NOERROR;
    }

    ECode ec = Flush();
    // The underlying stream is closed whether or not the flush succeeded,
    // matching the finally block of the original.
    ECode ecClose = mOut->Close();

    mBuf = Array<Byte>();
    mOut = nullptr;

    return FAILED(ec) ? ec : ecClose;
}

}  // namespace io
}  // namespace como
