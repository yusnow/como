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

#include "jing/system/CStructFlock.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructFlock, Object, IStructFlock);

COMO_OBJECT_IMPL(CStructFlock);

ECode CStructFlock::Constructor(
    /* [in] */ Short l_type,
    /* [in] */ Short l_whence,
    /* [in] */ Long l_start,
    /* [in] */ Long l_len,
    /* [in] */ Integer l_pid)
{
    mType = l_type;
    mWhence = l_whence;
    mStart = l_start;
    mLen = l_len;
    mPid = l_pid;
    return NOERROR;
}

ECode CStructFlock::GetType(
    /* [out] */ Short* type)
{
    VALIDATE_NOT_NULL(type);
    *type = mType;
    return NOERROR;
}

ECode CStructFlock::SetType(
    /* [in] */ Short type)
{
    mType = type;
    return NOERROR;
}

ECode CStructFlock::GetWhence(
    /* [out] */ Short* whence)
{
    VALIDATE_NOT_NULL(whence);
    *whence = mWhence;
    return NOERROR;
}

ECode CStructFlock::SetWhence(
    /* [in] */ Short whence)
{
    mWhence = whence;
    return NOERROR;
}

ECode CStructFlock::GetStart(
    /* [out] */ Long* start)
{
    VALIDATE_NOT_NULL(start);
    *start = mStart;
    return NOERROR;
}

ECode CStructFlock::SetStart(
    /* [in] */ Long start)
{
    mStart = start;
    return NOERROR;
}

ECode CStructFlock::GetLen(
    /* [out] */ Long* len)
{
    VALIDATE_NOT_NULL(len);
    *len = mLen;
    return NOERROR;
}

ECode CStructFlock::SetLen(
    /* [in] */ Long len)
{
    mLen = len;
    return NOERROR;
}

ECode CStructFlock::GetPid(
    /* [out] */ Integer* pid)
{
    VALIDATE_NOT_NULL(pid);
    *pid = mPid;
    return NOERROR;
}

ECode CStructFlock::SetPid(
    /* [in] */ Integer pid)
{
    mPid = pid;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
