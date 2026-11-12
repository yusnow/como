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

#include "como/core/CoreUtils.h"
#include "como.core.IInteger.h"
#include "como/util/Arrays.h"
#include "como/util/Collections.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <limits>
#include <climits>
#include <cmath>

using namespace como;
using como::core::CoreUtils;
using como::core::SyncObject;
using como::util::IID_IComparator;
using como::core::IInteger;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::util::Arrays;
using como::util::Collections;
using como::util::IComparator;
using como::util::ICollection;
using como::util::IList;

//-------------------------------------------------------------------------
// BinarySearch over an array of Long.
//
// A search that fails answers with (-(insertion point) - 1), so the negative
// results say where the missing key belongs as well as that it is missing:
// every one of them is worth checking, including the two ends.
//-------------------------------------------------------------------------

TEST(ArraysTest, BinarySearchLongFindsEveryPosition)
{
    Array<Long> a = { 2LL, 4LL, 6LL, 8LL, 10LL };

    EXPECT_EQ(0, Arrays::BinarySearch(a, 2LL));
    EXPECT_EQ(1, Arrays::BinarySearch(a, 4LL));
    EXPECT_EQ(2, Arrays::BinarySearch(a, 6LL));
    EXPECT_EQ(3, Arrays::BinarySearch(a, 8LL));
    EXPECT_EQ(4, Arrays::BinarySearch(a, 10LL));
}

TEST(ArraysTest, BinarySearchLongSingleElement)
{
    Array<Long> one = { 7LL };

    EXPECT_EQ(0, Arrays::BinarySearch(one, 7LL));
    EXPECT_EQ(-1, Arrays::BinarySearch(one, 6LL));
    EXPECT_EQ(-2, Arrays::BinarySearch(one, 8LL));
}

TEST(ArraysTest, BinarySearchLongEmptyArray)
{
    Array<Long> empty(0);

    EXPECT_EQ(0, empty.GetLength());
    EXPECT_EQ(-1, Arrays::BinarySearch(empty, 1LL));
}

TEST(ArraysTest, BinarySearchLongMissingKeyGivesTheInsertionPoint)
{
    Array<Long> a = { 10LL, 20LL, 30LL };

    EXPECT_EQ(-1, Arrays::BinarySearch(a,  5LL));   // before everything
    EXPECT_EQ(-2, Arrays::BinarySearch(a, 15LL));   // between the first two
    EXPECT_EQ(-3, Arrays::BinarySearch(a, 25LL));   // between the last two
    EXPECT_EQ(-4, Arrays::BinarySearch(a, 35LL));   // after everything
}

TEST(ArraysTest, BinarySearchLongAtTheWidestValues)
{
    // The two ends are added before they are shifted, so a pair of values that
    // overflows a signed Long is exactly the case that has to work.
    Array<Long> a = { LLONG_MIN, -1LL, 0LL, 1LL, LLONG_MAX };

    EXPECT_EQ(0, Arrays::BinarySearch(a, LLONG_MIN));
    EXPECT_EQ(1, Arrays::BinarySearch(a, -1LL));
    EXPECT_EQ(2, Arrays::BinarySearch(a, 0LL));
    EXPECT_EQ(3, Arrays::BinarySearch(a, 1LL));
    EXPECT_EQ(4, Arrays::BinarySearch(a, LLONG_MAX));
    // Neither neighbour of either end says anything about -1 being there, so
    // both keys belong in the space between LLONG_MIN and -1, and between 1
    // and LLONG_MAX respectively.
    EXPECT_EQ(-2, Arrays::BinarySearch(a, LLONG_MIN + 1LL));
    EXPECT_EQ(-5, Arrays::BinarySearch(a, LLONG_MAX - 1LL));
}

//-------------------------------------------------------------------------
// BinarySearch over an array of String.
//-------------------------------------------------------------------------

TEST(ArraysTest, BinarySearchStringFindsEveryPosition)
{
    Array<String> a = { String("ant"), String("bee"), String("cow"),
                        String("dog") };

    EXPECT_EQ(0, Arrays::BinarySearch(a, String("ant")));
    EXPECT_EQ(1, Arrays::BinarySearch(a, String("bee")));
    EXPECT_EQ(2, Arrays::BinarySearch(a, String("cow")));
    EXPECT_EQ(3, Arrays::BinarySearch(a, String("dog")));
}

TEST(ArraysTest, BinarySearchStringMissingKeyGivesTheInsertionPoint)
{
    Array<String> a = { String("bee"), String("dog"), String("fox") };

    EXPECT_EQ(-1, Arrays::BinarySearch(a, String("ant")));
    EXPECT_EQ(-2, Arrays::BinarySearch(a, String("cow")));
    EXPECT_EQ(-4, Arrays::BinarySearch(a, String("hen")));
}

TEST(ArraysTest, BinarySearchStringEmptyArrayAndEmptyKey)
{
    Array<String> empty(0);
    EXPECT_EQ(-1, Arrays::BinarySearch(empty, String("anything")));

    // The empty string sorts under everything else, so it is found first or
    // nowhere.
    Array<String> a = { String(""), String("a") };
    EXPECT_EQ(0, Arrays::BinarySearch(a, String("")));

    Array<String> b = { String("a") };
    EXPECT_EQ(-1, Arrays::BinarySearch(b, String("")));
}

//-------------------------------------------------------------------------
// BinarySearch over objects: with a comparator, and without one.
//-------------------------------------------------------------------------

TEST(ArraysTest, BinarySearchObjectsWithoutAComparatorUsesNaturalOrder)
{
    Array<IInterface*> a = { CoreUtils::Box(10), CoreUtils::Box(20),
                             CoreUtils::Box(30) };
    IComparator* none = nullptr;

    EXPECT_EQ(0, Arrays::BinarySearch(a, CoreUtils::Box(10), none));
    EXPECT_EQ(1, Arrays::BinarySearch(a, CoreUtils::Box(20), none));
    EXPECT_EQ(2, Arrays::BinarySearch(a, CoreUtils::Box(30), none));
    EXPECT_EQ(-3, Arrays::BinarySearch(a, CoreUtils::Box(25), none));
}

TEST(ArraysTest, BinarySearchObjectsUsesTheComparatorItIsGiven)
{
    // A comparator that has the order reversed needs an array written the
    // other way round, and finds its keys there.
    Array<IInterface*> descending = { CoreUtils::Box(30), CoreUtils::Box(20),
                                      CoreUtils::Box(10) };
    AutoPtr<IComparator> reversed = Collections::ReverseOrder();
    ASSERT_NE(nullptr, reversed.Get());

    EXPECT_EQ(0, Arrays::BinarySearch(descending, CoreUtils::Box(30), reversed));
    EXPECT_EQ(1, Arrays::BinarySearch(descending, CoreUtils::Box(20), reversed));
    EXPECT_EQ(2, Arrays::BinarySearch(descending, CoreUtils::Box(10), reversed));
    EXPECT_EQ(-3, Arrays::BinarySearch(descending, CoreUtils::Box(15), reversed));

    // The same array asked for through no comparator is read in the natural
    // order it is not written in, so there is no telling where a key belongs:
    // all that can be asked of it is that it does not claim to have found one.
    IComparator* none = nullptr;
    EXPECT_GT(0, Arrays::BinarySearch(descending, CoreUtils::Box(30), none));
}

TEST(ArraysTest, BinarySearchObjectsEmptyArray)
{
    Array<IInterface*> empty(0);
    IComparator* none = nullptr;

    EXPECT_EQ(-1, Arrays::BinarySearch(empty, CoreUtils::Box(1), none));
}

//-------------------------------------------------------------------------
// Equals, over several of the overloads and over their boundaries.
//-------------------------------------------------------------------------

TEST(ArraysTest, EqualsIsTrueOfTheSameContentAndReflexively)
{
    Array<Integer> i1 = { 1, 2, 3 };
    Array<Integer> i2 = { 1, 2, 3 };
    EXPECT_TRUE(Arrays::Equals(i1, i2));
    EXPECT_TRUE(Arrays::Equals(i1, i1));

    Array<Long> l1 = { 1LL, 2LL };
    Array<Long> l2 = { 1LL, 2LL };
    EXPECT_TRUE(Arrays::Equals(l1, l2));

    Array<Short> s1 = { (Short)1, (Short)2 };
    Array<Short> s2 = { (Short)1, (Short)2 };
    EXPECT_TRUE(Arrays::Equals(s1, s2));

    Array<Char> c1 = { U'a', U'b' };
    Array<Char> c2 = { U'a', U'b' };
    EXPECT_TRUE(Arrays::Equals(c1, c2));

    Array<Byte> b1 = { 1, 2 };
    Array<Byte> b2 = { 1, 2 };
    EXPECT_TRUE(Arrays::Equals(b1, b2));

    Array<String> t1 = { String("a"), String("b") };
    Array<String> t2 = { String("a"), String("b") };
    EXPECT_TRUE(Arrays::Equals(t1, t2));
}

