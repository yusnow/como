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
