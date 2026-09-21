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

#ifndef COMO_UTIL_STACK_H_
#define COMO_UTIL_STACK_H_

#include "como/util/Vector.h"
#include "como.util.IStack.h"
#include <comosp.h>

namespace como {
namespace util {

/**
 * The COMO counterpart of java.util.Stack.
 *
 * The Stack class represents a last-in-first-out (LIFO) stack of objects. It
 * extends the class Vector with five operations that allow a vector to be
 * treated as a stack.
 */
class COM_PUBLIC Stack
    : public Vector
    , public IStack
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Creates an empty Stack.
     */
    ECode Constructor();

    ECode Empty(
        /* [out] */ Boolean& empty) override;

    ECode Peek(
        /* [out] */ AutoPtr<IInterface>& obj) override;

    ECode Pop(
        /* [out] */ AutoPtr<IInterface>& obj) override;

    ECode Push(
        /* [in] */ IInterface* obj,
        /* [out] */ AutoPtr<IInterface>& pushed) override;

    ECode Search(
        /* [in] */ IInterface* obj,
        /* [out] */ Integer& index) override;

protected:
    ECode CloneImpl(
        /* [in] */ IStack* newObj);
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_STACK_H_
