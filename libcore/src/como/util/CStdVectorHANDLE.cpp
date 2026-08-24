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

#include "como/util/CStdVectorHANDLE.h"

namespace como {
namespace util {

COMO_INTERFACE_IMPL_2(CStdVectorHANDLE, SyncObject, IStdVector, IStdVectorHANDLE);
COMO_OBJECT_IMPL(CStdVectorHANDLE);

ECode CStdVectorHANDLE::Constructor()
{
    return NOERROR;
}

ECode CStdVectorHANDLE::GetStdVector(
    /* [out] */ HANDLE& stdvec)
{
    stdvec = reinterpret_cast<HANDLE>(&mVector);
    return NOERROR;
}

ECode CStdVectorHANDLE::SetStdVector(
    /* [in] */ HANDLE stdvec)
{
    if (stdvec == 0) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mVector = *reinterpret_cast<std::vector<HANDLE>*>(stdvec);
    return NOERROR;
}

STDVECTOR_BASE_IMPL(CStdVectorHANDLE, EStdVectorElementType::HANDLE_VALUE)

STDVECTOR_TYPE_IMPL(CStdVectorHANDLE, HANDLE, HANDLE)

} // namespace util
} // namespace como
