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
#include "como/core/CoreUtils.h"
#include "como/core/CThread.h"
#include "como/core/CThreadLocal.h"
#include "como/core/Math.h"
#include "como/core/StrictMath.h"
#include "como/core/System.h"
#include "como/core/volatile.h"
#include "como/security/AccessController.h"
#include "como/security/CSecureRandom.h"
#include "como/util/concurrent/ThreadLocalRandom.h"
#include "como/util/concurrent/atomic/CAtomicInteger.h"
#include "como/util/concurrent/atomic/CAtomicLong.h"
#include "como.core.IBoolean.h"
#include "como.core.IDouble.h"
#include "como.security.IPrivilegedAction.h"
#include <comolog.h>
#include <pthread.h>

using como::core::CoreUtils;
using como::core::CThread;
using como::core::CThreadLocal;
using como::core::IBoolean;
using como::core::IDouble;
using como::core::IID_IThreadLocal;
using como::core::IThread;
using como::core::Math;
using como::core::StrictMath;
using como::core::System;
using como::security::AccessController;
using como::security::CSecureRandom;
using como::security::IID_IPrivilegedAction;
using como::security::IPrivilegedAction;
using como::util::concurrent::atomic::CAtomicInteger;
using como::util::concurrent::atomic::CAtomicLong;
using como::util::concurrent::atomic::IAtomicInteger;
using como::util::concurrent::atomic::IAtomicLong;
using como::util::concurrent::atomic::IID_IAtomicInteger;
using como::util::concurrent::atomic::IID_IAtomicLong;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(ThreadLocalRandom, Random, IThreadLocalRandom);

static AutoPtr<IThreadLocal> CreateThreadLocal()
{
    AutoPtr<IThreadLocal> l;
    ECode ec = CThreadLocal::New(IID_IThreadLocal, (IInterface**)&l);
    if (FAILED(ec))
        return nullptr;

    return l;
}

AutoPtr<IThreadLocal> ThreadLocalRandom::GetNextLocalGaussian()
{
    static AutoPtr<IThreadLocal> sNextLocalGaussian = CreateThreadLocal();
    if (nullptr == sNextLocalGaussian) {
        Logger::E("ThreadLocalRandom::GetNextLocalGaussian", "CreateThreadLocal error");
    }

    return sNextLocalGaussian;
}

static AutoPtr<IAtomicInteger> CreateAtomicInteger()
{
    AutoPtr<IAtomicInteger> atomic;
    ECode ec = CAtomicInteger::New(IID_IAtomicInteger, (IInterface**)&atomic);
    if (FAILED(ec))
        return nullptr;

    return atomic;
}

static AutoPtr<IAtomicLong> CreateAtomicLong(
    /* [in] */ Long initialValue)
{
    AutoPtr<IAtomicLong> atomic;
    ECode ec = CAtomicLong::New(initialValue, IID_IAtomicLong, (IInterface**)&atomic);
    if (FAILED(ec))
        return nullptr;

    return atomic;
}

AutoPtr<IAtomicLong> ThreadLocalRandom::GetSeeder()
{
    static AutoPtr<IAtomicLong> sSeeder =
        CreateAtomicLong(Mix64(System::GetCurrentTimeMillis()) ^ Mix64(System::GetNanoTime()));
    if (nullptr == sSeeder) {
        Logger::E("ThreadLocalRandom::GetSeeder", "CreateAtomicLong error");
    }

    return sSeeder;
}

static pthread_once_t sThreadLocalRandomIsStaticInitialized = PTHREAD_ONCE_INIT;

