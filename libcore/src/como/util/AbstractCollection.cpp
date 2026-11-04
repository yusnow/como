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
#include "como/util/Arrays.h"
#include "como.core.IStringBuilder.h"
#include "como.util.IIterator.h"
#include <como/util/ElementEquals.h>
#include <comosp.h>
#include <comolog.h>

using como::core::CStringBuilder;
using como::core::IID_IIterable;
using como::core::IID_IStringBuilder;
using como::core::IStringBuilder;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_2(AbstractCollection, SyncObject, ICollection, IIterable);

namespace {

/**
 * java's collection methods walk the iterator they are given (or the one this
 * collection answers) and read through it, so a collection that hands over
 * nothing there is answered with a NullPointerException. Following it into
 * nothing is not an answer at all.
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


ECode AbstractCollection::IsEmpty(
    /* [out] */ Boolean& empty)
{
    Integer size;
    GetSize(size);
    empty = (0 == size);
    return NOERROR;
}

ECode AbstractCollection::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(this, it));
    if (nullptr == obj) {
        Boolean hasNext;
        FAIL_RETURN(it->HasNext(hasNext));
        while (hasNext) {
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            if (nullptr == e) {
                result = true;
                return NOERROR;
            }
            FAIL_RETURN(it->HasNext(hasNext));
        }
    } else {
        Boolean hasNext;
        Boolean same = false;
        FAIL_RETURN(it->HasNext(hasNext));
        while (hasNext) {
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            FAIL_RETURN(ElementEquals(obj, e, same));
            if (same) {
                result = true;
                return NOERROR;
            }
            FAIL_RETURN(it->HasNext(hasNext));
        }
    }
    result = false;
    return NOERROR;
}

ECode AbstractCollection::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    // Estimate size of array; be prepared to see more or fewer elements
    Integer size;
    GetSize(size);
    Array<IInterface*> r = Array<IInterface*>(size);
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(this, it));
    for (Integer i = 0; i < r.GetLength(); i++) {
        Boolean hasNext = false;
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            return Arrays::CopyOf(r, i, objs);
        }
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        r.Set(i, e);
    }
    Boolean hasNext = false;
    FAIL_RETURN(it->HasNext(hasNext));
    if (hasNext) {
        return FinishToArray(r, it, objs);
    } else {
        *objs = new Array<IInterface*>(r);
        return NOERROR;
    }
}

ECode AbstractCollection::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    // Estimate size of array; be prepared to see more or fewer elements
    Integer size;
    GetSize(size);
    Array<IInterface*> r = Array<IInterface*>(size);
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(this, it));
    for (Integer i = 0; i < r.GetLength(); i++) {
        Boolean hasNext = false;
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            return Arrays::CopyOf(r, i, objs);
        }
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        r.Set(i, nullptr != e ? e->Probe(iid) : nullptr);
    }
    Boolean hasNext = false;
    FAIL_RETURN(it->HasNext(hasNext));
    if (hasNext) {
        return FinishToArray(r, it, iid, objs);
    } else {
        *objs = new Array<IInterface*>(r);
        return NOERROR;
    }
}

ECode AbstractCollection::FinishToArray(
    /* [in] */ Array<IInterface*>& r,
    /* [in] */ IIterator* it,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    Integer i = r.GetLength();
    Boolean hasNext;
    FAIL_RETURN(it->HasNext(hasNext));
    while (hasNext) {
        Integer cap = r.GetLength();
        if (i == cap) {
            Integer newCap = cap + (cap >> 1) + 1;
            // overflow-conscious code
            if (newCap - MAX_ARRAY_SIZE > 0) {
                FAIL_RETURN(HugeCapacity(cap + 1, &newCap));
            }
            Array<IInterface*> newArray;
            Array<IInterface*>* newArrayHeld = nullptr;
            Arrays::CopyOf(r, newCap, &newArrayHeld);
            if (nullptr != newArrayHeld) {
                newArray = *newArrayHeld;
                delete newArrayHeld;
            }
            r = newArray;
        }
        AutoPtr<IInterface> obj;
        FAIL_RETURN(it->Next(obj));
        r.Set(i++, obj);
        FAIL_RETURN(it->HasNext(hasNext));
    }
    // trim if overallocated
    if (i == r.GetLength()) {
        *objs = new Array<IInterface*>(r);
        return NOERROR;
    } else {
        return Arrays::CopyOf(r, i, objs);
    }
}

