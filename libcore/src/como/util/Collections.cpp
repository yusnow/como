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

#include "como/core/AutoLock.h"
#include <como/util/ElementEquals.h>
#include "como/core/CoreUtils.h"
#include "como.core.IBoolean.h"
#include "como.core.IComparable.h"
#include "como/util/CArrayList.h"
#include "como/util/CHashSet.h"
#include "como/util/CHashMap.h"
#include "como/util/Collections.h"
#include "como.util.IListIterator.h"
#include "como.util.IMapEntry.h"
#include "como.util.IRandomAccess.h"
#include <comolog.h>

using como::core::CoreUtils;
using como::core::IBoolean;
using como::core::AutoLock;
using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IComparable;
using como::io::IID_ISerializable;

namespace como {
namespace util {

static const InterfaceID IID_ReverseComparator2 = {
    {0xe78c4caa, 0x878f, 0x42e1, 0x8394, {0x2a, 0x91, 0x4d, 0x6d, 0x53, 0xb5}}, &CID_libcore};

void Collections::Reverse(
    /* [in] */ IList* list)
{
    // A list that is not there is nothing to turn round.
    if (nullptr == list) {
        return;
    }

    Integer size = 0;
    if (FAILED(list->GetSize(size))) {
        // A size nobody answered is no size to walk by (B253).
        return;
    }
    if (size < REVERSE_THRESHOLD || nullptr != IRandomAccess::Probe(list)) {
        for (Integer i = 0, mid = size >> 1, j = size - 1;  i < mid;  i++, j--) {
            /**
             * Two places are turned round, and a place that is not in the
             * list is not one to write in: when one of the two is refused,
             * the rest is left as it is rather than written over.
             */
            if (FAILED(Swap(list, i, j))) {
                return;
            }
        }
    } else {
        AutoPtr<IListIterator> fwd, rev;
        // The two walks are the caller's: a list that hands over none of them is
        // left as it is rather than followed into nothing (java answers a
        // NullPointerException there; this one is void, so it can only stop).
        if (FAILED(list->GetListIterator(fwd)) || (nullptr == fwd.Get())) {
            return;
        }
        if (FAILED(list->GetListIterator(size, rev)) || (nullptr == rev.Get())) {
            return;
        }
        for (Integer i = 0, mid = size >> 1;  i < mid;  i++) {
            AutoPtr<IInterface> e1, e2;
            // What a walk refuses comes before anything is written: java
            // walks the two iterators and what one of them refuses comes
            // out of the reverse, so no place is set from a value nobody
            // answered for (B253).
            if (FAILED(rev->Previous(e1)) || FAILED(fwd->Next(e2))) {
                return;
            }
            if (FAILED(fwd->Set(e1)) || FAILED(rev->Set(e2))) {
                return;
            }
        }
    }
}

ECode Collections::Swap(
    /* [in] */ IList* list,
    /* [in] */ Integer i,
    /* [in] */ Integer j)
{
    if (nullptr == list) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IInterface> e1, e2;
    /**
     * What is in one place is asked for before it is written in the other:
     * an index that is not in the list reads nothing, and writing nothing
     * where something was would have taken that something away.
     */
    FAIL_RETURN(list->Get(i, e1));
    FAIL_RETURN(list->Set(j, e1, &e2));
    return list->Set(i, e2);
}

namespace {

/** Which of two elements comes first, the way the caller asked for. */
ECode OrderOfTwo(
    /* [in] */ IComparator* comparator,
    /* [in] */ IInterface* one,
    /* [in] */ IInterface* other,
    /* [out] */ Integer& order)
{
    if (nullptr != comparator) {
        return comparator->Compare(one, other, order);
    }

    IComparable* asComparable = IComparable::Probe(one);
    if (nullptr == asComparable) {
        return como::core::E_CLASS_CAST_EXCEPTION;
    }

    return asComparable->CompareTo(other, order);
}

/**
 * The two runs that stand sorted in the scratch array, put back into the one
 * being sorted, the left run first where the two are the same: that is what
 * keeps the order of elements the comparator cannot tell apart.
 */
ECode MergeTwoRuns(
    /* [in] */ Array<IInterface*>& all,
    /* [in] */ Array<IInterface*>& scratch,
    /* [in] */ Integer from,
    /* [in] */ Integer mid,
    /* [in] */ Integer to,
    /* [in] */ IComparator* comparator)
{
    Integer left = from;
    Integer right = mid;
    Integer at = from;
    while ((left < mid) && (right < to)) {
        Integer order = 0;
        FAIL_RETURN(OrderOfTwo(comparator, scratch[left], scratch[right], order));
        if (order <= 0) {
            all.Set(at++, scratch[left++]);
        }
        else {
            all.Set(at++, scratch[right++]);
        }
    }
    while (left < mid) {
        all.Set(at++, scratch[left++]);
    }
    while (right < to) {
        all.Set(at++, scratch[right++]);
    }

    return NOERROR;
}

/** Every place of the array in its order, by cutting it in two until one is left. */
ECode SortByMerging(
    /* [in] */ Array<IInterface*>& all,
    /* [in] */ Array<IInterface*>& scratch,
    /* [in] */ Integer from,
    /* [in] */ Integer to,
    /* [in] */ IComparator* comparator)
{
    if (to - from < 2) {
        return NOERROR;
    }

    Integer mid = from + ((to - from) / 2);
    FAIL_RETURN(SortByMerging(all, scratch, from, mid, comparator));
    FAIL_RETURN(SortByMerging(all, scratch, mid, to, comparator));

    for (Integer i = from;  i < to;  i++) {
        scratch.Set(i, all[i]);
    }

    return MergeTwoRuns(all, scratch, from, mid, to, comparator);
}

} // anonymous namespace

ECode Collections::Sort(
    /* [in] */ IList* list,
    /* [in] */ IComparator* comparator)
{
    if (nullptr == list) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    if (size < 2) {
        return NOERROR;
    }

    /**
     * What the list holds is taken out first and put back afterwards, the way
     * java does it: a list that will not have its places written in is refused
     * by the first write and keeps everything it held.
     */
    Array<IInterface*> all(size);
    if (all.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0;  i < size;  i++) {
        AutoPtr<IInterface> one;
        FAIL_RETURN(list->Get(i, one));
        all.Set(i, one.Get());
    }

    Array<IInterface*> scratch(size);
    FAIL_RETURN(SortByMerging(all, scratch, 0, size, comparator));

    for (Integer i = 0;  i < size;  i++) {
        FAIL_RETURN(list->Set(i, all[i], nullptr));
    }

    return NOERROR;
}

ECode Collections::BinarySearch(
    /* [in] */ IList* list,
    /* [in] */ IInterface* key,
    /* [in] */ IComparator* comparator,
    /* [out] */ Integer& index)
{
    if (nullptr == list) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));

    Integer low = 0;
    Integer high = size - 1;
    while (low <= high) {
        Integer mid = low + ((high - low) / 2);
        AutoPtr<IInterface> one;
        FAIL_RETURN(list->Get(mid, one));

        Integer order = 0;
        FAIL_RETURN(OrderOfTwo(comparator, key, one, order));
        if (order > 0) {
            low = mid + 1;
        }
        else if (order < 0) {
            high = mid - 1;
        }
        else {
            index = mid;
            return NOERROR;
        }
    }

    /**
     * A key that is not there is answered the way java answers it: the place
     * it would have to be put in, negated and one taken off, so that the
     * answer is never a place that is in the list.
     */
    index = -low - 1;
    return NOERROR;
}

ECode Collections::Fill(
    /* [in] */ IList* list,
    /* [in] */ IInterface* obj)
{
    if (nullptr == list) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size;  i++) {
        FAIL_RETURN(list->Set(i, obj, nullptr));
    }

    return NOERROR;
}

ECode Collections::Copy(
    /* [in] */ IList* destination,
    /* [in] */ IList* source)
{
    if ((nullptr == destination) || (nullptr == source)) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer places = 0;
    Integer things = 0;
    FAIL_RETURN(destination->GetSize(places));
    FAIL_RETURN(source->GetSize(things));
    if (places < things) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    for (Integer i = 0;  i < things;  i++) {
        AutoPtr<IInterface> one;
        FAIL_RETURN(source->Get(i, one));
        FAIL_RETURN(destination->Set(i, one, nullptr));
    }

    return NOERROR;
}

namespace {

/** The one of the two that comes first, or second, the way asked for. */
ECode ExtremeOf(
    /* [in] */ ICollection* c,
    /* [in] */ IComparator* comparator,
    /* [in] */ Boolean wantLargest,
    /* [out] */ AutoPtr<IInterface>& result)
{
    AutoPtr<IIterator> it;
    FAIL_RETURN(c->GetIterator(it));
    if (nullptr == it.Get()) {
        return como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    Boolean hasNext = false;
    FAIL_RETURN(it->HasNext(hasNext));
    if (!hasNext) {
        return como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    AutoPtr<IInterface> candidate;
    FAIL_RETURN(it->Next(candidate));
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> one;
        FAIL_RETURN(it->Next(one));

        Integer order = 0;
        FAIL_RETURN(OrderOfTwo(comparator, candidate, one, order));
        if (wantLargest ? (order < 0) : (order > 0)) {
            candidate = one;
        }
    }

    result = candidate;
    return NOERROR;
}

} // anonymous namespace

ECode Collections::Min(
    /* [in] */ ICollection* c,
    /* [in] */ IComparator* comparator,
    /* [out] */ AutoPtr<IInterface>& result)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    return ExtremeOf(c, comparator, false, result);
}

ECode Collections::Max(
    /* [in] */ ICollection* c,
    /* [in] */ IComparator* comparator,
    /* [out] */ AutoPtr<IInterface>& result)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    return ExtremeOf(c, comparator, true, result);
}

ECode Collections::Rotate(
    /* [in] */ IList* list,
    /* [in] */ Integer distance)
{
    if (nullptr == list) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    if (0 == size) {
        return NOERROR;
    }

    /**
     * A distance wider than the list goes round it, and a negative one is
     * going the other way: both are folded into one step forward.
     */
    Integer steps = distance % size;
    if (steps < 0) {
        steps += size;
    }
    if (0 == steps) {
        return NOERROR;
    }

    /**
     * Every place is taken once and what stood there is carried to the place
     * that many on, the way java turns a list round: the places fall into
     * rings, and a ring is walked until it comes back to where it started.
     */
    for (Integer start = 0, moved = 0;  moved != size;  start++) {
        AutoPtr<IInterface> carried;
        FAIL_RETURN(list->Get(start, carried));

        Integer at = start;
        do {
            at += steps;
            if (at >= size) {
                at -= size;
            }
            AutoPtr<IInterface> displaced;
            FAIL_RETURN(list->Set(at, carried, &displaced));
            carried = displaced;
            moved++;
        } while (at != start);
    }

    return NOERROR;
}

ECode Collections::Frequency(
    /* [in] */ ICollection* c,
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& count)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    count = 0;
    AutoPtr<IIterator> it;
    FAIL_RETURN(c->GetIterator(it));
    Boolean hasNext = false;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> one;
        FAIL_RETURN(it->Next(one));
        if (Object::Equals(obj, one.Get())) {
            count++;
        }
    }

    return NOERROR;
}

