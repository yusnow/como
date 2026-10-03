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

#ifndef COMO_UTIL_BITSET_H_
#define COMO_UTIL_BITSET_H_

#include "como/core/SyncObject.h"
#include "como/util/Arrays.h"
#include "como.core.ICloneable.h"
#include "como.util.IBitSet.h"
#include <comosp.h>

using como::core::ICloneable;
using como::core::SyncObject;

namespace como {
namespace util {

/**
 * The COMO counterpart of java.util.BitSet.
 *
 * The bits of a bit set are held by an array of 64-bit words, and the words
 * that are all zero at the end of the array are not kept. Both Length() and
 * ToString() therefore only depend on the highest bit that has ever been set,
 * and never on the capacity the bit set currently has.
 */
class COM_PUBLIC BitSet
    : public SyncObject
    , public IBitSet
    , public ICloneable
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Creates a new bit set whose initial size is large enough to explicitly
     * represent the bits with indices in the range 0 through nbits - 1.
     */
    ECode Constructor(
        /* [in] */ Integer nbits);

    /**
     * Creates a new bit set. All the bits are initially false.
     */
    ECode Constructor();

    ECode And(
        /* [in] */ IBitSet* set) override;

    ECode AndNot(
        /* [in] */ IBitSet* set) override;

    ECode Cardinality(
        /* [out] */ Integer& number) override;

    ECode Clear() override;

    ECode Clear(
        /* [in] */ Integer bitIndex) override;

    ECode Clear(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex) override;

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& same) override;

    ECode Flip() override;

    ECode Flip(
        /* [in] */ Integer bitIndex) override;

    ECode Flip(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex) override;

    ECode Get(
        /* [in] */ Integer bitIndex,
        /* [out] */ Boolean& value) override;

    ECode Get(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [out] */ AutoPtr<IBitSet>& set) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

    ECode Intersects(
        /* [in] */ IBitSet* set,
        /* [out] */ Boolean& result) override;

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override;

    ECode Length(
        /* [out] */ Integer& length) override;

    ECode NextClearBit(
        /* [in] */ Integer fromIndex,
        /* [out] */ Integer& index) override;

    ECode NextSetBit(
        /* [in] */ Integer fromIndex,
        /* [out] */ Integer& index) override;

    ECode Or(
        /* [in] */ IBitSet* set) override;

    ECode PreviousClearBit(
        /* [in] */ Integer fromIndex,
        /* [out] */ Integer& index) override;

    ECode PreviousSetBit(
        /* [in] */ Integer fromIndex,
        /* [out] */ Integer& index) override;

    ECode Set(
        /* [in] */ Integer bitIndex) override;

    ECode Set(
        /* [in] */ Integer bitIndex,
        /* [in] */ Boolean value) override;

    ECode Set(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex) override;

    ECode Set(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [in] */ Boolean value) override;

    ECode Size(
        /* [out] */ Integer& size) override;

    ECode ToByteArray(
        /* [out, callee] */ Array<Byte>** bytes) override;

    ECode ToLongArray(
        /* [out, callee] */ Array<Long>** longs) override;

    ECode ToString(
        /* [out] */ String& desc) override;

    ECode Xor(
        /* [in] */ IBitSet* set) override;

    /**
     * The counterpart of java.util.BitSet.valueOf(long[]).
     */
    static ECode ValueOf(
        /* [in] */ const Array<Long>& longs,
        /* [in] */ const InterfaceID& iid,
        /* [out] */ IInterface** object);

    /**
     * The counterpart of java.util.BitSet.valueOf(byte[]), the bytes are
     * interpreted as the little-endian representation of the words.
     */
    static ECode ValueOf(
        /* [in] */ const Array<Byte>& bytes,
        /* [in] */ const InterfaceID& iid,
        /* [out] */ IInterface** object);

protected:
    ECode CloneImpl(
        /* [in] */ IBitSet* newObj);

private:
    /**
     * Given a bit index, returns the word index containing it.
     */
    static Integer WordIndex(
        /* [in] */ Integer bitIndex);

    static Integer BitIndex(
        /* [in] */ Integer bitIndex);

    /**
     * Creates the array of words of the given size.
     */
    void InitWords(
        /* [in] */ Integer nbits);

    /**
     * Makes sure that the bit set can hold enough words.
     */
    void EnsureCapacity(
        /* [in] */ Integer wordsRequired);

    /**
     * Makes sure that the bit set can accommodate a given word index.
     */
    void ExpandTo(
        /* [in] */ Integer wordIndex);

    /**
     * Sets the field mWordsInUse to the logical size in words of the bit set.
     */
    void RecalculateWordsInUse();

    /**
     * Every public method must preserve these invariants.
     */
    void CheckInvariants();

    ECode CheckRange(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    /**
     * Shrinks the internal array of words to the logical size.
     */
    void TrimToSize();

    /**
     * The counterpart of Long.numberOfTrailingZeros().
     */
    static Integer NumberOfTrailingZeros(
        /* [in] */ Long value);

    /**
     * The counterpart of Long.numberOfLeadingZeros().
     */
    static Integer NumberOfLeadingZeros(
        /* [in] */ Long value);

    /**
     * The counterpart of Long.bitCount().
     */
    static Integer BitCount(
        /* [in] */ Long value);

    /**
     * The counterpart of the java unsigned shift operator ">>>".
     */
    static Long LogicalShiftRight(
        /* [in] */ Long value,
        /* [in] */ Integer count);

    /**
     * The counterpart of the java left shift operator "<<". The shift count
     * is masked by 63, exactly like the java virtual machine does.
     */
    static Long ShiftLeft(
        /* [in] */ Long value,
        /* [in] */ Integer count);

private:
    /**
     * The array of words, each holding 64 bits.
     */
    Array<Long> mWords;

    /**
     * The number of words in the logical size of this bit set.
     */
    Integer mWordsInUse;

    /**
     * Whether the size of this bit set has been explicitly given by the user.
     */
    Boolean mSizeIsSticky;

private:
    static const Integer ADDRESS_BITS_PER_WORD;
    static const Integer BITS_PER_WORD;
    static const Integer BIT_INDEX_MASK;
    static const Long WORD_MASK;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_BITSET_H_
