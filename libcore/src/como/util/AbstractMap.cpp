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

#include "como/core/CStringBuilder.h"
#include "como/util/AbstractCollection.h"
#include "como/util/AbstractMap.h"
#include <como/util/ElementEquals.h>
#include "como/util/AbstractSet.h"
#include "como.util.IIterator.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <comosp.h>

using como::core::CStringBuilder;
using como::core::IID_IStringBuilder;
using como::core::IStringBuilder;
using como::io::IID_ISerializable;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(AbstractMap, SyncObject, IMap);

namespace {

/**
 * java's AbstractMap methods walk entrySet() and read through it, so a map that
 * says it holds pairs but hands over nowhere to read them from is answered with
 * a NullPointerException. Following it into nothing is not an answer at all.
 */
static ECode EntrySetToWalk(
    /* [in] */ IMap* m,
    /* [out] */ AutoPtr<ISet>& entries)
{
    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(m->GetEntrySet(entries));
    if (nullptr == entries) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return NOERROR;
}

static ECode IteratorToWalk(
    /* [in] */ ISet* entries,
    /* [out] */ AutoPtr<IIterator>& it)
{
    FAIL_RETURN(entries->GetIterator(it));
    if (nullptr == it) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return NOERROR;
}

} // namespace

ECode AbstractMap::GetSize(
    /* [out] */ Integer& size)
{
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));

    return entries->GetSize(size);
}

ECode AbstractMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    Integer size;
    GetSize(size);
    result = size == 0;
    return NOERROR;
}

ECode AbstractMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    Boolean same = false;
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));

    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(entries, it));

    if (nullptr == value) {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            AutoPtr<IInterface> v;
            AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
            if (nullptr == entry.Get()) {
                return como::core::E_NULL_POINTER_EXCEPTION;
            }
            FAIL_RETURN(entry->GetValue(v));
            if (nullptr == v) {
                result = true;
                return NOERROR;
            }
        }
    } else {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            AutoPtr<IInterface> v;
            AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
            if (nullptr == entry.Get()) {
                return como::core::E_NULL_POINTER_EXCEPTION;
            }
            FAIL_RETURN(entry->GetValue(v));
            FAIL_RETURN(ElementEquals(value, v, same));
            if (same) {
                result = true;
                return NOERROR;
            }
        }
    }
    result = false;
    return NOERROR;
}

ECode AbstractMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    Boolean same = false;
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(entries, it));
    if (nullptr == key) {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            AutoPtr<IInterface> k;
            AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
            if (nullptr == entry.Get()) {
                return como::core::E_NULL_POINTER_EXCEPTION;
            }
            FAIL_RETURN(entry->GetKey(k));
            if (nullptr == k) {
                result = true;
                return NOERROR;
            }
        }
    } else {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            AutoPtr<IInterface> k;
            AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
            if (nullptr == entry.Get()) {
                return como::core::E_NULL_POINTER_EXCEPTION;
            }
            FAIL_RETURN(entry->GetKey(k));
            FAIL_RETURN(ElementEquals(key, k, same));
            if (same) {
                result = true;
                return NOERROR;
            }
        }
    }
    result = false;
    return NOERROR;
}

ECode AbstractMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    Boolean same = false;
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(entries, it));
    if (nullptr == key) {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            AutoPtr<IInterface> k;
            if (IMapEntry::Probe(e)->GetKey(k), nullptr == k) {
                return IMapEntry::Probe(e)->GetValue(value);
            }
        }
    } else {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            AutoPtr<IInterface> k;
            AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
            if (nullptr == entry.Get()) {
                return como::core::E_NULL_POINTER_EXCEPTION;
            }
            FAIL_RETURN(entry->GetKey(k));
            FAIL_RETURN(ElementEquals(key, k, same));
            if (same) {
                return IMapEntry::Probe(e)->GetValue(value);
            }
        }
    }
    value = nullptr;
    return NOERROR;
}

ECode AbstractMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode AbstractMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    Boolean same = false;
    /**
     * The value that was there is answered back through prevValue only when
     * the caller asked for it: IMap::Remove declares it with a default of
     * nullptr, and every other map in the tree guards it the same way. Asking
     * for it up front refused a caller that only wanted the removal, and a
     * removal is a removal whether or not anybody wants to read what it took
     * out - java's empty map answers null for a key it does not hold, and
     * never refuses the question.
     */

    AutoPtr<IMapEntry> correctEntry;
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(entries, it));
    if (nullptr == key) {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            AutoPtr<IInterface> k;
            if (IMapEntry::Probe(e)->GetKey(k), nullptr == k) {
                correctEntry = IMapEntry::Probe(e);
            }
        }
    } else {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            AutoPtr<IInterface> k;
            AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
            if (nullptr == entry.Get()) {
                return como::core::E_NULL_POINTER_EXCEPTION;
            }
            FAIL_RETURN(entry->GetKey(k));
            FAIL_RETURN(ElementEquals(key, k, same));
            if (same) {
                correctEntry = IMapEntry::Probe(e);
            }
        }
    }

    if (nullptr != correctEntry) {
        if (nullptr != prevValue) {
            AutoPtr<IInterface> v;
            correctEntry->GetValue(v);
            v.MoveTo(prevValue);
        }
        // A walk that will not take the entry out refuses the whole removal,
        // as it does in Remove and Clear of AbstractCollection.
        FAIL_RETURN(it->Remove());
    } else {
        if (nullptr != prevValue) {
            *prevValue = nullptr;
        }
    }
    return NOERROR;
}

