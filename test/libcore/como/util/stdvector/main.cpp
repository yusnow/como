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

#include "como.util.CStdVector.h"
#include "como.util.CStringTokenizer.h"
#include "como.util.IStdVector.h"
#include "como.util.IStringTokenizer.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <vector>

using namespace como;
using como::util::CStdVector;
using como::util::CStringTokenizer;
using como::util::IStdVector;
using como::util::IID_IStdVector;
using como::util::IStringTokenizer;
using como::util::IID_IStringTokenizer;

static AutoPtr<IStdVector> CreateStdVector()
{
    AutoPtr<IStdVector> obj;
    ECode ec = CStdVector::New(IID_IStdVector, (IInterface**)&obj);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(obj != nullptr);
    return obj;
}

TEST(StdVectorTest, ConstructorAndGetTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(0, size);

    Boolean empty;
    vec->IsEmpty(empty);
    EXPECT_TRUE(empty);
}

TEST(StdVectorTest, PushBackAndGetSizeTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    int b = 2;
    int c = 3;
    ECode ec = vec->PushBack(reinterpret_cast<HANDLE>(&a));
    EXPECT_EQ(NOERROR, ec);
    vec->PushBack(reinterpret_cast<HANDLE>(&b));
    vec->PushBack(reinterpret_cast<HANDLE>(&c));

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(3, size);

    Boolean empty;
    vec->IsEmpty(empty);
    EXPECT_FALSE(empty);
}

TEST(StdVectorTest, GetAtTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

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

TEST(StdVectorTest, GetAtIndexOutOfBoundsTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    HANDLE h;
    ECode ec = vec->GetAt(-1, h);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->GetAt(1, h);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorTest, SetAtTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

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

TEST(StdVectorTest, SetAtIndexOutOfBoundsTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    int b = 2;
    ECode ec = vec->SetAt(1, reinterpret_cast<HANDLE>(&b));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->SetAt(-1, reinterpret_cast<HANDLE>(&b));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorTest, GetFrontAndBackTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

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

TEST(StdVectorTest, GetFrontAndBackOnEmptyTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    HANDLE h;
    ECode ec = vec->GetFront(h);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->GetBack(h);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorTest, InsertTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    int c = 3;
    ECode ec = vec->Insert(0, reinterpret_cast<HANDLE>(&c));
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    vec->GetSize(size);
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
    vec->GetSize(size);
    EXPECT_EQ(4, size);
}

TEST(StdVectorTest, InsertOutOfBoundsTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    int b = 2;
    ECode ec = vec->Insert(-1, reinterpret_cast<HANDLE>(&b));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->Insert(2, reinterpret_cast<HANDLE>(&b));
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorTest, EraseTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    int b = 2;
    int c = 3;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));
    vec->PushBack(reinterpret_cast<HANDLE>(&c));

    ECode ec = vec->Erase(1);
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(2, size);

    HANDLE h;
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&c), h);
}

TEST(StdVectorTest, EraseOutOfBoundsTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    ECode ec = vec->Erase(-1);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = vec->Erase(1);
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorTest, PopBackTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    ECode ec = vec->PopBack();
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(1, size);

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
}

TEST(StdVectorTest, PopBackOnEmptyTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    ECode ec = vec->PopBack();
    EXPECT_EQ(core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdVectorTest, ClearTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    ECode ec = vec->Clear();
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(0, size);

    Boolean empty;
    vec->IsEmpty(empty);
    EXPECT_TRUE(empty);
}

TEST(StdVectorTest, ReserveAndGetCapacityTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    ECode ec = vec->Reserve(16);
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
    AutoPtr<IStdVector> vec = CreateStdVector();

    ECode ec = vec->Reserve(-1);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdVectorTest, ResizeTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    ECode ec = vec->Resize(3);
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(3, size);

    // existing element is kept
    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);

    // newly added elements are nullptr
    vec->GetAt(1, h);
    EXPECT_EQ(0, h);
    vec->GetAt(2, h);
    EXPECT_EQ(0, h);

    // shrinking drops the tail elements
    ec = vec->Resize(1);
    EXPECT_EQ(NOERROR, ec);
    vec->GetSize(size);
    EXPECT_EQ(1, size);
}

TEST(StdVectorTest, ResizeWithValueTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    int fill = 9;
    ECode ec = vec->Resize(3, reinterpret_cast<HANDLE>(&fill));
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(3, size);

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&fill), h);
    vec->GetAt(2, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&fill), h);
}

