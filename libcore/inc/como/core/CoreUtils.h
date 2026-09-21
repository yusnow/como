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

#ifndef COMO_CORE_COREUTILS_H_
#define COMO_CORE_COREUTILS_H_

#include "como.core.IArray.h"
#include "como.core.IChar.h"
#include "como.core.ICharSequence.h"
#include "como.core.IDouble.h"
#include "como.core.IInteger.h"
#include <comosp.h>

namespace como {
namespace core {

class COM_PUBLIC CoreUtils {
public:
    static AutoPtr<IChar> Box(
        /* [in] */ Char c);

    static AutoPtr<IBoolean> Box(
        /* [in] */ Boolean b);

    static AutoPtr<IInteger> Box(
        /* [in] */ Integer i);

    static AutoPtr<ILong> Box(
        /* [in] */ Long l);

    static AutoPtr<IDouble> Box(
        /* [in] */ Double d);

    static AutoPtr<ICharSequence> Box(
        /* [in] */ const char* str);

    static AutoPtr<ICharSequence> Box(
        /* [in] */ const String& str);

    static Array<ICharSequence*> Box(
        /* [in] */ const Array<String>& strArray);

    static AutoPtr<IArray> Box(
        /* [in] */ const Array<IInterface*>& objArray);

    static Char Unbox(
        /* [in] */ IChar* ch);

    static Boolean Unbox(
        /* [in] */ IBoolean* bo);

    static Integer Unbox(
        /* [in] */ IInteger* io);

    static Long Unbox(
        /* [in] */ ILong* lo);

    static Double Unbox(
        /* [in] */ IDouble* dobj);

    static String Unbox(
        /* [in] */ ICharSequence* seq);

    static Array<String> Unbox(
        /* [in] */ const Array<ICharSequence*>& seqArray);

    static Array<IInterface*> Unbox(
        /* [in] */ IArray* arrObj);

    static Array<Short> ToUTF16Chars(
        /* [in] */ const Array<Char>& chars);

    static ECode ToChars(
        /* [in] */ const Array<Short>& utf16chars,
        /* [out] */ Array<Char>& chars);

    static Boolean GetBoolean(
        /* [in] */ const String& name);

    static AutoPtr<IInterface> Clone(
        /* [in] */ IInterface* obj,
        /* [in] */ const InterfaceID& iid);
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_COREUTILS_H_
