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

#include "como/util/AbstractList.h"
#include <como/util/ElementEquals.h>
#include "como.util.IRandomAccess.h"
#include <comosp.h>
#include <comolog.h>

namespace como {
namespace util {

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



class Sublist : public AbstractList {
public:
    ECode Constructor(
        /* [in] */ AbstractList* list,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    ECode Set(
        /* [in] */ Integer index,
        /* [in] */ IInterface* obj,
        /* [out] */ IInterface** prevObj = nullptr) override;

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& obj) override;

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode Add(
        /* [in] */ Integer index,
        /* [in] */ IInterface* obj) override;

    ECode Remove(
        /* [in] */ Integer index,
        /* [out] */ IInterface** obj = nullptr) override;

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* result = nullptr) override;

    ECode AddAll(
        /* [in] */ Integer index,
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* result = nullptr) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IListIterator>& it) override;

    ECode SubList(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [out] */ AutoPtr<IList>& subList) override;

    using AbstractList::GetListIterator;

protected:
    ECode RemoveRange(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex) override;

private:
    ECode RangeCheck(
        /* [in] */ Integer index);

    ECode RangeCheckForAdd(
        /* [in] */ Integer index);

    String OutOfBoundsMsg(
        /* [in] */ Integer index);

    ECode CheckForComodification();

private:
    AutoPtr<AbstractList> mL;
    Integer mOffset;
    Integer mSize;
};

//-------------------------------------------------------------------------

class RandomAccessSubList : public Sublist, public IRandomAccess {
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ AbstractList* list,
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex);

    ECode SubList(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [out] */ AutoPtr<IList>& subList) override;
};

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(AbstractList, AbstractCollection, IList);

ECode AbstractList::Constructor()
{
    return NOERROR;
}

ECode AbstractList::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* result)
{
    Integer size;
    GetSize(size);
    FAIL_RETURN(Add(size, obj));
    if (nullptr != result)
        *result = true;
    return NOERROR;
}

ECode AbstractList::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj,
    /* [out] */ IInterface** prevObj)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode AbstractList::Add(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode AbstractList::Remove(
    /* [in] */ Integer index,
    /* [out] */ IInterface** obj)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode AbstractList::IndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    AutoPtr<IListIterator> it;
    FAIL_RETURN(GetListIterator(it));

    if (nullptr == obj) {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> next;
            FAIL_RETURN(it->Next(next));
            if (nullptr == next) {
                return it->GetPreviousIndex(index);
            }
        }
    } else {
        Boolean hasNext;
        while (true) {
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> next;
            FAIL_RETURN(it->Next(next));
            if (Object::Equals(obj, next)) {
                return it->GetPreviousIndex(index);
            }
        }
    }
    index = -1;
    return NOERROR;
}

ECode AbstractList::LastIndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    Integer size;
    FAIL_RETURN(GetSize(size));

    /**
     * The walk goes backward from the very end, which is where java starts
     * it: listIterator(size()) - and not the one-arg listIterator(), which
     * stands at the first place and has nothing before it.
     */
    AutoPtr<IListIterator> it;
    FAIL_RETURN(GetListIterator(size, it));

    if (nullptr == obj) {
        Boolean hasPrev;
        while (true) {
            FAIL_RETURN(it->HasPrevious(hasPrev));
            if (!hasPrev) {
                break;
            }
            AutoPtr<IInterface> prev;
            FAIL_RETURN(it->Previous(prev));
            if (nullptr == prev) {
                return it->GetNextIndex(index);
            }
        }
    } else {
        Boolean hasPrev;
        while (true) {
            FAIL_RETURN(it->HasPrevious(hasPrev));
            if (!hasPrev) {
                break;
            }
            AutoPtr<IInterface> prev;
            FAIL_RETURN(it->Previous(prev));
            if (Object::Equals(obj, prev)) {
                return it->GetNextIndex(index);
            }
        }
    }
    index = -1;
    return NOERROR;
}

ECode AbstractList::Clear()
{
    Integer size;
    GetSize(size);

    // What taking them all out answered is the answer of the call: a list
    // that will not have its elements taken out does not clear itself.
    return RemoveRange(0, size);
}

