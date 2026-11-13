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

// CFieldPosition is the question a caller asks of a working of texts: which
// part of the written text do you care about, and where was it written. The
// caller names the part either by the mark the working declares or by the
// working's own number for it, and the working answers through the caller it
// is given, which is made here and notes the places down.
#include "como/core/CoreUtils.h"
#include "como/core/SyncObject.h"
#include "como.text.CFieldPosition.h"
#include "como.text.IFieldPosition.h"
#include "como.text.IFormatField.h"
#include "como.text.IFormatFieldDelegate.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::IStringBuffer;
using como::core::SyncObject;
using como::text::CFieldPosition;
using como::text::IID_IFieldPosition;
using como::text::IID_IFormatField;
using como::text::IFieldPosition;
using como::text::IFormatField;
using como::text::IFormatFieldDelegate;

/* A mark of a part of a written text. The contract holds no calls of its own,
 * a mark is no more than something to be told apart from the other marks. */
class TestFormatField
    : public SyncObject
    , public IFormatField
{
public:
    COMO_INTERFACE_DECL();
};

COMO_INTERFACE_IMPL_1(TestFormatField, SyncObject, IFormatField);

static AutoPtr<IFormatField> NewFormatField()
{
    AutoPtr<IFormatField> field = new TestFormatField();
    return field;
}

static AutoPtr<IFieldPosition> NewFieldPosition(
    /* [in] */ Integer field)
{
    AutoPtr<IFieldPosition> position;
    EXPECT_EQ(NOERROR, CFieldPosition::New(
            field, IID_IFieldPosition, (IInterface**)&position));
    return position;
}

TEST(FieldPositionTest, ConstructorByFieldKeepsTheField)
{
    AutoPtr<IFieldPosition> position = NewFieldPosition(7);
    ASSERT_TRUE(position != nullptr);

    Integer field = 0;
    ASSERT_EQ(NOERROR, position->GetField(field));
    EXPECT_EQ(7, field);

    // The part was named by its number, so no mark stands for it
    AutoPtr<IFormatField> attribute;
    ASSERT_EQ(NOERROR, position->GetFieldAttribute(attribute));
    EXPECT_TRUE(attribute == nullptr);

    // Nothing has been written yet
    Integer index = -1;
    ASSERT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(0, index);
    ASSERT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(0, index);
}

TEST(FieldPositionTest, ConstructorByAttributeKeepsTheMark)
{
    AutoPtr<IFormatField> year = NewFormatField();
    ASSERT_TRUE(year != nullptr);

    AutoPtr<IFieldPosition> position;
    EXPECT_EQ(NOERROR, CFieldPosition::New(
            year, IID_IFieldPosition, (IInterface**)&position));
    ASSERT_TRUE(position != nullptr);

    AutoPtr<IFormatField> attribute;
    ASSERT_EQ(NOERROR, position->GetFieldAttribute(attribute));
    EXPECT_TRUE(attribute.Get() == year.Get());

    // Named by its mark, the part has no number of its own but the one that
    // says there is none
    Integer field = 0;
    ASSERT_EQ(NOERROR, position->GetField(field));
    EXPECT_EQ(-1, field);
}

TEST(FieldPositionTest, ConstructorByMarkAndFieldKeepsBoth)
{
    AutoPtr<IFormatField> month = NewFormatField();
    ASSERT_TRUE(month != nullptr);

    AutoPtr<IFieldPosition> position;
    EXPECT_EQ(NOERROR, CFieldPosition::New(
            month, 2, IID_IFieldPosition, (IInterface**)&position));
    ASSERT_TRUE(position != nullptr);

    AutoPtr<IFormatField> attribute;
    ASSERT_EQ(NOERROR, position->GetFieldAttribute(attribute));
    EXPECT_TRUE(attribute.Get() == month.Get());

    Integer field = 0;
    ASSERT_EQ(NOERROR, position->GetField(field));
    EXPECT_EQ(2, field);
}

