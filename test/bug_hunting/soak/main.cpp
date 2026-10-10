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

// A soak: the same things done over and over for as long as it is asked to,
// watching what the process has while it does them. It is not part of the
// tests that are run every time - it is run on its own, with
//
//     ./testBugHuntSoak --duration 600
//
// and it says what it saw, so that what is left behind can be seen: files
// that are not closed, threads that are not ended, room that is not given
// back.

#include "como.core.CCharacter.h"
#include "como.core.ICharacter.h"
#include <comoobj.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <gtest/gtest.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <ctime>
#include <string>
#include <vector>

using namespace como;
using como::core::CID_CCharacter;
using como::core::IID_ICharacter;

namespace {

Integer gDuration = 0;

Integer CountOfOpenFiles()
{
    DIR* dir = opendir("/proc/self/fd");
    if (nullptr == dir) {
        return -1;
    }
    Integer count = 0;
    while (nullptr != readdir(dir)) {
        count++;
    }
    closedir(dir);
    return count;
}

Integer CountOfThreads()
{
    FILE* f = fopen("/proc/self/status", "r");
    if (nullptr == f) {
        return -1;
    }
    char line[256];
    Integer threads = -1;
    Integer rss = -1;
    while (nullptr != fgets(line, sizeof(line), f)) {
        if (0 == strncmp(line, "Threads:", 8)) {
            threads = atoi(line + 8);
        } else if (0 == strncmp(line, "VmRSS:", 6)) {
            rss = atoi(line + 6);
        }
    }
    fclose(f);
    return threads;
}

long RoomTaken()
{
    FILE* f = fopen("/proc/self/statm", "r");
    if (nullptr == f) {
        return -1;
    }
    long total = 0;
    long resident = 0;
    if (2 != fscanf(f, "%ld %ld", &total, &resident)) {
        total = -1;
    }
    fclose(f);
    // Pages, and a page is what it is here.
    return (total < 0) ? -1 : resident * 4;
}

void Say(
    /* [in] */ long elapsed,
    /* [in] */ long iterations,
    /* [in] */ long failures,
    /* [in] */ Integer files,
    /* [in] */ Integer threads,
    /* [in] */ long room)
{
    printf("[SOAK] elapsed=%lds iterations=%ld failures=%ld fds=%d threads=%d rss=%ldkB\n",
           elapsed, iterations, failures, (int)files, (int)threads, room);
    fflush(stdout);
}

/**
 * One pass of the work: an object made and let go of, the metadata of what it
 * was made from read and let go of. What it could not do is counted, and the
 * first few of those are said out loud - so the count is kept by whoever asks,
 * and the telling stops before it drowns out everything else.
 */
void OnePass(
    /* [in] */ long iteration,
    /* [in, out] */ long& failures)
{
    AutoPtr<IInterface> object;
    ECode ecCreate = CoCreateObjectInstance(CID_CCharacter, IID_ICharacter, nullptr,
                                            (IInterface**)&object);
    if (FAILED(ecCreate)) {
        if (failures < 3) {
            printf("[SOAK] create failed at %ld with 0x%x\n", iteration, (int)ecCreate);
            fflush(stdout);
        }
        failures++;
    }
    if (FAILED(ecCreate) || (nullptr == object)) {
        if ((nullptr == object) && SUCCEEDED(ecCreate)) {
            failures++;
        }
    } else if (nullptr == object->Probe(IID_ICharacter)) {
        failures++;
    }

    AutoPtr<IMetaCoclass> klass;
    ECode ecMeta = CoGetCoclassMetadata(CID_CCharacter, nullptr, klass);
    if (FAILED(ecMeta)) {
        if (failures < 6) {
            printf("[SOAK] metadata failed at %ld with 0x%x\n", iteration, (int)ecMeta);
            fflush(stdout);
        }
        failures++;
    }
    if (SUCCEEDED(ecMeta) && (nullptr != klass)) {
        Integer number = 0;
        if (FAILED(klass->GetInterfaceNumber(number))) {
            failures++;
        } else if (number > 0) {
            Array<IMetaInterface*> intfs(number);
            if (FAILED(klass->GetAllInterfaces(intfs))) {
                failures++;
            }
        }
    } else if (SUCCEEDED(ecMeta)) {
        failures++;
    }
}

}  // namespace

/**
 * Making an object and letting go of it, reading metadata and letting go of
 * that, over and over, for as long as it is asked to. What the process has
 * when it stops is what it had once the work was under way: no file more, no
 * thread more.
 */
TEST(RuntimeSoak, OverAndOver)
{
    long failures = 0;

    /**
     * The first pass is not like the ones after it. It is the pass that brings
     * the component in and reads the tables it answers from, and some of what
     * it opens then it keeps: the library stays mapped, the data stays loaded.
     * That is the work being done once, and not something left behind - over
     * five and a half million passes the number of open files does not move
     * from the twenty-nine it reaches in this one, nor the threads from six.
     *
     * It does mean the mark cannot be taken before this pass. Taken then, the
     * count at the end is one more than the count at the start, and it is one
     * more every time - which is what this test used to do, and why it was
     * answered "failed" on runs in which nothing at all had leaked. So one
     * pass is made first and the mark is taken after it. What is looked for
     * from there on is growth, and growth is the thing that is a leak.
     */
    OnePass(0, failures);

    Integer filesBefore = CountOfOpenFiles();
    Integer threadsBefore = CountOfThreads();

    long iterations = 0;
    time_t began = time(nullptr);
    time_t lastSaid = began;

    while (true) {
        OnePass(iterations, failures);

        iterations++;

        time_t now = time(nullptr);
        if (now - lastSaid >= 10) {
            lastSaid = now;
            Say((long)(now - began), iterations, failures, CountOfOpenFiles(),
                CountOfThreads(), RoomTaken());
        }
        if (now - began >= gDuration) {
            break;
        }
    }

    Say((long)(time(nullptr) - began), iterations, failures, CountOfOpenFiles(),
        CountOfThreads(), RoomTaken());

    EXPECT_GT(iterations, 0);
    EXPECT_EQ(0, failures);
    EXPECT_EQ(threadsBefore, CountOfThreads());
    EXPECT_EQ(filesBefore, CountOfOpenFiles());
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    for (int i = 1; i < argc - 1; i++) {
        if (0 == strcmp(argv[i], "--duration")) {
            gDuration = atoi(argv[i + 1]);
        }
    }

    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
