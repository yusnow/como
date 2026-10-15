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

#include "como.core.ICloneable.h"
#include "como/core/CoreUtils.h"
#include "como.util.CStack.h"
#include "como.util.IIterator.h"
#include "como.util.IStack.h"
#include "como.util.IVector.h"
#include <comoobj.h>
#include <string>
#include <vector>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICloneable;
using como::core::IInteger;
using como::util::CStack;
using como::util::E_EMPTY_STACK_EXCEPTION;
using como::util::IIterator;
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

/**
 * The metadata of the component must be able to describe the coclass: it
 * is what the FFI and the RPC resolve a method against. A stack is a
 * vector as well, and it is empty when it is made.
 */
TEST(StackTest, TestIsRegisteredAsStack)
{
    AutoPtr<IStack> stack;
    ECode ec = CStack::New(IID_IStack, (IInterface**)&stack);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(stack != nullptr);

    // The stack is the vector behind it: what is put in the stack is an
    // element of the list, from the bottom of it up.
    AutoPtr<IVector> vector = IVector::Probe(stack);
    ASSERT_TRUE(vector != nullptr);

    Boolean empty;
    EXPECT_EQ(NOERROR, stack->Empty(empty));
    EXPECT_TRUE(empty);

    Integer size = -1;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Nothing is an element of the stack like any other one: it is put in, it
 * is answered by Peek and by Search, and it is popped out again.
 */
TEST(StackTest, TestNothingIsAnElementOfTheStack)
{
    AutoPtr<IStack> stack = NewStack();

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(1), obj));
    EXPECT_EQ(NOERROR, stack->Push(nullptr, obj));

    Integer size = -1;
    EXPECT_EQ(NOERROR, IVector::Probe(stack)->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> top;
    EXPECT_EQ(NOERROR, stack->Peek(top));
    EXPECT_EQ(nullptr, top.Get());

    // What is searched for is found by what it is, and nothing is found
    // one place from the top of the stack.
    Integer index = -2;
    EXPECT_EQ(NOERROR, stack->Search(nullptr, index));
    EXPECT_EQ(1, index);
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(1), index));
    EXPECT_EQ(2, index);

    // Popping answers the nothing that was put in, and the element under
    // it is the one at the top afterwards.
    EXPECT_EQ(NOERROR, stack->Pop(top));
    EXPECT_EQ(nullptr, top.Get());
    EXPECT_EQ(NOERROR, stack->Peek(top));
    EXPECT_EQ(1, CoreUtils::Unbox(IInteger::Probe(top)));
}

/**
 * The stack is emptied, and what is put in it afterwards is answered for
 * again; a stack that is walked is walked from its bottom up.
 */
TEST(StackTest, TestTheStackIsEmptiedAndWalked)
{
    AutoPtr<IStack> stack = NewStack();

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(1), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(2), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(3), obj));

    // The walk of the list behind the stack runs from the bottom of it up,
    // which is the order the elements were put in rather than the order
    // they are popped out in.
    AutoPtr<IVector> vector = IVector::Probe(stack);
    ASSERT_TRUE(vector != nullptr);

    AutoPtr<IIterator> it;
    vector->GetIterator(it);
    ASSERT_TRUE(it != nullptr);

    Integer counted = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> element;
        EXPECT_EQ(NOERROR, it->Next(element));
        EXPECT_EQ(counted + 1, CoreUtils::Unbox(IInteger::Probe(element)));
        counted++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(3, counted);

    // Everything is dropped, and the stack is empty again.
    EXPECT_EQ(NOERROR, vector->Clear());

    Integer size = -1;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, stack->Empty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IInterface> top;
    EXPECT_EQ(E_EMPTY_STACK_EXCEPTION, stack->Peek(top));

    // What is put in afterwards is answered for, and it is found one place
    // from the top of the stack.
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(4), obj));
    EXPECT_EQ(NOERROR, stack->Peek(top));
    EXPECT_EQ(4, CoreUtils::Unbox(IInteger::Probe(top)));

    Integer index = -2;
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(4), index));
    EXPECT_EQ(1, index);
}

/**
 * What is put in the stack last is the first thing out of it, and it is
 * the one that is looked at without being taken out.
 */
TEST(StackTest, TestWhatIsPutInLastComesOutFirst)
{
    AutoPtr<IStack> stack = NewStack();

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(1), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(2), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(3), obj));

    // Peeking answers the element at the top of the stack without taking
    // it out of it.
    AutoPtr<IInterface> top;
    EXPECT_EQ(NOERROR, stack->Peek(top));
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(top)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, IVector::Probe(stack)->GetSize(size));
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> popped;
    EXPECT_EQ(NOERROR, stack->Pop(popped));
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(popped)));
    EXPECT_EQ(NOERROR, stack->Pop(popped));
    EXPECT_EQ(2, CoreUtils::Unbox(IInteger::Probe(popped)));
    EXPECT_EQ(NOERROR, stack->Pop(popped));
    EXPECT_EQ(1, CoreUtils::Unbox(IInteger::Probe(popped)));

    // A stack that everything was taken out of is empty, and there is
    // nothing in it to be looked at nor to be taken out.
    Boolean empty = false;
    EXPECT_EQ(NOERROR, stack->Empty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(E_EMPTY_STACK_EXCEPTION, stack->Pop(popped));
    EXPECT_EQ(E_EMPTY_STACK_EXCEPTION, stack->Peek(top));
}

