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

// CInetAddress carries what it is built from and nothing more: it neither
// looks a name up nor asks whether the bytes and the family it is given go
// together, so the tests check that what goes in comes back out again.
#include "como.net.CInetAddress.h"
#include "como.net.IInetAddress.h"
#include "como.net.IInetSocketAddress.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::net::CInetAddress;
using como::net::IID_IInetAddress;
using como::net::IID_IInetSocketAddress;
using como::net::IInetAddress;

/* The numbers of the two families of addresses, as the headers of the
 * platform spell them. */
static const Integer INET_FAMILY = 2;
static const Integer INET6_FAMILY = 10;

/** Builds the bytes of an address, a byte being a signed value here. */
static Array<Byte> NewBytes(
    /* [in] */ const Array<Integer>& octets)
{
    Array<Byte> bytes(octets.GetLength());
    for (Long i = 0; i < octets.GetLength(); i++) {
        bytes.Set(i, (Byte)octets[i]);
    }
    return bytes;
}

static AutoPtr<IInetAddress> NewInetAddress(
    /* [in] */ const Array<Byte>& address,
    /* [in] */ Integer family,
    /* [in] */ const String& hostName)
{
    AutoPtr<IInetAddress> inetAddress;
    EXPECT_EQ(NOERROR, CInetAddress::New(
            address, family, hostName, IID_IInetAddress,
            (IInterface**)&inetAddress));
    return inetAddress;
}

TEST(InetAddressTest, ConstructorKeepsTheFourByteAddress)
{
    Array<Byte> address = NewBytes({ 127, 0, 0, 1 });
    AutoPtr<IInetAddress> inetAddress = NewInetAddress(
            address, INET_FAMILY, String("localhost"));
    ASSERT_TRUE(inetAddress != nullptr);

    Array<Byte> actual;
    ASSERT_EQ(NOERROR, inetAddress->GetAddress(actual));
    ASSERT_EQ(4, actual.GetLength());
    EXPECT_EQ(127, actual[0]);
    EXPECT_EQ(0, actual[1]);
    EXPECT_EQ(0, actual[2]);
    EXPECT_EQ(1, actual[3]);

    Integer family = -1;
    ASSERT_EQ(NOERROR, inetAddress->GetFamily(family));
    EXPECT_EQ(INET_FAMILY, family);

    String hostName;
    ASSERT_EQ(NOERROR, inetAddress->GetHostName(hostName));
    EXPECT_STREQ("localhost", hostName.string());
}

TEST(InetAddressTest, ConstructorKeepsTheSixteenByteAddress)
{
    Array<Byte> address = NewBytes({ 0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0,
                                     0, 0, 0, 0, 0, 0, 0, 0x01 });
    AutoPtr<IInetAddress> inetAddress = NewInetAddress(
            address, INET6_FAMILY, String("ip6-localhost"));
    ASSERT_TRUE(inetAddress != nullptr);

    Array<Byte> actual;
    ASSERT_EQ(NOERROR, inetAddress->GetAddress(actual));
    ASSERT_EQ(16, actual.GetLength());
    for (Long i = 0; i < 16; i++) {
        EXPECT_EQ(address[i], actual[i]) << "byte " << i;
    }

    Integer family = -1;
    ASSERT_EQ(NOERROR, inetAddress->GetFamily(family));
    EXPECT_EQ(INET6_FAMILY, family);

    String hostName;
    ASSERT_EQ(NOERROR, inetAddress->GetHostName(hostName));
    EXPECT_STREQ("ip6-localhost", hostName.string());
}

TEST(InetAddressTest, ConstructorKeepsTheFamilyAsItIsGiven)
{
    // The coclass takes the family on faith: it neither knows which numbers
    // are in use nor looks at the length of the bytes to find out
    static const Integer families[] = { 0, 1, INET_FAMILY, INET6_FAMILY, 99 };

    Array<Byte> address = NewBytes({ 10, 0, 0, 1 });
    Integer count = sizeof(families) / sizeof(families[0]);
    for (Integer i = 0; i < count; i++) {
        AutoPtr<IInetAddress> inetAddress = NewInetAddress(
                address, families[i], String("host"));
        ASSERT_TRUE(inetAddress != nullptr) << "family: " << families[i];

        Integer family = -1;
        ASSERT_EQ(NOERROR, inetAddress->GetFamily(family))
                << "family: " << families[i];
        EXPECT_EQ(families[i], family);
    }
}

