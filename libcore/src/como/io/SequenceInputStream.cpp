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

#include "como/io/SequenceInputStream.h"

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(SequenceInputStream, InputStream, IInputStream);

ECode SequenceInputStream::Constructor(
    /* [in] */ IInputStream* first,
    /* [in] */ IInputStream* second)
{
    if (nullptr == first || nullptr == second) {
        return E_NULL_POINTER_EXCEPTION;
    }
    mFirst = first;
    mSecond = second;
    mOnSecond = false;
    return NOERROR;
}

IInputStream* SequenceInputStream::Current()
{
    return mOnSecond ? mSecond.Get() : mFirst.Get();
}

ECode SequenceInputStream::OnToTheNext()
{
    // What is done with a stream that has run out is let go of it, the way
    // java closes it and moves on: the first gives way to the second, and the
    // second gives way to nothing once it has run out too.
    IInputStream* current = Current();
    if (nullptr != current) {
        // A stream that will not be closed stays the one being read, which is
        // what java does with one: what it refused with comes out of the read
        // that ran into it.
        FAIL_RETURN(current->Close());
    }
    if (!mOnSecond) {
        mFirst = nullptr;
        mOnSecond = true;
    }
    else {
        mSecond = nullptr;
    }
    return NOERROR;
}

ECode SequenceInputStream::Read(
    /* [out] */ Integer& byte)
{
    // The first stream is read until it answers that nothing is left; what
    // comes after that comes out of the second. When both have run out - or
    // when the join was closed, which lets go of both - what is answered is
    // the end, which is what java answers rather than refusing the read.
    while (true) {
        IInputStream* current = Current();
        if (nullptr == current) {
            byte = -1;
            return NOERROR;
        }
        Integer one = -1;
        ECode ec = current->Read(one);
        if (FAILED(ec)) {
            return ec;
        }
        if (one >= 0) {
            byte = one;
            return NOERROR;
        }
        FAIL_RETURN(OnToTheNext());
    }
}

ECode SequenceInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [out] */ Integer& number)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Read(buffer, 0, buffer.GetLength(), number);
}

ECode SequenceInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    number = 0;
    // java answers the end before it looks at the run that was asked for, so a
    // join that holds nothing answers -1 even when nothing at all is asked for.
    IInputStream* current = Current();
    if (nullptr == current) {
        number = -1;
        return NOERROR;
    }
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
        return NOERROR;
    }
    while (true) {
        current = Current();
        if (nullptr == current) {
            number = -1;
            return NOERROR;
        }
        Integer got = 0;
        ECode ec = current->Read(buffer, offset, size, got);
        if (FAILED(ec)) {
            return ec;
        }
        if (got > 0) {
            number = got;
            return NOERROR;
        }
        // An answer of nothing is not the end of the join either: java asks
        // what stands behind for the rest of the run as well, so a stream that
        // answers an empty run is moved on from rather than answering the
        // caller with an empty run of its own.
        FAIL_RETURN(OnToTheNext());
    }
}

ECode SequenceInputStream::Available(
    /* [out] */ Integer& number)
{
    number = 0;
    IInputStream* current = Current();
    if (nullptr == current) {
        return NOERROR;
    }
    // What is answered is what the stream being read has to give, which is
    // what java answers as well.
    return current->Available(number);
}

ECode SequenceInputStream::Close()
{
    // Each of them is let go of in turn, and what one of them refuses with
    // stops the closing there - the ones after it are not touched, and the one
    // that refused stays the one being read, which is what java answers as
    // well. A join that has been closed holds nothing, so what it answers for
    // a read afterwards is the end rather than a refusal.
    for (;;) {
        if (nullptr == Current()) {
            return NOERROR;
        }
        FAIL_RETURN(OnToTheNext());
    }
}

}  // namespace io
}  // namespace como