TEST(StdVectorTest, ResizeNegativeTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    ECode ec = vec->Resize(-1);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdVectorTest, GetStdVectorTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    HANDLE handle;
    ECode ec = vec->GetStdVector(handle);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(handle != 0);

    std::vector<void*>* pvec = reinterpret_cast<std::vector<void*>*>(handle);
    ASSERT_EQ(2U, pvec->size());
    EXPECT_EQ(reinterpret_cast<void*>(&a), (*pvec)[0]);
    EXPECT_EQ(reinterpret_cast<void*>(&b), (*pvec)[1]);
}

TEST(StdVectorTest, SetStdVectorTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    int b = 2;
    std::vector<void*> src;
    src.push_back(&a);
    src.push_back(&b);

    ECode ec = vec->SetStdVector(reinterpret_cast<HANDLE>(&src));
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(2, size);

    HANDLE h;
    vec->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
    vec->GetAt(1, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&b), h);

    // SetStdVector copies, so later modification of src does not affect the vector
    src.push_back(&a);
    vec->GetSize(size);
    EXPECT_EQ(2, size);
}

TEST(StdVectorTest, SetStdVectorNullHandleTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    ECode ec = vec->SetStdVector(0);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    Integer size;
    vec->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(StdVectorTest, SwapTest)
{
    AutoPtr<IStdVector> vec1 = CreateStdVector();
    AutoPtr<IStdVector> vec2 = CreateStdVector();

    int a = 1;
    int b = 2;
    vec1->PushBack(reinterpret_cast<HANDLE>(&a));
    vec1->PushBack(reinterpret_cast<HANDLE>(&b));

    int c = 3;
    vec2->PushBack(reinterpret_cast<HANDLE>(&c));

    ECode ec = vec1->Swap(vec2.Get());
    EXPECT_EQ(NOERROR, ec);

    Integer size;
    vec1->GetSize(size);
    EXPECT_EQ(1, size);
    vec2->GetSize(size);
    EXPECT_EQ(2, size);

    HANDLE h;
    vec1->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&c), h);
    vec2->GetAt(0, h);
    EXPECT_EQ(reinterpret_cast<HANDLE>(&a), h);
}

TEST(StdVectorTest, SwapNonStdVectorObjectTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    // an object that does not implement IStdVector
    AutoPtr<IStringTokenizer> tokenizer;
    CStringTokenizer::New(String("a,b,c"), String(","),
            IID_IStringTokenizer, (IInterface**)&tokenizer);
    ASSERT_TRUE(tokenizer != nullptr);

    ECode ec = vec->Swap(tokenizer.Get());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdVectorTest, CompareToEqualTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();
    AutoPtr<IStdVector> same = CreateStdVector();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));
    same->PushBack(reinterpret_cast<HANDLE>(&a));
    same->PushBack(reinterpret_cast<HANDLE>(&b));

    Integer result;
    ECode ec = vec->CompareTo(same.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(0, result);

    // compare with itself
    ec = vec->CompareTo(vec.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(0, result);
}

TEST(StdVectorTest, CompareToDifferentSizeTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();
    AutoPtr<IStdVector> longer = CreateStdVector();

    int a = 1;
    int b = 2;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));
    vec->PushBack(reinterpret_cast<HANDLE>(&b));

    longer->PushBack(reinterpret_cast<HANDLE>(&a));
    longer->PushBack(reinterpret_cast<HANDLE>(&b));
    longer->PushBack(reinterpret_cast<HANDLE>(&a));

    Integer result;
    vec->CompareTo(longer.Get(), result);
    EXPECT_LT(result, 0);

    longer->CompareTo(vec.Get(), result);
    EXPECT_GT(result, 0);
}

TEST(StdVectorTest, CompareToNullTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    Integer result;
    ECode ec = vec->CompareTo(nullptr, result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(-1, result);
}

TEST(StdVectorTest, CompareToNonStdVectorObjectTest)
{
    AutoPtr<IStdVector> vec = CreateStdVector();

    int a = 1;
    vec->PushBack(reinterpret_cast<HANDLE>(&a));

    // an object that does not implement IStdVector
    AutoPtr<IStringTokenizer> tokenizer;
    CStringTokenizer::New(String("a,b,c"), String(","),
            IID_IStringTokenizer, (IInterface**)&tokenizer);
    ASSERT_TRUE(tokenizer != nullptr);

    Integer result;
    ECode ec = vec->CompareTo(tokenizer.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(-1, result);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
