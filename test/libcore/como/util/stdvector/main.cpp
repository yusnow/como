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
#include "como/core/SyncObject.h"
#include "como.util.CStdVector.h"
#include "como.util.CStdVectorBoolean.h"
#include "como.util.CStdVectorByte.h"
#include "como.util.CStdVectorChar.h"
#include "como.util.CStdVectorDouble.h"
#include "como.util.CStdVectorFloat.h"
#include "como.util.CStdVectorHANDLE.h"
#include "como.util.CStdVectorInteger.h"
#include "como.util.CStdVectorInterface.h"
#include "como.util.CStdVectorLong.h"
#include "como.util.CStdVectorShort.h"
#include "como.util.CStdString.h"
#include "como.util.CStringTokenizer.h"
#include "como.util.IStdVector.h"
#include "como.util.IStdVectorBoolean.h"
#include "como.util.IStdVectorByte.h"
#include "como.util.IStdVectorChar.h"
#include "como.util.IStdVectorDouble.h"
#include "como.util.IStdVectorFloat.h"
#include "como.util.IStdVectorHANDLE.h"
#include "como.util.IStdVectorInteger.h"
#include "como.util.IStdVectorInterface.h"
#include "como.util.IStdVectorLong.h"
#include "como.util.IStdVectorShort.h"
#include "como.util.IStdString.h"
#include "como.util.IBinaryOperator.h"
#include "como.util.IFunction.h"
#include "como.util.IPredicate.h"
#include "como.util.IStringTokenizer.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <vector>

using namespace como;
using como::util::CStdString;
using como::util::CStdVector;
using como::util::CStdVectorBoolean;
using como::util::CStdVectorByte;
using como::util::CStdVectorChar;
using como::util::CStdVectorDouble;
using como::util::CStdVectorFloat;
using como::util::CStdVectorHANDLE;
using como::util::CStdVectorInteger;
using como::util::CStdVectorInterface;
using como::util::CStdVectorLong;
using como::util::CStdVectorShort;
using como::util::CStringTokenizer;
using como::TypeKind;
using como::util::IStdString;
using como::util::IID_IStdString;
using como::util::IStdVector;
using como::util::IID_IStdVector;
using como::util::IStdVectorBoolean;
using como::util::IID_IStdVectorBoolean;
using como::util::IStdVectorByte;
using como::util::IID_IStdVectorByte;
using como::util::IStdVectorChar;
using como::util::IID_IStdVectorChar;
using como::util::IStdVectorDouble;
using como::util::IID_IStdVectorDouble;
using como::util::IStdVectorFloat;
using como::util::IID_IStdVectorFloat;
using como::util::IStdVectorHANDLE;
using como::util::IID_IStdVectorHANDLE;
using como::util::IStdVectorInteger;
using como::util::IID_IStdVectorInteger;
using como::util::IStdVectorInterface;
using como::util::IID_IStdVectorInterface;
using como::util::IStdVectorLong;
using como::util::IID_IStdVectorLong;
using como::util::IStdVectorShort;
using como::util::IID_IStdVectorShort;
using como::util::IStringTokenizer;
using como::util::IID_IStringTokenizer;
using como::util::IBinaryOperator;
using como::util::IID_IBinaryOperator;
using como::util::IFunction;
using como::util::IID_IFunction;
using como::util::IPredicate;
using como::util::IID_IPredicate;
using como::core::CoreUtils;
using como::core::IInteger;
using como::core::SyncObject;

//=========================================================================
// Base interface (IStdVector) tests
//=========================================================================

