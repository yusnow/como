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

#include "como.core.CArray.h"
#include "como.core.CInteger.h"
#include "como.core.CString.h"
#include "como.core.IArray.h"
#include "como.core.IInteger.h"
#include "como.core.IString.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

static AutoPtr<IArray> NewArray(
    /* [in] */ const InterfaceID& elemId,
    /* [in] */ Long size)
{
    AutoPtr<IArray> array;
    ECode ec = CArray::New(elemId, size, IID_IArray, (IInterface**)&array);
    EXPECT_EQ(NOERROR, ec);
    return array;
}

static AutoPtr<IInteger> NewInteger(
    /* [in] */ Integer value)
{
    AutoPtr<IInteger> integer;
    ECode ec = CInteger::New(value, IID_IInteger, (IInterface**)&integer);
    EXPECT_EQ(NOERROR, ec);
    return integer;
}

/**
 * CArray is created through the factory the code generator emits for
 * the coclass: it has a length and a type of element, and it starts
 * out with every slot empty.
 */
TEST(ArrayTest, TestIsRegisteredAsArray)
{
    AutoPtr<IArray> array = NewArray(IID_IInteger, 4);
    ASSERT_NE(nullptr, array.Get());

    Long size = -1;
    EXPECT_EQ(NOERROR, array->GetLength(size));
    EXPECT_EQ(4LL, size);

    InterfaceID id;
    EXPECT_EQ(NOERROR, array->GetTypeId(id));
    EXPECT_EQ(IID_IInteger, id);

    AutoPtr<IArray> empty = NewArray(IID_IInteger, 0);
    ASSERT_NE(nullptr, empty.Get());
    EXPECT_EQ(NOERROR, empty->GetLength(size));
    EXPECT_EQ(0LL, size);
}

/**
 * A negative length is a bug of the caller, and the coclass has to
 * answer with an error instead of an array.
 */
TEST(ArrayTest, TestNegativeLengthIsRejected)
{
    AutoPtr<IArray> array;
    EXPECT_NE(NOERROR, CArray::New(IID_IInteger, -1, IID_IArray,
            (IInterface**)&array));
}

/**
 * What goes into a slot of the array comes back out of it, and it is
 * the very same object: the array holds a reference, not a copy.
 */
TEST(ArrayTest, TestSetAndGet)
{
    AutoPtr<IArray> array = NewArray(IID_IInteger, 3);
    ASSERT_NE(nullptr, array.Get());

    AutoPtr<IInteger> one = NewInteger(1);
    AutoPtr<IInteger> two = NewInteger(2);
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, two.Get());

    EXPECT_EQ(NOERROR, array->Set(0, one));
    EXPECT_EQ(NOERROR, array->Set(2, two));

    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, array->Get(0, element));
    ASSERT_NE(nullptr, element.Get());
    EXPECT_EQ(one.Get(), element.Get());

    AutoPtr<IInteger> value = IInteger::Probe(element);
    ASSERT_NE(nullptr, value.Get());
    Integer n = 0;
    EXPECT_EQ(NOERROR, value->GetValue(n));
    EXPECT_EQ(1, n);

    // a slot nobody has set is an empty slot
    AutoPtr<IInterface> empty;
    EXPECT_EQ(NOERROR, array->Get(1, empty));
    EXPECT_EQ(nullptr, empty.Get());
}

/**
 * The array is typed: an element of another type is a bug of the
 * caller, and the slot must be left alone.
 */
TEST(ArrayTest, TestSetRejectsAnElementOfAnotherType)
{
    AutoPtr<IArray> array = NewArray(IID_IInteger, 2);
    ASSERT_NE(nullptr, array.Get());

    AutoPtr<IInteger> integer = NewInteger(1);
    ASSERT_NE(nullptr, integer.Get());
    EXPECT_EQ(NOERROR, array->Set(0, integer));

    // IString is not IInteger, the array does not take it
    AutoPtr<IString> stringObject;
    ASSERT_EQ(NOERROR, CString::New(String("como"), IID_IString,
            (IInterface**)&stringObject));
    ASSERT_NE(nullptr, stringObject.Get());
    EXPECT_NE(NOERROR, array->Set(1, stringObject));

    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, array->Get(1, element));
    EXPECT_EQ(nullptr, element.Get());
}

/**
 * An index outside of the array is a bug of the caller, and neither
 * Get() nor Set() may walk off the end of it.
 */
TEST(ArrayTest, TestAccessOutOfBounds)
{
    AutoPtr<IArray> array = NewArray(IID_IInteger, 2);
    ASSERT_NE(nullptr, array.Get());

    AutoPtr<IInterface> element;
    EXPECT_NE(NOERROR, array->Get(-1, element));
    EXPECT_NE(NOERROR, array->Get(100, element));

    // the length of the array is not one of its indexes
    EXPECT_NE(NOERROR, array->Get(2, element));

    AutoPtr<IInteger> integer = NewInteger(1);
    ASSERT_NE(nullptr, integer.Get());
    EXPECT_NE(NOERROR, array->Set(-1, integer));
    EXPECT_NE(NOERROR, array->Set(100, integer));
    EXPECT_NE(NOERROR, array->Set(2, integer));

    // the last index of the array is the one before its length
    EXPECT_EQ(NOERROR, array->Set(1, integer));
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ArrayTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CArray, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CArray", name.string());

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
        if (strcmp(interfaceName.string(), "IArray") == 0) {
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
