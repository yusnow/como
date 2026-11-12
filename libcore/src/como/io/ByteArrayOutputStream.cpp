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
#include "como/core/StringFactory.h"
#include "como/core/StringUtils.h"
#include "como/io/charset/Charset.h"
#include "como/io/ByteArrayOutputStream.h"
#include "como/util/Arrays.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::StringUtils;
using como::util::Arrays;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(ByteArrayOutputStream, OutputStream, IByteArrayOutputStream);

ECode ByteArrayOutputStream::Constructor()
{
    return Constructor(32);
}

ECode ByteArrayOutputStream::Constructor(
    /* [in] */ Integer size)
{
    if (size < 0) {
        Logger::E("ByteArrayOutputStream", "Negative initial size: %d", size);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mBuf = Array<Byte>::Allocate(size);
    return NOERROR;
}

ECode ByteArrayOutputStream::EnsureCapacity(
    /* [in] */ Integer minCapacity)
{
    if (minCapacity - mBuf.GetLength() > 0) {
        FAIL_RETURN(Grow(minCapacity));
    }
    return NOERROR;
}

ECode ByteArrayOutputStream::Grow(
    /* [in] */ Integer minCapacity)
{
    Integer oldCapacity = mBuf.GetLength();
    // oldCapacity << 1 overflows for a buffer over half of what an Integer
    // holds, and an overflowed Integer is a negative one: what asks for
    // more room then looks like it needs less. The growth is worked out in
    // Long, and the copy is allowed to fail: an answer of failure keeps
    // the buffer as it is instead of emptying it.
    Long newCapacity = (Long)oldCapacity << 1;
    if (newCapacity - minCapacity < 0) {
        newCapacity = minCapacity;
    }
    if (newCapacity - MAX_ARRAY_SIZE > 0) {
        newCapacity = HugeCapacity(minCapacity);
    }
    Array<Byte> newBuf;
    Array<Byte>* newBufHeld = nullptr;
    FAIL_RETURN(Arrays::CopyOf(mBuf, (Integer)newCapacity, &newBufHeld));
    if (nullptr != newBufHeld) {
        newBuf = *newBufHeld;
        delete newBufHeld;
    }
    mBuf = newBuf;
    return NOERROR;
}

Integer ByteArrayOutputStream::HugeCapacity(
    /* [in] */ Integer minCapacity)
{
    return (minCapacity > MAX_ARRAY_SIZE) ? IInteger::MAX_VALUE : MAX_ARRAY_SIZE;
}

ECode ByteArrayOutputStream::Write(
    /* [in] */ Integer byte)
{
    AutoLock lock(this);
    FAIL_RETURN(EnsureCapacity(mCount + 1));
    mBuf[mCount] = byte;
    mCount += 1;
    return NOERROR;
}

ECode ByteArrayOutputStream::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) ||
        (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    AutoLock lock(this);
    FAIL_RETURN(EnsureCapacity(mCount + size));
    mBuf.Copy(mCount, buffer, offset, size);
    mCount += size;
    return NOERROR;
}

ECode ByteArrayOutputStream::WriteTo(
    /* [in] */ IOutputStream* outs)
{
    if (nullptr == outs) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);
    return outs->Write(mBuf, 0, mCount);
}

ECode ByteArrayOutputStream::Reset()
{
    AutoLock lock(this);
    mCount = 0;
    return NOERROR;
}

ECode ByteArrayOutputStream::ToByteArray(
    /* [out, callee] */ Array<Byte>** array)
{
    AutoLock lock(this);
    return Arrays::CopyOf(mBuf, mCount, array);
}

ECode ByteArrayOutputStream::GetSize(
    /* [out] */ Integer& size)
{
    AutoLock lock(this);
    size = mCount;
    return NOERROR;
}

ECode ByteArrayOutputStream::ToString(
    /* [out] */ String& desc)
{
    AutoLock lock(this);
    desc = String(mBuf, 0, mCount);
    return NOERROR;
}

ECode ByteArrayOutputStream::ToString(
    /* [in] */ const String& charsetName,
    /* [out] */ String& desc)
{
    AutoLock lock(this);
    /**
     * The bytes are read where they lie: asking for the text first and
     * then reading the bytes back out of it would read the bytes of the
     * text, not the bytes that were written.
     */
    AutoPtr<como::io::charset::ICharset> charset;
    ECode ec = como::io::charset::Charset::ForNameUEE(charsetName, charset);
    if (FAILED(ec)) {
        return ec;
    }
    return como::core::StringFactory::NewStringFromBytes(mBuf, 0, mCount, charset.Get(), &desc);
}

ECode ByteArrayOutputStream::Close()
{
    return NOERROR;
}

}  // namespace io
}  // namespace como
