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

#include "como/util/IdentityHashMap.h"
#include "como.util.ISet.h"
#include <comoobj.h>
#include <cstdint>
#include <utility>

using como::core::E_NULL_POINTER_EXCEPTION;
using como::E_UNSUPPORTED_OPERATION_EXCEPTION;

using como::E_OUT_OF_MEMORY_ERROR;

namespace como {
namespace util {

namespace {

/**
 * What a key that is null is kept as.
 *
 * An empty place of the table is a null itself, so a null key needs something
 * else to stand for it - java keeps a stand-in of its own (NULL_KEY) for the
 * same reason, and its table has one null too. The stand-in is one object for
 * the whole process, so that two maps that both hold a null key are hashed the
 * same way; what tells it from every key a caller can give is where it lives,
 * which is what the table compares as well.
 */
IInterface* TheNullKey()
{
    static AutoPtr<IObject> standIn = new Object();
    return standIn.Get();
}

/**
 * Closes the run a removal left behind: the pairs that stood after the taken
 * place and belong at or before it are moved back, so that a later probe finds
 * them where it looks.
 */
void CloseRun(
    /* [in] */ Array<IInterface*>& table,
    /* [in] */ Integer place)
{
    Integer places = table.GetLength();
    Integer mask = places - 2;
    Integer hole = place;
    Integer at = (place + 2) & mask;
    while (true) {
        IInterface* key = table[at];
        if (key == nullptr) {
            return;
        }
        Integer ideal = (IdentityHashMap::HashOf(key) & mask) & ~1;
        // Whether the pair at `at` would have been found before the hole: if
        // so it can go into the hole, and the hole moves where it stood.
        Boolean before = (hole <= at)
                ? (hole < ideal && ideal <= at)
                : (hole < ideal || ideal <= at);
        if (!before) {
            table.Set(hole, key);
            table.Set(hole + 1, table[at + 1]);
            table.Set(at, (IInterface*)nullptr);
            table.Set(at + 1, (IInterface*)nullptr);
            hole = at;
        }
        at = (at + 2) & mask;
    }
}

}  // namespace

//-------------------------------------------------------------------------
// The pair as the map holds it.
//-------------------------------------------------------------------------

IdentityHashMap::AnEntry::AnEntry(
    /* [in] */ IdentityHashMap* owner,
    /* [in] */ Integer place)
    : mOwner(owner)
    , mPlace(place)
{}

COMO_INTERFACE_IMPL_1(IdentityHashMap::AnEntry, Object, IMapEntry);

ECode IdentityHashMap::AnEntry::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = false;
    if (obj == (IInterface*)(IMapEntry*)this) {
        result = true;
        return NOERROR;
    }
    AutoPtr<IMapEntry> other = IMapEntry::Probe(obj);
    if (other == nullptr) {
        return NOERROR;
    }
    AutoPtr<IInterface> otherKey, otherValue;
    FAIL_RETURN(other->GetKey(otherKey));
    FAIL_RETURN(other->GetValue(otherValue));
    // A pair is the same pair when both halves are the same objects, which is
    // what this map is about.
    result = (otherKey.Get() == mOwner->KeyAt(mPlace)) &&
            (otherValue.Get() == mOwner->ValueAt(mPlace));
    return NOERROR;
}

ECode IdentityHashMap::AnEntry::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = (Long)(IdentityHashMap::HashOf(mOwner->KeyAt(mPlace)) ^
            IdentityHashMap::HashOf(mOwner->ValueAt(mPlace)));
    return NOERROR;
}

ECode IdentityHashMap::AnEntry::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    key = mOwner->KeyAt(mPlace);
    return NOERROR;
}

ECode IdentityHashMap::AnEntry::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = mOwner->ValueAt(mPlace);
    return NOERROR;
}

ECode IdentityHashMap::AnEntry::SetValue(
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    mOwner->SetValueAt(mPlace, value, prevValue);
    return NOERROR;
}

//-------------------------------------------------------------------------
// The walk over the pairs.
//-------------------------------------------------------------------------

IdentityHashMap::AnEntryIterator::AnEntryIterator(
    /* [in] */ IdentityHashMap* owner)
    : mOwner(owner)
{}

COMO_INTERFACE_IMPL_1(IdentityHashMap::AnEntryIterator, Object, IIterator);

ECode IdentityHashMap::AnEntryIterator::HasNext(
    /* [out] */ Boolean& result)
{
    Integer places = mOwner->PlaceCount();
    Integer at = mWhere;
    while (at < places && !mOwner->StandsAt(at)) {
        at += 2;
    }
    result = (at < places);
    return NOERROR;
}

