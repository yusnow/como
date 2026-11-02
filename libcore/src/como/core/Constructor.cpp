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

#include "como/core/Constructor.h"
#include "como/core/CConstructor.h"
#include "como.core.IAnnotation.h"
#include "como.core.IClass.h"
#include "como.core.IModifier.h"

using namespace como;

namespace como {
namespace core {

COMO_INTERFACE_IMPL_1(Constructor, Member, IConstructor);

/*
 * The name the metadata has a CConstructor created with. The class
 * Constructor can not declare a method of that name, so the coclass
 * declares it and forwards.
 */
ECode CConstructor::Constructor(
    /* [in] */ IMetaConstructor* constructor,
    /* [in] */ IClass* declaringClass)
{
    return Init(constructor, declaringClass);
}

ECode Constructor::Init(
    /* [in] */ IMetaConstructor* constructor,
    /* [in] */ IClass* declaringClass)
{
    if (nullptr == constructor) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mConstructor = constructor;
    mDeclaringClass = declaringClass;
    /*
     * The constructor of a coclass is the way a client creates one, so
     * it is public; what the declaration does not state is the rest of
     * the mask.
     */
    mModifiers = IModifier::PUBLIC;

    return mConstructor->GetName(mName);
}

ECode Constructor::GetExceptionTypes(
    /* [out, callee] */ Array<IClass*>** types)
{
    if (nullptr == types) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    /*
     * A COMO constructor reports failure through the ECode it returns
     * rather than through a declared exception, so there is none to
     * answer with.
     */
    *types = new Array<IClass*>(Array<IClass*>(0));
    return NOERROR;
}

ECode Constructor::GetMetadata(
    /* [out] */ AutoPtr<IMetaConstructor>& constructor)
{
    constructor = mConstructor;
    return NOERROR;
}

ECode Constructor::GetSignature(
    /* [out] */ String& signature)
{
    if (nullptr == mConstructor) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    return mConstructor->GetSignature(signature);
}

ECode Constructor::GetParameterTypes(
    /* [out, callee] */ Array<IClass*>** types)
{
    if (nullptr == types) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer number = 0;
    ECode ec = mConstructor->GetParameterNumber(number);
    if (FAILED(ec)) {
        return ec;
    }

    /*
     * The metadata of a constructor carries two parameters the
     * declaration does not state: the interface id the creation is
     * asked for and the object it answers with, the two CClass::New
     * passes around the constructor. What a caller writes is the in
     * parameters before them.
     */
    Integer declared = (number >= 2) ? (number - 2) : 0;
    Array<IClass*> klassArray(declared);
    Integer count = 0;
    for (Integer i = 0; i < declared; i++) {
        AutoPtr<IMetaParameter> param;
        ec = mConstructor->GetParameter(i, param);
        if (FAILED(ec)) {
            return ec;
        }

        IOAttribute attribute = IOAttribute::UNKNOWN;
        ec = param->GetIOAttribute(attribute);
        if (FAILED(ec)) {
            return ec;
        }
        if (attribute != IOAttribute::IN) {
            continue;
        }

        AutoPtr<IMetaType> paramType;
        ec = param->GetType(paramType);
        if (FAILED(ec)) {
            return ec;
        }

        AutoPtr<IClass> klass;
        if (nullptr != mDeclaringClass) {
            ec = mDeclaringClass->GetClassOf(paramType, klass);
            if (FAILED(ec)) {
                return ec;
            }
        }
        /*
         * Handed to the array the way the array keeps what it holds: an
         * address written into its place is one nobody counted, and the
         * count taken by the local goes away with the loop - the array is
         * left holding a class object that has been let go of.
         */
        klassArray.Set(count, klass);
        count++;
    }

    if (count < declared) {
        Array<IClass*> shrunk(count);

        if (shrunk.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        for (Integer i = 0; i < count; i++) {
            shrunk.Set(i, klassArray[i]);
        }
        klassArray = shrunk;
    }

    *types = new Array<IClass*>(klassArray);
    return NOERROR;
}

ECode Constructor::IsVarArgs(
    /* [out] */ Boolean& varArgs)
{
    varArgs = false;
    return NOERROR;
}

ECode Constructor::NewInstance(
    /* [in] */ IArgumentList* arguments,
    /* [out] */ AutoPtr<IInterface>& object)
{
    return mConstructor->CreateObject(arguments, object);
}

COMO_OBJECT_IMPL(CConstructor);

/*
 * The chain IAccessibleObject -> IMember -> IGenericDeclaration ->
 * IAnnotatedElement -> IType reaches Constructor twice, once through Member
 * and once through IConstructor, so the methods IConstructor brings are answered with
 * what Member answers.
 */
ECode Constructor::GetAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    return Member::GetAnnotation(annotationType, annotation);
}

ECode Constructor::GetAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetAnnotations(annotations);
}

ECode Constructor::GetAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetAnnotationsByType(annotationType, annotations);
}

ECode Constructor::GetDeclaredAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    return Member::GetDeclaredAnnotation(annotationType, annotation);
}

ECode Constructor::GetDeclaredAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetDeclaredAnnotations(annotations);
}

ECode Constructor::GetDeclaredAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetDeclaredAnnotationsByType(annotationType, annotations);
}

ECode Constructor::IsAnnotationPresent(
    /* [in] */ IClass* annotationType,
    /* [out] */ Boolean& present)
{
    return Member::IsAnnotationPresent(annotationType, present);
}

ECode Constructor::GetTypeParameters(
    /* [out, callee] */ Array<ITypeVariable*>** params)
{
    return Member::GetTypeParameters(params);
}

ECode Constructor::GetDeclaringClass(
    /* [out] */ AutoPtr<IClass>& klass)
{
    return Member::GetDeclaringClass(klass);
}

ECode Constructor::GetModifiers(
    /* [out] */ Integer& modifiers)
{
    return Member::GetModifiers(modifiers);
}

ECode Constructor::GetName(
    /* [out] */ String& name)
{
    return Member::GetName(name);
}

ECode Constructor::IsSynthetic(
    /* [out] */ Boolean& synthetic)
{
    return Member::IsSynthetic(synthetic);
}

ECode Constructor::IsAccessible(
    /* [out] */ Boolean& accessible)
{
    return Member::IsAccessible(accessible);
}

ECode Constructor::SetAccessible(
    /* [in] */ Boolean flag)
{
    return Member::SetAccessible(flag);
}

ECode Constructor::GetTypeName(
    /* [out] */ String& name)
{
    return Member::GetTypeName(name);
}

}  // namespace core
}  // namespace como
