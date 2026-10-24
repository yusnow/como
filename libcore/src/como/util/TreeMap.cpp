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

#include "innerdef.h"
#include "como/util/Collections.h"
#include "como/util/TreeMap.h"
#include "como.core.IComparable.h"
#include "como.io.IObjectInput.h"
#include <comolog.h>

using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERNAL_ERROR;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IComparable;
using como::core::IID_ICloneable;
using como::io::IID_ISerializable;
using como::io::IObjectInput;

namespace como {
namespace util {

AutoPtr<IInterface> TreeMap::GetUNBOUNDED()
{
    static AutoPtr<IInterface> UNBOUNDED = (IObject*)new SyncObject();
    return UNBOUNDED;
}

COMO_INTERFACE_IMPL_5(TreeMap, AbstractMap, ITreeMap, INavigableMap, ISortedMap, ICloneable,
                      ISerializable);

ECode TreeMap::Constructor()
{
    return NOERROR;
}

ECode TreeMap::Constructor(
    /* [in] */ IComparator* comparator)
{
    mComparator = comparator;
    return NOERROR;
}

ECode TreeMap::Constructor(
    /* [in] */ IMap* m)
{
    return PutAll(m);
}

ECode TreeMap::Constructor(
    /* [in] */ ISortedMap* m)
{
    // A map that is not there has no order to take, and no pairs in it.
    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    m->Comparator(mComparator);
    Integer size = 0;
    IMap::Probe(m)->GetSize(size);
    AutoPtr<ISet> entrySet;
    IMap::Probe(m)->GetEntrySet(entrySet);
    AutoPtr<IIterator> it;
    entrySet->GetIterator(it);
    BuildFromSorted(size, it, nullptr, nullptr);
    return NOERROR;
}

ECode TreeMap::GetSize(
    /* [out] */ Integer& size)
{
    size = mSize;
    return NOERROR;
}

ECode TreeMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(GetEntry(key, &entry));
    result = nullptr != entry;
    return NOERROR;
}

ECode TreeMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    for (AutoPtr<TreeMapEntry> e = GetFirstEntry(); nullptr != e; e = Successor(e)) {
        if (ValEquals(value, e->mValue)) {
            result = true;
            return NOERROR;
        }
    }
    result = false;
    return NOERROR;
}

ECode TreeMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(GetEntry(key, &entry));
    value = nullptr != entry ? entry->mValue : nullptr;
    return NOERROR;
}

ECode TreeMap::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    comparator = mComparator;
    return NOERROR;
}

ECode TreeMap::FirstKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    AutoPtr<TreeMapEntry> entry = GetFirstEntry();
    if (nullptr == entry) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    key = entry->mKey;
    return NOERROR;
}

ECode TreeMap::LastKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    AutoPtr<TreeMapEntry> entry = GetLastEntry();
    if (nullptr == entry) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    key = entry->mKey;
    return NOERROR;
}

ECode TreeMap::PutAll(
    /* [in] */ IMap* map)
{
    if (nullptr == map) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer mapSize;
    map->GetSize(mapSize);
    if (mSize == 0 && mapSize != 0 && nullptr != ISortedMap::Probe(map)) {
        AutoPtr<IComparator> c;
        ISortedMap::Probe(map)->Comparator(c);
        if (c == mComparator || (nullptr != c && Object::Equals(c, mComparator))) {
            ++mModCount;
            AutoPtr<ISet> entrySet;
            map->GetEntrySet(entrySet);
            AutoPtr<IIterator> it;
            entrySet->GetIterator(it);
            BuildFromSorted(mapSize, it, nullptr, nullptr);
            return NOERROR;
        }
    }
    return AbstractMap::PutAll(map);
}

ECode TreeMap::GetEntry(
    /* [in] */ IInterface* key,
    /* [out] */ TreeMapEntry** entry)
{
    if (nullptr != mComparator) {
        GetEntryUsingComparator(key).MoveTo(entry);
        return NOERROR;
    }
    if (nullptr == key) {
        return E_NULL_POINTER_EXCEPTION;
    }
    IComparable* k = IComparable::Probe(key);
    /**
     * A key that cannot compare itself with another has no place in a tree
     * that is kept in order, and the order is asked of every key on the way
     * down. Putting one into an empty tree says so (there is nothing to
     * compare it with, but it is asked anyway); asking about one when there
     * are keys to compare it with used to walk into a comparison put to
     * nothing at all.
     */
    if (nullptr == k) {
        Logger::E("TreeMap", "Cannot cast %s to Comparable.",
                  Object::GetCoclassName(key).string());
        return E_CLASS_CAST_EXCEPTION;
    }
    TreeMapEntry* p = mRoot;
    while (nullptr != p) {
        Integer cmp;
        k->CompareTo(p->mKey, cmp);
        if (cmp < 0) {
            p = p->mLeft;
        } else if (cmp > 0) {
            p = p->mRight;
        } else {
            *entry = p;
            REFCOUNT_ADD(*entry);
            return NOERROR;
        }
    }
    *entry = nullptr;
    return NOERROR;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::GetEntryUsingComparator(
    /* [in] */ IInterface* key)
{
    IComparator* cpr = mComparator;
    if (nullptr != cpr) {
        TreeMapEntry* p = mRoot;
        while (nullptr != p) {
            Integer cmp;
            cpr->Compare(key, p->mKey, cmp);
            if (cmp < 0) {
                p = p->mLeft;
            } else if (cmp > 0) {
                p = p->mRight;
            } else {
                return p;
            }
        }
    }
    return nullptr;
}

/**
 * What a key has to be for this tree to be walked. With a comparator, any
 * key will do: the comparator is what says which of two keys comes first.
 * Without one, the key has to be able to compare itself with another,
 * because that is the only thing this tree has to go on; a key that cannot
 * has no place in the walk, and asking where its place is used to be a walk
 * into a comparison put to nothing at all.
 */
static ECode KeyThatCanBeCompared(
    /* [in] */ IComparator* comparator,
    /* [in] */ IInterface* key)
{
    if (nullptr != comparator) {
        return NOERROR;
    }
    if (nullptr == key) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == IComparable::Probe(key)) {
        Logger::E("TreeMap", "Cannot cast %s to Comparable.",
                  Object::GetCoclassName(key).string());
        return E_CLASS_CAST_EXCEPTION;
    }
    return NOERROR;
}

ECode TreeMap::GetCeilingEntry(
    /* [in] */ IInterface* key,
    /* [out] */ TreeMapEntry** entry)
{
    TreeMapEntry* p = mRoot;
    while (nullptr != p) {
        /**
         * What is refused here is the comparison, not the question. A
         * map that holds nothing never compares, so for it the answer is
         * simply that there is none - which is what this one answers for
         * the same key when asked whether it holds it. The java one
         * reaches its compare() from inside the same walk, and so never
         * reaches it at all when the map is empty.
         */
        FAIL_RETURN(KeyThatCanBeCompared(mComparator, key));
        Integer cmp = Compare(key, p->mKey);
        if (cmp < 0) {
            if (nullptr != p->mLeft) {
                p = p->mLeft;
            } else {
                *entry = p;
                REFCOUNT_ADD(*entry);
                return NOERROR;
            }
        } else if (cmp > 0) {
            if (nullptr != p->mRight) {
                p = p->mRight;
            } else {
                TreeMapEntry* parent = p->mParent;
                TreeMapEntry* ch = p;
                while (nullptr != parent && ch == parent->mRight) {
                    ch = parent;
                    parent = parent->mParent;
                }
                *entry = parent;
                REFCOUNT_ADD(*entry);
                return NOERROR;
            }
        } else {
            *entry = p;
            REFCOUNT_ADD(*entry);
            return NOERROR;
        }
    }
    *entry = nullptr;
    return NOERROR;
}

ECode TreeMap::GetFloorEntry(
    /* [in] */ IInterface* key,
    /* [out] */ TreeMapEntry** entry)
{
    TreeMapEntry* p = mRoot;
    while (nullptr != p) {
        /**
         * What is refused here is the comparison, not the question. A
         * map that holds nothing never compares, so for it the answer is
         * simply that there is none - which is what this one answers for
         * the same key when asked whether it holds it. The java one
         * reaches its compare() from inside the same walk, and so never
         * reaches it at all when the map is empty.
         */
        FAIL_RETURN(KeyThatCanBeCompared(mComparator, key));
        Integer cmp = Compare(key, p->mKey);
        if (cmp > 0) {
            if (nullptr != p->mRight) {
                p = p->mRight;
            } else {
                *entry = p;
                REFCOUNT_ADD(*entry);
                return NOERROR;
            }
        } else if (cmp < 0) {
            if (nullptr != p->mLeft) {
                p = p->mLeft;
            } else {
                TreeMapEntry* parent = p->mParent;
                TreeMapEntry* ch = p;
                while (nullptr != parent && ch == parent->mLeft) {
                    ch = parent;
                    parent = parent->mParent;
                }
                *entry = parent;
                REFCOUNT_ADD(*entry);
                return NOERROR;
            }
        } else {
            *entry = p;
            REFCOUNT_ADD(*entry);
            return NOERROR;
        }
    }
    *entry = nullptr;
    return NOERROR;
}

ECode TreeMap::GetHigherEntry(
    /* [in] */ IInterface* key,
    /* [out] */ TreeMapEntry** entry)
{
    TreeMapEntry* p = mRoot;
    while (nullptr != p) {
        /**
         * What is refused here is the comparison, not the question. A
         * map that holds nothing never compares, so for it the answer is
         * simply that there is none - which is what this one answers for
         * the same key when asked whether it holds it. The java one
         * reaches its compare() from inside the same walk, and so never
         * reaches it at all when the map is empty.
         */
        FAIL_RETURN(KeyThatCanBeCompared(mComparator, key));
        Integer cmp = Compare(key, p->mKey);
        if (cmp < 0) {
            if (nullptr != p->mLeft) {
                p = p->mLeft;
            } else {
                *entry = p;
                REFCOUNT_ADD(*entry);
                return NOERROR;
            }
        } else {
            if (nullptr != p->mRight) {
                p = p->mRight;
            } else {
                TreeMapEntry* parent = p->mParent;
                TreeMapEntry* ch = p;
                while (nullptr != parent && ch == parent->mRight) {
                    ch = parent;
                    parent = parent->mParent;
                }
                *entry = parent;
                REFCOUNT_ADD(*entry);
                return NOERROR;
            }
        }
    }
    *entry = nullptr;
    return NOERROR;
}

