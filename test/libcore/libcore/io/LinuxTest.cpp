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

/**
 * What the one place that reaches the system answers about files.
 *
 * Every other part of libcore builds its file handling on these calls, so what
 * they answer is what everything above them believes about the machine. Three
 * things are kept in view here.
 *
 * The first is that a refusal says why. These calls gather the reason the system
 * gave into the low byte of the code they answer, and the callers above them
 * repair what went wrong by reading that byte - a call that answers merely "it
 * failed" leaves them unable to tell a file that is not there from one they may
 * not reach. So every refusal here is asked for its reason, and not only for
 * being a refusal.
 *
 * The second is that a number that is answered whole is answered whole. A file
 * may stand further than two gigabytes from its beginning, and an offset is a
 * sixty-four bit number on this machine: a call that answers it in a narrower
 * one hands back an offset that is not where the file stands.
 *
 * The third is that what a call is told to fill in is what it fills in. A call
 * that names the descriptor the caller wants back has to put it in the place
 * the caller named, and not in some copy of the pointer to that place, which
 * nobody ever reads again.
 *
 * Everything a case makes lives in a place of its own under /tmp, made and
 * taken away by the case itself, so that a failing expectation leaves nothing
 * behind for the next one.
 */
#include "jing.system.IStructStat.h"
#include "libcore/io/Linux.h"
#include "libcore.io.IOs.h"
#include "como.io.IFileDescriptor.h"
#include <comotypes.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <gtest/gtest.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstdlib>
#include <cstring>

using como::Array;
using como::AutoPtr;
using como::Boolean;
using como::Byte;
using como::ECode;
using como::HANDLE;
using como::Integer;
using como::Long;
using como::String;
using como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::IFileDescriptor;
using jing::system::IStructStat;
using libcore::io::IOs;
using libcore::io::Linux;

namespace {

/** The flags of open(2) and the places of lseek(2), so a case says what it means. */
constexpr Integer OPEN_FOR_READING = 0;                          // O_RDONLY
constexpr Integer OPEN_FOR_READING_AND_WRITING = 2;              // O_RDWR
constexpr Integer OPEN_FOR_THE_SAME_AFTER_MAKING_IT_EMPTY = 0x242;  // O_RDWR|O_CREAT|O_TRUNC
constexpr Integer AT_THE_START = 0;                              // SEEK_SET
constexpr Integer FROM_WHERE_IT_STANDS = 1;                      // SEEK_CUR
constexpr Integer AT_THE_END = 2;                                // SEEK_END

/** The modes of access(2). */
constexpr Integer IT_BEING_THERE = 0;                            // F_OK
constexpr Integer READING_IT = 4;                                // R_OK

/** The arguments of mmap(2) and msync(2). */
constexpr Integer MAY_BE_READ = 1;                               // PROT_READ
constexpr Integer SHARED_WITH_WHOEVER_ELSE_MAPS_IT = 1;          // MAP_SHARED
constexpr Integer WAIT_UNTIL_IT_IS_WRITTEN = 4;                  // MS_SYNC

/** The kinds a mode says a name is. */
constexpr Integer KIND_OF_FILE = 0xF000;                         // S_IFMT
constexpr Integer A_REGULAR_FILE = 0x8000;                       // S_IFREG
constexpr Integer A_DIRECTORY = 0x4000;                          // S_IFDIR
constexpr Integer A_LINK = 0xA000;                               // S_IFLNK

/** The mode of a directory that is its owner's alone, as chmod counts it. */
constexpr Integer ITS_OWNER_ALONE = 0700;

/**
 * A number to duplicate a descriptor onto. It is far above anything this
 * process holds, so that what is duplicated onto it is nothing that anybody was
 * already using.
 */
constexpr Integer A_NUMBER_NOBODY_ELSE_USES = 200;

/** How far past the beginning of a file a case reaches, and how it is counted. */
constexpr Long THREE_GIGABYTES = 3LL << 30;

AutoPtr<IOs> NewOs()
{
    AutoPtr<IOs> os = new Linux();
    return os;
}

/** The bytes of a text, as a body of bytes. */
Array<Byte> BodyOf(
    /* [in] */ const char* text)
{
    size_t length = strlen(text);
    Array<Byte> body((Integer)length);
    for (size_t i = 0; i < length; i++) {
        body.Set((Long)i, (Byte)text[i]);
    }
    return body;
}

/** The first count bytes of a body, as a text. */
String TextOf(
    /* [in] */ const Array<Byte>& body,
    /* [in] */ Integer count)
{
    char text[64];
    Integer length = (count < (Integer)sizeof(text) - 1) ? count : (Integer)sizeof(text) - 1;
    for (Integer i = 0; i < length; i++) {
        text[i] = (char)body[i];
    }
    text[length] = '\0';
    return String(text);
}

/** The kind of name a mode says something is. */
Integer KindOf(
    /* [in] */ Integer mode)
{
    return mode & KIND_OF_FILE;
}

/**
 * A directory of its own, made where the system puts temporary files, and taken
 * away again when the case is done with it - the names it holds first, then the
 * directory itself.
 */
class SomePlace
{
public:
    SomePlace()
    {
        char path[] = "/tmp/comoLinuxTestXXXXXX";
        if (nullptr == mkdtemp(path)) {
            return;
        }
        mPath = String(path);
    }

