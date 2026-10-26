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

#ifndef COMO_CORE_METHOD_H_
#define COMO_CORE_METHOD_H_

#include "como/core/Member.h"
#include "como.core.IMethod.h"

namespace como {
namespace core {

/**
 * The COMO counterpart of java.lang.reflect.Method: a method of an
 * interface of a component, described by the metadata that declares it
 * and called through Invoke.
 *
 * The metadata of a method carries the name, the signature, the
 * parameters and the interface it belongs to. What it does not carry is
 * a return type: a COMO method returns an ECode, and a method that
 * carries a result hands it over an out parameter, so GetReturnType
 * answers with a null class for every method of a CDL interface.
 */
class COM_PUBLIC Method
    : public Member
    , public IMethod
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IMetaMethod* method,
        /* [in] */ IClass* declaringClass);

    ECode CreateArgumentList(
        /* [out] */ AutoPtr<IArgumentList>& arguments) override;

    ECode GetDefaultValue(
        /* [out] */ AutoPtr<IAnnotation>& value) override;

    ECode GetExceptionTypes(
        /* [out, callee] */ Array<IClass*>** types) override;

    ECode GetMetadata(
        /* [out] */ AutoPtr<IMetaMethod>& method) override;

    ECode GetParameterTypes(
        /* [out, callee] */ Array<IClass*>** types) override;

    ECode GetSignature(
        /* [out] */ String& signature) override;

    ECode GetReturnType(
        /* [out] */ AutoPtr<IClass>& type) override;

    ECode Invoke(
        /* [in] */ IInterface* object,
        /* [in] */ IArgumentList* arguments) override;

    ECode IsBridge(
        /* [out] */ Boolean& bridge) override;

    ECode IsDefault(
        /* [out] */ Boolean& defaultMethod) override;

    ECode IsVarArgs(
        /* [out] */ Boolean& varArgs) override;

    /*
     * IMethod brings the chain IAccessibleObject -> IMember ->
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
    AutoPtr<IMetaMethod> mMethod;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_METHOD_H_