TEST(InetAddressTest, HostNameIsKeptAsItIsGiven)
{
    Array<Byte> address = NewBytes({ 192, 168, 0, 1 });
    String hostName;

    AutoPtr<IInetAddress> named = NewInetAddress(
            address, INET_FAMILY, String("www.google.com"));
    ASSERT_TRUE(named != nullptr);
    ASSERT_EQ(NOERROR, named->GetHostName(hostName));
    EXPECT_STREQ("www.google.com", hostName.string());

    // A name that is not known is handed over as the empty string when it was
    // given as such, and as a null handle when it was given as one
    AutoPtr<IInetAddress> empty = NewInetAddress(
            address, INET_FAMILY, String(""));
    ASSERT_TRUE(empty != nullptr);
    ASSERT_EQ(NOERROR, empty->GetHostName(hostName));
    EXPECT_FALSE(hostName.IsNull());
    EXPECT_STREQ("", hostName.string());

    AutoPtr<IInetAddress> unknown = NewInetAddress(
            address, INET_FAMILY, String());
    ASSERT_TRUE(unknown != nullptr);
    ASSERT_EQ(NOERROR, unknown->GetHostName(hostName));
    EXPECT_TRUE(hostName.IsNull());

    // A name that carries characters beyond the plain latin ones
    AutoPtr<IInetAddress> utf8 = NewInetAddress(
            address, INET_FAMILY, String("\xE4\xB8\xAD\xE6\x96\x87.example"));
    ASSERT_TRUE(utf8 != nullptr);
    ASSERT_EQ(NOERROR, utf8->GetHostName(hostName));
    EXPECT_STREQ("\xE4\xB8\xAD\xE6\x96\x87.example", hostName.string());
}

TEST(InetAddressTest, AddressWithoutBytesIsAllowed)
{
    // No bytes at all: a handle that is null comes back
    AutoPtr<IInetAddress> noAddress = NewInetAddress(
            Array<Byte>(), INET_FAMILY, String("host"));
    ASSERT_TRUE(noAddress != nullptr);

    Array<Byte> actual = NewBytes({ 0 });
    ASSERT_EQ(NOERROR, noAddress->GetAddress(actual));
    EXPECT_TRUE(actual.IsNull());

    // An array that is there but carries no byte is told apart from a missing
    // one: it is not null, it is empty
    AutoPtr<IInetAddress> emptyAddress = NewInetAddress(
            Array<Byte>(0), INET_FAMILY, String("host"));
    ASSERT_TRUE(emptyAddress != nullptr);

    actual = NewBytes({ 0 });
    ASSERT_EQ(NOERROR, emptyAddress->GetAddress(actual));
    EXPECT_FALSE(actual.IsNull());
    EXPECT_EQ(0, actual.GetLength());
}

TEST(InetAddressTest, ReadingDoesNotChangeAnything)
{
    Array<Byte> address = NewBytes({ 172, 16, 254, 1 });
    AutoPtr<IInetAddress> inetAddress = NewInetAddress(
            address, INET_FAMILY, String("host"));
    ASSERT_TRUE(inetAddress != nullptr);

    for (Integer i = 0; i < 2; i++) {
        Array<Byte> actual;
        Integer family = -1;
        String hostName;
        ASSERT_EQ(NOERROR, inetAddress->GetAddress(actual));
        ASSERT_EQ(NOERROR, inetAddress->GetFamily(family));
        ASSERT_EQ(NOERROR, inetAddress->GetHostName(hostName));

        ASSERT_EQ(4, actual.GetLength());
        for (Long j = 0; j < 4; j++) {
            EXPECT_EQ(address[j], actual[j]) << "byte " << j;
        }
        EXPECT_EQ(INET_FAMILY, family);
        EXPECT_STREQ("host", hostName.string());
    }
}