ECode IdentityHashMap::AnEntryIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    object = nullptr;
    Integer places = mOwner->PlaceCount();
    while (mWhere < places && !mOwner->StandsAt(mWhere)) {
        mWhere += 2;
    }
    if (mWhere >= places) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mLast = mWhere;
    object = (IInterface*)(IMapEntry*)new IdentityHashMap::AnEntry(mOwner, mWhere);
    mWhere += 2;
    return NOERROR;
}

ECode IdentityHashMap::AnEntryIterator::Remove()
{
    if (mLast < 0) {
        // A walk that has not answered anything has nothing to take out, which
        // is what java answers as well.
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    if (!mOwner->StandsAt(mLast)) {
        mLast = -1;
        return NOERROR;
    }
    // A key that answers null is a key as well: taking it out goes through the
    // same stand-in the map keeps it as.
    IInterface* key = mOwner->KeyAt(mLast);
    FAIL_RETURN(mOwner->Remove(key));
    mLast = -1;
    return NOERROR;
}

//-------------------------------------------------------------------------
// The pairs as a set.
//-------------------------------------------------------------------------

IdentityHashMap::AnEntrySet::AnEntrySet(
    /* [in] */ IdentityHashMap* owner)
    : mOwner(owner)
{}

COMO_INTERFACE_IMPL_2(IdentityHashMap::AnEntrySet, Object, ISet, ICollection);

ECode IdentityHashMap::AnEntrySet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    // The pairs of a map are the map's own: what is put in goes in through the
    // map, not through its view.
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode IdentityHashMap::AnEntrySet::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* modified)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode IdentityHashMap::AnEntrySet::Clear()
{
    return mOwner->Clear();
}

ECode IdentityHashMap::AnEntrySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = false;
    AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
    if (entry == nullptr) {
        return NOERROR;
    }
    AutoPtr<IInterface> key, value;
    FAIL_RETURN(entry->GetKey(key));
    FAIL_RETURN(entry->GetValue(value));
    AutoPtr<IInterface> held;
    FAIL_RETURN(mOwner->Get(key.Get(), held));
    result = (held.Get() == value.Get()) && (mOwner->PlaceOf(key.Get()) >= 0);
    return NOERROR;
}

ECode IdentityHashMap::AnEntrySet::ContainsAll(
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
        AutoPtr<IInterface> one;
        FAIL_RETURN(it->Next(one));
        Boolean there = false;
        FAIL_RETURN(Contains(one.Get(), there));
        if (!there) {
            return NOERROR;
        }
    }
    result = true;
    return NOERROR;
}

ECode IdentityHashMap::AnEntrySet::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = (obj == (IInterface*)(ISet*)this);
    if (result) {
        return NOERROR;
    }
    AutoPtr<ICollection> other = ICollection::Probe(obj);
    if (other == nullptr) {
        return NOERROR;
    }
    Integer mine = 0, theirs = 0;
    FAIL_RETURN(GetSize(mine));
    FAIL_RETURN(other->GetSize(theirs));
    if (mine != theirs) {
        return NOERROR;
    }
    return ContainsAll(other.Get(), result);
}

ECode IdentityHashMap::AnEntrySet::GetHashCode(
    /* [out] */ Long& hash)
{
    // The sum is the map's own, which is what java answers for the set of its
    // pairs as well.
    return mOwner->GetHashCode(hash);
}

ECode IdentityHashMap::AnEntrySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new IdentityHashMap::AnEntryIterator(mOwner);
    return NOERROR;
}

ECode IdentityHashMap::AnEntrySet::GetSize(
    /* [out] */ Integer& size)
{
    return mOwner->GetSize(size);
}

ECode IdentityHashMap::AnEntrySet::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mOwner->IsEmpty(empty);
}

ECode IdentityHashMap::AnEntrySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    Boolean there = false;
    FAIL_RETURN(Contains(obj, there));
    if (!there) {
        if (modified != nullptr) {
            *modified = false;
        }
        return NOERROR;
    }
    AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
    AutoPtr<IInterface> key;
    FAIL_RETURN(entry->GetKey(key));
    AutoPtr<IInterface> taken;
    FAIL_RETURN(mOwner->Remove(key.Get(), (IInterface**)&taken));
    if (modified != nullptr) {
        *modified = true;
    }
    return NOERROR;
}

ECode IdentityHashMap::AnEntrySet::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* modified)
{
    Boolean any = false, one = false;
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
    if (modified != nullptr) {
        *modified = any;
    }
    return NOERROR;
}

