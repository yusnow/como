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

#include "test/support/Support_ListTest.h"
#include "como.core.CInteger.h"
#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como/core/CoreUtils.h"
#include "como.util.CArrayList.h"
#include "como.util.CVector.h"
#include "como.util.ICollection.h"
#include "como.util.IEnumeration.h"
#include "como.util.IIterator.h"
#include "como.util.IArrayList.h"
#include "como.util.IList.h"
#include "como.util.IListIterator.h"
#include "como.util.ISet.h"
#include "como.util.IVector.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CInteger;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::test::Support_ListTest;
using como::util::CArrayList;
using como::util::CVector;
using como::util::IArrayList;
using como::util::ICollection;
using como::util::IEnumeration;
using como::util::IID_IArrayList;
using como::util::IID_ISet;
using como::util::IID_IVector;
using como::util::IIterator;
using como::util::IList;
using como::util::IListIterator;
using como::util::IVector;

static AutoPtr<IInterface> BoxInt(
    /* [in] */ Integer value)
{
    return CoreUtils::Box(value);
}

static Integer UnboxInt(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(IInteger::Probe(obj));
}

static AutoPtr<IVector> NewVector()
{
    AutoPtr<IVector> vector;
    ECode ec = CVector::New(IID_IVector, (IInterface**)&vector);
    EXPECT_EQ(NOERROR, ec);
    return vector;
}

/** Fills a vector with the numbers 0 to count - 1, in that order. */
static AutoPtr<IVector> NewVectorOfNumbers(
    /* [in] */ Integer count)
{
    AutoPtr<IVector> vector = NewVector();
    if (nullptr == vector.Get()) {
        return vector;
    }
    for (Integer i = 0; i < count; i++) {
        EXPECT_EQ(NOERROR, vector->Add(BoxInt(i)));
    }
    return vector;
}

/** Says whether the list holds the numbers 0 to count - 1 in that order. */
static void ExpectNumbersInOrder(
    /* [in] */ IList* list,
    /* [in] */ Integer count)
{
    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(count, size);

    for (Integer i = 0; i < count; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj)) << "index: " << i;
        ASSERT_NE(nullptr, obj.Get()) << "index: " << i;
        EXPECT_EQ(i, UnboxInt(obj)) << "index: " << i;
    }
}

/** The same, said of the vector as the component answers it. */
static void ExpectNumbersInOrder(
    /* [in] */ IVector* vector,
    /* [in] */ Integer count)
{
    ExpectNumbersInOrder(IList::Probe(vector), count);
}

TEST(VectorTest, TestConstructor)
{
    AutoPtr<IVector> tv;
    CVector::New(100, IID_IVector, (IInterface**)&tv);
    for (Integer i = 0; i < 100; i++) {
        AutoPtr<IInteger> intObj;
        CInteger::New(i, IID_IInteger, (IInterface**)&intObj);
        tv->AddElement(intObj);
    }
    AutoPtr<Support_ListTest> support = new Support_ListTest(IList::Probe(tv));
    support->RunTest();

    tv = nullptr;
    CVector::New(200, IID_IVector, (IInterface**)&tv);
    for (Integer i = -50; i < 150; i++) {
        AutoPtr<IInteger> intObj;
        CInteger::New(i, IID_IInteger, (IInterface**)&intObj);
        tv->AddElement(intObj);
    }
    AutoPtr<IList> subList;
    tv->SubList(50, 150, subList);
    support = new Support_ListTest(subList);
    support->RunTest();

    tv = nullptr;
    CVector::New(IID_IVector, (IInterface**)&tv);
    Integer size;
    tv->GetSize(size);
    EXPECT_EQ(0, size);
    Integer capacity;
    tv->GetCapacity(capacity);
    EXPECT_EQ(10, capacity);
}

/**
 * The metadata of the component must be able to describe the coclass: it
 * is what the FFI and the RPC resolve a method against. A vector is also a
 * plain list and a plain collection, and it is empty when it is made.
 */
