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

// What a list is after a whole story of things done to it.
//
// Every other probe here asks one thing of one call: is this index refused,
// is this argument looked at. A container is more than a bag of calls that
// each answer for themselves - it is the state they leave behind, and a bug
// in it is often only visible after a particular story: an insert at the
// end, then a remove of a value that is in it twice, then an index that was
// right before the last of those and is not right now.
//
// So this walks a random story of operations over a list and keeps a model of
// what the list should be beside it - a std::vector - and asks after every
// single step whether the two still say the same thing. Not at the end: at
// every step, because a state that went wrong and came right again by luck
// is a bug all the same, and one that went wrong and stayed wrong is easier
// to find if it is caught the step it happens.
//
// The stories are random but not irreproducible: the seed is printed, and
// STATEFUL_SEED asks for one story of its own. Whatever is found here is
// found again by naming the seed.
//
// Sequences of calls are also where a container is asked for something no
// single call can be blamed for: an index that was in the list a moment ago
// and is not now, a value that is in it twice, an insert one past the end.

#include "como/core/CoreUtils.h"
#include "como.util.CArrayList.h"
#include "como.util.CVector.h"
#include "como.util.IArrayList.h"
#include "como.util.CHashMap.h"
#include "como.util.CTreeMap.h"
#include "como.util.ICollection.h"
#include "como.util.IMap.h"
#include "como.util.ISet.h"
#include "como.util.IIterator.h"
#include "como.util.IList.h"
#include "como.util.IVector.h"

#include <comoobj.h>
#include <comosp.h>

#include <gtest/gtest.h>

#include <climits>
#include <map>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

using namespace como;
using como::core::CoreUtils;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::CVector;
using como::util::IArrayList;
using como::util::IID_IArrayList;
using como::util::IID_IVector;
using como::util::ICollection;
using como::util::IIterator;
using como::util::CHashMap;
using como::util::CTreeMap;
using como::util::IID_IMap;
using como::util::IList;
using como::util::IMap;
using como::util::ISet;
using como::util::IVector;

namespace {

/**
 * An element that is no object at all, in the model: distinct from every
 * value a story uses, because a place in the list that holds nothing is not
 * the same thing as a place that is not in the list.
 */
const Integer kNoElement = -888;

/**
 * The list under test, in the handful of things this walk does to it. Both
 * ArrayList and Vector answer all of them, so one story can be told about
 * either and the same model used for both.
 */
class ListUnder
{
public:
    virtual ~ListUnder() {}

    virtual const char* Name() = 0;
    virtual ECode GetSize(Integer& size) = 0;
    virtual ECode IsEmpty(Boolean& empty) = 0;
    virtual ECode Append(Integer value) = 0;
    virtual ECode InsertAt(Integer index, Integer value) = 0;
    virtual ECode GetAt(Integer index, Integer& value) = 0;
    virtual ECode SetAt(Integer index, Integer value, Integer& previous) = 0;
    virtual ECode RemoveAt(Integer index, Integer& removed) = 0;
    virtual ECode RemoveValue(Integer value, Boolean& changed) = 0;
    virtual ECode IndexOfValue(Integer value, Integer& index) = 0;
    virtual ECode LastIndexOfValue(Integer value, Integer& index) = 0;
    virtual ECode ContainsValue(Integer value, Boolean& has) = 0;
    virtual ECode ClearAll() = 0;