ECode AbstractList::AddAll(
    /* [in] */ Integer index,
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(RangeCheckForAdd(index));
    Boolean modified = false;
    AutoPtr<IIterator> it;
    FAIL_RETURN(IteratorToWalk(c, it));
    Boolean hasNext;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        Add(index++, e);
        modified = true;
    }
    if (nullptr != result) {
        *result = modified;
    }
    return NOERROR;
}

ECode AbstractList::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new Itr(this);
    if (nullptr == it)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode AbstractList::GetListIterator(
    /* [out] */ AutoPtr<IListIterator>& it)
{
    return GetListIterator(0, it);
}

ECode AbstractList::GetListIterator(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IListIterator>& it)
{
    FAIL_RETURN(RangeCheckForAdd(index));
    it = new ListItr(this, index);
    if (nullptr == it)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode AbstractList::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& subList)
{
    if (nullptr != Probe(IID_IRandomAccess)) {
        AutoPtr<RandomAccessSubList> list = new RandomAccessSubList();
        if (nullptr == list)
            return E_OUT_OF_MEMORY_ERROR;

        FAIL_RETURN(list->Constructor(this, fromIndex, toIndex));
        subList = list.Get();
        return NOERROR;
    } else {
        AutoPtr<Sublist> list = new Sublist();
        if (nullptr == list)
            return E_OUT_OF_MEMORY_ERROR;

        FAIL_RETURN(list->Constructor(this, fromIndex, toIndex));
        subList = list.Get();
        return NOERROR;
    }
}

ECode AbstractList::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    if (IInterface::Equals(obj, (IList*)this)) {
        result = true;
        return NOERROR;
    }
    if (nullptr == IList::Probe(obj)) {
        result = false;
        return NOERROR;
    }

    AutoPtr<IListIterator> e1, e2;
    FAIL_RETURN(GetListIterator(e1));

    FAIL_RETURN(IList::Probe(obj)->GetListIterator(e2));

    // Each walk is asked before the comparison starts, at the foot of every
    // pass, and once more when the passes stop agreeing - and what any ask
    // refuses with is what the whole equals answers (B195 left the two-walk
    // shape behind; B197 picks it up).
    Boolean hasNext1 = false, hasNext2 = false;
    FAIL_RETURN(e1->HasNext(hasNext1));
    FAIL_RETURN(e2->HasNext(hasNext2));
    Boolean same = false;
    while (hasNext1 && hasNext2) {
        AutoPtr<IInterface> o1, o2;
        FAIL_RETURN(e1->Next(o1));
        FAIL_RETURN(e2->Next(o2));
        FAIL_RETURN(ElementEquals(o1, o2, same));
        if (!same) {
            result = false;
            return NOERROR;
        }
        FAIL_RETURN(e1->HasNext(hasNext1));
        FAIL_RETURN(e2->HasNext(hasNext2));
    }
    FAIL_RETURN(e1->HasNext(hasNext1));
    FAIL_RETURN(e2->HasNext(hasNext2));
    result = !(hasNext1 || hasNext2);
    return NOERROR;
}

ECode AbstractList::GetHashCode(
    /* [out] */ Long& hash)
{
    // Same as Java List.hashCode(): accumulate in 32-bit int, so that
    // overflow wraps, then widen the result to Long. The accumulation is done
    // unsigned, where the wraparound is defined.
    unsigned int hashCode = 1;
    AutoPtr<IIterator> it;
    FAIL_RETURN(GetIterator(it));

    Boolean hasNext;
    while (true) {
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        Long elementHash = 0;
        FAIL_RETURN(ElementHashCode(e, elementHash));
        hashCode = 31u * hashCode + (unsigned int)(Integer)elementHash;
    }
    hash = static_cast<Integer>(hashCode);
    return NOERROR;
}

ECode AbstractList::RemoveRange(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    AutoPtr<IListIterator> it;
    FAIL_RETURN(GetListIterator(fromIndex, it));

    for (Integer i = 0, n = toIndex - fromIndex; i < n; i++) {
        AutoPtr<IInterface> e;
        FAIL_RETURN(it->Next(e));
        // The same as clear(): what the walk refuses is the answer.
        FAIL_RETURN(it->Remove());
    }
    return NOERROR;
}

