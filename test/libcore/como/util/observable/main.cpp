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
#include "como/util/Observable.h"
#include "como.util.CObservable.h"
#include "como.util.IObservable.h"
#include "como.util.IObserver.h"
#include <comoobj.h>
#include <cstdlib>
#include <gtest/gtest.h>
#include <map>
#include <vector>

using namespace como;
using como::core::CoreUtils;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::SyncObject;
using como::util::CObservable;
using como::util::IID_IObservable;
using como::util::IID_IObserver;
using como::util::IObservable;
using como::util::IObserver;
using como::util::Observable;

namespace {

class TestObserver
    : public SyncObject
    , public IObserver
{
public:
    COMO_INTERFACE_DECL();

    ECode Update(
        /* [in] */ IObservable* o,
        /* [in] */ IInterface* arg) override;

    Integer mCount = 0;
    Boolean mRemoveSelf = false;
    AutoPtr<IObservable> mObservable;
    AutoPtr<IInterface> mArg;
};

COMO_INTERFACE_IMPL_1(TestObserver, SyncObject, IObserver);

ECode TestObserver::Update(
    /* [in] */ IObservable* o,
    /* [in] */ IInterface* arg)
{
    mCount++;
    mObservable = o;
    mArg = arg;
    if (mRemoveSelf) {
        o->DeleteObserver(this);
    }
    return NOERROR;
}

// Drives the state of an observable object, the way a subclass of
// java.util.Observable does.
class TestObservable
    : public Observable
{
public:
    void MarkChanged()
    {
        SetChanged();
    }
};

} // anonymous namespace

TEST(ObservableTest, TestAddAndDeleteObserver)
{
    AutoPtr<IObservable> observable;
    EXPECT_EQ(NOERROR, CObservable::New(IID_IObservable, (IInterface**)&observable));
    ASSERT_TRUE(observable != nullptr);

    Integer number;
    EXPECT_EQ(NOERROR, observable->CountObservers(number));
    EXPECT_EQ(0, number);

    Boolean changed;
    EXPECT_EQ(NOERROR, observable->HasChanged(changed));
    EXPECT_FALSE(changed);

    AutoPtr<TestObserver> observer = new TestObserver();
    EXPECT_EQ(NOERROR, observable->AddObserver(observer));
    observable->CountObservers(number);
    EXPECT_EQ(1, number);

    // The same observer is not registered twice
    EXPECT_EQ(NOERROR, observable->AddObserver(observer));
    observable->CountObservers(number);
    EXPECT_EQ(1, number);

    // Deleting an observer which was never added changes nothing
    AutoPtr<TestObserver> other = new TestObserver();
    EXPECT_EQ(NOERROR, observable->DeleteObserver(other));
    observable->CountObservers(number);
    EXPECT_EQ(1, number);

    EXPECT_EQ(NOERROR, observable->DeleteObserver(observer));
    observable->CountObservers(number);
    EXPECT_EQ(0, number);
    EXPECT_EQ(NOERROR, observable->DeleteObserver(observer));

    // DeleteObservers() removes them all at once
    observable->AddObserver(observer);
    observable->AddObserver(other);
    observable->CountObservers(number);
    EXPECT_EQ(2, number);
    EXPECT_EQ(NOERROR, observable->DeleteObservers());
    observable->CountObservers(number);
    EXPECT_EQ(0, number);
}

