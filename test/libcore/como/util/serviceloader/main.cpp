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

// ServiceLoader, the locator of the implementations of a service interface,
// had never been asked anything because it answered nothing at all: Load was
// a stub answering nullptr (mended 2026-11-01 for the charset providers, see
// docs §6.149). The truth for every answer is java.util.ServiceLoader.java:
// a loader is a live view of what is installed - an implementation installed
// after the loader was made is found too, one taken back is not found any
// more, and every enumeration starts afresh.

#include "como/core/SyncObject.h"
#include "como.core.IRunnable.h"
#include "como.util.IIterator.h"
#include "como.util.IServiceLoader.h"
#include "como/util/ServiceLoader.h"
#include <gtest/gtest.h>
#include <string>

using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::SyncObject;
using como::core::IID_IRunnable;
using como::core::IRunnable;
using como::util::IID_IServiceLoader;
using como::util::IIterator;
using como::util::IServiceLoader;
using como::util::ServiceLoader;

namespace {

/** An implementation of the service of these cases, told apart by its name. */
class AWorking
    : public SyncObject
    , public IRunnable
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ const char* name)
    {
        mName = name;
        return NOERROR;
    }

    ECode Run() override
    {
        mRan++;
        return NOERROR;
    }

    std::string mName;
    Integer mRan = 0;
};

COMO_INTERFACE_IMPL_1(AWorking, SyncObject, IRunnable);

/** What a working is offered as: its face as the service it serves. */
IInterface* AsRunnable(
    /* [in] */ AWorking* working)
{
    return (IInterface*)(IRunnable*)working;
}

/** Offers a working for as long as the holder lives. */
class AnOffering
{
public:
    AnOffering(
        /* [in] */ AWorking* working,
        /* [in] */ const InterfaceID& service = IID_IRunnable)
    {
        mRunnable = (IRunnable*)working;
        mService = service;
        ServiceLoader::AddService(service, AsRunnable(working));
    }

    ~AnOffering()
    {
        ServiceLoader::RemoveService(mService, mRunnable.Get());
    }

private:
    AutoPtr<IRunnable> mRunnable;
    InterfaceID mService;
};

/** How many implementations an enumeration of the loader answers. */
Integer HowManyOf(
    /* [in] */ IServiceLoader* loader)
{
    AutoPtr<IIterator> it;
    if (FAILED(loader->GetIterator(it)) || it == nullptr) {
        return -1;
    }
    Integer count = 0;
    Boolean hasNext = false;
    while (it->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> item;
        if (FAILED(it->Next(item))) {
            return -1;
        }
        count++;
    }
    return count;
}

}  // namespace

TEST(ServiceLoaderTest, WhatIsOfferedIsFoundInTheOrderItWasOffered)
{
    AutoPtr<AWorking> one = new AWorking();
    ASSERT_EQ(NOERROR, one->Constructor("one"));
    AutoPtr<AWorking> two = new AWorking();
    ASSERT_EQ(NOERROR, two->Constructor("two"));
    AnOffering first(one.Get());
    AnOffering second(two.Get());

    AutoPtr<IServiceLoader> loader = ServiceLoader::Load(IID_IRunnable);
    ASSERT_TRUE(loader != nullptr);
    EXPECT_EQ(2, HowManyOf(loader));

    // Offering the same working again does not make it two.
    ASSERT_EQ(NOERROR, ServiceLoader::AddService(IID_IRunnable, AsRunnable(one.Get())));
    EXPECT_EQ(2, HowManyOf(loader));

    // What was found is askable as the service it was offered for, and
    // running it runs the one that was offered.
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, loader->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    Boolean hasNext = false;
    ASSERT_EQ(NOERROR, it->HasNext(hasNext));
    ASSERT_TRUE(hasNext);
    AutoPtr<IInterface> item;
    ASSERT_EQ(NOERROR, it->Next(item));
    ASSERT_TRUE(item != nullptr);
    AutoPtr<IRunnable> working = IRunnable::Probe(item);
    ASSERT_TRUE(working != nullptr);
    ASSERT_EQ(NOERROR, working->Run());
    EXPECT_EQ(1, ((AWorking*)working.Get())->mRan);
}

TEST(ServiceLoaderTest, AWorkingOfferedLaterIsFoundByALoaderMadeBeforeIt)
{
    AutoPtr<IServiceLoader> loader = ServiceLoader::Load(IID_IRunnable);
    ASSERT_TRUE(loader != nullptr);
    Integer before = HowManyOf(loader);

    AutoPtr<AWorking> late = new AWorking();
    ASSERT_EQ(NOERROR, late->Constructor("late"));
    AnOffering offered(late.Get());
    // java's loader is a live view: what is installed after it was made is
    // found by the next enumeration.
    EXPECT_EQ(before + 1, HowManyOf(loader));

    // And a working taken back is no longer found.
    ServiceLoader::RemoveService(IID_IRunnable, AsRunnable(late.Get()));
    EXPECT_EQ(before, HowManyOf(loader));
    // Put it back so that the guard's own taking back finds it.
    ServiceLoader::AddService(IID_IRunnable, AsRunnable(late.Get()));
    (void)offered;
}

TEST(ServiceLoaderTest, EachEnumerationStartsAfresh)
{
    AutoPtr<AWorking> one = new AWorking();
    ASSERT_EQ(NOERROR, one->Constructor("one"));
    AnOffering offered(one.Get());
    AutoPtr<IServiceLoader> loader = ServiceLoader::Load(IID_IRunnable);
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IIterator> first;
    ASSERT_EQ(NOERROR, loader->GetIterator(first));
    ASSERT_TRUE(first != nullptr);
    Integer drained = 0;
    Boolean hasNext = false;
    while (first->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> item;
        ASSERT_EQ(NOERROR, first->Next(item));
        drained++;
    }
    ASSERT_LT(0, drained);
    // The first enumeration is used up; a second one is whole again.
    EXPECT_EQ(drained, HowManyOf(loader));

    // Reload answers, and what it leads to is the live view as well.
    EXPECT_EQ(NOERROR, loader->Reload());
    EXPECT_EQ(drained, HowManyOf(loader));
}

TEST(ServiceLoaderTest, AServiceNobodyOfferedIsAnsweredEmpty)
{
    AutoPtr<IServiceLoader> loader = ServiceLoader::Load(IID_IServiceLoader);
    ASSERT_TRUE(loader != nullptr);
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, loader->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    Boolean hasNext = true;
    ASSERT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_FALSE(hasNext);

    // What a loader is called is some text, never nothing.
    String text;
    ASSERT_EQ(NOERROR, loader->ToString(text));
    EXPECT_TRUE(text.string() != nullptr && text.GetLength() > 0);
}

TEST(ServiceLoaderTest, TheOfferingsAreKeptApartByService)
{
    AutoPtr<AWorking> working = new AWorking();
    ASSERT_EQ(NOERROR, working->Constructor("apart"));
    AnOffering offered(working.Get());
    // It is found as the service it was offered for, and not as another one.
    EXPECT_EQ(1, HowManyOf(ServiceLoader::Load(IID_IRunnable)));
    EXPECT_EQ(0, HowManyOf(ServiceLoader::Load(IID_IServiceLoader)));

    // Offering nothing is refused.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            ServiceLoader::AddService(IID_IRunnable, nullptr));
    // Taking back what was never offered is left alone.
    AutoPtr<AWorking> never = new AWorking();
    ASSERT_EQ(NOERROR, never->Constructor("never"));
    EXPECT_EQ(NOERROR,
            ServiceLoader::RemoveService(IID_IRunnable, AsRunnable(never.Get())));
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
