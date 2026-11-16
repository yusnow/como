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

#ifndef COMO_UTIL_IDENTITYHASHMAP_H_
#define COMO_UTIL_IDENTITYHASHMAP_H_

#include "como/util/AbstractMap.h"
#include "como.util.IIterator.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"

namespace como {
namespace util {

/**
 * A map whose keys are matched by identity and not by equality, the
 * counterpart of java's IdentityHashMap: two keys that are equal to each other
 * but are not the same object stand as two entries, and looking one of them up
 * never answers the value of the other.
 *
 * What "the same object" means here is the pointer: this tree holds every
 * object through one handle, so two handles to one object are the same handle.
 * What is hashed is where the object lives (java's System.identityHashCode
 * answers of the object's place as well, not of its contents).
 *
 * The table is flat: a key at an even place, its value at the odd one after it,
 * and a place that is taken is probed forwards - java's own table is laid out
 * the same way.
 */
class COM_PUBLIC IdentityHashMap
    : public AbstractMap
{
public:
    /**
     * A pair as the map holds it: asked through it, the pair answers the map
     * as the map stands now, so setting a value through it sets the value in
     * the map.
     */
    class AnEntry
        : public Object
        , public IMapEntry
    {
    public:
        AnEntry(
            /* [in] */ IdentityHashMap* owner,
            /* [in] */ Integer place);

        COMO_INTERFACE_DECL();

        ECode Equals(
            /* [in] */ IInterface* obj,
            /* [out] */ Boolean& result) override;

        ECode GetHashCode(
            /* [out] */ Long& hash) override;

        ECode GetKey(
            /* [out] */ AutoPtr<IInterface>& key) override;

        ECode GetValue(
            /* [out] */ AutoPtr<IInterface>& value) override;

        ECode SetValue(
            /* [in] */ IInterface* value,
            /* [out] */ IInterface** prevValue = nullptr) override;

    private:
        AutoPtr<IdentityHashMap> mOwner;   // held (see AbstractList.h)
        Integer mPlace;
    };

    /** A walk over the pairs that stand, from the first place to the last. */
    class AnEntryIterator
        : public Object
        , public IIterator
    {
    public:
        AnEntryIterator(
            /* [in] */ IdentityHashMap* owner);

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        AutoPtr<IdentityHashMap> mOwner;   // held (see AbstractList.h)
        Integer mWhere = 0;
        Integer mLast = -1;
    };

    /** The pairs of the map as a set, which is what the map hands out. */
    class AnEntrySet
        : public Object
        , public ISet
    {
    public:
        AnEntrySet(
            /* [in] */ IdentityHashMap* owner);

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
        AutoPtr<IdentityHashMap> mOwner;   // held (see AbstractList.h)
    };

    IdentityHashMap();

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

    ECode Remove(
        /* [in] */ IInterface* key,
        /* [out] */ IInterface** prevValue = nullptr) override;

    ECode Clear() override;

    ECode GetEntrySet(
        /* [out] */ AutoPtr<ISet>& entries) override;

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

    /** Where the pair asked for stands in the table, or -1. */
    Integer PlaceOf(
        /* [in] */ IInterface* key);

    /** Whether a pair stands at a place of the table. */
    Boolean StandsAt(
        /* [in] */ Integer place);

    /**
     * What a key is kept as: a key that is null is kept as a stand-in of its
     * own, an empty place of the table being a null itself.
     */
    static IInterface* KeyAsStored(
        /* [in] */ IInterface* key);

    /** The key as it is answered: the stand-in answers null. */
    static IInterface* KeyAsAnswered(
        /* [in] */ IInterface* stored);

    /** The key standing at a place of the table (places are even). */
    IInterface* KeyAt(
        /* [in] */ Integer place);

    /** The value standing after the key at a place of the table. */
    IInterface* ValueAt(
        /* [in] */ Integer place);

    /** Sets the value standing after the key at a place, answering what was
     * there. */
    void SetValueAt(
        /* [in] */ Integer place,
        /* [in] */ IInterface* value,
        /* [out] */ IInterface** prevValue);

    /** How many places the table has (pairs stand at the even ones). */
    Integer PlaceCount();

    /** What the object given hashes to, which is where it lives. */
    static Integer HashOf(
        /* [in] */ IInterface* key);

private:
    /** Makes room for one more pair, which is what java does at two thirds
     * full. */
    ECode MakeRoom();

    /** The table: keys at even places, their values at the odd one after. */
    Array<IInterface*> mTable;

    /** How many pairs stand. */
    Integer mCount = 0;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_IDENTITYHASHMAP_H_
