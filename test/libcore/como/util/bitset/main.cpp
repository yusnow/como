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

#include "como/core/CoreUtils.h"
#include "como.util.CBitSet.h"
#include "como.util.IBitSet.h"
#include <gtest/gtest.h>

using namespace como;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::CoreUtils;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::util::CBitSet;
using como::util::IBitSet;
using como::util::IID_IBitSet;

static AutoPtr<IBitSet> NewBitSet(Integer nbits = 0)
{
    AutoPtr<IBitSet> set;
    CBitSet::New(nbits, IID_IBitSet, (IInterface**)&set);
    return set;
}

static void SetBits(IBitSet* set, const Integer* bits, Integer count)
{
    for (Integer i = 0;  i < count;  i++) {
        set->Set(bits[i]);
    }
}

static String TextOf(IBitSet* set)
{
    String text;
    set->ToString(text);
    return text;
}

TEST(BitSetTest, TestEmptyBitSet)
{
    AutoPtr<IBitSet> set = NewBitSet();
    ASSERT_TRUE(set != nullptr);

    Boolean empty;
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);

    Integer size;
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_EQ(0, size);

    Integer length;
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(0, length);

    Integer cardinality;
    EXPECT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_EQ(0, cardinality);

    Boolean value;
    EXPECT_EQ(NOERROR, set->Get(0, value));
    EXPECT_FALSE(value);

    EXPECT_STREQ("{}", TextOf(set).string());
}

TEST(BitSetTest, TestSetGetClearFlip)
{
    AutoPtr<IBitSet> set = NewBitSet();

    EXPECT_EQ(NOERROR, set->Set(1));
    EXPECT_EQ(NOERROR, set->Set(3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(-1));

    Boolean value;
    set->Get(0, value); EXPECT_FALSE(value);
    set->Get(1, value); EXPECT_TRUE(value);
    set->Get(2, value); EXPECT_FALSE(value);
    set->Get(3, value); EXPECT_TRUE(value);

    Integer size;
    set->Size(size); EXPECT_EQ(64, size);

    Integer length;
    set->Length(length); EXPECT_EQ(4, length);

    Integer cardinality;
    set->Cardinality(cardinality); EXPECT_EQ(2, cardinality);

    EXPECT_STREQ("{1, 3}", TextOf(set).string());

    // Set(bitIndex, value) sets or clears one bit
    set->Set(3, false);
    set->Get(3, value); EXPECT_FALSE(value);
    set->Set(3, true);
    set->Get(3, value); EXPECT_TRUE(value);

    // Flip(bitIndex) toggles one bit
    set->Flip(3);
    set->Get(3, value); EXPECT_FALSE(value);
    set->Flip(3);
    set->Get(3, value); EXPECT_TRUE(value);

    // Flip() toggles every bit of the words in use, not only the bits
    // below Length()
    set->Flip();
    set->Get(0, value); EXPECT_TRUE(value);
    set->Get(1, value); EXPECT_FALSE(value);
    set->Get(2, value); EXPECT_TRUE(value);
    set->Get(3, value); EXPECT_FALSE(value);
    set->Get(63, value); EXPECT_TRUE(value);
    set->Length(length); EXPECT_EQ(64, length);
    set->Cardinality(cardinality); EXPECT_EQ(62, cardinality);

    // Clear(bitIndex) clears one bit, also outside the size
    set->Set(5);
    set->Clear(5);
    set->Get(5, value); EXPECT_FALSE(value);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Clear(-1));
    EXPECT_EQ(NOERROR, set->Clear(1000));

    // Clear() empties the bit set
    EXPECT_EQ(NOERROR, set->Clear());
    Boolean empty;
    set->IsEmpty(empty); EXPECT_TRUE(empty);
    // The words in use are zeroed, but they are not released, as in
    // java.util.BitSet
    set->Size(size); EXPECT_EQ(64, size);
    set->Length(length); EXPECT_EQ(0, length);
    set->Cardinality(cardinality); EXPECT_EQ(0, cardinality);
    EXPECT_STREQ("{}", TextOf(set).string());
}

TEST(BitSetTest, TestBitScanning)
{
    AutoPtr<IBitSet> set = NewBitSet();
    Integer bits[] = { 1, 3, 64 };
    SetBits(set, bits, 3);

    Integer index;
    EXPECT_EQ(NOERROR, set->NextSetBit(0, index)); EXPECT_EQ(1, index);
    set->NextSetBit(1, index); EXPECT_EQ(1, index);
    set->NextSetBit(2, index); EXPECT_EQ(3, index);
    set->NextSetBit(4, index); EXPECT_EQ(64, index);
    set->NextSetBit(65, index); EXPECT_EQ(-1, index);

    set->NextClearBit(0, index); EXPECT_EQ(0, index);
    set->NextClearBit(1, index); EXPECT_EQ(2, index);
    set->NextClearBit(3, index); EXPECT_EQ(4, index);
    set->NextClearBit(64, index); EXPECT_EQ(65, index);

    set->PreviousSetBit(64, index); EXPECT_EQ(64, index);
    set->PreviousSetBit(63, index); EXPECT_EQ(3, index);
    set->PreviousSetBit(3, index); EXPECT_EQ(3, index);
    set->PreviousSetBit(2, index); EXPECT_EQ(1, index);
    set->PreviousSetBit(1, index); EXPECT_EQ(1, index);
    set->PreviousSetBit(0, index); EXPECT_EQ(-1, index);

    set->PreviousClearBit(2, index); EXPECT_EQ(2, index);
    set->PreviousClearBit(3, index); EXPECT_EQ(2, index);
    set->PreviousClearBit(63, index); EXPECT_EQ(63, index);
    set->PreviousClearBit(64, index); EXPECT_EQ(63, index);
}

