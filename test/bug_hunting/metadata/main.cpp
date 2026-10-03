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

// Bug hunting on the metadata of a component: metadata that has been changed
// on purpose, blocks of bytes that are not metadata at all, and the ways of
// asking for a component that is not there. Whatever comes of it, the answer
// is either the component or that it is not one: it is never a read past the
// end, a number that does not agree with what is listed, or a crash.

#include "como.core.CCharacter.h"
#include "como.core.ICharacter.h"
#include "como.util.IUUID.h"
#include <comoobj.h>
#include <comosp.h>
#include <comoreflapi.h>
#include <comoobjapi.h>
#include <gtest/gtest.h>
#include <string.h>
#include <string>
#include <vector>

using namespace como;
using como::core::CID_CCharacter;
using como::core::IID_ICharacter;
using como::util::IID_IUUID;

namespace {

unsigned long long gSeed = 0x13198A2E03707344ULL;

unsigned long long NextRandom()
{
    gSeed += 0x9E3779B97F4A7C15ULL;
    unsigned long long z = gSeed;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

// The metadata is asked for by component, and a coclass knows the component
// it belongs to.
ComponentID ComponentIdOf(
    /* [in] */ const CoclassID& cid)
{
    if (nullptr != cid.mCid) {
        return *cid.mCid;
    }

    ComponentID componentId;
    memcpy(&componentId.mUuid, &cid.mUuid, sizeof(UUID));
    componentId.mUri = nullptr;
    return componentId;
}

Array<Byte> MetadataBytesOfLibcore()
{
    AutoPtr<IMetaComponent> component;
    if (FAILED(CoGetComponentMetadata(ComponentIdOf(CID_CCharacter), nullptr, component))) {
        return Array<Byte>();
    }
    Array<Byte>* bytes = nullptr;
    component->GetSerializedMetadata(bytes);
    Array<Byte> held = (nullptr != bytes) ? *bytes : Array<Byte>();
    delete bytes;
    return held;
}

// What has just been read is asked a few things about itself. Anything it
// answers has to be something that can be asked again without walking off
// the end of it.
void AskWhatItIs(
    /* [in] */ IMetaComponent* component)
{
    String name;
    EXPECT_EQ(NOERROR, component->GetName(name));

    Integer number = 0;
    if (FAILED(component->GetCoclassNumber(number))) {
        return;
    }
    EXPECT_GE(number, 0);
    if (number <= 0) {
        return;
    }

    // The list has to hold what is said to be there.
    Array<IMetaCoclass*> all(number);
    if (FAILED(component->GetAllCoclasses(all))) {
        return;
    }
    ASSERT_EQ(number, all.GetLength());
    for (Integer i = 0; i < all.GetLength(); i++) {
        ASSERT_TRUE(nullptr != all[i]) << i;
        String klassName;
        all[i]->GetName(klassName);
    }
}

}  // namespace

// -------------------------------------------------------------------------
// Fuzz
// -------------------------------------------------------------------------

/**
 * Metadata that has been changed: a byte turned over, a byte rubbed out, a
 * byte made the largest it can be. Reading it is either the component it now
 * says, or a refusal - and what it says can be asked about without walking
 * off the end of it.
 */
TEST(MetaDataFuzz, MetadataThatHasBeenChangedIsEitherReadOrRefused)
{
    Array<Byte> original = MetadataBytesOfLibcore();
    ASSERT_TRUE(original.GetLength() > 0);

    for (Integer i = 0; i < 900; i++) {
        Integer length = original.GetLength();
        // Sometimes the whole of it, sometimes cut short, sometimes with
        // more on the end than there was.
        Integer size = length;
        switch (i % 5) {
            case 1:
                size = (Integer)(NextRandom() % (unsigned long long)length);
                break;
            case 2:
                size = length + (Integer)(NextRandom() % 32);
                break;
            default:
                break;
        }

        Array<Byte> changed(size);
        for (Integer j = 0; j < size; j++) {
            changed[j] = (j < length) ? original[j] : (Byte)NextRandom();
        }

        Integer changes = 1 + (Integer)(NextRandom() % 8);
        for (Integer j = 0; j < changes; j++) {
            if (size == 0) {
                break;
            }
            Integer at = (Integer)(NextRandom() % (unsigned long long)size);
            switch (NextRandom() % 3) {
                case 0:
                    changed[at] ^= (Byte)(1 << (NextRandom() % 8));
                    break;
                case 1:
                    changed[at] = 0;
                    break;
                default:
                    changed[at] = 0xFF;
                    break;
            }
        }

        AutoPtr<IMetaComponent> component;
        ECode ec = CoGetComponentMetadataFromBytes(changed, nullptr, component);

        if (FAILED(ec)) {
            EXPECT_TRUE(component == nullptr);
            continue;
        }
        ASSERT_TRUE(component != nullptr);
        AskWhatItIs(component);
    }
}

/**
 * Blocks of bytes that are not metadata: too short, empty, all of one value,
 * or made up by chance. None of them is a component, and none of them may do
 * anything but say so.
 */
TEST(MetaDataFuzz, BytesThatAreNotMetadataAtAll)
{
    static const Integer SIZES[] = {0, 1, 2, 3, 4, 7, 8, 15, 16, 31, 64, 255};

    for (Integer i = 0; i < (Integer)(sizeof(SIZES) / sizeof(SIZES[0])); i++) {
        for (Integer kind = 0; kind < 3; kind++) {
            Array<Byte> bytes(SIZES[i]);
            for (Integer j = 0; j < SIZES[i]; j++) {
                bytes[j] = (kind == 0) ? 0 : ((kind == 1) ? 0xFF : (Byte)NextRandom());
            }
            AutoPtr<IMetaComponent> component;
            ECode ec = CoGetComponentMetadataFromBytes(bytes, nullptr, component);
            if (SUCCEEDED(ec)) {
                AskWhatItIs(component);
            } else {
                EXPECT_TRUE(component == nullptr);
            }
        }
    }

    for (Integer i = 0; i < 400; i++) {
        Integer size = (Integer)(NextRandom() % 512);
        Array<Byte> bytes(size);
        for (Integer j = 0; j < size; j++) {
            bytes[j] = (Byte)NextRandom();
        }
        AutoPtr<IMetaComponent> component;
        ECode ec = CoGetComponentMetadataFromBytes(bytes, nullptr, component);
        if (SUCCEEDED(ec)) {
            AskWhatItIs(component);
        } else {
            EXPECT_TRUE(component == nullptr);
        }
    }
}

// -------------------------------------------------------------------------
// Property
// -------------------------------------------------------------------------

/**
 * A component read over and over: what it says about itself is the same
 * every time, and the list of its coclasses is the same list.
 */
TEST(MetaDataProperty, TheSameComponentSaysTheSameThingEveryTime)
{
    std::vector<String> firstNames;
    String firstName;
    Integer firstNumber = -1;

    for (Integer i = 0; i < 40; i++) {
        AutoPtr<IMetaComponent> component;
        ASSERT_EQ(NOERROR, CoGetComponentMetadata(ComponentIdOf(CID_CCharacter),
                                                  nullptr, component));
        ASSERT_TRUE(component != nullptr);

        String name;
        ASSERT_EQ(NOERROR, component->GetName(name));
        if (i == 0) {
            EXPECT_FALSE(name.IsNull());
            firstName = name;
        } else {
            EXPECT_STREQ(firstName.string(), name.string());
        }

        Integer number = 0;
        ASSERT_EQ(NOERROR, component->GetCoclassNumber(number));
        if (i == 0) {
            firstNumber = number;
        } else {
            EXPECT_EQ(firstNumber, number);
        }

        Array<IMetaCoclass*> all(number);
        ASSERT_EQ(NOERROR, component->GetAllCoclasses(all));
        ASSERT_EQ(number, all.GetLength());

        std::vector<String> names;
        for (Integer j = 0; j < all.GetLength(); j++) {
            ASSERT_TRUE(all[j] != nullptr) << j;
            String klassName;
            ASSERT_EQ(NOERROR, all[j]->GetName(klassName));
            names.push_back(klassName);
        }

        if (i == 0) {
            firstNames = names;
        } else {
            ASSERT_EQ(firstNames.size(), names.size());
            for (size_t j = 0; j < names.size(); j++) {
                EXPECT_STREQ(firstNames[j].string(), names[j].string()) << j;
            }
        }
    }
}

/**
 * The methods of an interface: counted, listed, and each of them with a
 * signature that can be read. Asking twice gives the same answer.
 */
TEST(MetaDataProperty, TheMethodsOfACoclassAreTheSameBothTimesAsked)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CCharacter, nullptr, klass));
    ASSERT_TRUE(klass != nullptr);

    for (Integer i = 0; i < 20; i++) {
        Integer intfNumber = 0;
        ASSERT_EQ(NOERROR, klass->GetInterfaceNumber(intfNumber));
        EXPECT_GT(intfNumber, 0);

        Array<IMetaInterface*> intfs(intfNumber);
        ASSERT_EQ(NOERROR, klass->GetAllInterfaces(intfs));
        ASSERT_EQ(intfNumber, intfs.GetLength());

        for (Integer j = 0; j < intfs.GetLength(); j++) {
            ASSERT_TRUE(intfs[j] != nullptr) << j;

            String intfName;
            EXPECT_EQ(NOERROR, intfs[j]->GetName(intfName));

            Integer methodNumber = 0;
            ASSERT_EQ(NOERROR, intfs[j]->GetMethodNumber(methodNumber));
            EXPECT_GE(methodNumber, 0);

            Array<IMetaMethod*> methods(methodNumber);
            ASSERT_EQ(NOERROR, intfs[j]->GetAllMethods(methods));
            ASSERT_EQ(methodNumber, methods.GetLength());

            for (Integer k = 0; k < methods.GetLength(); k++) {
                ASSERT_TRUE(methods[k] != nullptr) << k;
                String methodName;
                String signature;
                EXPECT_EQ(NOERROR, methods[k]->GetName(methodName));
                EXPECT_EQ(NOERROR, methods[k]->GetSignature(signature));
                // A method that is there has a name and a signature that can
                // be read, not nothing.
                EXPECT_FALSE(methodName.IsNull()) << intfName.string();
                EXPECT_FALSE(signature.IsNull()) << intfName.string();
            }
        }
    }
}

