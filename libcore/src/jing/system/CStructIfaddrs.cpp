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

#include "jing/system/CStructIfaddrs.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructIfaddrs, Object, IStructIfaddrs);

COMO_OBJECT_IMPL(CStructIfaddrs);

ECode CStructIfaddrs::Constructor(
    /* [in] */ const String& ifaName,
    /* [in] */ Integer ifaFlags,
    /* [in] */ como::net::IInetAddress* ifaAddr,
    /* [in] */ como::net::IInetAddress* ifaNetmask,
    /* [in] */ como::net::IInetAddress* ifaBroadaddr,
    /* [in] */ const Array<Byte>& hwaddr)
{
    mIfaName = ifaName;
    mIfaFlags = ifaFlags;
    mIfaAddr = ifaAddr;
    mIfaNetmask = ifaNetmask;
    mIfaBroadaddr = ifaBroadaddr;
    mHwaddr = hwaddr;
    return NOERROR;
}

ECode CStructIfaddrs::GetIfaName(
    /* [out] */ String& ifaName)
{
    ifaName = mIfaName;
    return NOERROR;
}

ECode CStructIfaddrs::GetIfaFlags(
    /* [out] */ Integer& ifaFlags)
{
    ifaFlags = mIfaFlags;
    return NOERROR;
}

ECode CStructIfaddrs::GetIfaAddr(
    /* [out] */ AutoPtr<como::net::IInetAddress>& ifaAddr)
{
    ifaAddr = mIfaAddr;
    return NOERROR;
}

ECode CStructIfaddrs::GetIfaNetmask(
    /* [out] */ AutoPtr<como::net::IInetAddress>& ifaNetmask)
{
    ifaNetmask = mIfaNetmask;
    return NOERROR;
}

ECode CStructIfaddrs::GetIfaBroadaddr(
    /* [out] */ AutoPtr<como::net::IInetAddress>& ifaBroadaddr)
{
    ifaBroadaddr = mIfaBroadaddr;
    return NOERROR;
}

ECode CStructIfaddrs::GetHwaddr(
    /* [out] */ Array<Byte>& hwaddr)
{
    hwaddr = mHwaddr;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
