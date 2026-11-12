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

#ifndef COMO_UTIL_COLLECTIONS_H_
#define COMO_UTIL_COLLECTIONS_H_

#include "como/core/SyncObject.h"
#include "como/util/AbstractList.h"
#include "como/util/AbstractMap.h"
#include "como/util/AbstractQueue.h"
#include "como/util/AbstractSet.h"
#include "como.core.IComparable.h"
#include "como.core.ISynchronize.h"
#include "como.io.ISerializable.h"
#include "como.util.ICollection.h"
#include "como.util.IComparator.h"
#include "como.util.IEnumeration.h"
#include "como.util.IIterator.h"
#include "como.util.IList.h"
#include "como.util.IMap.h"
#include "como.util.IRandom.h"
#include "como.util.IRandomAccess.h"
#include "como.util.IDeque.h"
#include "como.util.IQueue.h"
#include "como.util.ISet.h"
#include "como.util.ISortedMap.h"
#include "como.util.ISortedSet.h"
#include <comosp.h>
#include <comoref.h>

using como::core::IComparable;
using como::core::ISynchronize;
using como::core::SyncObject;
using como::io::ISerializable;

namespace como {
namespace util {

class COM_PUBLIC Collections {
private:
    class UnmodifiableCollection
        : public SyncObject
        , public ICollection
        , public ISerializable
    {
    public:
        UnmodifiableCollection(
            /* [in] */ ICollection* c)
            : mC(c) {}

        COMO_INTERFACE_DECL();

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        /**
         * Whether it holds the same things as another collection, and what it
         * hashes to, is for the collection underneath it to say: it is a way
         * of looking at that collection. Asked of here so that a collection
         * that cannot be changed can stand on its own, and not only as the
         * set or the list that is made of it.
         */
        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToString(
            /* [out] */ String& desc) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

    protected:
        AutoPtr<ICollection> mC;
    };


    public:    class UnmodifiableSet
        : public UnmodifiableCollection
        , public ISet
    {
    public:
        UnmodifiableSet(
            /* [in] */ ISet* set)
            : UnmodifiableCollection(ICollection::Probe(set)) {}

        COMO_INTERFACE_DECL();

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& result) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* contained = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;
    };

