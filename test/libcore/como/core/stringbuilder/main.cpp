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

#include "como.core.CString.h"
#include "como.core.CStringBuilder.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuilder.h"
#include "libcore.h"
#include <comoapi.h>
#include <como/util/AbstractList.h>
#include <gtest/gtest.h>
#include <initializer_list>
#include <limits>
#include <string>
#include <string.h>

using namespace como;
using namespace como::core;
using namespace como::util;
using como::core::IID_IIterable;

static AutoPtr<IStringBuilder> NewStringBuilder()
{
    AutoPtr<IStringBuilder> sb;
    ECode ec = CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb);
    EXPECT_EQ(NOERROR, ec);
    return sb;
}

/** The text a string builder holds. */
static String TextOf(
    /* [in] */ IStringBuilder* sb)
{
    String str;
    EXPECT_EQ(NOERROR, sb->ToString(str));
    return str;
}

static Integer LengthOf(
    /* [in] */ IStringBuilder* sb)
{
    Integer length = -1;
    EXPECT_EQ(NOERROR, sb->GetLength(length));
    return length;
}

/**
 * CStringBuilder is created through the factory the code generator
 * emits for the coclass, and it starts out empty.
 */
TEST(StringBuilderTest, TestIsRegisteredAsStringBuilder)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(0, LengthOf(sb));
    EXPECT_STREQ("", TextOf(sb).string());
}

/**
 * Every constructor of the contract: the empty one, the one that
 * reserves a capacity, and the two that start out with a text.
 */
TEST(StringBuilderTest, TestEveryConstructor)
{
    AutoPtr<IStringBuilder> plain;
    EXPECT_EQ(NOERROR, CStringBuilder::New(IID_IStringBuilder,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(0, LengthOf(plain));

    AutoPtr<IStringBuilder> sized;
    EXPECT_EQ(NOERROR, CStringBuilder::New(64, IID_IStringBuilder,
            (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(0, LengthOf(sized));

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, sized->GetCapacity(capacity));
    EXPECT_GE(capacity, 0);

    AutoPtr<IStringBuilder> fromString;
    EXPECT_EQ(NOERROR, CStringBuilder::New(String("como"), IID_IStringBuilder,
            (IInterface**)&fromString));
    ASSERT_NE(nullptr, fromString.Get());
    EXPECT_EQ(4, LengthOf(fromString));
    EXPECT_STREQ("como", TextOf(fromString).string());

    AutoPtr<ICharSequence> csq;
    EXPECT_EQ(NOERROR, CString::New(String("como"), IID_ICharSequence,
            (IInterface**)&csq));
    ASSERT_NE(nullptr, csq.Get());

    AutoPtr<IStringBuilder> fromSequence;
    EXPECT_EQ(NOERROR, CStringBuilder::New(csq, IID_IStringBuilder,
            (IInterface**)&fromSequence));
    ASSERT_NE(nullptr, fromSequence.Get());
    EXPECT_STREQ("como", TextOf(fromSequence).string());
}

/**
 * A builder grows as it is appended to, whatever the type of what is
 * appended.
 */
TEST(StringBuilderTest, TestAppend)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(NOERROR, sb->Append(String("como")));
    EXPECT_EQ(4, LengthOf(sb));

    EXPECT_EQ(NOERROR, sb->Append(String(" is ")));
    EXPECT_EQ(NOERROR, sb->Append((Char)'a'));
    EXPECT_EQ(NOERROR, sb->Append((Boolean)true));
    EXPECT_EQ(NOERROR, sb->Append((Integer)42));
    EXPECT_EQ(NOERROR, sb->Append((Long)7LL));
    EXPECT_EQ(16, LengthOf(sb));
    EXPECT_STREQ("como is atrue427", TextOf(sb).string());

    // a char sequence can be appended as a whole
    AutoPtr<ICharSequence> csq;
    ASSERT_EQ(NOERROR, CString::New(String("-como"), IID_ICharSequence,
            (IInterface**)&csq));
    EXPECT_EQ(NOERROR, sb->Append(csq));
    EXPECT_EQ(21, LengthOf(sb));
    EXPECT_STREQ("como is atrue427-como", TextOf(sb).string());
}

/**
 * A builder can be changed in the middle: what is inserted pushes the
 * rest to the right, and a deleted char closes the gap.
 */
TEST(StringBuilderTest, TestInsertAndDeleteCharAt)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("como"), IID_IStringBuilder,
            (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(NOERROR, sb->Insert(0, String("The ")));
    EXPECT_STREQ("The como", TextOf(sb).string());

    EXPECT_EQ(NOERROR, sb->Insert(8, (Char)'!'));
    EXPECT_STREQ("The como!", TextOf(sb).string());
    EXPECT_EQ(9, LengthOf(sb));

    EXPECT_EQ(NOERROR, sb->DeleteCharAt(0));
    EXPECT_STREQ("he como!", TextOf(sb).string());
    EXPECT_EQ(8, LengthOf(sb));
}

/**
 * The text of a builder is readable and writable one char at a time.
 */
TEST(StringBuilderTest, TestGetCharAtAndSetCharAt)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("abcdef"),
            IID_IStringBuilder, (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    Char c = 0;
    EXPECT_EQ(NOERROR, sb->GetCharAt(0, c));
    EXPECT_EQ((Integer)'a', (Integer)c);

    EXPECT_EQ(NOERROR, sb->GetCharAt(5, c));
    EXPECT_EQ((Integer)'f', (Integer)c);

    EXPECT_EQ(NOERROR, sb->SetCharAt(0, (Char)'x'));
    EXPECT_STREQ("xbcdef", TextOf(sb).string());

    EXPECT_EQ(NOERROR, sb->GetCharAt(0, c));
    EXPECT_EQ((Integer)'x', (Integer)c);

    // an index outside of the text is a bug of the caller
    EXPECT_NE(NOERROR, sb->GetCharAt(-1, c));
    EXPECT_NE(NOERROR, sb->GetCharAt(6, c));
}

/**
 * The text of a builder is searchable from both of its ends, and a
 * text that is not in it is answered with -1.
 */
TEST(StringBuilderTest, TestIndexOf)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("como como"),
            IID_IStringBuilder, (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    Integer idx = -1;
    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), idx));
    EXPECT_EQ(0, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("java"), idx));
    EXPECT_EQ(-1, idx);

    // a search may start at the index a client gives
    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 1, idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 5, idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 6, idx));
    EXPECT_EQ(-1, idx);

    // and the text is searchable from its end, too
    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("como"), idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("como"), 4, idx));
    EXPECT_EQ(0, idx);

    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("java"), idx));
    EXPECT_EQ(-1, idx);
}

/**
 * The capacity is what the builder has room for: a client can ask for
 * more room, and can give the unused room back.
 */
TEST(StringBuilderTest, TestCapacity)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 16);

    EXPECT_EQ(NOERROR, sb->EnsureCapacity(128));
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 128);

    EXPECT_EQ(NOERROR, sb->Append(String("como")));
    EXPECT_EQ(NOERROR, sb->TrimToSize());
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 4);
    EXPECT_LE(capacity, 128);

    // the text is what it was, whatever the room around it is
    EXPECT_STREQ("como", TextOf(sb).string());
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(StringBuilderTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuilder, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CStringBuilder", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    EXPECT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IStringBuilder") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}


//--------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/lang/StringBuilderTest.java
//--------------------------------------------------------------------------

/**
 * Android StringBuilderTest.test_appendF.
 *
 * What is put in is what `String.valueOf` says of the same number:
 * java/lang/StringBuilder.java hands a float to `Float.toString`, and it has
 * to, for `sb.append(1F)` and `"" + 1F` are asked to agree. So are the three
 * numbers that are not numbers at all, and the two ends of what a float can
 * hold - none of them is written out as a row of zeros after the point.
 */
TEST(StringBuilderTest, WhatIsAppendedOfAFloatIsTheNumberWrittenOut)
{
    Float values[] = {
        1.0f, 0.0f, -1.0f,
        std::numeric_limits<Float>::quiet_NaN(),
        -std::numeric_limits<Float>::infinity(),
        std::numeric_limits<Float>::infinity(),
        // Java's Float.MIN_VALUE is the smallest positive *subnormal*, which
        // is not what std::numeric_limits<Float>::min() is here: that one is
        // the smallest positive normal one (1.1754944E-38), and this is not.
        std::numeric_limits<Float>::denorm_min(),
        std::numeric_limits<Float>::max()
    };
    const String expected[] = {
        String("1.0"), String("0.0"), String("-1.0"),
        String("NaN"), String("-Infinity"), String("Infinity"),
        String("1.4E-45"), String("3.4028235E38")
    };

    for (Integer i = 0; i < 8; i++) {
        AutoPtr<IStringBuilder> sb = NewStringBuilder();
        ASSERT_NE(nullptr, sb.Get());
        EXPECT_EQ(NOERROR, sb->Append(values[i]));
        EXPECT_STREQ(expected[i].string(), TextOf(sb).string())
                << "number at index " << i;
    }
}

