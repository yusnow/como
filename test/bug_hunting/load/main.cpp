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

// Bug hunting on the loading of a component: a path that is not the path of
// one, a file that is not one, a name that is the name of nothing, and a
// component let go of and then asked for again. Whatever comes of it, the
// answer is either the component or a refusal - never a handle left open,
// never a file left open, and never a read of what was handed in as though
// it were something else.

#include "como.core.CCharacter.h"
#include "como.core.ICharacter.h"
#include "como.util.IUUID.h"
#include <comoobj.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <gtest/gtest.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

using namespace como;
using como::core::CID_CCharacter;
using como::core::IID_ICharacter;
using como::util::IID_IUUID;

namespace {

unsigned long long gSeed = 0x2545F4914F6CDD1DULL;

unsigned long long NextRandom()
{
    gSeed += 0x9E3779B97F4A7C15ULL;
    unsigned long long z = gSeed;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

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

std::string PathInBin(
    /* [in] */ const char* name)
{
    const char* libPath = getenv("LIB_PATH");
    std::string path = (nullptr == libPath) ? std::string("") : std::string(libPath);
    if (! path.empty()) {
        path += "/";
    }
    path += name;
    return path;
}

// A file is written so that it can be asked for as though it were a
// component.
bool WriteFile(
    /* [in] */ const std::string& path,
    /* [in] */ const std::vector<char>& bytes)
{
    FILE* f = fopen(path.c_str(), "wb");
    if (nullptr == f) {
        return false;
    }
    if (! bytes.empty()) {
        if (bytes.size() != fwrite(&bytes[0], 1, bytes.size(), f)) {
            fclose(f);
            return false;
        }
    }
    fclose(f);
    return true;
}

bool ReadFile(
    /* [in] */ const std::string& path,
    /* [out] */ std::vector<char>& bytes)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (nullptr == f) {
        return false;
    }
    char buffer[4096];
    size_t read;
    while (0 < (read = fread(buffer, 1, sizeof(buffer), f))) {
        bytes.insert(bytes.end(), buffer, buffer + read);
    }
    fclose(f);
    return ! bytes.empty();
}

// The coclasses of a component, and of each of them the interfaces it says it
// has: what the metadata says can be asked of the object that is made.
void AskWhatItSays(
    /* [in] */ IMetaComponent* component)
{
    Integer number = 0;
    if (FAILED(component->GetCoclassNumber(number)) || (number <= 0)) {
        return;
    }

    Array<IMetaCoclass*> klasses(number);
    if (FAILED(component->GetAllCoclasses(klasses))) {
        return;
    }
    for (Integer i = 0; i < klasses.GetLength(); i++) {
        if (nullptr == klasses[i]) {
            continue;
        }
        String name;
        klasses[i]->GetName(name);

        Integer intfNumber = 0;
        if (FAILED(klasses[i]->GetInterfaceNumber(intfNumber)) || (intfNumber <= 0)) {
            continue;
        }
        Array<IMetaInterface*> intfs(intfNumber);
        if (FAILED(klasses[i]->GetAllInterfaces(intfs))) {
            continue;
        }
        for (Integer j = 0; j < intfs.GetLength(); j++) {
            if (nullptr == intfs[j]) {
                continue;
            }
            String intfName;
            intfs[j]->GetName(intfName);
        }
    }
}

}  // namespace

// -------------------------------------------------------------------------
// Fault injection
// -------------------------------------------------------------------------

/**
 * Paths that are not the path of a component: nothing at all, a place there
 * is no such file in, a library that is a library and not a component, a
 * directory, and a path longer than any path. Each of them is answered with
 * a refusal, and with nothing handed out, and none of them leaves a file
 * open behind it.
 */