/**
 * What is sought in the stack is found by what it is rather than by which
 * object it is, and of two that are alike it is the one nearest the top
 * of the stack that is answered.
 */
TEST(StackTest, TestWhatIsSoughtIsFoundByWhatItIsAndFromTheTop)
{
    AutoPtr<IStack> stack = NewStack();

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(1), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(2), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(1), obj));

    // The two alike elements are both in the stack, and the place that is
    // answered is the one of the nearer of them to the top of it.
    Integer index = -2;
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(1), index));
    EXPECT_EQ(1, index);
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(2), index));
    EXPECT_EQ(2, index);

    // What is not in the stack at all is told by a place of -1.
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(9), index));
    EXPECT_EQ(-1, index);

    // Searching an empty stack is answered in the same way, and it is not
    // an error to do.
    EXPECT_EQ(NOERROR, IVector::Probe(stack)->Clear());
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(1), index));
    EXPECT_EQ(-1, index);
}

/**
 * The stack is the list behind it: an element put in the list, or dropped
 * out of it, is one the stack answers for or does not answer for.
 */
TEST(StackTest, TestTheStackIsTheListBehindIt)
{
    AutoPtr<IStack> stack = NewStack();

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(1), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(2), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(3), obj));

    AutoPtr<IVector> vector = IVector::Probe(stack);
    ASSERT_TRUE(vector != nullptr);

    // The list holds the elements from the bottom of the stack up, which
    // is the order they were put in.
    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, vector->Get(0, element));
    EXPECT_EQ(1, CoreUtils::Unbox(IInteger::Probe(element)));
    EXPECT_EQ(NOERROR, vector->Get(2, element));
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(element)));

    // An element put in the place of another one is what the stack
    // answers for at the top of it.
    EXPECT_EQ(NOERROR, vector->SetElementAt(CoreUtils::Box(9), 2));
    AutoPtr<IInterface> top;
    EXPECT_EQ(NOERROR, stack->Peek(top));
    EXPECT_EQ(9, CoreUtils::Unbox(IInteger::Probe(top)));

    Boolean contains = false;
    EXPECT_EQ(NOERROR, vector->Contains(CoreUtils::Box(9), contains));
    EXPECT_TRUE(contains);

    // An element dropped out of the middle of the list is one the stack
    // does not hold any longer, and the one above it is at the top of it.
    EXPECT_EQ(NOERROR, vector->RemoveElementAt(1));
    Integer size = -1;
    EXPECT_EQ(NOERROR, vector->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(NOERROR, stack->Peek(top));
    EXPECT_EQ(9, CoreUtils::Unbox(IInteger::Probe(top)));

    Integer index = -2;
    EXPECT_EQ(NOERROR, stack->Search(CoreUtils::Box(2), index));
    EXPECT_EQ(-1, index);
}

/**
 * The clone of a stack is a stack of its own: it holds what the stack it
 * was made from holds, and what is put in one of them is not put in the
 * other one.
 */
TEST(StackTest, TestTheCloneIsAStackOfItsOwn)
{
    AutoPtr<IStack> stack = NewStack();

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(1), obj));
    EXPECT_EQ(NOERROR, stack->Push(CoreUtils::Box(2), obj));

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(stack);
    ASSERT_TRUE(cloneable != nullptr);

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_IStack, &cloned));
    AutoPtr<IStack> clone = IStack::Probe(cloned);
    ASSERT_TRUE(clone != nullptr);
    EXPECT_NE(clone.Get(), stack.Get());

    AutoPtr<IInterface> top;
    EXPECT_EQ(NOERROR, clone->Peek(top));
    EXPECT_EQ(2, CoreUtils::Unbox(IInteger::Probe(top)));

    // What is put in the clone is not put in the stack it was made from,
    // nor the other way round.
    EXPECT_EQ(NOERROR, clone->Push(CoreUtils::Box(3), obj));

    Integer size = -1;
    EXPECT_EQ(NOERROR, IVector::Probe(clone)->GetSize(size));
    EXPECT_EQ(3, size);
    EXPECT_EQ(NOERROR, IVector::Probe(stack)->GetSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, clone->Peek(top));
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(top)));
    EXPECT_EQ(NOERROR, stack->Peek(top));
    EXPECT_EQ(2, CoreUtils::Unbox(IInteger::Probe(top)));

    // And what is taken out of the clone is not taken out of it.
    AutoPtr<IInterface> popped;
    EXPECT_EQ(NOERROR, clone->Pop(popped));
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(popped)));
    EXPECT_EQ(NOERROR, IVector::Probe(stack)->GetSize(size));
    EXPECT_EQ(2, size);
}