/**
 * Android StringBuilderTest.test_appendD, the double of the same question.
 */
TEST(StringBuilderTest, WhatIsAppendedOfADoubleIsTheNumberWrittenOut)
{
    Double values[] = {
        1.0, 0.0, -1.0,
        std::numeric_limits<Double>::quiet_NaN(),
        -std::numeric_limits<Double>::infinity(),
        std::numeric_limits<Double>::infinity(),
        // The same for Double: Double.MIN_VALUE is 4.9E-324, and
        // numeric_limits<Double>::min() is 2.2250738585072014E-308.
        std::numeric_limits<Double>::denorm_min(),
        std::numeric_limits<Double>::max()
    };
    const String expected[] = {
        String("1.0"), String("0.0"), String("-1.0"),
        String("NaN"), String("-Infinity"), String("Infinity"),
        String("4.9E-324"), String("1.7976931348623157E308")
    };

    for (Integer i = 0; i < 8; i++) {
        AutoPtr<IStringBuilder> sb = NewStringBuilder();
        ASSERT_NE(nullptr, sb.Get());
        EXPECT_EQ(NOERROR, sb->Append(values[i]));
        EXPECT_STREQ(expected[i].string(), TextOf(sb).string())
                << "number at index " << i;
    }
}

/**
 * Android StringBuilderTest.test_insertIF: a number pushed in the middle is
 * the same text it is at the end, and the rest closes over it.
 *
 * The four zeros of the fixture make some of these answers read like the
 * "%f" they used to be ("-1.0" pushed in front of "0000" is "-1.00000"), so
 * what tells them apart is the length asked for alongside it: eight
 * characters for that first one, seven for "0.0" and "00" + "1.0" + "00".
 */
TEST(StringBuilderTest, AFloatPushedInTheMiddleIsTheSameText)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Insert(0, (Float)-1.0f));
    EXPECT_STREQ("-1.00000", TextOf(sb).string());
    EXPECT_EQ(8, LengthOf(sb));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->Insert(0, (Float)0.0f));
    EXPECT_STREQ("0.00000", TextOf(sb).string());
    EXPECT_EQ(7, LengthOf(sb));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->Insert(2, (Float)1.0f));
    EXPECT_STREQ("001.000", TextOf(sb).string());
    EXPECT_EQ(7, LengthOf(sb));
}

/**
 * Android StringBuilderTest.test_insertID, the double of the same question.
 */
TEST(StringBuilderTest, ADoublePushedInTheMiddleIsTheSameText)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Insert(0, (Double)-1.0));
    EXPECT_STREQ("-1.00000", TextOf(sb).string());
    EXPECT_EQ(8, LengthOf(sb));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->Insert(0, (Double)0.0));
    EXPECT_STREQ("0.00000", TextOf(sb).string());
    EXPECT_EQ(7, LengthOf(sb));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0000"), IID_IStringBuilder,
            (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->Insert(2, (Double)1.0));
    EXPECT_STREQ("001.000", TextOf(sb).string());
    EXPECT_EQ(7, LengthOf(sb));
}

/* ------------------------------------------------------------------------
 * Ask it all the way down: the same series of operations is given to Java's
 * StringBuilder and to CStringBuilder here, and the answer at every step must
 * match character for character.
 *
 * The specification is a string split on ';'. Each piece is an operation, and
 * the text after the colon is its arguments:
 *   new      make an empty one       aps:T    append(String)
 *   apn      append((String)null)   api:N    append(int)
 *   in:A:T   insert(A, String)      inc:A:C  insert(A, char)
 *   dl:A:B   delete(A, B)           dc:N     deleteCharAt(N)
 *   rp:A:B:T replace(A, B, String)  rv       reverse
 *   sl:N     setLength(N)           sca:N:C  setCharAt(N, C)
 *   ix:T     indexOf(String)        ixf:T:N  indexOf(String, N)
 *   li:T     lastIndexOf(String)    lif:T:N  lastIndexOf(String, N)
 *   ss:A:B   substring(A, B)        ch:N     charAt(N)
 *   ln       length                 ts       toString
 *   ec:N     ensureCapacity(N)      tt       trimToSize
 *
 * Each step writes a mark: s= (the whole text), n= (a number), c= (one
 * character). A refusal is !IndexOutOfBoundsException (in Java,
 * StringIndexOutOfBoundsException is its subclass; here they count as the
 * same thing). <null> and <empty> are two arguments that cannot be written out.
 * --------------------------------------------------------------------- */

static String EscapedTextOf(
    /* [in] */ const String& text)
{
    String out = String("");
    Integer length = text.GetLength();
    Array<Char> chars(length);
    if (length > 0) {
        text.GetChars(0, length, chars, 0);
    }

    for (Integer i = 0; i < length; i++) {
        Char c = chars[i];
        if (c == '\\') {
            out += String("\\\\");
        }
        else if (c == '\0') {
            out += String("\\0");
        }
        else if ((c == '|') || (c == ';')) {
            out += String("\\");
            out += String::ValueOf(c);
        }
        else {
            out += String::ValueOf(c);
        }
    }

    return out;
}

static String SpanOf(
    /* [in] */ const String& name,
    /* [in] */ const String& value)
{
    return name + value;
}

static String NumberSpanOf(
    /* [in] */ Integer number)
{
    return String::Format("n=%d", number);
}

static String FailureSpanOf(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }

    return String("!IndexOutOfBoundsException");
}

static String TextArgumentOf(
    /* [in] */ const String& token)
{
    if (token.Equals(String("<null>"))) {
        return String();
    }
    if (token.Equals(String("<empty>"))) {
        return String("");
    }

    return token;
}

static Integer NumberArgumentOf(
    /* [in] */ const String& token)
{
    return (Integer)strtol(token.string(), nullptr, 10);
}

static void SplitStep(
    /* [in] */ const String& step,
    /* [out] */ String& op,
    /* [out] */ String& rest)
{
    Integer colon = step.IndexOf(String(":"));
    if (colon < 0) {
        op = step;
        rest = String("");
    }
    else {
        op = step.Substring(0, colon);
        rest = step.Substring(colon + 1);
    }
}

