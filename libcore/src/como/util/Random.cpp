//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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
#include "como/core/AutoLock.h"
#include "como/core/Math.h"
#include "como/core/StrictMath.h"
#include "como/core/System.h"
#include "como/util/CRandom.h"
#include "como/util/Random.h"
#include "como/util/concurrent/atomic/CAtomicLong.h"
#include "como.core.IByte.h"
#include "como.core.IInteger.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::IByte;
using como::core::IInteger;
using como::core::Math;
using como::core::StrictMath;
using como::core::System;
using como::io::IID_ISerializable;
using como::util::concurrent::atomic::CAtomicLong;
using como::util::concurrent::atomic::IID_IAtomicLong;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_2(Random, SyncObject, IRandom, ISerializable);

static AutoPtr<IAtomicLong> CreateAtomicLong(
    /* [in] */ Long initialValue)
{
    AutoPtr<IAtomicLong> atomic;
    if (SUCCEEDED(CAtomicLong::New(initialValue, IID_IAtomicLong, (IInterface**)&atomic)))
        return atomic;

    return nullptr;
}

AutoPtr<IAtomicLong> Random::GetSeedUniquifier()
{
    static AutoPtr<IAtomicLong> sSeedUniquifier = CreateAtomicLong(8682522807148012LL);
    return sSeedUniquifier;
}

/**
 * Creates a new random number generator. This constructor sets
 * the seed of the random number generator to a value very likely
 * to be distinct from any other invocation of this constructor.
 */
ECode Random::Constructor()
{
    return Constructor(SeedUniquifier() ^ System::GetNanoTime());
}

ECode Random::Constructor(
    /* [in] */ Long seed)
{
    CoclassID cid;
    GetCoclassID(cid);
    if (cid == CID_CRandom) {
        FAIL_RETURN(CAtomicLong::New(InitialScramble(seed), IID_IAtomicLong, (IInterface**)&mSeed));
    } else {
        FAIL_RETURN(CAtomicLong::New(IID_IAtomicLong, (IInterface**)&mSeed));
        SetSeed(seed);
    }
    return NOERROR;
}

Long Random::SeedUniquifier()
{
    // L'Ecuyer, "Tables of Linear Congruential Generators of
    // Different Sizes and Good Lattice Structure", 1999
    for (;;) {
        Long current;
        GetSeedUniquifier()->Get(current);
        /*
         * The multiplication wraps around, which is what makes the next seed:
         * it is done unsigned, where the wraparound is defined.
         */
        Long next = static_cast<Long>((ULong)current * 1181783497276652981ULL);
        Boolean succeeded = false;
        if (GetSeedUniquifier()->CompareAndSet(current, next, &succeeded), succeeded) {
            return next;
        }
    }
}

Long Random::InitialScramble(
    /* [in] */ Long seed)
{
    return (seed ^ sMultiplier) & sMask;
}

ECode Random::SetSeed(
    /* [in] */ Long seed)
{
    AutoLock lock(this);

    mSeed->Set(InitialScramble(seed));
    mHaveNextNextGaussian = false;
    return NOERROR;
}

Integer Random::Next(
    /* [in] */ Integer bits)
{
    Long oldseed, nextseed;
    Boolean succeeded;
    do {
        mSeed->Get(oldseed);
        /*
         * The multiplication and the addition wrap around, which is what makes
         * the next seed: they are done unsigned, where the wraparound is
         * defined, and the mask cuts it back down to 48 bits.
         */
        nextseed = static_cast<Long>(((ULong)oldseed * (ULong)sMultiplier +
                                      (ULong)sAddend) & (ULong)sMask);
    } while (mSeed->CompareAndSet(oldseed, nextseed, &succeeded), !succeeded);
    return (Integer)(((ULong)nextseed) >> (48 - bits));
}

