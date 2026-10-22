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

#ifndef COMORT_SYSTEM_CCLOSEGUARD_H_
#define COMORT_SYSTEM_CCLOSEGUARD_H_

#include "comort.system.ICloseGuard.h"
#include "_comort_system_CCloseGuard.h"
#include <comoobj.h>

namespace comort {
namespace system {

/**
 * The guard a caller keeps beside a thing that must be closed, the counterpart
 * of dalvik.system.CloseGuard, see libcore/luni dalvik/system/CloseGuard.java.
 *
 * It holds one guard and answers for it, so that the place a thing was
 * obtained from belongs to the caller's own guard rather than to the program,
 * while what a guard is and when it reports stay where they already are.
 */
Coclass(CCloseGuard), public Object, public ICloseGuard {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    /**
     * Built the way CloseGuard.get() builds one: a guard that does nothing when
     * guarding has been turned off, and one that notes where a thing was
     * obtained when it has not.
     */
    ECode Constructor();

    ECode Close() override;

    ECode Open(
        /* [in] */ const String& closer) override;

    ECode WarnIfOpen() override;

private:
    /**
     * Answers the guard this one answers for, making it the first time it is
     * asked for.
     */
    AutoPtr<ICloseGuard> Guard();

private:
    AutoPtr<ICloseGuard> mGuard;
};

}  // namespace system
}  // namespace comort

#endif  // COMORT_SYSTEM_CCLOSEGUARD_H_