ECode AbstractMap::PutAll(
    /* [in] */ IMap* m)
{
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(m, entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(entries, it));
    Boolean hasNext;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
        if (nullptr == entry.Get()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<IInterface> k, v;
        FAIL_RETURN(entry->GetKey(k));
        FAIL_RETURN(entry->GetValue(v));
        FAIL_RETURN(Put(k, v));
    }
    return NOERROR;
}

ECode AbstractMap::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    AutoPtr<IInterface> v;
    Get(key, v);
    if (nullptr == v) {
        FAIL_RETURN(Put(key, value, &v));
    }

    if (nullptr != prevValue) {
        *prevValue = v;
        REFCOUNT_ADD(*prevValue);
    }
    return NOERROR;
}

ECode AbstractMap::Clear()
{
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));
    return entries->Clear();
}

ECode AbstractMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    AutoPtr<ISet> ks = mKeySet;
    if (nullptr == ks) {
        class _Set : public AbstractSet {
        public:
            _Set(
                /* [in] */ AbstractMap* owner)
                : mOwner(owner)
            {
            }

            ECode GetIterator(
                /* [out] */ AutoPtr<IIterator>& it) override
            {
                class _Iterator : public LightRefBase, public IIterator {
                public:
                    _Iterator(
                        /* [in] */ IIterator* i)
                        : mIt(i)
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

                    ECode Next(
                        /* [out] */ AutoPtr<IInterface>& object) override
                    {
                        AutoPtr<IMapEntry> e;
                        mIt->Next(e);
                        e->GetKey(object);
                        return NOERROR;
                    }

                    ECode HasNext(
                        /* [out] */ Boolean& result) override
                    {
                        return mIt->HasNext(result);
                    }

                    ECode Remove() override
                    {
                        return mIt->Remove();
                    }

                private:
                    AutoPtr<IIterator> mIt;
                };

                AutoPtr<ISet> entries;
                FAIL_RETURN(EntrySetToWalk(mOwner, entries));
                AutoPtr<IIterator> eit;
                FAIL_RETURN(IteratorToWalk(entries, eit));
                it = new _Iterator(eit);
                return NOERROR;
            }

            ECode GetSize(
                /* [out] */ Integer& size) override
            {
                return mOwner->GetSize(size);
            }

            ECode IsEmpty(
                /* [out] */ Boolean& result) override
            {
                return mOwner->IsEmpty(result);
            }

            ECode Clear() override
            {
                return mOwner->Clear();
            }

            ECode Contains(
                /* [in] */ IInterface* obj,
                /* [out] */ Boolean& result) override
            {
                return mOwner->ContainsKey(obj, result);
            }

        private:
            AbstractMap* mOwner;
        };
        mKeySet = ks = new _Set(this);
    }
    keys = std::move(ks);
    return NOERROR;
}

ECode AbstractMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    AutoPtr<ICollection> vals = mValues;
    if (nullptr == vals) {
        class _Collection : public AbstractCollection {
        public:
            _Collection(
                /* [in] */ AbstractMap* owner)
                : mOwner(owner)
            {
            }

            ECode GetIterator(
                /* [out] */ AutoPtr<IIterator>& it) override
            {
                class _Iterator : public LightRefBase, public IIterator {
                public:
                    _Iterator(
                        /* [in] */ IIterator* i)
                        : mIt(i)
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

                    ECode Next(
                        /* [out] */ AutoPtr<IInterface>& object) override
                    {
                        AutoPtr<IMapEntry> e;
                        mIt->Next(e);
                        e->GetValue(object);
                        return NOERROR;
                    }

                    ECode HasNext(
                        /* [out] */ Boolean& result) override
                    {
                        return mIt->HasNext(result);
                    }

                    ECode Remove() override
                    {
                        return mIt->Remove();
                    }

                private:
                    AutoPtr<IIterator> mIt;
                };

                AutoPtr<ISet> entries;
                FAIL_RETURN(EntrySetToWalk(mOwner, entries));
                AutoPtr<IIterator> eit;
                FAIL_RETURN(IteratorToWalk(entries, eit));
                it = new _Iterator(eit);
                return NOERROR;
            }

            ECode GetSize(
                /* [out] */ Integer& size) override
            {
                return mOwner->GetSize(size);
            }

            ECode IsEmpty(
                /* [out] */ Boolean& result) override
            {
                return mOwner->IsEmpty(result);
            }

            ECode Clear() override
            {
                return mOwner->Clear();
            }

            ECode Contains(
                /* [in] */ IInterface* obj,
                /* [out] */ Boolean& result) override
            {
                return mOwner->ContainsValue(obj, result);
            }

        private:
            AbstractMap* mOwner;
        };
        mValues = vals = new _Collection(this);
    }
    values = std::move(vals);
    return NOERROR;
}