TEST(VectorTest, TestIsRegisteredAsVector)
{
    AutoPtr<IVector> vector = NewVector();
    ASSERT_NE(nullptr, vector.Get());

    EXPECT_NE(nullptr, IList::Probe(vector.Get()));
    EXPECT_NE(nullptr, ICollection::Probe(vector.Get()));

    Integer size = -1;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, vector->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // A vector made with a stated room, and one made with a room and a
    // step to grow by, hold that room; one made with no room stated holds
    // ten.
    Integer capacity = -1;
    EXPECT_EQ(NOERROR, vector->GetCapacity(capacity));
    EXPECT_EQ(10, capacity);

    AutoPtr<IVector> withRoom;
    EXPECT_EQ(NOERROR, CVector::New(4, IID_IVector, (IInterface**)&withRoom));
    ASSERT_NE(nullptr, withRoom.Get());
    EXPECT_EQ(NOERROR, withRoom->GetCapacity(capacity));
    EXPECT_EQ(4, capacity);

    AutoPtr<IVector> withStep;
    EXPECT_EQ(NOERROR, CVector::New(2, 3, IID_IVector,
            (IInterface**)&withStep));
    ASSERT_NE(nullptr, withStep.Get());
    EXPECT_EQ(NOERROR, withStep->GetCapacity(capacity));
    EXPECT_EQ(2, capacity);

    // A vector made out of a collection holds what the collection holds.
    AutoPtr<IArrayList> source;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());
    EXPECT_EQ(NOERROR, source->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, source->Add(BoxInt(2)));

    AutoPtr<IVector> fromCollection;
    EXPECT_EQ(NOERROR, CVector::New(ICollection::Probe(source), IID_IVector,
            (IInterface**)&fromCollection));
    ASSERT_NE(nullptr, fromCollection.Get());
    EXPECT_EQ(NOERROR, fromCollection->GetSize(size));
    EXPECT_EQ(2, size);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, fromCollection->Get(1, obj));
    EXPECT_EQ(2, UnboxInt(obj));

    // A room that is not one, and a collection of nothing at all, are not
    // the making of a vector.
    AutoPtr<IVector> refused;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            CVector::New(-1, IID_IVector, (IInterface**)&refused));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CVector::New((ICollection*)nullptr, IID_IVector,
            (IInterface**)&refused));
}

/**
 * What is added to the end of the list is answered for in the order it was
 * added, and an index that is not one of the list is not answered for at
 * all.
 */
TEST(VectorTest, TestWhatIsAddedIsAnsweredForInItsOrder)
{
    AutoPtr<IVector> vector = NewVectorOfNumbers(3);
    ASSERT_NE(nullptr, vector.Get());
    ExpectNumbersInOrder(vector, 3);

    // AddElement is the older name of the same call.
    EXPECT_EQ(NOERROR, vector->AddElement(BoxInt(3)));
    ExpectNumbersInOrder(vector, 4);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, vector->GetElementAt(3, obj));
    EXPECT_EQ(3, UnboxInt(obj));

    // An index that is not one of the list is not answered for, and it is
    // not put in at either.
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->Get(-1, obj));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->Get(4, obj));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->GetElementAt(4, obj));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->Add(-1, BoxInt(9)));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->Add(5, BoxInt(9)));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->InsertElementAt(BoxInt(9), 5));
    ExpectNumbersInOrder(vector, 4);
}

/**
 * What is put in at an index goes in in front of what is there, and what
 * is behind it moves one place up.
 */
TEST(VectorTest, TestAnElementPutInAtAnIndexMovesTheRestUp)
{
    AutoPtr<IVector> vector = NewVectorOfNumbers(3);
    ASSERT_NE(nullptr, vector.Get());

    EXPECT_EQ(NOERROR, vector->Add(1, BoxInt(100)));

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, vector->Get(0, obj));
    EXPECT_EQ(0, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(1, obj));
    EXPECT_EQ(100, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(2, obj));
    EXPECT_EQ(1, UnboxInt(obj));

    // InsertElementAt is the older name of the same call.
    EXPECT_EQ(NOERROR, vector->InsertElementAt(BoxInt(200), 0));
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(0, obj));
    EXPECT_EQ(200, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(1, obj));
    EXPECT_EQ(0, UnboxInt(obj));
}

/**
 * What Set puts in takes the place of what is there, and what it takes the
 * place of is answered to the caller.
 */
TEST(VectorTest, TestSetPutsAnElementInThePlaceOfAnother)
{
    AutoPtr<IVector> vector = NewVectorOfNumbers(3);
    ASSERT_NE(nullptr, vector.Get());

    AutoPtr<IInterface> prevObj;
    EXPECT_EQ(NOERROR, vector->Set(1, BoxInt(100), &prevObj));
    ASSERT_NE(nullptr, prevObj.Get());
    EXPECT_EQ(1, UnboxInt(prevObj));

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, vector->Get(1, obj));
    EXPECT_EQ(100, UnboxInt(obj));

    // SetElementAt is the older name of the same call, and it does not
    // answer what was there.
    EXPECT_EQ(NOERROR, vector->SetElementAt(BoxInt(200), 2));
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(2, obj));
    EXPECT_EQ(200, UnboxInt(obj));

    Integer size = -1;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(3, size);

    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->Set(-1, BoxInt(9)));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->Set(3, BoxInt(9)));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->SetElementAt(BoxInt(9), 3));
}

/**
 * The head and the tail of the list are answered without an index, and an
 * empty list answers neither of them.
 */
