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

#include "como.core.CString.h"
#include "como.core.ICharSequence.h"
#include "como.core.IComparable.h"
#include "como.io.CFile.h"
#include "como.net.CURI.h"
#include "como.net.IURI.h"
#include "como.net.IURL.h"
#include "como.io.IFile.h"
#include <comosp.h>
#include <malloc.h>
#include <limits.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <gtest/gtest.h>

using namespace como;
using como::IObject;
using como::core::CString;
using como::core::ICharSequence;
using como::core::IComparable;
using como::core::IID_ICharSequence;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CFile;
using como::io::E_IO_EXCEPTION;
using como::io::IFile;
using como::io::IID_IFile;
using como::net::CURI;
using como::net::IURI;
using como::net::IURL;
using como::net::IID_IURI;

TEST(FileTest, TestCreateNewFile)
{
    AutoPtr<IFile> f;
    CFile::New(String("test.txt"), IID_IFile, (IInterface**)&f);
    Boolean succeeded;
    f->CreateNewFile(succeeded);
    EXPECT_TRUE(succeeded);
}

TEST(FileTest, TestExists)
{
    AutoPtr<IFile> f;
    CFile::New(String("test.txt"), IID_IFile, (IInterface**)&f);
    Boolean existed;
    f->Exists(existed);
    EXPECT_TRUE(existed);
}

TEST(FileTest, TestDelete)
{
    AutoPtr<IFile> f;
    CFile::New(String("test.txt"), IID_IFile, (IInterface**)&f);
    Boolean deleted;
    f->Delete(&deleted);
    EXPECT_TRUE(deleted);
}

// Splitting a path relies on the separator UnixFileSystem reads from the
// file.separator system property. When that property is missing the separator
// stays unset ('\0') and every absolute path collapses down to its first
// character, so this checks the property is really installed as well.
TEST(FileTest, TestGetParentKeepsTheParentDirectory)
{
    AutoPtr<IFile> f;
    CFile::New(String("/tmp/a/b"), IID_IFile, (IInterface**)&f);

    String parent;
    f->GetParent(parent);
    ASSERT_FALSE(parent.IsNull());
    EXPECT_STREQ("/tmp/a", parent.string());

    String name;
    f->GetName(name);
    ASSERT_FALSE(name.IsNull());
    EXPECT_STREQ("b", name.string());
}

// The parent of a path is the text in front of the last separator, and a
// path that has no separator after its prefix has no parent at all. These
// are the four shapes the answer depends on: the root itself, a name right
// under the root, a relative name, and a name two levels down.
TEST(FileTest, TheParentAndTheNameOfEveryShapeOfPath)
{
    struct {
        const char* path;
        const char* parent;   // nullptr: there is no parent
        const char* name;
    } paths[] = {
        { "/",        nullptr, ""      },
        { "/a",       "/",     "a"     },
        { "/tmp/a",   "/tmp",  "a"     },
        { "/tmp/a/b", "/tmp/a","b"     },
        { "a",        nullptr, "a"     },
        { "a/b",      "a",     "b"     },

        // Long before anyone asks for a parent or a name, File(String) hands
        // the path to FileSystem.normalize (java/io/File.java, UnixFileSystem
        // .normalize), and that does exactly two things: it holds only one of
        // a run of separators, and it drops one off the end unless the path
        // is that separator alone. The three below therefore reach the two
        // rules already shortened, and what is asked is asked of the
        // shortened path -- "/tmp/a/" names the very same as "/tmp/a" does.
        { "/tmp/a/",  "/tmp",  "a"     },
        { "/a/",      "/",     "a"     },
        { "a/b/",     "a",     "b"     },

        // Two separators opening the path: normalize keeps the first of the
        // run and drops the second, so "//a" is held as "/a" and answers as
        // that does -- parent "/", name "a".
        { "//a",      "/",     "a"     },

        // Nothing at all: normalize leaves a path of no length as it is, and
        // PrefixLength answers 0 for it. There is then no prefix to fall back
        // on and no parent to give, while the name is the empty tail of it.
        { "",         nullptr, ""      },
    };

    for (const auto& p : paths) {
        AutoPtr<IFile> f;
        ASSERT_EQ(NOERROR, CFile::New(String(p.path), IID_IFile, (IInterface**)&f));
        ASSERT_TRUE(f != nullptr) << p.path;

        String parent;
        ASSERT_EQ(NOERROR, f->GetParent(parent)) << p.path;
        if (nullptr == p.parent) {
            EXPECT_TRUE(parent.IsNull()) << p.path;
        } else {
            ASSERT_FALSE(parent.IsNull()) << p.path;
            EXPECT_STREQ(p.parent, parent.string()) << p.path;
        }

        String name;
        ASSERT_EQ(NOERROR, f->GetName(name)) << p.path;
        ASSERT_FALSE(name.IsNull()) << p.path;
        EXPECT_STREQ(p.name, name.string()) << p.path;
    }
}

/**
 * compareTo is handed something to be compared against. java/io/File.java:2070
 * hands it straight to fs.compare, which reads f2.getPath()
 * (UnixFileSystem.java:370) - so what is not there is answered with a
 * NullPointerException there.
 */
TEST(FileTest, ComparedWithWhatIsNotThere)
{
    AutoPtr<IInterface> aObj;
    ASSERT_EQ(NOERROR, CFile::New(String("/tmp/como-a"), IID_IFile,
                                  (IInterface**)&aObj));
    AutoPtr<IFile> a = IFile::Probe(aObj);
    ASSERT_TRUE(nullptr != a.Get());

    AutoPtr<IComparable> cmp = IComparable::Probe(a);
    ASSERT_TRUE(nullptr != cmp.Get());

    Integer result = -1;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              cmp->CompareTo(nullptr, result));

    // What is there but is not a file lands in the same place, there being no
    // file behind it to read a path from.
    AutoPtr<IInterface> notAFile;
    ASSERT_EQ(NOERROR, CString::New(String("not a file"), IID_ICharSequence,
                                    (IInterface**)&notAFile));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              cmp->CompareTo(notAFile, result));

    // And given another file, it still answers.
    AutoPtr<IInterface> bObj;
    ASSERT_EQ(NOERROR, CFile::New(String("/tmp/como-b"), IID_IFile,
                                  (IInterface**)&bObj));
    AutoPtr<IFile> b = IFile::Probe(bObj);
    ASSERT_TRUE(nullptr != b.Get());
    EXPECT_EQ(NOERROR, cmp->CompareTo(b, result));
    EXPECT_TRUE(result < 0);
}