TEST(StdVectorTest, GetElementTypeTest)
{
    AutoPtr<IStdVector> vec;
    ECode ec = CStdVector::New(IID_IStdVector, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    TypeKind type;
    ec = vec->GetElementType(type);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(TypeKind::HANDLE, type);
}

TEST(StdVectorTest, ConstructorAndGetTest)
{
    AutoPtr<IStdVector> vec;
    ECode ec = CStdVector::New(IID_IStdVector, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(0, size);

    Boolean empty;
    vec->IsEmpty(empty);
    EXPECT_TRUE(empty);
}

TEST(StdVectorTest, PushBackAndGetSizeTest)
{
    AutoPtr<IStdVectorHANDLE> vec;
    ECode ec = CStdVector::New(IID_IStdVectorHANDLE, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    int a = 1;
    int b = 2;
    int c = 3;
    ec = vec->PushBack(reinterpret_cast<HANDLE>(&a));
    EXPECT_EQ(NOERROR, ec);
    vec->PushBack(reinterpret_cast<HANDLE>(&b));
    vec->PushBack(reinterpret_cast<HANDLE>(&c));

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(3, size);

    Boolean empty;
    base->IsEmpty(empty);
    EXPECT_FALSE(empty);
}

TEST(StdVectorTest, ClearTest)
{
    AutoPtr<IStdVectorHANDLE> vec;
    ECode ec = CStdVector::New(IID_IStdVectorHANDLE, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    ec = base->Clear();
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(0, size);

    Boolean empty;
    base->IsEmpty(empty);
    EXPECT_TRUE(empty);
}

TEST(StdVectorTest, ReserveAndGetCapacityTest)
{
    AutoPtr<IStdVector> vec;
    ECode ec = CStdVector::New(IID_IStdVector, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    ec = vec->Reserve(16);
    EXPECT_EQ(NOERROR, ec);

    Integer capacity;
    vec->GetCapacity(capacity);
    EXPECT_GE(capacity, 16);

    // reserving less than the current capacity does nothing
    ec = vec->Reserve(4);
    EXPECT_EQ(NOERROR, ec);
}

TEST(StdVectorTest, ReserveNegativeTest)
{
    AutoPtr<IStdVector> vec;
    ECode ec = CStdVector::New(IID_IStdVector, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    ec = vec->Reserve(-1);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdVectorTest, ResizeTest)
{
    AutoPtr<IStdVectorHANDLE> vec;
    ECode ec = CStdVector::New(IID_IStdVectorHANDLE, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    ec = base->Resize(3);
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(3, size);

    // existing element is kept
    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);

    // newly added elements are 0
    vec->GetAt(1, h);
    EXPECT_EQ(0, h);
    vec->GetAt(2, h);
    EXPECT_EQ(0, h);

    // shrinking drops the tail elements
    ec = base->Resize(1);
    EXPECT_EQ(NOERROR, ec);
    base->GetSize(size);
    EXPECT_EQ(1, size);
}

TEST(StdVectorTest, ResizeNegativeTest)
{
    AutoPtr<IStdVector> vec;
    ECode ec = CStdVector::New(IID_IStdVector, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    ec = vec->Resize(-1);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdVectorTest, ProbeNonStdVectorObjectTest)
{
    // an object that does not implement IStdVector
    AutoPtr<IStringTokenizer> tokenizer;
    CStringTokenizer::New(String("a,b,c"), String(","),
            IID_IStringTokenizer, (IInterface**)&tokenizer);
    ASSERT_TRUE(tokenizer != nullptr);

    IStdVector* base = IStdVector::Probe(tokenizer.Get());
    EXPECT_TRUE(base == nullptr);
}

//=========================================================================
// IStdVectorHANDLE element operation tests
//=========================================================================

static AutoPtr<IStdVectorHANDLE> CreateStdVectorHANDLE()
{
    AutoPtr<IStdVectorHANDLE> obj;
    ECode ec = CStdVector::New(IID_IStdVectorHANDLE, (IInterface**)&obj);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(obj != nullptr);
    return obj;
}

TEST(StdVectorHANDLETest, GetAtTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    int b = 2;
    int c = 3;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));
    vec->PushBack(reinterpret_cast<HANDLE>(&c));

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&b), h);
    vec->GetAt(2, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&c), h);

    // verify the pointed value
    vec->GetAt(2, h);
    ASSERT_TRUE(h != 0);
    EXPECT_EQ(3, *reinterpret_cast<int*>(h));
}

TEST(StdVectorHANDLETest, GetAtIndexOutOfBoundsTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    HANDLE h;
    ECode ec = vec->GetAt(-1, h);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->GetAt(1, h);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorHANDLETest, SetAtTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    int c = 3;
    ECode ec = vec->SetAt(0, reinterpret_cast<HANDLE>(&c));
    EXPECT_EQ(NOERROR, ec);

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&c), h);
    EXPECT_EQ(3, *reinterpret_cast<int*>(h));

    // the other element is unchanged
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&b), h);
}

TEST(StdVectorHANDLETest, SetAtIndexOutOfBoundsTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    int b = 2;
    ECode ec = vec->SetAt(1, reinterpret_cast<HANDLE>(&b));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->SetAt(-1, reinterpret_cast<HANDLE>(&b));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorHANDLETest, GetFrontAndBackTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    int b = 2;
    int c = 3;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));
    vec->PushBack(reinterpret_cast<HANDLE>(&c));

    HANDLE h;
    vec->GetFront(h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
    vec->GetBack(h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&c), h);
}