ECode TreeMap::GetLowerEntry(
    /* [in] */ IInterface* key,
    /* [out] */ TreeMapEntry** entry)
{
    TreeMapEntry* p = mRoot;
    while (nullptr != p) {
        /**
         * What is refused here is the comparison, not the question. A
         * map that holds nothing never compares, so for it the answer is
         * simply that there is none - which is what this one answers for
         * the same key when asked whether it holds it. The java one
         * reaches its compare() from inside the same walk, and so never
         * reaches it at all when the map is empty.
         */
        FAIL_RETURN(KeyThatCanBeCompared(mComparator, key));
        Integer cmp = Compare(key, p->mKey);
        if (cmp > 0) {
            if (nullptr != p->mRight) {
                p = p->mRight;
            } else {
                *entry = p;
                REFCOUNT_ADD(*entry);
                return NOERROR;
            }
        } else {
            if (nullptr != p->mLeft) {
                p = p->mLeft;
            } else {
                TreeMapEntry* parent = p->mParent;
                TreeMapEntry* ch = p;
                while (nullptr != parent && ch == parent->mLeft) {
                    ch = parent;
                    parent = parent->mParent;
                }
                *entry = parent;
                REFCOUNT_ADD(*entry);
                return NOERROR;
            }
        }
    }
    *entry = nullptr;
    return NOERROR;
}

ECode TreeMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    TreeMapEntry* t = mRoot;
    if (nullptr == t) {
        if (nullptr != mComparator) {
            if (nullptr == key) {
                Integer cmp;
                FAIL_RETURN(mComparator->Compare(key, key, cmp));
            }
        } else {
            if (nullptr == key) {
                Logger::E("TreeMap", "key == nullptr");
                return E_NULL_POINTER_EXCEPTION;
            } else if (nullptr == IComparable::Probe(key)) {
                Logger::E("TreeMap", "Cannot cast %s to Comparable.",
                          Object::GetCoclassName(key).string());
                return E_CLASS_CAST_EXCEPTION;
            }
        }
        mRoot = new TreeMapEntry(key, value, nullptr);
        mSize = 1;
        mModCount++;
        if (nullptr != prevValue) {
            *prevValue = nullptr;
        }
        return NOERROR;
    }
    Integer cmp;
    TreeMapEntry* parent;
    // split comparator and comparable paths
    IComparator* cpr = mComparator;
    if (nullptr != cpr) {
        do {
            parent = t;
            cpr->Compare(key, t->mKey, cmp);
            if (cmp < 0) {
                t = t->mLeft;
            } else if (cmp > 0) {
                t = t->mRight;
            } else {
                return t->SetValue(value, prevValue);
            }
        } while (nullptr != t);
    } else {
        if (nullptr == key) {
            return E_NULL_POINTER_EXCEPTION;
        }
        IComparable* k = IComparable::Probe(key);
        /**
         * The same question, asked on the way down a tree that is not
         * empty: the key that goes in is compared with every key it passes,
         * and one that cannot be compared has no place among them. The
         * empty tree a few lines above says so about such a key; this way
         * in used to say nothing and ask it to compare itself anyway.
         */
        if (nullptr == k) {
            Logger::E("TreeMap", "Cannot cast %s to Comparable.",
                      Object::GetCoclassName(key).string());
            return E_CLASS_CAST_EXCEPTION;
        }
        do {
            parent = t;
            k->CompareTo(t->mKey, cmp);
            if (cmp < 0) {
                t = t->mLeft;
            } else if (cmp > 0) {
                t = t->mRight;
            } else {
                return t->SetValue(value, prevValue);
            }
        } while (nullptr != t);
    }
    AutoPtr<TreeMapEntry> e = new TreeMapEntry(key, value, parent);
    if (cmp < 0) {
        parent->mLeft = e;
    } else {
        parent->mRight = e;
    }
    FixAfterInsertion(e);
    mSize++;
    mModCount++;
    if (nullptr != prevValue) {
        *prevValue = nullptr;
    }
    return NOERROR;
}

ECode TreeMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    AutoPtr<TreeMapEntry> p;
    FAIL_RETURN(GetEntry(key, &p));
    if (nullptr == p) {
        if (nullptr != prevValue) {
            *prevValue = nullptr;
        }
        return NOERROR;
    }

    if (nullptr != prevValue) {
        p->mValue.MoveTo(prevValue);
    }
    DeleteEntry(p);
    return NOERROR;
}

ECode TreeMap::Clear()
{
    mModCount++;
    mSize = 0;
    mRoot = nullptr;
    return NOERROR;
}

ECode TreeMap::CloneImpl(
    /* [in] */ ITreeMap* newObj)
{
    TreeMap* clone = (TreeMap*)newObj;

    // The clone is built out of the pairs of this map, and it is built
    // with the comparator of this map: without the comparator, the keys
    // that are the same to this map would not be the same to the clone.
    clone->mComparator = mComparator;

    // The keys, the values and the pairs of the clone are the views of the
    // pairs of the clone, and they are not the views of the pairs of this
    // map: nothing of this map is shared with the clone.
    AutoPtr<ISet> entrySet;
    GetEntrySet(entrySet);
    AutoPtr<IIterator> it;
    entrySet->GetIterator(it);
    return clone->BuildFromSorted(mSize, it, nullptr, nullptr);
}

ECode TreeMap::FirstEntry(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    entry = ExportEntry(GetFirstEntry());
    return NOERROR;
}

ECode TreeMap::LastEntry(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    entry = ExportEntry(GetLastEntry());
    return NOERROR;
}

ECode TreeMap::PollFirstEntry(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    AutoPtr<TreeMapEntry> p = GetFirstEntry();
    entry = ExportEntry(p);
    if (nullptr != p) {
        DeleteEntry(p);
    }
    return NOERROR;
}

ECode TreeMap::PollLastEntry(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    AutoPtr<TreeMapEntry> p = GetLastEntry();
    entry = ExportEntry(p);
    if (nullptr != p) {
        DeleteEntry(p);
    }
    return NOERROR;
}

ECode TreeMap::LowerEntry(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    AutoPtr<TreeMapEntry> lentry;
    FAIL_RETURN(GetLowerEntry(key, &lentry));
    entry = ExportEntry(lentry);
    return NOERROR;
}

ECode TreeMap::LowerKey(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& lowerkey)
{
    AutoPtr<TreeMapEntry> lentry;
    FAIL_RETURN(GetLowerEntry(key, &lentry));
    lowerkey = (nullptr == lentry) ? nullptr : lentry->mKey;
    return NOERROR;
}

ECode TreeMap::FloorEntry(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    AutoPtr<TreeMapEntry> fentry;
    FAIL_RETURN(GetFloorEntry(key, &fentry));
    entry = ExportEntry(fentry);
    return NOERROR;
}

ECode TreeMap::FloorKey(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& floorkey)
{
    AutoPtr<TreeMapEntry> fentry;
    FAIL_RETURN(GetFloorEntry(key, &fentry));
    floorkey = (nullptr == fentry) ? nullptr : fentry->mKey;
    return NOERROR;
}

ECode TreeMap::CeilingEntry(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    AutoPtr<TreeMapEntry> centry;
    FAIL_RETURN(GetCeilingEntry(key, &centry));
    entry = ExportEntry(centry);
    return NOERROR;
}

ECode TreeMap::CeilingKey(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& ceilingkey)
{
    AutoPtr<TreeMapEntry> centry;
    FAIL_RETURN(GetCeilingEntry(key, &centry));
    ceilingkey = (nullptr == centry) ? nullptr : centry->mKey;
    return NOERROR;
}

ECode TreeMap::HigherEntry(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    AutoPtr<TreeMapEntry> hentry;
    FAIL_RETURN(GetHigherEntry(key, &hentry));
    entry = ExportEntry(hentry);
    return NOERROR;
}

ECode TreeMap::HigherKey(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& higherkey)
{
    AutoPtr<TreeMapEntry> hentry;
    FAIL_RETURN(GetHigherEntry(key, &hentry));
    higherkey = (nullptr == hentry) ? nullptr : hentry->mKey;
    return NOERROR;
}

ECode TreeMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    AutoPtr<INavigableSet> navKeys;
    NavigableKeySet(navKeys);
    keys = std::move(navKeys);
    return NOERROR;
}

ECode TreeMap::NavigableKeySet(
    /* [out] */ AutoPtr<INavigableSet>& keyset)
{
    if (nullptr == mNavigableKeySet) {
        mNavigableKeySet = new KeySet(this, false);
    }
    keyset = mNavigableKeySet;
    return NOERROR;
}

ECode TreeMap::DescendingKeySet(
    /* [out] */ AutoPtr<INavigableSet>& keyset)
{
    AutoPtr<INavigableMap> dmap;
    DescendingMap(dmap);
    return dmap->NavigableKeySet(keyset);
}

ECode TreeMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    if (nullptr == mValues) {
        mValues = new Values(this);
    }
    values = mValues;
    return NOERROR;
}

ECode TreeMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    if (nullptr == mEntrySet) {
        mEntrySet = new EntrySet(this);

        if (nullptr == mEntrySet)
            return E_OUT_OF_MEMORY_ERROR;
    }
    entries = mEntrySet;
    return NOERROR;
}

ECode TreeMap::DescendingMap(
    /* [out] */ AutoPtr<INavigableMap>& map)
{
    if (nullptr == mDescendingMap) {
        AutoPtr<DescendingSubMap> m = new DescendingSubMap();
        if (nullptr == m)
            return E_OUT_OF_MEMORY_ERROR;

        FAIL_RETURN(m->Constructor(this, true, nullptr, true, true, nullptr, true, false));
        mDescendingMap = m;
    }
    map = mDescendingMap;
    return NOERROR;
}

