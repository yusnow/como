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

#ifndef COMO_UTIL_CONCURRENT_CONCURRENTSKIPLISTSET_H_
#define COMO_UTIL_CONCURRENT_CONCURRENTSKIPLISTSET_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.IConcurrentSkipListSet.h"

#include "como/util/concurrent/ConcurrentSkipListMap.h"
using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {


/**
 * A set that keeps what it holds in order and that more than one thread may
 * change at once, the counterpart of
 * java.util.concurrent.ConcurrentSkipListSet.
 *
 * It keeps what it holds in a ConcurrentSkipListMap, holding each thing as a
 * key and answering for it the way that map answers for its keys: in the
 * order of the things themselves, so that the smallest and the largest of
 * them can be asked for, and changed by more than one thread at once. A
 * thing put in has to be an object that can be ordered against another one.
 */
class COM_PUBLIC ConcurrentSkipListSet
    : public SyncObject
    , public IConcurrentSkipListSet
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Add(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* added = nullptr) override;

    ECode Contains(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean& contains) override;

    ECode Remove(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* removed = nullptr) override;

    ECode Clear() override;

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override;

    ECode First(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Last(
        /* [out] */ AutoPtr<IInterface>& e) override;

private:
    /**
     * Where what it holds is kept, which is a map holding each thing as a
     * key: the value it holds for each is the same one for all of them, there
     * being nothing to hold but the fact that the key is in there.
     */
    AutoPtr<ConcurrentSkipListMap> mMap;

    /**
     * The value the map holds for every key, which is one object made at the
     * making and nothing more: it is not the set itself, which would keep the
     * pair of them from ever being let go of.
     */
    AutoPtr<IInterface> mPresent;
};

}
}
}

#endif  // COMO_UTIL_CONCURRENT_CONCURRENTSKIPLISTSET_H_