TEST(ObservableTest, TestNotifyObservers)
{
    TestObservable* impl = new TestObservable();
    ASSERT_EQ(NOERROR, impl->Constructor());

    AutoPtr<IObservable> observable = impl;
    ASSERT_TRUE(observable != nullptr);

    AutoPtr<TestObserver> first = new TestObserver();
    AutoPtr<TestObserver> second = new TestObserver();
    EXPECT_EQ(NOERROR, observable->AddObserver(first));
    EXPECT_EQ(NOERROR, observable->AddObserver(second));

    // Nothing is delivered while the observable did not change
    EXPECT_EQ(NOERROR, observable->NotifyObservers());
    EXPECT_EQ(0, first->mCount);
    EXPECT_EQ(0, second->mCount);

    Boolean changed;
    observable->HasChanged(changed);
    EXPECT_FALSE(changed);

    // Once the state changed, every observer is notified with the argument
    AutoPtr<IInterface> arg = CoreUtils::Box("changed");
    impl->MarkChanged();
    observable->HasChanged(changed);
    EXPECT_TRUE(changed);

    EXPECT_EQ(NOERROR, observable->NotifyObservers(arg));
    EXPECT_EQ(1, first->mCount);
    EXPECT_EQ(1, second->mCount);
    EXPECT_EQ(arg.Get(), first->mArg.Get());
    EXPECT_EQ(arg.Get(), second->mArg.Get());
    EXPECT_EQ(observable.Get(), first->mObservable.Get());

    // The changed flag is cleared once the observers were notified
    observable->HasChanged(changed);
    EXPECT_FALSE(changed);

    // A notification without an argument is delivered as well
    impl->MarkChanged();
    EXPECT_EQ(NOERROR, observable->NotifyObservers());
    EXPECT_EQ(2, first->mCount);
    EXPECT_EQ(2, second->mCount);
    EXPECT_TRUE(first->mArg == nullptr);

    // Removing an observer stops the notifications
    EXPECT_EQ(NOERROR, observable->DeleteObserver(second));
    impl->MarkChanged();
    EXPECT_EQ(NOERROR, observable->NotifyObservers());
    EXPECT_EQ(3, first->mCount);
    EXPECT_EQ(2, second->mCount);

    // An observer removing itself while being notified is harmless
    first->mRemoveSelf = true;
    impl->MarkChanged();
    EXPECT_EQ(NOERROR, observable->NotifyObservers());
    EXPECT_EQ(4, first->mCount);
    Integer number;
    observable->CountObservers(number);
    EXPECT_EQ(0, number);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//---- What java answers to a scripted telling ----

namespace {

/** What every observer of this run was told, in the order it was told. */
struct WhatTheObserversAreTold {
    String log;
    std::map<Integer, Integer> deletes;
    std::map<Integer, std::vector<Integer>> adds;
    std::vector<AutoPtr<IObserver>> made;
    Observable* observable = nullptr;
};

static WhatTheObserversAreTold told;

class ToldObserver
    : public SyncObject
    , public IObserver
{
public:
    COMO_INTERFACE_DECL();

    ToldObserver(
        /* [in] */ Integer name)
        : mName(name)
    {}

    Integer Name() const
    {
        return mName;
    }

    ECode Update(
        /* [in] */ IObservable* o,
        /* [in] */ IInterface* arg) override;

private:
    Integer mName;
};

COMO_INTERFACE_IMPL_1(ToldObserver, SyncObject, IObserver);

/** The observer with that name, made once and kept for the whole run. */
static AutoPtr<IObserver> ObserverNamed(
    /* [in] */ Integer name)
{
    for (AutoPtr<IObserver>& one : told.made) {
        if (((ToldObserver*)one.Get())->Name() == name) {
            return one;
        }
    }

    AutoPtr<ToldObserver> made = new ToldObserver(name);
    told.made.push_back(made);
    return made;
}

ECode ToldObserver::Update(
    /* [in] */ IObservable* o,
    /* [in] */ IInterface* arg)
{
    if (told.log.GetLength() > 0) {
        told.log += String(",");
    }
    told.log += String::Format("%d:", mName);
    told.log += (nullptr == arg) ? String("~") : Object::ToString(arg);

    auto toDelete = told.deletes.find(mName);
    if (toDelete != told.deletes.end()) {
        told.deletes.erase(toDelete);
        o->DeleteObserver(this);
    }

    auto toAdd = told.adds.find(mName);
    if (toAdd != told.adds.end()) {
        std::vector<Integer> others = toAdd->second;
        told.adds.erase(toAdd);
        for (Integer one : others) {
            told.observable->AddObserver(ObserverNamed(one));
        }
    }

    return NOERROR;
}

/** The observable a run is made over: only a subclass may mark it changed. */
class ToldObservable
    : public Observable
{
public:
    void MarkChanged()
    {
        SetChanged();
    }

    void MarkUnchanged()
    {
        ClearChanged();
    }
};

} // anonymous namespace

/**
 * One scripted telling, answered the way the java probe answers it.
 */
static String AskOfAnObservable(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<ToldObservable> observable = new ToldObservable();
    observable->Constructor();
    told.log = String("");
    told.deletes.clear();
    told.adds.clear();
    told.made.clear();
    told.observable = observable.Get();

    auto answer = [&out](const String& one) {
        if (out.GetLength() > 0) {
            out += String("|");
        }
        out += one;
    };
    auto take = [&]() {
        String text = (told.log.GetLength() == 0) ? String("-") : told.log;
        told.log = String("");
        return text;
    };

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        Integer colon = step.IndexOf(":");
        String op = (colon < 0) ? step : step.Substring(0, colon);
        String rest = (colon < 0) ? String("")
                                  : step.Substring(colon + 1, step.GetLength());

        if (op.Equals("o") || op.Equals("do")) {
            Integer at = 0;
            while (at < rest.GetLength()) {
                Integer comma = rest.IndexOf(",", at);
                if (comma < 0) {
                    comma = rest.GetLength();
                }
                Integer name = atoi(rest.Substring(at, comma).string());
                at = comma + 1;
                if (op.Equals("o")) {
                    observable->AddObserver(ObserverNamed(name));
                }
                else {
                    observable->DeleteObserver(ObserverNamed(name));
                }
            }
            answer(String("-"));
        }
        else if (op.Equals("dos")) {
            observable->DeleteObservers();
            answer(String("-"));
        }
        else if (op.Equals("sc")) {
            observable->MarkChanged();
            answer(String("-"));
        }
        else if (op.Equals("cc")) {
            observable->MarkUnchanged();
            answer(String("-"));
        }
        else if (op.Equals("hc")) {
            Boolean changed = false;
            observable->HasChanged(changed);
            answer(changed ? String("true") : String("false"));
        }
        else if (op.Equals("co")) {
            Integer number = -1;
            observable->CountObservers(number);
            answer(String::Format("%d", number));
        }
        else if (op.Equals("no")) {
            observable->NotifyObservers();
            answer(take());
        }
        else if (op.Equals("noa")) {
            AutoPtr<IInterface> arg;
            if (!rest.Equals("~")) {
                arg = CoreUtils::Box(atoi(rest.string()));
            }
            observable->NotifyObservers(arg);
            answer(take());
        }
        else if (op.Equals("lg")) {
            answer(take());
        }
        else if (op.Equals("selfdel")) {
            Integer at = 0;
            while (at < rest.GetLength()) {
                Integer comma = rest.IndexOf(",", at);
                if (comma < 0) {
                    comma = rest.GetLength();
                }
                Integer name = atoi(rest.Substring(at, comma).string());
                at = comma + 1;
                told.deletes[name] = name;
            }
            answer(String("-"));
        }
        else if (op.Equals("addnew")) {
            Integer at = rest.IndexOf(",");
            Integer who = atoi(rest.Substring(0, at).string());
            std::vector<Integer> others;
            Integer from2 = at + 1;
            while (from2 < rest.GetLength()) {
                Integer comma = rest.IndexOf(",", from2);
                if (comma < 0) {
                    comma = rest.GetLength();
                }
                others.push_back(atoi(rest.Substring(from2, comma).string()));
                from2 = comma + 1;
            }
            told.adds[who] = others;
            answer(String("-"));
        }
        else if (op.Equals("hg")) {
            answer(String("-"));
        }
        else {
            answer(String("!RuntimeException"));
        }
    }

    told.observable = nullptr;
    return out;
}

