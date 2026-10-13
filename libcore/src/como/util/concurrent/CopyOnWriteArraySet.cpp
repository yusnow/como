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

#include "como/util/concurrent/CopyOnWriteArraySet.h"

#include "como/util/concurrent/CopyOnWriteArrayList.h"

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(CopyOnWriteArraySet, SyncObject, ICopyOnWriteArraySet);

ECode CopyOnWriteArraySet::Constructor()
{
    mList = new CopyOnWriteArrayList();
    if (nullptr == mList) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return mList->Constructor();
}

ECode CopyOnWriteArraySet::Constructor(
    /* [in] */ ICollection* c)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    mList = new CopyOnWriteArrayList();
    if (nullptr == mList) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(mList->Constructor());
    return AddAll(c, nullptr);
}

ECode CopyOnWriteArraySet::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* added)
{
    return mList->AddIfAbsent(e, added);
}

ECode CopyOnWriteArraySet::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    Integer put = 0;
    ECode ec = mList->AddAllAbsent(c, &put);
    if (nullptr != changed) {
        *changed = (put > 0);
    }
    return ec;
}

ECode CopyOnWriteArraySet::Contains(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean& contains)
{
    return mList->Contains(e, contains);
}

ECode CopyOnWriteArraySet::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& contains)
{
    return mList->ContainsAll(c, contains);
}

ECode CopyOnWriteArraySet::Remove(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* removed)
{
    return mList->Remove(e, removed);
}

ECode CopyOnWriteArraySet::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return mList->RemoveAll(c, changed);
}

ECode CopyOnWriteArraySet::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return mList->RetainAll(c, changed);
}

ECode CopyOnWriteArraySet::Clear()
{
    return mList->Clear();
}

ECode CopyOnWriteArraySet::GetSize(
    /* [out] */ Integer& size)
{
    return mList->GetSize(size);
}

ECode CopyOnWriteArraySet::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mList->IsEmpty(empty);
}

ECode CopyOnWriteArraySet::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return mList->GetIterator(it);
}

}
}
}