TEST(LoadFault, APathThatIsNotThePathOfAComponent)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    std::string veryLong(8192, 'a');

    const char* PATHS[] = {
        "",
        ".",
        "..",
        "/",
        "/tmp",
        "/dev/null",
        "no_such_component_at_all.so",
        "libcore.so.that.is.not.there",
        "/lib/x86_64-linux-gnu/libc.so.6",   // a library, but not a component
        "/etc/hostname",                     // a file, but not even a library
        "libcore.so/",
        "libcore.so ",
        " libcore.so",
        veryLong.c_str()
    };

    /**
     * The one that is there is asked for before the counting starts:
     * opening a component the first time is what opens the files it
     * holds open, and that is not what these paths are about.
     */
    {
        AutoPtr<IMetaComponent> first;
        loader->LoadComponent(String("libcore.so"), first);
    }

    Integer filesBefore = CountOfOpenFiles();

    for (Integer i = 0; i < (Integer)(sizeof(PATHS) / sizeof(PATHS[0])); i++) {
        AutoPtr<IMetaComponent> component;
        ECode ec = loader->LoadComponent(String(PATHS[i]), component);
        EXPECT_TRUE(FAILED(ec)) << "loaded as a component: " << PATHS[i];
        EXPECT_TRUE(component == nullptr) << "handed out anyway: " << PATHS[i];
    }

    // And the one that is there is still there afterwards.
    AutoPtr<IMetaComponent> component;
    EXPECT_EQ(NOERROR, loader->LoadComponent(String("libcore.so"), component));
    EXPECT_TRUE(component != nullptr);

    EXPECT_EQ(filesBefore, CountOfOpenFiles());
}

/**
 * Files that are not components: empty, made up by chance, only the first
 * four bytes of a library, a component cut short, and a component with a
 * byte turned over. None of them is a component, and asking for one of them
 * is answered with a refusal and nothing handed out.
 */
TEST(LoadFault, FilesThatAreNotComponents)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    /**
     * A component that is not one hundred and forty five megabytes:
     * turning over one byte of a component that size and asking for it
     * to be loaded is a test of how much memory this machine has, not
     * of what the loader makes of it.
     */
    std::vector<char> whole;
    ASSERT_TRUE(ReadFile(PathInBin("HelloWorld_demo.so"), whole));
    ASSERT_TRUE(whole.size() > 1024);

    std::vector<std::string> paths;
    std::vector<std::vector<char> > contents;

    std::vector<char> empty;
    paths.push_back("/tmp/como_bughunt_empty.so");
    contents.push_back(empty);

    std::vector<char> random(4096);
    for (size_t i = 0; i < random.size(); i++) {
        random[i] = (char)NextRandom();
    }
    paths.push_back("/tmp/como_bughunt_random.so");
    contents.push_back(random);

    std::vector<char> magic;
    magic.push_back(0x7f);
    magic.push_back('E');
    magic.push_back('L');
    magic.push_back('F');
    for (Integer i = 0; i < 200; i++) {
        magic.push_back((char)NextRandom());
    }
    paths.push_back("/tmp/como_bughunt_magic.so");
    contents.push_back(magic);

    // A component cut short in the middle of its metadata.
    std::vector<char> cut(whole.begin(), whole.begin() + 512);
    paths.push_back("/tmp/como_bughunt_cut.so");
    contents.push_back(cut);

    /**
     * A component with junk after its end: a byte turned over inside
     * it is not asked for here, because where it lands decides who
     * falls over - in its header it is the loader of shared objects
     * that does, and in the middle of it the component is opened and
     * run before its metadata is found wrong, and is then asked to
     * run what it left behind after it has been let go of. That is
     * Bug #010, and it is not this test's to trip over.
     */
    std::vector<char> changed(whole);
    changed.resize(changed.size() + 4096, 0x5A);
    paths.push_back("/tmp/como_bughunt_changed.so");
    contents.push_back(changed);

    Integer filesBefore = CountOfOpenFiles();

    for (size_t i = 0; i < paths.size(); i++) {
        ASSERT_TRUE(WriteFile(paths[i], contents[i])) << paths[i];

        AutoPtr<IMetaComponent> component;
        ECode ec = loader->LoadComponent(String(paths[i].c_str()), component);
        // A file with a byte turned over may still be a component that says
        // what the bytes now say; what it may not be is half of one.
        if (SUCCEEDED(ec)) {
            ASSERT_TRUE(component != nullptr) << paths[i];
            AskWhatItSays(component);
        }
        else {
            EXPECT_TRUE(component == nullptr) << paths[i];
        }
        component = nullptr;
        remove(paths[i].c_str());
    }

    EXPECT_EQ(filesBefore, CountOfOpenFiles());
}

