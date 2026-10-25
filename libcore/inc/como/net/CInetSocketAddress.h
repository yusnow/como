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

#ifndef COMO_NET_CINETSOCKETADDRESS_H_
#define COMO_NET_CINETSOCKETADDRESS_H_

#include "como.net.IInetAddress.h"
#include "como.net.IInetSocketAddress.h"
#include "_como_net_CInetSocketAddress.h"
#include <comoobj.h>

namespace como {
namespace net {

Coclass(CInetSocketAddress), public Object, public IInetSocketAddress {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ IInetAddress* address,
        /* [in] */ Integer port);

    ECode GetAddress(
        /* [out] */ AutoPtr<IInetAddress>& address) override;

    ECode GetPort(
        /* [out] */ Integer& port) override;

    ECode GetHostName(
        /* [out] */ String& hostName) override;

    ECode SetAddress(
        /* [in] */ IInetAddress* address) override;

    ECode SetPort(
        /* [in] */ Integer port) override;

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& same) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

private:
    /** The IP address of the endpoint. */
    AutoPtr<IInetAddress> mAddress;

    /** The port number of the endpoint. */
    Integer mPort;
};

}  // namespace net
}  // namespace como

#endif  // COMO_NET_CINETSOCKETADDRESS_H_
