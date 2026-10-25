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

#include "como.core.CClass.h"
#include "como.core.CInteger.h"
#include "como.core.IClass.h"
#include "como.core.IInteger.h"
#include "como.core.CString.h"
#include "como.core.CLong.h"
#include "como.core.ILong.h"
#include "como.core.IModifier.h"
#include "libcore.h"
#include <como/core/CoreUtils.h>
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

static AutoPtr<IMetaCoclass> MetaCoclassOfCInteger()
{
    AutoPtr<IMetaCoclass> metaCoclass;
    ECode ec = CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass);
    EXPECT_EQ(NOERROR, ec);
    return metaCoclass;
}

/**
 * CClass is created through the factory the code generator emits for
 * the coclass, and it can be created with nothing in it.
 */
TEST(ClassTest, TestIsRegisteredAsClass)
{
    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());
}

/**
 * A class can be built out of the metadata of a coclass: it is what
 * the reflection of a component answers for every coclass in it.
 */
TEST(ClassTest, TestClassOfACoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());

    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    String name;
    EXPECT_EQ(NOERROR, klass->GetName(name));
    EXPECT_STREQ("CInteger", name.string());

    String ns;
    EXPECT_EQ(NOERROR, klass->GetNamespace(ns));
    EXPECT_STREQ("como::core", ns.string());

    // the coclass it was built out of is the coclass it answers for
    AutoPtr<IMetaCoclass> answered;
    EXPECT_EQ(NOERROR, klass->GetCoclass(answered));
    EXPECT_EQ(metaCoclass.Get(), answered.Get());

    Boolean isInterface = true;
    EXPECT_EQ(NOERROR, klass->IsInterface(isInterface));
    EXPECT_FALSE(isInterface);
}

/**
 * A class can be built out of the metadata of an interface, and it is
 * not the same thing as a class built out of a coclass.
 */
TEST(ClassTest, TestClassOfAnInterface)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());

    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));
    ASSERT_NE(nullptr, metaInterface.Get());

    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    String name;
    EXPECT_EQ(NOERROR, klass->GetName(name));
    EXPECT_STREQ("IInteger", name.string());

    AutoPtr<IMetaInterface> answered;
    EXPECT_EQ(NOERROR, klass->GetInterface(answered));
    EXPECT_EQ(metaInterface.Get(), answered.Get());
}

/**
 * A class can be built out of a type of the language: it is the class
 * of a primitive type.
 */
TEST(ClassTest, TestClassOfATypeKind)
{
    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(TypeKind::Integer, IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    TypeKind kind = TypeKind::Unknown;
    EXPECT_EQ(NOERROR, klass->GetTypeKind(kind));
    EXPECT_EQ(TypeKind::Integer, kind);

    Boolean primitive = false;
    EXPECT_EQ(NOERROR, klass->IsPrimitive(primitive));
    EXPECT_TRUE(primitive);
}

/**
 * A class can be built out of the name of a coclass: a client asks
 * for a class by its name when it does not hold the metadata of it.
 */
TEST(ClassTest, TestClassOfAName)
{
    AutoPtr<IClass> klass;
    EXPECT_EQ(NOERROR, CClass::New(String("como::core::CInteger"), IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    String name;
    EXPECT_EQ(NOERROR, klass->GetName(name));
    EXPECT_STREQ("CInteger", name.string());
}

/**
 * The text of a class is the text a user reads in a log, and a class
 * is equal to the class of the same coclass.
 */
TEST(ClassTest, TestTextOfAClass)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());

    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass,
            (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    String str;
    EXPECT_EQ(NOERROR, klass->ToString(str));
    EXPECT_TRUE(str.GetLength() > 0);

    String simpleName;
    EXPECT_EQ(NOERROR, klass->GetSimpleName(simpleName));
    EXPECT_TRUE(simpleName.GetLength() > 0);

    // the very same coclass gives the very same class
    AutoPtr<IClass> twin;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass,
            (IInterface**)&twin));
    ASSERT_NE(nullptr, twin.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, klass->Equals(twin, same));
    EXPECT_TRUE(same);

    // an object of the coclass is an instance of the class
    AutoPtr<IInteger> integer;
    ASSERT_EQ(NOERROR, CInteger::New(1, IID_IInteger, (IInterface**)&integer));
    ASSERT_NE(nullptr, integer.Get());

    Boolean instance = false;
    EXPECT_EQ(NOERROR, klass->IsInstance(integer, instance));
    EXPECT_TRUE(instance);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ClassTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CClass, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CClass", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    EXPECT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IClass") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * Assignable-from is the algebra java.lang.Class gives it: everything is
 * assignable from itself, a coclass takes what its interfaces are, an interface
 * does not take the coclass, and nothing of another kind goes in. What it is
 * built on - the metadata of the component - is the same thing the reflection
 * answers, so this is where a wrong answer would show.
 */