static String RunOneSeries(
    /* [in] */ const char* spec)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    String log = String("");

    std::string text(spec);
    size_t from = 0;
    while (from <= text.size()) {
        size_t semi = text.find(';', from);
        if (semi == std::string::npos) {
            semi = text.size();
        }

        String step = String(text.substr(from, semi - from).c_str());
        from = semi + 1;
        if (step.IsEmpty()) {
            continue;
        }

        String op;
        String rest;
        SplitStep(step, op, rest);

        if (log.GetLength() > 0) {
            log += String(";");
        }

        String held;
        ECode ec = NOERROR;

        if (op.Equals(String("new"))) {
            sb = NewStringBuilder();
            log += String("ok");
            continue;
        }
        else if (op.Equals(String("aps"))) {
            ec = sb->Append(TextArgumentOf(rest));
        }
        else if (op.Equals(String("apn"))) {
            ec = sb->Append(String());
        }
        else if (op.Equals(String("api"))) {
            ec = sb->Append(NumberArgumentOf(rest));
        }
        else if (op.Equals(String("in"))) {
            Integer colon = rest.IndexOf(String(":"));
            Integer at = NumberArgumentOf(rest.Substring(0, colon));
            ec = sb->Insert(at, TextArgumentOf(rest.Substring(colon + 1)));
        }
        else if (op.Equals(String("inc"))) {
            Integer colon = rest.IndexOf(String(":"));
            Integer at = NumberArgumentOf(rest.Substring(0, colon));
            String what = rest.Substring(colon + 1);
            Array<Char> chars(1);
            what.GetChars(0, 1, chars, 0);
            ec = sb->Insert(at, chars[0]);
        }
        else if (op.Equals(String("dl"))) {
            Integer colon = rest.IndexOf(String(":"));
            ec = sb->Delete(NumberArgumentOf(rest.Substring(0, colon)),
                            NumberArgumentOf(rest.Substring(colon + 1)));
        }
        else if (op.Equals(String("dc"))) {
            ec = sb->DeleteCharAt(NumberArgumentOf(rest));
        }
        else if (op.Equals(String("rp"))) {
            Integer first = rest.IndexOf(String(":"));
            Integer second = rest.IndexOf(String(":"), first + 1);
            ec = sb->Replace(NumberArgumentOf(rest.Substring(0, first)),
                             NumberArgumentOf(rest.Substring(first + 1, second)),
                             TextArgumentOf(rest.Substring(second + 1)));
        }
        else if (op.Equals(String("rv"))) {
            ec = sb->Reverse();
        }
        else if (op.Equals(String("sl"))) {
            ec = sb->SetLength(NumberArgumentOf(rest));
            if (SUCCEEDED(ec)) {
                log += NumberSpanOf(LengthOf(sb));
                continue;
            }
            log += FailureSpanOf(ec);
            continue;
        }
        else if (op.Equals(String("sca"))) {
            Integer colon = rest.IndexOf(String(":"));
            String what = rest.Substring(colon + 1);
            Array<Char> chars(1);
            what.GetChars(0, 1, chars, 0);
            ec = sb->SetCharAt(NumberArgumentOf(rest.Substring(0, colon)), chars[0]);
        }
        else if (op.Equals(String("ix"))) {
            Integer at = -1;
            ec = sb->IndexOf(TextArgumentOf(rest), at);
            if (SUCCEEDED(ec)) {
                log += NumberSpanOf(at);
                continue;
            }
            log += FailureSpanOf(ec);
            continue;
        }
        else if (op.Equals(String("ixf"))) {
            Integer colon = rest.IndexOf(String(":"));
            Integer at = -1;
            ec = sb->IndexOf(TextArgumentOf(rest.Substring(0, colon)),
                             NumberArgumentOf(rest.Substring(colon + 1)), at);
            if (SUCCEEDED(ec)) {
                log += NumberSpanOf(at);
                continue;
            }
            log += FailureSpanOf(ec);
            continue;
        }
        else if (op.Equals(String("li"))) {
            Integer at = -1;
            ec = sb->LastIndexOf(TextArgumentOf(rest), at);
            if (SUCCEEDED(ec)) {
                log += NumberSpanOf(at);
                continue;
            }
            log += FailureSpanOf(ec);
            continue;
        }
        else if (op.Equals(String("lif"))) {
            Integer colon = rest.IndexOf(String(":"));
            Integer at = -1;
            ec = sb->LastIndexOf(TextArgumentOf(rest.Substring(0, colon)),
                                 NumberArgumentOf(rest.Substring(colon + 1)), at);
            if (SUCCEEDED(ec)) {
                log += NumberSpanOf(at);
                continue;
            }
            log += FailureSpanOf(ec);
            continue;
        }
        else if (op.Equals(String("ss"))) {
            Integer colon = rest.IndexOf(String(":"));
            ec = sb->Substring(NumberArgumentOf(rest.Substring(0, colon)),
                               NumberArgumentOf(rest.Substring(colon + 1)), held);
            if (SUCCEEDED(ec)) {
                log += SpanOf(String("s="), EscapedTextOf(held));
                continue;
            }
            log += FailureSpanOf(ec);
            continue;
        }
        else if (op.Equals(String("ch"))) {
            Char c = 0;
            ec = sb->GetCharAt(NumberArgumentOf(rest), c);
            if (SUCCEEDED(ec)) {
                log += SpanOf(String("c="), String::ValueOf(c));
                continue;
            }
            log += FailureSpanOf(ec);
            continue;
        }
        else if (op.Equals(String("ln"))) {
            log += NumberSpanOf(LengthOf(sb));
            continue;
        }
        else if (op.Equals(String("ts"))) {
            log += SpanOf(String("s="), EscapedTextOf(TextOf(sb)));
            continue;
        }
        else if (op.Equals(String("ec"))) {
            /*
             * Two operations that do not change the contents: Java answers nothing
             * for them, and here only "ok" is written.
             */
            ec = sb->EnsureCapacity(NumberArgumentOf(rest));
            log += FAILED(ec) ? FailureSpanOf(ec) : String("ok");
            continue;
        }
        else if (op.Equals(String("tt"))) {
            ec = sb->TrimToSize();
            log += FAILED(ec) ? FailureSpanOf(ec) : String("ok");
            continue;
        }
        else {
            log += String("!UnknownStep");
            continue;
        }

        if (FAILED(ec)) {
            log += FailureSpanOf(ec);
        }
        else {
            log += SpanOf(String("s="), EscapedTextOf(TextOf(sb)));
        }
    }

    return log;
}

static const char* const WHAT_JAVA_ANSWERS[][2] = {
    { "new;ts", "ok;s=" },
    { "new;aps:abc;ts", "ok;s=abc;s=abc" },
    { "new;aps:abc;ln", "ok;s=abc;n=3" },
    { "new;aps:abc;in:0:X;ts", "ok;s=abc;s=Xabc;s=Xabc" },
    { "new;aps:abc;in:3:X;ts", "ok;s=abc;s=abcX;s=abcX" },
    { "new;aps:abc;in:4:X;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;in:-1:X;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;inc:1:X;ts", "ok;s=abc;s=aXbc;s=aXbc" },
    { "new;aps:abc;inc:3:X;ts", "ok;s=abc;s=abcX;s=abcX" },
    { "new;aps:abc;inc:4:X;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;dl:1:2;ts", "ok;s=abc;s=ac;s=ac" },
    { "new;aps:abc;dl:1:1;ts", "ok;s=abc;s=abc;s=abc" },
    { "new;aps:abc;dl:0:3;ts", "ok;s=abc;s=;s=" },
    { "new;aps:abc;dl:2:1;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;dl:0:4;ts", "ok;s=abc;s=;s=" },
    { "new;aps:abc;dl:-1:2;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;dc:1;ts", "ok;s=abc;s=ac;s=ac" },
    { "new;aps:abc;dc:0;ts", "ok;s=abc;s=bc;s=bc" },
    { "new;aps:abc;dc:2;ts", "ok;s=abc;s=ab;s=ab" },
    { "new;aps:abc;dc:3;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;dc:-1;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;rp:1:2:XY;ts", "ok;s=abc;s=aXYc;s=aXYc" },
    { "new;aps:abc;rp:2:2:XY;ts", "ok;s=abc;s=abXYc;s=abXYc" },
    { "new;aps:abc;rp:0:3:XY;ts", "ok;s=abc;s=XY;s=XY" },
    { "new;aps:abc;rp:2:1:XY;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;rp:0:4:XY;ts", "ok;s=abc;s=XY;s=XY" },
    { "new;aps:abc;rv;ts", "ok;s=abc;s=cba;s=cba" },
    { "new;aps:abc;rv;rv;ts", "ok;s=abc;s=cba;s=abc;s=abc" },
    { "new;rv;ts", "ok;s=;s=" },
    { "new;aps:abcabc;ix:bc", "ok;s=abcabc;n=1" },
    { "new;aps:abcabc;ixf:bc:2", "ok;s=abcabc;n=4" },
    { "new;aps:abcabc;li:bc", "ok;s=abcabc;n=4" },
    { "new;aps:abcabc;lif:bc:3", "ok;s=abcabc;n=1" },
    { "new;aps:abcabc;ix:zz", "ok;s=abcabc;n=-1" },
    { "new;aps:abcabc;ixf:bc:6", "ok;s=abcabc;n=-1" },
    { "new;aps:abcabc;ixf:bc:-3", "ok;s=abcabc;n=1" },
    { "new;aps:abcabc;lif:bc:-1", "ok;s=abcabc;n=-1" },
    { "new;aps:abc;ss:1:3;ts", "ok;s=abc;s=bc;s=abc" },
    { "new;aps:abc;ss:0:0;ts", "ok;s=abc;s=;s=abc" },
    { "new;aps:abc;ss:1:4;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;ss:2:1;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;ch:1", "ok;s=abc;c=b" },
    { "new;aps:abc;ch:3", "ok;s=abc;!IndexOutOfBoundsException" },
    { "new;aps:abc;ch:-1", "ok;s=abc;!IndexOutOfBoundsException" },
    { "new;aps:abc;sl:1;ts", "ok;s=abc;n=1;s=a" },
    { "new;aps:abc;sl:0;ts", "ok;s=abc;n=0;s=" },
    { "new;aps:abc;sl:-1;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;sl:5;ts", "ok;s=abc;n=5;s=abc\\0\\0" },
    { "new;aps:abc;sca:1:Z;ts", "ok;s=abc;s=aZc;s=aZc" },
    { "new;aps:abc;sca:3:Z;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;apn;ts", "ok;s=null;s=null" },
    { "new;api:42;ts", "ok;s=42;s=42" },
    { "new;api:-7;ts", "ok;s=-7;s=-7" },
    { "new;aps:a;aps:b;aps:c;ts", "ok;s=a;s=ab;s=abc;s=abc" },
    { "new;aps:abc;ec:100;ts", "ok;s=abc;ok;s=abc" },
    { "new;aps:abc;tt;ts", "ok;s=abc;ok;s=abc" },
    { "new;aps:ab;dl:0:1;aps:c;ts", "ok;s=ab;s=b;s=bc;s=bc" },
    { "new;aps:abc;rv;ix:c", "ok;s=abc;s=cba;n=0" },
    { "new;aps:abc;ix:<empty>", "ok;s=abc;n=0" },
    { "new;aps:abc;ixf:<empty>:2", "ok;s=abc;n=2" },
    { "new;aps:abc;li:<empty>", "ok;s=abc;n=3" },
    { "new;aps:abc;lif:<empty>:2", "ok;s=abc;n=2" },
    { "new;ix:<empty>", "ok;n=0" },
    { "new;aps:abc;ixf:<empty>:4", "ok;s=abc;n=3" },
    { "new;aps:abc;dl:3:3;ts", "ok;s=abc;s=abc;s=abc" },
    { "new;aps:abc;dl:4:4;ts", "ok;s=abc;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;dl:0:0;ts", "ok;s=abc;s=abc;s=abc" },
    { "new;aps:abc;in:4:X;in:4:Y;ts", "ok;s=abc;!IndexOutOfBoundsException;!IndexOutOfBoundsException;s=abc" },
    { "new;aps:abc;ss:0:3;ts", "ok;s=abc;s=abc;s=abc" },
    { "new;aps:abc;ch:0", "ok;s=abc;c=a" },
    { "new;aps:abc;ln;dl:0:3;ln", "ok;s=abc;n=3;s=;n=0" },
    { "new;aps:abc;rv;sca:1:Q;ts", "ok;s=abc;s=cba;s=cQa;s=cQa" },
    { "new;api:1000000;ts", "ok;s=1000000;s=1000000" },
    { "new;aps:ab;in:0:<null>;ts", "ok;s=ab;s=nullab;s=nullab" },
    { "new;aps:ab;in:1:<empty>;ts", "ok;s=ab;s=ab;s=ab" },
    { "new;aps:abcabc;li:abc", "ok;s=abcabc;n=3" },
    { "new;aps:abcabc;lif:abc:2", "ok;s=abcabc;n=0" },
    { "new;aps:abc;rp:3:3:Z;ts", "ok;s=abc;s=abcZ;s=abcZ" },
    { "new;aps:abc;rp:1:1:Z;ts", "ok;s=abc;s=aZbc;s=aZbc" },
    { "new;aps:a😀b;rv;ts", "ok;s=a😀b;s=b😀a;s=b😀a" },
    { "new;aps:😀;rv;ts", "ok;s=😀;s=😀;s=😀" },
    { "new;aps:?x;rv;ts", "ok;s=?x;s=x?;s=x?" },
};

