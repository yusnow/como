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
#include "como/core/Math.h"
#include "como/io/StringReader.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::IID_IAutoCloseable;
using como::core::Math;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(StringReader, Reader, IReader);

ECode StringReader::Constructor(
    /* [in] */ const String& str)
{
    if (str.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Reader::Constructor();
    mStr = str;
    mNext = 0;
    mMark = 0;
    return NOERROR;
}

ECode StringReader::EnsureOpen()
{
    if (mStr.IsNull()) {
        Logger::E("StringReader", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode StringReader::Read(
    /* [out] */ Integer& c)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    if (mNext >= mStr.GetLength()) {
        c = -1;
        return NOERROR;
    }
    c = mStr.GetChar(mNext++);
    return NOERROR;
}

ECode StringReader::Read(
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
    /* Asked without asking a signed sum to overflow: `offset + size`
       does not fit in an Integer for the widest of each, and what comes
       out is negative - which a compiler is free to suppose never
       happens, and does, so that asking about it asks about nothing. */
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        number = 0;
        return NOERROR;
    }
    if (mNext >= mStr.GetLength()) {
        number = -1;
        return NOERROR;
    }
    Integer n = Math::Min(mStr.GetLength() - mNext, size);
    mStr.GetChars(mNext, mNext + n, buffer, offset);
    mNext += n;
    number = n;
    return NOERROR;
}

ECode StringReader::Skip(
    /* [in] */ Long count,
    /* [out] */ Long& number)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    if (mNext >= mStr.GetLength()) {
        number = 0;
        return NOERROR;
    }
    Long n = Math::Min((Long)(mStr.GetLength() - mNext), count);
    n = Math::Max(n, (Long)0);
    mNext += (Integer)n;
    number = n;
    return NOERROR;
}

ECode StringReader::IsReady(
    /* [out] */ Boolean& ready)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    ready = (mStr.IsNull() == false);
    return NOERROR;
}

ECode StringReader::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    supported = true;
    return NOERROR;
}

ECode StringReader::Mark(
    /* [in] */ Integer readAheadLimit)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    // The limit means nothing to a reader whose characters are all in
    // hand, but a negative one is still not a limit, and java refuses it.
    if (readAheadLimit < 0) {
        Logger::E("StringReader", "Read limit is negative: %d", readAheadLimit);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mMark = mNext;
    return NOERROR;
}

ECode StringReader::Reset()
{
    AutoLock lock(mLock);
    // Closing a reader shuts every door, and reading where it points is
    // one of them.
    FAIL_RETURN(EnsureOpen());

    mNext = mMark;
    return NOERROR;
}

ECode StringReader::Close()
{
    AutoLock lock(mLock);
    mStr = String();
    return NOERROR;
}

}  // namespace io
}  // namespace como