    /**
     * Three more things a list is asked for in the middle of a story: a walk
     * over it, a piece of it, and itself added to itself - which is a caller
     * doing nothing that any single call can be blamed for.
     */
    virtual ECode GetWalker(AutoPtr<IIterator>& it) = 0;
    virtual ECode SubList(Integer from, Integer to,
                                        AutoPtr<IList>& sub) = 0;
    virtual ECode AddItself(Boolean& changed) = 0;
};

AutoPtr<IInterface> Box(
    /* [in] */ Integer value)
{
    if (kNoElement == value) {
        return nullptr;
    }
    return CoreUtils::Box(value);
}

class ArrayListUnder
    : public ListUnder
{
public:
    ArrayListUnder()
    {
        CArrayList::New(IID_IArrayList, (IInterface**)&mList);
    }

    const char* Name() override
    {
        return "ArrayList";
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        return mList->GetSize(size);
    }

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override
    {
        return mList->IsEmpty(empty);
    }

    ECode Append(
        /* [in] */ Integer value) override
    {
        Boolean changed = false;
        return mList->Add(Box(value), &changed);
    }

    ECode InsertAt(
        /* [in] */ Integer index,
        /* [in] */ Integer value) override
    {
        return mList->Add(index, Box(value));
    }

    ECode GetAt(
        /* [in] */ Integer index,
        /* [out] */ Integer& value) override
    {
        AutoPtr<IInterface> obj;
        FAIL_RETURN(mList->Get(index, obj));
        if (nullptr == obj) {
            value = kNoElement;
            return NOERROR;
        }
        value = CoreUtils::Unbox(IInteger::Probe(obj));
        return NOERROR;
    }

    ECode SetAt(
        /* [in] */ Integer index,
        /* [in] */ Integer value,
        /* [out] */ Integer& previous) override
    {
        AutoPtr<IInterface> prevObj;
        FAIL_RETURN(mList->Set(index, Box(value), &prevObj));
        if (nullptr == prevObj) {
            previous = kNoElement;
            return NOERROR;
        }
        previous = CoreUtils::Unbox(IInteger::Probe(prevObj));
        return NOERROR;
    }

    ECode RemoveAt(
        /* [in] */ Integer index,
        /* [out] */ Integer& removed) override
    {
        AutoPtr<IInterface> obj;
        FAIL_RETURN(mList->Remove(index, &obj));
        if (nullptr == obj) {
            removed = kNoElement;
            return NOERROR;
        }
        removed = CoreUtils::Unbox(IInteger::Probe(obj));
        return NOERROR;
    }

    ECode RemoveValue(
        /* [in] */ Integer value,
        /* [out] */ Boolean& changed) override
    {
        return mList->Remove(Box(value), &changed);
    }

    ECode IndexOfValue(
        /* [in] */ Integer value,
        /* [out] */ Integer& index) override
    {
        return mList->IndexOf(Box(value), index);
    }

    ECode LastIndexOfValue(
        /* [in] */ Integer value,
        /* [out] */ Integer& index) override
    {
        return mList->LastIndexOf(Box(value), index);
    }

    ECode ContainsValue(
        /* [in] */ Integer value,
        /* [out] */ Boolean& has) override
    {
        return mList->Contains(Box(value), has);
    }

    ECode ClearAll() override
    {
        return mList->Clear();
    }

    ECode GetWalker(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return mList->GetIterator(it);
    }

    ECode SubList(
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out] */ AutoPtr<IList>& sub) override
    {
        return mList->SubList(from, to, sub);
    }

    ECode AddItself(
        /* [out] */ Boolean& changed) override
    {
        AutoPtr<ICollection> self = ICollection::Probe(mList);
        return mList->AddAll(self, &changed);
    }

private:
    AutoPtr<IArrayList> mList;
};

class VectorUnder
    : public ListUnder
{
public:
    VectorUnder()
    {
        CVector::New(IID_IVector, (IInterface**)&mList);
    }

    const char* Name() override
    {
        return "Vector";
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        return mList->GetSize(size);
    }

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override
    {
        return mList->IsEmpty(empty);
    }

    ECode Append(
        /* [in] */ Integer value) override
    {
        Boolean changed = false;
        return mList->Add(Box(value), &changed);
    }

    ECode InsertAt(
        /* [in] */ Integer index,
        /* [in] */ Integer value) override
    {
        return mList->Add(index, Box(value));
    }

    ECode GetAt(
        /* [in] */ Integer index,
        /* [out] */ Integer& value) override
    {
        AutoPtr<IInterface> obj;
        FAIL_RETURN(mList->Get(index, obj));
        if (nullptr == obj) {
            value = kNoElement;
            return NOERROR;
        }
        value = CoreUtils::Unbox(IInteger::Probe(obj));
        return NOERROR;
    }

    ECode SetAt(
        /* [in] */ Integer index,
        /* [in] */ Integer value,
        /* [out] */ Integer& previous) override
    {
        AutoPtr<IInterface> prevObj;
        FAIL_RETURN(mList->Set(index, Box(value), &prevObj));
        if (nullptr == prevObj) {
            previous = kNoElement;
            return NOERROR;
        }
        previous = CoreUtils::Unbox(IInteger::Probe(prevObj));
        return NOERROR;
    }

    ECode RemoveAt(
        /* [in] */ Integer index,
        /* [out] */ Integer& removed) override
    {
        AutoPtr<IInterface> obj;
        FAIL_RETURN(mList->Remove(index, &obj));
        if (nullptr == obj) {
            removed = kNoElement;
            return NOERROR;
        }
        removed = CoreUtils::Unbox(IInteger::Probe(obj));
        return NOERROR;
    }

    ECode RemoveValue(
        /* [in] */ Integer value,
        /* [out] */ Boolean& changed) override
    {
        return mList->Remove(Box(value), &changed);
    }

    ECode IndexOfValue(
        /* [in] */ Integer value,
        /* [out] */ Integer& index) override
    {
        return mList->IndexOf(Box(value), index);
    }

    ECode LastIndexOfValue(
        /* [in] */ Integer value,
        /* [out] */ Integer& index) override
    {
        return mList->LastIndexOf(Box(value), index);
    }

    ECode ContainsValue(
        /* [in] */ Integer value,
        /* [out] */ Boolean& has) override
    {
        return mList->Contains(Box(value), has);
    }

    ECode ClearAll() override
    {
        return mList->Clear();
    }

    ECode GetWalker(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return mList->GetIterator(it);
    }

    ECode SubList(
        /* [in] */ Integer from,
        /* [in] */ Integer to,
        /* [out] */ AutoPtr<IList>& sub) override
    {
        return mList->SubList(from, to, sub);
    }

    ECode AddItself(
        /* [out] */ Boolean& changed) override
    {
        AutoPtr<ICollection> self = ICollection::Probe(mList);
        return mList->AddAll(self, &changed);
    }

private:
    AutoPtr<IVector> mList;
};

