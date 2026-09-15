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

#ifndef JING_SYSTEM_CSTRUCTFLOCK_H_
#define JING_SYSTEM_CSTRUCTFLOCK_H_

#include "jing.system.IStructFlock.h"
#include "_jing_system_CStructFlock.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructFlock), public Object, public IStructFlock {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ Short l_type,
        /* [in] */ Short l_whence,
        /* [in] */ Long l_start,
        /* [in] */ Long l_len,
        /* [in] */ Integer l_pid);

    ECode GetType(
        /* [out] */ Short* type) override;

    ECode SetType(
        /* [in] */ Short type) override;

    ECode GetWhence(
        /* [out] */ Short* whence) override;

    ECode SetWhence(
        /* [in] */ Short whence) override;

    ECode GetStart(
        /* [out] */ Long* start) override;

    ECode SetStart(
        /* [in] */ Long start) override;

    ECode GetLen(
        /* [out] */ Long* len) override;

    ECode SetLen(
        /* [in] */ Long len) override;

    ECode GetPid(
        /* [out] */ Integer* pid) override;

    ECode SetPid(
        /* [in] */ Integer pid) override;

private:
    /** Type of lock: F_RDLCK, F_WRLCK, F_UNLCK. */
    Short mType;

    /** How to interpret l_start: SEEK_SET, SEEK_CUR, SEEK_END. */
    Short mWhence;

    /** Starting offset for lock. */
    Long mStart;

    /** Number of bytes to lock. */
    Long mLen;

    /** PID of process blocking our lock (F_GETLK only). */
    Integer mPid;
};

}  // namespace system
}  // namespace jing

#endif  // JING_SYSTEM_CSTRUCTFLOCK_H_
