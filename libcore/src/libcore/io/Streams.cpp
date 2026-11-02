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

#include "como/core/CStringBuilder.h"
#include "como/io/CByteArrayOutputStream.h"
#include "como/io/CStringWriter.h"
#include "como/util/Arrays.h"
#include "libcore/io/Streams.h"
#include <pthread.h>

using como::core::CStringBuilder;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IID_IStringBuilder;
using como::core::IStringBuilder;
using como::io::CByteArrayOutputStream;
using como::io::CStringWriter;
using como::io::E_EOF_EXCEPTION;
using como::io::IByteArrayOutputStream;
using como::io::ICloseable;
using como::io::IID_IByteArrayOutputStream;
using como::io::IID_IStringWriter;
using como::io::IStringWriter;
using como::io::IWriter;
using como::util::Arrays;

namespace libcore {
namespace io {

//--------------------------------------------------------------------------
// Shared skip buffer
//--------------------------------------------------------------------------

// Streams::SkipByReading reuses a single buffer, but must never hand the same
// buffer to two concurrent (or nested) calls. The buffer is therefore *taken*
// out of the pool for the duration of the call and put back afterwards, which
// is what java.net does with its AtomicReference.
static pthread_mutex_t sSkipBufferLock = PTHREAD_MUTEX_INITIALIZER;
static Array<Byte> sSkipBuffer;

static Array<Byte> AcquireSkipBuffer()
{
    Array<Byte> buffer;
    pthread_mutex_lock(&sSkipBufferLock);
    if (!sSkipBuffer.IsNull()) {
        buffer = sSkipBuffer;
        sSkipBuffer = Array<Byte>::Null();
    }
    pthread_mutex_unlock(&sSkipBufferLock);

    if (buffer.IsNull()) {
        buffer = Array<Byte>(4096);
    }
    return buffer;
}

static void ReleaseSkipBuffer(
    /* [in] */ Array<Byte>& buffer)
{
    pthread_mutex_lock(&sSkipBufferLock);
    if (sSkipBuffer.IsNull()) {
        sSkipBuffer = buffer;
    }
    pthread_mutex_unlock(&sSkipBufferLock);
}

//--------------------------------------------------------------------------
// Public API
//--------------------------------------------------------------------------

ECode Streams::ReadSingleByte(
    /* [in] */ IInputStream* in,
    /* [out] */ Integer* result)
{
    if ((nullptr == result) || (nullptr == in)) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *result = -1;

    Array<Byte> buffer(1);

    if (buffer.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer count = 0;
    FAIL_RETURN(in->Read(buffer, 0, 1, count));

    *result = (count != -1) ? (((Integer)buffer[0]) & 0xff) : -1;
    return NOERROR;
}

ECode Streams::WriteSingleByte(
    /* [in] */ IOutputStream* out,
    /* [in] */ Integer b)
{
    if (nullptr == out) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Array<Byte> buffer(1);

    if (buffer.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    buffer[0] = (Byte)(b & 0xff);
    return out->Write(buffer);
}

ECode Streams::ReadFully(
    /* [in] */ IInputStream* in,
    /* [out] */ Array<Byte>& dst)
{
    // "dst.length" is asked first, as Java asks it: a reading into a body that
    // is not there is refused even when the body would have had no room to
    // fill.
    if (dst.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    return ReadFully(in, dst, 0, (Integer)dst.GetLength());
}

ECode Streams::ReadFully(
    /* [in] */ IInputStream* in,
    /* [out] */ Array<Byte>& dst,
    /* [in] */ Integer offset,
    /* [in] */ Integer byteCount)
{
    if (byteCount == 0) {
        return NOERROR;
    }
    if (nullptr == in) {
        // "in == null"
        return E_NULL_POINTER_EXCEPTION;
    }
    if (dst.IsNull()) {
        // "dst == null"
        return E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(Arrays::CheckOffsetAndCount((Integer)dst.GetLength(), offset, byteCount));

    while (byteCount > 0) {
        Integer bytesRead = 0;
        ECode ec = in->Read(dst, offset, byteCount, bytesRead);
        if (FAILED(ec)) {
            return ec;
        }
        if (bytesRead < 0) {
            return E_EOF_EXCEPTION;
        }
        offset += bytesRead;
        byteCount -= bytesRead;
    }
    return NOERROR;
}

ECode Streams::ReadFully(
    /* [in] */ IInputStream* in,
    /* [out, callee] */ Array<Byte>** result)
{
    if ((nullptr == result) || (nullptr == in)) {
        return E_NULL_POINTER_EXCEPTION;
    }

    ECode ec = ReadFullyNoClose(in, result);
    // java.net closes the stream whether or not the read succeeded, and an
    // exception thrown by close() supersedes the one thrown by the read.
    ECode ecClose = in->Close();
    return FAILED(ecClose) ? ecClose : ec;
}

ECode Streams::ReadFullyNoClose(
    /* [in] */ IInputStream* in,
    /* [out, callee] */ Array<Byte>** result)
{
    if ((nullptr == result) || (nullptr == in)) {
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IByteArrayOutputStream> bytes;
    FAIL_RETURN(CByteArrayOutputStream::New(IID_IByteArrayOutputStream, (IInterface**)&bytes));
    IOutputStream* out = IOutputStream::Probe(bytes);

    Array<Byte> buffer(1024);
    Integer count = 0;
    while (true) {
        ECode ec = in->Read(buffer, count);
        if (FAILED(ec)) {
            return ec;
        }
        if (count == -1) {
            break;
        }
        ec = out->Write(buffer, 0, count);
        if (FAILED(ec)) {
            return ec;
        }
    }
    return bytes->ToByteArray(result);
}

ECode Streams::ReadFully(
    /* [in] */ IReader* reader,
    /* [out] */ String* result)
{
    if ((nullptr == result) || (nullptr == reader)) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *result = String();

    ECode ec = NOERROR;
    {
        AutoPtr<IStringWriter> writer;
        ec = CStringWriter::New(IID_IStringWriter, (IInterface**)&writer);
        if (SUCCEEDED(ec)) {
            IWriter* w = IWriter::Probe(writer);
            Array<Char> buffer(1024);
            Integer count = 0;
            while (true) {
                ec = reader->Read(buffer, count);
                if (FAILED(ec)) {
                    break;
                }
                if (count == -1) {
                    break;
                }
                ec = w->Write(buffer, 0, count);
                if (FAILED(ec)) {
                    break;
                }
            }
            if (SUCCEEDED(ec)) {
                ec = writer->ToString(*result);
            }
        }
    }

    // java.net closes the reader whether or not the read succeeded, and an
    // exception thrown by close() supersedes the one thrown by the read.
    // NOTE: como::io::IReader does not expose Close(), so it is reached
    //       through ICloseable the way java.io.Reader does.
    ICloseable* closeable = ICloseable::Probe(reader);
    ECode ecClose = (nullptr != closeable) ? closeable->Close() : NOERROR;
    return FAILED(ecClose) ? ecClose : ec;
}

ECode Streams::SkipAll(
    /* [in] */ IInputStream* in)
{
    if (nullptr == in) {
        return E_NULL_POINTER_EXCEPTION;
    }

    while (true) {
        Long skipped = 0;
        FAIL_RETURN(in->Skip(0x7FFFFFFFFFFFFFFFLL, skipped));

        Integer c = 0;
        FAIL_RETURN(in->Read(c));
        if (c == -1) {
            break;
        }
    }
    return NOERROR;
}

ECode Streams::SkipByReading(
    /* [in] */ IInputStream* in,
    /* [in] */ Long byteCount,
    /* [out] */ Long* result)
{
    if ((nullptr == result) || (nullptr == in)) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *result = 0;

    Array<Byte> buffer = AcquireSkipBuffer();

    Long skipped = 0;
    while (skipped < byteCount) {
        Long remaining = byteCount - skipped;
        Integer toRead =
            (remaining < buffer.GetLength()) ? (Integer)remaining : (Integer)buffer.GetLength();
        Integer read = 0;
        ECode ec = in->Read(buffer, 0, toRead, read);
        if (FAILED(ec)) {
            ReleaseSkipBuffer(buffer);
            return ec;
        }
        if (read == -1) {
            break;
        }
        skipped += read;
        if (read < toRead) {
            break;
        }
    }

    ReleaseSkipBuffer(buffer);
    *result = skipped;
    return NOERROR;
}

ECode Streams::Copy(
    /* [in] */ IInputStream* in,
    /* [in] */ IOutputStream* out,
    /* [out] */ Integer* result)
{
    if ((nullptr == result) || (nullptr == in) || (nullptr == out)) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *result = 0;

    Integer total = 0;
    Array<Byte> buffer(8192);
    Integer c = 0;
    while (true) {
        ECode ec = in->Read(buffer, c);
        if (FAILED(ec)) {
            return ec;
        }
        if (c == -1) {
            break;
        }
        total += c;
        ec = out->Write(buffer, 0, c);
        if (FAILED(ec)) {
            return ec;
        }
    }
    *result = total;
    return NOERROR;
}

ECode Streams::ReadAsciiLine(
    /* [in] */ IInputStream* in,
    /* [out] */ String* result)
{
    if ((nullptr == result) || (nullptr == in)) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *result = String();

    AutoPtr<IStringBuilder> sb;
    FAIL_RETURN(CStringBuilder::New(80, IID_IStringBuilder, (IInterface**)&sb));

    while (true) {
        Integer c = 0;
        FAIL_RETURN(in->Read(c));
        if (c == -1) {
            return E_EOF_EXCEPTION;
        } else if (c == '\n') {
            break;
        }
        FAIL_RETURN(sb->Append((Char)c));
    }

    Integer length = 0;
    sb->GetLength(length);
    if (length > 0) {
        Char last = 0;
        sb->GetCharAt(length - 1, last);
        if (last == '\r') {
            sb->SetLength(length - 1);
        }
    }
    return sb->ToString(*result);
}

}  // namespace io
}  // namespace libcore