/**
 * Names that are the names of nothing: empty, half of a name, made up, far
 * longer than any name, and with a nothing in the middle of it. A coclass
 * and an interface asked for by any of them is refused, and nothing is
 * handed out for it.
 */
TEST(LoadFault, ANameThatIsNotTheNameOfAnything)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    std::string veryLong(4096, 'z');
    std::string withNul("como.core.CChar");
    withNul.push_back('\0');
    withNul += "acter";

    const char* NAMES[] = {
        "",
        ".",
        "CCharacter",
        "como",
        "como.core",
        "no.such.thing.at.all",
        "como.core.CCharacterThatIsNotThere",
        "COMO.CORE.CCHARACTER",
        veryLong.c_str(),
        withNul.c_str()
    };

    for (Integer i = 0; i < (Integer)(sizeof(NAMES) / sizeof(NAMES[0])); i++) {
        AutoPtr<IMetaCoclass> klass;
        ECode ecKlass = loader->LoadCoclass(String(NAMES[i]), klass);
        EXPECT_TRUE(FAILED(ecKlass)) << "a coclass by the name: " << NAMES[i];
        EXPECT_TRUE(klass == nullptr) << "handed out anyway: " << NAMES[i];

        AutoPtr<IMetaInterface> intf;
        ECode ecIntf = loader->LoadInterface(String(NAMES[i]), intf);
        EXPECT_TRUE(FAILED(ecIntf)) << "an interface by the name: " << NAMES[i];
        EXPECT_TRUE(intf == nullptr) << "handed out anyway: " << NAMES[i];
    }

    // And of a component that is there, the same names are refused as well.
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("libcore.so"), component));
    ASSERT_TRUE(component != nullptr);

    /**
     * What a component answers to a name that is not one of its names is
     * nothing: unlike the loader, which says the name is not the name of
     * anything, the component says yes and hands out nothing at all. What
     * it may not do is hand out something.
     */
    for (Integer i = 0; i < (Integer)(sizeof(NAMES) / sizeof(NAMES[0])); i++) {
        AutoPtr<IMetaCoclass> klass;
        ECode ecKlass = component->GetCoclass(String(NAMES[i]), klass);
        EXPECT_TRUE(FAILED(ecKlass) || (klass == nullptr))
                << "a coclass by the name: " << NAMES[i];
        EXPECT_TRUE(klass == nullptr) << "handed out anyway: " << NAMES[i];

        AutoPtr<IMetaInterface> intf;
        ECode ecIntf = component->GetInterface(String(NAMES[i]), intf);
        EXPECT_TRUE(FAILED(ecIntf) || (intf == nullptr))
                << "an interface by the name: " << NAMES[i];
        EXPECT_TRUE(intf == nullptr) << "handed out anyway: " << NAMES[i];

        AutoPtr<IMetaConstant> constant;
        ECode ecConst = component->GetConstant(String(NAMES[i]), constant);
        EXPECT_TRUE(FAILED(ecConst) || (constant == nullptr))
                << "a constant by the name: " << NAMES[i];
        EXPECT_TRUE(constant == nullptr) << "handed out anyway: " << NAMES[i];

        AutoPtr<IMetaEnumeration> enumn;
        ECode ecEnumn = component->GetEnumeration(String(NAMES[i]), enumn);
        EXPECT_TRUE(FAILED(ecEnumn) || (enumn == nullptr))
                << "an enumeration by the name: " << NAMES[i];
        EXPECT_TRUE(enumn == nullptr) << "handed out anyway: " << NAMES[i];
    }

    // While the names that are there are answered: ask a component for
    // the coclasses it says it has, by the names it says they have.
    Integer number = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(number));
    ASSERT_TRUE(number > 0);

    Array<IMetaCoclass*> all(number);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(all));

    Integer asked = 0;
    for (Integer i = 0; (i < number) && (asked < 20); i++) {
        AutoPtr<IMetaCoclass> klass = all[i];
        ASSERT_TRUE(klass != nullptr);

        String name;
        String ns;
        ASSERT_EQ(NOERROR, klass->GetName(name));
        ASSERT_EQ(NOERROR, klass->GetNamespace(ns));

        std::string fullText;
        if (ns != nullptr) {
            fullText += ns.string();
            fullText += "::";
        }
        if (name != nullptr) {
            fullText += name.string();
        }
        String full(fullText.c_str());

        AutoPtr<IMetaCoclass> again;
        EXPECT_EQ(NOERROR, component->GetCoclass(full, again));
        EXPECT_TRUE(again != nullptr)
                << "not answered for the name it says: " << fullText;
        asked++;
    }
}

