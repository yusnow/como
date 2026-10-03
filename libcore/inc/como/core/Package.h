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

#ifndef COMO_CORE_PACKAGE_H_
#define COMO_CORE_PACKAGE_H_

#include "como/core/SyncObject.h"
#include "como.core.IPackage.h"

namespace como {
namespace core {

/**
 * The COMO counterpart of java.lang.Package: the CDL namespace a type is
 * declared in.
 *
 * What the metadata of a component states about the namespace of a
 * declaration is its name; the specification, implementation and sealing
 * information a jar file may carry has no counterpart there, so a COMO
 * package answers with a null string and a false result the way a Java
 * package without a manifest does.
 */
class COM_PUBLIC Package
    : public SyncObject
    , public IPackage
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ const String& name);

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

    ECode GetTypeName(
        /* [out] */ String& name) override;

    ECode GetName(
        /* [out] */ String& name) override;

    ECode GetImplementationTitle(
        /* [out] */ String& title) override;

    ECode GetImplementationVendor(
        /* [out] */ String& vendor) override;

    ECode GetImplementationVersion(
        /* [out] */ String& versionString) override;

    ECode GetSpecificationTitle(
        /* [out] */ String& title) override;

    ECode GetSpecificationVendor(
        /* [out] */ String& vendor) override;

    ECode GetSpecificationVersion(
        /* [out] */ String& versionString) override;

    ECode GetHashCode(
        /* [out] */ Integer& hash) override;

    ECode IsCompatibleWith(
        /* [in] */ const String& versionString,
        /* [out] */ Boolean& compatible) override;

    ECode IsSealed(
        /* [out] */ Boolean& sealed) override;

    ECode ToString(
        /* [out] */ String& str) override;

private:
    String mName;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_PACKAGE_H_
