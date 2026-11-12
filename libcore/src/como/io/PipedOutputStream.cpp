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

#include "como/io/PipedOutputStream.h"

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(PipedOutputStream, OutputStream, IPipedOutputStream);

ECode PipedOutputStream::Constructor()
{
    return NOERROR;
}

ECode PipedOutputStream::Constructor(
    /* [in] */ IPipedInputStream* snk)
{
    return Connect(snk);
}

ECode PipedOutputStream::Connect(
    /* [in] */ IPipedInputStream* snk)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    if (nullptr == snk) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if ((mSink.Get() != nullptr) ||
        ((PipedInputStream*)snk)->IsConnectedToAPipe()) {
        return E_IO_EXCEPTION;  // java.io: "Already connected"
    }
    // java.io's PipedOutputStream ties a reading half that was closed as
    // well: the closing is found by the first write, not by the tying.
    mSink = snk;
    mSinkImpl = (PipedInputStream*)snk;
    mSinkImpl->AttachedByWriter();
    return NOERROR;
}

ECode PipedOutputStream::Write(
    /* [in] */ Integer byte)
{
    if (mSink.Get() == nullptr) {
        return E_IO_EXCEPTION;  // java.io: "Pipe not connected"
    }
    return mSinkImpl->Receive(byte);
}

ECode PipedOutputStream::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    if (mSink.Get() == nullptr) {
        return E_IO_EXCEPTION;  // java.io: "Pipe not connected"
    }
    if (buffer.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // Asked of what is left rather than of a sum, the way the reading half of
    // the pipe asks it: see PipedWriter::Write.
    Integer total = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > total) || (size < 0) || (size > total - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        return NOERROR;
    }
    // The bytes are taken in in one piece, so that a caller that writes a
    // window waits once for the room of the next part of it and not once
    // for every byte.
    return mSinkImpl->Receive(buffer, offset, size);
}

ECode PipedOutputStream::Flush()
{
    // java.io does not look at the state of the pipe here: a stream that
    // was never tied has nothing to wake, and so has one that was closed.
    if (mSink.Get() != nullptr) {
        mSinkImpl->KickWaiters();
    }
    return NOERROR;
}

ECode PipedOutputStream::Close()
{
    if (mSink.Get() != nullptr) {
        mSinkImpl->ReceivedLast();
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