ECode Collections::Disjoint(
    /* [in] */ ICollection* c1,
    /* [in] */ ICollection* c2,
    /* [out] */ Boolean& result)
{
    if ((nullptr == c1) || (nullptr == c2)) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    result = true;

    Integer first = 0;
    Integer second = 0;
    FAIL_RETURN(c1->GetSize(first));
    FAIL_RETURN(c2->GetSize(second));
    if ((0 == first) || (0 == second)) {
        return NOERROR;
    }

    /** The smaller of the two is walked and the larger asked about, as in java. */
    ICollection* walked = c1;
    ICollection* asked = c2;
    if (first > second) {
        walked = c2;
        asked = c1;
    }

    AutoPtr<IIterator> it;
    FAIL_RETURN(walked->GetIterator(it));
    Boolean hasNext = false;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> one;
        FAIL_RETURN(it->Next(one));

        Boolean held = false;
        FAIL_RETURN(asked->Contains(one, held));
        if (held) {
            result = false;
            return NOERROR;
        }
    }

    return NOERROR;
}

ECode Collections::AddAll(
    /* [in] */ ICollection* c,
    /* [in] */ Array<IInterface*>& values,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Boolean any = false;
    for (Long i = 0;  i < values.GetLength();  i++) {
        Boolean went = false;
        FAIL_RETURN(c->Add(values[i], &went));
        if (went) {
            any = true;
        }
    }

    if (nullptr != changed) {
        *changed = any;
    }

    return NOERROR;
}

ECode Collections::Shuffle(
    /* [in] */ IList* list,
    /* [in] */ IRandom* rnd)
{
    if ((nullptr == list) || (nullptr == rnd)) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));

    /**
     * The last place is swapped with one of the places up to it, then the one
     * before it, and so on - java's own walk for a list that can be reached by
     * place, which is how a list made of an array is reached.
     */
    for (Integer i = size;  i > 1;  i--) {
        Integer at = 0;
        FAIL_RETURN(rnd->NextInteger(i, at));
        FAIL_RETURN(Swap(list, i - 1, at));
    }

    return NOERROR;
}

ECode Collections::ReplaceAll(
    /* [in] */ IList* list,
    /* [in] */ IInterface* oldValue,
    /* [in] */ IInterface* newValue,
    /* [out] */ Boolean& result)
{
    if (nullptr == list) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    result = false;

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size;  i++) {
        AutoPtr<IInterface> one;
        FAIL_RETURN(list->Get(i, one));

        Boolean same = false;
        // What the old value says of the element is what is asked here,
        // and what it refuses comes out of the replaceAll (B254), the
        // way java asks oldVal.equals(element) with nothing catching it.
        FAIL_RETURN(ElementEquals(oldValue, one.Get(), same));
        if (!same) {
            continue;
        }

        FAIL_RETURN(list->Set(i, newValue, nullptr));
        result = true;
    }

    return NOERROR;
}

namespace {

/** Whether the target stands in the source with its first place at the given one. */
ECode StandsAt(
    /* [in] */ IList* source,
    /* [in] */ IList* target,
    /* [in] */ Integer at,
    /* [in] */ Integer length,
    /* [out] */ Boolean& stands)
{
    stands = true;
    for (Integer i = 0;  i < length;  i++) {
        AutoPtr<IInterface> fromSource;
        AutoPtr<IInterface> fromTarget;
        FAIL_RETURN(source->Get(at + i, fromSource));
        FAIL_RETURN(target->Get(i, fromTarget));
        // What an element says of the one across is what is asked, and
        // what it refuses comes out of the lookup (B254): java walks
        // the sub lists of the two and asks element.equals(element).
        Boolean same = false;
        FAIL_RETURN(ElementEquals(fromSource.Get(), fromTarget.Get(), same));
        if (!same) {
            stands = false;
            return NOERROR;
        }
    }

    return NOERROR;
}

} // anonymous namespace

ECode Collections::IndexOfSubList(
    /* [in] */ IList* source,
    /* [in] */ IList* target,
    /* [out] */ Integer& index)
{
    if ((nullptr == source) || (nullptr == target)) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer sourceSize = 0;
    Integer targetSize = 0;
    FAIL_RETURN(source->GetSize(sourceSize));
    FAIL_RETURN(target->GetSize(targetSize));

    /** What is not there at all stands at the beginning, as in java. */
    if (0 == targetSize) {
        index = 0;
        return NOERROR;
    }

    for (Integer i = 0;  i + targetSize <= sourceSize;  i++) {
        Boolean stands = false;
        FAIL_RETURN(StandsAt(source, target, i, targetSize, stands));
        if (stands) {
            index = i;
            return NOERROR;
        }
    }

    index = -1;
    return NOERROR;
}

ECode Collections::LastIndexOfSubList(
    /* [in] */ IList* source,
    /* [in] */ IList* target,
    /* [out] */ Integer& index)
{
    if ((nullptr == source) || (nullptr == target)) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer sourceSize = 0;
    Integer targetSize = 0;
    FAIL_RETURN(source->GetSize(sourceSize));
    FAIL_RETURN(target->GetSize(targetSize));

    /** What is not there at all stands at the end. */
    if (0 == targetSize) {
        index = sourceSize;
        return NOERROR;
    }

    for (Integer i = sourceSize - targetSize;  i >= 0;  i--) {
        Boolean stands = false;
        FAIL_RETURN(StandsAt(source, target, i, targetSize, stands));
        if (stands) {
            index = i;
            return NOERROR;
        }
    }

    index = -1;
    return NOERROR;
}

ECode Collections::CreateSingletonList(
    /* [in] */ IInterface* obj,
    /* [out] */ AutoPtr<IList>& list)
{
    AutoPtr<IList> behind;
    CArrayList::New(1, IID_IList, (IInterface**)&behind);
    if (nullptr == behind) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    Boolean changed = false;
    FAIL_RETURN(behind->Add(obj, &changed));

    list = CreateUnmodifiableList(behind);
    if (nullptr == list.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode Collections::CreateSingletonSet(
    /* [in] */ IInterface* obj,
    /* [out] */ AutoPtr<ISet>& set)
{
    AutoPtr<ISet> behind;
    CHashSet::New(1, IID_ISet, (IInterface**)&behind);
    if (nullptr == behind) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    Boolean changed = false;
    FAIL_RETURN(behind->Add(obj, &changed));

    set = CreateUnmodifiableSet(behind);
    if (nullptr == set.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode Collections::CreateNCopies(
    /* [in] */ Integer number,
    /* [in] */ IInterface* obj,
    /* [out] */ AutoPtr<IList>& list)
{
    if (number < 0) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<IList> behind;
    CArrayList::New(number, IID_IList, (IInterface**)&behind);
    if (nullptr == behind) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    Boolean changed = false;
    for (Integer i = 0;  i < number;  i++) {
        FAIL_RETURN(behind->Add(obj, &changed));
    }

    list = CreateUnmodifiableList(behind);
    if (nullptr == list.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

AutoPtr<ISet> Collections::CreateUnmodifiableSet(
    /* [in] */ ISet* set)
{
    // A set that is not there is not one to wrap: what is wrapped is asked
    // about, and asking nothing is not answered.
    if (nullptr == set) {
        return nullptr;
    }

    return new UnmodifiableSet(set);
}

AutoPtr<ICollection> Collections::CreateUnmodifiableCollection(
    /* [in] */ ICollection* c)
{
    // A collection that is not there is not one to wrap.
    if (nullptr == c) {
        return nullptr;
    }

    return new UnmodifiableCollection(c);
}

AutoPtr<IList> Collections::CreateUnmodifiableList(
    /* [in] */ IList* list)
{
    if (nullptr == list) {
        return nullptr;
    }

    return (nullptr != IRandomAccess::Probe(list)) ? new UnmodifiableRandomAccessList(list)
                                                   : new UnmodifiableList(list);
}

AutoPtr<ISortedMap> Collections::CreateUnmodifiableSortedMap(
    /* [in] */ ISortedMap* m)
{
    // A map that is not there is not one to wrap: what is wrapped is asked
    // about, and asking nothing is not answered.
    if (nullptr == m) {
        return nullptr;
    }

    return new UnmodifiableSortedMap(m);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::UnmodifiableEntry, SyncObject, IMapEntry);

ECode Collections::UnmodifiableEntry::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    return mEntry->GetKey(key);
}

ECode Collections::UnmodifiableEntry::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    return mEntry->GetValue(value);
}

ECode Collections::UnmodifiableEntry::SetValue(
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr != prevValue) {
        *prevValue = nullptr;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableEntry::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = (IObject::Probe(obj) == (IObject*)this);
    if (result) {
        return NOERROR;
    }
    return mEntry->Equals(obj, result);
}

ECode Collections::UnmodifiableEntry::GetHashCode(
    /* [out] */ Long& hash)
{
    return mEntry->GetHashCode(hash);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::UnmodifiableEntryIterator, SyncObject, IIterator);

ECode Collections::UnmodifiableEntryIterator::HasNext(
    /* [out] */ Boolean& result)
{
    return mIt->HasNext(result);
}

ECode Collections::UnmodifiableEntryIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    FAIL_RETURN(mIt->Next(object));
    AutoPtr<IMapEntry> entry = IMapEntry::Probe(object.Get());
    if (nullptr == entry.Get()) {
        return como::core::E_CLASS_CAST_EXCEPTION;
    }
    object = static_cast<IMapEntry*>(new UnmodifiableEntry(entry));
    return NOERROR;
}

ECode Collections::UnmodifiableEntryIterator::Remove()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::UnmodifiableEntrySet, SyncObject, ISet);

ECode Collections::UnmodifiableEntrySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    AutoPtr<IIterator> inner;
    FAIL_RETURN(mSet->GetIterator(inner));
    it = static_cast<IIterator*>(new UnmodifiableEntryIterator(inner));
    return NOERROR;
}

ECode Collections::UnmodifiableEntrySet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    if (nullptr != modified) {
        *modified = false;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableEntrySet::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableEntrySet::Clear()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableEntrySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mSet->Contains(obj, result);
}

ECode Collections::UnmodifiableEntrySet::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return mSet->ContainsAll(c, result);
}

ECode Collections::UnmodifiableEntrySet::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = (IObject::Probe(obj) == (IObject*)this);
    if (result) {
        return NOERROR;
    }
    return mSet->Equals(obj, result);
}

ECode Collections::UnmodifiableEntrySet::GetHashCode(
    /* [out] */ Long& hash)
{
    return mSet->GetHashCode(hash);
}

ECode Collections::UnmodifiableEntrySet::IsEmpty(
    /* [out] */ Boolean& result)
{
    return mSet->IsEmpty(result);
}

ECode Collections::UnmodifiableEntrySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    if (nullptr != contained) {
        *contained = false;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableEntrySet::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableEntrySet::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableEntrySet::GetSize(
    /* [out] */ Integer& size)
{
    return mSet->GetSize(size);
}

ECode Collections::UnmodifiableEntrySet::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mSet->ToArray(objs);
}

ECode Collections::UnmodifiableEntrySet::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mSet->ToArray(iid, objs);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::UnmodifiableMap, SyncObject, IMap);

ECode Collections::UnmodifiableMap::Clear()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    return mMap->ContainsKey(key, result);
}

ECode Collections::UnmodifiableMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    return mMap->ContainsValue(value, result);
}

ECode Collections::UnmodifiableMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = (IObject::Probe(obj) == (IObject*)this);
    if (result) {
        return NOERROR;
    }
    return mMap->Equals(obj, result);
}

ECode Collections::UnmodifiableMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    return mMap->Get(key, value);
}

ECode Collections::UnmodifiableMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    AutoPtr<ISet> set;
    FAIL_RETURN(mMap->GetEntrySet(set));
    entries = static_cast<ISet*>(new UnmodifiableEntrySet(set));
    return NOERROR;
}

