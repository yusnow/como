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

#include "como.core.CArray.h"
#include "como.core.IInteger.h"
#include "como.util.IComparator.h"
#include "libcore.h"
#include "como/core/CoreUtils.h"
#include <como/util/Objects.h>
#include <comoobj.h>
#include <comosp.h>
#include <cstdlib>
#include <gtest/gtest.h>
#include <vector>

using namespace como;
using como::core::CArray;
using como::core::CoreUtils;
using como::core::IArray;
using como::core::IID_IArray;
using como::IID_IInterface;
using como::core::IInteger;
using como::util::IComparator;
using como::util::IID_IComparator;
using como::util::Objects;

namespace {

/**
 * The order the java probe compares numbers with: the natural one, which is
 * what Integer.compareTo answers.
 */
class ComparatorOfNumbers
    : public Object
    , public IComparator
{
public:
    COMO_INTERFACE_DECL();

    ECode Compare(
        /* [in] */ IInterface* one,
        /* [in] */ IInterface* two,
        /* [out] */ Integer& result) override
    {
        Integer a = CoreUtils::Unbox(IInteger::Probe(one));
        Integer b = CoreUtils::Unbox(IInteger::Probe(two));
        result = (a < b) ? -1 : ((a > b) ? 1 : 0);
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = IComparator::Probe(obj) == static_cast<IComparator*>(this);
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(ComparatorOfNumbers, Object, IComparator);

}  // namespace

/** The label a refusal is written under, the way java names it. */
static String RefusedBy(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    return String::Format("%d", ec);
}

/** Whether the token is a whole number, a leading minus allowed. */
static Boolean IsANumber(
    /* [in] */ const String& token)
{
    if (token.GetLength() == 0) {
        return false;
    }
    Integer at = (token.GetChar(0) == U'-') ? 1 : 0;
    if (at == token.GetLength()) {
        return false;
    }
    for (;  at < token.GetLength();  at++) {
        Char c = token.GetChar(at);
        if ((c < U'0') || (c > U'9')) {
            return false;
        }
    }
    return true;
}

/** One value: ~ for nothing, iN or a plain number, sTEXT, or A(v,v,...). */
static AutoPtr<IInterface> ValueIn(
    /* [in] */ const String& token);

/** The values of an array literal, at the commas that are not nested. */
static Array<IInterface*> PartsOf(
    /* [in] */ const String& inside)
{
    std::vector<AutoPtr<IInterface>> parts;
    Integer depth = 0;
    Integer from = 0;
    for (Integer at = 0;  at <= inside.GetLength();  at++) {
        Char c = (at < inside.GetLength()) ? inside.GetChar(at) : U',';
        if (c == U'(') {
            depth++;
        }
        else if (c == U')') {
            depth--;
        }
        else if ((c == U',') && (depth == 0)) {
            if (at > from) {
                parts.push_back(ValueIn(inside.Substring(from, at)));
            }
            from = at + 1;
        }
    }

    Array<IInterface*> all((Long)parts.size());
    for (size_t i = 0;  i < parts.size();  i++) {
        all.Set((Long)i, parts[i].Get());
    }
    return all;
}

static AutoPtr<IInterface> ValueIn(
    /* [in] */ const String& token)
{
    if (token.Equals("~")) {
        return nullptr;
    }
    if (token.StartsWith("i") && IsANumber(token.Substring(1, token.GetLength()))) {
        return CoreUtils::Box(atoi(token.Substring(1, token.GetLength()).string()));
    }
    if (IsANumber(token)) {
        return CoreUtils::Box(atoi(token.string()));
    }
    if (token.StartsWith("s")) {
        return CoreUtils::Box(token.Substring(1, token.GetLength()));
    }
    if (token.StartsWith("A(")) {
        Array<IInterface*> parts = PartsOf(token.Substring(2, token.GetLength() - 1));
        /**
         * An array of nothing is still an array: CoreUtils::Box answers
         * nothing for one, because it reads the interface of the first
         * element to know what the array is of.
         */
        if (parts.IsEmpty()) {
            AutoPtr<IArray> empty;
            CArray::New(IID_IInterface, 0, IID_IArray, (IInterface**)&empty);
            return (IInterface*)empty.Get();
        }
        AutoPtr<IArray> array = CoreUtils::Box(parts);
        return (IInterface*)array.Get();
    }
    return nullptr;
}

/** The two values of a step, at the comma that is not nested. */
static Boolean HalvesOf(
    /* [in] */ const String& rest,
    /* [out] */ String& one,
    /* [out] */ String& two)
{
    Integer depth = 0;
    for (Integer at = 0;  at < rest.GetLength();  at++) {
        Char c = rest.GetChar(at);
        if (c == U'(') {
            depth++;
        }
        else if (c == U')') {
            depth--;
        }
        else if ((c == U',') && (depth == 0)) {
            one = rest.Substring(0, at);
            two = rest.Substring(at + 1, rest.GetLength());
            return true;
        }
    }
    return false;
}

/**
 * One run of the table: what java answered to one step of it, answered the
 * same way here.
 */
static String AskOfObjects(
    /* [in] */ const char* row)
{
    String spec(row);
    Integer colon = spec.IndexOf(":");
    String op = (colon < 0) ? spec : spec.Substring(0, colon);
    String rest = (colon < 0) ? String("")
                              : spec.Substring(colon + 1, spec.GetLength());

    if (op.Equals("eq") || op.Equals("dq") || op.Equals("cmp") || op.Equals("cmn")) {
        String one, two;
        if (!HalvesOf(rest, one, two)) {
            return String("!RuntimeException");
        }
        AutoPtr<IInterface> a = ValueIn(one);
        AutoPtr<IInterface> b = ValueIn(two);
        if (op.Equals("eq")) {
            return Objects::Equals(a, b) ? String("true") : String("false");
        }
        if (op.Equals("dq")) {
            return Objects::DeepEquals(a, b) ? String("true") : String("false");
        }
        AutoPtr<ComparatorOfNumbers> natural = new ComparatorOfNumbers();
        Integer result = 0;
        ECode ec = Objects::Compare(a, b,
                (op.Equals("cmp")) ? (IComparator*)natural.Get() : nullptr, result);
        if (FAILED(ec)) {
            return RefusedBy(ec);
        }
        return String::Format("%d", result);
    }

    if (op.Equals("hc")) {
        return String::Format("%d", Objects::GetHashCode(ValueIn(rest)));
    }
    if (op.Equals("h")) {
        Array<IInterface*> none(0);
        return String::Format("%d", Objects::Hash(none));
    }
    if (op.Equals("h1")) {
        return String::Format("%d", Objects::Hash(ValueIn(rest)));
    }
    if (op.Equals("h2")) {
        String one, two;
        if (!HalvesOf(rest, one, two)) {
            return String("!RuntimeException");
        }
        return String::Format("%d", Objects::Hash(ValueIn(one), ValueIn(two)));
    }
    if (op.Equals("ts")) {
        return Objects::ToString(ValueIn(rest));
    }
    if (op.Equals("tsd")) {
        String one, two;
        if (!HalvesOf(rest, one, two)) {
            return String("!RuntimeException");
        }
        return Objects::ToString(ValueIn(one), two);
    }
    if (op.Equals("rn")) {
        ECode ec = Objects::RequireNonNull(ValueIn(rest));
        return FAILED(ec) ? RefusedBy(ec) : String("-");
    }
    if (op.Equals("rnm")) {
        String one, two;
        if (!HalvesOf(rest, one, two)) {
            return String("!RuntimeException");
        }
        ECode ec = Objects::RequireNonNull(ValueIn(one), two);
        return FAILED(ec) ? RefusedBy(ec) : String("-");
    }
    if (op.Equals("isn")) {
        return Objects::IsNull(ValueIn(rest)) ? String("true") : String("false");
    }
    if (op.Equals("nn")) {
        return Objects::NonNull(ValueIn(rest)) ? String("true") : String("false");
    }
    if (op.Equals("ci") || op.Equals("cft") || op.Equals("cfs")) {
        String first, second, third;
        if (!HalvesOf(rest, first, second)) {
            return String("!RuntimeException");
        }
        if (op.Equals("ci")) {
            Integer result = -1;
            ECode ec = Objects::CheckIndex(atoi(first.string()), atoi(second.string()), result);
            return FAILED(ec) ? RefusedBy(ec) : String::Format("%d", result);
        }
        String rest2 = second;
        if (!HalvesOf(rest2, second, third)) {
            return String("!RuntimeException");
        }
        Integer result = -1;
        ECode ec = op.Equals("cft")
                ? Objects::CheckFromToIndex(atoi(first.string()), atoi(second.string()),
                        atoi(third.string()), result)
                : Objects::CheckFromIndexSize(atoi(first.string()), atoi(second.string()),
                        atoi(third.string()), result);
        return FAILED(ec) ? RefusedBy(ec) : String::Format("%d", result);
    }

    return String("!RuntimeException");
}

/**
 * The bounds asked at the very edge of an int: java's checks pass a range
 * that reaches the largest value exactly and refuse one that goes past it,
 * and neither of them may wrap round while asking (JDK probe:
 * checkFromIndexSize(0, MAX_VALUE, MAX_VALUE) answers 0;
 * checkFromIndexSize(MAX_VALUE, 1, MAX_VALUE) refuses;
 * checkFromToIndex(0, MAX_VALUE, MAX_VALUE) answers 0).
 */
TEST(ObjectsTest, ARangeThatFitsAtTheVeryEdgeIsNotRefused)
{
    Integer result = -7;

    EXPECT_EQ(NOERROR, Objects::CheckFromIndexSize(0, 2147483647, 2147483647, result));
    EXPECT_EQ(0, result);

    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              Objects::CheckFromIndexSize(2147483647, 1, 2147483647, result));

    EXPECT_EQ(NOERROR, Objects::CheckFromToIndex(0, 2147483647, 2147483647, result));
    EXPECT_EQ(0, result);
}

TEST(ObjectsTest, ALengthThatIsNotThereIsRefusedWhateverTheOtherTwoAre)
{
    // java's check asks whether the length is negative at all; asking instead
    // whether size is larger than length - from lets a length of the smallest
    // Integer through when from is not zero, because that subtraction wraps.
    const Integer smallest = -2147483647 - 1;
    Integer result = -1;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            Objects::CheckFromIndexSize(1, 0, smallest, result));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            Objects::CheckFromIndexSize(0, 0, smallest, result));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            Objects::CheckFromIndexSize(5, 0, -1, result));

    // What stands inside the range is answered with the place it starts at.
    EXPECT_EQ(NOERROR, Objects::CheckFromIndexSize(5, 5, 10, result));
    EXPECT_EQ(5, result);
    EXPECT_EQ(NOERROR, Objects::CheckFromIndexSize(0, 10, 10, result));
    EXPECT_EQ(0, result);
}