TEST(VectorTest, TestTheHeadAndTheTailOfTheList)
{
    AutoPtr<IVector> vector = NewVectorOfNumbers(3);
    ASSERT_NE(nullptr, vector.Get());

    AutoPtr<IInterface> first, last;
    EXPECT_EQ(NOERROR, vector->GetFirstElement(first));
    EXPECT_EQ(0, UnboxInt(first));
    EXPECT_EQ(NOERROR, vector->GetLastElement(last));
    EXPECT_EQ(2, UnboxInt(last));

    // An empty list has neither a head nor a tail to answer.
    AutoPtr<IVector> none = NewVector();
    ASSERT_NE(nullptr, none.Get());
    AutoPtr<IInterface> noFirst, noLast;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            none->GetFirstElement(noFirst));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            none->GetLastElement(noLast));
}

/**
 * An element is found by what it is, either from the first element on or
 * from a place a caller states, and either forwards or backwards; what is
 * not in the list is answered as -1.
 */
TEST(VectorTest, TestAnElementIsFoundFromAPlaceTheCallerStates)
{
    AutoPtr<IVector> vector = NewVectorOfNumbers(4);
    ASSERT_NE(nullptr, vector.Get());
    EXPECT_EQ(NOERROR, vector->AddElement(BoxInt(0)));

    Integer index = -2;
    EXPECT_EQ(NOERROR, vector->IndexOf(BoxInt(0), index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, vector->LastIndexOf(BoxInt(0), index));
    EXPECT_EQ(4, index);

    // From a place the caller states: what is before it is not looked at.
    EXPECT_EQ(NOERROR, vector->IndexOf(BoxInt(0), 1, index));
    EXPECT_EQ(4, index);
    EXPECT_EQ(NOERROR, vector->LastIndexOf(BoxInt(0), 3, index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, vector->IndexOf(BoxInt(9), index));
    EXPECT_EQ(-1, index);
    EXPECT_EQ(NOERROR, vector->IndexOf(BoxInt(0), 5, index));
    EXPECT_EQ(-1, index);

    // A place before the beginning, and one past the end, are not places
    // to look from.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->IndexOf(BoxInt(0), -1, index));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->LastIndexOf(BoxInt(0), 5, index));

    Boolean contained = false;
    EXPECT_EQ(NOERROR, vector->Contains(BoxInt(2), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, vector->Contains(BoxInt(9), contained));
    EXPECT_FALSE(contained);
}

/**
 * An element is dropped by what it is and by the index it stands at, and
 * every element of the list is dropped at once.
 */
TEST(VectorTest, TestAnElementIsDropped)
{
    AutoPtr<IVector> vector = NewVector();
    ASSERT_NE(nullptr, vector.Get());
    EXPECT_EQ(NOERROR, vector->AddElement(BoxInt(1)));
    EXPECT_EQ(NOERROR, vector->AddElement(BoxInt(2)));
    EXPECT_EQ(NOERROR, vector->AddElement(BoxInt(1)));

    Boolean dropped = false;
    EXPECT_EQ(NOERROR, vector->RemoveElement(BoxInt(1), &dropped));
    EXPECT_TRUE(dropped);

    Integer index = -2;
    EXPECT_EQ(NOERROR, vector->IndexOf(BoxInt(1), index));
    EXPECT_EQ(1, index);

    // What is not in the list is not dropped, and it is not an error.
    EXPECT_EQ(NOERROR, vector->RemoveElement(BoxInt(9), &dropped));
    EXPECT_FALSE(dropped);

    // The element at an index is dropped, what is behind it moves down,
    // and what was there is answered to the caller.
    AutoPtr<IInterface> removed;
    EXPECT_EQ(NOERROR, vector->Remove(0, &removed));
    ASSERT_NE(nullptr, removed.Get());
    EXPECT_EQ(2, UnboxInt(removed));

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, vector->Get(0, obj));
    EXPECT_EQ(1, UnboxInt(obj));

    EXPECT_EQ(NOERROR, vector->RemoveElementAt(0));
    Integer size = -1;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(0, size);

    // An index that is not one of the list is not dropped either.
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->Remove(0));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->RemoveElementAt(0));

    // Every element of the list is dropped at once, and the older name of
    // Clear does the same.
    AutoPtr<IVector> filled = NewVectorOfNumbers(3);
    ASSERT_NE(nullptr, filled.Get());
    EXPECT_EQ(NOERROR, filled->RemoveAllElements());
    EXPECT_EQ(NOERROR, filled->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, filled->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/**
 * What a collection holds is added to the list, from its end or from an
 * index on, and it is what is kept or dropped by the calls that take a
 * collection.
 */
TEST(VectorTest, TestWhatTheCollectionHoldsIsAddedAndDropped)
{
    AutoPtr<IVector> vector = NewVectorOfNumbers(2);
    AutoPtr<IArrayList> more;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&more));
    ASSERT_NE(nullptr, vector.Get());
    ASSERT_NE(nullptr, more.Get());
    EXPECT_EQ(NOERROR, more->Add(BoxInt(7)));
    EXPECT_EQ(NOERROR, more->Add(BoxInt(8)));

    Boolean changed = false;
    EXPECT_EQ(NOERROR, vector->AddAll(ICollection::Probe(more), &changed));
    EXPECT_TRUE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(4, size);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, vector->Get(3, obj));
    EXPECT_EQ(8, UnboxInt(obj));

    // From an index on: what is there and behind it moves up.
    AutoPtr<IVector> inserted = NewVectorOfNumbers(2);
    ASSERT_NE(nullptr, inserted.Get());
    EXPECT_EQ(NOERROR, inserted->AddAll(0, ICollection::Probe(more),
            &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, inserted->GetSize(size));
    EXPECT_EQ(4, size);
    obj = nullptr;
    EXPECT_EQ(NOERROR, inserted->Get(0, obj));
    EXPECT_EQ(7, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, inserted->Get(1, obj));
    EXPECT_EQ(8, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, inserted->Get(2, obj));
    EXPECT_EQ(0, UnboxInt(obj));

    // An index that is not one of the list is not added at.
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            inserted->AddAll(-1, ICollection::Probe(more)));
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            inserted->AddAll(5, ICollection::Probe(more)));

    // What the collection holds is what is dropped, and what it does not
    // hold is what is kept.
    EXPECT_EQ(NOERROR, vector->RemoveAll(ICollection::Probe(more), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IArrayList> keep;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&keep));
    ASSERT_NE(nullptr, keep.Get());
    EXPECT_EQ(NOERROR, keep->Add(BoxInt(0)));
    EXPECT_EQ(NOERROR, vector->RetainAll(ICollection::Probe(keep), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(1, size);
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(0, obj));
    EXPECT_EQ(0, UnboxInt(obj));

    // Dropping what is not in the list changes nothing at all.
    EXPECT_EQ(NOERROR, vector->RemoveAll(ICollection::Probe(more), &changed));
    EXPECT_FALSE(changed);

    // Every element of the collection is held, and an empty one is held as
    // well.
    Boolean all = false;
    EXPECT_EQ(NOERROR, vector->ContainsAll(ICollection::Probe(keep), all));
    EXPECT_TRUE(all);
    AutoPtr<IArrayList> none;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&none));
    EXPECT_EQ(NOERROR, vector->ContainsAll(ICollection::Probe(none), all));
    EXPECT_TRUE(all);
}

