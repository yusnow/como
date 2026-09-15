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

#include "jing/system/CStructGroupReq.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructGroupReq, Object, IStructGroupReq);

COMO_OBJECT_IMPL(CStructGroupReq);

ECode CStructGroupReq::Constructor(
    /* [in] */ Integer grInterface,
    /* [in] */ como::net::IInetAddress* grGroup)
{
    mGrInterface = grInterface;
    mGrGroup = grGroup;
    return NOERROR;
}

ECode CStructGroupReq::GetGrInterface(
    /* [out] */ Integer& grInterface)
{
    grInterface = mGrInterface;
    return NOERROR;
}

ECode CStructGroupReq::GetGrGroup(
    /* [out] */ AutoPtr<como::net::IInetAddress>& grGroup)
{
    grGroup = mGrGroup;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
