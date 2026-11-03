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

#ifndef COMO_IO_PIPEDINPUTSTREAM_H_
#define COMO_IO_PIPEDINPUTSTREAM_H_

#include <chrono>
#include <condition_variable>
#include <mutex>
#include "como/core/Thread.h"
#include "como/io/InputStream.h"
#include "como.io.IPipedInputStream.h"

using como::core::IThread;

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.PipedInputStream: the reading half of a
 * pipe. The bytes a writer puts into the piped output stream it is tied to
 * land in the circular buffer this stream holds; a write waits while the
 * buffer is full and a read waits while it is empty, so the two halves may
 * stand in different threads.
 *
 * The answers were measured against the JVM (§6.199): a read on a pipe that
 * was never tied to a writer answers E_IO_EXCEPTION ("Pipe not connected"),
 * so does a read after this stream was closed ("Pipe closed"); when the
 * writer was closed the bytes still inside are read out first and then the
 * end of the stream is answered as -1, again and again. When the thread of
 * the writing half is gone without the stream being closed, the first read
 * that finds the buffer empty answers E_IO_EXCEPTION ("Write end dead").
 *
 * A mark is not supported, which is what the base answers and what java.io
 * answers for this stream as well.
 */
class COM_PUBLIC PipedInputStream
    : public InputStream
    , public IPipedInputStream
{
public:
    COMO_INTERFACE_DECL();

    PipedInputStream();

    ECode Constructor();

    /**
     * Creates a stream whose circular buffer holds pipeSize bytes.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when pipeSize is zero or less,
     * and E_OUT_OF_MEMORY_ERROR when the buffer cannot be allocated.
     */
    ECode Constructor(
        /* [in] */ Integer pipeSize);

    /**
     * Creates a stream of the default size tied to src at once.
     *
     * Returns what InitPipe and Connect answer; see there.
     */
    ECode Constructor(
        /* [in] */ IPipedOutputStream* src);

    /**
     * Creates a stream whose circular buffer holds pipeSize bytes, tied
     * to src at once.
     *
     * Returns what InitPipe and Connect answer; see there.
     */
    ECode Constructor(
        /* [in] */ IPipedOutputStream* src,
        /* [in] */ Integer pipeSize);

    /**
     * Ties this stream to src by asking src to do the tying, so that both
     * directions of Connect land in the same place: the checking and the
     * setting are the writer's.
     *
     * Returns E_NULL_POINTER_EXCEPTION when src is not there.
     */
    ECode Connect(
        /* [in] */ IPipedOutputStream* src) override;

    ECode Read(
        /* [out] */ Integer& value) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    /**
     * Answers how many bytes are in the circular buffer right now. What
     * java.io answers here does not look at the state of the pipe at all:
     * an unconnected or closed pipe simply has nothing inside, so the
     * answer is 0 with NOERROR even then.
     */
    ECode Available(
        /* [out] */ Integer& number) override;

    ECode Close() override;

    using InputStream::Read;

    // ---- the calls of the writing half, which are not part of the CDL ----

    /**
     * Takes one byte in, waiting while the buffer is full. Answers
     * E_IO_EXCEPTION when the pipe is not tied, was closed on either end,
     * or the thread of the reading half is gone.
     */
    ECode Receive(
        /* [in] */ Integer b);

    /**
     * Takes size bytes in, waiting while the buffer has no room for the
     * next of them.
     */
    ECode Receive(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size);

    /**
     * What the writing half's Close does: the bytes still inside are read
     * out first and then the end of the stream is answered.
     */
    void ReceivedLast();

    /**
     * Wakes whoever waits, which is what the writing half's Flush does.
     */
    void KickWaiters();

    /** Whether this stream is tied to a writing half. */
    Boolean IsConnectedToAPipe();

    /** What the writing half's Connect does: it starts the buffer empty. */
    void AttachedByWriter();

private:
    /**
     * Allocates the circular buffer, which begins empty and stays empty
     * until a writing half is tied.
     */
    ECode InitPipe(
        /* [in] */ Integer pipeSize);

    /**
     * The checks java.io's checkStateForReceive does before a byte is
     * taken in: the pipe must be tied and open on both ends, and the
     * thread of the reading half must still stand.
     */
    ECode CheckStateForReceive();

    /**
     * Waits while the buffer is full, kicking the readers each second so
     * that a writer does not wait forever beside a reading end that is
     * gone. Answers E_IO_EXCEPTION when the pipe was closed or the
     * reading half is gone while the wait stood.
     */
    ECode AwaitSpace(
        std::unique_lock<std::recursive_mutex>& held);

private:
    /** The default room of the circular buffer, in bytes. */
    static constexpr Integer DEFAULT_PIPE_SIZE = 1024;

    /** The circular buffer, which stands from the first Constructor on. */
    Array<Byte> mBuffer;

    /** Where the next byte written lands; -1 stands for an empty buffer. */
    Integer mIn = -1;

    /** Where the next byte read comes from. */
    Integer mOut = 0;

    Boolean mConnected = false;
    Boolean mClosedByWriter = false;
    Boolean mClosedByReader = false;

    /** The thread that read last, and the thread that wrote last: a dead
     * one of them is what makes a read answer "write end dead" and a
     * write answer "read end dead". */
    AutoPtr<IThread> mReadSide;
    AutoPtr<IThread> mWriteSide;

    /** What every question about the buffer is asked under. */
    mutable std::recursive_mutex mMutex;

    /** What waiters wait on, woken the way java.io's notifyAll does. */
    std::condition_variable_any mWakers;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_PIPEDINPUTSTREAM_H_