/**
 * The room behind the list is made larger as it fills, and it is what
 * EnsureCapacity, TrimToSize and SetSize answer and change; none of them
 * takes an element out of the list.
 */
TEST(VectorTest, TestTheRoomBehindTheList)
{
    AutoPtr<IVector> vector;
    EXPECT_EQ(NOERROR, CVector::New(2, 3, IID_IVector, (IInterface**)&vector));
    ASSERT_NE(nullptr, vector.Get());

    Integer capacity = -1;
    EXPECT_EQ(NOERROR, vector->GetCapacity(capacity));
    EXPECT_EQ(2, capacity);

    // The list grows by the step it was made with, and not by doubling.
    EXPECT_EQ(NOERROR, vector->Add(BoxInt(0)));
    EXPECT_EQ(NOERROR, vector->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, vector->Add(BoxInt(2)));
    EXPECT_EQ(NOERROR, vector->GetCapacity(capacity));
    EXPECT_EQ(5, capacity);
    ExpectNumbersInOrder(vector, 3);

    // A vector made with no step grows by doubling instead.
    AutoPtr<IVector> doubling;
    EXPECT_EQ(NOERROR, CVector::New(2, IID_IVector, (IInterface**)&doubling));
    ASSERT_NE(nullptr, doubling.Get());
    EXPECT_EQ(NOERROR, doubling->Add(BoxInt(0)));
    EXPECT_EQ(NOERROR, doubling->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, doubling->Add(BoxInt(2)));
    EXPECT_EQ(NOERROR, doubling->GetCapacity(capacity));
    EXPECT_EQ(4, capacity);

    // Room is made for elements that are not there yet.
    EXPECT_EQ(NOERROR, vector->EnsureCapacity(20));
    EXPECT_EQ(NOERROR, vector->GetCapacity(capacity));
    EXPECT_GE(capacity, 20);
    ExpectNumbersInOrder(vector, 3);

    // The room that is not used is given back.
    EXPECT_EQ(NOERROR, vector->TrimToSize());
    EXPECT_EQ(NOERROR, vector->GetCapacity(capacity));
    EXPECT_EQ(3, capacity);
    ExpectNumbersInOrder(vector, 3);

    // The list is made exactly as long as it is told: what is added at the
    // end is clear, and what is at the end is dropped.
    EXPECT_EQ(NOERROR, vector->SetSize(5));
    Integer size = -1;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(5, size);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, vector->Get(4, obj));
    EXPECT_EQ(nullptr, obj.Get());

    EXPECT_EQ(NOERROR, vector->SetSize(2));
    ExpectNumbersInOrder(vector, 2);

    // A size that is less than nothing is no size at all.
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->SetSize(-1));
}