TEST(ArraysTest, EqualsIsFalseOfADifferentLength)
{
    Array<Integer> three = { 1, 2, 3 };
    Array<Integer> two = { 1, 2 };

    EXPECT_FALSE(Arrays::Equals(three, two));
    EXPECT_FALSE(Arrays::Equals(two, three));

    Array<Integer> nothing(0);
    EXPECT_FALSE(Arrays::Equals(three, nothing));
}

TEST(ArraysTest, EqualsIsFalseOfADifferenceInTheLastElement)
{
    // The loop walks the whole length: a difference only in the last place is
    // the one that shows it stops at the end rather than before it.
    Array<Integer> a = { 1, 2, 3 };
    Array<Integer> last = { 1, 2, 4 };
    Array<Integer> first = { 0, 2, 3 };

    EXPECT_FALSE(Arrays::Equals(a, last));
    EXPECT_FALSE(Arrays::Equals(a, first));
}

TEST(ArraysTest, EqualsOfEmptyArrays)
{
    Array<Integer> empty1(0);
    Array<Integer> empty2(0);

    EXPECT_TRUE(Arrays::Equals(empty1, empty2));
}

TEST(ArraysTest, EqualsWhereOneSideIsNull)
{
    // An array that was constructed with nothing has no buffer at all, and is
    // not the same thing as one of no elements.
    Array<Integer> null;
    Array<Integer> empty(0);

    ASSERT_TRUE(null.IsNull());
    EXPECT_FALSE(Arrays::Equals(null, empty));
    EXPECT_FALSE(Arrays::Equals(empty, null));
}

TEST(ArraysTest, EqualsOfDoubleTreatsNaNAsEqualToItself)
{
    // NaN is put through DoubleToLongBits before it is compared, which writes
    // every NaN as the same one: NaN equals NaN, whatever the payload says.
    Array<Double> n1 = { NAN };
    Array<Double> n2 = { NAN };
    EXPECT_TRUE(Arrays::Equals(n1, n2));

    Array<Double> infinity = { INFINITY };
    Array<Double> minusInfinity = { -INFINITY };
    Array<Double> finite = { 1.5 };
    EXPECT_TRUE(Arrays::Equals(infinity, infinity));
    EXPECT_TRUE(Arrays::Equals(finite, finite));
    // The infinities are an ordinary pair of different bit patterns.
    EXPECT_FALSE(Arrays::Equals(infinity, minusInfinity));
    EXPECT_FALSE(Arrays::Equals(infinity, finite));
}

TEST(ArraysTest, EqualsOfDoubleDistinguishesZeroFromMinusZero)
{
    // The bits of 0.0 and of -0.0 differ, so they are not equal - which is not
    // what "==" says of the same two numbers.
    Array<Double> zero = { 0.0 };
    Array<Double> minusZero = { -0.0 };

    EXPECT_TRUE(Arrays::Equals(zero, zero));
    EXPECT_FALSE(Arrays::Equals(zero, minusZero));
}

//-------------------------------------------------------------------------
// DeepEquals.
//-------------------------------------------------------------------------

TEST(ArraysTest, DeepEqualsComparesEveryRow)
{
    Array<Array<String>> a = { Array<String>({ String("a"), String("b") }),
                               Array<String>({ String("c") }) };
    Array<Array<String>> same = { Array<String>({ String("a"), String("b") }),
                                  Array<String>({ String("c") }) };
    Array<Array<String>> differentRow = { Array<String>({ String("a"),
                                                          String("z") }),
                                          Array<String>({ String("c") }) };
    Array<Array<String>> shorter = { Array<String>({ String("a"),
                                                     String("b") }) };

    EXPECT_TRUE(Arrays::DeepEquals(a, same));
    EXPECT_FALSE(Arrays::DeepEquals(a, differentRow));
    EXPECT_FALSE(Arrays::DeepEquals(a, shorter));
    EXPECT_FALSE(Arrays::DeepEquals(shorter, a));
}

TEST(ArraysTest, DeepEqualsOfEmptyAndNull)
{
    Array<Array<String>> empty(0);
    Array<Array<String>> null;

    EXPECT_TRUE(Arrays::DeepEquals(empty, empty));
    EXPECT_FALSE(Arrays::DeepEquals(null, empty));
}

//-------------------------------------------------------------------------
// Fill, and the range it refuses to fill.
//-------------------------------------------------------------------------

TEST(ArraysTest, FillWholeArray)
{
    Array<Char> a(3);
    EXPECT_EQ(NOERROR, Arrays::Fill(a, U'x'));
    EXPECT_EQ(U'x', a[0]);
    EXPECT_EQ(U'x', a[1]);
    EXPECT_EQ(U'x', a[2]);

    Array<Boolean> flags(2);
    EXPECT_EQ(NOERROR, Arrays::Fill(flags, true));
    EXPECT_TRUE(flags[0]);
    EXPECT_TRUE(flags[1]);
}

TEST(ArraysTest, FillAMiddleRangeLeavesTheRestAlone)
{
    Array<Integer> a = { 1, 2, 3, 4, 5 };

    EXPECT_EQ(NOERROR, Arrays::Fill(a, 1, 4, 0));
    EXPECT_EQ(1, a[0]);      // before the range
    EXPECT_EQ(0, a[1]);
    EXPECT_EQ(0, a[2]);
    EXPECT_EQ(0, a[3]);
    EXPECT_EQ(5, a[4]);      // after the range
}

TEST(ArraysTest, FillAnEmptyRangeChangesNothing)
{
    // from == to is a range of no elements, which is legal and not an error.
    Array<Integer> a = { 1, 2, 3 };
    EXPECT_EQ(NOERROR, Arrays::Fill(a, 2, 2, 9));
    EXPECT_EQ(1, a[0]);
    EXPECT_EQ(2, a[1]);
    EXPECT_EQ(3, a[2]);

    // So is the whole array, from one end to the other.
    EXPECT_EQ(NOERROR, Arrays::Fill(a, 0, 3, 7));
    EXPECT_EQ(7, a[0]);
    EXPECT_EQ(7, a[2]);
}

TEST(ArraysTest, FillRefusesARangeThatRunsBackwards)
{
    Array<Integer> a = { 1, 2, 3 };
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, Arrays::Fill(a, 2, 1, 0));
}

TEST(ArraysTest, FillRefusesARangeOutsideTheArray)
{
    Array<Integer> a = { 1, 2, 3 };

    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              Arrays::Fill(a, -1, 2, 0));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              Arrays::Fill(a, 0, 4, 0));    // one past the last index
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              Arrays::Fill(a, 0, 5, 0));    // well past it
}

//-------------------------------------------------------------------------
// CopyOf, and the three lengths it can be asked for.
//-------------------------------------------------------------------------

