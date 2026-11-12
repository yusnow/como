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
#include "como/core/Math.h"
#include "como/io/ByteBuffer.h"
#include "como/io/CharBuffer.h"
#include "como/io/charset/Charset.h"
#include "como/io/charset/CoderResult.h"
#include "como/io/charset/CodingErrorAction.h"
#include "como/io/charset/StreamDecoder.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::IID_IAutoCloseable;
using como::core::Math;

namespace como {
namespace io {
namespace charset {

COMO_INTERFACE_IMPL_1(StreamDecoder, Reader, IStreamDecoder);

ECode StreamDecoder::ForInputStreamReader(
    /* [in] */ IInputStream* in,
    /* [in] */ ISynchronize* lock,
    /* [in] */ const String& charsetName,
    /* [out] */ IStreamDecoder** decoder)
{
    VALIDATE_NOT_NULL(decoder);
    *decoder = nullptr;

    String csn = charsetName;
    if (csn.IsNull()) {
        AutoPtr<ICharset> cs = Charset::GetDefaultCharset();
        if (nullptr != cs) {
            cs->GetName(csn);
        }
    }

    Boolean supported = false;
    ECode ec = Charset::IsSupported(csn, supported);
    if (FAILED(ec) || !supported) {
        Logger::E("StreamDecoder", "Unsupported encoding: %s",
                  csn.IsNull() ? "<null>" : csn.string());
        return E_UNSUPPORTED_ENCODING_EXCEPTION;
    }

    AutoPtr<ICharset> cs;
    FAIL_RETURN(Charset::ForName(csn, cs));
    return ForInputStreamReader(in, lock, cs, decoder);
}

ECode StreamDecoder::ForInputStreamReader(
    /* [in] */ IInputStream* in,
    /* [in] */ ISynchronize* lock,
    /* [in] */ ICharset* cs,
    /* [out] */ IStreamDecoder** decoder)
{
    VALIDATE_NOT_NULL(decoder);
    *decoder = nullptr;

    if (nullptr == cs) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<ICharsetDecoder> dec;
    FAIL_RETURN(cs->NewDecoder(dec));
    if (nullptr == dec) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    // InputStreamReader silently replaces unmappable input, exactly like the
    // Java implementation does.
    FAIL_RETURN(dec->OnMalformedInput(CodingErrorAction::GetREPLACE()));
    FAIL_RETURN(dec->OnUnmappableCharacter(CodingErrorAction::GetREPLACE()));

    return ForInputStreamReader(in, lock, dec, decoder);
}

ECode StreamDecoder::ForInputStreamReader(
    /* [in] */ IInputStream* in,
    /* [in] */ ISynchronize* lock,
    /* [in] */ ICharsetDecoder* dec,
    /* [out] */ IStreamDecoder** decoder)
{
    VALIDATE_NOT_NULL(decoder);
    *decoder = nullptr;

    if (nullptr == in) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<StreamDecoder> sd = new StreamDecoder();
    if (nullptr == sd) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(sd->Constructor(in, lock, dec));

    *decoder = (IStreamDecoder*)sd.Get();
    REFCOUNT_ADD(*decoder);
    return NOERROR;
}

ECode StreamDecoder::Constructor(
    /* [in] */ IInputStream* in,
    /* [in] */ ISynchronize* lock,
    /* [in] */ ICharsetDecoder* dec)
{
    if (nullptr == in || nullptr == dec) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Reader::Constructor(lock);
    mIn = in;
    mDecoder = dec;
    dec->GetCharset(mCs);

    Integer size = 0;
    ECode ec = mIn->Available(size);
    if (FAILED(ec) || size <= 0) {
        size = DEFAULT_BYTE_BUFFER_SIZE;
    }
    size = Math::Max(size, MIN_BYTE_BUFFER_SIZE);

    mBytes = Array<Byte>(size);
    if (mBytes.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mBytesCount = 0;
    mIsOpen = true;
    return NOERROR;
}

String StreamDecoder::EncodingName()
{
    AutoPtr<ICharset> cs = mCs;
    if (nullptr == cs && nullptr != mDecoder) {
        mDecoder->GetCharset(cs);
    }
    if (nullptr == cs) {
        return String();
    }

    String name;
    if (FAILED(cs->GetName(name))) {
        return String();
    }
    return name;
}

ECode StreamDecoder::GetEncoding(
    /* [out] */ String& str)
{
    AutoLock lock(mLock);
    if (!mIsOpen) {
        str = String();
        return NOERROR;
    }
    str = EncodingName();
    return NOERROR;
}

ECode StreamDecoder::EnsureOpen()
{
    if (!mIsOpen) {
        Logger::E("StreamDecoder", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

void StreamDecoder::ConsumeBytes(
    /* [in] */ Integer count)
{
    if (count <= 0) {
        return;
    }
    if (count >= mBytesCount) {
        mBytesCount = 0;
        return;
    }
    mBytes.Copy(0, mBytes, count, mBytesCount - count);
    mBytesCount -= count;
}

ECode StreamDecoder::ReadBytes(
    /* [out] */ Integer& number)
{
    Integer rem = (Integer)mBytes.GetLength() - mBytesCount;
    if (rem <= 0) {
        number = mBytesCount;
        return NOERROR;
    }

    Integer n = 0;
    FAIL_RETURN(mIn->Read(mBytes, mBytesCount, rem, n));
    if (n < 0) {
        number = -1;
        return NOERROR;
    }
    if (n == 0) {
        Logger::E("StreamDecoder", "InputStream returned no bytes");
        return E_IO_EXCEPTION;
    }

    mBytesCount += n;
    number = mBytesCount;
    return NOERROR;
}

ECode StreamDecoder::InReady(
    /* [out] */ Boolean& ready)
{
    Integer available = 0;
    FAIL_RETURN(mIn->Available(available));
    ready = (available > 0);
    return NOERROR;
}

ECode StreamDecoder::ImplReady(
    /* [out] */ Boolean& ready)
{
    ready = (mBytesCount > 0);
    if (ready) {
        return NOERROR;
    }
    return InReady(ready);
}

ECode StreamDecoder::ImplClose()
{
    mIsOpen = false;
    mBytes = Array<Byte>();
    mBytesCount = 0;
    if (nullptr != mIn) {
        ECode ec = mIn->Close();
        mIn = nullptr;
        return ec;
    }
    return NOERROR;
}

ECode StreamDecoder::ImplRead(
    /* [out] */ Array<Char>& cbuf,
    /* [in] */ Integer off,
    /* [in] */ Integer end,
    /* [out] */ Integer& number)
{
    AutoPtr<ICharBuffer> cb;
    FAIL_RETURN(CharBuffer::Wrap(cbuf, off, end - off, &cb));
    IBuffer* cbb = IBuffer::Probe(cb);
    if (nullptr == cbb) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // Java tracks the produced characters as cb.position() because it slices
    // the buffer so that position 0 means "nothing produced yet". We keep the
    // original bounds instead, so "off" plays the role of 0.
    if (mNeedsFlush) {
        AutoPtr<ICoderResult> cr;
        FAIL_RETURN(mDecoder->Flush(cb, cr));
        if (nullptr == cr) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }

        Boolean flag = false;
        cr->IsOverflow(flag);
        if (flag) {
            Integer pos = 0;
            cbb->GetPosition(pos);
            number = pos - off;
            return NOERROR;
        }

        cr->IsUnderflow(flag);
        if (flag) {
            Integer pos = 0;
            cbb->GetPosition(pos);
            number = pos - off;
            if (number == 0) {
                number = -1;
            }
            return NOERROR;
        }
        return cr->ThrowException();
    }

    Boolean eof = false;
    for (;;) {
        AutoPtr<IByteBuffer> bb;
        FAIL_RETURN(ByteBuffer::Wrap(mBytes, 0, mBytesCount, &bb));
        IBuffer* bbb = IBuffer::Probe(bb);
        if (nullptr == bbb) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }

        AutoPtr<ICoderResult> cr;
        FAIL_RETURN(mDecoder->Decode(bb, cb, eof, cr));
        if (nullptr == cr) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }

        // Whatever the decoder consumed must not be fed to it again.
        Integer consumed = 0;
        bbb->GetPosition(consumed);
        ConsumeBytes(consumed);

        Boolean flag = false;
        cr->IsUnderflow(flag);
        if (flag) {
            if (eof) {
                break;
            }
            Boolean hasRemaining = false;
            cbb->HasRemaining(hasRemaining);
            if (!hasRemaining) {
                break;
            }
            Integer pos = 0;
            cbb->GetPosition(pos);
            if (pos > off) {
                Boolean ready = false;
                FAIL_RETURN(InReady(ready));
                if (!ready) {
                    break;
                }
            }
            Integer n = 0;
            FAIL_RETURN(ReadBytes(n));
            if (n < 0) {
                eof = true;
            }
            continue;
        }

        cr->IsOverflow(flag);
        if (flag) {
            Integer pos = 0;
            cbb->GetPosition(pos);
            if (pos <= off) {
                Logger::E("StreamDecoder", "Decoder overflowed without producing a character");
                return E_IO_EXCEPTION;
            }
            break;
        }

        return cr->ThrowException();
    }

    if (eof) {
        AutoPtr<ICoderResult> cr;
        FAIL_RETURN(mDecoder->Flush(cb, cr));
        if (nullptr == cr) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }

        Boolean flag = false;
        cr->IsOverflow(flag);
        if (flag) {
            // The caller's buffer is full; the remaining characters have to
            // be flushed during the next read.
            mNeedsFlush = true;
            Integer pos = 0;
            cbb->GetPosition(pos);
            number = pos - off;
            return NOERROR;
        }

        FAIL_RETURN(mDecoder->Reset());
        cr->IsUnderflow(flag);
        if (!flag) {
            return cr->ThrowException();
        }
    }

    Integer pos = 0;
    cbb->GetPosition(pos);
    if (pos == off) {
        if (eof) {
            number = -1;
            return NOERROR;
        }
    }
    number = pos - off;
    return NOERROR;
}

ECode StreamDecoder::Read0(
    /* [out] */ Integer& c)
{
    FAIL_RETURN(EnsureOpen());

    if (mHaveLeftoverChar) {
        mHaveLeftoverChar = false;
        c = mLeftoverChar;
        return NOERROR;
    }

    Array<Char> cb(2);
    if (cb.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    Integer n = 0;
    FAIL_RETURN(ImplRead(cb, 0, 2, n));
    switch (n) {
        case -1:
            c = -1;
            return NOERROR;
        case 2:
            mLeftoverChar = cb[1];
            mHaveLeftoverChar = true;
            // fall through
        case 1:
            c = cb[0];
            return NOERROR;
        default:
            Logger::E("StreamDecoder", "Unexpected read result: %d", n);
            c = -1;
            return NOERROR;
    }
}

ECode StreamDecoder::Read(
    /* [out] */ Integer& c)
{
    AutoLock lock(mLock);
    return Read0(c);
}

ECode StreamDecoder::Read(
    /* [out] */ Array<Char>& cbuf,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ Integer& number)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    Integer off = offset;
    Integer len = length;
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (cbuf.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer total = (Integer)cbuf.GetLength();
    /* Asked by what is left rather than by a sum: `off + len` overflows for the
       widest of each, and whether such a sum went negative is not a question
       that survives -O2. */
    if ((off < 0) || (off > total) || (len < 0) || (len > total - off)) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    } else if (len == 0) {
        number = 0;
        return NOERROR;
    }

    Integer n = 0;
    if (mHaveLeftoverChar) {
        // Copy the leftover char into the buffer.
        cbuf[off] = mLeftoverChar;
        off++;
        len--;
        mHaveLeftoverChar = false;
        n = 1;
        if (len == 0) {
            number = n;
            return NOERROR;
        }
        Boolean ready = false;
        FAIL_RETURN(ImplReady(ready));
        if (!ready) {
            // This is all we can produce without blocking.
            number = n;
            return NOERROR;
        }
    }

    if (len == 1) {
        // Treat single-character array reads just like Read(Integer).
        Integer c = 0;
        FAIL_RETURN(Read0(c));
        if (c == -1) {
            number = (n == 0) ? -1 : n;
            return NOERROR;
        }
        cbuf[off] = (Char)c;
        number = n + 1;
        return NOERROR;
    }

    Integer produced = 0;
    FAIL_RETURN(ImplRead(cbuf, off, off + len, produced));
    number = n + produced;
    return NOERROR;
}

ECode StreamDecoder::IsReady(
    /* [out] */ Boolean& ready)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    if (mHaveLeftoverChar) {
        ready = true;
        return NOERROR;
    }
    return ImplReady(ready);
}

ECode StreamDecoder::Close()
{
    AutoLock lock(mLock);
    if (!mIsOpen) {
        return NOERROR;
    }
    return ImplClose();
}

}  // namespace charset
}  // namespace io
}  // namespace como