    ~SomePlace()
    {
        if (mPath.IsNull()) {
            return;
        }
        DIR* directory = opendir(mPath.string());
        if (nullptr != directory) {
            struct dirent* entry;
            while (nullptr != (entry = readdir(directory))) {
                if (0 == strcmp(entry->d_name, ".") || 0 == strcmp(entry->d_name, "..")) {
                    continue;
                }
                String one = NameIn(entry->d_name);
                if (0 != unlink(one.string())) {
                    rmdir(one.string());
                }
            }
            closedir(directory);
        }
        rmdir(mPath.string());
    }

    SomePlace(const SomePlace&) = delete;

    SomePlace& operator=(const SomePlace&) = delete;

    Boolean IsMade() const
    {
        return !mPath.IsNull();
    }

    const String& Path() const
    {
        return mPath;
    }

    /** The name of something inside this place, made out of the given name. */
    String NameIn(
        /* [in] */ const char* name) const
    {
        return String::Format("%s/%s", mPath.string(), name);
    }

private:
    String mPath;
};

/** A file of the given bytes inside a place, and the name it was given. */
String PutAFileIn(
    /* [in] */ const SomePlace& place,
    /* [in] */ const char* name,
    /* [in] */ const char* body)
{
    String path = place.NameIn(name);
    int fd = open(path.string(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) {
        return String();
    }
    size_t length = strlen(body);
    if (length > 0 && (size_t)write(fd, body, length) != length) {
        close(fd);
        return String();
    }
    close(fd);
    return path;
}

} // namespace

/**
 * What is opened, written and read is what the file holds, and a seek answers
 * where the file now stands for that descriptor.
 */
TEST(LinuxTest, TestWhatIsOpenedIsWrittenReadAndSeeked)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = place.NameIn("body");
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_THE_SAME_AFTER_MAKING_IT_EMPTY,
            0600, &fd));
    ASSERT_TRUE(fd != nullptr);

    Array<Byte> body = BodyOf("abcdefgh");
    Integer number = -1;
    ASSERT_EQ(NOERROR, os->Write(fd, body, 0, 8, &number));
    EXPECT_EQ(8, number);

    Long at = -1;
    EXPECT_EQ(NOERROR, os->Lseek(fd, 0, AT_THE_START, &at));
    EXPECT_EQ(0, at);

    // Reading from the beginning answers the whole body, and a reading that
    // finds nothing left answers nothing read rather than a refusal: the bridge
    // above answers -1 for it, but the call itself says no bytes were read.
    Array<Byte> read(8);
    ASSERT_EQ(NOERROR, os->Read(fd, read, 0, 8, &number));
    EXPECT_EQ(8, number);
    EXPECT_STREQ("abcdefgh", TextOf(read, 8).string());

    EXPECT_EQ(NOERROR, os->Read(fd, read, 0, 8, &number));
    EXPECT_EQ(0, number);

    // Where the file stands is asked from the beginning, from where it stands
    // and from the end, and each of them answers the same offset here.
    EXPECT_EQ(NOERROR, os->Lseek(fd, 2, AT_THE_START, &at));
    EXPECT_EQ(2, at);
    EXPECT_EQ(NOERROR, os->Lseek(fd, 0, FROM_WHERE_IT_STANDS, &at));
    EXPECT_EQ(2, at);
    EXPECT_EQ(NOERROR, os->Lseek(fd, 0, AT_THE_END, &at));
    EXPECT_EQ(8, at);

    EXPECT_EQ(NOERROR, os->Close(fd));
    Boolean valid = true;
    EXPECT_EQ(NOERROR, fd->Valid(valid));
    EXPECT_FALSE(valid);
}

