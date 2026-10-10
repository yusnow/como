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

// The classes of libcore/src/como/util/regex: Pattern, Matcher, the nested
// Matcher::OffsetBasedMatchResult and the PatternFactory in front of them.
//
// None of them is a coclass - there is no CPattern or CMatcher in the
// metadata - so they cannot be reached through Coclass::CreateObject. A
// client gets a Pattern from PatternFactory::Compile and a Matcher from
// IPattern::Matcher, and that is the way they are exercised here.
//
// Matcher::ToString and Matcher::QuoteReplacement are not part of IMatcher
// and Matcher.h is not one of the exported headers, so a client has no way
// to call them; they are left out for that reason.

#include "como.core.CStringBuffer.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuffer.h"
#include "como.util.regex.IMatcher.h"
#include "como.util.regex.IMatchResult.h"
#include "como.util.regex.IPattern.h"
#include <como/core/CoreUtils.h>
#include <comosp.h>
#include <gtest/gtest.h>
#include <como/util/regex/PatternFactory.h>

using namespace como;
using como::core::CoreUtils;
using como::core::CStringBuffer;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::ICharSequence;
using como::core::IID_IStringBuffer;
using como::core::IStringBuffer;
using como::util::regex::E_PATTERN_SYNTAX_EXCEPTION;
using como::util::regex::IMatcher;
using como::util::regex::IMatchResult;
using como::util::regex::IPattern;
using como::util::regex::PatternFactory;

static AutoPtr<IPattern> Compile(
    const char* regex)
{
    AutoPtr<IPattern> pattern;
    EXPECT_EQ(NOERROR, PatternFactory::Compile(String(regex), pattern));
    return pattern;
}

static AutoPtr<IMatcher> MatcherOf(
    IPattern* pattern,
    const char* input)
{
    AutoPtr<IMatcher> matcher;
    EXPECT_EQ(NOERROR, pattern->Matcher(CoreUtils::Box(String(input)), matcher));
    return matcher;
}

static Boolean Found(
    IMatcher* matcher)
{
    Boolean found = false;
    EXPECT_EQ(NOERROR, matcher->Find(found));
    return found;
}

// ---------------------------------------------------------------------------
// Pattern
// ---------------------------------------------------------------------------

TEST(PatternTest, CompileKeepsThePatternAndTheFlags)
{
    AutoPtr<IPattern> pattern = Compile("a(b)c");
    ASSERT_TRUE(pattern != nullptr);

    String pattStr;
    ASSERT_TRUE(SUCCEEDED(pattern->GetPattern(pattStr)));
    EXPECT_STREQ("a(b)c", pattStr.string());

    // As in Java, the description of a Pattern is the pattern itself.
    ASSERT_TRUE(SUCCEEDED(pattern->ToString(pattStr)));
    EXPECT_STREQ("a(b)c", pattStr.string());

    Integer flags;
    ASSERT_TRUE(SUCCEEDED(pattern->Flags(flags)));
    EXPECT_EQ(0, flags);
}

TEST(PatternTest, CompileWithFlagsKeepsAndHonoursThem)
{
    const Integer caseInsensitive = IPattern::CASE_INSENSITIVE;
    AutoPtr<IPattern> pattern;
    ASSERT_EQ(NOERROR, PatternFactory::Compile(String("como"),
            caseInsensitive, pattern));
    ASSERT_TRUE(pattern != nullptr);

    Integer flags;
    ASSERT_TRUE(SUCCEEDED(pattern->Flags(flags)));
    EXPECT_EQ(caseInsensitive, flags);

    AutoPtr<IMatcher> matcher = MatcherOf(pattern, "COMO");
    ASSERT_TRUE(matcher != nullptr);
    Boolean matched;
    ASSERT_TRUE(SUCCEEDED(matcher->Matches(matched)));
    EXPECT_TRUE(matched);
}

TEST(PatternTest, CompileRejectsTheFlagsItCannotHonour)
{
    AutoPtr<IPattern> pattern;

    // CANON_EQ has no counterpart in ICU and is refused outright.
    const Integer canonEq = IPattern::CANON_EQ;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
              PatternFactory::Compile(String("a"), canonEq, pattern));
    EXPECT_TRUE(pattern == nullptr);

    // 0x100 is not a flag of IPattern at all.
    const Integer unknownFlag = 0x100;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              PatternFactory::Compile(String("a"), unknownFlag, pattern));
    EXPECT_TRUE(pattern == nullptr);
}

