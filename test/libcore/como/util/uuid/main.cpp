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

#include "como/core/CoreUtils.h"
#include "como.util.CUUID.h"
#include "como.util.IUUID.h"
#include "como/util/UUIDFactory.h"
#include <stdlib.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using como::core::CoreUtils;
using como::util::CUUID;
using como::util::IUUID;
using como::util::IID_IUUID;
using como::util::UUIDFactory;
using como::core::E_NULL_POINTER_EXCEPTION;

// A time based (version 1) UUID, an example of the java.util.UUID
// documentation.
static const char* TIME_BASED = "38400000-8cf0-11bd-b23e-10b96e4ef00d";

static String TextOf(IUUID* id)
{
    String text;
    id->ToString(text);
    return text;
}

static AutoPtr<IUUID> NewUUID(const char* text)
{
    AutoPtr<IUUID> id;
    UUIDFactory::FromString(text, id);
    return id;
}

static Array<Byte> BytesOf(const char* text)
{
    Integer length = (Integer)strlen(text);
    if (length == 0) {
        return Array<Byte>();
    }

    Array<Byte> bytes(length);
    for (Integer i = 0;  i < length;  i++) {
        bytes[i] = (Byte)text[i];
    }
    return bytes;
}

TEST(UUIDTest, TestFromString)
{
    AutoPtr<IUUID> id;
    EXPECT_EQ(NOERROR, UUIDFactory::FromString(TIME_BASED, id));
    ASSERT_TRUE(id != nullptr);

    EXPECT_STREQ(TIME_BASED, TextOf(id).string());

    Long most, least;
    EXPECT_EQ(NOERROR, id->GetMostSignificantBits(most));
    EXPECT_EQ(4053239666997989821LL, most);
    EXPECT_EQ(NOERROR, id->GetLeastSignificantBits(least));
    EXPECT_EQ(-5603022497796657139LL, least);

    // 38400000-8cf0-11bd-b23e-10b96e4ef00d is a time based UUID
    Integer version, variant;
    EXPECT_EQ(NOERROR, id->Version(version));
    EXPECT_EQ(1, version);
    EXPECT_EQ(NOERROR, id->Variant(variant));
    EXPECT_EQ(2, variant);

    Long timestamp, node;
    Integer sequence;
    EXPECT_EQ(NOERROR, id->Timestamp(timestamp));
    EXPECT_EQ(125411328000000000LL, timestamp);
    EXPECT_EQ(NOERROR, id->ClockSequence(sequence));
    EXPECT_EQ(12862, sequence);
    EXPECT_EQ(NOERROR, id->Node(node));
    EXPECT_EQ(18388605661197LL, node);

    // The hexadecimal digits are accepted in either case, the string form
    // of the UUID is always lowercase
    AutoPtr<IUUID> upper;
    EXPECT_EQ(NOERROR, UUIDFactory::FromString(
            "38400000-8CF0-11BD-B23E-10B96E4EF00D", upper));
    ASSERT_TRUE(upper != nullptr);
    EXPECT_STREQ(TIME_BASED, TextOf(upper).string());

    Boolean same;
    EXPECT_EQ(NOERROR, id->Equals(upper, same));
    EXPECT_TRUE(same);
}

TEST(UUIDTest, TestFromStringOfInvalidForms)
{
    AutoPtr<IUUID> id;

    // java.util.UUID takes the text apart at the dashes and reads each of the
    // five pieces as a hexadecimal number: the pieces are not asked to be of
    // any width, so these are all read, and each of them is filled out to the
    // width of its place when it is written again. (This is what
    // WhatATextIsReadAsIsWhatTheJavaOneReadsItAs holds against Android's own
    // java.util.UUID, one text at a time.)
    EXPECT_EQ(NOERROR, UUIDFactory::FromString("1-1-1-1-1", id));
    ASSERT_TRUE(id != nullptr);
    EXPECT_STREQ("00000001-0001-0001-0001-000000000001", TextOf(id).string());

    EXPECT_EQ(NOERROR, UUIDFactory::FromString(
            "38400000-8cf0-11bd-b23e-10b96e4ef00", id));
    ASSERT_TRUE(id != nullptr);
    EXPECT_STREQ("38400000-8cf0-11bd-b23e-010b96e4ef00", TextOf(id).string());

    EXPECT_EQ(NOERROR, UUIDFactory::FromString(
            "38400000-8cf0-11bd-b23e-10b96e4ef00d0", id));
    ASSERT_TRUE(id != nullptr);
    EXPECT_STREQ("38400000-8cf0-11bd-b23f-0b96e4ef00d0", TextOf(id).string());

    EXPECT_EQ(NOERROR, UUIDFactory::FromString(
            "384000008-cf0-11bd-b23e-10b96e4ef00d", id));
    ASSERT_TRUE(id != nullptr);
    EXPECT_STREQ("84000008-0cf0-11bd-b23e-10b96e4ef00d", TextOf(id).string());

    // A text that does not come apart into five pieces at the dashes is not
    // read: one of no characters at all, and one whose dashes are not dashes
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString("", id));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString(
            "38400000+8cf0+11bd+b23e+10b96e4ef00d", id));

    // Every character has to be a hexadecimal digit
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString(
            "38400000-8cf0-11bd-b23e-10b96e4ef00g", id));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString(
            "38400000-8cf0-11bd-b23e-10b96e4ef00 ", id));

    // A valid string leaves the object usable
    EXPECT_EQ(NOERROR, UUIDFactory::FromString(TIME_BASED, id));
    ASSERT_TRUE(id != nullptr);
    EXPECT_STREQ(TIME_BASED, TextOf(id).string());
}