ECode IdentityHashMap::AnEntrySet::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* modified)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Array<IInterface*>* all = nullptr;
    FAIL_RETURN(ToArray(&all));
    Boolean any = false, one = false;
    Integer count = (all == nullptr) ? 0 : all->GetLength();
    for (Integer i = 0; i < count; i++) {
        Boolean there = false;
        FAIL_RETURN(c->Contains((*all)[i], there));
        if (!there) {
            FAIL_RETURN(Remove((*all)[i], &one));
            any = any || one;
        }
    }
    delete all;
    if (modified != nullptr) {
        *modified = any;
    }
    return NOERROR;
}

ECode IdentityHashMap::AnEntrySet::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);
    Integer size = 0;
    FAIL_RETURN(GetSize(size));
    Array<IInterface*> all(size);
    if (all.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    AutoPtr<IIterator> it;
    FAIL_RETURN(GetIterator(it));
    Integer at = 0;
    Boolean hasNext = false;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> one;
        FAIL_RETURN(it->Next(one));
        all.Set(at, one.Get());
        at++;
    }
    *objs = new Array<IInterface*>(all);
    return NOERROR;
}

ECode IdentityHashMap::AnEntrySet::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return ToArray(objs);
}

//-------------------------------------------------------------------------
// The map itself.
//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(IdentityHashMap, AbstractMap, IMap);

IdentityHashMap::IdentityHashMap()
{
    // Sixteen pairs to begin with, as java's own table has.
    mTable = Array<IInterface*>(32);
}

Integer IdentityHashMap::HashOf(
    /* [in] */ IInterface* key)
{
    // Where the object lives is what tells one from another here: two objects
    // that are equal to each other still live in two places.
    uintptr_t where = (uintptr_t)key;
    return (Integer)((where >> 3) ^ (where >> 11));
}

Integer IdentityHashMap::PlaceOf(
    /* [in] */ IInterface* key)
{
    IInterface* stored = KeyAsStored(key);
    Integer places = mTable.GetLength();
    if (0 == places) {
        return -1;
    }
    Integer mask = places - 2;
    Integer at = (HashOf(stored) & mask) & ~1;
    while (true) {
        IInterface* standing = mTable[at];
        if (standing == stored) {
            return at;
        }
        if (standing == nullptr) {
            return -1;
        }
        at = (at + 2) & mask;
    }
}

Boolean IdentityHashMap::StandsAt(
    /* [in] */ Integer place)
{
    return (place >= 0) && (place < mTable.GetLength()) &&
                                            (mTable[place] != nullptr);
}

IInterface* IdentityHashMap::KeyAsStored(
    /* [in] */ IInterface* key)
{
    return (nullptr == key) ? TheNullKey() : key;
}

IInterface* IdentityHashMap::KeyAsAnswered(
    /* [in] */ IInterface* stored)
{
    return (stored == TheNullKey()) ? nullptr : stored;
}

IInterface* IdentityHashMap::KeyAt(
    /* [in] */ Integer place)
{
    if (place < 0 || place >= mTable.GetLength()) {
        return nullptr;
    }
    return KeyAsAnswered(mTable[place]);
}

IInterface* IdentityHashMap::ValueAt(
    /* [in] */ Integer place)
{
    if (place < 0 || place + 1 >= mTable.GetLength()) {
        return nullptr;
    }
    return mTable[place + 1];
}

void IdentityHashMap::SetValueAt(
    /* [in] */ Integer place,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (place < 0 || place + 1 >= mTable.GetLength()) {
        return;
    }
    if (prevValue != nullptr) {
        // What is handed over is a reference of its own: the slot it stood in
        // is about to let go of it.
        *prevValue = mTable[place + 1];
        REFCOUNT_ADD(*prevValue);
    }
    mTable.Set(place + 1, value);
}

Integer IdentityHashMap::PlaceCount()
{
    return mTable.GetLength();
}

