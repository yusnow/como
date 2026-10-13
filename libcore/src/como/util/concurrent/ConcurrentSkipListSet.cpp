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

#include "como/util/concurrent/ConcurrentSkipListSet.h"

#include "como/util/concurrent/ConcurrentSkipListMap.h"
#include "como/core/CBoolean.h"

using como::core::CBoolean;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(ConcurrentSkipListSet, SyncObject, IConcurrentSkipListSet);

ECode ConcurrentSkipListSet::Constructor()
{
    mMap = new ConcurrentSkipListMap();
    if (nullptr == mMap) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(mMap->Constructor());

    CBoolean::New(true, IID_IInterface, (IInterface**)&mPresent);
    if (nullptr == mPresent) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode ConcurrentSkipListSet::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* added)
{
    AutoPtr<IInterface> held;
    ECode ec = mMap->Put(e, mPresent, held);
    if (nullptr != added) {
        *added = SUCCEEDED(ec) && (nullptr == held);
    }
    return ec;
}

ECode ConcurrentSkipListSet::Contains(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean& contains)
{
    return mMap->ContainsKey(e, contains);
}

ECode ConcurrentSkipListSet::Remove(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* removed)
{
    AutoPtr<IInterface> held;
    ECode ec = mMap->Remove(e, held);
    if (nullptr != removed) {
        *removed = SUCCEEDED(ec) && (nullptr != held);
    }
    return ec;
}

ECode ConcurrentSkipListSet::Clear()
{
    return mMap->Clear();
}

ECode ConcurrentSkipListSet::GetSize(
    /* [out] */ Integer& size)
{
    return mMap->GetSize(size);
}

ECode ConcurrentSkipListSet::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mMap->IsEmpty(empty);
}

ECode ConcurrentSkipListSet::First(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return mMap->FirstKey(e);
}

ECode ConcurrentSkipListSet::Last(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return mMap->LastKey(e);
}

}
}
}
