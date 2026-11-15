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

#include "como.util.CStdString.h"
#include "como.util.CStringTokenizer.h"
#include "como.util.IStdString.h"
#include "como.util.IStringTokenizer.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <string>

using namespace como;
using como::util::CStdString;
using como::util::CStringTokenizer;
using como::util::IStdString;
using como::util::IID_IStdString;
using como::util::IStringTokenizer;
using como::util::IID_IStringTokenizer;

static AutoPtr<IStdString> CreateStdString(
    /* [in] */ const String& str)
{
    AutoPtr<IStdString> obj;
    ECode ec = CStdString::New(str, IID_IStdString, (IInterface**)&obj);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(obj != nullptr);
    return obj;
}

TEST(StdStringTest, ConstructorAndGetTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(5, length);

    Char c;
    str->GetCharAt(0, c);
    EXPECT_EQ('h', c);
    str->GetCharAt(2, c);
    EXPECT_EQ('l', c);
    str->GetCharAt(4, c);
    EXPECT_EQ('o', c);

    String out;
    str->ToString(out);
    EXPECT_STREQ("hello", out.string());
}

TEST(StdStringTest, ConstructorWithEmptyStringTest)
{
    AutoPtr<IStdString> str = CreateStdString(String(""));

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(0, length);
}

TEST(StdStringTest, GetCharAtIndexOutOfBoundsTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    Char c;
    ECode ec = str->GetCharAt(-1, c);
    EXPECT_EQ(core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = str->GetCharAt(5, c);
    EXPECT_EQ(core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdStringTest, GetStdStringTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    HANDLE handle;
    ECode ec = str->GetStdString(handle);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(handle != 0);

    std::string* ps = reinterpret_cast<std::string*>(handle);
    EXPECT_STREQ("hello", ps->c_str());
}

TEST(StdStringTest, SetStdStringTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    std::string s = "world";
    ECode ec = str->SetStdString(reinterpret_cast<HANDLE>(&s));
    EXPECT_EQ(NOERROR, ec);

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(5, length);

    String out;
    str->ToString(out);
    EXPECT_STREQ("world", out.string());
}

TEST(StdStringTest, SetStdStringNullHandleTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    ECode ec = str->SetStdString(0);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(5, length);
}

TEST(StdStringTest, AppendTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    std::string s = ", world!";
    ECode ec = str->Append(reinterpret_cast<HANDLE>(&s));
    EXPECT_EQ(NOERROR, ec);

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(13, length);

    HANDLE handle;
    str->GetStdString(handle);
    ASSERT_TRUE(handle != 0);
    EXPECT_STREQ("hello, world!", reinterpret_cast<std::string*>(handle)->c_str());

    String out;
    str->ToString(out);
    EXPECT_STREQ("hello, world!", out.string());
}

TEST(StdStringTest, AppendNullHandleTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    ECode ec = str->Append(0);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(5, length);
}

TEST(StdStringTest, CompareToEqualTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));
    AutoPtr<IStdString> same = CreateStdString(String("hello"));

    Integer result;
    ECode ec = str->CompareTo(same.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(0, result);

    // compare with itself
    ec = str->CompareTo(str.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(0, result);
}

TEST(StdStringTest, CompareToGreaterAndLessTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));
    AutoPtr<IStdString> greater = CreateStdString(String("zzz"));
    AutoPtr<IStdString> smaller = CreateStdString(String("abc"));

    Integer result;
    str->CompareTo(greater.Get(), result);
    EXPECT_LT(result, 0);

    str->CompareTo(smaller.Get(), result);
    EXPECT_GT(result, 0);

    greater->CompareTo(smaller.Get(), result);
    EXPECT_GT(result, 0);

    smaller->CompareTo(greater.Get(), result);
    EXPECT_LT(result, 0);
}