ECode IdentityHashMap::MakeRoom()
{
    Integer places = mTable.GetLength();
    // Two thirds full is when java makes room as well.
    if (mCount * 3 < places) {
        return NOERROR;
    }
    Array<IInterface*> bigger(places * 2);
    if (bigger.IsNull()) {
        // What cannot be made room for is not written into: the map stands as
        // it was and says why.
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer mask = places * 2 - 2;
    for (Integer i = 0; i < places; i += 2) {
        IInterface* key = mTable[i];
        if (key == nullptr) {
            continue;
        }
        Integer at = (HashOf(key) & mask) & ~1;
        while (bigger[at] != nullptr) {
            at = (at + 2) & mask;
        }
        bigger.Set(at, key);
        bigger.Set(at + 1, mTable[i + 1]);
    }
    // Taken over by move and not by copy: an array of handles is not a
    // counted payload, and copying it would leave two arrays letting go of
    // the same places.
    mTable = std::move(bigger);
    return NOERROR;
}

ECode IdentityHashMap::GetSize(
    /* [out] */ Integer& size)
{
    size = mCount;
    return NOERROR;
}

ECode IdentityHashMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    result = (0 == mCount);
    return NOERROR;
}

ECode IdentityHashMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    result = (PlaceOf(key) >= 0);
    return NOERROR;
}

ECode IdentityHashMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    result = false;
    for (Integer i = 0; i < mTable.GetLength(); i += 2) {
        if (mTable[i] != nullptr && mTable[i + 1] == value) {
            result = true;
            return NOERROR;
        }
    }
    return NOERROR;
}

ECode IdentityHashMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = nullptr;
    Integer place = PlaceOf(key);
    if (place < 0) {
        // What is not there answers nothing: for this map a key that is only
        // equal to the one put in is not the one put in.
        return NOERROR;
    }
    value = mTable[place + 1];
    return NOERROR;
}

ECode IdentityHashMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    Integer place = PlaceOf(key);
    if (place >= 0) {
        SetValueAt(place, value, prevValue);
        return NOERROR;
    }
    FAIL_RETURN(MakeRoom());
    Integer places = mTable.GetLength();
    Integer mask = places - 2;
    IInterface* stored = KeyAsStored(key);
    Integer at = (HashOf(stored) & mask) & ~1;
    while (mTable[at] != nullptr) {
        at = (at + 2) & mask;
    }
    mTable.Set(at, stored);
    mTable.Set(at + 1, value);
    mCount++;
    if (prevValue != nullptr) {
        *prevValue = nullptr;
    }
    return NOERROR;
}

ECode IdentityHashMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    Integer place = PlaceOf(key);
    if (place < 0) {
        if (prevValue != nullptr) {
            *prevValue = nullptr;
        }
        return NOERROR;
    }
    if (prevValue != nullptr) {
        *prevValue = mTable[place + 1];
        REFCOUNT_ADD(*prevValue);
    }
    mTable.Set(place, (IInterface*)nullptr);
    mTable.Set(place + 1, (IInterface*)nullptr);
    mCount--;
    // What stood after it has to be found again: a run of taken places would
    // hide it from the same probe.
    CloseRun(mTable, place);
    return NOERROR;
}

ECode IdentityHashMap::Clear()
{
    mTable = Array<IInterface*>(32);
    mCount = 0;
    return NOERROR;
}

ECode IdentityHashMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    entries = (ISet*)new AnEntrySet(this);
    return NOERROR;
}

ECode IdentityHashMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = false;
    if (obj == (IInterface*)(IMap*)this) {
        result = true;
        return NOERROR;
    }
    AutoPtr<IMap> other = IMap::Probe(obj);
    if (other == nullptr) {
        return NOERROR;
    }
    Integer theirs = 0;
    FAIL_RETURN(other->GetSize(theirs));
    if (theirs != mCount) {
        return NOERROR;
    }
    // Two maps of this kind are the same when every pair of one is a pair of
    // the other, key and value alike by identity.
    for (Integer i = 0; i < mTable.GetLength(); i += 2) {
        IInterface* key = mTable[i];
        if (key == nullptr) {
            continue;
        }
        AutoPtr<IInterface> value;
        FAIL_RETURN(other->Get(KeyAsAnswered(key), value));
        if (value.Get() != mTable[i + 1]) {
            return NOERROR;
        }
    }
    result = true;
    return NOERROR;
}

ECode IdentityHashMap::GetHashCode(
    /* [out] */ Long& hash)
{
    // What java sums: for every pair, the identity hash of the key through the
    // one of the value.
    Integer sum = 0;
    for (Integer i = 0; i < mTable.GetLength(); i += 2) {
        if (mTable[i] == nullptr) {
            continue;
        }
        // The key is hashed as it is answered: a null key is a zero to java,
        // and the stand-in it is kept as is not a key of this map.
        sum += HashOf(KeyAsAnswered(mTable[i])) ^ HashOf(mTable[i + 1]);
    }
    hash = (Long)sum;
    return NOERROR;
}

}  // namespace util
}  // namespace como
