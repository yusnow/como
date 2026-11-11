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

#include "como/core/CDouble.h"
#include "como/core/CStringBuffer.h"
#include "como/core/Math.h"
#include "como/core/RealToString.h"
#include "como/core/StringUtils.h"
#include "como/text/ChoiceFormat.h"
#include "como/util/Arrays.h"
#include "como.core.IDouble.h"
#include "como.core.IStringBuffer.h"
#include <comolog.h>

using como::core::CDouble;
using como::core::CStringBuffer;
using como::core::IDouble;
using como::core::IID_INumber;
using como::core::IID_IStringBuffer;
using como::core::IStringBuffer;
using como::core::Math;
using como::core::RealToString;
using como::core::StringUtils;
using como::util::Arrays;

namespace como {
namespace text {

/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::text::ChoiceFormatStatic::Class;
using como::text::ChoiceFormatStatic::IID_Class;

COMO_INTERFACE_IMPL_2(ChoiceFormat, NumberFormat, IChoiceFormat, Class);

ECode ChoiceFormat::ApplyPattern(
    /* [in] */ const String& newPattern)
{
    Array<IStringBuffer*> segments(2);

    if (segments.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < segments.GetLength(); ++i) {
        AutoPtr<IStringBuffer> sb;
        CStringBuffer::New(IID_IStringBuffer, (IInterface**)&sb);
        segments.Set(i, sb);
    }
    Array<Double> newChoiceLimits(30);
    Array<String> newChoiceFormats(30);
    Integer count = 0;
    Integer part = 0;
    Double startValue = 0;
    Double oldStartValue = IDouble::NaN;
    Boolean inQuote = false;
    for (Integer i = 0; i < newPattern.GetLength(); ++i) {
        Char ch = newPattern.GetChar(i);
        if (ch == U'\'') {
            // Check for "''" indicating a literal quote
            if ((i + 1) < newPattern.GetLength() && newPattern.GetChar(i + 1) == ch) {
                segments[part]->Append(ch);
                ++i;
            } else {
                inQuote = !inQuote;
            }
        } else if (inQuote) {
            segments[part]->Append(ch);
        } else if (ch == U'<' || ch == U'#' || ch == 0x2264) {
            Integer size;
            if (segments[0]->GetLength(size), size == 0) {
                return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
            String tempBuffer;
            segments[0]->ToString(tempBuffer);
            if (tempBuffer.Equals(String::ValueOf((Char)0x221E))) {
                startValue = IDouble::POSITIVE_INFINITY;
            } else if (tempBuffer.Equals(String("-") + String::ValueOf((Char)0x221E))) {
                startValue = IDouble::NEGATIVE_INFINITY;
            } else {
                ECode ec = StringUtils::ParseDouble(tempBuffer, startValue);
                if (FAILED(ec)) {
                    // What stands where a limit belongs and is not a number is
                    // java's NumberFormatException, not an ill-formed pattern:
                    // the limits not rising is the other refusal (B272).
                    return como::core::E_NUMBER_FORMAT_EXCEPTION;
                }
            }
            if (ch == U'<' && startValue != IDouble::POSITIVE_INFINITY &&
                startValue != IDouble::NEGATIVE_INFINITY) {
                startValue = NextDouble(startValue);
            }
            if (startValue <= oldStartValue) {
                return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
            segments[0]->SetLength(0);
            part = 1;
        } else if (ch == U'|') {
            if (count == newChoiceLimits.GetLength()) {
                newChoiceLimits = DoubleArraySize(newChoiceLimits);
                newChoiceFormats = DoubleArraySize(newChoiceFormats);
            }
            String tempBuffer;
            segments[1]->ToString(tempBuffer);
            newChoiceLimits[count] = startValue;
            newChoiceFormats[count] = tempBuffer;
            ++count;
            oldStartValue = startValue;
            segments[1]->SetLength(0);
            part = 0;
        } else {
            segments[part]->Append(ch);
        }
    }
    // clean up last one
    if (part == 1) {
        if (count == newChoiceLimits.GetLength()) {
            newChoiceLimits = DoubleArraySize(newChoiceLimits);
            newChoiceFormats = DoubleArraySize(newChoiceFormats);
        }
        String tempBuffer;
        segments[1]->ToString(tempBuffer);
        newChoiceLimits[count] = startValue;
        newChoiceFormats[count] = tempBuffer;
        ++count;
    }
    mChoiceLimits = Array<Double>(count);
    mChoiceLimits.Copy(0, newChoiceLimits, 0, count);
    mChoiceFormats = Array<String>(count);
    mChoiceFormats.Copy(0, newChoiceFormats, 0, count);
    return NOERROR;
}

ECode ChoiceFormat::ToPattern(
    /* [out] */ String& pattern)
{
    AutoPtr<IStringBuffer> result;
    CStringBuffer::New(IID_IStringBuffer, (IInterface**)&result);
    for (Integer i = 0; i < mChoiceLimits.GetLength(); ++i) {
        if (i != 0) {
            result->Append(U'|');
        }
        // choose based upon which has less precision
        // approximate that by choosing the closest one to an integer.
        // could do better, but it's not worth it.
        Double less = PreviousDouble(mChoiceLimits[i]);
        Double tryLessOrEqual = Math::Abs(Math::IEEEremainder(mChoiceLimits[i], 1.0));
        Double tryLess = Math::Abs(Math::IEEEremainder(less, 1.0));

        if (tryLessOrEqual < tryLess) {
            result->Append(RealToString::DoubleToString(mChoiceLimits[i]));
            result->Append(U'#');
        } else {
            if (mChoiceLimits[i] == IDouble::POSITIVE_INFINITY) {
                result->Append(String::ValueOf((Char)0x221E));
            } else if (mChoiceLimits[i] == IDouble::NEGATIVE_INFINITY) {
                result->Append(String("-") + String::ValueOf((Char)0x221E));
            } else {
                result->Append(RealToString::DoubleToString(less));
            }
            result->Append(U'<');
        }
        // Append choiceFormats[i], using quotes if there are special characters.
        // Single quotes themselves must be escaped in either case.
        String text = mChoiceFormats[i];
        Boolean needQuote = text.IndexOf(U'<') >= 0 || text.IndexOf(U'#') >= 0 ||
                            text.IndexOf((Char)0x2264) >= 0 || text.IndexOf(U'|') >= 0;
        if (needQuote) {
            result->Append(U'\'');
        }
        if (text.IndexOf(U'\'') < 0) {
            result->Append(text);
        } else {
            for (Integer j = 0; j < text.GetLength(); ++j) {
                Char c = text.GetChar(j);
                result->Append(c);
                if (c == U'\'') {
                    result->Append(c);
                }
            }
        }
        if (needQuote) {
            result->Append(U'\'');
        }
    }
    return result->ToString(pattern);
}

ECode ChoiceFormat::Constructor(
    /* [in] */ const String& newPattern)
{
    return ApplyPattern(newPattern);
}

ECode ChoiceFormat::Constructor(
    /* [in] */ const Array<Double>& limits,
    /* [in] */ const Array<String>& formats)
{
    return SetChoices(limits, formats);
}

ECode ChoiceFormat::SetChoices(
    /* [in] */ const Array<Double>& limits,
    /* [in] */ const Array<String>& formats)
{
    if (limits.GetLength() != formats.GetLength()) {
        Logger::E("ChoiceFormat", "Array and limit arrays must be of the same length.");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Array<Double>* mChoiceLimitsHeld = nullptr;
    Arrays::CopyOf(limits, limits.GetLength(), &mChoiceLimitsHeld);
    if (nullptr != mChoiceLimitsHeld) {
        mChoiceLimits = *mChoiceLimitsHeld;
        delete mChoiceLimitsHeld;
    }
    Array<String>* mChoiceFormatsHeld = nullptr;
    Arrays::CopyOf(formats, formats.GetLength(), &mChoiceFormatsHeld);
    if (nullptr != mChoiceFormatsHeld) {
        mChoiceFormats = *mChoiceFormatsHeld;
        delete mChoiceFormatsHeld;
    }
    return NOERROR;
}

ECode ChoiceFormat::GetLimits(
    /* [out, callee] */ Array<Double>** limits)
{
    VALIDATE_NOT_NULL(limits);

    return Arrays::CopyOf(mChoiceLimits, mChoiceLimits.GetLength(), limits);
}

ECode ChoiceFormat::GetFormats(
    /* [out, callee] */ Array<String>** formats)
{
    VALIDATE_NOT_NULL(formats);

    return Arrays::CopyOf(mChoiceFormats, mChoiceFormats.GetLength(), formats);
}

ECode ChoiceFormat::Format(
    /* [in] */ Long number,
    /* [out] */ IStringBuffer* toAppendTo,
    /* [in] */ IFieldPosition* status)
{
    return Format((Double)number, toAppendTo, status);
}

ECode ChoiceFormat::Format(
    /* [in] */ Double number,
    /* [out] */ IStringBuffer* toAppendTo,
    /* [in] */ IFieldPosition* status)
{
    if (nullptr == toAppendTo) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // An ill-formed pattern (see ApplyPattern) may leave no choices at all.
    if (mChoiceFormats.GetLength() == 0) {
        return toAppendTo->Append(String(""));
    }

    Integer i;
    for (i = 0; i < mChoiceLimits.GetLength(); ++i) {
        // The same as number < mChoiceLimits[i], but for a number that is not
        // a number: it is not greater than any limit, and not less than any
        // either, so asking it the one way takes the first text and asking it
        // the other takes the last. java asks it the way it is written here,
        // and takes the first.
        if (!(number >= mChoiceLimits[i])) {
            break;
        }
    }
    --i;
    if (i < 0) {
        i = 0;
    }
    if (i >= mChoiceFormats.GetLength()) {
        i = mChoiceFormats.GetLength() - 1;
    }
    return toAppendTo->Append(mChoiceFormats[i]);
}

ECode ChoiceFormat::Parse(
    /* [in] */ const String& text,
    /* [in] */ IParsePosition* status,
    /* [out] */ AutoPtr<INumber>& number)
{
    // java reads status.index first thing, so a null is a NullPointerException
    // and not a crash - SimpleDateFormat, DecimalFormat and MessageFormat, the
    // other three of the family, refuse it the same way.
    if (nullptr == status) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    // find the best number (defined as the one with the longest parse)
    Integer start;
    status->GetIndex(start);
    Integer furthest = start;
    Double bestNumber = IDouble::NaN;
    Double tempNumber = 0;
    for (Integer i = 0; i < mChoiceFormats.GetLength(); ++i) {
        String tempString = mChoiceFormats[i];
        if (text.RegionMatches(start, tempString, 0, tempString.GetLength())) {
            status->SetIndex(start + tempString.GetLength());
            tempNumber = mChoiceLimits[i];
            Integer index;
            if (status->GetIndex(index), index > furthest) {
                furthest = index;
                bestNumber = tempNumber;
                if (furthest == text.GetLength()) {
                    break;
                }
            }
        }
    }
    status->SetIndex(furthest);
    if (furthest == start) {
        status->SetErrorIndex(furthest);
    }
    number = nullptr;
    return CDouble::New(bestNumber, IID_INumber, (IInterface**)&number);
}

Double ChoiceFormat::NextDouble(
    /* [in] */ Double d)
{
    return NextDouble(d, true);
}

ECode ChoiceFormat::NextDouble(
    /* [in] */ Double d,
    /* [out] */ Double& result)
{
    result = ChoiceFormat::NextDouble(d, true);
    return NOERROR;
}

ECode ChoiceFormat::NextDouble(
    /* [in] */ Double d,
    /* [in] */ Boolean positive,
    /* [out] */ Double& result)
{
    result = ChoiceFormat::NextDouble(d, positive);
    return NOERROR;
}

ECode ChoiceFormat::PreviousDouble(
    /* [in] */ Double d,
    /* [out] */ Double& result)
{
    result = ChoiceFormat::NextDouble(d, false);
    return NOERROR;
}

Double ChoiceFormat::PreviousDouble(
    /* [in] */ Double d)
{
    return NextDouble(d, false);
}

ECode ChoiceFormat::CloneImpl(
    /* [in] */ IChoiceFormat* newObj)
{
    NumberFormat::CloneImpl(INumberFormat::Probe(newObj));

    ChoiceFormat* other = (ChoiceFormat*)newObj;
    other->mChoiceLimits = mChoiceLimits.Clone();
    other->mChoiceFormats = mChoiceFormats.Clone();
    return NOERROR;
}

/**
 * The number java hashes a text into: thirty one times what it has so far,
 * plus the character, wrapped the way a java int wraps. A character that
 * stands outside the first plane of the unicode is counted as the two halves
 * java writes it in.
 */
static Long HashAsJavaDoesOf(
    /* [in] */ const String& text)
{
    unsigned h = 0;
    Integer n = text.GetLength();
    for (Integer i = 0; i < n; i++) {
        Char c = text.GetChar(i);
        if (c < 0x10000) {
            h = 31u * h + static_cast<unsigned>(c);
        }
        else {
            unsigned u = static_cast<unsigned>(c) - 0x10000u;
            h = 31u * h + (0xD800u + (u >> 10));
            h = 31u * h + (0xDC00u + (u & 0x3FFu));
        }
    }
    return static_cast<Long>(static_cast<Integer>(h));
}

ECode ChoiceFormat::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = mChoiceLimits.GetLength();
    if (mChoiceFormats.GetLength() > 0) {
        hash ^= HashAsJavaDoesOf(mChoiceFormats[mChoiceFormats.GetLength() - 1]);
    }
    return NOERROR;
}

ECode ChoiceFormat::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    ChoiceFormat* other = (ChoiceFormat*)IChoiceFormat::Probe(obj);
    if (nullptr == other) {
        same = false;
        return NOERROR;
    }
    if (this == other) {
        same = true;
        return NOERROR;
    }
    same = Arrays::Equals(mChoiceLimits, other->mChoiceLimits) &&
           Arrays::Equals(mChoiceFormats, other->mChoiceFormats);
    return NOERROR;
}

Double ChoiceFormat::NextDouble(
    /* [in] */ Double d,
    /* [in] */ Boolean positive)
{
    if (Math::IsNaN(d)) {
        return d;
    }

    /* zero's are also a special case */
    if (d == 0.0) {
        Double smallestPositiveDouble = Math::LongBitsToDouble(1LL);
        if (positive) {
            return smallestPositiveDouble;
        } else {
            return -smallestPositiveDouble;
        }
    }

    /* if entering here, d is a nonzero value */

    /* hold all bits in a long for later use */
    Long bits = Math::DoubleToLongBits(d);

    /* strip off the sign bit */
    Long magnitude = bits & ~SIGN;

    /* if next double away from zero, increase magnitude */
    if ((bits > 0) == positive) {
        if (magnitude != POSITIVEINFINITY) {
            magnitude += 1;
        }
    } else {
        /* else decrease magnitude */
        magnitude -= 1;
    }

    /* restore sign bit and return */
    Long signbit = bits & SIGN;
    return Math::LongBitsToDouble(magnitude | signbit);
}

Array<Double> ChoiceFormat::DoubleArraySize(
    /* [in] */ const Array<Double>& array)
{
    Integer oldSize = array.GetLength();
    Array<Double> newArray(oldSize * 2);
    newArray.Copy(0, array, 0, oldSize);
    return newArray;
}

Array<String> ChoiceFormat::DoubleArraySize(
    /* [in] */ const Array<String>& array)
{
    Integer oldSize = array.GetLength();
    Array<String> newArray(oldSize * 2);
    newArray.Copy(0, array, 0, oldSize);
    return newArray;
}

}  // namespace text
}  // namespace como
