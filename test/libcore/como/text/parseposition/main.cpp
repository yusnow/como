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

// CParsePosition is the place a reading stands at: it holds where reading is
// to pick up and where it could not go on. It asks no questions about either,
// so a place beyond the end of a text, or one that steps backwards, is kept
// just as it is given.
#include "como/core/CoreUtils.h"
#include "como.text.CParsePosition.h"
#include "como.text.IParsePosition.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::text::CParsePosition;
using como::text::IID_IParsePosition;
using como::text::IParsePosition;

static AutoPtr<IParsePosition> NewParsePosition(
    /* [in] */ Integer index)
{
    AutoPtr<IParsePosition> position;
    EXPECT_EQ(NOERROR, CParsePosition::New(
            index, IID_IParsePosition, (IInterface**)&position));
    return position;
}

TEST(ParsePositionTest, ConstructorKeepsTheIndex)
{
    AutoPtr<IParsePosition> position = NewParsePosition(0);
    ASSERT_TRUE(position != nullptr);

    Integer index = -1;
    ASSERT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(0, index);

    // Reading has had no trouble yet, so no place of trouble is noted
    Integer errorIndex = 0;
    ASSERT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_EQ(-1, errorIndex);

    position = NewParsePosition(9);
    ASSERT_TRUE(position != nullptr);
    ASSERT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(9, index);
    ASSERT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_EQ(-1, errorIndex);
}

TEST(ParsePositionTest, IndexCanBeMoved)
{
    AutoPtr<IParsePosition> position = NewParsePosition(0);
    ASSERT_TRUE(position != nullptr);

    Integer index = -1;
    EXPECT_EQ(NOERROR, position->SetIndex(5));
    EXPECT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(5, index);

    EXPECT_EQ(NOERROR, position->SetIndex(23));
    EXPECT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(23, index);

    // A place past the end of the text is stated as readily as one inside it,
    // and so is one that steps backwards
    EXPECT_EQ(NOERROR, position->SetIndex(4096));
    EXPECT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(4096, index);

    EXPECT_EQ(NOERROR, position->SetIndex(0));
    EXPECT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(0, index);
}

TEST(ParsePositionTest, PlaceOfTroubleCanBeStatedAndForgotten)
{
    AutoPtr<IParsePosition> position = NewParsePosition(3);
    ASSERT_TRUE(position != nullptr);

    Integer errorIndex = 0;
    EXPECT_EQ(NOERROR, position->SetErrorIndex(7));
    EXPECT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_EQ(7, errorIndex);

    // Stating no place of trouble again is how a reading says it had none
    EXPECT_EQ(NOERROR, position->SetErrorIndex(-1));
    EXPECT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_EQ(-1, errorIndex);
}

TEST(ParsePositionTest, IndexAndPlaceOfTroubleAreKeptApart)
{
    AutoPtr<IParsePosition> position = NewParsePosition(4);
    ASSERT_TRUE(position != nullptr);

    Integer index = -1, errorIndex = 0;
    EXPECT_EQ(NOERROR, position->SetErrorIndex(4));

    // Both hold the same number, but they are two places, not one
    EXPECT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(4, index);
    EXPECT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_EQ(4, errorIndex);

    EXPECT_EQ(NOERROR, position->SetIndex(11));
    EXPECT_EQ(NOERROR, position->GetIndex(index));
    EXPECT_EQ(11, index);
    EXPECT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
    EXPECT_EQ(4, errorIndex);
}

TEST(ParsePositionTest, ReadingDoesNotChangeAnything)
{
    AutoPtr<IParsePosition> position = NewParsePosition(6);
    ASSERT_TRUE(position != nullptr);
    EXPECT_EQ(NOERROR, position->SetErrorIndex(8));

    for (Integer i = 0; i < 2; i++) {
        Integer index = -1, errorIndex = 0;
        ASSERT_EQ(NOERROR, position->GetIndex(index));
        ASSERT_EQ(NOERROR, position->GetErrorIndex(errorIndex));
        EXPECT_EQ(6, index);
        EXPECT_EQ(8, errorIndex);
    }
}

TEST(ParsePositionTest, EqualsComparesThePlacesTheyStandAt)
{
    AutoPtr<IParsePosition> position = NewParsePosition(5);
    AutoPtr<IParsePosition> samePlace = NewParsePosition(5);
    AutoPtr<IParsePosition> furtherOn = NewParsePosition(6);
    ASSERT_TRUE(position != nullptr && samePlace != nullptr && furtherOn != nullptr);

    // Two places are the same when they hold the same two numbers, so a
    // caller may ask whether a reading has moved on
    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(samePlace, same));
    EXPECT_TRUE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(furtherOn, same));
    EXPECT_FALSE(same);

    same = true;
    EXPECT_EQ(NOERROR, furtherOn->SetErrorIndex(2));
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(furtherOn, same));
    EXPECT_FALSE(same);

    // A thing that is not a place at all is not the same place
    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(
            CoreUtils::Box(String("5")), same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(nullptr, same));
    EXPECT_FALSE(same);
}

TEST(ParsePositionTest, GetHashCodeFollowsThePlace)
{
    AutoPtr<IParsePosition> position = NewParsePosition(5);
    AutoPtr<IParsePosition> samePlace = NewParsePosition(5);
    AutoPtr<IParsePosition> furtherOn = NewParsePosition(6);
    ASSERT_TRUE(position != nullptr && samePlace != nullptr && furtherOn != nullptr);

    Long hash = 0, sameHash = 0, furtherHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(samePlace)->GetHashCode(sameHash));
    ASSERT_EQ(NOERROR, IObject::Probe(furtherOn)->GetHashCode(furtherHash));

    EXPECT_EQ(hash, sameHash);
    EXPECT_NE(hash, furtherHash);

    // The number of a place is made of both the places it holds
    EXPECT_EQ(NOERROR, position->SetErrorIndex(1));
    Long hashWithTrouble = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->GetHashCode(hashWithTrouble));
    EXPECT_NE(hash, hashWithTrouble);
}

TEST(ParsePositionTest, ToStringNamesBothPlaces)
{
    AutoPtr<IParsePosition> position = NewParsePosition(3);
    ASSERT_TRUE(position != nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->ToString(desc));
    EXPECT_TRUE(desc.Contains(String("[mIndex=3, mErrorIndex=-1]")));

    EXPECT_EQ(NOERROR, position->SetIndex(12));
    EXPECT_EQ(NOERROR, position->SetErrorIndex(4));

    ASSERT_EQ(NOERROR, IObject::Probe(position)->ToString(desc));
    EXPECT_TRUE(desc.Contains(String("[mIndex=12, mErrorIndex=4]")));
}

TEST(ParsePositionTest, InterfacesAreProbeable)
{
    AutoPtr<IParsePosition> position = NewParsePosition(0);
    ASSERT_TRUE(position != nullptr);

    EXPECT_TRUE(IParsePosition::Probe(position) != nullptr);
    EXPECT_TRUE(position->Probe(IID_IParsePosition) != nullptr);
    EXPECT_TRUE(IParsePosition::Probe(nullptr) == nullptr);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
