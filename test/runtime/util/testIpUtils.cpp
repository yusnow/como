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

#include <gtest/gtest.h>

#include <IP_Utils.h>

using namespace como;

/**
 * What is asked here is only what an answer can be given for without asking
 * what interfaces this machine has: the loopback, the broadcast and the
 * multicast are in the address itself, and so is having no address at all.
 * Which is not to say the rest is not there - only that an answer of "is
 * this one of mine" is one this machine answers, and a test that wrote down
 * what it answered would be a test about this machine.
 */

TEST(IP_Utils, NothingIsNotAnAddress)
{
    EXPECT_EQ(IP_BAD_ADDRESS, IP_Utils::check_ip_relation(nullptr));

    EXPECT_FALSE(IP_Utils::is_loopback_ip(nullptr));
    EXPECT_FALSE(IP_Utils::is_multicast_ip(nullptr));
    EXPECT_FALSE(IP_Utils::is_broadcast_ip(nullptr));
    EXPECT_FALSE(IP_Utils::is_local_ip(nullptr));
    EXPECT_FALSE(IP_Utils::is_same_subnet_ip(nullptr));
}

TEST(IP_Utils, WhatIsNotAnAddressAtAll)
{
    EXPECT_EQ(IP_NOT_LOCAL, IP_Utils::check_ip_relation(""));
    EXPECT_EQ(IP_NOT_LOCAL, IP_Utils::check_ip_relation("localhost"));
    EXPECT_EQ(IP_NOT_LOCAL, IP_Utils::check_ip_relation("999.999.999.999"));
    EXPECT_EQ(IP_NOT_LOCAL, IP_Utils::check_ip_relation("12.0.0.1:8088:9"));

    EXPECT_FALSE(IP_Utils::is_loopback_ip(""));
    EXPECT_FALSE(IP_Utils::is_multicast_ip(""));
    EXPECT_FALSE(IP_Utils::is_broadcast_ip(""));
}

TEST(IP_Utils, TheLoopback)
{
    EXPECT_EQ(IP_IS_LOOPBACK, IP_Utils::check_ip_relation("127.0.0.1"));
    EXPECT_EQ(IP_IS_LOOPBACK, IP_Utils::check_ip_relation("::1"));

    EXPECT_TRUE(IP_Utils::is_loopback_ip("127.0.0.1"));
    EXPECT_TRUE(IP_Utils::is_loopback_ip("::1"));

    EXPECT_FALSE(IP_Utils::is_loopback_ip("127.0.0.2"));
    EXPECT_FALSE(IP_Utils::is_loopback_ip("::2"));
    EXPECT_FALSE(IP_Utils::is_loopback_ip("128.0.0.1"));

    /**
     * What is asked of these two is the whole of the loopback, and what they
     * answer is the two addresses written in them: 127.0.0.2 is loopback too
     * and is not said to be. Written down here as what they do, a caller
     * asking about the rest of 127/8 not being answered "loopback".
     */
    EXPECT_NE(IP_IS_LOOPBACK, IP_Utils::check_ip_relation("127.0.0.2"));
}

TEST(IP_Utils, APortComesOffBeforeTheAddressIsAskedAbout)
{
    /**
     * "127.0.0.1:8088" - the one colon in it being the mark of a port - and
     * "[::1]:8088", an address whose colons are its own, where a port only
     * comes with it when it is bracketed.
     */
    EXPECT_EQ(IP_IS_LOOPBACK, IP_Utils::check_ip_relation("127.0.0.1:8088"));
    EXPECT_EQ(IP_IS_LOOPBACK, IP_Utils::check_ip_relation("[::1]:8088"));

    /**
     * And the same address with nothing after it is the same address.
     */
    EXPECT_EQ(IP_IS_LOOPBACK, IP_Utils::check_ip_relation("::1"));

    /**
     * The port is taken off before the address is asked about, and only by
     * check_ip_relation: the four is_* of this class are answered of the
     * string they are given as it stands, so one with a port in it is not
     * one they know.
     */
    EXPECT_FALSE(IP_Utils::is_loopback_ip("127.0.0.1:8088"));
    EXPECT_FALSE(IP_Utils::is_loopback_ip("[::1]:8088"));
}

TEST(IP_Utils, TheBroadcast)
{
    EXPECT_EQ(IP_IS_BROADCAST, IP_Utils::check_ip_relation("255.255.255.255"));
    EXPECT_TRUE(IP_Utils::is_broadcast_ip("255.255.255.255"));

    EXPECT_FALSE(IP_Utils::is_broadcast_ip("255.255.255.254"));
    EXPECT_FALSE(IP_Utils::is_broadcast_ip("192.168.1.255"));
}

TEST(IP_Utils, TheMulticast)
{
    EXPECT_EQ(IP_IS_MULTICAST, IP_Utils::check_ip_relation("224.0.0.1"));
    EXPECT_EQ(IP_IS_MULTICAST, IP_Utils::check_ip_relation("239.255.255.255"));
    EXPECT_EQ(IP_IS_MULTICAST, IP_Utils::check_ip_relation("ff02::1"));

    EXPECT_TRUE(IP_Utils::is_multicast_ip("224.0.0.1"));
    EXPECT_TRUE(IP_Utils::is_multicast_ip("239.255.255.255"));
    EXPECT_TRUE(IP_Utils::is_multicast_ip("ff02::1"));

    EXPECT_FALSE(IP_Utils::is_multicast_ip("223.255.255.255"));
    EXPECT_FALSE(IP_Utils::is_multicast_ip("240.0.0.1"));
    EXPECT_FALSE(IP_Utils::is_multicast_ip("fe80::1"));
    EXPECT_FALSE(IP_Utils::is_multicast_ip("192.168.1.1"));
}

TEST(IP_Utils, AnAddressThatIsNotOneOfMine)
{
    /**
     * TEST-NET-1: an address no interface of this machine was given, unless
     * someone has gone out of their way to give it one.
     */
    EXPECT_FALSE(IP_Utils::is_local_ip("192.0.2.1"));
    EXPECT_FALSE(IP_Utils::is_same_subnet_ip("192.0.2.1"));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}