ECode Collections::UnmodifiableMap::GetHashCode(
    /* [out] */ Long& hash)
{
    return mMap->GetHashCode(hash);
}

ECode Collections::UnmodifiableMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    return mMap->GetKeySet(keys);
}

ECode Collections::UnmodifiableMap::GetSize(
    /* [out] */ Integer& size)
{
    return mMap->GetSize(size);
}

ECode Collections::UnmodifiableMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    return mMap->GetValues(values);
}

ECode Collections::UnmodifiableMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    return mMap->IsEmpty(result);
}

ECode Collections::UnmodifiableMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr != prevValue) {
        *prevValue = nullptr;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableMap::PutAll(
    /* [in] */ IMap* m)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableMap::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr != prevValue) {
        *prevValue = nullptr;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr != prevValue) {
        *prevValue = nullptr;
    }
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

AutoPtr<IMap> Collections::CreateUnmodifiableMap(
    /* [in] */ IMap* m)
{
    // A map that is not there is not one to wrap: what is wrapped is asked
    // about, and asking nothing is not answered.
    if (nullptr == m) {
        return nullptr;
    }

    return static_cast<IMap*>(new UnmodifiableMap(m));
}

AutoPtr<ICollection> Collections::CreateSynchronizedCollection(
    /* [in] */ ICollection* c,
    /* [in] */ ISynchronize* mutex)
{
    if (nullptr == c) {
        return nullptr;
    }

    return new SynchronizedCollection(c, mutex);
}

COMO_INTERFACE_IMPL_2(Collections::SynchronizedMap, SyncObject, IMap, ISerializable);

ECode Collections::SynchronizedMap::GetSize(
    /* [out] */ Integer& size)
{
    AutoLock lock(mMutex);
    return mM->GetSize(size);
}

ECode Collections::SynchronizedMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    AutoLock lock(mMutex);
    return mM->IsEmpty(result);
}

ECode Collections::SynchronizedMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    AutoLock lock(mMutex);
    return mM->ContainsKey(key, result);
}

ECode Collections::SynchronizedMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    AutoLock lock(mMutex);
    return mM->ContainsValue(value, result);
}

ECode Collections::SynchronizedMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    AutoLock lock(mMutex);
    return mM->Get(key, value);
}

ECode Collections::SynchronizedMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    AutoLock lock(mMutex);
    return mM->Put(key, value, prevValue);
}

ECode Collections::SynchronizedMap::PutAll(
    /* [in] */ IMap* m)
{
    AutoLock lock(mMutex);
    return mM->PutAll(m);
}

ECode Collections::SynchronizedMap::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    AutoLock lock(mMutex);
    return mM->PutIfAbsent(key, value, prevValue);
}

ECode Collections::SynchronizedMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    AutoLock lock(mMutex);
    return mM->Remove(key, prevValue);
}

ECode Collections::SynchronizedMap::Clear()
{
    AutoLock lock(mMutex);
    return mM->Clear();
}

ECode Collections::SynchronizedMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    AutoLock lock(mMutex);
    return mM->GetKeySet(keys);
}

ECode Collections::SynchronizedMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    AutoLock lock(mMutex);
    return mM->GetValues(values);
}

ECode Collections::SynchronizedMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    AutoLock lock(mMutex);
    return mM->GetEntrySet(entries);
}

ECode Collections::SynchronizedMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    AutoLock lock(mMutex);
    if (obj == (IInterface*)(IMap*)this) {
        // A map equals itself, and asking the one wrapped would lock twice
        // over the same thing.
        result = true;
        return NOERROR;
    }
    return mM->Equals(obj, result);
}

ECode Collections::SynchronizedMap::GetHashCode(
    /* [out] */ Long& hash)
{
    AutoLock lock(mMutex);
    return mM->GetHashCode(hash);
}

COMO_INTERFACE_IMPL_2(Collections::SetFromMap, SyncObject, ISet, ISerializable);

ECode Collections::SetFromMap::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    if (nullptr == obj) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // What the set holds is the keys of the map: the element goes in as a key
    // and nothing else, and it is new when no value stood there before.
    AutoPtr<IInterface> was;
    // What stands for the element is the one boxed truth of the process, the
    // way java puts Boolean.TRUE in and not a new one each time.
    static AutoPtr<IBoolean> truth = CoreUtils::Box(true);
    FAIL_RETURN(mM->Put(obj, (IInterface*)truth.Get(), (IInterface**)&was));
    if (modified != nullptr) {
        *modified = (was == nullptr);
    }
    return NOERROR;
}

ECode Collections::SetFromMap::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    Boolean any = false;
    Boolean one = false;
    Integer size = -1;
    FAIL_RETURN(mM->GetSize(size));
    AutoPtr<IIterator> it;
    if (c != nullptr) {
        FAIL_RETURN(c->GetIterator(it));
        Boolean hasNext = false;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> element;
            FAIL_RETURN(it->Next(element));
            FAIL_RETURN(Add(element.Get(), &one));
            any = any || one;
        }
    }
    if (changed != nullptr) {
        *changed = any;
    }
    return NOERROR;
}

ECode Collections::SetFromMap::Clear()
{
    // Emptying the set empties the map, since the map is what holds the
    // elements.
    return mM->Clear();
}

ECode Collections::SetFromMap::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (nullptr == obj) {
        result = false;
        return NOERROR;
    }
    return mM->ContainsKey(obj, result);
}

ECode Collections::SetFromMap::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    result = false;
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<IIterator> it;
    FAIL_RETURN(c->GetIterator(it));
    Boolean hasNext = false;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> element;
        FAIL_RETURN(it->Next(element));
        Boolean there = false;
        FAIL_RETURN(Contains(element.Get(), there));
        if (!there) {
            return NOERROR;
        }
    }
    result = true;
    return NOERROR;
}

ECode Collections::SetFromMap::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    if (nullptr == obj) {
        if (modified != nullptr) {
            *modified = false;
        }
        return NOERROR;
    }
    AutoPtr<IInterface> was;
    FAIL_RETURN(mM->Remove(obj, (IInterface**)&was));
    if (modified != nullptr) {
        *modified = (was != nullptr);
    }
    return NOERROR;
}

ECode Collections::SetFromMap::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    Boolean any = false;
    Boolean one = false;
    if (c != nullptr) {
        AutoPtr<IIterator> it;
        FAIL_RETURN(c->GetIterator(it));
        Boolean hasNext = false;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> element;
            FAIL_RETURN(it->Next(element));
            FAIL_RETURN(Remove(element.Get(), &one));
            any = any || one;
        }
    }
    if (changed != nullptr) {
        *changed = any;
    }
    return NOERROR;
}

ECode Collections::SetFromMap::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // What is kept is what the other collection holds; everything else comes
    // out of the map.
    Array<IInterface*>* keys = nullptr;
    FAIL_RETURN(ToArray(&keys));
    Boolean any = false;
    Boolean one = false;
    Integer count = (keys == nullptr) ? 0 : keys->GetLength();
    for (Integer i = 0; i < count; i++) {
        IInterface* element = (*keys)[i];
        Boolean there = false;
        FAIL_RETURN(c->Contains(element, there));
        if (!there) {
            FAIL_RETURN(Remove(element, &one));
            any = any || one;
        }
    }
    if (keys != nullptr) {
        delete keys;
    }
    if (changed != nullptr) {
        *changed = any;
    }
    return NOERROR;
}

ECode Collections::SetFromMap::GetSize(
    /* [out] */ Integer& size)
{
    return mM->GetSize(size);
}

ECode Collections::SetFromMap::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mM->IsEmpty(empty);
}

ECode Collections::SetFromMap::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    // The walk of the set is the walk of the map's keys.
    AutoPtr<ISet> keys;
    FAIL_RETURN(mM->GetKeySet(keys));
    return keys->GetIterator(it);
}

ECode Collections::SetFromMap::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    AutoPtr<ISet> keys;
    FAIL_RETURN(mM->GetKeySet(keys));
    return keys->ToArray(objs);
}

ECode Collections::SetFromMap::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return ToArray(objs);
}

ECode Collections::SetFromMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (obj == (IInterface*)(ISet*)this) {
        result = true;
        return NOERROR;
    }
    AutoPtr<ISet> keys;
    FAIL_RETURN(mM->GetKeySet(keys));
    return keys->Equals(obj, result);
}

ECode Collections::SetFromMap::GetHashCode(
    /* [out] */ Long& hash)
{
    AutoPtr<ISet> keys;
    FAIL_RETURN(mM->GetKeySet(keys));
    return keys->GetHashCode(hash);
}

COMO_INTERFACE_IMPL_2(Collections::AsLifoQueue, AbstractQueue, IQueue, ICollection);

ECode Collections::AsLifoQueue::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    // What goes in goes in at the front: the last one in is the first one out,
    // which is what "lifo" says.
    return mD->OfferFirst(e, changed);
}

ECode Collections::AsLifoQueue::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
    // And what comes out comes out of the front as well.
    return mD->PollFirst(head);
}

ECode Collections::AsLifoQueue::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
    return mD->PeekFirst(head);
}

ECode Collections::AsLifoQueue::GetSize(
    /* [out] */ Integer& size)
{
    // The count is the deque's own; counting a walk would answer the same and
    // cost the walk.
    return ICollection::Probe(mD.Get())->GetSize(size);
}

ECode Collections::AsLifoQueue::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    // What a walk hands over is the deque's own walk, which goes from the
    // front to the back - the order things come out in.
    return ICollection::Probe(mD.Get())->GetIterator(it);
}

COMO_INTERFACE_IMPL_2(Collections::CheckedCollection, SyncObject, ICollection, ISerializable);

Boolean Collections::CheckedCollection::IsOfType(
    /* [in] */ IInterface* obj)
{
    // What a thing is of is asked of the thing itself, which is what java's
    // Class.isInstance asks of the object.
    return (nullptr != obj) && (nullptr != obj->Probe(mType));
}

ECode Collections::CheckedCollection::Checked(
    /* [in] */ IInterface* obj)
{
    if (!IsOfType(obj)) {
        // What is not of the type asked for is refused now rather than found
        // out by whoever reads it later, which is what java's checked
        // collections are for.
        return como::core::E_CLASS_CAST_EXCEPTION;
    }
    return NOERROR;
}

ECode Collections::CheckedCollection::GetSize(
    /* [out] */ Integer& size)
{
    return mC->GetSize(size);
}

ECode Collections::CheckedCollection::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mC->IsEmpty(empty);
}

ECode Collections::CheckedCollection::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mC->Contains(obj, result);
}

ECode Collections::CheckedCollection::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mC->ToArray(objs);
}

ECode Collections::CheckedCollection::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mC->ToArray(iid, objs);
}

ECode Collections::CheckedCollection::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return mC->GetIterator(it);
}

ECode Collections::CheckedCollection::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    FAIL_RETURN(Checked(obj));
    return mC->Add(obj, changed);
}

ECode Collections::CheckedCollection::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    // What is taken out is not checked: taking out something of another kind
    // finds nothing, which is what java answers as well.
    return mC->Remove(obj, changed);
}

ECode Collections::CheckedCollection::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return mC->ContainsAll(c, result);
}

ECode Collections::CheckedCollection::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // Everything is looked at before anything is put in: java's
    // checkedCopyOf does the same, so a run that is partly of the wrong kind
    // leaves the collection as it was rather than half filled.
    Array<IInterface*>* all = nullptr;
    FAIL_RETURN(c->ToArray(&all));
    Integer count = (all == nullptr) ? 0 : all->GetLength();
    for (Integer i = 0; i < count; i++) {
        ECode ec = Checked((*all)[i]);
        if (FAILED(ec)) {
            delete all;
            return ec;
        }
    }
    ECode ec = mC->AddAll(c, changed);
    delete all;
    return ec;
}

