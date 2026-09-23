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

// What is here is what a randomized soak run found: the objects of RPC test
// component, made in this process and asked what they are, without having been
// sent anywhere first. Every other test of this component talks to it through
// the service, and the soak run was the first thing to make one of them here
// and ask it a question - which is when CParcelableTestObject answered with
// whatever the allocator had left in it.
//
// These are therefore the two cases the soak run was leaning on, written down
// so that they are asked every time and not by luck: what each of the two
// coclasses answers for a known input, and what the parcelable one answers
// before anything has been read into it.

#include "RPCTestUnit.h"

#include <comoapi.h>
#include <gtest/gtest.h>

using como::test::rpc::IID_ITestInterface;
using como::test::rpc::ITestInterface;

namespace {

/**
 * One object of the RPC test component, made here and not through the service:
 * the component, one of its coclasses, and a call on it with no channel in
 * between.
 */
AutoPtr<ITestInterface> MakeLocal(
    /* [in] */ const char* coclassName)
{
    AutoPtr<IMetaComponent> component;
    if (FAILED(CoGetComponentMetadata(CID_RPCTestUnit, nullptr, component)) ||
            (nullptr == component)) {
        return nullptr;
    }

    AutoPtr<IMetaCoclass> klass;
    if (FAILED(component->GetCoclass(String(coclassName), klass)) ||
            (nullptr == klass)) {
        return nullptr;
    }

    AutoPtr<IInterface> object;
    if (FAILED(klass->CreateObject(IID_ITestInterface, &object)) ||
            (nullptr == object)) {
        return nullptr;
    }

    return ITestInterface::Probe(object);
}

} // namespace

TEST(RpcTestUnitLocal, TestObjectAnswersWhatItsContractSays)
{
    AutoPtr<ITestInterface> object = MakeLocal("como::test::rpc::CTestObject");
    ASSERT_TRUE(nullptr != object) << "CTestObject could not be made here";

    Integer result = 0;
    EXPECT_EQ(NOERROR, object->TestMethod1(41, result));
    EXPECT_EQ(44, result);

    Integer value = 0;
    EXPECT_EQ(NOERROR, object->GetValue(value));
    EXPECT_EQ(12, value);
}

/**
 * What the randomized run found. A parcelable object carries the value that
 * was read into it, and one that has not been sent anywhere has had nothing
 * read into it - which used to mean it answered with an indeterminate value
 * rather than with the one thing it can honestly say.
 */
TEST(RpcTestUnitLocal, ParcelableObjectHasNothingReadIntoItYet)
{
    AutoPtr<ITestInterface> object =
            MakeLocal("como::test::rpc::CParcelableTestObject");
    ASSERT_TRUE(nullptr != object) << "CParcelableTestObject could not be made here";

    Integer value = -1;
    EXPECT_EQ(NOERROR, object->GetValue(value));
    EXPECT_EQ(0, value) << "a parcelable object that has not been read from a "
                           "parcel has to answer with a value of its own and "
                           "not with whatever was in the memory it was given";

    // The methods are still the ones of its own coclass: a value that has not
    // been read into the object says nothing about what it answers to a call.
    Integer result = 0;
    EXPECT_EQ(NOERROR, object->TestMethod1(41, result));
    EXPECT_EQ(47, result);
}

/**
 * The same two objects again, made and let go of in the order that found it:
 * what one is asked is not allowed to depend on what was let go of before it.
 */
TEST(RpcTestUnitLocal, AnswersDoNotDependOnWhatWasLetGoOfBefore)
{
    for (Integer round = 0;  round < 4;  round++) {
        AutoPtr<ITestInterface> test = MakeLocal("como::test::rpc::CTestObject");
        ASSERT_TRUE(nullptr != test);
        Integer result = 0;
        EXPECT_EQ(NOERROR, test->TestMethod1(round, result));
        EXPECT_EQ(round + 3, result);

        AutoPtr<ITestInterface> parcelable =
                MakeLocal("como::test::rpc::CParcelableTestObject");
        ASSERT_TRUE(nullptr != parcelable);
        Integer value = -1;
        EXPECT_EQ(NOERROR, parcelable->GetValue(value));
        EXPECT_EQ(0, value);

        result = 0;
        EXPECT_EQ(NOERROR, parcelable->TestMethod1(round, result));
        EXPECT_EQ(round + 6, result);
    }
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
