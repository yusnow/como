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

#ifndef COMO_UTIL_STRINGJOINER_H_
#define COMO_UTIL_STRINGJOINER_H_

#include "como/core/SyncObject.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuilder.h"
#include "como.util.IStringJoiner.h"
#include <comosp.h>

using como::core::ICharSequence;
using como::core::IStringBuilder;
using como::core::SyncObject;

namespace como {
namespace util {

/**
 * The COMO counterpart of java.util.StringJoiner.
 *
 * StringJoiner is used to construct a sequence of characters separated by a
 * delimiter and optionally starting with a supplied prefix and ending with a
 * supplied suffix.
 */
class COM_PUBLIC StringJoiner
    : public SyncObject
    , public IStringJoiner
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Constructs a StringJoiner with the supplied delimiter, and no prefix
     * nor suffix.
     */
    ECode Constructor(
        /* [in] */ ICharSequence* delimiter);

    /**
     * Constructs a StringJoiner with the supplied delimiter, prefix and
     * suffix.
     */
    ECode Constructor(
        /* [in] */ ICharSequence* delimiter,
        /* [in] */ ICharSequence* prefix,
        /* [in] */ ICharSequence* suffix);

    ECode Add(
        /* [in] */ ICharSequence* newElement) override;

    ECode GetLength(
        /* [out] */ Integer& length) override;

    ECode Merge(
        /* [in] */ IStringJoiner* other) override;

    ECode SetEmptyValue(
        /* [in] */ ICharSequence* emptyValue) override;

    ECode ToString(
        /* [out] */ String& desc) override;

private:
    ECode PrepareBuilder(
        /* [out] */ AutoPtr<IStringBuilder>& builder);

private:
    String mPrefix;
    String mDelimiter;
    String mSuffix;

    /**
     * The builder used to hold the characters that have been added so far. It
     * is null as long as nothing has been added, which is how the java
     * implementation detects that no element has been added yet.
     */
    AutoPtr<IStringBuilder> mValue;

    /**
     * The string representation of an empty joiner.
     */
    String mEmptyValue;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_STRINGJOINER_H_