TEST(StdStringTest, CompareToNullTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    Integer result;
    ECode ec = str->CompareTo(nullptr, result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(-1, result);
}

TEST(StdStringTest, CompareToNonStdStringObjectTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    // an object that does not implement IStdString
    AutoPtr<IStringTokenizer> tokenizer;
    CStringTokenizer::New(String("a,b,c"), String(","),
            IID_IStringTokenizer, (IInterface**)&tokenizer);
    ASSERT_TRUE(tokenizer != nullptr);

    Integer result;
    ECode ec = str->CompareTo(tokenizer.Get(), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(-1, result);
}

TEST(StdStringTest, ToStringTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    String out;
    str->ToString(out);
    EXPECT_STREQ("hello", out.string());

    std::string s = "hello world";
    str->SetStdString(reinterpret_cast<HANDLE>(&s));
    str->ToString(out);
    EXPECT_STREQ("hello world", out.string());
}

TEST(StdStringTest, SetStringTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    ECode ec = str->SetString(String("world"));
    EXPECT_EQ(NOERROR, ec);

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(5, length);

    String out;
    str->ToString(out);
    EXPECT_STREQ("world", out.string());
}

TEST(StdStringTest, SetStringNullTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    ECode ec = str->SetString(String(nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    String out;
    str->ToString(out);
    EXPECT_STREQ("hello", out.string());
}

TEST(StdStringTest, AppendStringTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    ECode ec = str->Append(String(", world!"));
    EXPECT_EQ(NOERROR, ec);

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(13, length);

    String out;
    str->ToString(out);
    EXPECT_STREQ("hello, world!", out.string());
}

TEST(StdStringTest, AppendStringNullTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello"));

    ECode ec = str->Append(String(nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    Integer length;
    str->GetLength(length);
    EXPECT_EQ(5, length);
}

TEST(StdStringTest, GetCharCodeAtTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("abc"));

    Integer code;
    ECode ec = str->GetCharCodeAt(0, code);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ('a', code);

    str->GetCharCodeAt(2, code);
    EXPECT_EQ('c', code);

    ec = str->GetCharCodeAt(-1, code);
    EXPECT_EQ(core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);

    ec = str->GetCharCodeAt(3, code);
    EXPECT_EQ(core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, ec);
}

TEST(StdStringTest, IndexOfTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello world"));

    Integer index;
    ECode ec = str->IndexOf(String("world"), index);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(6, index);

    ec = str->IndexOf(String("o"), index);
    EXPECT_EQ(4, index);

    ec = str->IndexOf(String("xyz"), index);
    EXPECT_EQ(-1, index);

    ec = str->IndexOf(String(nullptr), index);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdStringTest, LastIndexOfTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello world hello"));

    Integer index;
    ECode ec = str->LastIndexOf(String("hello"), index);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(12, index);

    ec = str->LastIndexOf(String("o"), index);
    EXPECT_EQ(16, index);

    ec = str->LastIndexOf(String("xyz"), index);
    EXPECT_EQ(-1, index);

    ec = str->LastIndexOf(String(nullptr), index);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdStringTest, StartsWithTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello world"));

    Boolean result;
    ECode ec = str->StartsWith(String("hello"), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(result);

    ec = str->StartsWith(String("world"), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_FALSE(result);

    ec = str->StartsWith(String(""), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(result);

    ec = str->StartsWith(String(nullptr), result);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdStringTest, EndsWithTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello world"));

    Boolean result;
    ECode ec = str->EndsWith(String("world"), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(result);

    ec = str->EndsWith(String("hello"), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_FALSE(result);

    ec = str->EndsWith(String(""), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(result);

    ec = str->EndsWith(String(nullptr), result);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdStringTest, ContainsTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello world"));

    Boolean result;
    ECode ec = str->Contains(String("world"), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(result);

    ec = str->Contains(String("xyz"), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_FALSE(result);

    ec = str->Contains(String(""), result);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(result);

    ec = str->Contains(String(nullptr), result);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdStringTest, SubstringTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello world"));

    String out;
    ECode ec = str->Substring(0, 5, out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hello", out.string());

    ec = str->Substring(6, 11, out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("world", out.string());

    /**
     * A window that lies outside, or that was given the other way round, is
     * clamped and turned round, which is what the script answers — the CDL
     * says this corresponds to String.prototype.substring (B326). The three
     * answers were refusals before; they were changed together with the
     * implementation, on purpose.
     */
    ec = str->Substring(-1, 5, out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hello", out.string());

    ec = str->Substring(3, 2, out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("l", out.string());

    ec = str->Substring(0, 100, out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hello world", out.string());
}

TEST(StdStringTest, ToLowerCaseTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("HeLLo WorLD"));

    String out;
    ECode ec = str->ToLowerCase(out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hello world", out.string());
}

TEST(StdStringTest, ToUpperCaseTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("HeLLo WorLD"));

    String out;
    ECode ec = str->ToUpperCase(out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("HELLO WORLD", out.string());
}

TEST(StdStringTest, TrimTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("  hello world  "));

    String out;
    ECode ec = str->Trim(out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hello world", out.string());
}

TEST(StdStringTest, TrimStartTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("  \t\nhello"));

    String out;
    ECode ec = str->TrimStart(out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hello", out.string());
}

TEST(StdStringTest, TrimEndTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello \t\n "));

    String out;
    ECode ec = str->TrimEnd(out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hello", out.string());
}

TEST(StdStringTest, RepeatTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("ab"));

    String out;
    ECode ec = str->Repeat(3, out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("ababab", out.string());

    ec = str->Repeat(0, out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("", out.string());

    ec = str->Repeat(-1, out);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
}

TEST(StdStringTest, ReplaceTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("hello world hello"));

    String out;
    ECode ec = str->Replace(String("hello"), String("hi"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hi world hi", out.string());

    ec = str->Replace(String("xyz"), String("abc"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("hello world hello", out.string());

    ec = str->Replace(String(nullptr), String("abc"), out);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    ec = str->Replace(String("hello"), String(nullptr), out);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    // An empty target puts the replacement between every character and at both
    // ends, which is what the script answers (B326).
    ec = str->Replace(String(""), String("_"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("_h_e_l_l_o_ _w_o_r_l_d_ _h_e_l_l_o_", out.string());
}

TEST(StdStringTest, PadStartTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("5"));

    String out;
    ECode ec = str->PadStart(3, String("0"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("005", out.string());

    ec = str->PadStart(3, String("ab"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("ab5", out.string());

    // already long enough
    ec = str->PadStart(1, String("0"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("5", out.string());

    ec = str->PadStart(3, String(nullptr), out);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    // Nothing to pad with: the string as it stands, which is what the script
    // answers (B326).
    ec = str->PadStart(3, String(""), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("5", out.string());
}

TEST(StdStringTest, PadEndTest)
{
    AutoPtr<IStdString> str = CreateStdString(String("5"));

    String out;
    ECode ec = str->PadEnd(3, String("0"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("500", out.string());

    ec = str->PadEnd(3, String("ab"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("5ab", out.string());

    // already long enough
    ec = str->PadEnd(1, String("0"), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("5", out.string());

    ec = str->PadEnd(3, String(nullptr), out);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);

    // Nothing to pad with: the string as it stands (B326).
    ec = str->PadEnd(3, String(""), out);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_STREQ("5", out.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//---- the calls a script makes, answered by node first --------------------
//
// IStdString's contract says its reading and writing marks are the ones "the
// text type of the script language" offers, and names the JavaScript method
// each corresponds to. The answers below are node 18's over the same calls
// (probe /home/xilong/hd8t/tmp/jprobe/stdstr/s.js).
//
// Three questions are NOT asked here and are recorded as B326 instead:
//   substring with a negative, swapped or past-the-end window
//       script: clamps and swaps          this tree: refuses
//   replace with an empty target
//       script: "-a-b-c-" for "abc"       this tree: refuses
//   padStart/padEnd with an empty pad
//       script: the string as it stands   this tree: refuses
// Whether the contract or the code should give way there is a decision rather
// than a measurement, so nothing is decided here.

TEST(StdStringTest, WhatTheScriptLanguageAnswersForTheSameCalls)
{
    std::vector<String> said;
    auto say = [&said](const String& line) { said.push_back(line); };

    AutoPtr<IStdString> abc = CreateStdString(String("abc"));
    AutoPtr<IStdString> abcdef = CreateStdString(String("abcdef"));
    AutoPtr<IStdString> commas = CreateStdString(String("a,b,,c"));
    AutoPtr<IStdString> spaces = CreateStdString(String("  x  "));
    AutoPtr<IStdString> mixed = CreateStdString(String("\t\nx\r "));
    AutoPtr<IStdString> cases = CreateStdString(String("aBc"));
    AutoPtr<IStdString> ab = CreateStdString(String("ab"));
    AutoPtr<IStdString> hello = CreateStdString(String("hello world hello"));

    Integer number = -1;
    Boolean flag = false;
    Char one = 0;
    String text;

    ASSERT_EQ(NOERROR, abc->GetLength(number));
    say(String::Format("len=%d", number));

    ASSERT_EQ(NOERROR, commas->IndexOf(String(","), number));
    say(String::Format("indexOf=%d", number));
    ASSERT_EQ(NOERROR, commas->LastIndexOf(String(","), number));
    say(String::Format("lastIndexOf=%d", number));
    ASSERT_EQ(NOERROR, abc->IndexOf(String("x"), number));
    say(String::Format("indexOfMissing=%d", number));

    ASSERT_EQ(NOERROR, abcdef->Substring(1, 3, text));
    say(String::Format("sub13=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abcdef->Substring(4, 4, text));
    say(String::Format("sub44=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abcdef->Substring(0, 6, text));
    say(String::Format("sub06=[%s]", text.string()));

    ASSERT_EQ(NOERROR, ab->Repeat(0, text));
    say(String::Format("repeat0=[%s]", text.string()));
    ASSERT_EQ(NOERROR, ab->Repeat(3, text));
    say(String::Format("repeat3=[%s]", text.string()));

    ASSERT_EQ(NOERROR, commas->Replace(String(","), String("-"), text));
    say(String::Format("replace=[%s]", text.string()));
    ASSERT_EQ(NOERROR, hello->Replace(String("hello"), String("hi"), text));
    say(String::Format("replace2=[%s]", text.string()));

    ASSERT_EQ(NOERROR, abc->PadStart(5, String("0"), text));
    say(String::Format("padStart=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abc->PadStart(2, String("0"), text));
    say(String::Format("padStartShort=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abc->PadStart(6, String("xy"), text));
    say(String::Format("padStartRepeat=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abc->PadEnd(5, String("0"), text));
    say(String::Format("padEnd=[%s]", text.string()));

    ASSERT_EQ(NOERROR, spaces->Trim(text));
    say(String::Format("trim=[%s]", text.string()));
    ASSERT_EQ(NOERROR, mixed->Trim(text));
    say(String::Format("trimMixed=[%s]", text.string()));
    ASSERT_EQ(NOERROR, spaces->TrimStart(text));
    say(String::Format("trimStart=[%s]", text.string()));
    ASSERT_EQ(NOERROR, spaces->TrimEnd(text));
    say(String::Format("trimEnd=[%s]", text.string()));

    ASSERT_EQ(NOERROR, cases->ToUpperCase(text));
    say(String::Format("upper=[%s]", text.string()));
    ASSERT_EQ(NOERROR, cases->ToLowerCase(text));
    say(String::Format("lower=[%s]", text.string()));

    ASSERT_EQ(NOERROR, abc->Contains(String(""), flag));
    say(String::Format("containsEmpty=%d", flag ? 1 : 0));
    ASSERT_EQ(NOERROR, abc->Contains(String("bc"), flag));
    say(String::Format("contains=%d", flag ? 1 : 0));

    ASSERT_EQ(NOERROR, abc->StartsWith(String(""), flag));
    say(String::Format("startsWithEmpty=%d", flag ? 1 : 0));
    ASSERT_EQ(NOERROR, abc->StartsWith(String("ab"), flag));
    say(String::Format("startsWith=%d", flag ? 1 : 0));
    ASSERT_EQ(NOERROR, abc->StartsWith(String("bc"), flag));
    say(String::Format("startsWithWrong=%d", flag ? 1 : 0));
    ASSERT_EQ(NOERROR, abc->EndsWith(String("bc"), flag));
    say(String::Format("endsWith=%d", flag ? 1 : 0));

    ASSERT_EQ(NOERROR, abc->GetCharAt(1, one));
    say(String::Format("charAt=%c", (char)one));
    ASSERT_EQ(NOERROR, abc->GetCharCodeAt(1, number));
    say(String::Format("charCodeAt=%d", number));

    // The three that were left out while the contract and the code disagreed
    // now answer what node answers (B326).
    ASSERT_EQ(NOERROR, abcdef->Substring(-2, 3, text));
    say(String::Format("subNeg=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abcdef->Substring(3, 1, text));
    say(String::Format("subSwapped=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abcdef->Substring(2, 99, text));
    say(String::Format("subPastEnd=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abc->Replace(String(""), String("-"), text));
    say(String::Format("replaceEmpty=[%s]", text.string()));
    ASSERT_EQ(NOERROR, abc->PadStart(5, String(""), text));
    say(String::Format("padEmpty=[%s]", text.string()));

    static const char* EXPECTED[] = {
        "len=3", "indexOf=1", "lastIndexOf=4", "indexOfMissing=-1",
        "sub13=[bc]", "sub44=[]", "sub06=[abcdef]",
        "repeat0=[]", "repeat3=[ababab]",
        "replace=[a-b--c]", "replace2=[hi world hi]",
        "padStart=[00abc]", "padStartShort=[abc]", "padStartRepeat=[xyxabc]",
        "padEnd=[abc00]",
        "trim=[x]", "trimMixed=[x]", "trimStart=[x  ]", "trimEnd=[  x]",
        "upper=[ABC]", "lower=[abc]",
        "containsEmpty=1", "contains=1",
        "startsWithEmpty=1", "startsWith=1", "startsWithWrong=0", "endsWith=1",
        "charAt=b", "charCodeAt=98",
        "subNeg=[abc]", "subSwapped=[bc]", "subPastEnd=[cdef]",
        "replaceEmpty=[-a-b-c-]", "padEmpty=[abc]",
    };
    ASSERT_EQ((size_t)(sizeof(EXPECTED) / sizeof(EXPECTED[0])), said.size());
    for (size_t i = 0; i < said.size(); i++) {
        EXPECT_STREQ(EXPECTED[i], said[i].string()) << "call " << (i + 1);
    }
}
