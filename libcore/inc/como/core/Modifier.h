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

#ifndef COMO_CORE_MODIFIER_H_
#define COMO_CORE_MODIFIER_H_

#include "como/core/SyncObject.h"
#include "como.core.IModifier.h"

namespace como {
namespace core {

/**
 * The COMO counterpart of java.lang.reflect.Modifier: the names and the
 * bits of the modifiers of a declaration.
 *
 * Every member of the Java class is static and so is every member of
 * this one: the object holds no state and an instance of it is the
 * handle a client asks the constants and the queries of a mask of
 * modifiers from.
 */
class COM_PUBLIC Modifier
    : public SyncObject
    , public IModifier
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode IsAbstract(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsAnnotation(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsEnum(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsFinal(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsInterface(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsNative(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsPrivate(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsProtected(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsPublic(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsStatic(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsStrict(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsSynchronized(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsSynthetic(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsTransient(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode IsVolatile(
        /* [in] */ Integer modifiers,
        /* [out] */ Boolean& result) override;

    ECode ToString(
        /* [in] */ Integer modifiers,
        /* [out] */ String& str) override;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_MODIFIER_H_
