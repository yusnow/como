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

#ifndef COMO_CORE_CLASS_H_
#define COMO_CORE_CLASS_H_

#include "como/core/SyncObject.h"
#include "como.core.IClass.h"
#include "como.core.IConstructor.h"
#include "como.core.IField.h"
#include "como.core.IMethod.h"

namespace como {
namespace core {

/**
 * The implementation of IClass, the counterpart of java.lang.Class.
 *
 * A class object is a handle built from the metadata that names a type:
 * the IMetaCoclass of a coclass, the IMetaInterface of an interface, the
 * IMetaEnumeration of an enumeration, the TypeKind of a built-in type,
 * and the class object of the element type of an array type.
 *
 * The class is the base of CClass, the coclass the metadata declares, so
 * every constructor of the CDL declaration is answered here.
 */
class COM_PUBLIC Class
    : public SyncObject
    , public IClass
{
public:
    COMO_INTERFACE_DECL();

    Class();

    /*
     * The handle that stands for no type, the one CClass::New() makes.
     */
    ECode Constructor();

    /*
     * The class object of the named declared type, looked for through the
     * system class loader.
     */
    ECode Constructor(
        /* [in] */ const String& className);

    /*
     * The class object of the named declared type, looked for through the
     * given class loader.
     */
    ECode Constructor(
        /* [in] */ const String& className,
        /* [in] */ IClassLoader* loader);

    /*
     * The class object of the named built-in type.
     */
    ECode Constructor(
        /* [in] */ TypeKind kind);

    /*
     * The class object of the array type whose element type is the given
     * one.
     */
    ECode Constructor(
        /* [in] */ IClass* componentType);

    /*
     * The class object of a coclass the metadata describes.
     */
    ECode Constructor(
        /* [in] */ IMetaCoclass* klass);

    /*
     * The class object of an interface the metadata describes.
     */
    ECode Constructor(
        /* [in] */ IMetaInterface* intf);

    /*
     * The class object of an enumeration the metadata describes.
     */
    ECode Constructor(
        /* [in] */ IMetaEnumeration* enumeration);

    //@{
    /*
     * IClass
     */

    ECode Equals(
        /* [in] */ IClass* other,
        /* [out] */ Boolean& same) override;

    ECode IsInstance(
        /* [in] */ IInterface* object,
        /* [out] */ Boolean& result) override;

    ECode Cast(
        /* [in] */ IInterface* object,
        /* [out] */ AutoPtr<IInterface>& result) override;

    ECode IsAssignableFrom(
        /* [in] */ IClass* other,
        /* [out] */ Boolean& result) override;

    ECode AsSubclass(
        /* [in] */ IClass* klass,
        /* [out] */ AutoPtr<IClass>& result) override;

    ECode NewInstance(
        /* [out] */ AutoPtr<IInterface>& object) override;

    ECode GetKind(
        /* [out] */ ClassKind& kind) override;

    ECode GetName(
        /* [out] */ String& name) override;

    ECode GetSimpleName(
        /* [out] */ String& name) override;

    ECode GetCanonicalName(
        /* [out] */ String& name) override;

    ECode GetNamespace(
        /* [out] */ String& nameSpace) override;

    ECode GetModifiers(
        /* [out] */ Integer& modifiers) override;

    ECode GetPackage(
        /* [out] */ AutoPtr<IPackage>& package) override;

    ECode GetClassLoader(
        /* [out] */ AutoPtr<IClassLoader>& loader) override;

    ECode GetSuperclass(
        /* [out] */ AutoPtr<IClass>& superclass) override;

    ECode GetGenericSuperclass(
        /* [out] */ AutoPtr<IType>& superclass) override;

    ECode GetInterfaces(
        /* [out, callee] */ Array<IClass*>** interfaces) override;

    ECode GetGenericInterfaces(
        /* [out, callee] */ Array<IType*>** interfaces) override;

    ECode GetComponentType(
        /* [out] */ AutoPtr<IClass>& componentType) override;

    ECode IsInterface(
        /* [out] */ Boolean& result) override;

    ECode IsArray(
        /* [out] */ Boolean& result) override;

    ECode IsPrimitive(
        /* [out] */ Boolean& result) override;

    ECode IsEnum(
        /* [out] */ Boolean& result) override;

    ECode IsAnnotation(
        /* [out] */ Boolean& result) override;

    ECode IsAnonymousClass(
        /* [out] */ Boolean& result) override;

    ECode IsLocalClass(
        /* [out] */ Boolean& result) override;

    ECode IsMemberClass(
        /* [out] */ Boolean& result) override;

    ECode IsSynthetic(
        /* [out] */ Boolean& result) override;

    ECode GetEnumConstants(
        /* [out, callee] */ Array<IMetaEnumerator*>** constants) override;

    ECode GetClasses(
        /* [out, callee] */ Array<IClass*>** classes) override;

    ECode GetDeclaredClasses(
        /* [out, callee] */ Array<IClass*>** classes) override;

    ECode GetDeclaringClass(
        /* [out] */ AutoPtr<IClass>& klass) override;

    ECode GetEnclosingClass(
        /* [out] */ AutoPtr<IClass>& klass) override;

    ECode GetEnclosingConstructor(
        /* [out] */ AutoPtr<IConstructor>& constructor) override;

    ECode GetEnclosingMethod(
        /* [out] */ AutoPtr<IMethod>& method) override;

    ECode GetSigners(
        /* [out, callee] */ Array<IInterface*>** signers) override;

    ECode GetMethods(
        /* [out, callee] */ Array<IMethod*>** methods) override;

    ECode GetDeclaredMethods(
        /* [out, callee] */ Array<IMethod*>** methods) override;

    ECode GetMethod(
        /* [in] */ const String& name,
        /* [in] */ const Array<IClass*>& types,
        /* [out] */ AutoPtr<IMethod>& method) override;

    ECode GetMethod(
        /* [in] */ const String& name,
        /* [in] */ const String& signature,
        /* [out] */ AutoPtr<IMethod>& method) override;

    ECode GetDeclaredMethod(
        /* [in] */ const String& name,
        /* [in] */ const Array<IClass*>& types,
        /* [out] */ AutoPtr<IMethod>& method) override;

    ECode GetDeclaredMethod(
        /* [in] */ const String& name,
        /* [in] */ const String& signature,
        /* [out] */ AutoPtr<IMethod>& method) override;

    ECode GetConstructors(
        /* [out, callee] */ Array<IConstructor*>** constructors) override;

    ECode GetDeclaredConstructors(
        /* [out, callee] */ Array<IConstructor*>** constructors) override;

    ECode GetConstructor(
        /* [in] */ const Array<IClass*>& types,
        /* [out] */ AutoPtr<IConstructor>& constructor) override;

    ECode GetDeclaredConstructor(
        /* [in] */ const Array<IClass*>& types,
        /* [out] */ AutoPtr<IConstructor>& constructor) override;

    ECode GetConstructor(
        /* [in] */ const String& signature,
        /* [out] */ AutoPtr<IConstructor>& constructor) override;

    ECode GetDeclaredConstructor(
        /* [in] */ const String& signature,
        /* [out] */ AutoPtr<IConstructor>& constructor) override;

    ECode GetFields(
        /* [out, callee] */ Array<IField*>** fields) override;

    ECode GetDeclaredFields(
        /* [out, callee] */ Array<IField*>** fields) override;

    ECode GetField(
        /* [in] */ const String& name,
        /* [out] */ AutoPtr<IField>& field) override;

    ECode GetDeclaredField(
        /* [in] */ const String& name,
        /* [out] */ AutoPtr<IField>& field) override;

    ECode ForName(
        /* [in] */ const String& name,
        /* [in] */ Boolean initialize,
        /* [in] */ IClassLoader* loader,
        /* [out] */ AutoPtr<IClass>& klass) override;

    ECode GetPrimitiveClass(
        /* [in] */ const String& name,
        /* [out] */ AutoPtr<IClass>& klass) override;

    ECode GetWrapperClass(
        /* [out] */ AutoPtr<IClass>& klass) override;

    ECode GetArrayClass(
        /* [in] */ IClass* componentType,
        /* [out] */ AutoPtr<IClass>& klass) override;

    ECode GetClassOf(
        /* [in] */ IMetaType* type,
        /* [out] */ AutoPtr<IClass>& klass) override;

    ECode DesiredAssertionStatus(
        /* [out] */ Boolean& enabled) override;

    ECode GetCoclass(
        /* [out] */ AutoPtr<IMetaCoclass>& klass) override;

    ECode GetInterface(
        /* [out] */ AutoPtr<IMetaInterface>& intf) override;

    ECode GetEnumeration(
        /* [out] */ AutoPtr<IMetaEnumeration>& enumeration) override;

    ECode GetTypeKind(
        /* [out] */ TypeKind& kind) override;

    ECode ToString(
        /* [out] */ String& str) override;

    ECode ToGenericString(
        /* [out] */ String& str) override;

    ECode GetHashCode(
        /* [out] */ Integer& hash) override;

    //@}

    //@{
    /*
     * IType
     */

    ECode GetTypeName(
        /* [out] */ String& name) override;

    //@}

    //@{
    /*
     * IAnnotatedElement
     */

    ECode GetAnnotation(
        /* [in] */ IClass* annotationType,
        /* [out] */ AutoPtr<IAnnotation>& annotation) override;

    ECode GetAnnotations(
        /* [out, callee] */ Array<IAnnotation*>** annotations) override;

    ECode GetAnnotationsByType(
        /* [in] */ IClass* annotationType,
        /* [out, callee] */ Array<IAnnotation*>** annotations) override;

    ECode GetDeclaredAnnotation(
        /* [in] */ IClass* annotationType,
        /* [out] */ AutoPtr<IAnnotation>& annotation) override;

    ECode GetDeclaredAnnotations(
        /* [out, callee] */ Array<IAnnotation*>** annotations) override;

    ECode GetDeclaredAnnotationsByType(
        /* [in] */ IClass* annotationType,
        /* [out, callee] */ Array<IAnnotation*>** annotations) override;

    ECode IsAnnotationPresent(
        /* [in] */ IClass* annotationType,
        /* [out] */ Boolean& present) override;

    //@}

    //@{
    /*
     * IGenericDeclaration
     */

    ECode GetTypeParameters(
        /* [out, callee] */ Array<ITypeVariable*>** params) override;

    //@}

protected:
    /*
     * Fills the name, the namespace and the simple name from the metadata
     * the handle was built with.
     */
    void BuildNames();

    /*
     * Answers with the class loader of the component of the type, the one
     * GetClassLoader returns.
     */
    AutoPtr<IClassLoader> GetComponentClassLoader();

    /*
     * Tells whether the type is a coclass, an interface or an enumeration,
     * the kinds a component declares.
     */
    Boolean IsDeclaredType() const;

    /*
     * Answers with the class object of a method parameter type, the
     * bridge GetClassOf makes for the metadata of a member.
     */
    ECode ClassOfParameter(
        /* [in] */ IMetaParameter* param,
        /* [out] */ AutoPtr<IClass>& klass);

    /*
     * Answers with the class object of a metadata type, the bridge a
     * constant or a parameter is described with.
     */
    ECode ClassOfMetaType(
        /* [in] */ IMetaType* type,
        /* [out] */ AutoPtr<IClass>& klass);

    /*
     * Appends the constants declared by an interface, and the ones of its
     * base interface, to an array of fields.
     */
    void AppendConstants(
        /* [in] */ IMetaInterface* intf,
        /* [in] */ Boolean inherited,
        /* [in, out] */ Array<IField*>& fields,
        /* [in, out] */ Integer& count);

    /*
     * Appends the methods of an interface to an array of methods: the ones of
     * its base interface first, which are where the list of the interface puts
     * them, and then the ones it declares. Each method is handed a class
     * object of the interface that declares it, so that GetDeclaringClass of a
     * method answers the interface the method belongs to rather than the one
     * the list was asked of.
     */
    void AppendMethods(
        /* [in] */ IMetaInterface* intf,
        /* [in, out] */ Array<IMethod*>& methods,
        /* [in, out] */ Integer& count);

    /*
     * Builds the class object of a built-in type.
     */
    static ECode NewPrimitiveClass(
        /* [in] */ TypeKind kind,
        /* [out] */ AutoPtr<IClass>& klass);

    /*
     * Builds the class object of a declared type found through a loader.
     */
    static ECode NewDeclaredClass(
        /* [in] */ const String& name,
        /* [in] */ IClassLoader* loader,
        /* [out] */ AutoPtr<IClass>& klass);

    /*
     * Matches the name of a built-in type without regard to case.
     */
    static Boolean FindPrimitiveKind(
        /* [in] */ const String& name,
        /* [out] */ TypeKind& kind);

protected:
    /*
     * The kind of the type this handle stands for.
     */
    ClassKind mKind = ClassKind::UNKNOWN;

    /*
     * The built-in type of a primitive, the metadata kind GetTypeKind
     * reports.
     */
    TypeKind mPrimitiveKind = TypeKind::Unknown;

    /*
     * The full CDL name of the type.
     */
    String mName;

    /*
     * The name of the type without its namespace.
     */
    String mSimpleName;

    /*
     * The CDL namespace the type is declared in.
     */
    String mNamespace;

    /*
     * The metadata of a coclass, of an interface and of an enumeration.
     */
    AutoPtr<IMetaCoclass> mCoclass;
    AutoPtr<IMetaInterface> mInterface;
    AutoPtr<IMetaEnumeration> mEnumeration;

    /*
     * The element type of an array type.
     */
    AutoPtr<IClass> mComponentType;

    /*
     * The class loader the type was looked up through.
     */
    AutoPtr<IClassLoader> mLoader;

    /*
     * What a query answers with is built once and kept here, so that
     * every call is handed the same objects for as long as this class
     * object lives.
     */
    Boolean mMethodsBuilt = false;
    Array<IMethod*> mMethods;
    Boolean mDeclaredMethodsBuilt = false;
    Array<IMethod*> mDeclaredMethods;
    Boolean mConstructorsBuilt = false;
    Array<IConstructor*> mConstructors;
    Boolean mDeclaredConstructorsBuilt = false;
    Array<IConstructor*> mDeclaredConstructors;
    Boolean mFieldsBuilt = false;
    Array<IField*> mFields;
    Boolean mDeclaredFieldsBuilt = false;
    Array<IField*> mDeclaredFields;
    Boolean mInterfacesBuilt = false;
    Array<IClass*> mInterfaces;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CLASS_H_
