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

#ifndef COMO_IO_LINENUMBERREADER_H_
#define COMO_IO_LINENUMBERREADER_H_

#include "como/io/BufferedReader.h"
#include "como.io.ILineNumberReader.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.LineNumberReader: a buffered reader that
 * keeps count of the line ends it read.
 *
 * What a line ends at, told straight and measured against the JVM: a line ends
 * at a '\n', and the last line that ends without one is counted when the end of
 * the text is reached. A lone '\r' is not a line end here, where java counts it
 * as one.
 *
 * A mark takes the count with it and a reset takes it back, which is what java
 * does as well.
 */
class COM_PUBLIC LineNumberReader
    : public BufferedReader
    , public ILineNumberReader
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IReader* in);

    ECode Constructor(
        /* [in] */ IReader* in,
        /* [in] */ Integer size);

    ECode GetLineNumber(
        /* [out] */ Integer& number) override;

    ECode SetLineNumber(
        /* [in] */ Integer number) override;

    ECode Read(
        /* [out] */ Integer& c) override;

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode ReadLine(
        /* [out] */ String& line) override;

    ECode Skip(
        /* [in] */ Long count,
        /* [out] */ Long& number) override;

    ECode Mark(
        /* [in] */ Integer readAheadLimit) override;

    ECode Reset() override;

private:
    /** Says that the end was reached and the last line had no line end, once:
     * what is counted is counted once, however often the end is asked of. */
    void OnEndOfText();

    /** The count of line ends read so far. */
    Integer mLineNumber = 0;

    /** What the count stood at when the mark was taken. */
    Integer mMarkedLineNumber = 0;

    /** Whether anything was read at all. */
    Boolean mReadSomething = false;

    /** Whether the last char read stood at a line end. */
    Boolean mAtLineEnd = true;

    /** Whether the last line was counted already when the end was reached. */
    Boolean mEndCounted = false;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_LINENUMBERREADER_H_
