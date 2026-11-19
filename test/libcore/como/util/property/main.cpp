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
#include "como.core.IInteger.h"
#include "como.util.CProperty.h"
#include "como.util.IProperty.h"
#include <comointfs.h>
#include <comoobj.h>
#include <gtest/gtest.h>
#include <string>
#include <thread>
#include <vector>

using namespace como;
using como::core::CoreUtils;
using como::core::IInteger;
using como::util::CProperty;
using como::util::IID_IProperty;
using como::util::IProperty;

namespace {

/** A number to publish. What the table stores is the object, not a copy. */
AutoPtr<IInteger> Number(
    /* [in] */ Integer value)
{
    return CoreUtils::Box(value);
}

/** The number an object carries, or -1 when it carries none. */
Integer IntegerIn(
    /* [in] */ IInterface* object)
{
    if (nullptr == object) {
        return -1;
    }

    IInteger* number = IInteger::Probe(object);
    return (nullptr == number) ? -1 : CoreUtils::Unbox(number);
}

/**
 * How many strong references an object has. Read without taking one of its
 * own, so what is counted is what the table and the callers hold and nothing
 * of this count itself.
 */
Integer CountOf(
    /* [in] */ IInterface* object)
{
    if (nullptr == object) {
        return -1;
    }

    IObject* face = IObject::Probe(object);
    if (nullptr == face) {
        return -1;
    }

    Object* bare = Object::From(face);
    return (nullptr == bare) ? -1 : bare->GetStrongCount();
}

/** A handle to the process's table. */
AutoPtr<IProperty> NewProperty()
{
    AutoPtr<IProperty> property;
    ECode ec = CProperty::New(IID_IProperty, (IInterface**)&property);
    EXPECT_EQ(NOERROR, ec) << "a handle to the table is not something that can fail";
    return property;
}

}  // namespace

/**
 * The table belongs to the process, not to one handle: what one case leaves
 * behind is what the next would read. Every case therefore starts and ends
 * with Clear, which empties every scope.
 */
class PropertyTest
    : public ::testing::Test
{
protected:
    void SetUp() override
    {
        mOne = NewProperty();
        mOther = NewProperty();
        ASSERT_NE(nullptr, mOne.Get());
        ASSERT_NE(nullptr, mOther.Get());
        ASSERT_EQ(NOERROR, mOne->Clear());
    }

    void TearDown() override
    {
        if (nullptr != mOne.Get()) {
            EXPECT_EQ(NOERROR, mOne->Clear());
        }
    }

protected:
    AutoPtr<IProperty> mOne;    // the handle most cases ask through
    AutoPtr<IProperty> mOther;  // a second handle, to show there is one table
};

TEST_F(PropertyTest, WhatIsPublishedIsTheObjectItself)
{
    AutoPtr<IInteger> seven = Number(7);
    ASSERT_EQ(NOERROR, mOne->Set("count", seven.Get()));

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, mOne->Get("count", got));
    EXPECT_EQ(static_cast<IInterface*>(seven.Get()), got.Get())
            << "the table hands back the reference it was given, not a copy of what it holds";
    EXPECT_EQ(7, IntegerIn(got.Get()));
}

TEST_F(PropertyTest, AKeyThatIsNotThereIsNotFound)
{
    AutoPtr<IInterface> got;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get("absent", got));
    EXPECT_EQ(nullptr, got.Get());

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(0, size) << "asking for what is not there does not put anything in";
}

TEST_F(PropertyTest, AKeyPutInTwiceKeepsTheSecondAnswer)
{
    AutoPtr<IInteger> one = Number(1);
    AutoPtr<IInteger> two = Number(2);
    ASSERT_EQ(NOERROR, mOne->Set("k", one.Get()));
    ASSERT_EQ(NOERROR, mOne->Set("k", two.Get()));

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, mOne->Get("k", got));
    EXPECT_EQ(2, IntegerIn(got.Get()));

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(1, size) << "a key put in twice is still one key";
}

