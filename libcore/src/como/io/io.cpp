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

#include "como/io/CBufferedInputStream.h"
#include "como/io/CBufferedReader.h"
#include "como/io/CBufferedOutputStream.h"
#include "como/io/CBufferedWriter.h"
#include "como/io/CByteBufferFactory.h"
#include "como/io/CCharBufferFactory.h"
#include "como/io/CByteArrayInputStream.h"
#include "como/io/CCharArrayWriter.h"
#include "como/io/CLineNumberReader.h"
#include "como/io/CLineNumberInputStream.h"
#include "como/io/CPipedInputStream.h"
#include "como/io/CPipedOutputStream.h"
#include "como/io/CPipedReader.h"
#include "como/io/CPipedWriter.h"
#include "como/io/CPushbackReader.h"
#include "como/io/CRandomAccessFile.h"
#include "como/io/CFileReader.h"
#include "como/io/CFileWriter.h"
#include "como/io/CSequenceInputStream.h"
#include "como/io/CDataInputStream.h"
#include "como/io/CDataOutputStream.h"
#include "como/io/CByteArrayOutputStream.h"
#include "como/io/CCharArrayReader.h"
#include "como/io/CDirectByteBuffer.h"
#include "como/io/CFile.h"
#include "como/io/CFileDescriptor.h"
#include "como/io/CFileInputStream.h"
#include "como/io/CFileOutputStream.h"
#include "como/io/CInputStreamReader.h"
#include "como/io/COutputStreamWriter.h"
#include "como/io/CPrintStream.h"
#include "como/io/CPrintWriter.h"
#include "como/io/CPushbackInputStream.h"
#include "como/io/CStringReader.h"
#include "como/io/CStringWriter.h"
#include <comoapi.h>
#include <new>