ECode TreeMap::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ Boolean fromInclusive,
    /* [in] */ IInterface* toKey,
    /* [in] */ Boolean toInclusive,
    /* [out] */ AutoPtr<INavigableMap>& submap)
{
    /**
     * Whether an end is a key the map can be asked about is for the
     * comparator to say, the way java/util/TreeMap.java leaves it to
     * compare(): a comparator that knows how to compare a key that is nothing
     * makes such an end a perfectly good one to cut the map at (a map with
     * such a comparator holds that key, see Put). It is only a map with no
     * comparator that has nothing to compare with, and that is what is
     * refused here.
     */
    if ((nullptr == mComparator) &&
            ((nullptr == fromKey) || (nullptr == toKey))) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<AscendingSubMap> m = new AscendingSubMap();
    if (nullptr == m)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(m->Constructor(this, false, fromKey, fromInclusive, false, toKey, toInclusive, true));
    submap = (INavigableMap*)m.Get();
    return NOERROR;
}

ECode TreeMap::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [in] */ Boolean inclusive,
    /* [out] */ AutoPtr<INavigableMap>& headmap)
{
    // NavigableSubMap is built here with fromStart set, so the type check it
    // makes is compare(hi, hi) - and a key that is not there is a
    // NullPointerException when there is no comparator to compare it with.
    // A comparator that can compare such a key is asked instead (see SubMap).
    if ((nullptr == mComparator) && (nullptr == toKey)) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<AscendingSubMap> m = new AscendingSubMap();
    if (nullptr == m)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(m->Constructor(this, true, nullptr, true, false, toKey, inclusive, true));
    headmap = (INavigableMap*)m.Get();
    return NOERROR;
}

ECode TreeMap::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ Boolean inclusive,
    /* [out] */ AutoPtr<INavigableMap>& tailmap)
{
    // As with headMap: the type check is compare(lo, lo), and a key that is
    // not there is a NullPointerException when there is no comparator to
    // compare it with.
    if ((nullptr == mComparator) && (nullptr == fromKey)) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<AscendingSubMap> m = new AscendingSubMap();
    if (nullptr == m)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(m->Constructor(this, false, fromKey, inclusive, true, nullptr, true, true));
    tailmap = (INavigableMap*)m.Get();
    return NOERROR;
}

ECode TreeMap::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& submap)
{
    // The same question, asked of the two ends at once: whether they are keys
    // the map can be asked about is for the comparator to say (see the other
    // SubMap).
    if ((nullptr == mComparator) &&
            ((nullptr == fromKey) || (nullptr == toKey))) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<INavigableMap> m;
    FAIL_RETURN(SubMap(fromKey, true, toKey, false, m));
    submap = std::move(m);
    return NOERROR;
}

ECode TreeMap::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& headmap)
{
    AutoPtr<INavigableMap> m;
    FAIL_RETURN(HeadMap(toKey, false, m));
    headmap = std::move(m);
    return NOERROR;
}

ECode TreeMap::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [out] */ AutoPtr<ISortedMap>& tailmap)
{
    AutoPtr<INavigableMap> m;
    FAIL_RETURN(TailMap(fromKey, true, m));
    tailmap = std::move(m);
    return NOERROR;
}

AutoPtr<IIterator> TreeMap::GetKeyIterator()
{
    return new KeyIterator(GetFirstEntry(), this);
}

AutoPtr<IIterator> TreeMap::GetDescendingKeyIterator()
{
    return new DescendingKeyIterator(GetLastEntry(), this);
}

Integer TreeMap::Compare(
    /* [in] */ IInterface* k1,
    /* [in] */ IInterface* k2)
{
    /**
     * The answer is a standing order, not an ECode, so nothing tells the
     * caller that the two were not compared at all: it used to be left at
     * whatever the stack held, and a walker of the tree was sent down a branch
     * chosen by that. Nothing is said to be the order they stand in when
     * whoever was asked declines to say - which is the answer a comparison
     * that is refused leaves behind, and not a random one.
     */
    Integer cmp = 0;
    if (nullptr == mComparator) {
        IComparable::Probe(k1)->CompareTo(k2, cmp);
    } else {
        mComparator->Compare(k1, k2, cmp);
    }
    return cmp;
}

Boolean TreeMap::ValEquals(
    /* [in] */ IInterface* o1,
    /* [in] */ IInterface* o2)
{
    return (nullptr == o1 ? nullptr == o2 : Object::Equals(o1, o2));
}