TEST(PatternTest, CompileRejectsABrokenPattern)
{
    AutoPtr<IPattern> pattern;
    EXPECT_EQ(E_PATTERN_SYNTAX_EXCEPTION,
              PatternFactory::Compile(String("(a"), pattern));
    EXPECT_TRUE(pattern == nullptr);
}

TEST(PatternTest, SplitWithoutALimit)
{
    AutoPtr<IPattern> pattern = Compile(",");
    ASSERT_TRUE(pattern != nullptr);

    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(pattern->Split(CoreUtils::Box(String("a,b,c")),
            &partsHeld)));
            if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    ASSERT_EQ(3, parts.GetLength());
    EXPECT_STREQ("a", parts[0].string());
    EXPECT_STREQ("b", parts[1].string());
    EXPECT_STREQ("c", parts[2].string());
}

TEST(PatternTest, SplitWithALimit)
{
    AutoPtr<IPattern> pattern = Compile(",");
    ASSERT_TRUE(pattern != nullptr);

    // The last part keeps what is left, separators and all.
    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(pattern->Split(CoreUtils::Box(String("a,b,c")), 2,
            &partsHeld)));
            if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    ASSERT_EQ(2, parts.GetLength());
    EXPECT_STREQ("a", parts[0].string());
    EXPECT_STREQ("b,c", parts[1].string());
}

TEST(PatternTest, SplitOfAnInputOfNothingButSeparatorsIsEmpty)
{
    // As in Java, the trailing empty parts are dropped and none is left.
    AutoPtr<IPattern> pattern = Compile(",");
    ASSERT_TRUE(pattern != nullptr);

    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(pattern->Split(CoreUtils::Box(String(",,,")),
            &partsHeld)));
            if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    EXPECT_EQ(0, parts.GetLength());
}

TEST(PatternTest, SplitOfAnEmptyInputKeepsOneEmptyPart)
{
    AutoPtr<IPattern> pattern = Compile(",");
    ASSERT_TRUE(pattern != nullptr);

    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(pattern->Split(CoreUtils::Box(String("")), &partsHeld)));
    if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    ASSERT_EQ(1, parts.GetLength());
    EXPECT_STREQ("", parts[0].string());
}

TEST(PatternTest, SplitWithoutAMatchReturnsTheWholeInput)
{
    AutoPtr<IPattern> pattern = Compile("x");
    ASSERT_TRUE(pattern != nullptr);

    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(pattern->Split(CoreUtils::Box(String("abc")),
            &partsHeld)));
            if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    ASSERT_EQ(1, parts.GetLength());
    EXPECT_STREQ("abc", parts[0].string());
}

TEST(PatternTest, SplitWithAPatternInsteadOfOneCharacter)
{
    // "\\s+" is more than one character, so there is no fast path and the
    // matcher walks the input instead.
    AutoPtr<IPattern> pattern = Compile("\\s+");
    ASSERT_TRUE(pattern != nullptr);

    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(pattern->Split(CoreUtils::Box(String("a b  c")),
            &partsHeld)));
            if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    ASSERT_EQ(3, parts.GetLength());
    EXPECT_STREQ("a", parts[0].string());
    EXPECT_STREQ("b", parts[1].string());
    EXPECT_STREQ("c", parts[2].string());
}

TEST(PatternTest, QuoteMakesThePatternMatchLiterally)
{
    String quoted;
    ASSERT_TRUE(SUCCEEDED(PatternFactory::Quote(String("a.b"), quoted)));
    EXPECT_STREQ("\\Qa.b\\E", quoted.string());

    AutoPtr<IPattern> pattern;
    ASSERT_EQ(NOERROR, PatternFactory::Compile(quoted, pattern));
    ASSERT_TRUE(pattern != nullptr);

    Boolean matched;
    AutoPtr<IMatcher> matcher = MatcherOf(pattern, "axb");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(SUCCEEDED(matcher->Matches(matched)));
    EXPECT_FALSE(matched);

    matcher = MatcherOf(pattern, "a.b");
    ASSERT_TRUE(SUCCEEDED(matcher->Matches(matched)));
    EXPECT_TRUE(matched);
}

