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

#include "como/core/AutoLock.h"
#include "como/util/Arrays.h"
#include "como/util/Collections.h"
#include "como/util/Vector.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::IID_ICloneable;
using como::io::IID_ISerializable;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_4(Vector, AbstractList, IVector, IRandomAccess, ICloneable, ISerializable);

ECode Vector::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Integer capacityIncrement)
{
    if (initialCapacity < 0) {
        Logger::E("Vector", "Illegal Capacity: %d", initialCapacity);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mElementData = Array<IInterface*>(initialCapacity);
    mCapacityIncrement = capacityIncrement;
    return NOERROR;
}

ECode Vector::Constructor(
    /* [in] */ Integer initialCapacity)
{
    return Constructor(initialCapacity, 0);
}

ECode Vector::Constructor()
{
    return Constructor(10);
}

ECode Vector::Constructor(
    /* [in] */ ICollection* c)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Array<IInterface*>* mElementDataHeld = nullptr;
    c->ToArray(&mElementDataHeld);
    if (nullptr != mElementDataHeld) { mElementData = *mElementDataHeld; delete mElementDataHeld; }
    mElementCount = mElementData.GetLength();
    return NOERROR;
}

ECode Vector::CopyInto(
    /* [out] */ Array<IInterface*>& anArray)
{
    AutoLock lock(this);

    /**
     * What is copied has to have somewhere to go: an array that is too
     * narrow for what is in it is not filled with part of it, and nothing
     * else is written either.
     */
    if (anArray.GetLength() < mElementCount) {
        Logger::E("Vector", "An array of %d for %d elements.",
                  anArray.GetLength(), mElementCount);
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    anArray.Copy(0, mElementData, 0, mElementCount);
    return NOERROR;
}

ECode Vector::TrimToSize()
{
    AutoLock lock(this);

    mModCount++;
    Integer oldCapacity = mElementData.GetLength();
    if (mElementCount < oldCapacity) {
        Array<IInterface*>* mElementDataHeld = nullptr;
        ECode ecOfCopy = Arrays::CopyOf(mElementData, mElementCount, &mElementDataHeld);
        if (nullptr != mElementDataHeld) { mElementData = *mElementDataHeld; delete mElementDataHeld; }
        return ecOfCopy;
    }
    return NOERROR;
}

ECode Vector::EnsureCapacity(
    /* [in] */ Integer minCapacity)
{
    AutoLock lock(this);

    if (minCapacity > 0) {
        mModCount++;
        return EnsureCapacityHelper(minCapacity);
    }
    return NOERROR;
}

ECode Vector::EnsureCapacityHelper(
    /* [in] */ Integer minCapacity)
{
    /**
     * A capacity near the top of what an Integer holds is not something this
     * table can be asked to become. Nothing whatsoever is constructed of it
     * today - what it asks for is sixteen thousand million bytes of nothing
     * but room - and the new is not refused by anybody: the pages are asked
     * for and then touched one past another, which takes minutes and answers
     * nothing. Refused here instead, with what was there left as it was.
     */
    if ((minCapacity > MAX_ARRAY_SIZE) ||
            ((Long)minCapacity * sizeof(IInterface*) > (Long)MAX_ARRAY_SIZE)) {
        Logger::E("Vector", "A capacity of %d is beyond what a table can hold",
                  minCapacity);
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    if (minCapacity - mElementData.GetLength() > 0) {
        return Grow(minCapacity);
    }
    return NOERROR;
}

ECode Vector::Grow(
    /* [in] */ Integer minCapacity)
{
    Integer oldCapacity = mElementData.GetLength();
    Integer newCapacity =
        oldCapacity + ((mCapacityIncrement > 0) ? mCapacityIncrement : oldCapacity);
    if (newCapacity - minCapacity < 0) {
        newCapacity = minCapacity;
    }
    if (newCapacity - MAX_ARRAY_SIZE > 0) {
        newCapacity = HugeCapacity(minCapacity);
    }
    /**
     * What is asked for may be more than there is to give. When it is, the
     * table behind this vector is the one it was, and the element that was
     * to go in it does not go in at all: it is not written over an element
     * that is already there.
     */
    Array<IInterface*>* mElementDataHeld = nullptr;
    ECode ecOfCopy = Arrays::CopyOf(mElementData, newCapacity, &mElementDataHeld);
    if (nullptr != mElementDataHeld) { mElementData = *mElementDataHeld; delete mElementDataHeld; }
    return ecOfCopy;
}

Integer Vector::HugeCapacity(
    /* [in] */ Integer minCapacity)
{
    return (minCapacity > MAX_ARRAY_SIZE) ? IInteger::MAX_VALUE : MAX_ARRAY_SIZE;
}

ECode Vector::SetSize(
    /* [in] */ Integer newSize)
{
    AutoLock lock(this);

    /**
     * A size that is less than nothing is no size at all: taken as it is, it
     * would leave a count of less than nothing behind, and every place that
     * is asked for is then measured against that.
     */
    if (newSize < 0) {
        Logger::E("Vector", "A size of %d is not one.", newSize);
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    mModCount++;
    if (newSize > mElementCount) {
        FAIL_RETURN(EnsureCapacityHelper(newSize));
    } else {
        for (Integer i = newSize; i < mElementCount; i++) {
            mElementData.Set(i, nullptr);
        }
    }
    mElementCount = newSize;
    return NOERROR;
}

ECode Vector::GetCapacity(
    /* [out] */ Integer& capacity)
{
    AutoLock lock(this);

    capacity = mElementData.GetLength();
    return NOERROR;
}

ECode Vector::GetSize(
    /* [out] */ Integer& size)
{
    AutoLock lock(this);
    size = mElementCount;
    return NOERROR;
}

ECode Vector::IsEmpty(
    /* [out] */ Boolean& empty)
{
    AutoLock lock(this);
    empty = mElementCount == 0;
    return NOERROR;
}

ECode Vector::GetElements(
    /* [out] */ AutoPtr<IEnumeration>& elements)
{
    class _Enumeration : public SyncObject, public IEnumeration {
    public:
        _Enumeration(
            /* [in] */ Vector* owner)
            : mOwner(owner)
        {
        }

        Integer AddRef(
            /* [in] */ HANDLE id) override
        {
            return Object::AddRef(id);
        }

        Integer Release(
            /* [in] */ HANDLE id) override
        {
            return Object::Release(id);
        }

        IInterface* Probe(
            /* [in] */ const InterfaceID& iid) override
        {
            if (iid == IID_IInterface) {
                return (IInterface*)(IEnumeration*)this;
            } else if (iid == IID_IEnumeration) {
                return (IEnumeration*)this;
            }
            return SyncObject::Probe(iid);
        }

        ECode GetInterfaceID(
            /* [in] */ IInterface* object,
            /* [out] */ InterfaceID& iid) override
        {
            if (object == (IInterface*)(IEnumeration*)this) {
                iid = IID_IEnumeration;
                return NOERROR;
            }
            return SyncObject::GetInterfaceID(object, iid);
        }

        ECode HasMoreElements(
            /* [out] */ Boolean& result) override
        {
            result = mCount < mOwner->mElementCount;
            return NOERROR;
        }

        ECode NextElement(
            /* [out] */ AutoPtr<IInterface>& object) override
        {
            AutoLock lock(mOwner);

            if (mCount < mOwner->mElementCount) {
                /**
                 * The element the walk stands in front of is the one that
                 * is answered, and the walk steps over it afterwards: a
                 * step taken first answers the element behind it, which
                 * leaves the first one of the vector out of the walk and
                 * asks for one past the last of them at the end of it.
                 */
                object = mOwner->ElementData(mCount);
                mCount++;
                return NOERROR;
            }
            Logger::E("Vector", "Vector Enumeration");
            return E_NO_SUCH_ELEMENT_EXCEPTION;
        }

    private:
        Integer mCount = 0;
        AutoPtr<Vector> mOwner;
    };

    AutoLock lock(this);

    elements = new _Enumeration(this);
    return NOERROR;
}

ECode Vector::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    Integer idx;
    IndexOf(obj, 0, idx);
    result = idx >= 0;
    return NOERROR;
}

ECode Vector::IndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    return IndexOf(obj, 0, index);
}

ECode Vector::IndexOf(
    /* [in] */ IInterface* obj,
    /* [in] */ Integer fromIndex,
    /* [out] */ Integer& index)
{
    AutoLock lock(this);

    /**
     * A place before the beginning is not one to look from: taken as it is,
     * the walk would ask the array behind this vector for what stands
     * before its first entry, which is not a thing it can answer.
     */
    /**
     * A place before the beginning is not one to look from: the walk would
     * ask the table behind this vector for what stands before its first
     * entry, which is the answer java gives as well - an index of the table
     * itself and not of the line - even when the line holds nothing at all.
     */
    if (fromIndex < 0) {
        Logger::E("Vector", "%d < 0", fromIndex);
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    if (nullptr == obj) {
        for (Integer i = fromIndex; i < mElementCount; i++) {
            if (nullptr == mElementData[i]) {
                index = i;
                return NOERROR;
            }
        }
    } else {
        for (Integer i = fromIndex; i < mElementCount; i++) {
            if (Object::Equals(obj, mElementData[i])) {
                index = i;
                return NOERROR;
            }
        }
    }
    index = -1;
    return NOERROR;
}

ECode Vector::LastIndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    return LastIndexOf(obj, mElementCount - 1, index);
}

ECode Vector::LastIndexOf(
    /* [in] */ IInterface* obj,
    /* [in] */ Integer fromIndex,
    /* [out] */ Integer& index)
{
    AutoLock lock(this);

    if (fromIndex >= mElementCount) {
        Logger::E("Vector", "%d >= %d", fromIndex, mElementCount);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    if (nullptr == obj) {
        for (Integer i = fromIndex; i >= 0; i--) {
            if (nullptr == mElementData[i]) {
                index = i;
                return NOERROR;
            }
        }
    } else {
        for (Integer i = fromIndex; i >= 0; i--) {
            if (Object::Equals(obj, mElementData[i])) {
                index = i;
                return NOERROR;
            }
        }
    }
    index = -1;
    return NOERROR;
}

ECode Vector::GetElementAt(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& element)
{
    AutoLock lock(this);

    // An index before the beginning is no more in it than one past the end:
    // the array behind this one answers the first element for either, which
    // is not what was asked for.
    if ((index < 0) || (index >= mElementCount)) {
        Logger::E("Vector", "%d >= %d", index, mElementCount);
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    element = ElementData(index);
    return NOERROR;
}

ECode Vector::GetFirstElement(
    /* [out] */ AutoPtr<IInterface>& element)
{
    AutoLock lock(this);

    if (mElementCount == 0) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    element = ElementData(0);
    return NOERROR;
}

ECode Vector::GetLastElement(
    /* [out] */ AutoPtr<IInterface>& element)
{
    AutoLock lock(this);

    if (mElementCount == 0) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    element = ElementData(mElementCount - 1);
    return NOERROR;
}

ECode Vector::SetElementAt(
    /* [in] */ IInterface* obj,
    /* [in] */ Integer index)
{
    AutoLock lock(this);

    if ((index < 0) || (index >= mElementCount)) {
        Logger::E("Vector", "%d >= %d", index, mElementCount);
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    mElementData.Set(index, obj);
    return NOERROR;
}

ECode Vector::RemoveElementAt(
    /* [in] */ Integer index)
{
    AutoLock lock(this);

    mModCount++;
    if (index >= mElementCount) {
        Logger::E("Vector", "%d >= %d", index, mElementCount);
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    } else if (index < 0) {
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    Integer j = mElementCount - index - 1;
    if (j > 0) {
        mElementData.Copy(index, mElementData, index + 1, j);
    }
    mElementCount--;
    mElementData.Set(mElementCount, nullptr);
    return NOERROR;
}

ECode Vector::InsertElementAt(
    /* [in] */ IInterface* obj,
    /* [in] */ Integer index)
{
    AutoLock lock(this);

    mModCount++;
    // One past the end is where an element is added; one before the beginning
    // is not a place at all.
    if ((index < 0) || (index > mElementCount)) {
        Logger::E("Vector", "%d >= %d", index, mElementCount);
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    FAIL_RETURN(EnsureCapacityHelper(mElementCount + 1));
    mElementData.Copy(index + 1, mElementData, index, mElementCount - index);
    mElementData.Set(index, obj);
    mElementCount++;
    return NOERROR;
}

ECode Vector::AddElement(
    /* [in] */ IInterface* e)
{
    AutoLock lock(this);

    mModCount++;
    FAIL_RETURN(EnsureCapacityHelper(mElementCount + 1));
    mElementData.Set(mElementCount++, e);
    return NOERROR;
}

ECode Vector::RemoveElement(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(this);

    mModCount++;
    Integer i;
    IndexOf(obj, i);
    if (i >= 0) {
        RemoveElementAt(i);
        if (nullptr != changed) {
            *changed = true;
        }
        return NOERROR;
    }
    if (nullptr != changed) {
        *changed = false;
    }
    return NOERROR;
}

ECode Vector::RemoveAllElements()
{
    AutoLock lock(this);

    mModCount++;
    for (Integer i = 0; i < mElementCount; i++) {
        mElementData.Set(i, nullptr);
    }

    mElementCount = 0;
    return NOERROR;
}

ECode Vector::CloneImpl(
    /* [in] */ IVector* newObj)
{
    AutoLock lock(this);

    Vector* v = (Vector*)newObj;
    Array<IInterface*> copy;
    Array<IInterface*>* copyHeld = nullptr;
    FAIL_RETURN(Arrays::CopyOf(mElementData, mElementCount, &copyHeld));
    if (nullptr != copyHeld) { copy = *copyHeld; delete copyHeld; }
    v->mElementCount = mElementCount;
    v->mElementData = std::move(copy);
    /**
     * The step the line grows by is one of its fields, and java's clone
     * copies every field: what is left behind here is a clone that doubles
     * where the line it came from grows by its step.
     */
    v->mCapacityIncrement = mCapacityIncrement;
    v->mModCount = 0;
    return NOERROR;
}

ECode Vector::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    AutoLock lock(this);

    return Arrays::CopyOf(mElementData, mElementCount, objs);
}

ECode Vector::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    AutoLock lock(this);

    Array<IInterface*> array(mElementCount);
    for (Integer i = 0; i < mElementCount; i++) {
        IInterface* element = mElementData[i];
        if (nullptr == element) {
            /**
             * Nothing is in a place that holds nothing, and nothing in it
             * is not asked what it is: what goes out is nothing, as what
             * was put in was.
             */
            array.Set(i, nullptr);
            continue;
        }
        IInterface* probed = element->Probe(iid);
        /**
         * An element that is asked in vain is not one that goes into the
         * array as a nothing in its place: the call fails, the way the
         * contract says it does, so that a caller is not handed an array
         * that holds fewer elements than the vector has.
         */
        if (nullptr == probed) {
            return E_INTERFACE_NOT_FOUND_EXCEPTION;
        }
        array.Set(i, probed);
    }
    *objs = new Array<IInterface*>(std::move(array));
    return NOERROR;
}

AutoPtr<IInterface> Vector::ElementData(
    /* [in] */ Integer index)
{
    return mElementData[index];
}

ECode Vector::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& obj)
{
    AutoLock lock(this);

    if ((index < 0) || (index >= mElementCount)) {
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    obj = mElementData[index];
    return NOERROR;
}

ECode Vector::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj,
    /* [out] */ IInterface** prevObj)
{
    AutoLock lock(this);

    // What is set is an element that is there: one at the end of the count is
    // not, and neither is one before the beginning.
    if ((index < 0) || (index >= mElementCount)) {
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    if (nullptr != prevObj) {
        ElementData(index).MoveTo(prevObj);
    }
    mElementData.Set(index, obj);
    return NOERROR;
}

ECode Vector::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(this);

    mModCount++;
    FAIL_RETURN(EnsureCapacityHelper(mElementCount + 1));
    mElementData.Set(mElementCount++, obj);
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode Vector::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return RemoveElement(obj, changed);
}

ECode Vector::Add(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj)
{
    return InsertElementAt(obj, index);
}

ECode Vector::Remove(
    /* [in] */ Integer index,
    /* [out] */ IInterface** obj)
{
    AutoLock lock(this);

    mModCount++;
    if ((index < 0) || (index >= mElementCount)) {
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (nullptr != obj) {
        *obj = ElementData(index);
        REFCOUNT_ADD(*obj);
    }

    Integer numMoved = mElementCount - index - 1;
    if (numMoved > 0) {
        mElementData.Copy(index, mElementData, index + 1, numMoved);
    }
    mElementData.Set(--mElementCount, nullptr);

    return NOERROR;
}

ECode Vector::Clear()
{
    return RemoveAllElements();
}

ECode Vector::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    AutoLock lock(this);
    return AbstractList::ContainsAll(c, result);
}

ECode Vector::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    AutoLock lock(this);

    /**
     * The line was changed, and that is counted: a window that was opened on
     * it before this is a window on what it was, and it says so the next
     * time it is asked for anything - java counts this change too, and a
     * vector that did not would hand out a window that reads a line that is
     * no longer there.
     */
    mModCount++;
    Array<IInterface*> a;
    Array<IInterface*>* aHeld = nullptr;
    FAIL_RETURN(c->ToArray(&aHeld));
    if (nullptr != aHeld) { a = *aHeld; delete aHeld; }
    Integer numNew = a.GetLength();
    FAIL_RETURN(EnsureCapacityHelper(mElementCount + numNew));
    mElementData.Copy(mElementCount, a, 0, numNew);
    mElementCount += numNew;
    if (nullptr != changed) {
        *changed = numNew != 0;
    }
    return NOERROR;
}

ECode Vector::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(this);

    return AbstractList::RemoveAll(c, changed);
}

ECode Vector::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    AutoLock lock(this);

    return AbstractList::RetainAll(c, changed);
}