TEST(UUIDTest, TestConstructors)
{
    // The most and the least significant bits are taken as they are, the
    // version and the variant of such an UUID are not patched
    AutoPtr<IUUID> id;
    EXPECT_EQ(NOERROR, CUUID::New(0x384000008cf011bdLL, -5603022497796657139LL,
            IID_IUUID, (IInterface**)&id));
    ASSERT_TRUE(id != nullptr);
    EXPECT_STREQ(TIME_BASED, TextOf(id).string());

    // The string constructor is the counterpart of UUID::fromString()
    AutoPtr<IUUID> named;
    EXPECT_EQ(NOERROR, CUUID::New(String(TIME_BASED), IID_IUUID,
            (IInterface**)&named));
    ASSERT_TRUE(named != nullptr);
    EXPECT_STREQ(TIME_BASED, TextOf(named).string());

    Boolean same;
    EXPECT_EQ(NOERROR, id->Equals(named, same));
    EXPECT_TRUE(same);
}

TEST(UUIDTest, TestRandomUUID)
{
    AutoPtr<IUUID> previous;

    for (Integer i = 0;  i < 128;  i++) {
        AutoPtr<IUUID> id;
        EXPECT_EQ(NOERROR, UUIDFactory::RandomUUID(id));
        ASSERT_TRUE(id != nullptr);

        // A randomly generated UUID is a version 4, IETF variant UUID
        Integer version, variant;
        EXPECT_EQ(NOERROR, id->Version(version));
        EXPECT_EQ(4, version);
        EXPECT_EQ(NOERROR, id->Variant(variant));
        EXPECT_EQ(2, variant);

        String text = TextOf(id);
        EXPECT_EQ(36, text.GetLength());

        // The string form has to survive a round trip
        AutoPtr<IUUID> parsed = NewUUID(text.string());
        ASSERT_TRUE(parsed != nullptr);
        Boolean same;
        EXPECT_EQ(NOERROR, id->Equals(parsed, same));
        EXPECT_TRUE(same);

        if (previous != nullptr) {
            EXPECT_EQ(NOERROR, id->Equals(previous, same));
            EXPECT_FALSE(same);
        }
        previous = id;
    }
}

TEST(UUIDTest, TestNameUUIDFromBytes)
{
    // A name based UUID is the MD5 digest of the name with the version and
    // the variant fields patched, the expected values have been computed
    // with the reference MD5 implementation
    struct {
        const char* name;
        const char* expected;
    } cases[] = {
        { "", "d41d8cd9-8f00-3204-a980-0998ecf8427e" },
        { "abc", "90015098-3cd2-3fb0-9696-3f7d28e17f72" },
        { "Hello", "8b1a9953-c461-3296-a827-abf8c47804d7" },
        // Exactly 56 bytes, the message is padded with a whole extra block
        { "01234567890123456789012345678901234567890123456789012345",
          "8af270b2-8476-30e7-82b0-791b53648c09" },
        // More than one block and a remainder
        { "The quick brown fox jumps over the lazy dog"
          "The quick brown fox jumps over the lazy dog"
          "The quick brown fox jumps over the lazy dog",
          "4e67db4a-7a40-3b0c-bdad-d887cde7888e" },
    };

    for (Integer i = 0;  i < 5;  i++) {
        Array<Byte> name = BytesOf(cases[i].name);

        AutoPtr<IUUID> id;
        EXPECT_EQ(NOERROR, UUIDFactory::NameUUIDFromBytes(name, id));
        ASSERT_TRUE(id != nullptr);
        EXPECT_STREQ(cases[i].expected, TextOf(id).string());

        // A name based UUID is a version 3, IETF variant UUID
        Integer version, variant;
        EXPECT_EQ(NOERROR, id->Version(version));
        EXPECT_EQ(3, version);
        EXPECT_EQ(NOERROR, id->Variant(variant));
        EXPECT_EQ(2, variant);
    }

    // The very same name generates the very same UUID
    AutoPtr<IUUID> left, right;
    UUIDFactory::NameUUIDFromBytes(BytesOf("abc"), left);
    UUIDFactory::NameUUIDFromBytes(BytesOf("abc"), right);
    ASSERT_TRUE(left != nullptr && right != nullptr);
    Boolean same;
    EXPECT_EQ(NOERROR, left->Equals(right, same));
    EXPECT_TRUE(same);

    // A different name generates a different UUID
    UUIDFactory::NameUUIDFromBytes(BytesOf("abd"), right);
    EXPECT_EQ(NOERROR, left->Equals(right, same));
    EXPECT_FALSE(same);
}

