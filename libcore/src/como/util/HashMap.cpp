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
#include "como/core/Math.h"
#include "como/util/HashMap.h"
#include <como/util/ElementEquals.h>
#include "como/util/TreeNode.h"
#include "como.core.IInteger.h"
#include "como.util.IIterator.h"
#include <comolog.h>

using como::core::IID_ICloneable;
using como::core::IInteger;
using como::core::Math;
using como::io::IID_ISerializable;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_3(HashMap, AbstractMap, IHashMap, ICloneable, ISerializable);

HashMap::~HashMap()
{
    if (mTable.IsNull()) {
        return;
    }

    for (Integer i = 0;  i < mTable.GetLength();  i++) {
        if (nullptr != mTable[i]) {
            /**
             * Set() gives back the reference the table took in Put()/Resize():
             * Array<T>::Set is AssignFunc, which releases what the slot held
             * before it takes the new value. Releasing it by hand as well was
             * one release too many - the node was freed here and then released
             * again through the slot, which is the crash this cost at exit.
             */
            mTable.Set(i, nullptr);
        }
    }
}

ECode HashMap::Hash(
    /* [in] */ IInterface* key,
    /* [out] */ Integer& hash)
{
    if (nullptr == key) {
        hash = 0;
        return NOERROR;
    }

    // java's hash(Object key) asks key.hashCode(); a refusal travels out
    // of put/get/remove instead of being swallowed into a wrong bucket
    // (B231).
    Long raw = 0;
    FAIL_RETURN(como::util::ElementHashCode(key, raw));
    Integer h = static_cast<Integer>(raw);
    hash = h ^ (static_cast<UInteger>(h) >> 16);
    return NOERROR;
}

Integer HashMap::CompareComparables(
    /* [in] */ IInterface* k,
    /* [in] */ IInterface* x)
{
    if (nullptr == x || nullptr == IComparable::Probe(x)) {
        return 0;
    }

    // `k` is compared as a comparable only if it really is one.
    IComparable* kc = IComparable::Probe(k);
    if (nullptr == kc) {
        return 0;
    }

    Integer result = 0;
    kc->CompareTo(x, result);
    return result;
}

Integer HashMap::TableSizeFor(
    /* [in] */ Integer cap)
{
    Integer n = cap - 1;
    n |= (static_cast<UInteger>(n) >> 1);
    n |= (static_cast<UInteger>(n) >> 2);
    n |= (static_cast<UInteger>(n) >> 4);
    n |= (static_cast<UInteger>(n) >> 8);
    n |= (static_cast<UInteger>(n) >> 16);
    if (n < 0) {
        return 1;
    }
    return (n >= MAXIMUM_CAPACITY) ? MAXIMUM_CAPACITY : n + 1;
}