TEST(StringBuilderTest, WhatJavaAnswersForEachSeriesOfAsks)
{
    Integer lines = (Integer)(sizeof(WHAT_JAVA_ANSWERS) / sizeof(WHAT_JAVA_ANSWERS[0]));
    ASSERT_GT(lines, 50);

    for (Integer i = 0; i < lines; i++) {
        String got = RunOneSeries(WHAT_JAVA_ANSWERS[i][0]);
        EXPECT_STREQ(WHAT_JAVA_ANSWERS[i][1], got.string())
                << "for the series " << WHAT_JAVA_ANSWERS[i][0];
    }
}

//-------------------------------------------------------------------------
// What harmony's StringBuilderTest asks of the bounds: every question that
// names a place in the text answers the same code when the place is not one,
// and a text of nothing takes the questions that change nothing.
//-------------------------------------------------------------------------

TEST(StringBuilderTest, EveryPlaceThatIsNotOneIsRefusedTheSameWay)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb));
    ASSERT_EQ(NOERROR, sb->Append(String("abc")));

    // A place before the start, and a place past the end: both are places that
    // are not ones, and this tree answers the same code for both (java's
    // StringIndexOutOfBoundsException).
    Char c = 0;
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->GetCharAt(-1, c));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->GetCharAt(3, c));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->SetCharAt(-1, U'z'));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->SetCharAt(3, U'z'));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->DeleteCharAt(3));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->DeleteCharAt(-1));

    // A run that is put in: where it goes may be the end of the text (that is
    // a run after it), but not past the end nor before the start.
    EXPECT_EQ(NOERROR, sb->Insert(3, String("d")));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Insert(5, String("x")));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Insert(-1, String("x")));

    // A run that comes out, and a run that is replaced: it has to run
    // forwards and stand inside the text.
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Delete(3, 1));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Delete(-1, 2));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Replace(3, 1, String("x")));

    // A text that begins or ends outside is refused as well.
    String part;
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Substring(-1, part));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Substring(9, part));
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Substring(2, 1, part));

    // A length that is not a length.
    EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->SetLength(-1));

    // None of what was refused changed the text.
    String text;
    ASSERT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("abcd", text.string());

    // But a run that ends past the text is cut short rather than refused,
    // which is what java answers: delete(0, 9) on "abcd" empties it, and
    // replace(0, 9, "x") leaves "x" (asked of a JDK before writing this).
    ASSERT_EQ(NOERROR, sb->Delete(0, 9));
    ASSERT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("", text.string());
    ASSERT_EQ(NOERROR, sb->Append(String("abcd")));
    ASSERT_EQ(NOERROR, sb->Replace(0, 9, String("x")));
    ASSERT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("x", text.string());
}

TEST(StringBuilderTest, ATextOfNothingTakesWhatChangesNothing)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb));
    String text;
    ASSERT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("", text.string());

    // Reversing nothing is nothing, and setting the length to nothing on a
    // text of nothing changes nothing.
    ASSERT_EQ(NOERROR, sb->Reverse());
    ASSERT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("", text.string());
    ASSERT_EQ(NOERROR, sb->SetLength(0));
    ASSERT_EQ(NOERROR, sb->TrimToSize());
    ASSERT_EQ(NOERROR, sb->Reverse());
    ASSERT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("", text.string());

    // A run of no characters may go in at the start of a text of nothing.
    ASSERT_EQ(NOERROR, sb->Insert(0, String("")));
    ASSERT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("", text.string());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//--------------------------------------------------------------------------
// Carried over from Android harmony-tests StringBuilderTest.test_setLengthI:
// growing a builder past what was put into it.
//--------------------------------------------------------------------------
TEST(StringBuilderTest, ALengthAskedForBeyondTheTextIsFilledOutWithNothing)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("0123456789"),
            IID_IStringBuilder, (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(NOERROR, sb->SetLength(5));
    EXPECT_EQ(5, LengthOf(sb));
    EXPECT_STREQ("01234", TextOf(sb).string());

    /**
     * Asked for a length past the text it holds, a builder answers for the
     * room it did not fill: java/lang/StringBuilder.java puts a NUL in every
     * character it grew by, and they are asked for like any other character.
     *
     * And the text that comes out of it holds that NUL too: it used to stop
     * counting at it, so ToString answered five characters while the builder
     * answered six; a String now counts the bytes it holds, NULs among them.
     */
    EXPECT_EQ(NOERROR, sb->SetLength(6));
    EXPECT_EQ(6, LengthOf(sb));
    Char grown = U'x';
    EXPECT_EQ(NOERROR, sb->GetCharAt(5, grown));
    EXPECT_EQ(U'\0', grown) << "the character it grew by is a NUL";

    Array<Char> dst(6);
    for (Integer i = 0; i < 6; i++) {
        dst[i] = U'x';
    }
    EXPECT_EQ(NOERROR, sb->GetChars(0, 6, dst, 0));
    EXPECT_EQ((Char)U'0', dst[0]);
    EXPECT_EQ((Char)U'4', dst[4]);
    EXPECT_EQ((Char)U'\0', dst[5]) << "the last one is the NUL it grew by";

    // The text it hands over is six characters long, the last one that NUL.
    String grownText = TextOf(sb);
    EXPECT_EQ(6, grownText.GetLength()) << "the text keeps the NUL it grew by";
    EXPECT_EQ(6, grownText.GetByteLength());
    EXPECT_EQ((Char)U'\0', grownText.GetChar(5));
    EXPECT_EQ((Char)U'4', grownText.GetChar(4));

    EXPECT_EQ(NOERROR, sb->SetLength(0));
    EXPECT_EQ(0, LengthOf(sb));
    EXPECT_STREQ("", TextOf(sb).string());

    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            sb->SetLength(-1));

    sb = nullptr;
    ASSERT_EQ(NOERROR, CStringBuilder::New(String("abcdefg"),
            IID_IStringBuilder, (IInterface**)&sb));
    EXPECT_EQ(NOERROR, sb->SetLength(2));
    EXPECT_EQ(NOERROR, sb->SetLength(5));
    EXPECT_EQ(5, LengthOf(sb));
    for (Integer i = 2; i < 5; i++) {
        Char c = U'x';
        EXPECT_EQ(NOERROR, sb->GetCharAt(i, c)) << "index " << i;
        EXPECT_EQ(U'\0', c) << "index " << i;
    }
}

