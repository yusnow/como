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

#include "como.core.CInteger.h"
#include "como.core.IComparable.h"
#include "como.core.IInteger.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

static AutoPtr<IInteger> NewInteger(
    /* [in] */ Integer value)
{
    AutoPtr<IInteger> integer;
    ECode ec = CInteger::New(value, IID_IInteger, (IInterface**)&integer);
    EXPECT_EQ(NOERROR, ec);
    return integer;
}

/**
 * CInteger is the boxed form of an Integer. The factory the code
 * generator emits for the coclass is the only way a client has to
 * create one, and the object it returns has to answer to the
 * interface of the contract.
 */
TEST(IntegerTest, TestIsRegisteredAsInteger)
{
    AutoPtr<IInteger> integer = NewInteger(42);
    ASSERT_NE(nullptr, integer.Get());

    // The boxed value is comparable, the CompareTo() of the contract is
    // what implements IComparable.
    EXPECT_NE(nullptr, IComparable::Probe(integer.Get()));
}

/**
 * A boxed Integer widens to every other number without losing the
 * value, and narrows the way a C++ cast does.
 */
TEST(IntegerTest, TestValueAndConversions)
{
    AutoPtr<IInteger> integer = NewInteger(0x12345678);
    ASSERT_NE(nullptr, integer.Get());

    Integer value = 0;
    EXPECT_EQ(NOERROR, integer->GetValue(value));
    EXPECT_EQ(0x12345678, value);

    Byte b = 0;
    EXPECT_EQ(NOERROR, integer->ByteValue(b));
    EXPECT_EQ(0x78, (Integer)b);

    Short s = 0;
    EXPECT_EQ(NOERROR, integer->ShortValue(s));
    EXPECT_EQ(0x5678, (Integer)s);

    EXPECT_EQ(NOERROR, integer->IntegerValue(value));
    EXPECT_EQ(0x12345678, value);

    Long l = 0;
    EXPECT_EQ(NOERROR, integer->LongValue(l));
    EXPECT_EQ(0x12345678LL, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, integer->FloatValue(f));
    EXPECT_FLOAT_EQ(305419896.0f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, integer->DoubleValue(d));
    EXPECT_DOUBLE_EQ(305419896.0, d);
}

/**
 * The limits of the type are values of their own: they have to survive
 * the round trip through the box, and a negative number has to stay
 * negative in every widening conversion.
 */
TEST(IntegerTest, TestBoundaryValues)
{
    struct Case {
        Integer mValue;
        Long mLong;
    };
    static const Case CASES[] = {
        { 0, 0LL },
        { 1, 1LL },
        { -1, -1LL },
        { IInteger::MIN_VALUE, -2147483648LL },
        { IInteger::MAX_VALUE, 2147483647LL },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IInteger> integer = NewInteger(CASES[i].mValue);
        ASSERT_NE(nullptr, integer.Get()) << "value: " << CASES[i].mValue;

        Integer value = 0;
        EXPECT_EQ(NOERROR, integer->GetValue(value)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mValue, value) << "value: " << CASES[i].mValue;

        Long l = 0;
        EXPECT_EQ(NOERROR, integer->LongValue(l)) << "value: " << CASES[i].mValue;
        EXPECT_EQ(CASES[i].mLong, l) << "value: " << CASES[i].mValue;

        Double d = 0.0;
        EXPECT_EQ(NOERROR, integer->DoubleValue(d)) << "value: " << CASES[i].mValue;
        EXPECT_DOUBLE_EQ((Double)CASES[i].mLong, d) << "value: " << CASES[i].mValue;
    }
}

/**
 * The three ways out of a comparison: less, equal and greater. An
 * object that is not a boxed Integer is not comparable, and the
 * contract answers with "less" instead of an error.
 */
TEST(IntegerTest, TestCompareTo)
{
    AutoPtr<IInteger> small = NewInteger(-7);
    AutoPtr<IInteger> large = NewInteger(7);
    ASSERT_NE(nullptr, small.Get());
    ASSERT_NE(nullptr, large.Get());

    Integer result = 0;

    EXPECT_EQ(NOERROR, small->CompareTo(small, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(NOERROR, small->CompareTo(large, result));
    EXPECT_EQ(-1, result);

    EXPECT_EQ(NOERROR, large->CompareTo(small, result));
    EXPECT_EQ(1, result);

    AutoPtr<IInteger> twin = NewInteger(-7);
    ASSERT_NE(nullptr, twin.Get());
    EXPECT_EQ(NOERROR, small->CompareTo(twin, result));
    EXPECT_EQ(0, result);

    // nobody to compare with
    EXPECT_EQ(NOERROR, small->CompareTo(nullptr, result));
    EXPECT_EQ(-1, result);
}

/**
 * The metadata of the interface is what a dynamic client - the FFI,
 * the ArkTS bridge, the RPC - resolves a call against: every method of
 * the contract has to be there, with its signature.
 */
TEST(IntegerTest, TestMetadataDescribesTheInterface)
{
    static const char* DECLARED_METHODS[] = {
        "ByteValue", "CompareTo", "DoubleValue", "FloatValue", "GetValue",
        "IntegerValue", "LongValue", "ShortValue",
    };
    static const Integer DECLARED_METHOD_NUMBER =
            sizeof(DECLARED_METHODS) / sizeof(DECLARED_METHODS[0]);

    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    ASSERT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IInteger") != 0) {
            continue;
        }
        found = true;

        Integer declaredNumber = 0;
        interfaces[i]->GetDeclaredMethodNumber(declaredNumber);
        EXPECT_GE(declaredNumber, DECLARED_METHOD_NUMBER);

        Array<IMetaMethod*> methods(declaredNumber);
        interfaces[i]->GetDeclaredMethods(methods);
        ASSERT_EQ(declaredNumber, methods.GetLength());

        Integer matched = 0;
        for (Integer m = 0; m < methods.GetLength(); m++) {
            String methodName;
            methods[m]->GetName(methodName);
            for (Integer d = 0; d < DECLARED_METHOD_NUMBER; d++) {
                if (strcmp(methodName.string(), DECLARED_METHODS[d]) == 0) {
                    matched++;
                    break;
                }
            }

            String signature;
            methods[m]->GetSignature(signature);
            EXPECT_TRUE(signature.string() != nullptr && signature.GetLength() > 0)
                    << "method without signature: " << methodName.string();
        }
        EXPECT_EQ(DECLARED_METHOD_NUMBER, matched);
    }
    EXPECT_TRUE(found);
}

/**
 * The metadata of the component must be able to describe the coclass
 * even for the objects a client can not create without an argument:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(IntegerTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CInteger", name.string());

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
        if (strcmp(interfaceName.string(), "IInteger") == 0) {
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