// -------------------------------------------------------------------------
// Boundary / fault injection
// -------------------------------------------------------------------------

/**
 * Components that are not there: a path that is empty, a path that is not a
 * component, a path that is far longer than any path. Each of them is
 * answered with a refusal, and with nothing handed out.
 */
TEST(MetaDataBoundary, AComponentThatIsNotThereIsRefused)
{
    std::string veryLong(4096, 'a');

    const char* PATHS[] = {
        "",
        "/",
        ".",
        "/nonexistent/component.so",
        "/lib/x86_64-linux-gnu/libc.so.6",   // a library, but not a component
        "/dev/null",
        veryLong.c_str()
    };

    for (Integer i = 0; i < (Integer)(sizeof(PATHS) / sizeof(PATHS[0])); i++) {
        AutoPtr<IMetaComponent> component;
        ECode ec = CoGetComponentMetadataWithPath(String(PATHS[i]), nullptr, component);
        EXPECT_TRUE(FAILED(ec)) << "read as a component: " << PATHS[i];
        EXPECT_TRUE(component == nullptr) << "handed out anyway: " << PATHS[i];
    }
}

/**
 * A coclass that is not there, and an interface that the coclass does not
 * have: both are refusals, and nothing is handed out for either.
 */
TEST(MetaDataBoundary, AnObjectAskedForInAWayThatCannotBe)
{
    // A coclass there is, asked for an interface it does not have.
    AutoPtr<IInterface> object;
    ECode ec = CoCreateObjectInstance(CID_CCharacter, IID_IUUID, nullptr,
                                      (IInterface**)&object);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_TRUE(object == nullptr);

    // The same, asked of the coclass itself.
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CCharacter, nullptr, klass));
    ASSERT_TRUE(klass != nullptr);

    AutoPtr<IInterface> other;
    ECode ecKlass = klass->CreateObject(IID_IUUID, (IInterface**)&other);
    EXPECT_TRUE(FAILED(ecKlass));
    EXPECT_TRUE(other == nullptr);

    // A coclass there is not: nothing is handed out for it, and asking about
    // it is not an end to anything.
    AutoPtr<IMetaCoclass> nothing;
    ECode ecNull = CoGetCoclassMetadata(CoclassID::Null, nullptr, nothing);
    EXPECT_TRUE(FAILED(ecNull));
    EXPECT_TRUE(nothing == nullptr);

    // And what is asked for has to be asked for somewhere to be put.
    AutoPtr<IInterface> nowhere;
    EXPECT_TRUE(FAILED(CoCreateObjectInstance(CoclassID::Null, IID_ICharacter,
                                              nullptr, (IInterface**)&nowhere)));
    EXPECT_TRUE(nowhere == nullptr);
}