//--------------------------------------------------------------------------
// Found while reading the byte-count bookkeeping of a builder (round 66).
// Every expectation below was taken from a run of the same operations on a
// Java StringBuilder; the operations are named in each test.
//--------------------------------------------------------------------------

static Array<Char> CharsOf(
    /* [in] */ std::initializer_list<Char> chars)
{
    Array<Char> array((Integer)chars.size());
    Integer i = 0;
    for (Char c : chars) {
        array[i++] = c;
    }
    return array;
}

/** The text, the count of characters and the characters themselves agree. */
static void ExpectChars(
    /* [in] */ IStringBuilder* sb,
    /* [in] */ const Array<Char>& expected)
{
    Integer length = -1;
    ASSERT_EQ(NOERROR, sb->GetLength(length));
    ASSERT_EQ((Integer)expected.GetLength(), length);

    Integer expectedBytes = 0;
    for (Integer i = 0;  i < expected.GetLength();  i++) {
        Char c = (Char)0xFFFF;
        ASSERT_EQ(NOERROR, sb->GetCharAt(i, c)) << "index " << i;
        EXPECT_EQ((Integer)expected[i], (Integer)c) << "index " << i;
        expectedBytes += String::GetByteSize(expected[i]);
    }

    /**
     * What ToString() hands over is the whole of what the builder holds: a NUL
     * among the characters is one byte like any other, so the bytes are the
     * sum of them.
     */
    String text;
    ASSERT_EQ(NOERROR, sb->ToString(text));
    ASSERT_EQ(expectedBytes, text.GetByteLength());
}

static AutoPtr<IStringBuilder> ABuilderOf(
    /* [in] */ const Array<Char>& chars)
{
    AutoPtr<IStringBuilder> sb;
    EXPECT_EQ(NOERROR, CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb));
    for (Integer i = 0;  i < chars.GetLength();  i++) {
        EXPECT_EQ(NOERROR, sb->Append(chars[i]));
    }
    return sb;
}

/**
 * Java: "a\u4e2db".setCharAt(0, '\u4e2d') is "\u4e2d\u4e2db", and appending
 * after that still lands behind the last character. The other way round, a
 * character of three bytes replaced by one, leaves nothing behind either.
 */
TEST(StringBuilderTest, ASetCharacterLeavesTheTextAroundItWhole)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)0x4E2D, (Char)'b' }));
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->SetCharAt(0, (Char)0x4E2D));
    ExpectChars(sb, CharsOf({ (Char)0x4E2D, (Char)0x4E2D, (Char)'b' }));
    EXPECT_EQ(NOERROR, sb->Append((Char)'z'));
    ExpectChars(sb, CharsOf({ (Char)0x4E2D, (Char)0x4E2D, (Char)'b', (Char)'z' }));

    sb = ABuilderOf(CharsOf({ (Char)0x4E2D, (Char)'a' }));
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->SetCharAt(0, (Char)'x'));
    ExpectChars(sb, CharsOf({ (Char)'x', (Char)'a' }));
    EXPECT_EQ(NOERROR, sb->Append((Char)0x4E2D));
    ExpectChars(sb, CharsOf({ (Char)'x', (Char)'a', (Char)0x4E2D }));
}

/**
 * Java: "ab".insert(0, (String) null) is "nullab" and its length is 6.
 */
TEST(StringBuilderTest, PuttingInAStringThatIsNotTherePutsInWhatItStandsFor)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b' }));
    String nothing;
    ASSERT_TRUE(nothing.IsNull());
    EXPECT_EQ(NOERROR, sb->Insert(0, nothing));
    ExpectChars(sb, CharsOf({ (Char)'n', (Char)'u', (Char)'l', (Char)'l',
                              (Char)'a', (Char)'b' }));
}

/**
 * Java: "abc".deleteCharAt(3) is a StringIndexOutOfBoundsException; one past
 * the last character is not a character that can be taken out.
 */
TEST(StringBuilderTest, ACharacterPastTheEndCannotBeTakenOut)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->DeleteCharAt(3));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->DeleteCharAt(-1));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    EXPECT_EQ(NOERROR, sb->DeleteCharAt(2));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b' }));
}

/**
 * Java: "ab".setLength(4) is "ab\0\0", and a NUL the text grew by is a
 * character of it: substring(2, 4) is two NULs, delete(2, 4) leaves "ab",
 * deleteCharAt(2) leaves "ab\0", replace(2, 3, "X") is "abX\0",
 * insert(3, "X") is "ab\0X\0", setCharAt(3, 'x') is "ab\0x", and
 * "ab\0c".reverse() is "c\0ba".
 */
TEST(StringBuilderTest, NULsTheTextGrewByAreCharactersOfIt)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b' }));
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)0 }));

    /* The piece holds the NULs it was taken across, like any other text. */
    String piece;
    ASSERT_EQ(NOERROR, sb->Substring(1, 4, piece));
    EXPECT_EQ(3, piece.GetLength());
    EXPECT_EQ(3, piece.GetByteLength());
    EXPECT_EQ((Char)U'b', piece.GetChar(0));
    EXPECT_EQ((Char)0, piece.GetChar(1));
    EXPECT_EQ((Char)0, piece.GetChar(2));

    Array<Char> dst(2);
    dst[0] = (Char)'x';
    dst[1] = (Char)'x';
    ASSERT_EQ(NOERROR, sb->GetChars(2, 4, dst, 0));
    EXPECT_EQ(0, (Integer)dst[0]);
    EXPECT_EQ(0, (Integer)dst[1]);

    ASSERT_EQ(NOERROR, sb->SetCharAt(3, (Char)'x'));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)'x' }));
    ASSERT_EQ(NOERROR, sb->Append((Char)'z'));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)'x', (Char)'z' }));

    sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b' }));
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    ASSERT_EQ(NOERROR, sb->Insert(3, String("X")));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)'X', (Char)0 }));

    sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b' }));
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    ASSERT_EQ(NOERROR, sb->Replace(2, 3, String("X")));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'X', (Char)0 }));

    sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b' }));
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    ASSERT_EQ(NOERROR, sb->Delete(2, 4));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b' }));

    sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b' }));
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    ASSERT_EQ(NOERROR, sb->DeleteCharAt(2));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)0 }));

    sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b' }));
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    ASSERT_EQ(NOERROR, sb->SetLength(3));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)0 }));

    sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)'c' }));
    ASSERT_EQ(NOERROR, sb->Reverse());
    ExpectChars(sb, CharsOf({ (Char)'c', (Char)0, (Char)'b', (Char)'a' }));
}

/**
 * Java: "abcdef".getChars(0, 3, dst, 0) with a dst of two characters is an
 * IndexOutOfBoundsException, and nothing is written.
 */
TEST(StringBuilderTest, GetCharsRefusesAnArrayItCannotFill)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    Array<Char> dst(2);
    dst[0] = (Char)'x';
    dst[1] = (Char)'x';
    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              sb->GetChars(0, 3, dst, 0));
    EXPECT_EQ((Integer)'x', (Integer)dst[0]);
    EXPECT_EQ((Integer)'x', (Integer)dst[1]);

    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              sb->GetChars(0, 2, dst, -1));

    ASSERT_EQ(NOERROR, sb->GetChars(0, 2, dst, 0));
    EXPECT_EQ((Integer)'a', (Integer)dst[0]);
    EXPECT_EQ((Integer)'b', (Integer)dst[1]);
}

/**
 * Java: "abc".append(new char[] { 'x', 'y', 'z' }, 3, 0) is still "abc".
 */
TEST(StringBuilderTest, ARangeOfNoCharactersAtTheEndGoesInAnyway)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    Array<Char> tail(3);
    tail[0] = (Char)'x';
    tail[1] = (Char)'y';
    tail[2] = (Char)'z';
    EXPECT_EQ(NOERROR, sb->Append(tail, 3, 0));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
}

