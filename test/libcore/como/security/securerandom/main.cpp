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

/**
 * What is asked of a source of random bytes that is meant to be unguessable:
 * CSecureRandom, the counterpart of java.security.SecureRandom.
 *
 * java's contract is not "these bytes": what the platform hands out on one
 * machine is not what it hands out on another, and that is the point. What it
 * does promise is what is asked below - the same seed run twice gives the same
 * run (otherwise a seed would mean nothing), a different seed gives another
 * run, the bytes asked for are the bytes written, and what is asked for as a
 * seed is as long as it was asked to be.
 *
 * The seed that SecureRandom is made with seeds the key of the generator; the
 * bytes that nextBytes writes are the generator's own, so two of them made with
 * the same seed run the same, which is what java's "SHA1PRNG" does as well.
 */
#include "como.security.CSecureRandom.h"
#include "como.security.IProvider.h"
#include "como.security.ISecureRandom.h"
#include "como/security/SecureRandom.h"
#include "como.util.IRandom.h"

#include <comosp.h>
#include <test/gtest.h>
#include <climits>

using namespace como;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::security::CSecureRandom;
using como::security::SecureRandom;
using como::security::ISecureRandom;
using como::security::IID_ISecureRandom;
using como::security::IProvider;
using como::util::IRandom;

/**
 * These cases used to be skipped: `SecureRandom::GetDefaultPRNG` asks the
 * registered providers for one that offers a "CSecureRandom" service, and
 * nothing registered a provider and nothing implemented `SecureRandomSpi`, so
 * `New` answered `E_ILLEGAL_STATE_EXCEPTION` every time. The platform now
 * carries a supplier of its own (the "SHA1PRNG" working of
 * como::security::cca's default provider), so the contract below is enforced
 * rather than skipped: a tree that cannot make a SecureRandom fails here.
 */
static const char* NO_SUPPLIER_ANY_MORE =
        "the platform's own supplier is gone: New answered nothing";

/** One of them, or nothing when this build has no supplier registered. */
static AutoPtr<ISecureRandom> NewRandom()
{
    AutoPtr<ISecureRandom> random;
    ECode ec = CSecureRandom::New(IID_ISecureRandom, (IInterface**)&random);
    if (FAILED(ec)) {
        return nullptr;
    }
    return random;
}

/** Seeds one with the same bytes, so that two runs may be compared. */
static AutoPtr<ISecureRandom> NewRandomSeededWith(
    /* [in] */ const Array<Byte>& seed)
{
    AutoPtr<ISecureRandom> random;
    ECode ec = CSecureRandom::New(seed, IID_ISecureRandom, (IInterface**)&random);
    if (FAILED(ec)) {
        return nullptr;
    }
    return random;
}

static Array<Byte> SeedOf(
    /* [in] */ Integer first)
{
    Array<Byte> seed(16);
    for (Integer i = 0;  i < seed.GetLength();  i++) {
        seed[i] = (Byte)(first + i);
    }
    return seed;
}

static Array<Byte> BytesOf(
    /* [in] */ ISecureRandom* random,
    /* [in] */ Integer count)
{
    Array<Byte> bytes(count);
    AutoPtr<IRandom> base = IRandom::Probe(random);
    if (nullptr != base.Get()) {
        base->NextBytes(bytes);
    }
    return bytes;
}

static Boolean SameBytes(
    /* [in] */ const Array<Byte>& one,
    /* [in] */ const Array<Byte>& other)
{
    if (one.GetLength() != other.GetLength()) {
        return false;
    }
    for (Integer i = 0;  i < one.GetLength();  i++) {
        if (one[i] != other[i]) {
            return false;
        }
    }
    return true;
}

/**
 * What it says of itself the moment it is made: which way of generating it is
 * working through, and which supplier offered that way. java answers neither
 * as null, and a source that cannot say which way it works through is one that
 * cannot be seeded or compared at all.
 */
TEST(SecureRandomTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<ISecureRandom> random = NewRandom();
    ASSERT_TRUE(nullptr != random.Get()) << NO_SUPPLIER_ANY_MORE;

    String algorithm;
    EXPECT_EQ(NOERROR, random->GetAlgorithm(algorithm));
    EXPECT_FALSE(algorithm.IsNull());
    EXPECT_LT((Long)0, (Long)algorithm.GetByteLength());
}

