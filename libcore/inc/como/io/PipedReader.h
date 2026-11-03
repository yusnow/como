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

#ifndef COMO_IO_PIPEDREADER_H_
#define COMO_IO_PIPEDREADER_H_

#include <chrono>
#include <condition_variable>
#include <mutex>
#include "como/core/Thread.h"
#include "como/io/Reader.h"
#include "como.io.IPipedReader.h"

using como::core::IThread;

namespace como {
namespace io {

class PipedWriter;

/**
 * The COMO counterpart of java.io.PipedReader: the reading half of a pipe of
 * chars. The chars a writer puts into the piped writer it is tied to land in
 * the circular buffer this reader holds; a write waits while the buffer is
 * full and a read waits while it is empty, so the two halves may stand in
 * different threads.
 *
 * The answers were measured against the JVM (§6.199). They are the ones of
 * PipedInputStream with two differences of the java.io class itself: the
 * checks of the state stand before the ones of the window (so a read of a
 * zero-length window on a pipe that was never tied answers "Pipe not
 * connected", where the stream of bytes answers 0), and the tying refuses a
 * reading half that was closed ("Pipe closed").
 */
class COM_PUBLIC PipedReader
    : public Reader
    , public IPipedReader
{
public:
    COMO_INTERFACE_DECL();

    PipedReader();

    ECode Constructor();

    /**
     * Creates a reader whose circular buffer holds pipeSize chars.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when pipeSize is zero or less,
     * and E_OUT_OF_MEMORY_ERROR when the buffer cannot be allocated.
     */
    ECode Constructor(
        /* [in] */ Integer pipeSize);

    /**
     * Creates a reader of the default size tied to src at once.
     *
     * Returns what InitPipe and Connect answer; see there.
     */
    ECode Constructor(
        /* [in] */ IPipedWriter* src);

    /**
     * Creates a reader whose circular buffer holds pipeSize chars, tied
     * to src at once.
     *
     * Returns what InitPipe and Connect answer; see there.
     */
    ECode Constructor(
        /* [in] */ IPipedWriter* src,
        /* [in] */ Integer pipeSize);

    /**
     * Ties this reader to src by asking src to do the tying, so that both
     * directions of Connect land in the same place: the checking and the
     * setting are the writer's.
     *
     * Returns E_NULL_POINTER_EXCEPTION when src is not there.
     */
    ECode Connect(
        /* [in] */ IPipedWriter* src) override;

    ECode Read(
        /* [out] */ Integer& c) override;

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    /**
     * Answers whether the next read can be answered at once, which stands
     * for whether the circular buffer holds a char.
     *
     * Returns E_IO_EXCEPTION when the pipe is not tied, this reader was
     * closed, or the thread of the writing half is gone while the buffer
     * is empty.
     */
    ECode IsReady(
        /* [out] */ Boolean& ready) override;

    ECode Close() override;

    using Reader::Read;

    // ---- the calls of the writing half, which are not part of the CDL ----

    /**
     * Takes one char in, waiting while the buffer is full. Answers
     * E_IO_EXCEPTION when the pipe is not tied, was closed on either end,
     * or the thread of the reading half is gone.
     */
    ECode Receive(
        /* [in] */ Integer c);

    /**
     * Takes the chars of a window in, one after another, which is the way
     * java.io does it: the checks of the state stand once for each char.
     */
    ECode Receive(
        /* [in] */ const Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size);

    /**
     * What the writing half's Close does: the chars still inside are read
     * out first and then the end of the stream is answered.
     */
    void ReceivedLast();

    /**
     * Wakes whoever waits, which is what the writing half's Flush does.
     */
    void KickWaiters();

    /** Whether this reader is tied to a writing half. */
    Boolean IsConnectedToAPipe();

    /** Whether this reader was closed, which the tying refuses. */
    Boolean WasClosedByPipeReader();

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
     * The checks java.io does before a char is taken in or handed out:
     * the pipe must be tied and open on the reading end, and the thread
     * of the reading half must still stand.
     */
    ECode CheckStateForReceive();

    /**
     * Waits while the buffer is full, kicking the readers each second.
     * Answers E_IO_EXCEPTION when the pipe was closed or the reading
     * half is gone while the wait stood.
     */
    ECode AwaitSpace(
        std::unique_lock<std::recursive_mutex>& held);

private:
    /** The default room of the circular buffer, in chars. */
    static constexpr Integer DEFAULT_PIPE_SIZE = 1024;

    /** The circular buffer, which stands from the first Constructor on. */
    Array<Char> mBuffer;

    /** Where the next char written lands; -1 stands for an empty buffer. */
    Integer mIn = -1;

    /** Where the next char read comes from. */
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

#endif  // COMO_IO_PIPEDREADER_H_