TEST_F(PropertyTest, ASetOfNothingIsRefusedAndLeavesWhatWasThere)
{
    AutoPtr<IInteger> kept = Number(5);
    ASSERT_EQ(NOERROR, mOne->Set("k", kept.Get()));

    EXPECT_EQ(E_POINTER_NULL_EXCEPTION, mOne->Set("k", nullptr));

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, mOne->Get("k", got));
    EXPECT_EQ(5, IntegerIn(got.Get()))
            << "a refused Set does not disturb the table";

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(1, size);
}

TEST_F(PropertyTest, AnEmptyKeyIsRefusedAndNothingElseIsDisturbed)
{
    AutoPtr<IInteger> value = Number(3);
    AutoPtr<IInteger> kept = Number(4);
    ASSERT_EQ(NOERROR, mOne->Set("kept", kept.Get()));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->Set(String(""), value.Get()));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->Set(String(), value.Get()));

    AutoPtr<IInterface> got;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get("", got));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get(String(), got));

    Boolean removed = true;
    EXPECT_EQ(NOERROR, mOne->Remove("", removed));
    EXPECT_FALSE(removed);

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(1, size) << "a refused Set is not a key";
}

TEST_F(PropertyTest, RemoveAnswersWhetherItWasThere)
{
    AutoPtr<IInteger> value = Number(9);
    ASSERT_EQ(NOERROR, mOne->Set("k", value.Get()));

    Boolean removed = false;
    ASSERT_EQ(NOERROR, mOne->Remove("k", removed));
    EXPECT_TRUE(removed);

    EXPECT_EQ(NOERROR, mOne->Remove("k", removed));
    EXPECT_FALSE(removed) << "the second Remove found nothing to take out";

    AutoPtr<IInterface> got;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get("k", got));

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(0, size);
}

TEST_F(PropertyTest, TheTableHoldsAReferenceOfItsOwn)
{
    AutoPtr<IInteger> published = Number(11);
    EXPECT_EQ(1, CountOf(published.Get()));

    ASSERT_EQ(NOERROR, mOne->Set("k", published.Get()));
    EXPECT_EQ(2, CountOf(published.Get()))
            << "the table took a reference of its own; the caller keeps its own";

    AutoPtr<IInterface> handed;
    ASSERT_EQ(NOERROR, mOne->Get("k", handed));
    EXPECT_EQ(3, CountOf(published.Get()))
            << "a reference handed out is one more, owned by whoever asked for it";
    EXPECT_EQ(11, IntegerIn(handed.Get()));
}

TEST_F(PropertyTest, AReferenceTakenOutStaysValidAfterTheTableLetsGoOfIt)
{
    AutoPtr<IInteger> first = Number(7);
    ASSERT_EQ(NOERROR, mOne->Set("k", first.Get()));

    AutoPtr<IInterface> held;
    ASSERT_EQ(NOERROR, mOne->Get("k", held));
    EXPECT_EQ(7, IntegerIn(held.Get()));

    // Another value under the same key: the table lets go of the first one.
    AutoPtr<IInteger> second = Number(8);
    first = nullptr;
    ASSERT_EQ(NOERROR, mOne->Set("k", second.Get()));

    EXPECT_EQ(7, IntegerIn(held.Get()))
            << "a reference handed out before stays the caller's, not the table's";
    EXPECT_EQ(1, CountOf(held.Get()))
            << "only the caller is left holding it";

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, mOne->Get("k", got));
    EXPECT_EQ(8, IntegerIn(got.Get()));

    // And the same when the whole table goes: what the caller holds survives.
    ASSERT_EQ(NOERROR, mOne->Clear());
    EXPECT_EQ(7, IntegerIn(held.Get()));
    EXPECT_EQ(1, CountOf(held.Get()));
}

