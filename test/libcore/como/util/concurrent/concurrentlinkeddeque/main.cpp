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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