TEST(StdVectorHANDLETest, GetFrontAndBackOnEmptyTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    HANDLE h;
    ECode ec = vec->GetFront(h);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->GetBack(h);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorHANDLETest, InsertTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    int c = 3;
    ECode ec = vec->Insert(0, reinterpret_cast<HANDLE>(&c));
    EXPECT_EQ(NOERROR, ec);

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(3, size);

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&c), h);
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
    vec->GetAt(2, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&b), h);

    // insert at the end
    int d = 4;
    ec = vec->Insert(3, reinterpret_cast<HANDLE>(&d));
    EXPECT_EQ(NOERROR, ec);
    base->GetSize(size);
    EXPECT_EQ(4, size);
}

TEST(StdVectorHANDLETest, InsertOutOfBoundsTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    int b = 2;
    ECode ec = vec->Insert(-1, reinterpret_cast<HANDLE>(&b));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->Insert(2, reinterpret_cast<HANDLE>(&b));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorHANDLETest, EraseTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    int b = 2;
    int c = 3;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));
    vec->PushBack(reinterpret_cast<HANDLE>(&c));

    ECode ec = vec->Erase(1);
    EXPECT_EQ(NOERROR, ec);

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(2, size);

    HANDLE h;
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&c), h);
}

TEST(StdVectorHANDLETest, EraseOutOfBoundsTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    ECode ec = vec->Erase(-1);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->Erase(1);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorHANDLETest, PopBackTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    ECode ec = vec->PopBack();
    EXPECT_EQ(NOERROR, ec);

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(1, size);

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
}

TEST(StdVectorHANDLETest, PopBackOnEmptyTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    ECode ec = vec->PopBack();
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorHANDLETest, ResizeWithValueTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    int fill = 9;
    ECode ec = vec->Resize(3, reinterpret_cast<HANDLE>(&fill));
    EXPECT_EQ(NOERROR, ec);

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(3, size);

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&fill), h);
    vec->GetAt(2, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&fill), h);
}

TEST(StdVectorHANDLETest, GetStdVectorTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    HANDLE handle;
    ECode ec = vec->GetStdVector(handle);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(handle != 0);

    std::vector<HANDLE>* pvec = reinterpret_cast<std::vector<HANDLE>*>(handle);
    ASSERT_EQ(2U, pvec->size());
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), (*pvec)[0]);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&b), (*pvec)[1]);
}

TEST(StdVectorHANDLETest, SetStdVectorTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    int a = 1;
    int b = 2;
    std::vector<HANDLE> src;
    src.push_back(reinterpret_cast<HANDLE>(&a));
    src.push_back(reinterpret_cast<HANDLE>(&b));

    ECode ec = vec->SetStdVector(reinterpret_cast<HANDLE>(&src));
    EXPECT_EQ(NOERROR, ec);

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(2, size);

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&b), h);

    // SetStdVector copies, so later modification of src does not affect the vector
    src.push_back(reinterpret_cast<HANDLE>(&a));
    base->GetSize(size);
    EXPECT_EQ(2, size);
}

TEST(StdVectorHANDLETest, SetStdVectorNullHandleTest)
{
    AutoPtr<IStdVectorHANDLE> vec = CreateStdVectorHANDLE();

    ECode ec = vec->SetStdVector(0);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(0, size);
}

//=========================================================================
// Typed vector tests (generated by the macro)
//=========================================================================

#define TEST_TYPED_STDVECTOR(TestCaseName, ClassName, IIDName, InterfaceName, \
        ElemType, EnumValue, V1, V2, V3) \
