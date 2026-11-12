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
#include "como/io/FilterInputStream.h"

using como::core::AutoLock;

namespace como {
namespace io {

ECode FilterInputStream::Read(
    /* [out] */ Integer& value)
{
    return mIn->Read(value);
}

ECode FilterInputStream::Read(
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

ECode FilterInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    return mIn->Read(buffer, offset, size, number);
}

ECode FilterInputStream::Skip(
    /* [in] */ Long byteCount,
    /* [out] */ Long& number)
{
    return mIn->Skip(byteCount, number);
}

ECode FilterInputStream::Available(
    /* [out] */ Integer& number)
{
    return mIn->Available(number);
}

ECode FilterInputStream::Close()
{
    return mIn->Close();
}

ECode FilterInputStream::Mark(
    /* [in] */ Integer readLimit)
{
    AutoLock lock(this);
    return mIn->Mark(readLimit);
}

ECode FilterInputStream::Reset()
{
    AutoLock lock(this);
    return mIn->Reset();
}

ECode FilterInputStream::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    return mIn->IsMarkSupported(supported);
}

}  // namespace io
}  // namespace como