//--------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/io/FileTest.java
//--------------------------------------------------------------------------

/**
 * A place of its own for the cases that need one to look inside. FileTest.java
 * asks for a temporary directory and takes it away again afterwards; this does
 * the same with one fixed place, and everything it leaves there is taken away
 * before and after.
 */
static String PLACE_OF_ITS_OWN()
{
    return String("/tmp/como_file_listing_test");
}

static AutoPtr<IFile> AFileAskedForByItsPath(
    /* [in] */ const String& path)
{
    AutoPtr<IFile> f;
    EXPECT_EQ(NOERROR, CFile::New(path, IID_IFile, (IInterface**)&f));
    return f;
}

static void EmptyThePlaceOfItsOwn()
{
    AutoPtr<IFile> place = AFileAskedForByItsPath(PLACE_OF_ITS_OWN());
    if (nullptr == place) {
        return;
    }
    Array<String>* held = nullptr;
    if (place->List(&held) == NOERROR && nullptr != held) {
        for (Integer i = 0; i < held->GetLength(); i++) {
            AutoPtr<IFile> one;
            CFile::New(place, (*held)[i], IID_IFile, (IInterface**)&one);
            Boolean gone;
            if (nullptr != one) {
                one->Delete(&gone);
            }
        }
        delete held;
    }
    Boolean gone;
    place->Delete(&gone);
}

/**
 * Android FileTest.test_getAbsolutePath: asking back the whole of what was put
 * together from a directory and a name.
 */
TEST(FileTest, TheWholePathAskedBackOfWhatWasPutTogether)
{
    AutoPtr<IFile> putTogether;
    ASSERT_EQ(NOERROR, CFile::New(String("/tmp/como_file_path_test/"),
            String("temp.tst"), IID_IFile, (IInterface**)&putTogether));
    ASSERT_NE(nullptr, putTogether.Get());

    String absolute;
    ASSERT_EQ(NOERROR, putTogether->GetAbsolutePath(absolute));
    EXPECT_STREQ("/tmp/como_file_path_test/temp.tst", absolute.string());

    /**
     * Separators that follow one another are held as one: normalize keeps the
     * first of a run and lets the rest go (java/io/UnixFileSystem.java). Two
     * dots asking for the directory above are kept as they were asked - that
     * is what the path says, and only the canonical path is told to work them
     * out.
     */
    const struct {
        const char* asked;
        const char* answered;
    } pairs[] = {
        { "/tmp/a//Temp///Testing/temp.tst", "/tmp/a/Temp/Testing/temp.tst" },
        { "/tmp/a//..//temp.tst",            "/tmp/a/../temp.tst"           },
        { "/tmp/a/./temp.tst",               "/tmp/a/./temp.tst"            },
    };
    for (const auto& p : pairs) {
        AutoPtr<IFile> f = AFileAskedForByItsPath(String(p.asked));
        ASSERT_NE(nullptr, f.Get()) << p.asked;
        ASSERT_EQ(NOERROR, f->GetAbsolutePath(absolute)) << p.asked;
        EXPECT_STREQ(p.answered, absolute.string()) << p.asked;
    }
}

/**
 * Android FileTest.test_list: nothing is answered of a place that holds
 * nothing because there is no such place; a place that is there and holds
 * nothing answers an empty answer, which is not the same answer; and what a
 * place holds comes back as names, never as the place itself or the one above
 * it.
 */
TEST(FileTest, WhatAPlaceHoldsIsAnsweredAndWhatIsNotAPlaceIsNot)
{
    EmptyThePlaceOfItsOwn();

    AutoPtr<IFile> place = AFileAskedForByItsPath(PLACE_OF_ITS_OWN());
    ASSERT_NE(nullptr, place.Get());

    // There is no such place yet, so there is nothing to say about it.
    Array<String>* held = nullptr;
    ASSERT_EQ(NOERROR, place->List(&held));
    ASSERT_NE(nullptr, held);
    EXPECT_TRUE(held->IsNull()) << "nothing is answered of what is not there";

    Boolean succeeded;
    ASSERT_EQ(NOERROR, place->Mkdirs(succeeded));
    ASSERT_TRUE(succeeded) << PLACE_OF_ITS_OWN().string();

    // The place is there and holds nothing: an empty answer, not no answer.
    delete held;
    held = nullptr;
    ASSERT_EQ(NOERROR, place->List(&held));
    ASSERT_NE(nullptr, held);
    ASSERT_FALSE(held->IsNull());
    EXPECT_EQ(0, held->GetLength());

    const char* names[] = { "mtzz1.xx", "mtzz2.xx", "mtzz3.yy", "mtzz4.yy" };
    for (const char* name : names) {
        AutoPtr<IFile> one;
        ASSERT_EQ(NOERROR, CFile::New(place, String(name), IID_IFile,
                (IInterface**)&one));
        ASSERT_NE(nullptr, one.Get());
        Boolean made;
        ASSERT_EQ(NOERROR, one->CreateNewFile(made)) << name;
    }

    delete held;
    held = nullptr;
    ASSERT_EQ(NOERROR, place->List(&held));
    ASSERT_NE(nullptr, held);
    ASSERT_FALSE(held->IsNull());
    ASSERT_EQ(4, held->GetLength());

    const char* there[] = { nullptr, nullptr, nullptr, nullptr };
    for (Integer i = 0; i < held->GetLength(); i++) {
        EXPECT_STRNE(".", (*held)[i].string());
        EXPECT_STRNE("..", (*held)[i].string());
        for (Integer j = 0; j < 4; j++) {
            if ((*held)[i].Equals(String(names[j]))) {
                there[j] = names[j];
            }
        }
    }
    for (Integer j = 0; j < 4; j++) {
        EXPECT_NE(nullptr, there[j]) << names[j] << " was not answered";
    }

    // A file is not a place, and asking it what it holds is asking the wrong
    // thing of it.
    AutoPtr<IFile> oneOfThem;
    ASSERT_EQ(NOERROR, CFile::New(place, String("mtzz1.xx"), IID_IFile,
            (IInterface**)&oneOfThem));
    ASSERT_NE(nullptr, oneOfThem.Get());
    Array<String>* heldByAFile = nullptr;
    ASSERT_EQ(NOERROR, oneOfThem->List(&heldByAFile));
    ASSERT_NE(nullptr, heldByAFile);
    EXPECT_TRUE(heldByAFile->IsNull())
            << "nothing is answered of something that is not a place";

    delete heldByAFile;
    delete held;
    EmptyThePlaceOfItsOwn();
}