ECode AbstractMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    Boolean same = false;
    if (IInterface::Equals(obj, (IMap*)this)) {
        result = true;
        return NOERROR;
    }

    if (nullptr == IMap::Probe(obj)) {
        result = false;
        return NOERROR;
    }
    IMap* m = IMap::Probe(obj);
    Integer othSize, thisSize;
    FAIL_RETURN(m->GetSize(othSize));
    FAIL_RETURN(GetSize(thisSize));
    if (othSize != thisSize) {
        result = false;
        return NOERROR;
    }

    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(entries, it));
    Boolean hasNext;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
        // An entry that is not there is not renderable: the walk said it
        // went on, so a pair that cannot be asked for its two halves is the
        // walk having been changed behind this one's back, and that is what
        // the caller is told rather than a read through a name of nothing
        // (B193).
        if (nullptr == entry.Get()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<IInterface> key, value;
        FAIL_RETURN(entry->GetKey(key));
        FAIL_RETURN(entry->GetValue(value));
        if (nullptr == value) {
            AutoPtr<IInterface> othValue;
            Boolean constains;
            FAIL_RETURN(m->Get(key, othValue));
            FAIL_RETURN(m->ContainsKey(key, constains));
            if ((nullptr != othValue) ||
                (!constains)) {
                result = false;
                return NOERROR;
            }
        } else {
            AutoPtr<IInterface> othValue;
            FAIL_RETURN(m->Get(key, othValue));
            FAIL_RETURN(ElementEquals(value, othValue, same));
            if (!same) {
                result = false;
                return NOERROR;
            }
        }
    }

    result = true;
    return NOERROR;
}

ECode AbstractMap::GetHashCode(
    /* [out] */ Long& hash)
{
    // Same as Java Map.hashCode(): accumulate in 32-bit int, so that
    // overflow wraps, then widen the result to Long. The accumulation is done
    // unsigned, where the wraparound is defined.
    unsigned int hashCode = 0;
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(entries, it));
    Boolean hasNext;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        Long entryHash = 0;
        FAIL_RETURN(ElementHashCode(e, entryHash));
        hashCode += (unsigned int)(Integer)entryHash;
    }
    hash = static_cast<Integer>(hashCode);
    return NOERROR;
}

ECode AbstractMap::ToString(
    /* [out] */ String& str)
{
    AutoPtr<ISet> entries;
    FAIL_RETURN(EntrySetToWalk(this, entries));
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(entries, it));
    Boolean hasNext;
    FAIL_RETURN(it->HasNext(hasNext));
    if (!hasNext) {
        str = "{}";
        return NOERROR;
    }

    AutoPtr<IStringBuilder> sb;
    FAIL_RETURN(CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb));

    FAIL_RETURN(sb->Append(U'{'));
    for (;;) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(e);
        if (nullptr == entry.Get()) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<IInterface> key, value;
        FAIL_RETURN(entry->GetKey(key));
        FAIL_RETURN(entry->GetValue(value));
        if (IInterface::Equals(key, (IMap*)this)) {
            FAIL_RETURN(sb->Append(String("(this Map)")));
        } else {
            FAIL_RETURN(sb->Append(key));
        }
        FAIL_RETURN(sb->Append(U'='));
        if (IInterface::Equals(value, (IMap*)this)) {
            FAIL_RETURN(sb->Append(String("(this Map)")));
        } else {
            FAIL_RETURN(sb->Append(value));
        }
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            FAIL_RETURN(sb->Append(U'}'));
            return sb->ToString(str);
        }
        FAIL_RETURN(sb->Append(U','));
        FAIL_RETURN(sb->Append(U' '));
    }
}

//----------------------------------------------------------------------------

COMO_INTERFACE_IMPL_2(AbstractMap::SimpleEntry, Object, IMapEntry, ISerializable)

ECode AbstractMap::SimpleEntry::Constructor(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value)
{
    mKey = key;
    mValue = value;
    return NOERROR;
}

