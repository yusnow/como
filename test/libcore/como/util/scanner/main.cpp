/*
 * Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
 *
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
 */

#include <gtest/gtest.h>
#include <string.h>

#include <comoobj.h>
#include "como/core/SyncObject.h"
#include <como/util/Scanner.h>
#include "como.io.IReader.h"

using namespace como;
using como::core::SyncObject;
using como::io::IReader;
using como::io::IID_IReader;
using como::util::Scanner;

namespace {

/**
 * The source the scanner reads: a text held whole, handed out one character
 * at a time (the texts of these tests are all ASCII, so one byte is one
 * character).
 */
class ATextWhole258
    : public SyncObject
    , public IReader
{
public:
    COMO_INTERFACE_DECL();

    ATextWhole258(const char* text)
        : mText(text)
    {}

    ECode Close() override
    {
        return NOERROR;
    }

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override
    {
        supported = false;
        return NOERROR;
    }

    ECode IsReady(
        /* [out] */ Boolean& ready) override
    {
        ready = true;
        return NOERROR;
    }

    ECode Mark(
        /* [in] */ Integer readAheadLimit) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Read(
        /* [out] */ Integer& c) override
    {
        if (mAt >= (Integer)mText.size()) {
            c = -1;
            return NOERROR;
        }
        c = (unsigned char)mText[mAt++];
        return NOERROR;
    }

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [out] */ Integer& number) override
    {
        number = 0;
        return NOERROR;
    }

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override
    {
        number = 0;
        return NOERROR;
    }

    ECode Reset() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Skip(
        /* [in] */ Long count,
        /* [out] */ Long& number) override
    {
        mAt += (size_t)count;
        if (mAt > (Integer)mText.size()) {
            mAt = (Integer)mText.size();
        }
        number = count;
        return NOERROR;
    }

private:
    std::string mText;
    Integer mAt = 0;
};

COMO_INTERFACE_IMPL_1(ATextWhole258, SyncObject, IReader);

Scanner* Over(const char* text)
{
    return new Scanner(new ATextWhole258(text));
}

}

/**
 * What was put in comes back token by token, and after the last one the
 * questions answer that there is nothing more - which is java's
 * NoSuchElementException for a next() past the end.
 */
TEST(ScannerTest, WhatWasPutInComesBackTokenByToken)
{
    Scanner* scanner = Over("a bb ccc\n1 22\n");
    ASSERT_TRUE(scanner != nullptr);

    String token;
    EXPECT_EQ(NOERROR, scanner->Next(token));
    EXPECT_STREQ("a", token.string());
    EXPECT_EQ(NOERROR, scanner->Next(token));
    EXPECT_STREQ("bb", token.string());
    EXPECT_EQ(NOERROR, scanner->Next(token));
    EXPECT_STREQ("ccc", token.string());
    EXPECT_TRUE(scanner->HasNext());

    String line;
    EXPECT_EQ(NOERROR, scanner->NextLine(line));
    EXPECT_STREQ("1 22", line.string());

    EXPECT_FALSE(scanner->HasNext());
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, scanner->Next(token));
    delete scanner;
}

/**
 * The number questions take the tokens that are numbers and leave the ones
 * that are not standing where they were, the way java leaves a mismatched
 * token for the next question.
 */
TEST(ScannerTest, TheNumberQuestionsTakeTheTokensThatAreNumbers)
{
    Scanner* scanner = Over("12 -34 5.5 99");
    ASSERT_TRUE(scanner != nullptr);

    Integer value = 0;
    EXPECT_TRUE(scanner->HasNextInt());
    EXPECT_EQ(NOERROR, scanner->NextInt(value));
    EXPECT_EQ(12, value);
    EXPECT_TRUE(scanner->HasNextInt());
    EXPECT_EQ(NOERROR, scanner->NextInt(value));
    EXPECT_EQ(-34, value);

    EXPECT_FALSE(scanner->HasNextLong()) << "5.5 is not a long";
    Long large = 0;
    EXPECT_EQ(como::core::E_NUMBER_FORMAT_EXCEPTION, scanner->NextLong(large));
    EXPECT_FALSE(scanner->HasNextInt()) << "and 5.5 is not an int either";
    EXPECT_EQ(como::core::E_NUMBER_FORMAT_EXCEPTION, scanner->NextInt(value));

    Double number = 0;
    EXPECT_TRUE(scanner->HasNextDouble());
    EXPECT_EQ(NOERROR, scanner->NextDouble(number));
    EXPECT_DOUBLE_EQ(5.5, number);

    EXPECT_EQ(NOERROR, scanner->NextInt(value));
    EXPECT_EQ(99, value);
    delete scanner;
}

