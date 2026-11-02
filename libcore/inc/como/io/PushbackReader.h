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

#ifndef COMO_IO_PUSHBACKREADER_H_
#define COMO_IO_PUSHBACKREADER_H_

#include "como/io/Reader.h"
#include "como.io.IPushbackReader.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.PushbackReader: a reader over another reader
 * with a room of its own in front of it, where what was read may be put back
 * and read again.
 *
 * What is put back comes out before what the reader behind holds, and what was
 * put back last comes out first. A mark is not supported, which is what java
 * answers as well: the room in front is not the reader's to mark.
 */
class COM_PUBLIC PushbackReader
    : public Reader
    , public IPushbackReader
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IReader* source);

    ECode Constructor(
        /* [in] */ IReader* source,
        /* [in] */ Integer size);

    ECode Read(
        /* [out] */ Integer& c) override;

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode Skip(
        /* [in] */ Long count,
        /* [out] */ Long& number) override;

    ECode IsReady(
        /* [out] */ Boolean& ready) override;

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override;

    ECode Mark(
        /* [in] */ Integer readAheadLimit) override;

    ECode Reset() override;

    ECode Close() override;

    ECode Unread(
        /* [in] */ Char c) override;

    ECode Unread(
        /* [in] */ const Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer count) override;

    ECode Unread(
        /* [in] */ const Array<Char>& buffer) override;

private:
    /** Whether the reader behind is still there. */
    ECode EnsureOpen();

    /** The reader behind this one. */
    AutoPtr<IReader> mIn;

    /** The room in front: what is put back stands in [mPos, length). */
    Array<Char> mBuf;

    /** Where what was put back begins. */
    Integer mPos = 0;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_PUSHBACKREADER_H_