TEST(ArraysTest, CopyOfTheSameLength)
{
    Array<Integer> original = { 1, 2, 3 };
    Array<Integer> copy;
    Array<Integer>* copyHeld = nullptr;

    EXPECT_EQ(NOERROR, Arrays::CopyOf(original, 3, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
    ASSERT_EQ(3, copy.GetLength());
    EXPECT_EQ(1, copy[0]);
    EXPECT_EQ(2, copy[1]);
    EXPECT_EQ(3, copy[2]);
}

TEST(ArraysTest, CopyOfAShorterLengthTruncates)
{
    Array<Integer> original = { 1, 2, 3, 4 };
    Array<Integer> copy;
    Array<Integer>* copyHeld = nullptr;

    EXPECT_EQ(NOERROR, Arrays::CopyOf(original, 2, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
    ASSERT_EQ(2, copy.GetLength());
    EXPECT_EQ(1, copy[0]);
    EXPECT_EQ(2, copy[1]);
}

TEST(ArraysTest, CopyOfALongerLengthPadsWithZero)
{
    Array<Integer> original = { 1, 2 };
    Array<Integer> copy;
    Array<Integer>* copyHeld = nullptr;

    EXPECT_EQ(NOERROR, Arrays::CopyOf(original, 4, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
    ASSERT_EQ(4, copy.GetLength());
    EXPECT_EQ(1, copy[0]);
    EXPECT_EQ(2, copy[1]);
    EXPECT_EQ(0, copy[2]);
    EXPECT_EQ(0, copy[3]);
}

TEST(ArraysTest, CopyOfZeroLengthGivesAnArrayOfNoElements)
{
    Array<Integer> original = { 1, 2 };
    Array<Integer> copy;
    Array<Integer>* copyHeld = nullptr;

    EXPECT_EQ(NOERROR, Arrays::CopyOf(original, 0, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
    EXPECT_FALSE(copy.IsNull());
    EXPECT_EQ(0, copy.GetLength());
}

TEST(ArraysTest, CopyOfIsIndependentOfTheOriginal)
{
    Array<Integer> original = { 1, 2, 3 };
    Array<Integer> copy;
    Array<Integer>* copyHeld = nullptr;
    ASSERT_EQ(NOERROR, Arrays::CopyOf(original, 3, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }

    original[0] = 99;
    EXPECT_EQ(1, copy[0]);

    copy[1] = 42;
    EXPECT_EQ(2, original[1]);
}

TEST(ArraysTest, CopyOfRefusesANegativeLength)
{
    Array<Integer> original = { 1, 2 };
    Array<Integer> copy;
    Array<Integer>* copyHeld = nullptr;

    // java answers NegativeArraySizeException for a length of less than none,
    // and IllegalArgumentException is what copyOfRange answers for a range -
    // two different refusals, which this used to give as one.
    EXPECT_EQ(como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION,
              Arrays::CopyOf(original, -1, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
}

TEST(ArraysTest, CopyOfAnEmptyOriginal)
{
    Array<Byte> original(0);
    Array<Byte> copy;
    Array<Byte>* copyHeld = nullptr;

    EXPECT_EQ(NOERROR, Arrays::CopyOf(original, 0, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
    EXPECT_EQ(0, copy.GetLength());

    EXPECT_EQ(NOERROR, Arrays::CopyOf(original, 2, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
    ASSERT_EQ(2, copy.GetLength());
    EXPECT_EQ(0, copy[0]);
    EXPECT_EQ(0, copy[1]);
}

//-------------------------------------------------------------------------
// AsList: the array seen through IList.
//-------------------------------------------------------------------------

TEST(ArraysTest, AsListShowsTheArrayThroughIList)
{
    Array<IInterface*> a = { CoreUtils::Box(10), CoreUtils::Box(20) };
    AutoPtr<IList> list;
    ASSERT_EQ(NOERROR, Arrays::AsList(a, &list));
    ASSERT_NE(nullptr, list.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, list->Get(0, element));
    EXPECT_EQ(10, CoreUtils::Unbox(IInteger::Probe(element)));
    EXPECT_EQ(NOERROR, list->Get(1, element));
    EXPECT_EQ(20, CoreUtils::Unbox(IInteger::Probe(element)));
}

TEST(ArraysTest, AsListGetRefusesAnIndexThatIsNotThere)
{
    Array<IInterface*> a = { CoreUtils::Box(10) };
    AutoPtr<IList> list;
    ASSERT_EQ(NOERROR, Arrays::AsList(a, &list));

    AutoPtr<IInterface> element;
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Get(-1, element));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Get(1, element));

    Array<IInterface*> nothing(0);
    AutoPtr<IList> empty;
    ASSERT_EQ(NOERROR, Arrays::AsList(nothing, &empty));
    Integer size = -1;
    EXPECT_EQ(NOERROR, empty->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, empty->Get(0, element));
}

TEST(ArraysTest, AsListSetWritesThroughToTheArray)
{
    Array<IInterface*> a = { CoreUtils::Box(10), CoreUtils::Box(20) };
    AutoPtr<IList> list;
    ASSERT_EQ(NOERROR, Arrays::AsList(a, &list));

    // prevObj is an out parameter that the list AddRefs, so the caller holds a
    // plain pointer and releases it when it is done with it.
    IInterface* previous = nullptr;
    EXPECT_EQ(NOERROR, list->Set(1, CoreUtils::Box(99), &previous));
    ASSERT_NE(nullptr, previous);
    EXPECT_EQ(20, CoreUtils::Unbox(IInteger::Probe(previous)));
    REFCOUNT_RELEASE(previous);
    EXPECT_EQ(99, CoreUtils::Unbox(IInteger::Probe(a[1])));

    IInterface* refused = nullptr;
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              list->Set(2, CoreUtils::Box(1), &refused));
    EXPECT_EQ(nullptr, refused);
}

TEST(ArraysTest, AsListIndexOfAndContains)
{
    Array<IInterface*> a = { CoreUtils::Box(10), CoreUtils::Box(20) };
    AutoPtr<IList> list;
    ASSERT_EQ(NOERROR, Arrays::AsList(a, &list));

    Integer index = -99;
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(20), index));
    EXPECT_EQ(1, index);

    // Absent from the list: said to be at -1, not accidentally at 0.
    index = -99;
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(30), index));
    EXPECT_EQ(-1, index);

    Boolean contained = true;
    EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(10), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(30), contained));
    EXPECT_FALSE(contained);
}

TEST(ArraysTest, AsListToArrayCopiesTheElements)
{
    Array<IInterface*> a = { CoreUtils::Box(10), CoreUtils::Box(20) };
    AutoPtr<IList> list;
    ASSERT_EQ(NOERROR, Arrays::AsList(a, &list));

    Array<IInterface*> copy;
    Array<IInterface*>* copyHeld = nullptr;
    EXPECT_EQ(NOERROR, list->ToArray(&copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
    ASSERT_EQ(2, copy.GetLength());
    EXPECT_EQ(10, CoreUtils::Unbox(IInteger::Probe(copy[0])));
    EXPECT_EQ(20, CoreUtils::Unbox(IInteger::Probe(copy[1])));

    // The copy holds the boxes themselves, and asks each of them for another
    // interface they all have.
    Array<IInterface*> asComparable;
    Array<IInterface*>* asComparableHeld = nullptr;
    EXPECT_EQ(NOERROR, list->ToArray(IID_IInterface, &asComparableHeld));
    if (nullptr != asComparableHeld) { asComparable = *asComparableHeld; delete asComparableHeld; }
    EXPECT_EQ(2, asComparable.GetLength());
}

//-------------------------------------------------------------------------
// CheckOffsetAndCount.
//-------------------------------------------------------------------------

TEST(ArraysTest, CheckOffsetAndCountAcceptsTheWholeRangeAndTheEmptyOne)
{
    EXPECT_EQ(NOERROR, Arrays::CheckOffsetAndCount(4, 0, 4));
    EXPECT_EQ(NOERROR, Arrays::CheckOffsetAndCount(4, 0, 0));
    EXPECT_EQ(NOERROR, Arrays::CheckOffsetAndCount(4, 4, 0));   // exactly at the end
    EXPECT_EQ(NOERROR, Arrays::CheckOffsetAndCount(0, 0, 0));
}

TEST(ArraysTest, CheckOffsetAndCountRejectsARangeOutsideTheArray)
{
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              Arrays::CheckOffsetAndCount(4, -1, 0));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              Arrays::CheckOffsetAndCount(4, 0, -1));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              Arrays::CheckOffsetAndCount(4, 5, 0));    // past the end
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              Arrays::CheckOffsetAndCount(4, 3, 2));    // runs past the end
}

//-------------------------------------------------------------------------
// GetHashCode.
//-------------------------------------------------------------------------

TEST(ArraysTest, GetHashCodeAgreesForArraysOfTheSameContent)
{
    EXPECT_EQ(Arrays::GetHashCode(Array<Integer>({ 1, 2, 3 })),
              Arrays::GetHashCode(Array<Integer>({ 1, 2, 3 })));
    EXPECT_EQ(Arrays::GetHashCode(Array<Long>({ 1LL, 2LL })),
              Arrays::GetHashCode(Array<Long>({ 1LL, 2LL })));
    EXPECT_EQ(Arrays::GetHashCode(Array<String>({ String("a"), String("b") })),
              Arrays::GetHashCode(Array<String>({ String("a"), String("b") })));
    EXPECT_EQ(Arrays::GetHashCode(Array<Byte>({ 1, 2 })),
              Arrays::GetHashCode(Array<Byte>({ 1, 2 })));
    EXPECT_EQ(Arrays::GetHashCode(Array<Char>({ U'a' })),
              Arrays::GetHashCode(Array<Char>({ U'a' })));
    EXPECT_EQ(Arrays::GetHashCode(Array<Short>({ (Short)1 })),
              Arrays::GetHashCode(Array<Short>({ (Short)1 })));
    EXPECT_EQ(Arrays::GetHashCode(Array<Boolean>({ true, false })),
              Arrays::GetHashCode(Array<Boolean>({ true, false })));
    EXPECT_EQ(Arrays::GetHashCode(Array<Double>({ 1.5, 2.5 })),
              Arrays::GetHashCode(Array<Double>({ 1.5, 2.5 })));
    EXPECT_EQ(Arrays::GetHashCode(Array<Float>({ 1.5f })),
              Arrays::GetHashCode(Array<Float>({ 1.5f })));
}

TEST(ArraysTest, GetHashCodeDiffersWhereTheContentDiffers)
{
    EXPECT_NE(Arrays::GetHashCode(Array<Integer>({ 1, 2, 3 })),
              Arrays::GetHashCode(Array<Integer>({ 3, 2, 1 })));
    EXPECT_NE(Arrays::GetHashCode(Array<Integer>({ 1, 2 })),
              Arrays::GetHashCode(Array<Integer>({ 1, 2, 0 })));
}

TEST(ArraysTest, GetHashCodeOfEmptyIsOneAndOfNullIsZero)
{
    // One is where the running product starts, so an array of no elements has
    // the value it starts from. An array with no buffer at all answers zero -
    // which keeps the two cases apart.
    EXPECT_EQ(1, Arrays::GetHashCode(Array<Integer>(0)));

    Array<Integer> null;
    ASSERT_TRUE(null.IsNull());
    EXPECT_EQ(0, Arrays::GetHashCode(null));
}

TEST(ArraysTest, GetHashCodeBootstrapsEachElement)
{
    // result = 31 * result + hash(element), starting from 1, so an array of
    // one element answers 31 + that element's own hash.
    Array<Integer> one = { 7 };
    EXPECT_EQ(31 + 7, Arrays::GetHashCode(one));
}

/**
 * What java.util.Arrays answers for the questions the Android suite asks of it,
 * with the answers of the desktop JDK 17 for the same rows.
 *
 * Source: harmony-tests .../java/util/ArraysTest.java (test_hashCode, test_fill,
 * test_copyOf) and the rows for the element types it does not reach.
 *
 * The hash of an array is 31*h + element over its elements, starting at 1, and
 * the whole thing wraps as a 32 bit signed number: that wrap is what the rows
 * with a negative answer are here for.
 */
TEST(ArraysTest, WhatJavaAnswersForHashFillAndCopy)
{
    struct HashRow {
        const char* mName;
        Integer mExpected;
    };

    {
        Array<Integer> empty(0);
        EXPECT_EQ(1, Arrays::GetHashCode(empty));
        Array<Integer> three(3);
        three[0] = 1; three[1] = 2; three[2] = 3;
        EXPECT_EQ(30817, Arrays::GetHashCode(three));
        Array<Integer> neg(2);
        neg[0] = -1; neg[1] = 0x80000000;
        EXPECT_EQ(-2147482718, Arrays::GetHashCode(neg));
    }
    {
        Array<Long> longs(3);
        longs[0] = 1; longs[1] = 2; longs[2] = 3;
        EXPECT_EQ(30817, Arrays::GetHashCode(longs));
        // A long's own hash folds its high half into the low one.
        Array<Long> big(2);
        big[0] = (Long)1 << 32; big[1] = -1;
        EXPECT_EQ(992, Arrays::GetHashCode(big));
    }
    {
        Array<Boolean> booleans(2);
        booleans[0] = true; booleans[1] = false;
        EXPECT_EQ(40359, Arrays::GetHashCode(booleans));
        Array<Char> chars(2);
        chars[0] = (Char)'a'; chars[1] = (Char)'b';
        EXPECT_EQ(4066, Arrays::GetHashCode(chars));
        Array<Byte> bytes(2);
        bytes[0] = 1; bytes[1] = 2;
        EXPECT_EQ(994, Arrays::GetHashCode(bytes));
        Array<Short> shorts(2);
        shorts[0] = 1; shorts[1] = 2;
        EXPECT_EQ(994, Arrays::GetHashCode(shorts));
        Array<Float> floats(3);
        floats[0] = 1.0f; floats[1] = -0.0f; floats[2] = std::numeric_limits<Float>::quiet_NaN();
        EXPECT_EQ(1598059615, Arrays::GetHashCode(floats));
        Array<Double> doubles(3);
        doubles[0] = 1.0; doubles[1] = -0.0; doubles[2] = std::numeric_limits<Double>::quiet_NaN();
        EXPECT_EQ(65565791, Arrays::GetHashCode(doubles));
        Array<String> strings(2);
        strings[0] = String("a"); strings[1] = String("b");
        EXPECT_EQ(4066, Arrays::GetHashCode(strings));
    }

    // fill over a window of the array, and the two ways a window is refused.
    {
        Array<Integer> a(4);
        a[0] = 1; a[1] = 2; a[2] = 3; a[3] = 4;
        ASSERT_EQ(NOERROR, Arrays::Fill(a, 1, 3, 9));
        EXPECT_EQ(1, a[0]);
        EXPECT_EQ(9, a[1]);
        EXPECT_EQ(9, a[2]);
        EXPECT_EQ(4, a[3]);
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, Arrays::Fill(a, 2, 1, 9));
        EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Arrays::Fill(a, -1, 2, 9));
        EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Arrays::Fill(a, 0, 5, 9));
    }

    // copyOf: longer pads with the zero of the type, shorter cuts, and a
    // negative length is refused.
    {
        Array<Integer> a(3);
        a[0] = 1; a[1] = 2; a[2] = 3;
        Array<Integer>* longer = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOf(a, 5, &longer));
        ASSERT_TRUE(longer != nullptr);
        EXPECT_EQ(5, longer->GetLength());
        EXPECT_EQ(1, (*longer)[0]);
        EXPECT_EQ(3, (*longer)[2]);
        EXPECT_EQ(0, (*longer)[3]);
        EXPECT_EQ(0, (*longer)[4]);
        delete longer;

        Array<Integer>* shorter = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOf(a, 2, &shorter));
        ASSERT_TRUE(shorter != nullptr);
        EXPECT_EQ(2, shorter->GetLength());
        EXPECT_EQ(2, (*shorter)[1]);
        delete shorter;

        Array<Integer>* none = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOf(a, 0, &none));
        ASSERT_TRUE(none != nullptr);
        EXPECT_EQ(0, none->GetLength());
        delete none;

        Array<Integer>* refused = nullptr;
        EXPECT_EQ(como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION, Arrays::CopyOf(a, -1, &refused));
        EXPECT_TRUE(refused == nullptr);
    }
}