TEST(ClassTest, TestWhatIsAssignableFromWhat)
{
    AutoPtr<IMetaCoclass> integerCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, integerCoclass.Get());

    AutoPtr<IMetaInterface> integerInterface;
    ASSERT_EQ(NOERROR, integerCoclass->GetInterface(IID_IInteger, integerInterface));
    ASSERT_NE(nullptr, integerInterface.Get());

    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(integerCoclass, IID_IClass, (IInterface**)&ofTheCoclass));
    ASSERT_NE(nullptr, ofTheCoclass.Get());

    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(integerInterface, IID_IClass, (IInterface**)&ofTheInterface));
    ASSERT_NE(nullptr, ofTheInterface.Get());

    AutoPtr<IMetaCoclass> longCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CLong, nullptr, longCoclass));
    ASSERT_NE(nullptr, longCoclass.Get());
    AutoPtr<IMetaInterface> longInterface;
    ASSERT_EQ(NOERROR, longCoclass->GetInterface(IID_ILong, longInterface));
    AutoPtr<IClass> ofAnotherInterface;
    ASSERT_EQ(NOERROR, CClass::New(longInterface, IID_IClass, (IInterface**)&ofAnotherInterface));
    ASSERT_NE(nullptr, ofAnotherInterface.Get());

    Boolean yes = false;

    // Everything is assignable from itself.
    EXPECT_EQ(NOERROR, ofTheCoclass->IsAssignableFrom(ofTheCoclass, yes));
    EXPECT_TRUE(yes) << "a coclass from itself";
    EXPECT_EQ(NOERROR, ofTheInterface->IsAssignableFrom(ofTheInterface, yes));
    EXPECT_TRUE(yes) << "an interface from itself";

    // What an interface is, a coclass that has it is.
    EXPECT_EQ(NOERROR, ofTheInterface->IsAssignableFrom(ofTheCoclass, yes));
    EXPECT_TRUE(yes) << "the interface from its coclass";

    // And not the other way round: an interface does not take the coclass.
    EXPECT_EQ(NOERROR, ofTheCoclass->IsAssignableFrom(ofTheInterface, yes));
    EXPECT_FALSE(yes) << "a coclass from a bare interface";

    // Nothing of another kind goes in.
    EXPECT_EQ(NOERROR, ofTheInterface->IsAssignableFrom(ofAnotherInterface, yes));
    EXPECT_FALSE(yes) << "IInteger from ILong";
    EXPECT_EQ(NOERROR, ofTheCoclass->IsAssignableFrom(ofAnotherInterface, yes));
    EXPECT_FALSE(yes) << "CInteger from ILong";
}

/**
 * Cast answers the object when it is an instance, and refuses when it is not -
 * java answers the object itself (the same pointer) and a ClassCastException.
 */
TEST(ClassTest, TestCastAnswersWhatBelongsAndRefusesWhatDoesNot)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    AutoPtr<IInteger> integer;
    ASSERT_EQ(NOERROR, CInteger::New(7, IID_IInteger, (IInterface**)&integer));
    ASSERT_NE(nullptr, integer.Get());

    AutoPtr<IInterface> taken;
    EXPECT_EQ(NOERROR, klass->Cast(integer, taken));
    EXPECT_EQ((IInterface*)integer.Get(), taken.Get()) << "the very object, not a copy";

    AutoPtr<IInterface> boxed = CoreUtils::Box(String("not a number"));
    AutoPtr<IInterface> refused;
    EXPECT_TRUE(FAILED(klass->Cast(boxed, refused))) << "a text is not an integer";
    EXPECT_EQ(nullptr, refused.Get());
}

