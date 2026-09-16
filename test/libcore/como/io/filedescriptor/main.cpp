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

#include "como.io.CFileDescriptor.h"
#include "como.io.IFileDescriptor.h"
#include <comosp.h>
#include <gtest/gtest.h>

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

using namespace como;
using como::io::CFileDescriptor;
using como::io::E_IO_SYNC_FAILED_EXCEPTION;
using como::io::IFileDescriptor;
using como::io::IID_IFileDescriptor;

static AutoPtr<IFileDescriptor> MakeDescriptor(
    Integer descriptor, Boolean withNumber = true)
{
    AutoPtr<IFileDescriptor> fdObj;
    ECode ec = withNumber
            ? CFileDescriptor::New(
                    descriptor, IID_IFileDescriptor, (IInterface**)&fdObj)
            : CFileDescriptor::New(IID_IFileDescriptor, (IInterface**)&fdObj);
    if (FAILED(ec)) {
        return nullptr;
    }
    return fdObj;
}

static AutoPtr<IFileDescriptor> MakeDescriptor()
{
    return MakeDescriptor(0, false);
}

static Integer NumberOf(IFileDescriptor* fdObj)
{
    Integer number = 0;
    EXPECT_TRUE(SUCCEEDED(fdObj->GetInt(number)));
    return number;
}

static Boolean IsValid(IFileDescriptor* fdObj)
{
    Boolean valid = false;
    EXPECT_TRUE(SUCCEEDED(fdObj->Valid(valid)));
    return valid;
}

static Boolean IsSocket(IFileDescriptor* fdObj)
{
    Boolean socket = false;
    EXPECT_TRUE(SUCCEEDED(fdObj->IsSocket(socket)));
    return socket;
}

/** The number of a temporary file that is removed again by the caller. */
static Integer OpenTempFileFd()
{
    char path[] = "/tmp/como_test_fd_XXXXXX";
    Integer fd = mkstemp(path);
    if (fd == -1) {
        return -1;
    }
    ::unlink(path);
    return fd;
}

TEST(FileDescriptorTest, DefaultConstructorNamesNoFile)
{
    AutoPtr<IFileDescriptor> fdObj = MakeDescriptor();
    ASSERT_TRUE(fdObj != nullptr);

    EXPECT_EQ(-1, NumberOf(fdObj));
    EXPECT_FALSE(IsValid(fdObj));
    EXPECT_FALSE(IsSocket(fdObj));
}

TEST(FileDescriptorTest, ConstructorKeepsTheNumberItIsGiven)
{
    AutoPtr<IFileDescriptor> fdObj = MakeDescriptor(7);
    ASSERT_TRUE(fdObj != nullptr);

    EXPECT_EQ(7, NumberOf(fdObj));
    EXPECT_TRUE(IsValid(fdObj));

    // The number is kept as it is, so a big one is not a valid file either,
    // but it is still the number the caller handed over.
    AutoPtr<IFileDescriptor> big = MakeDescriptor(4096);
    ASSERT_TRUE(big != nullptr);
    EXPECT_EQ(4096, NumberOf(big));
    EXPECT_TRUE(IsValid(big));
}

TEST(FileDescriptorTest, ANegativeNumberIsNotValid)
{
    AutoPtr<IFileDescriptor> fdObj = MakeDescriptor(-1);
    ASSERT_TRUE(fdObj != nullptr);

    EXPECT_EQ(-1, NumberOf(fdObj));
    EXPECT_FALSE(IsValid(fdObj));
}

TEST(FileDescriptorTest, SetIntChangesTheNumber)
{
    AutoPtr<IFileDescriptor> fdObj = MakeDescriptor();
    ASSERT_TRUE(fdObj != nullptr);

    ASSERT_TRUE(SUCCEEDED(fdObj->SetInt(11)));
    EXPECT_EQ(11, NumberOf(fdObj));
    EXPECT_TRUE(IsValid(fdObj));

    ASSERT_TRUE(SUCCEEDED(fdObj->SetInt(-1)));
    EXPECT_EQ(-1, NumberOf(fdObj));
    EXPECT_FALSE(IsValid(fdObj));
}

TEST(FileDescriptorTest, DescriptorsAreIndependent)
{
    AutoPtr<IFileDescriptor> first = MakeDescriptor(3);
    ASSERT_TRUE(first != nullptr);
    AutoPtr<IFileDescriptor> second = MakeDescriptor(4);
    ASSERT_TRUE(second != nullptr);

    ASSERT_TRUE(SUCCEEDED(first->SetInt(5)));
    EXPECT_EQ(4, NumberOf(second));
}

TEST(FileDescriptorTest, IsSocketAnswersNoForAFile)
{
    Integer fd = OpenTempFileFd();
    ASSERT_TRUE(fd != -1);

    AutoPtr<IFileDescriptor> fdObj = MakeDescriptor(fd);
    ASSERT_TRUE(fdObj != nullptr);
    EXPECT_FALSE(IsSocket(fdObj));

    ::close(fd);
}

TEST(FileDescriptorTest, IsSocketAnswersYesForASocket)
{
    Integer sock = ::socket(AF_INET, SOCK_STREAM, 0);
    ASSERT_TRUE(sock != -1);

    AutoPtr<IFileDescriptor> fdObj = MakeDescriptor(sock);
    ASSERT_TRUE(fdObj != nullptr);
    EXPECT_TRUE(IsSocket(fdObj));

    ::close(sock);
}

TEST(FileDescriptorTest, SyncWritesAFileThroughToTheDevice)
{
    Integer fd = OpenTempFileFd();
    ASSERT_TRUE(fd != -1);

    AutoPtr<IFileDescriptor> fdObj = MakeDescriptor(fd);
    ASSERT_TRUE(fdObj != nullptr);
    EXPECT_TRUE(SUCCEEDED(fdObj->Sync()));

    ::close(fd);
}

TEST(FileDescriptorTest, SyncFailsWhenTheNumberNamesNoFile)
{
    AutoPtr<IFileDescriptor> fdObj = MakeDescriptor();
    ASSERT_TRUE(fdObj != nullptr);

    EXPECT_EQ(E_IO_SYNC_FAILED_EXCEPTION, fdObj->Sync());
}

TEST(FileDescriptorTest, InterfaceExposesEveryAccessor)
{
    // IFileDescriptor is the only face of the class, so the whole surface is
    // walked through the interface the coclass answers with.
    Integer fd = OpenTempFileFd();
    ASSERT_TRUE(fd != -1);

    AutoPtr<IFileDescriptor> fdObj;
    ASSERT_TRUE(SUCCEEDED(CFileDescriptor::New(
            fd, IID_IFileDescriptor, (IInterface**)&fdObj)));
    ASSERT_TRUE(fdObj != nullptr);

    Integer number = -1;
    ASSERT_TRUE(SUCCEEDED(fdObj->GetInt(number)));
    EXPECT_EQ(fd, number);

    Boolean valid = false;
    ASSERT_TRUE(SUCCEEDED(fdObj->Valid(valid)));
    EXPECT_TRUE(valid);

    Boolean socket = false;
    ASSERT_TRUE(SUCCEEDED(fdObj->IsSocket(socket)));
    EXPECT_FALSE(socket);

    ASSERT_TRUE(SUCCEEDED(fdObj->Sync()));

    ASSERT_TRUE(SUCCEEDED(fdObj->SetInt(-1)));
    ASSERT_TRUE(SUCCEEDED(fdObj->GetInt(number)));
    EXPECT_EQ(-1, number);

    ::close(fd);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
