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

#include "como/util/AbstractSet.h"
#include <como/util/ElementEquals.h>
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include <comosp.h>

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(AbstractSet, AbstractCollection, ISet);

namespace {

/**
 * java's set methods walk the iterator this collection answers and read through
 * it, so a collection that hands over nothing there is answered with a
 * NullPointerException. Following it into nothing is not an answer at all.
 */
static ECode IteratorToWalk(
    /* [in] */ ICollection* c,
    /* [out] */ AutoPtr<IIterator>& it)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(c->GetIterator(it));
    if (nullptr == it) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return NOERROR;
}

} // namespace



ECode AbstractSet::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (IInterface::Equals(obj, (ISet*)this)) {
        result = true;
        return NOERROR;
    }

    if (nullptr == ISet::Probe(obj)) {
        result = false;
        return NOERROR;
    }
    ICollection* c = ICollection::Probe(obj);
    // The counts are asked with their answers taken: a size that refuses
    // says so, rather than leaving a name with nothing in it to be compared
    // (B197).
    Integer othSize = 0, thisSize = 0;
    FAIL_RETURN(c->GetSize(othSize));
    FAIL_RETURN(GetSize(thisSize));
    if (othSize != thisSize) {
        result = false;
        return NOERROR;
    }
    return ContainsAll(c, result);
}

ECode AbstractSet::GetHashCode(
    /* [out] */ Long& hash)
{
    // Same as Java Set.hashCode(): accumulate in 32-bit int, so that
    // overflow wraps, then widen the result to Long. The accumulation is
    // done unsigned, where the wraparound is defined.
    unsigned int hashCode = 0;
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(this, it));
    Boolean hasNext;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> obj;
        FAIL_RETURN(it->Next(obj));
        if (nullptr != obj) {
            Long elementHash = 0;
            FAIL_RETURN(ElementHashCode(obj, elementHash));
            hashCode += (unsigned int)(Integer)elementHash;
        }
    }
    hash = static_cast<Integer>(hashCode);
    return NOERROR;
}

ECode AbstractSet::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Boolean modified = false;

    Integer othSize, thisSize;
    if (GetSize(thisSize), c->GetSize(othSize), thisSize > othSize) {
        AutoPtr<IIterator> it;
        FAIL_RETURN(IteratorToWalk(c, it));
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> obj;
            FAIL_RETURN(it->Next(obj));
            Boolean changed;
            Remove(obj, &changed);
            modified |= changed;
        }
    } else {
        AutoPtr<IIterator> it;
        FAIL_RETURN(IteratorToWalk(this, it));
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> obj;
            FAIL_RETURN(it->Next(obj));
            Boolean contains;
            if (c->Contains(obj, contains), contains) {
                it->Remove();
                modified = true;
            }
        }
    }
    if (nullptr != changed) {
        *changed = modified;
    }
    return NOERROR;
}

ECode AbstractSet::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::Add(obj, changed);
}

ECode AbstractSet::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::AddAll(c, changed);
}

ECode AbstractSet::Clear()
{
    return AbstractCollection::Clear();
}

ECode AbstractSet::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return AbstractCollection::ContainsAll(c, result);
}

ECode AbstractSet::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return AbstractCollection::IsEmpty(empty);
}

ECode AbstractSet::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* contained)
{
    return AbstractCollection::Remove(obj, contained);
}

ECode AbstractSet::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RetainAll(c, changed);
}

ECode AbstractSet::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return AbstractCollection::ToArray(objs);
}

ECode AbstractSet::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return AbstractCollection::ToArray(iid, objs);
}

}  // namespace util
}  // namespace como
