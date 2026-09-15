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

#include "jing/system/CStructAddrinfo.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructAddrinfo, Object, IStructAddrinfo);

COMO_OBJECT_IMPL(CStructAddrinfo);

ECode CStructAddrinfo::Constructor(
    /* [in] */ Integer aiFlags,
    /* [in] */ Integer aiFamily,
    /* [in] */ Integer aiSocktype,
    /* [in] */ Integer aiProtocol)
{
    mAiFlags = aiFlags;
    mAiFamily = aiFamily;
    mAiSocktype = aiSocktype;
    mAiProtocol = aiProtocol;
    return NOERROR;
}

ECode CStructAddrinfo::GetAiFlags(
    /* [out] */ Integer& aiFlags)
{
    aiFlags = mAiFlags;
    return NOERROR;
}

ECode CStructAddrinfo::GetAiFamily(
    /* [out] */ Integer& aiFamily)
{
    aiFamily = mAiFamily;
    return NOERROR;
}

ECode CStructAddrinfo::GetAiSocktype(
    /* [out] */ Integer& aiSocktype)
{
    aiSocktype = mAiSocktype;
    return NOERROR;
}

ECode CStructAddrinfo::GetAiProtocol(
    /* [out] */ Integer& aiProtocol)
{
    aiProtocol = mAiProtocol;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
