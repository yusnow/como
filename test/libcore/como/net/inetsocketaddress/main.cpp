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

// One end of a socket is the name of a machine together with the number of a
// door on it. The coclass keeps both and hands them back, the name of the
// machine being the one the address carries.
#include "como.net.CInetAddress.h"
#include "como.net.CInetSocketAddress.h"
#include "como.net.IInetAddress.h"
#include "como.net.IInetSocketAddress.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::net::CInetAddress;
using como::net::CInetSocketAddress;
using como::net::IID_IInetAddress;
using como::net::IID_IInetSocketAddress;
using como::net::IInetAddress;
using como::net::IInetSocketAddress;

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
    /* [in] */ const String& hostName)
{
    AutoPtr<IInetAddress> inetAddress;
    EXPECT_EQ(NOERROR, CInetAddress::New(
            address, 2, hostName, IID_IInetAddress, (IInterface**)&inetAddress));
    return inetAddress;
}

static AutoPtr<IInetSocketAddress> NewSocketAddress(
    /* [in] */ IInetAddress* address,
    /* [in] */ Integer port)
{
    AutoPtr<IInetSocketAddress> socketAddress;
    EXPECT_EQ(NOERROR, CInetSocketAddress::New(
            address, port, IID_IInetSocketAddress, (IInterface**)&socketAddress));
    return socketAddress;
}

TEST(InetSocketAddressTest, ConstructorKeepsTheAddressAndThePort)
{
    AutoPtr<IInetAddress> address = NewInetAddress(
            NewBytes({ 127, 0, 0, 1 }), String("localhost"));
    ASSERT_TRUE(address != nullptr);

    AutoPtr<IInetSocketAddress> socketAddress = NewSocketAddress(address, 80);
    ASSERT_TRUE(socketAddress != nullptr);

    // The very same address object comes back
    AutoPtr<IInetAddress> actual;
    ASSERT_EQ(NOERROR, socketAddress->GetAddress(actual));
    EXPECT_TRUE(actual.Get() == address.Get());

    Integer port = -1;
    ASSERT_EQ(NOERROR, socketAddress->GetPort(port));
    EXPECT_EQ(80, port);

    String hostName;
    ASSERT_EQ(NOERROR, socketAddress->GetHostName(hostName));
    EXPECT_STREQ("localhost", hostName.string());
}

TEST(InetSocketAddressTest, HostNameComesFromTheAddress)
{
    AutoPtr<IInetAddress> address = NewInetAddress(
            NewBytes({ 192, 168, 0, 1 }), String("www.google.com"));
    ASSERT_TRUE(address != nullptr);

    AutoPtr<IInetSocketAddress> socketAddress = NewSocketAddress(address, 443);
    ASSERT_TRUE(socketAddress != nullptr);

    String hostName;
    ASSERT_EQ(NOERROR, socketAddress->GetHostName(hostName));
    EXPECT_STREQ("www.google.com", hostName.string());

    // An end of a socket that is not tied to a machine yet reports nothing,
    // the number of the door is kept all the same
    AutoPtr<IInetSocketAddress> unnamed = NewSocketAddress(nullptr, 443);
    ASSERT_TRUE(unnamed != nullptr);

    AutoPtr<IInetAddress> noAddress;
    ASSERT_EQ(NOERROR, unnamed->GetAddress(noAddress));
    EXPECT_TRUE(noAddress == nullptr);

    hostName = String("not empty");
    ASSERT_EQ(NOERROR, unnamed->GetHostName(hostName));
    EXPECT_TRUE(hostName.IsNull());

    Integer port = -1;
    ASSERT_EQ(NOERROR, unnamed->GetPort(port));
    EXPECT_EQ(443, port);
}