void ThreadLocalRandom::StaticInitialize()
{
    class _PrivilegedAction : public LightRefBase, public IPrivilegedAction {
    public:
        Integer AddRef(
            /* [in] */ HANDLE id)
        {
            return LightRefBase::AddRef(id);
        }

        Integer Release(
            /* [in] */ HANDLE id)
        {
            return LightRefBase::Release(id);
        }

        IInterface* Probe(
            /* [in] */ const InterfaceID& iid)
        {
            if (iid == IID_IInterface) {
                return (IInterface*)(IPrivilegedAction*)this;
            } else if (iid == IID_IPrivilegedAction) {
                return (IPrivilegedAction*)this;
            }
            return nullptr;
        }

        ECode GetInterfaceID(
            /* [in] */ IInterface* object,
            /* [out] */ InterfaceID& iid)
        {
            if (object == (IInterface*)(IPrivilegedAction*)this) {
                iid = IID_IPrivilegedAction;
                return NOERROR;
            }
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }

        ECode Run(
            /* [out] */ AutoPtr<IInterface>& result)
        {
            result = CoreUtils::Box(CoreUtils::GetBoolean("como.util.secureRandomSeed"));
            return NOERROR;
        }
    };

    AutoPtr<IInterface> lsRet;
    AutoPtr<IPrivilegedAction> lsAction = new _PrivilegedAction();
    if (nullptr == lsAction) {
        Logger::E("ThreadLocalRandom::StaticInitialize", "new _PrivilegedAction error");
        return;
    }

    ECode ec = AccessController::DoPrivileged(lsAction, lsRet);
    if (FAILED(ec)) {
        Logger::E("ThreadLocalRandom::StaticInitialize", "AccessController::DoPrivileged error");
        return;
    }

    if (CoreUtils::Unbox(IBoolean::Probe(lsRet))) {
        Array<Byte> seedBytes;
        Array<Byte>* seedBytesHeld = nullptr;
        CSecureRandom::GetSeed(8, &seedBytesHeld);
        if (nullptr != seedBytesHeld) {
            seedBytes = *seedBytesHeld;
            delete seedBytesHeld;
        }
        Long s = (Long)seedBytes[0] & 0xffll;
        for (Integer i = 1; i < 8; ++i) {
            s = (s << 8) | ((Long)seedBytes[i] & 0xffll);
        }
        GetSeeder()->Set(s);
    }
}

Long ThreadLocalRandom::Mix64(
    /* [in] */ Long z)
{
    z = (z ^ (((ULong)z) >> 33)) * 0xff51afd7ed558ccdll;
    z = (z ^ (((ULong)z) >> 33)) * 0xc4ceb9fe1a85ec53ll;
    // 7 6 5 4 3 2 1 0
    return z ^ (((ULong)z) >> 33);
}

Integer ThreadLocalRandom::Mix32(
    /* [in] */ Long z)
{
    z = (z ^ (((ULong)z) >> 33)) * 0xff51afd7ed558ccdll;
    z = (z ^ (((ULong)z) >> 33)) * 0xc4ceb9fe1a85ec53ll;
    // 7 6 5 4 3 2 1 0
    return (Integer)(((ULong)z) >> 32);
}

void ThreadLocalRandom::LocalInit()
{
    static AutoPtr<IAtomicInteger> sProbeGenerator = CreateAtomicInteger();
    if (nullptr == sProbeGenerator) {
        Logger::E("ThreadLocalRandom::LocalInit", "CreateAtomicInteger error");
    }

    Integer p;
    sProbeGenerator->AddAndGet(PROBE_INCREMENT, p);
    Integer probe = (p == 0) ? 1 : p;  // skip 0
    Long seed;
    GetSeeder()->GetAndAdd(SEEDER_INCREMENT, seed);
    seed = Mix64(seed);

    AutoPtr<IThread> t;
    CThread::GetCurrentThread(&t);

    PUT_LONG(CThread::From(t), mThreadLocalRandomSeed, seed);
    PUT_INT(CThread::From(t), mThreadLocalRandomProbe, probe);
}

AutoPtr<IThreadLocalRandom> ThreadLocalRandom::GetCurrent()
{
    pthread_once(&sThreadLocalRandomIsStaticInitialized, StaticInitialize);

    static const AutoPtr<IThreadLocalRandom> sInstance = new ThreadLocalRandom();

    AutoPtr<IThread> t;
    CThread::GetCurrentThread(&t);
    if (GET_INT(CThread::From(t), mThreadLocalRandomProbe) == 0) {
        LocalInit();
    }
    return sInstance;
}

