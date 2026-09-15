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

#include "como.core.IComparable.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.CLinkedList.h"
#include "como.util.ICollection.h"
#include "como.util.IList.h"
#include "como.util.ILinkedList.h"
#include "como/core/CoreUtils.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::CLinkedList;
using como::util::ICollection;
using como::util::IID_ILinkedList;
using como::util::IID_IList;
using como::util::ILinkedList;
using como::util::IList;

static AutoPtr<ILinkedList> NewLinkedList()
{
    AutoPtr<ILinkedList> list;
    CLinkedList::New(IID_ILinkedList, (IInterface**)&list);
    return list;
}

static Integer SizeOf(
    /* [in] */ ILinkedList* list)
{
    Integer size = 0;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    return size;
}

/** The number a boxed setting of the list stands for. */
static Integer IntOf(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(IInteger::Probe(obj));
}

TEST(LinkedListTest, TestIsRegisteredAsLinkedList)
{
    AutoPtr<ILinkedList> list;
    EXPECT_EQ(NOERROR, CLinkedList::New(IID_ILinkedList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());

    // A linked list is a plain list.
    EXPECT_NE(nullptr, IList::Probe(list.Get()));
}

TEST(LinkedListTest, TestEveryConstructor)
{
    AutoPtr<ILinkedList> plain;
    EXPECT_EQ(NOERROR, CLinkedList::New(IID_ILinkedList,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(0, SizeOf(plain));

    AutoPtr<IList> source;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());
    for (Integer i = 0; i < 10; i++) {
        Boolean changed;
        EXPECT_EQ(NOERROR, source->Add(CoreUtils::Box(i), &changed));
    }

    AutoPtr<ILinkedList> copy;
    EXPECT_EQ(NOERROR, CLinkedList::New(ICollection::Probe(source),
            IID_ILinkedList, (IInterface**)&copy));
    ASSERT_NE(nullptr, copy.Get());
    EXPECT_EQ(10, SizeOf(copy));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, copy->Get(0, obj));
    EXPECT_EQ(0, IntOf(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, copy->Get(9, obj));
    EXPECT_EQ(9, IntOf(obj));
}

TEST(LinkedListTest, TestAddAndGet)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(i)));
    }
    EXPECT_EQ(10, SizeOf(list));

    // What is put in the list is answered for in the order it was put in.
    for (Integer i = 0;  i < 10;  ++i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    // A setting of the list is answered for by what it holds.
    Integer index;
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(5), index));
    EXPECT_EQ(5, index);
    EXPECT_EQ(NOERROR, list->LastIndexOf(CoreUtils::Box(5), index));
    EXPECT_EQ(5, index);

    Boolean result;
    EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(5), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(50), result));
    EXPECT_FALSE(result);

    // The setting of an index is what is answered for it afterwards.
    EXPECT_EQ(NOERROR, list->Set(0, CoreUtils::Box(100)));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_EQ(100, IntOf(obj));
    EXPECT_EQ(10, SizeOf(list));
}

TEST(LinkedListTest, TestBothEndsOfTheList)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(i)));
    }
    EXPECT_EQ(NOERROR, list->AddFirst(CoreUtils::Box(0)));
    EXPECT_EQ(4, SizeOf(list));

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->GetFirst(obj));
    EXPECT_EQ(0, IntOf(obj));
    EXPECT_EQ(NOERROR, list->GetLast(obj));
    EXPECT_EQ(3, IntOf(obj));

    // What is taken from an end of the list is what was put at that end.
    AutoPtr<IInterface> first, last;
    EXPECT_EQ(NOERROR, list->RemoveFirst(&first));
    EXPECT_EQ(0, IntOf(first));
    EXPECT_EQ(NOERROR, list->RemoveLast(&last));
    EXPECT_EQ(3, IntOf(last));
    EXPECT_EQ(2, SizeOf(list));

    // The first of what the list holds more than once is the one that is
    // taken away, and then the last of them.
    for (Integer i = 0;  i < 4;  ++i) {
        EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(1)));
    }
    Boolean changed;
    EXPECT_EQ(NOERROR, list->RemoveFirstOccurrence(CoreUtils::Box(1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->RemoveLastOccurrence(CoreUtils::Box(1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(4, SizeOf(list));
}

TEST(LinkedListTest, TestRemoveAndClear)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 5;  ++i) {
        EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(i)));
    }

    // Taking a setting away takes what it was answered for.
    AutoPtr<IInterface> removed;
    EXPECT_EQ(NOERROR, list->Remove(2, &removed));
    EXPECT_EQ(2, IntOf(removed));
    EXPECT_EQ(4, SizeOf(list));

    Boolean result;
    EXPECT_EQ(NOERROR, list->Remove(CoreUtils::Box(3), &result));
    EXPECT_TRUE(result);
    EXPECT_EQ(3, SizeOf(list));

    EXPECT_EQ(NOERROR, list->Clear());
    EXPECT_EQ(0, SizeOf(list));
}