TEST(InetSocketAddressTest, SetPortReplacesThePort)
{
    AutoPtr<IInetAddress> address = NewInetAddress(
            NewBytes({ 10, 0, 0, 1 }), String("host"));
    ASSERT_TRUE(address != nullptr);

    AutoPtr<IInetSocketAddress> socketAddress = NewSocketAddress(address, 80);
    ASSERT_TRUE(socketAddress != nullptr);

    Integer port = -1;
    EXPECT_EQ(NOERROR, socketAddress->SetPort(8080));
    EXPECT_EQ(NOERROR, socketAddress->GetPort(port));
    EXPECT_EQ(8080, port);

    // The coclass takes the number on faith, it does not check that it is one
    // a door can have
    EXPECT_EQ(NOERROR, socketAddress->SetPort(0));
    EXPECT_EQ(NOERROR, socketAddress->GetPort(port));
    EXPECT_EQ(0, port);

    EXPECT_EQ(NOERROR, socketAddress->SetPort(-1));
    EXPECT_EQ(NOERROR, socketAddress->GetPort(port));
    EXPECT_EQ(-1, port);

    EXPECT_EQ(NOERROR, socketAddress->SetPort(65536));
    EXPECT_EQ(NOERROR, socketAddress->GetPort(port));
    EXPECT_EQ(65536, port);

    // The address is left alone while the number of the door moves
    AutoPtr<IInetAddress> actual;
    ASSERT_EQ(NOERROR, socketAddress->GetAddress(actual));
    EXPECT_TRUE(actual.Get() == address.Get());
}

TEST(InetSocketAddressTest, SetAddressReplacesTheAddress)
{
    AutoPtr<IInetAddress> first = NewInetAddress(
            NewBytes({ 10, 0, 0, 1 }), String("first"));
    AutoPtr<IInetAddress> second = NewInetAddress(
            NewBytes({ 10, 0, 0, 2 }), String("second"));
    ASSERT_TRUE(first != nullptr && second != nullptr);

    AutoPtr<IInetSocketAddress> socketAddress = NewSocketAddress(first, 80);
    ASSERT_TRUE(socketAddress != nullptr);

    String hostName;
    ASSERT_EQ(NOERROR, socketAddress->GetHostName(hostName));
    EXPECT_STREQ("first", hostName.string());

    EXPECT_EQ(NOERROR, socketAddress->SetAddress(second));

    AutoPtr<IInetAddress> actual;
    ASSERT_EQ(NOERROR, socketAddress->GetAddress(actual));
    EXPECT_TRUE(actual.Get() == second.Get());

    // The name follows the address, it is not kept of its own
    ASSERT_EQ(NOERROR, socketAddress->GetHostName(hostName));
    EXPECT_STREQ("second", hostName.string());

    // Dropping the address drops the name as well, the number of the door
    // stays where it is
    EXPECT_EQ(NOERROR, socketAddress->SetAddress(nullptr));
    ASSERT_EQ(NOERROR, socketAddress->GetAddress(actual));
    EXPECT_TRUE(actual == nullptr);

    hostName = String("not empty");
    ASSERT_EQ(NOERROR, socketAddress->GetHostName(hostName));
    EXPECT_TRUE(hostName.IsNull());

    Integer port = -1;
    ASSERT_EQ(NOERROR, socketAddress->GetPort(port));
    EXPECT_EQ(80, port);
}

TEST(InetSocketAddressTest, ReadingDoesNotChangeAnything)
{
    AutoPtr<IInetAddress> address = NewInetAddress(
            NewBytes({ 172, 16, 254, 1 }), String("host"));
    ASSERT_TRUE(address != nullptr);

    AutoPtr<IInetSocketAddress> socketAddress = NewSocketAddress(address, 22);
    ASSERT_TRUE(socketAddress != nullptr);

    for (Integer i = 0; i < 2; i++) {
        AutoPtr<IInetAddress> actual;
        Integer port = -1;
        String hostName;
        ASSERT_EQ(NOERROR, socketAddress->GetAddress(actual));
        ASSERT_EQ(NOERROR, socketAddress->GetPort(port));
        ASSERT_EQ(NOERROR, socketAddress->GetHostName(hostName));

        EXPECT_TRUE(actual.Get() == address.Get());
        EXPECT_EQ(22, port);
        EXPECT_STREQ("host", hostName.string());
    }
}