/**
 * A seek is answered whole even when the place it reaches is further from the
 * beginning of the file than an int can count: half of three gigabytes is a
 * negative number, and a file that is answered at a negative offset is answered
 * at a place it does not stand.
 */
TEST(LinuxTest, TestASeekFurtherThanAnIntegerCanCountIsAnsweredWhole)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_READING, 0, &fd));
    ASSERT_TRUE(fd != nullptr);

    Long at = -1;
    EXPECT_EQ(NOERROR, os->Lseek(fd, THREE_GIGABYTES, AT_THE_START, &at));
    EXPECT_EQ(THREE_GIGABYTES, at);

    // A seek that reaches just short of the point where an answer narrows is
    // answered whole as well, so that the case above is about the wide place
    // and not about seeking in general.
    const Long justShort = (1LL << 31) - 1;
    EXPECT_EQ(NOERROR, os->Lseek(fd, justShort, AT_THE_START, &at));
    EXPECT_EQ(justShort, at);

    EXPECT_EQ(NOERROR, os->Close(fd));
}

/**
 * A path that is nothing is refused before the system is asked; a path that is
 * empty names no file and is answered with no descriptor; a path that names a
 * file that is not there is refused with the reason the system gave.
 */
TEST(LinuxTest, TestAPathThatIsNothingOneThatIsEmptyAndOneThatNamesNoFile)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION,
            os->Open(String(), OPEN_FOR_READING, 0, &fd));
    EXPECT_TRUE(fd == nullptr);

    // An empty path is not a refusal here: it is answered with no descriptor,
    // which the bridge above turns into the refusal java.io expects.
    EXPECT_EQ(NOERROR, os->Open(String(""), OPEN_FOR_READING, 0, &fd));
    EXPECT_TRUE(fd == nullptr);

    ECode ec = os->Open(place.NameIn("nothing-is-called-this"), OPEN_FOR_READING, 0, &fd);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(ENOENT, GET_LIBC_ECODE_ERRNO(ec));
    EXPECT_TRUE(fd == nullptr);
}

/**
 * A descriptor that is closed is left with no number, and asking to close it
 * again is refused rather than closing whatever has taken its place since.
 */
TEST(LinuxTest, TestAClosedDescriptorIsNotClosedASecondTime)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_READING, 0, &fd));
    ASSERT_TRUE(fd != nullptr);

    Integer number = -1;
    ASSERT_EQ(NOERROR, fd->GetInt(number));
    EXPECT_TRUE(number >= 0);

    EXPECT_EQ(NOERROR, os->Close(fd));
    EXPECT_EQ(NOERROR, fd->GetInt(number));
    EXPECT_EQ(-1, number);
    EXPECT_TRUE(FAILED(os->Close(fd)));

    // The number really is gone: what is asked of it is told there is no such
    // descriptor, and says so in the reason it gives.
    AutoPtr<IStructStat> stat;
    ECode ec = os->Fstat(fd, &stat);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_TRUE(stat == nullptr);
    EXPECT_EQ(EBADF, GET_LIBC_ECODE_ERRNO(ec));

    // A reading from it is refused for the same reason, and answers no count.
    Array<Byte> body(4);
    Integer read = 7;
    ec = os->Read(fd, body, 0, 4, &read);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(EBADF, GET_LIBC_ECODE_ERRNO(ec));
}

