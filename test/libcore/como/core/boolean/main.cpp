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

#include "como.core.CBoolean.h"
#include "como.core.IBoolean.h"
#include "como.core.IComparable.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include "como.core.BooleanStatic.Class.h"

using namespace como;
using namespace como::core;

static AutoPtr<IBoolean> NewBoolean(
    /* [in] */ Boolean value)
{
    AutoPtr<IBoolean> boolean;
    ECode ec = CBoolean::New(value, IID_IBoolean, (IInterface**)&boolean);
    EXPECT_EQ(NOERROR, ec);
    return boolean;
}

/**
 * CBoolean is the boxed form of a Boolean: the factory the code
 * generator emits for the coclass is the only way a client has to
 * create one.
 */
TEST(BooleanTest, TestIsRegisteredAsBoolean)
{
    AutoPtr<IBoolean> boolean = NewBoolean(true);
    ASSERT_NE(nullptr, boolean.Get());

    // A boxed Boolean orders itself against another one, the CompareTo()
    // of the contract is what implements IComparable.
    EXPECT_NE(nullptr, IComparable::Probe(boolean.Get()));
}

/**
 * Both truth values have to come back out of the box as they went in.
 */
TEST(BooleanTest, TestBothTruthValues)
{
    AutoPtr<IBoolean> yes = NewBoolean(true);
    AutoPtr<IBoolean> no = NewBoolean(false);
    ASSERT_NE(nullptr, yes.Get());
    ASSERT_NE(nullptr, no.Get());

    Boolean value = false;
    EXPECT_EQ(NOERROR, yes->GetValue(value));
    EXPECT_TRUE(value);

    EXPECT_EQ(NOERROR, no->GetValue(value));
    EXPECT_FALSE(value);

    // the value of a box is the value it was created with, not the last
    // one a client asked for
    EXPECT_EQ(NOERROR, yes->GetValue(value));
    EXPECT_TRUE(value);
}

/**
 * true is the greater of the two, and an object that is not a boxed
 * Boolean is not comparable: the contract answers with "less".
 */
TEST(BooleanTest, TestCompareTo)
{
    AutoPtr<IBoolean> yes = NewBoolean(true);
    AutoPtr<IBoolean> no = NewBoolean(false);
    AutoPtr<IBoolean> twin = NewBoolean(true);
    ASSERT_NE(nullptr, yes.Get());
    ASSERT_NE(nullptr, no.Get());
    ASSERT_NE(nullptr, twin.Get());

    Integer result = 0;

    EXPECT_EQ(NOERROR, yes->CompareTo(yes, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, yes->CompareTo(twin, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, yes->CompareTo(no, result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, no->CompareTo(yes, result));
    EXPECT_EQ(-1, result);

    EXPECT_EQ(NOERROR, no->CompareTo(nullptr, result));
    EXPECT_EQ(-1, result);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(BooleanTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CBoolean, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CBoolean", name.string());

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
        if (strcmp(interfaceName.string(), "IBoolean") == 0) {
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


/*------------------------------------------------------------------------
 * como::core::BooleanStatic::Class -- the static members of java.lang.Boolean.
 *-----------------------------------------------------------------------*/
static AutoPtr<BooleanStatic::Class> GetBooleanClass()
{
    AutoPtr<IBoolean> object;
    ECode ec = CBoolean::New(false, IID_IBoolean, (IInterface**)&object);
    EXPECT_EQ(NOERROR, ec);
    return BooleanStatic::Class::Probe(object.Get());
}

TEST(BooleanTest, TestClassIsServedByTheCoclass)
{
    ASSERT_NE(nullptr, GetBooleanClass().Get());
}

TEST(BooleanTest, TestParseBoolean)
{
    AutoPtr<BooleanStatic::Class> cls = GetBooleanClass();
    ASSERT_NE(nullptr, cls.Get());

    Boolean value = false;
    EXPECT_EQ(NOERROR, cls->ParseBoolean(String("true"), value));
    EXPECT_TRUE(value);

    EXPECT_EQ(NOERROR, cls->ParseBoolean(String("TRUE"), value));
    EXPECT_TRUE(value);

    EXPECT_EQ(NOERROR, cls->ParseBoolean(String("yes"), value));
    EXPECT_FALSE(value);
}

TEST(BooleanTest, TestBooleanToStringAndHashCode)
{
    AutoPtr<BooleanStatic::Class> cls = GetBooleanClass();
    ASSERT_NE(nullptr, cls.Get());

    String str;
    EXPECT_EQ(NOERROR, cls->ToString(true, str));
    EXPECT_STREQ("true", str.string());
    EXPECT_EQ(NOERROR, cls->ToString(false, str));
    EXPECT_STREQ("false", str.string());

    Integer hash = 0;
    EXPECT_EQ(NOERROR, cls->HashCode(true, hash));
    EXPECT_EQ(1231, hash);
    EXPECT_EQ(NOERROR, cls->HashCode(false, hash));
    EXPECT_EQ(1237, hash);
}

TEST(BooleanTest, TestBooleanCompareAndLogical)
{
    AutoPtr<BooleanStatic::Class> cls = GetBooleanClass();
    ASSERT_NE(nullptr, cls.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, cls->Compare(true, false, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, cls->Compare(false, true, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, cls->Compare(true, true, result));
    EXPECT_EQ(0, result);

    Boolean answer = true;
    EXPECT_EQ(NOERROR, cls->LogicalAnd(true, false, answer));
    EXPECT_FALSE(answer);
    EXPECT_EQ(NOERROR, cls->LogicalOr(true, false, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->LogicalXor(true, false, answer));
    EXPECT_TRUE(answer);
    EXPECT_EQ(NOERROR, cls->LogicalXor(true, true, answer));
    EXPECT_FALSE(answer);
}

TEST(BooleanTest, TestBooleanValueOf)
{
    AutoPtr<BooleanStatic::Class> cls = GetBooleanClass();
    ASSERT_NE(nullptr, cls.Get());

    AutoPtr<IBoolean> object;
    ASSERT_EQ(NOERROR, cls->ValueOf(true, object));
    ASSERT_NE(nullptr, object.Get());

    Boolean held = false;
    EXPECT_EQ(NOERROR, object->GetValue(held));
    EXPECT_TRUE(held);

    AutoPtr<IBoolean> fromText;
    ASSERT_EQ(NOERROR, cls->ValueOf(String("TRUE"), fromText));
    ASSERT_NE(nullptr, fromText.Get());
    EXPECT_EQ(NOERROR, fromText->GetValue(held));
    EXPECT_TRUE(held);
}
