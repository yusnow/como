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

#include <gtest/gtest.h>

#include <comotypes.h>

#include "CFooBar.h"
#include "como.test.ICFooBarClassObject.h"

using namespace como;
using namespace como::test;

namespace como {
namespace test {

// Made by cdlc next to the class object of the coclass; it brings the class
// object up, which the object of the coclass holds a reference to, and is
// the way objects are made here: the component is linked into this program,
// so there is no NestedInterfaceTest.so the loader could open.
ECode GetCFooBarClassObject(
    /* [out] */ AutoPtr<IClassObject>& classObject);

} // namespace test
} // namespace como

static ECode NewCFooBar(
    /* [in] */ IFooBar::IFoo* foo,
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** object)
{
    AutoPtr<IClassObject> clsObject;
    ECode ec = GetCFooBarClassObject(clsObject);
    if (FAILED(ec)) {
        return ec;
    }
    return ICFooBarClassObject::Probe(clsObject)->CreateObject(foo, iid, object);
}

TEST(NestedInterfaceTest, NestedInterfaceIdsAreTheOnesOfTheCdl)
{
    EXPECT_STREQ("d7542341-9da2-4288-bca5-50cfebfe6700",
                 DumpUUID(IFooBar::GetInterfaceID().mUuid).string());
    EXPECT_STREQ("19cfe29d-55cd-4572-a1b0-9167103aff28",
                 DumpUUID(IFooBar::IFoo::GetInterfaceID().mUuid).string());
    EXPECT_STREQ("9b408e72-2787-4465-b03a-5ccbaf4cd2b8",
                 DumpUUID(IFooBar::IBar::GetInterfaceID().mUuid).string());
    EXPECT_STREQ("9050982a-7f29-4630-922f-55be9e6d437e",
                 DumpUUID(CID_CFooBar.mUuid).string());

    EXPECT_TRUE(IFooBar::GetInterfaceID() != IFooBar::IFoo::GetInterfaceID());
    EXPECT_TRUE(IFooBar::GetInterfaceID() != IFooBar::IBar::GetInterfaceID());
    EXPECT_TRUE(IFooBar::IFoo::GetInterfaceID() != IFooBar::IBar::GetInterfaceID());
}

TEST(NestedInterfaceTest, TheCoclassIsCreatedThroughEachNestedInterfaceId)
{
    AutoPtr<IInterface> fooObj;
    EXPECT_EQ(NOERROR, NewCFooBar(nullptr, IFooBar::IFoo::GetInterfaceID(), &fooObj));
    ASSERT_TRUE(fooObj != nullptr);

    InterfaceID iid;
    fooObj->GetInterfaceID(fooObj, iid);
    EXPECT_TRUE(iid == IFooBar::IFoo::GetInterfaceID());

    AutoPtr<IInterface> barObj;
    EXPECT_EQ(NOERROR, NewCFooBar(nullptr, IFooBar::IBar::GetInterfaceID(), &barObj));
    ASSERT_TRUE(barObj != nullptr);

    barObj->GetInterfaceID(barObj, iid);
    EXPECT_TRUE(iid == IFooBar::IBar::GetInterfaceID());
}

TEST(NestedInterfaceTest, TheInterfaceTheCoclassNestsTheOthersInIsNotImplemented)
{
    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_INTERFACE_NOT_FOUND_EXCEPTION,
              NewCFooBar(nullptr, IFooBar::GetInterfaceID(), &obj));
    EXPECT_TRUE(obj == nullptr);
}

TEST(NestedInterfaceTest, CallsOnBothNestedInterfacesReachTheCoclass)
{
    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, NewCFooBar(nullptr, IFooBar::IFoo::GetInterfaceID(), &obj));

    AutoPtr<IFooBar::IFoo> foo = IFooBar::IFoo::Probe(obj);
    AutoPtr<IFooBar::IBar> bar = IFooBar::IBar::Probe(obj);
    ASSERT_TRUE(foo != nullptr);
    ASSERT_TRUE(bar != nullptr);

    CFooBar::ResetCalls();
    EXPECT_EQ(NOERROR, foo->Foo1());
    EXPECT_EQ(NOERROR, foo->Foo2());
    EXPECT_EQ(NOERROR, bar->Bar1());
    EXPECT_EQ(NOERROR, bar->Bar2(foo));

    EXPECT_EQ(1, CFooBar::GetFoo1Calls());
    EXPECT_EQ(1, CFooBar::GetFoo2Calls());
    EXPECT_EQ(1, CFooBar::GetBar1Calls());
    EXPECT_EQ(1, CFooBar::GetBar2Calls());
    EXPECT_EQ(foo.Get(), CFooBar::GetLastFooOfBar2());
}

