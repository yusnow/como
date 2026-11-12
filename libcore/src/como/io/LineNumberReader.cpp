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

#include "como/io/LineNumberReader.h"

using como::E_OUT_OF_MEMORY_ERROR;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(LineNumberReader, BufferedReader, ILineNumberReader);

ECode LineNumberReader::Constructor(
    /* [in] */ IReader* in)
{
    return BufferedReader::Constructor(in);
}

ECode LineNumberReader::Constructor(
    /* [in] */ IReader* in,
    /* [in] */ Integer size)
{
    mLineNumber = 0;
    mMarkedLineNumber = 0;
    mReadSomething = false;
    mAtLineEnd = true;
    mEndCounted = false;
    return BufferedReader::Constructor(in, size);
}

ECode LineNumberReader::GetLineNumber(
    /* [out] */ Integer& number)
{
    number = mLineNumber;
    return NOERROR;
}

ECode LineNumberReader::SetLineNumber(
    /* [in] */ Integer number)
{
    mLineNumber = number;
    return NOERROR;
}

void LineNumberReader::OnEndOfText()
{
    // What stood after the last line end is a line of its own even though no
    // line end came after it, which is what the JVM answers: "a\nb\nc" stands
    // at three once it is all read. It is counted once, however often the end
    // is asked of.
    if (mEndCounted || !mReadSomething || mAtLineEnd) {
        return;
    }
    mLineNumber++;
    mEndCounted = true;
}

ECode LineNumberReader::Read(
    /* [out] */ Integer& c)
{
    ECode ec = BufferedReader::Read(c);
    if (FAILED(ec)) {
        return ec;
    }
    if (c < 0) {
        OnEndOfText();
        return NOERROR;
    }
    mReadSomething = true;
    if (c == U'\n') {
        mLineNumber++;
        mAtLineEnd = true;
    }
    else {
        mAtLineEnd = false;
    }
    return NOERROR;
}

ECode LineNumberReader::Read(
    /* [out] */ Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    ECode ec = BufferedReader::Read(buffer, offset, size, number);
    if (FAILED(ec)) {
        return ec;
    }
    if (number < 0) {
        OnEndOfText();
        return NOERROR;
    }
    if (number == 0) {
        return NOERROR;
    }
    mReadSomething = true;
    for (Integer i = 0; i < number; i++) {
        Char one = buffer[offset + i];
        if (one == U'\n') {
            mLineNumber++;
            mAtLineEnd = true;
        }
        else {
            mAtLineEnd = false;
        }
    }
    return NOERROR;
}

ECode LineNumberReader::ReadLine(
    /* [out] */ String& line)
{
    ECode ec = BufferedReader::ReadLine(line);
    if (FAILED(ec)) {
        return ec;
    }
    if (line.IsNull()) {
        // What stands after the last line end, if anything, is a line of its
        // own; a text that ended at a line end has nothing more to count.
        OnEndOfText();
        return NOERROR;
    }
    // A line that was read ended at a line end, and the one after it stands
    // where the reading goes on.
    mReadSomething = true;
    mLineNumber++;
    mAtLineEnd = true;
    mEndCounted = false;
    return NOERROR;
}

ECode LineNumberReader::Skip(
    /* [in] */ Long count,
    /* [out] */ Long& number)
{
    number = 0;
    if (count <= 0) {
        return NOERROR;
    }
    // What is skipped is read and let go of, so that the line ends in it are
    // counted the way they are counted when it is read - which is what java
    // does with its own skip.
    Array<Char> room(512);
    if (room.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Long left = count;
    while (left > 0) {
        Integer wanted = (left < 512) ? (Integer)left : 512;
        Integer got = 0;
        ECode ec = Read(room, 0, wanted, got);
        if (FAILED(ec)) {
            return ec;
        }
        if (got <= 0) {
            break;
        }
        number += got;
        left -= got;
    }
    return NOERROR;
}

ECode LineNumberReader::Mark(
    /* [in] */ Integer readAheadLimit)
{
    FAIL_RETURN(BufferedReader::Mark(readAheadLimit));
    // What the count stands at is taken with the mark, so that going back
    // takes the count back as well.
    mMarkedLineNumber = mLineNumber;
    return NOERROR;
}

ECode LineNumberReader::Reset()
{
    FAIL_RETURN(BufferedReader::Reset());
    mLineNumber = mMarkedLineNumber;
    return NOERROR;
}

}  // namespace io
}  // namespace como