ECode Random::NextBytes(
    /* [out] */ Array<Byte>& bytes)
{
    for (Integer i = 0, len = bytes.GetLength(); i < len;) {
        Integer rnd, n;
        for (NextInteger(rnd), n = Math::Min(len - i, IInteger::SIZE / IByte::SIZE); n-- > 0;
             rnd >>= IByte::SIZE) {
            bytes[i++] = (Byte)rnd;
        }
    }
    return NOERROR;
}

ECode Random::NextInteger(
    /* [out] */ Integer& value)
{
    value = Next(32);
    return NOERROR;
}

ECode Random::NextInteger(
    /* [in] */ Integer bound,
    /* [out] */ Integer& value)
{
    /**
     * A bound that is not positive is refused by answering, which is how
     * this kind of answer is given everywhere else here; it is not a thing
     * going wrong inside, so it is not written out as one.
     */
    if (bound <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer r = Next(31);
    Integer m = bound - 1;
    if ((bound & m) == 0) {  // i.e., bound is a power of 2
        r = (Integer)((bound * (Long)r) >> 31);
    } else {
        for (Integer u = r; u - (r = u % bound) + m < 0; u = Next(31))
            ;
    }
    value = r;
    return NOERROR;
}

ECode Random::NextLong(
    /* [out] */ Long& value)
{
    /**
     * The two halves are put together the way Java puts them: the high one
     * is shifted up into place, and the low one is added with the sign it
     * has, so that it carries out of the high one when it is negative. The
     * arithmetic is done unsigned, where the carry is defined: shifting a
     * negative value up is not a thing the language answers for.
     */
    Integer high = Next(32);
    Integer low = Next(32);
    value = static_cast<Long>(((ULong)(UInteger)high << 32) + (ULong)(Long)low);
    return NOERROR;
}

ECode Random::NextBoolean(
    /* [out] */ Boolean& value)
{
    value = Next(1) != 0;
    return NOERROR;
}

ECode Random::NextFloat(
    /* [out] */ Float& value)
{
    value = Next(24) / ((Float)(1 << 24));
    return NOERROR;
}

ECode Random::NextDouble(
    /* [out] */ Double& value)
{
    /**
     * The two halves are taken one at a time and in this order: which of two
     * calls on either side of a `+` is made first is not a thing C++ answers
     * for, and each of them moves the seed on. A compiler that made the
     * second one first would answer a run that is not the run of this seed,
     * and nothing about that would look wrong from the outside.
     */
    Long high = (Long)Next(26) << 27;
    Long low = Next(27);
    value = (high + low) * DOUBLE_UNIT;
    return NOERROR;
}

ECode Random::NextGaussian(
    /* [out] */ Double& value)
{
    // The value kept from the pair made last is shared state, and it is
    // two fields wide: without this lock two threads may both find it set
    // and hand the same value out twice, and a thread may see the flag
    // before the value that goes with it is there. This is the lock
    // SetSeed() takes.
    AutoLock lock(this);

    // See Knuth, ACP, Section 3.4.1 Algorithm C.
    if (mHaveNextNextGaussian) {
        mHaveNextNextGaussian = false;
        value = mNextNextGaussian;
        return NOERROR;
    } else {
        Double v1, v2, s;
        do {
            NextDouble(v1);
            NextDouble(v2);
            v1 = 2 * v1 - 1;  // between -1 and 1
            v2 = 2 * v2 - 1;  // between -1 and 1
            s = v1 * v1 + v2 * v2;
        } while (s >= 1 || s == 0);
        Double multiplier = StrictMath::Sqrt(-2 * StrictMath::Log(s) / s);
        /**
         * It is the multiplier of this very pair that the value kept for
         * the next call is made with: the one the seed moves forward by is
         * a number of another size altogether, and a value made with it is
         * not one of the curve at all.
         */
        mNextNextGaussian = v2 * multiplier;
        mHaveNextNextGaussian = true;
        value = v1 * multiplier;
        return NOERROR;
    }
}

}  // namespace util
}  // namespace como
