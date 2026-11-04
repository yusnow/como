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

#include "como/core/Class.h"
#include "como/core/CClass.h"
#include "como/core/CConstructor.h"
#include "como/core/CField.h"
#include "como/core/CMethod.h"
#include "como/core/CPackage.h"
#include "como/core/ClassLoader.h"
#include "como.core.IAnnotatedElement.h"
#include "como.core.IAnnotation.h"
#include "como.core.IGenericDeclaration.h"
#include "como.core.IModifier.h"
#include "como.core.IType.h"
#include "como.core.ITypeVariable.h"

using namespace como;

namespace como {
namespace core {

/**
 * A class is on the chain its interface declares: IClass extends
 * IGenericDeclaration extends IAnnotatedElement extends IType. Each face is
 * answered by this class, and an object that does not say so cannot be asked
 * for the ones that are inherited - IType::GetTypeName, for one.
 */
COMO_INTERFACE_IMPL_4(Class, SyncObject, IClass, IGenericDeclaration,
        IAnnotatedElement, IType);

COMO_OBJECT_IMPL(CClass);

/*
 * The names of the built-in types of CDL, the leaf names FindPrimitiveKind
 * matches and the name of a primitive GetName answers with.
 */
static struct PrimitiveType {
    TypeKind mKind;
    const char* mName;     // the CDL name, the one GetName answers with
    const char* mPrinted;  // the spelling java.lang.Class prints it with
} sPrimitiveTypes[] = {
    {TypeKind::Boolean, "Boolean", "boolean"},
    {TypeKind::Char, "Char", "char"},
    {TypeKind::Byte, "Byte", "byte"},
    {TypeKind::Short, "Short", "short"},
    {TypeKind::Integer, "Integer", "int"},
    {TypeKind::Long, "Long", "long"},
    {TypeKind::Float, "Float", "float"},
    {TypeKind::Double, "Double", "double"},
    {TypeKind::String, "String", "String"},
    {TypeKind::CoclassID, "CoclassID", "CoclassID"},
    {TypeKind::ComponentID, "ComponentID", "ComponentID"},
    {TypeKind::InterfaceID, "InterfaceID", "InterfaceID"},
    {TypeKind::HANDLE, "HANDLE", "HANDLE"},
    {TypeKind::ECode, "ECode", "ECode"},
    {TypeKind::Triple, "Triple", "Triple"},
};

static const Integer sPrimitiveTypeNumber =
    (Integer)(sizeof(sPrimitiveTypes) / sizeof(sPrimitiveTypes[0]));

/*
 * Answers with the name of a built-in type, a null one when the kind names
 * no built-in type.
 */
static const char* NameOfTypeKind(
    /* [in] */ TypeKind kind)
{
    for (Integer i = 0; i < sPrimitiveTypeNumber; i++) {
        if (sPrimitiveTypes[i].mKind == kind) {
            return sPrimitiveTypes[i].mName;
        }
    }

    return nullptr;
}

/*
 * Answers with the spelling java.lang.Class prints a built-in type with,
 * the one ToString answers with.
 */
static const char* PrintedNameOfTypeKind(
    /* [in] */ TypeKind kind)
{
    for (Integer i = 0; i < sPrimitiveTypeNumber; i++) {
        if (sPrimitiveTypes[i].mKind == kind) {
            return sPrimitiveTypes[i].mPrinted;
        }
    }

    return nullptr;
}

/*
 * Tells whether an interface, or one it extends, is the given interface.
 */
static Boolean ExtendsInterface(
    /* [in] */ IMetaInterface* intf,
    /* [in] */ IMetaInterface* base)
{
    if (nullptr == intf || nullptr == base) {
        return false;
    }

    InterfaceID baseID;
    if (FAILED(base->GetInterfaceID(baseID))) {
        return false;
    }

    while (nullptr != intf) {
        InterfaceID id;
        if (FAILED(intf->GetInterfaceID(id))) {
            return false;
        }
        if (id == baseID) {
            return true;
        }

        AutoPtr<IMetaInterface> parent;
        if (FAILED(intf->GetBaseInterface(parent))) {
            return false;
        }
        intf = parent;
    }

    return false;
}

/*
 * Tells whether two arrays of class objects name the same types.
 */
static Boolean NamesSameTypes(
    /* [in] */ const Array<IClass*>& left,
    /* [in] */ const Array<IClass*>& right)
{
    if (left.GetLength() != right.GetLength()) {
        return false;
    }

    for (Integer i = 0; i < left.GetLength(); i++) {
        IClass* one = left[i];
        if (nullptr == one) {
            return false;
        }

        Boolean same = false;
        if (FAILED(one->Equals(right[i], same)) || !same) {
            return false;
        }
    }

    return true;
}

/**
 * Whether the method takes exactly the types it is asked for. What is asked is
 * the types of the parameters a caller hands over, which are the ones
 * GetParameterTypes answers with - not every parameter the declaration has: a
 * method that only hands something back takes nothing, and counting its out
 * parameters would leave it out of reach of the very question GetMethod asks.
 *
 * A candidate whose parameters name a type of another component is one whose
 * types cannot be worked out here, so it is not the one asked for.
 */
static Boolean TakesTheseTypes(
    /* [in] */ IMethod* candidate,
    /* [in] */ const Array<IClass*>& types)
{
    Array<IClass*>* held = nullptr;
    ECode ec = candidate->GetParameterTypes(&held);
    Array<IClass*> parameters;
    if (held != nullptr) {
        parameters = *held;
        delete held;
    }
    if (FAILED(ec)) {
        return false;
    }

    return NamesSameTypes(parameters, types);
}

Class::Class()
{
}

ECode Class::Constructor()
{
    return NOERROR;
}

ECode Class::Constructor(
    /* [in] */ const String& className)
{
    return Constructor(className, nullptr);
}

ECode Class::Constructor(
    /* [in] */ const String& className,
    /* [in] */ IClassLoader* loader)
{
    if (className.IsEmpty()) {
        return E_CLASS_NOT_FOUND_EXCEPTION;
    }

    AutoPtr<IClassLoader> classLoader;
    if (nullptr != loader) {
        classLoader = loader;
    } else {
        classLoader = ClassLoader::GetSystemClassLoader();
    }
    if (nullptr == classLoader) {
        return E_CLASS_NOT_FOUND_EXCEPTION;
    }

    AutoPtr<IMetaCoclass> coclass;
    ECode ec = classLoader->LoadCoclass(className, coclass);
    if (SUCCEEDED(ec) && nullptr != coclass) {
        mKind = ClassKind::COCLASS;
        mCoclass = coclass;
        mLoader = classLoader;
        BuildNames();
        return NOERROR;
    }

    AutoPtr<IMetaInterface> intf;
    ec = classLoader->LoadInterface(className, intf);
    if (SUCCEEDED(ec) && nullptr != intf) {
        mKind = ClassKind::INTERFACE;
        mInterface = intf;
        mLoader = classLoader;
        BuildNames();
        return NOERROR;
    }

    /*
     * The metadata of an enumeration is reached through the component that
     * declares it, which a loader names no way, so an enumeration is
     * described by the caller that holds its metadata.
     */
    return E_CLASS_NOT_FOUND_EXCEPTION;
}

ECode Class::Constructor(
    /* [in] */ TypeKind kind)
{
    const char* name = NameOfTypeKind(kind);
    if (nullptr == name) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mKind = ClassKind::PRIMITIVE;
    mPrimitiveKind = kind;
    mName = name;
    mSimpleName = mName;

    return NOERROR;
}

ECode Class::Constructor(
    /* [in] */ IClass* componentType)
{
    if (nullptr == componentType) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    String elementName;
    FAIL_RETURN(componentType->GetName(elementName));

    String elementSimpleName;
    FAIL_RETURN(componentType->GetSimpleName(elementSimpleName));

    String nameSpace;
    FAIL_RETURN(componentType->GetNamespace(nameSpace));

    mKind = ClassKind::ARRAY;
    mComponentType = componentType;
    mName = elementName + "[]";
    mSimpleName = elementSimpleName + "[]";
    mNamespace = nameSpace;

    return NOERROR;
}

ECode Class::Constructor(
    /* [in] */ IMetaCoclass* klass)
{
    if (nullptr == klass) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mKind = ClassKind::COCLASS;
    mCoclass = klass;
    BuildNames();

    return NOERROR;
}

ECode Class::Constructor(
    /* [in] */ IMetaInterface* intf)
{
    if (nullptr == intf) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mKind = ClassKind::INTERFACE;
    mInterface = intf;
    BuildNames();

    return NOERROR;
}

ECode Class::Constructor(
    /* [in] */ IMetaEnumeration* enumeration)
{
    if (nullptr == enumeration) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mKind = ClassKind::ENUMERATION;
    mEnumeration = enumeration;
    BuildNames();

    return NOERROR;
}

ECode Class::Equals(
    /* [in] */ IClass* other,
    /* [out] */ Boolean& same)
{
    same = false;
    if (nullptr == other) {
        return NOERROR;
    }

    ClassKind kind;
    FAIL_RETURN(other->GetKind(kind));
    if (kind != mKind) {
        return NOERROR;
    }

    String name;
    FAIL_RETURN(other->GetName(name));
    same = name.Equals(mName);

    return NOERROR;
}

ECode Class::IsInstance(
    /* [in] */ IInterface* object,
    /* [out] */ Boolean& result)
{
    result = false;
    if (nullptr == object) {
        return NOERROR;
    }

    if (mKind == ClassKind::COCLASS && nullptr != mCoclass) {
        CoclassID id;
        FAIL_RETURN(mCoclass->GetCoclassID(id));

        AutoPtr<IObject> obj = IObject::Probe(object);
        if (nullptr == obj) {
            return NOERROR;
        }

        AutoPtr<IMetaCoclass> klass;
        FAIL_RETURN(obj->GetCoclass(klass));
        if (nullptr == klass) {
            return NOERROR;
        }

        CoclassID otherID;
        FAIL_RETURN(klass->GetCoclassID(otherID));
        result = (otherID == id);
    } else if (mKind == ClassKind::INTERFACE && nullptr != mInterface) {
        InterfaceID id;
        FAIL_RETURN(mInterface->GetInterfaceID(id));
        result = (nullptr != object->Probe(id));
    }

    return NOERROR;
}

ECode Class::Cast(
    /* [in] */ IInterface* object,
    /* [out] */ AutoPtr<IInterface>& result)
{
    result = nullptr;
    if (nullptr == object) {
        /* a null reference is an instance of every type, the way a cast
           of null is one in a Java program */
        return NOERROR;
    }

    /*
     * For an interface type the interface pointer the object serves for
     * this type is the answer, for a coclass type it is the argument the
     * caller already holds.
     */
    if (mKind == ClassKind::INTERFACE && nullptr != mInterface) {
        InterfaceID id;
        FAIL_RETURN(mInterface->GetInterfaceID(id));

        IInterface* intf = object->Probe(id);
        if (nullptr == intf) {
            return E_CLASS_CAST_EXCEPTION;
        }

        result = intf;
        return NOERROR;
    }

    if (mKind == ClassKind::COCLASS && nullptr != mCoclass) {
        Boolean instance = false;
        FAIL_RETURN(IsInstance(object, instance));
        if (!instance) {
            return E_CLASS_CAST_EXCEPTION;
        }

        result = object;
        return NOERROR;
    }

    /* a built-in, an enumeration and an array type cast no object */
    return E_CLASS_CAST_EXCEPTION;
}

ECode Class::IsAssignableFrom(
    /* [in] */ IClass* other,
    /* [out] */ Boolean& result)
{
    result = false;
    if (nullptr == other) {
        return NOERROR;
    }

    Boolean same = false;
    FAIL_RETURN(other->Equals(this, same));
    if (same) {
        result = true;
        return NOERROR;
    }

    /*
     * An interface takes what extends it: the type of the given class
     * object serves this interface, either itself or through a base of it.
     */
    if (mKind != ClassKind::INTERFACE || nullptr == mInterface) {
        return NOERROR;
    }

    AutoPtr<IMetaInterface> intf;
    FAIL_RETURN(other->GetInterface(intf));
    if (nullptr != intf) {
        result = ExtendsInterface(intf, mInterface);
        return NOERROR;
    }

    AutoPtr<IMetaCoclass> klass;
    FAIL_RETURN(other->GetCoclass(klass));
    if (nullptr == klass) {
        return NOERROR;
    }

    Integer number = 0;
    FAIL_RETURN(klass->GetInterfaceNumber(number));
    if (number <= 0) {
        return NOERROR;
    }

    Array<IMetaInterface*> interfaces(number);

    if (interfaces.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(klass->GetAllInterfaces(interfaces));

    for (Integer i = 0; i < number; i++) {
        if (nullptr != interfaces[i] && ExtendsInterface(interfaces[i], mInterface)) {
            result = true;
            break;
        }
    }

    return NOERROR;
}

ECode Class::AsSubclass(
    /* [in] */ IClass* klass,
    /* [out] */ AutoPtr<IClass>& result)
{
    result = nullptr;
    if (nullptr == klass) {
        return E_CLASS_CAST_EXCEPTION;
    }

    Boolean assignable = false;
    FAIL_RETURN(klass->IsAssignableFrom(this, assignable));
    if (!assignable) {
        return E_CLASS_CAST_EXCEPTION;
    }

    result = this;

    return NOERROR;
}

ECode Class::NewInstance(
    /* [out] */ AutoPtr<IInterface>& object)
{
    object = nullptr;

    if (mKind != ClassKind::COCLASS || nullptr == mCoclass) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    /*
     * The coclass is created through its default constructor, and a
     * constructor the CDL declares no argument for is the one.
     */
    Array<IConstructor*> constructors;
    Array<IConstructor*>* constructorsHeld = nullptr;
    ECode ecOfCtors = GetConstructors(&constructorsHeld);
    if (nullptr != constructorsHeld) {
        constructors = *constructorsHeld;
        delete constructorsHeld;
    }
    FAIL_RETURN(ecOfCtors);

    for (Integer i = 0; i < constructors.GetLength(); i++) {
        if (nullptr == constructors[i]) {
            continue;
        }

        AutoPtr<IMetaConstructor> metaConstructor;
        FAIL_RETURN(constructors[i]->GetMetadata(metaConstructor));
        if (nullptr == metaConstructor) {
            continue;
        }

        Boolean isDefault = false;
        FAIL_RETURN(metaConstructor->IsDefault(isDefault));

        /**
         * The constructor that takes nothing is the one java calls the
         * no-argument constructor, and it is the one to make an object out of.
         * The metadata marks as default only the constructor a coclass that
         * declares none of its own is given; one that declares Constructor()
         * itself is marked as nothing, so what it takes is asked as well.
         */
        Array<IClass*>* typesHeld = nullptr;
        ECode ecOfTypes = constructors[i]->GetParameterTypes(&typesHeld);
        Array<IClass*> types;
        if (nullptr != typesHeld) {
            types = *typesHeld;
            delete typesHeld;
        }
        if (!isDefault && ((FAILED(ecOfTypes)) || (0 != types.GetLength()))) {
            continue;
        }

        AutoPtr<IArgumentList> arguments;
        FAIL_RETURN(metaConstructor->CreateArgumentList(arguments));

        return metaConstructor->CreateObject(arguments, object);
    }

    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Class::GetKind(
    /* [out] */ ClassKind& kind)
{
    kind = mKind;
    return NOERROR;
}

ECode Class::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode Class::GetSimpleName(
    /* [out] */ String& name)
{
    name = mSimpleName;
    return NOERROR;
}

ECode Class::GetCanonicalName(
    /* [out] */ String& name)
{
    /**
     * The name a declared type is looked up by, which is the name
     * ForName takes: the full CDL name of it. GetName answers the short
     * name of it - the one the metadata of the component answers - so the
     * two are not the same thing for a declared type. A built-in type has
     * no namespace and keeps its name, and so does an array type.
     */
    if (mNamespace.GetLength() > 0) {
        name = mNamespace + String("::") + mName;
    }
    else {
        name = mName;
    }

    return NOERROR;
}

ECode Class::GetNamespace(
    /* [out] */ String& nameSpace)
{
    nameSpace = mNamespace;
    return NOERROR;
}

ECode Class::GetModifiers(
    /* [out] */ Integer& modifiers)
{
    switch (mKind) {
        case ClassKind::COCLASS:
            modifiers = IModifier::PUBLIC | IModifier::FINAL;
            break;
        case ClassKind::INTERFACE:
            modifiers = IModifier::PUBLIC | IModifier::INTERFACE | IModifier::ABSTRACT;
            break;
        case ClassKind::ENUMERATION:
            /*
             * What java answers for an enumeration of its own: it is final and
             * it is marked as one, and it is no abstract type.
             */
            modifiers = IModifier::PUBLIC | IModifier::FINAL | IModifier::ENUM;
            break;
        default:
            /*
             * A built-in type and an array are public, abstract and final,
             * which is what java answers for int.class and for String[].class.
             */
            modifiers = IModifier::PUBLIC | IModifier::ABSTRACT | IModifier::FINAL;
            break;
    }

    return NOERROR;
}

ECode Class::GetPackage(
    /* [out] */ AutoPtr<IPackage>& package)
{
    package = nullptr;

    /*
     * An array belongs to no package: java answers null for one, and so does
     * this, which is not the same as the package of the type its elements are
     * of - an array is not declared in a namespace.
     */
    if ((mKind == ClassKind::ARRAY) || mNamespace.IsEmpty()) {
        return NOERROR;
    }

    return CPackage::New(mNamespace, IID_IPackage, (IInterface**)&package);
}

ECode Class::GetClassLoader(
    /* [out] */ AutoPtr<IClassLoader>& loader)
{
    loader = GetComponentClassLoader();
    return NOERROR;
}

ECode Class::GetSuperclass(
    /* [out] */ AutoPtr<IClass>& superclass)
{
    /*
     * A component declares no subtype relation: a coclass extends no other
     * coclass and an interface extends only the interfaces its metadata
     * names, which GetInterfaces answers with.
     */
    superclass = nullptr;
    return NOERROR;
}

ECode Class::GetGenericSuperclass(
    /* [out] */ AutoPtr<IType>& superclass)
{
    superclass = nullptr;
    return NOERROR;
}

ECode Class::GetInterfaces(
    /* [out, callee] */ Array<IClass*>** interfaces)
{
    if (nullptr == interfaces) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (!mInterfacesBuilt) {
        Array<IClass*> list;

        if (nullptr != mCoclass) {
            Integer number = 0;
            FAIL_RETURN(mCoclass->GetInterfaceNumber(number));
            list = Array<IClass*>(number);
            if (number > 0) {
                Array<IMetaInterface*> metaInterfaces(number);

                if (metaInterfaces.IsNull()) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
                FAIL_RETURN(mCoclass->GetAllInterfaces(metaInterfaces));
                for (Integer i = 0; i < number; i++) {
                    if (nullptr == metaInterfaces[i]) {
                        continue;
                    }
                    AutoPtr<IClass> intf;
                    FAIL_RETURN(CClass::New(metaInterfaces[i], IID_IClass, (IInterface**)&intf));
                    list.Set(i, intf);
                }
            }
        } else if (nullptr != mInterface) {
            AutoPtr<IMetaInterface> base;
            FAIL_RETURN(mInterface->GetBaseInterface(base));
            if (nullptr != base) {
                list = Array<IClass*>(1);

                if (list.IsNull()) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
                AutoPtr<IClass> intf;
                FAIL_RETURN(CClass::New(base, IID_IClass, (IInterface**)&intf));
                list.Set(0, intf);
            } else {
                list = Array<IClass*>(0);
            }
        } else {
            list = Array<IClass*>(0);
        }

        mInterfaces = list;
        mInterfacesBuilt = true;
    }

    *interfaces = new Array<IClass*>(mInterfaces);

    return NOERROR;
}

ECode Class::GetGenericInterfaces(
    /* [out, callee] */ Array<IType*>** interfaces)
{
    if (nullptr == interfaces) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Array<IClass*> classes;
    Array<IClass*>* classesHeld = nullptr;
    FAIL_RETURN(GetInterfaces(&classesHeld));
    if (nullptr != classesHeld) {
        classes = *classesHeld;
        delete classesHeld;
    }

    Integer number = classes.GetLength();
    Array<IType*> types(number);

    if (types.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < number; i++) {
        types.Set(i, classes[i]);
    }

    *interfaces = new Array<IType*>(types);

    return NOERROR;
}

ECode Class::GetComponentType(
    /* [out] */ AutoPtr<IClass>& componentType)
{
    componentType = mComponentType;
    return NOERROR;
}

ECode Class::IsInterface(
    /* [out] */ Boolean& result)
{
    result = (mKind == ClassKind::INTERFACE);
    return NOERROR;
}

ECode Class::IsArray(
    /* [out] */ Boolean& result)
{
    result = (mKind == ClassKind::ARRAY);
    return NOERROR;
}

ECode Class::IsPrimitive(
    /* [out] */ Boolean& result)
{
    result = (mKind == ClassKind::PRIMITIVE);
    return NOERROR;
}

ECode Class::IsEnum(
    /* [out] */ Boolean& result)
{
    result = (mKind == ClassKind::ENUMERATION);
    return NOERROR;
}

ECode Class::IsAnnotation(
    /* [out] */ Boolean& result)
{
    /*
     * CDL declares no annotation type: the annotations of the component
     * model are the attributes the metadata of a component carries.
     */
    result = false;
    return NOERROR;
}

ECode Class::IsAnonymousClass(
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Class::IsLocalClass(
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Class::IsMemberClass(
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Class::IsSynthetic(
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode Class::GetEnumConstants(
    /* [out, callee] */ Array<IMetaEnumerator*>** constants)
{
    if (nullptr == constants) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (nullptr == mEnumeration) {
        /**
         * A class that is no enumeration has no constants, which java answers
         * null for: an empty array would say "an enumeration of none".
         */
        *constants = nullptr;
        return NOERROR;
    }

    Integer number = 0;
    FAIL_RETURN(mEnumeration->GetEnumeratorNumber(number));
    if (number <= 0) {
        *constants = new Array<IMetaEnumerator*>(Array<IMetaEnumerator*>(0));
        return NOERROR;
    }

    Array<IMetaEnumerator*> enumerators(number);
    FAIL_RETURN(mEnumeration->GetAllEnumerators(enumerators));

    *constants = new Array<IMetaEnumerator*>(enumerators);

    return NOERROR;
}

ECode Class::GetClasses(
    /* [out, callee] */ Array<IClass*>** classes)
{
    if (nullptr == classes) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /*
     * CDL declares no nested type: the type a name of a component declares
     * is a top level one.
     */
    *classes = new Array<IClass*>(Array<IClass*>(0));

    return NOERROR;
}

ECode Class::GetDeclaredClasses(
    /* [out, callee] */ Array<IClass*>** classes)
{
    return GetClasses(classes);
}

ECode Class::GetDeclaringClass(
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;
    return NOERROR;
}

ECode Class::GetEnclosingClass(
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;
    return NOERROR;
}

ECode Class::GetEnclosingConstructor(
    /* [out] */ AutoPtr<IConstructor>& constructor)
{
    constructor = nullptr;
    return NOERROR;
}

ECode Class::GetEnclosingMethod(
    /* [out] */ AutoPtr<IMethod>& method)
{
    method = nullptr;
    return NOERROR;
}

ECode Class::GetSigners(
    /* [out, callee] */ Array<IInterface*>** signers)
{
    if (nullptr == signers) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /*
     * A component is signed as a whole, no type of it carries a signer of
     * its own.
     */
    *signers = new Array<IInterface*>(Array<IInterface*>());

    return NOERROR;
}

ECode Class::GetMethods(
    /* [out, callee] */ Array<IMethod*>** methods)
{
    if (nullptr == methods) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (!mMethodsBuilt) {
        Array<IMetaInterface*> interfaces;
        Integer size = 0;

        if (nullptr != mCoclass) {
            Integer number = 0;
            FAIL_RETURN(mCoclass->GetInterfaceNumber(number));
            if (number > 0) {
                interfaces = Array<IMetaInterface*>(number);

                if (interfaces.IsNull()) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
                FAIL_RETURN(mCoclass->GetAllInterfaces(interfaces));
                for (Integer i = 0; i < number; i++) {
                    if (nullptr == interfaces[i]) {
                        continue;
                    }
                    Integer count = 0;
                    FAIL_RETURN(interfaces[i]->GetMethodNumber(count));
                    size += count;
                }
            }
        } else if (nullptr != mInterface) {
            FAIL_RETURN(mInterface->GetMethodNumber(size));
        }

        Array<IMethod*> list(size);
        Integer count = 0;

        if (nullptr != mCoclass) {
            for (Integer i = 0; i < interfaces.GetLength(); i++) {
                AppendMethods(interfaces[i], list, count);
            }
        } else if (nullptr != mInterface) {
            AppendMethods(mInterface, list, count);
        }

        mMethods = list;
        mMethodsBuilt = true;
    }

    *methods = new Array<IMethod*>(mMethods);

    return NOERROR;
}

ECode Class::GetDeclaredMethods(
    /* [out, callee] */ Array<IMethod*>** methods)
{
    if (nullptr == methods) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (!mDeclaredMethodsBuilt) {
        if (nullptr != mCoclass) {
            /* the interfaces a coclass serves declare all of its methods */
            Array<IMethod*>* mDeclaredMethodsHeld = nullptr;
            FAIL_RETURN(GetMethods(&mDeclaredMethodsHeld));
            if (nullptr != mDeclaredMethodsHeld) {
                mDeclaredMethods = *mDeclaredMethodsHeld;
                delete mDeclaredMethodsHeld;
            }
        } else if (nullptr != mInterface) {
            Integer size = 0;
            FAIL_RETURN(mInterface->GetDeclaredMethodNumber(size));

            Array<IMethod*> list(size);
            Integer count = 0;

            if (size > 0) {
                Array<IMetaMethod*> metaMethods(size);

                if (metaMethods.IsNull()) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
                FAIL_RETURN(mInterface->GetDeclaredMethods(metaMethods));
                for (Integer i = 0; i < size; i++) {
                    if (nullptr == metaMethods[i]) {
                        continue;
                    }
                    AutoPtr<IMethod> method;
                    FAIL_RETURN(
                        CMethod::New(metaMethods[i], this, IID_IMethod, (IInterface**)&method));
                    list.Set(count, method);
                    count++;
                }
            }

            mDeclaredMethods = list;
        } else {
            mDeclaredMethods = Array<IMethod*>(0);
        }

        mDeclaredMethodsBuilt = true;
    }

    *methods = new Array<IMethod*>(mDeclaredMethods);

    return NOERROR;
}

ECode Class::GetMethod(
    /* [in] */ const String& name,
    /* [in] */ const Array<IClass*>& types,
    /* [out] */ AutoPtr<IMethod>& method)
{
    method = nullptr;

    Array<IMethod*> methods;
    Array<IMethod*>* methodsHeld = nullptr;
    FAIL_RETURN(GetMethods(&methodsHeld));
    if (nullptr != methodsHeld) {
        methods = *methodsHeld;
        delete methodsHeld;
    }

    for (Integer i = 0; i < methods.GetLength(); i++) {
        IMethod* candidate = methods[i];
        if (nullptr == candidate) {
            continue;
        }

        String candidateName;
        FAIL_RETURN(candidate->GetName(candidateName));
        if (!candidateName.Equals(name)) {
            continue;
        }

        if (!TakesTheseTypes(candidate, types)) {
            continue;
        }

        method = candidate;
        return NOERROR;
    }

    return E_NOT_FOUND_EXCEPTION;
}


/**
 * Whether the method answers with the given name and signature: what says which
 * of two methods of one name is the one asked for when the only difference
 * between them is what they hand back.
 */
static Boolean HasNameAndSignature(
    /* [in] */ IMethod* candidate,
    /* [in] */ const String& name,
    /* [in] */ const String& signature)
{
    AutoPtr<IMember> member = IMember::Probe(candidate);
    if (member == nullptr) {
        return false;
    }

    String candidateName;
    if (FAILED(member->GetName(candidateName)) || !candidateName.Equals(name)) {
        return false;
    }

    AutoPtr<IMetaMethod> metaMethod;
    if (FAILED(candidate->GetMetadata(metaMethod)) || metaMethod == nullptr) {
        return false;
    }

    String candidateSignature;
    if (FAILED(metaMethod->GetSignature(candidateSignature))) {
        return false;
    }

    return candidateSignature.Equals(signature);
}

/**
 * Whether the constructor is the one of that signature.
 *
 * A coclass names every one of its constructors the same, so there is no name
 * to compare here - the signature is the whole of what tells two of them
 * apart, which is why it is what a caller has to give.
 */
static Boolean HasSignature(
    /* [in] */ IConstructor* candidate,
    /* [in] */ const String& signature)
{
    AutoPtr<IMetaConstructor> metaConstructor;
    if (FAILED(candidate->GetMetadata(metaConstructor)) || metaConstructor == nullptr) {
        return false;
    }

    String candidateSignature;
    if (FAILED(metaConstructor->GetSignature(candidateSignature))) {
        return false;
    }

    return candidateSignature.Equals(signature);
}

ECode Class::GetDeclaredMethod(
    /* [in] */ const String& name,
    /* [in] */ const Array<IClass*>& types,
    /* [out] */ AutoPtr<IMethod>& method)
{
    method = nullptr;

    Array<IMethod*> methods;
    Array<IMethod*>* methodsHeld = nullptr;
    ECode ecOfMethods = GetDeclaredMethods(&methodsHeld);
    if (nullptr != methodsHeld) {
        methods = *methodsHeld;
        delete methodsHeld;
    }
    FAIL_RETURN(ecOfMethods);

    for (Integer i = 0; i < methods.GetLength(); i++) {
        IMethod* candidate = methods[i];
        if (nullptr == candidate) {
            continue;
        }

        String candidateName;
        FAIL_RETURN(candidate->GetName(candidateName));
        if (!candidateName.Equals(name)) {
            continue;
        }

        if (!TakesTheseTypes(candidate, types)) {
            continue;
        }

        method = candidate;
        return NOERROR;
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode Class::GetConstructors(
    /* [out, callee] */ Array<IConstructor*>** constructors)
{
    if (nullptr == constructors) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (!mConstructorsBuilt) {
        Array<IConstructor*> list;

        if (mKind == ClassKind::COCLASS && nullptr != mCoclass) {
            Integer number = 0;
            FAIL_RETURN(mCoclass->GetConstructorNumber(number));
            list = Array<IConstructor*>(number);
            if (number > 0) {
                Array<IMetaConstructor*> metaConstructors(number);

                if (metaConstructors.IsNull()) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
                FAIL_RETURN(mCoclass->GetAllConstructors(metaConstructors));
                for (Integer i = 0; i < number; i++) {
                    if (nullptr == metaConstructors[i]) {
                        continue;
                    }
                    AutoPtr<IConstructor> constructor;
                    FAIL_RETURN(CConstructor::New(metaConstructors[i], this, IID_IConstructor,
                                                  (IInterface**)&constructor));
                    list.Set(i, constructor);
                }
            }
        } else {
            /* only a coclass is created, a built-in type and a declared
               interface hold no constructor */
            list = Array<IConstructor*>(0);
        }

        mConstructors = list;
        mConstructorsBuilt = true;
    }

    *constructors = new Array<IConstructor*>(mConstructors);

    return NOERROR;
}

ECode Class::GetDeclaredConstructors(
    /* [out, callee] */ Array<IConstructor*>** constructors)
{
    if (nullptr == constructors) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (!mDeclaredConstructorsBuilt) {
        /* a coclass extends no other coclass, every constructor it holds
           is one it declares */
        Array<IConstructor*>* mDeclaredConstructorsHeld = nullptr;
        FAIL_RETURN(GetConstructors(&mDeclaredConstructorsHeld));
        if (nullptr != mDeclaredConstructorsHeld) {
            mDeclaredConstructors = *mDeclaredConstructorsHeld;
            delete mDeclaredConstructorsHeld;
        }
        mDeclaredConstructorsBuilt = true;
    }

    *constructors = new Array<IConstructor*>(mDeclaredConstructors);

    return NOERROR;
}

ECode Class::GetMethod(
    /* [in] */ const String& name,
    /* [in] */ const String& signature,
    /* [out] */ AutoPtr<IMethod>& method)
{
    method = nullptr;

    Array<IMethod*> methods;
    Array<IMethod*>* methodsHeld = nullptr;
    FAIL_RETURN(GetMethods(&methodsHeld));
    if (nullptr != methodsHeld) {
        methods = *methodsHeld;
        delete methodsHeld;
    }

    for (Integer i = 0; i < methods.GetLength(); i++) {
        if (nullptr == methods[i]) {
            continue;
        }

        if (!HasNameAndSignature(methods[i], name, signature)) {
            continue;
        }

        method = methods[i];
        return NOERROR;
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode Class::GetDeclaredMethod(
    /* [in] */ const String& name,
    /* [in] */ const String& signature,
    /* [out] */ AutoPtr<IMethod>& method)
{
    method = nullptr;

    Array<IMethod*> methods;
    Array<IMethod*>* methodsHeld = nullptr;
    FAIL_RETURN(GetDeclaredMethods(&methodsHeld));
    if (nullptr != methodsHeld) {
        methods = *methodsHeld;
        delete methodsHeld;
    }

    for (Integer i = 0; i < methods.GetLength(); i++) {
        if (nullptr == methods[i]) {
            continue;
        }

        if (!HasNameAndSignature(methods[i], name, signature)) {
            continue;
        }

        method = methods[i];
        return NOERROR;
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode Class::GetConstructor(
    /* [in] */ const Array<IClass*>& types,
    /* [out] */ AutoPtr<IConstructor>& constructor)
{
    constructor = nullptr;

    Array<IConstructor*> constructors;
    Array<IConstructor*>* constructorsHeld = nullptr;
    ECode ecOfCtors = GetConstructors(&constructorsHeld);
    if (nullptr != constructorsHeld) {
        constructors = *constructorsHeld;
        delete constructorsHeld;
    }
    FAIL_RETURN(ecOfCtors);

    for (Integer i = 0; i < constructors.GetLength(); i++) {
        IConstructor* candidate = constructors[i];
        if (nullptr == candidate) {
            continue;
        }

        Array<IClass*> parameterTypes;
        Array<IClass*>* parameterTypesHeld = nullptr;
        ECode ecOfParameterTypes = candidate->GetParameterTypes(&parameterTypesHeld);
        if (nullptr != parameterTypesHeld) {
            parameterTypes = *parameterTypesHeld;
            delete parameterTypesHeld;
        }
        /**
         * A constructor whose parameters name a type of another component is
         * one whose types cannot be worked out here: it is not the one asked
         * for, and answering that the whole class has nothing to match it
         * would hide the ones it can match.
         */
        if (FAILED(ecOfParameterTypes)) {
            continue;
        }

        if (NamesSameTypes(parameterTypes, types)) {
            constructor = candidate;
            return NOERROR;
        }
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode Class::GetDeclaredConstructor(
    /* [in] */ const Array<IClass*>& types,
    /* [out] */ AutoPtr<IConstructor>& constructor)
{
    return GetConstructor(types, constructor);
}

ECode Class::GetConstructor(
    /* [in] */ const String& signature,
    /* [out] */ AutoPtr<IConstructor>& constructor)
{
    constructor = nullptr;

    Array<IConstructor*> constructors;
    Array<IConstructor*>* constructorsHeld = nullptr;
    ECode ecOfCtors = GetConstructors(&constructorsHeld);
    if (nullptr != constructorsHeld) {
        constructors = *constructorsHeld;
        delete constructorsHeld;
    }
    FAIL_RETURN(ecOfCtors);

    for (Integer i = 0; i < constructors.GetLength(); i++) {
        if (nullptr == constructors[i]) {
            continue;
        }

        if (!HasSignature(constructors[i], signature)) {
            continue;
        }

        constructor = constructors[i];
        return NOERROR;
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode Class::GetDeclaredConstructor(
    /* [in] */ const String& signature,
    /* [out] */ AutoPtr<IConstructor>& constructor)
{
    return GetConstructor(signature, constructor);
}

ECode Class::GetFields(
    /* [out, callee] */ Array<IField*>** fields)
{
    if (nullptr == fields) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (!mFieldsBuilt) {
        Array<IField*> list;

        if (nullptr != mCoclass) {
            Integer number = 0;
            FAIL_RETURN(mCoclass->GetConstantNumber(number));
            list = Array<IField*>(number);
            if (number > 0) {
                Array<IMetaConstant*> constants(number);

                if (constants.IsNull()) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
                FAIL_RETURN(mCoclass->GetAllConstants(constants));
                for (Integer i = 0; i < number; i++) {
                    if (nullptr == constants[i]) {
                        continue;
                    }
                    AutoPtr<IField> field;
                    FAIL_RETURN(CField::New(constants[i], this, IID_IField, (IInterface**)&field));
                    list.Set(i, field);
                }
            }
        } else if (nullptr != mInterface) {
            Integer number = 0;
            FAIL_RETURN(mInterface->GetConstantNumber(number));
            list = Array<IField*>(number);
            Integer count = 0;
            AppendConstants(mInterface, false, list, count);
        } else {
            list = Array<IField*>(0);
        }

        mFields = list;
        mFieldsBuilt = true;
    }

    *fields = new Array<IField*>(mFields);

    return NOERROR;
}

ECode Class::GetDeclaredFields(
    /* [out, callee] */ Array<IField*>** fields)
{
    if (nullptr == fields) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (!mDeclaredFieldsBuilt) {
        if (nullptr != mCoclass) {
            /* the constants a coclass declares are the ones it holds */
            Array<IField*>* mDeclaredFieldsHeld = nullptr;
            FAIL_RETURN(GetFields(&mDeclaredFieldsHeld));
            if (nullptr != mDeclaredFieldsHeld) {
                mDeclaredFields = *mDeclaredFieldsHeld;
                delete mDeclaredFieldsHeld;
            }
        } else if (nullptr != mInterface) {
            /*
             * The metadata of an interface holds the constants of its base
             * interface as well, and a constant the base interface declares
             * is inherited, not declared, so the ones the base holds are
             * left out.
             */
            AutoPtr<IMetaInterface> base;
            FAIL_RETURN(mInterface->GetBaseInterface(base));

            Integer number = 0;
            FAIL_RETURN(mInterface->GetConstantNumber(number));

            Array<IMetaConstant*> constants;
            if (number > 0) {
                constants = Array<IMetaConstant*>(number);
                FAIL_RETURN(mInterface->GetAllConstants(constants));
            }

            Array<IField*> list(number);
            Integer count = 0;

            for (Integer i = 0; i < number; i++) {
                IMetaConstant* constant = constants[i];
                if (nullptr == constant) {
                    continue;
                }

                if (nullptr != base) {
                    String name;
                    FAIL_RETURN(constant->GetName(name));

                    AutoPtr<IMetaConstant> inherited;
                    if (SUCCEEDED(base->GetConstant(name, inherited)) && nullptr != inherited) {
                        continue;
                    }
                }

                AutoPtr<IField> field;
                FAIL_RETURN(CField::New(constant, this, IID_IField, (IInterface**)&field));
                list.Set(count, field);
                count++;
            }

            if (count != number) {
                /*
                 * The array the caller is handed holds no empty slot, so
                 * the fields are gathered in an array of their own.
                 */
                Array<IField*> declared(count);

                if (declared.IsNull()) {
                    return E_OUT_OF_MEMORY_ERROR;
                }
                for (Integer i = 0; i < count; i++) {
                    declared.Set(i, list[i]);
                }
                mDeclaredFields = declared;
            } else {
                mDeclaredFields = list;
            }
        } else {
            mDeclaredFields = Array<IField*>(0);
        }

        mDeclaredFieldsBuilt = true;
    }

    *fields = new Array<IField*>(mDeclaredFields);

    return NOERROR;
}

ECode Class::GetField(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IField>& field)
{
    field = nullptr;

    AutoPtr<IMetaConstant> constant;
    if (nullptr != mCoclass) {
        FAIL_RETURN(mCoclass->GetConstant(name, constant));
    } else if (nullptr != mInterface) {
        FAIL_RETURN(mInterface->GetConstant(name, constant));
    } else {
        return E_CONST_NOT_FOUND_EXCEPTION;
    }

    if (nullptr == constant) {
        return E_CONST_NOT_FOUND_EXCEPTION;
    }

    return CField::New(constant, this, IID_IField, (IInterface**)&field);
}

ECode Class::GetDeclaredField(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IField>& field)
{
    field = nullptr;

    if (nullptr != mInterface) {
        /*
         * A constant the base interface declares is inherited by the
         * interface, so the interface declares one name only when the base
         * declares no constant of that name.
         */
        AutoPtr<IMetaInterface> base;
        FAIL_RETURN(mInterface->GetBaseInterface(base));
        if (nullptr != base) {
            AutoPtr<IMetaConstant> inherited;
            if (SUCCEEDED(base->GetConstant(name, inherited)) && nullptr != inherited) {
                return E_CONST_NOT_FOUND_EXCEPTION;
            }
        }
    }

    return GetField(name, field);
}

ECode Class::ForName(
    /* [in] */ const String& name,
    /* [in] */ Boolean initialize,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;

    if (name.IsEmpty()) {
        return E_CLASS_NOT_FOUND_EXCEPTION;
    }

    /* the handle, the class object that stands for no type */
    if (name.Equals("?")) {
        return CClass::New(IID_IClass, (IInterface**)&klass);
    }

    /* an array type, the name of its element type followed by "[]" */
    if (name.EndsWith("[]")) {
        AutoPtr<IClass> componentType;
        FAIL_RETURN(
            ForName(name.Substring(0, name.GetLength() - 2), initialize, loader, componentType));
        return GetArrayClass(componentType, klass);
    }

    /* a built-in type, the leaf name of one */
    TypeKind kind;
    if (FindPrimitiveKind(name, kind)) {
        return NewPrimitiveClass(kind, klass);
    }

    /*
     * A component has no initializer of its own, so `initialize` is
     * accepted and has nothing to do.
     */
    return NewDeclaredClass(name, loader, klass);
}

ECode Class::GetPrimitiveClass(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;

    TypeKind kind;
    if (!FindPrimitiveKind(name, kind)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return NewPrimitiveClass(kind, klass);
}

ECode Class::GetWrapperClass(
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;

    if (mKind != ClassKind::COCLASS) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    TypeKind kind;
    if (mSimpleName.Equals("CBoolean")) {
        kind = TypeKind::Boolean;
    } else if (mSimpleName.Equals("CByte")) {
        kind = TypeKind::Byte;
    } else if (mSimpleName.Equals("CChar") || mSimpleName.Equals("CCharacter")) {
        kind = TypeKind::Char;
    } else if (mSimpleName.Equals("CDouble")) {
        kind = TypeKind::Double;
    } else if (mSimpleName.Equals("CFloat")) {
        kind = TypeKind::Float;
    } else if (mSimpleName.Equals("CInteger")) {
        kind = TypeKind::Integer;
    } else if (mSimpleName.Equals("CLong")) {
        kind = TypeKind::Long;
    } else if (mSimpleName.Equals("CShort")) {
        kind = TypeKind::Short;
    } else if (mSimpleName.Equals("CString")) {
        kind = TypeKind::String;
    } else {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    return NewPrimitiveClass(kind, klass);
}

ECode Class::GetArrayClass(
    /* [in] */ IClass* componentType,
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;
    if (nullptr == componentType) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return CClass::New(componentType, IID_IClass, (IInterface**)&klass);
}

ECode Class::GetClassOf(
    /* [in] */ IMetaType* type,
    /* [out] */ AutoPtr<IClass>& klass)
{
    return ClassOfMetaType(type, klass);
}

ECode Class::DesiredAssertionStatus(
    /* [out] */ Boolean& enabled)
{
    enabled = false;
    return NOERROR;
}

ECode Class::GetCoclass(
    /* [out] */ AutoPtr<IMetaCoclass>& klass)
{
    klass = mCoclass;
    return NOERROR;
}

ECode Class::GetInterface(
    /* [out] */ AutoPtr<IMetaInterface>& intf)
{
    intf = mInterface;
    return NOERROR;
}

ECode Class::GetEnumeration(
    /* [out] */ AutoPtr<IMetaEnumeration>& enumeration)
{
    enumeration = mEnumeration;
    return NOERROR;
}

ECode Class::GetTypeKind(
    /* [out] */ TypeKind& kind)
{
    switch (mKind) {
        case ClassKind::PRIMITIVE:
            kind = mPrimitiveKind;
            break;
        case ClassKind::ARRAY:
            kind = TypeKind::Array;
            break;
        case ClassKind::INTERFACE:
            kind = TypeKind::Interface;
            break;
        case ClassKind::COCLASS:
            kind = TypeKind::Coclass;
            break;
        case ClassKind::ENUMERATION:
            kind = TypeKind::Enum;
            break;
        default:
            kind = TypeKind::Unknown;
            break;
    }

    return NOERROR;
}

ECode Class::ToString(
    /* [out] */ String& str)
{
    switch (mKind) {
        case ClassKind::COCLASS:
            str = String("class ") + mName;
            break;
        case ClassKind::INTERFACE:
            str = String("interface ") + mName;
            break;
        case ClassKind::ENUMERATION:
            str = String("enum ") + mName;
            break;
        case ClassKind::ARRAY:
            /* java.lang.Class prints an array type as "[I" and the like;
               a COMO array type is named by its element type, so this is
               what it prints */
            str = String("class ") + mName;
            break;
        case ClassKind::PRIMITIVE: {
            const char* name = PrintedNameOfTypeKind(mPrimitiveKind);
            str = (nullptr != name) ? String(name) : mName;
            break;
        }
        default:
            /* the handle that stands for no type holds no name at all */
            str = mName;
            break;
    }

    return NOERROR;
}

ECode Class::ToGenericString(
    /* [out] */ String& str)
{
    return ToString(str);
}

ECode Class::GetHashCode(
    /* [out] */ Integer& hash)
{
    hash = (Integer)mName.GetHashCode();
    return NOERROR;
}

ECode Class::GetTypeName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode Class::GetAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    annotation = nullptr;
    return NOERROR;
}

ECode Class::GetAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /* the metadata of a CDL declaration carries no annotation */
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));

    return NOERROR;
}

ECode Class::GetAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return GetAnnotations(annotations);
}

ECode Class::GetDeclaredAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    annotation = nullptr;
    return NOERROR;
}

ECode Class::GetDeclaredAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return GetAnnotations(annotations);
}

ECode Class::GetDeclaredAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return GetAnnotations(annotations);
}

ECode Class::IsAnnotationPresent(
    /* [in] */ IClass* annotationType,
    /* [out] */ Boolean& present)
{
    present = false;
    return NOERROR;
}

ECode Class::GetTypeParameters(
    /* [out, callee] */ Array<ITypeVariable*>** params)
{
    if (nullptr == params) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /* CDL declares a generic type no way */
    *params = new Array<ITypeVariable*>(Array<ITypeVariable*>(0));

    return NOERROR;
}

void Class::BuildNames()
{
    if (nullptr != mCoclass) {
        mCoclass->GetName(mName);
        mCoclass->GetNamespace(mNamespace);
    } else if (nullptr != mInterface) {
        mInterface->GetName(mName);
        mInterface->GetNamespace(mNamespace);
    } else if (nullptr != mEnumeration) {
        mEnumeration->GetName(mName);
        mEnumeration->GetNamespace(mNamespace);
    } else {
        return;
    }

    /*
     * The leaf of a CDL name is the name of the type without its namespace,
     * the one GetSimpleName answers with.
     */
    Integer index = mName.LastIndexOf("::");
    mSimpleName = (index >= 0) ? mName.Substring(index + 2) : mName;
}

AutoPtr<IClassLoader> Class::GetComponentClassLoader()
{
    if (nullptr != mLoader) {
        return mLoader;
    }

    if (nullptr != mCoclass) {
        AutoPtr<IClassLoader> loader;
        if (SUCCEEDED(mCoclass->GetClassLoader(loader)) && nullptr != loader) {
            return loader;
        }
    }

    /*
     * A built-in type and an array type belong to no component, so they
     * have no class loader of their own, and a declared type was looked up
     * through the loader of the system.
     */
    if (!IsDeclaredType()) {
        return nullptr;
    }

    return ClassLoader::GetSystemClassLoader();
}

Boolean Class::IsDeclaredType() const
{
    return mKind == ClassKind::COCLASS || mKind == ClassKind::INTERFACE ||
           mKind == ClassKind::ENUMERATION;
}

ECode Class::ClassOfParameter(
    /* [in] */ IMetaParameter* param,
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;
    if (nullptr == param) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<IMetaType> type;
    FAIL_RETURN(param->GetType(type));

    return ClassOfMetaType(type, klass);
}

ECode Class::ClassOfMetaType(
    /* [in] */ IMetaType* type,
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;
    if (nullptr == type) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    TypeKind kind;
    FAIL_RETURN(type->GetTypeKind(kind));

    if (kind == TypeKind::Array) {
        AutoPtr<IMetaType> element;
        FAIL_RETURN(type->GetElementType(element));

        AutoPtr<IClass> componentType;
        FAIL_RETURN(ClassOfMetaType(element, componentType));

        return GetArrayClass(componentType, klass);
    }

    if (kind == TypeKind::Coclass || kind == TypeKind::Interface) {
        String name;
        FAIL_RETURN(type->GetName(name));
        return NewDeclaredClass(name, nullptr, klass);
    }

    /*
     * An enumeration is reached through the metadata of the component that
     * declares it, which a type of a member names no way.
     */
    if (kind == TypeKind::Enum) {
        return E_CLASS_NOT_FOUND_EXCEPTION;
    }

    return NewPrimitiveClass(kind, klass);
}


void Class::AppendConstants(
    /* [in] */ IMetaInterface* intf,
    /* [in] */ Boolean inherited,
    /* [in, out] */ Array<IField*>& fields,
    /* [in, out] */ Integer& count)
{
    if (nullptr == intf || count >= fields.GetLength()) {
        return;
    }

    /*
     * A constant the metadata of a base interface declares belongs to the
     * base, so the declaring class of a constant is the interface this
     * handle stands for only when the constant is declared, not inherited.
     */
    AutoPtr<IClass> declaringClass;
    if (!inherited && intf == mInterface) {
        declaringClass = this;
    } else {
        CClass::New(intf, IID_IClass, (IInterface**)&declaringClass);
    }

    Integer number = 0;
    intf->GetConstantNumber(number);

    for (Integer i = 0; i < number && count < fields.GetLength(); i++) {
        AutoPtr<IMetaConstant> constant;
        if (FAILED(intf->GetConstant(i, constant)) || nullptr == constant) {
            continue;
        }

        AutoPtr<IField> field;
        if (FAILED(CField::New(constant, declaringClass, IID_IField, (IInterface**)&field))) {
            continue;
        }

        fields.Set(count, field);
        count++;
    }
}

void Class::AppendMethods(
    /* [in] */ IMetaInterface* intf,
    /* [in, out] */ Array<IMethod*>& methods,
    /* [in, out] */ Integer& count)
{
    if (nullptr == intf || count >= methods.GetLength()) {
        return;
    }

    /*
     * The list of an interface is the list of its base interface followed by
     * the methods it declares, which is how the metadata builds it. Walking it
     * that way round is what says which interface declares a method: a method
     * the base declares belongs to the base, and its declaring class is the
     * class object of the base rather than the one the list was asked of.
     */
    AutoPtr<IMetaInterface> base;
    if (SUCCEEDED(intf->GetBaseInterface(base)) && nullptr != base) {
        AppendMethods(base, methods, count);
    }

    Integer number = 0;
    Integer declared = 0;
    intf->GetMethodNumber(number);
    intf->GetDeclaredMethodNumber(declared);

    /*
     * The declared ones come last, so the ones before them are the ones the
     * base interface declares - and those are the base's to answer for.
     */
    Integer from = number - declared;

    AutoPtr<IClass> declaringClass;
    if (intf == mInterface) {
        declaringClass = this;
    } else {
        CClass::New(intf, IID_IClass, (IInterface**)&declaringClass);
    }

    for (Integer i = from; i < number && count < methods.GetLength(); i++) {
        AutoPtr<IMetaMethod> metaMethod;
        if (FAILED(intf->GetMethod(i, metaMethod)) || nullptr == metaMethod) {
            continue;
        }

        AutoPtr<IMethod> method;
        if (FAILED(CMethod::New(metaMethod, declaringClass, IID_IMethod, (IInterface**)&method))) {
            continue;
        }

        methods.Set(count, method);
        count++;
    }
}

ECode Class::NewPrimitiveClass(
    /* [in] */ TypeKind kind,
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;

    if (nullptr == NameOfTypeKind(kind)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return CClass::New(kind, IID_IClass, (IInterface**)&klass);
}

ECode Class::NewDeclaredClass(
    /* [in] */ const String& name,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = nullptr;
    if (name.IsEmpty()) {
        return E_CLASS_NOT_FOUND_EXCEPTION;
    }

    /*
     * The loader reaches the metadata of a coclass and of an interface out
     * of the name the declaration reads, and the constructor of the class
     * object answers with E_CLASS_NOT_FOUND_EXCEPTION when neither holds
     * the name.
     */
    return CClass::New(name, loader, IID_IClass, (IInterface**)&klass);
}

Boolean Class::FindPrimitiveKind(
    /* [in] */ const String& name,
    /* [out] */ TypeKind& kind)
{
    if (name.IsEmpty()) {
        return false;
    }
    // The longest name of a built-in type is "boolean". A name longer than
    // that is not one of them, and is answered without making a lower case copy
    // of it first - which on a name of a few hundred thousand chars is the
    // whole cost of the call.
    if (name.GetLength() > 8) {
        return false;
    }

    String lower = name.ToLowerCase();
    for (Integer i = 0; i < sPrimitiveTypeNumber; i++) {
        String leaf(sPrimitiveTypes[i].mName);
        if (leaf.ToLowerCase().Equals(lower)) {
            kind = sPrimitiveTypes[i].mKind;
            return true;
        }
    }

    return false;
}

}  // namespace core
}  // namespace como