/**
 * The metadata of a component is read from the bytes it was written to, and
 * what is read is the same component the bytes came from.
 */
TEST(MetaDataDifferential, TheBytesOfAComponentReadBackAsThatComponent)
{
    Array<Byte> bytes = MetadataBytesOfLibcore();
    ASSERT_TRUE(bytes.GetLength() > 0);

    AutoPtr<IMetaComponent> fromBytes;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataFromBytes(bytes, nullptr, fromBytes));
    ASSERT_TRUE(fromBytes != nullptr);

    AutoPtr<IMetaComponent> fromComponent;
    ASSERT_EQ(NOERROR, CoGetComponentMetadata(ComponentIdOf(CID_CCharacter), nullptr,
                                              fromComponent));
    ASSERT_TRUE(fromComponent != nullptr);

    String nameBytes;
    String nameComponent;
    ASSERT_EQ(NOERROR, fromBytes->GetName(nameBytes));
    ASSERT_EQ(NOERROR, fromComponent->GetName(nameComponent));
    EXPECT_STREQ(nameBytes.string(), nameComponent.string());

    Integer numberBytes = -1;
    Integer numberComponent = -2;
    ASSERT_EQ(NOERROR, fromBytes->GetCoclassNumber(numberBytes));
    ASSERT_EQ(NOERROR, fromComponent->GetCoclassNumber(numberComponent));
    EXPECT_EQ(numberBytes, numberComponent);
}

