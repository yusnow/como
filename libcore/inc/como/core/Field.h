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

#ifndef COMO_CORE_FIELD_H_
#define COMO_CORE_FIELD_H_

#include "como/core/Member.h"
#include "como.core.IField.h"

namespace como {
namespace core {

/**
 * The COMO counterpart of java.lang.reflect.Field: a constant a coclass
 * or an interface declares, described by the metadata that declares it.
 *
 * CDL has no field that a program can write, so a field is read only and
 * its modifiers are PUBLIC|STATIC|FINAL, and the value is reported
 * through the type it was declared with.
 */
class COM_PUBLIC Field
    : public Member
    , public IField
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IMetaConstant* constant,
        /* [in] */ IClass* declaringClass);

    ECode GetMetadata(
        /* [out] */ AutoPtr<IMetaConstant>& constant) override;

    ECode GetType(
        /* [out] */ AutoPtr<IClass>& type) override;

    ECode GetValue(
        /* [out] */ AutoPtr<IMetaValue>& value) override;

    /*
     * IField brings the chain IAccessibleObject -> IMember ->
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
    AutoPtr<IMetaConstant> mConstant;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_FIELD_H_
