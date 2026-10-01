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

#ifndef COMO_UTIL_COMODATAVIEW_H_
#define COMO_UTIL_COMODATAVIEW_H_

#include <comotypes.h>

namespace como {
namespace util {
namespace typescript {

interface IArrayBuffer;
interface IDataView;

/**
 * What a view is, as C++ sees it: the first byte of it, and how many there
 * are. Nothing else goes into it - no interface pointer, no object of this
 * library, no handle - so that a view stays the same two words whatever is
 * built on top of it, and so that what it points at can be handed from C++ to
 * a caller without a question of who owns what.
 *
 * The bytes DataView.byteOffset N stands for are data[N], and the run a
 * caller may ask about is the one that ends at byteLength:
 *
 *     0 <= offset
 *     offset + accessSize <= byteLength
 *
 * Which is to say that a view of no bytes at all - data pointing one past the
 * end of a block, and byteLength 0 - is a view that is there and answers
 * nothing.
 */
struct COMO_DataView
{
    /** The first byte of the view. */
    Byte* data;

    /** How many bytes there are, counted from data. */
    Long byteLength;
};

/**
 * The two ways across the line between a view and C++: a view over bytes C++
 * already owns, and the bytes of a view C++ wants to walk itself.
 *
 * Neither of them copies anything. What they hand out is the very memory the
 * block was made of, and the block made by Over frees nothing: the run of
 * bytes has to outlive the view, which is the same bargain a DataView made
 * over a C++ struct or over the payload of a parcel makes everywhere else.
 *
 * Which is how a parcel gives its payload to a caller without copying it:
 * whatever holds the bytes answers for the first of them and for how many
 * there are, and those two are what Over is handed -
 *
 *     DataViewAbi::Over(dataOfParcel, sizeOfParcel, &view);
 *
 * and every number the caller reads out of the view after that is read out of
 * the parcel's own bytes.
 */
class COM_PUBLIC DataViewAbi
{
public:
    /**
     * Answers with the bytes of the view: the first of them, and how many
     * there are, which are the two answers IDataView::GetAddress and
     * IDataView::GetByteLength give one at a time.
     *
     * The address is the address of the bytes now, and not one to go on
     * holding: a view that is given a new length - see IDataView::Resize - may
     * be given it somewhere else than where the block was, and a pointer that
     * was answered before that call is a pointer into memory that is nobody's.
     * Ask again rather than remember.
     *
     * Returns E_NULL_POINTER_EXCEPTION when either pointer handed in is null,
     * and E_ILLEGAL_ARGUMENT_EXCEPTION when what was handed in is not a view
     * of this library.
     */
    static ECode Get(
        /* [in] */ IDataView* view,
        /* [out] */ COMO_DataView* abi);

    /**
     * Answers with a view over a run of bytes that belongs to somebody else:
     * the fields of a struct, the payload of a parcel, anything whose address
     * and length are known. Nothing is copied and nothing is freed, so the
     * bytes have to outlive the view, and whoever owns them goes on owning
     * them.
     *
     * Returns E_NULL_POINTER_EXCEPTION when view is null, and
     * E_ILLEGAL_ARGUMENT_EXCEPTION when byteLength is negative or when data
     * is null and byteLength is not zero.
     */
    static ECode Over(
        /* [in] */ Byte* data,
        /* [in] */ Long byteLength,
        /* [out] */ IDataView** view);

    /**
     * The same, for the block a view is made over: for a caller that wants
     * the block to be given back as a block, to make more than one view over
     * it.
     */
    static ECode OverBuffer(
        /* [in] */ Byte* data,
        /* [in] */ Long byteLength,
        /* [out] */ IArrayBuffer** buffer);
};

} // namespace typescript
} // namespace util
} // namespace como

#endif // COMO_UTIL_COMODATAVIEW_H_