TEST(NestedInterfaceTest, BothNestedInterfacesAreHeldByOneAndTheSameObject)
{
    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, NewCFooBar(nullptr, IFooBar::IFoo::GetInterfaceID(), &obj));

    AutoPtr<IFooBar::IFoo> foo = IFooBar::IFoo::Probe(obj);
    AutoPtr<IFooBar::IBar> bar = IFooBar::IBar::Probe(obj);
    ASSERT_TRUE(foo != nullptr);
    ASSERT_TRUE(bar != nullptr);

    EXPECT_TRUE(IInterface::Equals(foo, bar));
    EXPECT_TRUE(IFooBar::IBar::Probe(foo) != nullptr);
    EXPECT_TRUE(IFooBar::IFoo::Probe(bar) != nullptr);

    // The coclass implements the two interfaces nested in IFooBar, not IFooBar.
    EXPECT_TRUE(obj->Probe(IFooBar::GetInterfaceID()) == nullptr);
}

TEST(NestedInterfaceTest, ProbeOfNoObjectAnswersNoInterface)
{
    EXPECT_TRUE(IFooBar::Probe(nullptr) == nullptr);
    EXPECT_TRUE(IFooBar::IFoo::Probe(nullptr) == nullptr);
    EXPECT_TRUE(IFooBar::IBar::Probe(nullptr) == nullptr);
}

TEST(NestedInterfaceTest, TheObjectIsHandedOverWithOneReference)
{
    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, NewCFooBar(nullptr, IFooBar::IFoo::GetInterfaceID(), &obj));

    EXPECT_EQ(2, obj->AddRef());
    EXPECT_EQ(1, obj->Release());
}

TEST(NestedInterfaceTest, TheConstructorOfTheCoclassTakesANestedInterface)
{
    AutoPtr<IInterface> fooObj;
    ASSERT_EQ(NOERROR, NewCFooBar(nullptr, IFooBar::IFoo::GetInterfaceID(), &fooObj));
    AutoPtr<IFooBar::IFoo> foo = IFooBar::IFoo::Probe(fooObj);
    ASSERT_TRUE(foo != nullptr);

    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, NewCFooBar(foo, IFooBar::IBar::GetInterfaceID(), &obj));
    ASSERT_TRUE(obj != nullptr);

    AutoPtr<IFooBar::IBar> bar = IFooBar::IBar::Probe(obj);
    ASSERT_TRUE(bar != nullptr);

    CFooBar::ResetCalls();
    EXPECT_EQ(NOERROR, bar->Bar2(foo));
    EXPECT_EQ(1, CFooBar::GetBar2Calls());
    EXPECT_EQ(foo.Get(), CFooBar::GetLastFooOfBar2());
}

TEST(NestedInterfaceTest, TheCoclassItselfAnswersBothNestedInterfaces)
{
    // The object of the coclass holds a reference to the class object, so the
    // class object has to be up before the object is made by hand.
    AutoPtr<IClassObject> clsObject;
    ASSERT_EQ(NOERROR, GetCFooBarClassObject(clsObject));

    AutoPtr<CFooBar> fooBar = new CFooBar();
    ASSERT_EQ(NOERROR, fooBar->Constructor(nullptr));

    AutoPtr<IInterface> foo = fooBar->Probe(IFooBar::IFoo::GetInterfaceID());
    AutoPtr<IInterface> bar = fooBar->Probe(IFooBar::IBar::GetInterfaceID());
    EXPECT_TRUE(foo != nullptr);
    EXPECT_TRUE(bar != nullptr);

    EXPECT_TRUE(fooBar->Probe(IFooBar::GetInterfaceID()) == nullptr);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
