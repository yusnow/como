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

#include "como/text/NumberFormat.h"
#include "como/text/NumberFormatFactory.h"

namespace como {
namespace text {

ECode NumberFormatFactory::GetAvailableLocales(
    /* [out, callee] */ Array<ILocale*>** locales)
{
    VALIDATE_NOT_NULL(locales);

    *locales = new Array<ILocale*>(NumberFormat::AvailableLocales());
    return NOERROR;
}

ECode NumberFormatFactory::GetCurrencyInstance(
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewCurrencyInstance(instance);
}

ECode NumberFormatFactory::GetCurrencyInstance(
    /* [in] */ ILocale* locale,
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewCurrencyInstance(locale, instance);
}

ECode NumberFormatFactory::GetInstance(
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewInstance(instance);
}

ECode NumberFormatFactory::GetInstance(
    /* [in] */ ILocale* locale,
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewInstance(locale, instance);
}

ECode NumberFormatFactory::GetIntegerInstance(
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewIntegerInstance(instance);
}

ECode NumberFormatFactory::GetIntegerInstance(
    /* [in] */ ILocale* locale,
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewIntegerInstance(locale, instance);
}

ECode NumberFormatFactory::GetNumberInstance(
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewNumberInstance(instance);
}

ECode NumberFormatFactory::GetNumberInstance(
    /* [in] */ ILocale* locale,
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewNumberInstance(locale, instance);
}

ECode NumberFormatFactory::GetPercentInstance(
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewPercentInstance(instance);
}

ECode NumberFormatFactory::GetPercentInstance(
    /* [in] */ ILocale* locale,
    /* [out] */ AutoPtr<INumberFormat>& instance)
{
    return NumberFormat::NewPercentInstance(locale, instance);
}

}  // namespace text
}  // namespace como
