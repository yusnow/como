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

#include "como.core.CChar.h"
#include "como.core.IChar.h"
#include "como.core.IComparable.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

/** The code point of U+4E2D, the CJK unified ideograph "zhong". */
static const Char CJK_ZHONG = 0x4E2D;

static AutoPtr<IChar> NewChar(
    /* [in] */ Char value)
{
    AutoPtr<IChar> chr;
    ECode ec = CChar::New(value, IID_IChar, (IInterface**)&chr);
    EXPECT_EQ(NOERROR, ec);
    return chr;
}

/**
 * CChar is the boxed form of a Char, created through the factory the
 * code generator emits for the coclass.
 */
TEST(CharTest, TestIsRegisteredAsChar)
{
    AutoPtr<IChar> chr = NewChar('A');
    ASSERT_NE(nullptr, chr.Get());

    EXPECT_NE(nullptr, IComparable::Probe(chr.Get()));
}

/**
 * A COMO Char carries a Unicode code point, so the box has to keep the
 * whole code point and not a byte of it.
 */
TEST(CharTest, TestValueOfEveryKindOfChar)
{
    struct Case {
        const char* mName;
        Char mValue;
    };
    static const Case CASES[] = {
        { "NUL", 0x0000 },
        { "A", 0x0041 },
        { "z", 0x007A },
        { "U+00E9, e acute", 0x00E9 },
        { "U+4E2D, zhong", CJK_ZHONG },
        { "U+FFFD, replacement", 0xFFFD },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IChar> chr = NewChar(CASES[i].mValue);
        ASSERT_NE(nullptr, chr.Get()) << "char: " << CASES[i].mName;

        Char value = 0;
        EXPECT_EQ(NOERROR, chr->GetValue(value)) << "char: " << CASES[i].mName;
        EXPECT_EQ((Integer)CASES[i].mValue, (Integer)value)
                << "char: " << CASES[i].mName;
    }
}

/**
 * The order of two Chars is the order of their code points, and an
 * object that is not a boxed Char is not comparable.
 */
TEST(CharTest, TestCompareTo)
{
    AutoPtr<IChar> small = NewChar('A');
    AutoPtr<IChar> large = NewChar(CJK_ZHONG);
    AutoPtr<IChar> twin = NewChar('A');
    ASSERT_NE(nullptr, small.Get());
    ASSERT_NE(nullptr, large.Get());
    ASSERT_NE(nullptr, twin.Get());

    Integer result = 0;

    EXPECT_EQ(NOERROR, small->CompareTo(small, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, small->CompareTo(twin, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, small->CompareTo(large, result));
    EXPECT_EQ(-1, result);

    EXPECT_EQ(NOERROR, large->CompareTo(small, result));
    EXPECT_EQ(1, result);

    // Nothing is not something to compare with: java answers a
    // NullPointerException there, and so does this library.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            large->CompareTo(nullptr, result));
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(CharTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CChar, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CChar", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    EXPECT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IChar") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