/**
 * Whether the list says what the model says, in every way it can be asked.
 * Called after every step, not once at the end of the story.
 */
void ExpectSameAs(
    /* [in] */ ListUnder* list,
    /* [in] */ const std::vector<Integer>& model,
    /* [in] */ const std::string& where)
{
    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size)) << where;
    ASSERT_EQ((Integer)model.size(), size) << where;

    Boolean empty = true;
    ASSERT_EQ(NOERROR, list->IsEmpty(empty)) << where;
    ASSERT_EQ(model.empty(), (bool)empty) << where;

    for (Integer i = 0;  i < size;  i++) {
        Integer value = -1;
        ASSERT_EQ(NOERROR, list->GetAt(i, value)) << where << " at " << i;
        ASSERT_EQ(model[i], value) << where << " at " << i;
    }

    /**
     * Asked about a value that is in it, one that is not, and the two places
     * a value that is in it twice is in.
     */
    for (Integer v = 0;  v < 4;  v++) {
        Boolean has = true;
        ASSERT_EQ(NOERROR, list->ContainsValue(v, has)) << where;
        Integer inModel = -1;
        for (Integer i = 0;  i < (Integer)model.size();  i++) {
            if (model[i] == v) {
                inModel = i;
                break;
            }
        }
        ASSERT_EQ(inModel >= 0, (bool)has) << where << " contains " << v;

        Integer index = -2;
        ASSERT_EQ(NOERROR, list->IndexOfValue(v, index)) << where;
        ASSERT_EQ(inModel, index) << where << " indexOf " << v;

        Integer lastInModel = -1;
        for (Integer i = 0;  i < (Integer)model.size();  i++) {
            if (model[i] == v) {
                lastInModel = i;
            }
        }
        Integer last = -2;
        ASSERT_EQ(NOERROR, list->LastIndexOfValue(v, last)) << where;
        ASSERT_EQ(lastInModel, last) << where << " lastIndexOf " << v;
    }
}

/**
 * One story told about one list. Every step is something a caller can do,
 * including the steps that ask for an index that is not there - those are
 * refused, and the point of asking them mid-story is that the list is not
 * empty and not freshly made when they are asked.
 */
