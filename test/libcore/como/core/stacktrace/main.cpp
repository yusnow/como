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

#include "como.core.CStackTrace.h"
#include "como.core.IStackTrace.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

static AutoPtr<IStackTrace> NewStackTrace()
{
    AutoPtr<IStackTrace> trace;
    ECode ec = CStackTrace::New(IID_IStackTrace, (IInterface**)&trace);
    EXPECT_EQ(NOERROR, ec);
    return trace;
}

/**
 * CStackTrace is created through the factory the code generator emits
 * for the coclass.
 */
TEST(StackTraceTest, TestIsRegisteredAsStackTrace)
{
    AutoPtr<IStackTrace> trace = NewStackTrace();
    ASSERT_NE(nullptr, trace.Get());
}

/**
 * The stack of the calling thread is filled in when the coclass is
 * asked for it, and asking twice is not an error.
 */
TEST(StackTraceTest, TestFillInStackTrace)
{
    AutoPtr<IStackTrace> trace = NewStackTrace();
    ASSERT_NE(nullptr, trace.Get());

    EXPECT_EQ(NOERROR, trace->FillInStackTrace());
    EXPECT_EQ(NOERROR, trace->FillInStackTrace());
}

/**
 * A stack can be printed, whatever it holds: it is what a client does
 * when it has to tell a user where an error came from.
 */
TEST(StackTraceTest, TestPrintStackTrace)
{
    AutoPtr<IStackTrace> trace = NewStackTrace();
    ASSERT_NE(nullptr, trace.Get());

    EXPECT_EQ(NOERROR, trace->FillInStackTrace());
    EXPECT_EQ(NOERROR, trace->PrintStackTrace());

    // a stack that has been printed is still a stack
    EXPECT_EQ(NOERROR, trace->FillInStackTrace());
    EXPECT_EQ(NOERROR, trace->PrintStackTrace());
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(StackTraceTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStackTrace, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CStackTrace", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    IInterface* object = nullptr;
    EXPECT_EQ(NOERROR, metaCoclass->CreateObject(IID_IStackTrace, &object));
    ASSERT_NE(nullptr, object);
    EXPECT_NE(nullptr, IStackTrace::Probe(object));
    object->Release();
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