AutoPtr<IMapEntry> TreeMap::ExportEntry(
    /* [in] */ TreeMapEntry* e)
{
    if (nullptr == e) {
        return nullptr;
    }
    AutoPtr<AbstractMap::SimpleImmutableEntry> entry = new AbstractMap::SimpleImmutableEntry();
    if (nullptr == entry)
        return nullptr;

    entry->Constructor(e);
    return (IMapEntry*)entry.Get();
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::GetFirstEntry()
{
    TreeMapEntry* p = mRoot;
    if (nullptr != p) {
        while (nullptr != p->mLeft) {
            p = p->mLeft;
        }
    }
    return p;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::GetLastEntry()
{
    TreeMapEntry* p = mRoot;
    if (nullptr != p) {
        while (nullptr != p->mRight) {
            p = p->mRight;
        }
    }
    return p;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::Successor(
    /* [in] */ TreeMapEntry* t)
{
    if (nullptr == t) {
        return nullptr;
    } else if (nullptr != t->mRight) {
        TreeMapEntry* p = t->mRight;
        while (nullptr != p->mLeft) {
            p = p->mLeft;
        }
        return p;
    } else {
        TreeMapEntry* p = t->mParent;
        TreeMapEntry* ch = t;
        while (nullptr != p && ch == p->mRight) {
            ch = p;
            p = p->mParent;
        }
        return p;
    }
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::Predecessor(
    /* [in] */ TreeMapEntry* t)
{
    if (nullptr == t) {
        return nullptr;
    } else if (nullptr != t->mLeft) {
        TreeMapEntry* p = t->mLeft;
        while (nullptr != p->mRight) {
            p = p->mRight;
        }
        return p;
    } else {
        TreeMapEntry* p = t->mParent;
        TreeMapEntry* ch = t;
        while (nullptr != p && ch == p->mLeft) {
            ch = p;
            p = p->mParent;
        }
        return p;
    }
}

Boolean TreeMap::ColorOf(
    /* [in] */ TreeMapEntry* p)
{
    return (nullptr == p) ? BLACK : p->mColor;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::ParentOf(
    /* [in] */ TreeMapEntry* p)
{
    return (nullptr == p) ? nullptr : p->mParent;
}

void TreeMap::SetColor(
    /* [in] */ TreeMapEntry* p,
    /* [in] */ Boolean c)
{
    if (nullptr != p) {
        p->mColor = c;
    }
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::LeftOf(
    /* [in] */ TreeMapEntry* p)
{
    return (nullptr == p) ? nullptr : p->mLeft;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::RightOf(
    /* [in] */ TreeMapEntry* p)
{
    return (nullptr == p) ? nullptr : p->mRight;
}

void TreeMap::RotateLeft(
    /* [in] */ TreeMapEntry* p)
{
    if (nullptr != p) {
        AutoPtr<TreeMapEntry> r = p->mRight;
        p->mRight = r->mLeft;
        if (nullptr != r->mLeft) {
            r->mLeft->mParent = p;
        }
        r->mParent = p->mParent;
        if (nullptr == p->mParent) {
            mRoot = r;
        } else if (p->mParent->mLeft == p) {
            p->mParent->mLeft = r;
        } else {
            p->mParent->mRight = r;
        }
        r->mLeft = p;
        p->mParent = std::move(r);
    }
}

void TreeMap::RotateRight(
    /* [in] */ TreeMapEntry* p)
{
    if (nullptr != p) {
        AutoPtr<TreeMapEntry> l = p->mLeft;
        p->mLeft = l->mRight;
        if (nullptr != l->mRight) {
            l->mRight->mParent = p;
        }
        l->mParent = p->mParent;
        if (nullptr == p->mParent) {
            mRoot = l;
        } else if (p->mParent->mRight == p) {
            p->mParent->mRight = l;
        } else {
            p->mParent->mLeft = l;
        }
        l->mRight = p;
        p->mParent = std::move(l);
    }
}

void TreeMap::FixAfterInsertion(
    /* [in] */ AutoPtr<TreeMapEntry> x)
{
    x->mColor = RED;

    while (nullptr != x && x != mRoot && x->mParent->mColor == RED) {
        if (ParentOf(x) == LeftOf(ParentOf(ParentOf(x)))) {
            AutoPtr<TreeMapEntry> y = RightOf(ParentOf(ParentOf(x)));
            if (ColorOf(y) == RED) {
                SetColor(ParentOf(x), BLACK);
                SetColor(y, BLACK);
                SetColor(ParentOf(ParentOf(x)), RED);
                x = ParentOf(ParentOf(x));
            } else {
                if (x == RightOf(ParentOf(x))) {
                    x = ParentOf(x);
                    RotateLeft(x);
                }
                SetColor(ParentOf(x), BLACK);
                SetColor(ParentOf(ParentOf(x)), RED);
                RotateRight(ParentOf(ParentOf(x)));
            }
        } else {
            AutoPtr<TreeMapEntry> y = LeftOf(ParentOf(ParentOf(x)));
            if (ColorOf(y) == RED) {
                SetColor(ParentOf(x), BLACK);
                SetColor(y, BLACK);
                SetColor(ParentOf(ParentOf(x)), RED);
                x = ParentOf(ParentOf(x));
            } else {
                if (x == LeftOf(ParentOf(x))) {
                    x = ParentOf(x);
                    RotateRight(x);
                }
                SetColor(ParentOf(x), BLACK);
                SetColor(ParentOf(ParentOf(x)), RED);
                RotateLeft(ParentOf(ParentOf(x)));
            }
        }
    }
    mRoot->mColor = BLACK;
}

void TreeMap::DeleteEntry(
    /* [in] */ AutoPtr<TreeMapEntry> p)
{
    mModCount++;
    mSize--;

    // If strictly internal, copy successor's element to p and then make p
    // point to successor.
    if (nullptr != p->mLeft && nullptr != p->mRight) {
        AutoPtr<TreeMapEntry> s = Successor(p);
        p->mKey = s->mKey;
        p->mValue = s->mValue;
        p = std::move(s);
    }

    // Start fixup at replacement node, if it exists.
    AutoPtr<TreeMapEntry> replacement = (nullptr != p->mLeft ? p->mLeft : p->mRight);

    if (nullptr != replacement) {
        // Link replacement to parent
        replacement->mParent = p->mParent;
        if (nullptr == p->mParent) {
            mRoot = replacement;
        } else if (p == p->mParent->mLeft) {
            p->mParent->mLeft = replacement;
        } else {
            p->mParent->mRight = replacement;
        }

        // Null out links so they are OK to use by fixAfterDeletion.
        p->mLeft = p->mRight = p->mParent = nullptr;

        // Fix replacement
        if (p->mColor == BLACK) {
            FixAfterDeletion(replacement);
        }
    } else if (nullptr == p->mParent) {
        // return if we are the only node.
        mRoot = nullptr;
    } else {
        //  No children. Use self as phantom replacement and unlink.
        if (p->mColor == BLACK) {
            FixAfterDeletion(p);
        }

        if (nullptr != p->mParent) {
            if (p == p->mParent->mLeft) {
                p->mParent->mLeft = nullptr;
            } else if (p == p->mParent->mRight) {
                p->mParent->mRight = nullptr;
            }
            p->mParent = nullptr;
        }
    }
}

void TreeMap::FixAfterDeletion(
    /* [in] */ AutoPtr<TreeMapEntry> x)
{
    while (x != mRoot && ColorOf(x) == BLACK) {
        if (x == LeftOf(ParentOf(x))) {
            AutoPtr<TreeMapEntry> sib = RightOf(ParentOf(x));

            if (ColorOf(sib) == RED) {
                SetColor(sib, BLACK);
                SetColor(ParentOf(x), RED);
                RotateLeft(ParentOf(x));
                sib = RightOf(ParentOf(x));
            }

            if (ColorOf(LeftOf(sib)) == BLACK && ColorOf(RightOf(sib)) == BLACK) {
                SetColor(sib, RED);
                x = ParentOf(x);
            } else {
                if (ColorOf(RightOf(sib)) == BLACK) {
                    SetColor(LeftOf(sib), BLACK);
                    SetColor(sib, RED);
                    RotateRight(sib);
                    sib = RightOf(ParentOf(x));
                }
                SetColor(sib, ColorOf(ParentOf(x)));
                SetColor(ParentOf(x), BLACK);
                SetColor(RightOf(sib), BLACK);
                RotateLeft(ParentOf(x));
                x = mRoot;
            }
        } else {
            AutoPtr<TreeMapEntry> sib = LeftOf(ParentOf(x));

            if (ColorOf(sib) == RED) {
                SetColor(sib, BLACK);
                SetColor(ParentOf(x), RED);
                RotateRight(ParentOf(x));
                sib = LeftOf(ParentOf(x));
            }

            if (ColorOf(RightOf(sib)) == BLACK && ColorOf(LeftOf(sib)) == BLACK) {
                SetColor(sib, RED);
                x = ParentOf(x);
            } else {
                if (ColorOf(LeftOf(sib)) == BLACK) {
                    SetColor(RightOf(sib), BLACK);
                    SetColor(sib, RED);
                    RotateLeft(sib);
                    sib = LeftOf(ParentOf(x));
                }
                SetColor(sib, ColorOf(ParentOf(x)));
                SetColor(ParentOf(x), BLACK);
                SetColor(LeftOf(sib), BLACK);
                RotateRight(ParentOf(x));
                x = mRoot;
            }
        }
    }

    SetColor(x, BLACK);
}

ECode TreeMap::AddAllForTreeSet(
    /* [in] */ ISortedSet* set,
    /* [in] */ IInterface* defaultVal)
{
    // The set this copies from is the caller's: java walks its iterator, so one
    // that hands over nothing there is a NullPointerException, and copying
    // nothing out of nothing is not an answer either.
    Integer size;
    FAIL_RETURN(ISet::Probe(set)->GetSize(size));
    AutoPtr<IIterator> it;
    FAIL_RETURN(ISet::Probe(set)->GetIterator(it));
    if (nullptr == it) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return BuildFromSorted(size, it, nullptr, defaultVal);
}

ECode TreeMap::BuildFromSorted(
    /* [in] */ Integer size,
    /* [in] */ IIterator* it,
    /* [in] */ IObjectInputStream* str,
    /* [in] */ IInterface* defaultVal,
    /* [out] */ TreeMapEntry** entry)
{
    mSize = size;
    return BuildFromSorted(0, 0, size - 1, ComputeRedLevel(size), it, str, defaultVal, &mRoot);
}

ECode TreeMap::BuildFromSorted(
    /* [in] */ Integer level,
    /* [in] */ Integer lo,
    /* [in] */ Integer hi,
    /* [in] */ Integer redLevel,
    /* [in] */ IIterator* it,
    /* [in] */ IObjectInputStream* str,
    /* [in] */ IInterface* defaultVal,
    /* [out] */ TreeMapEntry** entry)
{
    /*
     * Strategy: The root is the middlemost element. To get to it, we
     * have to first recursively construct the entire left subtree,
     * so as to grab all of its elements. We can then proceed with right
     * subtree.
     *
     * The lo and hi arguments are the minimum and maximum
     * indices to pull out of the iterator or stream for current subtree.
     * They are not actually indexed, we just proceed sequentially,
     * ensuring that items are extracted in corresponding order.
     */

    if (hi < lo) {
        if (nullptr != entry) {
            *entry = nullptr;
        }
        return NOERROR;
    }

    Integer mid = ((UInteger)(lo + hi)) >> 1;

    AutoPtr<TreeMapEntry> left;
    if (lo < mid) {
        FAIL_RETURN(BuildFromSorted(level + 1, lo, mid - 1, redLevel, it, str, defaultVal, &left));
    }

    // extract key and/or value from iterator or stream
    AutoPtr<IInterface> key, value;
    if (nullptr != it) {
        if (nullptr == defaultVal) {
            AutoPtr<IInterface> entry;
            it->Next(entry);
            IMapEntry::Probe(entry)->GetKey(key);
            IMapEntry::Probe(entry)->GetValue(value);
        } else {
            it->Next(key);
            value = defaultVal;
        }
    } else {
        IObjectInput::Probe(str)->ReadObject(key);
        if (nullptr != defaultVal) {
            value = defaultVal;
        } else {
            IObjectInput::Probe(str)->ReadObject(value);
        }
    }

    AutoPtr<TreeMapEntry> middle = new TreeMapEntry(key, value, nullptr);

    // color nodes in non-full bottommost level red
    if (level == redLevel) {
        middle->mColor = RED;
    }

    if (nullptr != left) {
        middle->mLeft = left;
        left->mParent = middle;
    }

    if (mid < hi) {
        AutoPtr<TreeMapEntry> right;
        FAIL_RETURN(BuildFromSorted(level + 1, mid + 1, hi, redLevel, it, str, defaultVal, &right));
        middle->mRight = right;
        right->mParent = middle;
    }

    if (nullptr != entry) {
        middle.MoveTo(entry);
    }
    return NOERROR;
}

Integer TreeMap::ComputeRedLevel(
    /* [in] */ Integer sz)
{
    Integer level = 0;
    for (Integer m = sz - 1; m >= 0; m = m / 2 - 1) {
        level++;
    }
    return level;
}

//--------------------------------------------------------------------------

ECode TreeMap::Values::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new ValueIterator(mOwner->GetFirstEntry(), mOwner);
    return NOERROR;
}

ECode TreeMap::Values::GetSize(
    /* [out] */ Integer& size)
{
    return mOwner->GetSize(size);
}

ECode TreeMap::Values::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mOwner->ContainsValue(obj, result);
}

ECode TreeMap::Values::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    for (AutoPtr<TreeMapEntry> e = mOwner->GetFirstEntry(); nullptr != e; e = Successor(e)) {
        AutoPtr<IInterface> v;
        e->GetValue(v);
        if (ValEquals(v, obj)) {
            mOwner->DeleteEntry(e);
            if (nullptr != contained) {
                *contained = true;
            }
            return NOERROR;
        }
    }
    if (nullptr != contained) {
        *contained = false;
    }
    return NOERROR;
}

ECode TreeMap::Values::Clear()
{
    return mOwner->Clear();
}

//--------------------------------------------------------------------------

ECode TreeMap::EntrySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new EntryIterator(mOwner->GetFirstEntry(), mOwner);
    if (nullptr == it)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode TreeMap::EntrySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IMapEntry* entry = IMapEntry::Probe(obj);
    if (nullptr == entry) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> key, value;
    entry->GetKey(key);
    entry->GetValue(value);
    AutoPtr<TreeMapEntry> p;
    FAIL_RETURN(mOwner->GetEntry(key, &p));
    if (nullptr == p) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> pv;
    p->GetValue(pv);
    result = ValEquals(pv, value);
    return NOERROR;
}

ECode TreeMap::EntrySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    IMapEntry* entry = IMapEntry::Probe(obj);
    if (nullptr == entry) {
        if (nullptr != contained) {
            *contained = false;
        }
        return NOERROR;
    }
    AutoPtr<IInterface> key, value;
    entry->GetKey(key);
    entry->GetValue(value);
    AutoPtr<TreeMapEntry> p;
    FAIL_RETURN(mOwner->GetEntry(key, &p));
    if (nullptr == p) {
        if (nullptr != contained) {
            *contained = false;
            return NOERROR;
        }
    }
    AutoPtr<IInterface> pv;
    p->GetValue(pv);
    if (ValEquals(pv, value)) {
        mOwner->DeleteEntry(p);
        if (nullptr != contained) {
            *contained = true;
        }
        return NOERROR;
    }
    if (nullptr != contained) {
        *contained = false;
        return NOERROR;
    }
    return NOERROR;
}

ECode TreeMap::EntrySet::GetSize(
    /* [out] */ Integer& size)
{
    return mOwner->GetSize(size);
}

ECode TreeMap::EntrySet::Clear()
{
    return mOwner->Clear();
}

//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_2(TreeMap::KeySet, AbstractSet, INavigableSet, ISortedSet);

TreeMap::KeySet::KeySet(
    /* [in] */ INavigableMap* map,
    /* [in] */ Boolean holdRef)
    : mMap(map), mHoldRef(holdRef)
{
    if (mHoldRef) {
        REFCOUNT_ADD(mMap);
    }
}

TreeMap::KeySet::~KeySet()
{
    if (mHoldRef) {
        REFCOUNT_RELEASE(mMap);
    }
}

ECode TreeMap::KeySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    if (ITreeMap::Probe(mMap)) {
        it = ((TreeMap*)mMap)->GetKeyIterator();
    } else {
        it = ((TreeMap::NavigableSubMap*)mMap)->GetKeyIterator();
    }
    return NOERROR;
}

ECode TreeMap::KeySet::GetDescendingIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    if (ITreeMap::Probe(mMap)) {
        it = ((TreeMap*)mMap)->GetDescendingKeyIterator();
    } else {
        it = ((TreeMap::NavigableSubMap*)mMap)->GetDescendingKeyIterator();
    }
    return NOERROR;
}