/**
 * A duplicate is another way to the same open file: the place the file stands
 * is the one both of them share, and giving one of them back leaves the other
 * one whole.
 */
TEST(LinuxTest, TestADuplicateIsAnotherWayToTheSameFile)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_READING, 0, &fd));
    ASSERT_TRUE(fd != nullptr);

    AutoPtr<IFileDescriptor> copy;
    ASSERT_EQ(NOERROR, os->Dup(fd, &copy));
    ASSERT_TRUE(copy != nullptr);

    Integer one = -1;
    Integer other = -1;
    ASSERT_EQ(NOERROR, fd->GetInt(one));
    ASSERT_EQ(NOERROR, copy->GetInt(other));
    EXPECT_NE(one, other);

    Long at = -1;
    EXPECT_EQ(NOERROR, os->Lseek(fd, 3, AT_THE_START, &at));
    EXPECT_EQ(3, at);
    EXPECT_EQ(NOERROR, os->Lseek(copy, 0, FROM_WHERE_IT_STANDS, &at));
    EXPECT_EQ(3, at);

    // A reading through the duplicate moves the one place both of them stand.
    Array<Byte> part(2);
    Integer number = -1;
    ASSERT_EQ(NOERROR, os->Read(copy, part, 0, 2, &number));
    EXPECT_EQ(2, number);
    EXPECT_STREQ("de", TextOf(part, 2).string());

    ASSERT_EQ(NOERROR, os->Read(fd, part, 0, 2, &number));
    EXPECT_EQ(2, number);
    EXPECT_STREQ("fg", TextOf(part, 2).string());

    // What is given back is the duplicate alone.
    EXPECT_EQ(NOERROR, os->Close(copy));
    ASSERT_EQ(NOERROR, os->Read(fd, part, 0, 1, &number));
    EXPECT_EQ(1, number);
    EXPECT_STREQ("h", TextOf(part, 1).string());
    EXPECT_EQ(NOERROR, os->Close(fd));
}

/**
 * A duplicate onto a number the caller names is handed back to the caller. The
 * caller has named the place the descriptor is to come out at, and a duplicate
 * that is made and then left in a copy of that place is a descriptor nobody can
 * close while the caller is told the duplicate was made.
 */
TEST(LinuxTest, TestADuplicateOntoANumberIsHandedBackToTheCaller)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_READING, 0, &fd));
    ASSERT_TRUE(fd != nullptr);

    AutoPtr<IFileDescriptor> onto = nullptr;
    ASSERT_EQ(NOERROR, os->Dup2(fd, A_NUMBER_NOBODY_ELSE_USES, &onto));
    ASSERT_TRUE(onto != nullptr);

    Integer number = -1;
    EXPECT_EQ(NOERROR, onto->GetInt(number));
    EXPECT_EQ(A_NUMBER_NOBODY_ELSE_USES, number);

    // It is the same file, so what is read through it is what the file holds
    // and the place it stands is the one the original stands at.
    Array<Byte> part(3);
    Integer read = -1;
    EXPECT_EQ(NOERROR, os->Read(onto, part, 0, 3, &read));
    EXPECT_EQ(3, read);
    EXPECT_STREQ("abc", TextOf(part, 3).string());
    Long at = -1;
    EXPECT_EQ(NOERROR, os->Lseek(fd, 0, FROM_WHERE_IT_STANDS, &at));
    EXPECT_EQ(3, at);

    EXPECT_EQ(NOERROR, os->Close(onto));
    EXPECT_EQ(NOERROR, os->Close(fd));
}

/**
 * A pair of joined handles: what is written into the second comes out of the
 * first, and the two of them are two different numbers.
 */