ECode HashMap::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Float loadFactor)
{
    if (initialCapacity < 0) {
        Logger::E("HashMap", "Illegal initial capacity: %d", initialCapacity);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (initialCapacity > MAXIMUM_CAPACITY) {
        initialCapacity = MAXIMUM_CAPACITY;
    }
    if (loadFactor <= 0 || Math::IsNaN(loadFactor)) {
        Logger::E("HashMap", "Illegal load factor: %f", loadFactor);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mLoadFactor = loadFactor;
    mThreshold = TableSizeFor(initialCapacity);
    return NOERROR;
}

ECode HashMap::Constructor(
    /* [in] */ Integer initialCapacity)
{
    return Constructor(initialCapacity, DEFAULT_LOAD_FACTOR);
}

ECode HashMap::Constructor()
{
    mLoadFactor = DEFAULT_LOAD_FACTOR;
    return NOERROR;
}

ECode HashMap::Constructor(
    /* [in] */ IMap* m)
{
    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    mLoadFactor = DEFAULT_LOAD_FACTOR;
    return PutMapEntries(m, false);
}

ECode HashMap::PutMapEntries(
    /* [in] */ IMap* m,
    /* [in] */ Boolean evict)
{
    // java's putMapEntries dereferences the map it is given and then walks what
    // m.entrySet() answers, so nothing where a map should be is a
    // NullPointerException - and so is a map that says it holds pairs but
    // hands over nowhere to read them from. Both used to be answered "done",
    // with nothing copied, which is the one thing a caller cannot tell from
    // "there was nothing to copy".
    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer s = 0;
    FAIL_RETURN(m->GetSize(s));
    if (s == 0) {
        return NOERROR;
    }

    if (mTable.IsNull()) {
        Float ft = (static_cast<Float>(s) / mLoadFactor) + 1.0f;
        Integer t = (ft < static_cast<Float>(MAXIMUM_CAPACITY)) ? static_cast<Integer>(ft)
                                                                : MAXIMUM_CAPACITY;
        if (t > mThreshold) {
            mThreshold = TableSizeFor(t);
        }
    } else if (s > mThreshold) {
        Resize();
    }

    AutoPtr<ISet> entries;
    FAIL_RETURN(m->GetEntrySet(entries));
    if (nullptr == entries) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IIterator> it;
    FAIL_RETURN(entries->GetIterator(it));
    if (nullptr == it) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    while (true) {
        Boolean hasNext = false;
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }

        AutoPtr<IInterface> o;
        FAIL_RETURN(it->Next(o));
        IMapEntry* e = IMapEntry::Probe(o);
        if (nullptr == e) {
            break;
        }

        AutoPtr<IInterface> key;
        AutoPtr<IInterface> value;
        e->GetKey(key);
        e->GetValue(value);
        AutoPtr<IInterface> gone;
        Integer keyHash = 0;
        FAIL_RETURN(Hash(key, keyHash));
        FAIL_RETURN(PutVal(keyHash, key, value, false, evict, gone));
    }
    return NOERROR;
}

ECode HashMap::GetSize(
    /* [out] */ Integer& size)
{
    size = mSize;
    return NOERROR;
}

ECode HashMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    result = (mSize == 0);
    return NOERROR;
}

ECode HashMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    AutoPtr<Node> e;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(GetNode(keyHash, key, e));
    value = (nullptr == e) ? nullptr : e->mValue;
    return NOERROR;
}

ECode HashMap::GetNode(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<Node>& node)
{
    node = nullptr;

    Array<Node*>& tab = mTable;
    Integer n = tab.IsNull() ? 0 : tab.GetLength();
    if (n == 0) {
        return NOERROR;
    }

    AutoPtr<Node> first = tab[(n - 1) & hash];
    if (nullptr == first) {
        return NOERROR;
    }

    // Always check the first node. What the key's own equals refuses comes
    // out of here (B203), not read as "not this one".
    AutoPtr<IInterface> k = first->mKey;
    Boolean keySame = false;
    if (first->mHash == hash) {
        FAIL_RETURN(ElementEquals(key, k, keySame));
        if (keySame) {
            node = first;
            return NOERROR;
        }
    }

    AutoPtr<Node> e = first->mNext;
    if (nullptr == e) {
        return NOERROR;
    }
    if (TreeNode::IsTreeNode(first)) {
        AutoPtr<TreeNode> treeNode;
        FAIL_RETURN(static_cast<TreeNode*>(first.Get())->GetTreeNode(hash, key, treeNode));
        node = treeNode;
        return NOERROR;
    }

    do {
        k = e->mKey;
        Boolean same = false;
        if (e->mHash == hash) {
            FAIL_RETURN(ElementEquals(key, k, same));
            if (same) {
                node = e;
                return NOERROR;
            }
        }
        e = e->mNext;
    } while (nullptr != e);

    return NOERROR;
}

ECode HashMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    AutoPtr<Node> node;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(GetNode(keyHash, key, node));
    result = (nullptr != node);
    return NOERROR;
}

