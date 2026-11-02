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
//
// ported from harmony's FileWriterTest and FileReaderTest: what a writer over a
// file writes stands in the file, and what a reader over a file reads is what
// stands there.
//=========================================================================

#include <gtest/gtest.h>
#include <cstdio>
#include <string>
#include <unistd.h>
#include "como.io.CFile.h"
#include "como.io.CFileInputStream.h"
#include "como.io.CFileReader.h"
#include "como.io.CFileWriter.h"
#include "como.io.CFile.h"
#include "como.io.IFile.h"
#include "como.io.IInputStream.h"
#include "como.io.IReader.h"
#include "como.io.IWriter.h"
#include <comoobj.h>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Byte;
using como::Char;
using como::IInterface;
using como::Integer;
using como::String;
using como::io::CFileInputStream;
using como::io::CFileReader;
using como::io::CFileWriter;
using como::io::CFile;
using como::io::IFile;
using como::io::IID_IFile;
using como::io::IID_IInputStream;
using como::io::IID_IReader;
using como::io::IID_IWriter;
using como::io::IInputStream;
using como::io::IReader;
using como::io::IWriter;
using como::io::E_FILE_NOT_FOUND_EXCEPTION;

namespace {

/** A file of its own for a case. */
String APathFor(
    /* [in] */ const char* name)
{
    std::string path = "/tmp/como_fts_";
    path += std::to_string((long)getpid());
    path += "_";
    path += name;
    return String(path.c_str());
}

/** What stands in the file at the path given, read as bytes. */
String BytesOf(
    /* [in] */ const String& path)
{
    AutoPtr<IInputStream> in;
    if (FAILED(CFileInputStream::New(path, IID_IInputStream, (IInterface**)&in))) {
        return String("");
    }
    std::string all;
    Integer one = 0;
    while (SUCCEEDED(in->Read(one)) && one >= 0) {
        all += (char)(one & 0xFF);
    }
    in->Close();
    return String(all.c_str());
}

/** Puts the text given in the file at the path given, by hand. */
void PutText(
    /* [in] */ const String& path,
    /* [in] */ const char* text)
{
    FILE* one = fopen(path.string(), "wb");
    ASSERT_TRUE(one != nullptr);
    fputs(text, one);
    fclose(one);
}

/** Reads the whole of a reader as a text. */
String ReadAll(
    /* [in] */ IReader* reader)
{
    std::string all;
    Integer one = 0;
    while (true) {
        ECode ec = reader->Read(one);
        EXPECT_EQ(NOERROR, ec);
        if (one < 0) {
            break;
        }
        all += (char)(one & 0xFF);
    }
    return String(all.c_str());
}

}  // namespace

//-------------------------------------------------------------------------
// What a writer over a file writes.
//-------------------------------------------------------------------------

TEST(FileWriterTest, WhatIsWrittenIsInTheFile)
{
    String path = APathFor("write");
    AutoPtr<IWriter> writer;
    ASSERT_EQ(NOERROR, CFileWriter::New(path, IID_IWriter, (IInterface**)&writer));
    ASSERT_TRUE(writer != nullptr);

    // What is written goes through the default charset into the bytes of the
    // file; ASCII text stands in it as itself.
    ASSERT_EQ(NOERROR, writer->Write(String("hello")));
    ASSERT_EQ(NOERROR, writer->Write((Integer)U'!'));
    ASSERT_EQ(NOERROR, writer->Flush());

    // What was flushed stands in the file already.
    EXPECT_STREQ("hello!", BytesOf(path).string());

    ASSERT_EQ(NOERROR, writer->Close());
    EXPECT_STREQ("hello!", BytesOf(path).string());
    unlink(path.string());
}