ECode TreeMap::KeySet::GetSize(
    /* [out] */ Integer& size)
{
    return IMap::Probe(mMap)->GetSize(size);
}

ECode TreeMap::KeySet::IsEmpty(
    /* [out] */ Boolean& result)
{
    return IMap::Probe(mMap)->IsEmpty(result);
}

ECode TreeMap::KeySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return IMap::Probe(mMap)->ContainsKey(obj, result);
}

ECode TreeMap::KeySet::Clear()
{
    return IMap::Probe(mMap)->Clear();
}

ECode TreeMap::KeySet::Lower(
    /* [in] */ IInterface* e,
    /* [out] */ AutoPtr<IInterface>& lowerE)
{
    return mMap->LowerKey(e, lowerE);
}

ECode TreeMap::KeySet::Floor(
    /* [in] */ IInterface* e,
    /* [out] */ AutoPtr<IInterface>& floorE)
{
    return mMap->FloorKey(e, floorE);
}

ECode TreeMap::KeySet::Ceiling(
    /* [in] */ IInterface* e,
    /* [out] */ AutoPtr<IInterface>& ceilingE)
{
    return mMap->CeilingKey(e, ceilingE);
}

ECode TreeMap::KeySet::Higher(
    /* [in] */ IInterface* e,
    /* [out] */ AutoPtr<IInterface>& higherE)
{
    return mMap->HigherKey(e, higherE);
}

ECode TreeMap::KeySet::First(
    /* [out] */ AutoPtr<IInterface>& element)
{
    return ISortedMap::Probe(mMap)->FirstKey(element);
}

ECode TreeMap::KeySet::Last(
    /* [out] */ AutoPtr<IInterface>& element)
{
    return ISortedMap::Probe(mMap)->LastKey(element);
}

ECode TreeMap::KeySet::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    return ISortedMap::Probe(mMap)->Comparator(comparator);
}

ECode TreeMap::KeySet::PollFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    AutoPtr<IMapEntry> entry;
    mMap->PollFirstEntry(entry);
    if (nullptr == entry) {
        e = nullptr;
        return NOERROR;
    }
    return entry->GetKey(e);
}

ECode TreeMap::KeySet::PollLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    AutoPtr<IMapEntry> entry;
    mMap->PollLastEntry(entry);
    if (nullptr == entry) {
        e = nullptr;
        return NOERROR;
    }
    return entry->GetKey(e);
}

ECode TreeMap::KeySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    Integer oldSize, newSize;
    GetSize(oldSize);
    IMap::Probe(mMap)->Remove(obj);
    GetSize(newSize);
    if (nullptr != contained) {
        *contained = oldSize != newSize;
    }
    return NOERROR;
}