    /**
     * The entry as it is handed out of an unmodifiable map's entry set: every
     * query goes to the entry behind it, and SetValue refuses (java wraps
     * these so that a value cannot be changed through the view).
     */
    class UnmodifiableEntry
        : public SyncObject
        , public IMapEntry
    {
    public:
        UnmodifiableEntry(
            /* [in] */ IMapEntry* entry)
            : mEntry(entry) {}

        COMO_INTERFACE_DECL();

        ECode GetKey(
            /* [out] */ AutoPtr<IInterface>& key) override;

        ECode GetValue(
            /* [out] */ AutoPtr<IInterface>& value) override;

        ECode SetValue(
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

    private:
        AutoPtr<IMapEntry> mEntry;
    };

    /**
     * The iterator over an unmodifiable map's entry set: Next hands out
     * wrapped entries and Remove refuses.
     */

    class UnmodifiableEntryIterator
        : public SyncObject
        , public IIterator
    {
    public:
        UnmodifiableEntryIterator(
            /* [in] */ IIterator* it)
            : mIt(it) {}

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        AutoPtr<IIterator> mIt;
    };

    /**
     * The entry set of an unmodifiable map: every query goes to the set
     * behind it, the iterator hands out wrapped entries, and everything that
     * would change the map refuses (java's UnmodifiableEntrySet).
     */

    public:    class UnmodifiableEntrySet
        : public SyncObject
        , public ISet
    {
    public:
        UnmodifiableEntrySet(
            /* [in] */ ISet* set)
            : mSet(set) {}

        COMO_INTERFACE_DECL();

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode IsEmpty(
            /* [out] */ Boolean& result) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* contained = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

    private:
        AutoPtr<ISet> mSet;
    };

    /**
     * The map as java's unmodifiableMap hands it out: every query goes to
     * the map behind it, Equals/GetHashCode/ToString delegate as well (java
     * overrides those on UnmodifiableMap), and everything that would change
     * the map refuses.
     */

    public:    class UnmodifiableMap
        : public SyncObject
        , public IMap
    {
    public:
        UnmodifiableMap(
            /* [in] */ IMap* map)
            : mMap(map) {}

        COMO_INTERFACE_DECL();

        ECode Clear() override;

        ECode ContainsKey(
            /* [in] */ IInterface* key,
            /* [out] */ Boolean& result) override;

        ECode ContainsValue(
            /* [in] */ IInterface* value,
            /* [out] */ Boolean& result) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode Get(
            /* [in] */ IInterface* key,
            /* [out] */ AutoPtr<IInterface>& value) override;

        ECode GetEntrySet(
            /* [out] */ AutoPtr<ISet>& entries) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode GetKeySet(
            /* [out] */ AutoPtr<ISet>& keys) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode GetValues(
            /* [out] */ AutoPtr<ICollection>& values) override;

        ECode IsEmpty(
            /* [out] */ Boolean& result) override;

        ECode Put(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode PutAll(
            /* [in] */ IMap* m) override;

        ECode PutIfAbsent(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode Remove(
            /* [in] */ IInterface* key,
            /* [out] */ IInterface** prevValue = nullptr) override;

    private:
        AutoPtr<IMap> mMap;
    };

    class UnmodifiableList
        : public UnmodifiableCollection
        , public IList
    {
    public:
        UnmodifiableList(
            /* [in] */ IList* list)
            : UnmodifiableCollection(ICollection::Probe(list)), mList(list) {}

        COMO_INTERFACE_DECL();

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode Get(
            /* [in] */ Integer index,
            /* [out] */ AutoPtr<IInterface>& obj) override;

        ECode Set(
            /* [in] */ Integer index,
            /* [in] */ IInterface* obj,
            /* [out] */ IInterface** prevObj = nullptr) override;

        ECode Add(
            /* [in] */ Integer index,
            /* [in] */ IInterface* obj) override;

        ECode Remove(
            /* [in] */ Integer index,
            /* [out] */ IInterface** obj = nullptr) override;

        ECode IndexOf(
            /* [in] */ IInterface* obj,
            /* [out] */ Integer& index) override;

        ECode LastIndexOf(
            /* [in] */ IInterface* obj,
            /* [out] */ Integer& index) override;

        ECode AddAll(
            /* [in] */ Integer index,
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* result = nullptr) override;

        ECode GetListIterator(
            /* [out] */ AutoPtr<IListIterator>& it) override;

        ECode GetListIterator(
            /* [in] */ Integer index,
            /* [out] */ AutoPtr<IListIterator>& it) override;

        ECode SubList(
            /* [in] */ Integer fromIndex,
            /* [in] */ Integer toIndex,
            /* [out] */ AutoPtr<IList>& subList) override;

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

    protected:
        AutoPtr<IList> mList;
    };

    class UnmodifiableRandomAccessList
        : public UnmodifiableList
        , public IRandomAccess
    {
    public:
        UnmodifiableRandomAccessList(
            /* [in] */ IList* list)
            : UnmodifiableList(list) {}

        COMO_INTERFACE_DECL();

        ECode SubList(
            /* [in] */ Integer fromIndex,
            /* [in] */ Integer toIndex,
            /* [out] */ AutoPtr<IList>& subList) override;
    };

    /**
     * A sorted map that cannot be changed: what is asked of it is asked of the
     * sorted map underneath it, and what would change that map is answered
     * with E_UNSUPPORTED_OPERATION_EXCEPTION. Its views - its keys, its pairs,
     * its values, and the maps it is cut into - cannot be changed either.
     */
    class UnmodifiableSortedMap
        : public SyncObject
        , public IMap
        , public ISortedMap
    {
    public:
        UnmodifiableSortedMap(
            /* [in] */ ISortedMap* m)
            : mM(m), mAsMap(IMap::Probe(m)) {}

        COMO_INTERFACE_DECL();

        ECode Clear() override;

        ECode ContainsKey(
            /* [in] */ IInterface* key,
            /* [out] */ Boolean& result) override;

        ECode ContainsValue(
            /* [in] */ IInterface* value,
            /* [out] */ Boolean& result) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode Get(
            /* [in] */ IInterface* key,
            /* [out] */ AutoPtr<IInterface>& value) override;

        ECode GetEntrySet(
            /* [out] */ AutoPtr<ISet>& entries) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode GetKeySet(
            /* [out] */ AutoPtr<ISet>& keys) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode GetValues(
            /* [out] */ AutoPtr<ICollection>& values) override;

        ECode IsEmpty(
            /* [out] */ Boolean& result) override;

        ECode Put(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode PutAll(
            /* [in] */ IMap* m) override;

        ECode PutIfAbsent(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode Remove(
            /* [in] */ IInterface* key,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode Comparator(
            /* [out] */ AutoPtr<IComparator>& comparator) override;

        ECode FirstKey(
            /* [out] */ AutoPtr<IInterface>& key) override;

        ECode HeadMap(
            /* [in] */ IInterface* toKey,
            /* [out] */ AutoPtr<ISortedMap>& headmap) override;

        ECode LastKey(
            /* [out] */ AutoPtr<IInterface>& key) override;

        ECode SubMap(
            /* [in] */ IInterface* fromKey,
            /* [in] */ IInterface* toKey,
            /* [out] */ AutoPtr<ISortedMap>& submap) override;

        ECode TailMap(
            /* [in] */ IInterface* fromKey,
            /* [out] */ AutoPtr<ISortedMap>& tailmap) override;

    private:
        AutoPtr<ISortedMap> mM;

        /**
         * The same map asked for as a plain map: in COMO a sorted map is not
         * asked for as a map by the same interface, so what is asked of the
         * map underneath this one needs both of them.
         */
        AutoPtr<IMap> mAsMap;
    };

    class SynchronizedCollection
        : public SyncObject
        , public ICollection
        , public ISerializable
    {
    public:
        SynchronizedCollection(
            /* [in] */ ICollection* c)
            : mC(c), mMutex(this) {}

        SynchronizedCollection(
            /* [in] */ ICollection* c,
            /* [in] */ ISynchronize* mutex)
            : mC(c), mMutex(mutex)
        {
            // A mutex that is not there is this one: what is locked is what
            // is wrapped, and not nothing at all, for locking nothing is not
            // a thing that can be done.
            if (nullptr == mMutex) {
                mMutex = this;
            }
        }

        COMO_INTERFACE_DECL();

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

        ECode ToString(
            /* [out] */ String& desc) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

    protected:
        AutoPtr<ICollection> mC;  // Backing Collection

        ISynchronize* mMutex;  // Object on which to synchronize
    };

    class SynchronizedSet
        : public SynchronizedCollection
        , public ISet
    {
    public:
        SynchronizedSet(
            /* [in] */ ISet* s)
            : SynchronizedCollection(ICollection::Probe(s)) {}

        SynchronizedSet(
            /* [in] */ ISet* s,
            /* [in] */ ISynchronize* mutex)
            : SynchronizedCollection(ICollection::Probe(s), mutex) {}

        COMO_INTERFACE_DECL();

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;
    };

    /**
     * A map whose questions are answered with the map held: what is wrapped is
     * asked while nothing else may ask it, which is what java's
     * synchronizedMap gives a caller that hands the map to more than one
     * thread.
     */
    class SynchronizedMap
        : public SyncObject
        , public IMap
        , public ISerializable
    {
    public:
        SynchronizedMap(
            /* [in] */ IMap* m)
            : mM(m), mMutex(this) {}

        SynchronizedMap(
            /* [in] */ IMap* m,
            /* [in] */ ISynchronize* mutex)
            : mM(m), mMutex(mutex)
        {
            // A mutex that is not there is this one: what is locked is what is
            // wrapped, and not nothing at all.
            if (nullptr == mMutex) {
                mMutex = this;
            }
        }

        COMO_INTERFACE_DECL();

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& result) override;

        ECode ContainsKey(
            /* [in] */ IInterface* key,
            /* [out] */ Boolean& result) override;

        ECode ContainsValue(
            /* [in] */ IInterface* value,
            /* [out] */ Boolean& result) override;

        ECode Get(
            /* [in] */ IInterface* key,
            /* [out] */ AutoPtr<IInterface>& value) override;

        ECode Put(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode PutAll(
            /* [in] */ IMap* m) override;

        ECode PutIfAbsent(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode Remove(
            /* [in] */ IInterface* key,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode Clear() override;

        ECode GetKeySet(
            /* [out] */ AutoPtr<ISet>& keys) override;

        ECode GetValues(
            /* [out] */ AutoPtr<ICollection>& values) override;

        ECode GetEntrySet(
            /* [out] */ AutoPtr<ISet>& entries) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

    protected:
        AutoPtr<IMap> mM;         // Backing Map

        ISynchronize* mMutex;     // Object on which to synchronize
    };

    /**
     * A set that is kept in order and whose questions are answered with the set
     * held, the counterpart of java's synchronizedSortedSet. What the set hands
     * over (its runs) is handed over held as well.
     */
    class SynchronizedSortedSet
        : public SynchronizedSet
        , public ISortedSet
    {
    public:
        SynchronizedSortedSet(
            /* [in] */ ISortedSet* s)
            : SynchronizedSet(ISet::Probe(s)), mSS(s) {}

        SynchronizedSortedSet(
            /* [in] */ ISortedSet* s,
            /* [in] */ ISynchronize* mutex)
            : SynchronizedSet(ISet::Probe(s), mutex), mSS(s) {}

        COMO_INTERFACE_DECL();

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode Comparator(
            /* [out] */ AutoPtr<IComparator>& comparator) override;

        ECode First(
            /* [out] */ AutoPtr<IInterface>& element) override;

        ECode Last(
            /* [out] */ AutoPtr<IInterface>& element) override;

        ECode HeadSet(
            /* [in] */ IInterface* toElement,
            /* [out] */ AutoPtr<ISortedSet>& headset) override;

        ECode TailSet(
            /* [in] */ IInterface* fromElement,
            /* [out] */ AutoPtr<ISortedSet>& tailset) override;

        ECode SubSet(
            /* [in] */ IInterface* fromElement,
            /* [in] */ IInterface* toElement,
            /* [out] */ AutoPtr<ISortedSet>& subset) override;

    protected:
        AutoPtr<ISortedSet> mSS;  // Backing SortedSet
    };

    /**
     * A set that is kept in order and cannot be changed, the counterpart of
     * java's unmodifiableSortedSet: what it hands over cannot be changed
     * either.
     */
    class UnmodifiableSortedSet
        : public UnmodifiableSet
        , public ISortedSet
    {
    public:
        UnmodifiableSortedSet(
            /* [in] */ ISortedSet* s)
            : UnmodifiableSet(ISet::Probe(s)), mSS(s) {}

        COMO_INTERFACE_DECL();

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode Comparator(
            /* [out] */ AutoPtr<IComparator>& comparator) override;

        ECode First(
            /* [out] */ AutoPtr<IInterface>& element) override;

        ECode Last(
            /* [out] */ AutoPtr<IInterface>& element) override;

        ECode HeadSet(
            /* [in] */ IInterface* toElement,
            /* [out] */ AutoPtr<ISortedSet>& headset) override;

        ECode TailSet(
            /* [in] */ IInterface* fromElement,
            /* [out] */ AutoPtr<ISortedSet>& tailset) override;

        ECode SubSet(
            /* [in] */ IInterface* fromElement,
            /* [in] */ IInterface* toElement,
            /* [out] */ AutoPtr<ISortedSet>& subset) override;

    protected:
        AutoPtr<ISortedSet> mSS;  // Backing SortedSet
    };

    /**
     * A map that is kept in order and whose questions are answered with the map
     * held, the counterpart of java's synchronizedSortedMap.
     */
    class SynchronizedSortedMap
        : public SynchronizedMap
        , public ISortedMap
    {
    public:
        SynchronizedSortedMap(
            /* [in] */ ISortedMap* m)
            : SynchronizedMap(IMap::Probe(m)), mSM(m) {}

        SynchronizedSortedMap(
            /* [in] */ ISortedMap* m,
            /* [in] */ ISynchronize* mutex)
            : SynchronizedMap(IMap::Probe(m), mutex), mSM(m) {}

        COMO_INTERFACE_DECL();

        ECode Comparator(
            /* [out] */ AutoPtr<IComparator>& comparator) override;

        ECode FirstKey(
            /* [out] */ AutoPtr<IInterface>& key) override;

        ECode LastKey(
            /* [out] */ AutoPtr<IInterface>& key) override;

        ECode HeadMap(
            /* [in] */ IInterface* toKey,
            /* [out] */ AutoPtr<ISortedMap>& headmap) override;

        ECode TailMap(
            /* [in] */ IInterface* fromKey,
            /* [out] */ AutoPtr<ISortedMap>& tailmap) override;

        ECode SubMap(
            /* [in] */ IInterface* fromKey,
            /* [in] */ IInterface* toKey,
            /* [out] */ AutoPtr<ISortedMap>& submap) override;

    protected:
        AutoPtr<ISortedMap> mSM;  // Backing SortedMap
    };

    /**
     * A set whose elements are the keys of a map, the counterpart of java's
     * Collections.newSetFromMap: adding an element puts a key in the map,
     * taking it out takes the key out, and what the set holds is what the map
     * is keyed by. What the map is used for afterwards is the caller's
     * business - java asks that the map be one that is empty and stands for a
     * set.
     */
    /**
     * A deque used as a queue, the counterpart of java's Collections.asLifoQueue:
     * what is added goes in at the front and what is taken comes out of the
     * front, so the last one in is the first one out. Pulling and pushing are
     * the deque's own, which is why nothing is copied.
     */
    class AsLifoQueue
        : public AbstractQueue
    {
    public:
        AsLifoQueue(
            /* [in] */ IDeque* d)
            : mD(d) {}

        COMO_INTERFACE_DECL();

        ECode Offer(
            /* [in] */ IInterface* e,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Poll(
            /* [out] */ AutoPtr<IInterface>& head) override;

        ECode Peek(
            /* [out] */ AutoPtr<IInterface>& head) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

    private:
        AutoPtr<IDeque> mD;  // Backing Deque
    };

    /**
     * A collection that checks what is put in against a type, the counterpart
     * of java's checkedCollection: an element that is not of the type asked
     * for is refused when it is put in (java's ClassCastException, answered
     * here as E_CLASS_CAST_EXCEPTION) rather than standing in the collection
     * until someone reads it out and finds out then.
     *
     * What is asked of it is asked of the collection it wraps; only what is
     * put in is looked at.
     */
    class CheckedCollection
        : public SyncObject
        , public ICollection
        , public ISerializable
    {
    public:
        CheckedCollection(
            /* [in] */ ICollection* c,
            /* [in] */ const InterfaceID& type)
            : mC(c), mType(type) {}

        COMO_INTERFACE_DECL();

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

    protected:
        /** Whether what is given is of the type this collection is checked
         * against, which is what java asks of Class.isInstance. */
        Boolean IsOfType(
            /* [in] */ IInterface* obj);

        /** What is given, checked: the element itself, or a refusal. */
        ECode Checked(
            /* [in] */ IInterface* obj);

        AutoPtr<ICollection> mC;  // Backing Collection

        InterfaceID mType;        // What an element must be
    };

    /**
     * A list that checks what is put in against a type, the counterpart of
     * java's checkedList: what CheckedCollection does, plus the two places a
     * list has of its own for putting something in (set and add at a place).
     */
    class CheckedList
        : public CheckedCollection
        , public IList
    {
    public:
        CheckedList(
            /* [in] */ IList* l,
            /* [in] */ const InterfaceID& type)
            : CheckedCollection(ICollection::Probe(l), type), mList(l) {}

        COMO_INTERFACE_DECL();

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* result = nullptr) override;

        ECode Add(
            /* [in] */ Integer index,
            /* [in] */ IInterface* obj) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* result = nullptr) override;

        ECode AddAll(
            /* [in] */ Integer index,
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* result = nullptr) override;

        ECode Clear() override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode Get(
            /* [in] */ Integer index,
            /* [out] */ AutoPtr<IInterface>& obj) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode GetListIterator(
            /* [out] */ AutoPtr<IListIterator>& it) override;

        ECode GetListIterator(
            /* [in] */ Integer index,
            /* [out] */ AutoPtr<IListIterator>& it) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IndexOf(
            /* [in] */ IInterface* obj,
            /* [out] */ Integer& index) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode LastIndexOf(
            /* [in] */ IInterface* obj,
            /* [out] */ Integer& index) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* result = nullptr) override;

        ECode Remove(
            /* [in] */ Integer index,
            /* [out] */ IInterface** obj = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* result = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* result = nullptr) override;

        ECode Set(
            /* [in] */ Integer index,
            /* [in] */ IInterface* obj,
            /* [out] */ IInterface** prevObj = nullptr) override;

        ECode SubList(
            /* [in] */ Integer fromIndex,
            /* [in] */ Integer toIndex,
            /* [out] */ AutoPtr<IList>& list) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

    private:
        AutoPtr<IList> mList;  // Backing List
    };

    /**
     * A set that checks what is put in against a type, the counterpart of
     * java's checkedSet: what CheckedCollection does, over a set.
     */
    class CheckedSet
        : public CheckedCollection
        , public ISet
    {
    public:
        CheckedSet(
            /* [in] */ ISet* s,
            /* [in] */ const InterfaceID& type)
            : CheckedCollection(ICollection::Probe(s), type), mSet(s) {}

        COMO_INTERFACE_DECL();

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode Clear() override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

    private:
        AutoPtr<ISet> mSet;  // Backing Set
    };

    /**
     * A set kept in order that checks what is put in against a type, the
     * counterpart of java's checkedSortedSet.
     */
    class CheckedSortedSet
        : public CheckedSet
        , public ISortedSet
    {
    public:
        CheckedSortedSet(
            /* [in] */ ISortedSet* s,
            /* [in] */ const InterfaceID& type)
            : CheckedSet(ISet::Probe(s), type), mSS(s) {}

        COMO_INTERFACE_DECL();

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode Comparator(
            /* [out] */ AutoPtr<IComparator>& comparator) override;

        ECode First(
            /* [out] */ AutoPtr<IInterface>& element) override;

        ECode Last(
            /* [out] */ AutoPtr<IInterface>& element) override;

        ECode HeadSet(
            /* [in] */ IInterface* toElement,
            /* [out] */ AutoPtr<ISortedSet>& headset) override;

        ECode TailSet(
            /* [in] */ IInterface* fromElement,
            /* [out] */ AutoPtr<ISortedSet>& tailset) override;

        ECode SubSet(
            /* [in] */ IInterface* fromElement,
            /* [in] */ IInterface* toElement,
            /* [out] */ AutoPtr<ISortedSet>& subset) override;

    private:
        AutoPtr<ISortedSet> mSS;  // Backing SortedSet
    };

    /**
     * A map that checks its keys and its values against two types, the
     * counterpart of java's checkedMap: a key or a value that is not of its
     * type is refused when it is put in.
     *
     * What is not checked here: what a value is set to through the entry set
     * (java checks that as well, through a wrapped entry). That is told
     * straight rather than left to be found out.
     */
    class CheckedMap
        : public SyncObject
        , public IMap
        , public ISerializable
    {
    public:
        CheckedMap(
            /* [in] */ IMap* m,
            /* [in] */ const InterfaceID& keyType,
            /* [in] */ const InterfaceID& valueType)
            : mM(m), mKeyType(keyType), mValueType(valueType) {}

        COMO_INTERFACE_DECL();

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& result) override;

        ECode ContainsKey(
            /* [in] */ IInterface* key,
            /* [out] */ Boolean& result) override;

        ECode ContainsValue(
            /* [in] */ IInterface* value,
            /* [out] */ Boolean& result) override;

        ECode Get(
            /* [in] */ IInterface* key,
            /* [out] */ AutoPtr<IInterface>& value) override;

        ECode Put(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode PutAll(
            /* [in] */ IMap* m) override;

        ECode PutIfAbsent(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode Remove(
            /* [in] */ IInterface* key,
            /* [out] */ IInterface** prevValue = nullptr) override;

        ECode Clear() override;

        ECode GetKeySet(
            /* [out] */ AutoPtr<ISet>& keys) override;

        ECode GetValues(
            /* [out] */ AutoPtr<ICollection>& values) override;

        ECode GetEntrySet(
            /* [out] */ AutoPtr<ISet>& entries) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

    protected:
        AutoPtr<IMap> mM;         // Backing Map

        InterfaceID mKeyType;     // What a key must be

        InterfaceID mValueType;   // What a value must be
    };

    /**
     * A map kept in order that checks its keys and its values, the counterpart
     * of java's checkedSortedMap.
     */
    class CheckedSortedMap
        : public CheckedMap
        , public ISortedMap
    {
    public:
        CheckedSortedMap(
            /* [in] */ ISortedMap* m,
            /* [in] */ const InterfaceID& keyType,
            /* [in] */ const InterfaceID& valueType)
            : CheckedMap(IMap::Probe(m), keyType, valueType), mSM(m) {}

        COMO_INTERFACE_DECL();

        ECode Comparator(
            /* [out] */ AutoPtr<IComparator>& comparator) override;

        ECode FirstKey(
            /* [out] */ AutoPtr<IInterface>& key) override;

        ECode LastKey(
            /* [out] */ AutoPtr<IInterface>& key) override;

        ECode HeadMap(
            /* [in] */ IInterface* toKey,
            /* [out] */ AutoPtr<ISortedMap>& headmap) override;

        ECode TailMap(
            /* [in] */ IInterface* fromKey,
            /* [out] */ AutoPtr<ISortedMap>& tailmap) override;

        ECode SubMap(
            /* [in] */ IInterface* fromKey,
            /* [in] */ IInterface* toKey,
            /* [out] */ AutoPtr<ISortedMap>& submap) override;

    private:
        AutoPtr<ISortedMap> mSM;  // Backing SortedMap
    };

    class SetFromMap
        : public SyncObject
        , public ISet
    {
    public:
        SetFromMap(
            /* [in] */ IMap* m)
            : mM(m) {}

        COMO_INTERFACE_DECL();

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* modified = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

    private:
        AutoPtr<IMap> mM;  // Backing Map
    };

    class SynchronizedList
        : public SynchronizedCollection
        , public IList
    {
    public:
        SynchronizedList(
            /* [in] */ IList* list)
            : SynchronizedCollection(ICollection::Probe(list)), mList(list) {}

        SynchronizedList(
            /* [in] */ IList* list,
            /* [in] */ ISynchronize* mutex)
            : SynchronizedCollection(ICollection::Probe(list), mutex), mList(list) {}

        COMO_INTERFACE_DECL();

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode Get(
            /* [in] */ Integer index,
            /* [out] */ AutoPtr<IInterface>& obj) override;

        ECode Set(
            /* [in] */ Integer index,
            /* [in] */ IInterface* obj,
            /* [out] */ IInterface** prevObj = nullptr) override;

        ECode Add(
            /* [in] */ Integer index,
            /* [in] */ IInterface* obj) override;

        ECode Remove(
            /* [in] */ Integer index,
            /* [out] */ IInterface** obj = nullptr) override;

        ECode IndexOf(
            /* [in] */ IInterface* obj,
            /* [out] */ Integer& index) override;

        ECode LastIndexOf(
            /* [in] */ IInterface* obj,
            /* [out] */ Integer& index) override;

        ECode AddAll(
            /* [in] */ Integer index,
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* result = nullptr) override;

        ECode GetListIterator(
            /* [out] */ AutoPtr<IListIterator>& it) override;

        ECode GetListIterator(
            /* [in] */ Integer index,
            /* [out] */ AutoPtr<IListIterator>& it) override;

        ECode SubList(
            /* [in] */ Integer fromIndex,
            /* [in] */ Integer toIndex,
            /* [out] */ AutoPtr<IList>& subList) override;

        ECode Add(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode Clear() override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Remove(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RemoveAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode RetainAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* changed = nullptr) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

    public:
        AutoPtr<IList> mList;
    };

    class SynchronizedRandomAccessList
        : public SynchronizedList
        , public IRandomAccess
    {
    public:
        SynchronizedRandomAccessList(
            /* [in] */ IList* list)
            : SynchronizedList(list) {}

        SynchronizedRandomAccessList(
            /* [in] */ IList* list,
            /* [in] */ ISynchronize* mutex)
            : SynchronizedList(list, mutex) {}

        COMO_INTERFACE_DECL();

        ECode SubList(
            /* [in] */ Integer fromIndex,
            /* [in] */ Integer toIndex,
            /* [out] */ AutoPtr<IList>& subList) override;
    };

    class EmptyIterator
        : public LightRefBase
        , public IIterator
    {
    public:
        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

        static AutoPtr<IIterator> Get_EMPTY_ITERATOR();
    };

    class EmptyListIterator
        : public EmptyIterator
        , public IListIterator
    {
    public:
        COMO_INTERFACE_DECL();

        ECode HasPrevious(
            /* [out] */ Boolean& result) override;

        ECode Previous(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode GetNextIndex(
            /* [out] */ Integer& index) override;

        ECode GetPreviousIndex(
            /* [out] */ Integer& index) override;

        ECode Set(
            /* [in] */ IInterface* object) override;

        ECode Add(
            /* [in] */ IInterface* object) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Remove() override;

        static AutoPtr<IListIterator> Get_EMPTY_ITERATOR();
    };

    class EmptyEnumeration
        : public LightRefBase
        , public IEnumeration
    {
    public:
        COMO_INTERFACE_DECL();

        ECode HasMoreElements(
            /* [out] */ Boolean& result) override;

        ECode NextElement(
            /* [out] */ AutoPtr<IInterface>& object) override;

        static AutoPtr<IEnumeration> Get_EMPTY_ENUMERATION();
    };

    class EmptySet
        : public AbstractSet
        , public ISerializable
    {
    public:
        COMO_INTERFACE_DECL();

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;
    };

    class EmptyList
        : public AbstractList
        , public IRandomAccess
        , public ISerializable
    {
    public:
        COMO_INTERFACE_DECL();

        ECode GetIterator(
            /* [out] */ AutoPtr<IIterator>& it) override;

        ECode GetListIterator(
            /* [out] */ AutoPtr<IListIterator>& it) override;

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& empty) override;

        ECode Contains(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode ContainsAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean& result) override;

        ECode ToArray(
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode ToArray(
            /* [in] */ const InterfaceID& iid,
            /* [out, callee] */ Array<IInterface*>** objs) override;

        ECode Get(
            /* [in] */ Integer index,
            /* [out] */ AutoPtr<IInterface>& obj) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode AddAll(
            /* [in] */ ICollection* c,
            /* [out] */ Boolean* result = nullptr) override;
    };

    class EmptyMap
        : public AbstractMap
        , public ISerializable
    {
    public:
        COMO_INTERFACE_DECL();

        ECode GetSize(
            /* [out] */ Integer& size) override;

        ECode IsEmpty(
            /* [out] */ Boolean& result) override;

        ECode ContainsKey(
            /* [in] */ IInterface* key,
            /* [out] */ Boolean& result) override;

        ECode ContainsValue(
            /* [in] */ IInterface* value,
            /* [out] */ Boolean& result) override;

        ECode Get(
            /* [in] */ IInterface* key,
            /* [out] */ AutoPtr<IInterface>& value) override;

        ECode GetKeySet(
            /* [out] */ AutoPtr<ISet>& keys) override;

        ECode GetValues(
            /* [out] */ AutoPtr<ICollection>& values) override;

        ECode GetEntrySet(
            /* [out] */ AutoPtr<ISet>& entries) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode PutIfAbsent(
            /* [in] */ IInterface* key,
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;
    };

    class ReverseComparator
        : public Object
        , public IComparator
    {
    public:
        COMO_INTERFACE_DECL();

        ECode Compare(
            /* [in] */ IInterface* c1,
            /* [in] */ IInterface* c2,
            /* [out] */ Integer& cmp) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& isEqual) override;

        static AutoPtr<ReverseComparator> GetREVERSE_ORDER();
    };

    class ReverseComparator2
        : public Object
        , public IComparator
    {
    public:
        ReverseComparator2(
            /* [in] */ IComparator* cmp)
            : mCmp(cmp) {}

        COMO_INTERFACE_DECL();

        ECode Compare(
            /* [in] */ IInterface* c1,
            /* [in] */ IInterface* c2,
            /* [out] */ Integer& cmp) override;

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& isEqual) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

    public:
        AutoPtr<IComparator> mCmp;
    };

public:
    static void Reverse(
        /* [in] */ IList* list);

    static ECode Swap(
        /* [in] */ IList* list,
        /* [in] */ Integer i,
        /* [in] */ Integer j);

    /**
     * Puts what the list holds in the order the comparator says, the order the
     * elements say of themselves when none is given.
     *
     * The order is kept: two elements the comparator says are the same stay in
     * the order they were in. A list that is not there answers
     * E_NULL_POINTER_EXCEPTION; an element that says nothing of its own order
     * answers E_CLASS_CAST_EXCEPTION; a list that will not have its places
     * written in answers whatever it answers - and nothing is written in it.
     */
    static ECode Sort(
        /* [in] */ IList* list,
        /* [in] */ IComparator* comparator);

    /**
     * Answers where the key stands in a list that is already in the order the
     * comparator says, or where it would have to be put to keep that order:
     * -(insertion point) - 1, which is what java answers.
     *
     * A list that is not there answers E_NULL_POINTER_EXCEPTION; an element
     * that says nothing of its own order answers E_CLASS_CAST_EXCEPTION.
     */
    static ECode BinarySearch(
        /* [in] */ IList* list,
        /* [in] */ IInterface* key,
        /* [in] */ IComparator* comparator,
        /* [out] */ Integer& index);

    /**
     * Puts the same object in every place the list has. A list that will not
     * have its places written in answers whatever it answers, and the places
     * before the refusal keep what was put in them.
     */
    static ECode Fill(
        /* [in] */ IList* list,
        /* [in] */ IInterface* obj);

    /**
     * Puts what the source list holds into the places of the destination,
     * from the first place on, leaving the rest of the destination alone.
     *
     * A destination that holds fewer than the source is refused with
     * E_INDEX_OUT_OF_BOUNDS_EXCEPTION and keeps everything it held.
     */
    static ECode Copy(
        /* [in] */ IList* destination,
        /* [in] */ IList* source);

    /**
     * Answers the smallest and the largest of what the collection holds, the
     * comparator saying which is which, or the collection's own ordering when
     * none is given. An empty collection answers
     * como::util::E_NO_SUCH_ELEMENT_EXCEPTION.
     */
    static ECode Min(
        /* [in] */ ICollection* c,
        /* [in] */ IComparator* comparator,
        /* [out] */ AutoPtr<IInterface>& result);

    static ECode Max(
        /* [in] */ ICollection* c,
        /* [in] */ IComparator* comparator,
        /* [out] */ AutoPtr<IInterface>& result);

    /**
     * Turns what the list holds round by that many places, to the right for a
     * positive distance and to the left for a negative one; a distance wider
     * than the list goes round it, and nothing is turned round for 0.
     */
    static ECode Rotate(
        /* [in] */ IList* list,
        /* [in] */ Integer distance);

    /**
     * Answers how many of the things the collection holds are equal to the
     * given one, the one that is not there counted as equal to itself.
     */
    static ECode Frequency(
        /* [in] */ ICollection* c,
        /* [in] */ IInterface* obj,
        /* [out] */ Integer& count);

    /**
     * Tells whether the two collections have nothing in common, which is what
     * an empty one of them makes true.
     */
    static ECode Disjoint(
        /* [in] */ ICollection* c1,
        /* [in] */ ICollection* c2,
        /* [out] */ Boolean& result);

    /**
     * Puts all the given ones into the collection, answering whether any of
     * them went in - what Collections.addAll answers, a collection that
     * already held one of them taking the rest.
     */
    static ECode AddAll(
        /* [in] */ ICollection* c,
        /* [in] */ Array<IInterface*>& values,
        /* [out] */ Boolean* changed);

    /**
     * Puts what the list holds in another order, the way java does it: every
     * place from the last one down is swapped with one of the places up to it,
     * the random object saying which. Two runs with random objects made of the
     * same seed go the same way, which is what makes this testable.
     */
    static ECode Shuffle(
        /* [in] */ IList* list,
        /* [in] */ IRandom* rnd);

    /**
     * Puts the new value in every place the old one stood, answering whether
     * any place was changed. The old value may be nothing, which is then the
     * thing looked for.
     */
    static ECode ReplaceAll(
        /* [in] */ IList* list,
        /* [in] */ IInterface* oldValue,
        /* [in] */ IInterface* newValue,
        /* [out] */ Boolean& result);

    /**
     * Answers where the target first stands in the source as a whole, -1 when
     * it does not stand there at all; a target with nothing in it stands at
     * the beginning.
     */
    static ECode IndexOfSubList(
        /* [in] */ IList* source,
        /* [in] */ IList* target,
        /* [out] */ Integer& index);

    /**
     * The same, answering the last place it stands at; a target with nothing
     * in it stands at the end.
     */
    static ECode LastIndexOfSubList(
        /* [in] */ IList* source,
        /* [in] */ IList* target,
        /* [out] */ Integer& index);

    /**
     * A list of that one thing, and a set of it, neither of which can be
     * changed - what Collections.singletonList and Collections.singleton
     * answer. The thing may be nothing, which both of them count as a
     * member.
     */
    static ECode CreateSingletonList(
        /* [in] */ IInterface* obj,
        /* [out] */ AutoPtr<IList>& list);

    static ECode CreateSingletonSet(
        /* [in] */ IInterface* obj,
        /* [out] */ AutoPtr<ISet>& set);

    /**
     * A list holding that one thing that many times, which cannot be changed
     * either. A number less than nothing is refused with
     * E_ILLEGAL_ARGUMENT_EXCEPTION.
     */
    static ECode CreateNCopies(
        /* [in] */ Integer number,
        /* [in] */ IInterface* obj,
        /* [out] */ AutoPtr<IList>& list);

    static AutoPtr<ISet> CreateUnmodifiableSet(
        /* [in] */ ISet* set);

    /**
     * A view of a collection that cannot be changed, the counterpart of java's
     * unmodifiableCollection: what is asked of it is asked of the collection,
     * and what would change it is refused.
     */
    static AutoPtr<ICollection> CreateUnmodifiableCollection(
        /* [in] */ ICollection* c);

    static AutoPtr<IList> CreateUnmodifiableList(
        /* [in] */ IList* list);

    static AutoPtr<ISortedMap> CreateUnmodifiableSortedMap(
        /* [in] */ ISortedMap* m);

    static AutoPtr<IMap> CreateUnmodifiableMap(
        /* [in] */ IMap* m);

    static AutoPtr<ICollection> CreateSynchronizedCollection(
        /* [in] */ ICollection* c,
        /* [in] */ ISynchronize* mutex);

    static AutoPtr<IMap> CreateSynchronizedMap(
        /* [in] */ IMap* m);

    static AutoPtr<IMap> CreateSynchronizedMap(
        /* [in] */ IMap* m,
        /* [in] */ ISynchronize* mutex);

    static AutoPtr<ISortedMap> CreateSynchronizedSortedMap(
        /* [in] */ ISortedMap* m);

    static AutoPtr<ISortedMap> CreateSynchronizedSortedMap(
        /* [in] */ ISortedMap* m,
        /* [in] */ ISynchronize* mutex);

    static AutoPtr<ISortedSet> CreateSynchronizedSortedSet(
        /* [in] */ ISortedSet* s);

    static AutoPtr<ISortedSet> CreateSynchronizedSortedSet(
        /* [in] */ ISortedSet* s,
        /* [in] */ ISynchronize* mutex);

    static AutoPtr<ISortedSet> CreateUnmodifiableSortedSet(
        /* [in] */ ISortedSet* s);

    /**
     * A set whose members are the keys of the given map, which has to hold
     * nothing: a pair that is already in it would be a member the set never
     * put in and can never take out. A map that holds pairs is refused, the
     * way java refuses it with IllegalArgumentException - what comes back is
     * null, which is also what a map that is not there answers.
     */
    static AutoPtr<ISet> CreateSetFromMap(
        /* [in] */ IMap* m);

    static AutoPtr<IQueue> CreateAsLifoQueue(
        /* [in] */ IDeque* d);

    static AutoPtr<ICollection> CreateCheckedCollection(
        /* [in] */ ICollection* c,
        /* [in] */ const InterfaceID& type);

    static AutoPtr<IList> CreateCheckedList(
        /* [in] */ IList* l,
        /* [in] */ const InterfaceID& type);
    static AutoPtr<ISet> CreateCheckedSet(
        /* [in] */ ISet* s,
        /* [in] */ const InterfaceID& type);

    static AutoPtr<ISortedSet> CreateCheckedSortedSet(
        /* [in] */ ISortedSet* s,
        /* [in] */ const InterfaceID& type);

    static AutoPtr<IMap> CreateCheckedMap(
        /* [in] */ IMap* m,
        /* [in] */ const InterfaceID& keyType,
        /* [in] */ const InterfaceID& valueType);

    static AutoPtr<ISortedMap> CreateCheckedSortedMap(
        /* [in] */ ISortedMap* m,
        /* [in] */ const InterfaceID& keyType,
        /* [in] */ const InterfaceID& valueType);


    static AutoPtr<ISet> CreateSynchronizedSet(
        /* [in] */ ISet* s,
        /* [in] */ ISynchronize* mutex);

    static AutoPtr<IList> CreateSynchronizedList(
        /* [in] */ IList* l,
        /* [in] */ ISynchronize* mutex);

    static AutoPtr<IIterator> GetEmptyIterator();

    static AutoPtr<IEnumeration> GetEmptyEnumeration();

    static AutoPtr<ISet> GetEmptySet()
    {
        return GetEMPTY_SET();
    }

    static AutoPtr<IList> GetEmptyList();

    static AutoPtr<IMap> GetEmptyMap()
    {
        return GetEMPTY_MAP();
    }

    static AutoPtr<IMap> CreateSingletonMap(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* value);

    static AutoPtr<ISet> GetEMPTY_SET();

    static AutoPtr<IList> GetEMPTY_LIST();

    static AutoPtr<IMap> GetEMPTY_MAP();

    static AutoPtr<IComparator> ReverseOrder();

    static AutoPtr<IComparator> ReverseOrder(
        /* [in] */ IComparator* cmp);

private:
    static constexpr Integer REVERSE_THRESHOLD = 18;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_COLLECTIONS_H_
