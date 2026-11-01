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

#include "como/misc/ASCIICaseInsensitiveComparator.h"
#include "como/core/StringUtils.h"

using como::core::StringUtils;

namespace como {
namespace misc {

AutoPtr<IComparator> ASCIICaseInsensitiveComparator::GetCASE_INSENSITIVE_ORDER()
{
    // The working is the one StringUtils already carries for the same java
    // constant (String.CASE_INSENSITIVE_ORDER): the letters are compared as
    // they stand, then raised, then lowered. What this class adds is the name
    // the charset package asks it by; before B177 was mended it answered
    // nothing at all, and every map built with that answer read its keys as
    // they stand.
    return StringUtils::GetStringCASE_INSENSITIVE_ORDER();
}

}  // namespace misc
}  // namespace como
