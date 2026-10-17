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

/**
 * What is asked of a deque with two ends that several threads may use at
 * once: CConcurrentLinkedDeque, the counterpart of
 * java.util.concurrent.ConcurrentLinkedDeque.
 *
 * Every answer here that says what java answers was run on a JDK on this
 * machine first (/home/xilong/hd8t/tmp/jprobe/St3.java), including which of
 * the calls refuse a null handle and which answer false for one, which
 * answer an error for an empty deque and which answer nothing, which end
 * Remove(Object) takes from, and what the walk from the tail hands out.
 *
 * Two answers are this library's and not java's, and both are written here
 * rather than left to be found: two deques holding the same elements are
 * equal here, which every other collection of this library answers but
 * java's deque does not, and the chain is kept under one lock here, because
 * a link that points backwards cannot be held in a library that counts what
 * holds what.
 */
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "como.util.concurrent.CConcurrentLinkedDeque.h"
#include "como.util.concurrent.IConcurrentLinkedDeque.h"
#include "como.util.ICollection.h"
#include "como.util.IDeque.h"
#include "como.util.IIterator.h"

#include <como/core/CoreUtils.h>
#include <como/core/Thread.h>
#include <comosp.h>
#include <comotypes.h>
#include <test/gtest.h>

#include <cstdio>
#include <set>
#include <string>

using namespace como;

using como::core::CoreUtils;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::core::Thread;
using como::IObject;
using como::util::CArrayList;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::IArrayList;
using como::util::ICollection;
using como::util::IID_IArrayList;
using como::util::IID_ICollection;
using como::util::IDeque;
using como::util::IIterator;
using como::util::concurrent::CConcurrentLinkedDeque;
using como::util::concurrent::IConcurrentLinkedDeque;
using como::util::concurrent::IID_IConcurrentLinkedDeque;

static AutoPtr<IConcurrentLinkedDeque> NewDeque()
{
    AutoPtr<IConcurrentLinkedDeque> deque;
    CConcurrentLinkedDeque::New(IID_IConcurrentLinkedDeque, (IInterface**)&deque);
    return deque;
}

static AutoPtr<IConcurrentLinkedDeque> NewDeque(
    /* [in] */ ICollection* c)
{
    AutoPtr<IConcurrentLinkedDeque> deque;
    CConcurrentLinkedDeque::New(c, IID_IConcurrentLinkedDeque, (IInterface**)&deque);
    return deque;
}

static AutoPtr<ICharSequence> Box(
    /* [in] */ const char* text)
{
    return CoreUtils::Box(String(text));
}

static String TextOf(
    /* [in] */ IInterface* obj)
{
    ICharSequence* text = ICharSequence::Probe(obj);
    return (nullptr == text) ? String("<nothing>") : CoreUtils::Unbox(text);
}

static String WhatItSaysItHolds(
    /* [in] */ IConcurrentLinkedDeque* deque)
{
    String desc;
    AutoPtr<IObject> said = IObject::Probe(deque);
    if (nullptr == said) {
        return String("<nothing>");
    }
    said->ToString(desc);
    return desc;
}

/**
 * What one that holds nothing is asked for: java answers nothing at all for
 * every one of the calls that answer a thing, and NoSuchElementException for
 * every one of the calls that answer an error.
 */
TEST(CConcurrentLinkedDequeTest, WhatIsAskedOfOneThatHoldsNothing)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    Integer size = -1;
    Boolean empty = false;
    EXPECT_EQ(NOERROR, deque->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, deque->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_STREQ("[]", WhatItSaysItHolds(deque).string());

    // The ones that answer nothing rather than an error.
    AutoPtr<IInterface> got = Box("something");
    EXPECT_EQ(NOERROR, deque->Peek(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, deque->PeekFirst(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, deque->PeekLast(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, deque->Poll(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, deque->PollFirst(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, deque->PollLast(got));
    EXPECT_TRUE(nullptr == got);

    // The ones that answer an error: nothing is there to take out.
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->Element(got));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->GetFirst(got));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->GetLast(got));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->Pop(got));
    IInterface* taken = Box("something");
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->Remove(&taken));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->RemoveFirst(&taken));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->RemoveLast(&taken));

    Boolean result = true;
    EXPECT_EQ(NOERROR, deque->Contains(Box("something"), result));
    EXPECT_FALSE(result);

    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, deque->GetIterator(walk));
    Boolean has = true;
    EXPECT_EQ(NOERROR, walk->HasNext(has));
    EXPECT_FALSE(has);
}

/**
 * The two ends: what goes in at the head comes out at the head first, and a
 * stack's push and pop are the head's own adding and taking. The order here
 * is the order the JDK answered for the same four additions.
 */
