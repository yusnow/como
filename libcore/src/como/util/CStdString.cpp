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

#include "como/util/CStdString.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(CStdString, SyncObject, IStdString);
COMO_OBJECT_IMPL(CStdString);

ECode CStdString::Constructor(
    /* [in] */ const String& str)
{
    const char* s = str.string();
    if (nullptr == s) {
        mString = "";
    } else {
        mString = s;
    }
    return NOERROR;
}

ECode CStdString::GetStdString(
    /* [out] */ HANDLE& stdstr)
{
    stdstr = reinterpret_cast<HANDLE>(&mString);
    return NOERROR;
}

ECode CStdString::SetStdString(
    /* [in] */ HANDLE stdstr)
{
    if (0 == stdstr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mString = *reinterpret_cast<std::string*>(stdstr);
    return NOERROR;
}

ECode CStdString::Append(
    /* [in] */ HANDLE stdstr)
{
    if (0 == stdstr) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mString.append(*reinterpret_cast<std::string*>(stdstr));
    return NOERROR;
}

ECode CStdString::SetString(
    /* [in] */ const String& str)
{
    if (str.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mString = str.string();
    return NOERROR;
}

ECode CStdString::Append(
    /* [in] */ const String& str)
{
    if (str.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mString.append(str.string());
    return NOERROR;
}

ECode CStdString::GetLength(
    /* [out] */ Integer& length)
{
    length = mString.length();
    return NOERROR;
}

ECode CStdString::GetCharAt(
    /* [in] */ Integer index,
    /* [out] */ Char& c)
{
    if ((index < 0) || (index >= static_cast<Integer>(mString.length()))) {
        return como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    c = mString[index];
    return NOERROR;
}

ECode CStdString::GetCharCodeAt(
    /* [in] */ Integer index,
    /* [out] */ Integer& code)
{
    if ((index < 0) || (index >= static_cast<Integer>(mString.length()))) {
        return como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    code = static_cast<unsigned char>(mString[index]);
    return NOERROR;
}

ECode CStdString::IndexOf(
    /* [in] */ const String& str,
    /* [out] */ Integer& index)
{
    if (str.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    size_t pos = mString.find(str.string());
    if (pos == std::string::npos) {
        index = -1;
    } else {
        index = static_cast<Integer>(pos);
    }
    return NOERROR;
}

ECode CStdString::LastIndexOf(
    /* [in] */ const String& str,
    /* [out] */ Integer& index)
{
    if (str.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    size_t pos = mString.rfind(str.string());
    if (pos == std::string::npos) {
        index = -1;
    } else {
        index = static_cast<Integer>(pos);
    }
    return NOERROR;
}

ECode CStdString::StartsWith(
    /* [in] */ const String& prefix,
    /* [out] */ Boolean& result)
{
    if (prefix.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    const char* p = prefix.string();
    result = mString.compare(0, strlen(p), p) == 0;
    return NOERROR;
}

ECode CStdString::EndsWith(
    /* [in] */ const String& suffix,
    /* [out] */ Boolean& result)
{
    if (suffix.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    const char* s = suffix.string();
    size_t suffixLen = strlen(s);
    if (mString.length() < suffixLen) {
        result = false;
        return NOERROR;
    }
    result = mString.compare(mString.length() - suffixLen, suffixLen, s) == 0;
    return NOERROR;
}

ECode CStdString::Contains(
    /* [in] */ const String& str,
    /* [out] */ Boolean& result)
{
    if (str.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    result = mString.find(str.string()) != std::string::npos;
    return NOERROR;
}

ECode CStdString::Substring(
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [out] */ String& str)
{
    /**
     * What the script answers: a window that lies outside the string is
     * clamped to it, and one that is given the other way round is turned
     * round - neither is a refusal. The CDL says this corresponds to
     * String.prototype.substring, and what a script hands over is whatever its
     * numbers worked out to be (B326).
     */
    Integer length = static_cast<Integer>(mString.length());
    Integer low = (start < 0) ? 0 : ((start > length) ? length : start);
    Integer high = (end < 0) ? 0 : ((end > length) ? length : end);
    if (low > high) {
        Integer turn = low;
        low = high;
        high = turn;
    }
    str = mString.substr(low, high - low).c_str();
    return NOERROR;
}

ECode CStdString::ToLowerCase(
    /* [out] */ String& str)
{
    std::string lower(mString);
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    str = lower.c_str();
    return NOERROR;
}

ECode CStdString::ToUpperCase(
    /* [out] */ String& str)
{
    std::string upper(mString);
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    str = upper.c_str();
    return NOERROR;
}

ECode CStdString::Trim(
    /* [out] */ String& str)
{
    size_t begin = 0;
    while (begin < mString.length() && std::isspace(static_cast<unsigned char>(mString[begin]))) {
        begin++;
    }
    size_t end = mString.length();
    while ((end > begin) && std::isspace(static_cast<unsigned char>(mString[end - 1]))) {
        end--;
    }
    str = mString.substr(begin, end - begin).c_str();
    return NOERROR;
}

ECode CStdString::TrimStart(
    /* [out] */ String& str)
{
    size_t begin = 0;
    while ((begin < mString.length()) && std::isspace(static_cast<unsigned char>(mString[begin]))) {
        begin++;
    }
    str = mString.substr(begin).c_str();
    return NOERROR;
}

ECode CStdString::TrimEnd(
    /* [out] */ String& str)
{
    size_t end = mString.length();
    while ((end > 0) && std::isspace(static_cast<unsigned char>(mString[end - 1]))) {
        end--;
    }
    str = mString.substr(0, end).c_str();
    return NOERROR;
}

ECode CStdString::Repeat(
    /* [in] */ Integer count,
    /* [out] */ String& str)
{
    if (count < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    std::string repeated;
    repeated.reserve(mString.length() * static_cast<size_t>(count));
    for (Integer i = 0; i < count; i++) {
        repeated.append(mString);
    }
    str = repeated.c_str();
    return NOERROR;
}

ECode CStdString::Replace(
    /* [in] */ const String& target,
    /* [in] */ const String& replacement,
    /* [out] */ String& str)
{
    if (target.IsNull() || replacement.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (target.string()[0] == '\0') {
        /**
         * The script puts the replacement between every character and at both
         * ends when what is looked for is nothing: "abc" with "-" is "-a-b-c-",
         * and an empty string with "-" is "-" (B326).
         */
        std::string done;
        for (size_t i = 0;  i < mString.length();  i++) {
            done.append(replacement.string());
            done.push_back(mString[i]);
        }
        done.append(replacement.string());
        str = done.c_str();
        return NOERROR;
    }
    std::string result;
    const char* targetStr = target.string();
    const char* replacementStr = replacement.string();
    size_t targetLen = strlen(targetStr);
    size_t pos = 0;
    while (true) {
        size_t found = mString.find(targetStr, pos);
        if (found == std::string::npos) {
            result.append(mString, pos, std::string::npos);
            break;
        }
        result.append(mString, pos, found - pos);
        result.append(replacementStr);
        pos = found + targetLen;
    }
    str = result.c_str();
    return NOERROR;
}

ECode CStdString::PadStart(
    /* [in] */ Integer targetLength,
    /* [in] */ const String& padString,
    /* [out] */ String& str)
{
    if (padString.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (targetLength <= static_cast<Integer>(mString.length())) {
        str = mString.c_str();
        return NOERROR;
    }

    const char* pad = padString.string();
    size_t padLen = strlen(pad);
    if (0 == padLen) {
        // Nothing to pad with: the script answers the string as it stands
        // rather than refusing (B326).
        str = mString.c_str();
        return NOERROR;
    }

    size_t need = static_cast<size_t>(targetLength) - mString.length();
    std::string result;
    result.reserve(static_cast<size_t>(targetLength));
    while (result.length() < need) {
        result.append(pad, padLen);
    }
    result.resize(need);
    result.append(mString);
    str = result.c_str();
    return NOERROR;
}

ECode CStdString::PadEnd(
    /* [in] */ Integer targetLength,
    /* [in] */ const String& padString,
    /* [out] */ String& str)
{
    if (padString.IsNull()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (targetLength <= static_cast<Integer>(mString.length())) {
        str = mString.c_str();
        return NOERROR;
    }

    const char* pad = padString.string();
    size_t padLen = strlen(pad);
    if (0 == padLen) {
        // Nothing to pad with: the script answers the string as it stands
        // rather than refusing (B326).
        str = mString.c_str();
        return NOERROR;
    }

    size_t need = static_cast<size_t>(targetLength) - mString.length();
    std::string result = mString;
    result.reserve(static_cast<size_t>(targetLength));
    while (result.length() < static_cast<size_t>(targetLength)) {
        result.append(pad, padLen);
    }
    result.resize(static_cast<size_t>(targetLength));
    str = result.c_str();
    return NOERROR;
}

ECode CStdString::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    IStdString* otherStr = IStdString::Probe(other);
    if (nullptr == otherStr) {
        result = -1;
        return NOERROR;
    }

    HANDLE otherStdStr;
    ECode ec = otherStr->GetStdString(otherStdStr);
    if (FAILED(ec)) {
        result = -1;
        return ec;
    }
    if (0 == otherStdStr) {
        result = -1;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    result = mString.compare(*reinterpret_cast<std::string*>(otherStdStr));
    return NOERROR;
}

ECode CStdString::ToString(
    /* [out] */ String& str)
{
    str = mString.c_str();
    return NOERROR;
}

}  // namespace util
}  // namespace como