namespace como {
namespace io {

COMO_OBJECT_IMPL(CBufferedInputStream);
COMO_OBJECT_IMPL(CBufferedReader);
COMO_OBJECT_IMPL(CBufferedOutputStream);
COMO_OBJECT_IMPL(CBufferedWriter);
COMO_OBJECT_IMPL(CByteArrayInputStream);
COMO_OBJECT_IMPL(CCharArrayWriter);
COMO_OBJECT_IMPL(CLineNumberReader);
COMO_OBJECT_IMPL(CLineNumberInputStream);
COMO_OBJECT_IMPL(CPipedInputStream);
COMO_OBJECT_IMPL(CPipedOutputStream);
COMO_OBJECT_IMPL(CPipedReader);
COMO_OBJECT_IMPL(CPipedWriter);
COMO_OBJECT_IMPL(CPushbackReader);
COMO_OBJECT_IMPL(CRandomAccessFile);
COMO_OBJECT_IMPL(CFileReader);
COMO_OBJECT_IMPL(CFileWriter);
COMO_OBJECT_IMPL(CSequenceInputStream);
COMO_OBJECT_IMPL(CByteArrayOutputStream);
COMO_OBJECT_IMPL(CCharArrayReader);
COMO_OBJECT_IMPL(CDataInputStream);
COMO_OBJECT_IMPL(CDataOutputStream);

COMO_OBJECT_IMPL(CDirectByteBuffer);
ECode CDirectByteBuffer::New(
    /* [in] */ Integer capacity,
    /* [in] */ MemoryRef* memoryRef,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    VALIDATE_NOT_NULL(object);

    AutoPtr<IClassObject> clsObject;
    ECode ec = CoAcquireClassFactory(CID_CDirectByteBuffer, nullptr, clsObject);
    if (FAILED(ec))
        return ec;

    void* addr = calloc(sizeof(CDirectByteBuffer), 1);
    if (nullptr == addr)
        return E_OUT_OF_MEMORY_ERROR;

    CDirectByteBuffer* _obj = new (addr) CDirectByteBuffer();
    ec = _obj->Constructor(capacity, memoryRef);
    if (FAILED(ec)) {
        free(addr);
        return ec;
    }

    AutoPtr<IMetaComponent> comp;
    clsObject->GetMetadata(comp);
    _obj->AttachMetadata(comp, String("como::io::CDirectByteBuffer"));
    *object = _obj->Probe(iid);
    REFCOUNT_ADD(*object);
    return NOERROR;
}

ECode CDirectByteBuffer::New(
    /* [in] */ HANDLE address,
    /* [in] */ Integer cap,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    VALIDATE_NOT_NULL(object);

    AutoPtr<IClassObject> clsObject;
    ECode ec = CoAcquireClassFactory(CID_CDirectByteBuffer, nullptr, clsObject);
    if (FAILED(ec))
        return ec;

    void* addr = calloc(sizeof(CDirectByteBuffer), 1);
    if (nullptr == addr)
        return E_OUT_OF_MEMORY_ERROR;

    CDirectByteBuffer* _obj = new (addr) CDirectByteBuffer();
    ec = _obj->Constructor(address, cap);
    if (FAILED(ec)) {
        free(addr);
        return ec;
    }

    AutoPtr<IMetaComponent> comp;
    clsObject->GetMetadata(comp);
    _obj->AttachMetadata(comp, String("como::io::CDirectByteBuffer"));
    *object = _obj->Probe(iid);
    REFCOUNT_ADD(*object);
    return NOERROR;
}

ECode CDirectByteBuffer::New(
    /* [in] */ MemoryRef* memoryRef,
    /* [in] */ Integer mark,
    /* [in] */ Integer pos,
    /* [in] */ Integer lim,
    /* [in] */ Integer cap,
    /* [in] */ Integer off,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    VALIDATE_NOT_NULL(object);

    AutoPtr<IClassObject> clsObject;
    ECode ec = CoAcquireClassFactory(CID_CDirectByteBuffer, nullptr, clsObject);
    if (FAILED(ec))
        return ec;

    void* addr = calloc(sizeof(CDirectByteBuffer), 1);
    if (nullptr == addr)
        return E_OUT_OF_MEMORY_ERROR;

    CDirectByteBuffer* _obj = new (addr) CDirectByteBuffer();
    ec = _obj->Constructor(memoryRef, mark, pos, lim, cap, off);
    if (FAILED(ec)) {
        free(addr);
        return ec;
    }

    AutoPtr<IMetaComponent> comp;
    clsObject->GetMetadata(comp);
    _obj->AttachMetadata(comp, String("como::io::CDirectByteBuffer"));
    *object = _obj->Probe(iid);
    REFCOUNT_ADD(*object);
    return NOERROR;
}

ECode CDirectByteBuffer::New(
    /* [in] */ MemoryRef* memoryRef,
    /* [in] */ Integer mark,
    /* [in] */ Integer pos,
    /* [in] */ Integer lim,
    /* [in] */ Integer cap,
    /* [in] */ Integer off,
    /* [in] */ Boolean isReadOnly,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    VALIDATE_NOT_NULL(object);

    AutoPtr<IClassObject> clsObject;
    ECode ec = CoAcquireClassFactory(CID_CDirectByteBuffer, nullptr, clsObject);
    if (FAILED(ec))
        return ec;

    void* addr = calloc(sizeof(CDirectByteBuffer), 1);
    if (nullptr == addr)
        return E_OUT_OF_MEMORY_ERROR;

    CDirectByteBuffer* _obj = new (addr) CDirectByteBuffer();
    ec = _obj->Constructor(memoryRef, mark, pos, lim, cap, off, isReadOnly);
    if (FAILED(ec)) {
        free(addr);
        return ec;
    }

    AutoPtr<IMetaComponent> comp;
    clsObject->GetMetadata(comp);
    _obj->AttachMetadata(comp, String("como::io::CDirectByteBuffer"));
    *object = _obj->Probe(iid);
    REFCOUNT_ADD(*object);
    return NOERROR;
}

COMO_OBJECT_IMPL(CFile);
COMO_OBJECT_IMPL(CByteBufferFactory);
COMO_OBJECT_IMPL(CCharBufferFactory);
COMO_OBJECT_IMPL(CFileDescriptor);
COMO_OBJECT_IMPL(CFileInputStream);
COMO_OBJECT_IMPL(CFileOutputStream);
COMO_OBJECT_IMPL(CInputStreamReader);
COMO_OBJECT_IMPL(COutputStreamWriter);
COMO_OBJECT_IMPL(CPrintStream);
COMO_OBJECT_IMPL(CPrintWriter);
COMO_OBJECT_IMPL(CPushbackInputStream);
COMO_OBJECT_IMPL(CStringReader);
COMO_OBJECT_IMPL(CStringWriter);

}  // namespace io
}  // namespace como