//-------------------------------------------------------------------------
// test_sort* and test_copyOfRange* of harmony's ArraysTest: the other half of
// BinarySearch, and the copy of a run that may reach past the end.
//-------------------------------------------------------------------------

namespace {

/** A comparator of the order given, so that the sort of objects has one to
 * call that is not the natural order. */
class ABackwardsOrder
    : public SyncObject
    , public IComparator
{
public:
    COMO_INTERFACE_DECL();

    ECode Compare(
        /* [in] */ IInterface* object1,
        /* [in] */ IInterface* object2,
        /* [out] */ Integer& result) override
    {
        Integer one = CoreUtils::Unbox(IInteger::Probe(object1));
        Integer other = CoreUtils::Unbox(IInteger::Probe(object2));
        result = (one < other) ? 1 : ((one > other) ? -1 : 0);
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* object,
        /* [out] */ Boolean& isEqual) override
    {
        // java's comparators answer equals from Object: the same comparator.
        isEqual = (object == (IInterface*)(IComparator*)this);
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(ABackwardsOrder, SyncObject, IComparator);

}  // namespace

TEST(ArraysTest, SortPutsTheElementsInOrder)
{
    Array<Integer> numbers = { 5, 3, 9, 1, 7 };
    ASSERT_EQ(NOERROR, Arrays::Sort(numbers));
    EXPECT_EQ(1, numbers[0]);
    EXPECT_EQ(3, numbers[1]);
    EXPECT_EQ(5, numbers[2]);
    EXPECT_EQ(7, numbers[3]);
    EXPECT_EQ(9, numbers[4]);

    Array<Char> letters = { U'c', U'a', U'b' };
    ASSERT_EQ(NOERROR, Arrays::Sort(letters));
    EXPECT_EQ(U'a', letters[0]);
    EXPECT_EQ(U'b', letters[1]);
    EXPECT_EQ(U'c', letters[2]);

    Array<Double> reals = { 2.5, -1.0, 0.0 };
    ASSERT_EQ(NOERROR, Arrays::Sort(reals));
    EXPECT_EQ(-1.0, reals[0]);
    EXPECT_EQ(0.0, reals[1]);
    EXPECT_EQ(2.5, reals[2]);

    // An array of nothing and an array of one are already in order.
    Array<Integer> none;
    EXPECT_EQ(NOERROR, Arrays::Sort(none));
    Array<Integer> one = { 42 };
    EXPECT_EQ(NOERROR, Arrays::Sort(one));
    EXPECT_EQ(42, one[0]);
}

TEST(ArraysTest, SortOfARangeLeavesTheRestAlone)
{
    Array<Integer> numbers = { 9, 5, 3, 7, 1 };

    // From 1 up to 4 excluded: the three elements in the middle are put in
    // order, the two ends stay where they were.
    ASSERT_EQ(NOERROR, Arrays::Sort(numbers, 1, 4));
    EXPECT_EQ(9, numbers[0]);
    EXPECT_EQ(3, numbers[1]);
    EXPECT_EQ(5, numbers[2]);
    EXPECT_EQ(7, numbers[3]);
    EXPECT_EQ(1, numbers[4]);

    // A run of one, and a run of nothing, change nothing at all.
    ASSERT_EQ(NOERROR, Arrays::Sort(numbers, 2, 3));
    ASSERT_EQ(NOERROR, Arrays::Sort(numbers, 4, 4));
    EXPECT_EQ(1, numbers[4]);
}

TEST(ArraysTest, SortRefusesARunThatIsNotOne)
{
    Array<Integer> numbers = { 3, 1, 2 };

    // A run that runs backwards, and one that stands outside the array.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, Arrays::Sort(numbers, 2, 1));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Arrays::Sort(numbers, -1, 2));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Arrays::Sort(numbers, 0, 4));
    // And nothing was put in order by a sort that refused.
    EXPECT_EQ(3, numbers[0]);
    EXPECT_EQ(1, numbers[1]);
    EXPECT_EQ(2, numbers[2]);
}

TEST(ArraysTest, SortOfObjectsFollowsTheOrderItIsGiven)
{
    // The natural order of the wrappers: 1, 2, 3.
    AutoPtr<IInterface> one = (IInterface*)CoreUtils::Box(3).Get();
    AutoPtr<IInterface> two = (IInterface*)CoreUtils::Box(1).Get();
    AutoPtr<IInterface> three = (IInterface*)CoreUtils::Box(2).Get();
    Array<IInterface*> objects(3);
    objects.Set(0, one.Get());
    objects.Set(1, two.Get());
    objects.Set(2, three.Get());

    ASSERT_EQ(NOERROR, Arrays::Sort(objects));
    Integer first = CoreUtils::Unbox(IInteger::Probe(objects[0]));
    Integer middle = CoreUtils::Unbox(IInteger::Probe(objects[1]));
    Integer last = CoreUtils::Unbox(IInteger::Probe(objects[2]));
    EXPECT_EQ(1, first);
    EXPECT_EQ(2, middle);
    EXPECT_EQ(3, last);

    // The order given is the one used, which for the backwards one is 3, 2, 1.
    AutoPtr<ABackwardsOrder> backwards = new ABackwardsOrder();
    ASSERT_EQ(NOERROR, Arrays::Sort(objects, backwards.Get()));
    first = CoreUtils::Unbox(IInteger::Probe(objects[0]));
    last = CoreUtils::Unbox(IInteger::Probe(objects[2]));
    EXPECT_EQ(3, first);
    EXPECT_EQ(1, last);
}

TEST(ArraysTest, SortOfObjectsKeepsEqualsInTheOrderTheyWere)
{
    // Two elements that compare equal keep the order they came in, which is
    // what java's sort of objects promises (a stable sort).
    AutoPtr<IInterface> low = (IInterface*)CoreUtils::Box(1).Get();
    AutoPtr<IInterface> highA = (IInterface*)CoreUtils::Box(2).Get();
    AutoPtr<IInterface> highB = (IInterface*)CoreUtils::Box(2).Get();
    Array<IInterface*> objects(3);
    objects.Set(0, highA.Get());
    objects.Set(1, low.Get());
    objects.Set(2, highB.Get());

    ASSERT_EQ(NOERROR, Arrays::Sort(objects));
    Integer value = CoreUtils::Unbox(IInteger::Probe(objects[0]));
    EXPECT_EQ(1, value);
    // The two equal ones come in the order they were given.
    EXPECT_TRUE(objects[1] == highA.Get());
    EXPECT_TRUE(objects[2] == highB.Get());
}

TEST(ArraysTest, CopyOfRangeCutsPadsAndRefuses)
{
    Array<Integer> original = { 10, 20, 30, 40, 50 };

    // A run inside the array.
    Array<Integer>* inside = nullptr;
    ASSERT_EQ(NOERROR, Arrays::CopyOfRange(original, 1, 4, &inside));
    ASSERT_TRUE(inside != nullptr);
    ASSERT_EQ(3, inside->GetLength());
    EXPECT_EQ(20, (*inside)[0]);
    EXPECT_EQ(30, (*inside)[1]);
    EXPECT_EQ(40, (*inside)[2]);
    delete inside;

    // A run that reaches past the end is filled with nothing.
    Array<Integer>* past = nullptr;
    ASSERT_EQ(NOERROR, Arrays::CopyOfRange(original, 3, 7, &past));
    ASSERT_TRUE(past != nullptr);
    ASSERT_EQ(4, past->GetLength());
    EXPECT_EQ(40, (*past)[0]);
    EXPECT_EQ(50, (*past)[1]);
    EXPECT_EQ(0, (*past)[2]);
    EXPECT_EQ(0, (*past)[3]);
    delete past;

    // A run that begins at the end is all nothing.
    Array<Integer>* tail = nullptr;
    ASSERT_EQ(NOERROR, Arrays::CopyOfRange(original, 5, 7, &tail));
    ASSERT_TRUE(tail != nullptr);
    ASSERT_EQ(2, tail->GetLength());
    EXPECT_EQ(0, (*tail)[0]);
    delete tail;

    // What is not a run is refused: one that runs backwards, and one that
    // begins outside the array.
    Array<Integer>* none = nullptr;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, Arrays::CopyOfRange(original, 3, 2, &none));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Arrays::CopyOfRange(original, -1, 2, &none));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, Arrays::CopyOfRange(original, 6, 7, &none));
    EXPECT_TRUE(none == nullptr);
}

