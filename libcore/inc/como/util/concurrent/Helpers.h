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

#ifndef COMO_UTIL_CONCURRENT_HELPERS_H_
#define COMO_UTIL_CONCURRENT_HELPERS_H_

#include <comotypes.h>
#include <comointfs.h>

namespace como {
namespace util {
namespace concurrent {

class Helpers {
public:
    static String ToString(
        /* [in] */ const Array<String>& a,
        /* [in] */ Integer size,
        /* [in] */ Integer charLength);

    static String MapEntryToString(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* val);

    /**
     * The number that Thread::GetId answers for the thread that asks. It is
     * asked once and then kept, because a thread's number does not change
     * while the thread lasts. Locks keep these numbers so that they can answer
     * whether a certain thread is among those waiting for them.
     */
    static Long IdOfTheThreadThatAsks();

private:
    Helpers();

    static String ObjectToString(
        /* [in] */ IInterface* x);
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_HELPERS_H_
