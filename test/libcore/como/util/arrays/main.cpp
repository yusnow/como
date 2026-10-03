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
#include "como/util/Arrays.h"
#include "como/util/Collections.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <climits>
#include <cmath>

using namespace como;
using como::core::CoreUtils;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::util::Arrays;
using como::util::Collections;
using como::util::IComparator;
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

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, Arrays::CopyOf(original, -1, &copyHeld));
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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