/**
 * The elements are copied into an array a caller holds, and they are
 * answered as an array of their own.
 */
TEST(VectorTest, TestTheElementsAreCopiedAndAnsweredAsAnArray)
{
    AutoPtr<IVector> vector = NewVectorOfNumbers(3);
    ASSERT_NE(nullptr, vector.Get());

    Array<IInterface*> into = Array<IInterface*>(3);
    EXPECT_EQ(NOERROR, vector->CopyInto(into));
    for (Integer i = 0; i < into.GetLength(); i++) {
        EXPECT_EQ(i, UnboxInt(into[i])) << "index: " << i;
    }

    // An array that is too narrow for what is in the list is not filled
    // with part of it.
    Array<IInterface*> narrow = Array<IInterface*>(2);
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->CopyInto(narrow));

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, vector->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(3, objs.GetLength());
    EXPECT_EQ(2, UnboxInt(objs[2]));

    // The elements are asked to answer the interface they are given as,
    // and the call fails for one that can not.
    Array<IInterface*> numbers;
    Array<IInterface*>* numbersHeld = nullptr;
    EXPECT_EQ(NOERROR, vector->ToArray(como::core::IID_IInteger, &numbersHeld));
    if (nullptr != numbersHeld) { numbers = *numbersHeld; delete numbersHeld; }
    ASSERT_EQ(3, numbers.GetLength());
    EXPECT_EQ(1, UnboxInt(numbers[1]));

    Array<IInterface*> notNumbers;
    Array<IInterface*>* notNumbersHeld = nullptr;
    EXPECT_EQ(como::E_INTERFACE_NOT_FOUND_EXCEPTION,
            vector->ToArray(como::util::IID_ISet, &notNumbersHeld));
            if (nullptr != notNumbersHeld) { notNumbers = *notNumbersHeld; delete notNumbersHeld; }
}

/**
 * The elements are walked by the enumeration, by the iterator and by the
 * list iterator, in their order, and the iterator is fail-fast: a change
 * made behind its back is reported rather than walked into.
 */
TEST(VectorTest, TestTheElementsAreWalked)
{
    static const Integer NUMBER = 4;

    AutoPtr<IVector> vector = NewVectorOfNumbers(NUMBER);
    ASSERT_NE(nullptr, vector.Get());

    // The enumeration is the older form of the walk.
    AutoPtr<IEnumeration> elements;
    vector->GetElements(elements);
    ASSERT_NE(nullptr, elements.Get());

    Integer counted = 0;
    Boolean more = false;
    EXPECT_EQ(NOERROR, elements->HasMoreElements(more));
    while (more) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, elements->NextElement(obj));
        ASSERT_NE(nullptr, obj.Get());
        EXPECT_EQ(counted, UnboxInt(obj));
        counted++;
        EXPECT_EQ(NOERROR, elements->HasMoreElements(more));
    }
    EXPECT_EQ(NUMBER, counted);

    // The walk is at its end: there is nothing left to answer.
    AutoPtr<IInterface> past;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            elements->NextElement(past));

    // The iterator walks the same elements in the same order.
    AutoPtr<IIterator> it;
    vector->GetIterator(it);
    ASSERT_NE(nullptr, it.Get());

    counted = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        ASSERT_NE(nullptr, obj.Get());
        EXPECT_EQ(counted, UnboxInt(obj));
        counted++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(NUMBER, counted);

    // A change made behind the back of the iterator is reported.
    AutoPtr<IVector> other = NewVectorOfNumbers(NUMBER);
    ASSERT_NE(nullptr, other.Get());
    AutoPtr<IIterator> otherIt;
    other->GetIterator(otherIt);
    ASSERT_NE(nullptr, otherIt.Get());
    AutoPtr<IInterface> first;
    EXPECT_EQ(NOERROR, otherIt->Next(first));
    EXPECT_EQ(0, UnboxInt(first));
    EXPECT_EQ(NOERROR, other->Add(BoxInt(100)));
    AutoPtr<IInterface> next;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            otherIt->Next(next));

    // The list iterator walks both ways and tells the index it stands at.
    AutoPtr<IListIterator> listIt;
    vector->GetListIterator(listIt);
    ASSERT_NE(nullptr, listIt.Get());

    Integer index = -1;
    EXPECT_EQ(NOERROR, listIt->GetNextIndex(index));
    EXPECT_EQ(0, index);

    Boolean hasPrevious = false;
    EXPECT_EQ(NOERROR, listIt->HasPrevious(hasPrevious));
    EXPECT_FALSE(hasPrevious);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, listIt->Next(obj));
    EXPECT_EQ(0, UnboxInt(obj));
    EXPECT_EQ(NOERROR, listIt->GetNextIndex(index));
    EXPECT_EQ(1, index);

    // What the iterator last answered is what Set puts an element in the
    // place of.
    EXPECT_EQ(NOERROR, listIt->Set(BoxInt(100)));
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(0, obj));
    EXPECT_EQ(100, UnboxInt(obj));

    // Backwards: the element behind the iterator is answered.
    EXPECT_EQ(NOERROR, listIt->HasPrevious(hasPrevious));
    EXPECT_TRUE(hasPrevious);
    obj = nullptr;
    EXPECT_EQ(NOERROR, listIt->Previous(obj));
    EXPECT_EQ(100, UnboxInt(obj));
    EXPECT_EQ(NOERROR, listIt->GetNextIndex(index));
    EXPECT_EQ(0, index);

    // A list iterator is made from an index on as well.
    AutoPtr<IListIterator> atTwo;
    vector->GetListIterator(2, atTwo);
    ASSERT_NE(nullptr, atTwo.Get());
    EXPECT_EQ(NOERROR, atTwo->GetNextIndex(index));
    EXPECT_EQ(2, index);
}