TEST(LinuxTest, TestAPairOfJoinedHandles)
{
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    Array<IFileDescriptor*>* held = nullptr;
    ASSERT_EQ(NOERROR, os->Pipe2(0, &held));
    ASSERT_TRUE(held != nullptr);
    Array<IFileDescriptor*> pair = *held;
    delete held;
    ASSERT_EQ(2, pair.GetLength());
    ASSERT_TRUE(pair[0] != nullptr);
    ASSERT_TRUE(pair[1] != nullptr);

    Integer reading = -1;
    Integer writing = -1;
    ASSERT_EQ(NOERROR, pair[0]->GetInt(reading));
    ASSERT_EQ(NOERROR, pair[1]->GetInt(writing));
    EXPECT_NE(reading, writing);

    Array<Byte> body = BodyOf("abc");
    Integer number = -1;
    ASSERT_EQ(NOERROR, os->Write(pair[1], body, 0, 3, &number));
    EXPECT_EQ(3, number);

    Array<Byte> got(3);
    ASSERT_EQ(NOERROR, os->Read(pair[0], got, 0, 3, &number));
    EXPECT_EQ(3, number);
    EXPECT_STREQ("abc", TextOf(got, 3).string());

    // Once the writing end is given back there is nothing left to come, and a
    // reading answers nothing read rather than waiting for a fourth byte that
    // nobody is going to write.
    EXPECT_EQ(NOERROR, os->Close(pair[1]));
    EXPECT_EQ(NOERROR, os->Read(pair[0], got, 0, 3, &number));
    EXPECT_EQ(0, number);

    EXPECT_EQ(NOERROR, os->Close(pair[0]));
}

/**
 * What a link points at is what is read from it, and a name that is not a link
 * is refused - with the reason the system gave, which says it is not a link.
 */
TEST(LinuxTest, TestWhatALinkPointsAt)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    const String link = place.NameIn("pointer");
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    ASSERT_EQ(NOERROR, os->Symlink(file, link));

    String target;
    EXPECT_EQ(NOERROR, os->Readlink(link, &target));
    EXPECT_STREQ(file.string(), target.string());

    String nothing;
    ECode ec = os->Readlink(file, &nothing);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(EINVAL, GET_LIBC_ECODE_ERRNO(ec));
    EXPECT_TRUE(nothing.IsNull());

    ec = os->Readlink(place.NameIn("nothing-is-called-this"), &nothing);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(ENOENT, GET_LIBC_ECODE_ERRNO(ec));
    EXPECT_TRUE(nothing.IsNull());

    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Readlink(String(), &nothing));
}

/**
 * Every shortcut, every doubled leaning stroke and every step upwards is worked
 * out of the one true form of a path, and a link is answered by what it points
 * at rather than by itself.
 */
TEST(LinuxTest, TestTheOneTrueFormOfAPath)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    const String link = place.NameIn("pointer");
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);
    ASSERT_EQ(NOERROR, os->Symlink(file, link));

    String real;
    const String shortcut = place.Path() + String("/./") + String("body");
    ASSERT_EQ(NOERROR, os->Realpath(shortcut, &real));

    // What the answer should be is asked of the system here, rather than
    // written down, because the place a case makes may itself be reached
    // through a link.
    char* wanted = ::realpath(shortcut.string(), nullptr);
    ASSERT_TRUE(wanted != nullptr);
    EXPECT_STREQ(wanted, real.string());
    free(wanted);

    EXPECT_EQ(NOERROR, os->Realpath(link, &real));
    char* wantedOfLink = ::realpath(link.string(), nullptr);
    ASSERT_TRUE(wantedOfLink != nullptr);
    EXPECT_STREQ(wantedOfLink, real.string());
    free(wantedOfLink);

    String nothing;
    ECode ec = os->Realpath(place.NameIn("nothing-is-called-this"), &nothing);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(ENOENT, GET_LIBC_ECODE_ERRNO(ec));
    EXPECT_TRUE(nothing.IsNull());

    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Realpath(String(), &nothing));
}

/**
 * A link is not what it points at: asking about the link itself answers a link
 * whose size is the length of the name it holds, and asking about the name
 * answers the file it reaches.
 */