TEST(BitSetTest, TestLogicalOperations)
{
    AutoPtr<IBitSet> left = NewBitSet();
    AutoPtr<IBitSet> right = NewBitSet();
    Integer leftBits[] = { 1, 3, 5 };
    Integer rightBits[] = { 3, 4 };
    SetBits(left, leftBits, 3);
    SetBits(right, rightBits, 2);

    EXPECT_STREQ("{1, 3, 5}", TextOf(left).string());
    EXPECT_STREQ("{3, 4}", TextOf(right).string());

    AutoPtr<IBitSet> result = IBitSet::Probe(CoreUtils::Clone(left, IID_IBitSet));
    ASSERT_TRUE(result != nullptr);
    EXPECT_EQ(NOERROR, result->And(right));
    EXPECT_STREQ("{3}", TextOf(result).string());

    result = IBitSet::Probe(CoreUtils::Clone(left, IID_IBitSet));
    EXPECT_EQ(NOERROR, result->Or(right));
    EXPECT_STREQ("{1, 3, 4, 5}", TextOf(result).string());

    result = IBitSet::Probe(CoreUtils::Clone(left, IID_IBitSet));
    EXPECT_EQ(NOERROR, result->Xor(right));
    EXPECT_STREQ("{1, 4, 5}", TextOf(result).string());

    result = IBitSet::Probe(CoreUtils::Clone(left, IID_IBitSet));
    EXPECT_EQ(NOERROR, result->AndNot(right));
    EXPECT_STREQ("{1, 5}", TextOf(result).string());

    // The operands are left untouched
    EXPECT_STREQ("{1, 3, 5}", TextOf(left).string());
    EXPECT_STREQ("{3, 4}", TextOf(right).string());

    Boolean intersects;
    EXPECT_EQ(NOERROR, left->Intersects(right, intersects));
    EXPECT_TRUE(intersects);

    AutoPtr<IBitSet> other = NewBitSet();
    other->Set(10);
    left->Intersects(other, intersects);
    EXPECT_FALSE(intersects);
}

TEST(BitSetTest, TestRangeOperations)
{
    AutoPtr<IBitSet> set = NewBitSet();

    EXPECT_EQ(NOERROR, set->Set(10, 20));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(20, 10));

    Integer cardinality;
    set->Cardinality(cardinality); EXPECT_EQ(10, cardinality);

    Integer length;
    set->Length(length); EXPECT_EQ(20, length);

    AutoPtr<IBitSet> subset;
    EXPECT_EQ(NOERROR, set->Get(10, 20, subset));
    ASSERT_TRUE(subset != nullptr);
    subset->Cardinality(cardinality); EXPECT_EQ(10, cardinality);
    subset->Length(length); EXPECT_EQ(10, length);
    EXPECT_STREQ("{0, 1, 2, 3, 4, 5, 6, 7, 8, 9}", TextOf(subset).string());

    Boolean value;
    set->Get(9, value); EXPECT_FALSE(value);
    set->Get(10, value); EXPECT_TRUE(value);
    set->Get(19, value); EXPECT_TRUE(value);
    set->Get(20, value); EXPECT_FALSE(value);

    // Set(fromIndex, toIndex, false) clears a half-open range of bits
    EXPECT_EQ(NOERROR, set->Set(5, 15, false));
    set->Get(14, value); EXPECT_FALSE(value);
    set->Get(15, value); EXPECT_TRUE(value);
    set->Cardinality(cardinality); EXPECT_EQ(5, cardinality);

    // Clear(fromIndex, toIndex) clears a half-open range of bits
    EXPECT_EQ(NOERROR, set->Clear(17, 20));
    set->Get(16, value); EXPECT_TRUE(value);
    set->Get(17, value); EXPECT_FALSE(value);
    set->Cardinality(cardinality); EXPECT_EQ(2, cardinality);

    // Flip(fromIndex, toIndex) flips a half-open range of bits
    EXPECT_EQ(NOERROR, set->Flip(0, 5));
    set->Cardinality(cardinality); EXPECT_EQ(7, cardinality);
    set->Get(0, value); EXPECT_TRUE(value);
    set->Get(4, value); EXPECT_TRUE(value);
    set->Get(5, value); EXPECT_FALSE(value);
    set->Length(length); EXPECT_EQ(17, length);
}

TEST(BitSetTest, TestConversions)
{
    AutoPtr<IBitSet> set = NewBitSet();
    set->Set(1);
    set->Set(3);

    Array<Long> longs;
    Array<Long>* longsHeld = nullptr;
    EXPECT_EQ(NOERROR, set->ToLongArray(&longsHeld));
    if (nullptr != longsHeld) { longs = *longsHeld; delete longsHeld; }
    ASSERT_EQ(1, longs.GetLength());
    EXPECT_EQ(10LL, longs[0]);

    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    EXPECT_EQ(NOERROR, set->ToByteArray(&bytesHeld));
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    ASSERT_EQ(1, bytes.GetLength());
    EXPECT_EQ(10, bytes[0]);

    // An empty bit set has neither whole words nor bytes
    AutoPtr<IBitSet> empty = NewBitSet();
    empty->ToLongArray(&longsHeld);
    if (nullptr != longsHeld) { longs = *longsHeld; delete longsHeld; }
    EXPECT_EQ(0, longs.GetLength());
    empty->ToByteArray(&bytesHeld);
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    EXPECT_EQ(0, bytes.GetLength());

    AutoPtr<IBitSet> full = NewBitSet();
    full->Set(0, 64);
    full->ToLongArray(&longsHeld);
    if (nullptr != longsHeld) { longs = *longsHeld; delete longsHeld; }
    ASSERT_EQ(1, longs.GetLength());
    EXPECT_EQ(-1LL, longs[0]);
    full->ToByteArray(&bytesHeld);
    if (nullptr != bytesHeld) { bytes = *bytesHeld; delete bytesHeld; }
    ASSERT_EQ(8, bytes.GetLength());
    for (Integer i = 0;  i < 8;  i++) {
        EXPECT_EQ((Byte)0xff, bytes[i]);
    }
}

