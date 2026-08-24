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

#include "como/util/CStdVectorFloat.h"

namespace como {
namespace util {

COMO_INTERFACE_IMPL_2(CStdVectorFloat, SyncObject, IStdVector, IStdVectorFloat);
COMO_OBJECT_IMPL(CStdVectorFloat);

ECode CStdVectorFloat::Constructor()
{
    return NOERROR;
}

STDVECTOR_BASE_IMPL(CStdVectorFloat, EStdVectorElementType::FLOAT)

STDVECTOR_TYPE_IMPL(CStdVectorFloat, Float, Float)

} // namespace util
} // namespace como
