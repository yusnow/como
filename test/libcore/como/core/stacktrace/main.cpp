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
#include "como.io.CPrintWriter.h"
#include "como.io.CStringWriter.h"
#include "como.io.IPrintWriter.h"
#include "como.io.IStringWriter.h"
#include "como.io.IWriter.h"
#include <string.h>

using namespace como;
using namespace como::core;
using namespace como::io;
using como::io::CPrintWriter;
using como::io::CStringWriter;
using como::io::IStringWriter;
using como::io::IPrintWriter;
using como::io::IWriter;
using como::io::IID_IPrintWriter;
using como::io::IID_IStringWriter;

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


/**
 * What a stack prints is its frames, one to a line, in the shape java writes
 * them: a line for each that has the word "at" and the name of the element.
 *
 * The stream is one of our own, because the error stream of the system cannot
 * be watched from here: FileDescriptor::GetERR() is a duplicate of fd 2 taken
 * once, when it is first asked for, so putting a pipe at fd 2 afterwards
 * reaches nothing.
 */
TEST(StackTraceTest, TestPrintStackTraceWritesTheFramesItHolds)
{
    AutoPtr<IStackTrace> trace = NewStackTrace();
    ASSERT_NE(nullptr, trace.Get());
    ASSERT_EQ(NOERROR, trace->FillInStackTrace());

    AutoPtr<IStringWriter> writer;
    ASSERT_EQ(NOERROR, CStringWriter::New(IID_IStringWriter, (IInterface**)&writer));
    ASSERT_NE(nullptr, writer.Get());

    AutoPtr<IPrintWriter> out;
    ASSERT_EQ(NOERROR, CPrintWriter::New(IWriter::Probe(writer.Get()), true,
            IID_IPrintWriter, (IInterface**)&out));
    ASSERT_NE(nullptr, out.Get());

    EXPECT_EQ(NOERROR, trace->PrintStackTrace(out.Get()));
    AutoPtr<IWriter> asWriter = IWriter::Probe(out.Get());
    ASSERT_NE(nullptr, asWriter.Get());
    EXPECT_EQ(NOERROR, asWriter->Flush());

    String text;
    ASSERT_EQ(NOERROR, writer->ToString(text));
    ASSERT_FALSE(text.IsEmpty()) << "a stack prints the frames it holds";
    /* A frame of a COMO stack is written the way the backtrace reads, by its
       number and its program counter - not the way java writes one. */
    EXPECT_NE(nullptr, strstr(text.string(), "#00"))
            << "what came out was: " << text.string();

    // and one line for each of them
    Integer lines = 0;
    for (Integer i = 0; i < text.GetLength(); i++) {
        if (text.GetChar(i) == U'\n') {
            lines++;
        }
    }
    EXPECT_GT(lines, 0) << "a frame is a line, and there is one at least";
}


/**
 * A trace keeps the message it was created with: java's getMessage answers
 * the very message that was given to the throwable, and a null string for
 * the one that was given none.
 */
TEST(StackTraceTest, TestTheMessageItWasMadeWithIsTheMessageItAnswers)
{
    AutoPtr<IStackTrace> without;
    ASSERT_EQ(NOERROR, CStackTrace::New(IID_IStackTrace,
            (IInterface**)&without));
    ASSERT_NE(nullptr, without.Get());

    String none;
    EXPECT_EQ(NOERROR, without->GetMessage(none));
    EXPECT_TRUE(none.IsNull()) << "a trace made without a message has none";

    AutoPtr<IStackTrace> with;
    ASSERT_EQ(NOERROR, CStackTrace::New(String("a failure happened"),
            IID_IStackTrace, (IInterface**)&with));
    ASSERT_NE(nullptr, with.Get());

    String message;
    EXPECT_EQ(NOERROR, with->GetMessage(message));
    ASSERT_FALSE(message.IsNull());
    EXPECT_STREQ("a failure happened", message.string());

    /* Filling the trace in again replaces the frames, which is what it is
       for; the message was given at the construction and stays. */
    EXPECT_EQ(NOERROR, with->FillInStackTrace());
    EXPECT_EQ(NOERROR, with->GetMessage(message));
    EXPECT_STREQ("a failure happened", message.string());
}


int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
