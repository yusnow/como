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

#ifndef COMO_IO_LINENUMBERINPUTSTREAM_H_
#define COMO_IO_LINENUMBERINPUTSTREAM_H_

#include <mutex>
#include "como/io/FilterInputStream.h"
#include "como.io.ILineNumberInputStream.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.LineNumberInputStream: a stream over another
 * stream that keeps count of the line endings it read.
 *
 * What a line ends at, measured against the JVM: a '\n' counts, a '\r' counts,
 * and the '\n' of a "\r\n" does not count again - the two halves are one
 * ending. What stands after the last ending is not counted even when the end of
 * the stream is reached, so "a\nb\nc" stands at two here where the reader of
 * the same name stands at three.
 *
 * What is read is handed out the way the JVM hands it out as well: a '\r' and
 * a "\r\n" both come out as one '\n' (B188). The byte a '\r' peeks at stands in
 * mPushBack until the next read asks for it, so however a run of reads falls
 * upon a "\r\n" the pair comes out as one '\n'.
 *
 * A mark takes the count and the peeked byte with it, and a reset takes both
 * back. What the stream says it can give without blocking is a half of what
 * stands behind it, because two of its bytes may be one ending.
 */
class COM_PUBLIC LineNumberInputStream
    : public FilterInputStream
    , public ILineNumberInputStream
{
public:
    COMO_INTERFACE_DECL();

    /** The base takes the stream it stands on when it is made, and this one
     * takes it when the Constructor is asked: what it stands on is set there. */
    LineNumberInputStream()
        : FilterInputStream(nullptr) {}

    ECode Constructor(
        /* [in] */ IInputStream* in);

    ECode GetLineNumber(
        /* [out] */ Integer& number) override;

    ECode SetLineNumber(
        /* [in] */ Integer number) override;

    ECode Read(
        /* [out] */ Integer& value) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode Skip(
        /* [in] */ Long count,
        /* [out] */ Long& number) override;

    ECode Available(
        /* [out] */ Integer& number) override;

    ECode Mark(
        /* [in] */ Integer readLimit) override;

    ECode Reset() override;

private:
    /** The count of line endings read so far. */
    Integer mLineNumber = 0;

    /** What the count stood at when the mark was taken. */
    Integer mMarkedLineNumber = 0;

    /** The byte a '\r' peeked at, to hand out at the next read; -1 is none. */
    Integer mPushBack = -1;

    /** What the peeked byte was when the mark was taken. */
    Integer mMarkedPushBack = -1;

    /** What the count and the reading are asked under. */
    mutable std::recursive_mutex mMutex;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_LINENUMBERINPUTSTREAM_H_
