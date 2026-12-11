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
#include "como.core.CStringBuffer.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuffer.h"
#include "libcore.h"
#include <comoapi.h>
#include <como/util/AbstractList.h>
#include <gtest/gtest.h>
#include <initializer_list>
#include <limits.h>
#include <string.h>

using namespace como;
using namespace como::core;
using namespace como::util;
using como::core::IID_IIterable;

static AutoPtr<IStringBuffer> NewStringBuffer()
{
    AutoPtr<IStringBuffer> sb;
    ECode ec = CStringBuffer::New(IID_IStringBuffer, (IInterface**)&sb);
    EXPECT_EQ(NOERROR, ec);
    return sb;
}

/** The text a string buffer holds. */
static String TextOf(
    /* [in] */ IStringBuffer* sb)
{
    String str;
    EXPECT_EQ(NOERROR, sb->ToString(str));
    return str;
}

static Integer LengthOf(
    /* [in] */ IStringBuffer* sb)
{
    Integer length = -1;
    EXPECT_EQ(NOERROR, sb->GetLength(length));
    return length;
}

/**
 * CStringBuffer is created through the factory the code generator
 * emits for the coclass, and it starts out empty.
 */
TEST(StringBufferTest, TestIsRegisteredAsStringBuffer)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(0, LengthOf(sb));
    EXPECT_STREQ("", TextOf(sb).string());
}

/**
 * Every constructor of the contract: the empty one, the one that
 * reserves a capacity, and the two that start out with a text.
 */