/**
 * The same seed twice is the same run, and another seed is another run.
 *
 * This is what makes a seed worth having, and it is the one thing about a
 * generator of unguessable bytes that can be compared at all: the bytes
 * themselves are not to be compared with anything but themselves.
 */
TEST(SecureRandomTest, TheSameSeedGivesTheSameRun)
{
    AutoPtr<ISecureRandom> one = NewRandomSeededWith(SeedOf(1));
    ASSERT_TRUE(nullptr != one.Get()) << NO_SUPPLIER_ANY_MORE;
    AutoPtr<ISecureRandom> twin = NewRandomSeededWith(SeedOf(1));
    ASSERT_TRUE(nullptr != twin.Get());
    AutoPtr<ISecureRandom> other = NewRandomSeededWith(SeedOf(2));
    ASSERT_TRUE(nullptr != other.Get());

    Array<Byte> first = BytesOf(one.Get(), 16);
    Array<Byte> second = BytesOf(twin.Get(), 16);
    Array<Byte> third = BytesOf(other.Get(), 16);

    EXPECT_TRUE(SameBytes(first, second)) << "the same seed gave two different runs";
    EXPECT_FALSE(SameBytes(first, third)) << "two different seeds gave the same run";
}

/**
 * Seeding one that is already running starts it over: java's setSeed does not
 * add to what is there, it puts the generator back to the seeded state, so two
 * runs from the same seed after a reseed are the same run again.
 */
TEST(SecureRandomTest, SeedingOneThatIsRunningStartsItOver)
{
    AutoPtr<ISecureRandom> random = NewRandomSeededWith(SeedOf(9));
    ASSERT_TRUE(nullptr != random.Get()) << NO_SUPPLIER_ANY_MORE;

    Array<Byte> first = BytesOf(random.Get(), 16);
    EXPECT_EQ(NOERROR, random->SetSeed(SeedOf(9)));
    Array<Byte> second = BytesOf(random.Get(), 16);
    EXPECT_TRUE(SameBytes(first, second))
            << "the same seed set again did not start the run over";
}

/**
 * What is asked for as a seed is as long as it was asked to be, and is not a
 * row of zeros - java's generateSeed is meant to be usable as a seed.
 */
TEST(SecureRandomTest, WhatIsGeneratedAsASeedIsAsLongAsWasAsked)
{
    AutoPtr<ISecureRandom> random = NewRandom();
    ASSERT_TRUE(nullptr != random.Get()) << NO_SUPPLIER_ANY_MORE;

    for (Integer count : { 0, 1, 16, 64 }) {
        Array<Byte>* seed = nullptr;
        EXPECT_EQ(NOERROR, random->GenerateSeed(count, &seed)) << count;
        ASSERT_TRUE(nullptr != seed) << count;
        EXPECT_EQ(count, seed->GetLength()) << count;
        delete seed;
    }

    Array<Byte>* seed = nullptr;
    ASSERT_EQ(NOERROR, random->GenerateSeed(16, &seed));
    ASSERT_TRUE(nullptr != seed);
    Boolean any = false;
    for (Integer i = 0;  i < seed->GetLength();  i++) {
        if (0 != (*seed)[i]) {
            any = true;
        }
    }
    EXPECT_TRUE(any) << "sixteen bytes of a seed, all of them zero";
    delete seed;
}

/**
 * The bytes asked for are the bytes written: every one is written, and two
 * calls do not hand out the same bytes.
 */
TEST(SecureRandomTest, TheBytesAskedForAreTheBytesWritten)
{
    AutoPtr<ISecureRandom> random = NewRandom();
    ASSERT_TRUE(nullptr != random.Get()) << NO_SUPPLIER_ANY_MORE;

    for (Integer count : { 1, 8, 64 }) {
        Array<Byte> bytes = BytesOf(random.Get(), count);
        EXPECT_EQ(count, bytes.GetLength()) << count;
    }

    Array<Byte> one = BytesOf(random.Get(), 64);
    Array<Byte> other = BytesOf(random.Get(), 64);
    EXPECT_FALSE(SameBytes(one, other)) << "two calls handed out the same 64 bytes";
}

