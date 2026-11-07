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
#include "como.core.CStringBuilder.h"
#include "como.core.IStringBuilder.h"
#include "como.util.CVector.h"
#include "como.util.ICollection.h"
#include "como.util.IEnumeration.h"
#include "como.util.IIterator.h"
#include "como.util.IArrayList.h"
#include "como.util.IList.h"
#include "como.util.IListIterator.h"
#include "como.util.ISet.h"
#include "como.util.IVector.h"
#include "como/core/SyncObject.h"
#include <comosp.h>
#include <stdlib.h>
#include "como.core.ICloneable.h"
#include <gtest/gtest.h>

using namespace como;
using como::core::CInteger;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::test::Support_ListTest;
using como::util::CArrayList;
using como::core::IStringBuilder;
using como::core::IID_IStringBuilder;
using como::util::CVector;
using como::util::IArrayList;
using como::util::ICollection;
using como::util::IID_ICollection;
using como::core::SyncObject;
using como::util::IEnumeration;
using como::util::IID_IArrayList;
using como::util::IID_ISet;
using como::util::IID_IVector;
using como::util::IIterator;
using como::util::IList;
using como::util::IListIterator;
using como::util::IVector;
using como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
using como::core::ICloneable;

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
    // A place before the beginning is answered as an index of the table
    // behind the line, the way java answers it, whether or not the line
    // holds anything
    EXPECT_EQ(como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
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
    // Ends that are the wrong way round are answered with an argument that
    // makes no sense of them, the way java answers them, and not with an
    // index that is not in the line
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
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


//--------------------------------------------------------------------------
// Held against the java.util.Vector of Android's libcore: how much room the
// line makes for itself, what every one of its operations leaves behind, what
// it is written as, when two of them are the same one, what breaks a window
// on it, and what is copied out of it. The answers are printed by
// /home/xilong/hd8t/tmp/jprobe/V25.java on this machine, which runs Android's
// own java.util.Vector, compiled on its own from
// libcore/ojluni/src/main/java/java/util/Vector.java (it asks for nothing
// outside the java of the machine; the one thing it calls that is not open to
// it - the two argument Collections.synchronizedList - is answered here by the
// one argument form, which nobody outside can tell apart).
//
// java holds the letters a b c d e x y in these tables; this side holds the
// numbers 1 2 3 4 5 9 8 in their places, and ~ is nothing at all on either
// side.
//--------------------------------------------------------------------------

/**
 * The element that stands in a place of one of the tables below: ~ is
 * nothing at all, and anything else is the number written there.
 */
static AutoPtr<IInterface> ElementOf(
    /* [in] */ const char* token)
{
    if ((nullptr == token) || (0 == strcmp(token, "~"))) {
        return nullptr;
    }
    return CoreUtils::Box(Integer(atoi(token)));
}

/** Puts every element written in the specification into the list, in order. */
static void FillFrom(
    /* [in] */ IList* list,
    /* [in] */ const char* specification)
{
    if (specification[0] == '\0') {
        return;
    }
    char token[8];
    Integer at = 0;
    Integer length = (Integer)strlen(specification);
    for (Integer i = 0;  i <= length;  i++) {
        if ((i == length) || (specification[i] == ',')) {
            token[at] = '\0';
            list->Add(ElementOf(token));
            at = 0;
        }
        else {
            token[at++] = specification[i];
        }
    }
}

static AutoPtr<IVector> VectorOf(
    /* [in] */ const char* specification)
{
    AutoPtr<IVector> vector;
    ECode ec = CVector::New(IID_IVector, (IInterface**)&vector);
    EXPECT_EQ(NOERROR, ec);
    if (nullptr != vector.Get()) {
        FillFrom(IList::Probe(vector), specification);
    }
    return vector;
}

static AutoPtr<ICollection> CollectionOf(
    /* [in] */ const char* specification)
{
    AutoPtr<IArrayList> list;
    ECode ec = CArrayList::New(IID_IArrayList, (IInterface**)&list);
    EXPECT_EQ(NOERROR, ec);
    if (nullptr != list.Get()) {
        FillFrom(IList::Probe(list), specification);
    }
    // Handed back as a collection that holds a count of its own: the list
    // itself is let go of here, and a collection that only borrowed its
    // count would go with it, taking the elements out from under whoever
    // was given them
    AutoPtr<ICollection> asCollection = ICollection::Probe(list);
    return asCollection;
}

/** The text of the list, and of an array, written the way java writes them. */
static String SaidOf(
    /* [in] */ IInterface* obj)
{
    String said;
    ECode ec = IObject::Probe(obj)->ToString(said);
    EXPECT_EQ(NOERROR, ec);
    return said;
}

static String SaidOf(
    /* [in] */ const Array<IInterface*>& array)
{
    String said = String("[");
    for (Integer i = 0;  i < array.GetLength();  i++) {
        if (i > 0) {
            said += String(", ");
        }
        said += (nullptr == array[i]) ? String("null") : SaidOf(array[i]);
    }
    said += String("]");
    return said;
}

/** The name java gives to the thing that went wrong. */
static const char* NameOf(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return "ArrayIndexOutOfBoundsException";
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return "IndexOutOfBoundsException";
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return "NoSuchElementException";
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return "NullPointerException";
    }
    if (ec == E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return "IllegalArgumentException";
    }
    if (ec == como::util::E_CONCURRENT_MODIFICATION_EXCEPTION) {
        return "ConcurrentModificationException";
    }
    if (ec == como::E_OUT_OF_MEMORY_ERROR) {
        return "OutOfMemoryError";
    }
    return "SomethingElse";
}

/**
 * Runs one operation of the java.util.Vector on the line and answers what the
 * java one answers: the value it hands back, written as text, or ! followed by
 * the name of what it threw. Operations that hand nothing back answer -.
 */
static String Apply(
    /* [in] */ IVector* vector,
    /* [in] */ const char* op,
    /* [in] */ Integer arg1,
    /* [in] */ const char* arg2)
{
    AutoPtr<IInterface> obj;
    Boolean flag = false;
    Integer number = 0;
    ECode ec;
    // A collection made for one of the operations below is held by name
    // until the operation is over: handed to the call as it is made, it
    // would be let go of the moment the call answered, and with it the
    // elements the line was given to hold

#define FAILURE  (String("!") + NameOf(ec))

    if (0 == strcmp(op, "add")) {
        ec = vector->Add(ElementOf(arg2), &flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "addElement")) {
        ec = vector->AddElement(ElementOf(arg2));
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "addAt")) {
        ec = vector->Add(arg1, ElementOf(arg2));
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "insertElementAt")) {
        ec = vector->InsertElementAt(ElementOf(arg2), arg1);
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "set")) {
        AutoPtr<IInterface> previous;
        ec = vector->Set(arg1, ElementOf(arg2), &previous);
        if (FAILED(ec)) return FAILURE;
        return (nullptr == previous.Get()) ? String("null") : SaidOf(previous);
    }
    if (0 == strcmp(op, "setElementAt")) {
        ec = vector->SetElementAt(ElementOf(arg2), arg1);
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "get")) {
        ec = vector->Get(arg1, obj);
        if (FAILED(ec)) return FAILURE;
        return (nullptr == obj.Get()) ? String("null") : SaidOf(obj);
    }
    if (0 == strcmp(op, "elementAt")) {
        ec = vector->GetElementAt(arg1, obj);
        if (FAILED(ec)) return FAILURE;
        return (nullptr == obj.Get()) ? String("null") : SaidOf(obj);
    }
    if (0 == strcmp(op, "firstElement")) {
        ec = vector->GetFirstElement(obj);
        if (FAILED(ec)) return FAILURE;
        return (nullptr == obj.Get()) ? String("null") : SaidOf(obj);
    }
    if (0 == strcmp(op, "lastElement")) {
        ec = vector->GetLastElement(obj);
        if (FAILED(ec)) return FAILURE;
        return (nullptr == obj.Get()) ? String("null") : SaidOf(obj);
    }
    if (0 == strcmp(op, "removeAt")) {
        ec = vector->Remove(arg1, &obj);
        if (FAILED(ec)) return FAILURE;
        return (nullptr == obj.Get()) ? String("null") : SaidOf(obj);
    }
    if (0 == strcmp(op, "removeElementAt")) {
        ec = vector->RemoveElementAt(arg1);
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "removeObject")) {
        ec = vector->Remove(ElementOf(arg2), &flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "removeElement")) {
        ec = vector->RemoveElement(ElementOf(arg2), &flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "clear")) {
        ec = vector->Clear();
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "removeAllElements")) {
        ec = vector->RemoveAllElements();
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "indexOf")) {
        ec = vector->IndexOf(ElementOf(arg2), number);
        return FAILED(ec) ? FAILURE : String::Format("%d", number);
    }
    if (0 == strcmp(op, "indexOfFrom")) {
        ec = vector->IndexOf(ElementOf(arg2), arg1, number);
        return FAILED(ec) ? FAILURE : String::Format("%d", number);
    }
    if (0 == strcmp(op, "lastIndexOf")) {
        ec = vector->LastIndexOf(ElementOf(arg2), number);
        return FAILED(ec) ? FAILURE : String::Format("%d", number);
    }
    if (0 == strcmp(op, "lastIndexOfFrom")) {
        ec = vector->LastIndexOf(ElementOf(arg2), arg1, number);
        return FAILED(ec) ? FAILURE : String::Format("%d", number);
    }
    if (0 == strcmp(op, "contains")) {
        ec = vector->Contains(ElementOf(arg2), flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "containsAll")) {
        AutoPtr<ICollection> held = CollectionOf(arg2);
        ec = vector->ContainsAll(held, flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "isEmpty")) {
        ec = vector->IsEmpty(flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "size")) {
        ec = vector->GetSize(number);
        return FAILED(ec) ? FAILURE : String::Format("%d", number);
    }
    if (0 == strcmp(op, "capacity")) {
        ec = vector->GetCapacity(number);
        return FAILED(ec) ? FAILURE : String::Format("%d", number);
    }
    if (0 == strcmp(op, "addAll")) {
        AutoPtr<ICollection> held = CollectionOf(arg2);
        ec = vector->AddAll(held, &flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "addAllAt")) {
        AutoPtr<ICollection> held = CollectionOf(arg2);
        ec = vector->AddAll(arg1, held, &flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "removeAll")) {
        AutoPtr<ICollection> held = CollectionOf(arg2);
        ec = vector->RemoveAll(held, &flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "retainAll")) {
        AutoPtr<ICollection> held = CollectionOf(arg2);
        ec = vector->RetainAll(held, &flag);
        return FAILED(ec) ? FAILURE : String(flag ? "true" : "false");
    }
    if (0 == strcmp(op, "trimToSize")) {
        ec = vector->TrimToSize();
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "ensureCapacity")) {
        ec = vector->EnsureCapacity(arg1);
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "setSize")) {
        ec = vector->SetSize(arg1);
        return FAILED(ec) ? FAILURE : String("-");
    }
    if (0 == strcmp(op, "clone")) {
        AutoPtr<IInterface> copy;
        ec = ICloneable::Probe(vector)->Clone(IID_IVector, &copy);
        return FAILED(ec) ? FAILURE : SaidOf(copy);
    }
    return String("!NoSuchOperation");

