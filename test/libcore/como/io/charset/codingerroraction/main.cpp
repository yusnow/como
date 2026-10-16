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

#include "como/io/charset/CharsetFactory.h"
#include "como/io/charset/CodingErrorAction.h"
#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetDecoder.h"
#include "como.io.charset.ICodingErrorAction.h"
#include <comosp.h>
#include <gtest/gtest.h>

using como::io::charset::CharsetFactory;
using como::io::charset::CodingErrorAction;
using como::io::charset::ICharset;
using como::io::charset::ICharsetDecoder;
using como::io::charset::ICodingErrorAction;

TEST(CodingErrorActionTest, TestActionNames)
{
    String name;

    AutoPtr<ICodingErrorAction> ignore = CodingErrorAction::GetIGNORE();
    ASSERT_TRUE(ignore != nullptr);
    EXPECT_EQ(NOERROR, ignore->GetName(name));
    EXPECT_STREQ("IGNORE", name.string());

    AutoPtr<ICodingErrorAction> replace = CodingErrorAction::GetREPLACE();
    ASSERT_TRUE(replace != nullptr);
    EXPECT_EQ(NOERROR, replace->GetName(name));
    EXPECT_STREQ("REPLACE", name.string());

    AutoPtr<ICodingErrorAction> report = CodingErrorAction::GetREPORT();
    ASSERT_TRUE(report != nullptr);
    EXPECT_EQ(NOERROR, report->GetName(name));
    EXPECT_STREQ("REPORT", name.string());
}

TEST(CodingErrorActionTest, TestSingletonIdentity)
{
    AutoPtr<ICodingErrorAction> action1;
    AutoPtr<ICodingErrorAction> action2;
    String name1;
    String name2;

    // Every read must hand back the same object, and its name holds
    // after Probe to the interface
    action1 = CodingErrorAction::GetREPLACE();
    action2 = CodingErrorAction::GetREPLACE();
    EXPECT_EQ(action1.Get(), action2.Get());

    action1->GetName(name1);
    action2->GetName(name2);
    EXPECT_STREQ(name1.string(), name2.string());

    // The three actions are all different
    EXPECT_NE(CodingErrorAction::GetIGNORE().Get(),
            CodingErrorAction::GetREPLACE().Get());
    EXPECT_NE(CodingErrorAction::GetREPLACE().Get(),
            CodingErrorAction::GetREPORT().Get());
}

TEST(CodingErrorActionTest, TestSetActionOfDecoder)
{
    AutoPtr<ICharset> cs;
    EXPECT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", cs));
    ASSERT_TRUE(cs != nullptr);

    AutoPtr<ICharsetDecoder> decoder;
    EXPECT_EQ(NOERROR, cs->NewDecoder(decoder));
    ASSERT_TRUE(decoder != nullptr);

    AutoPtr<ICodingErrorAction> action;
    EXPECT_EQ(NOERROR, decoder->OnMalformedInput(
            CodingErrorAction::GetIGNORE().Get()));
    EXPECT_EQ(NOERROR, decoder->GetMalformedInputAction(action));
    ASSERT_TRUE(action != nullptr);
    EXPECT_EQ(CodingErrorAction::GetIGNORE().Get(), action.Get());

    String name;
    EXPECT_EQ(NOERROR, action->GetName(name));
    EXPECT_STREQ("IGNORE", name.string());

    EXPECT_EQ(NOERROR, decoder->OnUnmappableCharacter(
            CodingErrorAction::GetREPORT().Get()));
    EXPECT_EQ(NOERROR, decoder->GetUnmappableCharacterAction(action));
    ASSERT_TRUE(action != nullptr);
    EXPECT_EQ(CodingErrorAction::GetREPORT().Get(), action.Get());
    EXPECT_EQ(NOERROR, action->GetName(name));
    EXPECT_STREQ("REPORT", name.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