/**
 * Android FileTest.test_hashCode together with test_toString: two files whose
 * names differ only in case are two files (this is a file system that tells
 * 'A' from 'a'), so they do not hash alike; the trailing separator is nothing
 * to a path, so a file asked for with one is the very file asked for without
 * it, and hashes the same. And what a file says it is is said in the words of
 * its path (java/io/File.java: toString answers getPath).
 */
TEST(FileTest, TwoFilesAskedWhetherTheyAreTheSameFile)
{
    AutoPtr<IFile> mixed = AFileAskedForByItsPath(String("SoMe FiLeNaMe"));
    AutoPtr<IFile> lower = AFileAskedForByItsPath(String("some filename"));
    ASSERT_NE(nullptr, mixed.Get());
    ASSERT_NE(nullptr, lower.Get());

    AutoPtr<IObject> mixedObject = IObject::Probe(mixed.Get());
    AutoPtr<IObject> lowerObject = IObject::Probe(lower.Get());
    ASSERT_NE(nullptr, mixedObject.Get());
    ASSERT_NE(nullptr, lowerObject.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, mixedObject->Equals(lower.Get(), same));
    EXPECT_FALSE(same);

    Long mixedHash, lowerHash;
    ASSERT_EQ(NOERROR, IObject::Probe(mixed)->GetHashCode(mixedHash));
    ASSERT_EQ(NOERROR, IObject::Probe(lower)->GetHashCode(lowerHash));
    EXPECT_NE(mixedHash, lowerHash);

    // A separator on the end is nothing to a path: normalize drops it.
    AutoPtr<IFile> noSlash = AFileAskedForByItsPath(String("a"));
    AutoPtr<IFile> withSlash = AFileAskedForByItsPath(String("a/"));
    ASSERT_NE(nullptr, noSlash.Get());
    ASSERT_NE(nullptr, withSlash.Get());
    AutoPtr<IObject> noSlashObject = IObject::Probe(noSlash.Get());
    ASSERT_NE(nullptr, noSlashObject.Get());
    EXPECT_EQ(NOERROR, noSlashObject->Equals(withSlash.Get(), same));
    EXPECT_TRUE(same);

    Long noSlashHash, withSlashHash;
    ASSERT_EQ(NOERROR, IObject::Probe(noSlash)->GetHashCode(noSlashHash));
    ASSERT_EQ(NOERROR, IObject::Probe(withSlash)->GetHashCode(withSlashHash));
    EXPECT_EQ(noSlashHash, withSlashHash);

    String said, path;
    ASSERT_EQ(NOERROR, IObject::Probe(noSlash)->ToString(said));
    ASSERT_EQ(NOERROR, noSlash->GetPath(path));
    EXPECT_STREQ(path.string(), said.string());
}

/**
 * Android FileTest.test_ConstructorLjava_io_FileLjava_lang_String2 and _3: a
 * child asked for with no directory at all is asked for as it stands - it is
 * the file of that name and nothing else, the very one File(String) would
 * answer (java/io/File.java hands it to fs.normalize(child)).
 */
TEST(FileTest, AChildAskedForWithNoDirectoryAtAllIsAskedForAsItStands)
{
    const char* children[] = { "/abc", "input.tst" };
    for (const char* child : children) {
        AutoPtr<IFile> ofItsOwn;
        ASSERT_EQ(NOERROR, CFile::New((IFile*)nullptr, String(child),
                IID_IFile, (IInterface**)&ofItsOwn)) << child;
        ASSERT_NE(nullptr, ofItsOwn.Get()) << child;

        AutoPtr<IFile> askedAlone = AFileAskedForByItsPath(String(child));
        ASSERT_NE(nullptr, askedAlone.Get()) << child;

        String whereAskedTogether, whereAskedAlone;
        ASSERT_EQ(NOERROR, ofItsOwn->GetAbsolutePath(whereAskedTogether))
                << child;
        ASSERT_EQ(NOERROR, askedAlone->GetAbsolutePath(whereAskedAlone))
                << child;
        EXPECT_STREQ(whereAskedAlone.string(), whereAskedTogether.string())
                << child;
    }
}

/**
 * How much of the heap malloc has handed out and has not taken back. glibc
 * has answered this with `mallinfo2` since 2.33; the older `mallinfo` counts
 * in `int` and answers -1 when the number does not fit in one, so what it
 * says is read as unsigned. What is not glibc answers 0 - a place where the
 * growth cannot be asked about is not a place where it can be seen growing.
 */
static Long BytesMallocHasGivenOut()
{
// Asked the way StressCommon asks it: nested, because writing it as one line
// (`defined(X) && defined(Y) && Y(2, 33)`) is answered with "function-like
// macro is not defined" even when the first `defined` already says no.
#if defined(__GLIBC__) && defined(__GLIBC_PREREQ)
#if __GLIBC_PREREQ(2, 33)
    struct mallinfo2 asked = mallinfo2();
    return (Long)asked.uordblks;
#else
    struct mallinfo asked = mallinfo();
    return (Long)((unsigned long)asked.uordblks);
#endif
#else
    return 0;
#endif
}

/**
 * Not from Android: the three above were written while looking at what a
 * listing answers, and this one asks what asking again and again costs. Every
 * listing used to be given a buffer for the entry it is about to read, and
 * nothing ever took that buffer back - so the asking itself grew the room the
 * process had taken, and that growth is what is measured here.
 */
TEST(FileTest, AskingAgainAndAgainDoesNotTakeMoreRoomEachTime)
{
    EmptyThePlaceOfItsOwn();
    AutoPtr<IFile> place = AFileAskedForByItsPath(PLACE_OF_ITS_OWN());
    ASSERT_NE(nullptr, place.Get());
    Boolean succeeded;
    ASSERT_EQ(NOERROR, place->Mkdirs(succeeded));
    ASSERT_TRUE(succeeded) << PLACE_OF_ITS_OWN().string();

    // An empty place: no names are made, so nothing else grows.
    auto askOnce = [&place]() {
        Array<String>* held = nullptr;
        EXPECT_EQ(NOERROR, place->List(&held));
        ASSERT_NE(nullptr, held);
        EXPECT_FALSE(held->IsNull());
        delete held;
    };

    for (Integer i = 0; i < 200; i++) {
        askOnce();
    }

    Long before = BytesMallocHasGivenOut();
    for (Integer i = 0; i < 1000; i++) {
        askOnce();
    }
    Long after = BytesMallocHasGivenOut();

    EXPECT_LT(after - before, 200 * 1024)
            << "a thousand listings grew what this process had taken by "
            << (after - before) << " bytes";

    EmptyThePlaceOfItsOwn();
}


