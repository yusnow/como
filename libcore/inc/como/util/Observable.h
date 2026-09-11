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

#ifndef __COMO_UTIL_OBSERVABLE_H__
#define __COMO_UTIL_OBSERVABLE_H__

#include "como/core/SyncObject.h"
#include "como.util.IObservable.h"
#include "como.util.IObserver.h"
#include "como.util.IVector.h"
#include <comosp.h>

using como::core::SyncObject;

namespace como {
namespace util {

/**
 * The COMO counterpart of java.util.Observable.
 *
 * An observable object can have one or more observers. An observer may be any
 * object that implements the IObserver interface. After an observable instance
 * changes, an application calling the NotifyObservers() method of the
 * IObservable interface causes all of its observers to be notified of the
 * change.
 */
class COM_PUBLIC Observable
    : public SyncObject
    , public IObservable
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Constructs an Observable with zero Observers.
     */
    ECode Constructor();

    ECode AddObserver(
        /* [in] */ IObserver* o) override;

    ECode CountObservers(
        /* [out] */ Integer& number) override;

    ECode DeleteObserver(
        /* [in] */ IObserver* o) override;

    ECode DeleteObservers() override;

    ECode HasChanged(
        /* [out] */ Boolean& changed) override;

    ECode NotifyObservers() override;

    ECode NotifyObservers(
        /* [in] */ IInterface* arg) override;

protected:
    /**
     * Marks this Observable object as having been changed.
     */
    void SetChanged();

    /**
     * Indicates that this object has no longer changed, or that it has already
     * notified its observers of the most recent change.
     */
    void ClearChanged();

private:
    /**
     * Indicates whether this object has changed.
     */
    Boolean mChanged;

    /**
     * A vector of observers.
     */
    AutoPtr<IVector> mObs;
};

} // namespace util
} // namespace como

#endif // __COMO_UTIL_OBSERVABLE_H__
