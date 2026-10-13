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

#ifndef COMO_UTIL_CONCURRENT_TIMEUNIT_H_
#define COMO_UTIL_CONCURRENT_TIMEUNIT_H_

#include "como/core/SyncObject.h"
#include "como.core.IThread.h"
#include "como.util.concurrent.ITimeUnit.h"
#include <comotypes.h>

using como::core::IThread;
using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {

class COM_PUBLIC TimeUnit
    : public SyncObject
    , public ITimeUnit
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ Integer unit);

    ECode GetUnit(
        /* [out] */ Integer& unit) override;

    ECode Convert(
        /* [in] */ Long count,
        /* [in] */ ITimeUnit* source,
        /* [out] */ Long& value) override;

    ECode ToNanos(
        /* [in] */ Long count,
        /* [out] */ Long& value) override;

    ECode ToMicros(
        /* [in] */ Long count,
        /* [out] */ Long& value) override;

    ECode ToMillis(
        /* [in] */ Long count,
        /* [out] */ Long& value) override;

    ECode ToSeconds(
        /* [in] */ Long count,
        /* [out] */ Long& value) override;

    ECode ToMinutes(
        /* [in] */ Long count,
        /* [out] */ Long& value) override;

    ECode ToHours(
        /* [in] */ Long count,
        /* [out] */ Long& value) override;

    ECode ToDays(
        /* [in] */ Long count,
        /* [out] */ Long& value) override;

    ECode GetName(
        /* [out] */ String& name) override;

    ECode ToString(
        /* [out] */ String& desc) override;

    ECode Sleep(
        /* [in] */ Long timeout) override;

    ECode TimedWait(
        /* [in] */ IInterface* obj,
        /* [in] */ Long timeout) override;

    ECode TimedJoin(
        /* [in] */ IThread* thread,
        /* [in] */ Long timeout) override;

public:
    /**
     * How many nanoseconds one of the seven is, counted from the one for
     * nanoseconds up to the one for days. Indexed by the constants of
     * ITimeUnit.
     */
    static const Long NANOS_OF[];

    /**
     * The name of each of the seven as java.util.concurrent.TimeUnit spells
     * it. Indexed by the constants of ITimeUnit.
     */
    static const char* const NAME_OF[];

    /**
     * Answers whether n names one of the seven.
     */
    static Boolean IsAUnit(
        /* [in] */ Integer n);

    /**
     * Turns count, counted the way `from` counts, into the way `to` counts.
     * A count that would not fit stops at the largest or the smallest a long
     * can hold instead of coming out wrong, which is what
     * java.util.concurrent.TimeUnit does.
     */
    static Long Scale(
        /* [in] */ Long count,
        /* [in] */ Integer from,
        /* [in] */ Integer to);

    /** The largest a Long can hold, spelled here for the sake of the checks. */
    static constexpr Long MAX_LONG = 0x7fffffffffffffffLL;

    /** The smallest a Long can hold. */
    static constexpr Long MIN_LONG = (-MAX_LONG - 1);

public:
    class NANOSECONDS {
    public:
        inline static Long ToMillis(
            /* [in] */ Long d) {
            return d / (C2 / C0);
        }
    };

public:
    static constexpr Long C0 = 1LL;
    static constexpr Long C1 = C0 * 1000LL;
    static constexpr Long C2 = C1 * 1000LL;
    static constexpr Long C3 = C2 * 1000LL;
    static constexpr Long C4 = C3 * 60LL;
    static constexpr Long C5 = C4 * 60LL;
    static constexpr Long C6 = C5 * 24LL;

private:
    Integer mUnit;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_TIMEUNIT_H_