TEST_F(PropertyTest, ClearEmptiesEveryScope)
{
    AutoPtr<IInteger> value = Number(1);
    ASSERT_EQ(NOERROR, mOne->Set("process", value.Get()));
    ASSERT_EQ(NOERROR, mOne->SetIn(IProperty::SCOPE_SESSION, "session", value.Get()));
    ASSERT_EQ(NOERROR, mOne->SetIn(IProperty::SCOPE_RUNTIME, "runtime", value.Get()));

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(3, size);

    ASSERT_EQ(NOERROR, mOne->Clear());

    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IInterface> got;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get("process", got));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION,
            mOne->GetIn(IProperty::SCOPE_SESSION, "session", got));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION,
            mOne->GetIn(IProperty::SCOPE_RUNTIME, "runtime", got));
}

TEST_F(PropertyTest, TwoHandlesAreTwoHandlesToOneTable)
{
    AutoPtr<IInteger> value = Number(21);
    ASSERT_EQ(NOERROR, mOne->Set("shared", value.Get()));

    AutoPtr<IInterface> fromOther;
    ASSERT_EQ(NOERROR, mOther->Get("shared", fromOther));
    EXPECT_EQ(static_cast<IInterface*>(value.Get()), fromOther.Get())
            << "two handles, one table";

    Boolean removed = false;
    ASSERT_EQ(NOERROR, mOther->Remove("shared", removed));
    EXPECT_TRUE(removed);

    AutoPtr<IInterface> got;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get("shared", got))
            << "what one handle takes out the other no longer finds";
}

TEST_F(PropertyTest, AKeyInASessionIsPrivateUntilItsIdIsHandedOut)
{
    AutoPtr<IInteger> value = Number(31);
    ASSERT_EQ(NOERROR, mOne->SetIn(IProperty::SCOPE_SESSION, "mine", value.Get()));

    AutoPtr<IInterface> got;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get("mine", got))
            << "Get works in the process scope, and this key is not there";
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION,
            mOther->GetIn(IProperty::SCOPE_SESSION, "mine", got))
            << "two handles have two sessions of their own";

    ASSERT_EQ(NOERROR, mOne->GetIn(IProperty::SCOPE_SESSION, "mine", got));
    EXPECT_EQ(31, IntegerIn(got.Get()));

    Long mine = 0;
    ASSERT_EQ(NOERROR, mOne->GetOwnerId(IProperty::SCOPE_SESSION, mine));
    AutoPtr<IInterface> byOwner;
    ASSERT_EQ(NOERROR,
            mOther->GetInOwner(IProperty::SCOPE_SESSION, mine, "mine", byOwner))
            << "handing the id out is what sharing a session means";
    EXPECT_EQ(31, IntegerIn(byOwner.Get()));
}

TEST_F(PropertyTest, TheOwnerOfEachScope)
{
    Long process = -1;
    Long runtime = -1;
    Long context = -1;
    Long mine = -1;
    Long yours = -1;
    ASSERT_EQ(NOERROR, mOne->GetOwnerId(IProperty::SCOPE_PROCESS, process));
    ASSERT_EQ(NOERROR, mOne->GetOwnerId(IProperty::SCOPE_RUNTIME, runtime));
    ASSERT_EQ(NOERROR, mOne->GetOwnerId(IProperty::SCOPE_CONTEXT, context));
    ASSERT_EQ(NOERROR, mOne->GetOwnerId(IProperty::SCOPE_SESSION, mine));
    ASSERT_EQ(NOERROR, mOther->GetOwnerId(IProperty::SCOPE_SESSION, yours));

    EXPECT_EQ(0, process) << "the process scope belongs to no one in particular";
    EXPECT_EQ(runtime, context)
            << "one runtime means one context, so the two scopes share their owner today";
    EXPECT_NE(0, mine) << "a handle's own session is an id, and 0 is not one";
    EXPECT_NE(mine, yours) << "two handles have two sessions";

    Long first = 0;
    Long second = 0;
    ASSERT_EQ(NOERROR, mOne->NewSession(first));
    ASSERT_EQ(NOERROR, mOne->NewSession(second));
    EXPECT_NE(first, second) << "session ids are never reused";
    EXPECT_NE(mine, first) << "a new session is not the one a handle already has";
    EXPECT_NE(yours, first);
}

