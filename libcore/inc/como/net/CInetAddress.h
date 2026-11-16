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

#ifndef COMO_NET_CINETADDRESS_H_
#define COMO_NET_CINETADDRESS_H_

#include "como.net.IInetAddress.h"
#include "como.net.InetAddressStatic.Class.h"
#include "_como_net_CInetAddress.h"
#include <comoobj.h>

namespace como {
namespace net {

Coclass(CInetAddress), public Object, public IInetAddress,
    public InetAddressStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ const Array<Byte>& address,
        /* [in] */ Integer family,
        /* [in] */ const String& hostName);

    ECode Constructor(
        /* [in] */ const String& host);

    ECode GetAddress(
        /* [out] */ Array<Byte>& address) override;

    ECode GetFamily(
        /* [out] */ Integer& family) override;

    ECode GetHostName(
        /* [out] */ String& hostName) override;

    ECode GetByName(
        /* [in] */ const String& host,
        /* [out] */ AutoPtr<IInetAddress>& address) override;

    ECode GetByAddress(
        /* [in] */ const Array<Byte>& address,
        /* [out] */ AutoPtr<IInetAddress>& result) override;

    ECode GetLocalHost(
        /* [out] */ AutoPtr<IInetAddress>& address) override;

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& same) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

private:
    /** The raw IP address in network byte order. */
    Array<Byte> mAddress;

    /** The address family, AF_INET or AF_INET6. */
    Integer mFamily;

    /** The host name, if known. */
    String mHostName;
};

}  // namespace net
}  // namespace como

#endif  // COMO_NET_CINETADDRESS_H_