ECode HashMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    AutoPtr<IInterface> v;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(PutVal(keyHash, key, value, false, true, v));
    if (nullptr != prevValue) {
        v.MoveTo(prevValue);
    }

    return NOERROR;
}

ECode HashMap::PutVal(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ Boolean onlyIfAbsent,
    /* [in] */ Boolean evict,
    /* [out] */ AutoPtr<IInterface>& oldValue)
{
    oldValue = nullptr;

    Array<Node*>& tab = mTable;
    if (tab.IsNull() || tab.GetLength() == 0) {
        tab = Resize();
        if (tab.GetLength() == 0) {
            /**
             * There is no table to put it in, and the width of one is what
             * the place in it is worked out from: with no width there is no
             * place. Nothing is put in, and nothing is said to have been.
             */
            return NOERROR;
        }
    }

    Integer n = tab.GetLength();
    Integer i = (n - 1) & hash;
    AutoPtr<Node> p = tab[i];
    if (nullptr == p) {
        {
            /**
             * The table takes over the one strong reference NewNode() produced.
             *
             * Moving it out (instead of AddRef'ing and letting the AutoPtr drop
             * its own reference) keeps exactly one owner for the slot: the
             * previous code left two, and the extra one made Clear()/treeify's
             * hand-over release the node out from under mTable.
             */
            AutoPtr<Node> node = NewNode(hash, key, value, nullptr);
            // Set() keeps a reference of its own; `node` gives back the one it
            // was made with when this block ends, and the slot owns one.
            tab.Set(i, node.Get());
        }
    } else {
        AutoPtr<Node> e;
        AutoPtr<IInterface> k = p->mKey;
        Boolean keySame = false;
        if (p->mHash == hash) {
            FAIL_RETURN(ElementEquals(key, k, keySame));
            if (keySame) {
                e = p;
            }
        }
        if (nullptr == e) {
            if (TreeNode::IsTreeNode(p)) {
                AutoPtr<TreeNode> treeNode;
                FAIL_RETURN(static_cast<TreeNode*>(p.Get())->PutTreeVal(this, tab, hash, key, value, treeNode));
                e = treeNode;
            } else {
                Integer binCount = 0;
                while (true) {
                    e = p->mNext;
                    if (nullptr == e) {
                        p->mNext = NewNode(hash, key, value, nullptr);
                        if (binCount >= TREEIFY_THRESHOLD - 1) {
                            TreeifyBin(tab, hash);
                        }
                        break;
                    }

                    k = e->mKey;
                    Boolean same = false;
                    if (e->mHash == hash) {
                        FAIL_RETURN(ElementEquals(key, k, same));
                        if (same) {
                            break;
                        }
                    }
                    p = e;
                    ++binCount;
                }
            }
        }

        if (nullptr != e) {
            AutoPtr<IInterface> previous = e->mValue;
            if (!onlyIfAbsent || nullptr == previous) {
                e->mValue = value;
            }
            AfterNodeAccess(e);
            oldValue = previous;
            return NOERROR;
        }
    }

    ++mModCount;
    if (++mSize > mThreshold) {
        Resize();
    }
    AfterNodeInsertion(evict);
    return NOERROR;
}