TEST(PatternTest, QuoteEscapesAnEmbeddedQuoteEnd)
{
    // "\\E" inside the text would end the quotation early, so it is split.
    String quoted;
    ASSERT_TRUE(SUCCEEDED(PatternFactory::Quote(String("a\\Eb"), quoted)));
    EXPECT_STREQ("\\Qa\\E\\\\E\\Qb\\E", quoted.string());
}

// ---------------------------------------------------------------------------
// PatternFactory
// ---------------------------------------------------------------------------

TEST(PatternFactoryTest, CompileIsWhatMakesAPattern)
{
    AutoPtr<IPattern> pattern;
    ASSERT_EQ(NOERROR, PatternFactory::Compile(String("\\d+"), pattern));
    ASSERT_TRUE(pattern != nullptr);

    String pattStr;
    ASSERT_TRUE(SUCCEEDED(pattern->GetPattern(pattStr)));
    EXPECT_STREQ("\\d+", pattStr.string());

    const Integer dotAll = IPattern::DOTALL;
    ASSERT_EQ(NOERROR, PatternFactory::Compile(String("a.b"), dotAll, pattern));
    ASSERT_TRUE(pattern != nullptr);

    Integer flags;
    ASSERT_TRUE(SUCCEEDED(pattern->Flags(flags)));
    EXPECT_EQ(dotAll, flags);
}

TEST(PatternFactoryTest, MatchesAnchorsTheWholeInput)
{
    Boolean matched;
    ASSERT_TRUE(SUCCEEDED(PatternFactory::Matches(String("\\d+"),
            CoreUtils::Box(String("123")), matched)));
    EXPECT_TRUE(matched);

    ASSERT_TRUE(SUCCEEDED(PatternFactory::Matches(String("\\d+"),
            CoreUtils::Box(String("123a")), matched)));
    EXPECT_FALSE(matched);
}

TEST(PatternFactoryTest, FastSplitSplitsOnOneCharacter)
{
    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(PatternFactory::FastSplit(String(","),
            String("a,b,c"), 0, &partsHeld)));
            if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    ASSERT_EQ(3, parts.GetLength());
    EXPECT_STREQ("a", parts[0].string());
    EXPECT_STREQ("b", parts[1].string());
    EXPECT_STREQ("c", parts[2].string());
}

TEST(PatternFactoryTest, FastSplitKeepsAtMostLimitParts)
{
    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(PatternFactory::FastSplit(String(","),
            String("a,b,c"), 2, &partsHeld)));
            if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    ASSERT_EQ(2, parts.GetLength());
    EXPECT_STREQ("a", parts[0].string());
    EXPECT_STREQ("b,c", parts[1].string());
}

TEST(PatternFactoryTest, FastSplitGivesUpOnAnythingButOneCharacter)
{
    // Nothing comes back, and that is the signal for Pattern::Split to walk
    // the input with a matcher.
    Array<String> parts;
    Array<String>* partsHeld = nullptr;
    ASSERT_TRUE(SUCCEEDED(PatternFactory::FastSplit(String("\\d+"),
            String("a1b"), 0, &partsHeld)));
            if (nullptr != partsHeld) { parts = *partsHeld; delete partsHeld; }
    EXPECT_TRUE(parts.IsNull());
}

// ---------------------------------------------------------------------------
// Matcher
// ---------------------------------------------------------------------------

TEST(MatcherTest, MatchesAnchorsTheWholeInput)
{
    AutoPtr<IPattern> pattern = Compile("\\d+");
    ASSERT_TRUE(pattern != nullptr);

    Boolean matched;
    AutoPtr<IMatcher> matcher = MatcherOf(pattern, "123");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(SUCCEEDED(matcher->Matches(matched)));
    EXPECT_TRUE(matched);

    matcher = MatcherOf(pattern, "123a");
    ASSERT_TRUE(SUCCEEDED(matcher->Matches(matched)));
    EXPECT_FALSE(matched);
}

TEST(MatcherTest, FindWalksThroughTheMatches)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "banana");
    ASSERT_TRUE(matcher != nullptr);

    const Integer expected[] = { 1, 3, 5 };
    Integer start;
    for (Integer i = 0; i < 3; i++) {
        ASSERT_TRUE(Found(matcher)) << "the match number " << i;
        ASSERT_TRUE(SUCCEEDED(matcher->Start(start)));
        EXPECT_EQ(expected[i], start);
    }

    // There is no fourth "a" in "banana".
    EXPECT_FALSE(Found(matcher));
}