void TellStory(
    /* [in] */ ListUnder* list,
    /* [in] */ unsigned int seed,
    /* [in] */ Integer steps)
{
    std::vector<Integer> model;
    std::mt19937 gen(seed);

    for (Integer step = 0;  step < steps;  step++) {
        std::string where = std::string(list->Name()) + " seed " +
                            std::to_string(seed) + " step " +
                            std::to_string(step);
        Integer size = (Integer)model.size();

        /**
         * An index a caller may name: mostly one that is in the list, and
         * sometimes one that was in it before the last step, or one past
         * either end, or one that is not an index at all.
         */
        Integer index;
        switch (gen() % 8) {
            case 0:
                index = -1;
                break;
            case 1:
                index = size + 1;
                break;
            case 2:
                index = IInteger::MAX_VALUE;
                break;
            case 3:
                index = IInteger::MIN_VALUE;
                break;
            default:
                index = (size > 0) ? (Integer)(gen() % (size + 1)) : 0;
                break;
        }

        Integer value = (Integer)(gen() % 4);

        switch (gen() % 15) {
            case 0: {
                EXPECT_EQ(NOERROR, list->Append(value)) << where;
                model.push_back(value);
                break;
            }
            case 1: {
                ECode ec = list->InsertAt(index, value);
                if ((index >= 0) && (index <= size)) {
                    EXPECT_EQ(NOERROR, ec) << where;
                    model.insert(model.begin() + index, value);
                }
                else {
                    EXPECT_TRUE(FAILED(ec)) << where << " insert at " << index;
                }
                break;
            }
            case 2: {
                if (size > 0) {
                    Integer at = (Integer)(gen() % size);
                    Integer got = -1;
                    EXPECT_EQ(NOERROR, list->GetAt(at, got)) << where;
                    EXPECT_EQ(model[at], got) << where;
                }
                break;
            }
            case 3: {
                ECode ec = NOERROR;
                Integer previous = -1;
                ec = list->SetAt(index, value, previous);
                if ((index >= 0) && (index < size)) {
                    EXPECT_EQ(NOERROR, ec) << where;
                    EXPECT_EQ(model[index], previous) << where;
                    model[index] = value;
                }
                else {
                    EXPECT_TRUE(FAILED(ec)) << where << " set at " << index;
                }
                break;
            }
            case 4: {
                Integer removed = -1;
                ECode ec = list->RemoveAt(index, removed);
                if ((index >= 0) && (index < size)) {
                    EXPECT_EQ(NOERROR, ec) << where;
                    EXPECT_EQ(model[index], removed) << where;
                    model.erase(model.begin() + index);
                }
                else {
                    EXPECT_TRUE(FAILED(ec)) << where << " remove at " << index;
                }
                break;
            }
            case 5: {
                Boolean changed = false;
                EXPECT_EQ(NOERROR, list->RemoveValue(value, changed)) << where;
                Boolean inModel = false;
                for (Integer i = 0;  i < (Integer)model.size();  i++) {
                    if (model[i] == value) {
                        model.erase(model.begin() + i);
                        inModel = true;
                        break;
                    }
                }
                EXPECT_EQ(inModel, (bool)changed) << where;
                break;
            }
            case 6: {
                Integer at = -2;
                EXPECT_EQ(NOERROR, list->IndexOfValue(value, at)) << where;
                break;
            }
            case 7: {
                Boolean has = false;
                EXPECT_EQ(NOERROR, list->ContainsValue(value, has)) << where;
                break;
            }
            case 8: {
                if ((gen() % 40) == 0) {
                    EXPECT_EQ(NOERROR, list->ClearAll()) << where;
                    model.clear();
                }
                break;
            }
            case 10: {
                /**
                 * A piece of it: whatever the two ends are, either the piece
                 * that is between them is handed over, or the two ends are
                 * refused - and the piece has to be what is really there,
                 * not what was there before the last step.
                 */
                Integer from = (size > 0) ? (Integer)(gen() % (size + 1))
                                          : (Integer)(gen() % 3) - 1;
                Integer to = (size > 0) ? (Integer)(gen() % (size + 1))
                                        : (Integer)(gen() % 3) - 1;
                AutoPtr<IList> sub;
                ECode ec = list->SubList(from, to, sub);
                if ((from >= 0) && (to >= from) && (to <= size)) {
                    ASSERT_EQ(NOERROR, ec) << where;
                    ASSERT_TRUE(nullptr != sub) << where;
                    Integer subSize = -1;
                    ASSERT_EQ(NOERROR, sub->GetSize(subSize)) << where;
                    ASSERT_EQ(to - from, subSize) << where;
                    for (Integer i = from;  i < to;  i++) {
                        AutoPtr<IInterface> obj;
                        ASSERT_EQ(NOERROR, sub->Get(i - from, obj)) << where;
                        Integer got = (nullptr == obj) ? kNoElement
                                        : CoreUtils::Unbox(IInteger::Probe(obj));
                        ASSERT_EQ(model[i], got) << where;
                    }
                }
                else {
                    EXPECT_TRUE(FAILED(ec)) << where << " subList " << from
                                            << ".." << to;
                }
                break;
            }
            case 11: {
                /**
                 * A walk over it: everything in it once, in the order it is
                 * in, and then the walk is over. A walk that never ends is a
                 * walk nobody asked for.
                 */
                AutoPtr<IIterator> it;
                ASSERT_EQ(NOERROR, list->GetWalker(it)) << where;
                ASSERT_TRUE(nullptr != it) << where;
                Integer seen = 0;
                Boolean has = false;
                while (SUCCEEDED(it->HasNext(has)) && has) {
                    AutoPtr<IInterface> obj;
                    ASSERT_EQ(NOERROR, it->Next(obj)) << where;
                    ASSERT_LT(seen, (Integer)model.size()) << where;
                    Integer got = (nullptr == obj) ? kNoElement
                                    : CoreUtils::Unbox(IInteger::Probe(obj));
                    ASSERT_EQ(model[seen], got) << where;
                    seen++;
                    ASSERT_GT(200000, seen) << where;
                }
                EXPECT_EQ((Integer)model.size(), seen) << where;
                break;
            }
            case 12: {
                if ((gen() % 30) == 0) {
                    /**
                     * Itself added to itself: a caller is allowed to say it,
                     * and what it asks of the list is to read while it is
                     * being written. Either it is done, and everything is in
                     * it twice, or it is refused - not half of one.
                     */
                    Boolean changed = false;
                    Integer before = (Integer)model.size();
                    EXPECT_EQ(NOERROR, list->AddItself(changed)) << where;
                    model.insert(model.end(), model.begin(), model.end());
                    EXPECT_EQ(before > 0, (bool)changed) << where;
                }
                break;
            }
            case 13: {
                /**
                 * An element that is no object at all: put in, asked for and
                 * taken out again like any other, and told apart from a place
                 * in the list where there is nothing.
                 */
                if ((gen() % 12) == 0) {
                    if ((gen() % 2) == 0) {
                        EXPECT_EQ(NOERROR, list->Append(kNoElement)) << where;
                        model.push_back(kNoElement);
                    }
                    else if (size > 0) {
                        Integer at = (Integer)(gen() % size);
                        Integer previous = 0;
                        EXPECT_EQ(NOERROR, list->SetAt(at, kNoElement,
                                                      previous)) << where;
                        model[at] = kNoElement;
                    }
                }
                break;
            }
            case 14: {
                Integer at = -2;
                EXPECT_EQ(NOERROR, list->IndexOfValue(value, at)) << where;
                Integer atNoElement = -2;
                EXPECT_EQ(NOERROR, list->IndexOfValue(kNoElement,
                                                     atNoElement)) << where;
                break;
            }
            default: {
                Integer at = -2;
                EXPECT_EQ(NOERROR, list->LastIndexOfValue(value, at)) << where;
                break;
            }
        }

        if (::testing::Test::HasFatalFailure()) {
            return;
        }
        ExpectSameAs(list, model, where);
        if (::testing::Test::HasFatalFailure()) {
            return;
        }
    }
}

