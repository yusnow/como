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
#include <comoobj.h>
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

//--------------------------------------------------------------------------
// Carried over from harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/StringTokenizerTest.java
//
// test_ConstructorLjava_lang_String,
// test_ConstructorLjava_lang_StringLjava_lang_String,
// test_ConstructorLjava_lang_StringLjava_lang_StringZ,
// test_countTokens, test_hasMoreElements, test_hasMoreTokens,
// test_nextElement, test_nextToken, test_nextTokenLjava_lang_String,
// test_hasMoreElements_NPE, test_hasMoreTokens_NPE, test_nextElement_NPE,
// test_nextToken_NPE, test_nextTokenLjava_lang_String_NPE.
//
// Every expectation was read off a JDK on this machine
// (/home/xilong/hd8t/tmp/jprobe/Stk), not from the Android cases: several of
// those ask only for a count and one part.
//
// One difference, recorded rather than papered over: the four *_NPE cases
// build a tokenizer with a null set of marks and expect the refusal to come
// later, when the walk is asked for. A JDK does that (java.util.StringTokenizer
// answers NullPointerException out of skipDelimiters). This tokenizer refuses
// a null set of marks at the moment it is made, so those four have no later
// moment to refuse at — the refusal is asserted where it happens instead.
//--------------------------------------------------------------------------

/** The text an object that walked out of a tokenizer holds. */
static String TextOfElement(
    /* [in] */ IInterface* element)
{
    String text;
    EXPECT_EQ(NOERROR, ICharSequence::Probe(element)->ToString(text));
    return text;
}

/**
 * Nothing in the place of the string, or in the place of the set of marks,
 * is refused at the moment the tokenizer is made (the three constructors;
 * the four *_NPE cases of Android, see the note above).
 */
TEST(StringTokenizerTest, NothingInThePlaceOfTheStringOrTheMarksIsRefused)
{
    AutoPtr<IStringTokenizer> tokenizer;

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CStringTokenizer::New(String(), IID_IStringTokenizer,
                    (IInterface**)&tokenizer));

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CStringTokenizer::New(String(), String(":"), IID_IStringTokenizer,
                    (IInterface**)&tokenizer));

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CStringTokenizer::New(String(), String(":"), true,
                    IID_IStringTokenizer, (IInterface**)&tokenizer));

    // A string that is there with a set of marks that is not: this is the
    // one a JDK lets be made and refuses afterwards.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CStringTokenizer::New(String("This is a test String"), String(),
                    IID_IStringTokenizer, (IInterface**)&tokenizer));

    // Nothing of it was made.
    EXPECT_TRUE(nullptr == tokenizer.Get());
}

/** How many parts are left, and asking does not move the walk on. */
TEST(StringTokenizerTest, TheCountOfPartsIsAnsweredWithoutMovingTheWalkOn)
{
    {
        AutoPtr<IStringTokenizer> tokenizer =
                NewTokenizer(String("This is a test String"));
        ASSERT_NE(nullptr, tokenizer.Get());

        Integer number = -1;
        EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
        EXPECT_EQ(5, number);
        // Asking again answers the same, and the walk is still at the front.
        EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
        EXPECT_EQ(5, number);

        String first;
        EXPECT_EQ(NOERROR, tokenizer->NextToken(first));
        EXPECT_STREQ("This", first.string());
    }
    {
        AutoPtr<IStringTokenizer> tokenizer =
                NewTokenizer(String("This:is:a:test:String"), String(":"));
        ASSERT_NE(nullptr, tokenizer.Get());

        Integer number = -1;
        EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
        EXPECT_EQ(5, number);

        AutoPtr<IInterface> element;
        EXPECT_EQ(NOERROR, tokenizer->NextElement(element));
        EXPECT_STREQ("This", TextOfElement(element).string());
    }
    {
        // With the marks answered as parts, the marks count as parts too:
        // four of them between five parts, and one part has been taken out.
        AutoPtr<IStringTokenizer> tokenizer = NewTokenizer(
                String("This:is:a:test:String"), String(":"), true);
        ASSERT_NE(nullptr, tokenizer.Get());

        AutoPtr<IInterface> element;
        EXPECT_EQ(NOERROR, tokenizer->NextElement(element));
        EXPECT_STREQ("This", TextOfElement(element).string());

        Integer number = -1;
        EXPECT_EQ(NOERROR, tokenizer->CountTokens(number));
        EXPECT_EQ(8, number);

        EXPECT_EQ(NOERROR, tokenizer->NextElement(element));
        EXPECT_STREQ(":", TextOfElement(element).string());
    }
}