struct WhatJavaAnsweredOfAnObservable {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfAnObservable JAVA_ANSWERED_OF_AN_OBSERVABLE[] = {
    { "o:1,2,3;co;no;lg;hc", "-|3|-|-|false" },
    { "o:1,2,3;co;sc;no;lg;hc;lg", "-|3|-|3:~,2:~,1:~|-|false|-" },
    { "o:1,2,3;sc;noa:7;lg;hc;no;lg", "-|-|3:7,2:7,1:7|-|false|-|-" },
    { "o:1,2;o:1;co", "-|-|2" },
    { "o:1,2,3;do:2;co;sc;no;lg", "-|-|2|-|3:~,1:~|-" },
    { "o:1,2,3;dos;co;sc;no;lg", "-|-|0|-|-|-" },
    { "o:1,2;sc;no;no;lg;sc;no;lg", "-|-|2:~,1:~|-|-|-|2:~,1:~|-" },
    { "o:1,2;sc;cc;no;lg;hc", "-|-|-|-|-|false" },
    { "o:1,2,3;selfdel:3;sc;no;lg;co;sc;no;lg;co", "-|-|-|3:~,2:~,1:~|-|2|-|2:~,1:~|-|2" },
    { "o:1,2;addnew:1,3;sc;no;lg;co;sc;no;lg;co", "-|-|-|2:~,1:~|-|3|-|3:~,2:~,1:~|-|3" },
    { "o:1,2;do:9;co;hg", "-|-|2|-" },
    { "o:1;noa:~;lg;sc;noa:~;lg", "-|-|-|-|1:~|-" },
    { "o:2,1;sc;no;lg", "-|-|1:~,2:~|-" },
    { "o:1,2,3;sc;noa:5;lg;do:1;sc;noa:6;lg", "-|-|3:5,2:5,1:5|-|-|-|3:6,2:6|-" },
    { "o:1,2;selfdel:1;sc;noa:4;lg;co;sc;noa:5;lg", "-|-|-|2:4,1:4|-|1|-|2:5|-" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_AN_OBSERVABLE \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_AN_OBSERVABLE) / \
               sizeof(JAVA_ANSWERED_OF_AN_OBSERVABLE[0])))

