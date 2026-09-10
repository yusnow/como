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

#ifndef __COMO_IO_FILTEROUTPUTSTREAM_H__
#define __COMO_IO_FILTEROUTPUTSTREAM_H__

#include "como/io/OutputStream.h"
#include <comosp.h>

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.FilterOutputStream: a base for output streams
 * that process data on the way through, forwarding every request to an
 * underlying stream so a subclass only overrides what it actually changes.
 *
 * FilterOutputStream adds no interface of its own, so it stays a plain C++
 * class, the same shape as HeapByteBuffer. A derived object is still reachable
 * as an IOutputStream through the OutputStream base.
 */
class FilterOutputStream
    : public OutputStream
{
public:
    inline FilterOutputStream(
        /* [in] */ IOutputStream* out)
        : mOut(out)
    {}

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

protected:
    /**
     * The underlying output stream to be filtered.
     */
    AutoPtr<IOutputStream> mOut;
};

} // namespace io
} // namespace como

#endif // __COMO_IO_FILTEROUTPUTSTREAM_H__
