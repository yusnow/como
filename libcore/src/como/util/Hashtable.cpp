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
#include "como/core/CStringBuilder.h"
#include "como/core/Math.h"
#include "como/util/Collections.h"
#include "como/util/Hashtable.h"
#include <como/util/ElementEquals.h>
#include "como.core.IStringBuilder.h"
#include "como.util.ISet.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::CStringBuilder;
using como::core::IID_ICloneable;
using como::core::IID_IStringBuilder;
using como::core::IStringBuilder;
using como::core::Math;
using como::io::IID_ISerializable;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_5(Hashtable, SyncObject, IHashtable, IDictionary, IMap, ICloneable,
                      ISerializable);

static ECode HashtableHash(
    /* [in] */ IInterface* key,
    /* [out] */ Integer& hash)
{
    // java's Hashtable.hash(key) asks key.hashCode(); a refusal travels out
    // of put/get/remove/containsKey instead of being swallowed into a wrong
    // bucket (B233).
    Long raw = 0;
    FAIL_RETURN(como::util::ElementHashCode(key, raw));
    hash = static_cast<Integer>(raw);
    return NOERROR;
}

ECode Hashtable::Constructor()
{
    return Constructor(11, 0.75);
}

ECode Hashtable::Constructor(
    /* [in] */ Integer initialCapacity)
{
    return Constructor(initialCapacity, 0.75);
}

ECode Hashtable::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Float loadFactor)
{
    if (initialCapacity < 0) {
        Logger::E("Hashtable", "Illegal Capacity: %d", initialCapacity);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (loadFactor <= 0 || Math::IsNaN(loadFactor)) {
        Logger::E("Hashtable", "Illegal Load: %f", loadFactor);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (initialCapacity == 0) {
        initialCapacity = 1;
    }
    mLoadFactor = loadFactor;
    mTable = Array<HashtableEntry*>(initialCapacity);
    // changed: Ignore loadFactor when calculating threshold from initialCapacity
    // threshold = (int)Math.min(initialCapacity * loadFactor, MAX_ARRAY_SIZE + 1);
    mThreshold = (Integer)Math::Min(initialCapacity, MAX_ARRAY_SIZE + 1);
    return NOERROR;
}

ECode Hashtable::Constructor(
    /* [in] */ IMap* t)
{
    // A map that is not there is not a map to copy: asking how big it is
    // would be asking nothing, and what it holds would not be held here.
    if (nullptr == t) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    t->GetSize(size);
    FAIL_RETURN(Constructor(Math::Max(2 * size, 11), 0.75));
    return PutAll(t);
}

ECode Hashtable::GetSize(
    /* [out] */ Integer& size)
{
    AutoLock lock(this);
    size = mCount;
    return NOERROR;
}

ECode Hashtable::IsEmpty(
    /* [out] */ Boolean& result)
{
    AutoLock lock(this);
    result = mCount == 0;
    return NOERROR;
}

ECode Hashtable::GetKeys(
    /* [out] */ AutoPtr<IEnumeration>& keys)
{
    AutoLock lock(this);

    if (mCount == 0) {
        keys = Collections::GetEmptyEnumeration();
    } else {
        keys = new Enumerator(this, KEYS, false);
    }

    if (nullptr == keys)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode Hashtable::GetElements(
    /* [out] */ AutoPtr<IEnumeration>& elements)
{
    AutoLock lock(this);

    if (mCount == 0) {
        elements = Collections::GetEmptyEnumeration();
    } else {
        elements = new Enumerator(this, VALUES, false);
    }

    if (nullptr == elements)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode Hashtable::Contains(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    if (nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);

    for (Integer i = mTable.GetLength() - 1; i >= 0; i--) {
        for (HashtableEntry* e = mTable[i]; nullptr != e; e = e->mNext) {
            Boolean valueSame = false;
            FAIL_RETURN(ElementEquals(e->mValue, value, valueSame));
            if (valueSame) {
                result = true;
                return NOERROR;
            }
        }
    }
    result = false;
    return NOERROR;
}

ECode Hashtable::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    return Contains(value, result);
}

ECode Hashtable::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);

    Integer hash = 0;
    FAIL_RETURN(HashtableHash(key, hash));
    Integer index = (hash & 0x7FFFFFFF) % mTable.GetLength();
    for (HashtableEntry* e = mTable[index]; nullptr != e; e = e->mNext) {
        Boolean keySame = false;
        if (e->mHash == hash) {
            FAIL_RETURN(ElementEquals(e->mKey, key, keySame));
        }
        if (keySame) {
            result = true;
            return NOERROR;
        }
    }
    result = false;
    return NOERROR;
}

ECode Hashtable::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);

    Integer hash = 0;
    FAIL_RETURN(HashtableHash(key, hash));
    Integer index = (hash & 0x7FFFFFFF) % mTable.GetLength();
    for (HashtableEntry* e = mTable[index]; nullptr != e; e = e->mNext) {
        Boolean keySame = false;
        if (e->mHash == hash) {
            FAIL_RETURN(ElementEquals(e->mKey, key, keySame));
        }
        if (keySame) {
            value = e->mValue;
            return NOERROR;
        }
    }
    value = nullptr;
    return NOERROR;
}

