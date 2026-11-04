//=========================================================================
// Copyright (C) 2026 C++ Component Model(COMO) Open Source Project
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
#include "como/core/Math.h"
#include "como/util/Arrays.h"
#include "como/util/BitSet.h"
#include "como/util/CBitSet.h"
#include <comolog.h>

using como::core::CStringBuilder;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
using como::core::ICloneable;
using como::core::IID_ICloneable;
using como::core::IID_IStringBuilder;
using como::core::IStringBuilder;
using como::core::Math;

namespace como {
namespace util {

const Integer BitSet::ADDRESS_BITS_PER_WORD = 6;
const Integer BitSet::BITS_PER_WORD = 1 << BitSet::ADDRESS_BITS_PER_WORD;
const Integer BitSet::BIT_INDEX_MASK = BitSet::BITS_PER_WORD - 1;
const Long BitSet::WORD_MASK = -1LL;

COMO_INTERFACE_IMPL_2(BitSet, SyncObject, IBitSet, ICloneable);

ECode BitSet::Constructor(
    /* [in] */ Integer nbits)
{
    if (nbits < 0) {
        return E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }
    InitWords(nbits);
    mSizeIsSticky = true;
    return NOERROR;
}

ECode BitSet::Constructor()
{
    /**
     * Java makes room for one word here and says the room may still
     * grow: a set made with no size in mind therefore answers 64 for
     * Size, and setting the whole of it sets sixty four bits. Leaving
     * the room empty answers 0 instead, which is the size of a set made
     * with nought in mind rather than of this one.
     */
    InitWords(BITS_PER_WORD);
    mWordsInUse = 0;
    mSizeIsSticky = false;
    return NOERROR;
}

ECode BitSet::And(
    /* [in] */ IBitSet* set)
{
    if (nullptr == set) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    BitSet* other = (BitSet*)set;

    Integer wordsInUse = mWordsInUse;
    Integer minWords = Math::Min(wordsInUse, other->mWordsInUse);
    for (Integer i = 0; i < minWords; i++) {
        mWords.Set(i, mWords[i] & other->mWords[i]);
    }
    for (Integer i = minWords; i < wordsInUse; i++) {
        mWords.Set(i, 0LL);
    }
    RecalculateWordsInUse();
    CheckInvariants();
    return NOERROR;
}

ECode BitSet::AndNot(
    /* [in] */ IBitSet* set)
{
    if (nullptr == set) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    BitSet* other = (BitSet*)set;

    Integer n = Math::Min(mWordsInUse, other->mWordsInUse) - 1;
    for (Integer i = n; i >= 0; i--) {
        mWords.Set(i, mWords[i] & ~other->mWords[i]);
    }
    RecalculateWordsInUse();
    CheckInvariants();
    return NOERROR;
}

ECode BitSet::Cardinality(
    /* [out] */ Integer& number)
{
    Integer sum = 0;
    for (Integer i = 0; i < mWordsInUse; i++) {
        sum += BitCount(mWords[i]);
    }
    number = sum;
    return NOERROR;
}

ECode BitSet::Clear()
{
    while (mWordsInUse > 0) {
        mWordsInUse--;
        mWords.Set(mWordsInUse, 0LL);
    }
    return NOERROR;
}

ECode BitSet::Clear(
    /* [in] */ Integer bitIndex)
{
    if (bitIndex < 0) {
        Logger::E("BitSet", "bitIndex < 0: %d", bitIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    Integer wordIndex = WordIndex(bitIndex);
    if (wordIndex >= mWordsInUse) {
        return NOERROR;
    }

    mWords.Set(wordIndex, mWords[wordIndex] & ~ShiftLeft(1LL, bitIndex));
    RecalculateWordsInUse();
    CheckInvariants();
    return NOERROR;
}

ECode BitSet::Clear(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(CheckRange(fromIndex, toIndex));
    CheckInvariants();

    // If no set bits in range return.
    if (fromIndex == toIndex) {
        return NOERROR;
    }
    Integer startWordIndex = WordIndex(fromIndex);
    if (startWordIndex >= mWordsInUse) {
        return NOERROR;
    }

    Integer endWordIndex = WordIndex(toIndex - 1);
    if (endWordIndex >= mWordsInUse) {
        Integer length;
        FAIL_RETURN(Length(length));
        toIndex = length;
        endWordIndex = mWordsInUse - 1;
    }

    Long firstWordMask = ShiftLeft(WORD_MASK, fromIndex);
    Long lastWordMask = LogicalShiftRight(WORD_MASK, -toIndex);

    if (startWordIndex == endWordIndex) {
        // Case 1: One word
        mWords.Set(startWordIndex, mWords[startWordIndex] & ~(firstWordMask & lastWordMask));
    } else {
        // Case 2: Multiple words
        // Handle first word
        mWords.Set(startWordIndex, mWords[startWordIndex] & ~firstWordMask);

        // Handle intermediate words, if any
        for (Integer i = startWordIndex + 1; i < endWordIndex; i++) {
            mWords.Set(i, 0LL);
        }

        // Handle last word
        mWords.Set(endWordIndex, mWords[endWordIndex] & ~lastWordMask);
    }

    RecalculateWordsInUse();
    CheckInvariants();
    return NOERROR;
}

ECode BitSet::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    same = false;
    if (nullptr == obj) {
        return NOERROR;
    }
    IBitSet* intf = IBitSet::Probe(obj);
    if (nullptr == intf) {
        return NOERROR;
    }

    BitSet* other = (BitSet*)intf;
    CheckInvariants();
    other->CheckInvariants();

    if (mWordsInUse != other->mWordsInUse) {
        return NOERROR;
    }

    // Check words in use by both BitSets
    for (Integer i = 0; i < mWordsInUse; i++) {
        if (mWords[i] != other->mWords[i]) {
            return NOERROR;
        }
    }

    same = true;
    return NOERROR;
}

ECode BitSet::Flip()
{
    for (Integer i = 0; i < mWordsInUse; i++) {
        mWords.Set(i, ~mWords[i]);
    }
    RecalculateWordsInUse();
    CheckInvariants();
    return NOERROR;
}

ECode BitSet::Flip(
    /* [in] */ Integer bitIndex)
{
    if (bitIndex < 0) {
        Logger::E("BitSet", "bitIndex < 0: %d", bitIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    Integer wordIndex = WordIndex(bitIndex);
    ExpandTo(wordIndex);

    mWords.Set(wordIndex, mWords[wordIndex] ^ ShiftLeft(1LL, bitIndex));

    RecalculateWordsInUse();
    CheckInvariants();
    return NOERROR;
}

ECode BitSet::Flip(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(CheckRange(fromIndex, toIndex));
    CheckInvariants();

    if (fromIndex == toIndex) {
        return NOERROR;
    }

    Integer startWordIndex = WordIndex(fromIndex);
    Integer endWordIndex = WordIndex(toIndex - 1);
    ExpandTo(endWordIndex);

    Long firstWordMask = ShiftLeft(WORD_MASK, fromIndex);
    Long lastWordMask = LogicalShiftRight(WORD_MASK, -toIndex);
    if (startWordIndex == endWordIndex) {
        // Case 1: One word
        mWords.Set(startWordIndex, mWords[startWordIndex] ^ (firstWordMask & lastWordMask));
    } else {
        // Case 2: Multiple words
        // Handle first word
        mWords.Set(startWordIndex, mWords[startWordIndex] ^ firstWordMask);

        // Handle intermediate words, if any
        for (Integer i = startWordIndex + 1; i < endWordIndex; i++) {
            mWords.Set(i, mWords[i] ^ WORD_MASK);
        }

        // Handle last word
        mWords.Set(endWordIndex, mWords[endWordIndex] ^ lastWordMask);
    }

    RecalculateWordsInUse();
    CheckInvariants();
    return NOERROR;
}

ECode BitSet::Get(
    /* [in] */ Integer bitIndex,
    /* [out] */ Boolean& value)
{
    if (bitIndex < 0) {
        Logger::E("BitSet", "bitIndex < 0: %d", bitIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    CheckInvariants();

    Integer wordIndex = WordIndex(bitIndex);
    value = (mWordsInUse > wordIndex) && ((mWords[wordIndex] & ShiftLeft(1LL, bitIndex)) != 0);
    return NOERROR;
}

ECode BitSet::Get(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IBitSet>& set)
{
    FAIL_RETURN(CheckRange(fromIndex, toIndex));
    CheckInvariants();

    Integer len;
    FAIL_RETURN(Length(len));

    // If no set bits in range return empty bitset
    if (len <= fromIndex || fromIndex == toIndex) {
        FAIL_RETURN(CBitSet::New(0, IID_IBitSet, (IInterface**)&set));
        return NOERROR;
    }

    // An optimization
    if (toIndex > len) {
        toIndex = len;
    }

    AutoPtr<IBitSet> result;
    FAIL_RETURN(CBitSet::New(toIndex - fromIndex, IID_IBitSet, (IInterface**)&result));
    BitSet* bs = (BitSet*)(IBitSet*)result;

    Integer targetWords = WordIndex(toIndex - fromIndex - 1) + 1;
    Integer sourceIndex = WordIndex(fromIndex);
    Boolean wordAligned = BitIndex(fromIndex) == 0;

    // Process all words but the last word
    for (Integer i = 0; i < targetWords - 1; i++, sourceIndex++) {
        bs->mWords.Set(i, wordAligned ? mWords[sourceIndex]
                                      : (LogicalShiftRight(mWords[sourceIndex], fromIndex) |
                                         ShiftLeft(mWords[sourceIndex + 1], -fromIndex)));
    }

    // Process the last word
    Long lastWordMask = LogicalShiftRight(WORD_MASK, -toIndex);
    bs->mWords.Set(targetWords - 1,
                   (BitIndex(toIndex - 1) < BitIndex(fromIndex))
                       ? (LogicalShiftRight(mWords[sourceIndex], fromIndex) |
                          ShiftLeft(mWords[sourceIndex + 1] & lastWordMask, -fromIndex))
                       : LogicalShiftRight(mWords[sourceIndex] & lastWordMask, fromIndex));

    // Set wordsInUse correctly
    bs->mWordsInUse = targetWords;
    bs->RecalculateWordsInUse();
    bs->CheckInvariants();

    set = result;
    return NOERROR;
}

ECode BitSet::GetHashCode(
    /* [out] */ Long& hash)
{
    Long h = 1234;
    for (Integer i = mWordsInUse; --i >= 0;) {
        h ^= mWords[i] * (i + 1);
    }
    hash = (Integer)((h >> 32) ^ h);
    return NOERROR;
}

ECode BitSet::Intersects(
    /* [in] */ IBitSet* set,
    /* [out] */ Boolean& result)
{
    result = false;

    if (nullptr == set) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    BitSet* other = (BitSet*)set;

    for (Integer i = Math::Min(mWordsInUse, other->mWordsInUse) - 1; i >= 0; i--) {
        if ((mWords[i] & other->mWords[i]) != 0) {
            result = true;
            return NOERROR;
        }
    }
    return NOERROR;
}

ECode BitSet::IsEmpty(
    /* [out] */ Boolean& empty)
{
    empty = (mWordsInUse == 0);
    return NOERROR;
}

ECode BitSet::Length(
    /* [out] */ Integer& length)
{
    if (mWordsInUse == 0) {
        length = 0;
        return NOERROR;
    }

    length = BITS_PER_WORD * (mWordsInUse - 1) +
             (BITS_PER_WORD - NumberOfLeadingZeros(mWords[mWordsInUse - 1]));
    return NOERROR;
}

ECode BitSet::NextClearBit(
    /* [in] */ Integer fromIndex,
    /* [out] */ Integer& index)
{
    // Neither spec nor implementation handle bitsets of maximal length.
    if (fromIndex < 0) {
        Logger::E("BitSet", "fromIndex < 0: %d", fromIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer u = WordIndex(fromIndex);
    if (u >= mWordsInUse) {
        index = fromIndex;
        return NOERROR;
    }

    Long word = ~mWords[u] & ShiftLeft(WORD_MASK, fromIndex);

    while (true) {
        if (word != 0) {
            index = (u * BITS_PER_WORD) + NumberOfTrailingZeros(word);
            return NOERROR;
        }
        if (++u == mWordsInUse) {
            index = mWordsInUse * BITS_PER_WORD;
            return NOERROR;
        }
        word = ~mWords[u];
    }
}

ECode BitSet::NextSetBit(
    /* [in] */ Integer fromIndex,
    /* [out] */ Integer& index)
{
    if (fromIndex < 0) {
        Logger::E("BitSet", "fromIndex < 0: %d", fromIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer u = WordIndex(fromIndex);
    if (u >= mWordsInUse) {
        index = -1;
        return NOERROR;
    }

    Long word = mWords[u] & ShiftLeft(WORD_MASK, fromIndex);

    while (true) {
        if (word != 0) {
            index = (u * BITS_PER_WORD) + NumberOfTrailingZeros(word);
            return NOERROR;
        }
        if (++u == mWordsInUse) {
            index = -1;
            return NOERROR;
        }
        word = mWords[u];
    }
}

ECode BitSet::Or(
    /* [in] */ IBitSet* set)
{
    if (nullptr == set) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    BitSet* other = (BitSet*)set;

    Integer wordsInUse = mWordsInUse;
    Boolean sizeChanged = (other->mWordsInUse > wordsInUse);
    if (sizeChanged) {
        EnsureCapacity(other->mWordsInUse);
        mWordsInUse = other->mWordsInUse;
    }

    // Perform logical OR on words in common
    Integer commonWords = Math::Min(wordsInUse, other->mWordsInUse);
    for (Integer i = 0; i < commonWords; i++) {
        mWords.Set(i, mWords[i] | other->mWords[i]);
    }

    // Copy any remaining words
    if (sizeChanged) {
        for (Integer i = commonWords; i < other->mWordsInUse; i++) {
            mWords.Set(i, other->mWords[i]);
        }
    }

    CheckInvariants();
    return NOERROR;
}

ECode BitSet::PreviousClearBit(
    /* [in] */ Integer fromIndex,
    /* [out] */ Integer& index)
{
    if (fromIndex < 0) {
        if (fromIndex == -1) {
            index = -1;
            return NOERROR;
        }
        Logger::E("BitSet", "fromIndex < -1: %d", fromIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer u = WordIndex(fromIndex);
    if (u >= mWordsInUse) {
        index = fromIndex;
        return NOERROR;
    }

    Long word = ~mWords[u] & LogicalShiftRight(WORD_MASK, -(fromIndex + 1));

    while (true) {
        if (word != 0) {
            index = (u + 1) * BITS_PER_WORD - 1 - NumberOfLeadingZeros(word);
            return NOERROR;
        }
        if (u-- == 0) {
            index = -1;
            return NOERROR;
        }
        word = ~mWords[u];
    }
}

ECode BitSet::PreviousSetBit(
    /* [in] */ Integer fromIndex,
    /* [out] */ Integer& index)
{
    if (fromIndex < 0) {
        if (fromIndex == -1) {
            index = -1;
            return NOERROR;
        }
        Logger::E("BitSet", "fromIndex < -1: %d", fromIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Integer u = WordIndex(fromIndex);
    if (u >= mWordsInUse) {
        // What is sought beyond the last word of the set is the last bit
        // that is set in it, which is the one below the length of it; a
        // set that holds nothing has no such bit.
        FAIL_RETURN(Length(index));
        index--;
        return NOERROR;
    }

    Long word = mWords[u] & LogicalShiftRight(WORD_MASK, -(fromIndex + 1));

    while (true) {
        if (word != 0) {
            index = (u + 1) * BITS_PER_WORD - 1 - NumberOfLeadingZeros(word);
            return NOERROR;
        }
        if (u-- == 0) {
            index = -1;
            return NOERROR;
        }
        word = mWords[u];
    }
}

ECode BitSet::Set(
    /* [in] */ Integer bitIndex)
{
    if (bitIndex < 0) {
        Logger::E("BitSet", "bitIndex < 0: %d", bitIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    Integer wordIndex = WordIndex(bitIndex);
    ExpandTo(wordIndex);

    mWords.Set(wordIndex, mWords[wordIndex] | ShiftLeft(1LL, bitIndex));

    CheckInvariants();
    return NOERROR;
}

ECode BitSet::Set(
    /* [in] */ Integer bitIndex,
    /* [in] */ Boolean value)
{
    if (value) {
        return Set(bitIndex);
    }
    return Clear(bitIndex);
}

ECode BitSet::Set(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(CheckRange(fromIndex, toIndex));
    CheckInvariants();

    // If no set bits in range return.
    if (fromIndex == toIndex) {
        return NOERROR;
    }
    Integer startWordIndex = WordIndex(fromIndex);
    Integer endWordIndex = WordIndex(toIndex - 1);
    ExpandTo(endWordIndex);

    Long firstWordMask = ShiftLeft(WORD_MASK, fromIndex);
    Long lastWordMask = LogicalShiftRight(WORD_MASK, -toIndex);
    if (startWordIndex == endWordIndex) {
        // Case 1: One word
        mWords.Set(startWordIndex, mWords[startWordIndex] | (firstWordMask & lastWordMask));
    } else {
        // Case 2: Multiple words
        // Handle first word
        mWords.Set(startWordIndex, mWords[startWordIndex] | firstWordMask);

        // Handle intermediate words, if any
        for (Integer i = startWordIndex + 1; i < endWordIndex; i++) {
            mWords.Set(i, WORD_MASK);
        }

        // Handle last word
        mWords.Set(endWordIndex, mWords[endWordIndex] | lastWordMask);
    }

    CheckInvariants();
    return NOERROR;
}

ECode BitSet::Set(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [in] */ Boolean value)
{
    if (value) {
        return Set(fromIndex, toIndex);
    }
    return Clear(fromIndex, toIndex);
}

ECode BitSet::Size(
    /* [out] */ Integer& size)
{
    size = (Integer)mWords.GetLength() * BITS_PER_WORD;
    return NOERROR;
}

ECode BitSet::ToByteArray(
    /* [out, callee] */ Array<Byte>** bytes)
{
    VALIDATE_NOT_NULL(bytes);

    //
    // The java implementation of this method is not thread safe, and neither
    // is this one.
    //
    Integer n = mWordsInUse;
    if (n == 0) {
        *bytes = new Array<Byte>(Array<Byte>(0));
        return NOERROR;
    }
    Integer len = 8 * (n - 1);
    for (Long x = mWords[n - 1]; x != 0; x = LogicalShiftRight(x, 8)) {
        len++;
    }
    Array<Byte> result(len);
    if (result.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    // Write out the words, in little endian order
    Integer index = 0;
    for (Integer i = 0; i < n - 1; i++) {
        Long x = mWords[i];
        for (Integer j = 0; j < 8; j++) {
            result.Set(index++, (Byte)(x & 0xff));
            x = LogicalShiftRight(x, 8);
        }
    }
    for (Long x = mWords[n - 1]; x != 0; x = LogicalShiftRight(x, 8)) {
        result.Set(index++, (Byte)(x & 0xff));
    }

    *bytes = new Array<Byte>(result);
    return NOERROR;
}

ECode BitSet::ToLongArray(
    /* [out, callee] */ Array<Long>** longs)
{
    VALIDATE_NOT_NULL(longs);

    Array<Long> result;
    Array<Long>* resultHeld = nullptr;
    FAIL_RETURN(Arrays::CopyOf(mWords, mWordsInUse, &resultHeld));
    if (nullptr != resultHeld) {
        result = *resultHeld;
        delete resultHeld;
    }
    *longs = new Array<Long>(result);
    return NOERROR;
}

ECode BitSet::ToString(
    /* [out] */ String& desc)
{
    CheckInvariants();

    Integer numBits = (mWordsInUse > 128) ? 0 : mWordsInUse * BITS_PER_WORD;
    if (mWordsInUse > 128) {
        FAIL_RETURN(Cardinality(numBits));
    }

    AutoPtr<IStringBuilder> b;
    FAIL_RETURN(CStringBuilder::New(6 * numBits + 2, IID_IStringBuilder, (IInterface**)&b));
    FAIL_RETURN(b->Append(U'{'));
    Integer i;
    FAIL_RETURN(NextSetBit(0, i));
    if (i != -1) {
        FAIL_RETURN(b->Append(i));
        while (true) {
            if (++i < 0) {
                break;
            }
            FAIL_RETURN(NextSetBit(i, i));
            if (i < 0) {
                break;
            }

            Integer endOfRun;
            FAIL_RETURN(NextClearBit(i, endOfRun));
            do {
                FAIL_RETURN(b->Append(String(", ")));
                FAIL_RETURN(b->Append(i));
            } while (++i != endOfRun);
        }
    }
    FAIL_RETURN(b->Append(U'}'));
    FAIL_RETURN(b->ToString(desc));
    return NOERROR;
}

ECode BitSet::Xor(
    /* [in] */ IBitSet* set)
{
    if (nullptr == set) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    BitSet* other = (BitSet*)set;

    Integer wordsInUse = mWordsInUse;
    Boolean sizeChanged = (other->mWordsInUse > wordsInUse);
    if (sizeChanged) {
        EnsureCapacity(other->mWordsInUse);
        mWordsInUse = other->mWordsInUse;
    }

    // Perform logical XOR on words in common
    Integer commonWords = Math::Min(wordsInUse, other->mWordsInUse);
    for (Integer i = 0; i < commonWords; i++) {
        mWords.Set(i, mWords[i] ^ other->mWords[i]);
    }

    // Copy any remaining words
    if (sizeChanged) {
        for (Integer i = commonWords; i < other->mWordsInUse; i++) {
            mWords.Set(i, other->mWords[i]);
        }
    }

    RecalculateWordsInUse();
    CheckInvariants();
    return NOERROR;
}

ECode BitSet::ValueOf(
    /* [in] */ const Array<Long>& longs,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    VALIDATE_NOT_NULL(object);

    Integer n = longs.GetLength();
    while ((n > 0) && (longs[n - 1] == 0)) {
        n--;
    }
    AutoPtr<IBitSet> bs;
    FAIL_RETURN(CBitSet::New(IID_IBitSet, (IInterface**)&bs));
    BitSet* result = (BitSet*)(IBitSet*)bs;

    Array<Long> words(n);
    if (words.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < n; i++) {
        words.Set(i, longs[i]);
    }
    result->mWords = words;
    result->mWordsInUse = n;
    result->mSizeIsSticky = false;

    *object = bs;
    REFCOUNT_ADD(*object);
    return NOERROR;
}

ECode BitSet::ValueOf(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    VALIDATE_NOT_NULL(object);

    Integer n = bytes.GetLength();
    while ((n > 0) && (bytes[n - 1] == 0)) {
        n--;
    }
    Array<Long> words((n + 7) / 8);
    for (Integer i = 0; i < n; i++) {
        Integer wordIndex = WordIndex(i);
        Integer shift = (i & BIT_INDEX_MASK) * 8;
        words.Set(wordIndex, words[wordIndex] | ((Long)(bytes[i] & 0xff) << shift));
    }

    return ValueOf(words, iid, object);
}

ECode BitSet::CloneImpl(
    /* [in] */ IBitSet* newObj)
{
    BitSet* bs = (BitSet*)newObj;

    if (!mSizeIsSticky) {
        TrimToSize();
    }

    bs->mWords = mWords.Clone();
    bs->mWordsInUse = mWordsInUse;
    bs->mSizeIsSticky = mSizeIsSticky;
    return NOERROR;
}

Integer BitSet::WordIndex(
    /* [in] */ Integer bitIndex)
{
    // Assert: bitIndex >= 0
    return bitIndex >> ADDRESS_BITS_PER_WORD;
}

Integer BitSet::BitIndex(
    /* [in] */ Integer bitIndex)
{
    return bitIndex & BIT_INDEX_MASK;
}

void BitSet::InitWords(
    /* [in] */ Integer nbits)
{
    mWords = Array<Long>(WordIndex(nbits - 1) + 1);
}

void BitSet::EnsureCapacity(
    /* [in] */ Integer wordsRequired)
{
    if (mWords.GetLength() < wordsRequired) {
        // Allocate larger of doubled size or required size
        Integer request = Math::Max(2 * (Integer)mWords.GetLength(), wordsRequired);
        Array<Long> words;
        Array<Long>* wordsHeld = nullptr;
        Arrays::CopyOf(mWords, request, &wordsHeld);
        if (nullptr != wordsHeld) {
            words = *wordsHeld;
            delete wordsHeld;
        }
        mWords = words;
        mSizeIsSticky = false;
    }
}

void BitSet::ExpandTo(
    /* [in] */ Integer wordIndex)
{
    Integer wordsRequired = wordIndex + 1;
    if (mWordsInUse < wordsRequired) {
        EnsureCapacity(wordsRequired);
        mWordsInUse = wordsRequired;
    }
}

void BitSet::RecalculateWordsInUse()
{
    // Traverse the bitset until a used word is found
    Integer i;
    for (i = mWordsInUse - 1; i >= 0; i--) {
        if (mWords[i] != 0) {
            break;
        }
    }
    mWordsInUse = i + 1;
}

void BitSet::TrimToSize()
{
    if (mWords.GetLength() != mWordsInUse) {
        Array<Long> words;
        Array<Long>* wordsHeld = nullptr;
        Arrays::CopyOf(mWords, mWordsInUse, &wordsHeld);
        if (nullptr != wordsHeld) {
            words = *wordsHeld;
            delete wordsHeld;
        }
        mWords = words;
        mSizeIsSticky = false;
    }
}

void BitSet::CheckInvariants()
{
    //
    // The java implementation asserts the following invariants here. Every
    // algorithm above keeps them, so nothing has to be done in the release
    // build.
    //
    //  - mWordsInUse == 0 || mWords[mWordsInUse - 1] != 0
    //  - mWordsInUse >= 0 && mWordsInUse <= mWords.length
    //  - mWordsInUse == mWords.length || mWords[mWordsInUse] == 0
    //
}

ECode BitSet::CheckRange(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    if (fromIndex < 0) {
        Logger::E("BitSet", "fromIndex < 0: %d", fromIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (toIndex < 0) {
        Logger::E("BitSet", "toIndex < 0: %d", toIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (fromIndex > toIndex) {
        Logger::E("BitSet", "fromIndex: %d > toIndex: %d", fromIndex, toIndex);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

Integer BitSet::NumberOfTrailingZeros(
    /* [in] */ Long value)
{
    if (value == 0) {
        return 64;
    }
    return __builtin_ctzll((unsigned long long)value);
}

Integer BitSet::NumberOfLeadingZeros(
    /* [in] */ Long value)
{
    if (value == 0) {
        return 64;
    }
    return __builtin_clzll((unsigned long long)value);
}

Integer BitSet::BitCount(
    /* [in] */ Long value)
{
    return __builtin_popcountll((unsigned long long)value);
}

Long BitSet::LogicalShiftRight(
    /* [in] */ Long value,
    /* [in] */ Integer count)
{
    return (Long)((unsigned long long)value >> (count & BIT_INDEX_MASK));
}

Long BitSet::ShiftLeft(
    /* [in] */ Long value,
    /* [in] */ Integer count)
{
    return (Long)((unsigned long long)value << (count & BIT_INDEX_MASK));
}

}  // namespace util
}  // namespace como