//--------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/io/FileTest.java
//
// test_toURI and test_toURI2. The strings they are answered with were read
// off a JDK on this machine (java.io.File.toURI), not made up.
//--------------------------------------------------------------------------

/** The directory the cases below are asked about, made if it is not there. */
static AutoPtr<IFile> TheDirectoryTheUriIsAskedOf()
{
    AutoPtr<IFile> dir;
    CFile::New(String("/home/xilong/tmp/uriprobe"), IID_IFile,
            (IInterface**)&dir);
    Boolean succeeded;
    dir->Mkdirs(succeeded);
    return dir;
}

static String SaidOfTheUri(
    /* [in] */ IFile* f)
{
    AutoPtr<IURI> uri;
    EXPECT_EQ(NOERROR, f->ToURI(uri));
    if (nullptr == uri.Get()) {
        return String("(nothing was handed over)");
    }
    String said;
    EXPECT_EQ(NOERROR, uri->ToString(said));
    return said;
}

/**
 * A URL asked of a place is *refused*, not handed over empty.
 *
 * Nothing serves IURL in COMO (como/net/IURL.cdl says as much of the
 * methods that would need an IURLConnection), so there is nothing to hand
 * over. What it used to answer is NOERROR with nothing written into the
 * out parameter at all, and a caller asking what it was given gets told it
 * was given everything.
 */
TEST(FileTest, AUrlAskedOfAPlaceIsRefusedAndNotHandedOverEmpty)
{
    AutoPtr<IFile> f;
    ASSERT_EQ(NOERROR, CFile::New(String("/home/xilong/tmp/uriprobe"),
            IID_IFile, (IInterface**)&f));

    AutoPtr<IURL> url;
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION, f->ToURL(url));
    EXPECT_EQ(nullptr, url.Get());
}

TEST(FileTest, TheUriOfAPlaceIsThePlaceWrittenOutAsOne)
{
    AutoPtr<IFile> dir = TheDirectoryTheUriIsAskedOf();
    ASSERT_NE(nullptr, dir.Get());

    // A directory is written out with the slash at its end:
    // "file:" + the absolute path, separator turned into '/'.
    EXPECT_STREQ("file:/home/xilong/tmp/uriprobe/",
            SaidOfTheUri(dir).string());

    // A name holding a '%' and a space is escaped, and nothing else about
    // it is: what comes back is the same name, readable as a URI.
    AutoPtr<IFile> named;
    ASSERT_EQ(NOERROR, CFile::New(dir, String("te% st.tst"), IID_IFile,
            (IInterface**)&named));
    EXPECT_STREQ("file:/home/xilong/tmp/uriprobe/te%25%20st.tst",
            SaidOfTheUri(named).string());

    // The empty path is the place the process stands in, and that is a
    // directory, so what is asked of it ends in a slash (HARMONY-3207).
    AutoPtr<IFile> here;
    ASSERT_EQ(NOERROR, CFile::New(String(""), IID_IFile, (IInterface**)&here));
    String said = SaidOfTheUri(here);
    EXPECT_TRUE(said.StartsWith("file:/")) << said.string();
    EXPECT_TRUE(said.EndsWith("/")) << said.string();
}

/**
 * Android FileTest.test_toURI2.
 *
 * A URI is asked of the path as it stands: nothing straightens out the "."
 * and ".." in it, and nothing asks whether such a place is there at all.
 */
TEST(FileTest, TheUriAskedOfAPathIsThePathItStandsAt)
{
    AutoPtr<IFile> f;
    ASSERT_EQ(NOERROR, CFile::New(
            String("/home/xilong/tmp/uriprobe/a/b/c/../d/e/./f"),
            IID_IFile, (IInterface**)&f));
    EXPECT_STREQ("file:/home/xilong/tmp/uriprobe/a/b/c/../d/e/./f",
            SaidOfTheUri(f).string());
}

/**
 * What is written out on its own and what has to be escaped: the letters,
 * the digits and "-._~!$&'()*+,;=:@" and the '/' between the parts go over
 * as they are; everything else is written as the bytes of it, "%25" for a
 * '%' and "%20" for a space among them.
 */
TEST(FileTest, WhatCannotStandInAUriIsWrittenAsTheBytesOfIt)
{
    AutoPtr<IFile> dir = TheDirectoryTheUriIsAskedOf();
    ASSERT_NE(nullptr, dir.Get());

    AutoPtr<IFile> kept;
    ASSERT_EQ(NOERROR, CFile::New(dir, String("a:b@c;d=e&f+g,h$i!j'k(l)m*n~o"),
            IID_IFile, (IInterface**)&kept));
    EXPECT_STREQ("file:/home/xilong/tmp/uriprobe/"
            "a:b@c;d=e&f+g,h$i!j'k(l)m*n~o", SaidOfTheUri(kept).string());

    AutoPtr<IFile> escaped;
    ASSERT_EQ(NOERROR, CFile::New(dir, String("x[y]z{q}|w^s`v\"u<t>u#r?s"),
            IID_IFile, (IInterface**)&escaped));
    EXPECT_STREQ("file:/home/xilong/tmp/uriprobe/"
            "x%5By%5Dz%7Bq%7D%7Cw%5Es%60v%22u%3Ct%3Eu%23r%3Fs",
            SaidOfTheUri(escaped).string());
}
/**
 * The canonical path of a place is the place itself with no ".", no "..",
 * no repeated separator and no symbolic link left in it. A place that is
 * not there is answered too: the longest prefix that is there is resolved
 * and what is left over is put back as it was written.
 *
 * These are the answers the same paths are given on this machine by the
 * file system itself, one for each shape: a dot, a dot dot, repeated
 * separators, a trailing separator, a link, a link at the end of the path,
 * a place that is not there, a dangling link with something under it and a
 * plain file.
 */
