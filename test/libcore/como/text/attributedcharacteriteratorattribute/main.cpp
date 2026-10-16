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
#include "como/text/AttributedCharacterIteratorAttributeFactory.h"
#include "como.text.IAttributedCharacterIterator.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::text::AttributedCharacterIteratorAttributeFactory;
using como::text::IAttributedCharacterIterator;

enum AttributeIndex {
    LANGUAGE = 0,
    READING,
    INPUT_METHOD_SEGMENT
};

static AutoPtr<IAttributedCharacterIterator::IAttribute> GetAttribute(
    /* [in] */ Integer which)
{
    AutoPtr<IAttributedCharacterIterator::IAttribute> attribute;
    switch (which) {
        case LANGUAGE:
            AttributedCharacterIteratorAttributeFactory::GetLANGUAGE(&attribute);
            break;
        case READING:
            AttributedCharacterIteratorAttributeFactory::GetREADING(&attribute);
            break;
        default:
            AttributedCharacterIteratorAttributeFactory::GetINPUT_METHOD_SEGMENT(&attribute);
            break;
    }
    return attribute;
}

TEST(AttributedCharacterIteratorAttributeTest, TestGetName)
{
    String name;

    EXPECT_EQ(NOERROR, GetAttribute(LANGUAGE)->GetName(name));
    EXPECT_STREQ("language", name.string());

    EXPECT_EQ(NOERROR, GetAttribute(READING)->GetName(name));
    EXPECT_STREQ("reading", name.string());

    EXPECT_EQ(NOERROR, GetAttribute(INPUT_METHOD_SEGMENT)->GetName(name));
    EXPECT_STREQ("input_method_segment", name.string());
}

TEST(AttributedCharacterIteratorAttributeTest, TestEquals)
{
    AutoPtr<IAttributedCharacterIterator::IAttribute> language = GetAttribute(LANGUAGE);
    AutoPtr<IAttributedCharacterIterator::IAttribute> reading = GetAttribute(READING);
    Boolean same;

    // An attribute is equal to itself, and to the very same key obtained again.
    EXPECT_EQ(NOERROR, language->Equals(language, same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, language->Equals(GetAttribute(LANGUAGE), same));
    EXPECT_TRUE(same);

    // Two keys with a different name are never equal.
    EXPECT_EQ(NOERROR, language->Equals(reading, same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, reading->Equals(language, same));
    EXPECT_FALSE(same);

    // Neither is an object which is not an attribute, nor a null reference.
    EXPECT_EQ(NOERROR, language->Equals(CoreUtils::Box(String("language")), same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, language->Equals(nullptr, same));
    EXPECT_FALSE(same);
}

TEST(AttributedCharacterIteratorAttributeTest, TestGetHashCode)
{
    Long languageHash, languageHashAgain, readingHash;

    // The same attribute always answers the same hash code
    EXPECT_EQ(NOERROR, GetAttribute(LANGUAGE)->GetHashCode(languageHash));
    EXPECT_EQ(NOERROR, GetAttribute(LANGUAGE)->GetHashCode(languageHashAgain));
    EXPECT_EQ(languageHash, languageHashAgain);

    // The three attributes are separate singletons, so the hash
    // codes differ too
    EXPECT_EQ(NOERROR, GetAttribute(READING)->GetHashCode(readingHash));
    EXPECT_NE(languageHash, readingHash);
}

TEST(AttributedCharacterIteratorAttributeTest, TestToString)
{
    String desc;

    EXPECT_EQ(NOERROR, GetAttribute(LANGUAGE)->ToString(desc));
    EXPECT_TRUE(desc.EndsWith("(language)"));
    EXPECT_TRUE(desc.IndexOf("(") > 0);

    EXPECT_EQ(NOERROR, GetAttribute(READING)->ToString(desc));
    EXPECT_TRUE(desc.EndsWith("(reading)"));
    EXPECT_TRUE(desc.IndexOf("(") > 0);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
