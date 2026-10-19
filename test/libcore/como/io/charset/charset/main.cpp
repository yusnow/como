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

#include "como/io/charset/CharsetFactory.h"
#include "como.io.charset.ICharset.h"
#include <como/core/Thread.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <atomic>
#include <cstring>

using namespace como;
using como::core::IID_IThread;
using como::core::IThread;
using como::core::Thread;
using como::io::charset::CharsetFactory;
using como::io::charset::ICharset;

TEST(CharsetTest, TestNonstandardCharsetName)
{
    AutoPtr<ICharset> cs;
    CharsetFactory::ForName("UTF8", cs);
    EXPECT_TRUE(cs != nullptr);
    String name;
    cs->GetName(name);
    EXPECT_STREQ("UTF-8", name.string());

    AutoPtr<ICharset> cs2;
    CharsetFactory::ForName("UTF8", cs2);
    EXPECT_TRUE(cs2 != nullptr);
}

//-------------------------------------------------------------------------
// The one name that Charset keeps on its own, without any lock held, is read
// out of a field and a reference is added to what it points at afterwards.
// While one thread is between those two steps another may write over the
// field, and writing over it lets go of what was there - which for the entry
// in that field is the last reference there is. What is asked here is whether
// a thread can be handed an entry that is already gone.
//-------------------------------------------------------------------------
static std::atomic<Integer> sRefused(0);
static std::atomic<Integer> sAnsweredWrong(0);

class Asker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        const char* asked = mSecond ? "ISO-8859-1" : "UTF-8";
        for (Integer i = 0; i < sAsks; i++) {
            AutoPtr<ICharset> cs;
            ECode ec = CharsetFactory::ForName(asked, cs);
            if (FAILED(ec) || nullptr == cs) {
                sRefused++;
                continue;
            }
            String answered;
            cs->GetName(answered);
            if (nullptr == answered.string() ||
                    0 != strcmp(answered.string(), asked)) {
                sAnsweredWrong++;
            }
        }
        return NOERROR;
    }

    Boolean mSecond = false;
    static Integer sAsks;
};

COMO_INTERFACE_IMPL_1(Asker, Thread, IThread);

Integer Asker::sAsks = 0;

TEST(CharsetTest, WhatIsAskedOfTheOneNameItKeepsOnItsOwn)
{
    AutoPtr<ICharset> warm;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", warm));
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("ISO-8859-1", warm));

    const Integer THREADS = 8;
    Asker::sAsks = 100000;

    AutoPtr<Asker> askers[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        askers[i] = new Asker();
        askers[i]->Constructor();
        askers[i]->mSecond = (0 == (i & 1));
    }
    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, askers[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        askers[i]->Join(60000);
    }

    EXPECT_EQ(0, sRefused.load());
    EXPECT_EQ(0, sAnsweredWrong.load());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