ECode TreeMap::KeySet::SubSet(
    /* [in] */ IInterface* fromElement,
    /* [in] */ Boolean fromInclusive,
    /* [in] */ IInterface* toElement,
    /* [in] */ Boolean toInclusive,
    /* [out] */ AutoPtr<INavigableSet>& subset)
{
    AutoPtr<INavigableMap> submap;
    mMap->SubMap(fromElement, fromInclusive, toElement, toInclusive, submap);
    subset = new KeySet(submap, true);
    if (nullptr == subset)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode TreeMap::KeySet::HeadSet(
    /* [in] */ IInterface* toElement,
    /* [in] */ Boolean inclusive,
    /* [out] */ AutoPtr<INavigableSet>& headset)
{
    AutoPtr<INavigableMap> headmap;
    mMap->HeadMap(toElement, inclusive, headmap);
    headset = new KeySet(headmap, true);
    if (nullptr == headset)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode TreeMap::KeySet::TailSet(
    /* [in] */ IInterface* fromElement,
    /* [in] */ Boolean inclusive,
    /* [out] */ AutoPtr<INavigableSet>& tailset)
{
    AutoPtr<INavigableMap> tailmap;
    mMap->TailMap(fromElement, inclusive, tailmap);
    tailset = new KeySet(tailmap, true);
    if (nullptr == tailset)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode TreeMap::KeySet::SubSet(
    /* [in] */ IInterface* fromElement,
    /* [in] */ IInterface* toElement,
    /* [out] */ AutoPtr<ISortedSet>& subset)
{
    AutoPtr<INavigableSet> navSet;
    SubSet(fromElement, true, toElement, false, navSet);
    subset = std::move(navSet);
    return NOERROR;
}

ECode TreeMap::KeySet::HeadSet(
    /* [in] */ IInterface* toElement,
    /* [out] */ AutoPtr<ISortedSet>& headset)
{
    AutoPtr<INavigableSet> navSet;
    HeadSet(toElement, false, navSet);
    headset = std::move(navSet);
    return NOERROR;
}

ECode TreeMap::KeySet::TailSet(
    /* [in] */ IInterface* fromElement,
    /* [out] */ AutoPtr<ISortedSet>& tailset)
{
    AutoPtr<INavigableSet> navSet;
    TailSet(fromElement, true, navSet);
    tailset = std::move(navSet);
    return NOERROR;
}

ECode TreeMap::KeySet::DescendingSet(
    /* [out] */ AutoPtr<INavigableSet>& set)
{
    AutoPtr<INavigableMap> navMap;
    mMap->DescendingMap(navMap);
    set = new KeySet(navMap, true);
    if (nullptr == set)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode TreeMap::KeySet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    return AbstractSet::Add(obj, modified);
}

//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(TreeMap::PrivateEntryIterator, Object, IIterator);

TreeMap::PrivateEntryIterator::PrivateEntryIterator(
    /* [in] */ TreeMapEntry* first,
    /* [in] */ TreeMap* owner)
    : mNext(first), mExpectedModCount(owner->mModCount), mOwner(owner)
{
}

ECode TreeMap::PrivateEntryIterator::HasNext(
    /* [out] */ Boolean& result)
{
    result = nullptr != mNext;
    return NOERROR;
}

ECode TreeMap::PrivateEntryIterator::NextEntry(
    /* [out] */ TreeMapEntry** entry)
{
    if (nullptr == mNext) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    AutoPtr<TreeMapEntry> e = mNext;
    mNext = Successor(e);
    mLastReturned = e;
    e.MoveTo(entry);
    return NOERROR;
}

ECode TreeMap::PrivateEntryIterator::PrevEntry(
    /* [out] */ TreeMapEntry** entry)
{
    if (nullptr == mNext) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    AutoPtr<TreeMapEntry> e = mNext;
    mNext = Predecessor(e);
    mLastReturned = e;
    e.MoveTo(entry);
    return NOERROR;
}

ECode TreeMap::PrivateEntryIterator::Remove()
{
    if (nullptr == mLastReturned) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    if (nullptr != mLastReturned->mLeft && nullptr != mLastReturned->mRight) {
        mNext = mLastReturned;
    }
    mOwner->DeleteEntry(mLastReturned);
    mExpectedModCount = mOwner->mModCount;
    mLastReturned = nullptr;
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode TreeMap::EntryIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(NextEntry(&entry));
    object = (IMapEntry*)entry.Get();
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode TreeMap::ValueIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(NextEntry(&entry));
    object = entry->mValue;
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode TreeMap::KeyIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(NextEntry(&entry));
    object = entry->mKey;
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode TreeMap::DescendingKeyIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(PrevEntry(&entry));
    object = entry->mKey;
    return NOERROR;
}

ECode TreeMap::DescendingKeyIterator::Remove()
{
    if (nullptr == mLastReturned) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    mOwner->DeleteEntry(mLastReturned);
    mLastReturned = nullptr;
    mExpectedModCount = mOwner->mModCount;
    return NOERROR;
}

//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_3(TreeMap::NavigableSubMap, AbstractMap, INavigableMap, ISortedMap,
                      ISerializable);

TreeMap::NavigableSubMap::~NavigableSubMap()
{
    if (mHoldRef) {
        REFCOUNT_RELEASE(mMap);
    }
}

ECode TreeMap::NavigableSubMap::Constructor(
    /* [in] */ TreeMap* m,
    /* [in] */ Boolean fromStart,
    /* [in] */ IInterface* lo,
    /* [in] */ Boolean loInclusive,
    /* [in] */ Boolean toEnd,
    /* [in] */ IInterface* hi,
    /* [in] */ Boolean hiInclusive,
    /* [in] */ Boolean holdRef)
{
    if (!fromStart && !toEnd) {
        if (m->Compare(lo, hi) > 0) {
            Logger::E("TreeMap::NavigableSubMap", "fromKey > toKey");
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
    }

    mMap = m;
    mFromStart = fromStart;
    mLo = lo;
    mLoInclusive = loInclusive;
    mToEnd = toEnd;
    mHi = hi;
    mHiInclusive = hiInclusive;
    mHoldRef = holdRef;

    if (mHoldRef) {
        REFCOUNT_ADD(mMap);
    }

    return NOERROR;
}

Boolean TreeMap::NavigableSubMap::TooLow(
    /* [in] */ IInterface* key)
{
    if (!mFromStart) {
        Integer c = mMap->Compare(key, mLo);
        if (c < 0 || (c == 0 && !mLoInclusive)) {
            return true;
        }
    }
    return false;
}

Boolean TreeMap::NavigableSubMap::TooHigh(
    /* [in] */ IInterface* key)
{
    if (!mToEnd) {
        Integer c = mMap->Compare(key, mHi);
        if (c > 0 || (c == 0 && !mHiInclusive)) {
            return true;
        }
    }
    return false;
}

Boolean TreeMap::NavigableSubMap::InRange(
    /* [in] */ IInterface* key)
{
    return !TooLow(key) && !TooHigh(key);
}

Boolean TreeMap::NavigableSubMap::InClosedRange(
    /* [in] */ IInterface* key)
{
    return (mFromStart || mMap->Compare(key, mLo) >= 0) && (mToEnd || mMap->Compare(mHi, key) >= 0);
}

Boolean TreeMap::NavigableSubMap::InRange(
    /* [in] */ IInterface* key,
    /* [in] */ Boolean inclusive)
{
    return inclusive ? InRange(key) : InClosedRange(key);
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::NavigableSubMap::AbsLowest()
{
    AutoPtr<TreeMapEntry> e;
    if (mFromStart) {
        e = mMap->GetFirstEntry();
    } else if (mLoInclusive) {
        mMap->GetCeilingEntry(mLo, &e);
    } else {
        mMap->GetHigherEntry(mLo, &e);
    }
    return (nullptr == e || TooHigh(e->mKey)) ? nullptr : e;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::NavigableSubMap::AbsHighest()
{
    AutoPtr<TreeMapEntry> e;
    if (mToEnd) {
        e = mMap->GetLastEntry();
    } else if (mHiInclusive) {
        mMap->GetFloorEntry(mHi, &e);
    } else {
        mMap->GetLowerEntry(mHi, &e);
    }
    return (nullptr == e || TooLow(e->mKey)) ? nullptr : e;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::NavigableSubMap::AbsCeiling(
    /* [in] */ IInterface* key)
{
    if (TooLow(key)) {
        return AbsLowest();
    }
    AutoPtr<TreeMapEntry> e;
    mMap->GetCeilingEntry(key, &e);
    return (nullptr == e || TooHigh(e->mKey)) ? nullptr : e;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::NavigableSubMap::AbsHigher(
    /* [in] */ IInterface* key)
{
    if (TooLow(key)) {
        return AbsLowest();
    }
    AutoPtr<TreeMapEntry> e;
    mMap->GetHigherEntry(key, &e);
    return (nullptr == e || TooHigh(e->mKey)) ? nullptr : e;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::NavigableSubMap::AbsFloor(
    /* [in] */ IInterface* key)
{
    if (TooHigh(key)) {
        return AbsHighest();
    }
    AutoPtr<TreeMapEntry> e;
    mMap->GetFloorEntry(key, &e);
    return (nullptr == e || TooLow(e->mKey)) ? nullptr : e;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::NavigableSubMap::AbsLower(
    /* [in] */ IInterface* key)
{
    if (TooHigh(key)) {
        return AbsHighest();
    }
    AutoPtr<TreeMapEntry> e;
    mMap->GetLowerEntry(key, &e);
    return (nullptr == e || TooLow(e->mKey)) ? nullptr : e;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::NavigableSubMap::AbsHighFence()
{
    AutoPtr<TreeMapEntry> e;
    if (mToEnd) {
        return e;
    } else if (mHiInclusive) {
        mMap->GetHigherEntry(mHi, &e);
        return e;
    } else {
        mMap->GetCeilingEntry(mHi, &e);
        return e;
    }
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::NavigableSubMap::AbsLowFence()
{
    AutoPtr<TreeMapEntry> e;
    if (mFromStart) {
        return e;
    } else if (mLoInclusive) {
        mMap->GetLowerEntry(mLo, &e);
        return e;
    } else {
        mMap->GetFloorEntry(mLo, &e);
        return e;
    }
}

ECode TreeMap::NavigableSubMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    if (mFromStart && mToEnd) {
        return mMap->IsEmpty(result);
    } else {
        AutoPtr<ISet> entries;
        GetEntrySet(entries);
        return entries->IsEmpty(result);
    }
}

ECode TreeMap::NavigableSubMap::GetSize(
    /* [out] */ Integer& size)
{
    if (mFromStart && mToEnd) {
        return mMap->GetSize(size);
    } else {
        AutoPtr<ISet> entries;
        GetEntrySet(entries);
        return entries->GetSize(size);
    }
}

ECode TreeMap::NavigableSubMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    /**
     * A key that is nothing is one the comparator may well be able to
     * compare, and then it is a key like any other: whether it is refused is
     * for the comparator to say, the way TreeMap::Put leaves it to the
     * comparator. A map with no comparator has nothing to compare such a key
     * with, and that is what is refused here.
     */
    if ((nullptr == key) && (nullptr == mMap->mComparator)) {
        Logger::E("TreeMap::NavigableSubMap", "key == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(key)) {
        result = false;
        return NOERROR;
    }
    return mMap->ContainsKey(key, result);
}

ECode TreeMap::NavigableSubMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    /**
     * A key that is nothing is one the comparator may well be able to
     * compare, and then it is a key like any other: whether it is refused is
     * for the comparator to say, the way TreeMap::Put leaves it to the
     * comparator. A map with no comparator has nothing to compare such a key
     * with, and that is what is refused here.
     */
    if ((nullptr == key) && (nullptr == mMap->mComparator)) {
        Logger::E("TreeMap::NavigableSubMap", "key == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(key)) {
        Logger::E("TreeMap::NavigableSubMap", "key out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return mMap->Put(key, value, prevValue);
}

ECode TreeMap::NavigableSubMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    /**
     * A key that is nothing is one the comparator may well be able to
     * compare, and then it is a key like any other: whether it is refused is
     * for the comparator to say, the way TreeMap::Put leaves it to the
     * comparator. A map with no comparator has nothing to compare such a key
     * with, and that is what is refused here.
     */
    if ((nullptr == key) && (nullptr == mMap->mComparator)) {
        Logger::E("TreeMap::NavigableSubMap", "key == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(key)) {
        value = nullptr;
        return NOERROR;
    }
    return mMap->Get(key, value);
}

ECode TreeMap::NavigableSubMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    /**
     * A key that is nothing is one the comparator may well be able to
     * compare, and then it is a key like any other: whether it is refused is
     * for the comparator to say, the way TreeMap::Put leaves it to the
     * comparator. A map with no comparator has nothing to compare such a key
     * with, and that is what is refused here.
     */
    if ((nullptr == key) && (nullptr == mMap->mComparator)) {
        Logger::E("TreeMap::NavigableSubMap", "key == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(key)) {
        if (nullptr != prevValue) {
            *prevValue = nullptr;
        }
        return NOERROR;
    }
    return mMap->Remove(key, prevValue);
}

ECode TreeMap::NavigableSubMap::CeilingEntry(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    entry = ExportEntry(SubCeiling(key));
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::CeilingKey(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& ceilingkey)
{
    AutoPtr<TreeMapEntry> e = SubCeiling(key);
    ceilingkey = (nullptr != e) ? e->mKey : nullptr;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::HigherEntry(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    entry = ExportEntry(SubHigher(key));
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::HigherKey(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& higherkey)
{
    AutoPtr<TreeMapEntry> e = SubHigher(key);
    higherkey = (nullptr != e) ? e->mKey : nullptr;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::FloorEntry(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    entry = ExportEntry(SubFloor(key));
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::FloorKey(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& floorkey)
{
    AutoPtr<TreeMapEntry> e = SubFloor(key);
    floorkey = (nullptr != e) ? e->mKey : nullptr;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::LowerEntry(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    entry = ExportEntry(SubLower(key));
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::LowerKey(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& lowerkey)
{
    AutoPtr<TreeMapEntry> e = SubLower(key);
    lowerkey = (nullptr != e) ? e->mKey : nullptr;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::FirstKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    AutoPtr<TreeMapEntry> e = SubLowest();
    if (nullptr == e) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    key = e->mKey;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::LastKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    AutoPtr<TreeMapEntry> e = SubHighest();
    if (nullptr == e) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    key = e->mKey;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::FirstEntry(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    entry = ExportEntry(SubLowest());
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::LastEntry(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    entry = ExportEntry(SubHighest());
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::PollFirstEntry(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    AutoPtr<TreeMapEntry> e = SubLowest();
    entry = ExportEntry(e);
    if (nullptr != e) {
        mMap->DeleteEntry(e);
    }
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::PollLastEntry(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    AutoPtr<TreeMapEntry> e = SubHighest();
    entry = ExportEntry(e);
    if (nullptr != e) {
        mMap->DeleteEntry(e);
    }
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::NavigableKeySet(
    /* [out] */ AutoPtr<INavigableSet>& keyset)
{
    if (nullptr == mNavigableKeySetView) {
        mNavigableKeySetView = new KeySet(this, false);
    }
    keyset = mNavigableKeySetView;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    AutoPtr<INavigableSet> navSet;
    NavigableKeySet(navSet);
    keys = std::move(navSet);
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::DescendingKeySet(
    /* [out] */ AutoPtr<INavigableSet>& keyset)
{
    AutoPtr<INavigableMap> navMap;
    DescendingMap(navMap);
    return navMap->NavigableKeySet(keyset);
}

ECode TreeMap::NavigableSubMap::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& submap)
{
    AutoPtr<INavigableMap> navMap;
    FAIL_RETURN(SubMap(fromKey, true, toKey, false, navMap));
    submap = std::move(navMap);
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& headmap)
{
    AutoPtr<INavigableMap> navMap;
    FAIL_RETURN(HeadMap(toKey, false, navMap));
    headmap = std::move(navMap);
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [out] */ AutoPtr<ISortedMap>& tailmap)
{
    AutoPtr<INavigableMap> navMap;
    FAIL_RETURN(TailMap(fromKey, true, navMap));
    tailmap = std::move(navMap);
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode TreeMap::NavigableSubMap::EntrySetView::GetSize(
    /* [out] */ Integer& size)
{
    if (mOwner->mFromStart && mOwner->mToEnd) {
        return mOwner->mMap->GetSize(size);
    }
    if (mSize == -1 || mSizeModCount != mOwner->mMap->mModCount) {
        mSizeModCount = mOwner->mMap->mModCount;
        mSize = 0;
        AutoPtr<IIterator> i;
        GetIterator(i);
        Boolean hasNext;
        while (i->HasNext(hasNext), hasNext) {
            mSize++;
            AutoPtr<IInterface> obj;
            i->Next(obj);
        }
    }
    size = mSize;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::EntrySetView::IsEmpty(
    /* [out] */ Boolean& result)
{
    AutoPtr<TreeMapEntry> e = mOwner->AbsLowest();
    result = (nullptr == e) || mOwner->TooHigh(e->mKey);
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::EntrySetView::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IMapEntry* entry = IMapEntry::Probe(obj);
    if (nullptr == entry) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> key;
    entry->GetKey(key);
    // As with the map this is a view of: whether a key that is nothing is
    // one that can be asked about is for the comparator to say.
    if ((nullptr == key) && (nullptr == mOwner->mMap->mComparator)) {
        Logger::E("TreeMap::NavigableSubMap::EntrySetView", "key == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!mOwner->InRange(key)) {
        result = false;
        return NOERROR;
    }
    AutoPtr<TreeMapEntry> node;
    FAIL_RETURN(mOwner->mMap->GetEntry(key, &node));
    if (nullptr == node) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> nv, ev;
    node->GetValue(nv);
    entry->GetValue(ev);
    result = ValEquals(nv, ev);
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::EntrySetView::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    IMapEntry* entry = IMapEntry::Probe(obj);
    if (nullptr == entry) {
        if (nullptr != contained) {
            *contained = false;
        }
        return NOERROR;
    }
    AutoPtr<IInterface> key;
    entry->GetKey(key);
    // As with the map this is a view of: whether a key that is nothing is
    // one that can be asked about is for the comparator to say.
    if ((nullptr == key) && (nullptr == mOwner->mMap->mComparator)) {
        Logger::E("TreeMap::NavigableSubMap::EntrySetView", "key == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!mOwner->InRange(key)) {
        if (nullptr != contained) {
            *contained = false;
        }
        return NOERROR;
    }
    AutoPtr<TreeMapEntry> node;
    FAIL_RETURN(mOwner->mMap->GetEntry(key, &node));
    if (nullptr == node) {
        if (nullptr != contained) {
            *contained = false;
        }
        return NOERROR;
    }
    AutoPtr<IInterface> nv, ev;
    node->GetValue(nv);
    entry->GetValue(ev);
    if (ValEquals(nv, ev)) {
        mOwner->mMap->DeleteEntry(node);
        if (nullptr != contained) {
            *contained = true;
        }
        return NOERROR;
    }
    if (nullptr != contained) {
        *contained = false;
    }
    return NOERROR;
}

//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(TreeMap::NavigableSubMap::SubMapIterator, Object, IIterator);

TreeMap::NavigableSubMap::SubMapIterator::SubMapIterator(
    /* [in] */ TreeMapEntry* first,
    /* [in] */ TreeMapEntry* fence,
    /* [in] */ NavigableSubMap* owner)
    : mNext(first), mExpectedModCount(owner->mMap->mModCount), mOwner(owner)
{
    mFenceKey = (nullptr == fence) ? GetUNBOUNDED() : fence->mKey;
}

ECode TreeMap::NavigableSubMap::SubMapIterator::HasNext(
    /* [out] */ Boolean& result)
{
    result = nullptr != mNext && (!IInterface::Equals(mNext->mKey, mFenceKey));
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::SubMapIterator::NextEntry(
    /* [out] */ TreeMapEntry** entry)
{
    AutoPtr<TreeMapEntry> e = mNext;
    if (nullptr == e || IInterface::Equals(e->mKey, mFenceKey)) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (mOwner->mMap->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    mNext = Successor(e);
    mLastReturned = e;
    e.MoveTo(entry);
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::SubMapIterator::PrevEntry(
    /* [out] */ TreeMapEntry** entry)
{
    AutoPtr<TreeMapEntry> e = mNext;
    if (nullptr == e || IInterface::Equals(e->mKey, mFenceKey)) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (mOwner->mMap->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    mNext = Predecessor(e);
    mLastReturned = e;
    e.MoveTo(entry);
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::SubMapIterator::RemoveAscending()
{
    if (nullptr == mLastReturned) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    if (mOwner->mMap->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    if (nullptr != mLastReturned->mLeft && nullptr != mLastReturned->mRight) {
        mNext = mLastReturned;
    }
    mOwner->mMap->DeleteEntry(mLastReturned);
    mLastReturned = nullptr;
    mExpectedModCount = mOwner->mMap->mModCount;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::SubMapIterator::RemoveDescending()
{
    if (nullptr == mLastReturned) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    if (mOwner->mMap->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    mOwner->mMap->DeleteEntry(mLastReturned);
    mLastReturned = nullptr;
    mExpectedModCount = mOwner->mMap->mModCount;
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode TreeMap::NavigableSubMap::SubMapEntryIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(NextEntry(&entry));
    object = (IMapEntry*)entry.Get();
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::SubMapEntryIterator::Remove()
{
    return RemoveAscending();
}

//--------------------------------------------------------------------------

ECode TreeMap::NavigableSubMap::DescendingSubMapEntryIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(PrevEntry(&entry));
    object = (IMapEntry*)entry.Get();
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::DescendingSubMapEntryIterator::Remove()
{
    return RemoveDescending();
}

//--------------------------------------------------------------------------

ECode TreeMap::NavigableSubMap::SubMapKeyIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(NextEntry(&entry));
    object = entry->mKey;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::SubMapKeyIterator::Remove()
{
    return RemoveAscending();
}

//--------------------------------------------------------------------------

ECode TreeMap::NavigableSubMap::DescendingSubMapKeyIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<TreeMapEntry> entry;
    FAIL_RETURN(PrevEntry(&entry));
    object = entry->mKey;
    return NOERROR;
}

ECode TreeMap::NavigableSubMap::DescendingSubMapKeyIterator::Remove()
{
    return RemoveDescending();
}

//--------------------------------------------------------------------------

ECode TreeMap::AscendingSubMap::Constructor(
    /* [in] */ TreeMap* m,
    /* [in] */ Boolean fromStart,
    /* [in] */ IInterface* lo,
    /* [in] */ Boolean loInclusive,
    /* [in] */ Boolean toEnd,
    /* [in] */ IInterface* hi,
    /* [in] */ Boolean hiInclusive,
    /* [in] */ Boolean holdRef)
{
    return NavigableSubMap::Constructor(m, fromStart, lo, loInclusive, toEnd, hi, hiInclusive,
                                        holdRef);
}

ECode TreeMap::AscendingSubMap::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    return mMap->Comparator(comparator);
}

ECode TreeMap::AscendingSubMap::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ Boolean fromInclusive,
    /* [in] */ IInterface* toKey,
    /* [in] */ Boolean toInclusive,
    /* [out] */ AutoPtr<INavigableMap>& submap)
{
    if (nullptr == fromKey) {
        Logger::E("TreeMap::AscendingSubMap", "fromKey == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == toKey) {
        Logger::E("TreeMap::AscendingSubMap", "toKey == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(fromKey, fromInclusive)) {
        Logger::E("TreeMap::AscendingSubMap", "fromKey out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (!InRange(toKey, toInclusive)) {
        Logger::E("TreeMap::AscendingSubMap", "toKey out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<AscendingSubMap> map = new AscendingSubMap();
    if (nullptr == map)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(
        map->Constructor(mMap, false, fromKey, fromInclusive, false, toKey, toInclusive, true));
    submap = (INavigableMap*)map.Get();
    return NOERROR;
}

ECode TreeMap::AscendingSubMap::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [in] */ Boolean inclusive,
    /* [out] */ AutoPtr<INavigableMap>& headmap)
{
    if (nullptr == toKey) {
        Logger::E("TreeMap::AscendingSubMap", "toKey == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(toKey) &&
        !(!mToEnd && (mMap->Compare(toKey, mHi) == 0) && !mHiInclusive && !inclusive)) {
        Logger::E("TreeMap::AscendingSubMap", "toKey out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<AscendingSubMap> map = new AscendingSubMap();
    if (nullptr == map)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(
        map->Constructor(mMap, mFromStart, mLo, mLoInclusive, false, toKey, inclusive, true));
    headmap = (INavigableMap*)map.Get();
    return NOERROR;
}

ECode TreeMap::AscendingSubMap::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ Boolean inclusive,
    /* [out] */ AutoPtr<INavigableMap>& tailmap)
{
    if (nullptr == fromKey) {
        Logger::E("TreeMap::AscendingSubMap", "fromKey == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(fromKey) &&
        !(!mFromStart && (mMap->Compare(fromKey, mLo) == 0) && !mLoInclusive && !inclusive)) {
        Logger::E("TreeMap::AscendingSubMap", "fromKey out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<AscendingSubMap> map = new AscendingSubMap();
    if (nullptr == map)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(map->Constructor(mMap, false, fromKey, inclusive, mToEnd, mHi, mHiInclusive, true));
    tailmap = (INavigableMap*)map.Get();
    return NOERROR;
}

ECode TreeMap::AscendingSubMap::DescendingMap(
    /* [out] */ AutoPtr<INavigableMap>& map)
{
    if (nullptr == mDescendingMapView) {
        AutoPtr<DescendingSubMap> submap = new DescendingSubMap();
        if (nullptr == submap)
            return E_OUT_OF_MEMORY_ERROR;

        FAIL_RETURN(submap->Constructor(mMap, mFromStart, mLo, mLoInclusive, mToEnd, mHi,
                                        mHiInclusive, mHoldRef));
        mDescendingMapView = (INavigableMap*)submap.Get();
    }
    map = mDescendingMapView;
    return NOERROR;
}

AutoPtr<IIterator> TreeMap::AscendingSubMap::GetKeyIterator()
{
    return new SubMapKeyIterator(AbsLowest(), AbsHighFence(), this);
}

AutoPtr<IIterator> TreeMap::AscendingSubMap::GetDescendingKeyIterator()
{
    return new DescendingSubMapKeyIterator(AbsHighest(), AbsLowFence(), this);
}

ECode TreeMap::AscendingSubMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    if (nullptr == mEntrySetView) {
        mEntrySetView = new AscendingEntrySetView(this);

        if (nullptr == mEntrySetView)
            return E_OUT_OF_MEMORY_ERROR;
    }
    entries = (ISet*)mEntrySetView.Get();
    return NOERROR;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::AscendingSubMap::SubLowest()
{
    return AbsLowest();
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::AscendingSubMap::SubHighest()
{
    return AbsHighest();
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::AscendingSubMap::SubCeiling(
    /* [in] */ IInterface* key)
{
    return AbsCeiling(key);
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::AscendingSubMap::SubHigher(
    /* [in] */ IInterface* key)
{
    return AbsHigher(key);
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::AscendingSubMap::SubFloor(
    /* [in] */ IInterface* key)
{
    return AbsFloor(key);
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::AscendingSubMap::SubLower(
    /* [in] */ IInterface* key)
{
    return AbsLower(key);
}

//--------------------------------------------------------------------------

ECode TreeMap::AscendingSubMap::AscendingEntrySetView::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new SubMapEntryIterator(mOwner->AbsLowest(), mOwner->AbsHighFence(), mOwner);
    if (nullptr == it)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

//--------------------------------------------------------------------------

ECode TreeMap::DescendingSubMap::Constructor(
    /* [in] */ TreeMap* m,
    /* [in] */ Boolean fromStart,
    /* [in] */ IInterface* lo,
    /* [in] */ Boolean loInclusive,
    /* [in] */ Boolean toEnd,
    /* [in] */ IInterface* hi,
    /* [in] */ Boolean hiInclusive,
    /* [in] */ Boolean holdRef)
{
    mReverseComparator = Collections::ReverseOrder(m->mComparator);

    return NavigableSubMap::Constructor(m, fromStart, lo, loInclusive, toEnd, hi, hiInclusive,
                                        holdRef);
}

ECode TreeMap::DescendingSubMap::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    comparator = mReverseComparator;
    return NOERROR;
}

ECode TreeMap::DescendingSubMap::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ Boolean fromInclusive,
    /* [in] */ IInterface* toKey,
    /* [in] */ Boolean toInclusive,
    /* [out] */ AutoPtr<INavigableMap>& submap)
{
    if (nullptr == fromKey) {
        Logger::E("TreeMap::DescendingSubMap", "fromKey == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == toKey) {
        Logger::E("TreeMap::DescendingSubMap", "toKey == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(fromKey, fromInclusive)) {
        Logger::E("TreeMap::DescendingSubMap", "fromKey out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (!InRange(toKey, toInclusive)) {
        Logger::E("TreeMap::DescendingSubMap", "toKey out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<DescendingSubMap> map = new DescendingSubMap();
    if (nullptr == map)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(
        map->Constructor(mMap, false, toKey, toInclusive, false, fromKey, fromInclusive, true));
    submap = (INavigableMap*)map.Get();
    return NOERROR;
}

ECode TreeMap::DescendingSubMap::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [in] */ Boolean inclusive,
    /* [out] */ AutoPtr<INavigableMap>& headmap)
{
    if (nullptr == toKey) {
        Logger::E("TreeMap::DescendingSubMap", "toKey == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(toKey) &&
        !(!mFromStart && mMap->Compare(toKey, mLo) == 0 && !mLoInclusive && !inclusive)) {
        Logger::E("TreeMap::DescendingSubMap", "toKey out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<DescendingSubMap> map = new DescendingSubMap();
    if (nullptr == map)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(map->Constructor(mMap, false, toKey, inclusive, mToEnd, mHi, mHiInclusive, true));
    headmap = (INavigableMap*)map.Get();
    return NOERROR;
}

ECode TreeMap::DescendingSubMap::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ Boolean inclusive,
    /* [out] */ AutoPtr<INavigableMap>& tailmap)
{
    if (nullptr == fromKey) {
        Logger::E("TreeMap::DescendingSubMap", "fromKey == nullptr");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (!InRange(fromKey) &&
        !(!mToEnd && mMap->Compare(fromKey, mHi) == 0 && !mHiInclusive && !inclusive)) {
        Logger::E("TreeMap::DescendingSubMap", "fromKey out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<DescendingSubMap> map = new DescendingSubMap();
    if (nullptr == map)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(
        map->Constructor(mMap, mFromStart, mLo, mLoInclusive, false, fromKey, inclusive, true));
    tailmap = (INavigableMap*)map.Get();
    return NOERROR;
}

ECode TreeMap::DescendingSubMap::DescendingMap(
    /* [out] */ AutoPtr<INavigableMap>& map)
{
    if (nullptr == mDescendingMapView) {
        AutoPtr<AscendingSubMap> submap = new AscendingSubMap();
        submap->Constructor(mMap, mFromStart, mLo, mLoInclusive, mToEnd, mHi, mHiInclusive,
                            mHoldRef);
        mDescendingMapView = (INavigableMap*)submap.Get();
    }
    map = mDescendingMapView;
    return NOERROR;
}

AutoPtr<IIterator> TreeMap::DescendingSubMap::GetKeyIterator()
{
    return new DescendingSubMapKeyIterator(AbsHighest(), AbsLowFence(), this);
}

AutoPtr<IIterator> TreeMap::DescendingSubMap::GetDescendingKeyIterator()
{
    return new SubMapKeyIterator(AbsLowest(), AbsHighFence(), this);
}

ECode TreeMap::DescendingSubMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    if (nullptr == mEntrySetView) {
        mEntrySetView = new DescendingEntrySetView(this);

        if (nullptr == mEntrySetView)
            return E_OUT_OF_MEMORY_ERROR;
    }
    entries = (ISet*)mEntrySetView.Get();
    return NOERROR;
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::DescendingSubMap::SubLowest()
{
    return AbsHighest();
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::DescendingSubMap::SubHighest()
{
    return AbsLowest();
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::DescendingSubMap::SubCeiling(
    /* [in] */ IInterface* key)
{
    return AbsFloor(key);
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::DescendingSubMap::SubHigher(
    /* [in] */ IInterface* key)
{
    return AbsLower(key);
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::DescendingSubMap::SubFloor(
    /* [in] */ IInterface* key)
{
    return AbsCeiling(key);
}

AutoPtr<TreeMap::TreeMapEntry> TreeMap::DescendingSubMap::SubLower(
    /* [in] */ IInterface* key)
{
    return AbsHigher(key);
}

//--------------------------------------------------------------------------

ECode TreeMap::DescendingSubMap::DescendingEntrySetView::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new DescendingSubMapEntryIterator(mOwner->AbsHighest(), mOwner->AbsLowFence(), mOwner);
    return NOERROR;
}

//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_2(TreeMap::SubMapInternal, AbstractMap, ISortedMap, ISerializable);

ECode TreeMap::SubMapInternal::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    return E_INTERNAL_ERROR;
}

ECode TreeMap::SubMapInternal::LastKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    return E_INTERNAL_ERROR;
}

ECode TreeMap::SubMapInternal::FirstKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    return E_INTERNAL_ERROR;
}

ECode TreeMap::SubMapInternal::SubMap(
    /* [in] */ IInterface* fromKey,
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& submap)
{
    return E_INTERNAL_ERROR;
}

ECode TreeMap::SubMapInternal::HeadMap(
    /* [in] */ IInterface* toKey,
    /* [out] */ AutoPtr<ISortedMap>& headmap)
{
    return E_INTERNAL_ERROR;
}

ECode TreeMap::SubMapInternal::TailMap(
    /* [in] */ IInterface* fromKey,
    /* [out] */ AutoPtr<ISortedMap>& tailmap)
{
    return E_INTERNAL_ERROR;
}

ECode TreeMap::SubMapInternal::Comparator(
    /* [out] */ AutoPtr<IComparator>& comparator)
{
    return E_INTERNAL_ERROR;
}

//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(TreeMap::TreeMapEntry, SyncObject, IMapEntry);

ECode TreeMap::TreeMapEntry::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    key = mKey;
    return NOERROR;
}

ECode TreeMap::TreeMapEntry::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = mValue;
    return NOERROR;
}

ECode TreeMap::TreeMapEntry::SetValue(
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr != prevValue) {
        *prevValue = mValue;
        REFCOUNT_ADD(*prevValue);
    }
    mValue = value;
    return NOERROR;
}

ECode TreeMap::TreeMapEntry::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IMapEntry* other = IMapEntry::Probe(obj);
    if (nullptr == other) {
        result = false;
        return NOERROR;
    }

    AutoPtr<IInterface> otherKey, otherValue;
    other->GetKey(otherKey);
    other->GetValue(otherValue);
    result = ValEquals(mKey, otherKey) && ValEquals(mValue, otherValue);
    return NOERROR;
}

ECode TreeMap::TreeMapEntry::GetHashCode(
    /* [out] */ Long& hash)
{
    Long keyHash = 0;
    Long valueHash = 0;
    if (nullptr != IObject::Probe(mKey)) {
        IObject::Probe(mKey)->GetHashCode(keyHash);
    }
    if (nullptr != IObject::Probe(mValue)) {
        IObject::Probe(mValue)->GetHashCode(valueHash);
    }
    hash = keyHash ^ valueHash;
    return NOERROR;
}

ECode TreeMap::TreeMapEntry::ToString(
    /* [out] */ String& str)
{
    str = Object::ToString(mKey) + "=" + Object::ToString(mValue);
    return NOERROR;
}

}  // namespace util
}  // namespace como