void Hashtable::Rehash()
{
    Integer oldCapacity = mTable.GetLength();
    Array<HashtableEntry*> oldMap = mTable;

    // overflow-conscious code
    Integer newCapacity = (oldCapacity << 1) + 1;
    if (newCapacity - MAX_ARRAY_SIZE > 0) {
        if (oldCapacity == MAX_ARRAY_SIZE) {
            // Keep running with MAX_ARRAY_SIZE buckets
            return;
        }
        newCapacity = MAX_ARRAY_SIZE;
    }
    Array<HashtableEntry*> newMap = Array<HashtableEntry*>(newCapacity);
    if (newMap.IsNull()) {
        /**
         * There was not enough for the wider table, so the one that is here
         * stays: a table that cannot grow is still a table, and what is in
         * it is still in it. Putting the narrower one in its place would
         * have emptied it.
         */
        return;
    }

    mModCount++;
    mThreshold = (Integer)Math::Min(newCapacity * mLoadFactor, (Float)MAX_ARRAY_SIZE + 1);
    mTable = newMap;

    for (Integer i = oldCapacity - 1; i >= 0; i--) {
        // The pairs of a bin are moved one at a time, and the pair that
        // follows is held while the chain of the old bin is cut: the new
        // chain is built as the old one is walked, so a pair that has not
        // been moved yet is still held by the walk when its neighbour is
        // put in the new bin.
        AutoPtr<HashtableEntry> e = oldMap[i];
        while (nullptr != e) {
            AutoPtr<HashtableEntry> next = e->mNext;
            Integer index = (e->mHash & 0x7FFFFFFF) % newCapacity;
            e->mNext = newMap[index];
            newMap.Set(index, e);
            e = next;
        }
    }
}

ECode Hashtable::AddEntry(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ Integer index)
{
    mModCount++;

    if (mCount >= mThreshold) {
        // Rehash the table if the threshold is exceeded
        Rehash();

        FAIL_RETURN(HashtableHash(key, hash));
        index = (hash & 0x7FFFFFFF) % mTable.GetLength();
    }

    HashtableEntry* e = mTable[index];
    AutoPtr<HashtableEntry> entry = new HashtableEntry(hash, key, value, e);
    if (nullptr == entry)
        return E_OUT_OF_MEMORY_ERROR;

    mTable.Set(index, entry);
    mCount++;

    return NOERROR;
}