TEST(LinuxTest, TestALinkIsNotWhatItPointsAt)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    const String link = place.NameIn("pointer");
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);
    ASSERT_EQ(NOERROR, os->Symlink(file, link));

    AutoPtr<IStructStat> stat;
    ASSERT_EQ(NOERROR, os->Stat(link, &stat));
    ASSERT_TRUE(stat != nullptr);
    Integer mode = 0;
    Long size = -1;
    ASSERT_EQ(NOERROR, stat->GetMode(&mode));
    ASSERT_EQ(NOERROR, stat->GetSize(&size));
    EXPECT_EQ(A_REGULAR_FILE, KindOf(mode));
    EXPECT_EQ(8, size);

    AutoPtr<IStructStat> ofTheLink;
    ASSERT_EQ(NOERROR, os->Lstat(link, &ofTheLink));
    ASSERT_TRUE(ofTheLink != nullptr);
    ASSERT_EQ(NOERROR, ofTheLink->GetMode(&mode));
    ASSERT_EQ(NOERROR, ofTheLink->GetSize(&size));
    EXPECT_EQ(A_LINK, KindOf(mode));
    EXPECT_EQ((Long)file.GetByteLength(), size);

    // The place a case makes is a directory, and asking about it says so.
    AutoPtr<IStructStat> ofThePlace;
    ASSERT_EQ(NOERROR, os->Stat(place.Path(), &ofThePlace));
    ASSERT_TRUE(ofThePlace != nullptr);
    ASSERT_EQ(NOERROR, ofThePlace->GetMode(&mode));
    EXPECT_EQ(A_DIRECTORY, KindOf(mode));

    AutoPtr<IStructStat> nothing;
    ECode ec = os->Stat(place.NameIn("nothing-is-called-this"), &nothing);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(ENOENT, GET_LIBC_ECODE_ERRNO(ec));
    EXPECT_TRUE(nothing == nullptr);

    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Stat(String(), &nothing));
    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Lstat(String(), &nothing));
}

/**
 * Whether a name can be reached is answered with yes or with no, and a name
 * that cannot be reached is a refusal as well - which is how the caller tells
 * "not there" from "there but not for you".
 */
TEST(LinuxTest, TestWhetherANameCanBeReached)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    Boolean reached = false;
    EXPECT_EQ(NOERROR, os->Access(file, IT_BEING_THERE, &reached));
    EXPECT_TRUE(reached);
    EXPECT_EQ(NOERROR, os->Access(file, READING_IT, &reached));
    EXPECT_TRUE(reached);
    EXPECT_EQ(NOERROR, os->Access(place.Path(), IT_BEING_THERE, &reached));
    EXPECT_TRUE(reached);

    reached = true;
    ECode ec = os->Access(place.NameIn("nothing-is-called-this"), IT_BEING_THERE,
            &reached);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(ENOENT, GET_LIBC_ECODE_ERRNO(ec));
    EXPECT_FALSE(reached);

    Boolean never = false;
    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION,
            os->Access(String(), IT_BEING_THERE, &never));
}

/**
 * A name is made, given another name, and taken away, and each of those says
 * what happened - including that a name cannot be made twice and that a name
 * that is not there cannot be given another one.
 */
