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

#include "como/core/CoreUtils.h"
#include "como.util.CStack.h"
#include "como.util.IStack.h"
#include "como.util.IVector.h"
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::IInteger;
using como::util::CStack;
using como::util::E_EMPTY_STACK_EXCEPTION;
using como::util::IID_IStack;
using como::util::IStack;
using como::util::IVector;

static AutoPtr<IStack> NewStack()
{
    AutoPtr<IStack> stack;
    CStack::New(IID_IStack, (IInterface**)&stack);
    return stack;
}

TEST(StackTest, TestEmptyStack)
{
    AutoPtr<IStack> stack = NewStack();
    ASSERT_TRUE(stack != nullptr);

    Boolean empty;
    EXPECT_EQ(NOERROR, stack->Empty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_EMPTY_STACK_EXCEPTION, stack->Peek(obj));
    EXPECT_EQ(E_EMPTY_STACK_EXCEPTION, stack->Pop(obj));
}

TEST(StackTest, TestPushPeekPop)
{
    AutoPtr<IStack> stack = NewStack();

    AutoPtr<IInterface> pushed;
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(1), pushed));
    ASSERT_TRUE(pushed != nullptr);
    EXPECT_EQ(1, CoreUtils::Unbox(IInteger::Probe(pushed)));

    stack->Push(CoreUtils::Box(2), pushed);
    stack->Push(CoreUtils::Box(3), pushed);

    // Stack derives from Vector, so its elements are visible as a list too
    AutoPtr<IVector> vector = IVector::Probe(stack);
    ASSERT_TRUE(vector != nullptr);
    Integer size;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(3, size);

    Boolean empty;
    stack->Empty(empty);
    EXPECT_FALSE(empty);

    // Peeking does not remove the element
    AutoPtr<IInterface> top;
    EXPECT_EQ(NOERROR, stack->Peek(top));
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(top)));
    vector->GetSize(size);
    EXPECT_EQ(3, size);

    // Elements are popped from the top of the stack
    AutoPtr<IInterface> popped;
    EXPECT_EQ(NOERROR, stack->Pop(popped));
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(popped)));
    stack->Pop(popped);
    EXPECT_EQ(2, CoreUtils::Unbox(IInteger::Probe(popped)));
    stack->Peek(top);
    EXPECT_EQ(1, CoreUtils::Unbox(IInteger::Probe(top)));
    vector->GetSize(size);
    EXPECT_EQ(1, size);

    stack->Pop(popped);
    EXPECT_EQ(1, CoreUtils::Unbox(IInteger::Probe(popped)));
    stack->Empty(empty);
    EXPECT_TRUE(empty);
    EXPECT_EQ(E_EMPTY_STACK_EXCEPTION, stack->Pop(popped));
}

TEST(StackTest, TestSearch)
{
    AutoPtr<IStack> stack = NewStack();
    AutoPtr<IInterface> obj;
    stack->Push(CoreUtils::Box(1), obj);
    stack->Push(CoreUtils::Box(2), obj);

    // The result is the distance from the top of the stack, one based
    Integer index;
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(2), index));
    EXPECT_EQ(1, index);
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(1), index));
    EXPECT_EQ(2, index);
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(9), index));
    EXPECT_EQ(-1, index);
}

TEST(StackTest, TestCloneAndClear)
{
    AutoPtr<IStack> stack = NewStack();
    AutoPtr<IInterface> obj;
    stack->Push(CoreUtils::Box(1), obj);
    stack->Push(CoreUtils::Box(2), obj);

    AutoPtr<IStack> clone = IStack::Probe(CoreUtils::Clone(stack, IID_IStack));
    ASSERT_TRUE(clone != nullptr);

    AutoPtr<IVector> vector = IVector::Probe(clone);
    Integer size;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> top;
    clone->Peek(top);
    EXPECT_EQ(2, CoreUtils::Unbox(IInteger::Probe(top)));

    // The clone owns its own elements
    EXPECT_EQ(NOERROR, vector->Clear());
    vector->GetSize(size);
    EXPECT_EQ(0, size);
    IVector::Probe(stack)->GetSize(size);
    EXPECT_EQ(2, size);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
