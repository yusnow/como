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
#include "como.core.ICharSequence.h"
#include "como/core/CoreUtils.h"
#include "como.util.CStringTokenizer.h"
#include "como.util.IStringTokenizer.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::util::CStringTokenizer;
using como::util::IID_IStringTokenizer;
using como::util::IStringTokenizer;

static AutoPtr<IStringTokenizer> NewTokenizer(
    /* [in] */ const String& str)
{
    AutoPtr<IStringTokenizer> tokenizer;
    ECode ec = CStringTokenizer::New(str, IID_IStringTokenizer,
            (IInterface**)&tokenizer);
    EXPECT_EQ(NOERROR, ec);
    return tokenizer;
}

static AutoPtr<IStringTokenizer> NewTokenizer(
    /* [in] */ const String& str,
    /* [in] */ const String& delim)
{
    AutoPtr<IStringTokenizer> tokenizer;
    ECode ec = CStringTokenizer::New(str, delim, IID_IStringTokenizer,
            (IInterface**)&tokenizer);
    EXPECT_EQ(NOERROR, ec);
    return tokenizer;
}

static AutoPtr<IStringTokenizer> NewTokenizer(
    /* [in] */ const String& str,
    /* [in] */ const String& delim,
    /* [in] */ Boolean returnDelims)
{
    AutoPtr<IStringTokenizer> tokenizer;
    ECode ec = CStringTokenizer::New(str, delim, returnDelims,
            IID_IStringTokenizer, (IInterface**)&tokenizer);
    EXPECT_EQ(NOERROR, ec);
    return tokenizer;
}

/** Answers the parts the tokenizer holds left to right, in a list. */
static Array<String> TokensOf(
    /* [in] */ IStringTokenizer* tokenizer)
{
    Integer number = 0;
    EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));

    Array<String> tokens(number);
    for (Integer i = 0; i < number; i++) {
        Boolean hasMore = false;
        EXPECT_EQ(NOERROR, tokenizer->HasMoreTokens(hasMore));
        EXPECT_TRUE(hasMore) << "part: " << i;
        EXPECT_EQ(NOERROR, tokenizer->NextToken(tokens[i])) << "part: " << i;
    }

    Boolean left = true;
    EXPECT_EQ(NOERROR, tokenizer->HasMoreTokens(left));
    EXPECT_FALSE(left);
    return tokens;
}

/**
 * The metadata of the component must be able to describe the coclass: it
 * is what the FFI and the RPC resolve a method against. A tokenizer made
 * out of a string of nothing holds no parts at all.
 */
TEST(StringTokenizerTest, TestIsRegisteredAsStringTokenizer)
{
    AutoPtr<IStringTokenizer> tokenizer = NewTokenizer(String("one two"));
    ASSERT_NE(nullptr, tokenizer.Get());

    // A string of nothing has nothing to be split into parts, and asking
    // for a part of it is an error rather than an empty part.
    AutoPtr<IStringTokenizer> none = NewTokenizer(String(""));
    ASSERT_NE(nullptr, none.Get());

    Integer number = -1;
    EXPECT_EQ(NOERROR, none->CountTokens(number));
    EXPECT_EQ(0, number);

    Boolean hasMore = true;
    EXPECT_EQ(NOERROR, none->HasMoreTokens(hasMore));
    EXPECT_FALSE(hasMore);

    String token;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            none->NextToken(token));

    // A mark of nothing at all is no mark: the whole string is one part.
    AutoPtr<IStringTokenizer> unmarked = NewTokenizer(String("one two"),
            String(""));
    ASSERT_NE(nullptr, unmarked.Get());
    EXPECT_EQ(NOERROR, unmarked->CountTokens(number));
    EXPECT_EQ(1, number);
    EXPECT_EQ(NOERROR, unmarked->NextToken(token));
    EXPECT_STREQ("one two", token.string());

    // A string of nothing at all is not the making of a tokenizer.
    AutoPtr<IStringTokenizer> refused;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, CStringTokenizer::New(
            String(nullptr), IID_IStringTokenizer, (IInterface**)&refused));
}