TEST(FieldPositionTest, PlacesOfThePartCanBeStated)
{
    AutoPtr<IFieldPosition> position = NewFieldPosition(1);
    ASSERT_TRUE(position != nullptr);

    Integer index = -1;
    EXPECT_EQ(NOERROR, position->SetBeginIndex(2));
    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(2, index);

    EXPECT_EQ(NOERROR, position->SetEndIndex(9));
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(9, index);

    // A part that was not written at all is told by two places that are the
    // same, and a place before the start is stated as readily as one inside
    EXPECT_EQ(NOERROR, position->SetBeginIndex(-1));
    EXPECT_EQ(NOERROR, position->SetEndIndex(-1));
    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(-1, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(-1, index);
}

TEST(FieldPositionTest, EqualsComparesThePartAndThePlaces)
{
    AutoPtr<IFormatField> year = NewFormatField();
    AutoPtr<IFormatField> month = NewFormatField();
    ASSERT_TRUE(year != nullptr && month != nullptr);

    AutoPtr<IFieldPosition> position = NewFieldPosition(3);
    AutoPtr<IFieldPosition> sameQuestion = NewFieldPosition(3);
    AutoPtr<IFieldPosition> otherField = NewFieldPosition(4);
    ASSERT_TRUE(position != nullptr && sameQuestion != nullptr && otherField != nullptr);

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(sameQuestion, same));
    EXPECT_TRUE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(otherField, same));
    EXPECT_FALSE(same);

    // The places count as well as the part asked about
    same = true;
    EXPECT_EQ(NOERROR, sameQuestion->SetBeginIndex(1));
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(sameQuestion, same));
    EXPECT_FALSE(same);

    same = true;
    EXPECT_EQ(NOERROR, sameQuestion->SetBeginIndex(0));
    EXPECT_EQ(NOERROR, sameQuestion->SetEndIndex(5));
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(sameQuestion, same));
    EXPECT_FALSE(same);

    // One naming the part by its mark and one naming it by its number are not
    // the same question, even when the places agree
    AutoPtr<IFieldPosition> byMark;
    EXPECT_EQ(NOERROR, CFieldPosition::New(
            year, IID_IFieldPosition, (IInterface**)&byMark));
    ASSERT_TRUE(byMark != nullptr);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(byMark, same));
    EXPECT_FALSE(same);

    // Two marks of the same kind of part are two marks, not one
    AutoPtr<IFieldPosition> byOtherMark;
    EXPECT_EQ(NOERROR, CFieldPosition::New(
            month, IID_IFieldPosition, (IInterface**)&byOtherMark));
    ASSERT_TRUE(byOtherMark != nullptr);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(byMark)->Equals(byOtherMark, same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(byMark)->Equals(byMark, same));
    EXPECT_TRUE(same);

    // A thing that is not a question about a written text at all
    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(
            CoreUtils::Box(String("3")), same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->Equals(nullptr, same));
    EXPECT_FALSE(same);
}

TEST(FieldPositionTest, GetHashCodeFollowsThePartAndThePlaces)
{
    AutoPtr<IFieldPosition> position = NewFieldPosition(3);
    AutoPtr<IFieldPosition> sameQuestion = NewFieldPosition(3);
    AutoPtr<IFieldPosition> otherField = NewFieldPosition(4);
    ASSERT_TRUE(position != nullptr && sameQuestion != nullptr && otherField != nullptr);

    Long hash = 0, sameHash = 0, otherHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(sameQuestion)->GetHashCode(sameHash));
    ASSERT_EQ(NOERROR, IObject::Probe(otherField)->GetHashCode(otherHash));

    EXPECT_EQ(hash, sameHash);
    EXPECT_NE(hash, otherHash);

    EXPECT_EQ(NOERROR, position->SetEndIndex(6));

    Long hashWithPlace = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->GetHashCode(hashWithPlace));
    EXPECT_NE(hash, hashWithPlace);
}

