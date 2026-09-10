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

#ifndef __JING_SYSTEM_CSTRUCTADDRINFO_H__
#define __JING_SYSTEM_CSTRUCTADDRINFO_H__

#include "jing.system.IStructAddrinfo.h"
#include "_jing_system_CStructAddrinfo.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructAddrinfo)
    , public Object
    , public IStructAddrinfo
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ Integer aiFlags,
        /* [in] */ Integer aiFamily,
        /* [in] */ Integer aiSocktype,
        /* [in] */ Integer aiProtocol);

    ECode GetAiFlags(
        /* [out] */ Integer& aiFlags) override;

    ECode GetAiFamily(
        /* [out] */ Integer& aiFamily) override;

    ECode GetAiSocktype(
        /* [out] */ Integer& aiSocktype) override;

    ECode GetAiProtocol(
        /* [out] */ Integer& aiProtocol) override;

private:
    Integer mAiFlags;
    Integer mAiFamily;
    Integer mAiSocktype;
    Integer mAiProtocol;
};

} // namespace system
} // namespace jing

#endif // __JING_SYSTEM_CSTRUCTADDRINFO_H__