ECode AbstractCollection::FinishToArray(
    /* [in] */ Array<IInterface*>& r,
    /* [in] */ IIterator* it,
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    Integer i = r.GetLength();
    Boolean hasNext;
    FAIL_RETURN(it->HasNext(hasNext));
    while (hasNext) {
        Integer cap = r.GetLength();
        if (i == cap) {
            Integer newCap = cap + (cap >> 1) + 1;
            // overflow-conscious code
            if (newCap - MAX_ARRAY_SIZE > 0) {
                FAIL_RETURN(HugeCapacity(cap + 1, &newCap));
            }
            Array<IInterface*> newArray;
            Array<IInterface*>* newArrayHeld = nullptr;
            Arrays::CopyOf(r, newCap, &newArrayHeld);
            if (nullptr != newArrayHeld) {
                newArray = *newArrayHeld;
                delete newArrayHeld;
            }
            r = newArray;
        }
        AutoPtr<IInterface> obj;
        FAIL_RETURN(it->Next(obj));
        /**
         * An element that is not there has nothing to be asked for; asking it
         * anyway is reading through a null handle. The overload above writes
         * such an element back as it came, and so does this one.
         */
        r.Set(i++, (nullptr == obj) ? nullptr : obj->Probe(iid));
        FAIL_RETURN(it->HasNext(hasNext));
    }
    // trim if overallocated
    if (i == r.GetLength()) {
        *objs = new Array<IInterface*>(r);
        return NOERROR;
    } else {
        return Arrays::CopyOf(r, i, objs);
    }
}

ECode AbstractCollection::HugeCapacity(
    /* [in] */ Integer minCapacity,
    /* [out] */ Integer* newCapacity)
{
    if (minCapacity < 0) {
        Logger::E("AbstractCollection", "Required array size too large");
        return E_OUT_OF_MEMORY_ERROR;
    }
    *newCapacity = minCapacity > MAX_ARRAY_SIZE ? IInteger::MAX_VALUE : MAX_ARRAY_SIZE;
    return NOERROR;
}

ECode AbstractCollection::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode AbstractCollection::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(this, it));
    if (nullptr == obj) {
        Boolean hasNext;
        FAIL_RETURN(it->HasNext(hasNext));
        while (hasNext) {
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            if (nullptr == e) {
                /**
                 * A walk that will not take the element out refuses the whole
                 * call, rather than answering as if it had: java asks the walk
                 * to remove it too, and what that answers comes out of here.
                 */
                FAIL_RETURN(it->Remove());
                if (nullptr != changed)
                    *changed = true;
                return NOERROR;
            }
            FAIL_RETURN(it->HasNext(hasNext));
        }
    } else {
        Boolean hasNext;
        Boolean same = false;
        FAIL_RETURN(it->HasNext(hasNext));
        while (hasNext) {
            AutoPtr<IInterface> e;
            FAIL_RETURN(it->Next(e));
            FAIL_RETURN(ElementEquals(obj, e, same));
            if (same) {
                FAIL_RETURN(it->Remove());
                if (nullptr != changed)
                    *changed = true;
                return NOERROR;
            }
            FAIL_RETURN(it->HasNext(hasNext));
        }
    }
    if (nullptr != changed)
        *changed = false;
    return NOERROR;
}

ECode AbstractCollection::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(c, it));
    Boolean hasNext = false;
    FAIL_RETURN(it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        Boolean contains = false;
        FAIL_RETURN(Contains(e, contains));
        if (!contains) {
            result = false;
            return NOERROR;
        }
        FAIL_RETURN(it->HasNext(hasNext));
    }
    result = true;
    return NOERROR;
}