/**
 * A Char that no string can hold (a surrogate on its own, or one past the
 * last code point) used to be counted as a character while not one byte was
 * written: the count said more than the text held. It is refused instead.
 */
TEST(StringBuilderTest, ACharacterNoStringCanHoldIsRefusedNotDropped)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a' }));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, sb->Append((Char)0xD800));
    ExpectChars(sb, CharsOf({ (Char)'a' }));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, sb->Insert(0, (Char)0xD800));
    ExpectChars(sb, CharsOf({ (Char)'a' }));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, sb->SetCharAt(0, (Char)0x110000));
    ExpectChars(sb, CharsOf({ (Char)'a' }));
}

/**
 * Java: "abc".insert(3, 'x') is "abcx", while insert(4, 'x') and
 * insert(-1, 'x') are StringIndexOutOfBoundsException; "abc".insert(3, null)
 * is "abcnull" and insert(4, null) is refused the same way.
 */
TEST(StringBuilderTest, ACharacterIsPutInOnlyWhereItCanStand)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Insert(3, (Char)'x'));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c', (Char)'x' }));

    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Insert(5, (Char)'y'));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c', (Char)'x' }));
    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Insert(-1, (Char)'y'));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c', (Char)'x' }));

    String nothing;
    sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    EXPECT_EQ(NOERROR, sb->Insert(3, nothing));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c', (Char)'n', (Char)'u',
                              (Char)'l', (Char)'l' }));
    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->Insert(8, nothing));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c', (Char)'n', (Char)'u',
                              (Char)'l', (Char)'l' }));
}

/**
 * Java: append((CharSequence) null, 0, 0) appends nothing, append(null, 0, 4)
 * is "null", append(null, 1, 3) is "ul", and a range past those four is an
 * IndexOutOfBoundsException. An array that is not there at all is a
 * NullPointerException, not an array of no characters.
 */
TEST(StringBuilderTest, WhatIsNotThereIsAppendedAsThePartOfItAskedFor)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b' }));
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Append((ICharSequence*)nullptr, 0, 0));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b' }));
    EXPECT_EQ(NOERROR, sb->Append((ICharSequence*)nullptr, 1, 3));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'u', (Char)'l' }));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
              sb->Append((ICharSequence*)nullptr, 0, 5));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'u', (Char)'l' }));
    EXPECT_EQ(NOERROR, sb->Append((ICharSequence*)nullptr, 0, 4));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'u', (Char)'l',
                              (Char)'n', (Char)'u', (Char)'l', (Char)'l' }));

    Array<Char> noChars;
    ASSERT_TRUE(noChars.IsNull());
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, sb->Append(noChars));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, sb->Append(noChars, 0, 0));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, sb->Insert(0, noChars));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'u', (Char)'l',
                              (Char)'n', (Char)'u', (Char)'l', (Char)'l' }));
}

/**
 * Java: substring(3) and substring(3, 3) of "abc" are both ""; and a piece
 * of no characters given to replace() is an insertion - replace(1, 1, "X")
 * of "abc" is "aXbc", replace(3, 3, "X") is "abcX", replace(0, 0, "X") is
 * "Xabc".
 */
TEST(StringBuilderTest, APieceOfNoCharactersIsEmptyAndPutsTextInWhereItSits)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    ASSERT_NE(nullptr, sb.Get());
    String piece;
    ASSERT_EQ(NOERROR, sb->Substring(3, 3, piece));
    EXPECT_EQ(0, piece.GetLength());
    ASSERT_EQ(NOERROR, sb->Substring(3, piece));
    EXPECT_EQ(0, piece.GetLength());
    ASSERT_EQ(NOERROR, sb->Substring(1, 1, piece));
    EXPECT_EQ(0, piece.GetLength());
    ASSERT_EQ(NOERROR, sb->Substring(0, 0, piece));
    EXPECT_EQ(0, piece.GetLength());
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));

    ASSERT_EQ(NOERROR, sb->Replace(1, 1, String("X")));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'X', (Char)'b', (Char)'c' }));
    ASSERT_EQ(NOERROR, sb->Replace(4, 4, String("Y")));
    ExpectChars(sb, CharsOf({ (Char)'a', (Char)'X', (Char)'b', (Char)'c', (Char)'Y' }));
    ASSERT_EQ(NOERROR, sb->Replace(0, 0, String("Z")));
    ExpectChars(sb, CharsOf({ (Char)'Z', (Char)'a', (Char)'X', (Char)'b', (Char)'c', (Char)'Y' }));
}

/**
 * Java: a text of no characters is found wherever the search is told to
 * begin - indexOf("", 1) is 1 and indexOf("", 5) of a three-character text
 * is 3 - and lastIndexOf("") is the length of the text, lastIndexOf("", 1)
 * is 1, while a negative place answers -1.
 */
TEST(StringBuilderTest, ATextOfNoCharactersIsFoundWhereTheSearchBegins)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({ (Char)'a', (Char)'b', (Char)'c' }));
    ASSERT_NE(nullptr, sb.Get());

    Integer at = -2;
    ASSERT_EQ(NOERROR, sb->IndexOf(String(""), 1, at));
    EXPECT_EQ(1, at);
    ASSERT_EQ(NOERROR, sb->IndexOf(String(""), 5, at));
    EXPECT_EQ(3, at);
    ASSERT_EQ(NOERROR, sb->IndexOf(String(""), -3, at));
    EXPECT_EQ(0, at);
    ASSERT_EQ(NOERROR, sb->IndexOf(String(""), at));
    EXPECT_EQ(0, at);

    ASSERT_EQ(NOERROR, sb->LastIndexOf(String(""), at));
    EXPECT_EQ(3, at);
    ASSERT_EQ(NOERROR, sb->LastIndexOf(String(""), 1, at));
    EXPECT_EQ(1, at);
    ASSERT_EQ(NOERROR, sb->LastIndexOf(String(""), 5, at));
    EXPECT_EQ(3, at);
    ASSERT_EQ(NOERROR, sb->LastIndexOf(String(""), -1, at));
    EXPECT_EQ(-1, at);
}


/**
 * Java: a search over "ab\0cd" goes by the bytes the text holds, the NUL among
 * them: indexOf("cd") is 3, indexOf("b\0c") is 1, and a needle whose bytes are
 * not there is not found even when what is up to its NUL is.
 */
TEST(StringBuilderTest, ASearchOverTheTextGoesPastANulInIt)
{
    AutoPtr<IStringBuilder> sb = ABuilderOf(CharsOf({
            (Char)'a', (Char)'b', (Char)0, (Char)'c', (Char)'d' }));

    Integer at = -100;
    ASSERT_EQ(NOERROR, sb->IndexOf(String("cd"), at));
    EXPECT_EQ(3, at);

    ASSERT_EQ(NOERROR, sb->IndexOf(String(std::string("b\0c", 3), 3), 0, at));
    EXPECT_EQ(1, at);
    ASSERT_EQ(NOERROR, sb->IndexOf(String(std::string("b\0x", 3), 3), 0, at));
    EXPECT_EQ(-1, at) << "the NUL is part of what is looked for";

    ASSERT_EQ(NOERROR, sb->LastIndexOf(String("cd"), at));
    EXPECT_EQ(3, at);
    ASSERT_EQ(NOERROR, sb->LastIndexOf(String(std::string("b\0c", 3), 3), at));
    EXPECT_EQ(1, at);
    ASSERT_EQ(NOERROR, sb->LastIndexOf(String(std::string("b\0x", 3), 3), at));
    EXPECT_EQ(-1, at) << "the NUL is part of what is looked for";
}

/**
 * java.lang.AbstractStringBuilder.subSequence(start, end) is substring(start, end)
 * with the answer boxed: a range of no characters is an empty sequence wherever
 * it stands (the end of the text included), and a range that is not inside the
 * text is refused with StringIndexOutOfBoundsException - it is not answered with
 * an empty sequence.
 *
 * Source: harmony-tests .../java/lang/StringBuilderTest.java (test_subSequence)
 * and StringBufferTest.java, asked of the builder both use.
 */