/**
 * It is a Random as well, so what Random promises holds: the whole-number ones
 * answer inside what was asked for, and the one with no bound is not a
 * constant.
 */
TEST(SecureRandomTest, WhatIsAskedOfItAsARandom)
{
    AutoPtr<ISecureRandom> random = NewRandom();
    ASSERT_TRUE(nullptr != random.Get()) << NO_SUPPLIER_ANY_MORE;
    AutoPtr<IRandom> base = IRandom::Probe(random.Get());
    ASSERT_TRUE(nullptr != base.Get());

    for (Integer bound : { 1, 2, 7, 1000 }) {
        for (Integer i = 0;  i < 20;  i++) {
            Integer value = -1;
            EXPECT_EQ(NOERROR, base->NextInteger(bound, value)) << bound;
            EXPECT_GE(value, 0) << bound;
            EXPECT_LT(value, bound) << bound;
        }
    }

    Double value = -1.0;
    for (Integer i = 0;  i < 20;  i++) {
        EXPECT_EQ(NOERROR, base->NextDouble(value));
        EXPECT_GE(value, 0.0);
        EXPECT_LT(value, 1.0);
    }
}

/**
 * A row of gigabytes is refused rather than attempted: java's generateSeed
 * answers OutOfMemoryError when the row cannot be made, and this tree answers
 * the code that stands for it. What it must not do is try - a caller asking
 * for INT_MAX bytes would then wait for an answer that never comes (the fuzz
 * in bug_hunting/libcoreargs found exactly that).
 */
TEST(SecureRandomTest, ARowThatCannotBeMadeIsRefusedRatherThanAttempted)
{
    AutoPtr<ISecureRandom> random = NewRandom();
    ASSERT_TRUE(nullptr != random.Get()) << NO_SUPPLIER_ANY_MORE;

    Array<Byte>* seed = (Array<Byte>*)0x1;
    EXPECT_EQ(E_OUT_OF_MEMORY_ERROR, random->GenerateSeed(INT_MAX, &seed));
    EXPECT_TRUE(nullptr == seed);

    // The largest row that is still taken is taken, and is as long as asked.
    ASSERT_EQ(NOERROR, random->GenerateSeed(1 << 20, &seed));
    ASSERT_TRUE(nullptr != seed);
    EXPECT_EQ(1 << 20, seed->GetLength());
    delete seed;
}

/**
 * What is asked for as a seed comes from the system's source of entropy, not
 * from what the generator is working through: asking for one must not move the
 * run, or a caller asking for a seed could never compare two runs.
 */
TEST(SecureRandomTest, WhatIsGeneratedAsASeedDoesNotDisturbTheRun)
{
    AutoPtr<ISecureRandom> twin = NewRandomSeededWith(SeedOf(5));
    ASSERT_TRUE(nullptr != twin.Get()) << NO_SUPPLIER_ANY_MORE;
    AutoPtr<ISecureRandom> asked = NewRandomSeededWith(SeedOf(5));
    ASSERT_TRUE(nullptr != asked.Get()) << NO_SUPPLIER_ANY_MORE;

    Array<Byte> first = BytesOf(twin.Get(), 32);
    Array<Byte>* seed = nullptr;
    ASSERT_EQ(NOERROR, asked->GenerateSeed(16, &seed));
    ASSERT_TRUE(nullptr != seed);
    delete seed;
    Array<Byte> second = BytesOf(asked.Get(), 32);

    EXPECT_TRUE(SameBytes(first, second))
            << "asking for a seed moved the run the generator was on";
}

/**
 * The supplier that offered the working says which one it is: java answers the
 * provider a caller got its working from, and its name is the one it is asked
 * for by.
 */