/**
 * A sublist is a view of the list and not a copy of it: what is read out
 * of it is read out of the list, and what is put into either of the two is
 * seen through the other.
 */
TEST(VectorTest, TestASubListIsAViewOfTheList)
{
    AutoPtr<IVector> vector = NewVectorOfNumbers(5);
    ASSERT_NE(nullptr, vector.Get());

    AutoPtr<IList> view;
    EXPECT_EQ(NOERROR, vector->SubList(1, 4, view));
    ASSERT_NE(nullptr, view.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, view->GetSize(size));
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, view->Get(0, obj));
    EXPECT_EQ(1, UnboxInt(obj));

    // What is put into the view is seen through the list, and the other
    // way round.
    EXPECT_EQ(NOERROR, view->Set(0, BoxInt(100)));
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(1, obj));
    EXPECT_EQ(100, UnboxInt(obj));

    EXPECT_EQ(NOERROR, vector->Set(3, BoxInt(300)));
    obj = nullptr;
    EXPECT_EQ(NOERROR, view->Get(2, obj));
    EXPECT_EQ(300, UnboxInt(obj));

    // What is dropped out of the view is dropped out of the list.
    EXPECT_EQ(NOERROR, view->Remove(0));
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(4, size);
    obj = nullptr;
    EXPECT_EQ(NOERROR, vector->Get(1, obj));
    EXPECT_EQ(2, UnboxInt(obj));

    // An index that is not one of the list is not the making of a view.
    AutoPtr<IList> noView;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->SubList(-1, 2, noView));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            vector->SubList(3, 2, noView));
}


TEST(VectorTest, ACapacityNobodyCouldHoldIsRefusedAndChangesNothing)
{
    AutoPtr<IVector> tv;
    CVector::New(4, IID_IVector, (IInterface**)&tv);
    ASSERT_NE(nullptr, tv.Get());

    AutoPtr<IInteger> one;
    CInteger::New(1, IID_IInteger, (IInterface**)&one);
    tv->AddElement(one);

    Integer capacityBefore;
    EXPECT_EQ(NOERROR, tv->GetCapacity(capacityBefore));
    Integer sizeBefore;
    EXPECT_EQ(NOERROR, tv->GetSize(sizeBefore));
    ASSERT_EQ(1, sizeBefore);

    /**
     * A capacity near the top of what an Integer holds is answered by nobody
     * today: sixteen thousand million bytes of room are reserved and then
     * touched one page after another, and nothing ever comes of it. Refused
     * instead, before anything is asked for.
     */
    EXPECT_TRUE(FAILED(tv->EnsureCapacity(IInteger::MAX_VALUE)));
    EXPECT_TRUE(FAILED(tv->SetSize(IInteger::MAX_VALUE)));

    Integer capacity;
    EXPECT_EQ(NOERROR, tv->GetCapacity(capacity));
    EXPECT_EQ(capacityBefore, capacity);
    Integer size;
    EXPECT_EQ(NOERROR, tv->GetSize(size));
    EXPECT_EQ(sizeBefore, size);
}

