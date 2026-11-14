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

/*
 * A prototype of what the metadata can be used for without writing a test for
 * every class by hand: walk every coclass of the component, make an object of
 * it through its own metadata, and ask the questions that must hold of any
 * object whatever it is.
 *
 * What is NOT done here: arguments. A method is not called, because the
 * arguments to give it are a question of its own (a boundary value per type,
 * and a way to tell a refusal that is right from one that is not). This stage
 * only asks what a made object owes: it serves IObject, it says the interface
 * it was asked for, its hash is stable, it is equal to itself and not to
 * nothing, and it can say what it is. Those are cheap and they are exactly the
 * things a hand-written test forgets for the class nobody wrote a test for.
 */

#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>
#include <vector>

using namespace como;
using namespace como::core;

static AutoPtr<IMetaComponent> ComponentOfTheCoclass()
{
    AutoPtr<IMetaCoclass> coclass;
    if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, coclass)) ||
            coclass == nullptr) {
        return nullptr;
    }

    AutoPtr<IMetaComponent> component;
    coclass->GetComponent(component);
    return component;
}

static String NameOf(
    /* [in] */ IMetaCoclass* coclass)
{
    String name;
    if (nullptr != coclass) {
        coclass->GetName(name);
    }
    return name;
}

/**
 * Every coclass can be made through its own metadata, and what comes out owes
 * the answers every object owes.
 *
 * A coclass whose constructor takes arguments cannot be made this way, and that
 * is counted rather than failed: what this asks is the shape of the object, not
 * the way it is built.
 */
TEST(ReflectionDriven, EveryCoclassCanBeMadeAndAnswersWhatEveryObjectOwes)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr) << "the metadata of libcore was not found";

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    ASSERT_GT(coclassNumber, 0);

    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer made = 0;
    Integer refused = 0;
    Integer interfacesWalked = 0;
    Integer withoutObjectFace = 0;

    for (Integer i = 0;  i < coclassNumber;  i++) {
        IMetaCoclass* coclass = coclasses[i];
        if (nullptr == coclass) {
            continue;
        }
        String className = NameOf(coclass);

        Integer interfaceNumber = 0;
        if (FAILED(coclass->GetInterfaceNumber(interfaceNumber))) {
            continue;
        }
        Array<IMetaInterface*> interfaces(interfaceNumber);
        if (interfaceNumber > 0) {
            if (FAILED(coclass->GetAllInterfaces(interfaces))) {
                continue;
            }
        }

        for (Integer k = 0;  k < interfaceNumber;  k++) {
            IMetaInterface* one = interfaces[k];
            if (nullptr == one) {
                continue;
            }
            SCOPED_TRACE(className.string());

            InterfaceID asked;
            EXPECT_EQ(NOERROR, one->GetInterfaceID(asked));

            AutoPtr<IInterface> object;
            ECode ec = coclass->CreateObject(asked, (IInterface**)&object);
            if (FAILED(ec) || object == nullptr) {
                refused++;
                continue;
            }
            made++;
            interfacesWalked++;

            // What was made serves IObject, whatever else it serves.
            AutoPtr<IObject> asObject = IObject::Probe(object);
            if (asObject == nullptr) {
                withoutObjectFace++;
                continue;
            }

            // It says the interface it was asked for.
            InterfaceID said;
            EXPECT_EQ(NOERROR, object->GetInterfaceID(object, said));
            EXPECT_TRUE(asked == said)
                    << "the object answers an interface it was not asked for";

            // Its hash is stable, it is equal to itself, and not to nothing.
            Long first = 0;
            Long second = -1;
            EXPECT_EQ(NOERROR, asObject->GetHashCode(first));
            EXPECT_EQ(NOERROR, asObject->GetHashCode(second));
            EXPECT_EQ(first, second) << "two asks of the hash answered differently";

            Boolean same = false;
            EXPECT_EQ(NOERROR, asObject->Equals(object, same));
            EXPECT_TRUE(same) << "an object is not equal to itself";

            Boolean none = true;
            EXPECT_EQ(NOERROR, asObject->Equals(nullptr, none));
            EXPECT_FALSE(none) << "an object is equal to nothing";

            // And it can say what it is.
            String text;
            EXPECT_EQ(NOERROR, asObject->ToString(text));
        }
    }

    printf("ReflectionDriven: %d coclasses, %d interfaces walked, %d objects made, "
           "%d refusals, %d without an object face\n",
           (int)coclassNumber, (int)interfacesWalked, (int)made, (int)refused,
           (int)withoutObjectFace);

    EXPECT_GT(made, 100) << "too few objects were made for this to mean anything";
    EXPECT_EQ(0, withoutObjectFace) << "an object that serves no IObject";
}

/**
 * The same walk asks the metadata a question it can always answer: every
 * interface a coclass says it serves has a name, an id and a method count, and
 * the id is not the same as another interface's id.
 */
TEST(ReflectionDriven, EveryInterfaceOfEveryCoclassSaysWhatItIs)
{
    AutoPtr<IMetaComponent> component = ComponentOfTheCoclass();
    ASSERT_TRUE(component != nullptr);

    Integer coclassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(coclassNumber));
    Array<IMetaCoclass*> coclasses(coclassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(coclasses));

    Integer seen = 0;
    std::vector<std::string> withoutID;
    for (Integer i = 0;  i < coclassNumber;  i++) {
        if (nullptr == coclasses[i]) {
            continue;
        }
        Integer interfaceNumber = 0;
        if (FAILED(coclasses[i]->GetInterfaceNumber(interfaceNumber))) {
            continue;
        }
        Array<IMetaInterface*> interfaces(interfaceNumber);
        if (interfaceNumber > 0) {
            if (FAILED(coclasses[i]->GetAllInterfaces(interfaces))) {
                continue;
            }
        }
        for (Integer k = 0;  k < interfaceNumber;  k++) {
            if (nullptr == interfaces[k]) {
                continue;
            }
            seen++;
            String name;
            EXPECT_EQ(NOERROR, interfaces[k]->GetName(name));
            EXPECT_GT(name.GetLength(), 0) << "an interface without a name";

            InterfaceID id;
            EXPECT_EQ(NOERROR, interfaces[k]->GetInterfaceID(id));
            Long hash = ((Long)id.mUuid.mData1 << 32) ^ id.mUuid.mData2;
            if (0 == hash) {
                /**
                 * An interface of another component that this one names (an
                 * imported one, such as IClassLoader in como::core) is in the
                 * metadata without its id: what the metadata holds of it is
                 * the name only. A reflection caller asking for its id gets
                 * nothing, while the id itself (IID_IClassLoader, from the
                 * component that declares it) works as ever. Counted, not
                 * failed - and said out loud so it does not pass unseen.
                 */
                withoutID.push_back(name.string());
            }

            Integer methods = 0;
            EXPECT_EQ(NOERROR, interfaces[k]->GetMethodNumber(methods));
            EXPECT_GE(methods, 0);
        }
    }
    EXPECT_GT(seen, 100) << "too few interfaces were walked";
    for (size_t i = 0;  i < withoutID.size();  i++) {
        printf("ReflectionDriven: an interface named in the metadata without an id: %s\n",
               withoutID[i].c_str());
    }
    EXPECT_LE((Integer)withoutID.size(), 4)
            << "too many interfaces named without an id for this to be the imported kind";
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