TEST(BitSetTest, TestEqualsHashCodeAndClone)
{
    AutoPtr<IBitSet> set = NewBitSet();
    set->Set(1);
    set->Set(3);

    // The capacity does not take part in the comparison
    AutoPtr<IBitSet> other = NewBitSet(1000);
    other->Set(1);
    other->Set(3);

    Boolean same;
    EXPECT_EQ(NOERROR, set->Equals(other, same)); EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, other->Equals(set, same)); EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, set->Equals(nullptr, same)); EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, set->Equals(CoreUtils::Box(1), same)); EXPECT_FALSE(same);

    Long hash;
    EXPECT_EQ(NOERROR, set->GetHashCode(hash));
    EXPECT_EQ(1240, hash);
    Long otherHash;
    other->GetHashCode(otherHash);
    EXPECT_EQ(hash, otherHash);

    other->Set(5);
    set->Equals(other, same); EXPECT_FALSE(same);

    AutoPtr<IBitSet> clone = IBitSet::Probe(CoreUtils::Clone(set, IID_IBitSet));
    ASSERT_TRUE(clone != nullptr);
    clone->Equals(set, same); EXPECT_TRUE(same);
    clone->GetHashCode(otherHash); EXPECT_EQ(hash, otherHash);
    EXPECT_STREQ("{1, 3}", TextOf(clone).string());

    // The clone owns its own words
    clone->Set(63);
    clone->Equals(set, same); EXPECT_FALSE(same);
    Boolean value;
    set->Get(63, value); EXPECT_FALSE(value);
}


/**
 * A place that is not one of the set is not one that is answered for, nor
 * one that is set, nor one that is dropped, nor one that is turned over:
 * the set is told about it rather than answering as if it were one.
 */
TEST(BitSetTest, TestAPlaceThatIsNotInTheSet)
{
    AutoPtr<IBitSet> set = NewBitSet();
    ASSERT_TRUE(set != nullptr);

    Boolean value = true;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Get(-1, value));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(-1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(-1, true));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Clear(-1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Flip(-1));

    Integer index = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->NextSetBit(-1, index));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->NextClearBit(-1, index));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->PreviousSetBit(-2, index));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            set->PreviousClearBit(-2, index));

    AutoPtr<IBitSet> part;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Get(-1, 5, part));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(-1, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(-1, 5, true));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Clear(-1, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Flip(-1, 5));

    // A run of bits that ends before it starts is not a run at all.
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(5, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(5, 3, true));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Clear(5, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Flip(5, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Get(5, 3, part));
}

/**
 * The set grows room for itself as bits are set in it, and the length of
 * it is the place above the highest bit that is set: the room it has made
 * is more than that, and it is kept when everything is dropped out of it.
 */
TEST(BitSetTest, TestTheSetGrowsAsBitsAreSet)
{
    AutoPtr<IBitSet> set = NewBitSet(64);
    ASSERT_TRUE(set != nullptr);

    Integer size = -1;
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_EQ(64, size);

    Integer length = -1;
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(0, length);

    Integer cardinality = -1;
    EXPECT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_EQ(0, cardinality);

    Boolean empty = false;
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // A bit far beyond the room the set made for itself is set in it, and
    // the set grows room for it.
    EXPECT_EQ(NOERROR, set->Set(100));
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_GE(size, 128);
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(101, length);
    EXPECT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_EQ(1, cardinality);
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_FALSE(empty);

    // A bit that is not set in it is answered with a no rather than with
    // an error, however far beyond the set it is asked for.
    Boolean value = true;
    EXPECT_EQ(NOERROR, set->Get(1000, value));
    EXPECT_FALSE(value);
    EXPECT_EQ(NOERROR, set->Get(100, value));
    EXPECT_TRUE(value);

    // Everything is dropped out of it at once, and the set is empty
    // again, though the room it made for itself is kept.
    EXPECT_EQ(NOERROR, set->Clear());
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_EQ(0, cardinality);
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(0, length);
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_GE(size, 128);
}

/**
 * What is sought beyond either end of the set is answered for: the last
 * bit that is set, when what is sought is the one nearest the end of it,
 * and nothing at all, when it is the one nearest the start of it.
 */
TEST(BitSetTest, TestWhatIsSoughtBeyondEitherEnd)
{
    AutoPtr<IBitSet> set = NewBitSet();
    ASSERT_TRUE(set != nullptr);
    Integer bits[] = { 1, 3 };
    SetBits(set, bits, 2);

    // What is sought beyond the end of the set is the last bit that is
    // set in it, and nothing is set beyond it.
    Integer index = -2;
    EXPECT_EQ(NOERROR, set->PreviousSetBit(100, index));
    EXPECT_EQ(3, index);
    EXPECT_EQ(NOERROR, set->NextSetBit(100, index));
    EXPECT_EQ(-1, index);

    // Every bit beyond the end of the set is one that is not set: the one
    // that is asked for is the one that is answered for.
    EXPECT_EQ(NOERROR, set->NextClearBit(100, index));
    EXPECT_EQ(100, index);
    EXPECT_EQ(NOERROR, set->PreviousClearBit(100, index));
    EXPECT_EQ(100, index);

    // Seeking back from before the start of the set is answered with
    // nothing, and it is not an error to do.
    EXPECT_EQ(NOERROR, set->PreviousSetBit(-1, index));
    EXPECT_EQ(-1, index);
    EXPECT_EQ(NOERROR, set->PreviousClearBit(-1, index));
    EXPECT_EQ(-1, index);
}