ECode Hashtable::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr == key || nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);

    // Makes sure the key is not already in the hashtable.
    Integer hash = 0;
    FAIL_RETURN(HashtableHash(key, hash));
    Integer index = (hash & 0x7FFFFFFF) % mTable.GetLength();
    HashtableEntry* entry = mTable[index];
    for (; nullptr != entry; entry = entry->mNext) {
        Boolean keySame = false;
        if (entry->mHash == hash) {
            FAIL_RETURN(ElementEquals(entry->mKey, key, keySame));
        }
        if (keySame) {
            if (nullptr != prevValue) {
                *prevValue = entry->mValue;
                REFCOUNT_ADD(*prevValue);
            }
            entry->mValue = value;
            return NOERROR;
        }
    }

    // The pair goes in, or it does not, and what is said back is which: a
    // key that was not put in is not in it, and the caller is told.
    FAIL_RETURN(AddEntry(hash, key, value, index));
    if (nullptr != prevValue)
        *prevValue = nullptr;

    return NOERROR;
}

ECode Hashtable::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);

    Integer hash = 0;
    FAIL_RETURN(HashtableHash(key, hash));
    Integer index = (hash & 0x7FFFFFFF) % mTable.GetLength();
    AutoPtr<HashtableEntry> e = mTable[index];
    for (HashtableEntry* prev = nullptr; nullptr != e; prev = e, e = e->mNext) {
        Boolean keySame = false;
        if (e->mHash == hash) {
            FAIL_RETURN(ElementEquals(e->mKey, key, keySame));
        }
        if (keySame) {
            mModCount++;
            if (nullptr != prev) {
                prev->mNext = e->mNext;
            } else {
                mTable.Set(index, e->mNext);
            }
            mCount--;
            if (nullptr != prevValue) {
                *prevValue = e->mValue;
                REFCOUNT_ADD(*prevValue);
            }
            e = nullptr;
            return NOERROR;
        }
    }
    if (nullptr != prevValue)
        *prevValue = nullptr;

    return NOERROR;
}