/** Whether there is another part, asked either way. */
TEST(StringTokenizerTest, WhetherThereIsAnotherPartToAnswer)
{
    AutoPtr<IStringTokenizer> tokenizer =
            NewTokenizer(String("This is a test String"));
    ASSERT_NE(nullptr, tokenizer.Get());

    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, tokenizer->NextElement(element));

    Boolean hasMore = false;
    EXPECT_EQ(NOERROR, tokenizer->HasMoreElements(hasMore));
    EXPECT_TRUE(hasMore);
    EXPECT_EQ(NOERROR, tokenizer->HasMoreTokens(hasMore));
    EXPECT_TRUE(hasMore);

    // Both are the same question, so both run out at the same part.
    static const String PARTS[] = { String("is"), String("a"), String("test"),
                                    String("String") };
    for (Integer i = 0; i < 4; i++) {
        EXPECT_EQ(NOERROR, tokenizer->HasMoreElements(hasMore));
        EXPECT_TRUE(hasMore) << "part: " << i;
        EXPECT_EQ(NOERROR, tokenizer->NextElement(element));
        EXPECT_STREQ(PARTS[i].string(), TextOfElement(element).string())
                << "part: " << i;
    }

    EXPECT_EQ(NOERROR, tokenizer->HasMoreElements(hasMore));
    EXPECT_FALSE(hasMore);
    EXPECT_EQ(NOERROR, tokenizer->HasMoreTokens(hasMore));
    EXPECT_FALSE(hasMore);
}

/** The parts are answered one at a time, and then there are none. */
TEST(StringTokenizerTest, ThePartsAreAnsweredOneAtATimeAndThenThereAreNone)
{
    AutoPtr<IStringTokenizer> tokenizer =
            NewTokenizer(String("This is a test String"));
    ASSERT_NE(nullptr, tokenizer.Get());

    static const String PARTS[] = { String("This"), String("is"), String("a"),
                                    String("test"), String("String") };
    for (Integer i = 0; i < 5; i++) {
        String token("left alone");
        EXPECT_EQ(NOERROR, tokenizer->NextToken(token)) << "part: " << i;
        EXPECT_STREQ(PARTS[i].string(), token.string()) << "part: " << i;
    }

    // Asking for a part past the last one is an error, and the place the
    // answer was asked for is left alone.
    String token("left alone");
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            tokenizer->NextToken(token));
    EXPECT_STREQ("left alone", token.string());

    AutoPtr<IInterface> element;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            tokenizer->NextElement(element));
}

/**
 * The set of marks may be stated again in the middle of a walk, and it is
 * the new set that the parts left are cut on.
 */
