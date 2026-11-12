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

#include "como/io/PushbackReader.h"
#include "como/core/AutoLock.h"

using como::core::AutoLock;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::E_OUT_OF_MEMORY_ERROR;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(PushbackReader, Reader, IPushbackReader);

ECode PushbackReader::Constructor(
    /* [in] */ IReader* source)
{
    return Constructor(source, 1);
}

ECode PushbackReader::Constructor(
    /* [in] */ IReader* source,
    /* [in] */ Integer size)
{
    if (nullptr == source) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (size <= 0) {
        // A room of nothing has nowhere to put anything back, which is what
        // java answers as well.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Reader::Constructor();
    mIn = source;
    mBuf = Array<Char>(size);
    if (mBuf.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mPos = size;
    return NOERROR;
}

ECode PushbackReader::EnsureOpen()
{
    if (mIn == nullptr) {
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode PushbackReader::Read(
    /* [out] */ Integer& c)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    if (mPos < (Integer)mBuf.GetLength()) {
        // What was put back stands in front of what the reader holds.
        c = mBuf[mPos];
        mPos++;
        return NOERROR;
    }
    return mIn->Read(c);
}

ECode PushbackReader::Read(
    /* [out] */ Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        number = 0;
        return NOERROR;
    }
    Integer held = (Integer)mBuf.GetLength() - mPos;
    if (held > 0) {
        // What stands in front is taken first, and the reader behind is asked
        // only for what the run still has room for.
        Integer taken = (held < size) ? held : size;
        for (Integer i = 0; i < taken; i++) {
            buffer[offset + i] = mBuf[mPos + i];
        }
        mPos += taken;
        if (taken == size) {
            number = taken;
            return NOERROR;
        }
        Integer more = 0;
        ECode ec = mIn->Read(buffer, offset + taken, size - taken, more);
        if (FAILED(ec)) {
            return ec;
        }
        number = (more < 0) ? taken : taken + more;
        return NOERROR;
    }
    return mIn->Read(buffer, offset, size, number);
}

ECode PushbackReader::Skip(
    /* [in] */ Long count,
    /* [out] */ Long& number)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    number = 0;
    if (count <= 0) {
        return NOERROR;
    }
    Integer held = (Integer)mBuf.GetLength() - mPos;
    if (held > 0) {
        // What stands in front is passed over first.
        Integer taken = ((Long)held < count) ? held : (Integer)count;
        mPos += taken;
        number += taken;
        count -= taken;
        if (count == 0) {
            return NOERROR;
        }
    }
    Long more = 0;
    FAIL_RETURN(mIn->Skip(count, more));
    number += more;
    return NOERROR;
}

ECode PushbackReader::IsReady(
    /* [out] */ Boolean& ready)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    if (mPos < (Integer)mBuf.GetLength()) {
        ready = true;
        return NOERROR;
    }
    return mIn->IsReady(ready);
}

ECode PushbackReader::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    // What stands in front is not the reader's to mark.
    supported = false;
    return NOERROR;
}

ECode PushbackReader::Mark(
    /* [in] */ Integer readAheadLimit)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    return E_IO_EXCEPTION;
}

ECode PushbackReader::Reset()
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    return E_IO_EXCEPTION;
}

ECode PushbackReader::Close()
{
    AutoLock lock(mLock);
    if (mIn == nullptr) {
        return NOERROR;
    }
    mIn->Close();
    mIn = nullptr;
    mBuf = Array<Char>(0);
    mPos = 0;
    return NOERROR;
}

ECode PushbackReader::Unread(
    /* [in] */ Char c)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    if (mPos == 0) {
        // There is nowhere to put it: the room is all taken.
        return E_IO_EXCEPTION;
    }
    mPos--;
    mBuf[mPos] = c;
    return NOERROR;
}

ECode PushbackReader::Unread(
    /* [in] */ const Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer count)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (count < 0) || (count > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (count > mPos) {
        return E_IO_EXCEPTION;
    }
    // What is put back last is read first, so the run goes in from its end.
    for (Integer i = count - 1; i >= 0; i--) {
        mPos--;
        mBuf[mPos] = buffer[offset + i];
    }
    return NOERROR;
}

ECode PushbackReader::Unread(
    /* [in] */ const Array<Char>& buffer)
{
    return Unread(buffer, 0, (Integer)buffer.GetLength());
}

}  // namespace io
}  // namespace como