TEST_F(PropertyTest, TwoScopesThatShareOneOwnerStillDoNotSeeEachOther)
{
    AutoPtr<IInteger> value = Number(41);
    ASSERT_EQ(NOERROR, mOne->SetIn(IProperty::SCOPE_RUNTIME, "k", value.Get()));

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, mOne->GetIn(IProperty::SCOPE_RUNTIME, "k", got));
    EXPECT_EQ(41, IntegerIn(got.Get()));

    EXPECT_EQ(E_NOT_FOUND_EXCEPTION,
            mOne->GetIn(IProperty::SCOPE_CONTEXT, "k", got))
            << "a scope is a table of its own even when its owner is the same";
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get("k", got));
}

TEST_F(PropertyTest, AScopeOfAnotherOwnerIsItsOwnTable)
{
    Long session = 0;
    ASSERT_EQ(NOERROR, mOne->NewSession(session));

    AutoPtr<IInteger> value = Number(71);
    ASSERT_EQ(NOERROR,
            mOne->SetInOwner(IProperty::SCOPE_SESSION, session, "k", value.Get()));

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR,
            mOne->GetInOwner(IProperty::SCOPE_SESSION, session, "k", got));
    EXPECT_EQ(71, IntegerIn(got.Get()));

    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->GetIn(IProperty::SCOPE_SESSION, "k", got))
            << "a session made with NewSession is not the handle's own";

    Long other = 0;
    ASSERT_EQ(NOERROR, mOne->NewSession(other));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION,
            mOne->GetInOwner(IProperty::SCOPE_SESSION, other, "k", got));

    Integer size = -1;
    ASSERT_EQ(NOERROR,
            mOne->GetSizeInOwner(IProperty::SCOPE_SESSION, other, size));
    EXPECT_EQ(0, size);
    ASSERT_EQ(NOERROR,
            mOne->GetSizeInOwner(IProperty::SCOPE_SESSION, session, size));
    EXPECT_EQ(1, size);

    ASSERT_EQ(NOERROR, mOne->ClearInOwner(IProperty::SCOPE_SESSION, session));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION,
            mOne->GetInOwner(IProperty::SCOPE_SESSION, session, "k", got));
}

TEST_F(PropertyTest, HowManyKeysEachScopeHolds)
{
    Long session = 0;
    ASSERT_EQ(NOERROR, mOne->NewSession(session));

    AutoPtr<IInteger> value = Number(51);
    ASSERT_EQ(NOERROR, mOne->Set("a", value.Get()));
    ASSERT_EQ(NOERROR, mOne->Set("b", value.Get()));
    ASSERT_EQ(NOERROR, mOne->SetIn(IProperty::SCOPE_SESSION, "s", value.Get()));
    ASSERT_EQ(NOERROR, mOne->SetIn(IProperty::SCOPE_RUNTIME, "r", value.Get()));
    ASSERT_EQ(NOERROR, mOne->SetIn(IProperty::SCOPE_CONTEXT, "c", value.Get()));
    ASSERT_EQ(NOERROR,
            mOne->SetInOwner(IProperty::SCOPE_SESSION, session, "f", value.Get()));

    Integer total = -1;
    Integer process = -1;
    Integer sessionSize = -1;
    Integer runtime = -1;
    Integer context = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(total));
    ASSERT_EQ(NOERROR, mOne->GetSizeIn(IProperty::SCOPE_PROCESS, process));
    ASSERT_EQ(NOERROR, mOne->GetSizeIn(IProperty::SCOPE_SESSION, sessionSize));
    ASSERT_EQ(NOERROR, mOne->GetSizeIn(IProperty::SCOPE_RUNTIME, runtime));
    ASSERT_EQ(NOERROR, mOne->GetSizeIn(IProperty::SCOPE_CONTEXT, context));

    EXPECT_EQ(2, process);
    EXPECT_EQ(2, sessionSize)
            << "GetSizeIn counts every owner of the scope, its own session and the one named";
    EXPECT_EQ(1, runtime);
    EXPECT_EQ(1, context);
    EXPECT_EQ(6, total) << "GetSize counts every scope";
}

