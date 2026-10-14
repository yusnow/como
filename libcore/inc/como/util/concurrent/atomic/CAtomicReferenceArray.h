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

#ifndef COMO_UTIL_CONCURRENT_ATOMIC_CATOMICREFERENCEARRAY_H_
#define COMO_UTIL_CONCURRENT_ATOMIC_CATOMICREFERENCEARRAY_H_

#include "como/util/concurrent/atomic/AtomicReferenceArray.h"
#include "_como_util_concurrent_atomic_CAtomicReferenceArray.h"

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

Coclass(CAtomicReferenceArray), public AtomicReferenceArray {
public:
    COMO_OBJECT_DECL();
};

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_ATOMIC_CATOMICREFERENCEARRAY_H_