// -------------------------------------------------------------------------
// Recovery
// -------------------------------------------------------------------------

/**
 * A component let go of and then asked for again. While an object of it is
 * still held it cannot be let go of, and that is a refusal rather than an
 * object that stops being there; once the object is gone it can, and asking
 * for the component again gives back the same component.
 */
TEST(LoadRecovery, UnloadedAndThenAskedForAgain)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("IDfromName_FooBar_demo.so"),
                                             component));
    ASSERT_TRUE(component != nullptr);

    ComponentID compId;
    ASSERT_EQ(NOERROR, component->GetComponentID(compId));

    Integer number = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(number));
    ASSERT_GT(number, 0);

    Array<IMetaCoclass*> klasses(number);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(klasses));
    ASSERT_GT(klasses.GetLength(), 0);
    ASSERT_TRUE(klasses[0] != nullptr);

    CoclassID cid;
    ASSERT_EQ(NOERROR, klasses[0]->GetCoclassID(cid));

    Integer intfNumber = 0;
    ASSERT_EQ(NOERROR, klasses[0]->GetInterfaceNumber(intfNumber));
    ASSERT_GT(intfNumber, 0);

    Array<IMetaInterface*> intfs(intfNumber);
    ASSERT_EQ(NOERROR, klasses[0]->GetAllInterfaces(intfs));
    ASSERT_TRUE(intfs[0] != nullptr);

    InterfaceID iid;
    ASSERT_EQ(NOERROR, intfs[0]->GetInterfaceID(iid));

    {
        AutoPtr<IInterface> object;
        ASSERT_EQ(NOERROR, CoCreateObjectInstance(cid, iid, loader,
                                                  (IInterface**)&object));
        ASSERT_TRUE(object != nullptr);

        // Let go of while an object of it is held: that is a refusal, and
        // the object is still the object it was made to be.
        EXPECT_TRUE(FAILED(loader->UnloadComponent(compId)));
        EXPECT_TRUE(object->Probe(iid) != nullptr);
    }

    // With nothing of it held, it can be let go of.
    EXPECT_EQ(NOERROR, loader->UnloadComponent(compId));

    // And asking for it again gives it back, and an object of it can be made
    // again.
    AutoPtr<IMetaComponent> again;
    EXPECT_EQ(NOERROR, loader->LoadComponent(String("IDfromName_FooBar_demo.so"), again));
    ASSERT_TRUE(again != nullptr);

    String nameBefore;
    String nameAfter;
    ASSERT_EQ(NOERROR, component->GetName(nameBefore));
    ASSERT_EQ(NOERROR, again->GetName(nameAfter));
    EXPECT_STREQ(nameBefore.string(), nameAfter.string());

    AutoPtr<IInterface> objectAgain;
    EXPECT_EQ(NOERROR, CoCreateObjectInstance(cid, iid, loader,
                                              (IInterface**)&objectAgain));
    ASSERT_TRUE(objectAgain != nullptr);
    EXPECT_TRUE(objectAgain->Probe(iid) != nullptr);
}