TEST(LinuxTest, TestWhatIsMadeRenamedAndTakenAway)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    const String made = place.NameIn("made");
    EXPECT_EQ(NOERROR, os->Mkdir(made, ITS_OWNER_ALONE));
    AutoPtr<IStructStat> stat;
    ASSERT_EQ(NOERROR, os->Lstat(made, &stat));
    ASSERT_TRUE(stat != nullptr);
    Integer mode = 0;
    ASSERT_EQ(NOERROR, stat->GetMode(&mode));
    EXPECT_EQ(A_DIRECTORY, KindOf(mode));

    ECode ec = os->Mkdir(made, ITS_OWNER_ALONE);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(EEXIST, GET_LIBC_ECODE_ERRNO(ec));

    // A name that is no bytes at all cannot be made, and this is refused as
    // the argument it is rather than as something the system said.
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, os->Mkdir(String(""), ITS_OWNER_ALONE));
    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Mkdir(String(), ITS_OWNER_ALONE));

    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    const String renamed = place.NameIn("renamed");
    EXPECT_EQ(NOERROR, os->Rename(file, renamed));

    Boolean reached = false;
    EXPECT_TRUE(FAILED(os->Access(file, IT_BEING_THERE, &reached)));
    EXPECT_FALSE(reached);
    EXPECT_EQ(NOERROR, os->Access(renamed, IT_BEING_THERE, &reached));
    EXPECT_TRUE(reached);

    ec = os->Rename(place.NameIn("nothing-is-called-this"), place.NameIn("nothing"));
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(ENOENT, GET_LIBC_ECODE_ERRNO(ec));
    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Rename(String(), renamed));
    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Rename(renamed, String()));

    EXPECT_EQ(NOERROR, os->Unlink(renamed));
    ec = os->Unlink(renamed);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(ENOENT, GET_LIBC_ECODE_ERRNO(ec));
    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Unlink(String()));

    // A name that is taken away with remove(2) may be a file or a directory
    // that holds nothing, and the directory made above is the second kind.
    EXPECT_EQ(NOERROR, os->Remove(made));
    EXPECT_TRUE(FAILED(os->Access(made, IT_BEING_THERE, &reached)));
    EXPECT_FALSE(reached);
    EXPECT_EQ(como::E_POINTER_NULL_EXCEPTION, os->Remove(String()));
}

/**
 * A file is cut down to a length and laid out ahead to a length, and both are
 * seen in what is answered about how long the file is.
 */
TEST(LinuxTest, TestWhatIsCutDownAndLaidOutAhead)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_READING_AND_WRITING, 0, &fd));
    ASSERT_TRUE(fd != nullptr);

    AutoPtr<IStructStat> stat;
    Long size = -1;
    ASSERT_EQ(NOERROR, os->Ftruncate(fd, 5));
    ASSERT_EQ(NOERROR, os->Fstat(fd, &stat));
    ASSERT_TRUE(stat != nullptr);
    ASSERT_EQ(NOERROR, stat->GetSize(&size));
    EXPECT_EQ(5, size);

    ASSERT_EQ(NOERROR, os->Posix_fallocate(fd, 0, 4096));
    AutoPtr<IStructStat> laidOut;
    ASSERT_EQ(NOERROR, os->Fstat(fd, &laidOut));
    ASSERT_TRUE(laidOut != nullptr);
    ASSERT_EQ(NOERROR, laidOut->GetSize(&size));
    EXPECT_EQ(4096, size);

    EXPECT_EQ(NOERROR, os->Ftruncate(fd, 0));
    AutoPtr<IStructStat> emptied;
    ASSERT_EQ(NOERROR, os->Fstat(fd, &emptied));
    ASSERT_TRUE(emptied != nullptr);
    ASSERT_EQ(NOERROR, emptied->GetSize(&size));
    EXPECT_EQ(0, size);

    // What has been written is pushed out before the descriptor is given back.
    EXPECT_EQ(NOERROR, os->Fsync(fd));
    EXPECT_EQ(NOERROR, os->Fdatasync(fd));
    EXPECT_EQ(NOERROR, os->Close(fd));

    // Once it is given back there is nothing to push out, and the reason says
    // there is no such descriptor.
    ECode ec = os->Fsync(fd);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(EBADF, GET_LIBC_ECODE_ERRNO(ec));
}

/**
 * A window that is not over the body of bytes it says it is over is refused as
 * a window, before anything is read or written; a window of nothing reads
 * nothing, and a body that is not there reads nothing without a refusal.
 */
