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

#include "como/io/PipedInputStream.h"
#include "como/io/PipedOutputStream.h"

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::E_OUT_OF_MEMORY_ERROR;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IThread;
using como::core::Thread;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(PipedInputStream, InputStream, IPipedInputStream);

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

PipedInputStream::PipedInputStream()
{}

ECode PipedInputStream::Constructor()
{
    return InitPipe(DEFAULT_PIPE_SIZE);
}

ECode PipedInputStream::Constructor(
    /* [in] */ Integer pipeSize)
{
    return InitPipe(pipeSize);
}

ECode PipedInputStream::Constructor(
    /* [in] */ IPipedOutputStream* src)
{
    FAIL_RETURN(InitPipe(DEFAULT_PIPE_SIZE));
    return Connect(src);
}

ECode PipedInputStream::Constructor(
    /* [in] */ IPipedOutputStream* src,
    /* [in] */ Integer pipeSize)
{
    FAIL_RETURN(InitPipe(pipeSize));
    return Connect(src);
}

ECode PipedInputStream::Connect(
    /* [in] */ IPipedOutputStream* src)
{
    if (nullptr == src) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // java.io asks src to do the tying, so both directions of Connect land
    // in the same place: the checking and the setting are the writer's.
    return src->Connect((IPipedInputStream*)this);
}

ECode PipedInputStream::InitPipe(
    /* [in] */ Integer pipeSize)
{
    if (pipeSize <= 0) {
        // java.io answers "Pipe Size <= 0" as IllegalArgumentException.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mBuffer = Array<Byte>(pipeSize);
    if (mBuffer.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode PipedInputStream::Read(
    /* [out] */ Integer& value)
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
            value = -1;
            return NOERROR;
        }
        if (!TheOtherEndStands(mWriteSide) && (--trials < 0)) {
            // java.io answers "Pipe broken" after two full seconds of
            // waiting beside a writing thread that is gone.
            return E_IO_EXCEPTION;
        }
        /**
         * There may be a writer waiting for room: kick it, the way java.io's
         * notifyAll does — but outside this lock. A waiter comes back through
         * this mutex while it holds the one inside the condition variable, so
         * a notifier that held this mutex while asking for that one would be
         * the other half of a lock order the sanitizer found (B329).
         */
        held.unlock();
        mWakers.notify_all();
        held.lock();
        mWakers.wait_for(held, std::chrono::seconds(1));
    }
    value = mBuffer[mOut] & 0xFF;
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

ECode PipedInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    if (buffer.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if ((offset < 0) || (size < 0) || (size > buffer.GetLength() - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        number = 0;
        return NOERROR;
    }
    // The first byte is waited for on its own; what stands after it is
    // taken in one piece while there is something inside.
    Integer one = 0;
    FAIL_RETURN(Read(one));
    if (one < 0) {
        number = -1;
        return NOERROR;
    }
    buffer[offset] = (Byte)one;
    Integer rlen = 1;
    while ((mIn >= 0) && (size > 1)) {
        Integer chunk = 0;
        if (mIn > mOut) {
            chunk = (mBuffer.GetLength() - mOut < mIn - mOut)
                    ? (mBuffer.GetLength() - mOut) : (mIn - mOut);
        }
        else {
            chunk = mBuffer.GetLength() - mOut;
        }
        if (chunk > (size - 1)) {
            chunk = size - 1;
        }
        for (Integer i = 0; i < chunk; i++) {
            buffer[offset + rlen + i] = mBuffer[mOut + i];
        }
        mOut += chunk;
        rlen += chunk;
        size -= chunk;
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

ECode PipedInputStream::Available(
    /* [out] */ Integer& number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    // java.io does not look at the state of the pipe here: an unconnected
    // or closed pipe simply has nothing inside.
    if (mIn < 0) {
        number = 0;
    }
    else if (mIn == mOut) {
        number = mBuffer.GetLength();
    }
    else if (mIn > mOut) {
        number = mIn - mOut;
    }
    else {
        number = mIn + mBuffer.GetLength() - mOut;
    }
    return NOERROR;
}

ECode PipedInputStream::Close()
{
    {
        std::lock_guard<std::recursive_mutex> held(mMutex);
        mClosedByReader = true;
        mIn = -1;
    }
    // java.io does not wake anybody here: a writer that waits for room
    // finds the closing at its next look, a second after at the latest.
    return NOERROR;
}

// ---- the calls of the writing half ----

ECode PipedInputStream::Receive(
    /* [in] */ Integer b)
{
    std::unique_lock<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(CheckStateForReceive());
    mWriteSide = TheThreadThatAsks();
    FAIL_RETURN(AwaitSpace(held));
    if (mIn < 0) {
        mIn = 0;
        mOut = 0;
    }
    mBuffer[mIn++] = (Byte)(b & 0xFF);
    if (mIn >= mBuffer.GetLength()) {
        mIn = 0;
    }
    return NOERROR;
}

ECode PipedInputStream::Receive(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    std::unique_lock<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(CheckStateForReceive());
    mWriteSide = TheThreadThatAsks();
    Integer bytesToTransfer = size;
    while (bytesToTransfer > 0) {
        if (mIn == mOut) {
            FAIL_RETURN(AwaitSpace(held));
        }
        Integer nextTransferAmount = 0;
        if (mOut < mIn) {
            nextTransferAmount = mBuffer.GetLength() - mIn;
        }
        else if (mIn < mOut) {
            if (mIn < 0) {
                mIn = 0;
                mOut = 0;
                nextTransferAmount = mBuffer.GetLength() - mIn;
            }
            else {
                nextTransferAmount = mOut - mIn;
            }
        }
        if (nextTransferAmount > bytesToTransfer) {
            nextTransferAmount = bytesToTransfer;
        }
        for (Integer i = 0; i < nextTransferAmount; i++) {
            mBuffer[mIn + i] = buffer[offset + i];
        }
        bytesToTransfer -= nextTransferAmount;
        offset += nextTransferAmount;
        mIn += nextTransferAmount;
        if (mIn >= mBuffer.GetLength()) {
            mIn = 0;
        }
    }
    return NOERROR;
}

void PipedInputStream::ReceivedLast()
{
    {
        std::lock_guard<std::recursive_mutex> held(mMutex);
        mClosedByWriter = true;
    }
    // Woken after the lock is given back: see Read (B329).
    mWakers.notify_all();
}

void PipedInputStream::KickWaiters()
{
    // Nothing of the pipe is read or written here, so nothing is held: the
    // waking itself asks for the condition variable's own lock (B329).
    mWakers.notify_all();
}

Boolean PipedInputStream::IsConnectedToAPipe()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    return mConnected;
}

void PipedInputStream::AttachedByWriter()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    mIn = -1;
    mOut = 0;
    mConnected = true;
}

ECode PipedInputStream::CheckStateForReceive()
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

ECode PipedInputStream::AwaitSpace(
    std::unique_lock<std::recursive_mutex>& held)
{
    while (mIn == mOut) {
        // The room may never come: the pipe may have been closed or the
        // reading half may be gone while the wait stood.
        FAIL_RETURN(CheckStateForReceive());
        // The buffer is full: kick any reader that waits for bytes, outside
        // this lock, for the reason told in Read (B329).
        held.unlock();
        mWakers.notify_all();
        held.lock();
        mWakers.wait_for(held, std::chrono::seconds(1));
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
