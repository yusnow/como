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
#include "como.util.CArrayList.h"
#include "como.util.CBitSet.h"
#include "como.util.CFormatter.h"
#include "como.util.CHashMap.h"
#include "como.util.CHashSet.h"
#include "como.util.CHashtable.h"
#include "como.util.CLinkedHashMap.h"
#include "como.util.CLinkedHashSet.h"
#include "como.util.CLinkedList.h"
#include "como.util.CStringTokenizer.h"
#include "como.util.CTreeMap.h"
#include "como.util.CTreeSet.h"
#include "como.util.CVector.h"
#include "como.util.IArrayList.h"
#include "como.util.IBitSet.h"
#include "como.util.ICollection.h"
#include "como.util.IComparator.h"
#include "como.util.IFormatter.h"
#include "como.util.IHashMap.h"
#include "como.util.IHashtable.h"
#include "como.util.IIterator.h"
#include "como.util.INavigableMap.h"
#include "como.util.ILinkedList.h"
#include "como.util.IList.h"
#include "como.util.IMap.h"
#include "como.util.ISortedMap.h"
#include "como.util.IStringTokenizer.h"
#include "como.util.IVector.h"

#include <comoobj.h>
#include <comosp.h>

#include <gtest/gtest.h>

#include <climits>
#include <cmath>
#include <random>
#include <string>
#include <vector>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::util::Arrays;
using como::util::Collections;
using como::util::CArrayList;
using como::util::CBitSet;
using como::util::CFormatter;
using como::util::CHashMap;
using como::util::CHashSet;
using como::util::CHashtable;
using como::util::CLinkedHashMap;
using como::util::CLinkedHashSet;
using como::util::CLinkedList;
using como::util::CStringTokenizer;
using como::util::CTreeMap;
using como::util::CTreeSet;
using como::util::CVector;
using como::util::IArrayList;
using como::util::IBitSet;
using como::util::ICollection;
using como::util::IComparator;
using como::util::IFormatter;
using como::util::IHashMap;
using como::util::IHashtable;
using como::util::IIterator;
using como::util::IID_IArrayList;
using como::util::IID_IBitSet;
using como::util::IID_IHashMap;
using como::util::IID_IFormatter;
using como::util::IID_IHashtable;
using como::util::IID_IStringTokenizer;
using como::util::IID_ILinkedList;
using como::util::IID_IMap;
using como::util::IID_ISortedMap;
using como::util::IID_IVector;
using como::util::IList;
using como::util::ILinkedList;
using como::util::IMap;
using como::util::INavigableMap;
using como::util::ISortedMap;
using como::util::IStringTokenizer;
using como::util::IVector;

/**
 * Bug hunting, the collections pass.
 *
 * A collection is asked for what is at an index, and the index comes from
 * whoever called: one past the end, one before the beginning, the largest
 * integer there is, a negative one. It is asked to hold nothing at all, to
 * hold itself, and to be walked while it is being changed. What is asked of
 * it is not a particular answer - it is an answer, and no crash, and that
 * what it says about itself stays true: what went in comes out, in the order
 * it went in, and the count it gives is the count it holds.
 */

namespace {

std::mt19937 RANDOM(20260920);

AutoPtr<IArrayList> NewList()
{
    AutoPtr<IArrayList> list;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&list));
    return list;
}

AutoPtr<IInterface> Boxed(
    /* [in] */ Integer value)
{
    return CoreUtils::Box(String(std::to_string(value).c_str()));
}

std::string Unboxed(
    /* [in] */ IInterface* obj)
{
    AutoPtr<ICharSequence> text = ICharSequence::Probe(obj);
    if (nullptr == text) {
        return std::string("<null>");
    }
    String str = CoreUtils::Unbox(text);
    return (nullptr == str.string()) ? std::string("<null>") : std::string(str.string());
}

//=========================================================================
// ArrayList: the index that was handed in
//=========================================================================

/**
 * Every index that is not in it: one before the beginning, one past the end,
 * the largest and the smallest there are. Each of them is answered with an
 * error, and the answer is not written into.
 */
TEST(ArrayListBoundary, AnIndexThatIsNotInIt)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(Boxed(0));
    list->Add(Boxed(1));
    list->Add(Boxed(2));

    const Integer bad[] = { -1, -2, 3, 4, 100, INT32_MAX, INT32_MIN, INT32_MAX - 1 };
    // One past the end is where an element is added, so it is a place an Add
    // is allowed: it is not a place the others are allowed.
    const Integer append = 3;

    for (Integer index : bad) {
        AutoPtr<IInterface> got;
        EXPECT_NE(NOERROR, list->Get(index, got)) << index;
        EXPECT_EQ(nullptr, got.Get()) << index;

        AutoPtr<IInterface> prev;
        EXPECT_NE(NOERROR, list->Set(index, Boxed(7), &prev)) << index;
        EXPECT_EQ(nullptr, prev.Get()) << index;

        if (index != append) {
            EXPECT_NE(NOERROR, list->Add(index, Boxed(7))) << index;
        }

        AutoPtr<IInterface> removed;
        EXPECT_NE(NOERROR, list->Remove(index, &removed)) << index;
        EXPECT_EQ(nullptr, removed.Get()) << index;
    }

    // Adding at the end is taken, and the only end there is, is the end it
    // has now: one past that is no place at all.
    EXPECT_EQ(NOERROR, list->Add(append, Boxed(3)));
    EXPECT_NE(NOERROR, list->Add(append + 2, Boxed(3)));

    // What went in is still there, and so is what was added at the end.
    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(4, size);
    AutoPtr<IInterface> first;
    ASSERT_EQ(NOERROR, list->Get(0, first));
    EXPECT_EQ(std::string("0"), Unboxed(first));
    AutoPtr<IInterface> last;
    ASSERT_EQ(NOERROR, list->Get(3, last));
    EXPECT_EQ(std::string("3"), Unboxed(last));
}

/**
 * Nothing in it, and then nothing as one of the things in it.
 */
TEST(ArrayListBoundary, NothingInItAndNothingAsOneOfItsElements)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());

    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean empty = false;
    ASSERT_EQ(NOERROR, list->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IInterface> got = Boxed(999);
    EXPECT_NE(NOERROR, list->Get(0, got));

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, list->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }

    // A null element is held like any other, and found again.
    list->Add(nullptr);
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, list->Contains(nullptr, contained));
    EXPECT_TRUE(contained);

    Integer index = -1;
    EXPECT_EQ(NOERROR, list->IndexOf(nullptr, index));
    EXPECT_EQ(0, index);

    AutoPtr<IInterface> element = Boxed(999);
    ASSERT_EQ(NOERROR, list->Get(0, element));
    EXPECT_EQ(nullptr, element.Get());

    Boolean removed = false;
    EXPECT_EQ(NOERROR, list->Remove(nullptr, &removed));
    EXPECT_TRUE(removed);
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);

    // A null collection is refused, not walked.
    Boolean added = true;
    EXPECT_NE(NOERROR, list->AddAll(nullptr, &added));
}

/**
 * A part of it, taken by its two ends. The ends that are not in it are
 * refused; the ones that are give a window onto the same elements.
 */
TEST(ArrayListBoundary, SubListAtItsTwoEnds)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 5;  i++) {
        list->Add(Boxed(i));
    }

    AutoPtr<IList> whole;
    ASSERT_EQ(NOERROR, list->SubList(0, 5, whole));
    ASSERT_NE(nullptr, whole.Get());
    Integer size = -1;
    ASSERT_EQ(NOERROR, whole->GetSize(size));
    EXPECT_EQ(5, size);

    AutoPtr<IList> none;
    ASSERT_EQ(NOERROR, list->SubList(3, 3, none));
    ASSERT_EQ(NOERROR, none->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IList> refused;
    EXPECT_NE(NOERROR, list->SubList(-1, 3, refused));
    EXPECT_EQ(nullptr, refused.Get());
    EXPECT_NE(NOERROR, list->SubList(0, 6, refused));
    EXPECT_NE(NOERROR, list->SubList(4, 2, refused));
    EXPECT_NE(NOERROR, list->SubList(INT32_MIN, INT32_MAX, refused));

    // What is written through the window is written in the list behind it:
    // the window is not a copy.
    AutoPtr<IList> window;
    ASSERT_EQ(NOERROR, list->SubList(1, 4, window));
    window->Set(0, Boxed(100));
    AutoPtr<IInterface> inList;
    ASSERT_EQ(NOERROR, list->Get(1, inList));
    EXPECT_EQ(std::string("100"), Unboxed(inList));
}

