//=========================================================================
// Copyright (C) 2021 The C++ Component Model(COMO) Open Source Project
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

/*
 * Copyright (C) 2005 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdlib.h>
#include "rpc/comorpc.h"
#include "rpc/ZeroMQ/CZMQParcel.h"
#include "util/comosp.h"
#include "util/comolog.h"
#include "ComoConfig.h"

namespace como {

/**
 * CZMQParcel -- an ABI-aware parameter container for remote / cross-runtime
 * function calls.
 *
 * COMO does NOT use Parcel as a generic serialization format. Instead, Parcel
 * carries the arguments of an interface method call (typed scalars, strings,
 * arrays, interface references, ...) and lays them out following the same
 * alignment rules as the target platform ABI:
 *
 *  - 8-byte values (Long, Double, pointers, ...) are read/written on 8-byte
 *    boundaries, see ReadAligned<T>() / WriteAligned<T>() (ALIGN8);
 *  - generic data blocks are padded to 4-byte boundaries, see Read() /
 *    Write() / WriteInplace() (ALIGN4).
 *
 * This is the key design decision:
 *
 *  - Because naturally aligned access is used, consecutive reads and writes
 *    on the Parcel are cache-friendly: the whole argument list lives in ONE
 *    contiguous memory region (mData), so the CPU sees sequential access with
 *    good spatial locality, higher cache-line utilization, effective hardware
 *    prefetching and cheap memcpy, instead of random pointer chasing across
 *    scattered heap objects.
 *  - The small amount of space wasted by alignment padding is an acceptable
 *    price for a same-machine component call: local bandwidth is not the
 *    bottleneck, while CPU efficiency, cache hit rate and call latency are.
 *
 * In other words, Parcel optimizes the "compute call path" rather than the
 * "data representation". Unlike protobuf / FlatBuffers / Cap'n Proto, which
 * define a fixed data schema for storage or wire transfer, Parcel makes the
 * ABI layout rules explicit so that a remote or cross-runtime invocation can
 * re-assemble the exact argument list cheaply.
 *
 * Parcel only describes HOW the parameters are physically laid out; the
 * semantic meaning (parameter type, ownership, lifecycle) is provided by the
 * component metadata (see the TypeKind tags used by ReadArray/WriteArray).
 * Layout plus metadata together make Parcel a computation-call carrier that
 * works across languages and runtimes.
 */

// $ ./comouuid --cpp -cityhash como::CZMQParcel
// {0x05f9c0ab,0xf3d6,0x9666,0x0a8a,{0x31,0x03,0x7f,0x69,0xcd,0xdd}}
const CoclassID CID_CZMQParcel =
        {{0x05f9c0ab,0xf3d6,0x9666,0x0a8a,{0x31,0x03,0x7f,0x69,0xcd,0xdd}}, &CID_COMORuntime};

COMO_INTERFACE_IMPL_1(CZMQParcel, Object, IParcel);

COMO_OBJECT_IMPL(CZMQParcel);

CZMQParcel::CZMQParcel()
    : mError(NOERROR)
    , mData(mBuffer)    // mBuffer points to the space within the object
    , mDataSize(0)
    , mDataCapacity(MAX_BUFFER_SIZE)
    , mDataPos(0)
    , mProxyId(0)
{}

CZMQParcel::~CZMQParcel()
{
    if (mData != mBuffer) {
        free(mData);
    }
}

CMemPool *CZMQParcel::memPool = new CMemPool(nullptr, ComoConfig::POOL_SIZE_Parcel,
                                             sizeof(CZMQParcel));
void *CZMQParcel::MemPoolAlloc(size_t ulSize)
{
    return memPool->Alloc(ulSize, MUST_USE_MEM_POOL);
}

void CZMQParcel::MemPoolFree(Short id, const void *p)
{
    memPool->Free((void *)p);
}

ECode CZMQParcel::ReadChar(
    /* [out] */ Char& value)
{
    Integer i;
    ECode ec = ReadInteger(i);
    value = (Char)i;
    return ec;
}

ECode CZMQParcel::WriteChar(
    /* [in] */ Char value)
{
    return WriteInteger((Integer)value);
}

ECode CZMQParcel::ReadByte(
    /* [out] */ Byte& value)
{
    Integer i;
    ECode ec = ReadInteger(i);
    value = (Byte)i;
    return ec;
}

ECode CZMQParcel::WriteByte(
    /* [in] */ Byte value)
{
    return WriteInteger((Integer)value);
}

ECode CZMQParcel::ReadShort(
    /* [out] */ Short& value)
{
    Integer i;
    ECode ec = ReadInteger(i);
    value = (Short)i;
    return ec;
}

ECode CZMQParcel::WriteShort(
    /* [in] */ Short value)
{
    return WriteInteger((Integer)value);
}

ECode CZMQParcel::ReadInteger(
    /* [out] */ Integer& value)
{
    return ReadAligned<Integer>(&value);
}

