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

#ifndef __COMO_UTIL_BOXEDDATATYPEUTILS_H__
#define __COMO_UTIL_BOXEDDATATYPEUTILS_H__

#include "comosp.h"
#include "comotypekind.h"

namespace como {
namespace util {

/*
 * Utilities to map between the boxed coclass interfaces (IBoolean, IByte,
 * IInteger, ICharSequence, ...) and the TypeKind enumeration defined in
 * comotypekind.h.
 */
class COM_PUBLIC BoxedDataTypeUtils
{
public:
    /**
     * Returns the TypeKind of the boxed data type implemented by `obj`, or
     * TypeKind::Unknown if `obj` does not implement any box interface.
     *
     * The detection is based on IXXX::Probe(obj) in the same way as
     * CBoolean::CompareTo() probes `IBoolean::Probe(other)`. The mapping is:
     *
     *   IChar                 -> TypeKind::Char
     *   IByte                 -> TypeKind::Byte
     *   IShort                -> TypeKind::Short
     *   IInteger              -> TypeKind::Integer
     *   ILong                 -> TypeKind::Long
     *   IFloat                -> TypeKind::Float
     *   IDouble               -> TypeKind::Double
     *   IBoolean              -> TypeKind::Boolean
     *   ICharSequence         -> TypeKind::String
     *
     * @param[in] obj An IInterface instance, e.g. a boxed coclass object.
     * @return        The matched TypeKind, or TypeKind::Unknown.
     */
    static TypeKind GetBoxTypeKind(
        /* [in] */ IInterface* obj);
};

} // namespace util
} // namespace como

#endif // __COMO_UTIL_BOXEDDATATYPEUTILS_H__