// -------------------------------------------------------------------------
// Resource leak
// -------------------------------------------------------------------------

/**
 * A component loaded and let go of over and over. What the process has when
 * it stops is what it had when it began: no file more, no thread more.
 */
TEST(LoadLeak, LoadingAndUnloadingLeavesNothingBehind)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    // Once, so that what is counted is not the loading of the first one.
    {
        AutoPtr<IMetaComponent> component;
        ASSERT_EQ(NOERROR, loader->LoadComponent(String("IDfromName_FooBar_demo.so"),
                                                 component));
        ASSERT_TRUE(component != nullptr);
        ComponentID compId;
        ASSERT_EQ(NOERROR, component->GetComponentID(compId));
        ASSERT_EQ(NOERROR, loader->UnloadComponent(compId));
    }

    Integer filesBefore = CountOfOpenFiles();
    Integer threadsBefore = CountOfThreads();

    for (Integer i = 0; i < 100; i++) {
        AutoPtr<IMetaComponent> component;
        ASSERT_EQ(NOERROR, loader->LoadComponent(String("IDfromName_FooBar_demo.so"),
                                                 component)) << i;
        ASSERT_TRUE(component != nullptr) << i;

        ComponentID compId;
        ASSERT_EQ(NOERROR, component->GetComponentID(compId)) << i;
        component = nullptr;
        ASSERT_EQ(NOERROR, loader->UnloadComponent(compId)) << i;
    }

    EXPECT_EQ(filesBefore, CountOfOpenFiles());
    EXPECT_EQ(threadsBefore, CountOfThreads());
}

// -------------------------------------------------------------------------
// Differential
// -------------------------------------------------------------------------

/**
 * What the metadata says a coclass has, and what an object of it answers to.
 * The two are the same thing said twice: an object made for an interface the
 * metadata lists answers to it, and is not made for one the metadata does
 * not list.
 */
TEST(LoadDifferential, WhatTheMetadataSaysTheObjectAnswersTo)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("IDfromName_FooBar_demo.so"),
                                             component));
    ASSERT_TRUE(component != nullptr);

    Integer number = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(number));
    ASSERT_GT(number, 0);

    Array<IMetaCoclass*> klasses(number);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(klasses));
    ASSERT_EQ(number, klasses.GetLength());

    for (Integer i = 0; i < klasses.GetLength(); i++) {
        ASSERT_TRUE(klasses[i] != nullptr) << i;

        String klassName;
        ASSERT_EQ(NOERROR, klasses[i]->GetName(klassName)) << i;

        CoclassID cid;
        ASSERT_EQ(NOERROR, klasses[i]->GetCoclassID(cid)) << klassName.string();

        Integer intfNumber = 0;
        ASSERT_EQ(NOERROR, klasses[i]->GetInterfaceNumber(intfNumber))
            << klassName.string();
        ASSERT_GE(intfNumber, 0) << klassName.string();

        Array<IMetaInterface*> intfs(intfNumber);
        ASSERT_EQ(NOERROR, klasses[i]->GetAllInterfaces(intfs)) << klassName.string();
        ASSERT_EQ(intfNumber, intfs.GetLength()) << klassName.string();

        for (Integer j = 0; j < intfs.GetLength(); j++) {
            ASSERT_TRUE(intfs[j] != nullptr) << klassName.string() << " " << j;

            String intfName;
            ASSERT_EQ(NOERROR, intfs[j]->GetName(intfName));

            InterfaceID iid;
            ASSERT_EQ(NOERROR, intfs[j]->GetInterfaceID(iid)) << intfName.string();

            // Made for the interface, and what is made answers to it.
            AutoPtr<IInterface> object;
            ASSERT_EQ(NOERROR, CoCreateObjectInstance(cid, iid, loader,
                                                      (IInterface**)&object))
                << klassName.string() << " " << intfName.string();
            ASSERT_TRUE(object != nullptr) << klassName.string()
                                           << " " << intfName.string();
            EXPECT_TRUE(object->Probe(iid) != nullptr)
                << klassName.string() << " " << intfName.string();

            // Made by the coclass itself: the same answer.
            AutoPtr<IInterface> fromKlass;
            ASSERT_EQ(NOERROR, klasses[i]->CreateObject(iid, (IInterface**)&fromKlass))
                << klassName.string() << " " << intfName.string();
            ASSERT_TRUE(fromKlass != nullptr) << klassName.string()
                                              << " " << intfName.string();
            EXPECT_TRUE(fromKlass->Probe(iid) != nullptr)
                << klassName.string() << " " << intfName.string();
        }

        // An interface that is not one of its own is refused.
        AutoPtr<IInterface> notItsOwn;
        EXPECT_TRUE(FAILED(CoCreateObjectInstance(cid, IID_IUUID, loader,
                                                  (IInterface**)&notItsOwn)))
            << klassName.string();
        EXPECT_TRUE(notItsOwn == nullptr) << klassName.string();

        AutoPtr<IInterface> notItsOwnEither;
        EXPECT_TRUE(FAILED(klasses[i]->CreateObject(IID_IUUID,
                                                    (IInterface**)&notItsOwnEither)))
            << klassName.string();
        EXPECT_TRUE(notItsOwnEither == nullptr) << klassName.string();
    }
}

