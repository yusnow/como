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

#ifndef COMO_CORE_CONSTRUCTOR_H_
#define COMO_CORE_CONSTRUCTOR_H_

#include "como/core/Member.h"
#include "como.core.IConstructor.h"

namespace como {
namespace core {

/**
 * The COMO counterpart of java.lang.reflect.Constructor: a Constructor of
 * a CDL coclass, described by the metadata that declares it and called
 * through NewInstance.
 *
 * Its name is the name of the coclass, the answer
 * java.lang.reflect.Constructor.getName gives, and it is a member:
 * CreateObject of the metadata is the creation a COMO client makes with
 * CClass::New.
 */
class COM_PUBLIC Constructor
    : public Member
    , public IConstructor
{
public:
    COMO_INTERFACE_DECL();

    /*
     * A coclass constructor is answered through a method cdlc names
     * "Constructor", which a class named Constructor can not declare: the
     * compiler reads it as a constructor of the class. CConstructor, the
     * coclass the metadata declares, declares it and forwards it here.
     */
    ECode Init(
        /* [in] */ IMetaConstructor* constructor,
        /* [in] */ IClass* declaringClass);

    ECode GetExceptionTypes(
        /* [out, callee] */ Array<IClass*>** types) override;

    ECode GetMetadata(
        /* [out] */ AutoPtr<IMetaConstructor>& constructor) override;

    ECode GetParameterTypes(
        /* [out, callee] */ Array<IClass*>** types) override;

    ECode GetSignature(
        /* [out] */ String& signature) override;

    ECode IsVarArgs(
        /* [out] */ Boolean& varArgs) override;

    ECode NewInstance(
        /* [in] */ IArgumentList* arguments,
        /* [out] */ AutoPtr<IInterface>& object) override;

    /*
     * IConstructor brings the chain IAccessibleObject -> IMember ->
     * IGenericDeclaration -> IAnnotatedElement -> IType a second
     * time, beside the one Member answers, so every method of it is
     * declared once more here and answered with what Member answers.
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

    ECode GetTypeParameters(
        /* [out, callee] */ Array<ITypeVariable*>** params) override;

    ECode GetDeclaringClass(
        /* [out] */ AutoPtr<IClass>& klass) override;

    ECode GetModifiers(
        /* [out] */ Integer& modifiers) override;

    ECode GetName(
        /* [out] */ String& name) override;

    ECode IsSynthetic(
        /* [out] */ Boolean& synthetic) override;

    ECode IsAccessible(
        /* [out] */ Boolean& accessible) override;

    ECode SetAccessible(
        /* [in] */ Boolean flag) override;

    ECode GetTypeName(
        /* [out] */ String& name) override;

private:
    AutoPtr<IMetaConstructor> mConstructor;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CONSTRUCTOR_H_
