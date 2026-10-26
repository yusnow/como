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
#include <vector>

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




//---- What java answers to a scripted run of a joiner ----

using como::core::ICharSequence;

/** Adds one answer to what has been answered so far, after a bar. */
static void AppendAnswer(
    /* [in, out] */ String& out,
    /* [in] */ const String& answer)
{
    if (out.GetLength() > 0) {
        out += String("|");
    }
    out += answer;
}

/** The pieces of a text at every one of the given separator. */
static void PiecesOf(
    /* [in] */ const String& text,
    /* [in] */ Char separator,
    /* [out] */ std::vector<String>& pieces)
{
    Integer from = 0;
    for (;;) {
        Integer at = text.IndexOf(separator, from);
        if (at < 0) {
            pieces.push_back(text.Substring(from, text.GetLength()));
            return;
        }
        pieces.push_back(text.Substring(from, at));
        from = at + 1;
    }
}

/** What a value written in the table stands for: _ is empty, ~ is nothing. */
static AutoPtr<ICharSequence> ValueOf(
    /* [in] */ const String& token)
{
    if (token.Equals("~")) {
        return nullptr;
    }
    if (token.Equals("_")) {
        return CoreUtils::Box(String(""));
    }
    return CoreUtils::Box(token);
}

/** A joiner of the shape written  D|P|S. */
static AutoPtr<IStringJoiner> JoinerOfShape(
    /* [in] */ const String& written)
{
    std::vector<String> pieces;
    PiecesOf(written, U'|', pieces);
    AutoPtr<IStringJoiner> joiner;
    CStringJoiner::New(ValueOf(pieces[0]), ValueOf(pieces[1]), ValueOf(pieces[2]),
            IID_IStringJoiner, (IInterface**)&joiner);
    return joiner;
}

/**
 * One scripted run over a joiner, answered the way the java probe answers it:
 * one answer per step, separated by bars, from the same steps in the same
 * order.
 */