Array<HashMap::Node*> HashMap::Resize()
{
    Array<Node*> oldTab = mTable;
    Integer oldCap = oldTab.IsNull() ? 0 : oldTab.GetLength();
    Integer oldThr = mThreshold;
    Integer newCap = 0;
    Integer newThr = 0;
    if (oldCap > 0) {
        if (oldCap >= MAXIMUM_CAPACITY) {
            mThreshold = IInteger::MAX_VALUE;
            return oldTab;
        }

        newCap = oldCap << 1;
        if (newCap < MAXIMUM_CAPACITY && oldCap >= DEFAULT_INITIAL_CAPACITY) {
            newThr = oldThr << 1;
        }
    } else if (oldThr > 0) {
        newCap = oldThr;
    } else {
        newCap = DEFAULT_INITIAL_CAPACITY;
        newThr = static_cast<Integer>(DEFAULT_LOAD_FACTOR * DEFAULT_INITIAL_CAPACITY);
    }
    if (newThr == 0) {
        Float ft = static_cast<Float>(newCap) * mLoadFactor;
        newThr = (newCap < MAXIMUM_CAPACITY && ft < static_cast<Float>(MAXIMUM_CAPACITY))
                     ? static_cast<Integer>(ft)
                     : IInteger::MAX_VALUE;
    }

    mThreshold = newThr;
    Array<Node*> newTab(newCap);
    if (newTab.IsNull()) {
        /**
         * There was not enough for the wider table, so the one that is here
         * stays, with the count it rehashes at: a table that cannot grow is
         * still a table, and what is in it is still in it. Putting an empty
         * one in its place would have emptied it.
         */
        mThreshold = oldThr;
        return oldTab;
    }
    mTable = newTab;
    if (oldTab.IsNull()) {
        return newTab;
    }

    for (Integer j = 0; j < oldCap; ++j) {
        AutoPtr<Node> e = oldTab[j];
        if (nullptr == e) {
            continue;
        }
        oldTab.Set(j, nullptr);

        if (nullptr == e->mNext) {
            newTab.Set(e->mHash & (newCap - 1), e);
        } else if (TreeNode::IsTreeNode(e)) {
            static_cast<TreeNode*>(e.Get())->Split(this, newTab, j, oldCap);
        } else {
            // Node::mNext is an AutoPtr<Node>, so the head/tail of the lo/hi
            // lists must also hold a reference. Otherwise, when loTail->mNext
            // is relinked, the node it used to point at (which is now owned
            // by the other list) may drop to a zero refcount and be destroyed
            // while hiHead/hiTail still reference it. Same approach as
            // TreeNode::Split().
            AutoPtr<Node> loHead;
            AutoPtr<Node> loTail;
            AutoPtr<Node> hiHead;
            AutoPtr<Node> hiTail;
            // The node that follows is held by a reference of its own:
            // as the two lists are rebuilt, the mNext of the node it
            // was taken from is written over, and a bare pointer may
            // be left holding a node that nothing holds any more.
            AutoPtr<Node> next;
            do {
                next = e->mNext;
                if ((e->mHash & oldCap) == 0) {
                    if (nullptr == loTail) {
                        loHead = e;
                    } else {
                        loTail->mNext = e;
                    }
                    loTail = e;
                } else {
                    if (nullptr == hiTail) {
                        hiHead = e;
                    } else {
                        hiTail->mNext = e;
                    }
                    hiTail = e;
                }
                e = next;
            } while (nullptr != e);

            if (nullptr != loTail) {
                loTail->mNext = nullptr;
                newTab.Set(j, loHead);
            }
            if (nullptr != hiTail) {
                hiTail->mNext = nullptr;
                newTab.Set(j + oldCap, hiHead);
            }
        }
    }
    return newTab;
}

void HashMap::TreeifyBin(
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Integer hash)
{
    Integer n = tab.IsNull() ? 0 : tab.GetLength();
    if (n < MIN_TREEIFY_CAPACITY) {
        Resize();
        return;
    }

    Integer index = (n - 1) & hash;
    // Keep the old head around: the slot holds a reference on it that must be
    // given back once the slot points at the tree instead.
    Node *oldHead = tab[index];
    AutoPtr<Node> e = oldHead;
    if (nullptr == e) {
        return;
    }

    AutoPtr<TreeNode> hd;
    AutoPtr<TreeNode> tl;
    do {
        AutoPtr<TreeNode> p = ReplacementTreeNode(e, nullptr);
        if (nullptr == tl) {
            hd = p;
        } else {
            p->mPrev = tl;
            tl->mNext = p;
        }
        tl = p;
        e = e->mNext;
    } while (nullptr != e);

    /**
     * The slot takes the tree: Set() adds one reference to the new head and
     * gives back the one it held on the old head, so `hd` drops out cleanly at
     * the end and `oldHead` - still held by `e` - is not released again here.
     */
    tab.Set(index, hd.Get());
    if (nullptr != hd) {
        hd->Treeify(tab);
    }

}