TEST(TestCaseName, BasicOperationsTest) \
{ \
    AutoPtr<InterfaceName> vec; \
    ECode ec = ClassName::New(IIDName, (IInterface**)&vec); \
    EXPECT_EQ(NOERROR, ec); \
    ASSERT_TRUE(vec != nullptr); \
    /* GetElementType through the base interface */ \
    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get()); \
    ASSERT_TRUE(base != nullptr); \
    TypeKind type; \
    EXPECT_EQ(NOERROR, base->GetElementType(type)); \
    EXPECT_EQ(EnumValue, type); \
    /* empty container */ \
    Integer size; \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(0, size); \
    Boolean empty; \
    EXPECT_EQ(NOERROR, base->IsEmpty(empty)); \
    EXPECT_TRUE(empty); \
    /* PushBack */ \
    ElemType e1 = V1; \
    ElemType e2 = V2; \
    ElemType e3 = V3; \
    EXPECT_EQ(NOERROR, vec->PushBack(e1)); \
    EXPECT_EQ(NOERROR, vec->PushBack(e2)); \
    EXPECT_EQ(NOERROR, vec->PushBack(e3)); \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(3, size); \
    /* GetAt */ \
    ElemType element; \
    EXPECT_EQ(NOERROR, vec->GetAt(0, element)); \
    EXPECT_EQ(V1, element); \
    EXPECT_EQ(NOERROR, vec->GetAt(2, element)); \
    EXPECT_EQ(V3, element); \
    /* GetAt out of bounds */ \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->GetAt(-1, element)); \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->GetAt(3, element)); \
    /* SetAt */ \
    EXPECT_EQ(NOERROR, vec->SetAt(1, V1)); \
    EXPECT_EQ(NOERROR, vec->GetAt(1, element)); \
    EXPECT_EQ(V1, element); \
    /* SetAt out of bounds */ \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->SetAt(3, V2)); \
    /* GetFront / GetBack */ \
    EXPECT_EQ(NOERROR, vec->GetFront(element)); \
    EXPECT_EQ(V1, element); \
    EXPECT_EQ(NOERROR, vec->GetBack(element)); \
    EXPECT_EQ(V3, element); \
    /* Insert at head */ \
    EXPECT_EQ(NOERROR, vec->Insert(0, V2)); \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(4, size); \
    EXPECT_EQ(NOERROR, vec->GetAt(0, element)); \
    EXPECT_EQ(V2, element); \
    /* Insert at tail */ \
    EXPECT_EQ(NOERROR, vec->Insert(4, V1)); \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(5, size); \
    /* Insert out of bounds */ \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->Insert(-1, V2)); \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->Insert(6, V2)); \
    /* Erase */ \
    EXPECT_EQ(NOERROR, vec->Erase(0)); \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(4, size); \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->Erase(4)); \
    /* PopBack */ \
    EXPECT_EQ(NOERROR, vec->PopBack()); \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(3, size); \
    /* GetFront/GetBack on empty */ \
    EXPECT_EQ(NOERROR, base->Clear()); \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->GetFront(element)); \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->GetBack(element)); \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->PopBack()); \
    /* Resize (grow, value-initialized) */ \
    EXPECT_EQ(NOERROR, base->Resize(3)); \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(3, size); \
    /* Resize with fill value */ \
    EXPECT_EQ(NOERROR, vec->Resize(5, V3)); \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(5, size); \
    EXPECT_EQ(NOERROR, vec->GetAt(4, element)); \
    EXPECT_EQ(V3, element); \
    /* Resize shrink */ \
    EXPECT_EQ(NOERROR, base->Resize(2)); \
    EXPECT_EQ(NOERROR, base->GetSize(size)); \
    EXPECT_EQ(2, size); \
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->GetAt(2, element)); \
    /* Clear */ \
    EXPECT_EQ(NOERROR, base->Clear()); \
    EXPECT_EQ(NOERROR, base->IsEmpty(empty)); \
    EXPECT_TRUE(empty); \
    /* GetElementType still correct after Clear */ \
    EXPECT_EQ(NOERROR, base->GetElementType(type)); \
    EXPECT_EQ(EnumValue, type); \
}

TEST_TYPED_STDVECTOR(ByteStdVectorTest, CStdVectorByte, IID_IStdVectorByte,
        IStdVectorByte, Byte, TypeKind::Byte, (Byte)1, (Byte)2, (Byte)3)

TEST_TYPED_STDVECTOR(CharStdVectorTest, CStdVectorChar, IID_IStdVectorChar,
        IStdVectorChar, Char, TypeKind::Char, U'A', U'B', U'C')

TEST_TYPED_STDVECTOR(ShortStdVectorTest, CStdVectorShort, IID_IStdVectorShort,
        IStdVectorShort, Short, TypeKind::Short, (Short)10, (Short)20, (Short)30)

TEST_TYPED_STDVECTOR(IntegerStdVectorTest, CStdVectorInteger, IID_IStdVectorInteger,
        IStdVectorInteger, Integer, TypeKind::Integer, 100, 200, 300)

TEST_TYPED_STDVECTOR(LongStdVectorTest, CStdVectorLong, IID_IStdVectorLong,
        IStdVectorLong, Long, TypeKind::Long, (Long)1000000, (Long)2000000, (Long)3000000)