ECode CZMQParcel::WriteInteger(
    /* [in] */ Integer value)
{
    return WriteAligned<Integer>(value);
}

ECode CZMQParcel::ReadLong(
    /* [out] */ Long& value)
{
    return ReadAligned<Long>(&value);
}

ECode CZMQParcel::WriteLong(
    /* [in] */ Long value)
{
    return WriteAligned<Long>(value);
}

ECode CZMQParcel::ReadFloat(
    /* [out] */ Float& value)
{
    return ReadAligned<Float>(&value);
}

ECode CZMQParcel::WriteFloat(
    /* [in] */ Float value)
{
    return WriteAligned<Float>(value);
}

ECode CZMQParcel::ReadDouble(
    /* [out] */ Double& value)
{
    return ReadAligned<Double>(&value);
}

ECode CZMQParcel::WriteDouble(
    /* [in] */ Double value)
{
    return WriteAligned<Double>(value);
}

ECode CZMQParcel::ReadBoolean(
    /* [out] */ Boolean& value)
{
    Integer i;
    ECode ec = ReadInteger(i);
    value = (Boolean)i;
    return ec;
}

ECode CZMQParcel::WriteBoolean(
    /* [in] */ Boolean value)
{
    return WriteInteger((Integer)value);
}

ECode CZMQParcel::ReadString(
    /* [out] */ String& value)
{
    value = nullptr;

    Integer size;
    ECode ec = ReadInteger(size);
    if (FAILED(ec)) {
        return ec;
    }

    if (size < 0) {
        value = nullptr;
        return NOERROR;
    }

    if (0 == size) {
        value = "";
        return NOERROR;
    }

    /**
     * One more than a length as long as an Integer can say is not a length an
     * Integer can say: it is asked for in a Long, so that what is read is the
     * text and the byte that ends it.
     */
    const char* str = (const char*)ReadInplace((Long)size + 1);
    if (nullptr == str) {
        return E_RUNTIME_EXCEPTION;
    }

    /**
     * What ends the text stands behind it, and it is written there by whoever
     * wrote it: it is not looked for behind whatever else the parcel holds,
     * because nothing there ends this text either and there is no saying
     * where looking would stop - the text would come back as long as the
     * bytes behind it are not zero, which is another argument's bytes, or
     * bytes past the end of everything the parcel was given.
     *
     * A length says how much text there is, so the text is taken as that many
     * bytes: not as everything up to a zero byte that may never come.
     */
    if (str[size] != '\0') {
        value = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * The bytes are taken as they are, the NULs among them: a length says
     * how much text there is, so a text that holds one is read back whole.
     */
    value = String::FromBytes(str, size);
    return NOERROR;
}

ECode CZMQParcel::WriteString(
    /* [in] */ const String& value)
{
    if (value.IsNull()) {
        return WriteInteger(-1);
    }

    ECode ec = WriteInteger(value.GetByteLength());
    if ((value.GetByteLength() > 0) && SUCCEEDED(ec)) {
        ec = Write(value.string(), value.GetByteLength() + 1);
    }
    return ec;
}

ECode CZMQParcel::ReadCoclassID(
    /* [out] */ CoclassID& value)
{
    ECode ec = Read((void*)&value, sizeof(CoclassID));
    if (FAILED(ec)) {
        return ec;
    }
    /**
     * In the place of the component are eight bytes out of the
     * parcel, which are not a pointer to anything here: it is read
     * out of the parcel in its turn, and until it is, there is
     * none.
     */
    value.mCid = nullptr;

    Integer tag;
    ec = ReadInteger(tag);
    if (FAILED(ec)) {
        return ec;
    }
    if (tag == TAG_NULL) {
        return NOERROR;
    }

    /**
     * What the component is, is read into it: what is not read into it is
     * nothing, and a component whose uri is whatever the memory it was
     * made of happened to hold is not one that can be let go of.
     */
    ComponentID* cid = (ComponentID*)calloc(1, sizeof(ComponentID));
    if (nullptr == cid) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    value.mCid = cid;
    ec = ReadComponentID(*cid);
    if (FAILED(ec)) {
        ReleaseCoclassID(value);
        return ec;
    }
    return NOERROR;
}

ECode CZMQParcel::WriteCoclassID(
    /* [in] */ const CoclassID& value)
{
    void* place = WriteInplace(sizeof(CoclassID));
    if (nullptr == place) {
        return E_RUNTIME_EXCEPTION;
    }
    /**
     * What WriteInplace() hands out is room in the message, and it is not
     * aligned for a CoclassID, so the value cannot be filled in through a
     * CoclassID* of that room: fill one that is aligned, and copy that in.
     */
    CoclassID cid = value;
    cid.mCid = nullptr;
    memcpy(place, &cid, sizeof(CoclassID));

    if (nullptr == value.mCid) {
        return WriteInteger(TAG_NULL);
    }

    ECode ec = WriteInteger(TAG_NOT_NULL);
    if (SUCCEEDED(ec)) {
        ec = WriteComponentID(*value.mCid);
    }
    return ec;
}

ECode CZMQParcel::ReadComponentID(
    /* [out] */ ComponentID& value)
{
    ECode ec = Read((void*)&value, sizeof(ComponentID));
    if (FAILED(ec)) {
        return ec;
    }
    /**
     * Only the uuid was read: in the place of the uri are eight
     * bytes out of the parcel, which are not a pointer to anything
     * here. The uri comes out of the parcel as text, and until it
     * does there is none.
     */
    value.mUri = nullptr;

    Integer size;
    ec = ReadInteger(size);
    if (FAILED(ec)) {
        return ec;
    }
    if (0 == size) {
        return NOERROR;
    }

    if (size < 0) {
        return E_RUNTIME_EXCEPTION;
    }

    const Long bytes = (Long)size + 1;

    const char *uri = (const char *)ReadInplace(bytes);
    if (nullptr == uri) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    /**
     * The byte that ends the uri is copied along with it, because the copy is
     * asked how long it is later - from another parcel, another size on, and
     * an uri that was written without one ends nothing: asking how long it is
     * would be answered past the end of memory handed out for it.
     */
    if (uri[size] != '\0') {
        value.mUri = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * A place that was asked for and not given is a failure, not a uri that
     * is not there: answering "done" with nothing in the id is telling the
     * caller it has a component whose name it does not have, and the caller
     * has no way of telling that from one that never had a uri.
     */
    value.mUri = (const char *)malloc(bytes);
    if (nullptr == value.mUri) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    memcpy(const_cast<char*>(value.mUri), uri, bytes);
    return NOERROR;
}

ECode CZMQParcel::WriteComponentID(
    /* [in] */ const ComponentID& value)
{
    void* place = WriteInplace(sizeof(ComponentID));
    if (nullptr == place) {
        return E_RUNTIME_EXCEPTION;
    }
    /**
     * What WriteInplace() hands out is room in the message, and it is not
     * aligned for a ComponentID, so the value cannot be filled in through a
     * ComponentID* of that room: fill one that is aligned, and copy that in.
     */
    ComponentID cid = value;
    cid.mUri = nullptr;
    memcpy(place, &cid, sizeof(ComponentID));

    Integer size = ((nullptr == value.mUri) ? 0 : strlen(value.mUri));
    ECode ec = WriteInteger(size);
    if ((size > 0) && SUCCEEDED(ec)) {
        ec = Write(value.mUri, size + 1);
    }
    return ec;
}

ECode CZMQParcel::ReadInterfaceID(
    /* [out] */ InterfaceID& value)
{
    ECode ec = Read((void*)&value, sizeof(InterfaceID));
    if (FAILED(ec)) {
        return ec;
    }
    /**
     * In the place of the component are eight bytes out of the
     * parcel, which are not a pointer to anything here: it is read
     * out of the parcel in its turn, and until it is, there is
     * none.
     */
    value.mCid = nullptr;

    Integer tag;
    ec = ReadInteger(tag);
    if (FAILED(ec)) {
        return ec;
    }
    if (tag == TAG_NULL) {
        return NOERROR;
    }

    ComponentID *cid = (ComponentID*)calloc(1, sizeof(ComponentID));
    if (nullptr == cid) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    value.mCid = cid;
    ec = ReadComponentID(*cid);
    if (FAILED(ec)) {
        ReleaseInterfaceID(value);
        return ec;
    }
    return NOERROR;
}

ECode CZMQParcel::WriteInterfaceID(
    /* [in] */ const InterfaceID& value)
{
    void* place = WriteInplace(sizeof(InterfaceID));
    if (nullptr == place) {
        return E_RUNTIME_EXCEPTION;
    }
    /**
     * What WriteInplace() hands out is room in the message, and it is not
     * aligned for an InterfaceID, so the value cannot be filled in through an
     * InterfaceID* of that room: fill one that is aligned, and copy that in.
     */
    InterfaceID iid = value;
    iid.mCid = nullptr;
    memcpy(place, &iid, sizeof(InterfaceID));

    if (nullptr == value.mCid) {
        return WriteInteger(TAG_NULL);
    }

    ECode ec = WriteInteger(TAG_NOT_NULL);
    if (SUCCEEDED(ec)) {
        ec = WriteComponentID(*value.mCid);
    }
    return ec;
}

ECode CZMQParcel::ReadECode(
    /* [out] */ ECode& value)
{
    return ReadInteger(value);
}

ECode CZMQParcel::WriteECode(
    /* [in] */ ECode value)
{
    return WriteInteger(value);
}

ECode CZMQParcel::ReadEnumeration(
    /* [out] */ Integer& value)
{
    return ReadInteger(value);
}

ECode CZMQParcel::WriteEnumeration(
    /* [in] */ Integer value)
{
    return WriteInteger(value);
}

ECode CZMQParcel::ReadArray(
    /* [out] */ Triple* array)
{
    Triple* t = array;
    VALIDATE_NOT_NULL(t);

    Integer value;
    ECode ec = ReadInteger(value);
    if (FAILED(ec)) {
        return ec;
    }

    TypeKind kind = (TypeKind)value;
    Long size;
    ec = ReadLong(size);
    /**
     * An empty array still has to let go of what the caller had there: this
     * overwrites ->mData, and an [out] array the caller prepared before the
     * call - with room for the answer, or with room for none because it did
     * not know how big the answer would be - is nobody's to release
     * afterwards. It is freed here or not at all.
     */
    if ((size <= 0) || FAILED(ec)) {
        t->FreeData();
        t->mType = kind;
        return FAILED(ec) ? ec
                          : ((size < 0) ? E_RUNTIME_EXCEPTION
                                        : NOERROR);
    }

    /**
     * How many elements follow is said by whoever wrote them, and whoever that
     * was did not write this parcel: its bytes may be anybody's. One element
     * takes at the least a byte, so a number of them bigger than the bytes
     * that are left is a number no parcel could have held, however it was
     * written - nothing else can have come out of it.
     *
     * And such numbers are how a multiplication comes out wrong: what a count
     * of elements takes, times how many there are, is what is handed over to
     * be allocated, and a length big enough wraps that around what a number
     * can say. One kind of length comes back as a handful of bytes and hands
     * over an array claiming more than it was given room for; another comes
     * back negative and asks for memory there is not.
     */
    if (size > mDataSize - mDataPos) {
        t->FreeData();
        t->mType = kind;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    switch (kind) {
        case TypeKind::Char: {
            t->mSize = size;
            t->mType = TypeKind::Char;
            t->AllocData(sizeof(Char) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Char) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Byte: {
            t->mSize = size;
            t->mType = TypeKind::Byte;
            t->AllocData(sizeof(Byte) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Byte) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Short: {
            t->mSize = size;
            t->mType = TypeKind::Short;
            t->AllocData(sizeof(Short) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Short) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Integer: {
            t->mSize = size;
            t->mType = TypeKind::Integer;
            t->AllocData(sizeof(Integer) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Integer) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Long: {
            t->mSize = size;
            t->mType = TypeKind::Long;
            t->AllocData(sizeof(Long) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Long) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Float: {
            t->mSize = size;
            t->mType = TypeKind::Float;
            t->AllocData(sizeof(Float) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Float) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Double: {
            t->mSize = size;
            t->mType = TypeKind::Double;
            t->AllocData(sizeof(Double) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Double) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Boolean: {
            t->mSize = size;
            t->mType = TypeKind::Boolean;
            t->AllocData(sizeof(Boolean) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Boolean) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::String: {
            Array<String> strArray(size);
            for (Long i = 0; i < size; i++) {
                String str;
                ec = ReadString(str);
                if (FAILED(ec)) {
                    t->FreeData();
                    t->mType = kind;
                    return ec;
                }
                strArray[i] = str;
            }
            *t = strArray;
            break;
        }
        case TypeKind::CoclassID: {
            Array<CoclassID> cidArray(size);
            for (Long i = 0; i < size; i++) {
                CoclassID& cid = cidArray[i];
                ec = ReadCoclassID(cid);
                if (FAILED(ec)) {
                    t->FreeData();
                    t->mType = kind;
                    return ec;
                }
            }
            *t = cidArray;
            break;
        }
        case TypeKind::ComponentID: {
            Array<ComponentID> cidArray(size);
            for (Long i = 0; i < size; i++) {
                ComponentID& cid = cidArray[i];
                ec = ReadComponentID(cid);
                if (FAILED(ec)) {
                    t->FreeData();
                    t->mType = kind;
                    return ec;
                }
            }
            *t = cidArray;
            break;
        }
        case TypeKind::InterfaceID: {
            Array<InterfaceID> iidArray(size);
            for (Long i = 0;  i < size;  i++) {
                InterfaceID& iid = iidArray[i];
                ec = ReadInterfaceID(iid);
                if (FAILED(ec)) {
                    t->FreeData();
                    t->mType = kind;
                    return ec;
                }
            }
            *t = iidArray;
            break;
        }
        case TypeKind::ECode: {
            t->mSize = size;
            t->mType = TypeKind::ECode;
            t->AllocData(sizeof(ECode) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(ECode) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Enum: {
            t->mSize = size;
            t->mType = TypeKind::Enum;
            t->AllocData(sizeof(Integer) * size);
            if (t->mData != nullptr) {
                ec = Read(t->mData, sizeof(Integer) * size);
            }
            else {
                ec = E_OUT_OF_MEMORY_ERROR;
            }
            break;
        }
        case TypeKind::Array: {
            Array<Triple> triArray(size);
            for (Long i = 0;  i < size;  i++) {
                Triple tt;
                ec = ReadArray(&tt);
                if (FAILED(ec)) {
                    t->FreeData();
                    t->mType = kind;
                    return ec;
                }
                triArray[i] = tt;
            }
            *t = triArray;
            break;
        }
        case TypeKind::Interface: {
            Array<IInterface*> intfArray(size);
            for (Long i = 0;  i < size;  i++) {
                AutoPtr<IInterface> obj;
                ec = ReadInterface(obj);
                if (FAILED(ec)) {
                    t->FreeData();
                    t->mType = kind;
                    return ec;
                }
                intfArray.Set(i, obj);
            }
            *t = intfArray;
            break;
        }
        default:
            /**
             * A kind of element this side does not know how to read is bytes
             * it cannot make anything of. Answering NOERROR and leaving the
             * caller's Triple as it was says the array came over when nothing
             * of it did: whoever asked for a call then goes on with whatever
             * the Triple happened to hold. A refusal is a refusal.
             */
            Logger::E("CZMQParcel", "Cannot read array with %d type from parcel",
                      (Integer)kind);
            t->FreeData();
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return ec;
}

ECode CZMQParcel::WriteArray(
    /* [in] */ const Triple& array)
{
    const Triple* t = &array;
    VALIDATE_NOT_NULL(t);

    /**
     * Where the record of this array begins, so that a refusal can put the
     * parcel back: what is written before a refusal is known - the kind and
     * the count - is not an array either.
     */
    Long startPos = mDataPos;
    Long startSize = mDataSize;

    ECode ec = WriteInteger((Integer)t->mType);
    if (FAILED(ec)) {
        return ec;
    }

    ec = WriteLong(t->mSize);
    if ((0 == t->mSize) || FAILED(ec)) {
        return ec;
    }

    switch (t->mType) {
        case TypeKind::Char:
            ec = Write(t->mData, sizeof(Char) * t->mSize);
            break;
        case TypeKind::Byte:
            ec = Write(t->mData, sizeof(Byte) * t->mSize);
            break;
        case TypeKind::Short:
            ec = Write(t->mData, sizeof(Short) * t->mSize);
            break;
        case TypeKind::Integer:
            ec = Write(t->mData, sizeof(Integer) * t->mSize);
            break;
        case TypeKind::Long:
            ec = Write(t->mData, sizeof(Long) * t->mSize);
            break;
        case TypeKind::Float:
            ec = Write(t->mData, sizeof(Float) * t->mSize);
            break;
        case TypeKind::Double:
            ec = Write(t->mData, sizeof(Double) * t->mSize);
            break;
        case TypeKind::Boolean:
            ec = Write(t->mData, sizeof(Boolean) * t->mSize);
            break;
        case TypeKind::String: {
            for (Long i = 0;  i < t->mSize;  i++) {
                const String& str = reinterpret_cast<String*>(t->mData)[i];
                ec = WriteString(str);
                if (FAILED(ec)) {
                    break;
                }
            }
            break;
        }
        case TypeKind::CoclassID: {
            for (Long i = 0;  i < t->mSize;  i++) {
                const CoclassID& cid = reinterpret_cast<CoclassID*>(t->mData)[i];
                ec = WriteCoclassID(cid);
                if (FAILED(ec)) {
                    break;
                }
            }
            break;
        }
        case TypeKind::ComponentID: {
            for (Long i = 0;  i < t->mSize;  i++) {
                const ComponentID& cid = reinterpret_cast<ComponentID*>(t->mData)[i];
                ec = WriteComponentID(cid);
                if (FAILED(ec)) {
                    break;
                }
            }
            break;
        }
        case TypeKind::InterfaceID: {
            for (Long i = 0;  i < t->mSize;  i++) {
                const InterfaceID& iid = reinterpret_cast<InterfaceID*>(t->mData)[i];
                ec = WriteInterfaceID(iid);
                if (FAILED(ec)) {
                    break;
                }
            }
            break;
        }
        case TypeKind::ECode:
            ec = Write(t->mData, sizeof(ECode) * t->mSize);
            break;
        case TypeKind::Enum:
            ec = Write(t->mData, sizeof(Integer) * t->mSize);
            break;
        case TypeKind::Array: {
            for (Long i = 0;  i < t->mSize;  i++) {
                const Triple& tt = reinterpret_cast<Triple*>(t->mData)[i];
                ec = WriteArray(tt);
                if (FAILED(ec)) {
                    break;
                }
            }
            break;
        }
        case TypeKind::Interface: {
            for (Long i = 0;  i < t->mSize;  i++) {
                IInterface* intf = reinterpret_cast<IInterface**>(t->mData)[i];
                ec = WriteInterface(intf);
                if (FAILED(ec)) {
                    break;
                }
            }
            break;
        }
        default:
            /**
             * An array of a kind this side does not know how to write is an
             * array whose elements cannot be written. The kind and the count
             * are already in the parcel by now, and the elements are not:
             * answering NOERROR hands over a parcel that says it holds what it
             * does not, and whoever reads it takes the bytes of the arguments
             * behind it as those elements.
             */
            Logger::E("CZMQParcel", "Cannot write array with %d type into parcel",
                      (Integer)t->mType);
            ec = E_ILLEGAL_ARGUMENT_EXCEPTION;
            break;
    }

    if (FAILED(ec)) {
        /**
         * A refusal is a refusal and not half of a write: the record of this
         * array began at startPos, and what was written of it before the
         * refusal was known - an element, or the kind and the count of an
         * array inside this one - is taken back. The positions are what the
         * next write would land on, and a caller that tries something else
         * after a refusal is then not writing behind half a record.
         */
        mDataPos = startPos;
        mDataSize = startSize;
    }
    return ec;
}

ECode CZMQParcel::ReadInterface(
    /* [out] */ AutoPtr<IInterface>& value)
{
    Integer tag;
    ECode ec = ReadInteger(tag);
    if (FAILED(ec)) {
        return ec;
    }
    if (tag == TAG_NOT_NULL) {
        AutoPtr<IInterfacePack> ipack;
        ECode ec = CoCreateInterfacePack(RPCType::Remote, ipack);
        if (FAILED(ec)) {
            Logger::E("CZMQParcel::ReadInterface",
                                               "CoCreateInterfacePack failed.");
            return ec;
        }

        /**
         * When InterfaceStub::MarshalResults(), it has no server information,
         * so the CZMQParcel here naturally has no server information, so we fill
         * in this information when we go to the client to resolve the interface
         */
        ec = IParcelable::Probe(ipack)->ReadFromParcel(this);
        if (FAILED(ec)) {
            Logger::E("CZMQParcel::ReadInterface", "ReadFromParcel failed.");
            return ec;
        }
        ipack->SetServerName(mServerName);
        ipack->SetProxyInfo(mProxyId);

        ec = CoUnmarshalInterface(ipack, RPCType::Remote, value);
        if (FAILED(ec)) {
            Logger::E("CZMQParcel::ReadInterface",
                            "Unmarshal the interface in ReadInterface failed.");
            return ec;
        }

        Boolean parcelable;
        ipack->IsParcelable(parcelable);
        if (parcelable) {
            /**
             * Whether it crosses a parcel whole is what the bytes say it is,
             * and whether it can is not asked of them: the object that came
             * back is asked here for the IParcelable it has to have to be read
             * out of them, and one that has none gives nothing. Nothing is
             * left half-read behind either - what follows it in the parcel is
             * nobody's to read as its insides - so the reference is refused
             * rather than handed over as one that was read.
             */
            IParcelable* whole = IParcelable::Probe(value);
            if (nullptr == whole) {
                Logger::E("CZMQParcel::ReadInterface",
                          "The interface does not implement IParcelable.");
                return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
            ec = whole->ReadFromParcel(this);
            if (FAILED(ec)) {
                Logger::E("CZMQParcel::ReadInterface",
                          "The object could not be read out of the parcel.");
                value = nullptr;
                return ec;
            }
        }
    }
    else {
        value = nullptr;
    }
    return NOERROR;
}

ECode CZMQParcel::WriteInterface(
    /* [in] */ IInterface* value)
{
    /**
     * Whether there is something here is the first thing the reader is told,
     * and it is asked for like anything else: told otherwise - the tag not
     * written because writing it failed - what follows is read as the object
     * when there is none, or the other way about.
     */
    ECode ec = WriteInteger(value != nullptr ? TAG_NOT_NULL : TAG_NULL);
    if (FAILED(ec)) {
        Logger::E("CZMQParcel::WriteInterface", "Write the tag failed.");
        return ec;
    }

    if (value != nullptr) {
        AutoPtr<IInterfacePack> ipack;
        ec = CoMarshalInterface(value, RPCType::Remote, ipack);
        if (FAILED(ec)) {
            Logger::E("CZMQParcel::WriteInterface",
                             "Marshal the interface in WriteInterface failed.");
            return ec;
        }

        ec = IParcelable::Probe(ipack)->WriteToParcel(this);
        if (FAILED(ec)) {
            Logger::E("CZMQParcel::WriteInterface", "WriteToParcel failed.");
            return ec;
        }

        IParcelable* p = IParcelable::Probe(value);
        if (p != nullptr) {
            /**
             * What the object is carries itself, and the tag above promised
             * it is here: an object whose own part did not make it into the
             * parcel is one the reader will read something else as.
             */
            ec = p->WriteToParcel(this);
            if (FAILED(ec)) {
                Logger::E("CZMQParcel::WriteInterface",
                                            "WriteToParcel of the object failed.");
                return ec;
            }
        }
    }

    return NOERROR;
}

ECode CZMQParcel::GetData(
    /* [out] */ HANDLE& data)
{
    data = reinterpret_cast<HANDLE>(mData);
    return NOERROR;
}

ECode CZMQParcel::SetData(
    /* [in] */ HANDLE data,
    /* [in] */ Long size)
{
    /**
     * Nothing is handed over, and that is not the same as leaving what was
     * here before in place: what a parcel holds is what a caller reads back
     * out of it, so being told to hold nothing has to empty it. Answering
     * without emptying it leaves the bytes of the message before this one
     * in it, still there to be read as this one.
     */
    if (size <= 0) {
        return RestartWrite(0);
    }

    /**
     * Bytes are asked for and none are handed over: there is nothing to copy
     * them from, and copying them from nowhere reads from nowhere at all.
     */
    if (data == 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ECode ec = RestartWrite(size);
    if (SUCCEEDED(ec)) {
        memcpy(mData, reinterpret_cast<Byte*>(data), size);
        mDataSize = size;
    }
    return ec;
}

ECode CZMQParcel::GetDataSize(
    /* [out] */ Long& size)
{
    size = mDataSize;
    return NOERROR;
}

ECode CZMQParcel::GetDataPosition(
    /* [out] */ Long& pos)
{
    pos = mDataPos;
    return NOERROR;
}

ECode CZMQParcel::SetDataPosition(
    /* [in] */ Long pos)
{
    if (pos < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mDataPos = pos;
    return NOERROR;
}

ECode CZMQParcel::GetPayload(
    /* [out] */ HANDLE& payload)
{
    payload = reinterpret_cast<HANDLE>(mData);
    return NOERROR;
}

ECode CZMQParcel::SetPayload(
    /* [in] */ HANDLE payload,
    /* [in] */ Boolean release)
{
    (void)release;

    if (payload == 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if ((mData != nullptr) && (mData != mBuffer)) {
        free(mData);
    }

    mData = reinterpret_cast<Byte*>(payload);
    /**
     * How much this payload holds is not known here, and what the buffer owned
     * before says nothing about the one now taken over. Start out empty:
     * keeping the old size would read past the end of the new payload, and a
     * write grows the buffer as needed.
     */
    mDataSize = 0;
    mDataPos = 0;
    mDataCapacity = 0;

    return NOERROR;
}

ECode CZMQParcel::Read(
    /* [in] */ void* outData,
    /* [in] */ Long len) const
{
    if (len < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * How much there is left to read is asked, not where the end of the read
     * would fall: a place to read from that is past the end of what is held
     * is not a place anything can be read from, and adding the length to it
     * would ask how far past the end of a Long that is.
     */
    if ((mDataPos >= 0) && (mDataPos <= mDataSize) &&
                  ((unsigned long long)(mDataSize - mDataPos) >= ALIGN4(len)) &&
                  (len <= ALIGN4(len))) {
        memcpy(outData, mData + mDataPos, len);
        mDataPos += ALIGN4(len);
        return NOERROR;
    }
    return E_NOT_FOUND_EXCEPTION;
}

const void* CZMQParcel::ReadInplace(
    /* [in] */ Long len) const
{
    if (len < 0) {
        return nullptr;
    }

    if ((mDataPos >= 0) && (mDataPos <= mDataSize) &&
                  ((unsigned long long)(mDataSize - mDataPos) >= ALIGN4(len)) &&
                  (len <= ALIGN4(len))) {
        const void* data = mData + mDataPos;
        mDataPos += ALIGN4(len);
        return data;
    }
    return nullptr;
}

ECode CZMQParcel::Write(
    /* [in] */ const void* data,
    /* [in] */ Long len)
{
    if (len < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mError = NOERROR;

    void* const d = WriteInplace(len);
    if (d != nullptr) {
        memcpy(d, data, len);
        return NOERROR;
    }

    /**
     * Nothing was written, and that is answered as a failure whatever kept it
     * from happening: a write that answers it succeeded without having written
     * is what leaves whoever is given these bytes reading what comes behind
     * them as if it were this. mError holds why, when it was put there.
     */
    return FAILED(mError) ? mError : E_RUNTIME_EXCEPTION;
}

void* CZMQParcel::WriteInplace(
    /* [in] */ Long len)
{
    if (len < 0) {
        return nullptr;
    }

    const Long padded = ALIGN4(len);

    if ((mDataPos + padded) < mDataPos) {
        /**
         * Nothing this wide can be asked for from here: where the writing is
         * plus how much there is of it is no longer a place. Say why there is
         * no room, because the caller is answered with it.
         */
        mError = E_ILLEGAL_ARGUMENT_EXCEPTION;
        return nullptr;
    }

    ECode ec;
    if ((mDataPos + padded) > mDataCapacity) {
        ec = GrowData(padded);
        if (FAILED(ec)) {
            /**
             * The parcel is not allowed to be any bigger - ComoConfig::
             * MAX_SIZE_Parcel is what it is allowed to be asked to grow to -
             * or the asking was refused. Which of them it was is what the
             * caller hears.
             */
            mError = ec;
            return nullptr;
        }
    }

    Byte* const data = mData + mDataPos;

    /**
     * Set the memory used for alignment to 0U, a byte at a time:
     * the room handed out is not aligned for a uint32_t any more than
     * it is for anything else.
     */
    if (padded != len) {
        for (Long i = len; i < padded; i++) {
            data[i] = 0;
        }
    }

    ec = FinishWrite(padded);
    if (FAILED(ec)) {
        return nullptr;
    }

    return data;
}

ECode CZMQParcel::FinishWrite(
    /* [in] */ Long len)
{
    if (len < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mDataPos += len;
    if (mDataPos > mDataSize) {
        mDataSize = mDataPos;
    }
    return NOERROR;
}

ECode CZMQParcel::GrowData(
    /* [in] */ Long len)
{
    if (len < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * Room is asked for from where the parcel is, and where the
     * parcel is may have been put past the end of what it holds:
     * how much it holds says nothing about how far the writing
     * has to reach.
     */
    Long from = (mDataPos > mDataSize) ? mDataPos : mDataSize;
    Long newSize = ((from + len) * 3) / 2;
    return (newSize <= from) ?
                                E_OUT_OF_MEMORY_ERROR : ContinueWrite(newSize);
}

ECode CZMQParcel::RestartWrite(
    /* [in] */ Long desired)
{
    if ((desired < 0) || (desired > ComoConfig::MAX_SIZE_Parcel)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (desired < MAX_BUFFER_SIZE) {
        if (mData != mBuffer) {
            free(mData);
        }

        mData = mBuffer;
        mDataCapacity = MAX_BUFFER_SIZE;
        mDataSize = 0;
        mDataPos = 0;
        return NOERROR;
    }

    Byte* data;
    if (mData != mBuffer) {
        data = (Byte*)realloc(mData, desired);
    }
    else {
        data = (Byte*)malloc(desired);
    }

    if ((nullptr == data) && (desired > mDataCapacity)) {
        mError = E_OUT_OF_MEMORY_ERROR;
        return E_OUT_OF_MEMORY_ERROR;
    }

    if (data != nullptr) {
        mData = data;
        mDataCapacity = desired;
    }

    mDataSize = 0;
    mDataPos = 0;
    return NOERROR;
}

ECode CZMQParcel::ContinueWrite(
    /* [in] */ Long desired)
{
    if ((desired < 0) || (desired > ComoConfig::MAX_SIZE_Parcel)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (mData != mBuffer) {
        if (desired > mDataCapacity) {
            Byte* data = (Byte*)realloc(mData, desired);
            if (data != nullptr) {
                mData = data;
                mDataCapacity = desired;
            }
            else {
                mError = E_OUT_OF_MEMORY_ERROR;
                return E_OUT_OF_MEMORY_ERROR;
            }
        }
        else {
            if (mDataSize > desired) {
                mDataSize = desired;
            }
            if (mDataPos > desired) {
                mDataPos = desired;
            }
        }
    }
    else {
        if (desired > mDataCapacity) {
            Byte* data = (Byte*)malloc(desired);
            if (nullptr == data) {
                mError = E_OUT_OF_MEMORY_ERROR;
                return E_OUT_OF_MEMORY_ERROR;
            }

            memcpy(data, mData, mDataSize);
            mData = data;
            mDataCapacity = desired;
        }
        else {
            if (mDataSize > desired) {
                mDataSize = desired;
            }
            if (mDataPos > desired) {
                mDataPos = desired;
            }
        }
    }

    return NOERROR;
}

template<typename T>
ECode CZMQParcel::ReadAligned(
    /* [out] */ T* value) const
{
    if (sizeof(T) == 8) {
        mDataPos = ALIGN8(mDataPos);
    }

    if ((mDataPos >= 0) && (mDataPos <= mDataSize) &&
                  ((unsigned long long)(mDataSize - mDataPos) >= sizeof(T))) {
        const void* data = mData + mDataPos;
        mDataPos += sizeof(T);
        memcpy(value, data, sizeof(T));
        return NOERROR;
    }
    else {
        *value = 0;
        return E_NOT_FOUND_EXCEPTION;
    }
}

template<typename T>
ECode CZMQParcel::WriteAligned(
    /* [in] */ T value)
{
    Long oldDataPos = mDataPos;
    if (sizeof(T) == 8) {
        mDataPos = ALIGN8(mDataPos);
    }

    if ((mDataPos + sizeof(value)) > mDataCapacity) {
        ECode ec = GrowData(mDataPos - oldDataPos + sizeof(value));
        if (FAILED(ec)) {
            return ec;
        }
    }

    if (mDataPos > oldDataPos) {
        memset(mData + oldDataPos, 0, mDataPos - oldDataPos);
    }
    /**
     * What the parcel hands out is room aligned for four
     * bytes, and a T can ask for eight: the value is put in
     * as bytes, not through a T* of room that is not
     * aligned for one.
     */
    memcpy(mData + mDataPos, &value, sizeof(value));
    return FinishWrite(sizeof(value));
}

ECode CZMQParcel::CreateObject(
    /* [out] */ AutoPtr<IParcel>& parcel)
{
    parcel = new CZMQParcel();
    if (nullptr == parcel) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode CZMQParcel::SetServerInfo(
    /* [in] */ const String& serverName)
{
    mServerName = serverName;
    return NOERROR;
}

ECode CZMQParcel::SetProxyInfo(
    /* [in] */ Long proxyId)
{
    mProxyId = proxyId;
    return NOERROR;
}

} // namespace como