ECode Collections::CheckedCollection::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return mC->RemoveAll(c, changed);
}

ECode Collections::CheckedCollection::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return mC->RetainAll(c, changed);
}

ECode Collections::CheckedCollection::Clear()
{
    return mC->Clear();
}

ECode Collections::CheckedCollection::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (obj == (IInterface*)(ICollection*)this) {
        result = true;
        return NOERROR;
    }
    return mC->Equals(obj, result);
}

ECode Collections::CheckedCollection::GetHashCode(
    /* [out] */ Long& hash)
{
    return mC->GetHashCode(hash);
}

COMO_INTERFACE_IMPL_2(Collections::CheckedList, CheckedCollection, ICollection, IList);

ECode Collections::CheckedList::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* result)
{
    FAIL_RETURN(Checked(obj));
    return mList->Add(obj, result);
}

ECode Collections::CheckedList::Add(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj)
{
    // A place in a list is one of the two ways in that a plain collection does
    // not have, so it is checked here as well.
    FAIL_RETURN(Checked(obj));
    return mList->Add(index, obj);
}

ECode Collections::CheckedList::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    return CheckedCollection::AddAll(c, result);
}

ECode Collections::CheckedList::AddAll(
    /* [in] */ Integer index,
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // The run is looked at whole before anything goes in, the way the two
    // arguments of AddAll are checked elsewhere in this family.
    Array<IInterface*>* all = nullptr;
    FAIL_RETURN(c->ToArray(&all));
    Integer count = (all == nullptr) ? 0 : all->GetLength();
    for (Integer i = 0; i < count; i++) {
        ECode ec = Checked((*all)[i]);
        if (FAILED(ec)) {
            delete all;
            return ec;
        }
    }
    ECode ec = mList->AddAll(index, c, result);
    delete all;
    return ec;
}

ECode Collections::CheckedList::Clear()
{
    return mList->Clear();
}

ECode Collections::CheckedList::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mList->Contains(obj, result);
}

ECode Collections::CheckedList::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return mList->ContainsAll(c, result);
}

ECode Collections::CheckedList::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (obj == (IInterface*)(IList*)this) {
        result = true;
        return NOERROR;
    }
    return mList->Equals(obj, result);
}

ECode Collections::CheckedList::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& obj)
{
    return mList->Get(index, obj);
}

ECode Collections::CheckedList::GetHashCode(
    /* [out] */ Long& hash)
{
    return mList->GetHashCode(hash);
}

ECode Collections::CheckedList::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return mList->GetIterator(it);
}

ECode Collections::CheckedList::GetListIterator(
    /* [out] */ AutoPtr<IListIterator>& it)
{
    return mList->GetListIterator(it);
}

ECode Collections::CheckedList::GetListIterator(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IListIterator>& it)
{
    return mList->GetListIterator(index, it);
}

ECode Collections::CheckedList::GetSize(
    /* [out] */ Integer& size)
{
    return mList->GetSize(size);
}

ECode Collections::CheckedList::IndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    return mList->IndexOf(obj, index);
}

ECode Collections::CheckedList::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mList->IsEmpty(empty);
}

ECode Collections::CheckedList::LastIndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    return mList->LastIndexOf(obj, index);
}

ECode Collections::CheckedList::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* result)
{
    return mList->Remove(obj, result);
}

ECode Collections::CheckedList::Remove(
    /* [in] */ Integer index,
    /* [out] */ IInterface** obj)
{
    return mList->Remove(index, obj);
}

ECode Collections::CheckedList::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    return mList->RemoveAll(c, result);
}

ECode Collections::CheckedList::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    return mList->RetainAll(c, result);
}

ECode Collections::CheckedList::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj,
    /* [out] */ IInterface** prevObj)
{
    // The other way in that a list has of its own.
    FAIL_RETURN(Checked(obj));
    return mList->Set(index, obj, prevObj);
}

ECode Collections::CheckedList::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& list)
{
    AutoPtr<IList> cut;
    FAIL_RETURN(mList->SubList(fromIndex, toIndex, cut));
    // A run of a checked list is checked as well, the way java hands over a
    // wrapped run and not the one behind it.
    list = CreateCheckedList(cut.Get(), mType);
    return NOERROR;
}

ECode Collections::CheckedList::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mList->ToArray(objs);
}

ECode Collections::CheckedList::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mList->ToArray(iid, objs);
}

AutoPtr<IList> Collections::CreateCheckedList(
    /* [in] */ IList* l,
    /* [in] */ const InterfaceID& type)
{
    if (nullptr == l) {
        return nullptr;
    }

    return new CheckedList(l, type);
}

COMO_INTERFACE_IMPL_2(Collections::CheckedSet, CheckedCollection, ICollection, ISet);

ECode Collections::CheckedSet::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* modified)
{
    return CheckedCollection::AddAll(c, modified);
}

ECode Collections::CheckedSet::Clear()
{
    return mSet->Clear();
}

ECode Collections::CheckedSet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mSet->Contains(obj, result);
}

ECode Collections::CheckedSet::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return mSet->ContainsAll(c, result);
}

ECode Collections::CheckedSet::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (obj == (IInterface*)(ISet*)this) {
        result = true;
        return NOERROR;
    }
    return mSet->Equals(obj, result);
}

ECode Collections::CheckedSet::GetHashCode(
    /* [out] */ Long& hash)
{
    return mSet->GetHashCode(hash);
}

ECode Collections::CheckedSet::GetSize(
    /* [out] */ Integer& size)
{
    return mSet->GetSize(size);
}

ECode Collections::CheckedSet::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mSet->IsEmpty(empty);
}

ECode Collections::CheckedSet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    return mSet->Remove(obj, modified);
}

ECode Collections::CheckedSet::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* modified)
{
    return mSet->RemoveAll(c, modified);
}

ECode Collections::CheckedSet::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* modified)
{
    return mSet->RetainAll(c, modified);
}

ECode Collections::CheckedSet::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mSet->ToArray(objs);
}

ECode Collections::CheckedSet::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mSet->ToArray(iid, objs);
}

ECode Collections::CheckedSet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    FAIL_RETURN(Checked(obj));
    return mSet->Add(obj, modified);
}

ECode Collections::CheckedSet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return mSet->GetIterator(it);
}

AutoPtr<ISet> Collections::CreateCheckedSet(
    /* [in] */ ISet* s,
    /* [in] */ const InterfaceID& type)
{
    if (nullptr == s) {
        return nullptr;
    }

    return new CheckedSet(s, type);
}

COMO_INTERFACE_IMPL_2(Collections::CheckedSortedSet, CheckedSet, ISet, ISortedSet);

ECode Collections::CheckedSortedSet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    FAIL_RETURN(Checked(obj));
    return mSS->Add(obj, modified);
}

ECode Collections::CheckedSortedSet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return mSS->GetIterator(it);
}

ECode Collections::CheckedSortedSet::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    return mSS->Comparator(comparator);
}

ECode Collections::CheckedSortedSet::First(
    /* [out] */ AutoPtr<IInterface>& element)
{
    return mSS->First(element);
}

ECode Collections::CheckedSortedSet::Last(
    /* [out] */ AutoPtr<IInterface>& element)
{
    return mSS->Last(element);
}

ECode Collections::CheckedSortedSet::HeadSet(
    /* [in] */ IInterface* toElement,
    /* [out] */ AutoPtr<ISortedSet>& headset)
{
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->HeadSet(toElement, cut));
    // A run of a checked set is checked as well.
    headset = CreateCheckedSortedSet(cut.Get(), mType);
    return NOERROR;
}

ECode Collections::CheckedSortedSet::TailSet(
    /* [in] */ IInterface* fromElement,
    /* [out] */ AutoPtr<ISortedSet>& tailset)
{
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->TailSet(fromElement, cut));
    tailset = CreateCheckedSortedSet(cut.Get(), mType);
    return NOERROR;
}

ECode Collections::CheckedSortedSet::SubSet(
    /* [in] */ IInterface* fromElement,
    /* [in] */ IInterface* toElement,
    /* [out] */ AutoPtr<ISortedSet>& subset)
{
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->SubSet(fromElement, toElement, cut));
    subset = CreateCheckedSortedSet(cut.Get(), mType);
    return NOERROR;
}

AutoPtr<ISortedSet> Collections::CreateCheckedSortedSet(
    /* [in] */ ISortedSet* s,
    /* [in] */ const InterfaceID& type)
{
    if (nullptr == s) {
        return nullptr;
    }

    return new CheckedSortedSet(s, type);
}

COMO_INTERFACE_IMPL_2(Collections::CheckedMap, SyncObject, IMap, ISerializable);

ECode Collections::CheckedMap::GetSize(
    /* [out] */ Integer& size)
{
    return mM->GetSize(size);
}

ECode Collections::CheckedMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    return mM->IsEmpty(result);
}

ECode Collections::CheckedMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    return mM->ContainsKey(key, result);
}

ECode Collections::CheckedMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    return mM->ContainsValue(value, result);
}

ECode Collections::CheckedMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    return mM->Get(key, value);
}

ECode Collections::CheckedMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    // Both halves are looked at, each against its own type.
    if ((nullptr == key) || (nullptr == key->Probe(mKeyType))) {
        return como::core::E_CLASS_CAST_EXCEPTION;
    }
    if ((nullptr == value) || (nullptr == value->Probe(mValueType))) {
        return como::core::E_CLASS_CAST_EXCEPTION;
    }
    return mM->Put(key, value, prevValue);
}

ECode Collections::CheckedMap::PutAll(
    /* [in] */ IMap* m)
{
    if (nullptr == m) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // Every pair is looked at before any goes in, the way this family checks
    // its runs: a map with one bad pair leaves this one as it was.
    AutoPtr<ISet> entries;
    FAIL_RETURN(m->GetEntrySet(entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(entries->GetIterator(it));
    Boolean hasNext = false;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> one;
        FAIL_RETURN(it->Next(one));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(one.Get());
        if (entry == nullptr) {
            return como::core::E_CLASS_CAST_EXCEPTION;
        }
        AutoPtr<IInterface> key, value;
        FAIL_RETURN(entry->GetKey(key));
        FAIL_RETURN(entry->GetValue(value));
        if ((nullptr == key) || (nullptr == key->Probe(mKeyType))) {
            return como::core::E_CLASS_CAST_EXCEPTION;
        }
        if ((nullptr == value) || (nullptr == value->Probe(mValueType))) {
            return como::core::E_CLASS_CAST_EXCEPTION;
        }
    }
    return mM->PutAll(m);
}

ECode Collections::CheckedMap::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if ((nullptr == key) || (nullptr == key->Probe(mKeyType))) {
        return como::core::E_CLASS_CAST_EXCEPTION;
    }
    if ((nullptr == value) || (nullptr == value->Probe(mValueType))) {
        return como::core::E_CLASS_CAST_EXCEPTION;
    }
    return mM->PutIfAbsent(key, value, prevValue);
}

ECode Collections::CheckedMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    return mM->Remove(key, prevValue);
}

ECode Collections::CheckedMap::Clear()
{
    return mM->Clear();
}

ECode Collections::CheckedMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    AutoPtr<ISet> held;
    FAIL_RETURN(mM->GetKeySet(held));
    // What the map hands over is checked the same way: a key set of a checked
    // map is a checked set.
    keys = CreateCheckedSet(held.Get(), mKeyType);
    return NOERROR;
}