TEST(ObservableTest, WhatJavaAnswersToEachOfTheseTellings)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_AN_OBSERVABLE;  i++) {
        String got = AskOfAnObservable(JAVA_ANSWERED_OF_AN_OBSERVABLE[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_AN_OBSERVABLE[i].answers, got.string())
                << "the telling: " << JAVA_ANSWERED_OF_AN_OBSERVABLE[i].spec;
    }
}

//-------------------------------------------------------------------------
// The remaining three questions of the Android suite's ObservableTest:
//   harmony-tests/src/test/java/org/apache/harmony/tests/java/util/
//   ObservableTest.java
// (Apache Harmony, Apache License 2.0.)
//-------------------------------------------------------------------------

namespace {

/**
 * An observable that answers that it changed without anything marking it,
 * which is what the Android suite's AlwaysChangedObservable does
 * (test_observableWithOverridenHasChanged, http://b/28797950). Android's
 * Observable asks hasChanged() rather than reading the field for exactly this
 * reason, and so does this one.
 */
class AlwaysChangedObservable
    : public Observable
{
public:
    ECode HasChanged(
        /* [out] */ Boolean& changed) override
    {
        changed = true;
        return NOERROR;
    }
};

} // anonymous namespace

TEST(ObservableTest, AnObservableThatAnswersItChangedIsNotified)
{
    AutoPtr<AlwaysChangedObservable> impl = new AlwaysChangedObservable();
    ASSERT_EQ(NOERROR, impl->Constructor());
    AutoPtr<IObservable> observable = impl;
    ASSERT_TRUE(observable != nullptr);

    AutoPtr<TestObserver> observer = new TestObserver();
    ASSERT_EQ(NOERROR, observable->AddObserver(observer));

    Boolean changed = false;
    ASSERT_EQ(NOERROR, observable->HasChanged(changed));
    EXPECT_TRUE(changed);

    // Nothing marked it changed, and the object says it is changed anyway:
    // what it says is what is acted on.
    EXPECT_EQ(NOERROR, observable->NotifyObservers());
    EXPECT_EQ(1, observer->mCount);
    EXPECT_EQ(observable.Get(), observer->mObservable.Get());

    // It is asked again on the next telling, and answers the same.
    EXPECT_EQ(NOERROR, observable->NotifyObservers());
    EXPECT_EQ(2, observer->mCount);
}

TEST(ObservableTest, NothingIsNotAnObserver)
{
    AutoPtr<TestObservable> impl = new TestObservable();
    ASSERT_EQ(NOERROR, impl->Constructor());
    AutoPtr<IObservable> observable = impl;
    ASSERT_TRUE(observable != nullptr);

    AutoPtr<TestObserver> observer = new TestObserver();
    ASSERT_EQ(NOERROR, observable->AddObserver(observer));

    // java answers NullPointerException and leaves the set alone.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, observable->AddObserver(nullptr));
    Integer number = -1;
    ASSERT_EQ(NOERROR, observable->CountObservers(number));
    EXPECT_EQ(1, number);

    // Deleting what is not there is not an error, and deleting nothing is
    // the same as deleting something that is not there.
    EXPECT_EQ(NOERROR, observable->DeleteObserver(nullptr));
    ASSERT_EQ(NOERROR, observable->CountObservers(number));
    EXPECT_EQ(1, number);
}
