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
#include "como.io.IFile.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CString;
using como::core::ICharSequence;
using como::core::IComparable;
using como::core::IID_ICharSequence;
using como::io::CFile;
using como::io::IFile;
using como::io::IID_IFile;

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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