TEST(CConcurrentLinkedDequeTest, TheTwoEndsAndTheOrderTheyComeOutIn)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    EXPECT_EQ(NOERROR, deque->AddLast(Box("b")));
    EXPECT_EQ(NOERROR, deque->AddFirst(Box("a")));
    EXPECT_EQ(NOERROR, deque->AddLast(Box("c")));
    EXPECT_EQ(NOERROR, deque->Push(Box("z")));
    EXPECT_STREQ("[z, a, b, c]", WhatItSaysItHolds(deque).string());

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, deque->PeekFirst(got));
    EXPECT_STREQ("z", TextOf(got).string());
    EXPECT_EQ(NOERROR, deque->PeekLast(got));
    EXPECT_STREQ("c", TextOf(got).string());
    EXPECT_EQ(NOERROR, deque->Peek(got));
    EXPECT_STREQ("z", TextOf(got).string());
    EXPECT_EQ(NOERROR, deque->Element(got));
    EXPECT_STREQ("z", TextOf(got).string());
    EXPECT_EQ(NOERROR, deque->GetFirst(got));
    EXPECT_STREQ("z", TextOf(got).string());
    EXPECT_EQ(NOERROR, deque->GetLast(got));
    EXPECT_STREQ("c", TextOf(got).string());

    EXPECT_EQ(NOERROR, deque->PollFirst(got));
    EXPECT_STREQ("z", TextOf(got).string());
    EXPECT_STREQ("[a, b, c]", WhatItSaysItHolds(deque).string());
    EXPECT_EQ(NOERROR, deque->PollLast(got));
    EXPECT_STREQ("c", TextOf(got).string());
    EXPECT_STREQ("[a, b]", WhatItSaysItHolds(deque).string());
    EXPECT_EQ(NOERROR, deque->Poll(got));
    EXPECT_STREQ("a", TextOf(got).string());
    EXPECT_EQ(NOERROR, deque->Pop(got));
    EXPECT_STREQ("b", TextOf(got).string());
    EXPECT_STREQ("[]", WhatItSaysItHolds(deque).string());

    // The tail is the one Add and Offer answer, which is what a queue does.
    EXPECT_EQ(NOERROR, deque->Add(Box("one")));
    EXPECT_EQ(NOERROR, deque->Offer(Box("two")));
    Boolean changed = false;
    EXPECT_EQ(NOERROR, deque->OfferLast(Box("three"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, deque->OfferFirst(Box("none"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[none, one, two, three]", WhatItSaysItHolds(deque).string());
}

/**
 * A null handle has no place in it, and asking whether one is in it is not
 * one of the calls that put one in: java answers false there, not an
 * exception.
 */
TEST(CConcurrentLinkedDequeTest, ANullHandleHasNoPlaceInIt)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    IInterface* nothing = nullptr;
    Boolean changed = true;

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->Add(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->AddFirst(nothing));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->AddLast(nothing));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->Offer(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->OfferFirst(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->OfferLast(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->Push(nothing));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->Remove(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->RemoveFirstOccurrence(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->RemoveLastOccurrence(nothing, &changed));

    Boolean result = true;
    EXPECT_EQ(NOERROR, deque->Contains(nothing, result));
    EXPECT_FALSE(result);

    Integer size = -1;
    EXPECT_EQ(NOERROR, deque->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Taking out what is asked for by what it is equal to: java's deque answers
 * Remove(Object) with the one nearest the head, and the two calls that name
 * an end answer the one nearest that end. The deque here and the one java
 * answered both start as [x, y, x, z, x].
 */
TEST(CConcurrentLinkedDequeTest, TakingOutWhatIsAskedForByWhatItIsEqualTo)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    EXPECT_EQ(NOERROR, deque->AddLast(Box("x")));
    EXPECT_EQ(NOERROR, deque->AddLast(Box("y")));
    EXPECT_EQ(NOERROR, deque->AddLast(Box("x")));
    EXPECT_EQ(NOERROR, deque->AddLast(Box("z")));
    EXPECT_EQ(NOERROR, deque->AddLast(Box("x")));
    EXPECT_STREQ("[x, y, x, z, x]", WhatItSaysItHolds(deque).string());

    Boolean changed = false;
    EXPECT_EQ(NOERROR, deque->Remove(Box("x"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[y, x, z, x]", WhatItSaysItHolds(deque).string());

    EXPECT_EQ(NOERROR, deque->RemoveFirstOccurrence(Box("y"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[x, z, x]", WhatItSaysItHolds(deque).string());

    EXPECT_EQ(NOERROR, deque->RemoveLastOccurrence(Box("x"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[x, z]", WhatItSaysItHolds(deque).string());

    // Not there: it answers false and leaves what is there alone.
    EXPECT_EQ(NOERROR, deque->RemoveLastOccurrence(Box("nope"), &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, deque->RemoveFirstOccurrence(Box("nope"), &changed));
    EXPECT_FALSE(changed);
    EXPECT_STREQ("[x, z]", WhatItSaysItHolds(deque).string());

    // The one nearest the tail is the one RemoveLastOccurrence takes, even
    // when there is another one nearer the head.
    EXPECT_EQ(NOERROR, deque->AddFirst(Box("z")));
    EXPECT_STREQ("[z, x, z]", WhatItSaysItHolds(deque).string());
    EXPECT_EQ(NOERROR, deque->RemoveLastOccurrence(Box("z"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[z, x]", WhatItSaysItHolds(deque).string());
}

/**
 * The walk over it: it is a copy of what was there when the walk was asked
 * for, so what is put in afterwards is not handed out by it, and it can take
 * out of the deque what it last handed out. The walk from the tail hands out
 * the same things in the other order.
 */
TEST(CConcurrentLinkedDequeTest, TheWalkOverIt)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    EXPECT_EQ(NOERROR, deque->AddLast(Box("a")));
    EXPECT_EQ(NOERROR, deque->AddLast(Box("b")));
    EXPECT_EQ(NOERROR, deque->AddLast(Box("c")));

    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, deque->GetIterator(walk));

    // Put in while the walk is going on: not handed out by that walk.
    EXPECT_EQ(NOERROR, deque->AddLast(Box("d")));

    String seen;
    Boolean has = false;
    AutoPtr<IInterface> got;
    while (walk->HasNext(has), has) {
        EXPECT_EQ(NOERROR, walk->Next(got));
        seen += TextOf(got);
    }
    EXPECT_STREQ("abc", seen.string());

    // The walk from the tail.
    AutoPtr<IIterator> back;
    EXPECT_EQ(NOERROR, deque->GetDescendingIterator(back));
    seen = "";
    while (back->HasNext(has), has) {
        EXPECT_EQ(NOERROR, back->Next(got));
        seen += TextOf(got);
    }
    EXPECT_STREQ("dcba", seen.string());

    // There is nothing to take out before the walk has handed anything out,
    // and that is answered before the walk has been used, not after it.
    AutoPtr<IIterator> fresh;
    EXPECT_EQ(NOERROR, deque->GetIterator(fresh));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, fresh->Remove());

    // What it hands out can be taken out of the deque, once.
    AutoPtr<IIterator> taking;
    EXPECT_EQ(NOERROR, deque->GetIterator(taking));
    EXPECT_EQ(NOERROR, taking->Next(got));
    EXPECT_STREQ("a", TextOf(got).string());
    EXPECT_EQ(NOERROR, taking->Remove());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, taking->Remove());
    EXPECT_STREQ("[b, c, d]", WhatItSaysItHolds(deque).string());

    // And a walk that is used up answers an error rather than nothing.
    while (taking->HasNext(has), has) {
        EXPECT_EQ(NOERROR, taking->Next(got));
    }
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, taking->Next(got));
}

/**
 * Several threads putting in at once: nothing that was put in is lost, and
 * nothing that was put in is handed out twice.
 */
namespace {

IConcurrentLinkedDeque* sDeque = nullptr;

constexpr Integer PUTTERS = 4;
constexpr Integer EACH = 2000;

class Putter
    : public Thread
{
public:
    Putter(
        /* [in] */ Integer which)
        : mWhich(which) {}

    ECode Run() override
    {
        for (Integer i = 0; i < EACH; i++) {
            char text[32];
            snprintf(text, sizeof(text), "%d-%d", (int)mWhich, (int)i);
            FAIL_RETURN(sDeque->OfferFirst(CoreUtils::Box(String(text))));
        }
        return NOERROR;
    }

private:
    Integer mWhich;
};

}  // namespace

TEST(CConcurrentLinkedDequeTest, SeveralThreadsPuttingInAtOnce)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    sDeque = deque;

    AutoPtr<Putter> putters[PUTTERS];
    for (Integer t = 0; t < PUTTERS; t++) {
        putters[t] = new Putter(t);
        ASSERT_EQ(NOERROR, putters[t]->Constructor());
    }
    for (Integer t = 0; t < PUTTERS; t++) {
        ASSERT_EQ(NOERROR, putters[t]->Start());
    }
    for (Integer t = 0; t < PUTTERS; t++) {
        ASSERT_EQ(NOERROR, putters[t]->Join(60000));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, deque->GetSize(size));
    EXPECT_EQ(PUTTERS * EACH, size) << "nothing that was put in may be lost";

    std::set<std::string> seen;
    Integer taken = 0;
    AutoPtr<IInterface> got;
    while (true) {
        ASSERT_EQ(NOERROR, deque->Poll(got));
        if (nullptr == got) {
            break;
        }
        seen.insert(std::string(TextOf(got).string()));
        taken++;
        got = nullptr;
    }
    EXPECT_EQ(PUTTERS * EACH, taken);
    EXPECT_EQ(PUTTERS * EACH, (Integer)seen.size())
            << "nothing that was put in may be handed out twice";

    EXPECT_EQ(NOERROR, deque->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * A whole gathering at once: what goes in, what is asked for, what is taken
 * out and what is kept. A deque is not a gathering to add to itself, which
 * java answers with an IllegalArgumentException.
 */
TEST(CConcurrentLinkedDequeTest, AGatheringOfThingsAtOnce)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    ASSERT_TRUE(nullptr != list.Get());
    EXPECT_EQ(NOERROR, list->Add(Box("m")));
    EXPECT_EQ(NOERROR, list->Add(Box("n")));

    Boolean changed = false;
    EXPECT_EQ(NOERROR, deque->AddAll(ICollection::Probe(list), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[m, n]", WhatItSaysItHolds(deque).string());

    Boolean result = false;
    EXPECT_EQ(NOERROR, deque->ContainsAll(ICollection::Probe(list), result));
    EXPECT_TRUE(result);

    AutoPtr<IArrayList> some;
    CArrayList::New(IID_IArrayList, (IInterface**)&some);
    EXPECT_EQ(NOERROR, some->Add(Box("m")));
    EXPECT_EQ(NOERROR, some->Add(Box("q")));
    EXPECT_EQ(NOERROR, deque->ContainsAll(ICollection::Probe(some), result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, deque->RemoveAll(ICollection::Probe(list), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[]", WhatItSaysItHolds(deque).string());

    EXPECT_EQ(NOERROR, deque->AddLast(Box("m")));
    EXPECT_EQ(NOERROR, deque->RetainAll(ICollection::Probe(list), &changed));
    EXPECT_FALSE(changed) << "nothing was taken out";
    EXPECT_STREQ("[m]", WhatItSaysItHolds(deque).string());

    // Nothing to gather the things out of, and the deque itself.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->AddAll(nullptr, &changed));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            deque->AddAll(ICollection::Probe(deque), &changed));
}

/**
 * Two deques holding the same things are not the same thing, and answer
 * different hashes: the equality and the hash are those of java.lang.Object,
 * which is what java's deque answers and what java.util.AbstractCollection
 * leaves alone. The lists of this library answer an equality by what is
 * held, as java.util.AbstractList does, and the run on the JDK that says so
 * is /home/xilong/hd8t/tmp/jprobe/St4.java.
 */
TEST(CConcurrentLinkedDequeTest, TwoOfThemHoldingTheSameThings)
{
    AutoPtr<IConcurrentLinkedDeque> one = NewDeque();
    AutoPtr<IConcurrentLinkedDeque> two = NewDeque();
    ASSERT_TRUE(nullptr != one.Get());

    EXPECT_EQ(NOERROR, one->AddLast(Box("k")));
    EXPECT_EQ(NOERROR, two->AddLast(Box("k")));

    Boolean result = false;
    EXPECT_EQ(NOERROR, one->Equals(two, result));
    EXPECT_FALSE(result) << "what is held is not what makes two of them equal";
    EXPECT_EQ(NOERROR, one->Equals(one, result));
    EXPECT_TRUE(result) << "this very one is this very one";

    Long hashOne = 0, hashTwo = 0;
    EXPECT_EQ(NOERROR, one->GetHashCode(hashOne));
    EXPECT_EQ(NOERROR, two->GetHashCode(hashTwo));
    EXPECT_NE(hashOne, hashTwo) << "the hash is this one's own, not its elements'";
}

/**
 * What it holds answered as an array, in the order from the head to the
 * tail, and asked for by the face the caller wants to see them by.
 */
TEST(CConcurrentLinkedDequeTest, WhatItHoldsAsAnArray)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    Array<IInterface*>* objs = nullptr;
    EXPECT_EQ(NOERROR, deque->ToArray(&objs));
    ASSERT_TRUE(nullptr != objs);
    EXPECT_EQ(0, objs->GetLength());
    delete objs;

    EXPECT_EQ(NOERROR, deque->AddLast(Box("a")));
    EXPECT_EQ(NOERROR, deque->AddLast(Box("b")));

    objs = nullptr;
    EXPECT_EQ(NOERROR, deque->ToArray(&objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_EQ(2, objs->GetLength());
    EXPECT_STREQ("a", TextOf((*objs)[0]).string());
    EXPECT_STREQ("b", TextOf((*objs)[1]).string());
    delete objs;

    // By the face they were put in with.
    objs = nullptr;
    EXPECT_EQ(NOERROR, deque->ToArray(IID_ICharSequence, &objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_EQ(2, objs->GetLength());
    EXPECT_TRUE(nullptr != (*objs)[0]);
    EXPECT_STREQ("a", TextOf((*objs)[0]).string());
    delete objs;

    // By a face none of them has: the place in the array is left empty,
    // which is what IConcurrentLinkedQueue answers for the same thing.
    objs = nullptr;
    EXPECT_EQ(NOERROR, deque->ToArray(IID_IArrayList, &objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_EQ(2, objs->GetLength());
    EXPECT_TRUE(nullptr == (*objs)[0]);
    EXPECT_TRUE(nullptr == (*objs)[1]);
    delete objs;
}

/**
 * A gathering given at the moment the deque is made, and what is answered
 * for one that is not there or that holds a null handle.
 */
TEST(CConcurrentLinkedDequeTest, AGatheringGivenWhenItIsMade)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    ASSERT_TRUE(nullptr != list.Get());
    EXPECT_EQ(NOERROR, list->Add(Box("p")));
    EXPECT_EQ(NOERROR, list->Add(Box("q")));

    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque(ICollection::Probe(list));
    ASSERT_TRUE(nullptr != deque.Get());
    EXPECT_STREQ("[p, q]", WhatItSaysItHolds(deque).string());

    // Nothing to gather the things out of: java answers a
    // NullPointerException there.
    AutoPtr<IConcurrentLinkedDeque> refused = NewDeque(nullptr);
    EXPECT_TRUE(nullptr == refused.Get());

    // And a gathering holding a null handle is refused too: nothing that a
    // deque never lets be put into it can be put into it this way either.
    AutoPtr<IArrayList> withNothing;
    CArrayList::New(IID_IArrayList, (IInterface**)&withNothing);
    EXPECT_EQ(NOERROR, withNothing->Add(nullptr));
    refused = NewDeque(ICollection::Probe(withNothing));
    EXPECT_TRUE(nullptr == refused.Get());
}

/**
 * Everything taken out at once leaves it empty, and it goes on being usable
 * afterwards. A long chain is taken apart here too, which is not a walk over
 * it: nothing lets go of a place that lets go of a place.
 */
TEST(CConcurrentLinkedDequeTest, EverythingTakenOutAtOnce)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    for (Integer i = 0; i < 20000; i++) {
        char text[32];
        snprintf(text, sizeof(text), "%d", (int)i);
        EXPECT_EQ(NOERROR, deque->AddLast(Box(text)));
    }
    Integer size = -1;
    EXPECT_EQ(NOERROR, deque->GetSize(size));
    EXPECT_EQ(20000, size);

    EXPECT_EQ(NOERROR, deque->Clear());
    EXPECT_EQ(NOERROR, deque->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IInterface> got = Box("something");
    EXPECT_EQ(NOERROR, deque->Peek(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->GetLast(got));

    EXPECT_EQ(NOERROR, deque->AddLast(Box("after")));
    EXPECT_STREQ("[after]", WhatItSaysItHolds(deque).string());
}

/**
 * The same deque asked for by the face of a deque, which is what it answers
 * apart from its own: the two ends are there under those names too.
 */
TEST(CConcurrentLinkedDequeTest, TheSameOneAskedForByTheFaceOfADeque)
{
    AutoPtr<IConcurrentLinkedDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    AutoPtr<IDeque> face = IDeque::Probe(deque);
    ASSERT_TRUE(nullptr != face.Get());

    EXPECT_EQ(NOERROR, face->AddFirst(Box("head")));
    EXPECT_EQ(NOERROR, face->AddLast(Box("tail")));

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, face->PeekFirst(got));
    EXPECT_STREQ("head", TextOf(got).string());
    EXPECT_EQ(NOERROR, face->PeekLast(got));
    EXPECT_STREQ("tail", TextOf(got).string());

    Boolean changed = false;
    EXPECT_EQ(NOERROR, face->OfferFirst(Box("first"), &changed));
    EXPECT_TRUE(changed);

    EXPECT_EQ(NOERROR, face->RemoveLastOccurrence(Box("tail"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[first, head]", WhatItSaysItHolds(deque).string());

    // Same object, asked for by either face.
    Boolean same = false;
    EXPECT_EQ(NOERROR, deque->Equals(face, same));
    EXPECT_TRUE(same);
}

//---- What java answered, asked of this deque -----------------------------

/** What is written down for something that came out or that was answered. */
static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer howMany)
{
    out += String::Format("%d", howMany) + String(",");
}

static void AppendBoolean(
    /* [in] */ String& out,
    /* [in] */ Boolean yes)
{
    out += yes ? String("true,") : String("false,");
}

/** What came out: ~ when there was nothing. */
static void AppendWhatCameOut(
    /* [in] */ String& out,
    /* [in] */ IInterface* thing)
{
    out += (nullptr == thing ? String("~,") : TextOf(thing) + String(","));
}

/** A refusal, called by the name java calls it; - for what gives nothing back. */
static void AppendOutcome(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (NOERROR == ec) {
        out += String("-,");
    }
    else if (como::core::E_NULL_POINTER_EXCEPTION == ec) {
        out += String("!NullPointerException,");
    }
    else if (como::util::E_NO_SUCH_ELEMENT_EXCEPTION == ec) {
        out += String("!NoSuchElementException,");
    }
    else if (como::E_ILLEGAL_ARGUMENT_EXCEPTION == ec) {
        out += String("!IllegalArgumentException,");
    }
    else if (como::core::E_ILLEGAL_STATE_EXCEPTION == ec) {
        out += String("!IllegalStateException,");
    }
    else {
        out += String::Format("!%d,", ec);
    }
}

/** The thing a tag names: z is nothing at all. */
static AutoPtr<IInterface> ThingWritten(
    /* [in] */ const String& text)
{
    if (text.Equals("z")) {
        return AutoPtr<IInterface>(nullptr);
    }
    AutoPtr<IInterface> thing = Box(text.string());
    return thing;
}

/** The gathering a tag names: z is a gathering that is not there. */
static AutoPtr<ICollection> GatheringWritten(
    /* [in] */ const String& text)
{
    if (text.Equals("z")) {
        return AutoPtr<ICollection>(nullptr);
    }

    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);

    Integer from = 0;
    while (from <= text.GetLength()) {
        Integer comma = text.IndexOf(",", from);
        if (comma < 0) {
            comma = text.GetLength();
        }
        String one = text.Substring(from, comma);
        if (one.GetLength() > 0) {
            list->Add(ThingWritten(one).Get(), nullptr);
        }
        from = comma + 1;
    }
    AutoPtr<ICollection> gathering = ICollection::Probe(list);
    return gathering;
}

/** What the walk hands out, written the way the table writes it. */
static void AppendWalk(
    /* [in] */ String& out,
    /* [in] */ IIterator* walk)
{
    String said;
    Boolean has = false;
    while (SUCCEEDED(walk->HasNext(has)) && has) {
        AutoPtr<IInterface> got;
        if (FAILED(walk->Next(got))) {
            break;
        }
        if (said.GetLength() > 0) {
            said += String(" ");
        }
        said += TextOf(got);
    }
    out += (0 == said.GetLength()) ? String("~,") : (said + String(","));
}

/**
 * What this deque answers for everything a row asks of it, written the way
 * /home/xilong/hd8t/tmp/jprobe/CLD57.java wrote what java answered, so that
 * the two can be put next to each other.
 */
static String WhatIsAskedOfADeque(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IConcurrentLinkedDeque> deque;

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (0 == step.GetLength()) {
            continue;
        }

        Boolean made = step.Equals("n") || step.StartsWith("nc:");
        if (nullptr == deque.Get() && !made) {
            // Nothing was made to ask: java answers a NullPointerException
            // for every step of such a row.
            AppendOutcome(out, como::core::E_NULL_POINTER_EXCEPTION);
            continue;
        }

        String arg = step.Substring(step.IndexOf(":") + 1, step.GetLength());

        if (made) {
            deque = nullptr;
            ECode ec;
            if (step.Equals("n")) {
                ec = CConcurrentLinkedDeque::New(
                        IID_IConcurrentLinkedDeque, (IInterface**)&deque);
            }
            else {
                AutoPtr<ICollection> given = GatheringWritten(arg);
                ec = CConcurrentLinkedDeque::New(
                        given, IID_IConcurrentLinkedDeque, (IInterface**)&deque);
            }
            if (nullptr == deque.Get() && NOERROR == ec) {
                ec = como::core::E_NULL_POINTER_EXCEPTION;
            }
            AppendOutcome(out, ec);
        }
        else if (step.Equals("sz")) {
            Integer howMany = -1;
            ECode ec = deque->GetSize(howMany);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendHowMany(out, howMany);
            }
        }
        else if (step.Equals("ie")) {
            Boolean empty = false;
            ECode ec = deque->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, empty);
            }
        }
        else if (step.Equals("vstr")) {
            out += WhatItSaysItHolds(deque) + String(",");
        }

        else if (step.StartsWith("a:")) {
            Boolean changed = false;
            ECode ec = deque->Add(ThingWritten(arg).Get(), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("af:")) {
            AppendOutcome(out, deque->AddFirst(ThingWritten(arg).Get()));
        }
        else if (step.StartsWith("al:")) {
            AppendOutcome(out, deque->AddLast(ThingWritten(arg).Get()));
        }
        else if (step.StartsWith("o:")) {
            Boolean changed = false;
            ECode ec = deque->Offer(ThingWritten(arg).Get(), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("of:")) {
            Boolean changed = false;
            ECode ec = deque->OfferFirst(ThingWritten(arg).Get(), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("ol:")) {
            Boolean changed = false;
            ECode ec = deque->OfferLast(ThingWritten(arg).Get(), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("pu:")) {
            AppendOutcome(out, deque->Push(ThingWritten(arg).Get()));
        }
        else if (step.Equals("ads")) {
            Boolean changed = false;
            ECode ec = deque->AddAll(ICollection::Probe(deque), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.Equals("adz")) {
            Boolean changed = false;
            ECode ec = deque->AddAll(nullptr, &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("ad:")) {
            Boolean changed = false;
            ECode ec = deque->AddAll(GatheringWritten(arg), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }

        else if (step.Equals("p") || step.Equals("pf") || step.Equals("pl")
                || step.Equals("k") || step.Equals("kf") || step.Equals("kl")
                || step.Equals("e") || step.StartsWith("gf") || step.StartsWith("gl")
                || step.Equals("rm") || step.Equals("rf") || step.Equals("rl")
                || step.Equals("po")) {
            AutoPtr<IInterface> got;
            ECode ec;
            if (step.Equals("p")) {
                ec = deque->Poll(got);
            }
            else if (step.Equals("pf")) {
                ec = deque->PollFirst(got);
            }
            else if (step.Equals("pl")) {
                ec = deque->PollLast(got);
            }
            else if (step.Equals("k")) {
                ec = deque->Peek(got);
            }
            else if (step.Equals("kf")) {
                ec = deque->PeekFirst(got);
            }
            else if (step.Equals("kl")) {
                ec = deque->PeekLast(got);
            }
            else if (step.Equals("e")) {
                ec = deque->Element(got);
            }
            else if (step.StartsWith("gf")) {
                ec = deque->GetFirst(got);
            }
            else if (step.StartsWith("gl")) {
                ec = deque->GetLast(got);
            }
            else if (step.Equals("rm")) {
                IInterface* taken = nullptr;
                ec = deque->Remove(&taken);
                got = taken;
            }
            else if (step.Equals("rf")) {
                IInterface* taken = nullptr;
                ec = deque->RemoveFirst(&taken);
                got = taken;
            }
            else if (step.Equals("rl")) {
                IInterface* taken = nullptr;
                ec = deque->RemoveLast(&taken);
                got = taken;
            }
            else {
                ec = deque->Pop(got);
            }
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }

        else if (step.StartsWith("rfo:") || step.StartsWith("rlo:")
                || step.StartsWith("r:")) {
            Boolean changed = false;
            ECode ec;
            if (step.StartsWith("rfo:")) {
                ec = deque->RemoveFirstOccurrence(ThingWritten(arg).Get(), &changed);
            }
            else if (step.StartsWith("rlo:")) {
                ec = deque->RemoveLastOccurrence(ThingWritten(arg).Get(), &changed);
            }
            else {
                ec = deque->Remove(ThingWritten(arg).Get(), &changed);
            }
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.Equals("cl")) {
            AppendOutcome(out, deque->Clear());
        }

        else if (step.StartsWith("c:")) {
            Boolean there = true;
            ECode ec = deque->Contains(ThingWritten(arg).Get(), there);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, there);
            }
        }
        else if (step.Equals("caz")) {
            Boolean there = true;
            ECode ec = deque->ContainsAll(nullptr, there);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, there);
            }
        }
        else if (step.StartsWith("ca:")) {
            Boolean there = true;
            ECode ec = deque->ContainsAll(GatheringWritten(arg), there);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, there);
            }
        }
        else if (step.Equals("raz")) {
            Boolean changed = false;
            ECode ec = deque->RemoveAll(nullptr, &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("ra:")) {
            Boolean changed = false;
            ECode ec = deque->RemoveAll(GatheringWritten(arg), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.Equals("rtz")) {
            Boolean changed = false;
            ECode ec = deque->RetainAll(nullptr, &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("rt:")) {
            Boolean changed = false;
            ECode ec = deque->RetainAll(GatheringWritten(arg), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }

        else if (step.Equals("ta")) {
            Array<IInterface*>* objs = nullptr;
            ECode ec = deque->ToArray(&objs);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                String said;
                if (nullptr != objs) {
                    for (Integer i = 0; i < objs->GetLength(); i++) {
                        if (said.GetLength() > 0) {
                            said += String(" ");
                        }
                        said += TextOf((*objs)[i]);
                    }
                    delete objs;
                }
                out += (0 == said.GetLength()) ? String("~,") : (said + String(","));
            }
        }
        else if (step.Equals("it") || step.Equals("di")) {
            AutoPtr<IIterator> walk;
            ECode ec = step.Equals("it") ? deque->GetIterator(walk)
                                         : deque->GetDescendingIterator(walk);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendWalk(out, walk);
            }
        }
        else if (step.Equals("ir") || step.Equals("iw")) {
            AutoPtr<IIterator> walk;
            ECode ec = deque->GetIterator(walk);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
                continue;
            }
            AutoPtr<IInterface> got;
            ec = walk->Next(got);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
                continue;
            }
            ec = walk->Remove();
            if (step.Equals("iw") && SUCCEEDED(ec)) {
                // What is written down is the second one, which is the one
                // java answers an IllegalStateException for.
                ec = walk->Remove();
            }
            AppendOutcome(out, ec);
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/**
 * Every row of what java answered for a deque with two ends that several
 * threads may use at once, /home/xilong/hd8t/tmp/jprobe/cld57.txt, asked of
 * this one. The row is written before the bar, what java answered after it.
 */
TEST(CConcurrentLinkedDequeTest, WhatJavaAnswersOfADequeWithTwoEnds)
{
    static const char* CLD_ROWS[] = {
    "n;sz;ie;vstr|-,0,true,[],",
    "n;p;pf;pl;k;kf;kl;sz|-,~,~,~,~,~,~,0,",
    "n;e;gf;gl;rm;rf;rl;po|-,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,",
    "n;c:1;ta;it;di;sz|-,false,~,~,~,0,",
    "n;r:1;rfo:1;rlo:1|-,false,false,false,",
    "n;cl;sz;vstr|-,-,0,[],",
    "n;a:1;sz;vstr;ta|-,true,1,[1],1,",
    "n;af:1;sz;vstr;kf;kl|-,-,1,[1],1,1,",
    "n;al:1;sz;vstr;kf;kl|-,-,1,[1],1,1,",
    "n;o:1;of:2;ol:3;sz;vstr;ta|-,true,true,true,3,[2, 1, 3],2 1 3,",
    "n;pu:1;pu:2;sz;vstr;po;vstr|-,-,-,2,[2, 1],2,[1],",
    "n;af:1;al:2;af:3;vstr;pl;vstr;pf;vstr;sz|-,-,-,-,[3, 1, 2],2,[3, 1],3,[1],1,",
    "n;af:1;al:2;af:3;al:4;ta;it;di|-,-,-,-,-,3 1 2 4,3 1 2 4,4 2 1 3,",
    "n;af:1;al:2;af:3;al:4;gf;gl;sz;rf;vstr;rl;vstr;sz|-,-,-,-,-,3,4,4,3,[1, 2, 4],4,[1, 2],2,",
    "n;af:1;al:2;af:3;al:4;pl;pl;pf;pf;sz;ie;vstr|-,-,-,-,-,4,2,3,1,0,true,[],",
    "n;a:1;a:2;a:3;p;p;p;p;sz|-,true,true,true,1,2,3,~,0,",
    "n;af:1;al:2;e;gf;gl;k;kf;kl;sz|-,-,-,1,1,2,1,1,2,2,",
    "n;a:z|-,!NullPointerException,",
    "n;af:z|-,!NullPointerException,",
    "n;al:z|-,!NullPointerException,",
    "n;o:z|-,!NullPointerException,",
    "n;of:z|-,!NullPointerException,",
    "n;ol:z|-,!NullPointerException,",
    "n;pu:z|-,!NullPointerException,",
    "n;c:z|-,false,",
    "n;r:z|-,!NullPointerException,",
    "n;rfo:z|-,!NullPointerException,",
    "n;rlo:z|-,!NullPointerException,",
    "n;af:1;r:z;vstr|-,-,!NullPointerException,[1],",
    "n;af:1;rfo:z;rlo:z;vstr|-,-,!NullPointerException,!NullPointerException,[1],",
    "n;a:x;a:y;a:x;a:w;a:x;r:x;vstr;sz|-,true,true,true,true,true,true,[y, x, w, x],4,",
    "n;a:x;a:y;a:x;a:w;a:x;r:q;vstr|-,true,true,true,true,true,false,[x, y, x, w, x],",
    "n;a:x;a:y;a:x;a:w;a:x;rfo:y;vstr;sz|-,true,true,true,true,true,true,[x, x, w, x],4,",
    "n;a:x;a:y;a:x;a:w;a:x;rlo:x;vstr;sz|-,true,true,true,true,true,true,[x, y, x, w],4,",
    "n;a:x;a:y;a:x;a:w;a:x;rfo:x;rlo:x;vstr|-,true,true,true,true,true,true,true,[y, x, w],",
    "n;r:1;sz|-,false,0,",
    "n;rfo:1;rlo:1;sz|-,false,false,0,",
    "nc:1,2;sz;vstr;ta|-,2,[1, 2],1 2,",
    "nc:;sz;ie;vstr|-,0,true,[],",
    "nc:z;sz|!NullPointerException,!NullPointerException,",
    "nc:1,2;a:3;vstr;ta|-,true,[1, 2, 3],1 2 3,",
    "nc:1,z;sz|!NullPointerException,!NullPointerException,",
    "n;ad:1,2;sz;vstr;ta|-,true,2,[1, 2],1 2,",
    "n;af:1;ad:2,3;vstr;ta|-,-,true,[1, 2, 3],1 2 3,",
    "n;ad:;sz;vstr|-,false,0,[],",
    "n;adz|-,!NullPointerException,",
    "n;a:1;ads;vstr|-,true,!IllegalArgumentException,[1],",
    "n;a:1;ad:z;vstr|-,true,!NullPointerException,[1],",
    "n;a:1;a:2;a:3;ca:1,2;sz|-,true,true,true,true,3,",
    "n;a:1;a:2;a:3;ca:1,9;sz|-,true,true,true,false,3,",
    "n;a:1;a:2;a:3;ca:;sz|-,true,true,true,true,3,",
    "n;a:1;a:2;a:3;caz|-,true,true,true,!NullPointerException,",
    "n;a:1;a:2;a:3;ra:1,2;vstr;sz|-,true,true,true,true,[3],1,",
    "n;a:1;a:2;a:3;ra:9;vstr;sz|-,true,true,true,false,[1, 2, 3],3,",
    "n;a:1;a:2;a:3;ra:;vstr;sz|-,true,true,true,false,[1, 2, 3],3,",
    "n;a:1;a:2;a:3;raz;vstr|-,true,true,true,!NullPointerException,[1, 2, 3],",
    "n;a:1;a:2;a:3;rt:1,2;vstr;sz|-,true,true,true,true,[1, 2],2,",
    "n;a:1;a:2;a:3;rt:;vstr;sz|-,true,true,true,true,[],0,",
    "n;a:1;a:2;a:3;rtz;vstr|-,true,true,true,!NullPointerException,[1, 2, 3],",
    "n;a:1;a:2;a:3;rt:1;vstr|-,true,true,true,true,[1],",
    "n;a:1;a:2;a:3;ir;vstr;sz|-,true,true,true,-,[2, 3],2,",
    "n;a:1;a:2;a:3;iw;vstr|-,true,true,true,!IllegalStateException,[2, 3],",
    "n;ir|-,!NoSuchElementException,",
    "n;a:1;ir;vstr;sz;it|-,true,-,[],0,~,",
    "n;a:1;a:2;di;it;vstr|-,true,true,2 1,1 2,[1, 2],",
    "n;it;di;ta;sz|-,~,~,~,0,",
    "n;a:1;a:2;cl;sz;ie;vstr;ta;it;di|-,true,true,-,0,true,[],~,~,~,",
    "n;a:1;a:2;cl;p;k;sz|-,true,true,-,~,~,0,",
    "n;a:1;a:2;cl;e;gf;gl;rm;sz|-,true,true,-,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,0,",
    "n;a:1;a:2;cl;a:3;vstr;sz|-,true,true,-,true,[3],1,",
    "n;al:1;o:2;vstr;ta;sz|-,-,true,[1, 2],1 2,2,",
    "n;al:1;o:2;o:3;ta;sz|-,-,true,true,1 2 3,3,",
    "n;af:1;o:2;vstr;ta|-,-,true,[1, 2],1 2,",
    "n;o:1;o:2;pl;vstr;sz|-,true,true,2,[1],1,",
    "n;o:1;o:2;k;kl;kf;sz|-,true,true,1,2,1,2,",
    "n;a:1;a:2;o:3;a:4;ta;it;di|-,true,true,true,true,1 2 3 4,1 2 3 4,4 3 2 1,",
    "n;al:1;al:2;rm;vstr;sz|-,-,-,1,[2],1,",
    "n;al:1;al:2;po;vstr;sz|-,-,-,1,[2],1,",
    };

    for (size_t i = 0; i < sizeof(CLD_ROWS) / sizeof(CLD_ROWS[0]); i++) {
        String row(CLD_ROWS[i]);
        Integer bar = row.IndexOf("|");
        ASSERT_TRUE(bar >= 0) << "a row is a question and what java answered";

        String asked = row.Substring(0, bar);
        String want = row.Substring(bar + 1, row.GetLength());
        String got = WhatIsAskedOfADeque(asked.string());
        EXPECT_STREQ(want.string(), got.string())
                << "row: " << CLD_ROWS[i];
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