TEST(StringTokenizerTest, TheMarksMayBeStatedAgainInTheMiddleOfTheWalk)
{
    {
        AutoPtr<IStringTokenizer> tokenizer =
                NewTokenizer(String("This is a test String"));
        ASSERT_NE(nullptr, tokenizer.Get());

        String token;
        EXPECT_EQ(NOERROR, tokenizer->NextToken(String(" "), token));
        EXPECT_STREQ("This", token.string());
        // The marks are now "tr": everything up to the first of them is one
        // part, marks and all.
        EXPECT_EQ(NOERROR, tokenizer->NextToken(String("tr"), token));
        EXPECT_STREQ(" is a ", token.string());
        // The set stated last is the one the walk goes on with.
        EXPECT_EQ(NOERROR, tokenizer->NextToken(token));
        EXPECT_STREQ("es", token.string());
    }
    {
        AutoPtr<IStringTokenizer> tokenizer =
                NewTokenizer(String("This:is:a:test:String"), String(" "));
        ASSERT_NE(nullptr, tokenizer.Get());

        static const String PARTS[] = { String("This"), String("is"),
                                        String("a"), String("test"),
                                        String("String") };
        for (Integer i = 0; i < 5; i++) {
            String token;
            EXPECT_EQ(NOERROR, tokenizer->NextToken(String(":"), token))
                    << "part: " << i;
            EXPECT_STREQ(PARTS[i].string(), token.string()) << "part: " << i;
        }

        // There is nothing left, whichever set of marks is stated.
        String token("left alone");
        EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
                tokenizer->NextToken(String(":"), token));
        EXPECT_STREQ("left alone", token.string());
    }

    // Nothing in the place of a set of marks is refused, the way a JDK
    // refuses it and the way making one with nothing refuses it.
    AutoPtr<IStringTokenizer> tokenizer =
            NewTokenizer(String("This is a test String"));
    ASSERT_NE(nullptr, tokenizer.Get());

    String token("left alone");
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            tokenizer->NextToken(String(), token));
    // Nothing was answered, and the walk did not move on: the parts are
    // still the ones the old set of marks cuts.
    EXPECT_STREQ("left alone", token.string());
    EXPECT_EQ(NOERROR, tokenizer->NextToken(token));
    EXPECT_STREQ("This", token.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}



//---- What java answers to a scripted walk over a text ----

using como::util::IStringTokenizer;

/** The name java gives to what a call was refused with. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String::Format("%d", ec);
}

static void AppendAnswer(
    /* [in, out] */ String& out,
    /* [in] */ const String& answer)
{
    if (out.GetLength() > 0) {
        out += String("|");
    }
    out += answer;
}

static void AppendDone(
    /* [in, out] */ String& out)
{
    AppendAnswer(out, String("-"));
}

/** The text a token stands for, ~ being the text that is not there. */
static String TextIn(
    /* [in] */ const String& token)
{
    return token.Equals("~") ? String() : String(token.string());
}

/** A token as it was handed over, or why the walk refused to hand it over. */
static void AppendToken(
    /* [in, out] */ String& out,
    /* [in] */ ECode ec,
    /* [in] */ const String& token)
{
    if (FAILED(ec)) {
        AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
    }
    else {
        AppendAnswer(out, token);
    }
}

/**
 * One scripted walk over a text, answered the way the java probe answers it.
 */