static String AskOfAJoiner(
    /* [in] */ const char* row)
{
    AutoPtr<IStringJoiner> joiner;
    String out;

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

        if (op.Equals("n")) {
            joiner = nullptr;
            ECode ec = CStringJoiner::New(ValueOf(rest), IID_IStringJoiner,
                    (IInterface**)&joiner);
            AppendAnswer(out, FAILED(ec) ? String("!NullPointerException") : String("-"));
            continue;
        }
        if (op.Equals("n3")) {
            joiner = JoinerOfShape(rest);
            AppendAnswer(out, (nullptr == joiner.Get()) ? String("!NullPointerException")
                                                        : String("-"));
            continue;
        }

        if (nullptr == joiner.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }

        if (op.Equals("a")) {
            ECode ec = joiner->Add(ValueOf(rest));
            AppendAnswer(out, FAILED(ec) ? String("!NullPointerException") : String("-"));
        }
        else if (op.Equals("e")) {
            ECode ec = joiner->SetEmptyValue(ValueOf(rest));
            AppendAnswer(out, FAILED(ec) ? String("!NullPointerException") : String("-"));
        }
        else if (op.Equals("t")) {
            String text;
            ECode ec = joiner->ToString(text);
            AppendAnswer(out, FAILED(ec) ? String("!NullPointerException") : text);
        }
        else if (op.Equals("l")) {
            Integer length = -1;
            ECode ec = joiner->GetLength(length);
            AppendAnswer(out, FAILED(ec) ? String("!NullPointerException")
                                         : String::Format("%d", length));
        }
        else if (op.Equals("ms")) {
            joiner->Merge(joiner);
            AppendAnswer(out, String("-"));
        }
        else if (op.Equals("m")) {
            std::vector<String> pieces;
            PiecesOf(rest, U'|', pieces);
            AutoPtr<IStringJoiner> other = JoinerOfShape(
                    pieces[0] + String("|") + pieces[1] + String("|") + pieces[2]);
            if (pieces.size() > 3 && pieces[3].GetLength() > 0) {
                std::vector<String> values;
                PiecesOf(pieces[3], U'.', values);
                for (String& one : values) {
                    other->Add(ValueOf(one));
                }
            }
            joiner->Merge(other);
            AppendAnswer(out, String("-"));
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfAJoiner {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfAJoiner JAVA_ANSWERED_OF_A_JOINER[] = {
    { "n:,;t;l", "-||0" },
    { "n3:,|_|_;t;l", "-||0" },
    { "n:_;t;l", "-||0" },
    { "n:,;a:1;t;l", "-|-|1|1" },
    { "n:,;a:1;a:2;t;l", "-|-|-|1,2|3" },
    { "n:,;a:1;a:2;a:3;t;l", "-|-|-|-|1,2,3|5" },
    { "n:,;a:abc;t;l", "-|-|abc|3" },
    { "n:,;a:~;t;l", "-|-|null|4" },
    { "n:,;a:1;a:~;t;l", "-|-|-|1,null|6" },
    { "n3:,|[|];t;l", "-|[]|2" },
    { "n3:,|[|];a:1;t;l", "-|-|[1]|3" },
    { "n3:,|[|];a:1;a:2;t;l", "-|-|-|[1,2]|5" },
    { "n3:-|[|];t;l", "-|[]|2" },
    { "n3:-|[|];a:1;t;l", "-|-|[1]|3" },
    { "n3:-|[|];a:1;a:2;t;l", "-|-|-|[1-2]|5" },
    { "n3:,|[|];e:<>;t;l", "-|-|<>|2" },
    { "n3:,|[|];e:<>;a:1;t;l", "-|-|-|[1]|3" },
    { "n:,;e:<>;t;l", "-|-|<>|2" },
    { "n:,;e:<>;a:1;t;l", "-|-|-|1|1" },
    { "n:,;a:1;e:<>;t;l", "-|-|-|1|1" },
    { "n:,;e:_;t;l", "-|-||0" },
    { "n:,;e:<>;e:[ ];t;l", "-|-|-|[ ]|3" },
    { "n:,;a:1;e:<>;a:2;t;l", "-|-|-|-|1,2|3" },
    { "n:,;m:_|_|_|;t;l", "-|-||0" },
    { "n:,;a:1;m:_|_|_|;t;l", "-|-|-|1|1" },
    { "n:,;m:,|_|_|1.2;t;l", "-|-|1,2|3" },
    { "n:,;a:9;m:,|_|_|1.2;t;l", "-|-|-|9,1,2|5" },
    { "n:,;m:,|_|_|1;t;l", "-|-|1|1" },
    { "n3:,|[|];m:,|_|_|1.2;t;l", "-|-|[1,2]|5" },
    { "n3:,|[|];a:9;m:,|_|_|1.2;t;l", "-|-|-|[9,1,2]|7" },
    { "n:,;m:,|[|]|1.2;t;l", "-|-|1,2|3" },
    { "n:,;m:,|_|_|~.2;t;l", "-|-|null,2|6" },
    { "n:,;m:,|_|_|1;m:,|_|_|2;t;l", "-|-|-|1,2|3" },
    { "n3:,|[|];m:,|[|]|1.2;t;l", "-|-|[1,2]|5" },
    { "n:,;m:,|_|_|;t;l", "-|-||0" },
    { "n:,;a:1;m:,|_|_|;t;l", "-|-|-|1|1" },
    { "n:,;a:1;a:2;m:,|_|_|3.4;t;l", "-|-|-|-|1,2,3,4|7" },
    { "n3:,|[|];a:1;m:,|_|_|2;t;l", "-|-|-|[1,2]|5" },
    { "n3:_|_|_;a:1;t;l", "-|-|1|1" },
    { "n3:_|_|_;a:1;a:2;t;l", "-|-|-|12|2" },
    { "n3:,|[|];a:1;e:<>;t;l", "-|-|-|[1]|3" },
    { "n3:,|[|];e:<>;a:1;a:2;t;l", "-|-|-|-|[1,2]|5" },
    { "n:,;a:1;a:2;m:,|_|_|1.2;m:,|_|_|3.4;t;l", "-|-|-|-|-|1,2,1,2,3,4|11" },
    { "n:,;a:1;a:2;ms;t;l", "-|-|-|-|1,2,1,2|7" },
    { "n3:,|[|];a:1;ms;t;l", "-|-|-|[1,1]|5" },
    { "n:,;ms;t;l", "-|-||0" },
    { "n:~;t", "!NullPointerException|!NullPointerException" },
    { "n3:~|_|_;t", "!NullPointerException|!NullPointerException" },
    { "n3:,|~|_;t", "!NullPointerException|!NullPointerException" },
    { "n3:,|_|~;t", "!NullPointerException|!NullPointerException" },
    { "n:,;e:~;t", "-|!NullPointerException|" },
    { "n:,;a:1;e:~;t;l", "-|-|!NullPointerException|1|1" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_JOINER \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_JOINER) / sizeof(JAVA_ANSWERED_OF_A_JOINER[0])))

TEST(StringJoinerTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_A_JOINER;  i++) {
        String got = AskOfAJoiner(JAVA_ANSWERED_OF_A_JOINER[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_JOINER[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_JOINER[i].spec;
    }
}