TEST_TYPED_STDVECTOR(FloatStdVectorTest, CStdVectorFloat, IID_IStdVectorFloat,
        IStdVectorFloat, Float, TypeKind::Float, 1.5f, 2.5f, 3.5f)

TEST_TYPED_STDVECTOR(DoubleStdVectorTest, CStdVectorDouble, IID_IStdVectorDouble,
        IStdVectorDouble, Double, TypeKind::Double, 1.25, 2.25, 3.25)

TEST_TYPED_STDVECTOR(BooleanStdVectorTest, CStdVectorBoolean, IID_IStdVectorBoolean,
        IStdVectorBoolean, Boolean, TypeKind::Boolean, true, false, true)

TEST_TYPED_STDVECTOR(HANDLEStdVectorTest, CStdVectorHANDLE, IID_IStdVectorHANDLE,
        IStdVectorHANDLE, HANDLE, TypeKind::HANDLE,
        (HANDLE)0x1, (HANDLE)0x2, (HANDLE)0x3)

//=========================================================================
// Interface vector tests (interface lifetime management)
//=========================================================================

TEST(InterfaceStdVectorTest, PushBackAndGetAtTest)
{
    AutoPtr<IStdVectorInterface> vec;
    ECode ec = CStdVectorInterface::New(IID_IStdVectorInterface, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    TypeKind type;
    EXPECT_EQ(NOERROR, base->GetElementType(type));
    EXPECT_EQ(TypeKind::Interface, type);

    AutoPtr<IStdString> str;
    CStdString::New(String("hello"), IID_IStdString, (IInterface**)&str);
    ASSERT_TRUE(str != nullptr);

    EXPECT_EQ(NOERROR, vec->PushBack(str.Get()));
    EXPECT_EQ(NOERROR, vec->PushBack(str.Get()));

    Integer size;
    EXPECT_EQ(NOERROR, base->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, vec->GetAt(0, element));
    ASSERT_TRUE(element != nullptr);

    // the element must be the same object we pushed in
    AutoPtr<IStdString> back = IStdString::Probe(element.Get());
    ASSERT_TRUE(back != nullptr);

    String text;
    back->ToString(text);
    EXPECT_STREQ(String("hello").string(), text.string());
}

TEST(InterfaceStdVectorTest, SetAtAndLifetimeTest)
{
    AutoPtr<IStdVectorInterface> vec;
    ECode ec = CStdVectorInterface::New(IID_IStdVectorInterface, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    AutoPtr<IStdString> str;
    CStdString::New(String("hello"), IID_IStdString, (IInterface**)&str);
    ASSERT_TRUE(str != nullptr);

    vec->PushBack(str.Get());

    AutoPtr<IStdString> other;
    CStdString::New(String("world"), IID_IStdString, (IInterface**)&other);
    ASSERT_TRUE(other != nullptr);

    EXPECT_EQ(NOERROR, vec->SetAt(0, other.Get()));

    // drop our local reference; the container must keep the element alive
    other = nullptr;
    str = nullptr;

    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, vec->GetAt(0, element));
    ASSERT_TRUE(element != nullptr);

    AutoPtr<IStdString> back = IStdString::Probe(element.Get());
    ASSERT_TRUE(back != nullptr);

    String text;
    back->ToString(text);
    EXPECT_STREQ(String("world").string(), text.string());
}

TEST(InterfaceStdVectorTest, EraseReleasesReferenceTest)
{
    AutoPtr<IStdVectorInterface> vec;
    ECode ec = CStdVectorInterface::New(IID_IStdVectorInterface, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    AutoPtr<IStdString> str;
    CStdString::New(String("hello"), IID_IStdString, (IInterface**)&str);
    ASSERT_TRUE(str != nullptr);

    vec->PushBack(str.Get());

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, vec->Erase(0));
    base->GetSize(size);
    EXPECT_EQ(0, size);

    // the element is gone; GetFront/GetBack must fail
    AutoPtr<IInterface> element;
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->GetFront(element));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->GetBack(element));
}