TEST(FileTest, TheCanonicalPathOfAPlaceHasNoDotsAndNoLinksInIt)
{
    char rootBuffer[128];
    snprintf(rootBuffer, sizeof(rootBuffer), "/tmp/como-canon-%d", (int)getpid());
    String root(rootBuffer);
    String a = root + String("/a");
    String b = a + String("/b");
    String c = b + String("/c");
    ASSERT_EQ(0, mkdir(root.string(), 0700)) << root.string();
    ASSERT_EQ(0, mkdir(a.string(), 0700)) << a.string();
    ASSERT_EQ(0, mkdir(b.string(), 0700)) << b.string();
    ASSERT_EQ(0, mkdir(c.string(), 0700)) << c.string();

    String file = b + String("/f.txt");
    FILE* fp = fopen(file.string(), "w");
    ASSERT_TRUE(nullptr != fp) << file.string();
    fclose(fp);

    String link = a + String("/link");
    ASSERT_EQ(0, symlink(b.string(), link.string())) << link.string();
    String dangling = a + String("/dangling");
    String nowhere = root + String("/nowhere");
    ASSERT_EQ(0, symlink(nowhere.string(), dangling.string())) << dangling.string();

    struct CanonicalCase
    {
        const char* suffix;
        const char* expected;
    };
    static const CanonicalCase CASES[] = {
        { "/a/b/../b/./c", "/a/b/c" },
        { "//a///b///c", "/a/b/c" },
        { "/a/b/c/", "/a/b/c" },
        { "/a/link", "/a/b" },
        { "/a/link/c", "/a/b/c" },
        { "/a/./b/./", "/a/b" },
        { "/a/b/f.txt", "/a/b/f.txt" },
        { "/a/nonexistent/deep", "/a/nonexistent/deep" },
        { "/a/dangling/x", "/a/dangling/x" },
    };
    for (size_t i = 0; i < sizeof(CASES) / sizeof(CASES[0]); i++) {
        AutoPtr<IFile> f;
        ASSERT_EQ(NOERROR, CFile::New(root + String(CASES[i].suffix),
                IID_IFile, (IInterface**)&f)) << CASES[i].suffix;
        String got;
        ECode ec = f->GetCanonicalPath(got);
        EXPECT_EQ(NOERROR, ec) << CASES[i].suffix;
        EXPECT_STREQ((root + String(CASES[i].expected)).string(), got.string())
            << CASES[i].suffix;
    }

    /**
     * A path longer than a path may be is refused, not cut down to size.
     */
    char tooLong[PATH_MAX + 100];
    memset(tooLong, 'x', sizeof(tooLong) - 1);
    tooLong[sizeof(tooLong) - 1] = '\0';
    AutoPtr<IFile> longFile;
    ASSERT_EQ(NOERROR, CFile::New(String(tooLong), IID_IFile,
            (IInterface**)&longFile));
    String longPath;
    EXPECT_EQ(E_IO_EXCEPTION, longFile->GetCanonicalPath(longPath));

    EXPECT_EQ(0, unlink(file.string()));
    EXPECT_EQ(0, unlink(link.string()));
    EXPECT_EQ(0, unlink(dangling.string()));
    EXPECT_EQ(0, rmdir(c.string()));
    EXPECT_EQ(0, rmdir(b.string()));
    EXPECT_EQ(0, rmdir(a.string()));
    EXPECT_EQ(0, rmdir(root.string()));
}

/**
 * The same run of questions that java.io.File is asked in
 * /home/xilong/hd8t/tmp/jprobe/F67.java, asked of a directory of its own:
 * making a file twice and writing into it, making and removing directories,
 * what a directory holds (and what a file answers when asked what it holds),
 * renaming onto a free name and onto a name already taken, times, hidden, the
 * permission bits, the room that is left, and the canonical path. Changed so
 * that nothing about this machine's own directories leaks in: the answers are
 * only about the names made below.
 */