ECode Hashtable::PutAll(
    /* [in] */ IMap* m)
{
    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);

    AutoPtr<ISet> entries;
    FAIL_RETURN(m->GetEntrySet(entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(entries->GetIterator(it));
    Boolean hasNext;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> obj;
        FAIL_RETURN(it->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        if (nullptr == entry.Get()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<IInterface> key, value;
        FAIL_RETURN(entry->GetKey(key));
        FAIL_RETURN(entry->GetValue(value));

        FAIL_RETURN(Put(key, value));
    }

    return NOERROR;
}

ECode Hashtable::Clear()
{
    AutoLock lock(this);

    mModCount++;
    for (Integer index = mTable.GetLength() - 1; index >= 0; index--) {
        mTable.Set(index, nullptr);
    }
    mCount = 0;

    return NOERROR;
}

ECode Hashtable::CloneImpl(
    /* [out] */ IHashtable* newObj)
{
    AutoLock lock(this);

    Hashtable* t = (Hashtable*)newObj;

    t->mCount = mCount;
    t->mThreshold = mThreshold;
    t->mLoadFactor = mLoadFactor;

    t->mTable = Array<HashtableEntry*>(mTable.GetLength());
    for (Integer i = mTable.GetLength() - 1; i >= 0; i--) {
        if (nullptr != mTable[i]) {
            t->mTable.Set(i, mTable[i]->Clone());
        }
    }
    return NOERROR;
}

ECode Hashtable::ToString(
    /* [out] */ String& str)
{
    AutoLock lock(this);

    Integer max;
    FAIL_RETURN(GetSize(max));
    max = max - 1;
    if (max == -1) {
        str = "{}";
        return NOERROR;
    }

    AutoPtr<IStringBuilder> sb;
    FAIL_RETURN(CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb));

    AutoPtr<ISet> entries;
    FAIL_RETURN(GetEntrySet(entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(entries->GetIterator(it));

    // The braces and the mark between a key and its value are characters:
    // given as they are written here, they would be widened to the numbers
    // they stand for and written out as those instead.
    FAIL_RETURN(sb->Append((Char)'{'));
    for (Integer i = 0;; i++) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
        if (nullptr == entry.Get()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<IInterface> key, value;
        FAIL_RETURN(entry->GetKey(key));
        FAIL_RETURN(entry->GetValue(value));
        // java asks key == this here, and StringBuilder.append(Object) asks
        // the object's own ToString: both a refusal from it and a refusal
        // from the builder must travel out (B220, B223).
        if (IInterface::Equals(key, (IHashtable*)this)) {
            FAIL_RETURN(sb->Append(String("(this Map)")));
        }
        else {
            FAIL_RETURN(sb->Append(key.Get()));
        }
        FAIL_RETURN(sb->Append((Char)'='));
        if (IInterface::Equals(value, (IHashtable*)this)) {
            FAIL_RETURN(sb->Append(String("(this Map)")));
        }
        else {
            FAIL_RETURN(sb->Append(value.Get()));
        }

        if (i == max) {
            FAIL_RETURN(sb->Append((Char)'}'));
            return sb->ToString(str);
        }
        FAIL_RETURN(sb->Append(String(", ")));
    }

    return NOERROR;
}

ECode Hashtable::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    /**
     * The view is made once and kept weakly (see HashMap::GetKeySet).
     *
     * What is kept is the synchronised wrapper, because that is what the
     * caller is answered; the wrapper holds the view, the view holds this
     * table, and this table holds neither of them except by a count of its
     * own that does not keep them alive.
     */
    AutoPtr<IWeakReference> wr = mKeySetView;
    if (nullptr != wr) {
        AutoPtr<ISet> kept;
        wr->Resolve(IID_ISet, (IInterface**)&kept);
        if (nullptr != kept) {
            keys = kept;
            return NOERROR;
        }
    }

    AutoPtr<ISet> view = Collections::CreateSynchronizedSet(new KeySet(this), this);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe(view);
    if (nullptr != source) {
        source->GetWeakReference(mKeySetView);
    }
    keys = view;

    return NOERROR;
}

ECode Hashtable::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    // Kept weakly, for the reason GetKeySet gives.
    AutoPtr<IWeakReference> wr = mEntrySetView;
    if (nullptr != wr) {
        AutoPtr<ISet> kept;
        wr->Resolve(IID_ISet, (IInterface**)&kept);
        if (nullptr != kept) {
            entries = kept;
            return NOERROR;
        }
    }

    AutoPtr<ISet> view = Collections::CreateSynchronizedSet(new EntrySet(this), this);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe(view);
    if (nullptr != source) {
        source->GetWeakReference(mEntrySetView);
    }
    entries = view;

    return NOERROR;
}

ECode Hashtable::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    // Kept weakly, for the reason GetKeySet gives.
    AutoPtr<IWeakReference> wr = mValuesView;
    if (nullptr != wr) {
        AutoPtr<ICollection> kept;
        wr->Resolve(IID_ICollection, (IInterface**)&kept);
        if (nullptr != kept) {
            values = kept;
            return NOERROR;
        }
    }

    AutoPtr<ICollection> view = Collections::CreateSynchronizedCollection(
            new ValueCollection(this), this);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe(view);
    if (nullptr != source) {
        source->GetWeakReference(mValuesView);
    }
    values = view;

    return NOERROR;
}

ECode Hashtable::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    AutoLock lock(this);

    if (IInterface::Equals(obj, (IHashtable*)this)) {
        result = true;
        return NOERROR;
    }

    if (nullptr == IMap::Probe(obj)) {
        result = false;
        return NOERROR;
    }
    IMap* t = IMap::Probe(obj);
    Integer othSize, thisSize;
    FAIL_RETURN(t->GetSize(othSize));
    FAIL_RETURN(GetSize(thisSize));
    if (othSize != thisSize) {
        result = false;
        return NOERROR;
    }

    AutoPtr<ISet> entries;
    GetEntrySet(entries);
    AutoPtr<IIterator> it;
    FAIL_RETURN(entries->GetIterator(it));
    Boolean hasNext;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> o;
        FAIL_RETURN(it->Next(o));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(o);
        if (nullptr == entry.Get()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<IInterface> key, value;
        FAIL_RETURN(entry->GetKey(key));
        FAIL_RETURN(entry->GetValue(value));
        Boolean valueSame = false;
        if (nullptr == value) {
            AutoPtr<IInterface> v1;
            Boolean contains;
            FAIL_RETURN(t->Get(key, v1));
            FAIL_RETURN(t->ContainsKey(key, contains));
            if ((nullptr != v1) || (!contains)) {
                result = false;
                return NOERROR;
            }
        } else {
            AutoPtr<IInterface> v1;
            FAIL_RETURN(t->Get(key, v1));
            FAIL_RETURN(ElementEquals(value, v1, valueSame));
            if (!valueSame) {
                result = false;
                return NOERROR;
            }
        }
    }

    result = true;
    return NOERROR;
}