/**
 * The whole of the set is turned over at once: what was set in it is not,
 * and what was not is; turning it over again is back where it started.
 */
TEST(BitSetTest, TestTheWholeSetIsTurnedOver)
{
    AutoPtr<IBitSet> set = NewBitSet();
    ASSERT_TRUE(set != nullptr);
    set->Set(0);
    set->Set(2);

    EXPECT_EQ(NOERROR, set->Flip());

    Boolean value = true;
    EXPECT_EQ(NOERROR, set->Get(0, value));
    EXPECT_FALSE(value);
    EXPECT_EQ(NOERROR, set->Get(1, value));
    EXPECT_TRUE(value);
    EXPECT_EQ(NOERROR, set->Get(2, value));
    EXPECT_FALSE(value);

    Integer cardinality = -1;
    EXPECT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_EQ(62, cardinality);

    // Turning it over again is back where it started.
    EXPECT_EQ(NOERROR, set->Flip());
    EXPECT_STREQ("{0, 2}", TextOf(set).string());
    Integer length = -1;
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(3, length);
}

/**
 * A run of the set is handed out as a set of its own, and a run of it that
 * holds no bit that is set is handed out as a set of none.
 */
TEST(BitSetTest, TestARunOfTheSetIsHandedOutAsASetOfItsOwn)
{
    AutoPtr<IBitSet> set = NewBitSet();
    ASSERT_TRUE(set != nullptr);
    Integer bits[] = { 0, 2, 9 };
    SetBits(set, bits, 3);

    AutoPtr<IBitSet> part;
    EXPECT_EQ(NOERROR, set->Get(0, 3, part));
    ASSERT_TRUE(part != nullptr);
    EXPECT_STREQ("{0, 2}", TextOf(part).string());

    Integer length = -1;
    EXPECT_EQ(NOERROR, part->Length(length));
    EXPECT_EQ(3, length);

    // A run of no bits at all is a set of none.
    EXPECT_EQ(NOERROR, set->Get(4, 4, part));
    ASSERT_TRUE(part != nullptr);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, part->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // A run beyond the end of the set is a set of none too.
    EXPECT_EQ(NOERROR, set->Get(100, 200, part));
    ASSERT_TRUE(part != nullptr);
    EXPECT_EQ(NOERROR, part->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // What is taken out of the run is not taken out of the set it came
    // from.
    EXPECT_EQ(NOERROR, set->Get(8, 10, part));
    ASSERT_TRUE(part != nullptr);
    EXPECT_STREQ("{1}", TextOf(part).string());
    EXPECT_EQ(NOERROR, part->Clear(1));
    Boolean value = true;
    EXPECT_EQ(NOERROR, set->Get(9, value));
    EXPECT_TRUE(value);
}

/**
 * The set holds thousands of bits, and every one of them is answered for,
 * walked over in order and dropped out again.
 */
TEST(BitSetTest, TestTheSetHoldsThousandsOfBits)
{
    const Integer count = 10000;
    AutoPtr<IBitSet> set = NewBitSet();
    ASSERT_TRUE(set != nullptr);

    Integer setCount = 0;
    for (Integer i = 0;  i < count;  i += 3) {
        EXPECT_EQ(NOERROR, set->Set(i));
        setCount++;
    }

    Integer cardinality = -1;
    EXPECT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_EQ(setCount, cardinality);

    Integer length = -1;
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(count, length);

    // The walk of the set is over the bits that are set in it, one after
    // another and in order.
    Integer index = 0;
    Integer walked = 0;
    while (true) {
        EXPECT_EQ(NOERROR, set->NextSetBit(index, index));
        if (index < 0) {
            break;
        }
        EXPECT_EQ(0, index % 3) << "a bit that was not set is walked";
        EXPECT_GE(index, walked * 3) << "the walk is not in order";
        walked++;
        index++;
    }
    EXPECT_EQ(setCount, walked);

    // Everything is dropped out of the whole of it at once, and the set
    // is empty again.
    EXPECT_EQ(NOERROR, set->Clear(0, count));
    EXPECT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_EQ(0, cardinality);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);
}