TEST(InetSocketAddressTest, ObjectsAreIndependent)
{
    AutoPtr<IInetAddress> address = NewInetAddress(
            NewBytes({ 10, 0, 0, 1 }), String("host"));
    ASSERT_TRUE(address != nullptr);

    AutoPtr<IInetSocketAddress> first = NewSocketAddress(address, 80);
    AutoPtr<IInetSocketAddress> second = NewSocketAddress(address, 443);
    ASSERT_TRUE(first != nullptr && second != nullptr);

    Integer port = -1;
    ASSERT_EQ(NOERROR, first->GetPort(port));
    EXPECT_EQ(80, port);

    EXPECT_EQ(NOERROR, first->SetPort(8080));

    ASSERT_EQ(NOERROR, first->GetPort(port));
    EXPECT_EQ(8080, port);
    ASSERT_EQ(NOERROR, second->GetPort(port));
    EXPECT_EQ(443, port);
}

/**
 * The same end of a socket is the same address and the same port, whatever
 * object carries them; the hash is the one of the address with the port added.
 */
TEST(InetSocketAddressTest, EqualsAndGetHashCode)
{
    AutoPtr<IInetAddress> address = NewInetAddress(
            NewBytes({ 10, 0, 0, 1 }), String("host"));
    ASSERT_TRUE(address != nullptr);

    AutoPtr<IInetSocketAddress> endpoint = NewSocketAddress(address, 80);
    AutoPtr<IInetSocketAddress> sameEnd = NewSocketAddress(address, 80);
    AutoPtr<IInetSocketAddress> otherPort = NewSocketAddress(address, 443);
    ASSERT_TRUE(endpoint != nullptr && sameEnd != nullptr && otherPort != nullptr);

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(endpoint)->Equals(endpoint, same));
    EXPECT_TRUE(same);

    same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(endpoint)->Equals(sameEnd, same));
    EXPECT_TRUE(same) << "one address and one port are one end of a socket";

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(endpoint)->Equals(otherPort, same));
    EXPECT_FALSE(same) << "another port is another end";

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(endpoint)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    EXPECT_TRUE(Object::Equals(endpoint, sameEnd));
    EXPECT_FALSE(Object::Equals(endpoint, otherPort));

    // an end with no address is its port, and two of the same are one
    AutoPtr<IInetSocketAddress> noAddress = NewSocketAddress(nullptr, 80);
    AutoPtr<IInetSocketAddress> noAddressAgain = NewSocketAddress(nullptr, 80);
    ASSERT_TRUE(noAddress != nullptr && noAddressAgain != nullptr);
    same = false;
    EXPECT_EQ(NOERROR, IObject::Probe(noAddress)->Equals(noAddressAgain, same));
    EXPECT_TRUE(same);

    // the hash of an end is the hash of its address plus the port
    Long addressHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(address)->GetHashCode(addressHash));
    Long hash = 0, hashAgain = 0, otherHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(endpoint)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(sameEnd)->GetHashCode(hashAgain));
    ASSERT_EQ(NOERROR, IObject::Probe(otherPort)->GetHashCode(otherHash));
    EXPECT_EQ(hash, hashAgain);
    EXPECT_EQ(addressHash + 80, hash);
    EXPECT_EQ(addressHash + 443, otherHash);

    Long noAddressHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(noAddress)->GetHashCode(noAddressHash));
    EXPECT_EQ(80LL, noAddressHash) << "an end with no address has its port alone";
}

TEST(InetSocketAddressTest, InterfacesAreProbeable)
{
    AutoPtr<IInetAddress> address = NewInetAddress(
            NewBytes({ 10, 0, 0, 1 }), String("host"));
    ASSERT_TRUE(address != nullptr);

    AutoPtr<IInetSocketAddress> socketAddress = NewSocketAddress(address, 80);
    ASSERT_TRUE(socketAddress != nullptr);

    EXPECT_TRUE(IInetSocketAddress::Probe(socketAddress) != nullptr);
    EXPECT_TRUE(socketAddress->Probe(IID_IInetSocketAddress) != nullptr);
    // The end of a socket does not stand in for the address it carries
    EXPECT_TRUE(socketAddress->Probe(IID_IInetAddress) == nullptr);
    EXPECT_TRUE(IInetSocketAddress::Probe(nullptr) == nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(socketAddress)->ToString(desc));
    EXPECT_FALSE(desc.IsNull());
    EXPECT_FALSE(desc.IsEmpty());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
