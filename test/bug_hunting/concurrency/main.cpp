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

// Bug hunting on what several threads ask of the runtime at once: loading a
// component, reading its metadata, and making an object of it. What one
// thread asks for on its own, several can ask for at the same time, and the
// first of them to find a thing is the one that puts it where the others look
// for it. Nothing may come of it that does not come of one thread asking.

#include "como.core.CCharacter.h"
#include "como.core.ICharacter.h"
#include "como.core.CStringBuilder.h"
#include "como.core.IStringBuilder.h"
#include <comoobj.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <gtest/gtest.h>
#include <dirent.h>
#include <string.h>
#include <atomic>
#include <string>
#include <thread>
#include <vector>

using namespace como;
using como::core::CID_CCharacter;
using como::core::CID_CStringBuilder;
using como::core::ICharacter;
using como::core::IID_ICharacter;
using como::core::IStringBuilder;
using como::core::IID_IStringBuilder;

namespace {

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
    while (nullptr != fgets(line, sizeof(line), f)) {
        if (0 == strncmp(line, "Threads:", 8)) {
            threads = atoi(line + 8);
            break;
        }
    }
    fclose(f);
    return threads;
}

// What a component can be asked about itself, so that what one thread is told
// can be asked of what another is handed.
void AskWhatItIs(
    /* [in] */ IMetaComponent* component)
{
    String name;
    component->GetName(name);

    Integer number = 0;
    if (FAILED(component->GetCoclassNumber(number)) || (number <= 0)) {
        return;
    }

    Array<IMetaCoclass*> all(number);
    if (FAILED(component->GetAllCoclasses(all))) {
        return;
    }
    for (Integer i = 0; i < all.GetLength(); i++) {
        if (nullptr == all[i]) {
            continue;
        }
        String klassName;
        all[i]->GetName(klassName);
    }
}

// What the metadata of a coclass says, so that what one thread is told can be
// compared with what another is told.
String DescriptionOf(
    /* [in] */ const CoclassID& cid)
{
    AutoPtr<IMetaCoclass> klass;
    if (FAILED(CoGetCoclassMetadata(cid, nullptr, klass)) || (nullptr == klass)) {
        return String("not there");
    }

    String name;
    klass->GetName(name);

    Integer intfNumber = 0;
    if (FAILED(klass->GetInterfaceNumber(intfNumber)) || (intfNumber < 0)) {
        return name;
    }

    Array<IMetaInterface*> intfs(intfNumber);
    if (FAILED(klass->GetAllInterfaces(intfs))) {
        return name;
    }

    std::string text(name.string());
    for (Integer i = 0; i < intfs.GetLength(); i++) {
        if (nullptr == intfs[i]) {
            text += "|nothing";
            continue;
        }
        String intfName;
        intfs[i]->GetName(intfName);
        text += "|";
        text += intfName.string();

        Integer methodNumber = 0;
        if (SUCCEEDED(intfs[i]->GetMethodNumber(methodNumber)) && (methodNumber > 0)) {
            Array<IMetaMethod*> methods(methodNumber);
            if (SUCCEEDED(intfs[i]->GetAllMethods(methods))) {
                text += "(";
                text += std::to_string((int)methods.GetLength());
                text += ")";
            }
        }
    }
    return String(text.c_str());
}

}  // namespace

/**
 * The metadata of a coclass, asked for by several threads at once. Whichever
 * of them is the first to read it, they are all told the same thing about it.
 */
