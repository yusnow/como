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

#include "como/net/CInetSocketAddress.h"
#include "como.net.IInetAddress.h"

namespace como {
namespace net {

COMO_INTERFACE_IMPL_2(CInetSocketAddress, Object, IInetSocketAddress, ISocketAddress);

COMO_OBJECT_IMPL(CInetSocketAddress);

ECode CInetSocketAddress::Constructor(
    /* [in] */ IInetAddress* address,
    /* [in] */ Integer port)
{
    mAddress = address;
    mPort = port;
    return NOERROR;
}

ECode CInetSocketAddress::GetAddress(
    /* [out] */ AutoPtr<IInetAddress>& address)
{
    address = mAddress;
    return NOERROR;
}

ECode CInetSocketAddress::GetPort(
    /* [out] */ Integer& port)
{
    port = mPort;
    return NOERROR;
}

ECode CInetSocketAddress::GetHostName(
    /* [out] */ String& hostName)
{
    if (nullptr != mAddress) {
        return mAddress->GetHostName(hostName);
    }
    hostName = nullptr;
    return NOERROR;
}

ECode CInetSocketAddress::SetAddress(
    /* [in] */ IInetAddress* address)
{
    mAddress = address;
    return NOERROR;
}

ECode CInetSocketAddress::SetPort(
    /* [in] */ Integer port)
{
    mPort = port;
    return NOERROR;
}

ECode CInetSocketAddress::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    same = false;
    if (nullptr == obj) {
        return NOERROR;
    }

    AutoPtr<IInetSocketAddress> other = IInetSocketAddress::Probe(obj);
    if (nullptr == other) {
        return NOERROR;
    }

    /* The same end of a socket is the same address and the same port. */
    Integer port = 0;
    if (FAILED(other->GetPort(port)) || (port != mPort)) {
        return NOERROR;
    }

    AutoPtr<IInetAddress> theirs;
    if (FAILED(other->GetAddress(theirs))) {
        return NOERROR;
    }

    if ((nullptr == mAddress) || (nullptr == theirs)) {
        same = (nullptr == mAddress) && (nullptr == theirs);
        return NOERROR;
    }

    AutoPtr<IObject> mine = IObject::Probe(mAddress.Get());
    if (nullptr == mine) {
        return NOERROR;
    }

    return mine->Equals(theirs.Get(), same);
}

ECode CInetSocketAddress::GetHashCode(
    /* [out] */ Long& hash)
{
    /**
     * The hash of the end of a socket is the one of its address with the port
     * added, as java has it; an end with no address has the port alone.
     */
    hash = mPort;
    if (nullptr == mAddress) {
        return NOERROR;
    }

    AutoPtr<IObject> asObject = IObject::Probe(mAddress.Get());
    if (nullptr == asObject) {
        return NOERROR;
    }

    Long addressHash = 0;
    FAIL_RETURN(asObject->GetHashCode(addressHash));
    hash = addressHash + mPort;
    return NOERROR;
}

}  // namespace net
}  // namespace como
