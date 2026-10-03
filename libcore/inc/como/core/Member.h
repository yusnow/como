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

#ifndef COMO_CORE_MEMBER_H_
#define COMO_CORE_MEMBER_H_

#include "como/core/SyncObject.h"
#include "como.core.IAccessibleObject.h"
#include "como.core.IAnnotation.h"
#include "como.core.IClass.h"
#include "como.core.ITypeVariable.h"

namespace como {
namespace core {

/**
 * The part a method, a constructor and a field of a type have in common:
 * the members java.lang.reflect.Member, AccessibleObject,
 * AnnotatedElement and GenericDeclaration declare, which a COMO member
 * reaches through the single chain
 * IAccessibleObject -> IMember -> IGenericDeclaration -> IAnnotatedElement
 * -> IType.
 *
 * What the metadata of a member carries is its name and the type that
 * declares it; the rest of the description is what a CDL declaration
 * implies rather than what it states: no annotation, no type parameter,
 * no access restriction, no compiler made member. A member is on the
 * same chain as the type it belongs to, so it answers GetTypeName with
 * the name of that type, the answer java.lang.reflect has no member to
 * ask for.
 */
class COM_PUBLIC Member
    : public SyncObject
    , public IAccessibleObject
{
public:
    COMO_INTERFACE_DECL();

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

protected:
    /*
     * The type object of the type the member belongs to, the one
     * GetDeclaringClass answers with.
     */
    AutoPtr<IClass> mDeclaringClass;

    /*
     * The modifiers of the member, the mask of
     * java.lang.reflect.Modifier the kind of the declaration implies.
     */
    Integer mModifiers = 0;

    /*
     * The name of the member as the CDL declaration writes it.
     */
    String mName;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_MEMBER_H_
