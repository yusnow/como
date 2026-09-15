//=========================================================================
// Copyright (C) 2026 C++ Component Model(COMO) Open Source Project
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

#include "como/util/CStack.h"
#include "como/util/Stack.h"
#include <comolog.h>

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(Stack, Vector, IStack);

ECode Stack::Constructor()
{
    return Vector::Constructor();
}

ECode Stack::Empty(
    /* [out] */ Boolean& empty)
{
    return IsEmpty(empty);
}

ECode Stack::Peek(
    /* [out] */ AutoPtr<IInterface>& obj)
{
    Integer len;
    FAIL_RETURN(GetSize(len));
    if (len == 0) {
        Logger::E("Stack", "The stack is empty.");
        return E_EMPTY_STACK_EXCEPTION;
    }
    return GetElementAt(len - 1, obj);
}

ECode Stack::Pop(
    /* [out] */ AutoPtr<IInterface>& obj)
{
    Integer len;
    FAIL_RETURN(GetSize(len));
    FAIL_RETURN(Peek(obj));
    return RemoveElementAt(len - 1);
}

ECode Stack::Push(
    /* [in] */ IInterface* obj,
    /* [out] */ AutoPtr<IInterface>& pushed)
{
    FAIL_RETURN(AddElement(obj));
    pushed = obj;
    return NOERROR;
}

ECode Stack::Search(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    Integer i;
    FAIL_RETURN(LastIndexOf(obj, i));
    if (i < 0) {
        index = -1;
        return NOERROR;
    }
    Integer len;
    FAIL_RETURN(GetSize(len));
    index = len - i;
    return NOERROR;
}

ECode Stack::CloneImpl(
    /* [in] */ IStack* newObj)
{
    Stack* clone = (Stack*)newObj;
    return Vector::CloneImpl(clone);
}

}  // namespace util
}  // namespace como
