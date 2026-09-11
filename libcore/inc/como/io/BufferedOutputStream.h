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

#ifndef __COMO_IO_BUFFEREDOUTPUTSTREAM_H__
#define __COMO_IO_BUFFEREDOUTPUTSTREAM_H__

#include "como/io/FilterOutputStream.h"
#include "como/io/OutputStream.h"
#include "como.io.IBufferedOutputStream.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.BufferedOutputStream: writes bytes into an
 * internal buffer and hands them to the underlying stream in much larger
 * chunks, which turns many small writes into few big ones.
 *
 * Nothing reaches the underlying stream until the buffer fills up, flush() is
 * called, or the stream is closed, so flush() is what makes the output
 * observable rather than the writes themselves.
 */
class BufferedOutputStream
    : public FilterOutputStream
    , public IBufferedOutputStream
{
public:
    COMO_INTERFACE_DECL();

    /**
     * FilterOutputStream has no default constructor, but the COMO object
     * factory needs one to instantiate a coclass before Constructor() runs.
     */
    inline BufferedOutputStream()
        : FilterOutputStream(nullptr)
    {}

    // `in` is a CDL keyword, so the parameter is named outputStream to keep
    // the C++ declaration and the coclass definition in step.
    ECode Constructor(
        /* [in] */ IOutputStream* outputStream);

    ECode Constructor(
        /* [in] */ IOutputStream* outputStream,
        /* [in] */ Integer size);

    ECode Write(
        /* [in] */ Integer byte) override;

    ECode Write(
        /* [in] */ const Array<Byte>& buffer) override;

    ECode Write(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override;

    ECode Flush() override;

    ECode Close() override;

    using FilterOutputStream::Write;

private:
    /**
     * Fails with E_IO_EXCEPTION once the stream has been closed.
     */
    ECode EnsureOpen();

    /**
     * Hands whatever is buffered to the underlying stream.
     */
    ECode FlushBuffer();

    static constexpr Integer DEFAULT_BUFFER_SIZE = 8192;

protected:
    /**
     * The internal buffer, empty once the stream has been closed.
     */
    Array<Byte> mBuf;

    /**
     * How many bytes of mBuf are waiting to be written.
     */
    Integer mCount = 0;
};

} // namespace io
} // namespace como

#endif // __COMO_IO_BUFFEREDOUTPUTSTREAM_H__
