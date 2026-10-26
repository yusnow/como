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

#ifndef LIBCORE_IO_STREAMS_H_
#define LIBCORE_IO_STREAMS_H_

#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IReader.h"
#include <comotypes.h>

using namespace como;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IReader;

namespace libcore {
namespace io {

class COM_PUBLIC Streams {
public:
    /**
     * Implements InputStream.read(int) in terms of InputStream.read(byte[], int, int).
     * InputStream assumes that you implement InputStream.read(int) and provides default
     * implementations of the others, but often the opposite is more efficient.
     */
    static ECode ReadSingleByte(
        /* [in] */ IInputStream* in,
        /* [out] */ Integer* result);

    /**
     * Implements OutputStream.write(int) in terms of OutputStream.write(byte[], int, int).
     * OutputStream assumes that you implement OutputStream.write(int) and provides default
     * implementations of the others, but often the opposite is more efficient.
     */
    static ECode WriteSingleByte(
        /* [in] */ IOutputStream* out,
        /* [in] */ Integer b);

    /**
     * Fills 'dst' with bytes from 'in', throwing EOFException if insufficient bytes are available.
     */
    static ECode ReadFully(
        /* [in] */ IInputStream* in,
        /* [out] */ Array<Byte>& dst);

    /**
     * Reads exactly 'byteCount' bytes from 'in' (into 'dst' at offset 'offset'), and throws
     * EOFException if insufficient bytes are available.
     *
     * Used to implement java.io.DataInputStream.readFully(byte[], int, int).
     */
    static ECode ReadFully(
        /* [in] */ IInputStream* in,
        /* [out] */ Array<Byte>& dst,
        /* [in] */ Integer offset,
        /* [in] */ Integer byteCount);

    /**
     * Returns a byte[] containing the remainder of 'in', closing it when done.
     */
    static ECode ReadFully(
        /* [in] */ IInputStream* in,
        /* [out, callee] */ Array<Byte>** result);

    /**
     * Returns a byte[] containing the remainder of 'in'.
     */
    static ECode ReadFullyNoClose(
        /* [in] */ IInputStream* in,
        /* [out, callee] */ Array<Byte>** result);

    /**
     * Returns the remainder of 'reader' as a string, closing it when done.
     */
    static ECode ReadFully(
        /* [in] */ IReader* reader,
        /* [out] */ String* result);

    static ECode SkipAll(
        /* [in] */ IInputStream* in);

    /**
     * Skip <b>at most</b> 'byteCount' bytes from 'in' by calling read repeatedly
     * until either the stream is exhausted or we read fewer bytes than we ask for.
     *
     * This method reuses the skip buffer but is careful to never use it at the
     * same time that another stream is using it. Otherwise streams that use the
     * caller's buffer for consistency checks like CRC could be clobbered by other
     * threads. A thread-local buffer is also insufficient because some streams may
     * call other streams in their skip() method, also clobbering the buffer.
     */
    static ECode SkipByReading(
        /* [in] */ IInputStream* in,
        /* [in] */ Long byteCount,
        /* [out] */ Long* result);

    /**
     * Copies all of the bytes from 'in' to 'out'. Neither stream is closed.
     * Returns the total number of bytes transferred.
     */
    static ECode Copy(
        /* [in] */ IInputStream* in,
        /* [in] */ IOutputStream* out,
        /* [out] */ Integer* result);

    /**
     * Returns the ASCII characters up to but not including the next "\r\n", or "\n".
     *
     * Returns EOFException if the stream is exhausted before the next newline character.
     */
    static ECode ReadAsciiLine(
        /* [in] */ IInputStream* in,
        /* [out] */ String* result);

private:
    Streams();
};

}  // namespace io
}  // namespace libcore

#endif  // LIBCORE_IO_STREAMS_H_