unsigned int SeedAskedFor(
    /* [in] */ unsigned int fallback)
{
    const char* text = getenv("STATEFUL_SEED");
    if (nullptr == text) {
        return fallback;
    }
    return (unsigned int)strtoul(text, nullptr, 10);
}

Integer StepsAskedFor()
{
    const char* text = getenv("STATEFUL_STEPS");
    if (nullptr == text) {
        return 3000;
    }
    return (Integer)strtol(text, nullptr, 10);
}

} // namespace

TEST(StatefulList, ArrayListStaysWhatTheStoryMadeIt)
{
    const unsigned int seed = SeedAskedFor(20261004);
    printf("STATEFUL_SEED=%u\n", seed);

    ArrayListUnder list;
    ASSERT_TRUE(nullptr != list.Name());
    TellStory(&list, seed, StepsAskedFor());
}

TEST(StatefulList, VectorStaysWhatTheStoryMadeIt)
{
    const unsigned int seed = SeedAskedFor(20261004);
    printf("STATEFUL_SEED=%u\n", seed);

    VectorUnder list;
    ASSERT_TRUE(nullptr != list.Name());
    TellStory(&list, seed, StepsAskedFor());
}

TEST(StatefulList, TheSameStoryToldTwiceEndsTheSameWay)
{
    /**
     * The same seed twice over two lists of the same kind: whatever the story
     * is, it is the same story, and a list that is asked it twice cannot end
     * up two different ways - that would be a state nobody can reason about,
     * not an answer somebody can use.
     */
    ArrayListUnder first;
    ArrayListUnder second;
    TellStory(&first, 4242, 800);
    TellStory(&second, 4242, 800);

    Integer sizeOfFirst = -1;
    Integer sizeOfSecond = -1;
    ASSERT_EQ(NOERROR, first.GetSize(sizeOfFirst));
    ASSERT_EQ(NOERROR, second.GetSize(sizeOfSecond));
    EXPECT_EQ(sizeOfFirst, sizeOfSecond);

    for (Integer i = 0;  i < sizeOfFirst;  i++) {
        Integer a = -1;
        Integer b = -1;
        ASSERT_EQ(NOERROR, first.GetAt(i, a));
        ASSERT_EQ(NOERROR, second.GetAt(i, b));
        EXPECT_EQ(a, b);
    }
}

