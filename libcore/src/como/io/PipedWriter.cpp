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

#include "como/io/PipedWriter.h"

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(PipedWriter, Writer, IPipedWriter);

ECode PipedWriter::Constructor()
{
    return Writer::Constructor();
}

ECode PipedWriter::Constructor(
    /* [in] */ IPipedReader* snk)
{
    FAIL_RETURN(Writer::Constructor());
    return Connect(snk);
}

ECode PipedWriter::Connect(
    /* [in] */ IPipedReader* snk)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    if (nullptr == snk) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if ((mSink.Get() != nullptr) ||
        ((PipedReader*)snk)->IsConnectedToAPipe()) {
        return E_IO_EXCEPTION;  // java.io: "Already connected"
    }
    // This is where PipedWriter differs from PipedOutputStream: a reading
    // half that was closed is refused here, and so is a writing half that
    // was closed already. java.io answers "Pipe closed" for both.
    if (((PipedReader*)snk)->WasClosedByPipeReader() || mClosed) {
        return E_IO_EXCEPTION;
    }
    mSink = snk;
    mSinkImpl = (PipedReader*)snk;
    mSinkImpl->AttachedByWriter();
    return NOERROR;
}

ECode PipedWriter::Write(
    /* [in] */ const Array<Char>& buffer,
    /* [in] */ Integer off,
    /* [in] */ Integer len)
{
    if (mSink.Get() == nullptr) {
        return E_IO_EXCEPTION;  // java.io: "Pipe not connected"
    }
    if (buffer.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // Asked of what is left rather than of a sum: `off + len` does not fit in
    // an Integer for the widest of each, and a sum in which it does not fit is
    // not a question an answer can be given to.
    Integer total = (Integer)buffer.GetLength();
    if ((off < 0) || (off > total) || (len < 0) || (len > total - off)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    // java.io takes the chars in one after another, so the checks of the
    // state stand once for each char: a reader that closes while the
    // window is being written is found by the very next char.
    for (Integer i = 0; i < len; i++) {
        FAIL_RETURN(mSinkImpl->Receive(buffer[off + i]));
    }
    return NOERROR;
}

ECode PipedWriter::Flush()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    if (mSink.Get() != nullptr) {
        // This is the other place where PipedWriter differs from
        // PipedOutputStream: a closed pipe is refused here, java.io
        // answers "Pipe closed".
        if (mSinkImpl->WasClosedByPipeReader() || mClosed) {
            return E_IO_EXCEPTION;
        }
        mSinkImpl->KickWaiters();
    }
    return NOERROR;
}

ECode PipedWriter::Close()
{
    {
        std::lock_guard<std::recursive_mutex> held(mMutex);
        mClosed = true;
    }
    if (mSink.Get() != nullptr) {
        mSinkImpl->ReceivedLast();
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