TEST(UUIDTest, TestEqualsHashCodeAndClone)
{
    AutoPtr<IUUID> left = NewUUID(TIME_BASED);
    AutoPtr<IUUID> right = NewUUID(TIME_BASED);
    ASSERT_TRUE(left != nullptr && right != nullptr);

    Boolean same;
    EXPECT_EQ(NOERROR, left->Equals(right, same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, right->Equals(left, same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, left->Equals(nullptr, same));
    EXPECT_FALSE(same);
    // A UUID is never equal to an object of another type
    EXPECT_EQ(NOERROR, left->Equals(CoreUtils::Box(1), same));
    EXPECT_FALSE(same);

    Long hash, otherHash;
    EXPECT_EQ(NOERROR, left->GetHashCode(hash));
    EXPECT_EQ(1757475081LL, hash);
    EXPECT_EQ(NOERROR, right->GetHashCode(otherHash));
    EXPECT_EQ(hash, otherHash);

    // UUIDs with the same bits always have the same hash code
    AutoPtr<IUUID> other = NewUUID("38400000-8cf0-11bd-b23e-10b96e4ef00e");
    ASSERT_TRUE(other != nullptr);
    EXPECT_EQ(NOERROR, left->Equals(other, same));
    EXPECT_FALSE(same);

    AutoPtr<IUUID> clone = IUUID::Probe(CoreUtils::Clone(left, IID_IUUID));
    ASSERT_TRUE(clone != nullptr);
    EXPECT_EQ(NOERROR, clone->Equals(left, same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, clone->GetHashCode(otherHash));
    EXPECT_EQ(hash, otherHash);
    EXPECT_STREQ(TIME_BASED, TextOf(clone).string());
}

TEST(UUIDTest, TestCompareTo)
{
    AutoPtr<IUUID> smaller = NewUUID("00000000-0000-0000-0000-000000000001");
    AutoPtr<IUUID> larger = NewUUID("00000000-0000-0000-0000-000000000002");
    ASSERT_TRUE(smaller != nullptr && larger != nullptr);

    Integer result = -100;
    EXPECT_EQ(NOERROR, smaller->CompareTo(larger, result));
    EXPECT_LT(result, 0);
    EXPECT_EQ(NOERROR, larger->CompareTo(smaller, result));
    EXPECT_GT(result, 0);
    EXPECT_EQ(NOERROR, smaller->CompareTo(smaller, result));
    EXPECT_EQ(0, result);

    // The most significant bits are compared first
    AutoPtr<IUUID> biggest = NewUUID("00000000-0000-0000-0001-000000000000");
    ASSERT_TRUE(biggest != nullptr);
    EXPECT_EQ(NOERROR, biggest->CompareTo(larger, result));
    EXPECT_GT(result, 0);

    // The bits are compared as signed numbers, an UUID whose most
    // significant bit is set is smaller than any other one
    AutoPtr<IUUID> negative = NewUUID("b23e10b9-6e4e-f00d-8000-000000000000");
    ASSERT_TRUE(negative != nullptr);
    EXPECT_EQ(NOERROR, negative->CompareTo(smaller, result));
    EXPECT_LT(result, 0);

    // A UUID can only be compared with another UUID
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            smaller->CompareTo(CoreUtils::Box(1), result));

    // And nothing at all is not something to compare with: java answers a
    // NullPointerException there.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            smaller->CompareTo(nullptr, result));
}

TEST(UUIDTest, TestFieldsOfAnotherTimeBasedUUID)
{
    // The RFC 4122 example of a time based UUID
    AutoPtr<IUUID> id = NewUUID("f81d4fae-7dec-11d0-a765-00a0c91e6bf6");
    ASSERT_TRUE(id != nullptr);

    Integer version, variant;
    EXPECT_EQ(NOERROR, id->Version(version));
    EXPECT_EQ(1, version);
    EXPECT_EQ(NOERROR, id->Variant(variant));
    EXPECT_EQ(2, variant);

    Long timestamp, node;
    Integer sequence;
    EXPECT_EQ(NOERROR, id->Timestamp(timestamp));
    EXPECT_EQ(130742845922168750LL, timestamp);
    EXPECT_EQ(NOERROR, id->ClockSequence(sequence));
    EXPECT_EQ(10085, sequence);
    EXPECT_EQ(NOERROR, id->Node(node));
    EXPECT_EQ(690568981494LL, node);
}

TEST(UUIDTest, TestFieldsOfAnUUIDThatIsNotTimeBased)
{
    // The time, the clock sequence and the node are only read out of an
    // UUID that was made out of them: a name based one, or a random one,
    // does not answer for any of them.
    const char* cases[] = {
        "d41d8cd9-8f00-3204-a980-0998ecf8427e",  // name based, version 3
        "00000000-0000-4000-8000-000000000000",  // random, version 4
    };

    for (Integer i = 0;  i < 2;  i++) {
        AutoPtr<IUUID> id = NewUUID(cases[i]);
        ASSERT_TRUE(id != nullptr) << cases[i];

        Long timestamp, node;
        Integer sequence;
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, id->Timestamp(timestamp))
                << cases[i];
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, id->ClockSequence(sequence))
                << cases[i];
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, id->Node(node)) << cases[i];
    }
}

