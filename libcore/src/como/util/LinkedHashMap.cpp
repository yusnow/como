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

#include "como/util/LinkedHashMap.h"
#include <como/util/ElementEquals.h>
#include "como/util/TreeNode.h"

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(LinkedHashMap, HashMap, ILinkedHashMap);

ECode LinkedHashMap::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Float loadFactor)
{
    FAIL_RETURN(HashMap::Constructor(initialCapacity, loadFactor));
    mAccessOrder = false;
    return NOERROR;
}

ECode LinkedHashMap::Constructor(
    /* [in] */ Integer initialCapacity)
{
    FAIL_RETURN(HashMap::Constructor(initialCapacity));
    mAccessOrder = false;
    return NOERROR;
}

ECode LinkedHashMap::Constructor()
{
    FAIL_RETURN(HashMap::Constructor());
    mAccessOrder = false;
    return NOERROR;
}

ECode LinkedHashMap::Constructor(
    /* [in] */ IMap* m)
{
    // A map that is not there is not a map to copy: it is the same answer
    // as the one a HashMap gives for it.
    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(HashMap::Constructor());
    mAccessOrder = false;
    return PutMapEntries(m, false);
}

ECode LinkedHashMap::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Float loadFactor,
    /* [in] */ Boolean accessOrder)
{
    FAIL_RETURN(HashMap::Constructor(initialCapacity, loadFactor));
    mAccessOrder = accessOrder;
    return NOERROR;
}

void LinkedHashMap::LinkNodeLast(
    /* [in] */ LinkedHashMapEntry* p)
{
    AutoPtr<LinkedHashMapEntry> last = mTail;
    mTail = p;
    if (nullptr == last) {
        mHead = p;
    } else {
        p->mBefore = last;
        last->mAfter = p;
    }
}

void LinkedHashMap::TransferLinks(
    /* [in] */ LinkedHashMapEntry* src,
    /* [in] */ LinkedHashMapEntry* dst)
{
    LinkedHashMapEntry* b = dst->mBefore = src->mBefore;
    LinkedHashMapEntry* a = dst->mAfter = src->mAfter;
    if (nullptr == b) {
        mHead = dst;
    } else {
        b->mAfter = dst;
    }
    if (nullptr == a) {
        mTail = dst;
    } else {
        a->mBefore = dst;
    }
}

void LinkedHashMap::Reinitialize()
{
    HashMap::Reinitialize();
    mHead = mTail = nullptr;
}

AutoPtr<HashMap::Node> LinkedHashMap::NewNode(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ Node* next)
{
    AutoPtr<LinkedHashMapEntry> p = new LinkedHashMapEntry(hash, key, value, next);
    if (nullptr == p)
        return nullptr;

    LinkNodeLast(p);
    return p.Get();
}

AutoPtr<HashMap::Node> LinkedHashMap::ReplacementNode(
    /* [in] */ Node* p,
    /* [in] */ Node* next)
{
    // The node is asked about before anything is taken from it: a
    // check that comes after q->mHash has been read is a check that
    // never runs for the case it was written for.
    if (nullptr == p)
        return nullptr;

    LinkedHashMapEntry* q = (LinkedHashMapEntry*)p;
    AutoPtr<LinkedHashMapEntry> t = new LinkedHashMapEntry(q->mHash, q->mKey, q->mValue, next);
    if (nullptr == t)
        return nullptr;

    TransferLinks(q, t);
    return t.Get();
}

AutoPtr<TreeNode> LinkedHashMap::NewTreeNode(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ Node* next)
{
    AutoPtr<TreeNode> p = new TreeNode(hash, key, value, next);
    if (nullptr == p)
        return nullptr;

    LinkNodeLast(p);
    return p;
}

AutoPtr<TreeNode> LinkedHashMap::ReplacementTreeNode(
    /* [in] */ Node* p,
    /* [in] */ Node* next)
{
    LinkedHashMapEntry* q = (LinkedHashMapEntry*)p;
    AutoPtr<TreeNode> t = new TreeNode(q->mHash, q->mKey, q->mValue, next);
    if (nullptr == t)
        return nullptr;

    TransferLinks(q, t);
    return t;
}

ECode LinkedHashMap::AfterNodeRemoval(
    /* [in] */ Node* e)
{
    LinkedHashMapEntry* p = (LinkedHashMapEntry*)e;
    LinkedHashMapEntry* b = p->mBefore;
    LinkedHashMapEntry* a = p->mAfter;
    p->mBefore = p->mAfter = nullptr;
    if (nullptr == b) {
        mHead = a;
    } else {
        b->mAfter = a;
    }
    if (nullptr == a) {
        mTail = b;
    } else {
        a->mBefore = b;
    }
    return NOERROR;
}