ECode HashMap::PutAll(
    /* [in] */ IMap* m)
{
    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    return PutMapEntries(m, true);
}

ECode HashMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    AutoPtr<Node> e;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(RemoveNode(keyHash, key, nullptr, false, true, e));
    if (nullptr != prevValue) {
        *prevValue = (nullptr == e) ? nullptr : e->mValue;
        REFCOUNT_ADD(*prevValue);
    }
    return NOERROR;
}

ECode HashMap::RemoveNode(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ Boolean matchValue,
    /* [in] */ Boolean movable,
    /* [out] */ AutoPtr<Node>& node)
{
    node = nullptr;

    Array<Node*>& tab = mTable;
    Integer n = tab.IsNull() ? 0 : tab.GetLength();
    if (n == 0) {
        return NOERROR;
    }

    Integer index = (n - 1) & hash;
    AutoPtr<Node> p = tab[index];
    if (nullptr == p) {
        return NOERROR;
    }

    AutoPtr<Node> found;
    AutoPtr<IInterface> k = p->mKey;
    Boolean keySame = false;
    if (p->mHash == hash) {
        FAIL_RETURN(ElementEquals(key, k, keySame));
        if (keySame) {
            found = p;
        }
    }
    if (nullptr == found) {
        AutoPtr<Node> e = p->mNext;
        if (nullptr != e) {
            if (TreeNode::IsTreeNode(p)) {
                AutoPtr<TreeNode> treeNode;
                FAIL_RETURN(static_cast<TreeNode*>(p.Get())->GetTreeNode(hash, key, treeNode));
                found = treeNode;
            } else {
                do {
                    k = e->mKey;
                    Boolean same = false;
                    if (e->mHash == hash) {
                        FAIL_RETURN(ElementEquals(key, k, same));
                        if (same) {
                            found = e;
                            break;
                        }
                    }
                    p = e;
                    e = e->mNext;
                } while (nullptr != e);
            }
        }
    }

    if (nullptr == found) {
        return NOERROR;
    }
    if (matchValue) {
        AutoPtr<IInterface> v = found->mValue;
        if (!IInterface::Equals(v, value) && (nullptr == value || !Object::Equals(value, v))) {
            return NOERROR;
        }
    }

    if (TreeNode::IsTreeNode(found)) {
        static_cast<TreeNode*>(found.Get())->RemoveTreeNode(this, tab, movable);
    } else if (found == p) {
        Node *next = found->mNext.Get();
        /**
         * Set() does both halves of the hand-over: it gives the successor the
         * reference the slot held on `found`, and gives back that same
         * reference in the same call. Doing either by hand as well drops a
         * reference too many - that is the segfault a random put/get/remove
         * walk found.
         */
        tab.Set(index, next);
    } else {
        // AutoPtr assignment moves the chain reference from p to found->mNext;
        // it releases `found` as it goes. A middle node has no slot reference of
        // its own -- only the slot's head does -- so releasing it here would
        // drop one reference too many.
        p->mNext = found->mNext;
    }

    ++mModCount;
    --mSize;
    AfterNodeRemoval(found);
    node = found;

    return NOERROR;
}

ECode HashMap::Clear()
{
    ++mModCount;
    if (!mTable.IsNull() && mSize > 0) {
        mSize = 0;
        for (Integer i = 0;  i < mTable.GetLength();  i++) {
            if (nullptr != mTable[i]) {
                // Set() gives back the reference the table took (see ~HashMap).
                mTable.Set(i, nullptr);
            }
        }
    }
    return NOERROR;
}

