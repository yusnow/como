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
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using como::core::CoreUtils;
using como::util::CUUID;
using como::util::IUUID;
using como::util::IID_IUUID;
using como::util::UUIDFactory;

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

    // java.util.UUID requires the five groups to be exactly the 36 character
    // long form, the dashes are not optional
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString("", id));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString("1-1-1-1-1", id));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString(
            "38400000-8cf0-11bd-b23e-10b96e4ef00", id));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString(
            "38400000-8cf0-11bd-b23e-10b96e4ef00d0", id));

    // The dashes have to be at the 8-4-4-4-12 boundaries
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, UUIDFactory::FromString(
            "384000008-cf0-11bd-b23e-10b96e4ef00d", id));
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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