ECode AbstractMap::SimpleEntry::Constructor(
    /* [in] */ IMapEntry* entry)
{
    // An entry that is not there is not one that another entry can be
    // made of.
    if (nullptr == entry) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    entry->GetKey(mKey);
    entry->GetValue(mValue);
    return NOERROR;
}

ECode AbstractMap::SimpleEntry::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    key = mKey;
    return NOERROR;
}

ECode AbstractMap::SimpleEntry::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = mValue;
    return NOERROR;
}

ECode AbstractMap::SimpleEntry::SetValue(
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    /**
     * A value that is nothing is one this pair may be made to map to, which
     * is what java's AbstractMap.SimpleEntry answers: its setValue takes
     * whatever it is given and answers what was there before. A key, on the
     * other hand, never changes and is never nothing once the pair is made.
     */
    AutoPtr<IInterface> oldValue = mValue;
    mValue = value;
    if (nullptr != prevValue) {
        oldValue.MoveTo(prevValue);
    }
    return NOERROR;
}

ECode AbstractMap::SimpleEntry::Equals(
    /* [in] */ IInterface* object,
    /* [out] */ Boolean& result)
{
    IMapEntry* e = IMapEntry::Probe(object);
    if (nullptr == e) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> key, value;
    FAIL_RETURN(e->GetKey(key));
    FAIL_RETURN(e->GetValue(value));
    Boolean keySame = false, valueSame = false;
    FAIL_RETURN(ElementEquals(mKey, key, keySame));
    FAIL_RETURN(ElementEquals(mValue, value, valueSame));
    result = keySame && valueSame;
    return NOERROR;
}

ECode AbstractMap::SimpleEntry::GetHashCode(
    /* [out] */ Long& hashCode)
{
    Long keyHash = 0;
    Long valueHash = 0;
    // java: key.hashCode() ^ value.hashCode(); null counts as zero.
    if (NULL != mKey) {
        FAIL_RETURN(como::util::ElementHashCode(mKey, keyHash));
    }
    if (NULL != mValue) {
        FAIL_RETURN(como::util::ElementHashCode(mValue, valueHash));
    }
    hashCode = keyHash ^ valueHash;
    return NOERROR;
}

ECode AbstractMap::SimpleEntry::ToString(
    /* [out] */ String& str)
{
    // java: key + "=" + value, with a null field written as "null"; a
    // refusal from either one travels out (B229).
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

//---------------------------------------------------------------------------------

COMO_INTERFACE_IMPL_2(AbstractMap::SimpleImmutableEntry, Object, IMapEntry, ISerializable)

ECode AbstractMap::SimpleImmutableEntry::Constructor(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value)
{
    mKey = key;
    mValue = value;
    return NOERROR;
}

ECode AbstractMap::SimpleImmutableEntry::Constructor(
    /* [in] */ IMapEntry* entry)
{
    // An entry that is not there is not one that another entry can be
    // made of.
    if (nullptr == entry) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    entry->GetKey(mKey);
    entry->GetValue(mValue);
    return NOERROR;
}

ECode AbstractMap::SimpleImmutableEntry::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    key = mKey;
    return NOERROR;
}

ECode AbstractMap::SimpleImmutableEntry::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = mValue;
    return NOERROR;
}

ECode AbstractMap::SimpleImmutableEntry::SetValue(
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode AbstractMap::SimpleImmutableEntry::Equals(
    /* [in] */ IInterface* object,
    /* [out] */ Boolean& result)
{
    IMapEntry* e = IMapEntry::Probe(object);
    if (nullptr == e) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> key, value;
    FAIL_RETURN(e->GetKey(key));
    FAIL_RETURN(e->GetValue(value));
    // java asks key.equals(e.getKey()) and value.equals(e.getValue()),
    // short-circuiting between them; a refusal from either travels out
    // (B229).
    Boolean keySame = false;
    FAIL_RETURN(ElementEquals(mKey, key, keySame));
    if (!keySame) {
        result = false;
        return NOERROR;
    }
    Boolean valueSame = false;
    FAIL_RETURN(ElementEquals(mValue, value, valueSame));
    result = valueSame;
    return NOERROR;
}

ECode AbstractMap::SimpleImmutableEntry::GetHashCode(
    /* [out] */ Long& hashCode)
{
    Long keyHash = 0;
    Long valueHash = 0;
    if (NULL != mKey) {
        FAIL_RETURN(como::util::ElementHashCode(mKey, keyHash));
    }
    if (NULL != mValue) {
        FAIL_RETURN(como::util::ElementHashCode(mValue, valueHash));
    }
    hashCode = keyHash ^ valueHash;
    return NOERROR;
}

ECode AbstractMap::SimpleImmutableEntry::ToString(
    /* [out] */ String& str)
{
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

}  // namespace util
}  // namespace como