TEST(StatefulVector, SetSizeAskedForWhatItCannotBe)
{
    AutoPtr<IVector> vec;
    ASSERT_EQ(NOERROR, CVector::New(IID_IVector, (IInterface**)&vec));
    ASSERT_TRUE(nullptr != vec);

    vec->AddElement(Box(11));
    vec->AddElement(Box(22));
    vec->AddElement(Box(33));

    Integer size = -1;
    ASSERT_EQ(NOERROR, vec->GetSize(size));
    ASSERT_EQ(3, size);

    /**
     * A size that is less than nothing, and one that a table cannot be: both
     * refused, and what is in it left as it is. The second of these is the
     * one that used to be answered by touching thirty thousand million bytes
     * of nothing one page after another.
     */
    EXPECT_TRUE(FAILED(vec->SetSize(-1)));
    EXPECT_TRUE(FAILED(vec->SetSize(IInteger::MIN_VALUE)));
    EXPECT_TRUE(FAILED(vec->SetSize(IInteger::MAX_VALUE)));
    ASSERT_EQ(NOERROR, vec->GetSize(size));
    EXPECT_EQ(3, size);

    /**
     * Smaller: what is left is the front of it, and what is past the new end
     * is not asked about again.
     */
    ASSERT_EQ(NOERROR, vec->SetSize(2));
    ASSERT_EQ(NOERROR, vec->GetSize(size));
    EXPECT_EQ(2, size);
    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, vec->Get(0, obj));
    EXPECT_EQ(11, CoreUtils::Unbox(IInteger::Probe(obj)));
    ASSERT_EQ(NOERROR, vec->Get(1, obj));
    EXPECT_EQ(22, CoreUtils::Unbox(IInteger::Probe(obj)));
    EXPECT_TRUE(FAILED(vec->Get(2, obj)));

    /**
     * Larger: room is made, the old ones are still the old ones, and what is
     * in the room that was made is nothing at all - which is a thing that can
     * be asked for and answered, not a thing that cannot be asked about.
     */
    ASSERT_EQ(NOERROR, vec->SetSize(5));
    ASSERT_EQ(NOERROR, vec->GetSize(size));
    EXPECT_EQ(5, size);
    ASSERT_EQ(NOERROR, vec->Get(0, obj));
    EXPECT_EQ(11, CoreUtils::Unbox(IInteger::Probe(obj)));
    ASSERT_EQ(NOERROR, vec->Get(3, obj));
    EXPECT_TRUE(nullptr == obj);

    /**
     * Nothing at all: empty, and asking about any of it is refused rather
     * than answered with whatever is still lying there.
     */
    ASSERT_EQ(NOERROR, vec->SetSize(0));
    ASSERT_EQ(NOERROR, vec->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    ASSERT_EQ(NOERROR, vec->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_TRUE(FAILED(vec->Get(0, obj)));
}

//=========================================================================
// The same question asked of a map.
//
// A map is asked about a key, and the answer is either what is under that
// key or nothing - and "nothing" is two different things a caller has to be
// able to tell apart: no such key, and a key that is there with nothing under
// it. A story of puts, removes and overwrites is where those two get
// confused, and where a key that is not a key at all - no object whatsoever -
// is either answered or refused.
//=========================================================================

namespace {

/**
 * Nothing under a key, in the model. Distinct from every value a story uses,
 * because "there is no such key" and "there is such a key with nothing under
 * it" are answers a caller tells apart.
 */
const Integer kNothingUnderIt = -777;
/** The key that is no object at all, in the model. */
const Integer kNoKeyAtAll = -1;

class MapUnder
{
public:
    virtual ~MapUnder() {}

    virtual const char* Name() = 0;
    virtual ECode GetSize(Integer& size) = 0;
    virtual ECode IsEmpty(Boolean& empty) = 0;
    virtual ECode Put(Integer key, Integer value, Boolean nullKey,
                                        Boolean nullValue) = 0;
    virtual ECode PutIfAbsent(Integer key, Integer value) = 0;
    virtual ECode Remove(Integer key, Boolean nullKey) = 0;
    virtual ECode Get(Integer key, Boolean nullKey, Integer& value,
                                        Boolean& there) = 0;
    virtual ECode ContainsKey(Integer key, Boolean nullKey,
                                        Boolean& has) = 0;
    virtual ECode ContainsValue(Integer value, Boolean& has) = 0;
    virtual ECode GetKeys(AutoPtr<ISet>& keys) = 0;
    virtual ECode ClearAll() = 0;
};

class HashMapUnder
    : public MapUnder
{
public:
    HashMapUnder()
    {
        CHashMap::New(IID_IMap, (IInterface**)&mMap);
    }

    const char* Name() override
    {
        return "HashMap";
    }

    ECode GetSize(Integer& size) override
    {
        return mMap->GetSize(size);
    }

    ECode IsEmpty(Boolean& empty) override
    {
        return mMap->IsEmpty(empty);
    }

    ECode Put(Integer key, Integer value, Boolean nullKey,
                                Boolean nullValue) override
    {
        return mMap->Put(nullKey ? nullptr : (IInterface*)Box(key),
                         nullValue ? nullptr : (IInterface*)Box(value));
    }

    ECode PutIfAbsent(Integer key, Integer value) override
    {
        return mMap->PutIfAbsent((IInterface*)Box(key),
                                 (IInterface*)Box(value));
    }

    ECode Remove(Integer key, Boolean nullKey) override
    {
        return mMap->Remove(nullKey ? nullptr : (IInterface*)Box(key));
    }

    ECode Get(Integer key, Boolean nullKey, Integer& value,
                                Boolean& there) override
    {
        AutoPtr<IInterface> got;
        FAIL_RETURN(mMap->Get(nullKey ? nullptr : (IInterface*)Box(key), got));
        if (nullptr == got) {
            value = kNothingUnderIt;
            there = false;
            return NOERROR;
        }
        value = CoreUtils::Unbox(IInteger::Probe(got));
        there = true;
        return NOERROR;
    }

    ECode ContainsKey(Integer key, Boolean nullKey, Boolean& has) override
    {
        return mMap->ContainsKey(nullKey ? nullptr : (IInterface*)Box(key),
                                 has);
    }

    ECode ContainsValue(Integer value, Boolean& has) override
    {
        return mMap->ContainsValue((IInterface*)Box(value), has);
    }

    ECode GetKeys(AutoPtr<ISet>& keys) override
    {
        return mMap->GetKeySet(keys);
    }

    ECode ClearAll() override
    {
        return mMap->Clear();
    }

private:
    AutoPtr<IMap> mMap;
};

class TreeMapUnder
    : public MapUnder
{
public:
    TreeMapUnder()
    {
        CTreeMap::New(IID_IMap, (IInterface**)&mMap);
    }

    const char* Name() override
    {
        return "TreeMap";
    }

    ECode GetSize(Integer& size) override
    {
        return mMap->GetSize(size);
    }

    ECode IsEmpty(Boolean& empty) override
    {
        return mMap->IsEmpty(empty);
    }

    ECode Put(Integer key, Integer value, Boolean nullKey,
                                Boolean nullValue) override
    {
        return mMap->Put(nullKey ? nullptr : (IInterface*)Box(key),
                         nullValue ? nullptr : (IInterface*)Box(value));
    }

    ECode PutIfAbsent(Integer key, Integer value) override
    {
        return mMap->PutIfAbsent((IInterface*)Box(key),
                                 (IInterface*)Box(value));
    }

    ECode Remove(Integer key, Boolean nullKey) override
    {
        return mMap->Remove(nullKey ? nullptr : (IInterface*)Box(key));
    }

    ECode Get(Integer key, Boolean nullKey, Integer& value,
                                Boolean& there) override
    {
        AutoPtr<IInterface> got;
        FAIL_RETURN(mMap->Get(nullKey ? nullptr : (IInterface*)Box(key), got));
        if (nullptr == got) {
            value = kNothingUnderIt;
            there = false;
            return NOERROR;
        }
        value = CoreUtils::Unbox(IInteger::Probe(got));
        there = true;
        return NOERROR;
    }

    ECode ContainsKey(Integer key, Boolean nullKey, Boolean& has) override
    {
        return mMap->ContainsKey(nullKey ? nullptr : (IInterface*)Box(key),
                                 has);
    }

    ECode ContainsValue(Integer value, Boolean& has) override
    {
        return mMap->ContainsValue((IInterface*)Box(value), has);
    }

    ECode GetKeys(AutoPtr<ISet>& keys) override
    {
        return mMap->GetKeySet(keys);
    }

    ECode ClearAll() override
    {
        return mMap->Clear();
    }

private:
    AutoPtr<IMap> mMap;
};

/**
 * Whether the map says what the model says: the same number of keys, the same
 * thing under each of them, and the same answer to "is this key in it".
 */
void ExpectMapSameAs(
    /* [in] */ MapUnder* map,
    /* [in] */ const std::map<Integer, Integer>& model,
    /* [in] */ const std::string& where)
{
    Integer size = -1;
    ASSERT_EQ(NOERROR, map->GetSize(size)) << where;
    ASSERT_EQ((Integer)model.size(), size) << where;

    Boolean empty = true;
    ASSERT_EQ(NOERROR, map->IsEmpty(empty)) << where;
    ASSERT_EQ(model.empty(), (bool)empty) << where;

    for (Integer k = 0;  k < 6;  k++) {
        /**
         * Whether the key is in it is asked of ContainsKey: a key that is in
         * it with nothing under it looks exactly like a key that is not in
         * it to Get, and the two have to stay told apart.
         */
        Boolean has = false;
        ASSERT_EQ(NOERROR, map->ContainsKey(k, false, has)) << where;
        auto found = model.find(k);
        ASSERT_EQ(model.end() != found, (bool)has) << where << " key " << k;

        Integer value = 0;
        Boolean there = false;
        ASSERT_EQ(NOERROR, map->Get(k, false, value, there)) << where;
        if (model.end() == found) {
            ASSERT_FALSE((bool)there) << where << " key " << k;
        }
        else if (kNothingUnderIt == found->second) {
            /**
             * In it, with nothing under it: Get answers nothing, and that is
             * the answer - not a key that is not there.
             */
            ASSERT_FALSE((bool)there) << where << " key " << k;
        }
        else {
            ASSERT_TRUE((bool)there) << where << " key " << k;
            ASSERT_EQ(found->second, value) << where << " key " << k;
        }
    }

    /**
     * The keys it says it has: as many as the model, and each of them one the
     * model has. The order is the map's own business, so they are walked and
     * counted rather than compared in the order they come out.
     */
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, map->GetKeys(keys)) << where;
    ASSERT_TRUE(nullptr != keys) << where;
    Integer keyCount = -1;
    ASSERT_EQ(NOERROR, keys->GetSize(keyCount)) << where;
    ASSERT_EQ((Integer)model.size(), keyCount) << where;

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, keys->GetIterator(it)) << where;
    ASSERT_TRUE(nullptr != it) << where;
    Integer seen = 0;
    Boolean more = false;
    while (SUCCEEDED(it->HasNext(more)) && more) {
        AutoPtr<IInterface> obj;
        ASSERT_EQ(NOERROR, it->Next(obj)) << where;
        /**
         * A key that is no object at all is one HashMap keeps - there is room
         * in it for exactly one such key - and it comes back out of a walk
         * the way it went in.
         */
        Integer key = (nullptr == obj) ? kNoKeyAtAll
                          : CoreUtils::Unbox(IInteger::Probe(obj));
        ASSERT_EQ(1, model.count(key)) << where << " walked key " << key;
        seen++;
        ASSERT_GT(200000, seen) << where;
    }
    EXPECT_EQ((Integer)model.size(), seen) << where;
}

