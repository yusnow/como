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
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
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