ECode Collections::CheckedMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    AutoPtr<ICollection> held;
    FAIL_RETURN(mM->GetValues(held));
    values = CreateCheckedCollection(held.Get(), mValueType);
    return NOERROR;
}

ECode Collections::CheckedMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    // Told straight in the header: what a value is set to through this set is
    // not checked here (java checks it through a wrapped entry).
    return mM->GetEntrySet(entries);
}

ECode Collections::CheckedMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (obj == (IInterface*)(IMap*)this) {
        result = true;
        return NOERROR;
    }
    return mM->Equals(obj, result);
}

ECode Collections::CheckedMap::GetHashCode(
    /* [out] */ Long& hash)
{
    return mM->GetHashCode(hash);
}

AutoPtr<IMap> Collections::CreateCheckedMap(
    /* [in] */ IMap* m,
    /* [in] */ const InterfaceID& keyType,
    /* [in] */ const InterfaceID& valueType)
{
    if (nullptr == m) {
        return nullptr;
    }

    return new CheckedMap(m, keyType, valueType);
}

COMO_INTERFACE_IMPL_2(Collections::CheckedSortedMap, CheckedMap, IMap, ISortedMap);

ECode Collections::CheckedSortedMap::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    return mSM->Comparator(comparator);
}

ECode Collections::CheckedSortedMap::FirstKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    return mSM->FirstKey(key);
}

ECode Collections::CheckedSortedMap::LastKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    return mSM->LastKey(key);
}

ECode Collections::CheckedSortedMap::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& headmap)
{
    AutoPtr<ISortedMap> cut;
    FAIL_RETURN(mSM->HeadMap(toKey, cut));
    // A run of a checked map is checked as well.
    headmap = CreateCheckedSortedMap(cut.Get(), mKeyType, mValueType);
    return NOERROR;
}

ECode Collections::CheckedSortedMap::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [out] */ AutoPtr<ISortedMap>& tailmap)
{
    AutoPtr<ISortedMap> cut;
    FAIL_RETURN(mSM->TailMap(fromKey, cut));
    tailmap = CreateCheckedSortedMap(cut.Get(), mKeyType, mValueType);
    return NOERROR;
}

ECode Collections::CheckedSortedMap::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& submap)
{
    AutoPtr<ISortedMap> cut;
    FAIL_RETURN(mSM->SubMap(fromKey, toKey, cut));
    submap = CreateCheckedSortedMap(cut.Get(), mKeyType, mValueType);
    return NOERROR;
}

AutoPtr<ISortedMap> Collections::CreateCheckedSortedMap(
    /* [in] */ ISortedMap* m,
    /* [in] */ const InterfaceID& keyType,
    /* [in] */ const InterfaceID& valueType)
{
    if (nullptr == m) {
        return nullptr;
    }

    return new CheckedSortedMap(m, keyType, valueType);
}

AutoPtr<ICollection> Collections::CreateCheckedCollection(
    /* [in] */ ICollection* c,
    /* [in] */ const InterfaceID& type)
{
    if (nullptr == c) {
        return nullptr;
    }

    return new CheckedCollection(c, type);
}

AutoPtr<IQueue> Collections::CreateAsLifoQueue(
    /* [in] */ IDeque* d)
{
    if (nullptr == d) {
        return nullptr;
    }

    return new AsLifoQueue(d);
}

AutoPtr<ISet> Collections::CreateSetFromMap(
    /* [in] */ IMap* m)
{
    if (nullptr == m) {
        return nullptr;
    }
    /**
     * A map that already holds pairs cannot stand for a set: what the set says
     * is in it is a key of the map, so every pair that is already there would
     * be a member this set never put in and can never take out. java refuses
     * such a map with IllegalArgumentException before the wrapper is made,
     * and so does this: nothing is answered.
     */
    Boolean none = false;
    if (FAILED(m->IsEmpty(none)) || !none) {
        Logger::E("Collections", "The map a set is made of is not empty.");
        return nullptr;
    }

    return new SetFromMap(m);
}

AutoPtr<IMap> Collections::CreateSynchronizedMap(
    /* [in] */ IMap* m)
{
    return CreateSynchronizedMap(m, nullptr);
}

AutoPtr<IMap> Collections::CreateSynchronizedMap(
    /* [in] */ IMap* m,
    /* [in] */ ISynchronize* mutex)
{
    if (nullptr == m) {
        return nullptr;
    }

    return new SynchronizedMap(m, mutex);
}

COMO_INTERFACE_IMPL_2(Collections::SynchronizedSortedSet, SynchronizedSet, ISet, ISortedSet);

ECode Collections::SynchronizedSortedSet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    AutoLock lock(mMutex);
    return SynchronizedSet::Add(obj, modified);
}

ECode Collections::SynchronizedSortedSet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    AutoLock lock(mMutex);
    return SynchronizedSet::GetIterator(it);
}

ECode Collections::SynchronizedSortedSet::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    AutoLock lock(mMutex);
    return mSS->Comparator(comparator);
}

ECode Collections::SynchronizedSortedSet::First(
    /* [out] */ AutoPtr<IInterface>& element)
{
    AutoLock lock(mMutex);
    return mSS->First(element);
}

ECode Collections::SynchronizedSortedSet::Last(
    /* [out] */ AutoPtr<IInterface>& element)
{
    AutoLock lock(mMutex);
    return mSS->Last(element);
}

ECode Collections::SynchronizedSortedSet::HeadSet(
    /* [in] */ IInterface* toElement,
    /* [out] */ AutoPtr<ISortedSet>& headset)
{
    AutoLock lock(mMutex);
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->HeadSet(toElement, cut));
    // What the set hands over is handed over held as well, the way java hands
    // over a wrapped run and not the one behind it.
    headset = CreateSynchronizedSortedSet(cut.Get(), mMutex);
    return NOERROR;
}

ECode Collections::SynchronizedSortedSet::TailSet(
    /* [in] */ IInterface* fromElement,
    /* [out] */ AutoPtr<ISortedSet>& tailset)
{
    AutoLock lock(mMutex);
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->TailSet(fromElement, cut));
    tailset = CreateSynchronizedSortedSet(cut.Get(), mMutex);
    return NOERROR;
}

ECode Collections::SynchronizedSortedSet::SubSet(
    /* [in] */ IInterface* fromElement,
    /* [in] */ IInterface* toElement,
    /* [out] */ AutoPtr<ISortedSet>& subset)
{
    AutoLock lock(mMutex);
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->SubSet(fromElement, toElement, cut));
    subset = CreateSynchronizedSortedSet(cut.Get(), mMutex);
    return NOERROR;
}

AutoPtr<ISortedSet> Collections::CreateSynchronizedSortedSet(
    /* [in] */ ISortedSet* s)
{
    return CreateSynchronizedSortedSet(s, nullptr);
}

AutoPtr<ISortedSet> Collections::CreateSynchronizedSortedSet(
    /* [in] */ ISortedSet* s,
    /* [in] */ ISynchronize* mutex)
{
    if (nullptr == s) {
        return nullptr;
    }

    return new SynchronizedSortedSet(s, mutex);
}

COMO_INTERFACE_IMPL_2(Collections::SynchronizedSortedMap, SynchronizedMap, IMap, ISortedMap);

ECode Collections::SynchronizedSortedMap::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    AutoLock lock(mMutex);
    return mSM->Comparator(comparator);
}

ECode Collections::SynchronizedSortedMap::FirstKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    AutoLock lock(mMutex);
    return mSM->FirstKey(key);
}

ECode Collections::SynchronizedSortedMap::LastKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    AutoLock lock(mMutex);
    return mSM->LastKey(key);
}

ECode Collections::SynchronizedSortedMap::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& headmap)
{
    AutoLock lock(mMutex);
    AutoPtr<ISortedMap> cut;
    FAIL_RETURN(mSM->HeadMap(toKey, cut));
    headmap = CreateSynchronizedSortedMap(cut.Get(), mMutex);
    return NOERROR;
}

ECode Collections::SynchronizedSortedMap::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [out] */ AutoPtr<ISortedMap>& tailmap)
{
    AutoLock lock(mMutex);
    AutoPtr<ISortedMap> cut;
    FAIL_RETURN(mSM->TailMap(fromKey, cut));
    tailmap = CreateSynchronizedSortedMap(cut.Get(), mMutex);
    return NOERROR;
}

ECode Collections::SynchronizedSortedMap::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& submap)
{
    AutoLock lock(mMutex);
    AutoPtr<ISortedMap> cut;
    FAIL_RETURN(mSM->SubMap(fromKey, toKey, cut));
    submap = CreateSynchronizedSortedMap(cut.Get(), mMutex);
    return NOERROR;
}

AutoPtr<ISortedMap> Collections::CreateSynchronizedSortedMap(
    /* [in] */ ISortedMap* m)
{
    return CreateSynchronizedSortedMap(m, nullptr);
}

AutoPtr<ISortedMap> Collections::CreateSynchronizedSortedMap(
    /* [in] */ ISortedMap* m,
    /* [in] */ ISynchronize* mutex)
{
    if (nullptr == m) {
        return nullptr;
    }

    return new SynchronizedSortedMap(m, mutex);
}

COMO_INTERFACE_IMPL_2(Collections::UnmodifiableSortedSet, UnmodifiableSet, ISet, ISortedSet);

ECode Collections::UnmodifiableSortedSet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    // A set that cannot be changed cannot be added to, which is what java
    // answers here.
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableSortedSet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return UnmodifiableSet::GetIterator(it);
}

ECode Collections::UnmodifiableSortedSet::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    return mSS->Comparator(comparator);
}

ECode Collections::UnmodifiableSortedSet::First(
    /* [out] */ AutoPtr<IInterface>& element)
{
    return mSS->First(element);
}

ECode Collections::UnmodifiableSortedSet::Last(
    /* [out] */ AutoPtr<IInterface>& element)
{
    return mSS->Last(element);
}

ECode Collections::UnmodifiableSortedSet::HeadSet(
    /* [in] */ IInterface* toElement,
    /* [out] */ AutoPtr<ISortedSet>& headset)
{
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->HeadSet(toElement, cut));
    // A run of a set that cannot be changed cannot be changed either.
    headset = CreateUnmodifiableSortedSet(cut.Get());
    return NOERROR;
}

ECode Collections::UnmodifiableSortedSet::TailSet(
    /* [in] */ IInterface* fromElement,
    /* [out] */ AutoPtr<ISortedSet>& tailset)
{
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->TailSet(fromElement, cut));
    tailset = CreateUnmodifiableSortedSet(cut.Get());
    return NOERROR;
}

ECode Collections::UnmodifiableSortedSet::SubSet(
    /* [in] */ IInterface* fromElement,
    /* [in] */ IInterface* toElement,
    /* [out] */ AutoPtr<ISortedSet>& subset)
{
    AutoPtr<ISortedSet> cut;
    FAIL_RETURN(mSS->SubSet(fromElement, toElement, cut));
    subset = CreateUnmodifiableSortedSet(cut.Get());
    return NOERROR;
}

AutoPtr<ISortedSet> Collections::CreateUnmodifiableSortedSet(
    /* [in] */ ISortedSet* s)
{
    if (nullptr == s) {
        return nullptr;
    }

    return new UnmodifiableSortedSet(s);
}

AutoPtr<ISet> Collections::CreateSynchronizedSet(
    /* [in] */ ISet* s,
    /* [in] */ ISynchronize* mutex)
{
    if (nullptr == s) {
        return nullptr;
    }

    return new SynchronizedSet(s, mutex);
}