ECode ThreadLocalRandom::SetSeed(
    /* [in] */ Long seed)
{
    if (mInitialized) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    return NOERROR;
}

Long ThreadLocalRandom::NextSeed()
{
    AutoPtr<IThread> t;
    CThread::GetCurrentThread(&t);
    Long r = GET_LONG(CThread::From(t), mThreadLocalRandomSeed);
    /**
     * java adds the gamma to the seed and lets a Long wrap; a C++ signed sum
     * that runs past what a Long holds is undefined behaviour, and the mixers
     * that read the seed back are built to work on any pattern (B318).
     */
    PUT_LONG(CThread::From(t), mThreadLocalRandomSeed,
             (Long)((unsigned long long)r + (unsigned long long)GAMMA));
    return r;
}

Integer ThreadLocalRandom::Next(
    /* [in] */ Integer bits)
{
    return (Integer)(((ULong)Mix64(NextSeed())) >> (64 - bits));
}

Long ThreadLocalRandom::InternalNextLong(
    /* [in] */ Long origin,
    /* [in] */ Long bound)
{
    Long r = Mix64(NextSeed());
    if (origin < bound) {
        /**
         * java's "long n = bound - origin" wraps when the two ends are further
         * apart than a long can hold, and what it does next is chosen by what
         * that wrapped number is: a power of two, positive, or neither. The
         * difference is taken here in unsigned numbers, because a signed one
         * that passes the top is undefined in C++ and a compiler may then take
         * "n > 0" to be true whatever the numbers are (measured, with -O3:
         * nextLong(Long.MIN_VALUE + 2, Long.MAX_VALUE) never left
         * [origin, origin + 2] - the four thousand values drawn were all
         * within three of the bottom of a range that spans the whole of a
         * long).
         */
        ULong distance = (ULong)bound - (ULong)origin;
        ULong m = distance - 1;
        if ((distance & m) == 0ULL) {  // power of two
            r = (Long)(((ULong)r & m) + (ULong)origin);
        }
        else if ((0ULL != distance) && (0ULL == (distance & 0x8000000000000000ULL))) {
            // reject over-represented candidates
            for (Long u = ((ULong)r) >> 1;             // ensure nonnegative
                 ;                                     // retry
                 u = ((ULong)Mix64(NextSeed())) >> 1) {
                r = (Long)((ULong)u % distance);        // rejection check
                ULong gap = (ULong)u + m - (ULong)r;
                if (0ULL == (gap & 0x8000000000000000ULL)) {
                    break;
                }
            }
            r = (Long)((ULong)r + (ULong)origin);
        }
        else {  // range not representable as long
            while ((r < origin) || (r >= bound)) {
                r = Mix64(NextSeed());
            }
        }
    }
    return r;
}

Integer ThreadLocalRandom::InternalNextInt(
    /* [in] */ Integer origin,
    /* [in] */ Integer bound)
{
    Integer r = Mix32(NextSeed());
    if (origin < bound) {
        // See InternalNextLong() for why the difference is taken in unsigned
        // numbers: java's wraps, and a signed difference that does is undefined
        // in C++ (measured: nextInt(Integer.MIN_VALUE + 2, Integer.MAX_VALUE)
        // never left the first few values of its range).
        UInteger distance = (UInteger)bound - (UInteger)origin;
        UInteger m = distance - 1;
        if ((distance & m) == 0U) {
            r = (Integer)(((UInteger)r & m) + (UInteger)origin);
        }
        else if ((0U != distance) && (0U == (distance & 0x80000000U))) {
            for (Integer u = ((UInteger)r) >> 1; ; u = ((UInteger)Mix32(NextSeed())) >> 1) {
                r = (Integer)((UInteger)u % distance);
                UInteger gap = (UInteger)u + m - (UInteger)r;
                if (0U == (gap & 0x80000000U)) {
                    break;
                }
            }
            r = (Integer)((UInteger)r + (UInteger)origin);
        }
        else {
            while ((r < origin) || (r >= bound)) {
                r = Mix32(NextSeed());
            }
        }
    }
    return r;
}