TEST(MatcherTest, FindFromAStartPositionResetsTheSearch)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("\\d"), "a1b2c3");
    ASSERT_TRUE(matcher != nullptr);

    Boolean found;
    Integer start;
    ASSERT_TRUE(SUCCEEDED(matcher->Find(2, found)));
    ASSERT_TRUE(found);
    ASSERT_TRUE(SUCCEEDED(matcher->Start(start)));
    EXPECT_EQ(3, start);

    ASSERT_TRUE(SUCCEEDED(matcher->Find(0, found)));
    ASSERT_TRUE(found);
    ASSERT_TRUE(SUCCEEDED(matcher->Start(start)));
    EXPECT_EQ(1, start);
}

TEST(MatcherTest, FindRejectsAStartOutsideTheInput)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("\\d"), "a1b");
    ASSERT_TRUE(matcher != nullptr);

    Boolean found;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, matcher->Find(-1, found));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, matcher->Find(4, found));
}

TEST(MatcherTest, LookingAtMatchesOnlyTheBeginning)
{
    Boolean looking;
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "abc");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(SUCCEEDED(matcher->LookingAt(looking)));
    EXPECT_TRUE(looking);

    matcher = MatcherOf(Compile("b"), "abc");
    ASSERT_TRUE(SUCCEEDED(matcher->LookingAt(looking)));
    EXPECT_FALSE(looking);
}

TEST(MatcherTest, GroupReturnsTheWholeMatchAndTheCaptures)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("(a)(b)"), "ab");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    String group;
    ASSERT_TRUE(SUCCEEDED(matcher->Group(group)));
    EXPECT_STREQ("ab", group.string());
    ASSERT_TRUE(SUCCEEDED(matcher->Group(1, group)));
    EXPECT_STREQ("a", group.string());
    ASSERT_TRUE(SUCCEEDED(matcher->Group(2, group)));
    EXPECT_STREQ("b", group.string());

    Integer groupCount;
    ASSERT_TRUE(SUCCEEDED(matcher->GroupCount(groupCount)));
    EXPECT_EQ(2, groupCount);
}

TEST(MatcherTest, StartAndEndReportTheMatchBoundaries)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("\\d+"), "xx123yy");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    Integer start, end;
    ASSERT_TRUE(SUCCEEDED(matcher->Start(start)));
    ASSERT_TRUE(SUCCEEDED(matcher->End(end)));
    EXPECT_EQ(2, start);
    EXPECT_EQ(5, end);

    // The same bounds, asked for group 0.
    Integer groupStart, groupEnd;
    ASSERT_TRUE(SUCCEEDED(matcher->Start(0, groupStart)));
    ASSERT_TRUE(SUCCEEDED(matcher->End(0, groupEnd)));
    EXPECT_EQ(2, groupStart);
    EXPECT_EQ(5, groupEnd);
}

TEST(MatcherTest, GroupOfACaptureThatDidNotParticipateIsNull)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("(a)|(b)"), "b");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    String group;
    ASSERT_TRUE(SUCCEEDED(matcher->Group(1, group)));
    EXPECT_TRUE(group.IsNull());
    ASSERT_TRUE(SUCCEEDED(matcher->Group(2, group)));
    EXPECT_STREQ("b", group.string());
}

TEST(MatcherTest, AskingForTheMatchBeforeThereIsOneIsIllegal)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "abc");
    ASSERT_TRUE(matcher != nullptr);

    String group;
    Integer index;
    AutoPtr<IMatchResult> result;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, matcher->Group(group));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, matcher->Start(index));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, matcher->End(index));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, matcher->ToMatchResult(result));
}

TEST(MatcherTest, ReplaceAllRewritesEveryMatch)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "banana");
    ASSERT_TRUE(matcher != nullptr);

    String replaced;
    ASSERT_TRUE(SUCCEEDED(matcher->ReplaceAll(String("o"), replaced)));
    EXPECT_STREQ("bonono", replaced.string());
}

TEST(MatcherTest, ReplaceFirstRewritesOnlyTheFirstMatch)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "banana");
    ASSERT_TRUE(matcher != nullptr);

    String replaced;
    ASSERT_TRUE(SUCCEEDED(matcher->ReplaceFirst(String("o"), replaced)));
    EXPECT_STREQ("bonana", replaced.string());
}

