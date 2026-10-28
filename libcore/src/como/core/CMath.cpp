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

#include "como/core/CMath.h"
#include "como/core/Math.h"
#include "libcore.h"

namespace como {
namespace core {

/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::MathStatic::Class;
using como::core::MathStatic::IID_Class;

COMO_INTERFACE_IMPL_2(CMath, Object, IMath, Class);

COMO_OBJECT_IMPL(CMath);

ECode CMath::Abs(
    /* [in] */ Integer a,
    /* [out] */ Integer& result)
{
    result = Math::Abs(a);
    return NOERROR;
}

ECode CMath::Abs(
    /* [in] */ Long a,
    /* [out] */ Long& result)
{
    result = Math::Abs(a);
    return NOERROR;
}

ECode CMath::Abs(
    /* [in] */ Float a,
    /* [out] */ Float& result)
{
    result = Math::Abs(a);
    return NOERROR;
}

ECode CMath::Abs(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Abs(a);
    return NOERROR;
}

ECode CMath::Acos(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Acos(a);
    return NOERROR;
}

ECode CMath::Asin(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Asin(a);
    return NOERROR;
}

ECode CMath::Atan(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Atan(a);
    return NOERROR;
}

ECode CMath::Atan2(
    /* [in] */ Double y,
    /* [in] */ Double x,
    /* [out] */ Double& result)
{
    result = Math::Atan2(y, x);
    return NOERROR;
}

ECode CMath::Cbrt(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Cbrt(a);
    return NOERROR;
}

ECode CMath::Ceil(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Ceil(a);
    return NOERROR;
}

ECode CMath::CopySign(
    /* [in] */ Double magnitude,
    /* [in] */ Double sign,
    /* [out] */ Double& result)
{
    result = Math::CopySign(magnitude, sign);
    return NOERROR;
}

ECode CMath::CopySign(
    /* [in] */ Float magnitude,
    /* [in] */ Float sign,
    /* [out] */ Float& result)
{
    result = Math::CopySign(magnitude, sign);
    return NOERROR;
}

ECode CMath::Cos(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Cos(a);
    return NOERROR;
}

ECode CMath::Cosh(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Cosh(a);
    return NOERROR;
}

ECode CMath::Exp(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Exp(a);
    return NOERROR;
}

ECode CMath::Expm1(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Expm1(a);
    return NOERROR;
}

ECode CMath::Floor(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Floor(a);
    return NOERROR;
}

/**
 * A divisor of nothing is the one division the machine does not answer at
 * all - it stops the process where it stands - and it is the one divisor
 * Math::FloorDiv and Math::FloorMod do not ask about, because they are
 * arithmetic and not a question anybody is asked back. So it is asked
 * about here, where there is an answer to give: the same one a division
 * by nothing gets everywhere else in this library (BigDecimal::Divide),
 * and the one Java answers a floorDiv by zero with.
 */
ECode CMath::FloorDiv(
    /* [in] */ Integer x,
    /* [in] */ Integer y,
    /* [out] */ Integer& result)
{
    if (0 == y) {
        return E_ARITHMETIC_EXCEPTION;
    }
    result = Math::FloorDiv(x, y);
    return NOERROR;
}

ECode CMath::FloorDiv(
    /* [in] */ Long x,
    /* [in] */ Long y,
    /* [out] */ Long& result)
{
    if (0 == y) {
        return E_ARITHMETIC_EXCEPTION;
    }
    result = Math::FloorDiv(x, y);
    return NOERROR;
}

ECode CMath::FloorMod(
    /* [in] */ Integer x,
    /* [in] */ Integer y,
    /* [out] */ Integer& result)
{
    if (0 == y) {
        return E_ARITHMETIC_EXCEPTION;
    }
    result = Math::FloorMod(x, y);
    return NOERROR;
}

ECode CMath::FloorMod(
    /* [in] */ Long x,
    /* [in] */ Long y,
    /* [out] */ Long& result)
{
    if (0 == y) {
        return E_ARITHMETIC_EXCEPTION;
    }
    result = Math::FloorMod(x, y);
    return NOERROR;
}

ECode CMath::GetExponent(
    /* [in] */ Double d,
    /* [out] */ Integer& result)
{
    result = Math::GetExponent(d);
    return NOERROR;
}

ECode CMath::GetExponent(
    /* [in] */ Float f,
    /* [out] */ Integer& result)
{
    result = Math::GetExponent(f);
    return NOERROR;
}

ECode CMath::Hypot(
    /* [in] */ Double a,
    /* [in] */ Double b,
    /* [out] */ Double& result)
{
    result = Math::Hypot(a, b);
    return NOERROR;
}

ECode CMath::IEEEremainder(
    /* [in] */ Double f1,
    /* [in] */ Double f2,
    /* [out] */ Double& result)
{
    result = Math::IEEEremainder(f1, f2);
    return NOERROR;
}

ECode CMath::IsFinite(
    /* [in] */ Double d,
    /* [out] */ Boolean& result)
{
    result = Math::IsFinite(d);
    return NOERROR;
}

ECode CMath::IsInfinite(
    /* [in] */ Double v,
    /* [out] */ Boolean& result)
{
    result = Math::IsInfinite(v);
    return NOERROR;
}

ECode CMath::IsNaN(
    /* [in] */ Double v,
    /* [out] */ Boolean& result)
{
    result = Math::IsNaN(v);
    return NOERROR;
}

ECode CMath::IsNaN(
    /* [in] */ Float v,
    /* [out] */ Boolean& result)
{
    result = Math::IsNaN(v);
    return NOERROR;
}

ECode CMath::Log(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Log(a);
    return NOERROR;
}

ECode CMath::Log10(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Log10(a);
    return NOERROR;
}

ECode CMath::Log1p(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Log1p(a);
    return NOERROR;
}

ECode CMath::Max(
    /* [in] */ Integer a,
    /* [in] */ Integer b,
    /* [out] */ Integer& result)
{
    result = Math::Max(a, b);
    return NOERROR;
}

ECode CMath::Max(
    /* [in] */ Long a,
    /* [in] */ Long b,
    /* [out] */ Long& result)
{
    result = Math::Max(a, b);
    return NOERROR;
}

ECode CMath::Max(
    /* [in] */ Float a,
    /* [in] */ Float b,
    /* [out] */ Float& result)
{
    result = Math::Max(a, b);
    return NOERROR;
}

ECode CMath::Max(
    /* [in] */ Double a,
    /* [in] */ Double b,
    /* [out] */ Double& result)
{
    result = Math::Max(a, b);
    return NOERROR;
}

ECode CMath::Min(
    /* [in] */ Integer a,
    /* [in] */ Integer b,
    /* [out] */ Integer& result)
{
    result = Math::Min(a, b);
    return NOERROR;
}

ECode CMath::Min(
    /* [in] */ Long a,
    /* [in] */ Long b,
    /* [out] */ Long& result)
{
    result = Math::Min(a, b);
    return NOERROR;
}

ECode CMath::Min(
    /* [in] */ Float a,
    /* [in] */ Float b,
    /* [out] */ Float& result)
{
    result = Math::Min(a, b);
    return NOERROR;
}

ECode CMath::Min(
    /* [in] */ Double a,
    /* [in] */ Double b,
    /* [out] */ Double& result)
{
    result = Math::Min(a, b);
    return NOERROR;
}

ECode CMath::NextAfter(
    /* [in] */ Double start,
    /* [in] */ Double direction,
    /* [out] */ Double& result)
{
    result = Math::NextAfter(start, direction);
    return NOERROR;
}

ECode CMath::NextDown(
    /* [in] */ Double d,
    /* [out] */ Double& result)
{
    result = Math::NextDown(d);
    return NOERROR;
}

ECode CMath::NextUp(
    /* [in] */ Double d,
    /* [out] */ Double& result)
{
    result = Math::NextUp(d);
    return NOERROR;
}

ECode CMath::Pow(
    /* [in] */ Double a,
    /* [in] */ Double b,
    /* [out] */ Double& result)
{
    result = Math::Pow(a, b);
    return NOERROR;
}

ECode CMath::Random(
    /* [out] */ Double& result)
{
    result = Math::Random();
    return NOERROR;
}

ECode CMath::Rint(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Rint(a);
    return NOERROR;
}

ECode CMath::Round(
    /* [in] */ Double a,
    /* [out] */ Long& result)
{
    result = Math::Round(a);
    return NOERROR;
}

ECode CMath::Round(
    /* [in] */ Float a,
    /* [out] */ Integer& result)
{
    result = Math::Round(a);
    return NOERROR;
}

ECode CMath::Signum(
    /* [in] */ Float a,
    /* [out] */ Float& result)
{
    result = Math::Signum(a);
    return NOERROR;
}

ECode CMath::Signum(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Signum(a);
    return NOERROR;
}

ECode CMath::Sin(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Sin(a);
    return NOERROR;
}

ECode CMath::Sinh(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Sinh(a);
    return NOERROR;
}

ECode CMath::Sqrt(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Sqrt(a);
    return NOERROR;
}

ECode CMath::Tan(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Tan(a);
    return NOERROR;
}

ECode CMath::Tanh(
    /* [in] */ Double a,
    /* [out] */ Double& result)
{
    result = Math::Tanh(a);
    return NOERROR;
}

ECode CMath::ToDegrees(
    /* [in] */ Double angrad,
    /* [out] */ Double& result)
{
    result = Math::ToDegrees(angrad);
    return NOERROR;
}

ECode CMath::ToRadians(
    /* [in] */ Double angdeg,
    /* [out] */ Double& result)
{
    result = Math::ToRadians(angdeg);
    return NOERROR;
}

ECode CMath::Ulp(
    /* [in] */ Double d,
    /* [out] */ Double& result)
{
    result = Math::Ulp(d);
    return NOERROR;
}

ECode CMath::Ulp(
    /* [in] */ Float f,
    /* [out] */ Float& result)
{
    result = Math::Ulp(f);
    return NOERROR;
}

ECode CMath::NextUp(
    /* [in] */ Float f,
    /* [out] */ Float& result)
{
    result = Math::NextUp(f);
    return NOERROR;
}

ECode CMath::NextDown(
    /* [in] */ Float f,
    /* [out] */ Float& result)
{
    result = Math::NextDown(f);
    return NOERROR;
}

ECode CMath::NextAfter(
    /* [in] */ Float start,
    /* [in] */ Double direction,
    /* [out] */ Float& result)
{
    result = Math::NextAfter(start, direction);
    return NOERROR;
}

ECode CMath::Scalb(
    /* [in] */ Double d,
    /* [in] */ Integer scaleFactor,
    /* [out] */ Double& result)
{
    result = Math::Scalb(d, scaleFactor);
    return NOERROR;
}

ECode CMath::Scalb(
    /* [in] */ Float f,
    /* [in] */ Integer scaleFactor,
    /* [out] */ Float& result)
{
    result = Math::Scalb(f, scaleFactor);
    return NOERROR;
}

}  // namespace core
}  // namespace como