TEST(LinuxTest, TestAWindowOutsideTheBodyIsRefused)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_READING_AND_WRITING, 0, &fd));
    ASSERT_TRUE(fd != nullptr);

    Array<Byte> body(4);
    Integer number = 7;
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, os->Read(fd, body, 2, 3, &number));
    EXPECT_EQ(-1, number);
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, os->Read(fd, body, -1, 2, &number));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, os->Read(fd, body, 0, -2, &number));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION, os->Write(fd, body, 5, 0, &number));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            os->Pread(fd, body, 3, 2, 0, &number));
    EXPECT_EQ(E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            os->Pwrite(fd, body, 3, 2, 0, &number));

    // A window of nothing is a window all the same: it is at the end of the
    // body, and nothing is read through it.
    EXPECT_EQ(NOERROR, os->Read(fd, body, 4, 0, &number));
    EXPECT_EQ(0, number);

    // A body that is not there holds nothing, and nothing is read out of it.
    Array<Byte> none;
    EXPECT_TRUE(none.IsNull());
    EXPECT_EQ(NOERROR, os->Read(fd, none, 0, 0, &number));
    EXPECT_EQ(0, number);
    EXPECT_EQ(NOERROR, os->Write(fd, none, 0, 0, &number));
    EXPECT_EQ(0, number);

    EXPECT_EQ(NOERROR, os->Close(fd));
}

/**
 * A reading at a place does not move the place the file stands for the
 * descriptor, and a writing at a place does not either.
 */
TEST(LinuxTest, TestAReadingAtAPlaceLeavesThePlaceItStandsAlone)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_READING_AND_WRITING, 0, &fd));
    ASSERT_TRUE(fd != nullptr);

    Array<Byte> part(2);
    Integer number = -1;
    ASSERT_EQ(NOERROR, os->Pread(fd, part, 0, 2, 4, &number));
    EXPECT_EQ(2, number);
    EXPECT_STREQ("ef", TextOf(part, 2).string());

    Long at = -1;
    EXPECT_EQ(NOERROR, os->Lseek(fd, 0, FROM_WHERE_IT_STANDS, &at));
    EXPECT_EQ(0, at);

    Array<Byte> body = BodyOf("XY");
    ASSERT_EQ(NOERROR, os->Pwrite(fd, body, 0, 2, 2, &number));
    EXPECT_EQ(2, number);
    EXPECT_EQ(NOERROR, os->Lseek(fd, 0, FROM_WHERE_IT_STANDS, &at));
    EXPECT_EQ(0, at);

    Array<Byte> whole(8);
    ASSERT_EQ(NOERROR, os->Pread(fd, whole, 0, 8, 0, &number));
    EXPECT_EQ(8, number);
    EXPECT_STREQ("abXYefgh", TextOf(whole, 8).string());

    EXPECT_EQ(NOERROR, os->Close(fd));
}

/**
 * A stretch of memory is laid over the content of a file, what is written in
 * the file is what is read out of that stretch, and the stretch is given back
 * once and once only - a second giving back is refused with the reason the
 * system gave for it.
 */
TEST(LinuxTest, TestAStretchOfMemoryLaidOverAFile)
{
    SomePlace place;
    ASSERT_TRUE(place.IsMade());
    const String file = PutAFileIn(place, "body", "abcdefgh");
    ASSERT_FALSE(file.IsNull());
    AutoPtr<IOs> os = NewOs();
    ASSERT_TRUE(os != nullptr);

    AutoPtr<IFileDescriptor> fd;
    ASSERT_EQ(NOERROR, os->Open(file, OPEN_FOR_READING, 0, &fd));
    ASSERT_TRUE(fd != nullptr);

    HANDLE address = 0;
    ASSERT_EQ(NOERROR, os->Mmap(0, 8, MAY_BE_READ, SHARED_WITH_WHOEVER_ELSE_MAPS_IT,
            fd, 0, &address));
    ASSERT_TRUE(address != 0);

    const char* mapped = reinterpret_cast<const char*>(address);
    EXPECT_EQ('a', mapped[0]);
    EXPECT_EQ('h', mapped[7]);

    EXPECT_EQ(NOERROR, os->Msync(address, 8, WAIT_UNTIL_IT_IS_WRITTEN));
    EXPECT_EQ(NOERROR, os->Munmap(address, 8));

    // A stretch that does not begin where a page begins cannot be given back,
    // and the refusal says why: without the reason a caller cannot tell a
    // stretch it named wrong from a system that would not take it.
    ECode ec = os->Munmap(address + 1, 8);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_EQ(EINVAL, GET_LIBC_ECODE_ERRNO(ec));

    EXPECT_EQ(NOERROR, os->Close(fd));
}