ECode Hashtable::GetHashCode(
    /* [out] */ Long& hash)
{
    /*
     * This code detects the recursion caused by computing the hash code
     * of a self-referential hash table and prevents the stack overflow
     * that would otherwise result.  This allows certain 1.1-era
     * applets with self-referential hash tables to work.  This code
     * abuses the loadFactor field to do double-duty as a hashCode
     * in progress flag, so as not to worsen the space performance.
     * A negative load factor indicates that hash code computation is
     * in progress.
     */
    AutoLock lock(this);
    hash = 0;
    if (mCount == 0 || mLoadFactor < 0) {
        return NOERROR;
    }

    mLoadFactor = -mLoadFactor;  // Mark hashCode computation in progress
    for (Integer i = 0; i < mTable.GetLength(); i++) {
        HashtableEntry* entry = mTable[i];
        while (nullptr != entry) {
            Long eh;
            entry->GetHashCode(eh);
            hash += eh;
            entry = entry->mNext;
        }
    }

    mLoadFactor = -mLoadFactor;  // Mark hashCode computation complete

    return NOERROR;
}

ECode Hashtable::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    /**
     * A key that is not there is not a key this table holds: Put, Get,
     * Remove and ContainsKey all say so about a key of nothing, and this one
     * is asked about a key as well - it is asked whether there is none of it
     * yet. It used to look only at what was to be put in, and a key of
     * nothing went into the table, to a place where nothing that asks about
     * a key could ever find it again.
     */
    if (nullptr == key || nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);
    // Makes sure the key is not already in the hashtable.
    Integer hash = 0;
    FAIL_RETURN(HashtableHash(key, hash));
    Integer index = (hash & 0x7FFFFFFF) % mTable.GetLength();
    HashtableEntry* entry = mTable[index];
    for (; nullptr != entry; entry = entry->mNext) {
        Boolean keySame = false;
        if (entry->mHash == hash) {
            FAIL_RETURN(ElementEquals(entry->mKey, key, keySame));
        }
        if (keySame) {
            IInterface* old = entry->mValue;
            if (nullptr == old) {
                entry->mValue = value;
            }
            if (nullptr != prevValue) {
                *prevValue = old;
                REFCOUNT_ADD(*prevValue);
            }
            return NOERROR;
        }
    }

    AddEntry(hash, key, value, index);
    if (nullptr != prevValue)
        *prevValue = nullptr;
    return NOERROR;
}

//-------------------------------------------------------------------------

ECode Hashtable::KeySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    if (mOwner->mCount == 0) {
        it = Collections::GetEmptyIterator();
    } else {
        it = new Enumerator(mOwner, KEYS, true);
    }

    if (nullptr == it)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode Hashtable::KeySet::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mCount;
    return NOERROR;
}

ECode Hashtable::KeySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mOwner->ContainsKey(obj, result);
}

ECode Hashtable::KeySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    /**
     * Two things of java's: whether there was one is only answered when it is
     * asked for (the flag is optional in ICollection::Remove, the way
     * HashMap::KeySet::Remove guards it), and what the table says of the key
     * is said back - a key that is not there at all is a NullPointerException
     * from the table, not a "no" of this view.
     */
    AutoPtr<IInterface> prevValue;
    FAIL_RETURN(mOwner->Remove(obj, &prevValue));

    if (nullptr != contained) {
        *contained = nullptr != prevValue;
    }
    return NOERROR;
}