ECode HashMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    if (!mTable.IsNull() && mSize > 0) {
        for (Integer i = 0;  i < mTable.GetLength();  i++) {
            for (AutoPtr<Node> e = mTable[i]; nullptr != e; e = e->mNext) {
                AutoPtr<IInterface> v = e->mValue;
                Boolean valueSame = false;
                FAIL_RETURN(ElementEquals(value, v, valueSame));
                if (valueSame) {
                    result = true;
                    return NOERROR;
                }
            }
        }
    }

    result = false;
    return NOERROR;
}

ECode HashMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    /**
     * The view is made once and kept weakly (see the member's note).
     *
     * Held weakly, asking twice answers the same object for as long as
     * anybody holds it, and a view nobody holds any more is made again; the
     * table is never the one keeping the view alive, and so never kept alive
     * by it either.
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

    AutoPtr<KeySet> view = new KeySet(this);
    if (nullptr == view) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ISet*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mKeySetView);
    }
    keys = (ISet*)view.Get();

    return NOERROR;
}

ECode HashMap::GetValues(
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

    AutoPtr<Values> view = new Values(this);
    if (nullptr == view) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ICollection*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mValuesView);
    }
    values = (ICollection*)view.Get();

    return NOERROR;
}

ECode HashMap::GetEntrySet(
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

    AutoPtr<EntrySet> view = new EntrySet(this);
    if (nullptr == view) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ISet*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mEntrySetView);
    }
    entries = (ISet*)view.Get();

    return NOERROR;
}

ECode HashMap::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    AutoPtr<IInterface> v;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(PutVal(keyHash, key, value, true, true, v));
    if (nullptr != prevValue) {
        v.MoveTo(prevValue);
    }
    return NOERROR;
}

ECode HashMap::CloneImpl(
    /* [in] */ IHashMap* newObj)
{
    HashMap* clone = static_cast<HashMap*>(newObj);
    clone->mLoadFactor = mLoadFactor;
    clone->Reinitialize();
    return clone->PutMapEntries(this, false);
}

Float HashMap::GetLoadFactor()
{
    return mLoadFactor;
}

Integer HashMap::GetCapacity()
{
    if (!mTable.IsNull()) {
        return mTable.GetLength();
    }
    return (mThreshold > 0) ? mThreshold : DEFAULT_INITIAL_CAPACITY;
}

AutoPtr<HashMap::Node> HashMap::NewNode(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ Node* next)
{
    return new Node(hash, key, value, next);
}

AutoPtr<HashMap::Node> HashMap::ReplacementNode(
    /* [in] */ Node* p,
    /* [in] */ Node* next)
{
    return new Node(p->mHash, p->mKey, p->mValue, next);
}

AutoPtr<TreeNode> HashMap::NewTreeNode(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ Node* next)
{
    return new TreeNode(hash, key, value, next);
}

AutoPtr<TreeNode> HashMap::ReplacementTreeNode(
    /* [in] */ Node* p,
    /* [in] */ Node* next)
{
    return new TreeNode(p->mHash, p->mKey, p->mValue, next);
}

void HashMap::Reinitialize()
{
    mTable.Clear();
    mModCount = 0;
    mThreshold = 0;
    mSize = 0;
}

ECode HashMap::AfterNodeAccess(
    /* [in] */ Node* p)
{
    return NOERROR;
}

ECode HashMap::AfterNodeInsertion(
    /* [in] */ Boolean evict)
{
    return NOERROR;
}

ECode HashMap::AfterNodeRemoval(
    /* [in] */ Node* p)
{
    return NOERROR;
}

ECode HashMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return AbstractMap::Equals(obj, result);
}