TEST(InetAddressTest, ObjectsAreIndependent)
{
    Array<Byte> firstBytes = NewBytes({ 10, 0, 0, 1 });
    Array<Byte> secondBytes = NewBytes({ 10, 0, 0, 2 });

    AutoPtr<IInetAddress> first = NewInetAddress(
            firstBytes, INET_FAMILY, String("first"));
    AutoPtr<IInetAddress> second = NewInetAddress(
            secondBytes, INET6_FAMILY, String("second"));
    ASSERT_TRUE(first != nullptr && second != nullptr);

    Array<Byte> actual;
    Integer family = -1;
    String hostName;

    ASSERT_EQ(NOERROR, first->GetAddress(actual));
    EXPECT_EQ(1, actual[3]);
    ASSERT_EQ(NOERROR, first->GetFamily(family));
    EXPECT_EQ(INET_FAMILY, family);
    ASSERT_EQ(NOERROR, first->GetHostName(hostName));
    EXPECT_STREQ("first", hostName.string());

    actual = NewBytes({ 0 });
    ASSERT_EQ(NOERROR, second->GetAddress(actual));
    EXPECT_EQ(2, actual[3]);
    ASSERT_EQ(NOERROR, second->GetFamily(family));
    EXPECT_EQ(INET6_FAMILY, family);
    ASSERT_EQ(NOERROR, second->GetHostName(hostName));
    EXPECT_STREQ("second", hostName.string());
}

/**
 * Two addresses name the same machine when their bytes agree, whatever object
 * carries them and whatever name they were looked up under, which is what
 * java.lang.InetAddress says of them; the hash is the address packed into an
 * int the way java packs it.
 */
TEST(InetAddressTest, EqualsAndGetHashCode)
{
    AutoPtr<IInetAddress> ten = NewInetAddress(
            NewBytes({ 10, 0, 0, 1 }), INET_FAMILY, String("host"));
    AutoPtr<IInetAddress> sameTen = NewInetAddress(
            NewBytes({ 10, 0, 0, 1 }), INET_FAMILY, String("another name"));
    AutoPtr<IInetAddress> anotherTen = NewInetAddress(
            NewBytes({ 10, 0, 0, 2 }), INET_FAMILY, String("host"));
    ASSERT_TRUE(ten != nullptr && sameTen != nullptr && anotherTen != nullptr);

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(ten)->Equals(ten, same));
    EXPECT_TRUE(same);

    // the name is no part of the address
    same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(ten)->Equals(sameTen, same));
    EXPECT_TRUE(same) << "the same four bytes are the same address";

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(ten)->Equals(anotherTen, same));
    EXPECT_FALSE(same);

    /* the same four bytes in another family are another address: one is of
       the machines of an IPv4 network and the other is not */
    AutoPtr<IInetAddress> inSix = NewInetAddress(
            NewBytes({ 10, 0, 0, 1 }), INET6_FAMILY, String("host"));
    ASSERT_TRUE(inSix != nullptr);
    same = true;
    EXPECT_EQ(NOERROR, IObject::Probe(ten)->Equals(inSix, same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(ten)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    EXPECT_TRUE(Object::Equals(ten, sameTen));
    EXPECT_FALSE(Object::Equals(ten, anotherTen));

    /*
     * The hash of an address is its bytes packed into an int, the first at the
     * top of it: what java answers for these three, and 1 for the sixteen
     * bytes of ::1.
     */
    Long hash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(ten)->GetHashCode(hash));
    EXPECT_EQ(167772161LL, hash) << "10.0.0.1 is 0x0a000001";

    AutoPtr<IInetAddress> loopback = NewInetAddress(
            NewBytes({ 127, 0, 0, 1 }), INET_FAMILY, String("localhost"));
    ASSERT_EQ(NOERROR, IObject::Probe(loopback)->GetHashCode(hash));
    EXPECT_EQ(2130706433LL, hash) << "127.0.0.1 is 0x7f000001";

    AutoPtr<IInetAddress> allOnes = NewInetAddress(
            NewBytes({ 255, 255, 255, 255 }), INET_FAMILY, String());
    ASSERT_EQ(NOERROR, IObject::Probe(allOnes)->GetHashCode(hash));
    EXPECT_EQ(-1LL, hash) << "the int java makes of it overflows to -1";

    Array<Byte> six(16);
    six[15] = 1;
    AutoPtr<IInetAddress> loopback6 = NewInetAddress(six, INET6_FAMILY, String("::1"));
    ASSERT_EQ(NOERROR, IObject::Probe(loopback6)->GetHashCode(hash));
    EXPECT_EQ(1LL, hash) << "the last four bytes are what an int keeps of it";

    // and two of the same are one
    ASSERT_EQ(NOERROR, IObject::Probe(loopback6)->GetHashCode(hash));
    Long again = 0;
    AutoPtr<IInetAddress> alsoSix = NewInetAddress(six, INET6_FAMILY, String());
    ASSERT_EQ(NOERROR, IObject::Probe(alsoSix)->GetHashCode(again));
    EXPECT_EQ(hash, again);
}