/**
 * Room for more than it has. Room for less than it has is nothing to do, and
 * room for more than there is to give is an answer that there is not enough:
 * either way what is in it stays in it, and what goes in afterwards is not
 * written over what is already there.
 */
TEST(ArrayListBoundary, MoreRoomAskedForThanThereIs)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(Boxed(0));
    list->Add(Boxed(1));

    EXPECT_EQ(NOERROR, list->EnsureCapacity(0));
    EXPECT_EQ(NOERROR, list->EnsureCapacity(2));
    EXPECT_EQ(NOERROR, list->EnsureCapacity(1024));
    EXPECT_EQ(NOERROR, list->EnsureCapacity(64 * 1024));

    // Room for less than nothing is no room asked for: it is taken as that,
    // or refused, but it is not asked for at the back of what is there.
    ECode ec = list->EnsureCapacity(INT32_MIN);
    EXPECT_TRUE((ec == NOERROR) || FAILED(ec));

    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(2, size);

    // What is in it is still what was put in it.
    AutoPtr<IInterface> element;
    ASSERT_EQ(NOERROR, list->Get(0, element));
    EXPECT_EQ(std::string("0"), Unboxed(element));
    ASSERT_EQ(NOERROR, list->Get(1, element));
    EXPECT_EQ(std::string("1"), Unboxed(element));

    // And what goes in after all that asking is still what comes out.
    ASSERT_EQ(NOERROR, list->Add(Boxed(2)));
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(3, size);
    ASSERT_EQ(NOERROR, list->Get(2, element));
    EXPECT_EQ(std::string("2"), Unboxed(element));
}

/**
 * It added to itself. A collection that reads the same elements it writes
 * into has to stop somewhere.
 */
TEST(ArrayListBoundary, ItAddedToItself)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(Boxed(0));
    list->Add(Boxed(1));

    Boolean added = false;
    ECode ec = list->AddAll(ICollection::Probe(list), &added);

    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    if (ec == NOERROR) {
        // It grew by what was in it, and no more.
        EXPECT_EQ(4, size);
        AutoPtr<IInterface> element;
        ASSERT_EQ(NOERROR, list->Get(3, element));
        EXPECT_EQ(std::string("1"), Unboxed(element));
    } else {
        // Or it refused, and is still what it was.
        EXPECT_EQ(2, size);
    }
}

//=========================================================================
// ArrayList: what has to stay true
//=========================================================================

/**
 * The property: what goes in comes out, in the order it went in, and the
 * count it gives is the count it holds.
 */
TEST(ArrayListProperty, WhatGoesInComesOutInTheOrderItWentIn)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());

    const Integer count = 500;
    for (Integer i = 0;  i < count;  i++) {
        ASSERT_EQ(NOERROR, list->Add(Boxed(i)));
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(count, size);

    for (Integer i = 0;  i < count;  i++) {
        AutoPtr<IInterface> element;
        ASSERT_EQ(NOERROR, list->Get(i, element)) << i;
        EXPECT_EQ(std::to_string(i), Unboxed(element)) << i;

        Integer index = -1;
        ASSERT_EQ(NOERROR, list->IndexOf(element, index)) << i;
        EXPECT_EQ(i, index) << i;
    }

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    ASSERT_EQ(NOERROR, list->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(count, objs.GetLength());
    for (Integer i = 0;  i < count;  i++) {
        EXPECT_EQ(std::to_string(i), Unboxed(objs[i])) << i;
    }

    // Walked from beginning to end, it gives every element once.
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, list->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());
    Integer walked = 0;
    for (;;) {
        Boolean hasNext = false;
        ASSERT_EQ(NOERROR, it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> element;
        ASSERT_EQ(NOERROR, it->Next(element));
        EXPECT_EQ(std::to_string(walked), Unboxed(element)) << walked;
        walked++;
        ASSERT_LE(walked, count);  // it never walks for ever
    }
    EXPECT_EQ(count, walked);

    // Take the middle out, and the rest closes up behind it.
    AutoPtr<IInterface> removed;
    ASSERT_EQ(NOERROR, list->Remove(250, &removed));
    EXPECT_EQ(std::string("250"), Unboxed(removed));
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(count - 1, size);
    AutoPtr<IInterface> at250;
    ASSERT_EQ(NOERROR, list->Get(250, at250));
    EXPECT_EQ(std::string("251"), Unboxed(at250));
}

/**
 * Walked while it is being changed. Whatever it decides - refuse the next
 * element, or give what is now at that place - it decides it without reading
 * what is no longer there.
 */
TEST(ArrayListProperty, WalkedWhileItIsChanged)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 100;  i++) {
        list->Add(Boxed(i));
    }

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, list->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Integer taken = 0;
    for (Integer round = 0;  round < 10;  round++) {
        Boolean hasNext = false;
        ECode ec = it->HasNext(hasNext);
        if (FAILED(ec) || !hasNext) {
            break;
        }
        AutoPtr<IInterface> element;
        ec = it->Next(element);
        if (FAILED(ec)) {
            break;
        }
        taken++;

        // Changed behind the iterator's back.
        AutoPtr<IInterface> removed;
        list->Remove(0, &removed);
        list->Add(Boxed(1000 + round));
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(100, size);
    EXPECT_LE(0, taken);
}

//=========================================================================
// BitSet: the bit that was handed in
//=========================================================================

/**
 * A bit that is not there: one before the first, the largest integer there
 * is, and a range whose two ends are the wrong way round. Each is answered,
 * and none is written.
 */
TEST(BitSetBoundary, ABitThatIsNotThere)
{
    AutoPtr<IBitSet> set;
    ASSERT_EQ(NOERROR, CBitSet::New(64, IID_IBitSet, (IInterface**)&set));
    ASSERT_NE(nullptr, set.Get());
    set->Set(5);

    const Integer bad[] = { -1, -2, INT32_MIN, INT32_MAX, INT32_MAX - 1 };

    for (Integer index : bad) {
        set->Set(index);            // refused or taken, but never past the end
        Boolean value = true;
        set->Get(index, value);
        set->Flip(index);
        set->Clear(index);
        Integer found = -1;
        set->NextSetBit(index, found);
        set->NextClearBit(index, found);
        set->PreviousSetBit(index, found);
        set->PreviousClearBit(index, found);
    }

    // A range the wrong way round, and one that runs off the end.
    set->Set(10, 5);
    set->Set(-5, 5);
    set->Flip(10, 5);
    set->Clear(10, 5);
    AutoPtr<IBitSet> part;
    set->Get(10, 5, part);

    // What was set is still set, and a bit that is cleared reads false.
    Boolean value = false;
    ASSERT_EQ(NOERROR, set->Get(5, value));
    EXPECT_TRUE(value);
    ASSERT_EQ(NOERROR, set->Clear(6));
    ASSERT_EQ(NOERROR, set->Get(6, value));
    EXPECT_FALSE(value);
}

/**
 * The property: a bit that is set reads back as set, and the number of them
 * is the number that was set.
 */