TEST(FileTest, WhatTheSameRunOfQuestionsIsAnsweredAsItIsByJava)
{
    char base[64];
    snprintf(base, sizeof(base), "/tmp/como_file_%d_XXXXXX", (int)getpid());
    ASSERT_TRUE(nullptr != mkdtemp(base));
    std::string at(base);

    std::vector<std::string> got;

    auto of = [&at](const char* name) -> AutoPtr<IFile> {
        std::string path = at + "/" + name;
        AutoPtr<IFile> f;
        CFile::New(String(path.c_str()), IID_IFile, (IInterface**)&f);
        return f;
    };
    auto sayFlag = [&got](const char* tag, Boolean v) {
        got.push_back(std::string(tag) + "=" + (v ? "true" : "false"));
    };
    auto sayText = [&got](const char* tag, const std::string& v) {
        got.push_back(std::string(tag) + "=" + v);
    };
    auto writeBytes = [](IFile* f, const char* bytes) {
        String path;
        f->GetPath(path);
        FILE* fp = fopen(path.string(), "wb");
        if (nullptr != fp) {
            fwrite(bytes, 1, strlen(bytes), fp);
            fclose(fp);
        }
    };

    // Made twice, and written into.
    AutoPtr<IFile> a = of("a.txt");
    AutoPtr<IFile> missing = of("nothere");
    Boolean flag = false;
    Long len = -1;
    ASSERT_EQ(NOERROR, a->CreateNewFile(flag));
    sayFlag("createNewFile", flag);
    ASSERT_EQ(NOERROR, a->CreateNewFile(flag));
    sayFlag("createNewFile-again", flag);
    EXPECT_EQ(NOERROR, a->Exists(flag));
    sayFlag("exists", flag);
    EXPECT_EQ(NOERROR, a->IsFile(flag));
    sayFlag("isFile", flag);
    EXPECT_EQ(NOERROR, a->IsDirectory(flag));
    sayFlag("isDirectory", flag);
    EXPECT_EQ(NOERROR, a->GetLength(len));
    sayText("length-of-empty", std::to_string(len));
    EXPECT_EQ(NOERROR, missing->GetLength(len));
    sayText("length-of-missing", std::to_string(len));

    writeBytes(a, "hello");
    EXPECT_EQ(NOERROR, a->GetLength(len));
    sayText("length-of-5", std::to_string(len));

    // Directories, one below the other and otherwise.
    AutoPtr<IFile> d1 = of("d1");
    AutoPtr<IFile> d2d3 = of("d2/d3");
    EXPECT_EQ(NOERROR, d1->Mkdir(flag));
    sayFlag("mkdir-absent", flag);
    EXPECT_EQ(NOERROR, d1->Mkdir(flag));
    sayFlag("mkdir-again", flag);
    EXPECT_EQ(NOERROR, d2d3->Mkdir(flag));
    sayFlag("mkdir-nested-without-parent", flag);
    EXPECT_EQ(NOERROR, d2d3->Mkdirs(flag));
    sayFlag("mkdirs-nested", flag);
    EXPECT_EQ(NOERROR, d2d3->Mkdirs(flag));
    sayFlag("mkdirs-again", flag);
    EXPECT_EQ(NOERROR, a->Mkdir(flag));
    sayFlag("mkdir-on-file", flag);

    // What a place holds.
    writeBytes(of("d1/x"), "1");
    writeBytes(of("d1/y"), "2");
    Array<String>* names = nullptr;
    EXPECT_EQ(NOERROR, d1->List(&names));
    std::vector<std::string> listed;
    if (nullptr != names) {
        for (Long i = 0; i < names->GetLength(); i++) {
            String one = (*names)[i];
            listed.push_back((nullptr == one.string()) ? "~" : one.string());
        }
        delete names;
    }
    std::sort(listed.begin(), listed.end());
    sayText("list-count", std::to_string(listed.size()));
    std::string joined;
    for (size_t i = 0; i < listed.size(); i++) {
        joined += (0 == i) ? listed[i] : "," + listed[i];
    }
    sayText("list", joined.empty() ? "~" : joined);

    Array<IFile*>* files = nullptr;
    EXPECT_EQ(NOERROR, d1->ListFiles(&files));
    sayText("listFiles-count",
            (nullptr == files) ? "~" : std::to_string(files->GetLength()));
    if (nullptr != files) {
        delete files;
    }
    // An answer of "nothing" is java's null. This library says it with an array
    // that was handed over but holds nothing, so IsNull() is what stands for
    // java's null here; both are written as "~" below.
    Array<IFile*>* fileOfFile = nullptr;
    EXPECT_EQ(NOERROR, a->ListFiles(&fileOfFile));
    sayText("listFiles-of-file",
            ((nullptr == fileOfFile) || fileOfFile->IsNull()) ? "~" : "not-null");
    if (nullptr != fileOfFile) {
        delete fileOfFile;
    }
    Array<String>* listOfFile = nullptr;
    EXPECT_EQ(NOERROR, a->List(&listOfFile));
    sayText("list-of-file",
            ((nullptr == listOfFile) || listOfFile->IsNull()) ? "~" : "not-null");
    if (nullptr != listOfFile) {
        delete listOfFile;
    }
    /**
     * And the same question asked of a place that is not there, with the
     * listing of files rather than of names: java answers null for both, and
     * this is the one the cases had never asked (B330).
     */
    Array<IFile*>* filesOfMissing = nullptr;
    EXPECT_EQ(NOERROR, missing->ListFiles(&filesOfMissing));
    sayText("listFiles-of-missing",
            ((nullptr == filesOfMissing) || filesOfMissing->IsNull()) ? "~" : "not-null");
    if (nullptr != filesOfMissing) {
        delete filesOfMissing;
    }

    /**
     * The other side of the same question: a directory that is there and holds
     * nothing answers an empty array - [] - and not null. Both answers matter:
     * "nothing to say" (null) and "nothing inside" ([]) are what java tells
     * apart, and a caller that confuses them walks a directory that is not
     * there as if it were empty (B330).
     */
    AutoPtr<IFile> hollow = of("hollow");
    EXPECT_EQ(NOERROR, hollow->Mkdir(flag));
    Array<IFile*>* filesOfHollow = nullptr;
    EXPECT_EQ(NOERROR, hollow->ListFiles(&filesOfHollow));
    sayText("listFiles-of-empty-dir",
            ((nullptr == filesOfHollow) || filesOfHollow->IsNull())
                ? "null" : std::to_string(filesOfHollow->GetLength()));
    if (nullptr != filesOfHollow) {
        delete filesOfHollow;
    }

    Array<String>* listOfMissing = nullptr;
    EXPECT_EQ(NOERROR, missing->List(&listOfMissing));
    sayText("list-of-missing",
            ((nullptr == listOfMissing) || listOfMissing->IsNull()) ? "~" : "not-null");
    if (nullptr != listOfMissing) {
        delete listOfMissing;
    }

    // Removing: a directory that still holds something cannot go, and the one
    // below the last file is what makes it empty enough.
    EXPECT_EQ(NOERROR, d1->Delete(&flag));
    sayFlag("delete-nonempty-dir", flag);
    AutoPtr<IFile> x = of("d1/x");
    EXPECT_EQ(NOERROR, x->Delete(&flag));
    sayFlag("delete-file", flag);
    EXPECT_EQ(NOERROR, x->Delete(&flag));
    sayFlag("delete-file-again", flag);
    EXPECT_EQ(NOERROR, d1->Delete(&flag));
    sayFlag("delete-empty-dir", flag);
    EXPECT_EQ(NOERROR, missing->Delete(&flag));
    sayFlag("delete-missing", flag);

    // Renaming onto a free name and onto a name already taken.
    AutoPtr<IFile> r1 = of("r1.txt");
    AutoPtr<IFile> r2 = of("r2.txt");
    AutoPtr<IFile> r3 = of("r3.txt");
    AutoPtr<IFile> r4 = of("nodir/r4.txt");
    EXPECT_EQ(NOERROR, r1->CreateNewFile(flag));
    EXPECT_EQ(NOERROR, r1->RenameTo(r2, flag));
    sayFlag("rename-to-free", flag);
    EXPECT_EQ(NOERROR, r1->Exists(flag));
    sayFlag("r1-still-there", flag);
    EXPECT_EQ(NOERROR, r2->Exists(flag));
    sayFlag("r2-there", flag);
    EXPECT_EQ(NOERROR, r3->CreateNewFile(flag));
    EXPECT_EQ(NOERROR, r2->RenameTo(r3, flag));
    sayFlag("rename-onto-existing", flag);
    EXPECT_EQ(NOERROR, r2->Exists(flag));
    sayFlag("r2-after", flag);
    EXPECT_EQ(NOERROR, r3->GetLength(len));
    sayText("r3-length", std::to_string(len));
    EXPECT_EQ(NOERROR, r3->RenameTo(r4, flag));
    sayFlag("rename-to-missing-dir", flag);

    // Times.
    AutoPtr<IFile> t = of("t.txt");
    EXPECT_EQ(NOERROR, t->CreateNewFile(flag));
    EXPECT_EQ(NOERROR, t->SetLastModified(1000000000000LL, flag));
    sayFlag("setLastModified", flag);
    Long ms = -1;
    EXPECT_EQ(NOERROR, t->LastModified(ms));
    sayText("lastModified", std::to_string(ms));
    EXPECT_EQ(NOERROR, missing->SetLastModified(1000000000000LL, flag));
    sayFlag("setLastModified-missing", flag);
    EXPECT_EQ(NOERROR, missing->LastModified(ms));
    sayText("lastModified-missing", std::to_string(ms));

    // Hidden is about the name, and it is asked whether or not it is there.
    AutoPtr<IFile> hidden = of(".hidden");
    EXPECT_EQ(NOERROR, hidden->CreateNewFile(flag));
    EXPECT_EQ(NOERROR, hidden->IsHidden(flag));
    sayFlag("isHidden-dot", flag);
    EXPECT_EQ(NOERROR, t->IsHidden(flag));
    sayFlag("isHidden-plain", flag);
    EXPECT_EQ(NOERROR, missing->IsHidden(flag));
    sayFlag("isHidden-missing", flag);

    // What may be done with it.
    EXPECT_EQ(NOERROR, t->CanRead(flag));
    sayFlag("canRead", flag);
    EXPECT_EQ(NOERROR, t->CanWrite(flag));
    sayFlag("canWrite", flag);
    EXPECT_EQ(NOERROR, t->CanExecute(flag));
    sayFlag("canExecute", flag);
    EXPECT_EQ(NOERROR, t->SetReadOnly(flag));
    sayFlag("setReadOnly", flag);
    EXPECT_EQ(NOERROR, t->CanWrite(flag));
    sayFlag("canWrite-after-readonly", flag);
    EXPECT_EQ(NOERROR, t->SetWritable(true, flag));
    sayFlag("setWritable-true", flag);
    EXPECT_EQ(NOERROR, t->CanWrite(flag));
    sayFlag("canWrite-after-setwritable", flag);
    EXPECT_EQ(NOERROR, t->SetExecutable(true, flag));
    sayFlag("setExecutable", flag);
    EXPECT_EQ(NOERROR, t->CanExecute(flag));
    sayFlag("canExecute-after", flag);

    // The room that is left.
    AutoPtr<IFile> baseFile;
    CFile::New(String(at.c_str()), IID_IFile, (IInterface**)&baseFile);
    Long freeSpace = -1;
    Long totalSpace = -1;
    Long usableSpace = -1;
    EXPECT_EQ(NOERROR, baseFile->GetFreeSpace(freeSpace));
    EXPECT_EQ(NOERROR, baseFile->GetTotalSpace(totalSpace));
    EXPECT_EQ(NOERROR, baseFile->GetUsableSpace(usableSpace));
    sayFlag("free-positive", freeSpace > 0);
    sayFlag("total-positive", totalSpace > 0);
    sayFlag("usable-positive", usableSpace > 0);
    sayFlag("usable-at-most-free", usableSpace <= freeSpace);
    sayFlag("free-at-most-total", freeSpace <= totalSpace);

    // The absolute one is a whole path, the canonical one has no dots in it.
    AutoPtr<IFile> dotted = of("d2/../d2");
    AutoPtr<IFile> absolute;
    EXPECT_EQ(NOERROR, dotted->GetAbsoluteFile(absolute));
    EXPECT_EQ(NOERROR, absolute->IsAbsolute(flag));
    sayFlag("absolute-is-absolute", flag);
    String canonical;
    EXPECT_EQ(NOERROR, dotted->GetCanonicalPath(canonical));
    sayFlag("canonical-has-no-dots",
            (nullptr != canonical.string()) && (nullptr != strstr(canonical.string(), "..")));

    static const char* JDK[] = {
        "createNewFile=true",
        "createNewFile-again=false",
        "exists=true",
        "isFile=true",
        "isDirectory=false",
        "length-of-empty=0",
        "length-of-missing=0",
        "length-of-5=5",
        "mkdir-absent=true",
        "mkdir-again=false",
        "mkdir-nested-without-parent=false",
        "mkdirs-nested=true",
        "mkdirs-again=false",
        "mkdir-on-file=false",
        "list-count=2",
        "list=x,y",
        "listFiles-count=2",
        "listFiles-of-file=~",
        "list-of-file=~",
        "listFiles-of-missing=~",
        "listFiles-of-empty-dir=0",
        "list-of-missing=~",
        "delete-nonempty-dir=false",
        "delete-file=true",
        "delete-file-again=false",
        "delete-empty-dir=false",
        "delete-missing=false",
        "rename-to-free=true",
        "r1-still-there=false",
        "r2-there=true",
        "rename-onto-existing=true",
        "r2-after=false",
        "r3-length=0",
        "rename-to-missing-dir=false",
        "setLastModified=true",
        "lastModified=1000000000000",
        "setLastModified-missing=false",
        "lastModified-missing=0",
        "isHidden-dot=true",
        "isHidden-plain=false",
        "isHidden-missing=false",
        "canRead=true",
        "canWrite=true",
        "canExecute=false",
        "setReadOnly=true",
        "canWrite-after-readonly=false",
        "setWritable-true=true",
        "canWrite-after-setwritable=true",
        "setExecutable=true",
        "canExecute-after=true",
        "free-positive=true",
        "total-positive=true",
        "usable-positive=true",
        "usable-at-most-free=true",
        "free-at-most-total=true",
        "absolute-is-absolute=true",
        "canonical-has-no-dots=false",
    };
    ASSERT_EQ(sizeof(JDK) / sizeof(JDK[0]), got.size())
            << "the run answered fewer questions than java was asked";
    for (size_t i = 0; i < got.size(); i++) {
        EXPECT_EQ(std::string(JDK[i]), got[i]) << "line " << i + 1;
    }

    // Leave nothing behind. Delete refuses a null out parameter (the contract
    // says so), so the answer is collected here; t.txt was made read only above
    // and its directory is still writable, which is enough to remove it.
    of("t.txt")->SetWritable(true, flag);
    const char* left[] = {
        ".hidden", "t.txt", "r3.txt", "a.txt", "d1/y", "d1", "d2/d3", "d2", "hollow"
    };
    for (const char* one : left) {
        Boolean gone = false;
        EXPECT_EQ(NOERROR, of(one)->Delete(&gone)) << one;
        EXPECT_TRUE(gone) << one << " was not removed";
    }
    EXPECT_EQ(0, rmdir(at.c_str()));
}