ECode HashMap::GetHashCode(
    /* [out] */ Long& hash)
{
    return AbstractMap::GetHashCode(hash);
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(HashMap::Node, Object, IMapEntry);

ECode HashMap::Node::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    key = mKey;
    return NOERROR;
}

ECode HashMap::Node::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = mValue;
    return NOERROR;
}

ECode HashMap::Node::ToString(
    /* [out] */ String& str)
{
    // java: key + "=" + value, with a null field written as "null"; a
    // refusal from either one travels out (B230).
    String keyText;
    AutoPtr<IObject> keyObject = IObject::Probe(mKey);
    if (nullptr != keyObject.Get()) {
        FAIL_RETURN(keyObject->ToString(keyText));
    }
    else {
        keyText = "null";
    }
    String valueText;
    AutoPtr<IObject> valueObject = IObject::Probe(mValue);
    if (nullptr != valueObject.Get()) {
        FAIL_RETURN(valueObject->ToString(valueText));
    }
    else {
        valueText = "null";
    }
    str = keyText + "=" + valueText;
    return NOERROR;
}

ECode HashMap::Node::GetHashCode(
    /* [out] */ Long& hash)
{
    // java: key.hashCode() ^ value.hashCode(); null counts as zero, and a
    // refusal from either one travels out (B230).
    Long keyHash = 0;
    Long valueHash = 0;
    if (nullptr != mKey.Get()) {
        FAIL_RETURN(como::util::ElementHashCode(mKey, keyHash));
    }
    if (nullptr != mValue.Get()) {
        FAIL_RETURN(como::util::ElementHashCode(mValue, valueHash));
    }
    hash = keyHash ^ valueHash;
    return NOERROR;
}

ECode HashMap::Node::SetValue(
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

ECode HashMap::Node::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (IInterface::Equals(obj, static_cast<IMapEntry*>(this))) {
        result = true;
        return NOERROR;
    }

    IMapEntry* e = IMapEntry::Probe(obj);
    if (nullptr != e) {
        AutoPtr<IInterface> key;
        AutoPtr<IInterface> value;
        FAIL_RETURN(e->GetKey(key));
        FAIL_RETURN(e->GetValue(value));
        Boolean keySame = false;
        Boolean valueSame = false;
        FAIL_RETURN(ElementEquals(mKey, key, keySame));
        FAIL_RETURN(ElementEquals(mValue, value, valueSame));
        if (keySame && valueSame) {
            result = true;
            return NOERROR;
        }
    }

    result = false;
    return NOERROR;
}

//------------------------------------------------------------------------

ECode HashMap::KeySet::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mSize;
    return NOERROR;
}

ECode HashMap::KeySet::Clear()
{
    return mOwner->Clear();
}

ECode HashMap::KeySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new KeyIterator(mOwner);
    if (nullptr == it) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode HashMap::KeySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mOwner->ContainsKey(obj, result);
}

ECode HashMap::KeySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    AutoPtr<Node> e;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(obj, keyHash));
    FAIL_RETURN(mOwner->RemoveNode(keyHash, obj, nullptr, false, true, e));
    if (nullptr != contained) {
        *contained = (nullptr != e);
    }
    return NOERROR;
}

//----------------------------------------------------------------------

ECode HashMap::Values::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mSize;
    return NOERROR;
}

ECode HashMap::Values::Clear()
{
    return mOwner->Clear();
}

ECode HashMap::Values::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new ValueIterator(mOwner);
    if (nullptr == it) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode HashMap::Values::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mOwner->ContainsValue(obj, result);
}

//----------------------------------------------------------------------

ECode HashMap::EntrySet::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mSize;
    return NOERROR;
}

ECode HashMap::EntrySet::Clear()
{
    return mOwner->Clear();
}

