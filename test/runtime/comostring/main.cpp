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

#include <comosp.h>
#include <comoobj.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;

TEST(StringTest, TestStringReplace)
{
    String str1("tongji");
    String str2("::university::college");
    String str3("university::college::");
    String str4("tongji::university::college");

    EXPECT_STREQ("tongji", str1.Replace("::", ".").string());
    EXPECT_STREQ(".university.college", str2.Replace("::", ".").string());
    EXPECT_STREQ("university.college.", str3.Replace("::", ".").string());
    EXPECT_STREQ("tongji.university.college", str4.Replace("::", ".").string());
}

TEST(StringTest, TestReserve)
{
    String str("tongji");

    EXPECT_EQ(str.Reserve(4096), NOERROR);
    EXPECT_EQ(str.GetCapacity(), 4096);

    str += " university";
    EXPECT_EQ(str.GetCapacity(), 4096);
    EXPECT_EQ(str.GetByteLength(), strlen("tongji university"));
    EXPECT_STREQ("tongji university", str.string());
}

// LockBuffer() must not hand out a writable pointer to a SharedBuffer that is
// shared with other Strings (refs > 1). Otherwise operator+= writes through the
// shared buffer and silently corrupts the other owners.
TEST(StringTest, TestAppendCopyOnWrite)
{
    String a("hello");
    ASSERT_EQ(a.Reserve(64), NOERROR);      // private buffer with spare capacity
    String b(a);                            // now the buffer is shared (refs == 2)

    a += " world";                          // fits the spare capacity

    EXPECT_STREQ("hello world", a.string());
    EXPECT_STREQ("hello", b.string());      // b must not have been modified
    EXPECT_EQ(a.GetByteLength(), (Integer)strlen("hello world"));
    EXPECT_EQ(b.GetByteLength(), (Integer)strlen("hello"));
}

TEST(StringTest, TestAppendStringCopyOnWrite)
{
    String a("hello");
    ASSERT_EQ(a.Reserve(64), NOERROR);
    String b(a);

    String tail(" world");
    a += tail;                              // operator+=(const String&)

    EXPECT_STREQ("hello world", a.string());
    EXPECT_STREQ("hello", b.string());
    EXPECT_EQ(b.GetByteLength(), (Integer)strlen("hello"));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