#undef FAILURE
}

/**
 * What is cloned of a line is the line and the step it grows by: java's
 * Vector.clone() is Object.clone() down to the copying of the fields, and
 * capacityIncrement is one of those fields. A clone that leaves the step
 * behind grows by doubling where the line it came from grows by its step.
 *
 * The same run in java.util.Vector: a Vector(2, 5) holding three elements has
 * room for seven, its clone has room for three - the copy is cut down to the
 * elements - and the fourth element grows the clone to eight, where doubling
 * would answer six.
 */
TEST(VectorTest, ACloneGrowsByTheStepItWasMadeWith)
{
    AutoPtr<IVector> vector;
    ASSERT_EQ(NOERROR, CVector::New(2, 5, IID_IVector, (IInterface**)&vector));
    ASSERT_NE(nullptr, vector.Get());

    for (Integer i = 0;  i < 3;  i++) {
        Boolean changed = false;
        EXPECT_EQ(NOERROR, vector->Add(BoxInt(i), &changed));
    }

    Integer capacity = -1;
    EXPECT_EQ(NOERROR, vector->GetCapacity(capacity));
    EXPECT_EQ(7, capacity);

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(vector.Get());
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IVector> copy;
    ASSERT_EQ(NOERROR, cloneable->Clone(IID_IVector, (IInterface**)&copy));
    ASSERT_NE(nullptr, copy.Get());

    // The copy is cut down to the elements it holds, as it is in java.
    EXPECT_EQ(NOERROR, copy->GetCapacity(capacity));
    EXPECT_EQ(3, capacity);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, copy->Add(BoxInt(3), &changed));
    EXPECT_EQ(NOERROR, copy->GetCapacity(capacity));
    EXPECT_EQ(8, capacity) << "the clone grew by doubling where the line it came"
                           << " from grows by the step it was made with";

    // And the line the clone came from is not grown by what is put in the
    // clone.
    EXPECT_EQ(NOERROR, vector->GetCapacity(capacity));
    EXPECT_EQ(7, capacity);
}

/**
 * How much room the line makes for itself: the room it is made with, the step
 * it grows by when it is given one and the doubling it falls back on when it
 * is not, the room it is told to make, the room it gives back, and the length
 * it is told to be. Every one of these is asked of the java.util.Vector of
 * Android and answered here number for number.
 */
TEST(VectorTest, TheRoomBehindTheLineIsTheOneTheJavaOneMakes)
{
    struct {
        Integer initial;
        Integer increment;
        const char* kind;
        Integer argument;
        const char* collection;
        Integer size;
        Integer capacity;
    }
     CASES[] = {
        { -1, 0, "A", 0, "", 0, 10 },
        { -1, 0, "A", 1, "", 1, 10 },
        { -1, 0, "A", 9, "", 9, 10 },
        { -1, 0, "A", 10, "", 10, 10 },
        { -1, 0, "A", 11, "", 11, 20 },
        { -1, 0, "A", 20, "", 20, 20 },
        { 0, 0, "A", 0, "", 0, 0 },
        { 0, 0, "A", 1, "", 1, 1 },
        { 0, 0, "A", 3, "", 3, 4 },
        { 0, 0, "A", 5, "", 5, 8 },
        { 0, 0, "A", 6, "", 6, 8 },
        { 0, 0, "A", 12, "", 12, 16 },
        { 0, 0, "E", 0, "", 0, 0 },
        { 0, 0, "E", -1, "", 0, 0 },
        { 0, 0, "E", 1, "", 0, 1 },
        { 0, 0, "E", 5, "", 0, 5 },
        { 0, 0, "E", 6, "", 0, 6 },
        { 0, 0, "E", 20, "", 0, 20 },
        { 0, 0, "T", 0, "", 0, 0 },
        { 0, 0, "T", 1, "", 1, 1 },
        { 0, 0, "T", 5, "", 5, 5 },
        { 0, 0, "S", 0, "", 0, 2 },
        { 0, 0, "S", 1, "", 1, 2 },
        { 0, 0, "S", 7, "", 7, 7 },
        { 0, 0, "S", 20, "", 20, 20 },
        { 1, 0, "A", 0, "", 0, 1 },
        { 1, 0, "A", 1, "", 1, 1 },
        { 1, 0, "A", 3, "", 3, 4 },
        { 1, 0, "A", 5, "", 5, 8 },
        { 1, 0, "A", 6, "", 6, 8 },
        { 1, 0, "A", 12, "", 12, 16 },
        { 1, 0, "E", 0, "", 0, 1 },
        { 1, 0, "E", -1, "", 0, 1 },
        { 1, 0, "E", 1, "", 0, 1 },
        { 1, 0, "E", 5, "", 0, 5 },
        { 1, 0, "E", 6, "", 0, 6 },
        { 1, 0, "E", 20, "", 0, 20 },
        { 1, 0, "T", 0, "", 0, 0 },
        { 1, 0, "T", 1, "", 1, 1 },
        { 1, 0, "T", 5, "", 5, 5 },
        { 1, 0, "S", 0, "", 0, 2 },
        { 1, 0, "S", 1, "", 1, 2 },
        { 1, 0, "S", 7, "", 7, 7 },
        { 1, 0, "S", 20, "", 20, 20 },
        { 5, 0, "A", 0, "", 0, 5 },
        { 5, 0, "A", 1, "", 1, 5 },
        { 5, 0, "A", 3, "", 3, 5 },
        { 5, 0, "A", 5, "", 5, 5 },
        { 5, 0, "A", 6, "", 6, 10 },
        { 5, 0, "A", 12, "", 12, 20 },
        { 5, 0, "E", 0, "", 0, 5 },
        { 5, 0, "E", -1, "", 0, 5 },
        { 5, 0, "E", 1, "", 0, 5 },
        { 5, 0, "E", 5, "", 0, 5 },
        { 5, 0, "E", 6, "", 0, 10 },
        { 5, 0, "E", 20, "", 0, 20 },
        { 5, 0, "T", 0, "", 0, 0 },
        { 5, 0, "T", 1, "", 1, 1 },
        { 5, 0, "T", 5, "", 5, 5 },
        { 5, 0, "S", 0, "", 0, 5 },
        { 5, 0, "S", 1, "", 1, 5 },
        { 5, 0, "S", 7, "", 7, 10 },
        { 5, 0, "S", 20, "", 20, 20 },
        { 10, 0, "A", 0, "", 0, 10 },
        { 10, 0, "A", 1, "", 1, 10 },
        { 10, 0, "A", 3, "", 3, 10 },
        { 10, 0, "A", 5, "", 5, 10 },
        { 10, 0, "A", 6, "", 6, 10 },
        { 10, 0, "A", 12, "", 12, 20 },
        { 10, 0, "E", 0, "", 0, 10 },
        { 10, 0, "E", -1, "", 0, 10 },
        { 10, 0, "E", 1, "", 0, 10 },
        { 10, 0, "E", 5, "", 0, 10 },
        { 10, 0, "E", 6, "", 0, 10 },
        { 10, 0, "E", 20, "", 0, 20 },
        { 10, 0, "T", 0, "", 0, 0 },
        { 10, 0, "T", 1, "", 1, 1 },
        { 10, 0, "T", 5, "", 5, 5 },
        { 10, 0, "S", 0, "", 0, 10 },
        { 10, 0, "S", 1, "", 1, 10 },
        { 10, 0, "S", 7, "", 7, 10 },
        { 10, 0, "S", 20, "", 20, 20 },
        { 5, 3, "A", 0, "", 0, 5 },
        { 5, 3, "A", 1, "", 1, 5 },
        { 5, 3, "A", 3, "", 3, 5 },
        { 5, 3, "A", 5, "", 5, 5 },
        { 5, 3, "A", 6, "", 6, 8 },
        { 5, 3, "A", 12, "", 12, 14 },
        { 5, 3, "E", 0, "", 0, 5 },
        { 5, 3, "E", -1, "", 0, 5 },
        { 5, 3, "E", 1, "", 0, 5 },
        { 5, 3, "E", 5, "", 0, 5 },
        { 5, 3, "E", 6, "", 0, 8 },
        { 5, 3, "E", 20, "", 0, 20 },
        { 5, 3, "T", 0, "", 0, 0 },
        { 5, 3, "T", 1, "", 1, 1 },
        { 5, 3, "T", 5, "", 5, 5 },
        { 5, 3, "S", 0, "", 0, 5 },
        { 5, 3, "S", 1, "", 1, 5 },
        { 5, 3, "S", 7, "", 7, 8 },
        { 5, 3, "S", 20, "", 20, 20 },
        { 5, 1, "A", 0, "", 0, 5 },
        { 5, 1, "A", 1, "", 1, 5 },
        { 5, 1, "A", 3, "", 3, 5 },
        { 5, 1, "A", 5, "", 5, 5 },
        { 5, 1, "A", 6, "", 6, 6 },
        { 5, 1, "A", 12, "", 12, 12 },
        { 5, 1, "E", 0, "", 0, 5 },
        { 5, 1, "E", -1, "", 0, 5 },
        { 5, 1, "E", 1, "", 0, 5 },
        { 5, 1, "E", 5, "", 0, 5 },
        { 5, 1, "E", 6, "", 0, 6 },
        { 5, 1, "E", 20, "", 0, 20 },
        { 5, 1, "T", 0, "", 0, 0 },
        { 5, 1, "T", 1, "", 1, 1 },
        { 5, 1, "T", 5, "", 5, 5 },
        { 5, 1, "S", 0, "", 0, 5 },
        { 5, 1, "S", 1, "", 1, 5 },
        { 5, 1, "S", 7, "", 7, 7 },
        { 5, 1, "S", 20, "", 20, 20 },
        { 10, 5, "A", 0, "", 0, 10 },
        { 10, 5, "A", 1, "", 1, 10 },
        { 10, 5, "A", 3, "", 3, 10 },
        { 10, 5, "A", 5, "", 5, 10 },
        { 10, 5, "A", 6, "", 6, 10 },
        { 10, 5, "A", 12, "", 12, 15 },
        { 10, 5, "E", 0, "", 0, 10 },
        { 10, 5, "E", -1, "", 0, 10 },
        { 10, 5, "E", 1, "", 0, 10 },
        { 10, 5, "E", 5, "", 0, 10 },
        { 10, 5, "E", 6, "", 0, 10 },
        { 10, 5, "E", 20, "", 0, 20 },
        { 10, 5, "T", 0, "", 0, 0 },
        { 10, 5, "T", 1, "", 1, 1 },
        { 10, 5, "T", 5, "", 5, 5 },
        { 10, 5, "S", 0, "", 0, 10 },
        { 10, 5, "S", 1, "", 1, 10 },
        { 10, 5, "S", 7, "", 7, 10 },
        { 10, 5, "S", 20, "", 20, 20 },
        { 0, 0, "C", 0, "", 0, 0 },
        { 0, 0, "C", 0, "1", 1, 1 },
        { 0, 0, "C", 0, "1,2,3", 3, 3 },
        { 0, 0, "C", 0, "1,~,3", 3, 3 },
    };

    for (const auto& c : CASES) {
        AutoPtr<IVector> vector;
        if (0 == strcmp(c.kind, "C")) {
            ASSERT_EQ(NOERROR, CVector::New(CollectionOf(c.collection),
                    IID_IVector, (IInterface**)&vector));
        }
        else if (c.initial < 0) {
            ASSERT_EQ(NOERROR, CVector::New(IID_IVector, (IInterface**)&vector));
        }
        else {
            ASSERT_EQ(NOERROR, CVector::New(c.initial, c.increment,
                    IID_IVector, (IInterface**)&vector));
        }
        ASSERT_NE(nullptr, vector.Get());

        if (0 == strcmp(c.kind, "A")) {
            for (Integer i = 0;  i < c.argument;  i++) {
                ASSERT_EQ(NOERROR, vector->Add(CoreUtils::Box(Integer(i))));
            }
        }
        else if (0 == strcmp(c.kind, "E")) {
            ASSERT_EQ(NOERROR, vector->EnsureCapacity(c.argument));
        }
        else if (0 == strcmp(c.kind, "T")) {
            for (Integer i = 0;  i < c.argument;  i++) {
                ASSERT_EQ(NOERROR, vector->Add(CoreUtils::Box(Integer(i))));
            }
            ASSERT_EQ(NOERROR, vector->TrimToSize());
        }
        else if (0 == strcmp(c.kind, "S")) {
            ASSERT_EQ(NOERROR, vector->Add(CoreUtils::Box(Integer(1))));
            ASSERT_EQ(NOERROR, vector->Add(CoreUtils::Box(Integer(2))));
            ASSERT_EQ(NOERROR, vector->SetSize(c.argument));
        }

        Integer size = -1;
        Integer capacity = -1;
        ASSERT_EQ(NOERROR, vector->GetSize(size));
        ASSERT_EQ(NOERROR, vector->GetCapacity(capacity));
        EXPECT_EQ(c.size, size) << c.kind << " " << c.argument;
        EXPECT_EQ(c.capacity, capacity) << c.kind << " " << c.argument;
    }
}

