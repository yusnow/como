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

#include <como/core/StringUtils.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::StringUtils;

Byte ParseByte(const char* s, Integer radix = 10)
{
    Byte value = 0;
    StringUtils::ParseByte(String(s), radix, value);
    return value;
}

/**
 * Return the String itself: the bytes live in the String, and a pointer into
 * a String that has been destroyed points into freed memory.
 */
String ByteToString(Byte b)
{
    return StringUtils::ToString(b);
}

Short ParseShort(const char* s, Integer radix = 10)
{
    Short value = 0;
    StringUtils::ParseShort(String(s), radix, value);
    return value;
}

String ShortToString(Short s)
{
    return StringUtils::ToString(s);
}

Float ParseFloat(const char* s)
{
    Float value = 0;
    StringUtils::ParseFloat(String(s), value);
    return value;
}

String FloatToString(Float f)
{
    return StringUtils::ToString(f);
}

Double ParseDouble(const char* s)
{
    Double value = 0;
    StringUtils::ParseDouble(String(s), value);
    return value;
}

String DoubleToString(Double d)
{
    return StringUtils::ToString(d);
}

TEST(StringTest, ParseByteTest)
{
    EXPECT_EQ(119, ParseByte("119"));
    EXPECT_EQ(119, ParseByte("77", 16));
}

TEST(StringTest, ByteToStringTest)
{
    EXPECT_STREQ("119", ByteToString(119).string());
}

TEST(StringTest, ParseShortTest)
{
    EXPECT_EQ(12345, ParseShort("12345"));
    EXPECT_EQ(12345, ParseShort("3039", 16));
}

TEST(StringTest, ShortToStringTest)
{
    EXPECT_STREQ("12345", ShortToString(12345).string());
}

TEST(StringTest, ParseFloatTest)
{
    EXPECT_FLOAT_EQ(0.01234, ParseFloat("0.01234"));
}

TEST(StringTest, ParseDoubleTest)
{
    EXPECT_DOUBLE_EQ(0.056789e-23, ParseDouble("0.056789e-23"));
}

TEST(StringTest, DoubleToStringTest)
{
    EXPECT_STREQ("5.6789E-25", DoubleToString(0.056789e-23).string());
}

TEST(StringTest, StringEndsWithTest)
{
    EXPECT_TRUE(String("HelloWorld").EndsWith("World"));
}

TEST(StringTest, ToLowerCaseTest)
{
    EXPECT_STREQ("helloworld:)", String("HellOWoRlD:)").ToLowerCase().string());
}

TEST(StringTest, ToUpperCaseTest)
{
    EXPECT_STREQ("HELLOWORLD:)", String("HellOWoRlD:)").ToUpperCase().string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
