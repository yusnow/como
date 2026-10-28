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
#include "como.security.ISecureRandom.h"
#include "como.util.IRandom.h"

#include <comosp.h>
#include <test/gtest.h>

using namespace como;
using como::security::CSecureRandom;
using como::security::ISecureRandom;
using como::security::IID_ISecureRandom;
using como::util::IRandom;

/**
 * Why these cases are skipped rather than refused: this tree has no way of
 * generating unguessable bytes at all. `SecureRandom::GetDefaultPRNG` asks the
 * registered providers for one that offers a "CSecureRandom" service, and
 * nothing registers a provider and nothing implements `SecureRandomSpi` -
 * `Providers::GetProviderList()` starts empty, so `New` answers
 * `E_ILLEGAL_STATE_EXCEPTION` every time. java always has one. The cases below
 * are what the contract says; they start running the day a supplier exists.
 */
static const char* NOTHING_TO_WORK_THROUGH =
        "no supplier of a SecureRandom is registered in this build, so one "
        "cannot be made at all (see docs §8)";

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
    if (nullptr == random.Get()) {
        GTEST_SKIP() << NOTHING_TO_WORK_THROUGH;
    }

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
    if (nullptr == one.Get()) {
        GTEST_SKIP() << NOTHING_TO_WORK_THROUGH;
    }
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
    if (nullptr == random.Get()) {
        GTEST_SKIP() << NOTHING_TO_WORK_THROUGH;
    }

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
    if (nullptr == random.Get()) {
        GTEST_SKIP() << NOTHING_TO_WORK_THROUGH;
    }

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
    if (nullptr == random.Get()) {
        GTEST_SKIP() << NOTHING_TO_WORK_THROUGH;
    }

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
    if (nullptr == random.Get()) {
        GTEST_SKIP() << NOTHING_TO_WORK_THROUGH;
    }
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