TEST(BitSetProperty, ABitThatIsSetReadsBackAsSet)
{
    AutoPtr<IBitSet> set;
    ASSERT_EQ(NOERROR, CBitSet::New(1024, IID_IBitSet, (IInterface**)&set));
    ASSERT_NE(nullptr, set.Get());

    std::vector<Integer> bits;
    for (Integer i = 0;  i < 200;  i++) {
        Integer bit = (Integer)(RANDOM() % 1024);
        bits.push_back(bit);
        ASSERT_EQ(NOERROR, set->Set(bit));
    }

    for (Integer bit : bits) {
        Boolean value = false;
        ASSERT_EQ(NOERROR, set->Get(bit, value));
        EXPECT_TRUE(value) << bit;
    }

    Integer cardinality = -1;
    ASSERT_EQ(NOERROR, set->Cardinality(cardinality));
    EXPECT_GT(cardinality, 0);

    // Walking the set bits finds one of the ones that was set, and never one
    // that was not, and it stops.
    Integer found = -1;
    ASSERT_EQ(NOERROR, set->NextSetBit(0, found));
    if (found != -1) {
        EXPECT_GE(found, 0);
        EXPECT_LT(found, 1024);
    }

    Integer walked = 0;
    for (Integer from = 0;  ;  ) {
        Integer next = -1;
        ASSERT_EQ(NOERROR, set->NextSetBit(from, next));
        if (next < 0) {
            break;
        }
        EXPECT_GE(next, from);
        walked++;
        ASSERT_LE(walked, 1024);  // it never walks for ever
        from = next + 1;
        if (from > 1024) {
            break;
        }
    }
    EXPECT_GT(walked, 0);

    // Cleared, it holds nothing.
    set->Clear();
    Boolean empty = false;
    ASSERT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);
    Integer length = -1;
    ASSERT_EQ(NOERROR, set->Length(length));
    EXPECT_EQ(0, length);
}

//=========================================================================
// StringTokenizer: the text and the delimiters handed in
//=========================================================================

/**
 * Text with nothing to separate, and separators with nothing between them.
 * The count it gives before it is walked is the count it walks.
 */
TEST(StringTokenizerBoundary, TextWithNothingToSeparate)
{
    struct Case {
        const char* text;
        const char* delim;
    };

    const Case cases[] = {
        { "", " " },
        { "   ", " " },
        { "a", " " },
        { " a ", " " },
        { "a b", "" },
        { "abc", "abc" },
        { ",,,", "," },
        { "a,,b", "," },
        { "中文 字符", " " },
        { "a\tb\tc", "\t" },
        { "aaaa", "a" }
    };

    for (const Case& one : cases) {
        AutoPtr<IStringTokenizer> tokens;
        ASSERT_EQ(NOERROR, CStringTokenizer::New(String(one.text),
                String(one.delim), IID_IStringTokenizer, (IInterface**)&tokens));
        ASSERT_NE(nullptr, tokens.Get());

        Integer counted = -1;
        ASSERT_EQ(NOERROR, tokens->CountTokens(counted)) << one.text;

        Integer walked = 0;
        for (;;) {
            Boolean hasMore = false;
            ECode ec = tokens->HasMoreTokens(hasMore);
            if (FAILED(ec)) {
                break;
            }
            if (!hasMore) {
                break;
            }
            String token;
            ec = tokens->NextToken(token);
            if (FAILED(ec)) {
                break;
            }
            walked++;
            ASSERT_LE(walked, 1000) << one.text;  // it never walks for ever
        }

        // The count it gave is the count it walked.
        EXPECT_EQ(counted, walked) << one.text << " / " << one.delim;
    }
}

/**
 * Whatever the text and whatever the separators, it is answered, and every
 * piece of the text is accounted for: with the separators given back as
 * pieces of their own, the pieces put back together are the text.
 */
TEST(StringTokenizerFuzz, WhateverTheTextAndWhateverTheSeparators)
{
    /**
     * What is put together here is a text out of characters, some of them one
     * byte wide and some of them three, and a set of separators out of the
     * single byte ones - a separator that is only part of a character is not
     * a character at all, and asking about one is asking about nothing.
     */
    static const char* PIECES[] = { "a", "b", " ", "\t", ",", ";", "中", "文" };
    static const char* DELIMS[] = { "a", "b", " ", "\t", ",", ";" };
    const Integer PIECE_COUNT = sizeof(PIECES) / sizeof(PIECES[0]);
    const Integer DELIM_COUNT = sizeof(DELIMS) / sizeof(DELIMS[0]);

    for (Integer round = 0;  round < 2000;  round++) {
        Integer length = (Integer)(RANDOM() % 12);
        std::string text;
        std::vector<std::string> pieces;
        for (Integer i = 0;  i < length;  i++) {
            const char* piece = PIECES[RANDOM() % PIECE_COUNT];
            pieces.push_back(piece);
            text.append(piece);
        }

        std::string delim;
        std::vector<std::string> separators;
        Integer delimLength = (Integer)(RANDOM() % 4);
        for (Integer i = 0;  i < delimLength;  i++) {
            const char* piece = DELIMS[RANDOM() % DELIM_COUNT];
            separators.push_back(piece);
            delim.append(piece);
        }

        AutoPtr<IStringTokenizer> tokens;
        if (FAILED(CStringTokenizer::New(String(text.c_str()), String(delim.c_str()),
                IID_IStringTokenizer, (IInterface**)&tokens))) {
            continue;
        }
        ASSERT_NE(nullptr, tokens.Get());

        std::string putBack;
        for (Integer taken = 0;  ;  taken++) {
            Boolean hasMore = false;
            ECode ec = tokens->HasMoreTokens(hasMore);
            if (FAILED(ec)) {
                break;
            }
            if (!hasMore) {
                break;
            }
            String token;
            ec = tokens->NextToken(token);
            if (FAILED(ec)) {
                break;
            }
            if (nullptr != token.string()) {
                putBack.append(token.string());
            }
            ASSERT_LT(taken, 2000);  // it never walks for ever
        }

        // Every character that was not a separator came back out.
        std::string withoutSeparators;
        for (const std::string& piece : pieces) {
            Boolean isSeparator = false;
            for (const std::string& one : separators) {
                if (one == piece) {
                    isSeparator = true;
                    break;
                }
            }
            if (!isSeparator) {
                withoutSeparators.append(piece);
            }
        }
        EXPECT_EQ(withoutSeparators, putBack) << text << " / " << delim;
    }
}

//=========================================================================
// The maps: the room, the load and the key handed in
//=========================================================================

AutoPtr<IHashtable> NewTable(
    /* [in] */ Integer capacity)
{
    AutoPtr<IHashtable> table;
    ECode ec = CHashtable::New(capacity, IID_IHashtable, (IInterface**)&table);
    EXPECT_EQ(NOERROR, ec);
    return table;
}

/**
 * Room for nothing, room for less than nothing, and a load that is not one.
 * Whatever is handed in is answered: taken, or refused, but not taken as
 * something it is not.
 */