ECode AbstractList::RangeCheckForAdd(
    /* [in] */ Integer index)
{
    Integer size;
    if (index < 0 || (GetSize(size), index > size)) {
        Logger::E("AbstractList", "%s", OutOfBoundsMsg(index).string());
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

String AbstractList::OutOfBoundsMsg(
    /* [in] */ Integer index)
{
    Integer size;
    GetSize(size);
    return String::Format("Index: %d, Size: %d", index, size);
}

ECode AbstractList::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    return AbstractCollection::AddAll(c, result);
}

ECode AbstractList::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return AbstractCollection::Contains(obj, result);
}

ECode AbstractList::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return AbstractCollection::ContainsAll(c, result);
}

ECode AbstractList::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return AbstractCollection::IsEmpty(empty);
}

ECode AbstractList::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::Remove(obj, changed);
}

ECode AbstractList::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RemoveAll(c, changed);
}

ECode AbstractList::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RetainAll(c, changed);
}

ECode AbstractList::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return AbstractCollection::ToArray(objs);
}

ECode AbstractList::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return AbstractCollection::ToArray(iid, objs);
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(AbstractList::Itr, LightRefBase, IIterator);

ECode AbstractList::Itr::HasNext(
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
    FAIL_RETURN(CheckForComodification());

    Integer size;
    mOwner->GetSize(size);
    result = mCursor != size;
    return NOERROR;
}

ECode AbstractList::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    FAIL_RETURN(CheckForComodification());
    Integer i = mCursor;
    ECode ec = mOwner->Get(i, object);
    if (FAILED(ec)) {
        FAIL_RETURN(CheckForComodification());
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mLastRet = i;
    mCursor = i + 1;
    return NOERROR;
}

ECode AbstractList::Itr::Remove()
{
    if (mLastRet < 0) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    FAIL_RETURN(CheckForComodification());

    ECode ec = mOwner->Remove(mLastRet);
    /**
     * java turns one answer into ConcurrentModificationException: the index it
     * remembers is not one any more, which is what a list changed behind the
     * walk hands back. Anything else - a list that does not take its elements
     * out, for one - is answered as it came.
     */
    if ((ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) ||
        (ec == como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION)) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    if (FAILED(ec)) {
        /**
         * Asked apart from FAIL_RETURN: that macro declares a variable of
         * its own and calls it ec, so handing it one named ec initialises
         * the new one from itself and answers nothing at all.
         */
        return ec;
    }
    if (mLastRet < mCursor) {
        mCursor--;
    }
    mLastRet = -1;
    mExpectedModCount = mOwner->mModCount;
    return NOERROR;
}