struct WhatJavaAnsweredOfObjects {
    const char* spec;
    const char* answer;
};

static const WhatJavaAnsweredOfObjects JAVA_ANSWERED_OF_OBJECTS[] = {
    { "eq:~,~", "true" },
    { "eq:~,i1", "false" },
    { "eq:i1,~", "false" },
    { "eq:i1,i1", "true" },
    { "eq:i1,i2", "false" },
    { "eq:sabc,sabc", "true" },
    { "eq:sabc,sabd", "false" },
    { "eq:i1,s1", "false" },
    { "eq:s1,i1", "false" },
    { "dq:~,~", "true" },
    { "dq:~,i1", "false" },
    { "dq:i1,i1", "true" },
    { "dq:A(),A()", "true" },
    { "dq:A(),A(1)", "false" },
    { "dq:A(1,2),A(1,2)", "true" },
    { "dq:A(1,2),A(2,1)", "false" },
    { "dq:A(1,~),A(1,~)", "true" },
    { "dq:A(A(1),A(2)),A(A(1),A(2))", "true" },
    { "dq:A(A(1),A(2)),A(A(1),A(3))", "false" },
    { "dq:A(1),i1", "false" },
    { "dq:A(1),~", "false" },
    { "hc:~", "0" },
    { "hc:i7", "7" },
    { "hc:i-1", "-1" },
    { "h", "1" },
    { "h1:~", "31" },
    { "h1:i1", "32" },
    { "h2:i1,~", "992" },
    { "h2:~,~", "961" },
    { "h2:i1,i2", "994" },
    { "h2:i-1,i1000000", "1000930" },
    { "ts:~", "null" },
    { "ts:i1", "1" },
    { "ts:sabc", "abc" },
    { "tsd:~,d", "d" },
    { "tsd:i1,d", "1" },
    { "tsd:~,", "" },
    { "cmp:i1,i2", "-1" },
    { "cmp:i2,i1", "1" },
    { "cmp:i1,i1", "0" },
    { "cmn:i1,i2", "!NullPointerException" },
    { "rn:~", "!NullPointerException" },
    { "rn:i1", "-" },
    { "rnm:~,the message", "!NullPointerException" },
    { "rnm:i1,the message", "-" },
    { "isn:~", "true" },
    { "isn:i1", "false" },
    { "nn:~", "false" },
    { "nn:i1", "true" },
    { "ci:0,0", "!IndexOutOfBoundsException" },
    { "ci:0,1", "0" },
    { "ci:-1,10", "!IndexOutOfBoundsException" },
    { "ci:10,10", "!IndexOutOfBoundsException" },
    { "ci:9,10", "9" },
    { "ci:0,0", "!IndexOutOfBoundsException" },
    { "cft:0,0,0", "0" },
    { "cft:0,0,10", "0" },
    { "cft:0,10,10", "0" },
    { "cft:10,10,10", "10" },
    { "cft:5,4,10", "!IndexOutOfBoundsException" },
    { "cft:-1,0,10", "!IndexOutOfBoundsException" },
    { "cft:0,11,10", "!IndexOutOfBoundsException" },
    { "cft:0,0,-1", "!IndexOutOfBoundsException" },
    { "cfs:0,0,0", "0" },
    { "cfs:0,0,10", "0" },
    { "cfs:0,10,10", "0" },
    { "cfs:10,0,10", "10" },
    { "cfs:11,0,10", "!IndexOutOfBoundsException" },
    { "cfs:5,5,10", "5" },
    { "cfs:6,5,10", "!IndexOutOfBoundsException" },
    { "cfs:0,11,10", "!IndexOutOfBoundsException" },
    { "cfs:-1,0,10", "!IndexOutOfBoundsException" },
    { "cfs:0,-1,10", "!IndexOutOfBoundsException" },
    { "cfs:0,0,-1", "!IndexOutOfBoundsException" },
    { "cfs:0,0,-2147483648", "!IndexOutOfBoundsException" },
    { "cfs:1,0,-2147483648", "!IndexOutOfBoundsException" },
    { "cfs:0,0,2147483647", "0" },
    { "cfs:1,0,2147483647", "1" },
    { "cfs:2147483647,0,2147483647", "2147483647" },
    { "cfs:0,2147483647,2147483647", "0" },
    { "cfs:1,2147483647,2147483647", "!IndexOutOfBoundsException" },
    { "cfs:2147483647,1,2147483647", "!IndexOutOfBoundsException" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_OBJECTS \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_OBJECTS) / sizeof(JAVA_ANSWERED_OF_OBJECTS[0])))

TEST(ObjectsTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_OBJECTS;  i++) {
        String got = AskOfObjects(JAVA_ANSWERED_OF_OBJECTS[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_OBJECTS[i].answer, got.string())
                << "the question: " << JAVA_ANSWERED_OF_OBJECTS[i].spec;
    }
}
