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
#include "como.util.CStringJoiner.h"
#include "como.util.IStringJoiner.h"
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::util::CStringJoiner;
using como::util::IID_IStringJoiner;
using como::util::IStringJoiner;

static AutoPtr<IStringJoiner> NewStringJoiner(
    /* [in] */ const char* delimiter,
    /* [in] */ const char* prefix = nullptr,
    /* [in] */ const char* suffix = nullptr)
{
    AutoPtr<IStringJoiner> joiner;
    if (prefix == nullptr) {
        CStringJoiner::New(CoreUtils::Box(delimiter), IID_IStringJoiner, (IInterface**)&joiner);
    }
    else {
        CStringJoiner::New(CoreUtils::Box(delimiter), CoreUtils::Box(prefix),
                CoreUtils::Box(suffix), IID_IStringJoiner, (IInterface**)&joiner);
    }
    return joiner;
}

static String TextOf(IStringJoiner* joiner)
{
    String text;
    joiner->ToString(text);
    return text;
}

TEST(StringJoinerTest, TestAddAndLength)
{
    AutoPtr<IStringJoiner> joiner = NewStringJoiner(",");
    ASSERT_TRUE(joiner != nullptr);

    EXPECT_STREQ("", TextOf(joiner).string());

    Integer length;
    EXPECT_EQ(NOERROR, joiner->GetLength(length));
    EXPECT_EQ(0, length);

    EXPECT_EQ(NOERROR, joiner->Add(CoreUtils::Box("a")));
    EXPECT_STREQ("a", TextOf(joiner).string());
    joiner->GetLength(length);
    EXPECT_EQ(1, length);

    joiner->Add(CoreUtils::Box("b"));
    joiner->Add(CoreUtils::Box("c"));
    EXPECT_STREQ("a,b,c", TextOf(joiner).string());
    joiner->GetLength(length);
    EXPECT_EQ(5, length);
}

TEST(StringJoinerTest, TestPrefixAndSuffix)
{
    AutoPtr<IStringJoiner> joiner = NewStringJoiner(",", "[", "]");
    ASSERT_TRUE(joiner != nullptr);

    // An empty string joiner is rendered with its prefix and suffix only
    EXPECT_STREQ("[]", TextOf(joiner).string());

    joiner->Add(CoreUtils::Box("a"));
    EXPECT_STREQ("[a]", TextOf(joiner).string());

    joiner->Add(CoreUtils::Box("b"));
    EXPECT_STREQ("[a,b]", TextOf(joiner).string());

    Integer length;
    joiner->GetLength(length);
    EXPECT_EQ(5, length);
}

TEST(StringJoinerTest, TestEmptyValue)
{
    AutoPtr<IStringJoiner> joiner = NewStringJoiner(",", "[", "]");

    EXPECT_EQ(NOERROR, joiner->SetEmptyValue(CoreUtils::Box("(none)")));
    EXPECT_STREQ("(none)", TextOf(joiner).string());

    // The empty value is only used while nothing was added
    joiner->Add(CoreUtils::Box("a"));
    EXPECT_STREQ("[a]", TextOf(joiner).string());
    joiner->SetEmptyValue(CoreUtils::Box("(none)"));
    EXPECT_STREQ("[a]", TextOf(joiner).string());
}

TEST(StringJoinerTest, TestMerge)
{
    AutoPtr<IStringJoiner> joiner = NewStringJoiner(",");
    joiner->Add(CoreUtils::Box("a"));
    joiner->Add(CoreUtils::Box("b"));

    // Merging an empty string joiner changes nothing
    AutoPtr<IStringJoiner> empty = NewStringJoiner(",");
    EXPECT_EQ(NOERROR, joiner->Merge(empty));
    EXPECT_STREQ("a,b", TextOf(joiner).string());

    // Only the elements of the other string joiner are merged in
    AutoPtr<IStringJoiner> other = NewStringJoiner(",", "{", "}");
    other->Add(CoreUtils::Box("c"));
    other->Add(CoreUtils::Box("d"));
    EXPECT_EQ(NOERROR, joiner->Merge(other));
    EXPECT_STREQ("a,b,c,d", TextOf(joiner).string());

    Integer length;
    joiner->GetLength(length);
    EXPECT_EQ(7, length);

    // The merged string joiner is left untouched
    EXPECT_STREQ("{c,d}", TextOf(other).string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