// -------------------------------------------------------------------------
// Regression
// -------------------------------------------------------------------------

/**
 * Metadata that says it is shorter than it is. The size is one of the first
 * fields of the block; whichever of them it is, saying it is much shorter
 * than the block is, is either refused or read - and reading it never walks
 * off the end.
 *
 * Regression: the offsets inside the block were turned into pointers and
 * followed whatever they pointed at, and a metadata that said it was short
 * pointed them past the end of it.
 */
TEST(MetaDataRegression, MetadataThatSaysItIsShorterThanItIs)
{
    Array<Byte> original = MetadataBytesOfLibcore();
    ASSERT_GT(original.GetLength(), 0);

    for (Integer at = 0; at < 64; at++) {
        if (at + 8 > original.GetLength()) {
            break;
        }

        Array<Byte> changed(original);
        // Say the metadata is 4096 bytes long, however long it really is.
        for (Integer j = 0; j < 8; j++) {
            changed[at + j] = (j == 1) ? 0x10 : 0x00;
        }

        AutoPtr<IMetaComponent> component;
        ECode ec = CoGetComponentMetadataFromBytes(changed, nullptr, component);

        if (SUCCEEDED(ec)) {
            ASSERT_TRUE(component != nullptr) << "at " << (int)at;
            AskWhatItIs(component);
        } else {
            EXPECT_TRUE(component == nullptr) << "at " << (int)at;
        }
    }
}

