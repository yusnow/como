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

#include <gtest/gtest.h>
#include "TestModule.h"

/**
 * The values below are written in Module.cdl. Checking them here makes the
 * generated C++ literals, not the CDL text, the thing that is verified: an
 * octal literal that lost its leading "0", or a hexadecimal literal above
 * INT32_MAX that was not read as a bit pattern, compiles just as well as the
 * right one and would otherwise go unnoticed.
 */
static_assert(OCT_VAL == 15, "017 must keep the octal radix");
static_assert(OCT_LONG_VAL == 9223372036854775807LL, "octal Long");
static_assert(HEX32_VAL == -1, "0xffffffff is the Integer -1");
static_assert(HEX64_VAL == -16, "0xfffffffffffffff0 is the Long -16");
static_assert(HEX64_MIN_VAL == (-9223372036854775807LL - 1), "smallest Long");
static_assert(BIN32_VAL == -1, "32 ones are the Integer -1");
static_assert(LONG_WIDENED_VAL == 2147483648LL, "an Integer too wide is a Long");
static_assert(LONG_SUFFIX_VAL == 5, "the l suffix keeps the value");
static_assert(IFoo1::BOOL_VAL == true, "Boolean constant");
static_assert(IFoo1::I32_VAL == -1, "0xffffffff interface constant");
static_assert(IFoo1::I64_VAL == -16, "0xfffffffffffffff0 interface constant");
static_assert(ESCAPED_CHAR_QUOTE_VAL == '\'', "escaped quote");
static_assert(ESCAPED_CHAR_BACKSLASH_VAL == '\\', "escaped backslash");

TEST(testCompiler, testCompiler)
{
    // this testcase is for cdlc, if it has been here, everything is right
    EXPECT_EQ(0, 0);
}

TEST(testCompiler, testEscapedStringConstant)
{
    // the constant must round trip through the generated C++ literal
    EXPECT_STREQ("slash \\ quote \" star /* 中 \t", ESCAPED_STR_VAL.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