AutoPtr<IList> Collections::CreateSynchronizedList(
    /* [in] */ IList* l,
    /* [in] */ ISynchronize* mutex)
{
    if (nullptr == l) {
        return nullptr;
    }

    if (nullptr != IRandomAccess::Probe(l)) {
        return new SynchronizedRandomAccessList(l, mutex);
    } else {
        return new SynchronizedList(l, mutex);
    }
}

AutoPtr<IIterator> Collections::GetEmptyIterator()
{
    return EmptyIterator::Get_EMPTY_ITERATOR();
}

AutoPtr<IEnumeration> Collections::GetEmptyEnumeration()
{
    return EmptyEnumeration::Get_EMPTY_ENUMERATION();
}

AutoPtr<ISet> Collections::GetEMPTY_SET()
{
    static AutoPtr<ISet> EMPTY_SET = new EmptySet();
    return EMPTY_SET;
}

AutoPtr<IList> Collections::GetEmptyList()
{
    return GetEMPTY_LIST();
}

AutoPtr<IList> Collections::GetEMPTY_LIST()
{
    static AutoPtr<IList> EMPTY_LIST = new EmptyList();
    return EMPTY_LIST;
}

AutoPtr<IMap> Collections::GetEMPTY_MAP()
{
    static AutoPtr<IMap> EMPTY_MAP = new EmptyMap();
    return EMPTY_MAP;
}

// A map of one entry. Java hands back an unmodifiable one; there is no
// CreateUnmodifiableMap here yet, so what the caller gets is a plain one
// entry map, which is a great deal more than the nothing it got before.
AutoPtr<IMap> Collections::CreateSingletonMap(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value)
{
    AutoPtr<IMap> map;
    CHashMap::New(1, IID_IMap, (IInterface**)&map);
    if (nullptr == map) {
        return nullptr;
    }
    /**
     * What is put in is asked for afterwards. When it does not go in, the
     * map is not handed out as if it were the map that was asked for.
     */
    if (FAILED(map->Put(key, value))) {
        return nullptr;
    }
    return CreateUnmodifiableMap(map);
    return map;
}

AutoPtr<IComparator> Collections::ReverseOrder()
{
    return (IComparator*)ReverseComparator::GetREVERSE_ORDER().Get();
}

AutoPtr<IComparator> Collections::ReverseOrder(
    /* [in] */ IComparator* cmp)
{
    if (nullptr == cmp) {
        return ReverseOrder();
    }

    if (nullptr != cmp->Probe(IID_ReverseComparator2)) {
        return ((ReverseComparator2*)cmp)->mCmp;
    }

    return new ReverseComparator2(cmp);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_2(Collections::UnmodifiableCollection, Object, ICollection, ISerializable);

ECode Collections::UnmodifiableCollection::GetSize(
    /* [out] */ Integer& size)
{
    return mC->GetSize(size);
}

ECode Collections::UnmodifiableCollection::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mC->IsEmpty(empty);
}

ECode Collections::UnmodifiableCollection::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mC->Contains(obj, result);
}

ECode Collections::UnmodifiableCollection::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    // java's UnmodifiableCollection does not override equals (only its
    // UnmodifiableSet/List/Map heirs do - JVM probe: a collection wrapper
    // over the very list that holds the same elements answers false). The
    // identity of the wrapper is the answer here, and the heirs that do
    // delegate override this again (B208).
    result = (IObject::Probe(obj) == (IObject*)this);
    return NOERROR;
}

ECode Collections::UnmodifiableCollection::GetHashCode(
    /* [out] */ Long& hash)
{
    return SyncObject::GetHashCode(hash);
}

ECode Collections::UnmodifiableCollection::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mC->ToArray(objs);
}

ECode Collections::UnmodifiableCollection::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return mC->ToArray(iid, objs);
}

ECode Collections::UnmodifiableCollection::ToString(
    /* [out] */ String& desc)
{
    return IObject::Probe(mC)->ToString(desc);
}

ECode Collections::UnmodifiableCollection::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    class _Iterator : public LightRefBase, public IIterator {
    public:
        _Iterator(
            /* [in] */ IIterator* it)
            : mI(it)
        {
        }

        Integer AddRef(
            /* [in] */ HANDLE id = 0) override
        {
            return LightRefBase::AddRef(id);
        }

        Integer Release(
            /* [in] */ HANDLE id = 0) override
        {
            return LightRefBase::Release(id);
        }

        IInterface* Probe(
            /* [in] */ const InterfaceID& iid) override
        {
            if (iid == IID_IInterface) {
                return (IInterface*)(IIterator*)this;
            } else if (iid == IID_IIterator) {
                return (IIterator*)this;
            }
            return nullptr;
        }

        ECode GetInterfaceID(
            /* [in] */ IInterface* object,
            /* [out] */ InterfaceID& iid) override
        {
            if (object == (IInterface*)(IIterator*)this) {
                iid = IID_IIterator;
                return NOERROR;
            }
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }

        ECode HasNext(
            /* [out] */ Boolean& result) override
        {
            return mI->HasNext(result);
        }

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override
        {
            return mI->Next(object);
        }

        ECode Remove() override
        {
            return E_UNSUPPORTED_OPERATION_EXCEPTION;
        }

    private:
        AutoPtr<IIterator> mI;
    };

    // The collection this one is made over is the caller's: a collection that
    // hands over no walk over it is answered with a NullPointerException in
    // java, and wrapping nothing in nothing is not an iterator either.
    AutoPtr<IIterator> i;
    FAIL_RETURN(mC->GetIterator(i));
    if (nullptr == i) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    it = new _Iterator(i);
    return NOERROR;
}

ECode Collections::UnmodifiableCollection::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableCollection::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableCollection::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return mC->ContainsAll(c, result);
}

ECode Collections::UnmodifiableCollection::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableCollection::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableCollection::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableCollection::Clear()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::UnmodifiableSet, UnmodifiableCollection, ISet);

ECode Collections::UnmodifiableSet::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if ((ISet*)this == ISet::Probe(obj)) {
        result = true;
        return NOERROR;
    }
    return IObject::Probe(mC)->Equals(obj, result);
}

ECode Collections::UnmodifiableSet::GetHashCode(
    /* [out] */ Long& hash)
{
    return IObject::Probe(mC)->GetHashCode(hash);
}

ECode Collections::UnmodifiableSet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    return UnmodifiableCollection::Add(obj, modified);
}

ECode Collections::UnmodifiableSet::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return UnmodifiableCollection::AddAll(c, changed);
}

ECode Collections::UnmodifiableSet::Clear()
{
    return UnmodifiableCollection::Clear();
}

ECode Collections::UnmodifiableSet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return UnmodifiableCollection::Contains(obj, result);
}

ECode Collections::UnmodifiableSet::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return UnmodifiableCollection::ContainsAll(c, result);
}

ECode Collections::UnmodifiableSet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return UnmodifiableCollection::GetIterator(it);
}

ECode Collections::UnmodifiableSet::GetSize(
    /* [out] */ Integer& size)
{
    return UnmodifiableCollection::GetSize(size);
}

ECode Collections::UnmodifiableSet::IsEmpty(
    /* [out] */ Boolean& result)
{
    return UnmodifiableCollection::IsEmpty(result);
}

ECode Collections::UnmodifiableSet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    return UnmodifiableCollection::Remove(obj, contained);
}

ECode Collections::UnmodifiableSet::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return UnmodifiableCollection::RemoveAll(c, changed);
}

ECode Collections::UnmodifiableSet::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return UnmodifiableCollection::RetainAll(c, changed);
}

ECode Collections::UnmodifiableSet::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return UnmodifiableCollection::ToArray(objs);
}

ECode Collections::UnmodifiableSet::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return UnmodifiableCollection::ToArray(iid, objs);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::UnmodifiableList, UnmodifiableCollection, IList);

ECode Collections::UnmodifiableList::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if ((IList*)this == IList::Probe(obj)) {
        result = true;
        return NOERROR;
    }
    return IObject::Probe(mList)->Equals(obj, result);
}

ECode Collections::UnmodifiableList::GetHashCode(
    /* [out] */ Long& hash)
{
    return IObject::Probe(mList)->GetHashCode(hash);
}

ECode Collections::UnmodifiableList::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& obj)
{
    return mList->Get(index, obj);
}

ECode Collections::UnmodifiableList::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj,
    /* [out] */ IInterface** prevObj)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableList::Add(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableList::Remove(
    /* [in] */ Integer index,
    /* [out] */ IInterface** obj)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableList::IndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    return mList->IndexOf(obj, index);
}

ECode Collections::UnmodifiableList::LastIndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    return mList->LastIndexOf(obj, index);
}

ECode Collections::UnmodifiableList::AddAll(
    /* [in] */ Integer index,
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableList::GetListIterator(
    /* [out] */ AutoPtr<IListIterator>& it)
{
    return GetListIterator(0, it);
}

ECode Collections::UnmodifiableList::GetListIterator(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IListIterator>& it)
{
    /**
     * Nothing is asked of the out place itself: it is a reference to an empty
     * AutoPtr, which is null before the walk is made, so asking it for a
     * pointer refused every call of this method.
     */

    class _ListIterator : public LightRefBase, public IListIterator, public IIterator {
    public:
        _ListIterator(
            /* [in] */ IListIterator* it)
            : mI(it)
        {
        }

        Integer AddRef(
            /* [in] */ HANDLE id = 0) override
        {
            return LightRefBase::AddRef(id);
        }

        Integer Release(
            /* [in] */ HANDLE id = 0) override
        {
            return LightRefBase::Release(id);
        }

        IInterface* Probe(
            /* [in] */ const InterfaceID& iid) override
        {
            if (iid == IID_IInterface) {
                return (IInterface*)(IIterator*)this;
            } else if (iid == IID_IListIterator) {
                return (IListIterator*)this;
            } else if (iid == IID_IIterator) {
                return (IIterator*)this;
            }
            return nullptr;
        }

        ECode GetInterfaceID(
            /* [in] */ IInterface* object,
            /* [out] */ InterfaceID& iid) override
        {
            if (object == (IInterface*)(IListIterator*)this) {
                iid = IID_IListIterator;
                return NOERROR;
            } else if (object == (IInterface*)(IIterator*)this) {
                iid = IID_IIterator;
                return NOERROR;
            }
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }

        ECode HasNext(
            /* [out] */ Boolean& result) override
        {
            return mI->HasNext(result);
        }

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override
        {
            return mI->Next(object);
        }

        ECode HasPrevious(
            /* [out] */ Boolean& result) override
        {
            return mI->HasPrevious(result);
        }

        ECode Previous(
            /* [out] */ AutoPtr<IInterface>& object) override
        {
            return mI->Previous(object);
        }

        ECode GetNextIndex(
            /* [out] */ Integer& index) override
        {
            return mI->GetNextIndex(index);
        }

        ECode GetPreviousIndex(
            /* [out] */ Integer& index) override
        {
            return mI->GetPreviousIndex(index);
        }

        ECode Remove() override
        {
            return E_UNSUPPORTED_OPERATION_EXCEPTION;
        }

        ECode Set(
            /* [in] */ IInterface* object) override
        {
            return E_UNSUPPORTED_OPERATION_EXCEPTION;
        }

        ECode Add(
            /* [in] */ IInterface* object) override
        {
            return E_UNSUPPORTED_OPERATION_EXCEPTION;
        }

    private:
        AutoPtr<IListIterator> mI;
    };

    // The list this one is made over is the caller's: wrapping nothing in
    // nothing is not a walk either (java answers a NullPointerException there).
    AutoPtr<IListIterator> i;
    FAIL_RETURN(mList->GetListIterator(index, i));
    if (nullptr == i) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    it = new _ListIterator(i);
    return NOERROR;
}

ECode Collections::UnmodifiableList::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& subList)
{
    AutoPtr<IList> sub;
    /**
     * What the list behind answers is the answer of this call: a window
     * that cannot be asked for is refused here, rather than wrapped up as
     * if it were a window over nothing.
     */
    FAIL_RETURN(mList->SubList(fromIndex, toIndex, sub));
    subList = new UnmodifiableList(sub);
    return NOERROR;
}

