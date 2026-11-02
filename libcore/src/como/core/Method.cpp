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

#include "como/core/Method.h"
#include "como/core/CMethod.h"
#include "como.core.IAnnotation.h"
#include "como.core.IClass.h"
#include "como.core.IModifier.h"

using namespace como;

namespace como {
namespace core {

COMO_INTERFACE_IMPL_1(Method, Member, IMethod);

ECode Method::Constructor(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IClass* declaringClass)
{
    if (nullptr == method) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mMethod = method;
    mDeclaringClass = declaringClass;
    /*
     * A method a CDL interface declares is a part of the contract of that
     * interface, so it is public; what the declaration does not state is
     * the rest of the mask.
     */
    /**
     * What java says of a method of an interface: it is public and it is
     * abstract, and nothing else of the modifier set.
     */
    mModifiers = IModifier::PUBLIC | IModifier::ABSTRACT;

    return mMethod->GetName(mName);
}

ECode Method::CreateArgumentList(
    /* [out] */ AutoPtr<IArgumentList>& arguments)
{
    return mMethod->CreateArgumentList(arguments);
}

ECode Method::GetDefaultValue(
    /* [out] */ AutoPtr<IAnnotation>& value)
{
    value = nullptr;
    return NOERROR;
}

ECode Method::GetExceptionTypes(
    /* [out, callee] */ Array<IClass*>** types)
{
    if (nullptr == types) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    /*
     * A COMO method reports failure through the ECode it returns rather
     * than through a declared exception, so there is none to answer with.
     */
    *types = new Array<IClass*>(Array<IClass*>(0));
    return NOERROR;
}

ECode Method::GetMetadata(
    /* [out] */ AutoPtr<IMetaMethod>& method)
{
    method = mMethod;
    return NOERROR;
}

ECode Method::GetSignature(
    /* [out] */ String& signature)
{
    if (nullptr == mMethod) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    return mMethod->GetSignature(signature);
}

ECode Method::GetParameterTypes(
    /* [out, callee] */ Array<IClass*>** types)
{
    if (nullptr == types) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer number = 0;
    ECode ec = mMethod->GetParameterNumber(number);
    if (FAILED(ec)) {
        return ec;
    }

    /*
     * What a caller passes is the in parameters: an out or in-out
     * parameter carries a result back, the way the return value of a
     * Java method does.
     */
    Array<IClass*> klassArray(number);
    Integer count = 0;
    for (Integer i = 0; i < number; i++) {
        AutoPtr<IMetaParameter> param;
        ec = mMethod->GetParameter(i, param);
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

    if (count < number) {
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

ECode Method::GetReturnType(
    /* [out] */ AutoPtr<IClass>& type)
{
    /*
     * A COMO method returns an ECode, and a method that carries a result
     * hands it over an out parameter, so there is no returned type.
     */
    type = nullptr;
    return NOERROR;
}

ECode Method::Invoke(
    /* [in] */ IInterface* object,
    /* [in] */ IArgumentList* arguments)
{
    if (nullptr == object) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return mMethod->Invoke(object, arguments);
}

ECode Method::IsBridge(
    /* [out] */ Boolean& bridge)
{
    bridge = false;
    return NOERROR;
}

ECode Method::IsDefault(
    /* [out] */ Boolean& defaultMethod)
{
    defaultMethod = false;
    return NOERROR;
}

ECode Method::IsVarArgs(
    /* [out] */ Boolean& varArgs)
{
    varArgs = false;
    return NOERROR;
}

COMO_OBJECT_IMPL(CMethod);

/*
 * The chain IAccessibleObject -> IMember -> IGenericDeclaration ->
 * IAnnotatedElement -> IType reaches Method twice, once through Member
 * and once through IMethod, so the methods IMethod brings are answered with
 * what Member answers.
 */
ECode Method::GetAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    return Member::GetAnnotation(annotationType, annotation);
}

ECode Method::GetAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetAnnotations(annotations);
}

ECode Method::GetAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetAnnotationsByType(annotationType, annotations);
}

ECode Method::GetDeclaredAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    return Member::GetDeclaredAnnotation(annotationType, annotation);
}

ECode Method::GetDeclaredAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetDeclaredAnnotations(annotations);
}

ECode Method::GetDeclaredAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    return Member::GetDeclaredAnnotationsByType(annotationType, annotations);
}

ECode Method::IsAnnotationPresent(
    /* [in] */ IClass* annotationType,
    /* [out] */ Boolean& present)
{
    return Member::IsAnnotationPresent(annotationType, present);
}

ECode Method::GetTypeParameters(
    /* [out, callee] */ Array<ITypeVariable*>** params)
{
    return Member::GetTypeParameters(params);
}

ECode Method::GetDeclaringClass(
    /* [out] */ AutoPtr<IClass>& klass)
{
    return Member::GetDeclaringClass(klass);
}

ECode Method::GetModifiers(
    /* [out] */ Integer& modifiers)
{
    return Member::GetModifiers(modifiers);
}

ECode Method::GetName(
    /* [out] */ String& name)
{
    return Member::GetName(name);
}

ECode Method::IsSynthetic(
    /* [out] */ Boolean& synthetic)
{
    return Member::IsSynthetic(synthetic);
}

ECode Method::IsAccessible(
    /* [out] */ Boolean& accessible)
{
    return Member::IsAccessible(accessible);
}

ECode Method::SetAccessible(
    /* [in] */ Boolean flag)
{
    return Member::SetAccessible(flag);
}

ECode Method::GetTypeName(
    /* [out] */ String& name)
{
    return Member::GetTypeName(name);
}

}  // namespace core
}  // namespace como
