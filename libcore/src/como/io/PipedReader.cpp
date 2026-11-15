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

#include "como/io/PipedReader.h"
#include "como/io/PipedWriter.h"

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::E_OUT_OF_MEMORY_ERROR;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IThread;
using como::core::Thread;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(PipedReader, Reader, IPipedReader);

namespace {

/**
 * Whether the thread of one half of the pipe still stands. A half whose
 * thread was never known counts as standing: java.io only reports a dead
 * end for a thread it saw, and a caller that stands on the main thread of
 * the process never had a thread to be seen.
 */
Boolean TheOtherEndStands(
    /* [in] */ const AutoPtr<IThread>& side)
{
    if (side.Get() == nullptr) {
        return true;
    }
    Boolean alive = false;
    if (FAILED(side->IsAlive(alive))) {
        return true;
    }
    return alive;
}

/** The thread that asks, which is what java.io's Thread.currentThread does. */
AutoPtr<IThread> TheThreadThatAsks()
{
    AutoPtr<IThread> self;
    Thread::GetCurrentThread(&self);
    return self;
}

}  // namespace

PipedReader::PipedReader()
{}

ECode PipedReader::Constructor()
{
    FAIL_RETURN(Reader::Constructor());
    return InitPipe(DEFAULT_PIPE_SIZE);
}

ECode PipedReader::Constructor(
    /* [in] */ Integer pipeSize)
{
    FAIL_RETURN(Reader::Constructor());
    return InitPipe(pipeSize);
}

ECode PipedReader::Constructor(
    /* [in] */ IPipedWriter* src)
{
    FAIL_RETURN(Reader::Constructor());
    FAIL_RETURN(InitPipe(DEFAULT_PIPE_SIZE));
    return Connect(src);
}

ECode PipedReader::Constructor(
    /* [in] */ IPipedWriter* src,
    /* [in] */ Integer pipeSize)
{
    FAIL_RETURN(Reader::Constructor());
    FAIL_RETURN(InitPipe(pipeSize));
    return Connect(src);
}

ECode PipedReader::Connect(
    /* [in] */ IPipedWriter* src)
{
    if (nullptr == src) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // java.io asks src to do the tying, so both directions of Connect land
    // in the same place: the checking and the setting are the writer's.
    return src->Connect((IPipedReader*)this);
}

ECode PipedReader::InitPipe(
    /* [in] */ Integer pipeSize)
{
    if (pipeSize <= 0) {
        // java.io answers "Pipe Size <= 0" as IllegalArgumentException.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mBuffer = Array<Char>(pipeSize);
    if (mBuffer.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode PipedReader::Read(
    /* [out] */ Integer& c)
{
    std::unique_lock<std::recursive_mutex> held(mMutex);
    if (!mConnected) {
        return E_IO_EXCEPTION;  // java.io: "Pipe not connected"
    }
    if (mClosedByReader) {
        return E_IO_EXCEPTION;  // java.io: "Pipe closed"
    }
    if (!TheOtherEndStands(mWriteSide) && !mClosedByWriter && (mIn < 0)) {
        // The writer wrote and went away without closing, and there is
        // nothing left to read: java.io answers "Write end dead".
        return E_IO_EXCEPTION;
    }

    mReadSide = TheThreadThatAsks();
    Integer trials = 2;
    while (mIn < 0) {
        if (mClosedByWriter) {
            // The writing half was closed: the end of the stream, again
            // and again once it was reached.
            c = -1;
            return NOERROR;
        }
        if (!TheOtherEndStands(mWriteSide) && (--trials < 0)) {
            // java.io answers "Pipe broken" after two full seconds of
            // waiting beside a writing thread that is gone.
            return E_IO_EXCEPTION;
        }
        // There may be a writer waiting for room: kick it outside this lock,
        // for the reason told in PipedInputStream::Read (B329).
        held.unlock();
        mWakers.notify_all();
        held.lock();
        mWakers.wait_for(held, std::chrono::seconds(1));
    }
    c = mBuffer[mOut];
    mOut++;
    if (mOut >= mBuffer.GetLength()) {
        mOut = 0;
    }
    if (mIn == mOut) {
        // The buffer stands empty now, which -1 says.
        mIn = -1;
    }
    return NOERROR;
}

ECode PipedReader::Read(
    /* [out] */ Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    // java.io looks at the state of the pipe BEFORE the window here,
    // which is where this stream differs from PipedInputStream: a read of
    // a zero-length window on a pipe that was never tied answers
    // "Pipe not connected", not 0.
    std::unique_lock<std::recursive_mutex> held(mMutex);
    if (!mConnected) {
        return E_IO_EXCEPTION;  // java.io: "Pipe not connected"
    }
    if (mClosedByReader) {
        return E_IO_EXCEPTION;  // java.io: "Pipe closed"
    }
    if (!TheOtherEndStands(mWriteSide) && !mClosedByWriter && (mIn < 0)) {
        return E_IO_EXCEPTION;  // java.io: "Write end dead"
    }
    if (buffer.IsNull()) {
        // java.io answers this at cbuf.length, which a buffer that is not
        // there has no way to answer.
        return E_NULL_POINTER_EXCEPTION;
    }
    // Asked of what is left rather than of a sum: `offset + size` does not fit
    // in an Integer for the widest of each, and a sum in which it does not fit
    // is not a question an answer can be given to.
    Integer total = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > total) || (size < 0) || (size > total - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        number = 0;
        return NOERROR;
    }
    // The first char is waited for on its own; what stands after it is
    // taken while there is something inside.
    Integer one = 0;
    FAIL_RETURN(Read(one));
    if (one < 0) {
        number = -1;
        return NOERROR;
    }
    buffer[offset] = (Char)one;
    Integer rlen = 1;
    while ((mIn >= 0) && (--size > 0)) {
        buffer[offset + rlen] = mBuffer[mOut];
        mOut++;
        rlen++;
        if (mOut >= mBuffer.GetLength()) {
            mOut = 0;
        }
        if (mIn == mOut) {
            mIn = -1;
        }
    }
    number = rlen;
    return NOERROR;
}

ECode PipedReader::IsReady(
    /* [out] */ Boolean& ready)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    if (!mConnected) {
        return E_IO_EXCEPTION;  // java.io: "Pipe not connected"
    }
    if (mClosedByReader) {
        return E_IO_EXCEPTION;  // java.io: "Pipe closed"
    }
    if (!TheOtherEndStands(mWriteSide) && !mClosedByWriter && (mIn < 0)) {
        return E_IO_EXCEPTION;  // java.io: "Write end dead"
    }
    ready = (mIn >= 0);
    return NOERROR;
}

ECode PipedReader::Close()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    mIn = -1;
    mClosedByReader = true;
    // java.io does not wake anybody here: a writer that waits for room
    // finds the closing at its next look, a second after at the latest.
    return NOERROR;
}