Double ThreadLocalRandom::InternalNextDouble(
    /* [in] */ Double origin,
    /* [in] */ Double bound)
{
    Long l;
    NextLong(l);
    Double r = ((ULong)l >> 11) * DOUBLE_UNIT;
    if (origin < bound) {
        r = r * (bound - origin) + origin;
        if (r >= bound) {  // correct for rounding
            r = Math::LongBitsToDouble(Math::DoubleToLongBits(bound) - 1);
        }
    }
    return r;
}

ECode ThreadLocalRandom::NextInteger(
    /* [out] */ Integer& value)
{
    value = Mix32(NextSeed());
    return NOERROR;
}

ECode ThreadLocalRandom::NextInteger(
    /* [in] */ Integer bound,
    /* [out] */ Integer& value)
{
    if (bound <= 0) {
        Logger::E("ThreadLocalRandom", "bound must be positive");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer r = Mix32(NextSeed());
    Integer m = bound - 1;
    if ((bound & m) == 0) {  // power of two
        r &= m;
    } else {  // reject over-represented candidates
        /**
         * java's "u + m - (r = u % bound) < 0" written so that the sum is taken
         * as it wraps and not as it overflows: in C++ a signed sum that passes
         * the top is undefined, and a compiler is free to make the test answer
         * something that was never meant (or to drop the loop), while java
         * means exactly "the wrapped sum has its top bit set". The same
         * arithmetic, said in unsigned numbers:
         */
        for (Integer u = (UInteger)r >> 1; ; u = (UInteger)Mix32(NextSeed()) >> 1) {
            r = u % bound;
            UInteger gap = (UInteger)u + (UInteger)m - (UInteger)r;
            if (0U == (gap & 0x80000000U)) {
                break;
            }
        }
    }
    value = r;
    return NOERROR;
}

ECode ThreadLocalRandom::NextInteger(
    /* [in] */ Integer origin,
    /* [in] */ Integer bound,
    /* [out] */ Integer& value)
{
    if (origin >= bound) {
        Logger::E("ThreadLocalRandom", "bound must be greater than origin");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    value = InternalNextInt(origin, bound);
    return NOERROR;
}

ECode ThreadLocalRandom::NextLong(
    /* [out] */ Long& value)
{
    value = Mix64(NextSeed());
    return NOERROR;
}

ECode ThreadLocalRandom::NextLong(
    /* [in] */ Long bound,
    /* [out] */ Long& value)
{
    if (bound <= 0) {
        Logger::E("ThreadLocalRandom", "bound must be positive");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Long r = Mix64(NextSeed());
    Long m = bound - 1;
    if ((bound & m) == 0ll) {  // power of two
        r &= m;
    } else {  // reject over-represented candidates
        // See NextInteger(bound): java's wrapped sum, said in unsigned numbers.
        for (Long u = (ULong)r >> 1; ; u = (ULong)Mix64(NextSeed()) >> 1) {
            r = u % bound;
            ULong gap = (ULong)u + (ULong)m - (ULong)r;
            if (0ULL == (gap & 0x8000000000000000ULL)) {
                break;
            }
        }
    }
    value = r;
    return NOERROR;
}

ECode ThreadLocalRandom::NextLong(
    /* [in] */ Long origin,
    /* [in] */ Long bound,
    /* [out] */ Long& value)
{
    if (origin >= bound) {
        Logger::E("ThreadLocalRandom", "bound must be greater than origin");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    value = InternalNextLong(origin, bound);
    return NOERROR;
}

ECode ThreadLocalRandom::NextDouble(
    /* [out] */ Double& value)
{
    value = ((ULong)Mix64(NextSeed()) >> 11) * DOUBLE_UNIT;
    return NOERROR;
}

ECode ThreadLocalRandom::NextDouble(
    /* [in] */ Double bound,
    /* [out] */ Double& value)
{
    if (!(bound > 0.0)) {
        Logger::E("ThreadLocalRandom", "bound must be positive");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Double result = ((ULong)Mix64(NextSeed()) >> 11) * DOUBLE_UNIT * bound;
    value = (result < bound) ? result :  // correct for rounding
                Math::LongBitsToDouble(Math::DoubleToLongBits(bound) - 1);
    return NOERROR;
}

ECode ThreadLocalRandom::NextDouble(
    /* [in] */ Double origin,
    /* [in] */ Double bound,
    /* [out] */ Double& value)
{
    if (!(origin < bound)) {
        Logger::E("ThreadLocalRandom", "bound must be greater than origin");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    value = InternalNextDouble(origin, bound);
    return NOERROR;
}

ECode ThreadLocalRandom::NextBoolean(
    /* [out] */ Boolean& value)
{
    value = Mix32(NextSeed()) < 0;
    return NOERROR;
}

ECode ThreadLocalRandom::NextFloat(
    /* [out] */ Float& value)
{
    value = ((UInteger)Mix32(NextSeed()) >> 8) * FLOAT_UNIT;
    return NOERROR;
}

ECode ThreadLocalRandom::NextGaussian(
    /* [out] */ Double& value)
{
    // Use nextLocalGaussian instead of nextGaussian field
    AutoPtr<IInterface> d;
    GetNextLocalGaussian()->Get(d);
    if (nullptr != d) {
        GetNextLocalGaussian()->Set(nullptr);
        value = CoreUtils::Unbox(IDouble::Probe(d));
        return NOERROR;
    }
    Double v1, v2, s;
    do {
        v1 = 2 * (NextDouble(v1), v1) - 1;  // between -1 and 1
        v2 = 2 * (NextDouble(v2), v2) - 1;  // between -1 and 1
        s = v1 * v1 + v2 * v2;
    } while (s >= 1 || s == 0);
    Double multiplier = StrictMath::Sqrt(-2 * StrictMath::Log(s) / s);
    GetNextLocalGaussian()->Set(CoreUtils::Box(v2 * multiplier));
    value = v1 * multiplier;
    return NOERROR;
}

Integer ThreadLocalRandom::GetProbe()
{
    AutoPtr<IThread> t;
    CThread::GetCurrentThread(&t);
    return GET_INT(CThread::From(t), mThreadLocalRandomProbe);
}

Integer ThreadLocalRandom::AdvanceProbe(
    /* [in] */ Integer probe)
{
    // xorshift, done unsigned: shifting a negative value is not a value the
    // type can hold.
    UInteger up = (UInteger)probe;
    up ^= up << 13;
    up ^= up >> 17;
    up ^= up << 5;
    probe = (Integer)up;
    AutoPtr<IThread> t;
    CThread::GetCurrentThread(&t);
    PUT_INT(CThread::From(t), mThreadLocalRandomProbe, probe);
    return probe;
}

Integer ThreadLocalRandom::NextSecondarySeed()
{
    pthread_once(&sThreadLocalRandomIsStaticInitialized, StaticInitialize);
    Integer r;
    Long seed;
    AutoPtr<IThread> t;
    CThread::GetCurrentThread(&t);
    if ((r = GET_INT(CThread::From(t), mThreadLocalRandomSecondarySeed)) != 0) {
        r ^= r << 13;  // xorshift
        r ^= (UInteger)r >> 17;
        r ^= r << 5;
    } else if (GetSeeder()->GetAndAdd(SEEDER_INCREMENT, seed), (r = Mix32(seed)) == 0) {
        r = 1;  // avoid zero
    }
    PUT_INT(CThread::From(t), mThreadLocalRandomSecondarySeed, r);
    return r;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
