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

// What a handful of coclasses' own New look like to this bridge. See
// newbound.h for why it is here.

#include "newbound.h"

/**
 * What cdlc writes for a component this bridge did not write: for every
 * coclass, the New of every constructor it has, with the types somebody
 * calling from C++ would have to give it.
 *
 * These are not the headers of the component - an agent arriving at a
 * device has none of those - but the prototypes generated from its
 * metadata, which is what a caller outside it can be given of it. They are
 * generated into this directory at build time, and the New they declare is
 * defined by the generated libcore.cpp compiled alongside this file.
 */
#include "como.core.CBoolean.h"
#include "como.core.CByte.h"
#include "como.core.CChar.h"
#include "como.core.CDouble.h"
#include "como.core.CFloat.h"
#include "como.core.CInteger.h"
#include "como.core.CLong.h"
#include "como.core.CPackage.h"
#include "como.core.CShort.h"
#include "como.core.CString.h"
#include "como.core.CStringBuffer.h"
#include "como.io.CStringReader.h"
#include "como.math.CBigDecimal.h"
#include "como.math.CBigInteger.h"
#include "como.net.CURI.h"
#include "como.text.CParsePosition.h"
#include "como.util.CPropertyPermission.h"
#include "como.util.CStdString.h"

namespace llmdevice {

namespace {

/**
 * What crossed the bridge for one argument, read the same way the
 * argument-list route reads it: a number where the fields divide evenly
 * matters more than anybody's idea of which width it was, and text that is
 * not text is said in the words JSON would have written for it. Anything
 * the caller never gave reads as nothing said, which is zero and empty -
 * the same reading the other route makes of it.
 */
long long WholeOf(
    /* [in] */ const Json* spec)
{
    const Json* value = (nullptr == spec) ? nullptr : spec->Get("value");
    return (nullptr != value) ? (long long)value->number : 0;
}

double RealOf(
    /* [in] */ const Json* spec)
{
    const Json* value = (nullptr == spec) ? nullptr : spec->Get("value");
    return (nullptr != value) ? value->number : 0.0;
}

String TextOf(
    /* [in] */ const Json* spec)
{
    const Json* value = (nullptr == spec) ? nullptr : spec->Get("value");
    if (nullptr == value) {
        return String();
    }
    if (Json::Text == value->kind) {
        return String(value->text.c_str());
    }
    return String(value->Write().c_str());
}

/**
 * New wants the interface whoever is asking will use; nothing here knows
 * which of a coclass's interfaces will be wanted of it later, so the one
 * every object answers to is the one asked for, and asking again for another
 * is the object's own business. This is also what CreateObject asks for,
 * which is why an object made either way stands in the same place hereafter.
 */
template <typename Whole, ECode (*NEW)(Whole, const InterfaceID&,
                                                        IInterface**)>
ECode OneWhole(
    /* [in] */ const Json* const* specs,
    /* [out] */ IInterface** object)
{
    return NEW((Whole)WholeOf(specs[0]), IID_IInterface, object);
}

template <typename Real, ECode (*NEW)(Real, const InterfaceID&,
                                                        IInterface**)>
ECode OneReal(
    /* [in] */ const Json* const* specs,
    /* [out] */ IInterface** object)
{
    return NEW((Real)RealOf(specs[0]), IID_IInterface, object);
}

template <ECode (*NEW)(const String&, const InterfaceID&, IInterface**)>
ECode OneText(
    /* [in] */ const Json* const* specs,
    /* [out] */ IInterface** object)
{
    String text = TextOf(specs[0]);
    return NEW(text, IID_IInterface, object);
}

template <ECode (*NEW)(const String&, Integer, const InterfaceID&,
                                                        IInterface**)>
ECode TextAndWhole(
    /* [in] */ const Json* const* specs,
    /* [out] */ IInterface** object)
{
    String text = TextOf(specs[0]);
    return NEW(text, (Integer)WholeOf(specs[1]), IID_IInterface, object);
}

template <ECode (*NEW)(const String&, const String&, const InterfaceID&,
                                                        IInterface**)>
ECode TwoTexts(
    /* [in] */ const Json* const* specs,
    /* [out] */ IInterface** object)
{
    String first = TextOf(specs[0]);
    String second = TextOf(specs[1]);
    return NEW(first, second, IID_IInterface, object);
}

/**
 * Who is bound, and what each one takes.
 *
 * The shape is written in the numbers the runtime numbers kinds by, and it
 * is compared against what the metadata says before the New is ever called:
 * a coclass whose metadata and whose prototype have come to disagree is not
 * one whose New should be trusted to have been given what it took, so it is
 * left to the metadata's own route, same as a coclass nobody wrote a
 * prototype for.
 */
struct Bound
{
    const char*    name;
    int            shape[5];
    ECode        (*make)(const Json* const* specs, IInterface** object);
};

const Bound BOUND[] = {
    { "CBoolean", { (int)TypeKind::Boolean, 0 },
                        OneWhole<Boolean, core::CBoolean::New> },
    { "CByte", { (int)TypeKind::Byte, 0 },
                        OneWhole<Byte, core::CByte::New> },
    { "CChar", { (int)TypeKind::Char, 0 },
                        OneWhole<Char, core::CChar::New> },
    { "CShort", { (int)TypeKind::Short, 0 },
                        OneWhole<Short, core::CShort::New> },
    { "CInteger", { (int)TypeKind::Integer, 0 },
                        OneWhole<Integer, core::CInteger::New> },
    { "CLong", { (int)TypeKind::Long, 0 },
                        OneWhole<Long, core::CLong::New> },
    { "CFloat", { (int)TypeKind::Float, 0 },
                        OneReal<Float, core::CFloat::New> },
    { "CDouble", { (int)TypeKind::Double, 0 },
                        OneReal<Double, core::CDouble::New> },
    { "CString", { (int)TypeKind::String, 0 },
                        OneText<core::CString::New> },
    { "CStringReader", { (int)TypeKind::String, 0 },
                        OneText<io::CStringReader::New> },
    { "CStdString", { (int)TypeKind::String, 0 },
                        OneText<util::CStdString::New> },
    { "CURI", { (int)TypeKind::String, 0 },
                        OneText<net::CURI::New> },
    { "CPackage", { (int)TypeKind::String, 0 },
                        OneText<core::CPackage::New> },
    { "CParsePosition", { (int)TypeKind::Integer, 0 },
                        OneWhole<Integer, text::CParsePosition::New> },
    { "CPropertyPermission", { (int)TypeKind::String,
                               (int)TypeKind::String, 0 },
                        TwoTexts<util::CPropertyPermission::New> },
    { "CBigInteger", { (int)TypeKind::String, 0 },
                        OneText<math::CBigInteger::New> },
    { "CBigInteger", { (int)TypeKind::String, (int)TypeKind::Integer, 0 },
                        TextAndWhole<math::CBigInteger::New> },
    { "CBigDecimal", { (int)TypeKind::String, 0 },
                        OneText<math::CBigDecimal::New> },
    { "CBigDecimal", { (int)TypeKind::Double, 0 },
                        OneReal<Double, math::CBigDecimal::New> },
    { "CBigDecimal", { (int)TypeKind::Integer, 0 },
                        OneWhole<Integer, math::CBigDecimal::New> },
    { "CBigDecimal", { (int)TypeKind::Long, 0 },
                        OneWhole<Long, math::CBigDecimal::New> },
    { "CStringBuffer", { (int)TypeKind::Integer, 0 },
                        OneWhole<Integer, core::CStringBuffer::New> },
    { "CStringBuffer", { (int)TypeKind::String, 0 },
                        OneText<core::CStringBuffer::New> },
};

const int BOUND_NUMBER = (int)(sizeof(BOUND) / sizeof(BOUND[0]));

int sAsks = 0;

bool ShapeIsWhatWasSaid(
    /* [in] */ const Bound& bound,
    /* [in] */ const std::vector<ParamView>& params,
    /* [in] */ size_t howMany)
{
    if (params.size() < howMany) {
        return false;
    }

    for (size_t i = 0; i < howMany; i++) {
        if (0 == bound.shape[i]) {
            return false;
        }
        if (params[i].kind != bound.shape[i]) {
            return false;
        }
    }

    // The shape ends where the asking does: a New that takes more than the
    // metadata said this one takes is not the same constructor.
    return 0 == bound.shape[howMany];
}

} // namespace

ECode MakeThroughBoundNew(
    /* [in] */ const std::string& coclassName,
    /* [in] */ const std::vector<ParamView>& params,
    /* [in] */ size_t howMany,
    /* [in] */ const std::vector<const Json*>& specs,
    /* [out] */ IInterface** object,
    /* [out] */ bool* asked)
{
    *asked = false;

    for (int i = 0; i < BOUND_NUMBER; i++) {
        if (coclassName != BOUND[i].name) {
            continue;
        }
        if (! ShapeIsWhatWasSaid(BOUND[i], params, howMany)) {
            continue;
        }
        if (specs.size() < howMany) {
            continue;
        }

        sAsks++;
        *asked = true;
        *object = nullptr;
        return BOUND[i].make(specs.data(), object);
    }

    return NOERROR;
}

int BoundConstructorNumber()
{
    return BOUND_NUMBER;
}

int BoundAskNumber()
{
    return sAsks;
}

} // namespace llmdevice