/**
 * One run of things asked of a stack, and what the Android stack answers to
 * each of them. The calls of one run are separated by the first control
 * character, and so are the answers. A thing that is not there is written
 * with a tilde, and an empty stack that is asked for its top answers
 * with the name of what the source throws.
 */
struct StackScenario
{
    const char* calls;
    const char* answers;
};

static const StackScenario STACK_SCENARIOS[] = {
    { "empty", "true" },
    { "peek", "EmptyStackException" },
    { "pop", "EmptyStackException" },
    { "search:a", "-1" },
    { "push:a\001empty\001size\001toString", "a\001false\0011\001[a]" },
    { "push:~\001empty\001size\001toString", "null\001false\0011\001[null]" },
    { "push:a\001push:b\001push:c\001peek\001pop\001pop\001size\001toString", "a\001b\001c\001c\001c\001b\0011\001[a]" },
    { "push:a\001push:b\001search:a\001search:b\001search:c", "a\001b\0012\0011\001-1" },
    { "push:a\001push:b\001push:a\001search:a", "a\001b\001a\0011" },
    { "push:~\001push:a\001search:~\001pop\001pop\001empty", "null\001a\0012\001a\001null\001true" },
    { "push:a\001push:b\001pop\001pop\001empty\001size\001toString", "a\001b\001b\001a\001true\0010\001[]" },
    { "push:a\001push:b\001pop\001pop\001pop", "a\001b\001b\001a\001EmptyStackException" },
    { "push:a\001pop\001peek", "a\001a\001EmptyStackException" },
    { "push:a\001push:b\001peek\001peek\001size", "a\001b\001b\001b\0012" },
};

/** The things of one run, one behind the other. */
static std::vector<String> PiecesOf(const String& s)
{
    std::vector<String> pieces;
    String rest = s;
    while (true) {
        Integer at = rest.IndexOf((Char)0x01);
        if (at < 0) {
            pieces.push_back(rest);
            break;
        }
        pieces.push_back(rest.Substring(0, at));
        rest = rest.Substring(at + 1, rest.GetLength());
    }
    return pieces;
}

/** What a stack answers to one thing asked of it. */
static String OneAnswer(
    /* [in] */ IStack* stack,
    /* [in] */ const String& call,
    /* [out] */ Boolean& asked)
{
    asked = true;
    Integer at = call.IndexOf(U':');
    String name = at < 0 ? call : call.Substring(0, at);
    String arg = at < 0 ? String() : call.Substring(at + 1, call.GetLength());
    AutoPtr<IInterface> value = arg.Equals(String("~"))
            ? nullptr : IInterface::Probe(CoreUtils::Box(arg));
    if (name.Equals(String("push"))) {
        AutoPtr<IInterface> pushed;
        ECode ec = stack->Push(value, pushed);
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return Object::ToString(pushed);
    }
    if (name.Equals(String("pop")) || name.Equals(String("peek"))) {
        AutoPtr<IInterface> top;
        ECode ec = name.Equals(String("pop")) ? stack->Pop(top) : stack->Peek(top);
        if (ec == E_EMPTY_STACK_EXCEPTION) {
            return String("EmptyStackException");
        }
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return Object::ToString(top);
    }
    if (name.Equals(String("search"))) {
        Integer index = -2;
        ECode ec = stack->Search(value, index);
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return String(std::to_string(index).c_str());
    }
    if (name.Equals(String("empty"))) {
        Boolean empty = false;
        ECode ec = stack->Empty(empty);
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return String(empty ? "true" : "false");
    }
    if (name.Equals(String("size"))) {
        Integer size = -1;
        ECode ec = IVector::Probe(stack)->GetSize(size);
        if (FAILED(ec)) {
            asked = false;
            return String();
        }
        return String(std::to_string(size).c_str());
    }
    if (name.Equals(String("toString"))) {
        return Object::ToString(stack);
    }
    asked = false;
    return String();
}

/**
 * Each thing the Android stack test asks of a stack, asked in the same
 * order and answered the same way: what is pushed comes back out of push,
 * what is taken is the topmost, peek leaves it there, search tells how far
 * from the top it stands, and an empty stack refuses to show its top.
 */
TEST(StackTest, WhatAStackAnswersToEachThingAskedOfIt)
{
    for (const StackScenario& c : STACK_SCENARIOS) {
        AutoPtr<IStack> stack = NewStack();
        ASSERT_TRUE(stack != nullptr);
        std::vector<String> calls = PiecesOf(String(c.calls));
        std::vector<String> expected = PiecesOf(String(c.answers));
        if (calls.size() != expected.size()) {
            EXPECT_EQ(calls.size(), expected.size()) << c.calls;
            continue;
        }
        for (size_t i = 0;  i < calls.size();  i++) {
            Boolean asked = true;
            String answer = OneAnswer(stack, calls[i], asked);
            if (!asked) {
                EXPECT_TRUE(asked) << c.calls << " / " << calls[i].string();
                continue;
            }
            EXPECT_STREQ(expected[i].string(), answer.string())
                    << c.calls << " / " << calls[i].string();
        }
    }
}
int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