ECode Hashtable::KeySet::Clear()
{
    return mOwner->Clear();
}

//-------------------------------------------------------------------------

ECode Hashtable::EntrySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    if (mOwner->mCount == 0) {
        it = Collections::GetEmptyIterator();
    } else {
        it = new Enumerator(mOwner, ENTRIES, true);
    }

    if (nullptr == it)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode Hashtable::EntrySet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return AbstractSet::Add(obj, changed);
}

ECode Hashtable::EntrySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (nullptr == IMapEntry::Probe(obj)) {
        result = false;
        return NOERROR;
    }

    IMapEntry* entry = IMapEntry::Probe(obj);
    AutoPtr<IInterface> key;
    entry->GetKey(key);
    Integer hash = 0;
    FAIL_RETURN(HashtableHash(key, hash));
    Integer index = (hash & 0x7FFFFFFF) % mOwner->mTable.GetLength();

    for (HashtableEntry* e = mOwner->mTable[index]; nullptr != e; e = e->mNext) {
        Boolean entrySame = false;
        FAIL_RETURN(ElementEquals(e, entry, entrySame));
        if (e->mHash == hash && entrySame) {
            result = true;
            return NOERROR;
        }
    }
    result = false;
    return NOERROR;
}

ECode Hashtable::EntrySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    /**
     * Whether there was such an entry is answered only when it is asked for:
     * the flag is optional in ICollection::Remove, and a caller that only
     * wants the pair gone passes nothing.
     */
    if (nullptr == IMapEntry::Probe(obj)) {
        if (nullptr != changed) {
            *changed = false;
        }
        return NOERROR;
    }

    IMapEntry* entry = IMapEntry::Probe(obj);
    AutoPtr<IInterface> key;
    entry->GetKey(key);
    Integer hash = 0;
    FAIL_RETURN(HashtableHash(key, hash));
    Integer index = (hash & 0x7FFFFFFF) % mOwner->mTable.GetLength();

    AutoPtr<HashtableEntry> e = mOwner->mTable[index];
    for (HashtableEntry* prev = nullptr; nullptr != e; prev = e, e = e->mNext) {
        Boolean entrySame = false;
        FAIL_RETURN(ElementEquals(e, entry, entrySame));
        if (e->mHash == hash && entrySame) {
            mOwner->mModCount++;
            if (nullptr != prev) {
                prev->mNext = e->mNext;
            } else {
                mOwner->mTable.Set(index, e->mNext);
            }

            mOwner->mCount--;
            e = nullptr;
            if (nullptr != changed) {
                *changed = true;
            }
            return NOERROR;
        }
    }
    if (nullptr != changed) {
        *changed = false;
    }
    return NOERROR;
}

ECode Hashtable::EntrySet::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mCount;
    return NOERROR;
}

ECode Hashtable::EntrySet::Clear()
{
    return mOwner->Clear();
}

//-------------------------------------------------------------------------

ECode Hashtable::ValueCollection::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    if (mOwner->mCount == 0) {
        it = Collections::GetEmptyIterator();
    } else {
        it = new Enumerator(mOwner, VALUES, true);
    }
    return NOERROR;
}

ECode Hashtable::ValueCollection::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mCount;
    return NOERROR;
}

ECode Hashtable::ValueCollection::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mOwner->ContainsValue(obj, result);
}

ECode Hashtable::ValueCollection::Clear()
{
    return mOwner->Clear();
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(Hashtable::HashtableEntry, LightRefBase, IMapEntry);

AutoPtr<Hashtable::HashtableEntry> Hashtable::HashtableEntry::Clone()
{
    return new HashtableEntry(mHash, mKey, mValue, (nullptr == mNext ? nullptr : mNext->Clone()));
}

ECode Hashtable::HashtableEntry::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    key = mKey;
    return NOERROR;
}

