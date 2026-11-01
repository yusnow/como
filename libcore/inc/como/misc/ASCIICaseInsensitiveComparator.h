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

#ifndef COMO_MISC_ASCIICASEINSENSITIVECOMPARATOR_H_
#define COMO_MISC_ASCIICASEINSENSITIVECOMPARATOR_H_

#include "como.util.IComparator.h"

using como::util::IComparator;

namespace como {
namespace misc {

/**
 * The order in which two texts are read without regard to case, the
 * counterpart of java.lang.String.CASE_INSENSITIVE_ORDER (whose working java
 * keeps in sun.misc.ASCIICaseInsensitiveComparator, see libcore/ojluni
 * java/lang/String.java). The working itself is the one
 * como::core::StringUtils already carries for the same java constant; this
 * class names it for the callers of the charset package, and used to answer
 * nothing at all, which made every map built with it read its keys as they
 * stand (bug B177).
 */
class ASCIICaseInsensitiveComparator
{
public:
    /**
     * Answers the one order of this kind the whole process shares, the way
     * java answers its static final case insensitive order.
     */
    static AutoPtr<IComparator> GetCASE_INSENSITIVE_ORDER();
};

}  // namespace misc
}  // namespace como

#endif  // COMO_MISC_ASCIICASEINSENSITIVECOMPARATOR_H_
