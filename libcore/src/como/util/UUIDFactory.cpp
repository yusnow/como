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

#include "como/util/UUID.h"
#include "como/util/UUIDFactory.h"

namespace como {
namespace util {

ECode UUIDFactory::RandomUUID(
    /* [out] */ AutoPtr<IUUID>& uuid)
{
    return UUID::RandomUUID(uuid);
}

ECode UUIDFactory::NameUUIDFromBytes(
    /* [in] */ const Array<Byte>& name,
    /* [out] */ AutoPtr<IUUID>& uuid)
{
    return UUID::NameUUIDFromBytes(name, uuid);
}

ECode UUIDFactory::FromString(
    /* [in] */ const String& name,
    /* [out] */ AutoPtr<IUUID>& uuid)
{
    return UUID::FromString(name, uuid);
}

}  // namespace util
}  // namespace como
