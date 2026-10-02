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

#ifndef COMO_UTIL_DATAVIEW_H_
#define COMO_UTIL_DATAVIEW_H_

#include "como/core/SyncObject.h"
#include "comotypekind.h"
#include "como.util.typescript.IArrayBuffer.h"
#include "como.util.typescript.IDataView.h"

using como::core::SyncObject;

namespace como {
namespace util {
namespace typescript {

/**
 * The block of this library a view is made over, which is what a view asks
 * where the bytes are and how many of them there are; see ArrayBuffer. It is
 * named here and not brought in, because what a view needs of it is the
 * block and nothing of how it is made.
 */
class ArrayBuffer;

/**
 * A view over a run of bytes, the counterpart of ECMAScript's DataView, see
 * IDataView: it reads and writes the numbers those bytes are made of, at any
 * byte offset and in either byte order.
 *
 * The bytes it walks are the bytes of the block behind it, and not a copy of
 * them: what this holds is the address of the first byte of the view, so a
 * byte written here is a byte the owner of the block sees, and a byte the
 * owner writes is a byte this reads. Which is what makes a view over the
 * fields of a C++ struct, or over the payload of a parcel, worth having.
 *
 * No number is ever read out of an address that is asked to hold it: the
 * bytes are moved one at a time into a place of their own and put together
 * there, so a four byte number may be read at offset 1 as well as at offset
 * 0, and nothing here depends on how this machine aligns a struct or on what
 * it does with a pointer that is not a multiple of four.
 */
class COM_PUBLIC DataView
    : public SyncObject
    , public IDataView
{
public:
    COMO_INTERFACE_DECL();

    ~DataView();

    /**
     * Makes a view over the whole of the block.
     *
     * Returns E_NULL_POINTER_EXCEPTION when buffer is null, and
     * E_ILLEGAL_ARGUMENT_EXCEPTION when the block is not one of this
     * library's, whose bytes this can ask for.
     */
    ECode Constructor(
        /* [in] */ IArrayBuffer* buffer);

    /**
     * Makes a view from byteOffset to the end of the block, which is a view
     * of no bytes at all when byteOffset is the length of the block.
     *
     * Returns E_NULL_POINTER_EXCEPTION when buffer is null, and
     * E_ILLEGAL_ARGUMENT_EXCEPTION when byteOffset is negative, past the end
     * of the block, or when the block is not one of this library's.
     */
    ECode Constructor(
        /* [in] */ IArrayBuffer* buffer,
        /* [in] */ Long byteOffset);

    /**
     * Makes a view of byteLength bytes of the block, beginning at
     * byteOffset.
     *
     * Returns E_NULL_POINTER_EXCEPTION when buffer is null, and
     * E_ILLEGAL_ARGUMENT_EXCEPTION when byteOffset or byteLength is negative,
     * when the two of them ask for bytes past the end of the block, or when
     * the block is not one of this library's.
     */
    ECode Constructor(
        /* [in] */ IArrayBuffer* buffer,
        /* [in] */ Long byteOffset,
        /* [in] */ Long byteLength);

    ECode GetBuffer(
        /* [out] */ IArrayBuffer** buffer) override;

    ECode GetByteOffset(
        /* [out] */ Long& byteOffset) override;

    ECode GetByteLength(
        /* [out] */ Long& byteLength) override;

    /**
     * The address of the first byte of the view; see IDataView::GetAddress,
     * which is what asks this through the interface.
     */
    ECode GetAddress(
        /* [out] */ HANDLE& addr) override;

    /**
     * What the bytes of the view are laid out by; see IDataView::SetSignature,
     * IDataView::GetSignature, IDataView::GetParameterType and
     * IDataView::GetParameterOffset, which are the four that ask about it.
     */
    ECode SetSignature(
        /* [in] */ const String& signature) override;

    ECode GetSignature(
        /* [out] */ String& signature) override;

    ECode GetParameterType(
        /* [in] */ Integer index,
        /* [out] */ TypeKind& kind) override;

    ECode GetParameterOffset(
        /* [in] */ Integer index,
        /* [out] */ Long& byteOffset) override;

    /**
     * The index-th parameter; see IDataView::ReadChar and IDataView::WriteChar
     * and their like, which are the pairs that ask about it in the kind it is
     * of, and IDataView::GetParameterValue and IDataView::SetParameterValue,
     * the pair that asks about it in a Handle whatever kind it is of.
     */
    ECode ReadChar(
        /* [in] */ Integer index,
        /* [out] */ Char& value) override;

    ECode WriteChar(
        /* [in] */ Integer index,
        /* [in] */ Char value) override;

    ECode ReadByte(
        /* [in] */ Integer index,
        /* [out] */ Byte& value) override;

    ECode WriteByte(
        /* [in] */ Integer index,
        /* [in] */ Byte value) override;

    ECode ReadShort(
        /* [in] */ Integer index,
        /* [out] */ Short& value) override;

    ECode WriteShort(
        /* [in] */ Integer index,
        /* [in] */ Short value) override;

    ECode ReadInteger(
        /* [in] */ Integer index,
        /* [out] */ Integer& value) override;

    ECode WriteInteger(
        /* [in] */ Integer index,
        /* [in] */ Integer value) override;

    ECode ReadLong(
        /* [in] */ Integer index,
        /* [out] */ Long& value) override;

    ECode WriteLong(
        /* [in] */ Integer index,
        /* [in] */ Long value) override;

    ECode ReadFloat(
        /* [in] */ Integer index,
        /* [out] */ Float& value) override;

    ECode WriteFloat(
        /* [in] */ Integer index,
        /* [in] */ Float value) override;

    ECode ReadDouble(
        /* [in] */ Integer index,
        /* [out] */ Double& value) override;

    ECode WriteDouble(
        /* [in] */ Integer index,
        /* [in] */ Double value) override;

    ECode ReadBoolean(
        /* [in] */ Integer index,
        /* [out] */ Boolean& value) override;

    ECode WriteBoolean(
        /* [in] */ Integer index,
        /* [in] */ Boolean value) override;

    ECode GetParameterValue(
        /* [in] */ Integer index,
        /* [out] */ HANDLE& value) override;

    ECode SetParameterValue(
        /* [in] */ Integer index,
        /* [in] */ HANDLE value) override;

    ECode Resize(
        /* [in] */ Long newByteLength) override;

    ECode GetInt8(
        /* [in] */ Long byteOffset,
        /* [out] */ Byte& value) override;

    ECode GetUint8(
        /* [in] */ Long byteOffset,
        /* [out] */ Byte& value) override;

    ECode GetInt16(
        /* [in] */ Long byteOffset,
        /* [out] */ Short& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode GetUint16(
        /* [in] */ Long byteOffset,
        /* [out] */ Short& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode GetInt32(
        /* [in] */ Long byteOffset,
        /* [out] */ Integer& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode GetUint32(
        /* [in] */ Long byteOffset,
        /* [out] */ Integer& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode GetFloat16(
        /* [in] */ Long byteOffset,
        /* [out] */ Float& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode GetFloat32(
        /* [in] */ Long byteOffset,
        /* [out] */ Float& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode GetFloat64(
        /* [in] */ Long byteOffset,
        /* [out] */ Double& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode GetBigInt64(
        /* [in] */ Long byteOffset,
        /* [out] */ Long& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode GetBigUint64(
        /* [in] */ Long byteOffset,
        /* [out] */ Long& value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetInt8(
        /* [in] */ Long byteOffset,
        /* [in] */ Byte value) override;

    ECode SetUint8(
        /* [in] */ Long byteOffset,
        /* [in] */ Byte value) override;

    ECode SetInt16(
        /* [in] */ Long byteOffset,
        /* [in] */ Short value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetUint16(
        /* [in] */ Long byteOffset,
        /* [in] */ Short value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetInt32(
        /* [in] */ Long byteOffset,
        /* [in] */ Integer value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetUint32(
        /* [in] */ Long byteOffset,
        /* [in] */ Integer value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetFloat16(
        /* [in] */ Long byteOffset,
        /* [in] */ Float value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetFloat32(
        /* [in] */ Long byteOffset,
        /* [in] */ Float value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetFloat64(
        /* [in] */ Long byteOffset,
        /* [in] */ Double value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetBigInt64(
        /* [in] */ Long byteOffset,
        /* [in] */ Long value,
        /* [in] */ Boolean littleEndian = false) override;

    ECode SetBigUint64(
        /* [in] */ Long byteOffset,
        /* [in] */ Long value,
        /* [in] */ Boolean littleEndian = false) override;

    /**
     * The first byte of the view, for the C++ that walks the bytes itself;
     * see DataViewAbi::Get, which is how C++ asks for this and the length
     * together.
     *
     * It is asked of the block every time rather than remembered: a block
     * that a view was given room for - see Resize - may have been given it
     * somewhere else than where its bytes were, so the address of them is
     * not a thing this holds across a call.
     */
    Byte* GetData();

    /** How many bytes this view is over, in the words C++ asks for them in. */
    Long GetByteLength();

private:
    /**
     * Moves size bytes of the view into bytes, in the order the caller asked
     * for, and answers E_INDEX_OUT_OF_BOUNDS_EXCEPTION when the view does not
     * have that many bytes at byteOffset: an offset that is negative, or one
     * whose last byte is past the end.
     */
    /**
     * Where the index-th parameter begins, what kind the signature says it is
     * of, and how many bytes that kind takes: the three things every one of
     * the pairs above asks for, and the same answers GetParameterOffset and
     * GetParameterType give one at a time.
     */
    ECode ParameterAt(
        /* [in] */ Integer index,
        /* [out] */ Long& byteOffset,
        /* [out] */ TypeKind& kind,
        /* [out] */ Long& size);

    ECode Read(
        /* [in] */ Long byteOffset,
        /* [in] */ Long size,
        /* [in] */ Boolean littleEndian,
        /* [out] */ Byte* bytes);

    /** The same, the other way, and with the same answer when it does not fit. */
    ECode Write(
        /* [in] */ Long byteOffset,
        /* [in] */ Long size,
        /* [in] */ Boolean littleEndian,
        /* [in] */ const Byte* bytes);

private:
    /**
     * The block, in the two words this needs it in: one that holds a
     * reference to it, so that the bytes are there for as long as this is,
     * and one that is the block of this library, which is what the bytes and
     * the length are asked of. The second is not a reference of its own: the
     * first is what keeps the block, and the two of them are the same block.
     */
    AutoPtr<IArrayBuffer> mBuffer;
    ArrayBuffer* mBlock;
    Long mByteOffset;
    Long mByteLength;

    /**
     * The signature the bytes are laid out by, a string of no letters at all
     * when there is none. What it says is asked of it letter by letter, which
     * is why it is kept as it was handed in and not taken apart here: a
     * signature is a handful of letters, and asking is cheaper than keeping
     * what was answered.
     */
    String mSignature;
};

} // namespace typescript
} // namespace util
} // namespace como

#endif // COMO_UTIL_DATAVIEW_H_
