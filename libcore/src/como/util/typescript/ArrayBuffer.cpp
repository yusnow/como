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

#include "como/util/typescript/ArrayBuffer.h"

#include <limits>
#include <stdlib.h>
#include <string.h>

namespace como {
namespace util {
namespace typescript {

COMO_INTERFACE_IMPL_1(ArrayBuffer, SyncObject, IArrayBuffer);

ArrayBuffer::~ArrayBuffer()
{
    /**
     * Only the bytes that are this block's own are given back: a block made
     * over somebody else's bytes frees nothing and copies nothing, and the
     * bytes go on belonging to whoever they belonged to.
     */
    if (mOwnsData && (nullptr != mData)) {
        ::free(mData);
    }
    mData = nullptr;
    mByteLength = 0;
    mOwnsData = false;
}

ECode ArrayBuffer::Constructor(
    /* [in] */ Long byteLength)
{
    if (0 > byteLength) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Byte* data = nullptr;
    if (0 < byteLength) {
        /**
         * What is asked for is bytes that are all of them zero, which is what
         * a block of bytes is when it is new; and what comes back from
         * calloc is asked about, because a block that is not there is not a
         * block of no bytes at all but a block that could not be made.
         */
        data = (Byte*)::calloc((size_t)byteLength, 1);
        if (nullptr == data) {
            return E_OUT_OF_MEMORY_ERROR;
        }
    }

    mData = data;
    mByteLength = byteLength;
    mOwnsData = true;
    return NOERROR;
}

ECode ArrayBuffer::Constructor(
    /* [in] */ Byte* data,
    /* [in] */ Long byteLength)
{
    if (0 > byteLength) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if ((nullptr == data) && (0 != byteLength)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mData = data;
    mByteLength = byteLength;
    mOwnsData = false;
    return NOERROR;
}

ECode ArrayBuffer::GetByteLength(
    /* [out] */ Long& byteLength)
{
    byteLength = mByteLength;
    return NOERROR;
}

ECode ArrayBuffer::EnsureByteLength(
    /* [in] */ Long byteOffset,
    /* [in] */ Long byteLength)
{
    if ((0 > byteOffset) || (0 > byteLength)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (byteOffset > mByteLength) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * Whether the view fits is asked as a difference and not as a sum: two
     * lengths of a block may be larger than the largest number there is, and
     * a sum that ran round would be a length that is smaller than the block
     * and is not one it has.
     */
    if (byteLength <= mByteLength - byteOffset) {
        return NOERROR;
    }

    /**
     * The bytes are not this block's own, so there is nobody to ask for more
     * of them: what is behind such a block is a struct of C++ or the payload
     * of a parcel, and its length is not this block's to change.
     */
    if (! mOwnsData) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    /**
     * The sum itself is asked for only after it is known not to run round:
     * a block that would have to be longer than the largest number there is
     * is a block that cannot be made, whichever way that is found out.
     */
    const Long largest = std::numeric_limits<Long>::max();
    if (byteOffset > largest - byteLength) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    Byte* data = (Byte*)::realloc(mData, (size_t)(byteOffset + byteLength));
    if (nullptr == data) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    /**
     * The bytes that are new are zero: what a block of bytes is when it is
     * new, and what ECMAScript asks of a block that is given more of them.
     */
    ::memset(data + mByteLength, 0, (size_t)(byteOffset + byteLength - mByteLength));

    mData = data;
    mByteLength = byteOffset + byteLength;
    return NOERROR;
}

Byte* ArrayBuffer::GetData()
{
    return mData;
}

Long ArrayBuffer::GetByteLength()
{
    return mByteLength;
}

Boolean ArrayBuffer::OwnsData()
{
    return mOwnsData;
}

} // namespace typescript
} // namespace util
} // namespace como
