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

#include "como/io/LineNumberInputStream.h"
#include "como/core/AutoLock.h"

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::E_OUT_OF_MEMORY_ERROR;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(LineNumberInputStream, FilterInputStream, ILineNumberInputStream);

ECode LineNumberInputStream::Constructor(
    /* [in] */ IInputStream* in)
{
    if (nullptr == in) {
        // What stands on no stream is not a stream.
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    mLineNumber = 0;
    mMarkedLineNumber = 0;
    mPushBack = -1;
    mMarkedPushBack = -1;
    // What it stands on is kept here: the base takes it through its own
    // constructor, which the object had no argument for when it was made.
    mIn = in;
    return NOERROR;
}

ECode LineNumberInputStream::GetLineNumber(
    /* [out] */ Integer& number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    number = mLineNumber;
    return NOERROR;
}

ECode LineNumberInputStream::SetLineNumber(
    /* [in] */ Integer number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    mLineNumber = number;
    return NOERROR;
}

ECode LineNumberInputStream::Read(
    /* [out] */ Integer& value)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    // The byte a '\r' peeked at comes first, if there is one.
    Integer one = 0;
    if (mPushBack != -1) {
        one = mPushBack;
        mPushBack = -1;
    }
    else {
        ECode ec = FilterInputStream::Read(one);
        if (FAILED(ec)) {
            return ec;
        }
    }
    if (one == '\r') {
        // A '\r' peeks at what stands behind it: a '\n' is the second half of
        // the same ending and is swallowed, anything else waits in mPushBack.
        // Either way the '\r' itself comes out as a '\n'.
        ECode ec = FilterInputStream::Read(mPushBack);
        if (FAILED(ec)) {
            mPushBack = -1;
            return ec;
        }
        if (mPushBack == '\n') {
            mPushBack = -1;
        }
        one = '\n';
    }
    if (one == '\n') {
        mLineNumber++;
    }
    value = one;
    return NOERROR;
}

ECode LineNumberInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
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
    // What java does here is what its own read does word for word: the run is
    // filled by asking for one byte at a time, so however the runs fall upon a
    // "\r\n" the pair comes out as one '\n', and the byte a '\r' peeked at
    // comes out in the run that asks for it next.
    Integer one = 0;
    ECode ec = Read(one);
    if (FAILED(ec)) {
        return ec;
    }
    if (one < 0) {
        number = -1;
        return NOERROR;
    }
    buffer[offset] = (Byte)one;
    Integer i = 1;
    while (i < size) {
        ec = Read(one);
        if (FAILED(ec)) {
            return ec;
        }
        if (one < 0) {
            break;
        }
        buffer[offset + i] = (Byte)one;
        i++;
    }
    number = i;
    return NOERROR;
}

ECode LineNumberInputStream::Skip(
    /* [in] */ Long count,
    /* [out] */ Long& number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    number = 0;
    if (count <= 0) {
        return NOERROR;
    }
    // What is skipped is read and let go of, so that the endings in it are
    // counted the way they are counted when it is read.
    Array<Byte> room(512);
    if (room.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Long left = count;
    while (left > 0) {
        Integer wanted = (left < 512) ? (Integer)left : 512;
        Integer got = 0;
        ECode ec = Read(room, 0, wanted, got);
        if (FAILED(ec)) {
            return ec;
        }
        if (got <= 0) {
            break;
        }
        number += got;
        left -= got;
    }
    return NOERROR;
}

ECode LineNumberInputStream::Available(
    /* [out] */ Integer& number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(FilterInputStream::Available(number));
    // What stands behind may be pairs of "\r\n" that come out as one '\n', so
    // only a half of it is promised - and one more when a '\r' has already
    // peeked at a byte that is waiting to come out.
    number = (mPushBack == -1) ? (number / 2) : (number / 2 + 1);
    return NOERROR;
}

ECode LineNumberInputStream::Mark(
    /* [in] */ Integer readLimit)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(FilterInputStream::Mark(readLimit));
    // What the count stands at, and what the '\r' of the moment peeked at, are
    // taken with the mark, so that going back takes both back.
    mMarkedLineNumber = mLineNumber;
    mMarkedPushBack = mPushBack;
    return NOERROR;
}

ECode LineNumberInputStream::Reset()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(FilterInputStream::Reset());
    mLineNumber = mMarkedLineNumber;
    mPushBack = mMarkedPushBack;
    return NOERROR;
}

}  // namespace io
}  // namespace como