TEST(UUIDTest, TestVersionAndVariantOfEveryKind)
{
    struct {
        const char* text;
        Integer version;
        Integer variant;
    } cases[] = {
        { "00000000-0000-0000-0000-000000000000", 0, 0 },
        { "00000000-0000-1000-8000-000000000000", 1, 2 },
        { "00000000-0000-2000-c000-000000000000", 2, 6 },
        { "00000000-0000-3000-e000-000000000000", 3, 7 },
        { "00000000-0000-4000-8000-000000000000", 4, 2 },
        { "00000000-0000-5000-a000-000000000000", 5, 2 },
    };

    for (Integer i = 0;  i < 6;  i++) {
        AutoPtr<IUUID> id = NewUUID(cases[i].text);
        ASSERT_TRUE(id != nullptr) << cases[i].text;

        // What is read in is written out the very same way, in lowercase.
        EXPECT_STREQ(cases[i].text, TextOf(id).string());

        Integer version, variant;
        EXPECT_EQ(NOERROR, id->Version(version));
        EXPECT_EQ(cases[i].version, version) << cases[i].text;
        EXPECT_EQ(NOERROR, id->Variant(variant));
        EXPECT_EQ(cases[i].variant, variant) << cases[i].text;
    }
}

TEST(UUIDTest, TestTheRoundTripOfTheBoundaryValues)
{
    const char* cases[] = {
        "00000000-0000-0000-0000-000000000000",
        "00000000-0000-0000-0000-000000000001",
        "ffffffff-ffff-ffff-ffff-ffffffffffff",
        "80000000-0000-0000-0000-000000000000",
        "7fffffff-ffff-ffff-ffff-ffffffffffff",
    };

    for (Integer i = 0;  i < 5;  i++) {
        AutoPtr<IUUID> id = NewUUID(cases[i]);
        ASSERT_TRUE(id != nullptr) << cases[i];
        EXPECT_STREQ(cases[i], TextOf(id).string());

        // The string is read into the bits, and the bits are written back
        // out as the very same string.
        AutoPtr<IUUID> again = NewUUID(TextOf(id).string());
        ASSERT_TRUE(again != nullptr);
        Boolean same;
        EXPECT_EQ(NOERROR, id->Equals(again, same));
        EXPECT_TRUE(same) << cases[i];
    }

    // The halves of an UUID that is nothing at all are the same, and so is
    // the hash that is made out of them.
    AutoPtr<IUUID> zero = NewUUID("00000000-0000-0000-0000-000000000000");
    ASSERT_TRUE(zero != nullptr);
    Long hash;
    EXPECT_EQ(NOERROR, zero->GetHashCode(hash));
    EXPECT_EQ(0LL, hash);
}

TEST(UUIDTest, TestNameUUIDFromBytesOfAnEmptyName)
{
    // A name of no bytes at all is a name that an UUID is made of: the
    // digest of it is the one of nothing, and it is the same one every
    // time it is asked for.
    AutoPtr<IUUID> named;
    EXPECT_EQ(NOERROR, UUIDFactory::NameUUIDFromBytes(BytesOf(""), named));
    ASSERT_TRUE(named != nullptr);
    EXPECT_STREQ("d41d8cd9-8f00-3204-a980-0998ecf8427e", TextOf(named).string());

    AutoPtr<IUUID> again;
    EXPECT_EQ(NOERROR, UUIDFactory::NameUUIDFromBytes(BytesOf(""), again));
    ASSERT_TRUE(again != nullptr);
    Boolean same;
    EXPECT_EQ(NOERROR, named->Equals(again, same));
    EXPECT_TRUE(same);
}


//--------------------------------------------------------------------------
// Held against the java.util.UUID of Android's libcore: what every one of the
// 128 bits is written as, what every text is read as, what a name is hashed
// into, and how every pair of them stands against each other. The answers are
// printed by /home/xilong/hd8t/tmp/jprobe/U24.java on this machine, which runs
// Android's own java.util.UUID, compiled on its own from
// libcore/ojluni/src/main/java/java/util/UUID.java (it asks for nothing that
// is not in the java of the machine, so the whole class compiles as it
// stands once its package is renamed).
//--------------------------------------------------------------------------

static Array<Byte> BytesFromHex(
    /* [in] */ const char* text)
{
    Integer length = (Integer)strlen(text) / 2;
    Array<Byte> bytes(length);
    for (Integer i = 0;  i < length;  i++) {
        char pair[3] = { text[2 * i], text[2 * i + 1], '\0' };
        bytes[i] = (Byte)strtoul(pair, nullptr, 16);
    }
    return bytes;
}

/**
 * What a text is read as is what the java one reads it as. The five groups are
 * not asked to be of any width: java takes the text apart at the dashes and
 * reads each of the five pieces as a hexadecimal number, so a piece may be
 * short, or long enough to run into the one before it, and a text with a dash
 * after the last piece is read as one without it. What is refused is a text
 * that does not come apart into five pieces, or a piece that is no number at
 * all - among them a piece that is empty, one that carries a sign or the 0x of
 * its own, and one whose number is past what a Long can hold.
 */