TEST(RuntimeConcurrent, TheMetadataAskedForByManyThreadsAtOnce)
{
    const Integer THREADS = 8;
    const Integer ROUNDS = 25;

    String answer;
    {
        // What it is on its own, before any of them ask at once.
        answer = DescriptionOf(CID_CCharacter);
        ASSERT_FALSE(answer.IsEmpty());
    }

    std::atomic<Integer> disagreements(0);
    std::atomic<Integer> failures(0);
    std::vector<std::thread> workers;

    for (Integer t = 0; t < THREADS; t++) {
        workers.push_back(std::thread([&]() {
            for (Integer r = 0; r < ROUNDS; r++) {
                String one = DescriptionOf(CID_CCharacter);
                if (one.IsEmpty()) {
                    failures++;
                    continue;
                }
                if (0 != strcmp(one.string(), answer.string())) {
                    disagreements++;
                }

                // Another one, so that it is not only one coclass that is
                // asked about.
                String other = DescriptionOf(CID_CStringBuilder);
                if (other.IsEmpty()) {
                    failures++;
                }
            }
        }));
    }

    for (std::thread& worker : workers) {
        worker.join();
    }

    EXPECT_EQ(0, (Integer)failures.load());
    EXPECT_EQ(0, (Integer)disagreements.load());
}

/**
 * Objects made by several threads at once, each of them used and then let go
 * of. Nothing is handed out that cannot be used, and nothing is left behind:
 * the files and the threads the runtime had are the ones it has afterwards.
 */
TEST(RuntimeConcurrent, ObjectsMadeByManyThreadsAtOnce)
{
    Integer filesBefore = CountOfOpenFiles();
    Integer threadsBefore = CountOfThreads();

    const Integer THREADS = 8;
    const Integer ROUNDS = 200;

    std::atomic<Integer> failures(0);
    std::atomic<Integer> unusable(0);
    std::vector<std::thread> workers;

    for (Integer t = 0; t < THREADS; t++) {
        workers.push_back(std::thread([&]() {
            for (Integer r = 0; r < ROUNDS; r++) {
                AutoPtr<IInterface> object;
                ECode ec = CoCreateObjectInstance(CID_CCharacter, IID_ICharacter,
                                                  nullptr, (IInterface**)&object);
                if (FAILED(ec)) {
                    failures++;
                    continue;
                }
                if (nullptr == object) {
                    unusable++;
                    continue;
                }

                // It can be asked for what it is, and what it is asked for is
                // the interface it was made for.
                if (nullptr == object->Probe(IID_ICharacter)) {
                    unusable++;
                }

                AutoPtr<IInterface> builder;
                if (SUCCEEDED(CoCreateObjectInstance(CID_CStringBuilder, IID_IStringBuilder,
                                                     nullptr, (IInterface**)&builder)) &&
                        (nullptr != builder)) {
                    if (nullptr == builder->Probe(IID_IStringBuilder)) {
                        unusable++;
                    }
                } else {
                    failures++;
                }
            }
        }));
    }

    for (std::thread& worker : workers) {
        worker.join();
    }

    EXPECT_EQ(0, (Integer)failures.load());
    EXPECT_EQ(0, (Integer)unusable.load());

    // What the process had when it started asking is what it has when it has
    // stopped: no file and no thread is left behind by any of it.
    EXPECT_EQ(threadsBefore, CountOfThreads());
    EXPECT_EQ(filesBefore, CountOfOpenFiles());
}

/**
 * A component asked for by its path and by what is in it, by several threads
 * at once. The first of them to find it is the one that puts it where the
 * others look, and none of them may find half of it.
 */
TEST(RuntimeConcurrent, TheSameComponentAskedForByManyThreadsAtOnce)
{
    const Integer THREADS = 8;
    const Integer ROUNDS = 20;

    std::atomic<Integer> failures(0);
    std::atomic<Integer> empty(0);
    std::vector<std::thread> workers;

    for (Integer t = 0; t < THREADS; t++) {
        workers.push_back(std::thread([&]() {
            for (Integer r = 0; r < ROUNDS; r++) {
                AutoPtr<IMetaComponent> component;
                if (FAILED(CoGetComponentMetadataWithPath(String("libcore.so"), nullptr,
                                                          component))) {
                    failures++;
                    continue;
                }
                if (nullptr == component) {
                    empty++;
                    continue;
                }
                AskWhatItIs(component);
            }
        }));
    }

    for (std::thread& worker : workers) {
        worker.join();
    }

    EXPECT_EQ(0, (Integer)empty.load());
    EXPECT_EQ(0, (Integer)failures.load());
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