TEST(MatcherTest, ReplaceAllUnderstandsGroupReferences)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a(b)c"), "abc");
    ASSERT_TRUE(matcher != nullptr);

    String replaced;
    ASSERT_TRUE(SUCCEEDED(matcher->ReplaceAll(String("[$1]"), replaced)));
    EXPECT_STREQ("[b]", replaced.string());
}

TEST(MatcherTest, AppendReplacementAndAppendTailFillTheBuffer)
{
    AutoPtr<IStringBuffer> sb;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer,
            (IInterface**)&sb));
    ASSERT_TRUE(sb != nullptr);

    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a(b)"), "xab y");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    ASSERT_TRUE(SUCCEEDED(matcher->AppendReplacement(sb, String("$1-$1"))));
    ASSERT_TRUE(SUCCEEDED(matcher->AppendTail(sb)));

    String text;
    ASSERT_TRUE(SUCCEEDED(sb->ToString(text)));
    EXPECT_STREQ("xb-b y", text.string());
}

TEST(MatcherTest, AppendReplacementRejectsAnUnterminatedNamedGroup)
{
    AutoPtr<IStringBuffer> sb;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer,
            (IInterface**)&sb));
    ASSERT_TRUE(sb != nullptr);

    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "a");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              matcher->AppendReplacement(sb, String("${name")));
}

TEST(MatcherTest, GroupsCannotBeLookedUpByName)
{
    // Matcher::GetMatchedGroupIndexImpl answers -1 for every name when the
    // C library is glibc, which is what the native side is built against
    // today, so a named group is refused instead of answered. Every name
    // fails, whether the pattern has one or not.
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("(\\d+)"), "2026");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    Integer index;
    String group;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              matcher->Start(String("year"), index));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              matcher->End(String("year"), index));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              matcher->Group(String("year"), group));
}

TEST(MatcherTest, RegionRestrictsTheSearch)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("\\d+"), "a1b22c333");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(SUCCEEDED(matcher->Region(2, 6)));

    Integer start, end;
    ASSERT_TRUE(SUCCEEDED(matcher->RegionStart(start)));
    ASSERT_TRUE(SUCCEEDED(matcher->RegionEnd(end)));
    EXPECT_EQ(2, start);
    EXPECT_EQ(6, end);

    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(SUCCEEDED(matcher->Start(start)));
    ASSERT_TRUE(SUCCEEDED(matcher->End(end)));
    EXPECT_EQ(3, start);
    EXPECT_EQ(5, end);

    // The 333 past the end of the region is out of reach.
    EXPECT_FALSE(Found(matcher));
}

TEST(MatcherTest, RegionRejectsBoundsOutsideTheInput)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("\\d+"), "a1b");
    ASSERT_TRUE(matcher != nullptr);

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, matcher->Region(-1, 3));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, matcher->Region(0, 4));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, matcher->Region(2, 1));
}

TEST(MatcherTest, TheBoundsFlagsAreRemembered)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "abc");
    ASSERT_TRUE(matcher != nullptr);

    // Anchoring bounds are on and transparent bounds are off, as in Java.
    Boolean value;
    ASSERT_TRUE(SUCCEEDED(matcher->HasAnchoringBounds(value)));
    EXPECT_TRUE(value);
    ASSERT_TRUE(SUCCEEDED(matcher->HasTransparentBounds(value)));
    EXPECT_FALSE(value);

    ASSERT_TRUE(SUCCEEDED(matcher->UseTransparentBounds(true)));
    ASSERT_TRUE(SUCCEEDED(matcher->HasTransparentBounds(value)));
    EXPECT_TRUE(value);

    ASSERT_TRUE(SUCCEEDED(matcher->UseAnchoringBounds(false)));
    ASSERT_TRUE(SUCCEEDED(matcher->HasAnchoringBounds(value)));
    EXPECT_FALSE(value);
}

TEST(MatcherTest, ResetStartsTheSearchOver)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "banana");
    ASSERT_TRUE(matcher != nullptr);

    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(Found(matcher));
    Integer start;
    ASSERT_TRUE(SUCCEEDED(matcher->Start(start)));
    EXPECT_EQ(3, start);

    ASSERT_TRUE(SUCCEEDED(matcher->Reset()));
    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(SUCCEEDED(matcher->Start(start)));
    EXPECT_EQ(1, start);
}

