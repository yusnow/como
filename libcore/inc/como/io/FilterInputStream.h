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

#ifndef __COMO_IO_FILTERINPUTSTREAM_H__
#define __COMO_IO_FILTERINPUTSTREAM_H__

#include "como/io/InputStream.h"
#include <comosp.h>

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.FilterInputStream: a base for input streams
 * that process data on the way through, forwarding every request to an
 * underlying stream so a subclass only overrides what it actually changes.
 *
 * FilterInputStream adds no interface of its own, so it stays a plain C++
 * class, the same shape as HeapByteBuffer. A derived object is still reachable
 * as an IInputStream through the InputStream base.
 */
class FilterInputStream
    : public InputStream
{
public:
    inline FilterInputStream(
        /* [in] */ IInputStream* in)
        : mIn(in)
    {}

    ECode Read(
        /* [out] */ Integer& value) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [out] */ Integer& number) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode Skip(
        /* [in] */ Long byteCount,
        /* [out] */ Long& number) override;

    ECode Available(
        /* [out] */ Integer& number) override;

    ECode Close() override;

    ECode Mark(
        /* [in] */ Integer readLimit) override;

    ECode Reset() override;

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override;

protected:
    /**
     * The input stream to be filtered.
     */
    AutoPtr<IInputStream> mIn;
};

} // namespace io
} // namespace como

#endif // __COMO_IO_FILTERINPUTSTREAM_H__
