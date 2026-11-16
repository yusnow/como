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

#include <arpa/inet.h>
#include <netdb.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

using como::net::InetAddressStatic::Class;
using como::net::InetAddressStatic::IID_Class;

namespace como {
namespace net {

COMO_INTERFACE_IMPL_2(CInetAddress, Object, IInetAddress, Class);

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

ECode CInetAddress::Constructor(
    /* [in] */ const String& host)
{
    AutoPtr<IInetAddress> resolved;
    ECode ec = GetByName(host, resolved);
    if (FAILED(ec)) {
        return ec;
    }

    /*
     * What was resolved is an object of this coclass - GetByName makes it with
     * CInetAddress::New - so its fields are this object's to copy.
     */
    CInetAddress* address = static_cast<CInetAddress*>(resolved.Get());
    mAddress = address->mAddress;
    mFamily = address->mFamily;
    mHostName = address->mHostName;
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

/*
 * The statics: java's InetAddress.getByName / getByAddress / getLocalHost.
 *
 * A literal address is read where it stands - inet_pton - and never goes to a
 * resolver, which is both what java does and what makes these usable in a test
 * with no network. Anything else is looked up once, and the first result of the
 * family is the answer.
 */
ECode CInetAddress::GetByName(
    /* [in] */ const String& host,
    /* [out] */ AutoPtr<IInetAddress>& address)
{
    address = nullptr;

    const char* name = host.string();
    if (nullptr == name) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Array<Byte> four(4);
    if ((nullptr != four.GetPayload()) &&
            (1 == inet_pton(AF_INET, name, four.GetPayload()))) {
        IInterface* made = nullptr;
        ECode ec = CInetAddress::New(four, AF_INET, host, IID_IInetAddress, &made);
        if (FAILED(ec)) {
            return ec;
        }
        address = static_cast<IInetAddress*>(made);
        return NOERROR;
    }

    Array<Byte> sixteen(16);
    if ((nullptr != sixteen.GetPayload()) &&
            (1 == inet_pton(AF_INET6, name, sixteen.GetPayload()))) {
        IInterface* made = nullptr;
        ECode ec = CInetAddress::New(sixteen, AF_INET6, host, IID_IInetAddress, &made);
        if (FAILED(ec)) {
            return ec;
        }
        address = static_cast<IInetAddress*>(made);
        return NOERROR;
    }

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo* resolved = nullptr;
    if (0 != getaddrinfo(name, nullptr, &hints, &resolved)) {
        return E_UNKNOWN_HOST_EXCEPTION;
    }
    if (nullptr == resolved) {
        return E_UNKNOWN_HOST_EXCEPTION;
    }

    ECode ec = E_UNKNOWN_HOST_EXCEPTION;
    for (struct addrinfo* one = resolved;  nullptr != one;  one = one->ai_next) {
        Array<Byte> bytes;
        Integer family = 0;

        if (AF_INET == one->ai_family) {
            bytes = Array<Byte>(4);
            memcpy(bytes.GetPayload(), &reinterpret_cast<struct sockaddr_in*>(one->ai_addr)->sin_addr, 4);
            family = AF_INET;
        }
        else if (AF_INET6 == one->ai_family) {
            bytes = Array<Byte>(16);
            memcpy(bytes.GetPayload(), &reinterpret_cast<struct sockaddr_in6*>(one->ai_addr)->sin6_addr, 16);
            family = AF_INET6;
        }
        else {
            continue;
        }

        IInterface* made = nullptr;
        ec = CInetAddress::New(bytes, family, host, IID_IInetAddress, &made);
        if (SUCCEEDED(ec)) {
            address = static_cast<IInetAddress*>(made);
            break;
        }
    }

    freeaddrinfo(resolved);
    return ec;
}

ECode CInetAddress::GetByAddress(
    /* [in] */ const Array<Byte>& address_,
    /* [out] */ AutoPtr<IInetAddress>& result)
{
    result = nullptr;

    if (address_.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer length = address_.GetLength();
    Integer family = 0;
    if (4 == length) {
        family = AF_INET;
    }
    else if (16 == length) {
        family = AF_INET6;
    }
    else {
        // Neither of the two families: java refuses this rather than guess.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    char text[INET6_ADDRSTRLEN];
    if (nullptr == inet_ntop(family, address_.GetPayload(), text, sizeof(text))) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    IInterface* made = nullptr;
    ECode ec = CInetAddress::New(address_, family, String(text),
                                 IID_IInetAddress, &made);
    if (FAILED(ec)) {
        return ec;
    }

    result = static_cast<IInetAddress*>(made);
    return NOERROR;
}

ECode CInetAddress::GetLocalHost(
    /* [out] */ AutoPtr<IInetAddress>& address)
{
    address = nullptr;

    char name[256];
    if (0 != gethostname(name, sizeof(name) - 1)) {
        return E_UNKNOWN_HOST_EXCEPTION;
    }
    name[sizeof(name) - 1] = '\0';

    return GetByName(String(name), address);
}

ECode CInetAddress::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    same = false;
    if (nullptr == obj) {
        return NOERROR;
    }

    AutoPtr<IInetAddress> other = IInetAddress::Probe(obj);
    if (nullptr == other) {
        return NOERROR;
    }

    /**
     * Two addresses name the same machine when their bytes agree, which is
     * what java says of them: the name a caller happens to have looked it up
     * under has no say in it.
     */
    Integer family = 0;
    if (FAILED(other->GetFamily(family)) || (family != mFamily)) {
        return NOERROR;
    }

    Array<Byte> theirs;
    if (FAILED(other->GetAddress(theirs))) {
        return NOERROR;
    }

    if (theirs.GetLength() != mAddress.GetLength()) {
        return NOERROR;
    }

    if (mAddress.GetLength() > 0) {
        same = (0 == memcmp(mAddress.GetPayload(), theirs.GetPayload(),
                (size_t)mAddress.GetLength()));
    }
    else {
        same = true;
    }

    return NOERROR;
}

ECode CInetAddress::GetHashCode(
    /* [out] */ Long& hash)
{
    /**
     * java adds, for every byte of the address, that byte shifted left by
     * eight times the number of bytes that stand after it: 127.0.0.1 is
     * 2130706433, 255.255.255.255 is -1, and ::1 is 1.
     *
     * The shift wraps at thirty two, so an address of sixteen bytes adds its
     * four groups of four rather than keeping the last group alone - which is
     * what packing the bytes one after another would do, and what this used to
     * answer (B275). The byte is taken with the sign java gives it, and the
     * adding overflows the way java's does.
     */
    unsigned int value = 0;
    for (Integer i = 0; i < mAddress.GetLength(); i++) {
        // The byte goes in as it stands, 0 to 255: 255.255.255.255 comes out
        // as -1 that way, which is what java answers for it.
        unsigned int shift = (unsigned int)((8 * (mAddress.GetLength() - i - 1)) & 31);
        value += (unsigned int)(mAddress[i] & 0xff) << shift;
    }

    hash = (Long)(Integer)value;
    return NOERROR;
}

}  // namespace net
}  // namespace como
