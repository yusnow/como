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

#include "como/core/Package.h"
#include "como/core/CPackage.h"
#include "como.core.IAnnotatedElement.h"
#include "como.core.IAnnotation.h"
#include "como.core.IType.h"

using namespace como;

namespace como {
namespace core {

/**
 * A package is on the chain IPackage extends IAnnotatedElement extends IType,
 * and it says so, so that the faces it inherits can be asked of it.
 */
COMO_INTERFACE_IMPL_3(Package, SyncObject, IPackage, IAnnotatedElement, IType);

ECode Package::Constructor(
    /* [in] */ const String& name)
{
    mName = name;
    return NOERROR;
}

ECode Package::GetAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    annotation = nullptr;
    return NOERROR;
}

ECode Package::GetAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));
    return NOERROR;
}

ECode Package::GetAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));
    return NOERROR;
}

ECode Package::GetDeclaredAnnotation(
    /* [in] */ IClass* annotationType,
    /* [out] */ AutoPtr<IAnnotation>& annotation)
{
    annotation = nullptr;
    return NOERROR;
}

ECode Package::GetDeclaredAnnotations(
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));
    return NOERROR;
}

ECode Package::GetDeclaredAnnotationsByType(
    /* [in] */ IClass* annotationType,
    /* [out, callee] */ Array<IAnnotation*>** annotations)
{
    if (nullptr == annotations) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    *annotations = new Array<IAnnotation*>(Array<IAnnotation*>(0));
    return NOERROR;
}

ECode Package::IsAnnotationPresent(
    /* [in] */ IClass* annotationType,
    /* [out] */ Boolean& present)
{
    present = false;
    return NOERROR;
}

ECode Package::GetTypeName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode Package::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode Package::GetImplementationTitle(
    /* [out] */ String& title)
{
    title = String();
    return NOERROR;
}

ECode Package::GetImplementationVendor(
    /* [out] */ String& vendor)
{
    vendor = String();
    return NOERROR;
}

ECode Package::GetImplementationVersion(
    /* [out] */ String& versionString)
{
    versionString = String();
    return NOERROR;
}

ECode Package::GetSpecificationTitle(
    /* [out] */ String& title)
{
    title = String();
    return NOERROR;
}

ECode Package::GetSpecificationVendor(
    /* [out] */ String& vendor)
{
    vendor = String();
    return NOERROR;
}

ECode Package::GetSpecificationVersion(
    /* [out] */ String& versionString)
{
    versionString = String();
    return NOERROR;
}

ECode Package::GetHashCode(
    /* [out] */ Integer& hash)
{
    hash = (Integer)mName.GetHashCode();
    return NOERROR;
}

ECode Package::IsCompatibleWith(
    /* [in] */ const String& versionString,
    /* [out] */ Boolean& compatible)
{
    compatible = false;
    return NOERROR;
}

ECode Package::IsSealed(
    /* [out] */ Boolean& sealed)
{
    sealed = false;
    return NOERROR;
}

ECode Package::ToString(
    /* [out] */ String& str)
{
    str = mName.IsEmpty() ? String("package ") : String("package ") + mName;
    return NOERROR;
}

COMO_OBJECT_IMPL(CPackage);

}  // namespace core
}  // namespace como
