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

#ifndef COMO_UTIL_CONCURRENT_DELAYED_H_
#define COMO_UTIL_CONCURRENT_DELAYED_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.IDelayed.h"
#include "como.util.concurrent.IDelayedItem.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <chrono>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {

/**
 * Something that comes due at a time, the element a CDelayQueue keeps: java's
 * `Delayed`.
 *
 * What it is worth is the time it still has to wait, which is what GetDelay
 * answers in whatever unit it is asked, and that is what the queue orders its
 * elements by - see CompareTo, which compares the two the same way.
 */
class COM_PUBLIC Delayed
    : public SyncObject
    , public IDelayed
    , public IDelayedItem
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ Long delay,
        /* [in] */ ITimeUnit* unit);

    ECode Constructor(
        /* [in] */ Long delay,
        /* [in] */ ITimeUnit* unit,
        /* [in] */ IInterface* value);

    ECode GetValue(
        /* [out] */ AutoPtr<IInterface>& value);

    ECode GetDelay(
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Long& delay) override;

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override;

private:
    std::chrono::steady_clock::time_point mDue;
    AutoPtr<IInterface>                   mValue;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_DELAYED_H_