TEST(SecureRandomTest, WhatSupplierOffersIt)
{
    AutoPtr<ISecureRandom> random = NewRandom();
    ASSERT_TRUE(nullptr != random.Get()) << NO_SUPPLIER_ANY_MORE;

    String algorithm;
    ASSERT_EQ(NOERROR, random->GetAlgorithm(algorithm));
    EXPECT_STREQ("SHA1PRNG", algorithm.string());

    AutoPtr<IProvider> provider;
    ASSERT_EQ(NOERROR, random->GetProvider(provider));
    ASSERT_TRUE(nullptr != provider.Get());
    String name;
    ASSERT_EQ(NOERROR, provider->GetName(name));
    EXPECT_STREQ("COMO", name.string());
}

//-------------------------------------------------------------------------
// testGetInstance* of harmony's SecureRandomTest: the three ways of asking
// for a working by name. Before the supplier layer existed (docs §6.145) none
// of them could answer at all; what they answer now is what
// SecureRandomClass.cdl writes and what probe SR141.java says java answers.
//-------------------------------------------------------------------------

TEST(SecureRandomTest, WhatIsAskedForByNameIsMadeByName)
{
    AutoPtr<ISecureRandom> random;
    ASSERT_EQ(NOERROR, SecureRandom::GetInstance(String("SHA1PRNG"), random));
    ASSERT_TRUE(random != nullptr);
    String algorithm;
    ASSERT_EQ(NOERROR, random->GetAlgorithm(algorithm));
    EXPECT_STREQ("SHA1PRNG", algorithm.string());
    AutoPtr<IProvider> provider;
    ASSERT_EQ(NOERROR, random->GetProvider(provider));
    ASSERT_TRUE(provider != nullptr);
    String name;
    ASSERT_EQ(NOERROR, provider->GetName(name));
    EXPECT_STREQ("COMO", name.string());

    // Every asking is a working of its own, seeded afresh, so two of them do
    // not run alike - java's "independent" answer in probe SR141.
    AutoPtr<ISecureRandom> other;
    ASSERT_EQ(NOERROR, SecureRandom::GetInstance(String("SHA1PRNG"), other));
    ASSERT_TRUE(other != nullptr);
    EXPECT_FALSE(SameBytes(BytesOf(random.Get(), 16), BytesOf(other.Get(), 16)));
}

TEST(SecureRandomTest, WhatIsAskedForByItsSupplierIsMadeByIt)
{
    // By the supplier's name.
    AutoPtr<ISecureRandom> byName;
    ASSERT_EQ(NOERROR,
            SecureRandom::GetInstance(String("SHA1PRNG"), String("COMO"), byName));
    ASSERT_TRUE(byName != nullptr);
    AutoPtr<IProvider> provider;
    ASSERT_EQ(NOERROR, byName->GetProvider(provider));
    ASSERT_TRUE(provider != nullptr);
    String name;
    ASSERT_EQ(NOERROR, provider->GetName(name));
    EXPECT_STREQ("COMO", name.string());

    // By the supplier itself; what is answered stands by the very one that
    // was given, which is java's sameProvider answer.
    AutoPtr<ISecureRandom> byObject;
    ASSERT_EQ(NOERROR,
            SecureRandom::GetInstance(String("SHA1PRNG"), provider.Get(), byObject));
    ASSERT_TRUE(byObject != nullptr);
    AutoPtr<IProvider> answered;
    ASSERT_EQ(NOERROR, byObject->GetProvider(answered));
    EXPECT_EQ(provider.Get(), answered.Get());
}

TEST(SecureRandomTest, WhatNobodyOffersIsRefusedTheWayThisTreeDocuments)
{
    AutoPtr<ISecureRandom> none;
    // No supplier offers it: SecureRandomClass.cdl writes
    // E_NULL_POINTER_EXCEPTION as the answer of that question (java raises
    // NoSuchAlgorithmException, which this tree has no code of its own for).
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            SecureRandom::GetInstance(String("NoSuchThing"), none));
    EXPECT_TRUE(none == nullptr);
    // A name of nothing is refused the same way.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, SecureRandom::GetInstance(String(), none));
    // A supplier that is not there, and a name of nothing for a supplier.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            SecureRandom::GetInstance(String("SHA1PRNG"), String("NoSuchProvider"), none));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            SecureRandom::GetInstance(String("SHA1PRNG"), String(), none));
    // A supplier that is nothing.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            SecureRandom::GetInstance(String("SHA1PRNG"), (IProvider*)nullptr, none));
}