TEST(MatcherTest, ResetTakesANewInput)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("\\d+"), "123");
    ASSERT_TRUE(matcher != nullptr);

    Boolean matched;
    ASSERT_TRUE(SUCCEEDED(matcher->Matches(matched)));
    EXPECT_TRUE(matched);

    ASSERT_TRUE(SUCCEEDED(matcher->Reset(CoreUtils::Box(String("abc")))));
    ASSERT_TRUE(SUCCEEDED(matcher->Matches(matched)));
    EXPECT_FALSE(matched);
}

TEST(MatcherTest, ResetRejectsANullInput)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "abc");
    ASSERT_TRUE(matcher != nullptr);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, matcher->Reset(nullptr));
}

TEST(MatcherTest, UsePatternSwapsThePattern)
{
    AutoPtr<IPattern> digits = Compile("\\d+");
    AutoPtr<IPattern> letters = Compile("[a-z]+");
    ASSERT_TRUE(digits != nullptr);
    ASSERT_TRUE(letters != nullptr);

    AutoPtr<IMatcher> matcher = MatcherOf(digits, "abc123");
    ASSERT_TRUE(matcher != nullptr);

    ASSERT_TRUE(Found(matcher));
    String group;
    ASSERT_TRUE(SUCCEEDED(matcher->Group(group)));
    EXPECT_STREQ("123", group.string());

    ASSERT_TRUE(SUCCEEDED(matcher->UsePattern(letters)));
    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(SUCCEEDED(matcher->Group(group)));
    EXPECT_STREQ("abc", group.string());

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, matcher->UsePattern(nullptr));
}

TEST(MatcherTest, PatternOfTheMatcherIsTheOneItWasMadeFrom)
{
    AutoPtr<IPattern> pattern = Compile("a(b)c");
    ASSERT_TRUE(pattern != nullptr);

    AutoPtr<IMatcher> matcher = MatcherOf(pattern, "abc");
    ASSERT_TRUE(matcher != nullptr);

    AutoPtr<IPattern> parent;
    ASSERT_TRUE(SUCCEEDED(matcher->Pattern(parent)));
    ASSERT_TRUE(parent != nullptr);

    String pattStr;
    ASSERT_TRUE(SUCCEEDED(parent->GetPattern(pattStr)));
    EXPECT_STREQ("a(b)c", pattStr.string());
}

TEST(MatcherTest, HitEndTellsWhetherTheMatchReachedTheEnd)
{
    Boolean hitEnd;

    // "\\d+" is greedy: after the last digit it looks for one more and only
    // then runs out of input.
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("\\d+"), "123");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(SUCCEEDED(matcher->HitEnd(hitEnd)));
    EXPECT_TRUE(hitEnd);

    // Here the digits are followed by a letter, so the search stopped on its
    // own instead of running out of input.
    matcher = MatcherOf(Compile("\\d+"), "123a");
    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(SUCCEEDED(matcher->HitEnd(hitEnd)));
    EXPECT_FALSE(hitEnd);
}

TEST(MatcherTest, RequireEndTellsWhetherMoreInputCouldChangeTheMatch)
{
    Boolean requireEnd;

    // A single "a" matches wherever it stands: more input cannot make it
    // unmatched.
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "abc");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(SUCCEEDED(matcher->RequireEnd(requireEnd)));
    EXPECT_FALSE(requireEnd);

    // "a$" only matches while the input ends there, so more input would
    // change the answer.
    matcher = MatcherOf(Compile("a$"), "a");
    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(SUCCEEDED(matcher->RequireEnd(requireEnd)));
    EXPECT_TRUE(requireEnd);
}

// ---------------------------------------------------------------------------
// Matcher::OffsetBasedMatchResult
// ---------------------------------------------------------------------------

TEST(MatchResultTest, ToMatchResultSnapshotsTheMatch)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("(\\d+)"), "xx123yy");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    AutoPtr<IMatchResult> result;
    ASSERT_TRUE(SUCCEEDED(matcher->ToMatchResult(result)));
    ASSERT_TRUE(result != nullptr);

    Integer start, end;
    ASSERT_TRUE(SUCCEEDED(result->Start(start)));
    ASSERT_TRUE(SUCCEEDED(result->End(end)));
    EXPECT_EQ(2, start);
    EXPECT_EQ(5, end);

    String group;
    ASSERT_TRUE(SUCCEEDED(result->Group(group)));
    EXPECT_STREQ("123", group.string());
    ASSERT_TRUE(SUCCEEDED(result->Group(1, group)));
    EXPECT_STREQ("123", group.string());

    Integer groupCount;
    ASSERT_TRUE(SUCCEEDED(result->GroupCount(groupCount)));
    EXPECT_EQ(1, groupCount);

    // It is a snapshot: it does not follow the matcher to another input.
    ASSERT_TRUE(SUCCEEDED(matcher->Reset(CoreUtils::Box(String("z7z")))));
    ASSERT_TRUE(Found(matcher));
    ASSERT_TRUE(SUCCEEDED(result->Group(group)));
    EXPECT_STREQ("123", group.string());
}