//-------------------------------------------------------------------------
// test_toString* and test_deepToString / test_deepHashCode of harmony's
// ArraysTest: what an array reads as, and what its hash is when its elements
// are themselves arrays.
//-------------------------------------------------------------------------

TEST(ArraysTest, ToStringWritesTheArrayTheWayJavaDoes)
{
    Array<Integer> numbers = { 1, 2, 3 };
    String text;
    ASSERT_EQ(NOERROR, Arrays::ToString(numbers, text));
    EXPECT_STREQ("[1, 2, 3]", text.string());

    Array<Integer> none;
    ASSERT_EQ(NOERROR, Arrays::ToString(none, text));
    EXPECT_STREQ("null", text.string());

    // An array that is there and holds nothing reads as two brackets; one
    // that is not there reads as null (the case above).
    Array<Integer> empty(0);
    ASSERT_EQ(NOERROR, Arrays::ToString(empty, text));
    EXPECT_STREQ("[]", text.string());

    Array<Char> letters = { U'a', U'b' };
    ASSERT_EQ(NOERROR, Arrays::ToString(letters, text));
    EXPECT_STREQ("[a, b]", text.string());

    // What java writes for a double: 1.5 stays 1.5, and a whole number keeps
    // its point ("2.0", not "2").
    Array<Double> reals = { 1.5, 2.0 };
    ASSERT_EQ(NOERROR, Arrays::ToString(reals, text));
    EXPECT_STREQ("[1.5, 2.0]", text.string());

    Array<Boolean> flags = { true, false };
    ASSERT_EQ(NOERROR, Arrays::ToString(flags, text));
    EXPECT_STREQ("[true, false]", text.string());

    // A string that is not there is written as java writes it, and a string
    // element is written bare - java asks the element for its text.
    Array<String> words = { String("x"), String() };
    ASSERT_EQ(NOERROR, Arrays::ToString(words, text));
    EXPECT_STREQ("[x, null]", text.string());
}

TEST(ArraysTest, DeepToStringWritesEveryRow)
{
    Array<String> first = { String("a"), String("b") };
    Array<String> second = { String("c") };
    Array<Array<String>> rows(3);
    rows.Set(0, first);
    rows.Set(1, second);
    // What is left as it comes is a row that is not there, which reads as null.

    String text;
    ASSERT_EQ(NOERROR, Arrays::DeepToString(rows, text));
    EXPECT_STREQ("[[a, b], [c], null]", text.string());

    Array<Array<String>> none;
    ASSERT_EQ(NOERROR, Arrays::DeepToString(none, text));
    EXPECT_STREQ("null", text.string());

    Array<Array<String>> empty(0);
    ASSERT_EQ(NOERROR, Arrays::DeepToString(empty, text));
    EXPECT_STREQ("[]", text.string());
}

TEST(ArraysTest, DeepHashCodeCountsTheRows)
{
    Array<String> first = { String("a"), String("b") };
    Array<String> second = { String("c") };
    Array<Array<String>> rows(2);
    rows.Set(0, first);
    rows.Set(1, second);

    // The hash of an array whose elements are arrays is the same bootstrap as
    // the one of an array of objects, each row hashed as a row.
    // The bootstrap java uses: 1, then 31 * what stands so far + the next.
    unsigned one = (unsigned)Arrays::GetHashCode(first);
    unsigned other = (unsigned)Arrays::GetHashCode(second);
    Integer expected = (Integer)(31u * (31u + one) + other);
    EXPECT_EQ(expected, Arrays::DeepHashCode(rows));

    // A row that is not there counts as nothing, and an array that is not
    // there hashes as nothing.
    Array<Array<String>> withNone(2);
    withNone.Set(0, first);
    // The second row is left as it comes: a row that is not there.
    EXPECT_EQ((Integer)(31u * (31u + one)), Arrays::DeepHashCode(withNone));
    Array<Array<String>> none;
    EXPECT_EQ(0, Arrays::DeepHashCode(none));
}