TEST(UUIDTest, WhatATextIsReadAsIsWhatTheJavaOneReadsItAs)
{
    struct {
        const char* text;
        Boolean accepted;
        const char* written;
        Long most;
        Long least;
    }
     CASES[] = {
        { "f81d4fae-7dec-11d0-a765-00a0c91e6bf6", true, "f81d4fae-7dec-11d0-a765-00a0c91e6bf6", (Long)0xf81d4fae7dec11d0ULL, (Long)0xa76500a0c91e6bf6ULL },
        { "F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6", true, "f81d4fae-7dec-11d0-a765-00a0c91e6bf6", (Long)0xf81d4fae7dec11d0ULL, (Long)0xa76500a0c91e6bf6ULL },
        { "F81d4fAE-7deC-11d0-a765-00A0c91e6BF6", true, "f81d4fae-7dec-11d0-a765-00a0c91e6bf6", (Long)0xf81d4fae7dec11d0ULL, (Long)0xa76500a0c91e6bf6ULL },
        { "00000000-0000-1000-8000-000000000000", true, "00000000-0000-1000-8000-000000000000", (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL },
        { "00000000-0000-0000-0000-000000000000", true, "00000000-0000-0000-0000-000000000000", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "ffffffff-ffff-ffff-ffff-ffffffffffff", true, "ffffffff-ffff-ffff-ffff-ffffffffffff", (Long)0xffffffffffffffffULL, (Long)0xffffffffffffffffULL },
        { "38400000-8cf0-11bd-b23e-10b96e4ef00d", true, "38400000-8cf0-11bd-b23e-10b96e4ef00d", (Long)0x384000008cf011bdULL, (Long)0xb23e10b96e4ef00dULL },
        { "0-0-0-0-0", true, "00000000-0000-0000-0000-000000000000", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "1-2-3-4-5", true, "00000001-0002-0003-0004-000000000005", (Long)0x0000000100020003ULL, (Long)0x0004000000000005ULL },
        { "0-0-0-0-0-", true, "00000000-0000-0000-0000-000000000000", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "38400000-8cf0-11bd-b23e-10b96e4ef00d0", true, "38400000-8cf0-11bd-b23f-0b96e4ef00d0", (Long)0x384000008cf011bdULL, (Long)0xb23f0b96e4ef00d0ULL },
        { "38400000-8cf0-11bd-b23e-10b96e4ef00", true, "38400000-8cf0-11bd-b23e-010b96e4ef00", (Long)0x384000008cf011bdULL, (Long)0xb23e010b96e4ef00ULL },
        { "384000008-cf0-11bd-b23e-10b96e4ef00d", true, "84000008-0cf0-11bd-b23e-10b96e4ef00d", (Long)0x840000080cf011bdULL, (Long)0xb23e10b96e4ef00dULL },
        { "ffffffff-ffff-ffff-ffff-fffffffffffff", true, "ffffffff-ffff-ffff-ffff-ffffffffffff", (Long)0xffffffffffffffffULL, (Long)0xffffffffffffffffULL },
        { "", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "0-0-0-0-", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "-0-0-0-0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "-0-0-0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "-0-0-0-", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "0--0-0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "0-0--0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "0-0-0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "0-0-0-0-0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "f81d4fae_7dec-11d0-a765-00a0c91e6bf6", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "f81d4fae-7dec_11d0-a765-00a0c91e6bf6", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "f81d4fae-7dec-11d0_a765-00a0c91e6bf6", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "f81d4fae-7dec-11d0-a765_00a0c91e6bf6", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "38400000+8cf0+11bd+b23e+10b96e4ef00d", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "38400000-8cf0-11bd-b23e-10b96e4ef00g", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "38400000-8cf0-11bd-b23e-10b96e4ef00 ", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { " 38400000-8cf0-11bd-b23e-10b96e4ef00d", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "ffffffffffffffff-0-0-0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "+1-0-0-0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "0x1-0-0-0-0", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "0-0-0-0-0 ", false, "", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
        { "00000000-0000-0000-0000-00000000000\xef\xbc\x90", true, "00000000-0000-0000-0000-000000000000", (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL },
    };

    for (const auto& c : CASES) {
        AutoPtr<IUUID> id;
        ECode ec = UUIDFactory::FromString(String(c.text), id);
        if (c.accepted) {
            ASSERT_EQ(NOERROR, ec) << c.text;
            ASSERT_TRUE(id != nullptr) << c.text;
            EXPECT_STREQ(c.written, TextOf(id).string()) << c.text;

            Long most, least;
            ASSERT_EQ(NOERROR, id->GetMostSignificantBits(most));
            ASSERT_EQ(NOERROR, id->GetLeastSignificantBits(least));
            EXPECT_EQ(c.most, most) << c.text;
            EXPECT_EQ(c.least, least) << c.text;
        }
        else {
            EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec) << c.text;
        }
    }

    // A text that is not there at all is no text to be read: java answers
    // NullPointerException for it, and this one says the same thing in the
    // way of this library
    AutoPtr<IUUID> noText;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, UUIDFactory::FromString(String(), noText));
}

/**
 * The number a name is made into is the one the java one makes of it: the MD5
 * of the name with its version and its layout written over it, which is a kind
 * 3 UUID of the Leach-Salz layout every time. The names are written here as the
 * bytes they are, so that a name of one byte, one of no bytes at all and one
 * long enough to run over more than one block of the digest are all asked for.
 */
TEST(UUIDTest, TheNumberMadeOfANameIsTheOneTheJavaOneMakes)
{
    struct {
        const char* name;
        const char* written;
        Integer version;
        Integer variant;
        Long most;
        Long least;
    }
     CASES[] = {
        { "", "d41d8cd9-8f00-3204-a980-0998ecf8427e", 3, 2, (Long)0xd41d8cd98f003204ULL, (Long)0xa9800998ecf8427eULL },
        { "61", "0cc175b9-c0f1-36a8-b1c3-99e269772661", 3, 2, (Long)0x0cc175b9c0f136a8ULL, (Long)0xb1c399e269772661ULL },
        { "616263", "90015098-3cd2-3fb0-9696-3f7d28e17f72", 3, 2, (Long)0x900150983cd23fb0ULL, (Long)0x96963f7d28e17f72ULL },
        { "6d65737361676520646967657374", "f96b697d-7cb7-338d-925a-2f31aaf161d0", 3, 2, (Long)0xf96b697d7cb7338dULL, (Long)0x925a2f31aaf161d0ULL },
        { "6162636465666768696a6b6c6d6e6f707172737475767778797a", "c3fcd3d7-6192-3400-bdfb-496cca67e13b", 3, 2, (Long)0xc3fcd3d761923400ULL, (Long)0xbdfb496cca67e13bULL },
        { "4142434445464748494a4b4c4d4e4f505152535455565758595a6162636465666768696a6b6c6d6e6f707172737475767778797a30313233343536373839", "d174ab98-d277-39f5-a561-1c2c9f419d9f", 3, 2, (Long)0xd174ab98d27739f5ULL, (Long)0xa5611c2c9f419d9fULL },
        { "31323334353637383930313233343536373839303132333435363738393031323334353637383930313233343536373839303132333435363738393031323334353637383930", "689de1e3-96ad-3c08-9ae2-b9aaffd6faf7", 3, 2, (Long)0x689de1e396ad3c08ULL, (Long)0x9ae2b9aaffd6faf7ULL },
        { "e4b8ade69687", "a7bac223-9fcd-3b3a-8679-03d8077c4a07", 3, 2, (Long)0xa7bac2239fcd3b3aULL, (Long)0x867903d8077c4a07ULL },
        { "6ba7b8119dad11d180b400c04fd430c8", "14cdb9b4-de01-3faa-aff5-65bc2f771745", 3, 2, (Long)0x14cdb9b4de013faaULL, (Long)0xaff565bc2f771745ULL },
        { "00", "93b885ad-fe0d-3089-8df6-34904fd59f71", 3, 2, (Long)0x93b885adfe0d3089ULL, (Long)0x8df634904fd59f71ULL },
        { "ff", "00594fd4-f42b-343f-81ca-0427a0576295", 3, 2, (Long)0x00594fd4f42b343fULL, (Long)0x81ca0427a0576295ULL },
        { "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f2021", "e5a84989-7d9c-30b2-9b28-6c1f0bfb50e3", 3, 2, (Long)0xe5a849897d9c30b2ULL, (Long)0x9b286c1f0bfb50e3ULL },
    };

    for (const auto& c : CASES) {
        AutoPtr<IUUID> named;
        ASSERT_EQ(NOERROR, UUIDFactory::NameUUIDFromBytes(
                BytesFromHex(c.name), named)) << c.name;
        ASSERT_TRUE(named != nullptr) << c.name;
        EXPECT_STREQ(c.written, TextOf(named).string()) << c.name;

        Integer version, variant;
        ASSERT_EQ(NOERROR, named->Version(version));
        ASSERT_EQ(NOERROR, named->Variant(variant));
        EXPECT_EQ(c.version, version) << c.name;
        EXPECT_EQ(c.variant, variant) << c.name;

        Long most, least;
        ASSERT_EQ(NOERROR, named->GetMostSignificantBits(most));
        ASSERT_EQ(NOERROR, named->GetLeastSignificantBits(least));
        EXPECT_EQ(c.most, most) << c.name;
        EXPECT_EQ(c.least, least) << c.name;
    }
}

/**
 * The fields that are only there for a time based number: the moment, the
 * clock sequence and the node, out of the halves they are cut from. A number
 * of any other kind has no such fields and says so instead of answering.
 */
TEST(UUIDTest, WhatEveryNumberHoldsOfTheMomentItWasMade)
{
    struct {
        Long most;
        Long least;
        Long timestamp;
        Integer sequence;
        Long node;
        Boolean timeBased;
    }
     CASES[] = {
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, 0, (Long)0x0000000000000000ULL, true },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000000000ULL, 4095, (Long)0x0000000000000000ULL, true },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000000000ULL, 16383, (Long)0x0000000000000000ULL, true },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000000000ULL, 0, (Long)0x0000ffffffffffffULL, true },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0333555577777777ULL, 0, (Long)0x0000000000000000ULL, true },
        { (Long)0xf81d4fae7dec11d0ULL, (Long)0xa76500a0c91e6bf6ULL, (Long)0x01d07decf81d4faeULL, 10085, (Long)0x000000a0c91e6bf6ULL, true },
        { (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x8000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0xffffffffffffffffULL, (Long)0xffffffffffffffffULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x1000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x3000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x7000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x9000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0xa000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0xb000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0xc000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0xd000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0xe000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0xf000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x4000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x000000000000f000ULL, (Long)0x8000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x000000000000e000ULL, (Long)0x8000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xffffffffffffffffULL, (Long)0x0000000000000000ULL, 16383, (Long)0x0000ffffffffffffULL, true },
        { (Long)0xffffffffffffffffULL, (Long)0x0000000000000000ULL, (Long)0ULL, -1, (Long)0ULL, false },
    };

    for (const auto& c : CASES) {
        AutoPtr<IUUID> id;
        ASSERT_EQ(NOERROR, CUUID::New(c.most, c.least, IID_IUUID, (IInterface**)&id));

        Long timestamp, node;
        Integer sequence;
        ECode ec = id->Timestamp(timestamp);
        if (c.timeBased) {
            ASSERT_EQ(NOERROR, ec);
            EXPECT_EQ(c.timestamp, timestamp);
            ASSERT_EQ(NOERROR, id->ClockSequence(sequence));
            EXPECT_EQ(c.sequence, sequence);
            ASSERT_EQ(NOERROR, id->Node(node));
            EXPECT_EQ(c.node, node);
        }
        else {
            // Not a time based UUID: the fields are not answered at all, and
            // that is said by the answer and not by a number that means
            // nothing
            EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, ec);
            EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, id->ClockSequence(sequence));
            EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, id->Node(node));
        }
    }
}