TEST(StringBufferTest, TestEveryConstructor)
{
    AutoPtr<IStringBuffer> plain;
    EXPECT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(0, LengthOf(plain));

    AutoPtr<IStringBuffer> sized;
    EXPECT_EQ(NOERROR, CStringBuffer::New(64, IID_IStringBuffer,
            (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(0, LengthOf(sized));

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, sized->GetCapacity(capacity));
    EXPECT_GE(capacity, 0);

    AutoPtr<IStringBuffer> fromString;
    EXPECT_EQ(NOERROR, CStringBuffer::New(String("como"), IID_IStringBuffer,
            (IInterface**)&fromString));
    ASSERT_NE(nullptr, fromString.Get());
    EXPECT_EQ(4, LengthOf(fromString));
    EXPECT_STREQ("como", TextOf(fromString).string());

    AutoPtr<ICharSequence> csq;
    EXPECT_EQ(NOERROR, CString::New(String("como"), IID_ICharSequence,
            (IInterface**)&csq));
    ASSERT_NE(nullptr, csq.Get());

    AutoPtr<IStringBuffer> fromSequence;
    EXPECT_EQ(NOERROR, CStringBuffer::New(csq, IID_IStringBuffer,
            (IInterface**)&fromSequence));
    ASSERT_NE(nullptr, fromSequence.Get());
    EXPECT_STREQ("como", TextOf(fromSequence).string());
}

/**
 * A buffer grows as it is appended to, whatever the type of what is
 * appended.
 */
TEST(StringBufferTest, TestAppend)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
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

    // the same text can be appended twice, the buffer holds both
    EXPECT_EQ(NOERROR, sb->Append(String("-como")));
    EXPECT_EQ(21, LengthOf(sb));
    EXPECT_STREQ("como is atrue427-como", TextOf(sb).string());
}

/**
 * A buffer can be changed in the middle: what is inserted pushes the
 * rest to the right, and a deleted char closes the gap.
 */
TEST(StringBufferTest, TestInsertAndDeleteCharAt)
{
    AutoPtr<IStringBuffer> sb;
    ASSERT_EQ(NOERROR, CStringBuffer::New(String("como"), IID_IStringBuffer,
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
 * The text of a buffer is readable and writable one char at a time.
 */
TEST(StringBufferTest, TestGetCharAtAndSetCharAt)
{
    AutoPtr<IStringBuffer> sb;
    ASSERT_EQ(NOERROR, CStringBuffer::New(String("abcdef"), IID_IStringBuffer,
            (IInterface**)&sb));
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
 * The text of a buffer is searchable from both of its ends, and a text
 * that is not in it is answered with -1.
 */
TEST(StringBufferTest, TestIndexOf)
{
    AutoPtr<IStringBuffer> sb;
    ASSERT_EQ(NOERROR, CStringBuffer::New(String("como como"),
            IID_IStringBuffer, (IInterface**)&sb));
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
 * The capacity is what the buffer has room for: a client can ask for
 * more room, and can give the unused room back.
 */
TEST(StringBufferTest, TestCapacity)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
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
/**
 * A length nobody could hold.
 *
 * A character of this buffer is one place in its length and three bytes in
 * its memory. Given a new length of seven characters, SetLength works out
 * in an Integer how many bytes that asks for: three already there, plus
 * six characters still to be filled, is nine, which is fine. Given a new
 * length at the top of what an Integer holds it is not fine - three bytes
 * plus two billion characters is over what an Integer holds, and what
 * comes out of that addition is a negative number. EnsureCapacityInternal
 * is then asked whether a negative request is more than the buffer has;
 * it is not, so no room is made and nothing is answered, and the memset
 * that follows begins inside the buffer and writes two billion bytes past
 * its end.
 *
 * Nothing in the metadata says a length like that cannot be given.
 */
TEST(StringBufferTest, ALengthNobodyCouldHoldIsRefusedRatherThanWritten)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append(String("中")));
    EXPECT_STREQ("中", TextOf(sb).string());

    Integer length = -1;
    EXPECT_EQ(NOERROR, sb->GetLength(length));
    ASSERT_EQ(1, length);

    ECode ec = sb->SetLength(INT_MAX);
    EXPECT_TRUE(FAILED(ec)) << "a length of " << INT_MAX
                            << " characters was said to have been set";

    /**
     * Refused, and nothing else: whatever there was is still there, and the
     * buffer still answers what it is asked.
     */
    EXPECT_STREQ("中", TextOf(sb).string());

    length = -1;
    EXPECT_EQ(NOERROR, sb->GetLength(length));
    EXPECT_EQ(1, length);
}

TEST(StringBufferTest, ALengthUnderNothingIsRefusedAndChangesNothing)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append(String("中")));

    EXPECT_TRUE(FAILED(sb->SetLength(-1)));
    EXPECT_TRUE(FAILED(sb->SetLength(INT_MIN)));
    EXPECT_STREQ("中", TextOf(sb).string());
}

TEST(StringBufferTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuffer, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CStringBuffer", name.string());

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
        if (strcmp(interfaceName.string(), "IStringBuffer") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}

/* ------------------------------------------------------------------------
 * Ask it all the way down: the same series of operations is given to Java's
 * StringBuilder and to CStringBuffer here, and the answer at every step must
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
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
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
            sb = NewStringBuffer();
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

TEST(StringBufferTest, WhatJavaAnswersForEachSeriesOfAsks)
{
    Integer lines = (Integer)(sizeof(WHAT_JAVA_ANSWERS) / sizeof(WHAT_JAVA_ANSWERS[0]));
    ASSERT_GT(lines, 50);

    for (Integer i = 0; i < lines; i++) {
        String got = RunOneSeries(WHAT_JAVA_ANSWERS[i][0]);
        EXPECT_STREQ(WHAT_JAVA_ANSWERS[i][1], got.string())
                << "for the series " << WHAT_JAVA_ANSWERS[i][0];
    }
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//--------------------------------------------------------------------------
// The same bookkeeping the builder was found to get wrong (round 66): a
// StringBuffer is an AbstractStringBuilder behind a lock, so it went the
// same way. The expectations are what Java answers for the same calls.
//--------------------------------------------------------------------------

static Array<Char> BufCharsOf(
    /* [in] */ std::initializer_list<Char> chars)
{
    Array<Char> array((Integer)chars.size());
    Integer i = 0;
    for (Char c : chars) {
        array[i++] = c;
    }
    return array;
}

static void BufExpectChars(
    /* [in] */ IStringBuffer* sb,
    /* [in] */ const Array<Char>& expected)
{
    Integer length = -1;
    ASSERT_EQ(NOERROR, sb->GetLength(length));
    ASSERT_EQ((Integer)expected.GetLength(), length);

    for (Integer i = 0;  i < expected.GetLength();  i++) {
        Char c = (Char)0xFFFF;
        ASSERT_EQ(NOERROR, sb->GetCharAt(i, c)) << "index " << i;
        EXPECT_EQ((Integer)expected[i], (Integer)c) << "index " << i;
    }
}

TEST(StringBufferTest, ASetCharacterLeavesTheTextAroundItWhole)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append((Char)'a'));
    ASSERT_EQ(NOERROR, sb->Append((Char)0x4E2D));
    ASSERT_EQ(NOERROR, sb->Append((Char)'b'));

    EXPECT_EQ(NOERROR, sb->SetCharAt(0, (Char)0x4E2D));
    BufExpectChars(sb, BufCharsOf({ (Char)0x4E2D, (Char)0x4E2D, (Char)'b' }));
    EXPECT_EQ(NOERROR, sb->Append((Char)'z'));
    BufExpectChars(sb, BufCharsOf({ (Char)0x4E2D, (Char)0x4E2D, (Char)'b', (Char)'z' }));
}