ECode Collections::UnmodifiableList::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return UnmodifiableCollection::Add(obj, changed);
}

ECode Collections::UnmodifiableList::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return UnmodifiableCollection::AddAll(c, changed);
}

ECode Collections::UnmodifiableList::Clear()
{
    return UnmodifiableCollection::Clear();
}

ECode Collections::UnmodifiableList::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return UnmodifiableCollection::Contains(obj, result);
}

ECode Collections::UnmodifiableList::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return UnmodifiableCollection::ContainsAll(c, result);
}

ECode Collections::UnmodifiableList::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return UnmodifiableCollection::GetIterator(it);
}

ECode Collections::UnmodifiableList::GetSize(
    /* [out] */ Integer& size)
{
    return UnmodifiableCollection::GetSize(size);
}

ECode Collections::UnmodifiableList::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return UnmodifiableCollection::IsEmpty(empty);
}

ECode Collections::UnmodifiableList::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return UnmodifiableCollection::Remove(obj, changed);
}

ECode Collections::UnmodifiableList::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return UnmodifiableCollection::RemoveAll(c, changed);
}

ECode Collections::UnmodifiableList::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return UnmodifiableCollection::RetainAll(c, changed);
}

ECode Collections::UnmodifiableList::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return UnmodifiableCollection::ToArray(objs);
}

ECode Collections::UnmodifiableList::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return UnmodifiableCollection::ToArray(iid, objs);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::UnmodifiableRandomAccessList, UnmodifiableList, IRandomAccess);

ECode Collections::UnmodifiableRandomAccessList::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& subList)
{
    AutoPtr<IList> sub;
    /**
     * What the list behind answers is the answer of this call: a window
     * that cannot be asked for is refused here, rather than wrapped up as
     * if it were a window over nothing.
     */
    FAIL_RETURN(mList->SubList(fromIndex, toIndex, sub));
    subList = new UnmodifiableRandomAccessList(sub);
    return NOERROR;
}

//----------------------------------------------------------------

//---------------------------------------------------------------------

COMO_INTERFACE_IMPL_2(Collections::UnmodifiableSortedMap, SyncObject, IMap,
        ISortedMap);

ECode Collections::UnmodifiableSortedMap::Clear()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableSortedMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    return mAsMap->ContainsKey(key, result);
}

ECode Collections::UnmodifiableSortedMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    return mAsMap->ContainsValue(value, result);
}

ECode Collections::UnmodifiableSortedMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mAsMap->Equals(obj, result);
}

ECode Collections::UnmodifiableSortedMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    return mAsMap->Get(key, value);
}

ECode Collections::UnmodifiableSortedMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    AutoPtr<ISet> es;
    FAIL_RETURN(mAsMap->GetEntrySet(es));
    entries = CreateUnmodifiableSet(es);
    return NOERROR;
}

ECode Collections::UnmodifiableSortedMap::GetHashCode(
    /* [out] */ Long& hash)
{
    return mAsMap->GetHashCode(hash);
}

ECode Collections::UnmodifiableSortedMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    AutoPtr<ISet> ks;
    FAIL_RETURN(mAsMap->GetKeySet(ks));
    keys = CreateUnmodifiableSet(ks);
    return NOERROR;
}

ECode Collections::UnmodifiableSortedMap::GetSize(
    /* [out] */ Integer& size)
{
    return mAsMap->GetSize(size);
}

ECode Collections::UnmodifiableSortedMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    AutoPtr<ICollection> vs;
    FAIL_RETURN(mAsMap->GetValues(vs));
    values = new UnmodifiableCollection(vs);
    return NOERROR;
}

ECode Collections::UnmodifiableSortedMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    return mAsMap->IsEmpty(result);
}

ECode Collections::UnmodifiableSortedMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableSortedMap::PutAll(
    /* [in] */ IMap* m)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableSortedMap::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableSortedMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::UnmodifiableSortedMap::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    return mM->Comparator(comparator);
}

ECode Collections::UnmodifiableSortedMap::FirstKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    return mM->FirstKey(key);
}

/**
 * The maps it is cut into are maps of the map underneath it, so they are
 * looked at through the same window: what cannot be done to this one cannot
 * be done to them either.
 */
ECode Collections::UnmodifiableSortedMap::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& headmap)
{
    AutoPtr<ISortedMap> hm;
    FAIL_RETURN(mM->HeadMap(toKey, hm));
    headmap = CreateUnmodifiableSortedMap(hm);
    return NOERROR;
}

ECode Collections::UnmodifiableSortedMap::LastKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    return mM->LastKey(key);
}

ECode Collections::UnmodifiableSortedMap::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& submap)
{
    AutoPtr<ISortedMap> sm;
    FAIL_RETURN(mM->SubMap(fromKey, toKey, sm));
    submap = CreateUnmodifiableSortedMap(sm);
    return NOERROR;
}

ECode Collections::UnmodifiableSortedMap::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [out] */ AutoPtr<ISortedMap>& tailmap)
{
    AutoPtr<ISortedMap> tm;
    FAIL_RETURN(mM->TailMap(fromKey, tm));
    tailmap = CreateUnmodifiableSortedMap(tm);
    return NOERROR;
}

//---------------------------------------------------------------------

COMO_INTERFACE_IMPL_2(Collections::SynchronizedCollection, Object, ICollection, ISerializable);

ECode Collections::SynchronizedCollection::GetSize(
    /* [out] */ Integer& size)
{
    AutoLock lock(mMutex);
    return mC->GetSize(size);
}

ECode Collections::SynchronizedCollection::IsEmpty(
    /* [out] */ Boolean& empty)
{
    AutoLock lock(mMutex);
    return mC->IsEmpty(empty);
}

ECode Collections::SynchronizedCollection::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    AutoLock lock(mMutex);
    return mC->Contains(obj, result);
}

ECode Collections::SynchronizedCollection::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    AutoLock lock(mMutex);
    return mC->ToArray(objs);
}

ECode Collections::SynchronizedCollection::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    AutoLock lock(mMutex);
    return mC->ToArray(iid, objs);
}

ECode Collections::SynchronizedCollection::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return mC->GetIterator(it);
}

ECode Collections::SynchronizedCollection::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(mMutex);
    return mC->Add(obj, changed);
}

ECode Collections::SynchronizedCollection::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(mMutex);
    return mC->Remove(obj, changed);
}

ECode Collections::SynchronizedCollection::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    AutoLock lock(mMutex);
    return mC->ContainsAll(c, result);
}

ECode Collections::SynchronizedCollection::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(mMutex);
    return mC->AddAll(c, changed);
}

ECode Collections::SynchronizedCollection::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(mMutex);
    return mC->RemoveAll(c, changed);
}

ECode Collections::SynchronizedCollection::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(mMutex);
    return mC->RetainAll(c, changed);
}

ECode Collections::SynchronizedCollection::Clear()
{
    AutoLock lock(mMutex);
    return mC->Clear();
}

ECode Collections::SynchronizedCollection::ToString(
    /* [out] */ String& desc)
{
    AutoLock lock(mMutex);

    /**
     * What the collection behind this one says is what this one says, and
     * what it refuses to say is refused here as well: a walk that was
     * changed behind its back is reported by the collection that walks it,
     * and a wrapper that took no notice of that would hand back a text of
     * nothing instead.
     */
    AutoPtr<IObject> asObject = IObject::Probe(mC);
    if (nullptr == asObject) {
        desc = Object::ToString(mC);
        return NOERROR;
    }
    return asObject->ToString(desc);
}

ECode Collections::SynchronizedCollection::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return SyncObject::Equals(obj, result);
}

ECode Collections::SynchronizedCollection::GetHashCode(
    /* [out] */ Long& hash)
{
    return SyncObject::GetHashCode(hash);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::SynchronizedSet, SynchronizedCollection, ISet);

ECode Collections::SynchronizedSet::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (IInterface::Equals(obj, (ISet*)this)) {
        result = true;
        return NOERROR;
    }
    AutoLock lock(mMutex);
    result = Object::Equals(mC, obj);
    return NOERROR;
}

ECode Collections::SynchronizedSet::GetHashCode(
    /* [out] */ Long& hash)
{
    AutoLock lock(mMutex);
    hash = Object::GetHashCode(mC);
    return NOERROR;
}

ECode Collections::SynchronizedSet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::Add(obj, changed);
}

ECode Collections::SynchronizedSet::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::AddAll(c, changed);
}

ECode Collections::SynchronizedSet::Clear()
{
    return SynchronizedCollection::Clear();
}

ECode Collections::SynchronizedSet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return SynchronizedCollection::Contains(obj, result);
}

ECode Collections::SynchronizedSet::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return SynchronizedCollection::ContainsAll(c, result);
}

ECode Collections::SynchronizedSet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return SynchronizedCollection::GetIterator(it);
}

ECode Collections::SynchronizedSet::GetSize(
    /* [out] */ Integer& size)
{
    return SynchronizedCollection::GetSize(size);
}

ECode Collections::SynchronizedSet::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return SynchronizedCollection::IsEmpty(empty);
}

ECode Collections::SynchronizedSet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::Remove(obj, changed);
}

ECode Collections::SynchronizedSet::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::RemoveAll(c, changed);
}

ECode Collections::SynchronizedSet::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::RetainAll(c, changed);
}

ECode Collections::SynchronizedSet::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return SynchronizedCollection::ToArray(objs);
}

ECode Collections::SynchronizedSet::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return SynchronizedCollection::ToArray(iid, objs);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::SynchronizedList, Collections::SynchronizedCollection, IList);

ECode Collections::SynchronizedList::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if ((IList*)this == IList::Probe(obj)) {
        result = true;
        return NOERROR;
    }
    AutoLock lock(mMutex);
    // The answer is the wrapped list's own: it is asked through its virtual
    // Equals so that what it refuses - a walk behind it changed, say - comes
    // out of here, rather than the refusal being swallowed into a "no" by the
    // static helper (B198).
    AutoPtr<IObject> inner = IObject::Probe(mList);
    if (nullptr == inner.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(inner->Equals(obj, result));
    return NOERROR;
}

ECode Collections::SynchronizedList::GetHashCode(
    /* [out] */ Long& hash)
{
    AutoLock lock(mMutex);
    // Same delegation, same rule: what the wrapped list's own hash refuses
    // comes out of here (B198).
    AutoPtr<IObject> inner = IObject::Probe(mList);
    if (nullptr == inner.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(inner->GetHashCode(hash));
    return NOERROR;
}

ECode Collections::SynchronizedList::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& obj)
{
    AutoLock lock(mMutex);
    return mList->Get(index, obj);
}

ECode Collections::SynchronizedList::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj,
    /* [out] */ IInterface** prevObj)
{
    AutoLock lock(mMutex);
    return mList->Set(index, obj, prevObj);
}

ECode Collections::SynchronizedList::Add(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj)
{
    AutoLock lock(mMutex);
    return mList->Add(index, obj);
}

