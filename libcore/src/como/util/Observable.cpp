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
    // Adding nothing is refused the way java refuses it, and it is the
    // caller's mistake, not an error of this object: it is answered, not
    // logged.
    if (nullptr == o) {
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
        // What is asked is the question, not the field behind it: Android's
        // Observable calls hasChanged() here for the same reason, so that a
        // subclass that answers it its own way is answered that way too. The
        // lock is the one this object already holds and is reentrant.
        Boolean changed = false;
        FAIL_RETURN(HasChanged(changed));
        if (!changed) {
            return NOERROR;
        }
        FAIL_RETURN(mObs->ToArray(&arrLocalHeld));
        if (nullptr != arrLocalHeld) {
            arrLocal = *arrLocalHeld;
            delete arrLocalHeld;
        }
        // clearChanged()
        ClearChanged();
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