/**
 * The parts are answered one by one in the order they stand in the string,
 * and how many are left is told without moving the walk on; asking for one
 * past the last of them is an error.
 */
TEST(StringTokenizerTest, TestThePartsAreAnsweredInTheirOrder)
{
    AutoPtr<IStringTokenizer> tokenizer = NewTokenizer(
            String("hello world hello shanghai"), String(" "));
    ASSERT_NE(nullptr, tokenizer.Get());

    Integer number = -1;
    EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
    EXPECT_EQ(4, number);

    String token1, token2, token3, token4;
    EXPECT_EQ(NOERROR, tokenizer->NextToken(token1));
    EXPECT_STREQ("hello", token1.string());

    // How many are left is what is told now, and it is told again the same
    // way without moving the walk on.
    EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
    EXPECT_EQ(3, number);
    EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
    EXPECT_EQ(3, number);

    Boolean hasMore = false;
    EXPECT_EQ(NOERROR, tokenizer->HasMoreTokens(hasMore));
    EXPECT_TRUE(hasMore);

    EXPECT_EQ(NOERROR, tokenizer->NextToken(token2));
    EXPECT_STREQ("world", token2.string());
    EXPECT_EQ(NOERROR, tokenizer->NextToken(token3));
    EXPECT_STREQ("hello", token3.string());
    EXPECT_EQ(NOERROR, tokenizer->NextToken(token4));
    EXPECT_STREQ("shanghai", token4.string());

    // There is nothing left to answer.
    EXPECT_EQ(NOERROR, tokenizer->HasMoreTokens(hasMore));
    EXPECT_FALSE(hasMore);
    EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
    EXPECT_EQ(0, number);

    String past;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            tokenizer->NextToken(past));
}

/**
 * The white space is what splits the string when no mark is stated, and it
 * is every kind of it: the space, the tab, the line break, the carriage
 * return and the form feed.
 */
TEST(StringTokenizerTest, TestTheWhiteSpaceIsTheMarkWhenNoneIsStated)
{
    AutoPtr<IStringTokenizer> tokenizer = NewTokenizer(
            String("one\ttwo\nthree\rfour\ffive six"));
    ASSERT_NE(nullptr, tokenizer.Get());

    Array<String> tokens = TokensOf(tokenizer);
    ASSERT_EQ(6, tokens.GetLength());
    EXPECT_STREQ("one", tokens[0].string());
    EXPECT_STREQ("two", tokens[1].string());
    EXPECT_STREQ("three", tokens[2].string());
    EXPECT_STREQ("four", tokens[3].string());
    EXPECT_STREQ("five", tokens[4].string());
    EXPECT_STREQ("six", tokens[5].string());
}

/**
 * Marks that stand next to each other are one mark, and one at either end
 * of the string is no part: the parts are what stands between the marks,
 * and nothing is no part of the walk.
 */
TEST(StringTokenizerTest, TestMarksStandingNextToEachOtherAreOneMark)
{
    AutoPtr<IStringTokenizer> between = NewTokenizer(
            String("one,,two"), String(","));
    ASSERT_NE(nullptr, between.Get());

    Array<String> tokens = TokensOf(between);
    ASSERT_EQ(2, tokens.GetLength());
    EXPECT_STREQ("one", tokens[0].string());
    EXPECT_STREQ("two", tokens[1].string());

    // One at either end of the string is no part either.
    AutoPtr<IStringTokenizer> around = NewTokenizer(
            String(",one,two,"), String(","));
    ASSERT_NE(nullptr, around.Get());

    Array<String> middle = TokensOf(around);
    ASSERT_EQ(2, middle.GetLength());
    EXPECT_STREQ("one", middle[0].string());
    EXPECT_STREQ("two", middle[1].string());

    // A string of nothing but marks has no parts at all.
    AutoPtr<IStringTokenizer> onlyMarks = NewTokenizer(String(",,,"),
            String(","));
    ASSERT_NE(nullptr, onlyMarks.Get());
    Integer number = -1;
    EXPECT_EQ(NOERROR, onlyMarks->CountTokens(number));
    EXPECT_EQ(0, number);
}

