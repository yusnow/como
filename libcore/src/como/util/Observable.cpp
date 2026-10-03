//=========================================================================
// Copyright (C) 2026 C++ Component Model(COMO) Open Source Project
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
#include "como/util/CObservable.h"
#include "como/util/CVector.h"
#include "como/util/Observable.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(Observable, SyncObject, IObservable);

ECode Observable::Constructor()
{
    mChanged = false;
    return CVector::New(IID_IVector, (IInterface**)&mObs);
}

ECode Observable::AddObserver(
    /* [in] */ IObserver* o)
{
    if (nullptr == o) {
        Logger::E("Observable", "The observer must not be null.");
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoLock lock(this);
    Boolean contained;
    FAIL_RETURN(mObs->Contains(o, contained));
    if (!contained) {
        return mObs->AddElement(o);
    }
    return NOERROR;
}

ECode Observable::CountObservers(
    /* [out] */ Integer& number)
{
    AutoLock lock(this);
    return mObs->GetSize(number);
}

ECode Observable::DeleteObserver(
    /* [in] */ IObserver* o)
{
    AutoLock lock(this);
    Boolean changed;
    return mObs->Remove(o, &changed);
}

ECode Observable::DeleteObservers()
{
    AutoLock lock(this);
    return mObs->RemoveAllElements();
}

ECode Observable::HasChanged(
    /* [out] */ Boolean& changed)
{
    AutoLock lock(this);
    changed = mChanged;
    return NOERROR;
}

ECode Observable::NotifyObservers()
{
    return NotifyObservers(nullptr);
}

ECode Observable::NotifyObservers(
    /* [in] */ IInterface* arg)
{
    Array<IInterface*> arrLocal;
    Array<IInterface*>* arrLocalHeld = nullptr;
    {
        AutoLock lock(this);
        if (!mChanged) {
            return NOERROR;
        }
        FAIL_RETURN(mObs->ToArray(&arrLocalHeld));
        if (nullptr != arrLocalHeld) { arrLocal = *arrLocalHeld; delete arrLocalHeld; }
        // clearChanged()
        mChanged = false;
    }

    for (Integer i = (Integer)arrLocal.GetLength() - 1; i >= 0; i--) {
        IObserver* observer = IObserver::Probe(arrLocal[i]);
        if (nullptr == observer) {
            continue;
        }
        FAIL_RETURN(observer->Update(this, arg));
    }
    return NOERROR;
}

void Observable::SetChanged()
{
    AutoLock lock(this);
    mChanged = true;
}

void Observable::ClearChanged()
{
    AutoLock lock(this);
    mChanged = false;
}

}  // namespace util
}  // namespace como
