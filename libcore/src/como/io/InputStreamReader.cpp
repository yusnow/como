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
#include "como/io/InputStreamReader.h"
#include "como/io/charset/StreamDecoder.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::ISynchronize;
using como::io::charset::StreamDecoder;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(InputStreamReader, Reader, IInputStreamReader);

InputStreamReader::~InputStreamReader()
{
}

ECode InputStreamReader::Constructor(
    /* [in] */ IInputStream* in)
{
    ISynchronize* lock = ISynchronize::Probe(in);
    if (nullptr == lock) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(Reader::Constructor(lock));
    return StreamDecoder::ForInputStreamReader(in, lock, String(), &mSd);
}

ECode InputStreamReader::Constructor(
    /* [in] */ IInputStream* in,
    /* [in] */ const String& charsetName)
{
    if (charsetName.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    ISynchronize* lock = ISynchronize::Probe(in);
    if (nullptr == lock) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(Reader::Constructor(lock));
    return StreamDecoder::ForInputStreamReader(in, lock, charsetName, &mSd);
}

ECode InputStreamReader::Constructor(
    /* [in] */ IInputStream* in,
    /* [in] */ ICharset* cs)
{
    if (nullptr == cs) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    ISynchronize* lock = ISynchronize::Probe(in);
    if (nullptr == lock) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(Reader::Constructor(lock));
    return StreamDecoder::ForInputStreamReader(in, lock, cs, &mSd);
}

ECode InputStreamReader::Constructor(
    /* [in] */ IInputStream* in,
    /* [in] */ ICharsetDecoder* dec)
{
    if (nullptr == dec) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    ISynchronize* lock = ISynchronize::Probe(in);
    if (nullptr == lock) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(Reader::Constructor(lock));
    return StreamDecoder::ForInputStreamReader(in, lock, dec, &mSd);
}

ECode InputStreamReader::GetEncoding(
    /* [out] */ String& name)
{
    if (nullptr == mSd) {
        name = String();
        return NOERROR;
    }
    return mSd->GetEncoding(name);
}

ECode InputStreamReader::Read(
    /* [out] */ Integer& c)
{
    AutoPtr<IReader> reader = IReader::Probe(mSd);
    if (nullptr == reader) {
        Logger::E("InputStreamReader", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return reader->Read(c);
}

ECode InputStreamReader::Read(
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

    AutoPtr<IReader> reader = IReader::Probe(mSd);
    if (nullptr == reader) {
        Logger::E("InputStreamReader", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return reader->Read(buffer, offset, size, number);
}

ECode InputStreamReader::IsReady(
    /* [out] */ Boolean& ready)
{
    AutoPtr<IReader> reader = IReader::Probe(mSd);
    if (nullptr == reader) {
        Logger::E("InputStreamReader", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return reader->IsReady(ready);
}

ECode InputStreamReader::Close()
{
    AutoLock lock(mLock);
    if (nullptr == mSd) {
        return NOERROR;
    }

    AutoPtr<ICloseable> closeable = ICloseable::Probe(mSd);
    mSd = nullptr;
    if (nullptr == closeable) {
        return NOERROR;
    }
    return closeable->Close();
}

}  // namespace io
}  // namespace como