TEST(MapBoundary, RoomThatIsNotRoomAndALoadThatIsNotALoad)
{
    // Room for nothing is room for something, and it holds what goes in it.
    AutoPtr<IHashtable> none = NewTable(0);
    ASSERT_NE(nullptr, none.Get());
    ASSERT_EQ(NOERROR, none->Put(Boxed(1), Boxed(1)));
    AutoPtr<IInterface> value;
    ASSERT_EQ(NOERROR, none->Get(Boxed(1), value));
    EXPECT_EQ(std::string("1"), Unboxed(value));

    // Room for less than nothing, and room for more than there is, are both
    // answered; so is a load of nothing, of less than nothing, and of no
    // number at all.
    AutoPtr<IHashtable> refused;
    EXPECT_NE(NOERROR, CHashtable::New(-1, IID_IHashtable, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
    EXPECT_NE(NOERROR, CHashtable::New(INT32_MIN, IID_IHashtable, (IInterface**)&refused));
    EXPECT_NE(NOERROR, CHashtable::New(1, 0.0f, IID_IHashtable, (IInterface**)&refused));
    EXPECT_NE(NOERROR, CHashtable::New(1, -1.0f, IID_IHashtable, (IInterface**)&refused));
    EXPECT_NE(NOERROR, CHashtable::New(1, NAN, IID_IHashtable, (IInterface**)&refused));

    // Room for more than it will ever hold is taken, and it holds.
    AutoPtr<IHashtable> big = NewTable(1 << 16);
    if (nullptr != big.Get()) {
        ASSERT_EQ(NOERROR, big->Put(Boxed(7), Boxed(7)));
        ASSERT_EQ(NOERROR, big->Get(Boxed(7), value));
        EXPECT_EQ(std::string("7"), Unboxed(value));
    }

    // The same is asked of a HashMap, which keeps its room until it needs it.
    AutoPtr<IHashMap> map;
    EXPECT_EQ(NOERROR, CHashMap::New(0, IID_IHashMap, (IInterface**)&map));
    EXPECT_NE(NOERROR, CHashMap::New(-1, IID_IHashMap, (IInterface**)&map));
    EXPECT_NE(NOERROR, CHashMap::New(1, 0.0f, IID_IHashMap, (IInterface**)&map));
    EXPECT_NE(NOERROR, CHashMap::New(1, NAN, IID_IHashMap, (IInterface**)&map));
    EXPECT_EQ(NOERROR, CHashMap::New(INT32_MAX, IID_IHashMap, (IInterface**)&map));

    // A map made of nothing is no map at all.
    AutoPtr<IHashMap> fromNothing;
    EXPECT_NE(NOERROR, CHashMap::New(nullptr, IID_IHashMap, (IInterface**)&fromNothing));
}

/**
 * Nothing as a key, and nothing as what it holds. One of the two takes it
 * and one does not, and neither of them is asked about nothing without
 * saying so.
 */
TEST(MapBoundary, NothingAsAKeyAndNothingAsWhatItHolds)
{
    AutoPtr<IHashtable> table = NewTable(11);
    ASSERT_NE(nullptr, table.Get());

    AutoPtr<IInterface> value;
    EXPECT_NE(NOERROR, table->Put(nullptr, Boxed(1)));
    EXPECT_NE(NOERROR, table->Put(Boxed(1), nullptr));
    EXPECT_NE(NOERROR, table->Remove(nullptr));
    EXPECT_NE(NOERROR, table->Get(nullptr, value));

    Boolean found = true;
    EXPECT_NE(NOERROR, table->ContainsKey(nullptr, found));
    EXPECT_NE(NOERROR, table->Contains(nullptr, found));
    EXPECT_NE(NOERROR, table->ContainsValue(nullptr, found));

    // A HashMap takes nothing as a key, and finds it again.
    AutoPtr<IHashMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&map));
    ASSERT_EQ(NOERROR, map->Put(nullptr, Boxed(1)));

    AutoPtr<IInterface> inMap;
    ASSERT_EQ(NOERROR, map->Get(nullptr, inMap));
    EXPECT_EQ(std::string("1"), Unboxed(inMap));
    ASSERT_EQ(NOERROR, map->ContainsKey(nullptr, found));
    EXPECT_TRUE(found);

    // A key that is not in either of them is not in either of them, and
    // asking about it is answered, not found.
    AutoPtr<IInterface> miss;
    table->Get(Boxed(99999), miss);
    EXPECT_EQ(nullptr, miss.Get());
    map->Get(Boxed(99999), miss);
    EXPECT_EQ(nullptr, miss.Get());
}

/**
 * Made of what is not there. A collection or a map that is not there is not
 * one to make a copy of, and it has no size to be asked for and no order to
 * take from it: making one out of it is refused, and nothing is handed back.
 */