TEST(BitSetTest, NothingHandedOverInsteadOfASetIsRefusedAndNotRead)
{
    AutoPtr<IBitSet> set = NewBitSet(64);
    ASSERT_NE(nullptr, set.Get());
    set->Set(3);

    /**
     * What every one of these does with the other set is to read it, and
     * there is no answer that means "there was no other set": reading one
     * that is not there is not refused by anybody.
     */
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, set->And(nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, set->Or(nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, set->Xor(nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, set->AndNot(nullptr));

    Boolean intersects = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              set->Intersects(nullptr, intersects));
    EXPECT_FALSE(intersects);

    /**
     * Refused, and nothing else: whatever was in this one is still in it.
     */
    Boolean isset;
    EXPECT_EQ(NOERROR, set->Get(3, isset));
    EXPECT_TRUE(isset);
    Integer cardinality;
    EXPECT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_EQ(1, cardinality);
}


//-------------------------------------------------------------------------
// A range that begins where it ends. harmony-tests BitSetTest.test_111478
// pins this down: the range methods take the first place and leave out the
// second, so a range with nothing in it leaves the set alone - it does not
// touch the bit at either end.
//-------------------------------------------------------------------------

TEST(BitSetTest, ARangeThatBeginsWhereItEnds)
{
    Integer bits[] = { 0, 3, 5, 7 };
    AutoPtr<IBitSet> set = NewBitSet(8);
    SetBits(set, bits, 4);

    Boolean value;
    EXPECT_EQ(NOERROR, set->Flip(0, 0));
    ASSERT_EQ(NOERROR, set->Get(0, value));
    EXPECT_TRUE(value) << "flip(0, 0) must leave bit 0 alone";

    AutoPtr<IBitSet> nothing;
    ASSERT_EQ(NOERROR, set->Get(2, 2, nothing));
    ASSERT_TRUE(nothing != nullptr);
    Integer cardinality;
    ASSERT_EQ(NOERROR, nothing->Cardinality(cardinality));
    EXPECT_EQ(0, cardinality) << "get(2, 2) is a set with nothing in it";

    EXPECT_EQ(NOERROR, set->Set(10, 10));
    ASSERT_EQ(NOERROR, set->Get(10, value));
    EXPECT_FALSE(value) << "set(10, 10) must not set bit 10";

    EXPECT_EQ(NOERROR, set->Clear(3, 3));
    ASSERT_EQ(NOERROR, set->Get(3, value));
    EXPECT_TRUE(value) << "clear(3, 3) must leave bit 3 alone";
}

//-------------------------------------------------------------------------
// nextSetBit and nextClearBit on a set that is being filled and emptied one
// place at a time. harmony-tests BitSetTest.test_31036_set and
// test_31036_clear: each one walks the set from the start and expects the
// next place it finds to be the one it has not dealt with yet.
//-------------------------------------------------------------------------

TEST(BitSetTest, NextSetBitFollowsASetAsItIsEmptied)
{
    AutoPtr<IBitSet> set = NewBitSet(500);
    ASSERT_EQ(NOERROR, set->Set(0, 511));

    for (Integer i = 0; i < 500; ++i) {
        Integer next;
        ASSERT_EQ(NOERROR, set->NextSetBit(0, next)) << "nextSetBit at " << i;
        EXPECT_EQ(i, next) << "nextSetBit at " << i;
        ASSERT_EQ(NOERROR, set->Clear(i)) << "clear at " << i;
    }
}

TEST(BitSetTest, NextClearBitFollowsASetAsItIsFilled)
{
    AutoPtr<IBitSet> set = NewBitSet(500);

    for (Integer i = 0; i < 500; ++i) {
        Integer next;
        ASSERT_EQ(NOERROR, set->NextClearBit(0, next)) << "nextClearBit at " << i;
        EXPECT_EQ(i, next) << "nextClearBit at " << i;
        ASSERT_EQ(NOERROR, set->Set(i)) << "set at " << i;
    }
}


//--------------------------------------------------------------------------
// The cases below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/BitSetTest.java
//
// test_toString, test_hashCode, test_getII, test_flipII, test_and, test_or,
// test_xor, test_andNot, test_intersectsLjava_util_BitSet, test_length,
// test_size, test_toByteArray, test_setIZ, test_setIIZ, and Java's
// toLongArray, which that file does not carry.
//
// Every string and number below was read off a JDK on this machine rather
// than worked out by hand. One thing to be careful of: the sets here are
// built the way COMO's NewBitSet() builds them, i.e. java.util.BitSet's
// BitSet(0), whose size is 0 until a bit is set - not BitSet(), which is
// born holding room for 64 bits.
//--------------------------------------------------------------------------

/** A set holding the bits named, built the way the other cases build one. */
static AutoPtr<IBitSet> BitSetOf(
    /* [in] */ const Integer* bits,
    /* [in] */ Integer count)
{
    AutoPtr<IBitSet> set = NewBitSet();
    SetBits(set, bits, count);
    return set;
}

TEST(BitSetTest, WhatTheSetSaysOfItself)
{
    Integer five[] = {0, 1, 2, 3, 4};
    AutoPtr<IBitSet> set = BitSetOf(five, 5);
    EXPECT_STREQ("{0, 1, 2, 3, 4}", TextOf(set).string());

    Integer odd[] = {1, 3, 5};
    AutoPtr<IBitSet> odds = BitSetOf(odd, 3);
    EXPECT_STREQ("{1, 3, 5}", TextOf(odds).string());

    Integer one[] = {64};
    AutoPtr<IBitSet> far = BitSetOf(one, 1);
    EXPECT_STREQ("{64}", TextOf(far).string());

    // One bit in each of three words.
    Integer spread[] = {0, 64, 128};
    AutoPtr<IBitSet> wide = BitSetOf(spread, 3);
    EXPECT_STREQ("{0, 64, 128}", TextOf(wide).string());
}

/**
 * java/util/BitSet.java: the hash starts at 1234 and takes in every word
 * it has room for, the i'th of them multiplied by i+1 - a word that is
 * never used still takes part, which is why the hash of a set is not the
 * hash of the bits in it.
 */
TEST(BitSetTest, HowASetIsHashed)
{
    Integer five[] = {0, 1, 2, 3, 4};
    AutoPtr<IBitSet> set = BitSetOf(five, 5);
    Long hash;
    EXPECT_EQ(NOERROR, set->GetHashCode(hash));
    EXPECT_EQ(1229, hash);

    Integer one[] = {64};
    AutoPtr<IBitSet> far = BitSetOf(one, 1);
    EXPECT_EQ(NOERROR, far->GetHashCode(hash));
    EXPECT_EQ(1232, hash);

    Integer spread[] = {0, 64, 128};
    AutoPtr<IBitSet> wide = BitSetOf(spread, 3);
    EXPECT_EQ(NOERROR, wide->GetHashCode(hash));
    EXPECT_EQ(1234, hash);
}

/**
 * Android BitSetTest.test_getII.
 *
 * A run of the set asked for between two places is handed back as a set of
 * its own, moved down so that it begins at 0; a run that is asked for
 * beyond the end of it comes back empty, and so does a run that begins
 * where it ends.
 */
TEST(BitSetTest, ARunOfTheSetAskedForIsGivenBackAtItsBeginning)
{
    AutoPtr<IBitSet> set = NewBitSet();
    EXPECT_EQ(NOERROR, set->Set(0, 10));

    AutoPtr<IBitSet> middle;
    EXPECT_EQ(NOERROR, set->Get(2, 5, middle));
    ASSERT_NE(nullptr, middle.Get());
    EXPECT_STREQ("{0, 1, 2}", TextOf(middle).string());

    AutoPtr<IBitSet> nothing;
    EXPECT_EQ(NOERROR, set->Get(2, 2, nothing));
    ASSERT_NE(nullptr, nothing.Get());
    EXPECT_STREQ("{}", TextOf(nothing).string());

    AutoPtr<IBitSet> beyond;
    EXPECT_EQ(NOERROR, set->Get(20, 25, beyond));
    ASSERT_NE(nullptr, beyond.Get());
    EXPECT_STREQ("{}", TextOf(beyond).string());

    // Asked for more than there is: what there is, and no more.
    AutoPtr<IBitSet> overrun;
    EXPECT_EQ(NOERROR, set->Get(5, 15, overrun));
    ASSERT_NE(nullptr, overrun.Get());
    EXPECT_STREQ("{0, 1, 2, 3, 4}", TextOf(overrun).string());
}

/**
 * Android BitSetTest.test_flipII.
 *
 * Turning a run over sets what was not set and clears what was: an empty
 * set comes out of it holding the run, and the run that was there comes
 * out of it empty.
 */
TEST(BitSetTest, ASetTurnedOverBetweenTwoPlaces)
{
    AutoPtr<IBitSet> set = NewBitSet();
    EXPECT_EQ(NOERROR, set->Flip(1, 4));
    EXPECT_STREQ("{1, 2, 3}", TextOf(set).string());
    Integer length;
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(4, length);
    Integer size;
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_EQ(64, size);

    EXPECT_EQ(NOERROR, set->Flip(1, 4));
    EXPECT_STREQ("{}", TextOf(set).string());
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(0, length);
}

/**
 * Android BitSetTest.test_and / test_or / test_xor / test_andNot.
 *
 * The four of them are asked of two sets of one word each, and what comes
 * out does not depend on how much room either of them has.
 */
TEST(BitSetTest, WhatTwoSetsHaveInCommonAndWhatTheyDoNot)
{
    Integer a[] = {0, 1, 2};
    Integer b[] = {1, 3};
    AutoPtr<IBitSet> left = BitSetOf(a, 3);
    AutoPtr<IBitSet> right = BitSetOf(b, 2);

    AutoPtr<IBitSet> both = BitSetOf(a, 3);
    EXPECT_EQ(NOERROR, both->And(right));
    EXPECT_STREQ("{1}", TextOf(both).string());
    Integer length;
    EXPECT_EQ(NOERROR, both->Length(length));
    EXPECT_EQ(2, length);
    Integer size;
    EXPECT_EQ(NOERROR, both->Size(size));
    EXPECT_EQ(64, size);

    AutoPtr<IBitSet> either = BitSetOf(a, 3);
    EXPECT_EQ(NOERROR, either->Or(right));
    EXPECT_STREQ("{0, 1, 2, 3}", TextOf(either).string());

    AutoPtr<IBitSet> oneOrTheOther = BitSetOf(a, 3);
    EXPECT_EQ(NOERROR, oneOrTheOther->Xor(right));
    EXPECT_STREQ("{0, 2, 3}", TextOf(oneOrTheOther).string());

    AutoPtr<IBitSet> onlyLeft = BitSetOf(a, 3);
    EXPECT_EQ(NOERROR, onlyLeft->AndNot(right));
    EXPECT_STREQ("{0, 2}", TextOf(onlyLeft).string());
    EXPECT_EQ(NOERROR, onlyLeft->Length(length));
    EXPECT_EQ(3, length);
    EXPECT_EQ(NOERROR, onlyLeft->Size(size));
    EXPECT_EQ(64, size);
}

/**
 * Android BitSetTest.test_intersectsLjava_util_BitSet.
 *
 * Whether the two of them share so much as one bit. A set that holds
 * nothing shares nothing, whoever it is asked about.
 */
TEST(BitSetTest, WhetherTwoSetsShareABit)
{
    Integer a[] = {0, 1, 2};
    Integer b[] = {1, 3};
    AutoPtr<IBitSet> left = BitSetOf(a, 3);
    AutoPtr<IBitSet> right = BitSetOf(b, 2);

    Boolean intersects;
    EXPECT_EQ(NOERROR, left->Intersects(right, intersects));
    EXPECT_TRUE(intersects);

    Integer c[] = {0};
    AutoPtr<IBitSet> low = BitSetOf(c, 1);
    EXPECT_EQ(NOERROR, low->Intersects(right, intersects));
    EXPECT_FALSE(intersects);

    AutoPtr<IBitSet> empty = NewBitSet();
    EXPECT_EQ(NOERROR, empty->Intersects(right, intersects));
    EXPECT_FALSE(intersects);
}

/**
 * Android BitSetTest.test_length / test_size.
 *
 * How long a set is asked of the highest bit set in it - 0 when there is
 * none - and how much room it is given never shrinks back.
 */
TEST(BitSetTest, HowLongTheSetIsAndHowMuchRoomItHas)
{
    AutoPtr<IBitSet> set = NewBitSet();
    EXPECT_EQ(NOERROR, set->Set(10));
    EXPECT_EQ(NOERROR, set->Clear(10));

    Integer length, size;
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(0, length);
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_EQ(64, size);

    // The highest bit set is in the first word, but the set was given a
    // second word while the higher bit was there, and keeps it.
    AutoPtr<IBitSet> wide = NewBitSet();
    EXPECT_EQ(NOERROR, wide->Set(63));
    EXPECT_EQ(NOERROR, wide->Set(64));
    EXPECT_EQ(NOERROR, wide->Clear(64));
    EXPECT_EQ(NOERROR, wide->Length(length));
    EXPECT_EQ(64, length);
    EXPECT_EQ(NOERROR, wide->Size(size));
    EXPECT_EQ(128, size);
    EXPECT_STREQ("{63}", TextOf(wide).string());
}

/**
 * Android BitSetTest.test_toByteArray, and Java's toLongArray beside it:
 * the bytes of a set are its words written out lowest byte first, and no
 * more of them than the set needs - a set whose highest bit is in its
 * second word is nine bytes long, all but the last of them zero.
 */
TEST(BitSetTest, ASetWrittenOutAsBytesAndAsLongs)
{
    Integer low[] = {0, 7, 8};
    AutoPtr<IBitSet> set = BitSetOf(low, 3);

    Array<Byte> bytes;
    Array<Byte>* bytesHeld = nullptr;
    EXPECT_EQ(NOERROR, set->ToByteArray(&bytesHeld));
    if (nullptr != bytesHeld) {
        bytes = *bytesHeld;
        delete bytesHeld;
    }
    ASSERT_EQ(2, bytes.GetLength());
    EXPECT_EQ((Byte)0x81, bytes[0]);
    EXPECT_EQ((Byte)0x01, bytes[1]);

    Array<Long> longs;
    Array<Long>* longsHeld = nullptr;
    EXPECT_EQ(NOERROR, set->ToLongArray(&longsHeld));
    if (nullptr != longsHeld) {
        longs = *longsHeld;
        delete longsHeld;
    }
    ASSERT_EQ(1, longs.GetLength());
    EXPECT_EQ(0x181LL, longs[0]);

    Integer high[] = {64};
    AutoPtr<IBitSet> far = BitSetOf(high, 1);
    Array<Byte> farBytes;
    Array<Byte>* farHeld = nullptr;
    EXPECT_EQ(NOERROR, far->ToByteArray(&farHeld));
    if (nullptr != farHeld) {
        farBytes = *farHeld;
        delete farHeld;
    }
    ASSERT_EQ(9, farBytes.GetLength());
    for (Integer i = 0;  i < 8;  i++) {
        EXPECT_EQ((Byte)0, farBytes[i]);
    }
    EXPECT_EQ((Byte)0x01, farBytes[8]);
}

/**
 * Android BitSetTest.test_setIZ / test_setIIZ.
 *
 * A bit asked for with a value in mind is set or cleared by that value, and
 * asking for a bit to be cleared that was never set leaves the set alone -
 * it does not even give itself room for it.
 */
TEST(BitSetTest, ABitAskedForWithAValueInMind)
{
    AutoPtr<IBitSet> empty = NewBitSet();
    EXPECT_EQ(NOERROR, empty->Set(5, false));
    EXPECT_STREQ("{}", TextOf(empty).string());
    Integer length, size;
    EXPECT_EQ(NOERROR, empty->Length(length));
    EXPECT_EQ(0, length);
    EXPECT_EQ(NOERROR, empty->Size(size));
    EXPECT_EQ(0, size);

    Integer a[] = {1, 2, 3};
    AutoPtr<IBitSet> set = BitSetOf(a, 3);
    EXPECT_EQ(NOERROR, set->Set(2, false));
    EXPECT_STREQ("{1, 3}", TextOf(set).string());
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(4, length);

    EXPECT_EQ(NOERROR, set->Set(0, 4, false));
    EXPECT_STREQ("{}", TextOf(set).string());
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(0, length);
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_EQ(64, size);

    EXPECT_EQ(NOERROR, set->Set(10, 20, true));
    EXPECT_STREQ("{10, 11, 12, 13, 14, 15, 16, 17, 18, 19}",
            TextOf(set).string());
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(20, length);

    // A run that begins where it ends is nothing, whichever way it is asked.
    EXPECT_EQ(NOERROR, set->Set(3, 3, true));
    EXPECT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(20, length);
}
/**
 * A range handed over the wrong way round is refused, and so is one that
 * begins or ends short of the beginning of the set: java/util/BitSet.java
 * asks about both before it does anything, for set, clear, flip and get
 * alike, and for the set that takes a value as well.
 */
TEST(BitSetTest, ARangeHandedOverTheWrongWayRoundIsRefused)
{
    AutoPtr<IBitSet> set = NewBitSet();
    EXPECT_EQ(NOERROR, set->Set(1));

    // The end of it standing before the beginning of it.
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(3, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Clear(3, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Flip(3, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(3, 2, true));

    AutoPtr<IBitSet> run;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Get(3, 2, run));

    // Either end of it standing short of the set.
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(-1, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Clear(-1, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Flip(-1, 5));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Set(0, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Flip(5, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Get(-1, 5, run));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Get(0, -1, run));

    // Nothing was changed by any of that.
    EXPECT_STREQ("{1}", TextOf(set).string());

    // What is sought from behind the beginning of the set is refused too,
    // bar the one place each of them takes to mean "there is none".
    Integer index;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->NextSetBit(-1, index));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->NextClearBit(-1, index));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->PreviousSetBit(-2, index));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            set->PreviousClearBit(-2, index));

    // -1 is that one place for the two that look backwards.
    EXPECT_EQ(NOERROR, set->PreviousSetBit(-1, index));
    EXPECT_EQ(-1, index);
    EXPECT_EQ(NOERROR, set->PreviousClearBit(-1, index));
    EXPECT_EQ(-1, index);
}

