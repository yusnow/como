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

#include "como.core.CStackTraceElement.h"
#include "como.core.IStackTraceElement.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CStackTraceElement;
using como::core::IID_IStackTraceElement;
using como::core::IStackTraceElement;

TEST(StackTraceElementTest, TestToStringWithSymbol)
{
    AutoPtr<IStackTraceElement> element;
    ECode ec = CStackTraceElement::New(0, (HANDLE)0x1234, String("./lib/libfoo.so"),
            String("foo"), (HANDLE)0x10, (HANDLE)0x0,
            IID_IStackTraceElement, (IInterface**)&element);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(element != nullptr);

    String desc;
    EXPECT_EQ(NOERROR, element->ToString(desc));
    EXPECT_STREQ("#00  pc 0000000000001234  ./lib/libfoo.so (foo+16)\n",
            desc.string());
}

TEST(StackTraceElementTest, TestToStringWithoutSymbol)
{
    AutoPtr<IStackTraceElement> element;
    ECode ec = CStackTraceElement::New(1, (HANDLE)0x5678, String("./lib/libbar.so"),
            String(), (HANDLE)0x0, (HANDLE)0x0,
            IID_IStackTraceElement, (IInterface**)&element);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(element != nullptr);

    String desc;
    EXPECT_EQ(NOERROR, element->ToString(desc));
    EXPECT_STREQ("#01  pc 0000000000005678  ./lib/libbar.so\n", desc.string());
}

TEST(StackTraceElementTest, TestToStringKeepsFrameNumberAndOffset)
{
    AutoPtr<IStackTraceElement> element;
    ECode ec = CStackTraceElement::New(12, (HANDLE)0xdeadbeef, String("./lib/libbaz.so"),
            String("baz"), (HANDLE)0x2a, (HANDLE)0x0,
            IID_IStackTraceElement, (IInterface**)&element);
    EXPECT_EQ(NOERROR, ec);

    String desc;
    EXPECT_EQ(NOERROR, element->ToString(desc));
    EXPECT_STREQ("#12  pc 00000000deadbeef  ./lib/libbaz.so (baz+42)\n",
            desc.string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
