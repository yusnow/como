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

#ifndef __COMO_UTIL_UUID_H__
#define __COMO_UTIL_UUID_H__

#include "como/core/SyncObject.h"
#include "como/core/StringUtils.h"
#include "como.core.ICloneable.h"
#include "como.core.IComparable.h"
#include "como.util.IUUID.h"
#include <comosp.h>

using como::core::ICloneable;
using como::core::IComparable;
using como::core::SyncObject;

namespace como {
namespace util {

/**
 * The COMO counterpart of java.util.UUID, an immutable 128-bit value made of
 * the most and the least significant 64 bits.
 *
 * The layout of a variant 2 (Leach-Salz) UUID is the one described by
 * RFC 4122: the most significant long consists of the unsigned fields
 * time_low, time_mid, version and time_hi, and the least significant long
 * consists of the unsigned fields variant, clock_seq and node.
 */
class UUID
    : public SyncObject
    , public IUUID
    , public IComparable
    , public ICloneable
{
public:
    COMO_INTERFACE_DECL();

    UUID();

    /**
     * Constructs a new UUID using the given data, mostSigBits is used for the
     * most significant 64 bits of the UUID and leastSigBits becomes the least
     * significant 64 bits of the UUID.
     */
    ECode Constructor(
        /* [in] */ Long mostSigBits,
        /* [in] */ Long leastSigBits);

    /**
     * Constructs a new UUID from the string standard representation described
     * by ToString().
     */
    ECode Constructor(
        /* [in] */ String name);

    ECode ClockSequence(
        /* [out] */ Integer& sequence) override;

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override;

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& same) override;

    ECode GetHashCode(
        /* [out] */ Long& hash) override;

    ECode GetLeastSignificantBits(
        /* [out] */ Long& bits) override;

    ECode GetMostSignificantBits(
        /* [out] */ Long& bits) override;

    ECode Node(
        /* [out] */ Long& node) override;

    ECode Timestamp(
        /* [out] */ Long& timestamp) override;

    ECode ToString(
        /* [out] */ String& desc) override;

    ECode Variant(
        /* [out] */ Integer& variant) override;

    ECode Version(
        /* [out] */ Integer& version) override;

    /**
     * The counterpart of UUID.randomUUID(): a type 4 (pseudo randomly
     * generated) UUID.
     */
    COM_PUBLIC static ECode RandomUUID(
        /* [out] */ AutoPtr<IUUID>& uuid);

    /**
     * The counterpart of UUID.nameUUIDFromBytes(): a type 3 (name based) UUID
     * computed from the MD5 digest of the given byte array.
     */
    COM_PUBLIC static ECode NameUUIDFromBytes(
        /* [in] */ const Array<Byte>& name,
        /* [out] */ AutoPtr<IUUID>& uuid);

    /**
     * The counterpart of UUID.fromString().
     */
    COM_PUBLIC static ECode FromString(
        /* [in] */ const String& name,
        /* [out] */ AutoPtr<IUUID>& uuid);

protected:
    ECode CloneImpl(
        /* [in] */ UUID* newObj);

private:
    /**
     * Parses the string representation described by ToString() into the most
     * and the least significant 64 bits.
     */
    static ECode Parse(
        /* [in] */ const String& name,
        /* [out] */ Long& mostSigBits,
        /* [out] */ Long& leastSigBits);

    static ECode FromBytes(
        /* [in] */ const Array<Byte>& data,
        /* [out] */ AutoPtr<IUUID>& uuid);

    static void FromBits(
        /* [in] */ Long mostSigBits,
        /* [in] */ Long leastSigBits,
        /* [out] */ AutoPtr<IUUID>& uuid);

    /**
     * Returns the given value represented by the specified number of the
     * hexadecimal digits, the counterpart of UUID.digits().
     */
    static String Digits(
        /* [in] */ Long val,
        /* [in] */ Integer digits);

private:
    /**
     * The most significant 64 bits of this UUID.
     */
    Long mMostSigBits;

    /**
     * The least significant 64 bits of this UUID.
     */
    Long mLeastSigBits;
};

} // namespace util
} // namespace como

#endif // __COMO_UTIL_UUID_H__