TEST_F(PropertyTest, EmptyingOneScopeLeavesTheOthers)
{
    Long session = 0;
    ASSERT_EQ(NOERROR, mOne->NewSession(session));

    AutoPtr<IInteger> value = Number(61);
    ASSERT_EQ(NOERROR, mOne->Set("process", value.Get()));
    ASSERT_EQ(NOERROR, mOne->SetIn(IProperty::SCOPE_SESSION, "mine", value.Get()));
    ASSERT_EQ(NOERROR,
            mOne->SetInOwner(IProperty::SCOPE_SESSION, session, "foreign", value.Get()));

    ASSERT_EQ(NOERROR, mOne->ClearIn(IProperty::SCOPE_PROCESS));

    Integer size = -1;
    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, mOne->GetSizeIn(IProperty::SCOPE_PROCESS, size));
    EXPECT_EQ(0, size);
    ASSERT_EQ(NOERROR, mOne->GetSizeIn(IProperty::SCOPE_SESSION, size));
    EXPECT_EQ(2, size) << "the session scope was not the one being emptied";
    EXPECT_EQ(NOERROR, mOne->GetIn(IProperty::SCOPE_SESSION, "mine", got));

    Long mine = 0;
    ASSERT_EQ(NOERROR, mOne->GetOwnerId(IProperty::SCOPE_SESSION, mine));
    ASSERT_EQ(NOERROR, mOne->ClearInOwner(IProperty::SCOPE_SESSION, mine));

    ASSERT_EQ(NOERROR, mOne->GetSizeIn(IProperty::SCOPE_SESSION, size));
    EXPECT_EQ(1, size) << "the session that was named is not the handle's own";
    ASSERT_EQ(NOERROR,
            mOne->GetInOwner(IProperty::SCOPE_SESSION, session, "foreign", got))
            << "and what it holds is untouched";

    ASSERT_EQ(NOERROR, mOne->ClearIn(IProperty::SCOPE_SESSION));

    Integer total = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(total));
    EXPECT_EQ(0, total);
}

TEST_F(PropertyTest, AScopeThatIsNotOneOfTheFourIsRefused)
{
    AutoPtr<IInteger> value = Number(81);
    const Integer unknown[] = { -1, 4, 99 };

    for (Integer scope : unknown) {
        AutoPtr<IInterface> got;
        Integer size = -1;
        Boolean removed = true;
        Long owner = -1;

        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->SetIn(scope, "k", value.Get()))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->GetIn(scope, "k", got))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->RemoveIn(scope, "k", removed))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->GetSizeIn(scope, size))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->ClearIn(scope))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->GetOwnerId(scope, owner))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                mOne->SetInOwner(scope, 0, "k", value.Get()))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                mOne->GetInOwner(scope, 0, "k", got))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                mOne->RemoveInOwner(scope, 0, "k", removed))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                mOne->GetSizeInOwner(scope, 0, size))
                << "scope " << scope;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, mOne->ClearInOwner(scope, 0))
                << "scope " << scope;
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(0, size) << "a refused call leaves nothing behind";
}