/**
 * The three questions java answers about a class of a kind, asked of an
 * interface and of a coclass: neither is an array nor a primitive, and only
 * the interface is an interface.
 */
TEST(ClassTest, TestWhatAKindOfClassIs)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));

    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&ofTheCoclass));
    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));

    Boolean answer = true;
    EXPECT_EQ(NOERROR, ofTheCoclass->IsInterface(answer));
    EXPECT_FALSE(answer) << "a coclass is not an interface";
    EXPECT_EQ(NOERROR, ofTheInterface->IsInterface(answer));
    EXPECT_TRUE(answer) << "an interface is";

    for (Integer which = 0; which < 2; which++) {
        AutoPtr<IClass> klass = (0 == which) ? ofTheCoclass : ofTheInterface;
        EXPECT_EQ(NOERROR, klass->IsArray(answer));
        EXPECT_FALSE(answer) << "which " << which;
        EXPECT_EQ(NOERROR, klass->IsPrimitive(answer));
        EXPECT_FALSE(answer) << "which " << which;
    }
}

/**
 * The interfaces a class answers are the ones its coclass serves, and every one
 * of them is a class that says it is an interface - the invariant the FFI walks
 * when it looks for a method on the interfaces an object could be talked to
 * through.
 */
TEST(ClassTest, TestTheInterfacesOfAClassAreAllInterfaces)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IClass> klass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass));
    ASSERT_NE(nullptr, klass.Get());

    Array<IClass*>* answered = nullptr;
    ASSERT_EQ(NOERROR, klass->GetInterfaces(&answered));
    ASSERT_NE(nullptr, answered);
    Array<IClass*> interfaces = *answered;
    delete answered;
    ASSERT_GT(interfaces.GetLength(), 0);

    Boolean foundIInteger = false;
    for (Integer i = 0; i < interfaces.GetLength(); i++) {
        ASSERT_NE(nullptr, interfaces[i]);
        Boolean anInterface = false;
        EXPECT_EQ(NOERROR, interfaces[i]->IsInterface(anInterface)) << "i " << i;
        EXPECT_TRUE(anInterface) << "i " << i;

        String name;
        EXPECT_EQ(NOERROR, interfaces[i]->GetName(name));
        if (strcmp(name.string(), "IInteger") == 0) {
            foundIInteger = true;
        }
    }
    EXPECT_TRUE(foundIInteger) << "the interface of the coclass is among them";
}

/**
 * A built-in type is reached by its name, matched without regard to case, and
 * it knows it is one: the counterpart of Integer.TYPE.
 */
TEST(ClassTest, TestABuiltInTypeIsReachedByName)
{
    AutoPtr<IClass> any;
    ASSERT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&any));
    ASSERT_NE(nullptr, any.Get());

    AutoPtr<IClass> integer;
    EXPECT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), integer));
    ASSERT_NE(nullptr, integer.Get());

    Boolean answer = false;
    EXPECT_EQ(NOERROR, integer->IsPrimitive(answer));
    EXPECT_TRUE(answer) << "a built-in type is one";
    EXPECT_EQ(NOERROR, integer->IsArray(answer));
    EXPECT_FALSE(answer);
    EXPECT_EQ(NOERROR, integer->IsInterface(answer));
    EXPECT_FALSE(answer);

    ClassKind kind = ClassKind::UNKNOWN;
    EXPECT_EQ(NOERROR, integer->GetKind(kind));
    EXPECT_EQ(ClassKind::PRIMITIVE, kind);

    // The name is matched without regard to case, the way CDL matches it.
    AutoPtr<IClass> sameOne;
    EXPECT_EQ(NOERROR, any->GetPrimitiveClass(String("integer"), sameOne));
    ASSERT_NE(nullptr, sameOne.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, integer->Equals(sameOne, same));
    EXPECT_TRUE(same) << "the same type either way it is written";

    // And a name that is no built-in type is refused.
    AutoPtr<IClass> nothing;
    EXPECT_TRUE(FAILED(any->GetPrimitiveClass(String("no such type"), nothing)));
    EXPECT_EQ(nullptr, nothing.Get());
}

/**
 * An array type knows its element type, and the element type's array is the
 * same array again: the round trip the reflection of a parameter walks.
 */
