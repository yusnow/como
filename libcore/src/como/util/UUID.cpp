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

#include "innerdef.h"
#include "como/core/Character.h"
#include "como/core/Math.h"
#include "como/core/StringUtils.h"
#include "como/security/CSecureRandom.h"
#include "como/util/CRandom.h"
#include "como/util/CUUID.h"
#include "como/util/UUID.h"
#include "como.security.ISecureRandom.h"
#include "como.util.IRandom.h"
#include <comolog.h>
#include <string.h>

using como::core::Character;
using como::core::ICloneable;
using como::core::IComparable;
using como::core::IID_ICloneable;
using como::core::IID_IComparable;
using como::core::Math;
using como::core::StringUtils;
using como::security::CSecureRandom;
using como::security::IID_ISecureRandom;
using como::security::ISecureRandom;

namespace como {
namespace util {

/**
 * The MD5 message digest algorithm of RFC 1321, which is only used by
 * UUID::NameUUIDFromBytes() to compute the name based (version 3) UUIDs.
 *
 * The class is kept private to this file, it is not intended to be a general
 * purpose digest: the callers can only ask for the digest of the data that
 * has been given to Update() once.
 */
class Md5 {
public:
    Md5()
    {
        mState[0] = 0x67452301;
        mState[1] = 0xefcdab89;
        mState[2] = 0x98badcfe;
        mState[3] = 0x10325476;
        mBufferLength = 0;
        mTotalLength = 0;
    }

    void Update(
        /* [in] */ const Byte* input,
        /* [in] */ Integer length)
    {
        mTotalLength += (ULong)length;

        Integer offset = 0;
        while (offset < length) {
            Integer copyLength = Math::Min(length - offset, 64 - mBufferLength);
            memcpy(mBuffer + mBufferLength, input + offset, copyLength);
            mBufferLength += copyLength;
            offset += copyLength;
            if (mBufferLength == 64) {
                Transform(mBuffer);
                mBufferLength = 0;
            }
        }
    }

    void Final(
        /* [out] */ Array<Byte>& digest)
    {
        static const unsigned char PADDING[64] = {0x80};

        ULong bitLength = mTotalLength << 3;
        Integer padLength = (mBufferLength < 56) ? (56 - mBufferLength) : (120 - mBufferLength);
        Update((const Byte*)PADDING, padLength);

        Byte lengthBytes[8];
        for (Integer i = 0; i < 8; i++) {
            lengthBytes[i] = (Byte)(bitLength >> (8 * i));
        }
        Update(lengthBytes, 8);

        digest = Array<Byte>(16);
        if (digest.IsNull()) {
            // What cannot be made is handed back as nothing made.
            return;
        }
        for (Integer i = 0; i < 4; i++) {
            for (Integer j = 0; j < 4; j++) {
                digest[i * 4 + j] = (Byte)(mState[i] >> (8 * j));
            }
        }
    }

private:
    static UInteger RotateLeft(
        /* [in] */ UInteger value,
        /* [in] */ Integer count)
    {
        return (value << count) | (value >> (32 - count));
    }

    void Transform(
        /* [in] */ const Byte* block)
    {
        static const UInteger K[64] = {
            0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613,
            0xfd469501, 0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193,
            0xa679438e, 0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d,
            0x02441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
            0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a, 0xfffa3942, 0x8771f681, 0x6d9d6122,
            0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70, 0x289b7ec6, 0xeaa127fa,
            0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244,
            0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
            0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb,
            0xeb86d391};
        static const Integer S[64] = {7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
                                      5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
                                      4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
                                      6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};

        UInteger words[16];
        for (Integer i = 0; i < 16; i++) {
            words[i] = ((UInteger)(unsigned char)block[i * 4]) |
                       (((UInteger)(unsigned char)block[i * 4 + 1]) << 8) |
                       (((UInteger)(unsigned char)block[i * 4 + 2]) << 16) |
                       (((UInteger)(unsigned char)block[i * 4 + 3]) << 24);
        }

        UInteger a = mState[0];
        UInteger b = mState[1];
        UInteger c = mState[2];
        UInteger d = mState[3];

        for (Integer i = 0; i < 64; i++) {
            UInteger f;
            Integer g;
            if (i < 16) { /* F(b, c, d) */
                f = (b & c) | (~b & d);
                g = i;
            } else if (i < 32) { /* G(b, c, d) */
                f = (b & d) | (c & ~d);
                g = (5 * i + 1) & 0x0f;
            } else if (i < 48) { /* H(b, c, d) */
                f = b ^ c ^ d;
                g = (3 * i + 5) & 0x0f;
            } else { /* I(b, c, d) */
                f = c ^ (b | ~d);
                g = (7 * i) & 0x0f;
            }

            UInteger temp = d;
            d = c;
            c = b;
            b = b + RotateLeft(a + f + K[i] + words[g], S[i]);
            a = temp;
        }

        mState[0] += a;
        mState[1] += b;
        mState[2] += c;
        mState[3] += d;
    }

private:
    /**
     * The state (the four 32 bit registers) of the digest.
     */
    UInteger mState[4];

