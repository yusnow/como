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
    mLastWasCR = false;
    mMarkedLastWasCR = false;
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

void LineNumberInputStream::OnRead(
    /* [in] */ Integer one)
{
    if (one == U'\r') {
        mLineNumber++;
        mLastWasCR = true;
    }
    else if (one == U'\n') {
        // The '\n' of a "\r\n" is the second half of one ending, and does not
        // count again; a '\n' of its own is an ending.
        if (!mLastWasCR) {
            mLineNumber++;
        }
        mLastWasCR = false;
    }
    else {
        mLastWasCR = false;
    }
}

ECode LineNumberInputStream::Read(
    /* [out] */ Integer& value)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    ECode ec = FilterInputStream::Read(value);
    if (FAILED(ec)) {
        return ec;
    }
    if (value < 0) {
        // What stands after the last ending is not counted, even when the end
        // of the stream is reached: that is what the JVM answers as well.
        return NOERROR;
    }
    OnRead(value);
    return NOERROR;
}

ECode LineNumberInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    ECode ec = FilterInputStream::Read(buffer, offset, size, number);
    if (FAILED(ec)) {
        return ec;
    }
    if (number <= 0) {
        return NOERROR;
    }
    for (Integer i = 0; i < number; i++) {
        OnRead(buffer[offset + i]);
    }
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

ECode LineNumberInputStream::Mark(
    /* [in] */ Integer readLimit)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(FilterInputStream::Mark(readLimit));
    // What the count stands at, and whether a '\r' was the last byte read, are
    // taken with the mark, so that going back takes both back.
    mMarkedLineNumber = mLineNumber;
    mMarkedLastWasCR = mLastWasCR;
    return NOERROR;
}

ECode LineNumberInputStream::Reset()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(FilterInputStream::Reset());
    mLineNumber = mMarkedLineNumber;
    mLastWasCR = mMarkedLastWasCR;
    return NOERROR;
}

}  // namespace io
}  // namespace como