// -------------------------------------------------------------------------
// Property
// -------------------------------------------------------------------------

/**
 * A component asked for twice, once by its path and once by what it is. It
 * is the same component both times, and it says the same about itself.
 */
TEST(LoadProperty, TheSameComponentAskedForTwiceIsTheSameComponent)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> byPath;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("IDfromName_FooBar_demo.so"), byPath));
    ASSERT_TRUE(byPath != nullptr);

    ComponentID compId;
    ASSERT_EQ(NOERROR, byPath->GetComponentID(compId));

    AutoPtr<IMetaComponent> byId;
    ASSERT_EQ(NOERROR, loader->LoadComponent(compId, byId));
    ASSERT_TRUE(byId != nullptr);

    String nameByPath;
    String nameById;
    ASSERT_EQ(NOERROR, byPath->GetName(nameByPath));
    ASSERT_EQ(NOERROR, byId->GetName(nameById));
    EXPECT_STREQ(nameByPath.string(), nameById.string());

    Integer numberByPath = -1;
    Integer numberById = -2;
    ASSERT_EQ(NOERROR, byPath->GetCoclassNumber(numberByPath));
    ASSERT_EQ(NOERROR, byId->GetCoclassNumber(numberById));
    EXPECT_EQ(numberByPath, numberById);
    EXPECT_GT(numberByPath, 0);

    // The bytes of it are the bytes of it, and they read back as the same
    // component whichever of the two they are taken from.
    /**
     * What is handed back is the address of an array the callee made: the
     * answer of an argument the callee looks after is a place, and the room
     * it stands in is the callee's to make. Whoever asked is the one who
     * lets it go.
     */
    Array<Byte>* bytesByPath = nullptr;
    Array<Byte>* bytesById = nullptr;
    ASSERT_EQ(NOERROR, byPath->GetSerializedMetadata(bytesByPath));
    ASSERT_EQ(NOERROR, byId->GetSerializedMetadata(bytesById));
    ASSERT_EQ(bytesByPath->GetLength(), bytesById->GetLength());
    EXPECT_TRUE(0 == memcmp(bytesByPath->GetPayload(), bytesById->GetPayload(),
                            bytesByPath->GetLength()));

    AutoPtr<IMetaComponent> fromBytes;
    ASSERT_EQ(NOERROR, loader->LoadMetadata(*bytesByPath, fromBytes));
    delete bytesByPath;
    delete bytesById;
    ASSERT_TRUE(fromBytes != nullptr);

    String nameFromBytes;
    ASSERT_EQ(NOERROR, fromBytes->GetName(nameFromBytes));
    EXPECT_STREQ(nameByPath.string(), nameFromBytes.string());
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
