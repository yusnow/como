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

#ifndef COMO_IO_PIPEDOUTPUTSTREAM_H_
#define COMO_IO_PIPEDOUTPUTSTREAM_H_

#include <mutex>
#include "como/io/InputStream.h"
#include "como/io/OutputStream.h"
#include "como/io/PipedInputStream.h"
#include "como.io.IPipedOutputStream.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.PipedOutputStream: the writing half of a
 * pipe. What is written here lands in the circular buffer of the piped input
 * stream this stream is tied to, and the write waits while that buffer is
 * full, so the two halves may stand in different threads.
 *
 * The answers were measured against the JVM (§6.199): a write on a stream
 * that was never tied answers E_IO_EXCEPTION ("Pipe not connected"); after
 * this stream was closed a write answers E_IO_EXCEPTION ("Pipe closed"),
 * and so does a write after the reading half was closed. The Flush of a
 * stream that was never tied has nothing to wake and answers NOERROR, even
 * after a close - which is where this stream differs from PipedWriter, whose
 * Flush answers "Pipe closed" once it was closed.
 */
class COM_PUBLIC PipedOutputStream
    : public OutputStream
    , public IPipedOutputStream
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    /**
     * Creates a stream tied to snk at once.
     *
     * Returns what Connect answers; see there.
     */
    ECode Constructor(
        /* [in] */ IPipedInputStream* snk);

    /**
     * Ties this stream to snk. Either end may do the tying: the check of
     * "already tied" is made here, on both ends at once.
     *
     * Returns E_NULL_POINTER_EXCEPTION when snk is not there, and
     * E_IO_EXCEPTION when this stream or snk is tied to something else
     * already.
     */
    ECode Connect(
        /* [in] */ IPipedInputStream* snk) override;

    ECode Write(
        /* [in] */ Integer byte) override;

    /**
     * Writes size bytes of buffer, the first of them at offset, waiting
     * while the buffer of the reading half has no room for the next of
     * them.
     *
     * Returns E_NULL_POINTER_EXCEPTION when buffer is not there,
     * E_INDEX_OUT_OF_BOUNDS_EXCEPTION when the slice does not lie inside
     * buffer, and E_IO_EXCEPTION in the states named above.
     */
    ECode Write(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override;

    /**
     * Wakes a reader that waits for bytes; a stream that was never tied
     * has nothing to wake and answers NOERROR.
     */
    ECode Flush() override;

    /**
     * Closes the writing half: the reading half answers the end of the
     * stream once it has read out what is inside. Closing twice is
     * harmless.
     */
    ECode Close() override;

    using OutputStream::Write;

private:
    /** The reading half this stream is tied to, kept alive by the
     * interface reference. */
    AutoPtr<IPipedInputStream> mSink;

    /** The same reading half as its class, which the internal calls of
     * receiving go through. */
    PipedInputStream* mSinkImpl = nullptr;

    /** What the tying is asked under. */
    std::recursive_mutex mMutex;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_PIPEDOUTPUTSTREAM_H_
