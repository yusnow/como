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

#include "como/core/Member.h"
#include "como.core.IAnnotatedElement.h"
#include "como.core.IAnnotation.h"
#include "como.core.IClass.h"
#include "como.core.IGenericDeclaration.h"
#include "como.core.IMember.h"
#include "como.core.IType.h"
#include "como.core.ITypeVariable.h"

using namespace como;

namespace como {
namespace core {

/**
 * The chain a member of a type is on is what the declaration of its
 * interface says: IAccessibleObject extends IMember extends
 * IGenericDeclaration extends IAnnotatedElement extends IType. Every face of
 * it is answered by this class, and the object has to say so: a face that is
 * not named here is one nobody can ask it for, and the declaring class, the
 * modifiers and the name of a member - the four questions java.lang.reflect
 * .Member exists for - are asked of IMember.
 */
COMO_INTERFACE_IMPL_5(Member, SyncObject, IAccessibleObject, IMember,
        IGenericDeclaration, IAnnotatedElement, IType);

ECode Member::GetAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    annotation = nullptr;
    return NOERROR;
}

ECode Member::GetAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));
    return NOERROR;
}

ECode Member::GetAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));
    return NOERROR;
}

ECode Member::GetDeclaredAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    annotation = nullptr;
    return NOERROR;
}

ECode Member::GetDeclaredAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));
    return NOERROR;
}

ECode Member::GetDeclaredAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));
    return NOERROR;
}

ECode Member::IsAnnotationPresent(
    /* [in] */ IClass* annotationType,
    /* [out] */ Boolean& present)
{
    present = false;
    return NOERROR;
}

ECode Member::GetTypeParameters(
    /* [out, callee] */ Array<ITypeVariable*>** params)
{
    if (nullptr == params) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *params = new Array<ITypeVariable*>(Array<ITypeVariable*>(0));
    return NOERROR;
}

ECode Member::GetDeclaringClass(
    /* [out] */ AutoPtr<IClass>& klass)
{
    klass = mDeclaringClass;
    return NOERROR;
}

ECode Member::GetModifiers(
    /* [out] */ Integer& modifiers)
{
    modifiers = mModifiers;
    return NOERROR;
}

ECode Member::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode Member::IsSynthetic(
    /* [out] */ Boolean& synthetic)
{
    synthetic = false;
    return NOERROR;
}

ECode Member::IsAccessible(
    /* [out] */ Boolean& accessible)
{
    /*
     * CDL draws no access restriction around a member, so every member
     * is reachable and the answer is the one a Java member made
     * accessible would give.
     */
    accessible = true;
    return NOERROR;
}

ECode Member::SetAccessible(
    /* [in] */ Boolean flag)
{
    /*
     * There is nothing to grant: the member is reachable already.
     */
    return NOERROR;
}

ECode Member::GetTypeName(
    /* [out] */ String& name)
{
    if (nullptr == mDeclaringClass) {
        name = String();
        return NOERROR;
    }
    return mDeclaringClass->GetName(name);
}

}  // namespace core
}  // namespace como
