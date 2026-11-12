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

#include "como/core/AutoLock.h"
#include "como/core/CStringBuffer.h"
#include "como/core/Math.h"
#include "como/io/BufferedReader.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::CStringBuffer;
using como::core::IID_IAutoCloseable;
using como::core::IID_IStringBuffer;
using como::core::IStringBuffer;
using como::core::Math;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(BufferedReader, Reader, IBufferedReader);

ECode BufferedReader::Constructor(
    /* [in] */ IReader* in)
{
    return Constructor(in, DEFAULT_CHAR_BUFFER_SIZE);
}

ECode BufferedReader::Constructor(
    /* [in] */ IReader* in,
    /* [in] */ Integer size)
{
    if (nullptr == in) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    if (size <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Reader::Constructor();
    mIn = in;
    mCb = Array<Char>(size);
    if (mCb.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mNChars = 0;
    mNextChar = 0;
    return NOERROR;
}

ECode BufferedReader::EnsureOpen()
{
    if (nullptr == mIn) {
        Logger::E("BufferedReader", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode BufferedReader::Fill()
{
    Integer dst;
    if (mMarkedChar <= UNMARKED) {
        // No mark in effect: fill from the beginning of the buffer.
        dst = 0;
    } else {
        Integer delta = mNextChar - mMarkedChar;
        if (delta >= mReadAheadLimit) {
            // Gone past the read-ahead limit: the mark is invalidated.
            mMarkedChar = INVALIDATED;
            mReadAheadLimit = 0;
            dst = 0;
        } else {
            if (mReadAheadLimit <= (Integer)mCb.GetLength()) {
                // The marked characters fit in the current buffer, slide them
                // back to the beginning and read on after them.
                mCb.Copy(0, mCb, mMarkedChar, delta);
                mMarkedChar = 0;
                dst = delta;
            } else {
                // The read-ahead limit needs a bigger buffer.
                Integer nlength = (Integer)mCb.GetLength() * 2;
                if (nlength > mReadAheadLimit) {
                    nlength = mReadAheadLimit;
                }
                Array<Char> ncb(nlength);
                if (ncb.IsNull()) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
                ncb.Copy(0, mCb, mMarkedChar, delta);
                mCb = ncb;
                mMarkedChar = 0;
                dst = delta;
            }
            mNextChar = mNChars = delta;
        }
    }

    Integer n = 0;
    do {
        FAIL_RETURN(mIn->Read(mCb, dst, (Integer)mCb.GetLength() - dst, n));
    } while (n == 0);

    if (n > 0) {
        mNChars = dst + n;
        mNextChar = dst;
    }
    return NOERROR;
}

ECode BufferedReader::Read(
    /* [out] */ Integer& c)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    while (true) {
        if (mNextChar >= mNChars) {
            FAIL_RETURN(Fill());
            if (mNextChar >= mNChars) {
                c = -1;
                return NOERROR;
            }
        }
        if (mSkipLF) {
            mSkipLF = false;
            if (mCb[mNextChar] == '\n') {
                mNextChar++;
                continue;
            }
        }
        c = mCb[mNextChar++];
        return NOERROR;
    }
}

ECode BufferedReader::Read1(
    /* [out] */ Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    // If the request is large enough, hand it straight to the underlying
    // reader when the buffer is empty and no mark is in effect.
    if (mNextChar >= mNChars) {
        if ((size >= (Integer)mCb.GetLength()) && (mMarkedChar <= UNMARKED) && !mSkipLF) {
            return mIn->Read(buffer, offset, size, number);
        }
        FAIL_RETURN(Fill());
    }

    if (mNextChar >= mNChars) {
        number = -1;
        return NOERROR;
    }

    if (mSkipLF) {
        mSkipLF = false;
        if (mCb[mNextChar] == '\n') {
            mNextChar++;
            if (mNextChar >= mNChars) {
                FAIL_RETURN(Fill());
            }
            if (mNextChar >= mNChars) {
                number = -1;
                return NOERROR;
            }
        }
    }

    Integer n = Math::Min(size, mNChars - mNextChar);
    buffer.Copy(offset, mCb, mNextChar, n);
    mNextChar += n;
    number = n;
    return NOERROR;
}

ECode BufferedReader::Read(
    /* [out] */ Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    /* Asked without asking a signed sum to overflow: `offset + size`
       does not fit in an Integer for the widest of each, and what comes
       out is negative - which a compiler is free to suppose never
       happens, and does, so that asking about it asks about nothing. */
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    } else if (size == 0) {
        number = 0;
        return NOERROR;
    }

    FAIL_RETURN(Read1(buffer, offset, size, number));
    if (number <= 0) {
        return NOERROR;
    }

    Integer n = number;
    Boolean inReady = false;
    while (n < size) {
        FAIL_RETURN(mIn->IsReady(inReady));
        if (!inReady) {
            break;
        }
        Integer n1 = 0;
        FAIL_RETURN(Read1(buffer, offset + n, size - n, n1));
        if (n1 <= 0) {
            break;
        }
        n += n1;
    }
    number = n;
    return NOERROR;
}

ECode BufferedReader::ReadLine(
    /* [out] */ String& line)
{
    return ReadLine(false, line);
}

ECode BufferedReader::ReadLine(
    /* [in] */ Boolean ignoreLF,
    /* [out] */ String& line)
{
    AutoPtr<IStringBuffer> s;
    Integer startChar;

    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    Boolean omitLF = ignoreLF || mSkipLF;

    while (true) {
        if (mNextChar >= mNChars) {
            FAIL_RETURN(Fill());
        }
        if (mNextChar >= mNChars) {  // EOF
            if (nullptr != s) {
                String str;
                s->ToString(str);
                line = str.IsEmpty() ? String() : str;
            } else {
                line = String();
            }
            return NOERROR;
        }

        Boolean eol = false;
        Char c = 0;
        Integer i;

        // Skip a leftover LF following a CR that terminated the last line.
        if (omitLF && (mCb[mNextChar] == '\n')) {
            mNextChar++;
        }
        mSkipLF = false;
        omitLF = false;

        for (i = mNextChar; i < mNChars; i++) {
            c = mCb[i];
            if ((c == '\n') || (c == '\r')) {
                eol = true;
                break;
            }
        }

        startChar = mNextChar;
        mNextChar = i;

        if (eol) {
            if (nullptr == s) {
                line = String(mCb, startChar, i - startChar);
            } else {
                s->Append(mCb, startChar, i - startChar);
                s->ToString(line);
            }
            mNextChar++;
            if (c == '\r') {
                mSkipLF = true;
            }
            return NOERROR;
        }

        if (nullptr == s) {
            CStringBuffer::New(IID_IStringBuffer, (IInterface**)&s);
        }
        s->Append(mCb, startChar, i - startChar);
    }
}

ECode BufferedReader::Skip(
    /* [in] */ Long count,
    /* [out] */ Long& number)
{
    if (count < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    Long r = count;
    while (r > 0) {
        if (mNextChar >= mNChars) {
            FAIL_RETURN(Fill());
        }
        if (mNextChar >= mNChars) {
            break;
        }
        if (mSkipLF) {
            mSkipLF = false;
            if (mCb[mNextChar] == '\n') {
                mNextChar++;
            }
        }
        Long d = (Long)(mNChars - mNextChar);
        if (r <= d) {
            mNextChar += (Integer)r;
            r = 0;
            break;
        } else {
            r -= d;
            mNextChar = mNChars;
        }
    }
    number = count - r;
    return NOERROR;
}

ECode BufferedReader::IsReady(
    /* [out] */ Boolean& ready)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    // If we're at EOF but the underlying reader is ready, fill the buffer so
    // that the pending skipLF can be resolved.
    if (mSkipLF) {
        Boolean inReady = false;
        if (mNextChar >= mNChars) {
            FAIL_RETURN(mIn->IsReady(inReady));
            if (inReady) {
                FAIL_RETURN(Fill());
            }
        }
        if (mNextChar < mNChars) {
            if (mCb[mNextChar] == '\n') {
                mNextChar++;
            }
            mSkipLF = false;
        }
    }
    if (mNextChar < mNChars) {
        ready = true;
        return NOERROR;
    }
    return mIn->IsReady(ready);
}

ECode BufferedReader::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    supported = true;
    return NOERROR;
}

ECode BufferedReader::Mark(
    /* [in] */ Integer readAheadLimit)
{
    if (readAheadLimit < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    mReadAheadLimit = readAheadLimit;
    mMarkedChar = mNextChar;
    mMarkedSkipLF = mSkipLF;
    return NOERROR;
}

ECode BufferedReader::Reset()
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    if (mMarkedChar < 0) {
        Logger::E("BufferedReader",
                  (mMarkedChar == INVALIDATED) ? "Mark invalid" : "Stream not marked");
        return E_IO_EXCEPTION;
    }
    mNextChar = mMarkedChar;
    mSkipLF = mMarkedSkipLF;
    return NOERROR;
}

ECode BufferedReader::Close()
{
    AutoLock lock(mLock);
    if (nullptr == mIn) {
        return NOERROR;
    }
    ECode ec = mIn->Close();
    mIn = nullptr;
    mCb = Array<Char>();
    return ec;
}

}  // namespace io
}  // namespace como
