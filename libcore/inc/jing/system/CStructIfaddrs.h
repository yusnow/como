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

#ifndef __JING_SYSTEM_CSTRUCTIFADDRS_H__
#define __JING_SYSTEM_CSTRUCTIFADDRS_H__

#include "como.net.IInetAddress.h"
#include "jing.system.IStructIfaddrs.h"
#include "_jing_system_CStructIfaddrs.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructIfaddrs)
    , public Object
    , public IStructIfaddrs
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ const String& ifaName,
        /* [in] */ Integer ifaFlags,
        /* [in] */ como::net::IInetAddress* ifaAddr,
        /* [in] */ como::net::IInetAddress* ifaNetmask,
        /* [in] */ como::net::IInetAddress* ifaBroadaddr,
        /* [in] */ const Array<Byte>& hwaddr);

    ECode GetIfaName(
        /* [out] */ String& ifaName) override;

    ECode GetIfaFlags(
        /* [out] */ Integer& ifaFlags) override;

    ECode GetIfaAddr(
        /* [out] */ AutoPtr<como::net::IInetAddress>& ifaAddr) override;

    ECode GetIfaNetmask(
        /* [out] */ AutoPtr<como::net::IInetAddress>& ifaNetmask) override;

    ECode GetIfaBroadaddr(
        /* [out] */ AutoPtr<como::net::IInetAddress>& ifaBroadaddr) override;

    ECode GetHwaddr(
        /* [out] */ Array<Byte>& hwaddr) override;

private:
    String mIfaName;
    Integer mIfaFlags;
    AutoPtr<como::net::IInetAddress> mIfaAddr;
    AutoPtr<como::net::IInetAddress> mIfaNetmask;
    AutoPtr<como::net::IInetAddress> mIfaBroadaddr;
    Array<Byte> mHwaddr;
};

} // namespace system
} // namespace jing

#endif // __JING_SYSTEM_CSTRUCTIFADDRS_H__