ECode HashMap::EntrySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new EntryIterator(mOwner);
    if (nullptr == it) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode HashMap::EntrySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IMapEntry* e = IMapEntry::Probe(obj);
    if (nullptr == e) {
        result = false;
        return NOERROR;
    }

    AutoPtr<IInterface> key;
    e->GetKey(key);
    AutoPtr<Node> candidate;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(mOwner->GetNode(keyHash, key, candidate));
    if (nullptr == candidate) {
        result = false;
        return NOERROR;
    }
    return candidate->Equals(e, result);
}

ECode HashMap::EntrySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    IMapEntry* e = IMapEntry::Probe(obj);
    if (nullptr != e) {
        AutoPtr<IInterface> key;
        AutoPtr<IInterface> value;
        FAIL_RETURN(e->GetKey(key));
        FAIL_RETURN(e->GetValue(value));
        AutoPtr<Node> node;
        Integer keyHash = 0;
        FAIL_RETURN(Hash(key, keyHash));
        FAIL_RETURN(mOwner->RemoveNode(keyHash, key, value, true, true, node));

        if (nullptr != contained) {
            *contained = (nullptr != node);
        }
        return NOERROR;
    }

    if (nullptr != contained) {
        *contained = false;
    }
    return NOERROR;
}

//----------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(HashMap::HashIterator, LightRefBase, IIterator);

HashMap::HashIterator::HashIterator(
    /* [in] */ HashMap* owner)
    : mOwner(owner), mExpectedModCount(owner->mModCount), mIndex(0)
{
    Array<Node*>& t = mOwner->mTable;
    if (t.IsNull() || mOwner->mSize == 0) {
        return;
    }

    // Advance to the first entry.
    while (mIndex < t.GetLength()) {
        mNext = t[mIndex++];
        if (nullptr != mNext) {
            break;
        }
    }
}

ECode HashMap::HashIterator::HasNext(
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

    result = (nullptr != mNext.Get());
    return NOERROR;
}

ECode HashMap::HashIterator::GetNextNode(
    /* [out] */ Node** node)
{
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    Node *e = mNext;
    if (nullptr == e) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    mCurrent = e;
    mNext = e->mNext.Get();
    Array<Node*>& t = mOwner->mTable;
    if (nullptr == mNext.Get() && !t.IsNull()) {
        while (mIndex < t.GetLength()) {
            mNext = t[mIndex++];
            if (nullptr != mNext.Get()) {
                break;
            }
        }
    }

    // The caller receives a reference of its own; the iterator keeps its own.
    e->AddRef();
    *node = e;
    return NOERROR;
}

ECode HashMap::HashIterator::Remove()
{
    Node *p = mCurrent.Get();
    if (nullptr == p) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    mCurrent = nullptr;
    AutoPtr<IInterface> key = p->mKey;
    AutoPtr<Node> taken;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(mOwner->RemoveNode(keyHash, key, nullptr, false, false, taken));

    mExpectedModCount = mOwner->mModCount;
    return NOERROR;
}

//----------------------------------------------------------------------------

HashMap::KeyIterator::KeyIterator(
    /* [in] */ HashMap* owner)
    : HashIterator(owner)
{
}

ECode HashMap::KeyIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<Node> node;
    FAIL_RETURN(GetNextNode(&node));
    object = node->mKey;
    return NOERROR;
}

//---------------------------------------------------------------------------

HashMap::ValueIterator::ValueIterator(
    /* [in] */ HashMap* owner)
    : HashIterator(owner)
{
}

ECode HashMap::ValueIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<Node> node;
    FAIL_RETURN(GetNextNode(&node));
    object = node->mValue;
    return NOERROR;
}

//---------------------------------------------------------------------------

HashMap::EntryIterator::EntryIterator(
    /* [in] */ HashMap* owner)
    : HashIterator(owner)
{
}

ECode HashMap::EntryIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<Node> node;
    FAIL_RETURN(GetNextNode(&node));
    object = static_cast<IMapEntry*>(node.Get());
    return NOERROR;
}

}  // namespace util
}  // namespace como
