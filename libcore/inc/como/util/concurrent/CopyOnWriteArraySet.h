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

#ifndef COMO_UTIL_CONCURRENT_COPYONWRITEARRAYSET_H_
#define COMO_UTIL_CONCURRENT_COPYONWRITEARRAYSET_H_

#include "como/core/SyncObject.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.ICopyOnWriteArraySet.h"

#include "como/util/concurrent/CopyOnWriteArrayList.h"
using como::core::SyncObject;
using como::util::ICollection;
using como::util::IIterator;

namespace como {
namespace util {
namespace concurrent {


/**
 * A set that is walked far more often than it is changed, the counterpart of
 * java.util.concurrent.CopyOnWriteArraySet.
 *
 * It keeps what it holds in a CopyOnWriteArrayList, and everything there is
 * true of it here: it holds each thing once, every change is made on a copy,
 * and a walk over it is a walk over what it held when the walk was asked
 * for. It is made for a small set that is asked far more often than it is
 * changed: asking whether it holds something costs as much as the number of
 * things it holds, and every change costs a copy of all of them.
 */
class COM_PUBLIC CopyOnWriteArraySet
    : public SyncObject
    , public ICopyOnWriteArraySet
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ ICollection* c);

    ECode Add(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* added = nullptr) override;

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Contains(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean& contains) override;

    ECode ContainsAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean& contains) override;

    ECode Remove(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* removed = nullptr) override;

    ECode RemoveAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode RetainAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Clear() override;

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

private:
    /**
     * Where what it holds is kept, which is the list this is made of.
     */
    AutoPtr<CopyOnWriteArrayList> mList;
};

}
}
}

#endif  // COMO_UTIL_CONCURRENT_COPYONWRITEARRAYSET_H_
