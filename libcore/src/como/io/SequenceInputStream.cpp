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
    mClosed = false;
    return NOERROR;
}

IInputStream* SequenceInputStream::Current()
{
    return mOnSecond ? mSecond.Get() : mFirst.Get();
}

void SequenceInputStream::OnToTheNext()
{
    // What is done with the first stream when it runs out is let go of it, the
    // way java closes it and moves on.
    if (!mOnSecond) {
        if (mFirst != nullptr) {
            mFirst->Close();
            mFirst = nullptr;
        }
        mOnSecond = true;
    }
}

ECode SequenceInputStream::Read(
    /* [out] */ Integer& byte)
{
    if (mClosed) {
        byte = -1;
        return E_IO_EXCEPTION;
    }
    // The first stream is read until it answers that nothing is left; what
    // comes after that comes out of the second.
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
        if (mOnSecond) {
            byte = -1;
            return NOERROR;
        }
        OnToTheNext();
    }
}

ECode SequenceInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [out] */ Integer& number)
{
    return Read(buffer, 0, buffer.GetLength(), number);
}

ECode SequenceInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    number = 0;
    if (mClosed) {
        return E_IO_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        return NOERROR;
    }
    while (true) {
        IInputStream* current = Current();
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
        // What is left of this stream is nothing: the rest of the run is asked
        // of the next one, unless there is none.
        if (got < 0) {
            if (mOnSecond) {
                number = -1;
                return NOERROR;
            }
            OnToTheNext();
            continue;
        }
        // A read of nothing that is not the end is answered as nothing: what
        // stands after it is not this stream's to give.
        number = 0;
        return NOERROR;
    }
}

ECode SequenceInputStream::Available(
    /* [out] */ Integer& number)
{
    number = 0;
    if (mClosed) {
        return E_IO_EXCEPTION;
    }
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
    mClosed = true;
    if (mFirst != nullptr) {
        mFirst->Close();
        mFirst = nullptr;
    }
    if (mSecond != nullptr) {
        mSecond->Close();
        mSecond = nullptr;
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
