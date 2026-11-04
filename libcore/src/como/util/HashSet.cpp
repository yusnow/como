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

#include "como/core/Math.h"
#include "como/util/CHashMap.h"
#include "como/util/CLinkedHashMap.h"
#include "como/util/HashSet.h"

using como::core::IID_ICloneable;
using como::core::Math;
using como::io::IID_ISerializable;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_3(HashSet, AbstractSet, IHashSet, ICloneable, ISerializable);

AutoPtr<IInterface> HashSet::GetPRESENT()
{
    static AutoPtr<IObject> PRESENT = new Object();
    return PRESENT.Get();
}

ECode HashSet::Constructor()
{
    return CHashMap::New(IID_IHashMap, (IInterface**)&mMap);
}

ECode HashSet::Constructor(
    /* [in] */ ICollection* c)
{
    // A collection that is not there has no size to be asked for, and
    // nothing in it to hold.
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    c->GetSize(size);
    FAIL_RETURN(CHashMap::New(Math::Max((Integer)(size / .75f) + 1, 16), IID_IHashMap,
                              (IInterface**)&mMap));
    return AddAll(c);
}

ECode HashSet::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Float loadFactor)
{
    return CHashMap::New(initialCapacity, loadFactor, IID_IHashMap, (IInterface**)&mMap);
}

ECode HashSet::Constructor(
    /* [in] */ Integer initialCapacity)
{
    return CHashMap::New(initialCapacity, IID_IHashMap, (IInterface**)&mMap);
}

ECode HashSet::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Float loadFactor,
    /* [in] */ Boolean dummy)
{
    return CLinkedHashMap::New(initialCapacity, loadFactor, IID_IHashMap, (IInterface**)&mMap);
}

ECode HashSet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    AutoPtr<ISet> keys;
    FAIL_RETURN(mMap->GetKeySet(keys));
    return keys->GetIterator(it);
}

ECode HashSet::GetSize(
    /* [out] */ Integer& size)
{
    return mMap->GetSize(size);
}

ECode HashSet::IsEmpty(
    /* [out] */ Boolean& result)
{
    return mMap->IsEmpty(result);
}

ECode HashSet::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mMap->ContainsKey(obj, result);
}

ECode HashSet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* modified)
{
    AutoPtr<IInterface> prevVal;
    // What is put in is not put in if the table underneath does not take
    // it: the set is told about it rather than answering as if it had been
    // put in.
    FAIL_RETURN(mMap->Put(obj, GetPRESENT(), &prevVal));
    if (nullptr != modified) {
        *modified = nullptr == prevVal;
    }
    return NOERROR;
}

ECode HashSet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    AutoPtr<IInterface> prevVal;
    FAIL_RETURN(mMap->Remove(obj, &prevVal));
    if (nullptr != contained) {
        *contained = IInterface::Equals(prevVal, GetPRESENT());
    }
    return NOERROR;
}

ECode HashSet::Clear()
{
    return mMap->Clear();
}

ECode HashSet::CloneImpl(
    /* [in] */ IHashSet* newObj)
{
    if (nullptr == newObj) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    HashSet* set = (HashSet*)newObj;
    AutoPtr<IHashMap> map;
    // The destination is created with `new(addr) CXxx()` (see C LinkedHashSet::
    // Clone / CHashSet::Clone in util.cpp), so its mMap is still null here.
    // The map that must be cloned is THIS object's, and the clone belongs to
    // the destination -- the previous code read the (null) destination map and
    // stored the result back into the source.
    if (nullptr == mMap) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(ICloneable::Probe(mMap)->Clone(IID_IHashMap, (IInterface**)&map));
    set->mMap = map;
    return NOERROR;
}

ECode HashSet::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractSet::AddAll(c, changed);
}

ECode HashSet::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return AbstractSet::ContainsAll(c, result);
}

ECode HashSet::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return AbstractSet::Equals(obj, result);
}

ECode HashSet::GetHashCode(
    /* [out] */ Long& hash)
{
    return AbstractSet::GetHashCode(hash);
}

ECode HashSet::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractSet::RemoveAll(c, changed);
}

ECode HashSet::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractSet::RetainAll(c, changed);
}

ECode HashSet::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return AbstractSet::ToArray(objs);
}

ECode HashSet::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return AbstractSet::ToArray(iid, objs);
}

}  // namespace util
}  // namespace como