TEST(ArraysTest, ToStringOfEverythingIsWhatJavaWrites)
{
    // Every kind of element written as java writes it, which is the check that
    // the text of an array is the text of its elements and not something else.
    Array<Long> longs = { 10LL, -20LL };
    String text;
    ASSERT_EQ(NOERROR, Arrays::ToString(longs, text));
    EXPECT_STREQ("[10, -20]", text.string());

    Array<Byte> bytes = { 1, 2 };
    ASSERT_EQ(NOERROR, Arrays::ToString(bytes, text));
    EXPECT_STREQ("[1, 2]", text.string());

    Array<Short> shorts = { 3, 4 };
    ASSERT_EQ(NOERROR, Arrays::ToString(shorts, text));
    EXPECT_STREQ("[3, 4]", text.string());

    Array<Float> floats = { 1.25f };
    ASSERT_EQ(NOERROR, Arrays::ToString(floats, text));
    EXPECT_STREQ("[1.25]", text.string());

    // One element is written with no comma in sight, and an array of one
    // character is written as that character.
    Array<Char> one = { U'z' };
    ASSERT_EQ(NOERROR, Arrays::ToString(one, text));
    EXPECT_STREQ("[z]", text.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}



//---- What java answers to a scripted run over a list made of an array ----

using como::util::IIterator;

/** The name java gives to what a call was refused with. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::E_UNSUPPORTED_OPERATION_EXCEPTION) {
        return String("UnsupportedOperationException");
    }
    if (ec == como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("ArrayIndexOutOfBoundsException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("IndexOutOfBoundsException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::core::E_ILLEGAL_STATE_EXCEPTION) {
        return String("IllegalStateException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String::Format("%d", ec);
}

static void AppendAnswer(
    /* [in, out] */ String& out,
    /* [in] */ const String& answer)
{
    if (out.GetLength() > 0) {
        out += String("|");
    }
    out += answer;
}

static void AppendDone(
    /* [in, out] */ String& out)
{
    AppendAnswer(out, String("-"));
}

static void AppendWhether(
    /* [in, out] */ String& out,
    /* [in] */ Boolean value)
{
    AppendAnswer(out, value ? String("true") : String("false"));
}

static void AppendNumber(
    /* [in, out] */ String& out,
    /* [in] */ Integer value)
{
    AppendAnswer(out, String::Format("%d", value));
}

/** What one element says of itself, or ~ when there is none. */
static String TextOf(
    /* [in] */ IInterface* obj)
{
    return (nullptr == obj) ? String("~") : Object::ToString(obj);
}

/** A value written as a number, or ~ for the one that is not there. */
static AutoPtr<IInterface> BoxedIn(
    /* [in] */ const String& token)
{
    if (token.Equals("~")) {
        return nullptr;
    }
    return CoreUtils::Box(atoi(token.string()));
}

/** Everything the array holds, in the order it holds it. */
static String JoinedArray(
    /* [in] */ const Array<IInterface*>& all)
{
    String seen("");
    for (Long i = 0;  i < all.GetLength();  i++) {
        if (seen.GetLength() > 0) {
            seen += String(".");
        }
        seen += TextOf(all[i]);
    }
    return (seen.GetLength() == 0) ? String("-") : seen;
}

/** Everything a walk over the list hands over. */
static String JoinedWalk(
    /* [in] */ IIterator* it)
{
    String seen("");
    for (;;) {
        AutoPtr<IInterface> one;
        if (FAILED(it->Next(one))) {
            break;
        }
        if (seen.GetLength() > 0) {
            seen += String(".");
        }
        seen += TextOf(one);
    }
    return (seen.GetLength() == 0) ? String("-") : seen;
}

/** The numbers a comma list names, in that order: a gathering to ask for. */
static Array<IInterface*> NumbersNamed(
    /* [in] */ const String& commaList)
{
    std::vector<String> values;
    if (commaList.GetLength() > 0) {
        Integer at = 0;
        for (;;) {
            Integer comma = commaList.IndexOf(",", at);
            if (comma < 0) {
                values.push_back(commaList.Substring(at, commaList.GetLength()));
                break;
            }
            values.push_back(commaList.Substring(at, comma));
            at = comma + 1;
        }
    }
    Array<IInterface*> named((Long)values.size());
    for (size_t i = 0;  i < values.size();  i++) {
        named.Set((Long)i, BoxedIn(values[i]).Get());
    }
    return named;
}

/**
 * One scripted run over a list made of an array, answered the way the java
 * probe answers it.
 */
