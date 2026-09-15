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

#include "como/core/Modifier.h"
#include "como/core/CModifier.h"

using namespace como;

namespace como {
namespace core {

COMO_INTERFACE_IMPL_1(Modifier, SyncObject, IModifier);

ECode Modifier::Constructor()
{
    return NOERROR;
}

ECode Modifier::IsAbstract(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::ABSTRACT) != 0;
    return NOERROR;
}

ECode Modifier::IsAnnotation(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::ANNOTATION) != 0;
    return NOERROR;
}

ECode Modifier::IsEnum(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::ENUM) != 0;
    return NOERROR;
}

ECode Modifier::IsFinal(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::FINAL) != 0;
    return NOERROR;
}

ECode Modifier::IsInterface(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::INTERFACE) != 0;
    return NOERROR;
}

ECode Modifier::IsNative(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::NATIVE) != 0;
    return NOERROR;
}

ECode Modifier::IsPrivate(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::PRIVATE) != 0;
    return NOERROR;
}

ECode Modifier::IsProtected(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::PROTECTED) != 0;
    return NOERROR;
}

ECode Modifier::IsPublic(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::PUBLIC) != 0;
    return NOERROR;
}

ECode Modifier::IsStatic(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::STATIC) != 0;
    return NOERROR;
}

ECode Modifier::IsStrict(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::STRICT) != 0;
    return NOERROR;
}

ECode Modifier::IsSynchronized(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::SYNCHRONIZED) != 0;
    return NOERROR;
}

ECode Modifier::IsSynthetic(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::SYNTHETIC) != 0;
    return NOERROR;
}

ECode Modifier::IsTransient(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::TRANSIENT) != 0;
    return NOERROR;
}

ECode Modifier::IsVolatile(
    /* [in] */ Integer modifiers,
    /* [out] */ Boolean& result)
{
    result = (modifiers & IModifier::VOLATILE) != 0;
    return NOERROR;
}

ECode Modifier::ToString(
    /* [in] */ Integer modifiers,
    /* [out] */ String& str)
{
    String result;

    if ((modifiers & IModifier::PUBLIC) != 0) {
        result = String("public");
    }
    if ((modifiers & IModifier::PROTECTED) != 0) {
        result = result.IsEmpty() ? String("protected") : result + " protected";
    }
    if ((modifiers & IModifier::PRIVATE) != 0) {
        result = result.IsEmpty() ? String("private") : result + " private";
    }
    if ((modifiers & IModifier::ABSTRACT) != 0) {
        result = result.IsEmpty() ? String("abstract") : result + " abstract";
    }
    if ((modifiers & IModifier::STATIC) != 0) {
        result = result.IsEmpty() ? String("static") : result + " static";
    }
    if ((modifiers & IModifier::FINAL) != 0) {
        result = result.IsEmpty() ? String("final") : result + " final";
    }
    if ((modifiers & IModifier::TRANSIENT) != 0) {
        result = result.IsEmpty() ? String("transient") : result + " transient";
    }
    if ((modifiers & IModifier::VOLATILE) != 0) {
        result = result.IsEmpty() ? String("volatile") : result + " volatile";
    }
    if ((modifiers & IModifier::SYNCHRONIZED) != 0) {
        result = result.IsEmpty() ? String("synchronized") : result + " synchronized";
    }
    if ((modifiers & IModifier::NATIVE) != 0) {
        result = result.IsEmpty() ? String("native") : result + " native";
    }
    if ((modifiers & IModifier::STRICT) != 0) {
        result = result.IsEmpty() ? String("strictfp") : result + " strictfp";
    }
    if ((modifiers & IModifier::INTERFACE) != 0) {
        result = result.IsEmpty() ? String("interface") : result + " interface";
    }

    str = result;
    return NOERROR;
}

COMO_OBJECT_IMPL(CModifier);

}  // namespace core
}  // namespace como