ECode Collections::SynchronizedList::Remove(
    /* [in] */ Integer index,
    /* [out] */ IInterface** obj)
{
    AutoLock lock(mMutex);
    return mList->Remove(index, obj);
}

ECode Collections::SynchronizedList::IndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    AutoLock lock(mMutex);
    return mList->IndexOf(obj, index);
}

ECode Collections::SynchronizedList::LastIndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    AutoLock lock(mMutex);
    return mList->LastIndexOf(obj, index);
}

ECode Collections::SynchronizedList::AddAll(
    /* [in] */ Integer index,
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    AutoLock lock(mMutex);
    return mList->AddAll(index, c, result);
}

ECode Collections::SynchronizedList::GetListIterator(
    /* [out] */ AutoPtr<IListIterator>& it)
{
    // Must be manually synched by user
    return mList->GetListIterator(it);
}

ECode Collections::SynchronizedList::GetListIterator(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IListIterator>& it)
{
    // Must be manually synched by user
    return mList->GetListIterator(index, it);
}

ECode Collections::SynchronizedList::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& subList)
{
    // The lock every other method of this wrapper takes: locking this
    // object instead is locking something nobody else ever asks for,
    // and the list is then read while another thread writes it.
    AutoLock lock(mMutex);

    AutoPtr<IList> list;
    FAIL_RETURN(mList->SubList(fromIndex, toIndex, list));
    subList = new SynchronizedList(list, mMutex);
    return NOERROR;
}

ECode Collections::SynchronizedList::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::Add(obj, changed);
}

ECode Collections::SynchronizedList::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::AddAll(c, changed);
}

ECode Collections::SynchronizedList::Clear()
{
    return SynchronizedCollection::Clear();
}

ECode Collections::SynchronizedList::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return SynchronizedCollection::Contains(obj, result);
}

ECode Collections::SynchronizedList::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return SynchronizedCollection::ContainsAll(c, result);
}

ECode Collections::SynchronizedList::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return SynchronizedCollection::GetIterator(it);
}

ECode Collections::SynchronizedList::GetSize(
    /* [out] */ Integer& size)
{
    return SynchronizedCollection::GetSize(size);
}

ECode Collections::SynchronizedList::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return SynchronizedCollection::IsEmpty(empty);
}

ECode Collections::SynchronizedList::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::Remove(obj, changed);
}

ECode Collections::SynchronizedList::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::RemoveAll(c, changed);
}

ECode Collections::SynchronizedList::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return SynchronizedCollection::RetainAll(c, changed);
}

ECode Collections::SynchronizedList::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return SynchronizedCollection::ToArray(objs);
}

ECode Collections::SynchronizedList::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return SynchronizedCollection::ToArray(iid, objs);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::SynchronizedRandomAccessList, Collections::SynchronizedList,
                      IRandomAccess);

ECode Collections::SynchronizedRandomAccessList::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& subList)
{
    // See SynchronizedList::SubList: the lock is the one the wrapper
    // was made with, not this object.
    AutoLock lock(mMutex);

    AutoPtr<IList> list;
    FAIL_RETURN(mList->SubList(fromIndex, toIndex, list));
    subList = new SynchronizedRandomAccessList(list, mMutex);
    return NOERROR;
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(Collections::EmptyIterator, LightRefBase, IIterator);

ECode Collections::EmptyIterator::HasNext(
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Collections::EmptyIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    return E_NO_SUCH_ELEMENT_EXCEPTION;
}

ECode Collections::EmptyIterator::Remove()
{
    return E_ILLEGAL_STATE_EXCEPTION;
}

AutoPtr<IIterator> Collections::EmptyIterator::Get_EMPTY_ITERATOR()
{
    static AutoPtr<IIterator> EMPTY_ITERATOR = new EmptyIterator();
    return EMPTY_ITERATOR;
}

//-----------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(Collections::EmptyEnumeration, LightRefBase, IEnumeration);

ECode Collections::EmptyEnumeration::HasMoreElements(
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Collections::EmptyEnumeration::NextElement(
    /* [out] */ AutoPtr<IInterface>& object)
{
    return E_NO_SUCH_ELEMENT_EXCEPTION;
}

AutoPtr<IEnumeration> Collections::EmptyEnumeration::Get_EMPTY_ENUMERATION()
{
    static AutoPtr<IEnumeration> EMPTY_ENUMERATION = new EmptyEnumeration();
    return EMPTY_ENUMERATION;
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(Collections::EmptyListIterator, EmptyIterator, IListIterator);

ECode Collections::EmptyListIterator::HasPrevious(
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Collections::EmptyListIterator::Previous(
    /* [out] */ AutoPtr<IInterface>& object)
{
    return E_NO_SUCH_ELEMENT_EXCEPTION;
}

ECode Collections::EmptyListIterator::GetNextIndex(
    /* [out] */ Integer& index)
{
    index = 0;
    return NOERROR;
}

ECode Collections::EmptyListIterator::GetPreviousIndex(
    /* [out] */ Integer& index)
{
    index = -1;
    return NOERROR;
}

ECode Collections::EmptyListIterator::Set(
    /* [in] */ IInterface* object)
{
    return E_ILLEGAL_STATE_EXCEPTION;
}

ECode Collections::EmptyListIterator::Add(
    /* [in] */ IInterface* object)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Collections::EmptyListIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    return EmptyIterator::Next(object);
}

ECode Collections::EmptyListIterator::HasNext(
    /* [out] */ Boolean& result)
{
    return EmptyIterator::HasNext(result);
}

ECode Collections::EmptyListIterator::Remove()
{
    return EmptyIterator::Remove();
}

AutoPtr<IListIterator> Collections::EmptyListIterator::Get_EMPTY_ITERATOR()
{
    static AutoPtr<IListIterator> EMPTY_ITERATOR = new EmptyListIterator();
    return EMPTY_ITERATOR;
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::EmptySet, AbstractSet, ISerializable);

ECode Collections::EmptySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = GetEmptyIterator();
    return NOERROR;
}

ECode Collections::EmptySet::GetSize(
    /* [out] */ Integer& size)
{
    size = 0;
    return NOERROR;
}

ECode Collections::EmptySet::IsEmpty(
    /* [out] */ Boolean& empty)
{
    empty = true;
    return NOERROR;
}

ECode Collections::EmptySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Collections::EmptySet::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return c->IsEmpty(result);
}

ECode Collections::EmptySet::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    *objs = new Array<IInterface*>(Array<IInterface*>(0));
    return NOERROR;
}

ECode Collections::EmptySet::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    *objs = new Array<IInterface*>(Array<IInterface*>(0));
    return NOERROR;
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_2(Collections::EmptyList, AbstractList, IRandomAccess, ISerializable);

ECode Collections::EmptyList::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new EmptyIterator();
    return NOERROR;
}

ECode Collections::EmptyList::GetListIterator(
    /* [out] */ AutoPtr<IListIterator>& it)
{
    it = new EmptyListIterator();
    return NOERROR;
}

ECode Collections::EmptyList::GetSize(
    /* [out] */ Integer& size)
{
    size = 0;
    return NOERROR;
}

ECode Collections::EmptyList::IsEmpty(
    /* [out] */ Boolean& empty)
{
    empty = true;
    return NOERROR;
}

ECode Collections::EmptyList::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Collections::EmptyList::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return c->IsEmpty(result);
}

ECode Collections::EmptyList::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    *objs = new Array<IInterface*>(Array<IInterface*>(0));
    return NOERROR;
}

ECode Collections::EmptyList::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    *objs = new Array<IInterface*>(Array<IInterface*>(0));
    return NOERROR;
}

ECode Collections::EmptyList::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& obj)
{
    return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
}

ECode Collections::EmptyList::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IList* other = IList::Probe(obj);
    if (nullptr == other) {
        result = false;
        return NOERROR;
    }
    return other->IsEmpty(result);
}

ECode Collections::EmptyList::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = 1;
    return NOERROR;
}

ECode Collections::EmptyList::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    return AbstractCollection::AddAll(c, result);
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::EmptyMap, AbstractMap, ISerializable);

ECode Collections::EmptyMap::GetSize(
    /* [out] */ Integer& size)
{
    size = 0;
    return NOERROR;
}

ECode Collections::EmptyMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    result = true;
    return NOERROR;
}

ECode Collections::EmptyMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Collections::EmptyMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Collections::EmptyMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = nullptr;
    return NOERROR;
}

ECode Collections::EmptyMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    keys = GetEmptySet();
    return NOERROR;
}

ECode Collections::EmptyMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    values = GetEmptySet();
    return NOERROR;
}

ECode Collections::EmptyMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    entries = GetEmptySet();
    return NOERROR;
}

ECode Collections::EmptyMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IMap* other = IMap::Probe(obj);
    if (nullptr == other) {
        result = false;
        return NOERROR;
    }
    return other->IsEmpty(result);
}

ECode Collections::EmptyMap::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = 0;
    return NOERROR;
}

ECode Collections::EmptyMap::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::ReverseComparator, Object, IComparator);

ECode Collections::ReverseComparator::Compare(
    /* [in] */ IInterface* c1,
    /* [in] */ IInterface* c2,
    /* [out] */ Integer& cmp)
{
    /**
     * What this one answers with is always the second thing turned round and
     * asked of the first - asked, that is, of the Comparable the second is
     * supposed to be. Nothing checks that it is one, and nothing needs to: a
     * tree ordered naturally is never asked whether its keys can compare
     * themselves, so the descending view of such a tree answers with this
     * comparator and hands it to whoever asks for it.
     *
     * The two things a Comparable cannot be asked of have to be answered
     * here, then: what there is nothing of, and what cannot compare itself
     * with another. It used to go through whatever Probe answered with.
     */
    if (nullptr == c2) {
        return E_NULL_POINTER_EXCEPTION;
    }
    IComparable* comparable = IComparable::Probe(c2);
    if (nullptr == comparable) {
        Logger::E("Collections", "Cannot cast %s to Comparable.",
                  Object::GetCoclassName(c2).string());
        return E_CLASS_CAST_EXCEPTION;
    }
    return comparable->CompareTo(c1, cmp);
}

ECode Collections::ReverseComparator::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& isEqual)
{
    isEqual = ((IComparator*)this == IComparator::Probe(obj));
    return NOERROR;
}

AutoPtr<Collections::ReverseComparator> Collections::ReverseComparator::GetREVERSE_ORDER()
{
    static const AutoPtr<ReverseComparator> REVERSE_ORDER = new ReverseComparator();
    return REVERSE_ORDER;
}

//----------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Collections::ReverseComparator2, Object, IComparator);

ECode Collections::ReverseComparator2::Compare(
    /* [in] */ IInterface* c1,
    /* [in] */ IInterface* c2,
    /* [out] */ Integer& cmp)
{
    return mCmp->Compare(c2, c1, cmp);
}

ECode Collections::ReverseComparator2::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& isEqual)
{
    // java/lang/Object.java:162: equals(null) is false, not a crash.
    if (nullptr == obj) {
        isEqual = false;
        return NOERROR;
    }
    if (nullptr == obj->Probe(IID_ReverseComparator2)) {
        isEqual = false;
        return NOERROR;
    }
    ReverseComparator2* other = (ReverseComparator2*)IComparator::Probe(obj);
    if (other != this) {
        isEqual = false;
        return NOERROR;
    }
    isEqual = Object::Equals(mCmp, other->mCmp);
    return NOERROR;
}

ECode Collections::ReverseComparator2::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = Object::GetHashCode(mCmp) ^ IInteger::MIN_VALUE;
    return NOERROR;
}

}  // namespace util
}  // namespace como