/**
 * One story told about one map. The keys are few on purpose: a key that is
 * put again is the interesting case, not a key that is put once.
 */
void TellMapStory(
    /* [in] */ MapUnder* map,
    /* [in] */ unsigned int seed,
    /* [in] */ Integer steps)
{
    std::map<Integer, Integer> model;
    std::mt19937 gen(seed);

    for (Integer step = 0;  step < steps;  step++) {
        std::string where = std::string(map->Name()) + " seed " +
                            std::to_string(seed) + " step " +
                            std::to_string(step);
        Integer key = (Integer)(gen() % 6);
        Integer value = (Integer)(gen() % 4);

        switch (gen() % 9) {
            case 0: {
                Boolean nullValue = (0 == (gen() % 12));
                EXPECT_EQ(NOERROR, map->Put(key, value, false, nullValue))
                        << where;
                model[key] = nullValue ? kNothingUnderIt : value;
                break;
            }
            case 1: {
                /**
                 * A key that is not a key at all. Either the map keeps it -
                 * and then it has to answer for it - or it refuses it, and
                 * then it says so. What it may not do is read it.
                 */
                Boolean nullKey = (0 == (gen() % 10));
                ECode ec = map->Put(key, value, nullKey, false);
                if (nullKey) {
                    /**
                     * Either it is kept - and then it is a key like any
                     * other, and everything asked of a key has to be
                     * answered for it - or it is refused. Both are answers a
                     * caller can use; what is not one is keeping it and then
                     * not counting it.
                     */
                    printf("%s: no key at all put answered 0x%08x\n",
                           map->Name(), ec);
                    if (SUCCEEDED(ec)) {
                        model[kNoKeyAtAll] = value;
                    }
                }
                else {
                    EXPECT_EQ(NOERROR, ec) << where;
                    model[key] = value;
                }
                break;
            }
            case 2: {
                /**
                 * Put only if there is nothing under the key: after it, what
                 * is under the key is what was under it before if there was
                 * anything under it, and the new thing otherwise.
                 */
                Boolean wasThere = (0 != model.count(key));
                Integer previous = wasThere ? model[key] : 0;
                /**
                 * A key with nothing under it counts as a key that has
                 * nothing under it: there is nothing there to keep, so the
                 * new thing goes in.
                 */
                Boolean emptySlot = wasThere && (kNothingUnderIt == previous);
                EXPECT_EQ(NOERROR, map->PutIfAbsent(key, value)) << where;
                if ((! wasThere) || emptySlot) {
                    model[key] = value;
                }
                Integer now = 0;
                Boolean there = false;
                ASSERT_EQ(NOERROR, map->Get(key, false, now, there)) << where;
                EXPECT_EQ((wasThere && ! emptySlot) ? previous : value, now)
                        << where;
                break;
            }
            case 3: {
                Boolean wasThere = (0 != model.count(key));
                EXPECT_EQ(NOERROR, map->Remove(key, false)) << where;
                if (wasThere) {
                    model.erase(key);
                }
                break;
            }
            case 4: {
                Integer got = 0;
                Boolean there = false;
                EXPECT_EQ(NOERROR, map->Get(key, false, got, there)) << where;
                break;
            }
            case 5: {
                Boolean has = false;
                EXPECT_EQ(NOERROR, map->ContainsKey(key, false, has)) << where;
                break;
            }
            case 6: {
                Boolean has = false;
                EXPECT_EQ(NOERROR, map->ContainsValue(value, has)) << where;
                Boolean inModel = false;
                for (auto& pair : model) {
                    if (pair.second == value) {
                        inModel = true;
                    }
                }
                EXPECT_EQ((bool)inModel, (bool)has) << where;
                break;
            }
            case 7: {
                if ((gen() % 60) == 0) {
                    EXPECT_EQ(NOERROR, map->ClearAll()) << where;
                    model.clear();
                }
                break;
            }
            default: {
                /**
                 * Asked for a key that is not a key at all: answered about
                 * that, one way or the other - not about whatever happens to
                 * be lying where it looked.
                 */
                Integer got = 0;
                Boolean there = false;
                ECode ec = map->Get(key, true, got, there);
                printf("%s: no key at all asked for answered 0x%08x\n",
                       map->Name(), ec);
                break;
            }
        }

        if (::testing::Test::HasFatalFailure()) {
            return;
        }
        ExpectMapSameAs(map, model, where);
        if (::testing::Test::HasFatalFailure()) {
            return;
        }
    }
}

} // namespace