/**
 * Every number is written as the thirty six characters the java one writes it
 * as: eight, four, four, four and twelve hexadecimal digits in lower case,
 * each group no wider than it is given to be.
 */
TEST(UUIDTest, TheTextOfEveryNumberOfEveryKind)
{
    struct {
        Long most;
        Long least;
        const char* written;
    }
     CASES[] = {
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, "00000000-0000-0000-0000-000000000000" },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, "00000000-0000-0001-0000-000000000001" },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, "00000000-0000-1000-8000-000000000000" },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, "00000000-0000-2000-8000-000000000000" },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, "00000000-0000-3000-8000-000000000000" },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, "00000000-0000-4000-8000-000000000000" },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, "00000000-0000-5000-8000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, "00000000-0000-0000-8000-000000000000" },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, "00000000-0000-1000-8fff-000000000000" },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, "00000000-0000-1000-bfff-000000000000" },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, "00000000-0000-1000-8000-ffffffffffff" },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, "77777777-5555-1333-8000-000000000000" },
        { (Long)0xf81d4fae7dec11d0ULL, (Long)0xa76500a0c91e6bf6ULL, "f81d4fae-7dec-11d0-a765-00a0c91e6bf6" },
        { (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, "80000000-0000-0000-0000-000000000000" },
        { (Long)0x8000000000000000ULL, (Long)0x8000000000000000ULL, "80000000-0000-0000-8000-000000000000" },
        { (Long)0xffffffffffffffffULL, (Long)0xffffffffffffffffULL, "ffffffff-ffff-ffff-ffff-ffffffffffff" },
        { (Long)0x0000000000000000ULL, (Long)0x1000000000000000ULL, "00000000-0000-0000-1000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0x3000000000000000ULL, "00000000-0000-0000-3000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0x7000000000000000ULL, "00000000-0000-0000-7000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0x9000000000000000ULL, "00000000-0000-0000-9000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0xa000000000000000ULL, "00000000-0000-0000-a000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0xb000000000000000ULL, "00000000-0000-0000-b000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0xc000000000000000ULL, "00000000-0000-0000-c000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0xd000000000000000ULL, "00000000-0000-0000-d000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0xe000000000000000ULL, "00000000-0000-0000-e000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0xf000000000000000ULL, "00000000-0000-0000-f000-000000000000" },
        { (Long)0x0000000000000000ULL, (Long)0x4000000000000000ULL, "00000000-0000-0000-4000-000000000000" },
        { (Long)0x000000000000f000ULL, (Long)0x8000000000000000ULL, "00000000-0000-f000-8000-000000000000" },
        { (Long)0x000000000000e000ULL, (Long)0x8000000000000000ULL, "00000000-0000-e000-8000-000000000000" },
        { (Long)0x0000000000001000ULL, (Long)0xffffffffffffffffULL, "00000000-0000-1000-ffff-ffffffffffff" },
        { (Long)0xffffffffffffffffULL, (Long)0x0000000000000000ULL, "ffffffff-ffff-ffff-0000-000000000000" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IUUID> id;
        ASSERT_EQ(NOERROR, CUUID::New(c.most, c.least, IID_IUUID, (IInterface**)&id));
        EXPECT_STREQ(c.written, TextOf(id).string());

        // What is written is read back as the very same number
        AutoPtr<IUUID> read;
        ASSERT_EQ(NOERROR, UUIDFactory::FromString(TextOf(id), read));
        Boolean same;
        ASSERT_EQ(NOERROR, id->Equals(read, same));
        EXPECT_TRUE(same);
    }
}

/**
 * The number of every number is the one the java one answers: the two halves
 * folded into each other, wrapped the way a java int wraps, so that it is a
 * negative number as often as it is not.
 */
TEST(UUIDTest, TheNumberOfEveryNumberIsTheOneTheJavaOneAnswers)
{
    struct {
        Long most;
        Long least;
        Long hash;
    }
     CASES[] = {
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 0 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 0 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, -2147479552 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, -2147475456 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -2147471360 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -2147467264 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -2147463168 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, -2147483648 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, -1879109632 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, -1073803264 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 2147422208 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1574804412 },
        { (Long)0xf81d4fae7dec11d0ULL, (Long)0xa76500a0c91e6bf6ULL, -343263960 },
        { (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, -2147483648 },
        { (Long)0x8000000000000000ULL, (Long)0x8000000000000000ULL, 0 },
        { (Long)0xffffffffffffffffULL, (Long)0xffffffffffffffffULL, 0 },
        { (Long)0x0000000000000000ULL, (Long)0x1000000000000000ULL, 268435456 },
        { (Long)0x0000000000000000ULL, (Long)0x3000000000000000ULL, 805306368 },
        { (Long)0x0000000000000000ULL, (Long)0x7000000000000000ULL, 1879048192 },
        { (Long)0x0000000000000000ULL, (Long)0x9000000000000000ULL, -1879048192 },
        { (Long)0x0000000000000000ULL, (Long)0xa000000000000000ULL, -1610612736 },
        { (Long)0x0000000000000000ULL, (Long)0xb000000000000000ULL, -1342177280 },
        { (Long)0x0000000000000000ULL, (Long)0xc000000000000000ULL, -1073741824 },
        { (Long)0x0000000000000000ULL, (Long)0xd000000000000000ULL, -805306368 },
        { (Long)0x0000000000000000ULL, (Long)0xe000000000000000ULL, -536870912 },
        { (Long)0x0000000000000000ULL, (Long)0xf000000000000000ULL, -268435456 },
        { (Long)0x0000000000000000ULL, (Long)0x4000000000000000ULL, 1073741824 },
        { (Long)0x000000000000f000ULL, (Long)0x8000000000000000ULL, -2147422208 },
        { (Long)0x000000000000e000ULL, (Long)0x8000000000000000ULL, -2147426304 },
        { (Long)0x0000000000001000ULL, (Long)0xffffffffffffffffULL, 4096 },
        { (Long)0xffffffffffffffffULL, (Long)0x0000000000000000ULL, 0 },
    };

    for (const auto& c : CASES) {
        AutoPtr<IUUID> id;
        ASSERT_EQ(NOERROR, CUUID::New(c.most, c.least, IID_IUUID, (IInterface**)&id));

        Long hash = 0;
        ASSERT_EQ(NOERROR, IObject::Probe(id)->GetHashCode(hash));
        EXPECT_EQ(c.hash, hash);
    }
}

/**
 * How every one of these numbers stands against every other one: the most
 * significant half is asked first and the least significant one only when the
 * first is a tie, both of them compared as numbers that may be negative.
 */
TEST(UUIDTest, TheOrderOfEveryPairOfNumbers)
{
    struct {
        Long most;
        Long least;
        Long otherMost;
        Long otherLeast;
        Integer order;
    }
     CASES[] = {
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 0 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 0 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, -1 },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 0 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, 0 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, 1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, 1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 1 },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, 0 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, 1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, 1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 1 },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, 0 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 1 },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, 0 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 1 },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 0 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, -1 },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, 0 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, 0 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, -1 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 0 },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, -1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, 1 },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, 0 },
    };

    for (const auto& c : CASES) {
        AutoPtr<IUUID> id;
        ASSERT_EQ(NOERROR, CUUID::New(c.most, c.least, IID_IUUID, (IInterface**)&id));
        AutoPtr<IUUID> other;
        ASSERT_EQ(NOERROR, CUUID::New(c.otherMost, c.otherLeast,
                IID_IUUID, (IInterface**)&other));

        Integer order = 0;
        ASSERT_EQ(NOERROR, id->CompareTo(other, order));
        EXPECT_EQ(c.order, order);
    }
}