TEST(InterfaceStdVectorTest, InsertAndClearTest)
{
    AutoPtr<IStdVectorInterface> vec;
    ECode ec = CStdVectorInterface::New(IID_IStdVectorInterface, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(vec != nullptr);

    AutoPtr<IStdString> str;
    CStdString::New(String("hello"), IID_IStdString, (IInterface**)&str);
    ASSERT_TRUE(str != nullptr);

    AutoPtr<IStdString> other;
    CStdString::New(String("world"), IID_IStdString, (IInterface**)&other);
    ASSERT_TRUE(other != nullptr);

    vec->PushBack(other.Get());
    EXPECT_EQ(NOERROR, vec->Insert(0, str.Get()));

    AutoPtr<IStdVector> base = IStdVector::Probe(vec.Get());
    ASSERT_TRUE(base != nullptr);

    Integer size;
    base->GetSize(size);
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, vec->GetAt(0, element));
    AutoPtr<IStdString> back = IStdString::Probe(element.Get());
    ASSERT_TRUE(back != nullptr);
    String text;
    back->ToString(text);
    EXPECT_STREQ(String("hello").string(), text.string());

    // clear releases all held references
    EXPECT_EQ(NOERROR, base->Clear());
    base->GetSize(size);
    EXPECT_EQ(0, size);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, vec->GetAt(0, element));
}

//=========================================================================
// Callback implementations for Filter / Map / Reduce
//=========================================================================

class PositivePredicate
    : public SyncObject
    , public IPredicate
{
public:
    COMO_INTERFACE_DECL();

    ECode Test(
        /* [in] */ IInterface* value,
        /* [out] */ Boolean& matched) override;
};

COMO_INTERFACE_IMPL_1(PositivePredicate, SyncObject, IPredicate);