TEST(StatefulMap, HashMapStaysWhatTheStoryMadeIt)
{
    const unsigned int seed = SeedAskedFor(20261004);
    printf("STATEFUL_SEED=%u\n", seed);

    HashMapUnder map;
    ASSERT_TRUE(nullptr != map.Name());
    TellMapStory(&map, seed, StepsAskedFor());
}

TEST(StatefulMap, TreeMapStaysWhatTheStoryMadeIt)
{
    const unsigned int seed = SeedAskedFor(20261004);
    printf("STATEFUL_SEED=%u\n", seed);

    TreeMapUnder map;
    ASSERT_TRUE(nullptr != map.Name());
    TellMapStory(&map, seed, StepsAskedFor());
}

TEST(StatefulMap, TheSameStoryToldTwiceEndsTheSameWay)
{
    HashMapUnder first;
    HashMapUnder second;
    TellMapStory(&first, 909, 600);
    TellMapStory(&second, 909, 600);

    Integer sizeOfFirst = -1;
    Integer sizeOfSecond = -1;
    ASSERT_EQ(NOERROR, first.GetSize(sizeOfFirst));
    ASSERT_EQ(NOERROR, second.GetSize(sizeOfSecond));
    EXPECT_EQ(sizeOfFirst, sizeOfSecond);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