ECode LinkedHashMap::AfterNodeInsertion(
    /* [in] */ Boolean evict)
{
    LinkedHashMapEntry* first;
    if (evict && (first = mHead, nullptr != first) && RemoveEldestEntry(first)) {
        IInterface* key = first->mKey;
        AutoPtr<Node> taken;
        Integer keyHash = 0;
        FAIL_RETURN(Hash(key, keyHash));
        FAIL_RETURN(RemoveNode(keyHash, key, nullptr, false, true, taken));
    }
    return NOERROR;
}

ECode LinkedHashMap::AfterNodeAccess(
    /* [in] */ HashMap::Node* e)
{
    LinkedHashMapEntry* last;
    if (mAccessOrder && (last = mTail, last != (LinkedHashMapEntry*)e)) {
        LinkedHashMapEntry* p = (LinkedHashMapEntry*)e;
        LinkedHashMapEntry* b = p->mBefore;
        LinkedHashMapEntry* a = p->mAfter;
        p->mAfter = nullptr;
        if (nullptr == b) {
            mHead = a;
        } else {
            b->mAfter = a;
        }
        if (nullptr != a) {
            a->mBefore = b;
        } else {
            last = b;
        }
        if (nullptr == last) {
            mHead = p;
        } else {
            p->mBefore = last;
            last->mAfter = p;
        }
        mTail = p;
        ++mModCount;
    }
    return NOERROR;
}

ECode LinkedHashMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    for (LinkedHashMapEntry* e = mHead; nullptr != e; e = e->mAfter) {
        IInterface* v = e->mValue;
        // android asks value.equals(v); the static Object::Equals could not
        // carry a refusal (B232).
        Boolean same = false;
        FAIL_RETURN(como::util::ElementEquals(value, v, same));
        if (same) {
            result = true;
            return NOERROR;
        }
    }
    result = false;
    return NOERROR;
}

ECode LinkedHashMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    AutoPtr<Node> e;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(GetNode(keyHash, key, e));
    if (nullptr == e) {
        value = nullptr;
        return NOERROR;
    }
    if (mAccessOrder) {
        AfterNodeAccess(e);
    }
    value = e->mValue;
    return NOERROR;
}

ECode LinkedHashMap::Clear()
{
    HashMap::Clear();
    mHead = mTail = nullptr;
    return NOERROR;
}

ECode LinkedHashMap::GetEldest(
    /* [out] */ AutoPtr<IMapEntry>& entry)
{
    // Converting a null LinkedHashMapEntry* to IMapEntry* goes through a
    // pointer adjustment, which turns null into a non-null garbage pointer.
    if (nullptr == mHead.Get()) {
        entry = nullptr;
        return NOERROR;
    }

    entry = mHead.Get();
    return NOERROR;
}

Boolean LinkedHashMap::RemoveEldestEntry(
    /* [in] */ IMapEntry* eldest)
{
    return false;
}

ECode LinkedHashMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    // Kept weakly, for the reason HashMap::GetKeySet gives: the view holds
    // this table, so this table must not hold the view.
    AutoPtr<IWeakReference> wr = mKeySetView;
    if (nullptr != wr) {
        AutoPtr<ISet> kept;
        wr->Resolve(IID_ISet, (IInterface**)&kept);
        if (nullptr != kept) {
            keys = kept;
            return NOERROR;
        }
    }

    AutoPtr<LinkedKeySet> view = new LinkedKeySet(this);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ISet*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mKeySetView);
    }
    keys = (ISet*)view.Get();

    return NOERROR;
}

ECode LinkedHashMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    AutoPtr<IWeakReference> wr = mValuesView;
    if (nullptr != wr) {
        AutoPtr<ICollection> kept;
        wr->Resolve(IID_ICollection, (IInterface**)&kept);
        if (nullptr != kept) {
            values = kept;
            return NOERROR;
        }
    }

    AutoPtr<LinkedValues> view = new LinkedValues(this);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ICollection*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mValuesView);
    }
    values = (ICollection*)view.Get();

    return NOERROR;
}

ECode LinkedHashMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    AutoPtr<IWeakReference> wr = mEntrySetView;
    if (nullptr != wr) {
        AutoPtr<ISet> kept;
        wr->Resolve(IID_ISet, (IInterface**)&kept);
        if (nullptr != kept) {
            entries = kept;
            return NOERROR;
        }
    }

    AutoPtr<LinkedEntrySet> view = new LinkedEntrySet(this);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ISet*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mEntrySetView);
    }
    entries = (ISet*)view.Get();

    return NOERROR;
}

ECode LinkedHashMap::CloneImpl(
    /* [in] */ ILinkedHashMap* newObj)
{
    LinkedHashMap* clone = (LinkedHashMap*)newObj;
    // The pairs of the clone are put in it by HashMap::CloneImpl, and they
    // are linked as they go in: the head and the tail of this map are the
    // head and the tail of its own pairs, and they are not the head and the
    // tail of the clone. Putting them in the clone as well would leave the
    // clone walking the pairs of this map.
    FAIL_RETURN(HashMap::CloneImpl(clone));
    clone->mAccessOrder = mAccessOrder;
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode LinkedHashMap::LinkedKeySet::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mSize;
    return NOERROR;
}

