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

#include "como/core/CStringBuilder.h"
#include "como/util/CStringJoiner.h"
#include "como/util/StringJoiner.h"
#include <comolog.h>

using como::core::CStringBuilder;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IID_IStringBuilder;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(StringJoiner, SyncObject, IStringJoiner);

ECode StringJoiner::Constructor(
    /* [in] */ ICharSequence* delimiter)
{
    if (nullptr == delimiter) {
        Logger::E("StringJoiner", "The delimiter must not be null.");
        return E_NULL_POINTER_EXCEPTION;
    }

    mPrefix = "";
    mSuffix = "";
    mEmptyValue = "";
    return delimiter->ToString(mDelimiter);
}

ECode StringJoiner::Constructor(
    /* [in] */ ICharSequence* delimiter,
    /* [in] */ ICharSequence* prefix,
    /* [in] */ ICharSequence* suffix)
{
    if (nullptr == prefix) {
        Logger::E("StringJoiner", "The prefix must not be null.");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == delimiter) {
        Logger::E("StringJoiner", "The delimiter must not be null.");
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == suffix) {
        Logger::E("StringJoiner", "The suffix must not be null.");
        return E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(prefix->ToString(mPrefix));
    FAIL_RETURN(delimiter->ToString(mDelimiter));
    FAIL_RETURN(suffix->ToString(mSuffix));
    mEmptyValue = mPrefix;
    mEmptyValue += mSuffix;
    return NOERROR;
}

ECode StringJoiner::Add(
    /* [in] */ ICharSequence* newElement)
{
    AutoPtr<IStringBuilder> builder;
    FAIL_RETURN(PrepareBuilder(builder));
    return builder->Append(newElement);
}

ECode StringJoiner::GetLength(
    /* [out] */ Integer& length)
{
    if (nullptr != mValue) {
        Integer len;
        FAIL_RETURN(mValue->GetLength(len));
        length = len + mSuffix.GetLength();
    } else {
        length = mEmptyValue.GetLength();
    }
    return NOERROR;
}

ECode StringJoiner::Merge(
    /* [in] */ IStringJoiner* other)
{
    if (nullptr == other) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    StringJoiner* joiner = (StringJoiner*)other;
    if (nullptr != joiner->mValue) {
        String str;
        FAIL_RETURN(joiner->mValue->ToString(str));

        AutoPtr<IStringBuilder> builder;
        FAIL_RETURN(PrepareBuilder(builder));
        FAIL_RETURN(builder->Append(str.Substring(joiner->mPrefix.GetLength())));
    }
    return NOERROR;
}

ECode StringJoiner::SetEmptyValue(
    /* [in] */ ICharSequence* emptyValue)
{
    if (nullptr == emptyValue) {
        Logger::E("StringJoiner", "The empty value must not be null.");
        return E_NULL_POINTER_EXCEPTION;
    }
    return emptyValue->ToString(mEmptyValue);
}

ECode StringJoiner::ToString(
    /* [out] */ String& desc)
{
    if (nullptr == mValue) {
        desc = mEmptyValue;
        return NOERROR;
    }

    FAIL_RETURN(mValue->ToString(desc));
    if (!mSuffix.IsEmpty()) {
        desc += mSuffix;
    }
    return NOERROR;
}

ECode StringJoiner::PrepareBuilder(
    /* [out] */ AutoPtr<IStringBuilder>& builder)
{
    if (nullptr != mValue) {
        FAIL_RETURN(mValue->Append(mDelimiter));
    } else {
        FAIL_RETURN(CStringBuilder::New(IID_IStringBuilder, (IInterface**)&mValue));
        FAIL_RETURN(mValue->Append(mPrefix));
    }

    builder = mValue;
    return NOERROR;
}

}  // namespace util
}  // namespace como
