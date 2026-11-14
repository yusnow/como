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

#include "como/text/FieldPosition.h"

#include <como/util/ElementEquals.h>

namespace como {
namespace text {

COMO_INTERFACE_IMPL_1(FieldPosition, SyncObject, IFieldPosition);

ECode FieldPosition::Constructor(
    /* [in] */ Integer field)
{
    mField = field;
    return NOERROR;
}

ECode FieldPosition::Constructor(
    /* [in] */ IFormatField* attribute)
{
    return Constructor(attribute, -1);
}

ECode FieldPosition::Constructor(
    /* [in] */ IFormatField* attribute,
    /* [in] */ Integer field)
{
    mAttribute = attribute;
    mField = field;
    return NOERROR;
}

ECode FieldPosition::GetFieldAttribute(
    /* [out] */ AutoPtr<IFormatField>& attribute)
{
    attribute = mAttribute;
    return NOERROR;
}

ECode FieldPosition::GetField(
    /* [out] */ Integer& field)
{
    field = mField;
    return NOERROR;
}

ECode FieldPosition::GetBeginIndex(
    /* [out] */ Integer& index)
{
    index = mBeginIndex;
    return NOERROR;
}

ECode FieldPosition::GetEndIndex(
    /* [out] */ Integer& index)
{
    index = mEndIndex;
    return NOERROR;
}

ECode FieldPosition::SetBeginIndex(
    /* [in] */ Integer index)
{
    mBeginIndex = index;
    return NOERROR;
}

ECode FieldPosition::SetEndIndex(
    /* [in] */ Integer index)
{
    mEndIndex = index;
    return NOERROR;
}

ECode FieldPosition::GetFieldDelegate(
    /* [out] */ AutoPtr<IFormatFieldDelegate>& delegate)
{
    delegate = new Delegate(this);
    return NOERROR;
}

ECode FieldPosition::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    if (nullptr == IFieldPosition::Probe(obj)) {
        same = false;
        return NOERROR;
    }

    FieldPosition* other = (FieldPosition*)IFieldPosition::Probe(obj);
    if (nullptr == mAttribute) {
        if (nullptr != other->mAttribute) {
            same = false;
            return NOERROR;
        }
    } else {
        /**
         * What the attribute says about the other one is what this says, and
         * what it refuses is refused here (B247) - java's FieldPosition.equals
         * is attribute.equals(other.attribute) with nothing catching it.
         */
        FAIL_RETURN(como::util::ElementEquals(mAttribute, other->mAttribute, same));
        if (!same) {
            return NOERROR;
        }
    }
    same = (mBeginIndex == other->mBeginIndex) && (mEndIndex == other->mEndIndex) &&
           (mField == other->mField);
    return NOERROR;
}

ECode FieldPosition::GetHashCode(
    /* [out] */ Long& hash)
{
    /**
     * java's hashCode puts three ints together with shifts that wrap, and a
     * negative one among them (a begin index of -1, say) shifts as its two's
     * complement pattern does. A C++ left shift that runs into the sign bit,
     * or of a negative value, is undefined behaviour (B318): the shifts are
     * done on the unsigned value, and the three are put together as an
     * Integer, which keeps the answer java gives.
     */
    hash = (Long)(Integer)(((unsigned int)mField << 24) | ((unsigned int)mBeginIndex << 16)
                           | (unsigned int)mEndIndex);
    return NOERROR;
}

ECode FieldPosition::ToString(
    /* [out] */ String& desc)
{
    /**
     * What the attribute says of itself is what is written here, and what it
     * refuses is refused (B247) - java's FieldPosition.toString is
     * attribute.toString() with nothing catching it.
     */
    String attributeText;
    if (nullptr == mAttribute) {
        attributeText = "null";
    } else {
        AutoPtr<IObject> asObject = IObject::Probe(mAttribute);
        if (nullptr == asObject.Get()) {
            attributeText = Object::ToString(mAttribute);
        } else {
            FAIL_RETURN(asObject->ToString(attributeText));
        }
    }
    desc = String::Format("%s[mField=%d,mAttribute=%s,mBeginIndex=%d,mEndIndex=%d]",
                          Object::GetCoclassName((IFieldPosition*)this).string(), mField,
                          attributeText.string(), mBeginIndex, mEndIndex);
    return NOERROR;
}

Boolean FieldPosition::MatchesField(
    /* [in]*/ IFormatField* attribute)
{
    if (nullptr != mAttribute) {
        return Object::Equals(mAttribute, attribute);
    }
    return false;
}

Boolean FieldPosition::MatchesField(
    /* [in] */ IFormatField* attribute,
    /* [in] */ Integer field)
{
    if (nullptr != mAttribute) {
        return Object::Equals(mAttribute, attribute);
    }
    return field == mField;
}

//---------------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(FieldPosition::Delegate, SyncObject, IFormatFieldDelegate);

ECode FieldPosition::Delegate::Formatted(
    /* [in] */ IFormatField* attr,
    /* [in] */ IInterface* value,
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [in] */ IStringBuffer* buffer)
{
    if (!mEncounteredField && mOwner->MatchesField(attr)) {
        mOwner->SetBeginIndex(start);
        mOwner->SetEndIndex(end);
        mEncounteredField = (start != end);
    }
    return NOERROR;
}

ECode FieldPosition::Delegate::Formatted(
    /* [in] */ Integer field,
    /* [in] */ IFormatField* attr,
    /* [in] */ IInterface* value,
    /* [in] */ Integer start,
    /* [in] */ Integer end,
    /* [in] */ IStringBuffer* buffer)
{
    if (!mEncounteredField && mOwner->MatchesField(attr, field)) {
        mOwner->SetBeginIndex(start);
        mOwner->SetEndIndex(end);
        mEncounteredField = (start != end);
    }
    return NOERROR;
}

}  // namespace text
}  // namespace como
