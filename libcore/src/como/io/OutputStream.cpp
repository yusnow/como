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

#include "como/io/OutputStream.h"

using como::core::IID_IAutoCloseable;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_4(OutputStream, SyncObject, IOutputStream, IFlushable, ICloseable,
                      IAutoCloseable);

ECode OutputStream::Write(
    /* [in] */ const Array<Byte>& buffer)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Write(buffer, 0, buffer.GetLength());
}

ECode OutputStream::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    /* Asked without asking a signed sum to overflow: `offset + size`
       does not fit in an Integer for the widest of each, and what comes
       out is negative - which a compiler is free to suppose never
       happens, and does, so that asking about it asks about nothing. */
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    if ((offset < 0) || (offset > buffer.GetLength()) || (size < 0) ||
        (size > buffer.GetLength() - offset)) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    } else if (size == 0) {
        return NOERROR;
    }
    for (Integer i = 0; i < size; i++) {
        FAIL_RETURN(Write(buffer[offset + i]));
    }
    return NOERROR;
}

ECode OutputStream::Flush()
{
    return NOERROR;
}

ECode OutputStream::Close()
{
    return NOERROR;
}

}  // namespace io
}  // namespace como
