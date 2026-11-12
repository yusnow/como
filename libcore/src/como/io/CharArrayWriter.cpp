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

#include "como/io/CharArrayWriter.h"
#include "como/core/AutoLock.h"

using como::core::AutoLock;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::E_OUT_OF_MEMORY_ERROR;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(CharArrayWriter, Writer, ICharArrayWriter);

ECode CharArrayWriter::Constructor()
{
    // What stands behind a writer is the writer itself: the lock it takes is
    // its own, which is what the base sets up.
    Writer::Constructor();
    // Thirty two chars to begin with, which is the room java's own writer
    // takes as well.
    mBuf = Array<Char>(32);
    if (mBuf.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mCount = 0;
    return NOERROR;
}

ECode CharArrayWriter::Constructor(
    /* [in] */ Integer initialSize)
{
    if (initialSize < 0) {
        // A room of less than nothing is not a room, which is what java
        // answers as well.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Writer::Constructor();
    mBuf = Array<Char>((initialSize == 0) ? 32 : initialSize);
    if (mBuf.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mCount = 0;
    return NOERROR;
}

ECode CharArrayWriter::EnsureRoom(
    /* [in] */ Integer count)
{
    Integer room = (Integer)mBuf.GetLength();
    if (mCount + count <= room) {
        return NOERROR;
    }
    // What is kept is what stands, and the room is made to hold twice what is
    // asked for so that writing a char at a time does not grow it each time.
    Integer wanted = mCount + count;
    Integer grown = (room == 0) ? 32 : room;
    while (grown < wanted) {
        grown = grown * 2;
    }
    Array<Char> bigger(grown);
    if (bigger.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < mCount; i++) {
        bigger[i] = mBuf[i];
    }
    mBuf = bigger;
    return NOERROR;
}

ECode CharArrayWriter::Write(
    /* [in] */ Integer c)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureRoom(1));
    mBuf[mCount] = (Char)c;
    mCount++;
    return NOERROR;
}

ECode CharArrayWriter::Write(
    /* [in] */ const Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer count)
{
    AutoLock lock(mLock);
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (count < 0) || (count > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (count == 0) {
        return NOERROR;
    }
    FAIL_RETURN(EnsureRoom(count));
    for (Integer i = 0; i < count; i++) {
        mBuf[mCount + i] = buffer[offset + i];
    }
    mCount += count;
    return NOERROR;
}

ECode CharArrayWriter::Write(
    /* [in] */ const String& str,
    /* [in] */ Integer offset,
    /* [in] */ Integer count)
{
    AutoLock lock(mLock);
    if (str.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = str.GetLength();
    if ((offset < 0) || (offset > length) || (count < 0) || (count > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (count == 0) {
        return NOERROR;
    }
    FAIL_RETURN(EnsureRoom(count));
    str.GetChars(offset, offset + count, mBuf, mCount);
    mCount += count;
    return NOERROR;
}

ECode CharArrayWriter::ToCharArray(
    /* [out, callee] */ Array<Char>** chars)
{
    AutoLock lock(mLock);
    VALIDATE_NOT_NULL(chars);
    // What is handed out is a copy of its own: writing afterwards does not
    // change it, which is what java answers as well.
    Array<Char> made(mCount);
    if (made.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < mCount; i++) {
        made[i] = mBuf[i];
    }
    *chars = new Array<Char>(made);
    return NOERROR;
}

ECode CharArrayWriter::Size(
    /* [out] */ Integer& size)
{
    AutoLock lock(mLock);
    size = mCount;
    return NOERROR;
}

ECode CharArrayWriter::Reset()
{
    AutoLock lock(mLock);
    // What was written is not answered any more, and the room stays where it
    // is: there is nothing to give back to.
    mCount = 0;
    return NOERROR;
}

ECode CharArrayWriter::ToString(
    /* [out] */ String& str)
{
    AutoLock lock(mLock);
    str = String(mBuf, 0, mCount);
    return NOERROR;
}

ECode CharArrayWriter::Flush()
{
    // Nothing stands behind it to push what is written to.
    return NOERROR;
}

ECode CharArrayWriter::Close()
{
    // What is written is in hand already: closing it changes nothing, which is
    // what java answers as well.
    return NOERROR;
}

}  // namespace io
}  // namespace como