ECode Hashtable::HashtableEntry::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = mValue;
    return NOERROR;
}

ECode Hashtable::HashtableEntry::SetValue(
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    if (nullptr != prevValue) {
        *prevValue = mValue;
        REFCOUNT_ADD(*prevValue);
    }
    mValue = value;
    return NOERROR;
}

ECode Hashtable::HashtableEntry::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (nullptr == IMapEntry::Probe(obj)) {
        result = false;
        return NOERROR;
    }
    IMapEntry* e = IMapEntry::Probe(obj);

    AutoPtr<IInterface> key, value;
    e->GetKey(key);
    e->GetValue(value);
    Boolean keySame = false, valueSame = false;
    FAIL_RETURN(ElementEquals(mKey, key, keySame));
    FAIL_RETURN(ElementEquals(mValue, value, valueSame));
    result = keySame && valueSame;
    return NOERROR;
}

ECode Hashtable::HashtableEntry::GetHashCode(
    /* [out] */ Long& hash)
{
    Long valueHash = 0;
    FAIL_RETURN(como::util::ElementHashCode(mValue, valueHash));
    hash = mHash ^ valueHash;
    return NOERROR;
}

String Hashtable::HashtableEntry::ToString()
{
    return Object::ToString(mKey) + "=" + Object::ToString(mValue);
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_2(Hashtable::Enumerator, LightRefBase, IEnumeration, IIterator);

ECode Hashtable::Enumerator::HasMoreElements(
    /* [out] */ Boolean& result)
{
    AutoPtr<HashtableEntry> e = mEntry;
    Integer i = mIndex;
    while ((nullptr == e) && (i > 0)) {
        e = mTable[--i];
    }
    mEntry = e;
    mIndex = i;
    result = nullptr != e;
    return NOERROR;
}

ECode Hashtable::Enumerator::NextElement(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<HashtableEntry> et = mEntry;
    Integer i = mIndex;
    while ((nullptr == et) && (i > 0)) {
        et = mTable[--i];
    }
    mEntry = et;
    mIndex = i;
    if (nullptr != et) {
        HashtableEntry* e = mLastReturned = mEntry;
        mEntry = e->mNext;
        object = mType == KEYS ? e->mKey : (mType == VALUES ? e->mValue : e);
        return NOERROR;
    }
    return E_NO_SUCH_ELEMENT_EXCEPTION;
}

ECode Hashtable::Enumerator::HasNext(
    /* [out] */ Boolean& result)
{
    /*
     * The ask that ends a walk also has to tell the caller when the walk is
     * standing on a collection that was changed behind it: java's hasNext is
     * asked by every for-each before it takes the next element, and answering
     * "nothing left" there turns a concurrent modification into a walk that
     * simply stopped. What the .cdl of IIterator promises - "what java answers
     * from the same ask is the concurrent modification, and so is what this
     * answers" - is what this does.
     */
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    return HasMoreElements(result);
}

ECode Hashtable::Enumerator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    return NextElement(object);
}

ECode Hashtable::Enumerator::Remove()
{
    if (!mIterator) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    if (nullptr == mLastReturned) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    AutoLock lock(mOwner);

    Array<HashtableEntry*>& tab = mOwner->mTable;
    Integer index = (mLastReturned->mHash & 0x7FFFFFFF) % tab.GetLength();

    HashtableEntry* e = tab[index];
    for (HashtableEntry* prev = nullptr; nullptr != e; prev = e, e = e->mNext) {
        if (e == mLastReturned) {
            mOwner->mModCount++;
            mExpectedModCount++;
            if (nullptr == prev) {
                tab.Set(index, e->mNext);
            } else {
                prev->mNext = e->mNext;
            }
            mOwner->mCount--;
            mLastReturned = nullptr;
            return NOERROR;
        }
    }
    return E_CONCURRENT_MODIFICATION_EXCEPTION;
}

}  // namespace util
}  // namespace como