/**
 * What a place says of itself when nothing is asked of the disk: its path, its
 * size in the order of things, whether it stands at the root, and where it
 * stands when the path it was given is not one.
 *
 * The answers are those of JDK 17 on this platform:
 *   toString()            the path it holds
 *   hashCode()            the hash of that path xor 1234321 ("" gives 1234321,
 *                         "/" gives 1234366, "/a" gives 1233795)
 *   isAbsolute()          true when the path begins with the separator, for "/"
 *                         and "//a" as much as for "/a"; false for "" and "a"
 *   getAbsolutePath()     the path of a place that does not stand at the root,
 *                         with the working directory in front of it
 */
TEST(FileTest, WhatAPlaceSaysOfItselfWithoutTheDisk)
{
    struct {
        const char* path;
        const char* name;
        Boolean absolute;
        Long hash;
    } places[] = {
        { "/",     "/",   true,  1234366 },
        { "/a",    "/a",  true,  1233795 },
        { "//a",   "/a",  true,  1233795 },
        { "/tmp/a/", "/tmp/a", true, 1457223435 },
        { "a",     "a",   false, 1234416 },
        { "a/b",   "a/b", false, 1288101 },
        { "",      "",    false, 1234321 },
    };

    for (const auto& place : places) {
        SCOPED_TRACE(place.path);
        AutoPtr<IFile> file;
        ASSERT_EQ(NOERROR, CFile::New(String(place.path), IID_IFile, (IInterface**)&file));
        ASSERT_TRUE(file != nullptr);

        // toString is the path it holds, and the path is what the file system
        // made of what it was given.
        String written;
        ASSERT_EQ(NOERROR, IObject::Probe(file)->ToString(written));
        EXPECT_STREQ(place.name, written.string());

        String path;
        ASSERT_EQ(NOERROR, file->GetPath(path));
        EXPECT_STREQ(place.name, path.string());

        // The same size in the order of things as java's, which is the hash of
        // that path with a constant of its own folded in.
        Long hash = -1;
        ASSERT_EQ(NOERROR, IObject::Probe(file)->GetHashCode(hash));
        EXPECT_EQ(place.hash, hash);

        // And whether it stands at the root.
        Boolean absolute = !place.absolute;
        ASSERT_EQ(NOERROR, file->IsAbsolute(absolute));
        EXPECT_EQ(place.absolute, absolute);
    }

    // Two places that hold the same path are the same size, and two that do
    // not usually are not.
    AutoPtr<IFile> one, another, different;
    ASSERT_EQ(NOERROR, CFile::New(String("/tmp/x"), IID_IFile, (IInterface**)&one));
    ASSERT_EQ(NOERROR, CFile::New(String("/tmp/x"), IID_IFile, (IInterface**)&another));
    ASSERT_EQ(NOERROR, CFile::New(String("/tmp/y"), IID_IFile, (IInterface**)&different));
    Long first = 0, second = 0, third = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(one)->GetHashCode(first));
    ASSERT_EQ(NOERROR, IObject::Probe(another)->GetHashCode(second));
    ASSERT_EQ(NOERROR, IObject::Probe(different)->GetHashCode(third));
    EXPECT_EQ(first, second);
    EXPECT_NE(first, third);

    // A path that is not one is answered with the working directory in front
    // of it, which is what java answers as well.
    AutoPtr<IFile> relative;
    ASSERT_EQ(NOERROR, CFile::New(String("a"), IID_IFile, (IInterface**)&relative));
    String absolutePath;
    ASSERT_EQ(NOERROR, relative->GetAbsolutePath(absolutePath));
    ASSERT_FALSE(absolutePath.IsNull());
    ASSERT_GT(absolutePath.GetLength(), 0);
    EXPECT_EQ(U'/', absolutePath.GetChar(0)) << absolutePath.string();
    EXPECT_TRUE(absolutePath.EndsWith(String("/a"))) << absolutePath.string();
}