TEST(FileWriterTest, WhatIsWrittenAfterIsKeptOnlyWhenAppending)
{
    String path = APathFor("append");
    {
        AutoPtr<IWriter> first;
        ASSERT_EQ(NOERROR, CFileWriter::New(path, IID_IWriter, (IInterface**)&first));
        ASSERT_EQ(NOERROR, first->Write(String("ab")));
        ASSERT_EQ(NOERROR, first->Close());
    }
    EXPECT_STREQ("ab", BytesOf(path).string());

    // What is opened to append writes after what stands there.
    {
        AutoPtr<IWriter> after;
        ASSERT_EQ(NOERROR, CFileWriter::New(path, true, IID_IWriter, (IInterface**)&after));
        ASSERT_EQ(NOERROR, after->Write(String("cd")));
        ASSERT_EQ(NOERROR, after->Close());
    }
    EXPECT_STREQ("abcd", BytesOf(path).string());

    // What is opened to write cuts away what stands there, which is what java
    // does with a writer that is not asked to append.
    {
        AutoPtr<IWriter> over;
        ASSERT_EQ(NOERROR, CFileWriter::New(path, IID_IWriter, (IInterface**)&over));
        ASSERT_EQ(NOERROR, over->Write(String("xy")));
        ASSERT_EQ(NOERROR, over->Close());
    }
    EXPECT_STREQ("xy", BytesOf(path).string());
    unlink(path.string());
}

TEST(FileWriterTest, WhatIsWrittenOverFileIsInTheFile)
{
    String path = APathFor("overfile");
    AutoPtr<IFile> file;
    ASSERT_EQ(NOERROR, CFile::New(path, IID_IFile, (IInterface**)&file));
    ASSERT_TRUE(file != nullptr);

    // The file object is a way in as well, and appending works through it.
    {
        AutoPtr<IWriter> writer;
        ASSERT_EQ(NOERROR, CFileWriter::New(file.Get(), IID_IWriter, (IInterface**)&writer));
        ASSERT_EQ(NOERROR, writer->Write(String("one")));
        ASSERT_EQ(NOERROR, writer->Close());
    }
    EXPECT_STREQ("one", BytesOf(path).string());
    {
        AutoPtr<IWriter> writer;
        ASSERT_EQ(NOERROR, CFileWriter::New(file.Get(), true, IID_IWriter, (IInterface**)&writer));
        ASSERT_EQ(NOERROR, writer->Write(String("two")));
        ASSERT_EQ(NOERROR, writer->Close());
    }
    EXPECT_STREQ("onetwo", BytesOf(path).string());
    unlink(path.string());
}

//-------------------------------------------------------------------------
// What a reader over a file reads.
//-------------------------------------------------------------------------

TEST(FileReaderTest, WhatStandsInTheFileIsRead)
{
    String path = APathFor("read");
    PutText(path, "hello\nworld");

    AutoPtr<IReader> reader;
    ASSERT_EQ(NOERROR, CFileReader::New(path, IID_IReader, (IInterface**)&reader));
    ASSERT_TRUE(reader != nullptr);

    // What stands in the file is what is read, to the end and no further.
    EXPECT_STREQ("hello\nworld", ReadAll(reader.Get()).string());
    Integer one = 0;
    ASSERT_EQ(NOERROR, reader->Read(one));
    EXPECT_EQ(-1, one);
    ASSERT_EQ(NOERROR, reader->Close());
    unlink(path.string());
}

TEST(FileReaderTest, WhatIsReadOverFileIsRead)
{
    String path = APathFor("readfile");
    PutText(path, "text");
    AutoPtr<IFile> file;
    ASSERT_EQ(NOERROR, CFile::New(path, IID_IFile, (IInterface**)&file));

    AutoPtr<IReader> reader;
    ASSERT_EQ(NOERROR, CFileReader::New(file.Get(), IID_IReader, (IInterface**)&reader));
    ASSERT_TRUE(reader != nullptr);
    EXPECT_STREQ("text", ReadAll(reader.Get()).string());
    ASSERT_EQ(NOERROR, reader->Close());
    unlink(path.string());
}

TEST(FileReaderTest, WhatIsNotThereIsNotAReader)
{
    String path = APathFor("nothing_here");
    AutoPtr<IReader> reader;
    // What stands nowhere is not a reader, and what is said of it says which
    // way it failed.
    EXPECT_EQ(E_FILE_NOT_FOUND_EXCEPTION,
            CFileReader::New(path, IID_IReader, (IInterface**)&reader));
    EXPECT_TRUE(reader == nullptr);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
