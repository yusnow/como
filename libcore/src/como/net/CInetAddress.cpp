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

#include <string.h>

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
