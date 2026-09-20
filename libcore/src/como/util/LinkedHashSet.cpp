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

#include "como/core/Math.h"
#include "como/util/LinkedHashSet.h"

using como::core::Math;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(LinkedHashSet, HashSet, ILinkedHashSet);

ECode LinkedHashSet::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Float loadFactor)
{
    return HashSet::Constructor(initialCapacity, loadFactor, true);
}

ECode LinkedHashSet::Constructor(
    /* [in] */ Integer initialCapacity)
{
    return HashSet::Constructor(initialCapacity, .75f, true);
}

ECode LinkedHashSet::Constructor()
{
    return HashSet::Constructor(16, .75f, true);
}

ECode LinkedHashSet::Constructor(
    /* [in] */ ICollection* c)
{
    // A collection that is not there has no size to be asked for, and
    // nothing in it to hold.
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    c->GetSize(size);
    FAIL_RETURN(HashSet::Constructor(Math::Max(2 * size, 11), .75f, true));
    return AddAll(c);
}

}  // namespace util
}  // namespace como