TEST_F(PropertyTest, AKeyIsAnyTextAndNotOnlyALetter)
{
    // A key with spaces, a tab and a run of UTF-8 bytes: keys are compared as
    // the text they are, and what is not the same text is not the same key.
    static const char* KEY = "the key\twith spaces and \xE4\xB8\xAD\xE6\x96\x87";
    AutoPtr<IInteger> value = Number(91);
    ASSERT_EQ(NOERROR, mOne->Set(String(KEY), value.Get()));

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, mOne->Get(String(KEY), got));
    EXPECT_EQ(91, IntegerIn(got.Get()));

    std::string longKey(4096, 'k');
    ASSERT_EQ(NOERROR, mOne->Set(String(longKey.c_str()), value.Get()));
    ASSERT_EQ(NOERROR, mOne->Get(String(longKey.c_str()), got));
    EXPECT_EQ(91, IntegerIn(got.Get()));

    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get(String("the key"), got));
    std::string shorter(longKey.c_str(), longKey.size() - 1);
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get(String(shorter.c_str()), got));

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(2, size);
}

TEST_F(PropertyTest, ManyThreadsPublishingAtOnceAllGetIn)
{
    const Integer threadCount = 8;
    const Integer keysEach = 25;
    std::vector<std::thread> threads;

    for (Integer t = 0;  t < threadCount;  t++) {
        threads.emplace_back([this, t]() {
            for (Integer i = 0;  i < keysEach;  i++) {
                AutoPtr<IInteger> value = Number(t * keysEach + i);
                String key = String::Format("key-%d-%d", t, i);
                EXPECT_EQ(NOERROR, mOne->Set(key, value.Get()));
            }
        });
    }
    for (std::thread& thread : threads) {
        thread.join();
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(threadCount * keysEach, size) << "nothing published at once was lost";

    for (Integer t = 0;  t < threadCount;  t++) {
        for (Integer i = 0;  i < keysEach;  i++) {
            AutoPtr<IInterface> got;
            ASSERT_EQ(NOERROR,
                    mOne->Get(String::Format("key-%d-%d", t, i), got));
            EXPECT_EQ(t * keysEach + i, IntegerIn(got.Get()));
        }
    }
}

TEST_F(PropertyTest, OneKeyPublishedAtOnceIsStillOneKey)
{
    const Integer threadCount = 8;
    std::vector<std::thread> threads;

    for (Integer t = 0;  t < threadCount;  t++) {
        threads.emplace_back([this, t]() {
            AutoPtr<IInteger> value = Number(t);
            for (Integer i = 0;  i < 200;  i++) {
                EXPECT_EQ(NOERROR, mOne->Set("one", value.Get()));
            }
        });
    }
    for (std::thread& thread : threads) {
        thread.join();
    }

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, mOne->Get("one", got));
    Integer answered = IntegerIn(got.Get());
    EXPECT_GE(answered, 0);
    EXPECT_LT(answered, threadCount) << "one of what was published is what came out";

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(1, size) << "however many threads put it in, it is one key";
}

TEST_F(PropertyTest, AKeyIsAsManyBytesAsItHoldsAndNotOnlyUpToTheFirstNothing)
{
    // A name with a NUL inside is three bytes long, and the text before that
    // NUL is another name: the table keeps them apart the way the String does.
    const char INSIDE[] = { 'a', '\0', 'b' };
    String withNul = String::FromBytes(INSIDE, 3);

    AutoPtr<IInteger> value = Number(97);
    ASSERT_EQ(NOERROR, mOne->Set(withNul, value.Get()));

    AutoPtr<IInterface> got;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get(String("a"), got))
            << "the name is three bytes, and the one before the NUL is another name";
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, mOne->Get(String("ab"), got));

    ASSERT_EQ(NOERROR, mOne->Get(withNul, got));
    EXPECT_EQ(97, IntegerIn(got.Get()));

    Integer size = -1;
    ASSERT_EQ(NOERROR, mOne->GetSize(size));
    EXPECT_EQ(1, size);
}