ECode Vector::AddAll(
    /* [in] */ Integer index,
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    AutoLock lock(this);

    mModCount++;
    if (index < 0 || index > mElementCount) {
        return E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    Array<IInterface*> a;
    Array<IInterface*>* aHeld = nullptr;
    FAIL_RETURN(c->ToArray(&aHeld));
    if (nullptr != aHeld) { a = *aHeld; delete aHeld; }
    Integer numNew = a.GetLength();
    FAIL_RETURN(EnsureCapacityHelper(mElementCount + numNew));

    Integer numMoved = mElementCount - index;
    if (numMoved > 0) {
        mElementData.Copy(index + numNew, mElementData, index, numMoved);
    }
    mElementData.Copy(index, a, 0, numNew);
    mElementCount += numNew;
    if (nullptr != changed) {
        *changed = numNew != 0;
    }
    return NOERROR;
}

ECode Vector::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    AutoLock lock(this);

    return AbstractList::Equals(obj, same);
}

ECode Vector::GetHashCode(
    /* [out] */ Long& hash)
{
    AutoLock lock(this);

    return AbstractList::GetHashCode(hash);
}

ECode Vector::ToString(
    /* [out] */ String& desc)
{
    AutoLock lock(this);

    return AbstractList::ToString(desc);
}