TEST(LinkedListTest, TestStackAndQueue)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    // A stack gives back the last thing that was put on it.
    for (Integer i = 0;  i < 5;  ++i) {
        EXPECT_EQ(NOERROR, list->Push(CoreUtils::Box(i)));
    }
    EXPECT_EQ(5, SizeOf(list));
    for (Integer i = 4;  i >= 0;  --i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Pop(obj));
        EXPECT_EQ(i, IntOf(obj));
    }
    EXPECT_EQ(0, SizeOf(list));

    // A queue gives back the first thing that was put in it.
    for (Integer i = 0;  i < 5;  ++i) {
        Boolean changed;
        EXPECT_EQ(NOERROR, list->Offer(CoreUtils::Box(i), &changed));
        EXPECT_TRUE(changed);
    }
    AutoPtr<IInterface> head, tail;
    EXPECT_EQ(NOERROR, list->PeekFirst(head));
    EXPECT_EQ(0, IntOf(head));
    EXPECT_EQ(NOERROR, list->PeekLast(tail));
    EXPECT_EQ(4, IntOf(tail));

    for (Integer i = 0;  i < 5;  ++i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Poll(obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    // Neither of them gives anything back while they hold nothing.
    AutoPtr<IInterface> empty;
    EXPECT_EQ(NOERROR, list->Peek(empty));
    EXPECT_EQ(nullptr, empty.Get());
    EXPECT_EQ(NOERROR, list->Poll(empty));
    EXPECT_EQ(nullptr, empty.Get());
}

TEST(LinkedListTest, TestLargeScaleElements)
{
    const Integer count = 4000;
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(i)));
    }
    EXPECT_EQ(count, SizeOf(list));

    // Every element of the list is answered for in the order it was put in.
    for (Integer i = 0;  i < count;  i += 500) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    // Taking every element away from the front of the list empties it.
    for (Integer i = 0;  i < count;  ++i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->RemoveFirst(&obj));
        if (i % 500 == 0) {
            EXPECT_EQ(i, IntOf(obj));
        }
    }
    EXPECT_EQ(0, SizeOf(list));
}
TEST(LinkedListTest, TestConstructedFromACollection)
{
    const Integer count = 1000;
    AutoPtr<IList> arrayList;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&arrayList));
    ASSERT_NE(nullptr, arrayList.Get());
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, arrayList->Add(CoreUtils::Box(i)));
    }

    AutoPtr<ILinkedList> list;
    EXPECT_EQ(NOERROR, CLinkedList::New(ICollection::Probe(arrayList),
            IID_ILinkedList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(count, SizeOf(list));

    // The source may go away: the list owns its own elements.
    arrayList = nullptr;

    for (Integer i = 0;  i < count;  i += 100) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    AutoPtr<ILinkedList> copied;
    EXPECT_EQ(NOERROR, CLinkedList::New(ICollection::Probe(list),
            IID_ILinkedList, (IInterface**)&copied));
    ASSERT_NE(nullptr, copied.Get());
    EXPECT_EQ(count, SizeOf(copied));
}