/**
 * A token held back by the token walk stands at the beginning of the line
 * the nextLine reads, the way java's nextLine takes what next() had held.
 */
TEST(ScannerTest, TheLineTakesWhatTheTokenWalkHeldBack)
{
    Scanner* scanner = Over("aa bb\nc");
    ASSERT_TRUE(scanner != nullptr);

    String token;
    EXPECT_EQ(NOERROR, scanner->Next(token));
    EXPECT_STREQ("aa", token.string());

    String line;
    EXPECT_EQ(NOERROR, scanner->NextLine(line));
    // The space that stood after aa is part of what is left of the line:
    // java's nextLine answers " bb" here too (JDK probe) - the well-known
    // gotcha of a nextLine after a next().
    EXPECT_STREQ(" bb", line.string());

    EXPECT_EQ(NOERROR, scanner->NextLine(line));
    EXPECT_STREQ("c", line.string());
    delete scanner;
}

/**
 * A line ending written the other way round ends the line all the same, and
 * what follows it is the next line's.
 */
TEST(ScannerTest, TheOtherLineEndingEndsTheLineAllTheSame)
{
    Scanner* scanner = Over("x\r\ny");
    ASSERT_TRUE(scanner != nullptr);

    String line;
    EXPECT_EQ(NOERROR, scanner->NextLine(line));
    EXPECT_STREQ("x", line.string());

    String token;
    EXPECT_EQ(NOERROR, scanner->Next(token));
    EXPECT_STREQ("y", token.string());
    delete scanner;
}

/**
 * B256: a scanner that has been closed answers IllegalStateException for
 * every question with a place to answer it in (java's ensureOpen), and says
 * there is nothing ahead for the questions that have no place - which is a
 * deviation of this tree's Boolean hasNext, recorded and not hidden.
 */
TEST(ScannerTest, WhatAClosedScannerAnswers)
{
    Scanner* scanner = Over("a b");
    ASSERT_TRUE(scanner != nullptr);
    EXPECT_FALSE(scanner->IsClosed());
    scanner->Close();
    EXPECT_TRUE(scanner->IsClosed());
    scanner->Close();
    EXPECT_TRUE(scanner->IsClosed()) << "and a second close changes nothing";

    String token;
    String line;
    Integer value = 0;
    Long large = 0;
    Double number = 0;
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, scanner->Next(token));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, scanner->NextLine(line));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, scanner->NextInt(value));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, scanner->NextLong(large));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, scanner->NextDouble(number));

    // java's hasNext throws the same way; this one's hasNext answers a
    // Boolean and has nowhere to put it - the deviation is recorded (B256),
    // not hidden.
    EXPECT_FALSE(scanner->HasNext());
    delete scanner;
}

/**
 * What java answers of a token that stands alone: what its Scanner takes as a
 * number with a point in it, and what it takes as a whole number. A token that
 * is not the number asked for is refused and stays where it was.
 *
 * The shapes were taken from a JDK run, one token at a time; the row of nothing
 * is left out on purpose - what is answered for NaN differs in its sign bit
 * (recorded as an open point in the audit), so that row only says it is NaN.
 */
struct ScannerOfOneToken {
    const char* token;
    Boolean isANumber;
    Boolean numberTaken;
    unsigned long long numberBits;
    Boolean isAWhole;
    Boolean wholeTaken;
    Integer whole;
};