// A file of nothing is refused as java refuses it, and a canonical path is
// never asked of nothing. The second half is what a fuzz found (testLlmDevice:
// a path that had gone missing reached the system's canonicalize as a null
// pointer and was taken as a text - UnixFileSystem::Canonicalize0 now refuses
// it, which is covered there rather than here: canonicalize is not on any
// interface a test can reach).
TEST(FileTest, AFileOfNothingIsRefused)
{
    String nothing;
    AutoPtr<IFile> made;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CFile::New(nothing, IID_IFile,
            (IInterface**)&made));
    EXPECT_TRUE(made == nullptr);

    // A parent that is not there is refused as well.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CFile::New(String("x"), (IFile*)nullptr,
            IID_IFile, (IInterface**)&made));

    // A file that is a file still answers where it really stands.
    AutoPtr<IFile> real;
    ASSERT_EQ(NOERROR, CFile::New(String("/tmp"), IID_IFile, (IInterface**)&real));
    String canon;
    ASSERT_EQ(NOERROR, real->GetCanonicalPath(canon));
    EXPECT_STREQ("/tmp", canon.string());
}

// A caller that only wants the file gone passes nothing for the answer: the
// flag has a null default in the contract, and java's delete() answers a
// boolean that a caller may drop. Whether anybody asked must not decide
// whether the file is removed.
TEST(FileTest, AFileIsDeletedWithoutAskingWhetherItWas)
{
    char path[64];
    snprintf(path, sizeof(path), "/tmp/como-was-it-deleted-%d.tmp", (int)getpid());

    AutoPtr<IFile> f;
    ASSERT_EQ(NOERROR, CFile::New(String(path), IID_IFile, (IInterface**)&f));
    ASSERT_NE(nullptr, f.Get());

    Boolean made = false;
    ASSERT_EQ(NOERROR, f->CreateNewFile(made));
    ASSERT_TRUE(made) << "the case needs a file of its own: " << path;

    Boolean here = false;
    ASSERT_EQ(NOERROR, f->Exists(here));
    ASSERT_TRUE(here) << path;

    EXPECT_EQ(NOERROR, f->Delete(nullptr));

    EXPECT_EQ(NOERROR, f->Exists(here));
    EXPECT_FALSE(here) << "the file is still there: it was not deleted because "
                          "nobody asked whether it had been";

    // A file that is not there any more is answered too, not refused.
    EXPECT_EQ(NOERROR, f->Delete(nullptr));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