// ---- the calls of the writing half ----

ECode PipedReader::Receive(
    /* [in] */ Integer c)
{
    std::unique_lock<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(CheckStateForReceive());
    mWriteSide = TheThreadThatAsks();
    FAIL_RETURN(AwaitSpace(held));
    if (mIn < 0) {
        mIn = 0;
        mOut = 0;
    }
    mBuffer[mIn++] = (Char)c;
    if (mIn >= mBuffer.GetLength()) {
        mIn = 0;
    }
    return NOERROR;
}

ECode PipedReader::Receive(
    /* [in] */ const Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    // java.io takes the chars in one after another, so the checks of the
    // state stand once for each char: a reader that closes while the
    // window is being taken in is found by the very next char.
    for (Integer i = 0; i < size; i++) {
        FAIL_RETURN(Receive(buffer[offset + i]));
    }
    return NOERROR;
}

void PipedReader::ReceivedLast()
{
    {
        std::lock_guard<std::recursive_mutex> held(mMutex);
        mClosedByWriter = true;
    }
    // Woken after the lock is given back (B329).
    mWakers.notify_all();
}

void PipedReader::KickWaiters()
{
    // Nothing of the pipe is read or written here, so nothing is held (B329).
    mWakers.notify_all();
}

Boolean PipedReader::IsConnectedToAPipe()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    return mConnected;
}

Boolean PipedReader::WasClosedByPipeReader()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    return mClosedByReader;
}

void PipedReader::AttachedByWriter()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    mIn = -1;
    mOut = 0;
    mConnected = true;
}

ECode PipedReader::CheckStateForReceive()
{
    if (!mConnected) {
        return E_IO_EXCEPTION;  // java.io: "Pipe not connected"
    }
    if (mClosedByWriter || mClosedByReader) {
        return E_IO_EXCEPTION;  // java.io: "Pipe closed"
    }
    if (!TheOtherEndStands(mReadSide)) {
        // java.io answers "Read end dead".
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode PipedReader::AwaitSpace(
    std::unique_lock<std::recursive_mutex>& held)
{
    while (mIn == mOut) {
        // The room may never come: the pipe may have been closed or the
        // reading half may be gone while the wait stood.
        FAIL_RETURN(CheckStateForReceive());
        // The buffer is full: kick any reader that waits for chars.
        mWakers.notify_all();
        mWakers.wait_for(held, std::chrono::seconds(1));
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
