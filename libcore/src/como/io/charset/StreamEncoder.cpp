//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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
#include "como/core/CoreUtils.h"
#include "como/io/ByteBuffer.h"
#include "como/io/CharBuffer.h"
#include "como.io.IBuffer.h"
#include "como.io.ICharBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como/io/charset/Charset.h"
#include "como/io/charset/CoderResult.h"
#include "como/io/charset/CodingErrorAction.h"
#include "como/io/charset/StreamEncoder.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::CoreUtils;

namespace como {
namespace io {
namespace charset {

COMO_INTERFACE_IMPL_1(StreamEncoder, Writer, IStreamEncoder);

ECode StreamEncoder::ForOutputStreamWriter(
    /* [in] */ IOutputStream* out,
    /* [in] */ ISynchronize* lock,
    /* [in] */ const String& charsetName,
    /* [out] */ IStreamEncoder** encoder)
{
    VALIDATE_NOT_NULL(encoder);
    *encoder = nullptr;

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
        Logger::E("StreamEncoder", "Unsupported encoding: %s",
                  csn.IsNull() ? "<null>" : csn.string());
        return E_UNSUPPORTED_ENCODING_EXCEPTION;
    }

    AutoPtr<ICharset> cs;
    FAIL_RETURN(Charset::ForName(csn, cs));
    return ForOutputStreamWriter(out, lock, cs, encoder);
}

ECode StreamEncoder::ForOutputStreamWriter(
    /* [in] */ IOutputStream* out,
    /* [in] */ ISynchronize* lock,
    /* [in] */ ICharset* cs,
    /* [out] */ IStreamEncoder** encoder)
{
    VALIDATE_NOT_NULL(encoder);
    *encoder = nullptr;

    if (nullptr == cs) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<ICharsetEncoder> enc;
    FAIL_RETURN(cs->NewEncoder(enc));
    if (nullptr == enc) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    // OutputStreamWriter silently replaces what the charset cannot represent,
    // exactly like the Java implementation does.
    FAIL_RETURN(enc->OnMalformedInput(CodingErrorAction::GetREPLACE()));
    FAIL_RETURN(enc->OnUnmappableCharacter(CodingErrorAction::GetREPLACE()));

    return ForOutputStreamWriter(out, lock, enc, encoder);
}

ECode StreamEncoder::ForOutputStreamWriter(
    /* [in] */ IOutputStream* out,
    /* [in] */ ISynchronize* lock,
    /* [in] */ ICharsetEncoder* enc,
    /* [out] */ IStreamEncoder** encoder)
{
    VALIDATE_NOT_NULL(encoder);
    *encoder = nullptr;

    if (nullptr == out) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<StreamEncoder> se = new StreamEncoder();
    if (nullptr == se) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(se->Constructor(out, lock, enc));

    *encoder = (IStreamEncoder*)se.Get();
    REFCOUNT_ADD(*encoder);
    return NOERROR;
}

ECode StreamEncoder::Constructor(
    /* [in] */ IOutputStream* out,
    /* [in] */ ISynchronize* lock,
    /* [in] */ ICharsetEncoder* enc)
{
    if (nullptr == out || nullptr == enc) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Writer::Constructor(lock);
    mOut = out;
    mEncoder = enc;
    enc->GetCharset(mCs);

    mBytes = Array<Byte>(DEFAULT_BYTE_BUFFER_SIZE);
    if (mBytes.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(ByteBuffer::Wrap(mBytes, 0, mBytes.GetLength(), &mBb));
    mIsOpen = true;
    return NOERROR;
}

String StreamEncoder::EncodingName()
{
    AutoPtr<ICharset> cs = mCs;
    if (nullptr == cs && nullptr != mEncoder) {
        mEncoder->GetCharset(cs);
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

ECode StreamEncoder::GetEncoding(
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

ECode StreamEncoder::EnsureOpen()
{
    if (!mIsOpen) {
        Logger::E("StreamEncoder", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode StreamEncoder::WriteBytes()
{
    IBuffer* bb = IBuffer::Probe(mBb);
    if (nullptr == bb) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer pos = 0;
    FAIL_RETURN(bb->GetPosition(pos));
    if (pos > 0) {
        FAIL_RETURN(mOut->Write(mBytes, 0, pos));
        // Everything has been handed over, the staging area starts empty
        // again; the limit keeps counting the whole buffer, as ByteBuffer
        // #clear() does.
        FAIL_RETURN(bb->SetPosition(0));
    }
    return NOERROR;
}

ECode StreamEncoder::FlushLeftoverChar(
    /* [in] */ ICharBuffer* cb,
    /* [in] */ Boolean endOfInput)
{
    if (!mHaveLeftoverChar && !endOfInput) {
        return NOERROR;
    }

    if (nullptr == mLcb) {
        FAIL_RETURN(CharBuffer::Allocate(2, &mLcb));
    } else {
        IBuffer* lcb = IBuffer::Probe(mLcb);
        if (nullptr == lcb) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        FAIL_RETURN(lcb->Clear());
    }

    if (mHaveLeftoverChar) {
        FAIL_RETURN(mLcb->Put(mLeftoverChar));
    }
    if (nullptr != cb) {
        IBuffer* cbb = IBuffer::Probe(cb);
        if (nullptr == cbb) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        Boolean hasRemaining = false;
        FAIL_RETURN(cbb->HasRemaining(hasRemaining));
        if (hasRemaining) {
            Char c = 0;
            FAIL_RETURN(cb->Get(c));
            FAIL_RETURN(mLcb->Put(c));
        }
    }

    IBuffer* lcb = IBuffer::Probe(mLcb);
    if (nullptr == lcb) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(lcb->Flip());

    for (;;) {
        Boolean hasRemaining = false;
        FAIL_RETURN(lcb->HasRemaining(hasRemaining));
        if (!hasRemaining && !endOfInput) {
            break;
        }

        AutoPtr<ICoderResult> cr;
        FAIL_RETURN(mEncoder->Encode(mLcb, mBb, endOfInput, cr));
        if (nullptr == cr) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }

        Boolean flag = false;
        cr->IsUnderflow(flag);
        if (flag) {
            FAIL_RETURN(lcb->HasRemaining(hasRemaining));
            if (hasRemaining) {
                // Only reachable for a charset that cannot consume the pending
                // character on its own; leaving it in place is what Java does.
                Logger::E("StreamEncoder", "Unexpected underflow with a pending char");
                break;
            }
            // Everything, the carried over character included, has been
            // consumed.
            mHaveLeftoverChar = false;
            return NOERROR;
        }

        cr->IsOverflow(flag);
        if (flag) {
            FAIL_RETURN(WriteBytes());
            continue;
        }
        return cr->ThrowException();
    }

    mHaveLeftoverChar = false;
    return NOERROR;
}

ECode StreamEncoder::ImplWrite(
    /* [in] */ ICharBuffer* cb)
{
    if (mHaveLeftoverChar) {
        FAIL_RETURN(FlushLeftoverChar(cb, false));
    }

    IBuffer* cbb = IBuffer::Probe(cb);
    if (nullptr == cbb) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    for (;;) {
        Boolean hasRemaining = false;
        FAIL_RETURN(cbb->HasRemaining(hasRemaining));
        if (!hasRemaining) {
            break;
        }

        AutoPtr<ICoderResult> cr;
        FAIL_RETURN(mEncoder->Encode(cb, mBb, false, cr));
        if (nullptr == cr) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }

        Boolean flag = false;
        cr->IsUnderflow(flag);
        if (flag) {
            // At most one character can be left over, and only as the start of
            // a surrogate pair: keep it for the next write.
            Integer remaining = 0;
            FAIL_RETURN(cbb->Remaining(remaining));
            if (remaining == 1) {
                Char c = 0;
                FAIL_RETURN(cb->Get(c));
                mHaveLeftoverChar = true;
                mLeftoverChar = c;
            }
            break;
        }

        cr->IsOverflow(flag);
        if (flag) {
            FAIL_RETURN(WriteBytes());
            continue;
        }
        return cr->ThrowException();
    }
    return NOERROR;
}

ECode StreamEncoder::ImplFlushBuffer()
{
    FAIL_RETURN(EnsureOpen());

    // Only the bytes the encoder has already produced are handed over: the
    // encoder itself is *not* flushed here, otherwise it would leave its
    // ST_CODING state and refuse the next Encode(). Flushing it is the job of
    // ImplClose(), exactly as in the Java implementation.
    IBuffer* bb = IBuffer::Probe(mBb);
    if (nullptr == bb) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer pos = 0;
    FAIL_RETURN(bb->GetPosition(pos));
    if (pos > 0) {
        return WriteBytes();
    }
    return NOERROR;
}

ECode StreamEncoder::FlushBuffer()
{
    AutoLock lock(mLock);

    ECode ec = ImplFlushBuffer();
    if (FAILED(ec)) {
        mEncoder->Reset();
        return ec;
    }
    return NOERROR;
}

ECode StreamEncoder::Write(
    /* [in] */ Integer c)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    Array<Char> cbuf(1);
    if (cbuf.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    cbuf[0] = (Char)c;

    AutoPtr<ICharBuffer> cb;
    FAIL_RETURN(CharBuffer::Wrap(cbuf, 0, 1, &cb));
    return ImplWrite(cb);
}

ECode StreamEncoder::Write(
    /* [in] */ const Array<Char>& cbuf,
    /* [in] */ Integer offset,
    /* [in] */ Integer length)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (cbuf.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer total = cbuf.GetLength();
    /* Asked by what is left rather than by a sum: `offset + length` overflows for the
       widest of each, and whether such a sum went negative is not a question
       that survives -O2. */
    if ((offset < 0) || (offset > total) || (length < 0) ||
        (length > total - offset)) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (length == 0) {
        return NOERROR;
    }

    AutoPtr<ICharBuffer> cb;
    FAIL_RETURN(CharBuffer::Wrap(cbuf, offset, length, &cb));
    return ImplWrite(cb);
}

ECode StreamEncoder::Write(
    /* [in] */ const String& str,
    /* [in] */ Integer offset,
    /* [in] */ Integer length)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    Integer total = str.GetLength();
    /* Asked by what is left rather than by a sum: `offset + length` overflows for the
       widest of each, and whether such a sum went negative is not a question
       that survives -O2. */
    if ((offset < 0) || (offset > total) || (length < 0) ||
        (length > total - offset)) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (length == 0) {
        return NOERROR;
    }

    AutoPtr<ICharSequence> cs = CoreUtils::Box(str);
    if (nullptr == cs) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    AutoPtr<ICharBuffer> cb;
    FAIL_RETURN(CharBuffer::Wrap(cs, offset, offset + length, &cb));
    return ImplWrite(cb);
}

ECode StreamEncoder::Flush()
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    FAIL_RETURN(ImplFlushBuffer());
    return mOut->Flush();
}

ECode StreamEncoder::ImplClose()
{
    ECode ec = EnsureOpen();
    if (FAILED(ec)) {
        return ec;
    }

    // Ending the input pushes the encoder into its ST_END state, which is the
    // only state Flush() accepts; the character carried over from the last
    // write, if any, is consumed on the way.
    ec = FlushLeftoverChar(nullptr, true);
    if (FAILED(ec)) {
        // The encoder is left in a usable state, the bytes that could not be
        // written are lost, exactly as in the Java implementation.
        mEncoder->Reset();
        return ec;
    }

    for (;;) {
        AutoPtr<ICoderResult> cr;
        ec = mEncoder->Flush(mBb, cr);
        if (FAILED(ec)) {
            mEncoder->Reset();
            return ec;
        }
        if (nullptr == cr) {
            mEncoder->Reset();
            return como::core::E_NULL_POINTER_EXCEPTION;
        }

        Boolean flag = false;
        cr->IsUnderflow(flag);
        if (flag) {
            break;
        }
        cr->IsOverflow(flag);
        if (flag) {
            ec = WriteBytes();
            if (FAILED(ec)) {
                mEncoder->Reset();
                return ec;
            }
            continue;
        }
        ec = cr->ThrowException();
        mEncoder->Reset();
        return ec;
    }

    ec = ImplFlushBuffer();
    if (FAILED(ec)) {
        mEncoder->Reset();
        return ec;
    }

    mIsOpen = false;
    mBytes = Array<Byte>();
    mBb = nullptr;
    if (nullptr != mOut) {
        ECode e = mOut->Close();
        mOut = nullptr;
        return e;
    }
    return NOERROR;
}

ECode StreamEncoder::Close()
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