/**
 * Two numbers are the same number only when both of their halves are, and a
 * number is never the same as what is no number at all.
 */
TEST(UUIDTest, WhichOfTheseNumbersAreTheSameNumber)
{
    struct {
        Long most;
        Long least;
        Long otherMost;
        Long otherLeast;
        Boolean same;
    }
     CASES[] = {
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, true },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, true },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, true },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, true },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, true },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, true },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, true },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, true },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, true },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, true },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, true },
        { (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x0000000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000001ULL, (Long)0x0000000000000001ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000002000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000003000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000004000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000005000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000000000ULL, (Long)0x8000000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8fff000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0xbfff000000000000ULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x0000000000001000ULL, (Long)0x8000ffffffffffffULL, false },
        { (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, (Long)0x7777777755551333ULL, (Long)0x8000000000000000ULL, true },
    };

    for (const auto& c : CASES) {
        AutoPtr<IUUID> id;
        ASSERT_EQ(NOERROR, CUUID::New(c.most, c.least, IID_IUUID, (IInterface**)&id));
        AutoPtr<IUUID> other;
        ASSERT_EQ(NOERROR, CUUID::New(c.otherMost, c.otherLeast,
                IID_IUUID, (IInterface**)&other));

        Boolean same = false;
        ASSERT_EQ(NOERROR, IObject::Probe(id)->Equals(other, same));
        EXPECT_EQ(c.same, same);
    }

    AutoPtr<IUUID> id;
    ASSERT_EQ(NOERROR, CUUID::New((Long)0ULL, (Long)0ULL, IID_IUUID, (IInterface**)&id));

    Boolean same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(id)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    AutoPtr<IInterface> text = CoreUtils::Box(String("NOT A UUID"));
    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(id)->Equals(text, same));
    EXPECT_FALSE(same);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