TEST(StringBuilderTest, ASubSequenceIsTheTailThatWasAskedForOrIsRefused)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_TRUE(sb != nullptr);
    ASSERT_EQ(NOERROR, sb->Append(String("abcd")));

    struct Range {
        Integer mStart;
        Integer mEnd;
        Integer mExpected;
        const char* mText;
    };
    static const Range RANGES[] = {
        { 1, 3, NOERROR, "bc" },
        { 0, 4, NOERROR, "abcd" },
        { 0, 0, NOERROR, "" },
        { 4, 4, NOERROR, "" },
        { 2, 2, NOERROR, "" },
        // Out of the text, in each of the three ways.
        { 2, 1, E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, "" },
        { -1, 2, E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, "" },
        { 0, 5, E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, "" },
        { 5, 5, E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, "" },
    };

    for (const Range& range : RANGES) {
        SCOPED_TRACE(std::to_string(range.mStart) + ".." + std::to_string(range.mEnd));
        AutoPtr<ICharSequence> sub;
        ECode ec = sb->SubSequence(range.mStart, range.mEnd, sub);
        EXPECT_EQ(range.mExpected, ec);
        if (FAILED(ec)) {
            // A refused range answers nothing rather than an empty sequence.
            EXPECT_TRUE(sub == nullptr);
            continue;
        }
        ASSERT_TRUE(sub != nullptr);
        String text;
        ASSERT_EQ(NOERROR, sub->ToString(text));
        EXPECT_STREQ(range.mText, text.string());
    }

    // Asking for a tail does not change the builder.
    String whole;
    ASSERT_EQ(NOERROR, sb->ToString(whole));
    EXPECT_STREQ("abcd", whole.string());
}

/**
 * java.lang.AbstractStringBuilder(int capacity): the room that is asked for is
 * the room `capacity()` answers (new StringBuilder(0).capacity() is 0,
 * new StringBuilder(1000).capacity() is 1000), and a negative one is refused
 * the way an array of that many chars is, with NegativeArraySizeException.
 *
 * Source: harmony-tests .../java/lang/StringBuilderTest.java (test_ConstructorI,
 * test_capacity) and StringBufferTest.java.
 */
TEST(StringBuilderTest, WhatIsAskedForAsRoomIsWhatIsAnswered)
{
    struct Room {
        Integer mAsked;
        Integer mExpected;
    };
    static const Room ROOMS[] = {
        { 0, 0 },
        { 5, 5 },
        { 1000, 1000 },
    };
    for (const Room& room : ROOMS) {
        SCOPED_TRACE(std::to_string(room.mAsked));
        AutoPtr<IStringBuilder> sb;
        ASSERT_EQ(NOERROR, CStringBuilder::New(room.mAsked, IID_IStringBuilder,
                                               (IInterface**)&sb));
        ASSERT_TRUE(sb != nullptr);
        Integer capacity = -1;
        ASSERT_EQ(NOERROR, sb->GetCapacity(capacity));
        EXPECT_EQ(room.mExpected, capacity);
        // The room is only room: the text is empty and can still grow.
        Integer length = -1;
        ASSERT_EQ(NOERROR, sb->GetLength(length));
        EXPECT_EQ(0, length);
        EXPECT_EQ(NOERROR, sb->Append(String("como")));
        String text;
        ASSERT_EQ(NOERROR, sb->ToString(text));
        EXPECT_STREQ("como", text.string());
    }

    // A negative room is refused, the way an array of that many chars is.
    AutoPtr<IStringBuilder> refused;
    EXPECT_EQ(E_NEGATIVE_ARRAY_SIZE_EXCEPTION,
              CStringBuilder::New(-1, IID_IStringBuilder, (IInterface**)&refused));
    EXPECT_TRUE(refused == nullptr);
}

/**
 * What StringBuilder answers for the operations the Android suite asks about,
 * one row per question, with the answers of the desktop JDK 17 for the same
 * rows (see the table below).
 *
 * Source: harmony-tests .../java/lang/StringBuilderTest.java (test_insert*,
 * test_replace*, test_setCharAt, test_delete*, test_indexOf*, test_lastIndexOf*,
 * test_reverse, test_ensureCapacity, test_trimToSize) and StringBufferTest.java.
 */
namespace {

struct SbRow {
    const char* mOp;
    const char* mExpected;   // "!" in front of a name means "refused with that"
};

const SbRow SB_ROWS[] = {
    { "ins4X",      "abcdX" },
    { "ins0X",      "Xabcd" },
    { "ins2X",      "abXcd" },
    { "ins5X",      "!StringIndexOutOfBounds" },
    { "ins-1X",     "!StringIndexOutOfBounds" },
    { "ins2s",      "abZcd" },
    { "ins4s",      "abcdZ" },
    { "ins2b",      "abtruecd" },
    { "ins2i",      "ab-12cd" },
    { "ins2l",      "ab1234567890123cd" },
    { "ins2o",      "abnullcd" },
    { "rep14X",     "aX" },
    { "rep22X",     "abXcd" },
    { "rep04X",     "X" },
    { "rep44X",     "abcdX" },
    { "rep31X",     "!StringIndexOutOfBounds" },
    { "set0",       "Zbcd" },
    { "set3",       "abcZ" },
    { "set4",       "!StringIndexOutOfBounds" },
    { "del13",      "ad" },
    { "del33",      "abcd" },
    { "del04",      "" },
    { "del24",      "ab" },
    { "del31",      "!StringIndexOutOfBounds" },
    { "delAt2",     "abd" },
    { "delAt4",     "!StringIndexOutOfBounds" },
    { "idxA",       "0" },
    { "idxb0",      "1" },
    { "idxb2",      "-1" },
    { "idxb-2",     "1" },
    { "idxb9",      "-1" },
    { "lidxb",      "1" },
    { "lidxb1",     "1" },
    { "lidxb-1",    "-1" },
    { "lidxb9",     "1" },
    { "rev",        "cba" },
    { "revAstral",  "ba" "\xf0\x9d\x84\x9e" },
    { "insAstral",  "a" "\xf0\x9d\x84\x9e" "b" },
    { "cap4",       "4" },
    { "cap0",       "0" },
    { "ens20",      "true" },
    { "ens-1",      "16" },
    { "trim",       "true" },
};

/** Runs one row against a builder of its own and reports what it answered. */
void RunSbRow(const char* op, String& out, Boolean& refused)
{
    AutoPtr<IStringBuilder> sb;
    CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb);
    ASSERT_TRUE(sb != nullptr);
    const String START("abcd");
    String text = String(op);
    refused = false;
    Integer index = -1;

    if (text.Equals(String("rev"))) {
        ASSERT_EQ(NOERROR, sb->Append(String("abc")));
        ASSERT_EQ(NOERROR, sb->Reverse());
        ASSERT_EQ(NOERROR, sb->ToString(out));
        return;
    }
    if (text.Equals(String("revAstral"))) {
        ASSERT_EQ(NOERROR, sb->Append(String("\xf0\x9d\x84\x9e") + String("ab")));
        ASSERT_EQ(NOERROR, sb->Reverse());
        ASSERT_EQ(NOERROR, sb->ToString(out));
        return;
    }
    if (text.Equals(String("insAstral"))) {
        ASSERT_EQ(NOERROR, sb->Append(String("ab")));
        ASSERT_EQ(NOERROR, sb->Insert(1, String("\xf0\x9d\x84\x9e")));
        ASSERT_EQ(NOERROR, sb->ToString(out));
        return;
    }
    if (text.Equals(String("cap4")) || text.Equals(String("cap0"))) {
        Integer capacity = 0;
        AutoPtr<IStringBuilder> fresh;
        CStringBuilder::New(text.Equals(String("cap4")) ? 4 : 0, IID_IStringBuilder,
                            (IInterface**)&fresh);
        ASSERT_EQ(NOERROR, fresh->GetCapacity(capacity));
        out = String::Format("%d", capacity);
        return;
    }
    if (text.Equals(String("ens20"))) {
        ASSERT_EQ(NOERROR, sb->EnsureCapacity(20));
        Integer capacity = 0;
        ASSERT_EQ(NOERROR, sb->GetCapacity(capacity));
        out = (capacity >= 20) ? String("true") : String("false");
        return;
    }
    if (text.Equals(String("ens-1"))) {
        ASSERT_EQ(NOERROR, sb->EnsureCapacity(-1));
        Integer capacity = 0;
        ASSERT_EQ(NOERROR, sb->GetCapacity(capacity));
        out = String::Format("%d", capacity);
        return;
    }
    if (text.Equals(String("trim"))) {
        ASSERT_EQ(NOERROR, sb->Append(START));
        ASSERT_EQ(NOERROR, sb->TrimToSize());
        Integer capacity = 0;
        ASSERT_EQ(NOERROR, sb->GetCapacity(capacity));
        out = (capacity >= 4) ? String("true") : String("false");
        return;
    }

