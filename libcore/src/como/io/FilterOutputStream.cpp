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

#include "como/io/FilterOutputStream.h"

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;

namespace como {
namespace io {

ECode FilterOutputStream::Write(
    /* [in] */ Integer byte)
{
    return mOut->Write(byte);
}

ECode FilterOutputStream::Write(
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

ECode FilterOutputStream::Write(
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
    if ((offset < 0) || (size < 0) || (size > buffer.GetLength() - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    // Deliberately byte by byte: this is what Java does, and it is the hook a
    // subclass uses to see every byte on its way to the underlying stream.
    for (Integer i = 0; i < size; i++) {
        FAIL_RETURN(Write(buffer[offset + i]));
    }
    return NOERROR;
}

ECode FilterOutputStream::Flush()
{
    return mOut->Flush();
}

ECode FilterOutputStream::Close()
{
    // Java: try (OutputStream ostream = out) { flush(); }
    // The underlying stream is closed even when the flush fails, and it is the
    // flush failure that propagates.
    ECode ec = Flush();
    ECode ecClose = mOut->Close();
    return FAILED(ec) ? ec : ecClose;
}

}  // namespace io
}  // namespace como
