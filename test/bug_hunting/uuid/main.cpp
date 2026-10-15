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

// Bug hunting on the text of a UUID: whatever the text is, reading it either
// says what the UUID is or says that it is not one, and the UUID it says is
// the one the text comes back from. Several thousand texts are made up here,
// some by chance and some on purpose at the edges.

#include "como.util.CUUID.h"
#include "como.util.IUUID.h"
#include "como/util/UUIDFactory.h"
#include <gtest/gtest.h>
#include <climits>
#include <ostream>
#include <string.h>

using namespace como;
using como::util::CUUID;
using como::util::IUUID;
using como::util::IID_IUUID;
using como::util::UUIDFactory;

namespace {

// A splitmix64: the same text is made on every run, so a text that finds a
// bug finds it again.
unsigned long long gSeed = 0x243F6A8885A308D3ULL;

unsigned long long NextRandom()
{
    gSeed += 0x9E3779B97F4A7C15ULL;
    unsigned long long z = gSeed;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

String TextOf(
    /* [in] */ IUUID* id)
{
    String text;
    id->ToString(text);
    return text;
}

AutoPtr<IUUID> FromBits(
    /* [in] */ Long mostSigBits,
    /* [in] */ Long leastSigBits)
{
    AutoPtr<IUUID> id;
    ECode ec = CUUID::New(mostSigBits, leastSigBits, IID_IUUID, (IInterface**)&id);
    EXPECT_EQ(NOERROR, ec);
    return id;
}

// The text a UUID is written as: 36 characters, the dashes at 8-13-18-23,
// everything else a lower case hex digit.
Boolean IsCanonical(
    /* [in] */ const String& text)
{
    if (text.GetByteLength() != 36) {
        return false;
    }
    static const Integer DASH[] = {8, 13, 18, 23};
    Integer dash = 0;
    for (Integer i = 0; i < 36; i++) {
        Char c = text.GetChar(i);
        if ((dash < 4) && (i == DASH[dash])) {
            if (c != U'-') {
                return false;
            }
            dash++;
            continue;
        }
        if (!(((c >= U'0') && (c <= U'9')) || ((c >= U'a') && (c <= U'f')))) {
            return false;
        }
    }
    return dash == 4;
}

// What java.util.UUID says the two bits at the top of the least significant
// half mean: 0 for the layout kept for NCS, 2 for the one of RFC 4122, 6 for
// the one kept for Microsoft, 7 for the one kept for what comes later.
Integer VariantTheBitsAskFor(
    /* [in] */ Long leastSigBits)
{
    unsigned long long least = (unsigned long long)leastSigBits;
    switch (least >> 62) {
        case 0:
        case 1:
            return 0;
        case 2:
            return 2;
        default:
            return ((least >> 61) == 6) ? 6 : 7;
    }
}

}  // namespace

// -------------------------------------------------------------------------
// Fuzz
// -------------------------------------------------------------------------

/**
 * Text that is made up by chance. However it turns out, reading it is an
 * answer: either the UUID the text is, or that the text is not one. Nothing
 * else may come of it, and the UUID it says has to be the one whose text it
 * is.
 */
TEST(UUIDFuzz, WhateverTheTextIsItIsEitherAUUIDOrNotOne)
{
    // Hex digits and dashes, so that a text that is a UUID comes up often,
    // together with everything that is near them and everything that is not.
    const char* ALPHABET = "0123456789abcdefABCDEF--gGzZ \t\r\n{}:+.,xX"
                           "\x01\x7f\xc3\xa9\xd9\xa3\xef\xbc\x91\xf0\x9f\x98\x80";

    for (Integer i = 0; i < 4000; i++) {
        Integer length = (Integer)(NextRandom() % 44);
        std::string made;
        for (Integer j = 0; j < length; j++) {
            made.push_back(ALPHABET[NextRandom() % strlen(ALPHABET)]);
        }
        String text(made.c_str());

        AutoPtr<IUUID> id;
        ECode ec = UUIDFactory::FromString(text, id);

        if (FAILED(ec)) {
            // It is not one, and that has to be the whole answer: nothing is
            // handed out for a text that is refused.
            EXPECT_TRUE(id == nullptr) << "refused but handed out: " << text.string();
            continue;
        }

        ASSERT_TRUE(id != nullptr) << "accepted but handed out nothing: " << text.string();

        // The UUID it says has to be the one this text is written from.
        String canonical = TextOf(id);
        EXPECT_TRUE(IsCanonical(canonical))
                << "not written as a UUID: " << canonical.string();

        AutoPtr<IUUID> again;
        ASSERT_EQ(NOERROR, UUIDFactory::FromString(canonical, again));
        Long mostSigBits, leastSigBits, mostAgain, leastAgain;
        id->GetMostSignificantBits(mostSigBits);
        id->GetLeastSignificantBits(leastSigBits);
        again->GetMostSignificantBits(mostAgain);
        again->GetLeastSignificantBits(leastAgain);
        EXPECT_EQ(mostSigBits, mostAgain) << "text: " << text.string();
        EXPECT_EQ(leastSigBits, leastAgain) << "text: " << text.string();
    }
}

// -------------------------------------------------------------------------
// Property
// -------------------------------------------------------------------------

/**
 * A UUID made of two halves, written down and read again: the halves it is
 * read back as are the ones it was made of. This has to hold for every pair
 * of halves, and it is asked about the halves at the edges as well as the
 * ones that come up by chance.
 */
TEST(UUIDProperty, TheHalvesComeBackAsTheyWentIn)
{
    static const Long EDGES[] = {
        0LL, -1LL, 1LL, LLONG_MIN, LLONG_MAX, LLONG_MIN + 1LL, LLONG_MAX - 1LL,
        (Long)0x8000000000000000ULL, 0x7FFFFFFFFFFFFFFFLL,
        (Long)0xFFFFFFFF00000000ULL, 0x00000000FFFFFFFFLL
    };

    for (Integer i = 0; i < 1500; i++) {
        Long mostSigBits, leastSigBits;
        if (i < (Integer)(sizeof(EDGES) / sizeof(EDGES[0]))) {
            mostSigBits = EDGES[i];
            leastSigBits = EDGES[(i * 7) % (sizeof(EDGES) / sizeof(EDGES[0]))];
        } else {
            mostSigBits = (Long)NextRandom();
            leastSigBits = (Long)NextRandom();
        }

        AutoPtr<IUUID> id = FromBits(mostSigBits, leastSigBits);
        ASSERT_TRUE(id != nullptr);

        String text = TextOf(id);
        EXPECT_TRUE(IsCanonical(text)) << text.string();

        AutoPtr<IUUID> read;
        ASSERT_EQ(NOERROR, UUIDFactory::FromString(text, read));
        Long mostAgain, leastAgain;
        read->GetMostSignificantBits(mostAgain);
        read->GetLeastSignificantBits(leastAgain);
        EXPECT_EQ(mostSigBits, mostAgain) << text.string();
        EXPECT_EQ(leastSigBits, leastAgain) << text.string();
    }
}

/**
 * The version and the layout are read off the halves, wherever the halves
 * come from: they are what the bits say, and nothing else.
 */
TEST(UUIDProperty, VersionAndVariantAreWhatTheBitsSay)
{
    for (Integer i = 0; i < 1200; i++) {
        Long mostSigBits = (Long)NextRandom();
        Long leastSigBits = (Long)NextRandom();

        AutoPtr<IUUID> id = FromBits(mostSigBits, leastSigBits);
        ASSERT_TRUE(id != nullptr);

        Integer version;
        EXPECT_EQ(NOERROR, id->Version(version));
        EXPECT_EQ((Integer)((mostSigBits >> 12) & 0x0f), version);

        Integer variant;
        EXPECT_EQ(NOERROR, id->Variant(variant));
        EXPECT_EQ(VariantTheBitsAskFor(leastSigBits), variant)
                << "least significant half: " << std::hex << (unsigned long long)leastSigBits;
    }
}

/**
 * Two UUIDs of the same halves: they are the same one, they compare as the
 * same, and they answer with the same hash.
 */
TEST(UUIDProperty, TheSameHalvesAreTheSameUUID)
{
    for (Integer i = 0; i < 200; i++) {
        Long mostSigBits = (Long)NextRandom();
        Long leastSigBits = (Long)NextRandom();

        AutoPtr<IUUID> one = FromBits(mostSigBits, leastSigBits);
        AutoPtr<IUUID> other = FromBits(mostSigBits, leastSigBits);
        ASSERT_TRUE(one != nullptr);
        ASSERT_TRUE(other != nullptr);

        Boolean same = false;
        EXPECT_EQ(NOERROR, one->Equals(other, same));
        EXPECT_TRUE(same);

        Integer order = -1;
        EXPECT_EQ(NOERROR, one->CompareTo(other, order));
        EXPECT_EQ(0, order);

        Long hashOne, hashOther;
        EXPECT_EQ(NOERROR, one->GetHashCode(hashOne));
        EXPECT_EQ(NOERROR, other->GetHashCode(hashOther));
        EXPECT_EQ(hashOne, hashOther);
    }
}

// -------------------------------------------------------------------------
// Boundary
// -------------------------------------------------------------------------

/**
 * The length of the text: one short of what it has to be, one long, and
 * nothing at all.
 *
 * The width of a group is not asked about. java takes the text apart at the
 * dashes and reads each of the five pieces as a hexadecimal number, so a piece
 * of eleven or thirteen digits is read as well and is filled out to the width
 * of its place when it is written again; the pieces of no characters at all
 * that stand behind the last dash are not counted, so a text with a dash
 * behind its last piece is the text without it. Those are held by
 * GroupsOfAnotherWidthAreTheSameUUID below, as what they are: the very same
 * UUID as the one of thirty six characters. What is not read is a text that
 * does not come apart into five pieces, or a piece that is no number at all.
 */
TEST(UUIDBoundary, LengthsAroundTheOneThatIsRight)
{
    const char* NOT_ONE[] = {
        "",
        "-",
        "000000000000000000000000000000000000",   // no dashes
        "------------------------------------",
        "00000000-0000-0000-0000-00000000000g",
        "00000000-0000-0000-0000-00000000000 ",
        " 00000000-0000-0000-0000-000000000000",
        "00000000-0000-0000-0000-000000000000 ",
        "00000000_0000-0000-0000-000000000000",
        "{00000000-0000-0000-0000-000000000000}",
        "urn:uuid:00000000-0000-0000-0000-000000000000"
    };

    for (Integer i = 0; i < (Integer)(sizeof(NOT_ONE) / sizeof(NOT_ONE[0])); i++) {
        AutoPtr<IUUID> id;
        ECode ec = UUIDFactory::FromString(String(NOT_ONE[i]), id);
        EXPECT_TRUE(FAILED(ec)) << "read as a UUID: " << NOT_ONE[i];
        EXPECT_TRUE(id == nullptr) << "handed out anyway: " << NOT_ONE[i];
    }
}

/**
 * A group of another width than the one it is written in is read all the same,
 * and so is a text with a dash behind its last piece: both are the UUID they
 * stand for, and what comes back is the text of thirty six characters.
 */
TEST(UUIDBoundary, GroupsOfAnotherWidthAreTheSameUUID)
{
    const char* ANOTHER_WIDTH[] = {
        "00000000-0000-0000-0000-00000000000",       // 35, the last group of 11
        "00000000-0000-0000-0000-0000000000000",     // 37, the last group of 13
        "00000000-0000-0000-0000-000000000000-",     // a dash behind the last one
        "00000000-0000-0000-0000-0000000000000-",    // both of those together
        "0-0-0-0-0",                                 // five groups of one digit
        "1-1-1-1-1"
    };
    const char* WRITTEN[] = {
        "00000000-0000-0000-0000-000000000000",
        "00000000-0000-0000-0000-000000000000",
        "00000000-0000-0000-0000-000000000000",
        "00000000-0000-0000-0000-000000000000",
        "00000000-0000-0000-0000-000000000000",
        "00000001-0001-0001-0001-000000000001"
    };

    for (Integer i = 0; i < (Integer)(sizeof(ANOTHER_WIDTH) / sizeof(ANOTHER_WIDTH[0])); i++) {
        AutoPtr<IUUID> id;
        ECode ec = UUIDFactory::FromString(String(ANOTHER_WIDTH[i]), id);
        ASSERT_EQ(NOERROR, ec) << "not read: " << ANOTHER_WIDTH[i];
        ASSERT_TRUE(id != nullptr) << ANOTHER_WIDTH[i];
        EXPECT_STREQ(WRITTEN[i], TextOf(id).string()) << ANOTHER_WIDTH[i];
    }
}

/**
 * The text at the ends of what the halves can be, and in the shape it is
 * written in.
 */
TEST(UUIDBoundary, TheLeastAndTheMostThereCanBe)
{
    const char* ONE[] = {
        "00000000-0000-0000-0000-000000000000",
        "ffffffff-ffff-ffff-ffff-ffffffffffff",
        "FFFFFFFF-FFFF-FFFF-FFFF-FFFFFFFFFFFF",
        "00000000-0000-0000-0000-000000000001",
        "80000000-0000-0000-0000-000000000000",
        "7fffffff-ffff-ffff-ffff-ffffffffffff"
    };

    for (Integer i = 0; i < (Integer)(sizeof(ONE) / sizeof(ONE[0])); i++) {
        AutoPtr<IUUID> id;
        ASSERT_EQ(NOERROR, UUIDFactory::FromString(String(ONE[i]), id)) << ONE[i];
        ASSERT_TRUE(id != nullptr);

        // Whatever shape it came in, what it is written as is the lower case
        // shape, and reading that again gives the same halves.
        String canonical = TextOf(id);
        EXPECT_TRUE(IsCanonical(canonical)) << ONE[i] << " -> " << canonical.string();

        Long most, least, mostAgain, leastAgain;
        id->GetMostSignificantBits(most);
        id->GetLeastSignificantBits(least);
        AutoPtr<IUUID> again;
        ASSERT_EQ(NOERROR, UUIDFactory::FromString(canonical, again));
        again->GetMostSignificantBits(mostAgain);
        again->GetLeastSignificantBits(leastAgain);
        EXPECT_EQ(most, mostAgain);
        EXPECT_EQ(least, leastAgain);
    }
}

// -------------------------------------------------------------------------
// Differential
// -------------------------------------------------------------------------

/**
 * The two ways there are to read a text - the factory that hands one out and
 * the coclass made of the text - have to say the same thing about it, whether
 * it is one or not.
 */
TEST(UUIDDifferential, TheTwoWaysOfReadingATextAgree)
{
    const char* TEXT[] = {
        "38400000-8cf0-11bd-b23e-10b96e4ef00d",
        "00000000-0000-0000-0000-000000000000",
        "ffffffff-ffff-ffff-ffff-ffffffffffff",
        "FFFFFFFF-FFFF-FFFF-FFFF-FFFFFFFFFFFF",
        "not a uuid at all",
        "",
        "00000000-0000-0000-0000-00000000000",
        "00000000-0000-0000-0000-0000000000000"
    };

    for (Integer i = 0; i < (Integer)(sizeof(TEXT) / sizeof(TEXT[0])); i++) {
        AutoPtr<IUUID> fromFactory;
        ECode ecFactory = UUIDFactory::FromString(String(TEXT[i]), fromFactory);

        AutoPtr<IUUID> fromCoclass;
        ECode ecCoclass = CUUID::New(String(TEXT[i]), IID_IUUID, (IInterface**)&fromCoclass);

        EXPECT_EQ(ecFactory, ecCoclass) << TEXT[i];
        if (SUCCEEDED(ecFactory)) {
            ASSERT_TRUE(fromFactory != nullptr);
            ASSERT_TRUE(fromCoclass != nullptr);
            String one = TextOf(fromFactory);
            String other = TextOf(fromCoclass);
            EXPECT_STREQ(one.string(), other.string()) << TEXT[i];
        } else {
            EXPECT_TRUE(fromCoclass == nullptr) << TEXT[i];
        }
    }
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