ECode AbstractCollection::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Boolean modified = false;
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(c, it));
    Boolean hasNext;
    FAIL_RETURN(it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        /**
         * What putting in one of them says is what putting in all of them
         * says. A window that will not take one of them refuses the whole
         * call, rather than answering as if it had taken what it did not:
         * the java one walks the collection with add() too, and what add()
         * refuses comes out of addAll(). Reading an answer that add() never
         * gave - which is what asking an unasked Boolean does - is no way to
         * tell either.
         */
        Boolean result = false;
        FAIL_RETURN(Add(e, &result));
        if (result) {
            modified = true;
        }
        FAIL_RETURN(it->HasNext(hasNext));
    }
    if (nullptr != changed)
        *changed = modified;
    return NOERROR;
}

ECode AbstractCollection::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Boolean modified = false;
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(this, it));
    Boolean hasNext = false;
    FAIL_RETURN(it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        Boolean result = false;
        FAIL_RETURN(c->Contains(e, result));
        if (result) {
            /**
             * The same as in Remove and Clear above: a walk that will not take
             * the element out refuses the whole call, and what it refuses with
             * is what comes out of here. java asks its own walk to remove as
             * well, and a list that does not take its elements out answers an
             * UnsupportedOperationException rather than "the ones you named are
             * gone" while every one of them still stands there.
             */
            FAIL_RETURN(it->Remove());
            modified = true;
        }
        FAIL_RETURN(it->HasNext(hasNext));
    }
    if (nullptr != changed)
        *changed = modified;
    return NOERROR;
}

ECode AbstractCollection::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Boolean modified = false;
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(this, it));
    Boolean hasNext = false;
    FAIL_RETURN(it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        Boolean result = false;
        FAIL_RETURN(c->Contains(e, result));
        if (!result) {
            // What the walk refuses is what this answers, as in RemoveAll.
            FAIL_RETURN(it->Remove());
            modified = true;
        }
        FAIL_RETURN(it->HasNext(hasNext));
    }
    if (nullptr != changed)
        *changed = modified;
    return NOERROR;
}

ECode AbstractCollection::Clear()
{
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(this, it));
    Boolean hasNext;
    FAIL_RETURN(it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        /**
         * A list that will not have its elements taken out does not clear
         * itself: java's own clear asks the walk to remove each of them, and
         * what that refuses is the answer of the call.
         */
        FAIL_RETURN(it->Remove());
        FAIL_RETURN(it->HasNext(hasNext));
    }
    return NOERROR;
}

ECode AbstractCollection::ToString(
    /* [out] */ String& str)
{
    /**
     * What the walk says has to be listened to. An iterator that refuses to
     * answer - because what it walks was changed behind its back - is not
     * asked again: what it refuses with is what this call answers, and
     * nothing at all is written. Taken the other way, the walk was asked of
     * an iterator that was not there, which is not a thing that can be asked.
     */
    AutoPtr<IIterator> it;
    FAIL_RETURN(GetIterator(it));
    Boolean hasNext = false;
    FAIL_RETURN(it->HasNext(hasNext));
    if (!hasNext) {
        str = "[]";
        return NOERROR;
    }

    AutoPtr<IStringBuilder> sb;
    CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb);
    sb->Append(U'[');
    for (;;) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        if (IInterface::Equals(e, (ICollection*)this)) {
            sb->Append(String("(this Collection)"));
        }
        else {
            // The text of the element is what the element's own ToString
            // says, and what it refuses is refused here: the refusal of a
            // collection standing inside another is not swallowed into a
            // text of nothing (B193).
            FAIL_RETURN(sb->Append(e));
        }
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            sb->Append(U']');
            sb->ToString(str);
            return NOERROR;
        }
        sb->Append(U',');
        sb->Append(U' ');
    }
}

ECode AbstractCollection::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return SyncObject::Equals(obj, result);
}

ECode AbstractCollection::GetHashCode(
    /* [out] */ Long& hash)
{
    return SyncObject::GetHashCode(hash);
}

}  // namespace util
}  // namespace como