TEST(FieldPositionTest, DelegateNotesThePlaceOfThePartAskedAbout)
{
    AutoPtr<IFieldPosition> position = NewFieldPosition(3);
    ASSERT_TRUE(position != nullptr);

    AutoPtr<IFormatFieldDelegate> delegate;
    ASSERT_EQ(NOERROR, position->GetFieldDelegate(delegate));
    ASSERT_TRUE(delegate != nullptr);
    EXPECT_TRUE(IFormatFieldDelegate::Probe(delegate) != nullptr);

    // The part asked about was written between 2 and 5
    ASSERT_EQ(NOERROR, delegate->Formatted(
            3, nullptr, nullptr, 2, 5, (IStringBuffer*)nullptr));

    Integer index = -1;
    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(2, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(5, index);

    // The first answer is the one kept: a part written twice is written once
    ASSERT_EQ(NOERROR, delegate->Formatted(
            3, nullptr, nullptr, 7, 9, (IStringBuffer*)nullptr));

    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(2, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(5, index);

    // Each caller is given one of its own, so a new one hears the next part
    AutoPtr<IFormatFieldDelegate> anotherDelegate;
    ASSERT_EQ(NOERROR, position->GetFieldDelegate(anotherDelegate));
    ASSERT_EQ(NOERROR, anotherDelegate->Formatted(
            3, nullptr, nullptr, 7, 9, (IStringBuffer*)nullptr));

    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(7, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(9, index);
}

TEST(FieldPositionTest, DelegateLeavesAloneThePartsNotAskedAbout)
{
    AutoPtr<IFieldPosition> position = NewFieldPosition(3);
    ASSERT_TRUE(position != nullptr);

    AutoPtr<IFormatFieldDelegate> delegate;
    ASSERT_EQ(NOERROR, position->GetFieldDelegate(delegate));
    ASSERT_TRUE(delegate != nullptr);

    // Another part of the same text was written, this caller does not care
    ASSERT_EQ(NOERROR, delegate->Formatted(
            4, nullptr, nullptr, 2, 5, (IStringBuffer*)nullptr));

    Integer index = -1;
    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(0, index);

    // A part named only by its mark is not one this caller asked about, for it
    // asked by number
    AutoPtr<IFormatField> year = NewFormatField();
    ASSERT_EQ(NOERROR, delegate->Formatted(
            year, nullptr, 1, 6, (IStringBuffer*)nullptr));

    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(0, index);
}

TEST(FieldPositionTest, DelegateOfAMarkHeedsTheMark)
{
    AutoPtr<IFormatField> year = NewFormatField();
    AutoPtr<IFormatField> month = NewFormatField();
    ASSERT_TRUE(year != nullptr && month != nullptr);

    AutoPtr<IFieldPosition> position;
    ASSERT_EQ(NOERROR, CFieldPosition::New(
            year, IID_IFieldPosition, (IInterface**)&position));
    ASSERT_TRUE(position != nullptr);

    AutoPtr<IFormatFieldDelegate> delegate;
    ASSERT_EQ(NOERROR, position->GetFieldDelegate(delegate));
    ASSERT_TRUE(delegate != nullptr);

    Integer index = -1;
    ASSERT_EQ(NOERROR, delegate->Formatted(
            1, month, nullptr, 2, 5, (IStringBuffer*)nullptr));
    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(0, index);

    // The very mark asked about, whichever number it was given here
    ASSERT_EQ(NOERROR, delegate->Formatted(
            1, year, nullptr, 2, 5, (IStringBuffer*)nullptr));
    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(2, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(5, index);
}

TEST(FieldPositionTest, DelegateKeepsAskingWhileNothingWasWritten)
{
    AutoPtr<IFieldPosition> position = NewFieldPosition(3);
    ASSERT_TRUE(position != nullptr);

    AutoPtr<IFormatFieldDelegate> delegate;
    ASSERT_EQ(NOERROR, position->GetFieldDelegate(delegate));
    ASSERT_TRUE(delegate != nullptr);

    // A part written as nothing at all does not settle the question, so the
    // caller goes on listening for the part it asked about
    ASSERT_EQ(NOERROR, delegate->Formatted(
            3, nullptr, nullptr, 4, 4, (IStringBuffer*)nullptr));

    Integer index = -1;
    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(4, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(4, index);

    ASSERT_EQ(NOERROR, delegate->Formatted(
            3, nullptr, nullptr, 6, 8, (IStringBuffer*)nullptr));
    EXPECT_EQ(NOERROR, position->GetBeginIndex(index));
    EXPECT_EQ(6, index);
    EXPECT_EQ(NOERROR, position->GetEndIndex(index));
    EXPECT_EQ(8, index);
}

TEST(FieldPositionTest, ToStringNamesThePartAndThePlaces)
{
    AutoPtr<IFieldPosition> position = NewFieldPosition(3);
    ASSERT_TRUE(position != nullptr);
    EXPECT_EQ(NOERROR, position->SetBeginIndex(1));
    EXPECT_EQ(NOERROR, position->SetEndIndex(4));

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(position)->ToString(desc));
    EXPECT_TRUE(desc.Contains(String("mField=3")));
    EXPECT_TRUE(desc.Contains(String("mBeginIndex=1")));
    EXPECT_TRUE(desc.Contains(String("mEndIndex=4")));
}

TEST(FieldPositionTest, InterfacesAreProbeable)
{
    AutoPtr<IFieldPosition> position = NewFieldPosition(0);
    ASSERT_TRUE(position != nullptr);

    EXPECT_TRUE(IFieldPosition::Probe(position) != nullptr);
    EXPECT_TRUE(position->Probe(IID_IFieldPosition) != nullptr);
    EXPECT_TRUE(position->Probe(IID_IFormatField) == nullptr);
    EXPECT_TRUE(IFieldPosition::Probe(nullptr) == nullptr);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
/**
 * An attribute that refuses to be compared and refuses to say what text it
 * is. Two of them: the same one would be answered "the same" without the
 * question ever being asked (B227).
 */
class RefusingAttribute247
    : public SyncObject
    , public IFormatField
{
public:
    COMO_INTERFACE_DECL();

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToString(
        /* [out] */ String& info) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingAttribute247, SyncObject, IFormatField);

/**
 * B247: java's FieldPosition.equals is attribute.equals(other.attribute)
 * and its toString is attribute.toString(), with nothing catching what the
 * attribute refuses. What this one answered was "not the same" and a text
 * of nothing, while the answers were being dropped on the floor.
 */
TEST(FieldPositionTest, WhatARefusingAttributeComesOutOfEqualsAndText)
{
    AutoPtr<IFormatField> one = new RefusingAttribute247();
    AutoPtr<IFormatField> other = new RefusingAttribute247();

    AutoPtr<IFieldPosition> fp;
    ASSERT_EQ(NOERROR, CFieldPosition::New(one, IID_IFieldPosition,
            (IInterface**)&fp));
    AutoPtr<IFieldPosition> twin;
    ASSERT_EQ(NOERROR, CFieldPosition::New(other, IID_IFieldPosition,
            (IInterface**)&twin));

    AutoPtr<IObject> fpObject = IObject::Probe(fp);
    ASSERT_NE(nullptr, fpObject.Get());

    Boolean same = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              fpObject->Equals((IInterface*)(IFieldPosition*)twin.Get(), same))
            << "the attribute refuses and the equals says so";

    String text = String("untouched");
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, fpObject->ToString(text))
            << "the attribute refuses and the toString says so";
    EXPECT_STREQ("untouched", text.string())
            << "and no text was handed out either";
}

/**
 * The hash itself, as java computes it: `field << 24 | begin << 16 | end`,
 * wrapped to 32 bits. The wrap is the part that is easy to lose in C++, where
 * a shift that runs past the top of an int is not defined - 100000 << 16 is
 * past it - so the numbers are written out rather than compared with each
 * other.
 */
TEST(FieldPositionTest, TheHashIsTheOneJavaComputes)
{
    struct Row {
        Integer field;
        Integer begin;
        Integer end;
        Long hash;
    };
    static const Row ROWS[] = {
        { 0, 0,      0, 0 },
        { 1, 2,      3, 16908291 },
        { 0, 100000, 5, -2036334587LL },
        { 0, -1,    -2, -2 },
    };
    for (Integer i = 0;  i < 4;  i++) {
        SCOPED_TRACE(ROWS[i].begin);
        AutoPtr<IFieldPosition> position = NewFieldPosition(ROWS[i].field);
        ASSERT_TRUE(position != nullptr);
        ASSERT_EQ(NOERROR, position->SetBeginIndex(ROWS[i].begin));
        ASSERT_EQ(NOERROR, position->SetEndIndex(ROWS[i].end));
        Long hash = 0;
        ASSERT_EQ(NOERROR, IObject::Probe(position)->GetHashCode(hash));
        EXPECT_EQ(ROWS[i].hash, hash);
    }

    // A part that is named by its mark rather than by a number is the part
    // numbered -1, and hashes as that number (java answers the same).
    AutoPtr<IFormatField> mark = NewFormatField();
    AutoPtr<IFieldPosition> byMark;
    ASSERT_EQ(NOERROR, CFieldPosition::New(mark, IID_IFieldPosition, (IInterface**)&byMark));
    Integer number = 0;
    ASSERT_EQ(NOERROR, byMark->GetField(number));
    EXPECT_EQ(-1, number);
    Long hash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(byMark)->GetHashCode(hash));
    EXPECT_EQ((Long)-16777216LL, hash);
}