ECode Vector::SubList(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex,
    /* [out] */ AutoPtr<IList>& subList)
{
    AutoLock lock(this);

    /**
     * Ends that are the wrong way round are not a window on anything, and
     * java asks for an argument that makes sense of them
     * (IllegalArgumentException) rather than for a place that is not in the
     * line. An end that is not a place at all is still answered first, the
     * way java answers it.
     */
    if ((fromIndex >= 0) && (toIndex <= mElementCount) && (fromIndex > toIndex)) {
        Logger::E("Vector", "fromIndex: %d > toIndex: %d", fromIndex, toIndex);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<IList> list;
    FAIL_RETURN(AbstractList::SubList(fromIndex, toIndex, list));
    subList = Collections::CreateSynchronizedList(list, this);
    return NOERROR;
}

ECode Vector::RemoveRange(
    /* [in] */ Integer fromIndex,
    /* [in] */ Integer toIndex)
{
    AutoLock lock(this);

    /**
     * Both ends have to be places in this vector. They always are when the
     * range comes from a window of it, which is the only way in; but the loop
     * at the end walks `mElementCount` down to a number of its own reckoning,
     * and a range past the last element reckons one it can never reach - it
     * would walk the count down past nothing, and keep going.
     */
    if ((fromIndex < 0) || (toIndex > mElementCount) || (toIndex < fromIndex)) {
        Logger::E("Vector", "fromIndex: %d, toIndex: %d",
                fromIndex, toIndex);
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    mModCount++;
    Integer numMoved = mElementCount - toIndex;
    mElementData.Copy(fromIndex, mElementData, toIndex, numMoved);

    Integer newElementCount = mElementCount - (toIndex - fromIndex);
    while (mElementCount != newElementCount) {
        mElementData.Set(--mElementCount, nullptr);
    }
    return NOERROR;
}

ECode Vector::GetListIterator(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IListIterator>& it)
{
    AutoLock lock(this);

    if (index < 0 || index > mElementCount) {
        Logger::E("Vector", "Index: %d", index);
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    it = new ListItr(this, index);
    return NOERROR;
}

ECode Vector::GetListIterator(
    /* [out] */ AutoPtr<IListIterator>& it)
{
    AutoLock lock(this);
    it = new ListItr(this, 0);
    return NOERROR;
}

ECode Vector::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    AutoLock lock(this);
    it = new Itr(this);
    return NOERROR;
}

//-------------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Vector::Itr, SyncObject, IIterator);

Vector::Itr::Itr(
    /* [in] */ Vector* owner)
    : mCursor(0), mExpectedModCount(owner->mModCount), mLimit(owner->mElementCount), mOwner(owner)
{
}

ECode Vector::Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = mCursor < mLimit;
    return NOERROR;
}

ECode Vector::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoLock lock(mOwner);

    FAIL_RETURN(CheckForComodification());
    Integer i = mCursor;
    if (i >= mLimit) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mCursor = i + 1;
    mLastRet = i;
    object = mOwner->ElementData(mLastRet);
    return NOERROR;
}