TEST(StringBufferTest, PuttingInAStringThatIsNotTherePutsInWhatItStandsFor)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append((Char)'a'));
    ASSERT_EQ(NOERROR, sb->Append((Char)'b'));

    String nothing;
    ASSERT_TRUE(nothing.IsNull());
    EXPECT_EQ(NOERROR, sb->Insert(0, nothing));
    BufExpectChars(sb, BufCharsOf({ (Char)'n', (Char)'u', (Char)'l', (Char)'l',
                                    (Char)'a', (Char)'b' }));
}

TEST(StringBufferTest, NULsTheTextGrewByAreCharactersOfIt)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append((Char)'a'));
    ASSERT_EQ(NOERROR, sb->Append((Char)'b'));
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)0 }));

    ASSERT_EQ(NOERROR, sb->Insert(3, String("X")));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)'X', (Char)0 }));

    /* "ab\0X\0" shortened to four characters is "ab\0X". */
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)'X' }));

    ASSERT_EQ(NOERROR, sb->Replace(2, 3, String("X")));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)'X', (Char)'X' }));

    ASSERT_EQ(NOERROR, sb->DeleteCharAt(2));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)'X' }));

    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->DeleteCharAt(3));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)'X' }));
}

//---- B222: append(Object) must let an object's refusal out -----------------
//
// java's StringBuilder.append(Object) asks String.valueOf(obj), which asks
// obj.toString(); an answer that is refused there is thrown out of append.
// CStringBuffer::Append(IInterface*) asked Object::ToString(obj) instead,
// a static helper that answers with a String and cannot carry a refusal,
// so the refusal was swallowed and an ordinary text was appended.

namespace {

class RefusingToString222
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

COMO_INTERFACE_IMPL_2(RefusingToString222, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(StringBufferTest, WhatAnObjectRefusesToSayComesOutOfAppend)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    AutoPtr<IInterface> object = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingToString222()));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            sb->Append(object.Get()));
}

TEST(StringBufferTest, AnOrdinaryTextIsStillAppendedAfterTheFix)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    EXPECT_EQ(NOERROR, sb->Append(String("abc")));
    EXPECT_EQ(NOERROR, sb->Append((Char)'d'));
    String text;
    EXPECT_EQ(NOERROR, sb->ToString(text));
    EXPECT_STREQ("abcd", text.string());
}