TEST(ClassTest, TestAnArrayTypeKnowsItsElement)
{
    AutoPtr<IClass> any;
    ASSERT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&any));
    AutoPtr<IClass> element;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Long"), element));
    ASSERT_NE(nullptr, element.Get());

    AutoPtr<IClass> array;
    EXPECT_EQ(NOERROR, any->GetArrayClass(element, array));
    ASSERT_NE(nullptr, array.Get());

    Boolean isArray = false;
    EXPECT_EQ(NOERROR, array->IsArray(isArray));
    EXPECT_TRUE(isArray) << "an array of a type is an array";
    EXPECT_EQ(NOERROR, array->IsPrimitive(isArray));
    EXPECT_FALSE(isArray) << "and is not a built-in type itself";

    AutoPtr<IClass> component;
    EXPECT_EQ(NOERROR, array->GetComponentType(component));
    ASSERT_NE(nullptr, component.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, element->Equals(component, same));
    EXPECT_TRUE(same) << "the element type it was made from";

    ClassKind kind = ClassKind::UNKNOWN;
    EXPECT_EQ(NOERROR, array->GetKind(kind));
    EXPECT_NE(ClassKind::UNKNOWN, kind);

    // The array of an array is an array whose element is that array.
    AutoPtr<IClass> arrayOfArray;
    EXPECT_EQ(NOERROR, any->GetArrayClass(array, arrayOfArray));
    ASSERT_NE(nullptr, arrayOfArray.Get());
    AutoPtr<IClass> componentOfComponent;
    EXPECT_EQ(NOERROR, arrayOfArray->GetComponentType(componentOfComponent));
    ASSERT_NE(nullptr, componentOfComponent.Get());
    EXPECT_EQ(NOERROR, array->Equals(componentOfComponent, same));
    EXPECT_TRUE(same);

    // And a built-in type has no element: java answers null there, and so
    // does this one rather than refusing the question.
    AutoPtr<IClass> none;
    EXPECT_EQ(NOERROR, element->GetComponentType(none));
    EXPECT_EQ(nullptr, none.Get());
}

/**
 * A wrapper class answers the built-in type it wraps - the counterpart of the
 * TYPE constant - and a class that is no wrapper refuses to.
 */
TEST(ClassTest, TestAWrapperAnswersTheTypeItWraps)
{
    AutoPtr<IClass> any;
    ASSERT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&any));
    AutoPtr<IClass> builtIn;
    ASSERT_EQ(NOERROR, any->GetPrimitiveClass(String("Integer"), builtIn));

    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    AutoPtr<IClass> wrapper;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&wrapper));

    AutoPtr<IClass> wrapped;
    EXPECT_EQ(NOERROR, wrapper->GetWrapperClass(wrapped));
    ASSERT_NE(nullptr, wrapped.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, builtIn->Equals(wrapped, same));
    EXPECT_TRUE(same) << "the built-in type CInteger wraps";

    // A class that is no wrapper of a built-in type refuses to answer.
    AutoPtr<IClass> ofTheInterface;
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));
    AutoPtr<IClass> refused;
    EXPECT_TRUE(FAILED(ofTheInterface->GetWrapperClass(refused)));
    EXPECT_EQ(nullptr, refused.Get());
}

/**
 * The name a class answers with is the name another side can look it up by,
 * and a name nobody knows is refused rather than answered with nothing.
 */
TEST(ClassTest, TestANameIsWhatAnswersAndWhatIsLookedUp)
{
    AutoPtr<IClass> any;
    ASSERT_EQ(NOERROR, CClass::New(IID_IClass, (IInterface**)&any));

    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CString, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&ofTheCoclass));

    String name;
    ASSERT_EQ(NOERROR, ofTheCoclass->GetName(name));
    EXPECT_TRUE(name.GetLength() > 0);

    // GetName answers the short name (the one the metadata answers); the name
    // a type is looked up by is the canonical one, the full CDL name.
    String canonical;
    EXPECT_EQ(NOERROR, ofTheCoclass->GetCanonicalName(canonical));
    EXPECT_STREQ("como::core::CString", canonical.string());

    AutoPtr<IClass> lookedUp;
    EXPECT_EQ(NOERROR, any->ForName(canonical, false, nullptr, lookedUp));
    ASSERT_NE(nullptr, lookedUp.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, ofTheCoclass->Equals(lookedUp, same));
    EXPECT_TRUE(same) << "looked up by the name it answers";

    AutoPtr<IClass> nothing;
    EXPECT_TRUE(FAILED(any->ForName(String("no::such::Thing"), false, nullptr, nothing)));
    EXPECT_EQ(nullptr, nothing.Get());
}