ECode Vector::Itr::Remove()
{
    if (mLastRet == -1) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    {
        AutoLock lock(mOwner);

        FAIL_RETURN(CheckForComodification());
        mOwner->Remove(mLastRet);
        mExpectedModCount = mOwner->mModCount;
        mLimit--;
    }
    mCursor = mLastRet;
    mLastRet = -1;
    return NOERROR;
}

ECode Vector::Itr::CheckForComodification()
{
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    return NOERROR;
}

//-------------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(Vector::ListItr, Vector::Itr, IListIterator);

Vector::ListItr::ListItr(
    /* [in] */ Vector* owner,
    /* [in] */ Integer index)
    : Itr(owner)
{
    mCursor = index;
}

ECode Vector::ListItr::HasPrevious(
    /* [out] */ Boolean& result)
{
    result = mCursor != 0;
    return NOERROR;
}

ECode Vector::ListItr::GetNextIndex(
    /* [out] */ Integer& index)
{
    index = mCursor;
    return NOERROR;
}

ECode Vector::ListItr::GetPreviousIndex(
    /* [out] */ Integer& index)
{
    index = mCursor - 1;
    return NOERROR;
}

ECode Vector::ListItr::Previous(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoLock lock(mOwner);

    FAIL_RETURN(CheckForComodification());
    Integer i = mCursor - 1;
    if (i < 0) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mCursor = i;
    mLastRet = i;
    object = mOwner->ElementData(mLastRet);
    return NOERROR;
}

ECode Vector::ListItr::Set(
    /* [in] */ IInterface* object)
{
    if (mLastRet == -1) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    AutoLock lock(mOwner);
    FAIL_RETURN(CheckForComodification());
    mOwner->Set(mLastRet, object, nullptr);
    return NOERROR;
}

ECode Vector::ListItr::Add(
    /* [in] */ IInterface* object)
{
    Integer i = mCursor;
    {
        AutoLock lock(mOwner);

        FAIL_RETURN(CheckForComodification());
        mOwner->Add(i, object);
        mExpectedModCount = mOwner->mModCount;
        mLimit++;
    }
    mCursor = i + 1;
    mLastRet = -1;
    return NOERROR;
}

ECode Vector::ListItr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    return Itr::Next(object);
}

ECode Vector::ListItr::HasNext(
    /* [out] */ Boolean& result)
{
    return Itr::HasNext(result);
}

ECode Vector::ListItr::Remove()
{
    return Itr::Remove();
}

}  // namespace util
}  // namespace como
