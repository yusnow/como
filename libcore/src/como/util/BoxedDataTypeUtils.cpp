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

    if (nullptr != IChar::Probe(obj)) {
        return TypeKind::Char;
    }
    if (nullptr != IByte::Probe(obj)) {
        return TypeKind::Byte;
    }
    if (nullptr != IShort::Probe(obj)) {
        return TypeKind::Short;
    }
    if (nullptr != IInteger::Probe(obj)) {
        return TypeKind::Integer;
    }
    if (nullptr != ILong::Probe(obj)) {
        return TypeKind::Long;
    }
    if (nullptr != IFloat::Probe(obj)) {
        return TypeKind::Float;
    }
    if (nullptr != IDouble::Probe(obj)) {
        return TypeKind::Double;
    }
    if (nullptr != IBoolean::Probe(obj)) {
        return TypeKind::Boolean;
    }
    if (nullptr != ICharSequence::Probe(obj)) {
        return TypeKind::String;
    }

    return TypeKind::Unknown;
}

}  // namespace util
}  // namespace como