ECode AbstractList::Itr::CheckForComodification()
{
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(AbstractList::ListItr, Itr, IListIterator);

ECode AbstractList::ListItr::HasPrevious(
    /* [out] */ Boolean& result)
{
    result = mCursor != 0;
    return NOERROR;
}

ECode AbstractList::ListItr::Previous(
    /* [out] */ AutoPtr<IInterface>& object)
{
    FAIL_RETURN(CheckForComodification());
    Integer i = mCursor - 1;
    ECode ec = mOwner->Get(i, object);
    if (FAILED(ec)) {
        FAIL_RETURN(CheckForComodification());
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mLastRet = mCursor = i;
    return NOERROR;
}

ECode AbstractList::ListItr::GetNextIndex(
    /* [out] */ Integer& index)
{
    index = mCursor;
    return NOERROR;
}

ECode AbstractList::ListItr::GetPreviousIndex(
    /* [out] */ Integer& index)
{
    index = mCursor - 1;
    return NOERROR;
}

ECode AbstractList::ListItr::Set(
    /* [in] */ IInterface* object)
{
    if (mLastRet < 0) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    FAIL_RETURN(CheckForComodification());

    ECode ec = mOwner->Set(mLastRet, object);
    if (FAILED(ec)) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    mExpectedModCount = mOwner->mModCount;
    return NOERROR;
}

ECode AbstractList::ListItr::Add(
    /* [in] */ IInterface* object)
{
    FAIL_RETURN(CheckForComodification());

    Integer i = mCursor;
    ECode ec = mOwner->Add(i, object);
    if (FAILED(ec)) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    mLastRet = -1;
    mCursor = i + 1;
    mExpectedModCount = mOwner->mModCount;
    return NOERROR;
}

ECode AbstractList::ListItr::HasNext(
    /* [out] */ Boolean& result)
{
    return Itr::HasNext(result);
}

ECode AbstractList::ListItr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    return Itr::Next(object);
}

ECode AbstractList::ListItr::Remove()
{
    return Itr::Remove();
}

//-------------------------------------------------------------------------

ECode Sublist::Constructor(
    /* [in] */ AbstractList* list,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    Integer size;
    /**
     * Either end of the part that is asked for has to be a place of the list;
     * a beginning that is behind its end is a different mistake, and java
     * answers it differently, so the two are asked apart.
     */
    if (fromIndex < 0) {
        Logger::E("SubList", "fromIndex: %d", fromIndex);
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if ((list->GetSize(size), toIndex > size)) {
        Logger::E("SubList", "toIndex: %d, size: %d", toIndex, size);
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (fromIndex > toIndex) {
        Logger::E("SubList", "fromIndex: %d, toIndex: %d", fromIndex, toIndex);
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mL = list;
    mOffset = fromIndex;
    mSize = toIndex - fromIndex;
    mModCount = mL->mModCount;
    return NOERROR;
}

ECode Sublist::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj,
    /* [out] */ IInterface** prevObj)
{
    FAIL_RETURN(RangeCheck(index));
    FAIL_RETURN(CheckForComodification());
    return mL->Set(index + mOffset, obj, prevObj);
}

ECode Sublist::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& obj)
{
    FAIL_RETURN(RangeCheck(index));
    FAIL_RETURN(CheckForComodification());
    return mL->Get(index + mOffset, obj);
}

ECode Sublist::GetSize(
    /* [out] */ Integer& size)
{
    FAIL_RETURN(CheckForComodification());
    size = mSize;
    return NOERROR;
}

ECode Sublist::Add(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj)
{
    FAIL_RETURN(RangeCheckForAdd(index));
    FAIL_RETURN(CheckForComodification());
    mL->Add(index + mOffset, obj);
    mModCount = mL->mModCount;
    mSize++;
    return NOERROR;
}

ECode Sublist::Remove(
    /* [in] */ Integer index,
    /* [out] */ IInterface** obj)
{
    FAIL_RETURN(RangeCheck(index));
    FAIL_RETURN(CheckForComodification());
    FAIL_RETURN(mL->Remove(index + mOffset, obj));
    mModCount = mL->mModCount;
    mSize--;
    return NOERROR;
}

ECode Sublist::RemoveRange(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    FAIL_RETURN(CheckForComodification());

    /**
     * What the list behind it says is what this one says: a window may not
     * shrink by what was not taken out, nor answer as if it had been.
     */
    FAIL_RETURN(mL->RemoveRange(fromIndex + mOffset, toIndex + mOffset));
    mModCount = mL->mModCount;
    mSize -= (toIndex - fromIndex);
    return NOERROR;
}

ECode Sublist::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    return AddAll(mSize, c);
}

ECode Sublist::AddAll(
    /* [in] */ Integer index,
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(RangeCheckForAdd(index));
    Integer cSize;
    c->GetSize(cSize);
    if (cSize == 0) {
        if (nullptr != result)
            *result = false;
        return NOERROR;
    }

    FAIL_RETURN(CheckForComodification());
    mL->AddAll(index + mOffset, c, result);
    mModCount = mL->mModCount;
    mSize += cSize;
    if (nullptr != result)
        *result = true;
    return NOERROR;
}

ECode Sublist::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    AutoPtr<IListIterator> lit;
    FAIL_RETURN(GetListIterator(lit));

    it = std::move(lit);
    return NOERROR;
}

