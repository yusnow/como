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

#include "como/core/Field.h"
#include "como/core/CField.h"
#include "como.core.IAnnotation.h"
#include "como.core.IClass.h"
#include "como.core.IModifier.h"

using namespace como;

namespace como {
namespace core {

COMO_INTERFACE_IMPL_1(Field, Member, IField);

ECode Field::Constructor(
    /* [in] */ IMetaConstant* constant,
    /* [in] */ IClass* declaringClass)
{
    if (nullptr == constant) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mConstant = constant;
    mDeclaringClass = declaringClass;
    /*
     * A CDL constant belongs to the type that declares it, is reachable
     * by every client and cannot be written, which is exactly what
     * public static final states.
     */
    mModifiers = IModifier::PUBLIC | IModifier::STATIC | IModifier::FINAL;

    return mConstant->GetName(mName);
}

ECode Field::GetMetadata(
    /* [out] */ AutoPtr<IMetaConstant>& constant)
{
    constant = mConstant;
    return NOERROR;
}

ECode Field::GetType(
    /* [out] */ AutoPtr<IClass>& type)
{
    AutoPtr<IMetaType> metaType;
    ECode ec = mConstant->GetType(metaType);
    if (FAILED(ec)) {
        return ec;
    }
    if (nullptr == mDeclaringClass) {
        type = nullptr;
        return NOERROR;
    }
    return mDeclaringClass->GetClassOf(metaType, type);
}

ECode Field::GetValue(
    /* [out] */ AutoPtr<IMetaValue>& value)
{
    return mConstant->GetValue(value);
}

COMO_OBJECT_IMPL(CField);

/*
 * The chain IAccessibleObject -> IMember -> IGenericDeclaration ->
 * IAnnotatedElement -> IType reaches Field twice, once through Member
 * and once through IField, so the methods IField brings are answered with
 * what Member answers.
 */
ECode Field::GetAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    return Member::GetAnnotation(annotationType, annotation);
}

ECode Field::GetAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetAnnotations(annotations);
}

ECode Field::GetAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetAnnotationsByType(annotationType, annotations);
}

ECode Field::GetDeclaredAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    return Member::GetDeclaredAnnotation(annotationType, annotation);
}

ECode Field::GetDeclaredAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetDeclaredAnnotations(annotations);
}

ECode Field::GetDeclaredAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetDeclaredAnnotationsByType(annotationType, annotations);
}

ECode Field::IsAnnotationPresent(
    /* [in] */ IClass* annotationType,
    /* [out] */ Boolean& present)
{
    return Member::IsAnnotationPresent(annotationType, present);
}

ECode Field::GetTypeParameters(
    /* [out, callee] */ Array<ITypeVariable*>** params)
{
    return Member::GetTypeParameters(params);
}

ECode Field::GetDeclaringClass(
    /* [out] */ AutoPtr<IClass>& klass)
{
    return Member::GetDeclaringClass(klass);
}

ECode Field::GetModifiers(
    /* [out] */ Integer& modifiers)
{
    return Member::GetModifiers(modifiers);
}

ECode Field::GetName(
    /* [out] */ String& name)
{
    return Member::GetName(name);
}

ECode Field::IsSynthetic(
    /* [out] */ Boolean& synthetic)
{
    return Member::IsSynthetic(synthetic);
}

ECode Field::IsAccessible(
    /* [out] */ Boolean& accessible)
{
    return Member::IsAccessible(accessible);
}

ECode Field::SetAccessible(
    /* [in] */ Boolean flag)
{
    return Member::SetAccessible(flag);
}

ECode Field::GetTypeName(
    /* [out] */ String& name)
{
    return Member::GetTypeName(name);
}

}  // namespace core
}  // namespace como