/**
 * The boundaries of the four searches, and the one that is refused: what java
 * answers for a set whose bits are 3 and 70, asked at -1, at the bit, just
 * past it, past the end, and from a bit that is not there.
 */
TEST(BitSetTest, TestTheBoundariesOfTheSearches)
{
    AutoPtr<IBitSet> set = NewBitSet(0);
    ASSERT_TRUE(set != nullptr);
    set->Set(3);
    set->Set(70);

    Integer where = -7;

    // a start of -1 is not a start java takes
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->NextSetBit(-1, where));

    EXPECT_EQ(NOERROR, set->NextSetBit(3, where));
    EXPECT_EQ(3, where);
    EXPECT_EQ(NOERROR, set->NextSetBit(4, where));
    EXPECT_EQ(70, where);
    EXPECT_EQ(NOERROR, set->NextSetBit(128, where));
    EXPECT_EQ(-1, where) << "past the end there is no bit set";

    EXPECT_EQ(NOERROR, set->PreviousSetBit(-1, where));
    EXPECT_EQ(-1, where) << "before the first bit there is none";
    EXPECT_EQ(NOERROR, set->PreviousSetBit(0, where));
    EXPECT_EQ(-1, where);
    EXPECT_EQ(NOERROR, set->PreviousSetBit(70, where));
    EXPECT_EQ(70, where) << "the bit asked from is one of them";
    EXPECT_EQ(NOERROR, set->PreviousSetBit(1000, where));
    EXPECT_EQ(70, where) << "past the end the last one set is answered";

    EXPECT_EQ(NOERROR, set->NextClearBit(0, where));
    EXPECT_EQ(0, where);
    EXPECT_EQ(NOERROR, set->NextClearBit(3, where));
    EXPECT_EQ(4, where);
    EXPECT_EQ(NOERROR, set->PreviousClearBit(3, where));
    EXPECT_EQ(2, where);
    EXPECT_EQ(NOERROR, set->PreviousClearBit(-1, where));
    EXPECT_EQ(-1, where);
    EXPECT_EQ(NOERROR, set->PreviousClearBit(70, where));
    EXPECT_EQ(69, where);

    // a bit past the end is not there, and one before the start is refused
    Boolean value = true;
    EXPECT_EQ(NOERROR, set->Get(1000, value));
    EXPECT_FALSE(value);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, set->Get(-1, value));
}

