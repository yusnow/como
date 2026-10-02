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

#include "como/util/typescript/DataView.h"

#include "como/util/typescript/ArrayBuffer.h"
#include "como/util/typescript/COMODataView.h"
#include "como/util/typescript/Float16.h"

#include <string.h>

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace util {
namespace typescript {

COMO_INTERFACE_IMPL_1(DataView, SyncObject, IDataView);

/**
 * Whether this machine is a little endian one.
 *
 * It is asked because the bytes of a number are moved one at a time, into a
 * place of their own, and then read as a number of this machine: what comes
 * out of that is the number the bytes stand for only when the bytes are
 * standing in the order this machine keeps them in.
 */
static Boolean HostIsLittleEndian()
{
    const Integer one = 1;
    Byte first = 0;
    ::memcpy(&first, &one, sizeof(first));
    return 1 == first;
}

/**
 * Puts the bytes of a run in the other order, which is what turns the bytes
 * of a number written one way into the bytes of the same number written the
 * other.
 */
static void ReverseBytes(
    /* [in, out] */ Byte* bytes,
    /* [in] */ Long size)
{
    for (Long i = 0;  i < size / 2;  i++) {
        const Byte other = bytes[i];
        bytes[i] = bytes[size - 1 - i];
        bytes[size - 1 - i] = other;
    }
}

DataView::~DataView()
{
    mBuffer = nullptr;
    mBlock = nullptr;
    mByteOffset = 0;
    mByteLength = 0;
}

ECode DataView::Constructor(
    /* [in] */ IArrayBuffer* buffer)
{
    if (nullptr == buffer) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long length = 0;
    ECode ec = buffer->GetByteLength(length);
    if (FAILED(ec)) {
        return ec;
    }

    return Constructor(buffer, 0, length);
}

ECode DataView::Constructor(
    /* [in] */ IArrayBuffer* buffer,
    /* [in] */ Long byteOffset)
{
    if (nullptr == buffer) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long length = 0;
    ECode ec = buffer->GetByteLength(length);
    if (FAILED(ec)) {
        return ec;
    }

    if ((0 > byteOffset) || (byteOffset > length)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return Constructor(buffer, byteOffset, length - byteOffset);
}

ECode DataView::Constructor(
    /* [in] */ IArrayBuffer* buffer,
    /* [in] */ Long byteOffset,
    /* [in] */ Long byteLength)
{
    if (nullptr == buffer) {
        return E_NULL_POINTER_EXCEPTION;
    }

    /**
     * The bytes of the block are asked of the block itself, which is why what
     * a view is made over has to be a block of this library: a view holds the
     * address of the first byte of the block and walks it, and there is no
     * way to ask a block of another kind where its bytes are.
     */
    ArrayBuffer* block = (ArrayBuffer*)IArrayBuffer::Probe(buffer);
    if (nullptr == block) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * What is left of the block from byteOffset on is asked for rather than
     * added to: two lengths of a block may be larger than the largest number
     * there is, and a sum that ran round would be a length that is smaller
     * than the block and is not one it has.
     */
    const Long length = block->GetByteLength();
    if ((0 > byteOffset) || (byteOffset > length)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if ((0 > byteLength) || (byteLength > length - byteOffset)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mBuffer = buffer;
    mBlock = block;
    mByteOffset = byteOffset;
    mByteLength = byteLength;
    return NOERROR;
}

ECode DataView::Read(
    /* [in] */ Long byteOffset,
    /* [in] */ Long size,
    /* [in] */ Boolean littleEndian,
    /* [out] */ Byte* bytes)
{
    /**
     * What is asked is whether the view has size bytes at byteOffset, and it
     * is asked as a difference and not as a sum: byteOffset is the larger of
     * the two when there is no room, and a sum of the two could run round and
     * come back as a number that is small enough.
     */
    if ((0 > byteOffset) || (byteOffset > mByteLength - size)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    /**
     * The bytes are moved one at a time and never read as the number they
     * are: nothing is asked of an address to hold a Short or a Long, so an
     * offset that is not a multiple of two, four or eight is as good as one
     * that is.
     */
    ::memcpy(bytes, GetData() + byteOffset, (size_t)size);

    if (littleEndian != HostIsLittleEndian()) {
        ReverseBytes(bytes, size);
    }
    return NOERROR;
}

ECode DataView::Write(
    /* [in] */ Long byteOffset,
    /* [in] */ Long size,
    /* [in] */ Boolean littleEndian,
    /* [in] */ const Byte* bytes)
{
    if ((0 > byteOffset) || (byteOffset > mByteLength - size)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Byte* data = GetData();
    if (littleEndian != HostIsLittleEndian()) {
        Byte ordered[8];
        ::memcpy(ordered, bytes, (size_t)size);
        ReverseBytes(ordered, size);
        ::memcpy(data + byteOffset, ordered, (size_t)size);
    }
    else {
        ::memcpy(data + byteOffset, bytes, (size_t)size);
    }
    return NOERROR;
}

ECode DataView::GetBuffer(
    /* [out] */ IArrayBuffer** buffer)
{
    if (nullptr == buffer) {
        return E_NULL_POINTER_EXCEPTION;
    }

    *buffer = mBuffer;
    REFCOUNT_ADD(*buffer);
    return NOERROR;
}

ECode DataView::GetByteOffset(
    /* [out] */ Long& byteOffset)
{
    byteOffset = mByteOffset;
    return NOERROR;
}

ECode DataView::GetByteLength(
    /* [out] */ Long& byteLength)
{
    byteLength = mByteLength;
    return NOERROR;
}

ECode DataView::GetAddress(
    /* [out] */ HANDLE& addr)
{
    /**
     * Asked of the block every time and not remembered: what the address of
     * the bytes is may be another one after the block was given room, see
     * Resize.
     */
    addr = (HANDLE)GetData();
    return NOERROR;
}

/**
 * What a letter of a signature stands for: the kind of the parameter, and how
 * many bytes the numbers of that kind take wherever they stand.
 *
 * A letter that stands for nothing here is one whose numbers do not each take
 * the same number of bytes - a String, an array, an interface - and a
 * signature with such a letter in it is not one a view can count a group out
 * by, which is why the answer is whether there was a letter at all.
 */
static Boolean ElementOf(
    /* [in] */ Char letter,
    /* [out] */ TypeKind& kind,
    /* [out] */ Long& size)
{
    switch (letter) {
        case U'B':
            kind = TypeKind::Byte;
            size = sizeof(Byte);
            return true;
        case U'C':
            kind = TypeKind::Char;
            size = sizeof(Char);
            return true;
        case U'S':
            kind = TypeKind::Short;
            size = sizeof(Short);
            return true;
        case U'I':
            kind = TypeKind::Integer;
            size = sizeof(Integer);
            return true;
        case U'J':
            kind = TypeKind::Long;
            size = sizeof(Long);
            return true;
        case U'F':
            kind = TypeKind::Float;
            size = sizeof(Float);
            return true;
        case U'D':
            kind = TypeKind::Double;
            size = sizeof(Double);
            return true;
        case U'Z':
            kind = TypeKind::Boolean;
            size = sizeof(Boolean);
            return true;
        case U'H':
            kind = TypeKind::HANDLE;
            size = sizeof(HANDLE);
            return true;
        case U'E':
            kind = TypeKind::ECode;
            size = sizeof(ECode);
            return true;
        default:
            return false;
    }
}

/**
 * How many bytes one group of the signature takes, and where within a group
 * the slot-th letter begins and what it stands for: the three numbers the
 * offset of a parameter and the reading of it are made of. The signature is
 * walked letter by letter rather than kept taken apart: it is a handful of
 * letters, and this is asked once per question.
 */
static void FrameOf(
    /* [in] */ const String& signature,
    /* [out] */ Long& frame,
    /* [in] */ Integer slot,
    /* [out] */ Long& offsetInFrame,
    /* [out] */ Long& size,
    /* [out] */ TypeKind& kind)
{
    frame = 0;
    offsetInFrame = 0;
    size = 0;
    kind = TypeKind::Unknown;

    const Integer number = signature.GetLength();
    for (Integer i = 0;  i < number;  i++) {
        TypeKind kindOfLetter = TypeKind::Unknown;
        Long sizeOfLetter = 0;
        if (! ElementOf(signature.GetChar(i), kindOfLetter, sizeOfLetter)) {
            return;
        }
        if (i == slot) {
            offsetInFrame = frame;
            size = sizeOfLetter;
            kind = kindOfLetter;
        }
        frame += sizeOfLetter;
    }
}

ECode DataView::SetSignature(
    /* [in] */ const String& signature)
{
    const Integer number = signature.GetLength();
    if (0 == number) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * Every letter is asked about before any of them is kept: a signature
     * that is not one is not half of one, and what the view was laid out by
     * has to stay what it was.
     */
    for (Integer i = 0;  i < number;  i++) {
        TypeKind kind;
        Long size = 0;
        if (! ElementOf(signature.GetChar(i), kind, size)) {
            return E_INVALID_SIGNATURE_EXCEPTION;
        }
    }

    mSignature = signature;
    return NOERROR;
}

ECode DataView::GetSignature(
    /* [out] */ String& signature)
{
    signature = mSignature;
    return NOERROR;
}

ECode DataView::GetParameterType(
    /* [in] */ Integer index,
    /* [out] */ TypeKind& kind)
{
    if (0 > index) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    const Integer number = mSignature.GetLength();
    if (0 == number) {
        return E_NOT_FOUND_EXCEPTION;
    }

    /**
     * The i-th parameter of the view is the letter at i modulo the number of
     * letters: the groups come one after another, and every group holds the
     * same number of parameters.
     */
    Long size = 0;
    (void)ElementOf(mSignature.GetChar(index % number), kind, size);
    return NOERROR;
}

ECode DataView::ParameterAt(
    /* [in] */ Integer index,
    /* [out] */ Long& byteOffset,
    /* [out] */ TypeKind& kind,
    /* [out] */ Long& size)
{
    if (0 > index) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    const Integer number = mSignature.GetLength();
    if (0 == number) {
        return E_NOT_FOUND_EXCEPTION;
    }

    /**
     * The i-th parameter of the view is the letter at i modulo the number of
     * letters: the groups come one after another, and every group holds the
     * same number of parameters.
     */
    const Integer slot = index % number;
    const Long group = index / number;

    Long frame = 0;
    Long offsetInFrame = 0;
    FrameOf(mSignature, frame, slot, offsetInFrame, size, kind);

    /**
     * Whether the parameter is one the view has bytes for is asked as a
     * difference and not as a sum: how many bytes the view has left after
     * this parameter, and how many groups of the signature fit in them. A sum
     * of a group and a frame may be larger than the largest number there is,
     * and one that ran round would be a parameter well within the view.
     */
    const Long room = mByteLength - offsetInFrame - size;
    if (0 > room) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (group > room / frame) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    byteOffset = group * frame + offsetInFrame;
    return NOERROR;
}

ECode DataView::GetParameterOffset(
    /* [in] */ Integer index,
    /* [out] */ Long& byteOffset)
{
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    return ParameterAt(index, byteOffset, kind, size);
}

ECode DataView::ReadChar(
    /* [in] */ Integer index,
    /* [out] */ Char& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Char != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    /**
     * A Char is four bytes of this library, and there is no accessor of this
     * interface for one: what is read is the four bytes as they stand, which
     * are the Char they were written as.
     */
    Integer bits = 0;
    ec = GetUint32(byteOffset, bits, HostIsLittleEndian());
    if (FAILED(ec)) {
        return ec;
    }
    value = (Char)bits;
    return NOERROR;
}

ECode DataView::WriteChar(
    /* [in] */ Integer index,
    /* [in] */ Char value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Char != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return SetUint32(byteOffset, (Integer)value, HostIsLittleEndian());
}

ECode DataView::ReadByte(
    /* [in] */ Integer index,
    /* [out] */ Byte& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Byte != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return GetUint8(byteOffset, value);
}

ECode DataView::WriteByte(
    /* [in] */ Integer index,
    /* [in] */ Byte value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Byte != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return SetUint8(byteOffset, value);
}

ECode DataView::ReadShort(
    /* [in] */ Integer index,
    /* [out] */ Short& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Short != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return GetInt16(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::WriteShort(
    /* [in] */ Integer index,
    /* [in] */ Short value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Short != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return SetInt16(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::ReadInteger(
    /* [in] */ Integer index,
    /* [out] */ Integer& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Integer != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return GetInt32(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::WriteInteger(
    /* [in] */ Integer index,
    /* [in] */ Integer value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Integer != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return SetInt32(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::ReadLong(
    /* [in] */ Integer index,
    /* [out] */ Long& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Long != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return GetBigInt64(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::WriteLong(
    /* [in] */ Integer index,
    /* [in] */ Long value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Long != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return SetBigInt64(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::ReadFloat(
    /* [in] */ Integer index,
    /* [out] */ Float& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Float != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return GetFloat32(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::WriteFloat(
    /* [in] */ Integer index,
    /* [in] */ Float value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Float != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return SetFloat32(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::ReadDouble(
    /* [in] */ Integer index,
    /* [out] */ Double& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Double != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return GetFloat64(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::WriteDouble(
    /* [in] */ Integer index,
    /* [in] */ Double value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Double != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return SetFloat64(byteOffset, value, HostIsLittleEndian());
}

ECode DataView::ReadBoolean(
    /* [in] */ Integer index,
    /* [out] */ Boolean& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Boolean != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    Byte byte = 0;
    ec = GetUint8(byteOffset, byte);
    if (FAILED(ec)) {
        return ec;
    }
    value = (0 != byte);
    return NOERROR;
}

ECode DataView::WriteBoolean(
    /* [in] */ Integer index,
    /* [in] */ Boolean value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }
    if (TypeKind::Boolean != kind) {
        return E_TYPE_MISMATCH_EXCEPTION;
    }

    return SetUint8(byteOffset, value ? 1 : 0);
}

/**
 * The one pair that is answered whatever kind the parameter is of: a Handle
 * is 64 bits, and every kind a signature can be made of is a number of no
 * more than that.
 *
 * What is moved is bytes and not numbers, which is the cast the caller leaves
 * to this library: a Float is not rounded off to whole ones on the way, and
 * an ECode - the one kind with no pair of its own, an ECode being the same
 * number as an Integer to C++ - is read and written here like any other.
 */
ECode DataView::GetParameterValue(
    /* [in] */ Integer index,
    /* [out] */ HANDLE& value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }

    Byte bytes[sizeof(HANDLE)];
    ::memset(bytes, 0, sizeof(bytes));
    ec = Read(byteOffset, size, HostIsLittleEndian(), bytes);
    if (FAILED(ec)) {
        return ec;
    }
    ::memcpy(&value, bytes, sizeof(value));
    return NOERROR;
}

ECode DataView::SetParameterValue(
    /* [in] */ Integer index,
    /* [in] */ HANDLE value)
{
    Long byteOffset = 0;
    TypeKind kind = TypeKind::Unknown;
    Long size = 0;
    ECode ec = ParameterAt(index, byteOffset, kind, size);
    if (FAILED(ec)) {
        return ec;
    }

    Byte bytes[sizeof(HANDLE)];
    ::memcpy(bytes, &value, sizeof(bytes));
    return Write(byteOffset, size, HostIsLittleEndian(), bytes);
}

ECode DataView::Resize(
    /* [in] */ Long newByteLength)
{
    if (0 > newByteLength) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * Whether the view fits in the block as it is, asked as a difference and
     * not as a sum: the two of them may be larger than the largest number
     * there is, and a sum that ran round would be a length that is smaller
     * than the block and is not one it has.
     */
    const Long room = mBlock->GetByteLength() - mByteOffset;
    if (newByteLength > room) {
        ECode ec = mBlock->EnsureByteLength(mByteOffset, newByteLength);
        if (FAILED(ec)) {
            return ec;
        }
    }

    /**
     * What the view newly stands for is zero, whether those bytes were in the
     * block before or were given to it just now: the block fills what it is
     * given with zeros, and the bytes that were in it already are the ones
     * this fills here.
     */
    Byte* data = GetData();
    if ((nullptr != data) && (newByteLength > mByteLength)) {
        const Long oldEnd = mByteLength;
        const Long newEnd = (newByteLength < room) ? newByteLength : room;
        if (newEnd > oldEnd) {
            ::memset(data + oldEnd, 0, (size_t)(newEnd - oldEnd));
        }
    }

    mByteLength = newByteLength;
    return NOERROR;
}

Byte* DataView::GetData()
{
    Byte* data = mBlock->GetData();
    return (nullptr == data) ? nullptr : data + mByteOffset;
}

Long DataView::GetByteLength()
{
    return mByteLength;
}

ECode DataView::GetInt8(
    /* [in] */ Long byteOffset,
    /* [out] */ Byte& value)
{
    Byte bytes[1];
    ECode ec = Read(byteOffset, 1, true, bytes);
    if (FAILED(ec)) {
        return ec;
    }

    value = bytes[0];
    return NOERROR;
}

ECode DataView::GetUint8(
    /* [in] */ Long byteOffset,
    /* [out] */ Byte& value)
{
    return GetInt8(byteOffset, value);
}

ECode DataView::GetInt16(
    /* [in] */ Long byteOffset,
    /* [out] */ Short& value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[2];
    ECode ec = Read(byteOffset, 2, littleEndian, bytes);
    if (FAILED(ec)) {
        return ec;
    }

    ::memcpy(&value, bytes, sizeof(value));
    return NOERROR;
}

ECode DataView::GetUint16(
    /* [in] */ Long byteOffset,
    /* [out] */ Short& value,
    /* [in] */ Boolean littleEndian)
{
    return GetInt16(byteOffset, value, littleEndian);
}

ECode DataView::GetInt32(
    /* [in] */ Long byteOffset,
    /* [out] */ Integer& value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[4];
    ECode ec = Read(byteOffset, 4, littleEndian, bytes);
    if (FAILED(ec)) {
        return ec;
    }

    ::memcpy(&value, bytes, sizeof(value));
    return NOERROR;
}

ECode DataView::GetUint32(
    /* [in] */ Long byteOffset,
    /* [out] */ Integer& value,
    /* [in] */ Boolean littleEndian)
{
    return GetInt32(byteOffset, value, littleEndian);
}

ECode DataView::GetFloat16(
    /* [in] */ Long byteOffset,
    /* [out] */ Float& value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[2];
    ECode ec = Read(byteOffset, 2, littleEndian, bytes);
    if (FAILED(ec)) {
        return ec;
    }

    /**
     * What is in the view is two bytes and not a Float: a binary16 is a
     * number of a width of its own, and the number it is is asked for here.
     */
    Short bits;
    ::memcpy(&bits, bytes, sizeof(bits));
    value = Float16::ToFloat(bits);
    return NOERROR;
}

ECode DataView::GetFloat32(
    /* [in] */ Long byteOffset,
    /* [out] */ Float& value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[4];
    ECode ec = Read(byteOffset, 4, littleEndian, bytes);
    if (FAILED(ec)) {
        return ec;
    }

    ::memcpy(&value, bytes, sizeof(value));
    return NOERROR;
}

ECode DataView::GetFloat64(
    /* [in] */ Long byteOffset,
    /* [out] */ Double& value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[8];
    ECode ec = Read(byteOffset, 8, littleEndian, bytes);
    if (FAILED(ec)) {
        return ec;
    }

    ::memcpy(&value, bytes, sizeof(value));
    return NOERROR;
}

ECode DataView::GetBigInt64(
    /* [in] */ Long byteOffset,
    /* [out] */ Long& value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[8];
    ECode ec = Read(byteOffset, 8, littleEndian, bytes);
    if (FAILED(ec)) {
        return ec;
    }

    ::memcpy(&value, bytes, sizeof(value));
    return NOERROR;
}

ECode DataView::GetBigUint64(
    /* [in] */ Long byteOffset,
    /* [out] */ Long& value,
    /* [in] */ Boolean littleEndian)
{
    /**
     * The sixty-four bits are the same bits whichever way they are read, and
     * what is handed out is the pattern: the number from 0 to
     * 18446744073709551615 that they are is written by ToUnsignedDecimal,
     * which is what a BigInt is made of without a Double standing in the way.
     */
    return GetBigInt64(byteOffset, value, littleEndian);
}

ECode DataView::SetInt8(
    /* [in] */ Long byteOffset,
    /* [in] */ Byte value)
{
    const Byte bytes[1] = { value };
    return Write(byteOffset, 1, true, bytes);
}

ECode DataView::SetUint8(
    /* [in] */ Long byteOffset,
    /* [in] */ Byte value)
{
    return SetInt8(byteOffset, value);
}

ECode DataView::SetInt16(
    /* [in] */ Long byteOffset,
    /* [in] */ Short value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[2];
    ::memcpy(bytes, &value, sizeof(value));
    return Write(byteOffset, 2, littleEndian, bytes);
}

ECode DataView::SetUint16(
    /* [in] */ Long byteOffset,
    /* [in] */ Short value,
    /* [in] */ Boolean littleEndian)
{
    return SetInt16(byteOffset, value, littleEndian);
}

ECode DataView::SetInt32(
    /* [in] */ Long byteOffset,
    /* [in] */ Integer value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[4];
    ::memcpy(bytes, &value, sizeof(value));
    return Write(byteOffset, 4, littleEndian, bytes);
}

ECode DataView::SetUint32(
    /* [in] */ Long byteOffset,
    /* [in] */ Integer value,
    /* [in] */ Boolean littleEndian)
{
    return SetInt32(byteOffset, value, littleEndian);
}

ECode DataView::SetFloat16(
    /* [in] */ Long byteOffset,
    /* [in] */ Float value,
    /* [in] */ Boolean littleEndian)
{
    const Short bits = Float16::FromFloat(value);
    Byte bytes[2];
    ::memcpy(bytes, &bits, sizeof(bits));
    return Write(byteOffset, 2, littleEndian, bytes);
}

ECode DataView::SetFloat32(
    /* [in] */ Long byteOffset,
    /* [in] */ Float value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[4];
    ::memcpy(bytes, &value, sizeof(value));
    return Write(byteOffset, 4, littleEndian, bytes);
}

ECode DataView::SetFloat64(
    /* [in] */ Long byteOffset,
    /* [in] */ Double value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[8];
    ::memcpy(bytes, &value, sizeof(value));
    return Write(byteOffset, 8, littleEndian, bytes);
}

ECode DataView::SetBigInt64(
    /* [in] */ Long byteOffset,
    /* [in] */ Long value,
    /* [in] */ Boolean littleEndian)
{
    Byte bytes[8];
    ::memcpy(bytes, &value, sizeof(value));
    return Write(byteOffset, 8, littleEndian, bytes);
}

ECode DataView::SetBigUint64(
    /* [in] */ Long byteOffset,
    /* [in] */ Long value,
    /* [in] */ Boolean littleEndian)
{
    return SetBigInt64(byteOffset, value, littleEndian);
}

ECode DataViewAbi::Get(
    /* [in] */ IDataView* view,
    /* [out] */ COMO_DataView* abi)
{
    if ((nullptr == view) || (nullptr == abi)) {
        return E_NULL_POINTER_EXCEPTION;
    }

    DataView* dataView = (DataView*)IDataView::Probe(view);
    if (nullptr == dataView) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    abi->data = dataView->GetData();
    abi->byteLength = dataView->GetByteLength();
    return NOERROR;
}

ECode DataViewAbi::Over(
    /* [in] */ Byte* data,
    /* [in] */ Long byteLength,
    /* [out] */ IDataView** view)
{
    if (nullptr == view) {
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IArrayBuffer> buffer;
    ECode ec = OverBuffer(data, byteLength, &buffer);
    if (FAILED(ec)) {
        return ec;
    }

    /**
     * What is made here is the view itself and not the coclass: a caller that
     * has a pointer and a length in its hand is C++, and what it wants is
     * something to walk the bytes with, which the view is.
     */
    AutoPtr<DataView> dataView = new DataView();
    if (nullptr == dataView) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    ec = dataView->Constructor(buffer, 0, byteLength);
    if (FAILED(ec)) {
        return ec;
    }

    *view = dataView;
    REFCOUNT_ADD(*view);
    return NOERROR;
}

ECode DataViewAbi::OverBuffer(
    /* [in] */ Byte* data,
    /* [in] */ Long byteLength,
    /* [out] */ IArrayBuffer** buffer)
{
    if (nullptr == buffer) {
        return E_NULL_POINTER_EXCEPTION;
    }

    if ((0 > byteLength) || ((nullptr == data) && (0 != byteLength))) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<ArrayBuffer> block = new ArrayBuffer();
    if (nullptr == block) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    /**
     * A block over bytes that belong to somebody else: it copies none of them
     * and frees none of them.
     */
    ECode ec = block->Constructor(data, byteLength);
    if (FAILED(ec)) {
        return ec;
    }

    *buffer = block;
    REFCOUNT_ADD(*buffer);
    return NOERROR;
}

} // namespace typescript
} // namespace util
} // namespace como
