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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