/**
 * What every operation leaves behind: the value it hands back, the length of
 * the line afterwards, and what the line is written as afterwards. 106
 * operations, each asked of five lines - an empty one, one of a single
 * element, one of three, one of three with a hole in the middle of it, and
 * one of five. The operations that are answered with ! are the ones the java
 * one refuses: an index that is not a place in the line, a first or a last
 * element of a line that has none, and a place to look from that is before
 * the beginning.
 */
TEST(VectorTest, WhatEveryOperationLeavesBehindIsWhatTheJavaOneLeaves)
{
    struct {
        const char* before;
        const char* op;
        Integer argument;
        const char* value;
        const char* answer;
        Integer size;
        const char* after;
    }
     CASES[] = {
        { "", "add", 0, "9", "true", 1, "[9]" },
        { "", "add", 0, "~", "true", 1, "[null]" },
        { "", "addElement", 0, "9", "-", 1, "[9]" },
        { "", "addAt", 0, "9", "-", 1, "[9]" },
        { "", "addAt", 1, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "addAt", 2, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "addAt", 3, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "addAt", 4, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "addAt", -1, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "insertElementAt", 0, "9", "-", 1, "[9]" },
        { "", "insertElementAt", 2, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "insertElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "insertElementAt", 9, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "set", 0, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "set", 2, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "set", 3, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "set", -1, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "setElementAt", 0, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "setElementAt", 2, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "setElementAt", 3, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "setElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "get", 0, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "get", 1, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "get", 2, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "get", 3, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "get", -1, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "elementAt", 0, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "elementAt", 2, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "elementAt", 3, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "elementAt", -1, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "firstElement", 0, "", "!NoSuchElementException", 0, "[]" },
        { "", "lastElement", 0, "", "!NoSuchElementException", 0, "[]" },
        { "", "removeAt", 0, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeAt", 1, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeAt", 2, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeAt", 3, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeAt", -1, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeElementAt", 0, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeElementAt", 2, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeElementAt", 3, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeElementAt", -1, "", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeObject", 0, "1", "false", 0, "[]" },
        { "", "removeObject", 0, "3", "false", 0, "[]" },
        { "", "removeObject", 0, "~", "false", 0, "[]" },
        { "", "removeObject", 0, "9", "false", 0, "[]" },
        { "", "removeElement", 0, "1", "false", 0, "[]" },
        { "", "removeElement", 0, "~", "false", 0, "[]" },
        { "", "removeElement", 0, "9", "false", 0, "[]" },
        { "", "clear", 0, "", "-", 0, "[]" },
        { "", "removeAllElements", 0, "", "-", 0, "[]" },
        { "", "indexOf", 0, "1", "-1", 0, "[]" },
        { "", "indexOf", 0, "3", "-1", 0, "[]" },
        { "", "indexOf", 0, "~", "-1", 0, "[]" },
        { "", "indexOf", 0, "9", "-1", 0, "[]" },
        { "", "lastIndexOf", 0, "1", "-1", 0, "[]" },
        { "", "lastIndexOf", 0, "3", "-1", 0, "[]" },
        { "", "lastIndexOf", 0, "~", "-1", 0, "[]" },
        { "", "lastIndexOf", 0, "9", "-1", 0, "[]" },
        { "", "indexOfFrom", 1, "1", "-1", 0, "[]" },
        { "", "indexOfFrom", 0, "3", "-1", 0, "[]" },
        { "", "indexOfFrom", 2, "~", "-1", 0, "[]" },
        { "", "indexOfFrom", -1, "1", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "indexOfFrom", 9, "1", "-1", 0, "[]" },
        { "", "lastIndexOfFrom", 1, "1", "!IndexOutOfBoundsException", 0, "[]" },
        { "", "lastIndexOfFrom", 2, "3", "!IndexOutOfBoundsException", 0, "[]" },
        { "", "lastIndexOfFrom", 0, "~", "!IndexOutOfBoundsException", 0, "[]" },
        { "", "lastIndexOfFrom", -1, "1", "-1", 0, "[]" },
        { "", "lastIndexOfFrom", 9, "1", "!IndexOutOfBoundsException", 0, "[]" },
        { "", "contains", 0, "1", "false", 0, "[]" },
        { "", "contains", 0, "~", "false", 0, "[]" },
        { "", "contains", 0, "9", "false", 0, "[]" },
        { "", "containsAll", 0, "", "true", 0, "[]" },
        { "", "containsAll", 0, "1", "false", 0, "[]" },
        { "", "containsAll", 0, "1,2", "false", 0, "[]" },
        { "", "containsAll", 0, "1,9", "false", 0, "[]" },
        { "", "containsAll", 0, "~", "false", 0, "[]" },
        { "", "isEmpty", 0, "", "true", 0, "[]" },
        { "", "size", 0, "", "0", 0, "[]" },
        { "", "addAll", 0, "", "false", 0, "[]" },
        { "", "addAll", 0, "9", "true", 1, "[9]" },
        { "", "addAll", 0, "9,8", "true", 2, "[9, 8]" },
        { "", "addAll", 0, "1,~", "true", 2, "[1, null]" },
        { "", "addAllAt", 0, "9", "true", 1, "[9]" },
        { "", "addAllAt", 1, "9,8", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "addAllAt", 2, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "addAllAt", 3, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "addAllAt", -1, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "addAllAt", 9, "9", "!ArrayIndexOutOfBoundsException", 0, "[]" },
        { "", "removeAll", 0, "1", "false", 0, "[]" },
        { "", "removeAll", 0, "1,3", "false", 0, "[]" },
        { "", "removeAll", 0, "9", "false", 0, "[]" },
        { "", "removeAll", 0, "", "false", 0, "[]" },
        { "", "removeAll", 0, "~", "false", 0, "[]" },
        { "", "retainAll", 0, "1,3", "false", 0, "[]" },
        { "", "retainAll", 0, "1", "false", 0, "[]" },
        { "", "retainAll", 0, "9", "false", 0, "[]" },
        { "", "retainAll", 0, "", "false", 0, "[]" },
        { "", "trimToSize", 0, "", "-", 0, "[]" },
        { "", "ensureCapacity", 20, "", "-", 0, "[]" },
        { "", "ensureCapacity", 0, "", "-", 0, "[]" },
        { "", "ensureCapacity", -1, "", "-", 0, "[]" },
        { "", "setSize", 0, "", "-", 0, "[]" },
        { "", "setSize", 1, "", "-", 1, "[null]" },
        { "", "setSize", 2, "", "-", 2, "[null, null]" },
        { "", "setSize", 5, "", "-", 5, "[null, null, null, null, null]" },
        { "", "clone", 0, "", "[]", 0, "[]" },
        { "1", "add", 0, "9", "true", 2, "[1, 9]" },
        { "1", "add", 0, "~", "true", 2, "[1, null]" },
        { "1", "addElement", 0, "9", "-", 2, "[1, 9]" },
        { "1", "addAt", 0, "9", "-", 2, "[9, 1]" },
        { "1", "addAt", 1, "9", "-", 2, "[1, 9]" },
        { "1", "addAt", 2, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "addAt", 3, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "addAt", 4, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "addAt", -1, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "insertElementAt", 0, "9", "-", 2, "[9, 1]" },
        { "1", "insertElementAt", 2, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "insertElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "insertElementAt", 9, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "set", 0, "9", "1", 1, "[9]" },
        { "1", "set", 2, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "set", 3, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "set", -1, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "setElementAt", 0, "9", "-", 1, "[9]" },
        { "1", "setElementAt", 2, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "setElementAt", 3, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "setElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "get", 0, "", "1", 1, "[1]" },
        { "1", "get", 1, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "get", 2, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "get", 3, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "get", -1, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "elementAt", 0, "", "1", 1, "[1]" },
        { "1", "elementAt", 2, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "elementAt", 3, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "elementAt", -1, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "firstElement", 0, "", "1", 1, "[1]" },
        { "1", "lastElement", 0, "", "1", 1, "[1]" },
        { "1", "removeAt", 0, "", "1", 0, "[]" },
        { "1", "removeAt", 1, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "removeAt", 2, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "removeAt", 3, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "removeAt", -1, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "removeElementAt", 0, "", "-", 0, "[]" },
        { "1", "removeElementAt", 2, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "removeElementAt", 3, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "removeElementAt", -1, "", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "removeObject", 0, "1", "true", 0, "[]" },
        { "1", "removeObject", 0, "3", "false", 1, "[1]" },
        { "1", "removeObject", 0, "~", "false", 1, "[1]" },
        { "1", "removeObject", 0, "9", "false", 1, "[1]" },
        { "1", "removeElement", 0, "1", "true", 0, "[]" },
        { "1", "removeElement", 0, "~", "false", 1, "[1]" },
        { "1", "removeElement", 0, "9", "false", 1, "[1]" },
        { "1", "clear", 0, "", "-", 0, "[]" },
        { "1", "removeAllElements", 0, "", "-", 0, "[]" },
        { "1", "indexOf", 0, "1", "0", 1, "[1]" },
        { "1", "indexOf", 0, "3", "-1", 1, "[1]" },
        { "1", "indexOf", 0, "~", "-1", 1, "[1]" },
        { "1", "indexOf", 0, "9", "-1", 1, "[1]" },
        { "1", "lastIndexOf", 0, "1", "0", 1, "[1]" },
        { "1", "lastIndexOf", 0, "3", "-1", 1, "[1]" },
        { "1", "lastIndexOf", 0, "~", "-1", 1, "[1]" },
        { "1", "lastIndexOf", 0, "9", "-1", 1, "[1]" },
        { "1", "indexOfFrom", 1, "1", "-1", 1, "[1]" },
        { "1", "indexOfFrom", 0, "3", "-1", 1, "[1]" },
        { "1", "indexOfFrom", 2, "~", "-1", 1, "[1]" },
        { "1", "indexOfFrom", -1, "1", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "indexOfFrom", 9, "1", "-1", 1, "[1]" },
        { "1", "lastIndexOfFrom", 1, "1", "!IndexOutOfBoundsException", 1, "[1]" },
        { "1", "lastIndexOfFrom", 2, "3", "!IndexOutOfBoundsException", 1, "[1]" },
        { "1", "lastIndexOfFrom", 0, "~", "-1", 1, "[1]" },
        { "1", "lastIndexOfFrom", -1, "1", "-1", 1, "[1]" },
        { "1", "lastIndexOfFrom", 9, "1", "!IndexOutOfBoundsException", 1, "[1]" },
        { "1", "contains", 0, "1", "true", 1, "[1]" },
        { "1", "contains", 0, "~", "false", 1, "[1]" },
        { "1", "contains", 0, "9", "false", 1, "[1]" },
        { "1", "containsAll", 0, "", "true", 1, "[1]" },
        { "1", "containsAll", 0, "1", "true", 1, "[1]" },
        { "1", "containsAll", 0, "1,2", "false", 1, "[1]" },
        { "1", "containsAll", 0, "1,9", "false", 1, "[1]" },
        { "1", "containsAll", 0, "~", "false", 1, "[1]" },
        { "1", "isEmpty", 0, "", "false", 1, "[1]" },
        { "1", "size", 0, "", "1", 1, "[1]" },
        { "1", "addAll", 0, "", "false", 1, "[1]" },
        { "1", "addAll", 0, "9", "true", 2, "[1, 9]" },
        { "1", "addAll", 0, "9,8", "true", 3, "[1, 9, 8]" },
        { "1", "addAll", 0, "1,~", "true", 3, "[1, 1, null]" },
        { "1", "addAllAt", 0, "9", "true", 2, "[9, 1]" },
        { "1", "addAllAt", 1, "9,8", "true", 3, "[1, 9, 8]" },
        { "1", "addAllAt", 2, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "addAllAt", 3, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "addAllAt", -1, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "addAllAt", 9, "9", "!ArrayIndexOutOfBoundsException", 1, "[1]" },
        { "1", "removeAll", 0, "1", "true", 0, "[]" },
        { "1", "removeAll", 0, "1,3", "true", 0, "[]" },
        { "1", "removeAll", 0, "9", "false", 1, "[1]" },
        { "1", "removeAll", 0, "", "false", 1, "[1]" },
        { "1", "removeAll", 0, "~", "false", 1, "[1]" },
        { "1", "retainAll", 0, "1,3", "false", 1, "[1]" },
        { "1", "retainAll", 0, "1", "false", 1, "[1]" },
        { "1", "retainAll", 0, "9", "true", 0, "[]" },
        { "1", "retainAll", 0, "", "true", 0, "[]" },
        { "1", "trimToSize", 0, "", "-", 1, "[1]" },
        { "1", "ensureCapacity", 20, "", "-", 1, "[1]" },
        { "1", "ensureCapacity", 0, "", "-", 1, "[1]" },
        { "1", "ensureCapacity", -1, "", "-", 1, "[1]" },
        { "1", "setSize", 0, "", "-", 0, "[]" },
        { "1", "setSize", 1, "", "-", 1, "[1]" },
        { "1", "setSize", 2, "", "-", 2, "[1, null]" },
        { "1", "setSize", 5, "", "-", 5, "[1, null, null, null, null]" },
        { "1", "clone", 0, "", "[1]", 1, "[1]" },
        { "1,2,3", "add", 0, "9", "true", 4, "[1, 2, 3, 9]" },
        { "1,2,3", "add", 0, "~", "true", 4, "[1, 2, 3, null]" },
        { "1,2,3", "addElement", 0, "9", "-", 4, "[1, 2, 3, 9]" },
        { "1,2,3", "addAt", 0, "9", "-", 4, "[9, 1, 2, 3]" },
        { "1,2,3", "addAt", 1, "9", "-", 4, "[1, 9, 2, 3]" },
        { "1,2,3", "addAt", 2, "9", "-", 4, "[1, 2, 9, 3]" },
        { "1,2,3", "addAt", 3, "9", "-", 4, "[1, 2, 3, 9]" },
        { "1,2,3", "addAt", 4, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "addAt", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "insertElementAt", 0, "9", "-", 4, "[9, 1, 2, 3]" },
        { "1,2,3", "insertElementAt", 2, "9", "-", 4, "[1, 2, 9, 3]" },
        { "1,2,3", "insertElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "insertElementAt", 9, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "set", 0, "9", "1", 3, "[9, 2, 3]" },
        { "1,2,3", "set", 2, "9", "3", 3, "[1, 2, 9]" },
        { "1,2,3", "set", 3, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "set", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "setElementAt", 0, "9", "-", 3, "[9, 2, 3]" },
        { "1,2,3", "setElementAt", 2, "9", "-", 3, "[1, 2, 9]" },
        { "1,2,3", "setElementAt", 3, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "setElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "get", 0, "", "1", 3, "[1, 2, 3]" },
        { "1,2,3", "get", 1, "", "2", 3, "[1, 2, 3]" },
        { "1,2,3", "get", 2, "", "3", 3, "[1, 2, 3]" },
        { "1,2,3", "get", 3, "", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "get", -1, "", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "elementAt", 0, "", "1", 3, "[1, 2, 3]" },
        { "1,2,3", "elementAt", 2, "", "3", 3, "[1, 2, 3]" },
        { "1,2,3", "elementAt", 3, "", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "elementAt", -1, "", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "firstElement", 0, "", "1", 3, "[1, 2, 3]" },
        { "1,2,3", "lastElement", 0, "", "3", 3, "[1, 2, 3]" },
        { "1,2,3", "removeAt", 0, "", "1", 2, "[2, 3]" },
        { "1,2,3", "removeAt", 1, "", "2", 2, "[1, 3]" },
        { "1,2,3", "removeAt", 2, "", "3", 2, "[1, 2]" },
        { "1,2,3", "removeAt", 3, "", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "removeAt", -1, "", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "removeElementAt", 0, "", "-", 2, "[2, 3]" },
        { "1,2,3", "removeElementAt", 2, "", "-", 2, "[1, 2]" },
        { "1,2,3", "removeElementAt", 3, "", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "removeElementAt", -1, "", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "removeObject", 0, "1", "true", 2, "[2, 3]" },
        { "1,2,3", "removeObject", 0, "3", "true", 2, "[1, 2]" },
        { "1,2,3", "removeObject", 0, "~", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "removeObject", 0, "9", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "removeElement", 0, "1", "true", 2, "[2, 3]" },
        { "1,2,3", "removeElement", 0, "~", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "removeElement", 0, "9", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "clear", 0, "", "-", 0, "[]" },
        { "1,2,3", "removeAllElements", 0, "", "-", 0, "[]" },
        { "1,2,3", "indexOf", 0, "1", "0", 3, "[1, 2, 3]" },
        { "1,2,3", "indexOf", 0, "3", "2", 3, "[1, 2, 3]" },
        { "1,2,3", "indexOf", 0, "~", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "indexOf", 0, "9", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOf", 0, "1", "0", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOf", 0, "3", "2", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOf", 0, "~", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOf", 0, "9", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "indexOfFrom", 1, "1", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "indexOfFrom", 0, "3", "2", 3, "[1, 2, 3]" },
        { "1,2,3", "indexOfFrom", 2, "~", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "indexOfFrom", -1, "1", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "indexOfFrom", 9, "1", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOfFrom", 1, "1", "0", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOfFrom", 2, "3", "2", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOfFrom", 0, "~", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOfFrom", -1, "1", "-1", 3, "[1, 2, 3]" },
        { "1,2,3", "lastIndexOfFrom", 9, "1", "!IndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "contains", 0, "1", "true", 3, "[1, 2, 3]" },
        { "1,2,3", "contains", 0, "~", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "contains", 0, "9", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "containsAll", 0, "", "true", 3, "[1, 2, 3]" },
        { "1,2,3", "containsAll", 0, "1", "true", 3, "[1, 2, 3]" },
        { "1,2,3", "containsAll", 0, "1,2", "true", 3, "[1, 2, 3]" },
        { "1,2,3", "containsAll", 0, "1,9", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "containsAll", 0, "~", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "isEmpty", 0, "", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "size", 0, "", "3", 3, "[1, 2, 3]" },
        { "1,2,3", "addAll", 0, "", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "addAll", 0, "9", "true", 4, "[1, 2, 3, 9]" },
        { "1,2,3", "addAll", 0, "9,8", "true", 5, "[1, 2, 3, 9, 8]" },
        { "1,2,3", "addAll", 0, "1,~", "true", 5, "[1, 2, 3, 1, null]" },
        { "1,2,3", "addAllAt", 0, "9", "true", 4, "[9, 1, 2, 3]" },
        { "1,2,3", "addAllAt", 1, "9,8", "true", 5, "[1, 9, 8, 2, 3]" },
        { "1,2,3", "addAllAt", 2, "9", "true", 4, "[1, 2, 9, 3]" },
        { "1,2,3", "addAllAt", 3, "9", "true", 4, "[1, 2, 3, 9]" },
        { "1,2,3", "addAllAt", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "addAllAt", 9, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, 2, 3]" },
        { "1,2,3", "removeAll", 0, "1", "true", 2, "[2, 3]" },
        { "1,2,3", "removeAll", 0, "1,3", "true", 1, "[2]" },
        { "1,2,3", "removeAll", 0, "9", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "removeAll", 0, "", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "removeAll", 0, "~", "false", 3, "[1, 2, 3]" },
        { "1,2,3", "retainAll", 0, "1,3", "true", 2, "[1, 3]" },
        { "1,2,3", "retainAll", 0, "1", "true", 1, "[1]" },
        { "1,2,3", "retainAll", 0, "9", "true", 0, "[]" },
        { "1,2,3", "retainAll", 0, "", "true", 0, "[]" },
        { "1,2,3", "trimToSize", 0, "", "-", 3, "[1, 2, 3]" },
        { "1,2,3", "ensureCapacity", 20, "", "-", 3, "[1, 2, 3]" },
        { "1,2,3", "ensureCapacity", 0, "", "-", 3, "[1, 2, 3]" },
        { "1,2,3", "ensureCapacity", -1, "", "-", 3, "[1, 2, 3]" },
        { "1,2,3", "setSize", 0, "", "-", 0, "[]" },
        { "1,2,3", "setSize", 1, "", "-", 1, "[1]" },
        { "1,2,3", "setSize", 2, "", "-", 2, "[1, 2]" },
        { "1,2,3", "setSize", 5, "", "-", 5, "[1, 2, 3, null, null]" },
        { "1,2,3", "clone", 0, "", "[1, 2, 3]", 3, "[1, 2, 3]" },
        { "1,~,3", "add", 0, "9", "true", 4, "[1, null, 3, 9]" },
        { "1,~,3", "add", 0, "~", "true", 4, "[1, null, 3, null]" },
        { "1,~,3", "addElement", 0, "9", "-", 4, "[1, null, 3, 9]" },
        { "1,~,3", "addAt", 0, "9", "-", 4, "[9, 1, null, 3]" },
        { "1,~,3", "addAt", 1, "9", "-", 4, "[1, 9, null, 3]" },
        { "1,~,3", "addAt", 2, "9", "-", 4, "[1, null, 9, 3]" },
        { "1,~,3", "addAt", 3, "9", "-", 4, "[1, null, 3, 9]" },
        { "1,~,3", "addAt", 4, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "addAt", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "insertElementAt", 0, "9", "-", 4, "[9, 1, null, 3]" },
        { "1,~,3", "insertElementAt", 2, "9", "-", 4, "[1, null, 9, 3]" },
        { "1,~,3", "insertElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "insertElementAt", 9, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "set", 0, "9", "1", 3, "[9, null, 3]" },
        { "1,~,3", "set", 2, "9", "3", 3, "[1, null, 9]" },
        { "1,~,3", "set", 3, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "set", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "setElementAt", 0, "9", "-", 3, "[9, null, 3]" },
        { "1,~,3", "setElementAt", 2, "9", "-", 3, "[1, null, 9]" },
        { "1,~,3", "setElementAt", 3, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "setElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "get", 0, "", "1", 3, "[1, null, 3]" },
        { "1,~,3", "get", 1, "", "null", 3, "[1, null, 3]" },
        { "1,~,3", "get", 2, "", "3", 3, "[1, null, 3]" },
        { "1,~,3", "get", 3, "", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "get", -1, "", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "elementAt", 0, "", "1", 3, "[1, null, 3]" },
        { "1,~,3", "elementAt", 2, "", "3", 3, "[1, null, 3]" },
        { "1,~,3", "elementAt", 3, "", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "elementAt", -1, "", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "firstElement", 0, "", "1", 3, "[1, null, 3]" },
        { "1,~,3", "lastElement", 0, "", "3", 3, "[1, null, 3]" },
        { "1,~,3", "removeAt", 0, "", "1", 2, "[null, 3]" },
        { "1,~,3", "removeAt", 1, "", "null", 2, "[1, 3]" },
        { "1,~,3", "removeAt", 2, "", "3", 2, "[1, null]" },
        { "1,~,3", "removeAt", 3, "", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "removeAt", -1, "", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "removeElementAt", 0, "", "-", 2, "[null, 3]" },
        { "1,~,3", "removeElementAt", 2, "", "-", 2, "[1, null]" },
        { "1,~,3", "removeElementAt", 3, "", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "removeElementAt", -1, "", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "removeObject", 0, "1", "true", 2, "[null, 3]" },
        { "1,~,3", "removeObject", 0, "3", "true", 2, "[1, null]" },
        { "1,~,3", "removeObject", 0, "~", "true", 2, "[1, 3]" },
        { "1,~,3", "removeObject", 0, "9", "false", 3, "[1, null, 3]" },
        { "1,~,3", "removeElement", 0, "1", "true", 2, "[null, 3]" },
        { "1,~,3", "removeElement", 0, "~", "true", 2, "[1, 3]" },
        { "1,~,3", "removeElement", 0, "9", "false", 3, "[1, null, 3]" },
        { "1,~,3", "clear", 0, "", "-", 0, "[]" },
        { "1,~,3", "removeAllElements", 0, "", "-", 0, "[]" },
        { "1,~,3", "indexOf", 0, "1", "0", 3, "[1, null, 3]" },
        { "1,~,3", "indexOf", 0, "3", "2", 3, "[1, null, 3]" },
        { "1,~,3", "indexOf", 0, "~", "1", 3, "[1, null, 3]" },
        { "1,~,3", "indexOf", 0, "9", "-1", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOf", 0, "1", "0", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOf", 0, "3", "2", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOf", 0, "~", "1", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOf", 0, "9", "-1", 3, "[1, null, 3]" },
        { "1,~,3", "indexOfFrom", 1, "1", "-1", 3, "[1, null, 3]" },
        { "1,~,3", "indexOfFrom", 0, "3", "2", 3, "[1, null, 3]" },
        { "1,~,3", "indexOfFrom", 2, "~", "-1", 3, "[1, null, 3]" },
        { "1,~,3", "indexOfFrom", -1, "1", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "indexOfFrom", 9, "1", "-1", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOfFrom", 1, "1", "0", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOfFrom", 2, "3", "2", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOfFrom", 0, "~", "-1", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOfFrom", -1, "1", "-1", 3, "[1, null, 3]" },
        { "1,~,3", "lastIndexOfFrom", 9, "1", "!IndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "contains", 0, "1", "true", 3, "[1, null, 3]" },
        { "1,~,3", "contains", 0, "~", "true", 3, "[1, null, 3]" },
        { "1,~,3", "contains", 0, "9", "false", 3, "[1, null, 3]" },
        { "1,~,3", "containsAll", 0, "", "true", 3, "[1, null, 3]" },
        { "1,~,3", "containsAll", 0, "1", "true", 3, "[1, null, 3]" },
        { "1,~,3", "containsAll", 0, "1,2", "false", 3, "[1, null, 3]" },
        { "1,~,3", "containsAll", 0, "1,9", "false", 3, "[1, null, 3]" },
        { "1,~,3", "containsAll", 0, "~", "true", 3, "[1, null, 3]" },
        { "1,~,3", "isEmpty", 0, "", "false", 3, "[1, null, 3]" },
        { "1,~,3", "size", 0, "", "3", 3, "[1, null, 3]" },
        { "1,~,3", "addAll", 0, "", "false", 3, "[1, null, 3]" },
        { "1,~,3", "addAll", 0, "9", "true", 4, "[1, null, 3, 9]" },
        { "1,~,3", "addAll", 0, "9,8", "true", 5, "[1, null, 3, 9, 8]" },
        { "1,~,3", "addAll", 0, "1,~", "true", 5, "[1, null, 3, 1, null]" },
        { "1,~,3", "addAllAt", 0, "9", "true", 4, "[9, 1, null, 3]" },
        { "1,~,3", "addAllAt", 1, "9,8", "true", 5, "[1, 9, 8, null, 3]" },
        { "1,~,3", "addAllAt", 2, "9", "true", 4, "[1, null, 9, 3]" },
        { "1,~,3", "addAllAt", 3, "9", "true", 4, "[1, null, 3, 9]" },
        { "1,~,3", "addAllAt", -1, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "addAllAt", 9, "9", "!ArrayIndexOutOfBoundsException", 3, "[1, null, 3]" },
        { "1,~,3", "removeAll", 0, "1", "true", 2, "[null, 3]" },
        { "1,~,3", "removeAll", 0, "1,3", "true", 1, "[null]" },
        { "1,~,3", "removeAll", 0, "9", "false", 3, "[1, null, 3]" },
        { "1,~,3", "removeAll", 0, "", "false", 3, "[1, null, 3]" },
        { "1,~,3", "removeAll", 0, "~", "true", 2, "[1, 3]" },
        { "1,~,3", "retainAll", 0, "1,3", "true", 2, "[1, 3]" },
        { "1,~,3", "retainAll", 0, "1", "true", 1, "[1]" },
        { "1,~,3", "retainAll", 0, "9", "true", 0, "[]" },
        { "1,~,3", "retainAll", 0, "", "true", 0, "[]" },
        { "1,~,3", "trimToSize", 0, "", "-", 3, "[1, null, 3]" },
        { "1,~,3", "ensureCapacity", 20, "", "-", 3, "[1, null, 3]" },
        { "1,~,3", "ensureCapacity", 0, "", "-", 3, "[1, null, 3]" },
        { "1,~,3", "ensureCapacity", -1, "", "-", 3, "[1, null, 3]" },
        { "1,~,3", "setSize", 0, "", "-", 0, "[]" },
        { "1,~,3", "setSize", 1, "", "-", 1, "[1]" },
        { "1,~,3", "setSize", 2, "", "-", 2, "[1, null]" },
        { "1,~,3", "setSize", 5, "", "-", 5, "[1, null, 3, null, null]" },
        { "1,~,3", "clone", 0, "", "[1, null, 3]", 3, "[1, null, 3]" },
        { "1,2,3,4,5", "add", 0, "9", "true", 6, "[1, 2, 3, 4, 5, 9]" },
        { "1,2,3,4,5", "add", 0, "~", "true", 6, "[1, 2, 3, 4, 5, null]" },
        { "1,2,3,4,5", "addElement", 0, "9", "-", 6, "[1, 2, 3, 4, 5, 9]" },
        { "1,2,3,4,5", "addAt", 0, "9", "-", 6, "[9, 1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "addAt", 1, "9", "-", 6, "[1, 9, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "addAt", 2, "9", "-", 6, "[1, 2, 9, 3, 4, 5]" },
        { "1,2,3,4,5", "addAt", 3, "9", "-", 6, "[1, 2, 3, 9, 4, 5]" },
        { "1,2,3,4,5", "addAt", 4, "9", "-", 6, "[1, 2, 3, 4, 9, 5]" },
        { "1,2,3,4,5", "addAt", -1, "9", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "insertElementAt", 0, "9", "-", 6, "[9, 1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "insertElementAt", 2, "9", "-", 6, "[1, 2, 9, 3, 4, 5]" },
        { "1,2,3,4,5", "insertElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "insertElementAt", 9, "9", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "set", 0, "9", "1", 5, "[9, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "set", 2, "9", "3", 5, "[1, 2, 9, 4, 5]" },
        { "1,2,3,4,5", "set", 3, "9", "4", 5, "[1, 2, 3, 9, 5]" },
        { "1,2,3,4,5", "set", -1, "9", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "setElementAt", 0, "9", "-", 5, "[9, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "setElementAt", 2, "9", "-", 5, "[1, 2, 9, 4, 5]" },
        { "1,2,3,4,5", "setElementAt", 3, "9", "-", 5, "[1, 2, 3, 9, 5]" },
        { "1,2,3,4,5", "setElementAt", -1, "9", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "get", 0, "", "1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "get", 1, "", "2", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "get", 2, "", "3", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "get", 3, "", "4", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "get", -1, "", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "elementAt", 0, "", "1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "elementAt", 2, "", "3", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "elementAt", 3, "", "4", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "elementAt", -1, "", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "firstElement", 0, "", "1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastElement", 0, "", "5", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeAt", 0, "", "1", 4, "[2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeAt", 1, "", "2", 4, "[1, 3, 4, 5]" },
        { "1,2,3,4,5", "removeAt", 2, "", "3", 4, "[1, 2, 4, 5]" },
        { "1,2,3,4,5", "removeAt", 3, "", "4", 4, "[1, 2, 3, 5]" },
        { "1,2,3,4,5", "removeAt", -1, "", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeElementAt", 0, "", "-", 4, "[2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeElementAt", 2, "", "-", 4, "[1, 2, 4, 5]" },
        { "1,2,3,4,5", "removeElementAt", 3, "", "-", 4, "[1, 2, 3, 5]" },
        { "1,2,3,4,5", "removeElementAt", -1, "", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeObject", 0, "1", "true", 4, "[2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeObject", 0, "3", "true", 4, "[1, 2, 4, 5]" },
        { "1,2,3,4,5", "removeObject", 0, "~", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeObject", 0, "9", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeElement", 0, "1", "true", 4, "[2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeElement", 0, "~", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeElement", 0, "9", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "clear", 0, "", "-", 0, "[]" },
        { "1,2,3,4,5", "removeAllElements", 0, "", "-", 0, "[]" },
        { "1,2,3,4,5", "indexOf", 0, "1", "0", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "indexOf", 0, "3", "2", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "indexOf", 0, "~", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "indexOf", 0, "9", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOf", 0, "1", "0", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOf", 0, "3", "2", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOf", 0, "~", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOf", 0, "9", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "indexOfFrom", 1, "1", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "indexOfFrom", 0, "3", "2", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "indexOfFrom", 2, "~", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "indexOfFrom", -1, "1", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "indexOfFrom", 9, "1", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOfFrom", 1, "1", "0", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOfFrom", 2, "3", "2", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOfFrom", 0, "~", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOfFrom", -1, "1", "-1", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "lastIndexOfFrom", 9, "1", "!IndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "contains", 0, "1", "true", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "contains", 0, "~", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "contains", 0, "9", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "containsAll", 0, "", "true", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "containsAll", 0, "1", "true", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "containsAll", 0, "1,2", "true", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "containsAll", 0, "1,9", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "containsAll", 0, "~", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "isEmpty", 0, "", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "size", 0, "", "5", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "addAll", 0, "", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "addAll", 0, "9", "true", 6, "[1, 2, 3, 4, 5, 9]" },
        { "1,2,3,4,5", "addAll", 0, "9,8", "true", 7, "[1, 2, 3, 4, 5, 9, 8]" },
        { "1,2,3,4,5", "addAll", 0, "1,~", "true", 7, "[1, 2, 3, 4, 5, 1, null]" },
        { "1,2,3,4,5", "addAllAt", 0, "9", "true", 6, "[9, 1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "addAllAt", 1, "9,8", "true", 7, "[1, 9, 8, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "addAllAt", 2, "9", "true", 6, "[1, 2, 9, 3, 4, 5]" },
        { "1,2,3,4,5", "addAllAt", 3, "9", "true", 6, "[1, 2, 3, 9, 4, 5]" },
        { "1,2,3,4,5", "addAllAt", -1, "9", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "addAllAt", 9, "9", "!ArrayIndexOutOfBoundsException", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeAll", 0, "1", "true", 4, "[2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeAll", 0, "1,3", "true", 3, "[2, 4, 5]" },
        { "1,2,3,4,5", "removeAll", 0, "9", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeAll", 0, "", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "removeAll", 0, "~", "false", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "retainAll", 0, "1,3", "true", 2, "[1, 3]" },
        { "1,2,3,4,5", "retainAll", 0, "1", "true", 1, "[1]" },
        { "1,2,3,4,5", "retainAll", 0, "9", "true", 0, "[]" },
        { "1,2,3,4,5", "retainAll", 0, "", "true", 0, "[]" },
        { "1,2,3,4,5", "trimToSize", 0, "", "-", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "ensureCapacity", 20, "", "-", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "ensureCapacity", 0, "", "-", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "ensureCapacity", -1, "", "-", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "setSize", 0, "", "-", 0, "[]" },
        { "1,2,3,4,5", "setSize", 1, "", "-", 1, "[1]" },
        { "1,2,3,4,5", "setSize", 2, "", "-", 2, "[1, 2]" },
        { "1,2,3,4,5", "setSize", 5, "", "-", 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", "clone", 0, "", "[1, 2, 3, 4, 5]", 5, "[1, 2, 3, 4, 5]" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IVector> vector = VectorOf(c.before);
        ASSERT_NE(nullptr, vector.Get());

        EXPECT_STREQ(c.answer, Apply(vector, c.op, c.argument, c.value).string())
                << c.op << " on " << c.before;

        Integer size = -1;
        ASSERT_EQ(NOERROR, vector->GetSize(size));
        EXPECT_EQ(c.size, size) << c.op << " on " << c.before;
        EXPECT_STREQ(c.after, SaidOf(IList::Probe(vector)).string())
                << c.op << " on " << c.before;
    }
}

/**
 * What a line is written as, and the number it is hashed into: the elements
 * between two brackets, a comma and a space between them, and nothing at all
 * in the place of an element that is not there. The number is the one the
 * collection is hashed into in java, which asks every element for its own and
 * folds them together the way a java int wraps.
 */
TEST(VectorTest, WhatEveryLineIsWrittenAsAndHashedInto)
{
    struct {
        const char* before;
        const char* written;
        Long hash;
    }
     CASES[] = {
        { "", "[]", 1 },
        { "1", "[1]", 32 },
        { "1,2,3", "[1, 2, 3]", 30817 },
        { "1,~,3", "[1, null, 3]", 30755 },
        { "~", "[null]", 31 },
        { "~,1", "[null, 1]", 962 },
        { "1,~,~,2", "[1, null, null, 2]", 953314 },
        { "1,2,3,4,5", "[1, 2, 3, 4, 5]", 29615266 },
    };

/**
 * @brief The hash of a line, and the text of it.
 */
    for (const auto& c : CASES) {
        AutoPtr<IVector> vector = VectorOf(c.before);
        ASSERT_NE(nullptr, vector.Get());

        EXPECT_STREQ(c.written, SaidOf(IList::Probe(vector)).string()) << c.before;

        Long hash = 0;
        ASSERT_EQ(NOERROR, IObject::Probe(vector)->GetHashCode(hash));
        EXPECT_EQ(c.hash, hash) << c.before;
    }
}

/**
 * When two lines are the same one: when they hold the same elements in the
 * same order, whether the other one is a vector or any other kind of list,
 * and never when the other one is no line at all.
 */
TEST(VectorTest, WhichLinesAreTheSameLine)
{
    struct {
        const char* one;
        const char* other;
        Boolean same;
    }
     CASES[] = {
        { "", "", true },
        { "", "1", false },
        { "", "1,2,3", false },
        { "", "1,~,3", false },
        { "", "1,2", false },
        { "", "2,1", false },
        { "", "1,2,3,4", false },
        { "1", "", false },
        { "1", "1", true },
        { "1", "1,2,3", false },
        { "1", "1,~,3", false },
        { "1", "1,2", false },
        { "1", "2,1", false },
        { "1", "1,2,3,4", false },
        { "1,2,3", "", false },
        { "1,2,3", "1", false },
        { "1,2,3", "1,2,3", true },
        { "1,2,3", "1,~,3", false },
        { "1,2,3", "1,2", false },
        { "1,2,3", "2,1", false },
        { "1,2,3", "1,2,3,4", false },
        { "1,~,3", "", false },
        { "1,~,3", "1", false },
        { "1,~,3", "1,2,3", false },
        { "1,~,3", "1,~,3", true },
        { "1,~,3", "1,2", false },
        { "1,~,3", "2,1", false },
        { "1,~,3", "1,2,3,4", false },
        { "1,2", "", false },
        { "1,2", "1", false },
        { "1,2", "1,2,3", false },
        { "1,2", "1,~,3", false },
        { "1,2", "1,2", true },
        { "1,2", "2,1", false },
        { "1,2", "1,2,3,4", false },
        { "2,1", "", false },
        { "2,1", "1", false },
        { "2,1", "1,2,3", false },
        { "2,1", "1,~,3", false },
        { "2,1", "1,2", false },
        { "2,1", "2,1", true },
        { "2,1", "1,2,3,4", false },
        { "1,2,3,4", "", false },
        { "1,2,3,4", "1", false },
        { "1,2,3,4", "1,2,3", false },
        { "1,2,3,4", "1,~,3", false },
        { "1,2,3,4", "1,2", false },
        { "1,2,3,4", "2,1", false },
        { "1,2,3,4", "1,2,3,4", true },
    };

    for (const auto& c : CASES) {
        AutoPtr<IVector> vector = VectorOf(c.one);
        ASSERT_NE(nullptr, vector.Get());

        AutoPtr<IVector> asVector = VectorOf(c.other);
        ASSERT_NE(nullptr, asVector.Get());
        Boolean same = false;
        ASSERT_EQ(NOERROR, IObject::Probe(vector)->Equals(asVector, same));
        EXPECT_EQ(c.same, same) << c.one << " / " << c.other;

        // The same, said of a list that is not a vector
        AutoPtr<ICollection> asList = CollectionOf(c.other);
        ASSERT_NE(nullptr, asList.Get());
        same = false;
        ASSERT_EQ(NOERROR, IObject::Probe(vector)->Equals(asList, same));
        EXPECT_EQ(c.same, same) << c.one << " / " << c.other << " as a list";
    }

    AutoPtr<IVector> vector = VectorOf("1,2,3");
    ASSERT_NE(nullptr, vector.Get());

    // Nothing at all is not the same line, and neither is what is no line
    Boolean same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(vector)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    AutoPtr<IInterface> noLine = CoreUtils::Box(String("NOT A VECTOR"));
    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(vector)->Equals(noLine, same));
    EXPECT_FALSE(same);
}

/**
 * The window on a part of the line: what it holds, and what is said when the
 * ends asked for are not places in the line or are the wrong way round.
 */
TEST(VectorTest, WhatTheWindowOnTheLineHolds)
{
    struct {
        const char* before;
        Integer from;
        Integer to;
        const char* window;
    }
     CASES[] = {
        { "1,2,3,4,5", 0, 0, "[]" },
        { "1,2,3,4,5", 0, 2, "[1, 2]" },
        { "1,2,3,4,5", 1, 3, "[2, 3]" },
        { "1,2,3,4,5", 0, 5, "[1, 2, 3, 4, 5]" },
        { "1,2,3,4,5", 2, 5, "[3, 4, 5]" },
        { "1,2,3,4,5", 4, 4, "[]" },
        { "1,2,3,4,5", 3, 1, "!IllegalArgumentException" },
        { "1,2,3,4,5", -1, 2, "!IndexOutOfBoundsException" },
        { "1,2,3,4,5", 0, 6, "!IndexOutOfBoundsException" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IVector> vector = VectorOf(c.before);
        ASSERT_NE(nullptr, vector.Get());

        AutoPtr<IList> view;
        ECode ec = vector->SubList(c.from, c.to, view);
        if (c.window[0] == '!') {
            EXPECT_TRUE(FAILED(ec)) << c.from << ".." << c.to;
            EXPECT_STREQ(c.window + 1, NameOf(ec)) << c.from << ".." << c.to;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.from << ".." << c.to;
        ASSERT_NE(nullptr, view.Get()) << c.from << ".." << c.to;
        EXPECT_STREQ(c.window, SaidOf(IList::Probe(view)).string())
                << c.from << ".." << c.to;
    }
}

/**
 * What breaks a window on the line: every operation that changes the line
 * itself, and also the two that only ask for room - the one that gives the
 * room back and the one that makes more of it - because both of them count as
 * a change of the line. What does not break it is writing over an element
 * that is already there. This is where the missing count of changes in
 * AddAll(collection) shows itself: java breaks the window, this one did not.
 */
TEST(VectorTest, WhatBreaksTheWindowOnTheLine)
{
    struct {
        const char* op;
        Integer argument;
        const char* value;
        const char* answer;
        const char* window;
    }
     CASES[] = {
        { "add", 0, "9", "true", "!ConcurrentModificationException" },
        { "addElement", 0, "9", "-", "!ConcurrentModificationException" },
        { "addAt", 0, "9", "-", "!ConcurrentModificationException" },
        { "addAll", 0, "9", "true", "!ConcurrentModificationException" },
        { "addAllAt", 0, "9", "true", "!ConcurrentModificationException" },
        { "removeAt", 0, "", "1", "!ConcurrentModificationException" },
        { "removeElementAt", 1, "", "-", "!ConcurrentModificationException" },
        { "removeObject", 0, "1", "true", "!ConcurrentModificationException" },
        { "removeElement", 0, "1", "true", "!ConcurrentModificationException" },
        { "clear", 0, "", "-", "!ConcurrentModificationException" },
        { "removeAllElements", 0, "", "-", "!ConcurrentModificationException" },
        { "removeAll", 0, "1", "true", "!ConcurrentModificationException" },
        { "retainAll", 0, "1", "true", "!ConcurrentModificationException" },
        { "set", 1, "9", "2", "[9, 3]" },
        { "setElementAt", 1, "9", "-", "[9, 3]" },
        { "trimToSize", 0, "", "-", "!ConcurrentModificationException" },
        { "ensureCapacity", 20, "", "-", "!ConcurrentModificationException" },
        { "setSize", 3, "", "-", "!ConcurrentModificationException" },
        { "setSize", 5, "", "-", "!ConcurrentModificationException" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IVector> vector = VectorOf("1,2,3,4,5");
        ASSERT_NE(nullptr, vector.Get());

        AutoPtr<IList> view;
        ASSERT_EQ(NOERROR, vector->SubList(1, 3, view));
        ASSERT_NE(nullptr, view.Get());

        EXPECT_STREQ(c.answer, Apply(vector, c.op, c.argument, c.value).string())
                << c.op;

        String said;
        ECode ec = IObject::Probe(view)->ToString(said);
        if (c.window[0] == '!') {
            EXPECT_TRUE(FAILED(ec)) << c.op;
            EXPECT_STREQ(c.window + 1, NameOf(ec)) << c.op;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.op;
        EXPECT_STREQ(c.window, said.string()) << c.op;
    }
}

/**
 * What is copied out of the line: an array of its own, of no more room than
 * the length of the line, and an array the caller holds, which is filled only
 * when there is room in it for every element - an array that is too narrow is
 * not filled with part of the line.
 */
TEST(VectorTest, WhatIsCopiedOutOfTheLine)
{
    struct {
        const char* before;
        const char* kind;
        Integer room;
        Integer size;
        const char* copied;
    }
     CASES[] = {
        { "", "toArray", 0, 0, "[]" },
        { "", "copyInto0", 0, 0, "[]" },
        { "", "copyInto1", 1, 0, "[null]" },
        { "", "copyInto3", 3, 0, "[null, null, null]" },
        { "", "copyInto5", 5, 0, "[null, null, null, null, null]" },
        { "1", "toArray", 0, 1, "[1]" },
        { "1", "copyInto0", 0, 1, "!ArrayIndexOutOfBoundsException" },
        { "1", "copyInto1", 1, 1, "[1]" },
        { "1", "copyInto3", 3, 1, "[1, null, null]" },
        { "1", "copyInto5", 5, 1, "[1, null, null, null, null]" },
        { "1,2,3", "toArray", 0, 3, "[1, 2, 3]" },
        { "1,2,3", "copyInto0", 0, 3, "!ArrayIndexOutOfBoundsException" },
        { "1,2,3", "copyInto1", 1, 3, "!ArrayIndexOutOfBoundsException" },
        { "1,2,3", "copyInto3", 3, 3, "[1, 2, 3]" },
        { "1,2,3", "copyInto5", 5, 3, "[1, 2, 3, null, null]" },
        { "1,~,3", "toArray", 0, 3, "[1, null, 3]" },
        { "1,~,3", "copyInto0", 0, 3, "!ArrayIndexOutOfBoundsException" },
        { "1,~,3", "copyInto1", 1, 3, "!ArrayIndexOutOfBoundsException" },
        { "1,~,3", "copyInto3", 3, 3, "[1, null, 3]" },
        { "1,~,3", "copyInto5", 5, 3, "[1, null, 3, null, null]" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IVector> vector = VectorOf(c.before);
        ASSERT_NE(nullptr, vector.Get());

        if (0 == strcmp(c.kind, "toArray")) {
            Array<IInterface*> objs;
            Array<IInterface*>* objsHeld = nullptr;
            ASSERT_EQ(NOERROR, vector->ToArray(&objsHeld));
            if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
            EXPECT_EQ(c.size, objs.GetLength()) << c.before;
            EXPECT_STREQ(c.copied, SaidOf(objs).string()) << c.before;
            continue;
        }

        Array<IInterface*> into = Array<IInterface*>(c.room);
        ECode ec = vector->CopyInto(into);
        if (c.copied[0] == '!') {
            EXPECT_TRUE(FAILED(ec)) << c.before << " into " << c.room;
            EXPECT_STREQ(c.copied + 1, NameOf(ec)) << c.before << " into " << c.room;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.before << " into " << c.room;
        EXPECT_STREQ(c.copied, SaidOf(into).string()) << c.before << " into " << c.room;
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//---- B193: what a collection inside another says is what the outside says
//
// The text of a collection is the walk over its elements, and the text of an
// element that is a collection itself is the walk over that one. When the
// inner walk refuses - a window whose list was changed behind its back, the
// very window the B33 test arms - the refusal used to be swallowed on the way
// out: the outer text came back with nothing to say and told the caller it
// had gone well. java answers with the refusal, and so does this now.

namespace {

/** Boxes a text, the way the tests here box their things. */
AutoPtr<IInterface> BoxedB193(
    /* [in] */ const char* text)
{
    AutoPtr<IInterface> held = CoreUtils::Box(String(text));
    return held;
}

}  // namespace

TEST(VectorTest, ARefusalInsideIsWhatTheWholeSays)
{
    AutoPtr<IVector> tv;
    ASSERT_EQ(NOERROR, CVector::New(IID_IVector, (IInterface**)&tv));
    ASSERT_EQ(NOERROR, tv->AddElement(BoxedB193("a")));
    AutoPtr<IList> window;
    ASSERT_EQ(NOERROR, tv->SubList(0, 1, window));
    // The list is changed behind the window's back: the window's walk is
    // refused from here on, and with it the window's text.
    ASSERT_EQ(NOERROR, tv->AddElement(BoxedB193("b")));

    // The text of the window itself is refused, the way B33 armed it.
    String windowText;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            IObject::Probe(window.Get())->ToString(windowText));

    // The window stands as an element of another list: the outer text is
    // refused with the very same answer, not told that all went well.
    AutoPtr<IArrayList> outer;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&outer));
    AutoPtr<IInterface> element = static_cast<IInterface*>(window.Get());
    ASSERT_EQ(NOERROR, outer->Add(element));
    String outerText;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            IObject::Probe(outer.Get())->ToString(outerText));

    // And the builder a text is walked into refuses the same way.
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, como::core::CStringBuilder::New(IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            sb->Append(element));
}
/**
 * A collection that refuses the one thing a copy of it asks: to hand over
 * what it holds.
 */
class RefusingCopy242
    : public SyncObject
    , public ICollection
{
public:
    COMO_INTERFACE_DECL();

    ECode Add(IInterface* obj, Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode AddAll(ICollection* c, Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Clear() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Contains(IInterface* obj, Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode ContainsAll(ICollection* c, Boolean& result) override
    {
        result = false;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Equals(IInterface* obj, Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode GetHashCode(Long& hash) override
    {
        hash = 0;
        return NOERROR;
    }

    ECode GetIterator(AutoPtr<IIterator>& it) override
    {
        it = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode IsEmpty(Boolean& empty) override
    {
        empty = true;
        return NOERROR;
    }

    ECode Remove(IInterface* obj, Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode RemoveAll(ICollection* c, Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode RetainAll(ICollection* c, Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode ToArray(Array<IInterface*>** objs) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToArray(const InterfaceID& iid, Array<IInterface*>** objs) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingCopy242, SyncObject, ICollection);

/**
 * B242: java's Vector(Collection c) asks the collection it is given to hand
 * over what it holds, and a collection that refuses has its refusal come out
 * of the constructor. What it must never answer is a vector that is there
 * and empty - which is what this one answered while the answer of the copy
 * was being dropped on the floor.
 */
TEST(VectorTest, WhatACopyThatIsRefusedComesOutOfTheConstructor)
{
    AutoPtr<ICollection> refusing = new RefusingCopy242();

    AutoPtr<IInterface> made;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              CVector::New(refusing, IID_IVector, (IInterface**)&made))
            << "the copy refuses and the construction says so";
    EXPECT_TRUE(made == nullptr)
            << "and there is no vector to hand out either";
}