    /**
     * The block that is being accumulated, which is 64 bytes long.
     */
    Byte mBuffer[64];

    /**
     * The number of the bytes that are held by mBuffer.
     */
    Integer mBufferLength;

    /**
     * The total number of the bytes that have been given to Update().
     */
    ULong mTotalLength;
};

COMO_INTERFACE_IMPL_3(UUID, SyncObject, IUUID, IComparable, ICloneable);

UUID::UUID() : mMostSigBits(0), mLeastSigBits(0)
{
}

ECode UUID::Constructor(
    /* [in] */ Long mostSigBits,
    /* [in] */ Long leastSigBits)
{
    mMostSigBits = mostSigBits;
    mLeastSigBits = leastSigBits;
    return NOERROR;
}

ECode UUID::Constructor(
    /* [in] */ String name)
{
    Long mostSigBits;
    Long leastSigBits;
    FAIL_RETURN(Parse(name, mostSigBits, leastSigBits));

    mMostSigBits = mostSigBits;
    mLeastSigBits = leastSigBits;
    return NOERROR;
}

ECode UUID::CloneImpl(
    /* [in] */ UUID* newObj)
{
    newObj->mMostSigBits = mMostSigBits;
    newObj->mLeastSigBits = mLeastSigBits;
    return NOERROR;
}

ECode UUID::ClockSequence(
    /* [out] */ Integer& sequence)
{
    Integer version;
    FAIL_RETURN(Version(version));
    if (version != 1) {
        Logger::E("UUID", "Not a time-based UUID.");
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    sequence = (Integer)((mLeastSigBits & 0x3FFF000000000000LL) >> 48);
    return NOERROR;
}

ECode UUID::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    // Nothing is not something to compare with: java answers a
    // NullPointerException there, and so does the rest of this library.
    if (nullptr == other) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    UUID* id = (UUID*)IUUID::Probe(other);
    if (nullptr == id) {
        Logger::E("UUID", "The object to compare with is not a UUID.");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // The ordering is intentionally set up so that the UUIDs can simply be
    // numerically compared as two numbers.
    result = (mMostSigBits < id->mMostSigBits
                  ? -1
                  : (mMostSigBits > id->mMostSigBits
                         ? 1
                         : (mLeastSigBits < id->mLeastSigBits
                                ? -1
                                : (mLeastSigBits > id->mLeastSigBits ? 1 : 0))));
    return NOERROR;
}

ECode UUID::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    UUID* id = (UUID*)IUUID::Probe(obj);
    same = (nullptr != id) && (mMostSigBits == id->mMostSigBits) &&
           (mLeastSigBits == id->mLeastSigBits);
    return NOERROR;
}

ECode UUID::GetHashCode(
    /* [out] */ Long& hash)
{
    Long hilo = mMostSigBits ^ mLeastSigBits;
    hash = (Long)(((Integer)(hilo >> 32)) ^ (Integer)hilo);
    return NOERROR;
}

ECode UUID::GetLeastSignificantBits(
    /* [out] */ Long& bits)
{
    bits = mLeastSigBits;
    return NOERROR;
}

ECode UUID::GetMostSignificantBits(
    /* [out] */ Long& bits)
{
    bits = mMostSigBits;
    return NOERROR;
}

ECode UUID::Node(
    /* [out] */ Long& node)
{
    Integer version;
    FAIL_RETURN(Version(version));
    if (version != 1) {
        Logger::E("UUID", "Not a time-based UUID.");
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    node = mLeastSigBits & 0x0000FFFFFFFFFFFFLL;
    return NOERROR;
}

ECode UUID::Timestamp(
    /* [out] */ Long& timestamp)
{
    Integer version;
    FAIL_RETURN(Version(version));
    if (version != 1) {
        Logger::E("UUID", "Not a time-based UUID.");
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    timestamp = ((mMostSigBits & 0x0FFFLL) << 48) | (((mMostSigBits >> 16) & 0x0FFFFLL) << 32) |
                (((ULong)mMostSigBits) >> 32);
    return NOERROR;
}

ECode UUID::ToString(
    /* [out] */ String& desc)
{
    desc = Digits(mMostSigBits >> 32, 8) + "-" + Digits(mMostSigBits >> 16, 4) + "-" +
           Digits(mMostSigBits, 4) + "-" + Digits(mLeastSigBits >> 48, 4) + "-" +
           Digits(mLeastSigBits, 12);
    return NOERROR;
}

ECode UUID::Variant(
    /* [out] */ Integer& variant)
{
    // The most significant bit of the least significant half selects the
    // layout family: a zero selects the layout that is reserved for the NCS
    // backward compatibility, a one selects the two bit layout of RFC 4122.
    // The number of the bits that follow the leading one is described by the
    // two bits that follow it, so the shift distance is the complement of
    // the two most significant bits.
    ULong least = (ULong)mLeastSigBits;
    Integer leadingBits = (Integer)(least >> 62);
    variant = (mLeastSigBits < 0) ? (Integer)(least >> (64 - leadingBits)) : 0;
    return NOERROR;
}

ECode UUID::Version(
    /* [out] */ Integer& version)
{
    version = (Integer)((mMostSigBits >> 12) & 0x0f);
    return NOERROR;
}

ECode UUID::RandomUUID(
    /* [out] */ AutoPtr<IUUID>& uuid)
{
    Array<Byte> randomBytes(16);

    AutoPtr<ISecureRandom> secureRandom;
    ECode ec = CSecureRandom::New(IID_ISecureRandom, (IInterface**)&secureRandom);
    if (SUCCEEDED(ec)) {
        IRandom* random = IRandom::Probe(secureRandom);
        if (nullptr != random) {
            ec = random->NextBytes(randomBytes);
        } else {
            ec = E_FAILED_EXCEPTION;
        }
    }
    if (FAILED(ec)) {
        // The security provider is not usable in this environment, the
        // pseudo random generator of this library is used instead.
        Logger::W("UUID",
                  "The secure random generator is unavailable, "
                  "the pseudo random generator is used instead.");

        AutoPtr<IRandom> random;
        FAIL_RETURN(CRandom::New(IID_IRandom, (IInterface**)&random));
        FAIL_RETURN(random->NextBytes(randomBytes));
    }

    randomBytes[6] = (Byte)(randomBytes[6] & 0x0f); /* clear version    */
    randomBytes[6] = (Byte)(randomBytes[6] | 0x40); /* set to version 4 */
    randomBytes[8] = (Byte)(randomBytes[8] & 0x3f); /* clear variant    */
    randomBytes[8] = (Byte)(randomBytes[8] | 0x80); /* set to IETF      */

    FromBytes(randomBytes, uuid);
    return NOERROR;
}

ECode UUID::NameUUIDFromBytes(
    /* [in] */ const Array<Byte>& name,
    /* [out] */ AutoPtr<IUUID>& uuid)
{
    Md5 md5;
    md5.Update(name.GetPayload(), (Integer)name.GetLength());

    Array<Byte> digest;
    md5.Final(digest);

    digest[6] = (Byte)(digest[6] & 0x0f); /* clear version    */
    digest[6] = (Byte)(digest[6] | 0x30); /* set to version 3 */
    digest[8] = (Byte)(digest[8] & 0x3f); /* clear variant    */
    digest[8] = (Byte)(digest[8] | 0x80); /* set to IETF      */

    FromBytes(digest, uuid);
    return NOERROR;
}

ECode UUID::FromString(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IUUID>& uuid)
{
    Long mostSigBits;
    Long leastSigBits;
    FAIL_RETURN(Parse(name, mostSigBits, leastSigBits));

    FromBits(mostSigBits, leastSigBits, uuid);
    return NOERROR;
}

/**
 * Reads one of the five pieces of the text as a hexadecimal number, the way
 * java reads it: every character has to be a digit of base sixteen, and the
 * number has to be one a Long can hold, so a piece of more than sixteen digits
 * is only read when the digits that stand before them are zeros.
 */
static ECode ParseGroup(
    /* [in] */ const String& group,
    /* [out] */ ULong& value)
{
    Integer length = group.GetLength();
    if (length == 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ULong result = 0;
    for (Integer i = 0; i < length; i++) {
        Integer digit = Character::Digit(group.GetChar(i), 16);
        if (digit < 0) {
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        // 0x07FFFFFFFFFFFFFF is the last number that can still be moved four
        // digits to the left without running out of what a Long can hold
        if (result > 0x07FFFFFFFFFFFFFFULL) {
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        result = (result << 4) | (ULong)digit;
    }
    value = result;
    return NOERROR;
}

ECode UUID::Parse(
    /* [in] */ const String& name,
    /* [out] */ Long& mostSigBits,
    /* [out] */ Long& leastSigBits)
{
    if (name.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // java.util.UUID takes the text apart at the dashes and reads each of the
    // five pieces as a hexadecimal number. The pieces are not asked to be of
    // any width - only to be five of them, and to be numbers - so a piece may
    // be shorter than the form it is written in, or long enough to run into
    // the piece before it. The pieces of no characters at all that stand at
    // the end are not counted, the way java's String.split leaves them out:
    // a text with a dash behind its last piece is the text without it.
    Integer dashes = 0;
    Integer length = name.GetLength();
    for (Integer i = 0; i < length; i++) {
        if (name.GetChar(i) == U'-') {
            dashes++;
        }
    }

    Array<String> groups(dashes + 1);

    if (groups.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer number = 0;
    Integer begin = 0;
    for (Integer i = 0; i <= length; i++) {
        if ((i == length) || (name.GetChar(i) == U'-')) {
            groups.Set(number++, name.Substring(begin, i));
            begin = i + 1;
        }
    }
    while ((number > 0) && (groups[number - 1].GetLength() == 0)) {
        number--;
    }

    if (number != 5) {
        Logger::E("UUID", "Invalid UUID string: %s.", name.string());
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    ULong pieces[5];
    for (Integer i = 0; i < 5; i++) {
        FAIL_RETURN(ParseGroup(groups[i], pieces[i]));
    }

    // The pieces are put together without a mask, so that a piece that is
    // wider than its place runs into the one before it the way java lets it
    ULong most = pieces[0];
    most = (most << 16) | pieces[1];
    most = (most << 16) | pieces[2];
    ULong least = pieces[3];
    least = (least << 48) | pieces[4];

    mostSigBits = (Long)most;
    leastSigBits = (Long)least;
    return NOERROR;
}

ECode UUID::FromBytes(
    /* [in] */ const Array<Byte>& data,
    /* [out] */ AutoPtr<IUUID>& uuid)
{
    if (data.GetLength() != 16) {
        Logger::E("UUID", "The data must be 16 bytes in length.");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Long mostSigBits = 0;
    Long leastSigBits = 0;
    for (Integer i = 0; i < 8; i++) {
        mostSigBits = (mostSigBits << 8) | (data[i] & 0xff);
    }
    for (Integer i = 8; i < 16; i++) {
        leastSigBits = (leastSigBits << 8) | (data[i] & 0xff);
    }

    FromBits(mostSigBits, leastSigBits, uuid);
    return NOERROR;
}

void UUID::FromBits(
    /* [in] */ Long mostSigBits,
    /* [in] */ Long leastSigBits,
    /* [out] */ AutoPtr<IUUID>& uuid)
{
    AutoPtr<IUUID> newUuid;
    ECode ec = CUUID::New(mostSigBits, leastSigBits, IID_IUUID, (IInterface**)&newUuid);
    if (FAILED(ec)) {
        Logger::E("UUID", "Failed to create the UUID object.");
        uuid = nullptr;
        return;
    }
    uuid = newUuid;
}

String UUID::Digits(
    /* [in] */ Long val,
    /* [in] */ Integer digits)
{
    Long hi = 1LL << (digits * 4);
    return StringUtils::ToHexString(hi | (val & (hi - 1))).Substring(1);
}

}  // namespace util
}  // namespace como
