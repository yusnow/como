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

#ifndef COMO_CORE_CMATH_H_
#define COMO_CORE_CMATH_H_

#include "como.core.IMath.h"
#include "como.core.MathStatic.Class.h"
#include "_como_core_CMath.h"
#include <comoobj.h>

namespace como {
namespace core {

/* The static members of java.lang.Math: the coclass serves this Class
 * interface alongside IMath, which is left with the two constants. */
Coclass(CMath), public Object, public IMath, public MathStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Abs(
        /* [in] */ Integer a,
        /* [out] */ Integer& result) override;

    ECode Abs(
        /* [in] */ Long a,
        /* [out] */ Long& result) override;

    ECode Abs(
        /* [in] */ Float a,
        /* [out] */ Float& result) override;

    ECode Abs(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Acos(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Asin(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Atan(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Atan2(
        /* [in] */ Double y,
        /* [in] */ Double x,
        /* [out] */ Double& result) override;

    ECode Cbrt(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Ceil(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode CopySign(
        /* [in] */ Double magnitude,
        /* [in] */ Double sign,
        /* [out] */ Double& result) override;

    ECode CopySign(
        /* [in] */ Float magnitude,
        /* [in] */ Float sign,
        /* [out] */ Float& result) override;

    ECode Cos(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Cosh(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Exp(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Expm1(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Floor(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode FloorDiv(
        /* [in] */ Integer x,
        /* [in] */ Integer y,
        /* [out] */ Integer& result) override;

    ECode FloorDiv(
        /* [in] */ Long x,
        /* [in] */ Long y,
        /* [out] */ Long& result) override;

    ECode FloorMod(
        /* [in] */ Integer x,
        /* [in] */ Integer y,
        /* [out] */ Integer& result) override;

    ECode FloorMod(
        /* [in] */ Long x,
        /* [in] */ Long y,
        /* [out] */ Long& result) override;

    ECode GetExponent(
        /* [in] */ Double d,
        /* [out] */ Integer& result) override;

    ECode GetExponent(
        /* [in] */ Float f,
        /* [out] */ Integer& result) override;

    ECode Hypot(
        /* [in] */ Double a,
        /* [in] */ Double b,
        /* [out] */ Double& result) override;

    ECode IEEEremainder(
        /* [in] */ Double f1,
        /* [in] */ Double f2,
        /* [out] */ Double& result) override;

    ECode IsFinite(
        /* [in] */ Double d,
        /* [out] */ Boolean& result) override;

    ECode IsInfinite(
        /* [in] */ Double v,
        /* [out] */ Boolean& result) override;

    ECode IsNaN(
        /* [in] */ Double v,
        /* [out] */ Boolean& result) override;

    ECode IsNaN(
        /* [in] */ Float v,
        /* [out] */ Boolean& result) override;

    ECode Log(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Log10(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Log1p(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Max(
        /* [in] */ Integer a,
        /* [in] */ Integer b,
        /* [out] */ Integer& result) override;

    ECode Max(
        /* [in] */ Long a,
        /* [in] */ Long b,
        /* [out] */ Long& result) override;

    ECode Max(
        /* [in] */ Float a,
        /* [in] */ Float b,
        /* [out] */ Float& result) override;

    ECode Max(
        /* [in] */ Double a,
        /* [in] */ Double b,
        /* [out] */ Double& result) override;

    ECode Min(
        /* [in] */ Integer a,
        /* [in] */ Integer b,
        /* [out] */ Integer& result) override;

    ECode Min(
        /* [in] */ Long a,
        /* [in] */ Long b,
        /* [out] */ Long& result) override;

    ECode Min(
        /* [in] */ Float a,
        /* [in] */ Float b,
        /* [out] */ Float& result) override;

    ECode Min(
        /* [in] */ Double a,
        /* [in] */ Double b,
        /* [out] */ Double& result) override;

    ECode NextAfter(
        /* [in] */ Double start,
        /* [in] */ Double direction,
        /* [out] */ Double& result) override;

    ECode NextDown(
        /* [in] */ Double d,
        /* [out] */ Double& result) override;

    ECode NextUp(
        /* [in] */ Double d,
        /* [out] */ Double& result) override;

    ECode Pow(
        /* [in] */ Double a,
        /* [in] */ Double b,
        /* [out] */ Double& result) override;

    ECode Random(
        /* [out] */ Double& result) override;

    ECode Rint(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Round(
        /* [in] */ Double a,
        /* [out] */ Long& result) override;

    ECode Round(
        /* [in] */ Float a,
        /* [out] */ Integer& result) override;

    ECode Signum(
        /* [in] */ Float a,
        /* [out] */ Float& result) override;

    ECode Signum(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Sin(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Sinh(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Sqrt(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Tan(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode Tanh(
        /* [in] */ Double a,
        /* [out] */ Double& result) override;

    ECode ToDegrees(
        /* [in] */ Double angrad,
        /* [out] */ Double& result) override;

    ECode ToRadians(
        /* [in] */ Double angdeg,
        /* [out] */ Double& result) override;

    ECode Ulp(
        /* [in] */ Double d,
        /* [out] */ Double& result) override;

    ECode Ulp(
        /* [in] */ Float f,
        /* [out] */ Float& result) override;

    ECode NextUp(
        /* [in] */ Float f,
        /* [out] */ Float& result) override;

    ECode NextDown(
        /* [in] */ Float f,
        /* [out] */ Float& result) override;

    ECode NextAfter(
        /* [in] */ Float start,
        /* [in] */ Double direction,
        /* [out] */ Float& result) override;

    ECode Scalb(
        /* [in] */ Double d,
        /* [in] */ Integer scaleFactor,
        /* [out] */ Double& result) override;

    ECode Scalb(
        /* [in] */ Float f,
        /* [in] */ Integer scaleFactor,
        /* [out] */ Float& result) override;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CMATH_H_