/**
 * The words a set keeps beyond what is asked of it: a set that has been
 * cleared keeps the room it had, a set with words to spare is not equal to one
 * without them, and the arrays written out are as long as the highest bit says.
 */
TEST(BitSetTest, TestTheWordsKeptBeyondWhatIsAsked)
{
    AutoPtr<IBitSet> set = NewBitSet(0);
    ASSERT_TRUE(set != nullptr);
    set->Set(5);

    Integer size = 0;
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_EQ(64, size);

    // clearing takes the bits away and leaves the room
    set->Clear();
    Boolean empty = false;
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(NOERROR, set->Size(size));
    EXPECT_EQ(64, size) << "the room a set keeps is not given back by clearing it";

    // a set of one bit and a set of room for a thousand are not the same set
    AutoPtr<IBitSet> one = NewBitSet(0);
    one->Set(5);
    AutoPtr<IBitSet> spare = NewBitSet(1000);
    Boolean same = true;
    EXPECT_EQ(NOERROR, one->Equals(spare, same));
    EXPECT_FALSE(same) << "one has a word, the other has none in use";

    // the arrays are as long as the highest bit, and no longer
    AutoPtr<IBitSet> high = NewBitSet(0);
    high->Set(1000);
    Array<Byte>* bytes = nullptr;
    EXPECT_EQ(NOERROR, high->ToByteArray(&bytes));
    ASSERT_TRUE(bytes != nullptr);
    EXPECT_EQ(126, bytes->GetLength()) << "(1000 + 1) bits rounded up to whole bytes";
    delete bytes;

    Array<Long>* longs = nullptr;
    EXPECT_EQ(NOERROR, high->ToLongArray(&longs));
    ASSERT_TRUE(longs != nullptr);
    EXPECT_EQ(16, longs->GetLength());
    for (Integer i = 0; i < 15; i++) {
        EXPECT_EQ(0, (*longs)[i]) << "word " << i << " has nothing in it";
    }
    delete longs;

    // and clearing the only bit leaves the room, not the length
    high->Clear(1000);
    Integer length = 99;
    EXPECT_EQ(NOERROR, high->Length(length));
    EXPECT_EQ(0, length);
    EXPECT_EQ(NOERROR, high->Size(size));
    EXPECT_EQ(1024, size);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
