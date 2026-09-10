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

#ifndef __JING_SYSTEM_CSTRUCTGROUPREQ_H__
#define __JING_SYSTEM_CSTRUCTGROUPREQ_H__

#include "como.net.IInetAddress.h"
#include "jing.system.IStructGroupReq.h"
#include "_jing_system_CStructGroupReq.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructGroupReq)
    , public Object
    , public IStructGroupReq
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ Integer grInterface,
        /* [in] */ como::net::IInetAddress* grGroup);

    ECode GetGrInterface(
        /* [out] */ Integer& grInterface) override;

    ECode GetGrGroup(
        /* [out] */ AutoPtr<como::net::IInetAddress>& grGroup) override;

private:
    Integer mGrInterface;
    AutoPtr<como::net::IInetAddress> mGrGroup;
};

} // namespace system
} // namespace jing

#endif // __JING_SYSTEM_CSTRUCTGROUPREQ_H__
