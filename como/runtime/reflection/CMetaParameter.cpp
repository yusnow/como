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

#include "reflection/CMetaParameter.h"
#include "reflection/CMetaType.h"
#include "reflection/CMetaValue.h"

namespace como {

COMO_INTERFACE_IMPL_LIGHT_1(CMetaParameter, LightRefBase, IMetaParameter)

CMetaParameter::CMetaParameter()
    : mMetadata(nullptr)
    , mOwner(nullptr)
    , mIndex(-1)
    , mIOAttr(IOAttribute::UNKNOWN)
{}

CMetaParameter::CMetaParameter(
    /* [in] */ MetaComponent *mc,
    /* [in] */ IMetaMethod *mmObj,
    /* [in] */ MetaParameter *mp,
    /* [in] */ Integer index)
    : mMetadata(mp)
    , mOwner(mmObj)
    , mName(mp->mName)
    , mIndex(index)
{
    mIOAttr = BuildIOAttribute(mp->mProperties);
    if (-1 == mp->mTypeIndex) {
        // The parameter type is not present in the metadata type table (e.g.
        // parameters of external COMORuntime interfaces). No CMetaType can be
        // built; leave mType null.
        mType = nullptr;
    }
    else {
        mType = new CMetaType(mc, mc->mTypes[mp->mTypeIndex]);
        if ((nullptr == mType) || (nullptr == CMetaType::From(mType)->mName)) {
            Logger::E("CMetaParameter::CMetaParameter", "new CMetaType error");

            // The caller uses mType to determine whether the construct is wrong
            mType = nullptr;
        }
    }
}

ECode CMetaParameter::GetMethod(
    /* [out] */ AutoPtr<IMetaMethod>& method)
{
    method = mOwner;
    return NOERROR;
}

ECode CMetaParameter::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

ECode CMetaParameter::GetIndex(
    /* [out] */ Integer& index)
{
    index = mIndex;
    return NOERROR;
}

ECode CMetaParameter::GetIOAttribute(
    /* [out] */ IOAttribute& attr)
{
    attr = mIOAttr;
    return NOERROR;
}

ECode CMetaParameter::GetType(
    /* [out] */ AutoPtr<IMetaType>& type)
{
    type = mType;
    return NOERROR;
}

ECode CMetaParameter::HasDefaultValue(
    /* [out] */ Boolean& has)
{
    has = (nullptr != mMetadata) &&
          ((mMetadata->mProperties & PARAMETER_VALUE_DEFAULT) != 0);
    return NOERROR;
}

/*
 * The value a parameter falls back on when the caller leaves it out.
 *
 * The contract writes it into the metadata right behind the parameter itself
 * (`[in] Integer id = 0` becomes a MetaValue at ALIGN(parameter + size)), which
 * is the same place MetadataSerializer looks when it relocates the string of
 * one. Nothing exposed it until now, so a caller that can leave an argument out
 * had no way of knowing what to put in its place.
 */
ECode CMetaParameter::GetDefaultValue(
    /* [out] */ AutoPtr<IMetaValue>& value)
{
    value = nullptr;
    if ((nullptr == mMetadata) ||
            (0 == (mMetadata->mProperties & PARAMETER_VALUE_DEFAULT))) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (nullptr == mType) {
        // A parameter whose type the metadata does not carry cannot say what
        // kind of value its default is.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    MetaValue* mv = reinterpret_cast<MetaValue*>(
            ALIGN((uintptr_t)mMetadata + sizeof(MetaParameter)));

    AutoPtr<CMetaValue> built = new CMetaValue();
    if (nullptr == built) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    built->mType = mType;
    TypeKind kind;
    mType->GetTypeKind(kind);
    switch (kind) {
        case TypeKind::Boolean:
            built->mBooleanValue = mv->mBooleanValue;
            break;
        case TypeKind::Char:
        case TypeKind::Byte:
        case TypeKind::Short:
        case TypeKind::Integer:
        case TypeKind::Enum:
            built->mIntegerValue = static_cast<Integer>(mv->mIntegralValue);
            break;
        case TypeKind::Long:
            built->mLongValue = mv->mIntegralValue;
            break;
        case TypeKind::Float:
            built->mFloatValue = static_cast<Float>(mv->mFloatingPointValue);
            break;
        case TypeKind::Double:
            built->mDoubleValue = mv->mFloatingPointValue;
            break;
        case TypeKind::String:
            built->mStringValue = mv->mStringValue;
            break;
        default:
            /**
             * A pointer or an interface default is written as a null value,
             * and that is what a caller should be given: there is no object
             * for the metadata to name.
             */
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    value = built;
    return NOERROR;
}

ECode CMetaParameter::GetTypeKind(
    /* [out] */ TypeKind& kind)
{
    /**
     * A parameter of an interface the runtime itself owns has no type in the
     * metadata, and mType is left null for it: it is what a caller is meant
     * to see and to answer, not something to ask a type of.
     */
    if (nullptr == mType) {
        kind = TypeKind::Unknown;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return mType->GetTypeKind(kind);
}

IOAttribute CMetaParameter::BuildIOAttribute(
    /* [in] */ unsigned char properties)
{
    if (properties & PARAMETER_IN) {
        if (properties & PARAMETER_OUT) {
            return IOAttribute::IN_OUT;
        }
        else {
            return IOAttribute::IN;
        }
    }
    else if (properties & PARAMETER_OUT) {
        if (properties & PARAMETER_CALLEE) {
            return IOAttribute::OUT_CALLEE;
        }
        else {
            return IOAttribute::OUT;
        }
    }
    return IOAttribute::UNKNOWN;
}

} // namespace como
