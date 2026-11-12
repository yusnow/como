//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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
#include "como/core/CoreUtils.h"
#include "como/io/Writer.h"

using como::core::AutoLock;
using como::core::CoreUtils;
using como::core::IID_IAppendable;
using como::core::IID_IAutoCloseable;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_5(Writer, SyncObject, IWriter, IAppendable, ICloseable, IFlushable,
                      IAutoCloseable);

Writer::~Writer()
{
    if ((nullptr != mLock) && (mLock != (ISynchronize*)this)) {
        REFCOUNT_RELEASE(mLock);
    }
}

ECode Writer::Constructor()
{
    mLock = (ISynchronize*)this;
    return NOERROR;
}

ECode Writer::Constructor(
    /* [in] */ ISynchronize* lock)
{
    if (nullptr == lock) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    mLock = lock;
    if (mLock != (ISynchronize*)this) {
        REFCOUNT_ADD(mLock);
    }
    return NOERROR;
}

ECode Writer::Write(
    /* [in] */ Integer c)
{
    AutoLock lock(mLock);
    if (mWriteBuffer.IsNull()) {
        mWriteBuffer = Array<Char>(WRITE_BUFFER_SIZE);

        if (mWriteBuffer.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
    }
    mWriteBuffer[0] = (Char)c;
    return Write(mWriteBuffer, 0, 1);
}

ECode Writer::Write(
    /* [in] */ const Array<Char>& buffer)
{
    /**
     * An array that is not there is not an array of no bytes: java asks the
     * array for its length before it asks anything else about the window, and
     * answers a NullPointerException when there is none. Answering that
     * nothing was read or written leaves the caller with a silent no-op where
     * java tells it what went wrong.
     */
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Write(buffer, 0, buffer.GetLength());
}

ECode Writer::Write(
    /* [in] */ const String& str)
{
    return Write(str, 0, str.GetLength());
}

ECode Writer::Write(
    /* [in] */ const String& str,
    /* [in] */ Integer off,
    /* [in] */ Integer len)
{
    AutoLock lock(mLock);

    /**
     * A window that is not in the text is not a window of fewer characters:
     * what is asked for is not there, and answering that it was written while
     * what stood in the buffer goes out is the worst of the answers. The range
     * is asked by what is left rather than by a sum, because `off + len` is
     * over for the widest of each.
     */
    if (str.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer total = str.GetLength();
    if ((off < 0) || (off > total) || (len < 0) || (len > total - off)) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (len == 0) {
        return NOERROR;
    }

    Array<Char> buffer;
    if (len < WRITE_BUFFER_SIZE) {
        if (mWriteBuffer.IsNull()) {
            mWriteBuffer = Array<Char>(WRITE_BUFFER_SIZE);
            if (mWriteBuffer.IsNull())
                return E_OUT_OF_MEMORY_ERROR;
        }
        buffer = mWriteBuffer;
    } else {
        buffer = Array<Char>(len);
        if (buffer.IsNull())
            return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(str.GetChars(off, off + len, buffer, 0));
    return Write(buffer, 0, len);
}

ECode Writer::Append(
    /* [in] */ ICharSequence* csq)
{
    if (nullptr == csq) {
        return Write(String("null"));
    } else {
        return Write(CoreUtils::Unbox(csq));
    }
}

ECode Writer::Append(
    /* [in] */ ICharSequence* csq,
    /* [in] */ Integer start,
    /* [in] */ Integer end)
{
    AutoPtr<ICharSequence> cs = csq;
    if (nullptr == cs) {
        cs = CoreUtils::Box(String("null"));
    }
    AutoPtr<ICharSequence> subcs;
    FAIL_RETURN(cs->SubSequence(start, end, subcs));
    return Write(CoreUtils::Unbox(subcs));
}

ECode Writer::Append(
    /* [in] */ Char c)
{
    return Write(c);
}

}  // namespace io
}  // namespace como