ECode Sublist::GetListIterator(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IListIterator>& it)
{
    FAIL_RETURN(CheckForComodification());
    FAIL_RETURN(RangeCheckForAdd(index));

    class _ListIterator : public LightRefBase, public IListIterator, public IIterator {
    public:
        _ListIterator(
            /* [in] */ Sublist* owner,
            /* [in] */ Integer index)
            : mOwner(owner)
        {
            mOwner->mL->GetListIterator(index + mOwner->mOffset, mIt);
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
            } else if (iid == IID_IListIterator) {
                return (IListIterator*)this;
            } else if (iid == IID_IIterator) {
                return (IIterator*)this;
            }
            return nullptr;
        }

        ECode GetInterfaceID(
            /* [in] */ IInterface* object,
            /* [out] */ InterfaceID& iid) override
        {
            if (object == (IInterface*)(IListIterator*)this) {
                iid = IID_IListIterator;
                return NOERROR;
            } else if (object == (IInterface*)(IIterator*)this) {
                iid = IID_IIterator;
                return NOERROR;
            }
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }

        ECode HasNext(
            /* [out] */ Boolean& result) override
        {
            Integer nidx;
            GetNextIndex(nidx);
            result = nidx < mOwner->mSize;
            return NOERROR;
        }

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override
        {
            Boolean hasNext;
            FAIL_RETURN(HasNext(hasNext));
            if (hasNext) {
                return mIt->Next(object);
            }
            return E_NO_SUCH_ELEMENT_EXCEPTION;
        }

        ECode HasPrevious(
            /* [out] */ Boolean& result) override
        {
            Integer pidx;
            GetPreviousIndex(pidx);
            result = pidx >= 0;
            return NOERROR;
        }

        ECode Previous(
            /* [out] */ AutoPtr<IInterface>& object) override
        {
            Boolean hasPrev = false;
            if (HasPrevious(hasPrev), hasPrev) {
                return mIt->Previous(object);
            }
            return E_NO_SUCH_ELEMENT_EXCEPTION;
        }

        ECode GetNextIndex(
            /* [out] */ Integer& index) override
        {
            Integer idx;
            mIt->GetNextIndex(idx);
            index = idx - mOwner->mOffset;
            return NOERROR;
        }

        ECode GetPreviousIndex(
            /* [out] */ Integer& index) override
        {
            Integer idx;
            mIt->GetPreviousIndex(idx);
            index = idx - mOwner->mOffset;
            return NOERROR;
        }

        ECode Remove() override
        {
            mIt->Remove();
            mOwner->mModCount = mOwner->mL->mModCount;
            mOwner->mSize--;
            return NOERROR;
        }

        ECode Set(
            /* [in] */ IInterface* object) override
        {
            return mIt->Set(object);
        }

        ECode Add(
            /* [in] */ IInterface* object) override
        {
            mIt->Add(object);
            mOwner->mModCount = mOwner->mL->mModCount;
            mOwner->mSize++;
            return NOERROR;
        }

    private:
        Sublist* mOwner;
        AutoPtr<IListIterator> mIt;
    };

    it = new _ListIterator(this, index);
    if (nullptr == it)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode Sublist::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& subList)
{
    AutoPtr<Sublist> list = new Sublist();
    if (nullptr == list)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(list->Constructor(this, fromIndex, toIndex));
    subList = std::move(list);
    return NOERROR;
}

ECode Sublist::RangeCheck(
    /* [in] */ Integer index)
{
    if (index < 0 || index >= mSize) {
        Logger::E("SubList", "%s", OutOfBoundsMsg(index).string());
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

ECode Sublist::RangeCheckForAdd(
    /* [in] */ Integer index)
{
    if (index < 0 || index > mSize) {
        Logger::E("SubList", "%s", OutOfBoundsMsg(index).string());
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

String Sublist::OutOfBoundsMsg(
    /* [in] */ Integer index)
{
    return String::Format("Index: %d, Size: %d", index, mSize);
}

ECode Sublist::CheckForComodification()
{
    if (mModCount != mL->mModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(RandomAccessSubList, Sublist, IRandomAccess);

ECode RandomAccessSubList::Constructor(
    /* [in] */ AbstractList* list,
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    return Sublist::Constructor(list, fromIndex, toIndex);
}

ECode RandomAccessSubList::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& subList)
{
    AutoPtr<RandomAccessSubList> list = new RandomAccessSubList();
    FAIL_RETURN(list->Constructor(this, fromIndex, toIndex));
    subList = list.Get();
    return NOERROR;
}

}  // namespace util
}  // namespace como