//-------------------------------------------------------------------------
// What a vector answers when it is asked whether it is another.
//
// These follow java/util/AbstractList.equals and .hashCode, which Vector and
// ArrayList both inherit; harmony-tests VectorTest covers neither. The
// contract has two halves and only holding them together says anything: two
// lists that are the same as each other must hash alike, and being the same
// as each other is decided element by element - not by what sort of list
// either one is.
//
// Both questions are asked of IObject, which is what every como object
// answers to; they are not on IVector.
//-------------------------------------------------------------------------

/** Whether one object answers that it is the same as another. */
static ECode AskWhetherSame(
    /* [in] */ IInterface* one,
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& same)
{
    AutoPtr<IObject> first = IObject::Probe(one);
    if (nullptr == first.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return first->Equals(other, same);
}

/** The number an object hashes to. */
static ECode HashOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Long& hash)
{
    AutoPtr<IObject> object = IObject::Probe(obj);
    if (nullptr == object.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return object->GetHashCode(hash);
}

TEST(VectorTest, WhatAVectorAnswersWhenAskedWhetherItIsAnother)
{
    // Two lists are the same when they hold the same things in the same
    // order, and their hashes are worked out of those same things - so
    // agreeing has to mean hashing alike.
    AutoPtr<IVector> numbers = NewVectorOfNumbers(3);
    ASSERT_NE(nullptr, numbers.Get());

    AutoPtr<IVector> sameNumbers = NewVectorOfNumbers(3);
    ASSERT_NE(nullptr, sameNumbers.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, sameNumbers, same));
    EXPECT_TRUE(same) << "two vectors holding the same things";

    Long hash = 0, sameHash = 1;
    ASSERT_EQ(NOERROR, HashOf(numbers, hash));
    ASSERT_EQ(NOERROR, HashOf(sameNumbers, sameHash));
    EXPECT_EQ(hash, sameHash) << "and therefore hashing alike";

    // It is itself, even alone.
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, numbers, same));
    EXPECT_TRUE(same) << "a vector is the same as itself";

    // An ArrayList holding the same things is the same list. The decision is
    // made over the elements and not over the kind - AbstractList.equals asks
    // only that the other be a List - so this is the one that would catch
    // comparing the classes instead.
    AutoPtr<IArrayList> asArrayList;
    ASSERT_EQ(NOERROR, CArrayList::New(ICollection::Probe(numbers),
            IID_IArrayList, (IInterface**)&asArrayList));
    ASSERT_NE(nullptr, asArrayList.Get());

    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, asArrayList, same));
    EXPECT_TRUE(same) << "a vector is the same as an array list holding the same";

    Long arrayListHash = 2;
    ASSERT_EQ(NOERROR, HashOf(asArrayList, arrayListHash));
    EXPECT_EQ(hash, arrayListHash) << "and hashes to the same number";

    // Order is part of what is held: the same numbers in another order are
    // another list.
    AutoPtr<IVector> reversed = NewVector();
    ASSERT_NE(nullptr, reversed.Get());
    EXPECT_EQ(NOERROR, reversed->AddElement(BoxInt(2)));
    EXPECT_EQ(NOERROR, reversed->AddElement(BoxInt(1)));
    EXPECT_EQ(NOERROR, reversed->AddElement(BoxInt(0)));

    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, reversed, same));
    EXPECT_FALSE(same) << "the same things in another order are not the same list";

    // Nor is a shorter one, even when every element it holds agrees.
    AutoPtr<IVector> shorter = NewVectorOfNumbers(2);
    ASSERT_NE(nullptr, shorter.Get());
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, shorter, same));
    EXPECT_FALSE(same) << "a shorter list is not the same list";
    EXPECT_EQ(NOERROR, AskWhetherSame(shorter, numbers, same));
    EXPECT_FALSE(same) << "and neither way round";

    // Something that is no list at all is not the same as one, whatever it
    // holds.
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, BoxInt(0), same));
    EXPECT_FALSE(same) << "a vector is not the same as a number";
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, nullptr, same));
    EXPECT_FALSE(same) << "a vector is not the same as nothing";
}