TEST(InetAddressTest, InterfacesAreProbeable)
{
    Array<Byte> address = NewBytes({ 10, 0, 0, 1 });
    AutoPtr<IInetAddress> inetAddress = NewInetAddress(
            address, INET_FAMILY, String("host"));
    ASSERT_TRUE(inetAddress != nullptr);

    EXPECT_TRUE(IInetAddress::Probe(inetAddress) != nullptr);
    EXPECT_TRUE(inetAddress->Probe(IID_IInetAddress) != nullptr);
    // The end of a socket is a contract of its own, an address has no say in it
    EXPECT_TRUE(inetAddress->Probe(IID_IInetSocketAddress) == nullptr);
    EXPECT_TRUE(IInetAddress::Probe(nullptr) == nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(inetAddress)->ToString(desc));
    EXPECT_FALSE(desc.IsNull());
    EXPECT_FALSE(desc.IsEmpty());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * What java answers as the number an address is filed under, taken from a JDK
 * run: the four bytes of it packed with the first at the top, and - for an
 * address of sixteen bytes - the four groups of four added together rather
 * than the last group taken alone.
 */
TEST(InetAddressTest, WhatJavaAnswersAsTheNumberAnAddressIsFiledUnder)
{
    struct {
        const char* name;
        Byte bytes[16];
        Integer length;
        Long hash;
    }
    CASES[] = {
        { "127.0.0.1", { 127, 0, 0, 1 }, 4, 2130706433L },
        { "255.255.255.255", { (Byte)255, (Byte)255, (Byte)255, (Byte)255 }, 4, -1L },
        { "128.0.0.1", { (Byte)128, 0, 0, 1 }, 4, -2147483647L },
        { "::1", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, 16, 1L },
        { "1:0:0:0:2:0:0:0:3:0:0:0:4:0:0:0", { 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0 }, 16, 167772160L },
        { "0102:0304:0506:0708:090a:0b0c:0d0e:0f10",
          { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 }, 16, 471868456L }
    };

    for (Integer i = 0; i < (Integer)(sizeof(CASES) / sizeof(CASES[0])); i++) {
        Array<Byte> address(CASES[i].length);
        for (Integer k = 0; k < CASES[i].length; k++) {
            address.Set(k, CASES[i].bytes[k]);
        }

        AutoPtr<IInetAddress> made;
        ECode ec = CInetAddress::New(address, CASES[i].length == 4 ? 4 : 6,
                String(CASES[i].name), IID_IInetAddress, (IInterface**)&made);
        ASSERT_EQ(NOERROR, ec) << CASES[i].name;
        ASSERT_TRUE(made != nullptr) << CASES[i].name;

        Long hash = 0;
        ASSERT_EQ(NOERROR, IObject::Probe(made)->GetHashCode(hash)) << CASES[i].name;
        EXPECT_EQ(CASES[i].hash, hash) << CASES[i].name;
    }
}