static String AskOfAListMadeOfAnArray(
    /* [in] */ const char* row)
{
    Array<IInterface*> array;
    AutoPtr<IList> list;
    AutoPtr<IList> window;
    AutoPtr<IIterator> it;
    String out;

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        Integer colon = step.IndexOf(":");
        String op = (colon < 0) ? step : step.Substring(0, colon);
        String rest = (colon < 0) ? String("")
                                  : step.Substring(colon + 1, step.GetLength());

        if (op.Equals("a")) {
            std::vector<String> values;
            if (rest.GetLength() > 0) {
                Integer at = 0;
                for (;;) {
                    Integer comma = rest.IndexOf(",", at);
                    if (comma < 0) {
                        values.push_back(rest.Substring(at, rest.GetLength()));
                        break;
                    }
                    values.push_back(rest.Substring(at, comma));
                    at = comma + 1;
                }
            }
            array = Array<IInterface*>((Long)values.size());
            for (size_t i = 0;  i < values.size();  i++) {
                array.Set((Long)i, BoxedIn(values[i]).Get());
            }
            list = nullptr;
            window = nullptr;
            it = nullptr;
            ECode ec = Arrays::AsList(array, &list);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
            continue;
        }
        if (op.Equals("arr")) {
            AppendAnswer(out, JoinedArray(array));
            continue;
        }

        if (nullptr == list.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }

        if (op.Equals("gt")) {
            AutoPtr<IInterface> one;
            ECode ec = list->Get(atoi(rest.string()), one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : TextOf(one));
        }
        else if (op.Equals("st")) {
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> one = BoxedIn(rest.Substring(comma + 1, rest.GetLength()));
            IInterface* prev = nullptr;
            ECode ec = list->Set(atoi(rest.Substring(0, comma).string()), one, &prev);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, TextOf(prev));
            }
            if (nullptr != prev) {
                prev->Release();
            }
        }
        else if (op.Equals("sz")) {
            Integer size = -1;
            ECode ec = list->GetSize(size);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendNumber(out, size);
            }
        }
        else if (op.Equals("ie")) {
            Boolean empty = false;
            ECode ec = list->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, empty);
            }
        }
        else if (op.Equals("add")) {
            Boolean changed = false;
            ECode ec = list->Add(BoxedIn(rest), &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (op.Equals("adi")) {
            Integer comma = rest.IndexOf(",");
            ECode ec = list->Add(atoi(rest.Substring(0, comma).string()),
                    BoxedIn(rest.Substring(comma + 1, rest.GetLength())));
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendDone(out);
            }
        }
        else if (op.Equals("rm")) {
            Boolean changed = false;
            ECode ec = list->Remove(BoxedIn(rest), &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (op.Equals("rmi")) {
            IInterface* taken = nullptr;
            ECode ec = list->Remove(atoi(rest.string()), &taken);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, TextOf(taken));
            }
            if (nullptr != taken) {
                taken->Release();
            }
        }
        else if (op.Equals("cl")) {
            ECode ec = list->Clear();
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
        }
        else if (op.Equals("ra") || op.Equals("rt")) {
            AutoPtr<IList> made;
            AutoPtr<ICollection> gathering;
            ECode ec;
            if (rest.Equals("self")) {
                gathering = ICollection::Probe(list.Get());
                ec = (nullptr == gathering.Get())
                        ? como::core::E_NULL_POINTER_EXCEPTION : NOERROR;
            }
            else {
                ec = Arrays::AsList(NumbersNamed(rest), &made);
                if (SUCCEEDED(ec)) {
                    gathering = ICollection::Probe(made.Get());
                }
            }
            if (SUCCEEDED(ec)) {
                Boolean changed = false;
                ec = op.Equals("ra") ? list->RemoveAll(gathering, &changed)
                                     : list->RetainAll(gathering, &changed);
                if (SUCCEEDED(ec)) {
                    AppendWhether(out, changed);
                    continue;
                }
            }
            AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
        }
        else if (op.Equals("ct")) {
            Boolean held = false;
            ECode ec = list->Contains(BoxedIn(rest), held);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, held);
            }
        }
        else if (op.Equals("io")) {
            Integer index = -1;
            ECode ec = list->IndexOf(BoxedIn(rest), index);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendNumber(out, index);
            }
        }
        else if (op.Equals("ta")) {
            Array<IInterface*>* held = nullptr;
            ECode ec = list->ToArray(&held);
            if (FAILED(ec) || (nullptr == held)) {
                if (nullptr != held) {
                    delete held;
                }
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, JoinedArray(*held));
                delete held;
            }
        }
        else if (op.Equals("str")) {
            String text;
            ECode ec = IObject::Probe(list.Get())->ToString(text);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec) : text);
        }
        else if (op.Equals("lk")) {
            it = nullptr;
            ECode ec = list->GetIterator(it);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
        }
        else if (op.Equals("in")) {
            AutoPtr<IInterface> one;
            ECode ec = it->Next(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : TextOf(one));
        }
        else if (op.Equals("ih")) {
            Boolean hasNext = false;
            ECode ec = it->HasNext(hasNext);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, hasNext);
            }
        }
        else if (op.Equals("ir")) {
            ECode ec = it->Remove();
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
        }
        else if (op.Equals("sub")) {
            Integer comma = rest.IndexOf(",");
            window = nullptr;
            ECode ec = list->SubList(atoi(rest.Substring(0, comma).string()),
                    atoi(rest.Substring(comma + 1, rest.GetLength()).string()), window);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
        }
        else if (op.Equals("sset")) {
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> one = BoxedIn(rest.Substring(comma + 1, rest.GetLength()));
            ECode ec = (nullptr == window.Get())
                    ? como::core::E_NULL_POINTER_EXCEPTION
                    : window->Set(atoi(rest.Substring(0, comma).string()), one, nullptr);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfAListMadeOfAnArray {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfAListMadeOfAnArray
        JAVA_ANSWERED_OF_A_LIST_MADE_OF_AN_ARRAY[] = {
    { "a:1,2,3;sz;ie;str;ta;gt:0;gt:2;gt:3;gt:-1", "-|3|false|[1, 2, 3]|1.2.3|1|3|!ArrayIndexOutOfBoundsException|!ArrayIndexOutOfBoundsException" },
    { "a;sz;ie;str;ta;gt:0", "-|0|true|[]|-|!ArrayIndexOutOfBoundsException" },
    { "a:1,2,3;st:1,9;st:0,7;arr;str", "-|2|1|7.9.3|[7, 9, 3]" },
    { "a:1,2,3;st:3,9;st:-1,9;arr", "-|!ArrayIndexOutOfBoundsException|!ArrayIndexOutOfBoundsException|1.2.3" },
    { "a:1,2,3;add:4;sz;arr;str", "-|!UnsupportedOperationException|3|1.2.3|[1, 2, 3]" },
    { "a:1,2,3;adi:0,4;sz;arr", "-|!UnsupportedOperationException|3|1.2.3" },
    { "a:1,2,3;rm:2;sz;arr;str", "-|!UnsupportedOperationException|3|1.2.3|[1, 2, 3]" },
    { "a:1,2,3;rmi:1;sz;arr;str", "-|!UnsupportedOperationException|3|1.2.3|[1, 2, 3]" },
    { "a:1,2,3;cl;sz;arr;str", "-|!UnsupportedOperationException|3|1.2.3|[1, 2, 3]" },
    { "a:1,2,3;ra:1;sz;arr;str", "-|!UnsupportedOperationException|3|1.2.3|[1, 2, 3]" },
    { "a:1,2,3;ra:9;sz;arr", "-|false|3|1.2.3" },
    { "a:1,2,3;ra:;sz;arr", "-|false|3|1.2.3" },
    { "a:1,2,3;ra:self;sz;arr", "-|!UnsupportedOperationException|3|1.2.3" },
    { "a:1,2,3;rt:1;sz;arr;str", "-|!UnsupportedOperationException|3|1.2.3|[1, 2, 3]" },
    { "a:1,2,3;rt:1,2;sz;arr", "-|!UnsupportedOperationException|3|1.2.3" },
    { "a:1,2,3;rt:9;sz;arr", "-|!UnsupportedOperationException|3|1.2.3" },
    { "a:1,2,3;rt:;sz;arr", "-|!UnsupportedOperationException|3|1.2.3" },
    { "a:1,2,3;rt:self;sz;arr", "-|false|3|1.2.3" },
    { "a:1,2,3;ct:2;ct:9;ct:~;io:2;io:9;io:~", "-|true|false|false|1|-1|-1" },
    { "a:1,2,1;io:1;ct:1", "-|0|true" },
    { "a:1,2,3;str;ta", "-|[1, 2, 3]|1.2.3" },
    { "a:1,2,3;lk;ih;in;ih;in;ir;sz;arr;str", "-|-|true|1|true|2|!UnsupportedOperationException|3|1.2.3|[1, 2, 3]" },
    { "a:1,2,3;lk;ir;sz;arr", "-|-|!UnsupportedOperationException|3|1.2.3" },
    { "a:1,2,3;lk;in;in;in;in;sz", "-|-|1|2|3|!NoSuchElementException|3" },
    { "a:1,2,3;sub:1,3;sset:0,9;arr;str", "-|-|-|1.9.3|[1, 9, 3]" },
    { "a:1,2,3;sub:1,3;sset:2,9;arr", "-|-|!IndexOutOfBoundsException|1.2.3" },
    { "a:1,2,3;sub:2,1;arr", "-|!IllegalArgumentException|1.2.3" },
    { "a:1,2,3;sub:0,3;sz", "-|-|3" },
    { "a:1,2,3;ta;arr", "-|1.2.3|1.2.3" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_LIST_MADE_OF_AN_ARRAY \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_LIST_MADE_OF_AN_ARRAY) / \
               sizeof(JAVA_ANSWERED_OF_A_LIST_MADE_OF_AN_ARRAY[0])))


TEST(ArraysTest, WhatJavaAnswersToEachOfTheseRunsOverAListMadeOfAnArray)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_A_LIST_MADE_OF_AN_ARRAY;  i++) {
        String got = AskOfAListMadeOfAnArray(
                JAVA_ANSWERED_OF_A_LIST_MADE_OF_AN_ARRAY[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_LIST_MADE_OF_AN_ARRAY[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_LIST_MADE_OF_AN_ARRAY[i].spec;
    }
}

//-------------------------------------------------------------------------
// What java answers for the runs, the copies and the hashes. Every expected
// value below was read off java 17 on this machine.
//-------------------------------------------------------------------------

TEST(ArraysTest, WhatJavaAnswersOfTheRunsTheCopiesAndTheHashes)
{
    // A run of a fill: from is included, to is not, and the two ways a run can
    // be wrong are told apart - backwards is IllegalArgumentException, out of
    // the array is ArrayIndexOutOfBoundsException.
    {
        Array<Integer> three(3);
        three[0] = 1; three[1] = 2; three[2] = 3;
        EXPECT_EQ(NOERROR, Arrays::Fill(three, 1, 2, 9));
        EXPECT_EQ(1, three[0]);
        EXPECT_EQ(9, three[1]) << "java fills from the first place on, to the second";
        EXPECT_EQ(3, three[2]);

        // A run of nothing writes nothing.
        EXPECT_EQ(NOERROR, Arrays::Fill(three, 2, 2, 7));
        EXPECT_EQ(3, three[2]);

        EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, Arrays::Fill(three, 2, 1, 7))
                << "java answers IllegalArgumentException when the run runs backwards";
        EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                  Arrays::Fill(three, -1, 2, 7));
        EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                  Arrays::Fill(three, 0, 4, 7));
    }

    // copyOf: the new length may be longer (the rest is nothing) or shorter,
    // and a length below nothing is the length of an array that cannot exist.
    {
        Array<Integer> three(3);
        three[0] = 1; three[1] = 2; three[2] = 3;

        Array<Integer>* longer = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOf(three, 5, &longer));
        ASSERT_TRUE(longer != nullptr);
        EXPECT_EQ((Long)5, longer->GetLength());
        EXPECT_EQ(1, (*longer)[0]);
        EXPECT_EQ(3, (*longer)[2]);
        EXPECT_EQ(0, (*longer)[4]) << "the places past what there was are nothing";
        delete longer;

        Array<Integer>* shorter = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOf(three, 1, &shorter));
        ASSERT_TRUE(shorter != nullptr);
        EXPECT_EQ((Long)1, shorter->GetLength());
        EXPECT_EQ(1, (*shorter)[0]);
        delete shorter;

        Array<Integer>* nothing = nullptr;
        EXPECT_EQ(como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION,
                  Arrays::CopyOf(three, -1, &nothing))
                << "java answers NegativeArraySizeException, not IllegalArgumentException";
        EXPECT_TRUE(nothing == nullptr);
    }

    // copyOfRange: the end of the run may be past the end of the array, and
    // the places past it are nothing; where the run begins may not.
    {
        Array<Integer> three(3);
        three[0] = 1; three[1] = 2; three[2] = 3;

        Array<Integer>* run = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOfRange(three, 1, 5, &run));
        ASSERT_TRUE(run != nullptr);
        EXPECT_EQ((Long)4, run->GetLength());
        EXPECT_EQ(2, (*run)[0]);
        EXPECT_EQ(3, (*run)[1]);
        EXPECT_EQ(0, (*run)[2]) << "the places past the array are nothing";
        EXPECT_EQ(0, (*run)[3]);
        delete run;

        run = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOfRange(three, 0, 4, &run));
        ASSERT_TRUE(run != nullptr);
        EXPECT_EQ((Long)4, run->GetLength()) << "java lets the run end past the array";
        delete run;

        // A run of nothing is an array of nothing, and one that starts at the
        // end is the same as one of nothing.
        run = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOfRange(three, 3, 5, &run));
        ASSERT_TRUE(run != nullptr);
        EXPECT_EQ((Long)2, run->GetLength());
        EXPECT_EQ(0, (*run)[0]);
        delete run;

        run = nullptr;
        ASSERT_EQ(NOERROR, Arrays::CopyOfRange(three, 3, 3, &run));
        ASSERT_TRUE(run != nullptr);
        EXPECT_EQ((Long)0, run->GetLength());
        delete run;

        Array<Integer>* refused = nullptr;
        EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
                  Arrays::CopyOfRange(three, 2, 1, &refused));
        EXPECT_TRUE(refused == nullptr) << "nothing is answered when the run runs backwards";
        EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                  Arrays::CopyOfRange(three, -1, 2, &refused));
        EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                  Arrays::CopyOfRange(three, 4, 5, &refused))
                << "a run that begins past the array is not one java copies";
    }

    // asList: a list that has the places of the array and lets them be
    // written, but not grown or shrunk.
    {
        // The places are written through Set: an array of handles does not
        // take a reference of what the bracket is given, and what was boxed
        // there is let go of as soon as the statement ends.
        Array<IInterface*> array(3);
        array.Set(0, CoreUtils::Box((Integer)1));
        array.Set(1, CoreUtils::Box((Integer)2));
        array.Set(2, CoreUtils::Box((Integer)3));

        AutoPtr<IList> list;
        ASSERT_EQ(NOERROR, Arrays::AsList(array, (IList**)&list));
        ASSERT_TRUE(list != nullptr);

        String said = Object::ToString(list);
        EXPECT_STREQ("[1, 2, 3]", said.string());

        Integer where = -1;
        EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box((Integer)2), where));
        EXPECT_EQ(1, where);

        // The place may be written, and the array sees it.
        EXPECT_EQ(NOERROR, list->Set(0, CoreUtils::Box((Integer)9), nullptr));
        Integer first = 0;
        EXPECT_EQ(NOERROR, IInteger::Probe(array[0])->GetValue(first));
        EXPECT_EQ(9, first) << "what is written through the list is written into the array";

        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
                  ICollection::Probe(list.Get())->Add(CoreUtils::Box((Integer)4), nullptr));
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, list->Remove(0, nullptr));
    }

    // The hashes java works out for each kind of array.
    {
        Array<Integer> ints(3);
        ints[0] = 1; ints[1] = 2; ints[2] = 3;
        EXPECT_EQ(30817, Arrays::GetHashCode(ints));

        Array<Long> longs(3);
        longs[0] = 1; longs[1] = -1; longs[2] = 0x100000000LL;
        EXPECT_EQ(30753, Arrays::GetHashCode(longs))
                << "a long is folded into an int the way java folds it";

        Array<Byte> bytes(3);
        bytes[0] = 1; bytes[1] = -1; bytes[2] = 127;
        EXPECT_EQ(30848, Arrays::GetHashCode(bytes));

        Array<Char> chars(2);
        chars[0] = U'a'; chars[1] = (Char)0x4E2D;
        EXPECT_EQ(23981, Arrays::GetHashCode(chars));

        Array<Short> shorts(2);
        shorts[0] = 1; shorts[1] = -1;
        EXPECT_EQ(991, Arrays::GetHashCode(shorts));

        Array<Boolean> booleans(3);
        booleans[0] = true; booleans[1] = false; booleans[2] = true;
        EXPECT_EQ(1252360, Arrays::GetHashCode(booleans))
                << "true is 1231 and false is 1237, the numbers java uses";

        Array<Double> doubles(3);
        doubles[0] = 1.5; doubles[1] = -0.0; doubles[2] = std::numeric_limits<Double>::quiet_NaN();
        EXPECT_EQ(569406559, Arrays::GetHashCode(doubles));

        Array<Float> floats(3);
        floats[0] = 1.5f; floats[1] = -0.0f; floats[2] = std::numeric_limits<Float>::quiet_NaN();
        EXPECT_EQ(1333818463, Arrays::GetHashCode(floats));

        Array<IInterface*> objects(3);
        objects.Set(0, CoreUtils::Box(String("a")));
        objects.Set(1, nullptr);
        objects.Set(2, CoreUtils::Box((Integer)3));
        EXPECT_EQ(123011, Arrays::GetHashCode(objects))
                << "what is not there hashes as nothing";

        // An array that holds nothing is not the same as an array that is not
        // there: java's hash of one that holds nothing is 1.
        Array<Integer> empty(0);
        ASSERT_FALSE(empty.IsNull());
        EXPECT_EQ(1, Arrays::GetHashCode(empty)) << "java's hash of an empty array is 1";

        // An array that is not there has no answer in java at all (it answers
        // NullPointerException); this tree answers 0, which is written down
        // here so that a change of it is seen.
        Array<Integer> absent;
        ASSERT_TRUE(absent.IsNull());
        EXPECT_EQ(0, Arrays::GetHashCode(absent));
    }

    // What an array is written as.
    {
        Array<Integer> three(3);
        three[0] = 1; three[1] = 2; three[2] = 3;
        String said;
        EXPECT_EQ(NOERROR, Arrays::ToString(three, said));
        EXPECT_STREQ("[1, 2, 3]", said.string());

        Array<Integer> none(0);
        EXPECT_EQ(NOERROR, Arrays::ToString(none, said));
        EXPECT_STREQ("[]", said.string()) << "an array of nothing is not the same as none";

        Array<Integer> absent;
        EXPECT_EQ(NOERROR, Arrays::ToString(absent, said));
        EXPECT_STREQ("null", said.string()) << "java writes a null array as null";
    }

    // The sort of a run, and the sort the other way round.
    {
        Array<Integer> five(5);
        five[0] = 5; five[1] = 4; five[2] = 3; five[3] = 2; five[4] = 1;
        EXPECT_EQ(NOERROR, Arrays::Sort(five, 1, 4));
        EXPECT_EQ(5, five[0]) << "the place before the run is not touched";
        EXPECT_EQ(2, five[1]);
        EXPECT_EQ(3, five[2]);
        EXPECT_EQ(4, five[3]);
        EXPECT_EQ(1, five[4]) << "the place after the run is not touched";

        EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, Arrays::Sort(five, 2, 1));

        Array<IInterface*> words(3);
        words.Set(0, CoreUtils::Box(String("b")));
        words.Set(1, CoreUtils::Box(String("a")));
        words.Set(2, CoreUtils::Box(String("c")));
        AutoPtr<IComparator> backwards = Collections::ReverseOrder();
        ASSERT_TRUE(backwards != nullptr);
        EXPECT_EQ(NOERROR, Arrays::Sort(words, 0, 3, backwards));
        String first = CoreUtils::Unbox(como::core::ICharSequence::Probe(words[0]));
        String second = CoreUtils::Unbox(como::core::ICharSequence::Probe(words[1]));
        String third = CoreUtils::Unbox(como::core::ICharSequence::Probe(words[2]));
        EXPECT_STREQ("c", first.string());
        EXPECT_STREQ("b", second.string());
        EXPECT_STREQ("a", third.string());
    }

    // A long array searched for a key that is not there.
    {
        Array<Long> sorted(3);
        sorted[0] = 1; sorted[1] = 3; sorted[2] = 5;
        EXPECT_EQ(-2, Arrays::BinarySearch(sorted, 2L))
                << "java answers -(insertion point) - 1";
    }

    // A run of booleans set to one thing.
    {
        Array<Boolean> flags(3);
        flags[0] = false; flags[1] = false; flags[2] = false;
        EXPECT_EQ(NOERROR, Arrays::Fill(flags, true));
        EXPECT_TRUE(flags[0] && flags[1] && flags[2]);
    }
}