TEST(VectorTest, WhatNothingAtAllHashesToAndIsTheSameAs)
{
    // AbstractList.hashCode begins at one and folds each element in as
    // 31*hash + e.hashCode(), so an empty list hashes to one and not to
    // nothing. That is the reason the number is worth asking for at all.
    AutoPtr<IVector> empty = NewVector();
    ASSERT_NE(nullptr, empty.Get());

    AutoPtr<IVector> alsoEmpty = NewVector();
    ASSERT_NE(nullptr, alsoEmpty.Get());

    Long hash = -1, alsoHash = -2;
    ASSERT_EQ(NOERROR, HashOf(empty, hash));
    ASSERT_EQ(NOERROR, HashOf(alsoEmpty, alsoHash));
    EXPECT_EQ(1, hash) << "what nothing at all hashes to";
    EXPECT_EQ(1, alsoHash) << "and again";

    Boolean same = false;
    EXPECT_EQ(NOERROR, AskWhetherSame(empty, alsoEmpty, same));
    EXPECT_TRUE(same) << "nothing is the same as nothing";

    // A list holding nothing is not a list holding a single null: the null is
    // still an element, so it is counted and it changes the hash.
    AutoPtr<IVector> holdingNothing = NewVector();
    ASSERT_NE(nullptr, holdingNothing.Get());
    EXPECT_EQ(NOERROR, holdingNothing->AddElement(nullptr));

    Integer size = -1;
    ASSERT_EQ(NOERROR, holdingNothing->GetSize(size));
    EXPECT_EQ(1, size) << "a null element is still an element";

    Long holdHash = -3;
    ASSERT_EQ(NOERROR, HashOf(holdingNothing, holdHash));
    EXPECT_NE(hash, holdHash) << "holding nothing is not the same as being empty";

    EXPECT_EQ(NOERROR, AskWhetherSame(empty, holdingNothing, same));
    EXPECT_FALSE(same) << "and the two are not the same list";
}


//--------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/VectorTest.java
//--------------------------------------------------------------------------

static AutoPtr<IInterface> BoxStr(
    /* [in] */ const String& str)
{
    return CoreUtils::Box(str);
}

/**
 * Android VectorTest.test_toString: what a vector says of itself when it
 * holds itself.
 *
 * java/util/AbstractCollection.java puts "(this Collection)" where the element
 * is the very collection being written out, and it has to: anything else is
 * the collection writing itself out inside itself, which never comes to an
 * end. The same is asked of a null element and of an element that is nothing
 * out of the ordinary, so that the whole answer can be looked at.
 */
TEST(VectorTest, WhatAVectorSaysOfItselfWhenItHoldsItself)
{
    AutoPtr<IVector> vector = NewVector();
    ASSERT_NE(nullptr, vector.Get());

    EXPECT_EQ(NOERROR, vector->AddElement(BoxStr(String("one"))));
    EXPECT_EQ(NOERROR, vector->AddElement((IInterface*)vector.Get()));
    EXPECT_EQ(NOERROR, vector->AddElement(BoxStr(String("3"))));
    EXPECT_EQ(NOERROR, vector->AddElement((IInterface*)vector.Get()));

    String said;
    AutoPtr<IObject> saidAsAnObject = IObject::Probe(vector.Get());
    ASSERT_NE(nullptr, saidAsAnObject.Get());
    EXPECT_EQ(NOERROR, saidAsAnObject->ToString(said));
    EXPECT_STREQ("[one, (this Collection), 3, (this Collection)]",
            said.string());
}

/**
 * Android VectorTest.test_toString, the first half: a null element and an
 * element that is a plain thing, and the vector itself last of all. Java asks
 * nothing more of this than that there is an answer; nothing in it may be
 * asked to write itself out.
 */
TEST(VectorTest, AnAnswerIsStillGivenWhenOneOfTheElementsIsNothing)
{
    AutoPtr<IVector> vector = NewVector();
    ASSERT_NE(nullptr, vector.Get());

    EXPECT_EQ(NOERROR, vector->AddElement(nullptr));
    EXPECT_EQ(NOERROR, vector->AddElement(BoxInt(7)));
    EXPECT_EQ(NOERROR, vector->AddElement((IInterface*)vector.Get()));

    String said;
    AutoPtr<IObject> saidAsAnObject = IObject::Probe(vector.Get());
    ASSERT_NE(nullptr, saidAsAnObject.Get());
    EXPECT_EQ(NOERROR, saidAsAnObject->ToString(said));
    EXPECT_STREQ("[null, 7, (this Collection)]", said.string());
}

/**
 * Not from Android: a vector that holds nothing at all says "[]" and not
 * "(this Collection)" nor anything else - java/util/AbstractCollection.java
 * asks whether there is a next one before it starts, and answers at once when
 * there is not.
 */
TEST(VectorTest, WhatAVectorThatHoldsNothingSaysOfItself)
{
    AutoPtr<IVector> vector = NewVector();
    ASSERT_NE(nullptr, vector.Get());

    String said;
    AutoPtr<IObject> saidAsAnObject = IObject::Probe(vector.Get());
    ASSERT_NE(nullptr, saidAsAnObject.Get());
    EXPECT_EQ(NOERROR, saidAsAnObject->ToString(said));
    EXPECT_STREQ("[]", said.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