ECode LinkedHashMap::LinkedKeySet::Clear()
{
    return mOwner->Clear();
}

ECode LinkedHashMap::LinkedKeySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new LinkedKeyIterator(mOwner);
    return NOERROR;
}

ECode LinkedHashMap::LinkedKeySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mOwner->ContainsKey(obj, result);
}

ECode LinkedHashMap::LinkedKeySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    AutoPtr<Node> node;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(obj, keyHash));
    FAIL_RETURN(mOwner->RemoveNode(keyHash, obj, nullptr, false, true, node));

    if (nullptr != contained)
        *contained = nullptr != node;
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode LinkedHashMap::LinkedValues::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mSize;
    return NOERROR;
}

ECode LinkedHashMap::LinkedValues::Clear()
{
    return mOwner->Clear();
}

ECode LinkedHashMap::LinkedValues::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new LinkedValueIterator(mOwner);
    return NOERROR;
}

ECode LinkedHashMap::LinkedValues::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mOwner->ContainsValue(obj, result);
}

//--------------------------------------------------------------------------

ECode LinkedHashMap::LinkedEntrySet::GetSize(
    /* [out] */ Integer& size)
{
    size = mOwner->mSize;
    return NOERROR;
}

ECode LinkedHashMap::LinkedEntrySet::Clear()
{
    return mOwner->Clear();
}

ECode LinkedHashMap::LinkedEntrySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new LinkedEntryIterator(mOwner);
    return NOERROR;
}

ECode LinkedHashMap::LinkedEntrySet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (nullptr == IMapEntry::Probe(obj)) {
        result = false;
        return NOERROR;
    }
    IMapEntry* e = IMapEntry::Probe(obj);
    AutoPtr<IInterface> key;
    e->GetKey(key);
    AutoPtr<Node> candiate;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(mOwner->GetNode(keyHash, key, candiate));
    if (nullptr == candiate.Get()) {
        result = false;
        return NOERROR;
    }
    // java: candiate.equals(o); the node's own Equals carries refusals since
    // B230, and the static Object::Equals could not (B232).
    FAIL_RETURN(como::util::ElementEquals((IMapEntry*)candiate.Get(), e, result));
    return NOERROR;
}

ECode LinkedHashMap::LinkedEntrySet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    // A pair is dropped with the key of it and the value of it: a pair of
    // another value than the one the key maps to is not a pair of the map,
    // and what is not a pair at all is dropped for neither.
    IMapEntry* entry = IMapEntry::Probe(obj);
    if (nullptr == entry) {
        if (nullptr != contained)
            *contained = false;
        return NOERROR;
    }

    AutoPtr<IInterface> key, value;
    FAIL_RETURN(entry->GetKey(key));
    FAIL_RETURN(entry->GetValue(value));
    AutoPtr<Node> node;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(mOwner->RemoveNode(keyHash, key, value, true, true, node));

    if (nullptr != contained)
        *contained = nullptr != node;
    return NOERROR;
}

//--------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(LinkedHashMap::LinkedHashIterator, LightRefBase, IIterator);

ECode LinkedHashMap::LinkedHashIterator::HasNext(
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

    result = nullptr != mNext;
    return NOERROR;
}

ECode LinkedHashMap::LinkedHashIterator::GetNextNode(
    /* [out] */ LinkedHashMapEntry** node)
{
    AutoPtr<LinkedHashMapEntry> e = mNext;
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    if (nullptr == e) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mCurrent = e;
    mNext = e->mAfter;
    e.MoveTo(node);
    return NOERROR;
}

ECode LinkedHashMap::LinkedHashIterator::Remove()
{
    AutoPtr<Node> p = mCurrent.Get();
    if (nullptr == p) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    mCurrent = nullptr;
    IInterface* key = p->mKey;
    AutoPtr<Node> taken;
    Integer keyHash = 0;
    FAIL_RETURN(Hash(key, keyHash));
    FAIL_RETURN(mOwner->RemoveNode(keyHash, key, nullptr, false, false, taken));

    mExpectedModCount = mOwner->mModCount;
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode LinkedHashMap::LinkedKeyIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<LinkedHashMapEntry> node;
    FAIL_RETURN(GetNextNode(&node));
    node->GetKey(object);
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode LinkedHashMap::LinkedValueIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<LinkedHashMapEntry> node;
    FAIL_RETURN(GetNextNode(&node));
    node->GetValue(object);
    return NOERROR;
}

//--------------------------------------------------------------------------

ECode LinkedHashMap::LinkedEntryIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<LinkedHashMapEntry> node;
    FAIL_RETURN(GetNextNode(&node));
    object = (IMapEntry*)node.Get();
    return NOERROR;
}

}  // namespace util
}  // namespace como