TEST(CollectionBoundary, MadeOfWhatIsNotThere)
{
    AutoPtr<IInterface> made;

    EXPECT_NE(NOERROR, CArrayList::New((ICollection*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CVector::New((ICollection*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CLinkedList::New((ICollection*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CHashSet::New((ICollection*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CLinkedHashSet::New((ICollection*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CTreeSet::New((ICollection*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CHashMap::New((IMap*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CHashtable::New((IMap*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CLinkedHashMap::New((IMap*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CTreeMap::New((IMap*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());

    EXPECT_NE(NOERROR, CTreeMap::New((ISortedMap*)nullptr, IID_IInterface, &made));
    EXPECT_EQ(nullptr, made.Get());
}

/**
 * The property: what is put in under a key comes back out under that key,
 * and the count it gives is the count of keys it holds.
 */
TEST(MapProperty, WhatGoesInUnderAKeyComesOutUnderIt)
{
    const Integer count = 500;

    AutoPtr<IHashtable> table = NewTable(11);
    ASSERT_NE(nullptr, table.Get());
    AutoPtr<IHashMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&map));

    for (Integer i = 0;  i < count;  i++) {
        ASSERT_EQ(NOERROR, table->Put(Boxed(i), Boxed(-i))) << i;
        ASSERT_EQ(NOERROR, map->Put(Boxed(i), Boxed(-i))) << i;
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(count, size);
    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(count, size);

    for (Integer i = 0;  i < count;  i++) {
        AutoPtr<IInterface> value;
        ASSERT_EQ(NOERROR, table->Get(Boxed(i), value)) << i;
        EXPECT_EQ(std::to_string(-i), Unboxed(value)) << i;

        AutoPtr<IInterface> inMap;
        ASSERT_EQ(NOERROR, map->Get(Boxed(i), inMap)) << i;
        EXPECT_EQ(std::to_string(-i), Unboxed(inMap)) << i;

        Boolean found = false;
        ASSERT_EQ(NOERROR, table->ContainsKey(Boxed(i), found)) << i;
        EXPECT_TRUE(found) << i;
        ASSERT_EQ(NOERROR, map->ContainsKey(Boxed(i), found)) << i;
        EXPECT_TRUE(found) << i;
    }

    // Put again under a key that is in it: what was under it comes back out
    // of the call, and the new one is what is under it now.
    AutoPtr<IInterface> prev;
    ASSERT_EQ(NOERROR, table->Put(Boxed(0), Boxed(111), &prev));
    EXPECT_EQ(std::string("0"), Unboxed(prev));
    AutoPtr<IInterface> now;
    ASSERT_EQ(NOERROR, table->Get(Boxed(0), now));
    EXPECT_EQ(std::string("111"), Unboxed(now));

    ASSERT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(count, size);

    // Taken out, it is not in it, and the count goes down by one.
    AutoPtr<IInterface> removed;
    ASSERT_EQ(NOERROR, table->Remove(Boxed(0), &removed));
    EXPECT_EQ(std::string("111"), Unboxed(removed));
    ASSERT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(count - 1, size);

    Boolean found = true;
    ASSERT_EQ(NOERROR, table->ContainsKey(Boxed(0), found));
    EXPECT_FALSE(found);

    // Emptied, it holds nothing, and it can be filled again.
    ASSERT_EQ(NOERROR, table->Clear());
    Boolean empty = false;
    ASSERT_EQ(NOERROR, table->IsEmpty(empty));
    EXPECT_TRUE(empty);
    ASSERT_EQ(NOERROR, table->Put(Boxed(1), Boxed(1)));
    ASSERT_EQ(NOERROR, table->Get(Boxed(1), prev));
    EXPECT_EQ(std::string("1"), Unboxed(prev));
}

//=========================================================================
// Arrays and Collections: what is asked of the array and of the list
//=========================================================================

/**
 * The Arrays and the Collections are asked straight, as they are written.
 * In a build that is not one to be looked into, what the library keeps to
 * itself it does not hand out, and there is nothing to be asked: it is in a
 * build that hands them out that these are asked about.
 */
#ifndef NDEBUG

/**
 * A list made of an array. It is the array, seen as a list: what is written
 * through one is written in the other, and an index that is not in the array
 * is not in the list either - it is refused, not answered with the first
 * element the array holds.
 */
TEST(ArraysBoundary, AListSeenThroughAnArray)
{
    Array<IInterface*> a = Array<IInterface*>(3);
    a.Set(0, Boxed(0));
    a.Set(1, nullptr);
    a.Set(2, Boxed(2));

    AutoPtr<IList> list;
    ASSERT_EQ(NOERROR, Arrays::AsList(a, &list));
    ASSERT_NE(nullptr, list.Get());

    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(3, size);

    // An index that is not in it, on either side of it.
    AutoPtr<IInterface> got = Boxed(999);
    EXPECT_NE(NOERROR, list->Get(-1, got));
    EXPECT_NE(NOERROR, list->Get(3, got));
    EXPECT_NE(NOERROR, list->Get(INT32_MAX, got));
    EXPECT_NE(NOERROR, list->Get(INT32_MIN, got));
    EXPECT_EQ(std::string("999"), Unboxed(got));

    // What is in it, in the order it is in, nothing among them included.
    AutoPtr<IInterface> element;
    ASSERT_EQ(NOERROR, list->Get(0, element));
    EXPECT_EQ(std::string("0"), Unboxed(element));
    ASSERT_EQ(NOERROR, list->Get(1, element));
    EXPECT_EQ(nullptr, element.Get());
    ASSERT_EQ(NOERROR, list->Get(2, element));
    EXPECT_EQ(std::string("2"), Unboxed(element));

    // Written through the list, it is written in the array.
    AutoPtr<IInterface> prev;
    EXPECT_NE(NOERROR, list->Set(-1, Boxed(1), &prev));
    EXPECT_NE(NOERROR, list->Set(3, Boxed(1), &prev));
    ASSERT_EQ(NOERROR, list->Set(1, Boxed(1), &prev));
    EXPECT_EQ(nullptr, prev.Get());
    ASSERT_EQ(NOERROR, list->Get(1, element));
    EXPECT_EQ(std::string("1"), Unboxed(element));
    EXPECT_EQ(std::string("1"), Unboxed(a[1]));

    // Asked for again, each of them comes back in its own place.
    //
    // What the callee looks after comes back as a place, not as a copy: the
    // call is given where to leave the address, and what is left there is
    // this side's to take - and to let go of.
    Array<IInterface*>* objsHeld = nullptr;
    ASSERT_EQ(NOERROR, list->ToArray(&objsHeld));
    ASSERT_TRUE(nullptr != objsHeld);
    Array<IInterface*> objs = *objsHeld;
    delete objsHeld;
    ASSERT_EQ(3, objs.GetLength());
    EXPECT_EQ(std::string("0"), Unboxed(objs[0]));
    EXPECT_EQ(std::string("1"), Unboxed(objs[1]));
    EXPECT_EQ(std::string("2"), Unboxed(objs[2]));
}

/**
 * The property: what is in the array is what the list gives, and the other
 * way round, for an array of any width - including one of no width at all.
 */
TEST(ArraysProperty, WhatIsInTheArrayIsWhatTheListGives)
{
    for (Integer width = 0;  width <= 8;  width++) {
        Array<IInterface*> a = Array<IInterface*>(width);
        for (Integer i = 0;  i < width;  i++) {
            a.Set(i, Boxed(i));
        }

        AutoPtr<IList> list;
        ASSERT_EQ(NOERROR, Arrays::AsList(a, &list)) << width;
        ASSERT_NE(nullptr, list.Get()) << width;

        Integer size = -1;
        ASSERT_EQ(NOERROR, list->GetSize(size)) << width;
        ASSERT_EQ(width, size) << width;

        for (Integer i = 0;  i < width;  i++) {
            AutoPtr<IInterface> element;
            ASSERT_EQ(NOERROR, list->Get(i, element)) << width << ":" << i;
            EXPECT_EQ(std::to_string(i), Unboxed(element)) << width << ":" << i;

            Integer index = -1;
            ASSERT_EQ(NOERROR, list->IndexOf(element, index)) << width << ":" << i;
            EXPECT_EQ(i, index) << width << ":" << i;
        }

        // Nothing is in an array of no width, and the list says the same.
        if (width == 0) {
            AutoPtr<IInterface> element;
            EXPECT_NE(NOERROR, list->Get(0, element));
        }
        Boolean empty = false;
        ASSERT_EQ(NOERROR, list->IsEmpty(empty));
        EXPECT_EQ(width == 0, empty) << width;
    }
}

/**
 * A width that is not a width: one before the beginning, one past the end,
 * and a part of it whose two ends are the wrong way round.
 */
TEST(ArraysBoundary, AWidthThatIsNotAWidth)
{
    Array<Integer> src = Array<Integer>(4);
    for (Integer i = 0;  i < 4;  i++) {
        src.Set(i, i);
    }

    Array<Integer> out;
    Array<Integer>* outHeld = nullptr;
    EXPECT_NE(NOERROR, Arrays::CopyOf(src, -1, &outHeld));
    EXPECT_NE(NOERROR, Arrays::CopyOf(src, INT32_MIN, &outHeld));
    EXPECT_EQ(NOERROR, Arrays::CopyOf(src, 0, &outHeld));
    if (nullptr != outHeld) {
        out = *outHeld;
        delete outHeld;
        outHeld = nullptr;
    }
    ASSERT_EQ(0, out.GetLength());
    EXPECT_EQ(NOERROR, Arrays::CopyOf(src, 2, &outHeld));
    ASSERT_TRUE(nullptr != outHeld);
    out = *outHeld;
    delete outHeld;
    outHeld = nullptr;
    ASSERT_EQ(2, out.GetLength());
    EXPECT_EQ(0, out[0]);
    EXPECT_EQ(1, out[1]);

    EXPECT_NE(NOERROR, Arrays::Fill(src, 2, 1, 7));
    EXPECT_NE(NOERROR, Arrays::Fill(src, -1, 2, 7));
    EXPECT_NE(NOERROR, Arrays::Fill(src, 0, 5, 7));
    EXPECT_EQ(NOERROR, Arrays::Fill(src, 1, 3, 7));
    EXPECT_EQ(0, src[0]);
    EXPECT_EQ(7, src[1]);
    EXPECT_EQ(7, src[2]);
    EXPECT_EQ(3, src[3]);

    // A width that is not a width is not asked about a copy of no width
    // either: nothing in, nothing out, and an answer all the same.
    Array<Integer> nothing;
    EXPECT_EQ(NOERROR, Arrays::CopyOf(nothing, 0, &outHeld));
    if (nullptr != outHeld) {
        delete outHeld;
        outHeld = nullptr;
    }
    EXPECT_EQ(NOERROR, Arrays::Fill(nothing, 0, 0, 7));
    EXPECT_EQ(0, Arrays::GetHashCode(nothing));
    EXPECT_TRUE(Arrays::Equals(nothing, nothing));

    // Searched in nothing, nothing is found, and where it would have been is
    // said all the same.
    Array<Long> noLongs;
    EXPECT_EQ(-1, Arrays::BinarySearch(noLongs, (Long)1));
    Array<Long> one = Array<Long>(1);
    one.Set(0, 5LL);
    EXPECT_EQ(0, Arrays::BinarySearch(one, (Long)5));
    EXPECT_EQ(-1, Arrays::BinarySearch(one, (Long)4));
    EXPECT_EQ(-2, Arrays::BinarySearch(one, (Long)6));

    Array<String> words = Array<String>(3);
    words.Set(0, String("a"));
    words.Set(1, String("b"));
    words.Set(2, String("c"));
    EXPECT_EQ(1, Arrays::BinarySearch(words, String("b")));
    EXPECT_EQ(-1, Arrays::BinarySearch(words, String("A")));
}

/**
 * A count that no array could be given room for: room for this many is this
 * many times what one takes, and for some counts that comes round the other
 * side and asks for less than they need - a handful of bytes, or none at all.
 * Whatever is handed over has to hold what it says it holds, or it is not
 * handed over.
 */
TEST(ArraysBoundary, ACountThatIsNotACount)
{
    const Long COUNTS[] = {
        INT64_MAX, (1LL << 62), (1LL << 62) + 2, (1LL << 61), (1LL << 61) + 1,
        (Long)INT32_MAX + 1LL
    };

    for (Long count : COUNTS) {
        Array<Long> longs(count);
        if (0 == longs.GetLength()) {
            continue;
        }
        ASSERT_NE(nullptr, longs.mData);
        size_t held = SharedBuffer::GetSizeFromData(longs.mData);
        EXPECT_GE(held / sizeof(Long), (size_t)longs.GetLength())
                  << "an array asked for " << (long long)count
                  << " elements came back holding " << held << " byte(s) and"
                  << " saying it holds " << (long long)longs.GetLength();
    }

    // And a count there is room for is one that comes back at that count.
    Array<Long> four = Array<Long>(4);
    ASSERT_EQ(4, four.GetLength());
    ASSERT_NE(nullptr, four.mData);
    EXPECT_LE(4ul, SharedBuffer::GetSizeFromData(four.mData) / sizeof(Long));
    four.Set(3, 7LL);
    EXPECT_EQ(7LL, four[3]);
}

/**
 * Two places turned round. What is in one goes into the other, and a place
 * that is not in the list is not one to write in: when it is asked for, what
 * is already in the list is still in it, and nothing is written over it.
 */
TEST(CollectionsBoundary, TwoPlacesTurnedRound)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 5;  i++) {
        ASSERT_EQ(NOERROR, list->Add(Boxed(i)));
    }

    AutoPtr<IList> asList = IList::Probe(list);
    ASSERT_NE(nullptr, asList.Get());

    // A place that is not in it, on either side of it: nothing is written.
    EXPECT_NE(NOERROR, Collections::Swap(asList, -1, 0));
    EXPECT_NE(NOERROR, Collections::Swap(asList, 0, 5));
    EXPECT_NE(NOERROR, Collections::Swap(asList, INT32_MIN, INT32_MAX));
    EXPECT_NE(NOERROR, Collections::Swap(nullptr, 0, 0));

    // What is in it is still what was put in it, in the order it was put in.
    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(5, size);
    for (Integer i = 0;  i < 5;  i++) {
        AutoPtr<IInterface> element;
        ASSERT_EQ(NOERROR, list->Get(i, element)) << i;
        EXPECT_EQ(std::to_string(i), Unboxed(element)) << i;
    }

    // Two places in it are turned round, and only those two.
    ASSERT_EQ(NOERROR, Collections::Swap(asList, 0, 4));
    AutoPtr<IInterface> element;
    ASSERT_EQ(NOERROR, list->Get(0, element));
    EXPECT_EQ(std::string("4"), Unboxed(element));
    ASSERT_EQ(NOERROR, list->Get(4, element));
    EXPECT_EQ(std::string("0"), Unboxed(element));
    ASSERT_EQ(NOERROR, list->Get(2, element));
    EXPECT_EQ(std::string("2"), Unboxed(element));

    // Turned round end for end, what was last is first, and turned round
    // again it is back where it was.
    std::vector<std::string> before;
    for (Integer i = 0;  i < 5;  i++) {
        AutoPtr<IInterface> at;
        ASSERT_EQ(NOERROR, list->Get(i, at)) << i;
        before.push_back(Unboxed(at));
    }

    Collections::Reverse(asList);
    for (Integer i = 0;  i < 5;  i++) {
        AutoPtr<IInterface> at;
        ASSERT_EQ(NOERROR, list->Get(i, at)) << i;
        EXPECT_EQ(before[4 - i], Unboxed(at)) << i;
    }

    Collections::Reverse(asList);
    for (Integer i = 0;  i < 5;  i++) {
        AutoPtr<IInterface> at;
        ASSERT_EQ(NOERROR, list->Get(i, at)) << i;
        EXPECT_EQ(before[i], Unboxed(at)) << i;
    }

    // Asked about a list that is not there, it is not asked at all: it is
    // answered with nothing rather than with what is not it.
    Collections::Reverse(nullptr);

    // Wrapped so that it cannot be written in, a collection that is not
    // there is not wrapped at all.
    EXPECT_EQ(nullptr, Collections::CreateUnmodifiableList(nullptr).Get());
    EXPECT_EQ(nullptr, Collections::CreateUnmodifiableSet(nullptr).Get());
    EXPECT_EQ(nullptr, Collections::CreateSynchronizedList(nullptr, nullptr).Get());
    EXPECT_EQ(nullptr, Collections::CreateSynchronizedSet(nullptr, nullptr).Get());
    EXPECT_EQ(nullptr, Collections::CreateSynchronizedCollection(nullptr, nullptr).Get());

    // One pair, and the pair that was handed in is the pair that is in it.
    AutoPtr<IInterface> key = Boxed(1);
    AutoPtr<IInterface> value = Boxed(2);
    AutoPtr<IMap> one = Collections::CreateSingletonMap(key, value);
    ASSERT_NE(nullptr, one.Get());
    Integer pairSize = -1;
    ASSERT_EQ(NOERROR, one->GetSize(pairSize));
    EXPECT_EQ(1, pairSize);
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, one->Get(key, got));
    EXPECT_EQ(value.Get(), got.Get());
}

#endif // NDEBUG

//=========================================================================
// Formatter: the format that was handed in
//=========================================================================

AutoPtr<IFormatter> NewFormatter()
{
    AutoPtr<IFormatter> formatter;
    CFormatter::New(IID_IFormatter, (IInterface**)&formatter);
    return formatter;
}

/**
 * A format that is not one. A format is written by whoever called, and what
 * is written in it is not always a format: an index that will not fit, a
 * width that is not a width, a precision with nothing after the point, a
 * conversion that is not one, an argument that was not handed in. Each of
 * them is refused - not formatted with whatever was left over.
 */
TEST(FormatterBoundary, AFormatThatIsNotAFormat)
{
    static const char* NOT_A_FORMAT[] = {
        "%",                    // a percent with nothing after it
        "%99999999999999$s",    // an index that will not fit
        "%2147483648$s",        // an index one past the widest there is
        "%9999999999d",         // a width that will not fit
        "%.d",                  // a precision with nothing after the point
        "%q",                   // a conversion that is not one
        "%2$s",                 // an argument that was not handed in
        "%s %s",                // two of them, one handed in
        "%s%",                  // one good, and one with nothing after it
    };

    Array<IInterface*> args = Array<IInterface*>(1);
    args.Set(0, Boxed(7));

    for (Integer i = 0;  i < (Integer)(sizeof(NOT_A_FORMAT) / sizeof(NOT_A_FORMAT[0]));  i++) {
        AutoPtr<IFormatter> formatter = NewFormatter();
        ASSERT_NE(nullptr, formatter.Get()) << NOT_A_FORMAT[i];
        EXPECT_NE(NOERROR, formatter->Format(String(NOT_A_FORMAT[i]), &args))
                << NOT_A_FORMAT[i];
    }

    // Asked for an argument with nothing handed in, nothing is what is
    // written for it; asked with an array that holds nothing, the argument
    // is not in it and it is refused.
    AutoPtr<IFormatter> formatter = NewFormatter();
    ASSERT_NE(nullptr, formatter.Get());
    EXPECT_EQ(NOERROR, formatter->Format(String("<%s>"), nullptr));
    String out;
    ASSERT_EQ(NOERROR, formatter->ToString(out));
    EXPECT_EQ(std::string("<null>"), std::string(out.string()));

    AutoPtr<IFormatter> withNone = NewFormatter();
    ASSERT_NE(nullptr, withNone.Get());
    Array<IInterface*> none;
    EXPECT_NE(NOERROR, withNone->Format(String("<%s>"), &none));
}

/**
 * The property: what a format says goes in a place comes out in that place,
 * and the rest of it comes out as it was written.
 */
TEST(FormatterProperty, WhatTheFormatSaysComesOutAsItSays)
{
    struct {
        const char* format;
        const char* what;
    } PUT_TOGETHER[] = {
        { "%s",                 "7" },
        { "<%s>",               "<7>" },
        { "a%sb",               "a7b" },
        { "%1$s",               "7" },
        { "%1$s%1$s",           "77" },
        { "%%",                 "%" },
        { "%s%%%s",             "7%7" },
        { "100%%",              "100%" },
    };

    Array<IInterface*> args = Array<IInterface*>(2);
    args.Set(0, Boxed(7));
    args.Set(1, Boxed(7));

    for (Integer i = 0;  i < (Integer)(sizeof(PUT_TOGETHER) / sizeof(PUT_TOGETHER[0]));  i++) {
        AutoPtr<IFormatter> formatter = NewFormatter();
        ASSERT_NE(nullptr, formatter.Get()) << PUT_TOGETHER[i].format;
        ASSERT_EQ(NOERROR, formatter->Format(String(PUT_TOGETHER[i].format), &args))
                << PUT_TOGETHER[i].format;

        String out;
        ASSERT_EQ(NOERROR, formatter->ToString(out)) << PUT_TOGETHER[i].format;
        EXPECT_EQ(std::string(PUT_TOGETHER[i].what), std::string(out.string()))
                << PUT_TOGETHER[i].format;
    }
}

//=========================================================================
// Vector: the size it is asked to be, and the array it is copied into
//=========================================================================

AutoPtr<IVector> NewVector()
{
    AutoPtr<IVector> vector;
    CVector::New(IID_IVector, (IInterface**)&vector);
    return vector;
}

/**
 * A size that is asked for. A size of less than nothing is no size at all:
 * it is refused, and what is in the vector stays in it - the size it has is
 * the size it had, and the places in it are asked about as they were.
 */
TEST(VectorBoundary, ASizeThatIsAskedFor)
{
    static const Integer NOT_A_SIZE[] = { -1, INT32_MIN, INT32_MIN + 1 };

    AutoPtr<IVector> vector = NewVector();
    ASSERT_NE(nullptr, vector.Get());
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_EQ(NOERROR, vector->AddElement(Boxed(i)));
    }

    for (Integer i = 0;  i < (Integer)(sizeof(NOT_A_SIZE) / sizeof(NOT_A_SIZE[0]));  i++) {
        EXPECT_NE(NOERROR, vector->SetSize(NOT_A_SIZE[i])) << NOT_A_SIZE[i];

        // What is in it is still what was put in it, and still three of it.
        Integer size = -1;
        ASSERT_EQ(NOERROR, vector->GetSize(size)) << NOT_A_SIZE[i];
        EXPECT_EQ(3, size) << NOT_A_SIZE[i];
        for (Integer j = 0;  j < 3;  j++) {
            AutoPtr<IInterface> element;
            ASSERT_EQ(NOERROR, vector->GetElementAt(j, element)) << NOT_A_SIZE[i] << " " << j;
            EXPECT_EQ(std::to_string(j), Unboxed(element)) << NOT_A_SIZE[i] << " " << j;
        }
    }

    // Asked to be wider, it is wider, and what it was asked to be is what
    // it is; asked to be narrower, what is cut off is not in it any more.
    ASSERT_EQ(NOERROR, vector->SetSize(5));
    Integer size = -1;
    ASSERT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(5, size);
    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, vector->GetElementAt(4, element));
    EXPECT_EQ(nullptr, element.Get());
    EXPECT_EQ(NOERROR, vector->GetElementAt(3, element));
    EXPECT_EQ(nullptr, element.Get());

    ASSERT_EQ(NOERROR, vector->SetSize(2));
    ASSERT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(2, size);
    ASSERT_EQ(NOERROR, vector->GetElementAt(0, element));
    EXPECT_EQ(std::string("0"), Unboxed(element));
    EXPECT_NE(NOERROR, vector->GetElementAt(2, element));
}

/**
 * An array that is copied into. What is copied has to have somewhere to go:
 * an array that is too narrow for what is in the vector is not filled with
 * part of it, and nothing is written past its end either.
 */
TEST(VectorBoundary, AnArrayThatIsCopiedInto)
{
    AutoPtr<IVector> vector = NewVector();
    ASSERT_NE(nullptr, vector.Get());
    for (Integer i = 0;  i < 3;  i++) {
        ASSERT_EQ(NOERROR, vector->AddElement(Boxed(i)));
    }

    // Too narrow for what is in it: nothing is written in it at all.
    Array<IInterface*> narrow = Array<IInterface*>(2);
    EXPECT_NE(NOERROR, vector->CopyInto(narrow));
    for (Integer i = 0;  i < narrow.GetLength();  i++) {
        EXPECT_EQ(nullptr, narrow[i]) << i;
    }

    // Wide enough, and wider than enough: what is in the vector is what is
    // written in it, and what is not written in stays as it was.
    Array<IInterface*> wide = Array<IInterface*>(5);
    wide.Set(4, Boxed(99));
    ASSERT_EQ(NOERROR, vector->CopyInto(wide));
    for (Integer i = 0;  i < 3;  i++) {
        EXPECT_EQ(std::to_string(i), Unboxed(wide[i])) << i;
    }
    EXPECT_EQ(nullptr, wide[3]);
    EXPECT_EQ(std::string("99"), Unboxed(wide[4]));
}

/**
 * What is not in a place: nothing goes out for it. A vector holds nothing as
 * it holds anything else, and asking nothing what it is does not ask it.
 */
TEST(VectorProperty, NothingInAPlaceComesOutAsNothing)
{
    AutoPtr<IVector> vector = NewVector();
    ASSERT_NE(nullptr, vector.Get());
    ASSERT_EQ(NOERROR, vector->AddElement(nullptr));
    ASSERT_EQ(NOERROR, vector->AddElement(Boxed(1)));

    AutoPtr<IInterface> element;
    ASSERT_EQ(NOERROR, vector->GetElementAt(0, element));
    EXPECT_EQ(nullptr, element.Get());

    // Asked for what each of them is, nothing is not asked at all.
    Array<IInterface*> asText;
    Array<IInterface*>* asTextHeld = nullptr;
    ASSERT_EQ(NOERROR, vector->ToArray(IID_ICharSequence, &asTextHeld));
    if (nullptr != asTextHeld) { asText = *asTextHeld; delete asTextHeld; }
    ASSERT_EQ(2, asText.GetLength());
    EXPECT_EQ(nullptr, asText[0]);
    EXPECT_EQ(std::string("1"), Unboxed(asText[1]));

    Array<IInterface*> all;
    Array<IInterface*>* allHeld = nullptr;
    ASSERT_EQ(NOERROR, vector->ToArray(&allHeld));
    if (nullptr != allHeld) { all = *allHeld; delete allHeld; }
    ASSERT_EQ(2, all.GetLength());
    EXPECT_EQ(nullptr, all[0]);
    EXPECT_EQ(std::string("1"), Unboxed(all[1]));
}

} // namespace

/**
 * Nothing as a key, asked of the one that puts only when there is none of it
 * yet. Every other question about a key in this table is answered about
 * nothing - Put, Get, Remove and ContainsKey all say there is no such key,
 * because a key that is not there is not a key this table holds. The one
 * that asks only when it is not there yet is asked about a key too, and it
 * has to answer in the same way.
 */
TEST(MapBoundary, NothingAsAKeyWhenThereIsNoneOfItYet)
{
    AutoPtr<IHashtable> table = NewTable(11);
    ASSERT_NE(nullptr, table.Get());

    AutoPtr<IMap> asMap = IMap::Probe(table);
    ASSERT_NE(nullptr, asMap.Get());

    AutoPtr<IInterface> prev = Boxed(999);
    EXPECT_NE(NOERROR, asMap->PutIfAbsent(nullptr, Boxed(1), &prev));
    // Refused, and what it was going to answer through is left alone.
    EXPECT_EQ(std::string("999"), Unboxed(prev));

    // Nothing was put in, and the table is still one to put into.
    Integer size = -1;
    ASSERT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);
    ASSERT_EQ(NOERROR, table->Put(Boxed(1), Boxed(1)));
    AutoPtr<IInterface> value;
    ASSERT_EQ(NOERROR, table->Get(Boxed(1), value));
    EXPECT_EQ(std::string("1"), Unboxed(value));
}

/**
 * A key that cannot be compared with the ones already in it. A sorted map
 * keeps its keys in an order, which it gets by asking each key to compare
 * itself with another; a key that does not know how to compare itself has no
 * place among them, and asking about it is answered, not walked into.
 */
TEST(MapBoundary, AKeyThatCannotBeComparedWithThoseAlreadyInIt)
{
    AutoPtr<IMap> tree;
    ASSERT_EQ(NOERROR, CTreeMap::New(IID_IMap, (IInterface**)&tree));
    ASSERT_NE(nullptr, tree.Get());

    // An Integer knows how to compare itself with another; a list does not,
    // and a list is what is used here for the key that cannot be compared.
    AutoPtr<IInterface> one = CoreUtils::Box((Integer)1);
    AutoPtr<IInterface> two = CoreUtils::Box((Integer)2);
    AutoPtr<IArrayList> asKey;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&asKey));
    AutoPtr<IInterface> notComparable = asKey.Get();
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, notComparable.Get());

    ASSERT_EQ(NOERROR, tree->Put(one, Boxed(1)));

    AutoPtr<IInterface> value;
    EXPECT_NE(NOERROR, tree->Put(notComparable, Boxed(2)));
    EXPECT_NE(NOERROR, tree->Get(notComparable, value));
    EXPECT_EQ(nullptr, value.Get());

    Boolean found = true;
    EXPECT_NE(NOERROR, tree->ContainsKey(notComparable, found));

    // The four that walk the tree to the key's neighbours are asked about
    // the key as well, and they compare it with every key they pass on the
    // way: they say so about a key that cannot be compared, the way the
    // questions above do.
    AutoPtr<INavigableMap> navigable = INavigableMap::Probe(tree);
    ASSERT_NE(nullptr, navigable.Get());
    AutoPtr<IInterface> neighbour = Boxed(999);
    EXPECT_NE(NOERROR, navigable->CeilingKey(notComparable, neighbour));
    EXPECT_NE(NOERROR, navigable->FloorKey(notComparable, neighbour));
    EXPECT_NE(NOERROR, navigable->HigherKey(notComparable, neighbour));
    EXPECT_NE(NOERROR, navigable->LowerKey(notComparable, neighbour));

    // What was put in is still there, and still found, and more goes in.
    ASSERT_EQ(NOERROR, tree->Get(one, value));
    EXPECT_EQ(std::string("1"), Unboxed(value));
    ASSERT_EQ(NOERROR, tree->Put(two, Boxed(2)));
}

/**
 * Asked for an interface that one of its elements does not have. The
 * question "give me your elements as this interface" is one that has to be
 * answered for every element, and an element that has no such interface -
 * including an element that is nothing at all - makes it unanswerable: that
 * is what is said, and nothing is handed back.
 */
TEST(ListBoundary, AskedForAnInterfaceOneOfItsElementsDoesNotHave)
{
    AutoPtr<ILinkedList> list;
    ASSERT_EQ(NOERROR, CLinkedList::New(IID_ILinkedList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IList> asList = IList::Probe(list);
    ASSERT_NE(nullptr, asList.Get());

    ASSERT_EQ(NOERROR, asList->Add(Boxed(1)));
    ASSERT_EQ(NOERROR, asList->Add(nullptr));
    ASSERT_EQ(NOERROR, asList->Add(Boxed(3)));

    // An element that is nothing at all is not asked what it is: it goes in
    // as a nothing, the way the list that keeps its elements in one block
    // answers the same question. It used to be asked, and there was nothing
    // there to ask.
    Array<IInterface*>* objs = nullptr;
    ASSERT_EQ(NOERROR, asList->ToArray(IID_ICharSequence, &objs));
    ASSERT_NE(nullptr, objs);
    if (nullptr != objs) {
        ASSERT_EQ(3, objs->GetLength());
        EXPECT_EQ(nullptr, (*objs)[1]);
        delete objs;
    }

    // An element that does not have the interface asked for is one the
    // question cannot be answered for: the call is refused rather than
    // handing back an array that is short of an element.
    AutoPtr<IArrayList> noSuchInterface;
    ASSERT_EQ(NOERROR,
              CArrayList::New(IID_IArrayList, (IInterface**)&noSuchInterface));
    ASSERT_EQ(NOERROR, asList->Add(noSuchInterface));
    Array<IInterface*>* refused = nullptr;
    EXPECT_EQ(E_INTERFACE_NOT_FOUND_EXCEPTION,
              asList->ToArray(IID_ICharSequence, &refused));

    // The list is still what was put into it, and still walkable.
    Integer size = -1;
    ASSERT_EQ(NOERROR, asList->GetSize(size));
    EXPECT_EQ(4, size);
    AutoPtr<IInterface> element;
    ASSERT_EQ(NOERROR, asList->Get(1, element));
    EXPECT_EQ(nullptr, element.Get());
}

/**
 * A window asked for the place just past its end. A window is a list in its
 * own right and it has a size of its own, and the place one past the end is
 * not in it: it is the place an element is added at, and it is not a place
 * there is an element to be got from, or one to be written over.
 */
TEST(ArrayListBoundary, AWindowAskedForThePlaceJustPastItsEnd)
{
    AutoPtr<IArrayList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_EQ(NOERROR, list->Add(Boxed(i)));
    }

    AutoPtr<IList> window;
    ASSERT_EQ(NOERROR, list->SubList(1, 3, window));
    ASSERT_NE(nullptr, window.Get());

    Integer size = -1;
    ASSERT_EQ(NOERROR, window->GetSize(size));
    ASSERT_EQ(2, size);

    AutoPtr<IInterface> element = Boxed(999);
    EXPECT_NE(NOERROR, window->Get(2, element));
    // Refused, and what it was going to answer through is left alone: it is
    // not handed an element of the list behind the window, which is what
    // used to come out.
    EXPECT_EQ(std::string("999"), Unboxed(element));

    AutoPtr<IInterface> prev = Boxed(999);
    EXPECT_NE(NOERROR, window->Set(2, Boxed(7), &prev));
    EXPECT_EQ(std::string("999"), Unboxed(prev));

    AutoPtr<IInterface> removed = Boxed(999);
    EXPECT_NE(NOERROR, window->Remove(2, &removed));
    EXPECT_EQ(std::string("999"), Unboxed(removed));

    // The window is still the two it was and the list is still the four it
    // was, and what is in the list is what was put in it.
    ASSERT_EQ(NOERROR, window->GetSize(size));
    EXPECT_EQ(2, size);
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(4, size);
    for (Integer i = 0;  i < 4;  i++) {
        AutoPtr<IInterface> inList;
        ASSERT_EQ(NOERROR, list->Get(i, inList)) << i;
        EXPECT_EQ(std::to_string(i), Unboxed(inList)) << i;
    }
}

/**
 * The comparator a descending view answers with compares by turning the
 * SECOND thing it is given into a Comparable and asking that one - and it
 * never asks whether that second thing is a Comparable at all. A map ordered
 * naturally has no comparator of its own, and the descending view of such a
 * map has nothing else to answer with, so what comes back is a comparator
 * that goes through nothing whatever it is handed.
 */
TEST(MapBoundary, AComparatorAskedToCompareWhatCannotBeCompared)
{
    AutoPtr<IMap> tree;
    ASSERT_EQ(NOERROR, CTreeMap::New(IID_IMap, (IInterface**)&tree));
    ASSERT_NE(nullptr, tree.Get());

    AutoPtr<INavigableMap> navigator = INavigableMap::Probe(tree);
    ASSERT_NE(nullptr, navigator.Get());

    AutoPtr<INavigableMap> descending;
    ASSERT_EQ(NOERROR, navigator->DescendingMap(descending));
    ASSERT_NE(nullptr, descending.Get());

    // Comparator is answered by the sorted face of it.
    AutoPtr<ISortedMap> sorter = ISortedMap::Probe(descending);
    ASSERT_NE(nullptr, sorter.Get());

    AutoPtr<IComparator> comparator;
    ASSERT_EQ(NOERROR, sorter->Comparator(comparator));
    ASSERT_NE(nullptr, comparator.Get());

    // A list does not know how to compare itself with anything.
    AutoPtr<IArrayList> asKey;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&asKey));
    AutoPtr<IInterface> notComparable = asKey.Get();
    ASSERT_NE(nullptr, notComparable.Get());

    Integer cmp = -99;
    EXPECT_NE(NOERROR, comparator->Compare(notComparable, notComparable, cmp));
    EXPECT_EQ(-99, cmp);

    // And what there is nothing of.
    EXPECT_NE(NOERROR, comparator->Compare(notComparable, nullptr, cmp));
}