    ASSERT_EQ(NOERROR, sb->Append(START));
    ECode ec = NOERROR;
    if (text.Equals(String("ins4X")))      { ec = sb->Insert(4, String("X")); }
    else if (text.Equals(String("ins0X"))) { ec = sb->Insert(0, String("X")); }
    else if (text.Equals(String("ins2X"))) { ec = sb->Insert(2, String("X")); }
    else if (text.Equals(String("ins5X"))) { ec = sb->Insert(5, String("X")); }
    else if (text.Equals(String("ins-1X"))){ ec = sb->Insert(-1, String("X")); }
    else if (text.Equals(String("ins2s"))) { ec = sb->Insert(2, (Char)'Z'); }
    else if (text.Equals(String("ins4s"))) { ec = sb->Insert(4, (Char)'Z'); }
    else if (text.Equals(String("ins2b"))) { ec = sb->Insert(2, true); }
    else if (text.Equals(String("ins2i"))) { ec = sb->Insert(2, -12); }
    else if (text.Equals(String("ins2l"))) { ec = sb->Insert(2, (Long)1234567890123LL); }
    else if (text.Equals(String("ins2o"))) { ec = sb->Insert(2, (IInterface*)nullptr); }
    else if (text.Equals(String("rep14X"))){ ec = sb->Replace(1, 4, String("X")); }
    else if (text.Equals(String("rep22X"))){ ec = sb->Replace(2, 2, String("X")); }
    else if (text.Equals(String("rep04X"))){ ec = sb->Replace(0, 4, String("X")); }
    else if (text.Equals(String("rep44X"))){ ec = sb->Replace(4, 4, String("X")); }
    else if (text.Equals(String("rep31X"))){ ec = sb->Replace(3, 1, String("X")); }
    else if (text.Equals(String("set0")))  { ec = sb->SetCharAt(0, 'Z'); }
    else if (text.Equals(String("set3")))  { ec = sb->SetCharAt(3, 'Z'); }
    else if (text.Equals(String("set4")))  { ec = sb->SetCharAt(4, 'Z'); }
    else if (text.Equals(String("del13"))) { ec = sb->Delete(1, 3); }
    else if (text.Equals(String("del33"))) { ec = sb->Delete(3, 3); }
    else if (text.Equals(String("del04"))) { ec = sb->Delete(0, 4); }
    else if (text.Equals(String("del24"))) { ec = sb->Delete(2, 4); }
    else if (text.Equals(String("del31"))) { ec = sb->Delete(3, 1); }
    else if (text.Equals(String("delAt2"))){ ec = sb->DeleteCharAt(2); }
    else if (text.Equals(String("delAt4"))){ ec = sb->DeleteCharAt(4); }
    else if (text.Equals(String("idxA")))  { ec = sb->IndexOf(String("a"), index); }
    else if (text.Equals(String("idxb0"))) { ec = sb->IndexOf(String("b"), 0, index); }
    else if (text.Equals(String("idxb2"))) { ec = sb->IndexOf(String("b"), 2, index); }
    else if (text.Equals(String("idxb-2"))){ ec = sb->IndexOf(String("b"), -2, index); }
    else if (text.Equals(String("idxb9"))) { ec = sb->IndexOf(String("b"), 9, index); }
    else if (text.Equals(String("lidxb"))) { ec = sb->LastIndexOf(String("b"), index); }
    else if (text.Equals(String("lidxb1"))){ ec = sb->LastIndexOf(String("b"), 1, index); }
    else if (text.Equals(String("lidxb-1"))){ ec = sb->LastIndexOf(String("b"), -1, index); }
    else if (text.Equals(String("lidxb9"))){ ec = sb->LastIndexOf(String("b"), 9, index); }
    else {
        ADD_FAILURE() << "no row for " << op;
        return;
    }

    if (FAILED(ec)) {
        refused = true;
        EXPECT_EQ(E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec) << op;
        return;
    }
    if (index >= 0 || text.StartsWith(String("idx")) || text.StartsWith(String("lidx"))) {
        out = String::Format("%d", index);
    } else {
        ASSERT_EQ(NOERROR, sb->ToString(out));
    }
}

} // anonymous namespace

TEST(StringBuilderTest, WhatJavaAnswersForEachOfTheseOperations)
{
    for (const SbRow& row : SB_ROWS) {
        SCOPED_TRACE(row.mOp);
        String got;
        Boolean refused = false;
        RunSbRow(row.mOp, got, refused);
        std::string expected(row.mExpected);
        if (!expected.empty() && expected[0] == '!') {
            EXPECT_TRUE(refused) << "expected a refusal";
            continue;
        }
        EXPECT_FALSE(refused);
        EXPECT_STREQ(row.mExpected, got.string());
    }
}

//---- B224: insert(Object) and valueOf(Object) must let a refusal out -------
//
// java asks obj.toString() in both places: a refusal there is carried out
// of insert and out of valueOf. Both COMO implementations asked the static
// Object::ToString helper, which answers with a String and cannot carry a
// refusal. insert lives on AbstractStringBuilder, the base of both builders.

namespace {

class RefusingToString224
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingToString224, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(StringBuilderTest, WhatAnObjectRefusesToSayComesOutOfInsert)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Append(String("abcd")));
    AutoPtr<IInterface> object = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingToString224()));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            sb->Insert(2, object.Get()));
}

TEST(StringBuilderTest, InsertOfNothingStillWritesNull)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Append(String("abcd")));
    EXPECT_EQ(NOERROR, sb->Insert(2, (IInterface*)nullptr));
    String text;
    EXPECT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("abnullcd", text.string());
}
#include "como/core/SyncObject.h"

using como::core::SyncObject;
using como::core::ICharSequence;

/**
 * A sequence that refuses to say how long it is and refuses to say what
 * text it is.
 */
class RefusingSequence251
    : public SyncObject
    , public ICharSequence
{
public:
    COMO_INTERFACE_DECL();

    ECode GetCharAt(
        /* [in] */ Integer index,
        /* [out] */ Char& c) override
    {
        c = 0;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetLength(
        /* [out] */ Integer& length) override
    {
        length = 0;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode SubSequence(
        /* [in] */ Integer start,
        /* [in] */ Integer end,
        /* [out] */ AutoPtr<ICharSequence>& seq) override
    {
        seq = nullptr;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingSequence251, SyncObject, ICharSequence);

/**
 * B251: java's append(CharSequence) asks the sequence how long it is with
 * nothing catching the answer, and what the sequence refuses comes out of
 * the append - as does what its toString refuses on the way in. What this
 * one answered was a garbage length asked out of nobody.
 */
TEST(StringBuilderTest, WhatARefusingSequenceComesOutOfTheAppendAndTheInsert)
{
    AutoPtr<IStringBuilder> sb;
    ASSERT_EQ(NOERROR, CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb));
    ASSERT_EQ(NOERROR, sb->Append(String("kept")));

    AutoPtr<ICharSequence> refusing = new RefusingSequence251();

    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, sb->Append(refusing))
            << "the sequence refuses its length and the append says so";

    // The insert by a place refuses the same way, from the length and from
    // the text.
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, sb->Insert(0, refusing))
            << "the insert asks the text and the refusal says so";

    // The ranged insert asks for the text as well.
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              sb->Insert(0, refusing, 0, 1))
            << "the ranged insert asks the text and the refusal says so";

    // And the builder holds what it held, for nothing of it was written.
    String said;
    ASSERT_EQ(NOERROR, sb->ToString(said));
    EXPECT_STREQ("kept", said.string());

    // The whole-of-it append that takes the text asks for the length and the
    // text of an honest sequence the same way.
    AutoPtr<ICharSequence> honest;
    ASSERT_EQ(NOERROR, CString::New(String("added"), IID_ICharSequence,
            (IInterface**)&honest));
    EXPECT_EQ(NOERROR, sb->Append(honest));
    ASSERT_EQ(NOERROR, sb->ToString(said));
    EXPECT_STREQ("keptadded", said.string());
}

/**
 * java's replace(start, end, (String) null) is a NullPointerException, and the
 * text stands as it was: the range is not taken out and nothing is put in its
 * place. Its siblings are the other way round - append(null) and insert(at,
 * null) write the four characters "null" - which is why this one is easy to
 * get wrong by copying them, and why the text is asked for after the refusal
 * as well as the answer.
 */
TEST(StringBuilderTest, NothingIsNotATextToReplaceWith)
{
    AutoPtr<IStringBuilder> sb = NewStringBuilder();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append(String("abcdef")));

    String text;
    ASSERT_EQ(NOERROR, sb->ToString(text));
    ASSERT_STREQ("abcdef", text.string());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, sb->Replace(1, 3, String()));

    ASSERT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("abcdef", text.string()) << "a refusal leaves the text as it was";
}