/**
 * An interface class knows the objects that serve it, and the ones that do not
 * are not instances of it: the question the FFI asks before it hands an object
 * to a method that takes that interface.
 */
TEST(ClassTest, TestAnInterfaceKnowsItsObjects)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));
    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));

    AutoPtr<IInteger> integer;
    ASSERT_EQ(NOERROR, CInteger::New(3, IID_IInteger, (IInterface**)&integer));

    Boolean answer = false;
    EXPECT_EQ(NOERROR, ofTheInterface->IsInstance(integer, answer));
    EXPECT_TRUE(answer) << "an object of the interface is one";

    AutoPtr<IInterface> aText = CoreUtils::Box(String("not a number"));
    EXPECT_EQ(NOERROR, ofTheInterface->IsInstance(aText, answer));
    EXPECT_FALSE(answer) << "a text is not";

    // Nothing is an instance of anything, the way java answers: isInstance of
    // a null reference is false (only a cast of one is allowed through).
    EXPECT_EQ(NOERROR, ofTheInterface->IsInstance(nullptr, answer));
    EXPECT_FALSE(answer);
}

/**
 * AsSubclass answers the same class object it is given when that one is the
 * class or a subtype of it, and refuses otherwise - java answers the argument
 * and a ClassCastException.
 */
TEST(ClassTest, TestAsSubclassAnswersWhatIsOneAndRefusesWhatIsNot)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));

    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));
    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&ofTheCoclass));

    // java's asSubclass asks whether the class it is called on is a subtype of
    // the argument and answers itself: the coclass is a subtype of the
    // interface, so that way round it answers.
    AutoPtr<IClass> answered;
    EXPECT_EQ(NOERROR, ofTheCoclass->AsSubclass(ofTheInterface, answered));
    EXPECT_EQ(ofTheCoclass.Get(), answered.Get()) << "the very class object it is called on";

    // An interface is not a subtype of a coclass, so that way round it is
    // refused (java answers a ClassCastException).
    AutoPtr<IClass> refused;
    EXPECT_TRUE(FAILED(ofTheInterface->AsSubclass(ofTheCoclass, refused)));
    EXPECT_EQ(nullptr, refused.Get());
}

/**
 * The modifiers of a class of each kind are the ones java puts on a public
 * final class and on a public abstract interface.
 */
TEST(ClassTest, TestTheModifiersOfAKindOfClass)
{
    AutoPtr<IMetaCoclass> metaCoclass = MetaCoclassOfCInteger();
    ASSERT_NE(nullptr, metaCoclass.Get());
    AutoPtr<IMetaInterface> metaInterface;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface(IID_IInteger, metaInterface));

    AutoPtr<IClass> ofTheCoclass;
    ASSERT_EQ(NOERROR, CClass::New(metaCoclass, IID_IClass, (IInterface**)&ofTheCoclass));
    AutoPtr<IClass> ofTheInterface;
    ASSERT_EQ(NOERROR, CClass::New(metaInterface, IID_IClass, (IInterface**)&ofTheInterface));

    Integer modifiers = 0;
    EXPECT_EQ(NOERROR, ofTheCoclass->GetModifiers(modifiers));
    EXPECT_NE(0, modifiers & IModifier::PUBLIC) << "a coclass of the component is public";
    EXPECT_EQ(0, modifiers & IModifier::INTERFACE) << "a coclass is not an interface";
    EXPECT_EQ(0, modifiers & IModifier::ABSTRACT) << "nor abstract";

    EXPECT_EQ(NOERROR, ofTheInterface->GetModifiers(modifiers));
    EXPECT_NE(0, modifiers & IModifier::PUBLIC) << "an interface of the component is public";
    EXPECT_NE(0, modifiers & IModifier::INTERFACE) << "an interface is one";
    EXPECT_NE(0, modifiers & IModifier::ABSTRACT) << "and abstract";
}