/**
 * The marks are answered as parts of their own when they are asked for,
 * and every one of them is a part of the walk.
 */
TEST(StringTokenizerTest, TestTheMarksAreAnsweredAsPartsWhenAskedFor)
{
    AutoPtr<IStringTokenizer> tokenizer = NewTokenizer(
            String("one,two"), String(","), true);
    ASSERT_NE(nullptr, tokenizer.Get());

    Integer number = -1;
    EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
    EXPECT_EQ(3, number);

    Array<String> tokens = TokensOf(tokenizer);
    ASSERT_EQ(3, tokens.GetLength());
    EXPECT_STREQ("one", tokens[0].string());
    EXPECT_STREQ(",", tokens[1].string());
    EXPECT_STREQ("two", tokens[2].string());

    // Two marks standing next to each other are two parts now, and not one.
    AutoPtr<IStringTokenizer> twice = NewTokenizer(String("one,,two"),
            String(","), true);
    ASSERT_NE(nullptr, twice.Get());
    Array<String> both = TokensOf(twice);
    ASSERT_EQ(4, both.GetLength());
    EXPECT_STREQ("one", both[0].string());
    EXPECT_STREQ(",", both[1].string());
    EXPECT_STREQ(",", both[2].string());
    EXPECT_STREQ("two", both[3].string());
}

/**
 * The marks are stated again in the middle of the walk, and they are the
 * ones the rest of the string is split by: what the walk stands in front
 * of is not looked back at, so the part it answers may well begin with a
 * mark of the ones that were left behind.
 */
TEST(StringTokenizerTest, TestTheMarksAreStatedInTheMiddleOfTheWalk)
{
    AutoPtr<IStringTokenizer> tokenizer = NewTokenizer(String("one,two;three"),
            String(","));
    ASSERT_NE(nullptr, tokenizer.Get());

    String first;
    EXPECT_EQ(NOERROR, tokenizer->NextToken(first));
    EXPECT_STREQ("one", first.string());

    // The walk stands in front of the comma, which is no mark of the ones
    // stated now: it is the beginning of the part that is answered next.
    String second;
    EXPECT_EQ(NOERROR, tokenizer->NextToken(String(";"), second));
    EXPECT_STREQ(",two", second.string());

    // The rest of the string is split by the marks stated now.
    String third;
    EXPECT_EQ(NOERROR, tokenizer->NextToken(third));
    EXPECT_STREQ("three", third.string());

    Boolean hasMore = true;
    EXPECT_EQ(NOERROR, tokenizer->HasMoreTokens(hasMore));
    EXPECT_FALSE(hasMore);
}

/**
 * The parts are answered as objects that hold a string, which is how a
 * caller of IEnumeration asks for them.
 */
TEST(StringTokenizerTest, TestThePartsAreAnsweredAsObjects)
{
    AutoPtr<IStringTokenizer> tokenizer = NewTokenizer(
            String("one two"), String(" "));
    ASSERT_NE(nullptr, tokenizer.Get());

    AutoPtr<IInterface> first;
    EXPECT_EQ(NOERROR, tokenizer->NextElement(first));
    ASSERT_NE(nullptr, first.Get());
    String text;
    EXPECT_EQ(NOERROR, ICharSequence::Probe(first)->ToString(text));
    EXPECT_STREQ("one", text.string());

    Boolean hasMore = false;
    EXPECT_EQ(NOERROR, tokenizer->HasMoreElements(hasMore));
    EXPECT_TRUE(hasMore);

    AutoPtr<IInterface> second;
    EXPECT_EQ(NOERROR, tokenizer->NextElement(second));
    ASSERT_NE(nullptr, second.Get());
    text = nullptr;
    EXPECT_EQ(NOERROR, ICharSequence::Probe(second)->ToString(text));
    EXPECT_STREQ("two", text.string());

    EXPECT_EQ(NOERROR, tokenizer->HasMoreElements(hasMore));
    EXPECT_FALSE(hasMore);

    // There is nothing left to answer as an object either.
    AutoPtr<IInterface> past;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            tokenizer->NextElement(past));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