static const ScannerOfOneToken kJavaAnsweredOfAToken[] = {
    { "0x1.0p3", true, true, 0x4020000000000000ULL, false, false, 0 },
    { "0x1p3", false, false, 0, false, false, 0 },
    { "0x10", false, false, 0, false, false, 0 },
    { "1d", false, false, 0, false, false, 0 },
    { "1e3", true, true, 0x408f400000000000ULL, false, false, 0 },
    { "Infinity", true, true, 0x7ff0000000000000ULL, false, false, 0 },
    { "-Infinity", true, true, 0xfff0000000000000ULL, false, false, 0 },
    { "1_000", false, false, 0, false, false, 0 },
    { ".5", true, true, 0x3fe0000000000000ULL, false, false, 0 },
    { "5.", true, true, 0x4014000000000000ULL, false, false, 0 },
    { "+7", true, true, 0x401c000000000000ULL, true, true, 7 },
    { "2147483648", true, true, 0x41e0000000000000ULL, false, false, 0 },
    { "12.0", true, true, 0x4028000000000000ULL, false, false, 0 }
};

static unsigned long long BitsOfADouble258(Double value)
{
    unsigned long long bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

TEST(ScannerTest, WhatJavaAnswersOfATokenThatStandsAlone)
{
    for (Integer i = 0;  i < (Integer)(sizeof(kJavaAnsweredOfAToken) /
            sizeof(kJavaAnsweredOfAToken[0]));  i++) {
        const ScannerOfOneToken& row = kJavaAnsweredOfAToken[i];

        Scanner* asked = Over(row.token);
        EXPECT_EQ(row.isANumber, asked->HasNextDouble()) << "the token: " << row.token;
        delete asked;

        asked = Over(row.token);
        Double number = 0.0;
        ECode ec = asked->NextDouble(number);
        if (row.numberTaken) {
            EXPECT_EQ(NOERROR, ec) << "the token: " << row.token;
            EXPECT_EQ(row.numberBits, BitsOfADouble258(number)) << "the token: " << row.token;
        }
        else {
            EXPECT_EQ(como::core::E_NUMBER_FORMAT_EXCEPTION, ec) << "the token: " << row.token;
        }
        delete asked;

        asked = Over(row.token);
        EXPECT_EQ(row.isAWhole, asked->HasNextInt()) << "the token: " << row.token;
        delete asked;

        asked = Over(row.token);
        Integer whole = 0;
        ec = asked->NextInt(whole);
        if (row.wholeTaken) {
            EXPECT_EQ(NOERROR, ec) << "the token: " << row.token;
            EXPECT_EQ(row.whole, whole) << "the token: " << row.token;
        }
        else {
            EXPECT_EQ(como::core::E_NUMBER_FORMAT_EXCEPTION, ec) << "the token: " << row.token;
        }
        delete asked;
    }

    // The one that has nothing to hold: java answers NaN for it, and by the
    // same bits - 0x7ff8000000000000, not the negative nothing the machine
    // makes out of 0.0 / 0.0 (B268).
    Scanner* asked = Over("NaN");
    Double nothing = 0.0;
    EXPECT_TRUE(asked->HasNextDouble());
    EXPECT_EQ(NOERROR, asked->NextDouble(nothing));
    EXPECT_TRUE(nothing != nothing);
    EXPECT_EQ(0x7ff8000000000000ULL, BitsOfADouble258(nothing));
    delete asked;
}


/**
 * What java answers when the input has run out and a line is asked for: a line
 * that is there comes back, and asking past the last one is a
 * NoSuchElementException - not an empty line. An empty line is a line of its
 * own ("\n" is one), which is what makes the two different.
 */
TEST(ScannerTest, WhatTheEndOfTheInputAnswersToALine)
{
    // Nothing at all: there is no line to read.
    Scanner* empty = Over("");
    ASSERT_TRUE(empty != nullptr);
    String line;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, empty->NextLine(line));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, empty->NextLine(line));
    delete empty;

    // One line with no ending after it: that line, and then no more.
    Scanner* one = Over("x");
    ASSERT_TRUE(one != nullptr);
    EXPECT_EQ(NOERROR, one->NextLine(line));
    EXPECT_STREQ("x", line.string());
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, one->NextLine(line));
    delete one;

    // A line ending with nothing in front of it is a line all the same.
    Scanner* blank = Over("\n");
    ASSERT_TRUE(blank != nullptr);
    EXPECT_EQ(NOERROR, blank->NextLine(line));
    EXPECT_STREQ("", line.string());
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, blank->NextLine(line));
    delete blank;

    // Two words with no ending after them are one line.
    Scanner* words = Over("a b");
    ASSERT_TRUE(words != nullptr);
    EXPECT_EQ(NOERROR, words->NextLine(line));
    EXPECT_STREQ("a b", line.string());
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, words->NextLine(line));
    delete words;

    // And each way of ending a line ends it, with no carriage return left in
    // what comes back.
    const char* ends[] = { "a\r\nb", "a\rb", "a\nb" };
    for (Integer i = 0; i < 3; i++) {
        Scanner* ending = Over(ends[i]);
        ASSERT_TRUE(ending != nullptr);
        EXPECT_EQ(NOERROR, ending->NextLine(line)) << ends[i];
        EXPECT_STREQ("a", line.string()) << ends[i];
        EXPECT_EQ(NOERROR, ending->NextLine(line)) << ends[i];
        EXPECT_STREQ("b", line.string()) << ends[i];
        EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, ending->NextLine(line)) << ends[i];
        delete ending;
    }
}


