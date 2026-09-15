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

#include "como/net/CInetAddress.h"

namespace como {
namespace net {

COMO_INTERFACE_IMPL_1(CInetAddress, Object, IInetAddress);

COMO_OBJECT_IMPL(CInetAddress);

ECode CInetAddress::Constructor(
    /* [in] */ const Array<Byte>& address,
    /* [in] */ Integer family,
    /* [in] */ const String& hostName)
{
    mAddress = address;
    mFamily = family;
    mHostName = hostName;
    return NOERROR;
}

ECode CInetAddress::GetAddress(
    /* [out] */ Array<Byte>& address)
{
    address = mAddress;
    return NOERROR;
}

ECode CInetAddress::GetFamily(
    /* [out] */ Integer& family)
{
    family = mFamily;
    return NOERROR;
}

ECode CInetAddress::GetHostName(
    /* [out] */ String& hostName)
{
    hostName = mHostName;
    return NOERROR;
}

}  // namespace net
}  // namespace como