ECode PositivePredicate::Test(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& matched)
{
    IInteger* boxed = IInteger::Probe(value);
    if (boxed == nullptr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    matched = (CoreUtils::Unbox(boxed) > 0);
    return NOERROR;
}

class DoubleMapper
    : public SyncObject
    , public IFunction
{
public:
    COMO_INTERFACE_DECL();

    ECode Call(
        /* [in] */ IInterface* input,
        /* [out] */ AutoPtr<IInterface>& output) override;
};

COMO_INTERFACE_IMPL_1(DoubleMapper, SyncObject, IFunction);

ECode DoubleMapper::Call(
    /* [in] */ IInterface* input,
    /* [out] */ AutoPtr<IInterface>& output)
{
    IInteger* boxed = IInteger::Probe(input);
    if (boxed == nullptr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    output = CoreUtils::Box(CoreUtils::Unbox(boxed) * 2);
    return NOERROR;
}

class StringLengthMapper
    : public SyncObject
    , public IFunction
{
public:
    COMO_INTERFACE_DECL();

    ECode Call(
        /* [in] */ IInterface* input,
        /* [out] */ AutoPtr<IInterface>& output) override;
};

COMO_INTERFACE_IMPL_1(StringLengthMapper, SyncObject, IFunction);

ECode StringLengthMapper::Call(
    /* [in] */ IInterface* input,
    /* [out] */ AutoPtr<IInterface>& output)
{
    AutoPtr<IStdString> str = IStdString::Probe(input);
    if (str == nullptr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer length;
    str->GetLength(length);
    output = CoreUtils::Box(length);
    return NOERROR;
}

class SumReducer
    : public SyncObject
    , public IBinaryOperator
{
public:
    COMO_INTERFACE_DECL();

    ECode Apply(
        /* [in] */ IInterface* lhs,
        /* [in] */ IInterface* rhs,
        /* [out] */ AutoPtr<IInterface>& result) override;
};

COMO_INTERFACE_IMPL_1(SumReducer, SyncObject, IBinaryOperator);

ECode SumReducer::Apply(
    /* [in] */ IInterface* lhs,
    /* [in] */ IInterface* rhs,
    /* [out] */ AutoPtr<IInterface>& result)
{
    IInteger* l = IInteger::Probe(lhs);
    IInteger* r = IInteger::Probe(rhs);
    if (l == nullptr || r == nullptr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    result = CoreUtils::Box(CoreUtils::Unbox(l) + CoreUtils::Unbox(r));
    return NOERROR;
}

//=========================================================================
// Filter / Map / Reduce tests
//=========================================================================

static AutoPtr<IStdVectorInterface> CreateInterfaceVector()
{
    AutoPtr<IStdVectorInterface> vec;
    ECode ec = CStdVectorInterface::New(IID_IStdVectorInterface, (IInterface**)&vec);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(vec != nullptr);
    return vec;
}

static void PushInteger(
    /* [in] */ IStdVectorInterface* vec,
    /* [in] */ Integer value)
{
    AutoPtr<IInteger> boxed = CoreUtils::Box(value);
    ASSERT_TRUE(boxed != nullptr);
    ECode ec = vec->PushBack(boxed.Get());
    EXPECT_EQ(NOERROR, ec);
}

static Integer GetBoxedInteger(
    /* [in] */ IStdVectorInterface* vec,
    /* [in] */ Integer index)
{
    AutoPtr<IInterface> element;
    ECode ec = vec->GetAt(index, element);
    EXPECT_EQ(NOERROR, ec);
    AutoPtr<IInteger> boxed = IInteger::Probe(element.Get());
    EXPECT_TRUE(boxed != nullptr);
    return CoreUtils::Unbox(boxed.Get());
}

static Integer GetVectorSize(
    /* [in] */ IStdVectorInterface* vec)
{
    AutoPtr<IStdVector> base = IStdVector::Probe(vec);
    EXPECT_TRUE(base != nullptr);
    Integer size = -1;
    EXPECT_EQ(NOERROR, base->GetSize(size));
    return size;
}

TEST(InterfaceStdVectorFilterTest, KeepsMatchingElementsTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();
    PushInteger(vec.Get(), -3);
    PushInteger(vec.Get(), 1);
    PushInteger(vec.Get(), 5);
    PushInteger(vec.Get(), -2);

    AutoPtr<IPredicate> predicate = new PositivePredicate();
    ASSERT_TRUE(predicate != nullptr);

    AutoPtr<IStdVectorInterface> result;
    ECode ec = vec->Filter(predicate.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(result != nullptr);

    EXPECT_EQ(2, GetVectorSize(result.Get()));
    EXPECT_EQ(1, GetBoxedInteger(result.Get(), 0));
    EXPECT_EQ(5, GetBoxedInteger(result.Get(), 1));

    // the source vector is not modified
    EXPECT_EQ(4, GetVectorSize(vec.Get()));
}

TEST(InterfaceStdVectorFilterTest, EmptySourceTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();

    AutoPtr<IPredicate> predicate = new PositivePredicate();
    ASSERT_TRUE(predicate != nullptr);

    AutoPtr<IStdVectorInterface> result;
    ECode ec = vec->Filter(predicate.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(result != nullptr);

    EXPECT_EQ(0, GetVectorSize(result.Get()));
}

TEST(InterfaceStdVectorFilterTest, NoMatchTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();
    PushInteger(vec.Get(), -1);
    PushInteger(vec.Get(), -2);

    AutoPtr<IPredicate> predicate = new PositivePredicate();
    ASSERT_TRUE(predicate != nullptr);

    AutoPtr<IStdVectorInterface> result;
    ECode ec = vec->Filter(predicate.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(result != nullptr);

    EXPECT_EQ(0, GetVectorSize(result.Get()));
}

TEST(InterfaceStdVectorFilterTest, NullPredicateTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();
    PushInteger(vec.Get(), 1);

    AutoPtr<IStdVectorInterface> result;
    ECode ec = vec->Filter(nullptr, result);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(InterfaceStdVectorMapTest, TransformsElementsTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();
    PushInteger(vec.Get(), 1);
    PushInteger(vec.Get(), 2);
    PushInteger(vec.Get(), 3);

    AutoPtr<IFunction> mapper = new DoubleMapper();
    ASSERT_TRUE(mapper != nullptr);

    AutoPtr<IStdVectorInterface> result;
    ECode ec = vec->Map(mapper.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(result != nullptr);

    EXPECT_EQ(3, GetVectorSize(result.Get()));
    EXPECT_EQ(2, GetBoxedInteger(result.Get(), 0));
    EXPECT_EQ(4, GetBoxedInteger(result.Get(), 1));
    EXPECT_EQ(6, GetBoxedInteger(result.Get(), 2));

    // the source vector is not modified
    EXPECT_EQ(1, GetBoxedInteger(vec.Get(), 0));
}

TEST(InterfaceStdVectorMapTest, EmptySourceTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();

    AutoPtr<IFunction> mapper = new DoubleMapper();
    ASSERT_TRUE(mapper != nullptr);

    AutoPtr<IStdVectorInterface> result;
    ECode ec = vec->Map(mapper.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(result != nullptr);

    EXPECT_EQ(0, GetVectorSize(result.Get()));
}

TEST(InterfaceStdVectorMapTest, NullMapperTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();
    PushInteger(vec.Get(), 1);

    AutoPtr<IStdVectorInterface> result;
    ECode ec = vec->Map(nullptr, result);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(InterfaceStdVectorMapTest, CrossTypeMappingTest)
{
    // map IStdString elements into boxed Integer lengths
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();

    AutoPtr<IStdString> str;
    CStdString::New(String("abc"), IID_IStdString, (IInterface**)&str);
    ASSERT_TRUE(str != nullptr);
    EXPECT_EQ(NOERROR, vec->PushBack(str.Get()));

    AutoPtr<IStdString> other;
    CStdString::New(String("hello"), IID_IStdString, (IInterface**)&other);
    ASSERT_TRUE(other != nullptr);
    EXPECT_EQ(NOERROR, vec->PushBack(other.Get()));

    AutoPtr<IFunction> mapper = new StringLengthMapper();
    ASSERT_TRUE(mapper != nullptr);

    AutoPtr<IStdVectorInterface> result;
    ECode ec = vec->Map(mapper.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(result != nullptr);

    EXPECT_EQ(2, GetVectorSize(result.Get()));
    EXPECT_EQ(3, GetBoxedInteger(result.Get(), 0));
    EXPECT_EQ(5, GetBoxedInteger(result.Get(), 1));
}

TEST(InterfaceStdVectorReduceTest, SumsValuesTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();
    PushInteger(vec.Get(), 1);
    PushInteger(vec.Get(), 2);
    PushInteger(vec.Get(), 3);
    PushInteger(vec.Get(), 4);

    AutoPtr<IBinaryOperator> reducer = new SumReducer();
    ASSERT_TRUE(reducer != nullptr);
    AutoPtr<IInteger> identity = CoreUtils::Box(0);
    ASSERT_TRUE(identity != nullptr);

    AutoPtr<IInterface> result;
    ECode ec = vec->Reduce(reducer.Get(), identity.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(result != nullptr);

    AutoPtr<IInteger> boxed = IInteger::Probe(result.Get());
    ASSERT_TRUE(boxed != nullptr);
    EXPECT_EQ(10, CoreUtils::Unbox(boxed.Get()));
}

TEST(InterfaceStdVectorReduceTest, EmptySourceReturnsIdentityTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();

    AutoPtr<IBinaryOperator> reducer = new SumReducer();
    ASSERT_TRUE(reducer != nullptr);
    AutoPtr<IInteger> identity = CoreUtils::Box(42);
    ASSERT_TRUE(identity != nullptr);

    AutoPtr<IInterface> result;
    ECode ec = vec->Reduce(reducer.Get(), identity.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(result != nullptr);

    AutoPtr<IInteger> boxed = IInteger::Probe(result.Get());
    ASSERT_TRUE(boxed != nullptr);
    EXPECT_EQ(42, CoreUtils::Unbox(boxed.Get()));
}

TEST(InterfaceStdVectorReduceTest, NullReducerTest)
{
    AutoPtr<IStdVectorInterface> vec = CreateInterfaceVector();
    PushInteger(vec.Get(), 1);

    AutoPtr<IInteger> identity = CoreUtils::Box(0);
    ASSERT_TRUE(identity != nullptr);

    AutoPtr<IInterface> result;
    ECode ec = vec->Reduce(nullptr, identity.Get(), result);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

//=========================================================================
// main
//=========================================================================


TEST(StdVectorTest, AResizeNobodyCouldHoldIsRefusedRatherThanDweltOn)
{
    AutoPtr<IStdVector> longVec;
    EXPECT_EQ(NOERROR, CStdVectorLong::New(IID_IStdVector, (IInterface**)&longVec));
    ASSERT_NE(nullptr, longVec.Get());

    /**
     * Two thousand million Longs is thirty-two thousand million bytes. Asked
     * for today, they are reserved and then touched a page at a time for the
     * better part of an hour; refused here, they take no time at all.
     */
    EXPECT_EQ(NOERROR, longVec->Resize(2));
    Integer size;
    EXPECT_EQ(NOERROR, longVec->GetSize(size));
    ASSERT_EQ(2, size);

    EXPECT_EQ(como::E_OUT_OF_MEMORY_ERROR,
              longVec->Resize(IInteger::MAX_VALUE));
    EXPECT_EQ(como::E_OUT_OF_MEMORY_ERROR,
              longVec->Reserve(IInteger::MAX_VALUE));

    AutoPtr<IStdVector> byteVec;
    EXPECT_EQ(NOERROR, CStdVectorByte::New(IID_IStdVector, (IInterface**)&byteVec));
    ASSERT_NE(nullptr, byteVec.Get());
    EXPECT_EQ(como::E_OUT_OF_MEMORY_ERROR,
              byteVec->Resize(IInteger::MAX_VALUE));

    /**
     * Refused, and what was there is still there.
     */
    EXPECT_EQ(NOERROR, longVec->GetSize(size));
    EXPECT_EQ(2, size);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