TEST(MatchResultTest, GroupOfACaptureThatDidNotParticipateIsNull)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("(a)|(b)"), "b");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    AutoPtr<IMatchResult> result;
    ASSERT_TRUE(SUCCEEDED(matcher->ToMatchResult(result)));
    ASSERT_TRUE(result != nullptr);

    String group;
    ASSERT_TRUE(SUCCEEDED(result->Group(1, group)));
    EXPECT_TRUE(group.IsNull());
    ASSERT_TRUE(SUCCEEDED(result->Group(2, group)));
    EXPECT_STREQ("b", group.string());

    // -1 is the offset of a capture that did not take part in the match.
    Integer start, end;
    ASSERT_TRUE(SUCCEEDED(result->Start(1, start)));
    ASSERT_TRUE(SUCCEEDED(result->End(1, end)));
    EXPECT_EQ(-1, start);
    EXPECT_EQ(-1, end);
}

TEST(MatchResultTest, ToMatchResultIsRefusedBeforeThereIsAMatch)
{
    AutoPtr<IMatcher> matcher = MatcherOf(Compile("a"), "abc");
    ASSERT_TRUE(matcher != nullptr);

    AutoPtr<IMatchResult> result;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, matcher->ToMatchResult(result));
    EXPECT_TRUE(result == nullptr);
}

TEST(PatternTest, SplitHandedNothingToSplit)
{
    AutoPtr<IPattern> pattern = Compile(",");
    ASSERT_TRUE(pattern != nullptr);

    // java/util/regex/Pattern.java:1112 reads input.toString() straight away.
    Array<String>* withLimit = nullptr;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              pattern->Split(nullptr, 0, &withLimit));
    EXPECT_TRUE(withLimit == nullptr);

    Array<String>* noLimit = nullptr;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              pattern->Split(nullptr, &noLimit));
    EXPECT_TRUE(noLimit == nullptr);

    // Given something to split, the same call still answers.
    Array<String>* parts = nullptr;
    EXPECT_EQ(NOERROR,
              pattern->Split(CoreUtils::Box(String("a,b")), &parts));
    EXPECT_TRUE(parts != nullptr);
}

TEST(MatcherTest, AppendReplacementHandedNoBuffer)
{
    AutoPtr<IPattern> pattern = Compile("a(b)c");
    ASSERT_TRUE(pattern != nullptr);
    AutoPtr<IMatcher> matcher = MatcherOf(pattern, "abc");
    ASSERT_TRUE(matcher != nullptr);
    ASSERT_TRUE(Found(matcher));

    // java/util/regex/Matcher.java:632 goes straight to sb.append(...).
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              matcher->AppendReplacement(nullptr, String("x")));

    AutoPtr<IInterface> sbObj;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer,
                                          (IInterface**)&sbObj));
    AutoPtr<IStringBuffer> sb = IStringBuffer::Probe(sbObj);
    ASSERT_TRUE(sb != nullptr);
    EXPECT_EQ(NOERROR, matcher->AppendReplacement(sb, String("x")));
}

TEST(MatcherTest, AppendTailHandedNoBuffer)
{
    AutoPtr<IPattern> pattern = Compile("a(b)c");
    ASSERT_TRUE(pattern != nullptr);
    AutoPtr<IMatcher> matcher = MatcherOf(pattern, "abc");
    ASSERT_TRUE(matcher != nullptr);

    // java/util/regex/Matcher.java:707 reaches sb.append(...) only when there
    // is a tail to append, so an untouched matcher - which has one - refuses.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              matcher->AppendTail(nullptr));

    AutoPtr<IInterface> sbObj;
    ASSERT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer,
                                          (IInterface**)&sbObj));
    AutoPtr<IStringBuffer> sb = IStringBuffer::Probe(sbObj);
    ASSERT_TRUE(sb != nullptr);
    EXPECT_EQ(NOERROR, matcher->AppendTail(sb));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