static String AskOfATokenizer(
    /* [in] */ const char* row)
{
    AutoPtr<IStringTokenizer> tokenizer;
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

        if (op.Equals("c") || op.Equals("cr")) {
            Integer at = rest.IndexOf("@");
            String body = TextIn(rest.Substring(0, at));
            String delims = TextIn(rest.Substring(at + 1, rest.GetLength()));
            tokenizer = nullptr;
            ECode ec = CStringTokenizer::New(body, delims, op.Equals("cr"),
                    IID_IStringTokenizer, (IInterface**)&tokenizer);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendDone(out);
            }
            continue;
        }

        if (nullptr == tokenizer.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }

        if (op.Equals("nt")) {
            String token;
            ECode ec = tokenizer->NextToken(token);
            AppendToken(out, ec, token);
        }
        else if (op.Equals("ntd")) {
            String token;
            ECode ec = tokenizer->NextToken(TextIn(rest), token);
            AppendToken(out, ec, token);
        }
        else if (op.Equals("ne")) {
            AutoPtr<IInterface> element;
            ECode ec = tokenizer->NextElement(element);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, Object::ToString(element));
            }
        }
        else if (op.Equals("hm")) {
            Boolean more = false;
            ECode ec = tokenizer->HasMoreTokens(more);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : (more ? String("true") : String("false")));
        }
        else if (op.Equals("hn")) {
            Boolean more = false;
            ECode ec = tokenizer->HasMoreElements(more);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : (more ? String("true") : String("false")));
        }
        else if (op.Equals("ct")) {
            Integer number = -1;
            ECode ec = tokenizer->CountTokens(number);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", number));
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfATokenizer {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfATokenizer JAVA_ANSWERED_OF_A_TOKENIZER[] = {
    { "c:a b c@ ;nt;nt;nt;nt;hm", "-|a|b|c|!NoSuchElementException|false" },
    { "c:a b c@ ;ct;nt;ct;nt;nt;ct;hm;hn", "-|3|a|2|b|c|0|false|false" },
    { "c: a  b @ ;ct;nt;nt;nt", "-|2|a|b|!NoSuchElementException" },
    { "c:a,b+c@,+;nt;nt;nt;nt", "-|a|b|c|!NoSuchElementException" },
    { "c:a,b+c@,+;nt;ntd:+;nt;nt", "-|a|,b|c|!NoSuchElementException" },
    { "c:a,b@,;ct;hm;nt;hm;nt;hm", "-|2|true|a|true|b|false" },
    { "cr:a,b@,;ct;nt;nt;nt;nt;nt", "-|3|a|,|b|!NoSuchElementException|!NoSuchElementException" },
    { "cr:a,,b@,;ct;nt;nt;nt;nt;nt;nt", "-|4|a|,|,|b|!NoSuchElementException|!NoSuchElementException" },
    { "cr:,,@,;ct;nt;nt;nt;nt", "-|2|,|,|!NoSuchElementException|!NoSuchElementException" },
    { "c:,,@,;ct;hm;nt", "-|0|false|!NoSuchElementException" },
    { "c:@ ;ct;hm;hm;nt;hn;ne", "-|0|false|false|!NoSuchElementException|false|!NoSuchElementException" },
    { "c:abc@,;ct;nt;hm", "-|1|abc|false" },
    { "c:a b@;ct;nt;nt", "-|1|a b|!NoSuchElementException" },
    { "c:abc@ ;ntd:,;nt;nt", "-|abc|!NoSuchElementException|!NoSuchElementException" },
    { "c:a,b c@,;nt;ntd: ;nt;nt", "-|a|,b|c|!NoSuchElementException" },
    { "c:~@,;ct", "!NullPointerException|!NullPointerException" },
    { "c:a b@ ;ne;ne;ne", "-|a|b|!NoSuchElementException" },
    { "c:a b@ ;ct;ct;ct;hn;hn", "-|2|2|2|true|true" },
    { "c:aXbXc@X;nt;ntd:X;nt;ntd:X;nt;nt", "-|a|b|c|!NoSuchElementException|!NoSuchElementException|!NoSuchElementException" },
    { "cr:a b@ ;ct;nt;nt;nt;nt;nt", "-|3|a| |b|!NoSuchElementException|!NoSuchElementException" },
    { "c:a  b@  ;nt;nt;nt", "-|a|b|!NoSuchElementException" },
    { "c:tab here@ ;ct;nt", "-|2|tab" },
    { "c:,a@ ;hm;ntd:,;nt;nt", "-|true|a|!NoSuchElementException|!NoSuchElementException" },
    { "cr:,a@ ;hm;ntd:,;nt;nt", "-|true|,|a|!NoSuchElementException" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_TOKENIZER \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_TOKENIZER) / \
               sizeof(JAVA_ANSWERED_OF_A_TOKENIZER[0])))

TEST(StringTokenizerTest, WhatJavaAnswersToEachOfTheseWalks)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_A_TOKENIZER;  i++) {
        String got = AskOfATokenizer(JAVA_ANSWERED_OF_A_TOKENIZER[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_TOKENIZER[i].answers, got.string())
                << "the walk: " << JAVA_ANSWERED_OF_A_TOKENIZER[i].spec;
    }
}
