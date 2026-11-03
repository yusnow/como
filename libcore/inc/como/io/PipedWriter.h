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

#ifndef COMO_IO_PIPEDWRITER_H_
#define COMO_IO_PIPEDWRITER_H_

#include <mutex>
#include "como/io/PipedReader.h"
#include "como/io/Writer.h"
#include "como.io.IPipedWriter.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.PipedWriter: the writing half of a pipe of
 * chars. What is written here lands in the circular buffer of the piped
 * reader this stream is tied to, and the write waits while that buffer is
 * full, so the two halves may stand in different threads.
 *
 * The answers were measured against the JVM (§6.199). They are the ones of
 * PipedOutputStream with two differences of the java.io class itself: the
 * tying refuses a reading half that was closed or a writing half that was
 * closed already ("Pipe closed", where the stream of bytes would tie), and
 * the Flush answers "Pipe closed" once this stream or the reading half was
 * closed.
 */
class COM_PUBLIC PipedWriter
    : public Writer
    , public IPipedWriter
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    /**
     * Creates a writer tied to snk at once.
     *
     * Returns what Connect answers; see there.
     */
    ECode Constructor(
        /* [in] */ IPipedReader* snk);

    /**
     * Ties this writer to snk. Either end may do the tying: the checks
     * are made here, on both ends at once.
     *
     * Returns E_NULL_POINTER_EXCEPTION when snk is not there,
     * E_IO_EXCEPTION when this writer or snk is tied to something else
     * already, and E_IO_EXCEPTION when this writer or snk was closed.
     */
    ECode Connect(
        /* [in] */ IPipedReader* snk) override;

    /**
     * Writes len chars of buffer, the first of them at off, waiting while
     * the buffer of the reading half has no room for the next of them.
     * The checks of the state stand once for each char, which is the way
     * java.io does it.
     *
     * Returns E_NULL_POINTER_EXCEPTION when buffer is not there,
     * E_INDEX_OUT_OF_BOUNDS_EXCEPTION when the slice does not lie inside
     * buffer, and E_IO_EXCEPTION in the states named above.
     */
    ECode Write(
        /* [in] */ const Array<Char>& buffer,
        /* [in] */ Integer off,
        /* [in] */ Integer len) override;

    /**
     * Wakes a reader that waits for chars.
     *
     * Returns E_IO_EXCEPTION when this writer or the reading half was
     * closed; a writer that was never tied has nothing to wake and
     * answers NOERROR.
     */
    ECode Flush() override;

    /**
     * Closes the writing half: the reading half answers the end of the
     * stream once it has read out what is inside. Closing twice is
     * harmless.
     */
    ECode Close() override;

    using Writer::Write;

private:
    /** The reading half this stream is tied to, kept alive by the
     * interface reference. */
    AutoPtr<IPipedReader> mSink;

    /** The same reading half as its class, which the internal calls of
     * receiving go through. */
    PipedReader* mSinkImpl = nullptr;

    /** Whether this writer was closed, which the tying and the Flush
     * refuse. */
    Boolean mClosed = false;

    /** What the tying is asked under. */
    std::recursive_mutex mMutex;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_PIPEDWRITER_H_