//---- a fixed run of questions, answered by java first ---------------------
//
// The same run put to java.util.Scanner (probe in /home/xilong/hd8t/tmp/jprobe/sc/S.java,
// JDK 17) over the same input. Two refusals are named differently here than in
// java, and the difference is recorded rather than papered over:
//   java NoSuchElementException      -> E_NO_SUCH_ELEMENT_EXCEPTION
//   java IllegalStateException       -> E_ILLEGAL_STATE_EXCEPTION
//   java InputMismatchException      -> E_NUMBER_FORMAT_EXCEPTION
// The last one is the tree's only refusal for "this token is not the number it
// was asked for": there is no input-mismatch code of its own.

TEST(ScannerTest, WhatJavaAnswersForAFixedRunOfQuestions)
{
    std::vector<String> said;
    auto say = [&said](const String& line) { said.push_back(line); };

    Scanner* sc = Over("1 22 foo 3.5\nbar 0x10");
    ASSERT_TRUE(sc != nullptr);
    say(String::Format("hasNext=%d", sc->HasNext() ? 1 : 0));
    String token;
    ASSERT_EQ(NOERROR, sc->Next(token));
    say(String::Format("next=[%s]", token.string()));
    Integer whole = 0;
    ASSERT_EQ(NOERROR, sc->NextInt(whole));
    say(String::Format("nextInt=%d", whole));
    say(String::Format("hasNextInt=%d", sc->HasNextInt() ? 1 : 0));
    ASSERT_EQ(NOERROR, sc->Next(token));
    say(String::Format("next=[%s]", token.string()));
    Double number = 0.0;
    ASSERT_EQ(NOERROR, sc->NextDouble(number));
    say(String::Format("nextDouble=%g", number));
    String line;
    ASSERT_EQ(NOERROR, sc->NextLine(line));
    say(String::Format("nextLine=[%s]", line.string()));
    ASSERT_EQ(NOERROR, sc->Next(token));
    say(String::Format("next=[%s]", token.string()));
    ASSERT_EQ(NOERROR, sc->Next(token));
    say(String::Format("next=[%s]", token.string()));
    say(String::Format("hasNext=%d", sc->HasNext() ? 1 : 0));
    say(String::Format("next=!%s",
            SUCCEEDED(sc->Next(token)) ? "answered" : "E_NO_SUCH_ELEMENT_EXCEPTION"));
    delete sc;

    // A scanner that was closed answers IllegalStateException for everything.
    sc = Over("a b");
    sc->Close();
    say(String::Format("closed=!%s",
            (como::core::E_ILLEGAL_STATE_EXCEPTION == sc->Next(token)) ?
            "E_ILLEGAL_STATE_EXCEPTION" : "something else"));
    delete sc;

    // A token that is not the number it was asked for: java answers
    // InputMismatch, this tree answers E_NUMBER_FORMAT_EXCEPTION, and the token
    // stands where it was.
    sc = Over("abc");
    say(String::Format("badInt=!%s",
            (como::core::E_NUMBER_FORMAT_EXCEPTION == sc->NextInt(whole)) ?
            "E_NUMBER_FORMAT_EXCEPTION" : "something else"));
    say(String::Format("afterBadHas=%d", sc->HasNext() ? 1 : 0));
    delete sc;

    // Blank input: nothing to take, and java still says nothing was there.
    sc = Over("  ");
    say(String::Format("emptyHas=%d", sc->HasNext() ? 1 : 0));
    delete sc;

    // A number written with an exponent.
    sc = Over("1e5");
    ASSERT_EQ(NOERROR, sc->NextDouble(number));
    say(String::Format("dbl=%g", number));
    delete sc;

    /**
     * Seven more, each on a scanner of its own, where java's answer is easy to
     * get wrong: a leading plus, a tab, what a line holds after a token has
     * been taken out of it, an input of nothing but whitespace and a line
     * ending, a number with room around it, one too big for an Integer, and one
     * written with a float suffix.
     *
     * A no-break space (which java does NOT take for a delimiter) cannot be
     * asked through this reader: it hands out the bytes of the text as chars,
     * so a two-byte character would reach the scanner as two chars.
     */
    sc = Over("+5");
    ASSERT_EQ(NOERROR, sc->NextInt(whole));
    say(String::Format("plus=%d", whole));
    delete sc;

    sc = Over("a	b");
    ASSERT_EQ(NOERROR, sc->Next(token));
    say(String::Format("tab=[%s]", token.string()));
    delete sc;

    sc = Over("x 1 2\n3");
    ASSERT_EQ(NOERROR, sc->Next(token));
    ASSERT_EQ(NOERROR, sc->NextLine(line));
    say(String::Format("lineAfterToken=[%s]", line.string()));
    delete sc;

    sc = Over("  \n  ");
    say(String::Format("blankHas=%d", sc->HasNext() ? 1 : 0));
    delete sc;

    sc = Over(" 5 ");
    ASSERT_EQ(NOERROR, sc->NextInt(whole));
    say(String::Format("spaceInt=%d", whole));
    delete sc;

    sc = Over("99999999999");
    say(String::Format("bigInt=!%s",
            (como::core::E_NUMBER_FORMAT_EXCEPTION == sc->NextInt(whole)) ?
            "E_NUMBER_FORMAT_EXCEPTION" : "something else"));
    delete sc;

    sc = Over("1.5f");
    say(String::Format("floatSuffix=!%s",
            (como::core::E_NUMBER_FORMAT_EXCEPTION == sc->NextDouble(number)) ?
            "E_NUMBER_FORMAT_EXCEPTION" : "something else"));
    delete sc;

    static const char* EXPECTED[] = {
        "hasNext=1", "next=[1]", "nextInt=22", "hasNextInt=0", "next=[foo]",
        "nextDouble=3.5", "nextLine=[]", "next=[bar]", "next=[0x10]",
        "hasNext=0", "next=!E_NO_SUCH_ELEMENT_EXCEPTION",
        "closed=!E_ILLEGAL_STATE_EXCEPTION", "badInt=!E_NUMBER_FORMAT_EXCEPTION",
        "afterBadHas=1", "emptyHas=0", "dbl=100000",
        "plus=5", "tab=[a]", "lineAfterToken=[ 1 2]",
        "blankHas=0", "spaceInt=5", "bigInt=!E_NUMBER_FORMAT_EXCEPTION",
        "floatSuffix=!E_NUMBER_FORMAT_EXCEPTION",
    };
    ASSERT_EQ((size_t)(sizeof(EXPECTED) / sizeof(EXPECTED[0])), said.size());
    for (size_t i = 0; i < said.size(); i++) {
        EXPECT_STREQ(EXPECTED[i], said[i].string()) << "question " << (i + 1);
    }
}
