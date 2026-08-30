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

#include "como/util/BoxedDataTypeUtils.h"

#include "como.core.IBoolean.h"
#include "como.core.IByte.h"
#include "como.core.IChar.h"
#include "como.core.ICharSequence.h"
#include "como.core.IDouble.h"
#include "como.core.IFloat.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.core.IShort.h"

using como::core::IBoolean;
using como::core::IByte;
using como::core::IChar;
using como::core::ICharSequence;
using como::core::IDouble;
using como::core::IFloat;
using como::core::IInteger;
using como::core::ILong;
using como::core::IShort;

namespace como {
namespace util {

TypeKind BoxedDataTypeUtils::GetBoxTypeKind(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return TypeKind::Unknown;
    }

    if (IChar::Probe(obj) != nullptr) {
        return TypeKind::Char;
    }
    if (IByte::Probe(obj) != nullptr) {
        return TypeKind::Byte;
    }
    if (IShort::Probe(obj) != nullptr) {
        return TypeKind::Short;
    }
    if (IInteger::Probe(obj) != nullptr) {
        return TypeKind::Integer;
    }
    if (ILong::Probe(obj) != nullptr) {
        return TypeKind::Long;
    }
    if (IFloat::Probe(obj) != nullptr) {
        return TypeKind::Float;
    }
    if (IDouble::Probe(obj) != nullptr) {
        return TypeKind::Double;
    }
    if (IBoolean::Probe(obj) != nullptr) {
        return TypeKind::Boolean;
    }
    if (ICharSequence::Probe(obj) != nullptr) {
        return TypeKind::String;
    }

    return TypeKind::Unknown;
}

} // namespace util
} // namespace como