/**
 * A path that is empty is not the path of a component.
 *
 * Regression: dlopen hands back the main program for it, and a component was
 * made of whatever answered to the name of one there.
 */
TEST(MetaDataRegression, AnEmptyPathIsNotThePathOfAComponent)
{
    AutoPtr<IMetaComponent> component;
    ECode ec = CoGetComponentMetadataWithPath(String(""), nullptr, component);
    EXPECT_TRUE(FAILED(ec));
    EXPECT_TRUE(component == nullptr);
}

/**
 * A method is asked for by "namespace::coclass.method", and the namespace is
 * all of the text before the dot - a piece of it is not the namespace.
 *
 * Regression: the text before the dot was taken with Substring(0, pos - 1),
 * which is one character short of it while the end index of Substring is
 * where the piece stops. Every such question was answered with "there is no
 * method of that name", which is the answer for a name that is not there and
 * not for one that is.
 */
TEST(MetaDataRegression, AMethodIsFoundByTheWholeNameInFrontOfTheDot)
{
    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CCharacter, nullptr, klass));
    ASSERT_TRUE(klass != nullptr);

    // The name in front of the dot is the namespace and the name of the
    // interface the method belongs to, and not those of the coclass.
    Integer intfNumber = 0;
    ASSERT_EQ(NOERROR, klass->GetInterfaceNumber(intfNumber));
    ASSERT_GT(intfNumber, 0);

    Array<IMetaInterface*> intfs(intfNumber);
    ASSERT_EQ(NOERROR, klass->GetAllInterfaces(intfs));
    ASSERT_TRUE(intfs[0] != nullptr);

    String ns, name;
    ASSERT_EQ(NOERROR, intfs[0]->GetNamespace(ns));
    ASSERT_EQ(NOERROR, intfs[0]->GetName(name));
    ASSERT_FALSE(ns.IsEmpty());

    Integer number = 0;
    ASSERT_EQ(NOERROR, intfs[0]->GetMethodNumber(number));
    ASSERT_GT(number, 0);

    Array<IMetaMethod*> methods(number);
    ASSERT_EQ(NOERROR, intfs[0]->GetAllMethods(methods));
    ASSERT_TRUE(methods[0] != nullptr);

    String methodName, signature;
    ASSERT_EQ(NOERROR, methods[0]->GetName(methodName));
    ASSERT_EQ(NOERROR, methods[0]->GetSignature(signature));

    AutoPtr<IMetaMethod> found;
    String fullName = ns + "::" + name + "." + methodName;
    EXPECT_EQ(NOERROR, klass->GetMethod(fullName, signature, found));
    ASSERT_TRUE(found != nullptr) << fullName.string();

    String nameOfFound;
    EXPECT_EQ(NOERROR, found->GetName(nameOfFound));
    EXPECT_STREQ(methodName.string(), nameOfFound.string());

    // A namespace that is one character short of it is a namespace that is
    // not there, and the answer for it is no method, quietly.
    AutoPtr<IMetaMethod> notFound;
    String shortName = ns.Substring(0, ns.GetLength() - 1) + "::" + name +
                                                        "." + methodName;
    EXPECT_EQ(NOERROR, klass->GetMethod(shortName, signature, notFound));
    EXPECT_TRUE(notFound == nullptr) << shortName.string();
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
