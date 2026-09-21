//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#ifndef COMO_UTIL_LINKEDHASHSET_H_
#define COMO_UTIL_LINKEDHASHSET_H_

#include "como/util/HashSet.h"
#include "como.util.ILinkedHashSet.h"

namespace como {
namespace util {

class COM_PUBLIC LinkedHashSet
    : public HashSet
    , public ILinkedHashSet
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ Integer initialCapacity,
        /* [in] */ Float loadFactor);

    ECode Constructor(
        /* [in] */ Integer initialCapacity);

    ECode Constructor();

    ECode Constructor(
        /* [in] */ ICollection* c);
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_LINKEDHASHSET_H_
