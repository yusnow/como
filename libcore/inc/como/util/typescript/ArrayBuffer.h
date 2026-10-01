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

#ifndef COMO_UTIL_ARRAYBUFFER_H_
#define COMO_UTIL_ARRAYBUFFER_H_

#include "como/core/SyncObject.h"
#include "como.util.typescript.IArrayBuffer.h"

using como::core::SyncObject;

namespace como {
namespace util {
namespace typescript {

/**
 * A run of bytes a IDataView is made over, the counterpart of what
 * ECMAScript calls an ArrayBuffer: the bytes themselves, and nothing said
 * about them. It carries no position, no byte order and no view; a view is
 * what puts those over it.
 *
 * A block is made either over bytes of its own - which it frees when the
 * last reference to it goes - or over bytes that belong to somebody else,
 * which is what DataViewAbi::OverBuffer is for: a struct in C++, the payload
 * of a parcel, anything whose address is known. The second kind copies
 * nothing and frees nothing, and the bytes have to outlive the block.
 */
class COM_PUBLIC ArrayBuffer
    : public SyncObject
    , public IArrayBuffer
{
public:
    COMO_INTERFACE_DECL();

    ~ArrayBuffer();

    /**
     * Makes a block of byteLength bytes of its own, all of them zero.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when byteLength is negative, and
     * E_OUT_OF_MEMORY_ERROR when there is no room for that many.
     */
    ECode Constructor(
        /* [in] */ Long byteLength);

    /**
     * Makes a block over a run of bytes that belongs to somebody else:
     * nothing is copied in and nothing is freed when the block goes, so the
     * bytes have to outlive it.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when byteLength is negative, or
     * when data is null and byteLength is not zero.
     */
    ECode Constructor(
        /* [in] */ Byte* data,
        /* [in] */ Long byteLength);

    ECode GetByteLength(
        /* [out] */ Long& byteLength) override;

    /**
     * Makes room for a view that begins at byteOffset and is byteLength bytes
     * long, which is what IDataView::Resize asks of the block behind the
     * view: the block is given as many bytes as that needs when it has fewer,
     * and every byte it did not have before is a zero one. The bytes it
     * already had are left as they are and are moved when they have to be -
     * which is why no caller may go on holding the address GetData answered
     * with before this call.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when either number is negative,
     * E_UNSUPPORTED_OPERATION_EXCEPTION when the bytes are not this block's
     * own - a block made over the bytes of somebody else cannot be given more
     * of them - and E_OUT_OF_MEMORY_ERROR when there is no room for that
     * many.
     */
    ECode EnsureByteLength(
        /* [in] */ Long byteOffset,
        /* [in] */ Long byteLength);

    /**
     * The first byte of the block, for the C++ that wants to walk it itself.
     * It is null for a block of no bytes at all.
     *
     * It is the address of the bytes now, and not one to go on holding: what
     * this answers is where the block is at the moment of asking, and a block
     * that is given room - see EnsureByteLength, which is what
     * IDataView::Resize asks of it - may be given it somewhere else than where
     * its bytes were. Ask again rather than remember.
     */
    Byte* GetData();

    /** How many bytes there are, in the words C++ asks for them in. */
    Long GetByteLength();

    /** Whether the bytes are this block's own, or somebody else's. */
    Boolean OwnsData();

private:
    Byte* mData;
    Long mByteLength;
    Boolean mOwnsData;
};

} // namespace typescript
} // namespace util
} // namespace como

#endif // COMO_UTIL_ARRAYBUFFER_H_
