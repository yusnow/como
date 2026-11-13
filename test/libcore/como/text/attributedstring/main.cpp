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

#include "como/core/CoreUtils.h"
#include "como/core/SyncObject.h"
#include "como/text/AttributedCharacterIteratorAttributeFactory.h"
#include "como.core.CStringBuffer.h"
#include "como.core.ICloneable.h"
#include "como.core.IStringBuffer.h"
#include "como.core.ICharSequence.h"
#include "como.text.CAttributedString.h"
#include "como.text.IAttributedString.h"
#include "como.text.IAttributedCharacterIterator.h"
#include "como.text.ICharacterIterator.h"
#include "como.util.IMap.h"
#include "como.util.CHashtable.h"
#include "como.util.ISet.h"
#include <comosp.h>
#include <como/util/AbstractList.h>
#include <gtest/gtest.h>

using namespace como;
using como::util::IID_IList;
using como::core::IID_IIterable;
using namespace como::util;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::CStringBuffer;
using como::core::IID_ICloneable;
using como::core::IID_IStringBuffer;
using como::core::ICloneable;
using como::core::IID_ICharSequence;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IStringBuffer;
using como::core::SyncObject;
using como::text::AttributedCharacterIteratorAttributeFactory;
using como::text::CAttributedString;
using como::text::IAttributedCharacterIterator;
using como::text::IAttributedString;
using como::text::ICharacterIterator;
using como::text::IID_IAttributedCharacterIterator;
using como::text::IID_IAttributedString;
using como::text::IID_ICharacterIterator;
using como::util::IMap;
using como::util::CHashtable;
using como::util::IID_IMap;
using como::util::ISet;

class TestAttributedCharacterIterator
    : public SyncObject
    , public IAttributedCharacterIterator
    , public ICharacterIterator
    , public ICloneable
{
public:
    COMO_INTERFACE_DECL();

    ECode GetAllAttributeKeys(
        /* [out] */ AutoPtr<ISet>& keys) override;

    ECode GetAttribute(
        /* [in] */ IAttributedCharacterIterator::IAttribute* attribute,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode GetAttributes(
        /* [out] */ AutoPtr<IMap>& attributes) override;

    ECode GetRunLimit(
        /* [out] */ Integer& index) override;

    ECode GetRunLimit(
        /* [in] */ IAttributedCharacterIterator::IAttribute* attribute,
        /* [out] */ Integer& index) override;

    ECode GetRunLimit(
        /* [in] */ ISet* attributes,
        /* [out] */ Integer& index) override;

    ECode GetRunStart(
        /* [out] */ Integer& index) override;

    ECode GetRunStart(
        /* [in] */ IAttributedCharacterIterator::IAttribute* attribute,
        /* [out] */ Integer& index) override;

    ECode GetRunStart(
        /* [in] */ ISet* attributes,
        /* [out] */ Integer& index) override;

    ECode Clone(
        /* [in] */ const InterfaceID& iid,
        /* [out] */ IInterface** obj) override;

    ECode Current(
        /* [out] */ Char& currChar) override;

    ECode First(
        /* [out] */ Char& firstChar) override;

    ECode GetBeginIndex(
        /* [out] */ Integer& beginIndex) override;

    ECode GetEndIndex(
        /* [out] */ Integer& endIndex) override;

    ECode GetIndex(
        /* [out] */ Integer& currIndex) override;

    ECode Last(
        /* [out] */ Char& lastChar) override;

    ECode Next(
        /* [out] */ Char& nextChar) override;

    ECode Previous(
        /* [out] */ Char& prevChar) override;

    ECode SetIndex(
        /* [in] */ Integer position,
        /* [out] */ Char* currChar = nullptr) override;
};

COMO_INTERFACE_IMPL_3(TestAttributedCharacterIterator, SyncObject, IAttributedCharacterIterator, ICharacterIterator, ICloneable);

ECode TestAttributedCharacterIterator::GetAllAttributeKeys(
    /* [out] */ AutoPtr<ISet>& keys)
{
    keys = nullptr;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetAttribute(
    /* [in] */ IAttributedCharacterIterator::IAttribute* attribute,
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = nullptr;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetAttributes(
    /* [out] */ AutoPtr<IMap>& attributes)
{
    attributes = nullptr;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetRunLimit(
    /* [out] */ Integer& index)
{
    index = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetRunLimit(
    /* [in] */ IAttributedCharacterIterator::IAttribute* attribute,
    /* [out] */ Integer& index)
{
    index = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetRunLimit(
    /* [in] */ ISet* attributes,
    /* [out] */ Integer& index)
{
    index = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetRunStart(
    /* [out] */ Integer& index)
{
    index = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetRunStart(
    /* [in] */ IAttributedCharacterIterator::IAttribute* attribute,
    /* [out] */ Integer& index)
{
    index = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetRunStart(
    /* [in] */ ISet* attributes,
    /* [out] */ Integer& index)
{
    index = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::Clone(
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** obj)
{
    VALIDATE_NOT_NULL(obj);

    *obj = nullptr;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::Current(
    /* [out] */ Char& currChar)
{
    currChar = U'a';
    return NOERROR;
}

ECode TestAttributedCharacterIterator::First(
    /* [out] */ Char& firstChar)
{
    firstChar = U'a';
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetBeginIndex(
    /* [out] */ Integer& beginIndex)
{
    beginIndex = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetEndIndex(
    /* [out] */ Integer& endIndex)
{
    endIndex = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::GetIndex(
    /* [out] */ Integer& currIndex)
{
    currIndex = 0;
    return NOERROR;
}

ECode TestAttributedCharacterIterator::Last(
    /* [out] */ Char& lastChar)
{
    lastChar = U'a';
    return NOERROR;
}

ECode TestAttributedCharacterIterator::Next(
    /* [out] */ Char& nextChar)
{
    nextChar = U'a';
    return NOERROR;
}

ECode TestAttributedCharacterIterator::Previous(
    /* [out] */ Char& prevChar)
{
    prevChar = U'a';
    return NOERROR;
}

ECode TestAttributedCharacterIterator::SetIndex(
    /* [in] */ Integer position,
    /* [out] */ Char* currChar)
{
    if (currChar != nullptr) {
        *currChar = U'a';
    }
    return NOERROR;
}

TEST(AttributedStringTest, TestConstructorWithString)
{
    String test("Test string");
    AutoPtr<IAttributedString> as;
    CAttributedString::New(test, IID_IAttributedString, (IInterface**)&as);
    AutoPtr<IAttributedCharacterIterator> it;
    as->GetIterator(it);
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
    AutoPtr<IStringBuffer> buf;
    CStringBuffer::New(IID_IStringBuffer, (IInterface**)&buf);
    Char ch;
    cit->First(ch);
    buf->Append(ch);
    while (cit->Next(ch), ch != ICharacterIterator::DONE) {
        buf->Append(ch);
    }
    String bufStr;
    buf->ToString(bufStr);
    EXPECT_STREQ(test.string(), bufStr.string());
}

TEST(AttributedStringTest, TestConstructorWithIAttributedCharacterIterator)
{
    AutoPtr<IAttributedString> as;
    CAttributedString::New(new TestAttributedCharacterIterator(), IID_IAttributedString, (IInterface**)&as);
    EXPECT_TRUE(as != nullptr);
}

TEST(AttributedStringTest, TestConstructorWithIAttributedCharacterIteratorII)
{
    AutoPtr<IAttributedString> as;
    CAttributedString::New(new TestAttributedCharacterIterator(), 0, 0, IID_IAttributedString, (IInterface**)&as);
    EXPECT_TRUE(as != nullptr);
}

TEST(AttributedStringTest, TestAddAttributeWithIAttributedCharacterIteratorIInterfaceII)
{
    AutoPtr<IAttributedCharacterIterator::IAttribute> language;
    AttributedCharacterIteratorAttributeFactory::GetLANGUAGE(&language);
    AutoPtr<IAttributedString> as;
    CAttributedString::New(String("test"), IID_IAttributedString, (IInterface**)&as);
    as->AddAttribute(language, CoreUtils::Box(String("a")), 2, 3);
    AutoPtr<IAttributedCharacterIterator> it;
    as->GetIterator(it);
    Integer limit;
    it->GetRunLimit(language, limit);
    EXPECT_EQ(limit, 2);

    as = nullptr;
    CAttributedString::New(String("test"), IID_IAttributedString, (IInterface**)&as);
    as->AddAttribute(language, nullptr, 2, 3);
    as->GetIterator(it);
    it->GetRunLimit(language, limit);
    EXPECT_EQ(limit, 4);

    as = nullptr;
    CAttributedString::New(String("test"), IID_IAttributedString, (IInterface**)&as);
    ECode ec = as->AddAttribute(language, nullptr, -1, 3);
    EXPECT_TRUE(ec != NOERROR);
}

static AutoPtr<IAttributedCharacterIterator::IAttribute> AttributeOf(
    /* [in] */ Integer index)
{
    AutoPtr<IAttributedCharacterIterator::IAttribute> attr;
    switch (index) {
        case 0:
            AttributedCharacterIteratorAttributeFactory::GetLANGUAGE(&attr);
            break;
        case 1:
            AttributedCharacterIteratorAttributeFactory::GetREADING(&attr);
            break;
        default:
            AttributedCharacterIteratorAttributeFactory::GetINPUT_METHOD_SEGMENT(&attr);
            break;
    }
    return attr;
}

static AutoPtr<IInterface> BoxValue(
    /* [in] */ Integer id)
{
    return id == 0 ? nullptr : CoreUtils::Box(String::Format("v%d", id));
}

struct AttrRange {
    Integer attr;
    Integer begin;
    Integer end;
    Integer value;
};

struct RunCase {
    const char* text;
    Integer subBegin;
    Integer subEnd;
    Integer rangeCount;
    AttrRange ranges[3];
    const Integer* expected;
    Integer keys;
};

static const Integer kRunExpect0[] = {
    0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect1[] = {
    0, 4, 0, 4, 1, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 1, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 1, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 1, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 0, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 0, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 0, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 0, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect2[] = {
    0, 4, 0, 4, 0, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 0, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 0, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 0, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 1, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 1, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 1, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 1, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect3[] = {
    0, 2, 0, 2, 0, 0, 8, 0, 0, 8, 0, 0, 2, 0, 2, 0, 0, 8, 0, 0, 8, 0, 2, 6, 2, 6, 1, 0, 8, 0, 0, 8, 0, 2, 6, 2, 6, 1, 0, 8, 0, 0, 8, 0, 2, 6, 2, 6, 1, 0, 8, 0, 0, 8, 0, 2, 6, 2, 6, 1, 0, 8, 0, 0, 8, 0, 6, 8, 6, 8, 0, 0, 8, 0, 0, 8, 0, 6, 8, 6, 8, 0, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect4[] = {
    0, 2, 0, 2, 0, 0, 8, 0, 0, 8, 0, 0, 2, 0, 2, 0, 0, 8, 0, 0, 8, 0, 2, 3, 2, 3, 1, 0, 8, 0, 0, 8, 0, 3, 8, 3, 8, 0, 0, 8, 0, 0, 8, 0, 3, 8, 3, 8, 0, 0, 8, 0, 0, 8, 0, 3, 8, 3, 8, 0, 0, 8, 0, 0, 8, 0, 3, 8, 3, 8, 0, 0, 8, 0, 0, 8, 0, 3, 8, 3, 8, 0, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect5[] = {
    0, 7, 0, 7, 0, 0, 8, 0, 0, 8, 0, 0, 7, 0, 7, 0, 0, 8, 0, 0, 8, 0, 0, 7, 0, 7, 0, 0, 8, 0, 0, 8, 0, 0, 7, 0, 7, 0, 0, 8, 0, 0, 8, 0, 0, 7, 0, 7, 0, 0, 8, 0, 0, 8, 0, 0, 7, 0, 7, 0, 0, 8, 0, 0, 8, 0, 0, 7, 0, 7, 0, 0, 8, 0, 0, 8, 0, 7, 8, 7, 8, 1, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect6[] = {
    0, 1, 0, 1, 1, 0, 8, 0, 0, 8, 0, 1, 8, 1, 8, 0, 0, 8, 0, 0, 8, 0, 1, 8, 1, 8, 0, 0, 8, 0, 0, 8, 0, 1, 8, 1, 8, 0, 0, 8, 0, 0, 8, 0, 1, 8, 1, 8, 0, 0, 8, 0, 0, 8, 0, 1, 8, 1, 8, 0, 0, 8, 0, 0, 8, 0, 1, 8, 1, 8, 0, 0, 8, 0, 0, 8, 0, 1, 8, 1, 8, 0, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect7[] = {
    0, 1, 0, 1, 0, 0, 8, 0, 0, 8, 0, 1, 7, 1, 7, 1, 0, 8, 0, 0, 8, 0, 1, 7, 1, 7, 1, 0, 8, 0, 0, 8, 0, 1, 7, 1, 7, 1, 0, 8, 0, 0, 8, 0, 1, 7, 1, 7, 1, 0, 8, 0, 0, 8, 0, 1, 7, 1, 7, 1, 0, 8, 0, 0, 8, 0, 1, 7, 1, 7, 1, 0, 8, 0, 0, 8, 0, 7, 8, 7, 8, 0, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect8[] = {
    0, 4, 0, 4, 2, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 2, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 2, 0, 8, 0, 0, 8, 0, 0, 4, 0, 4, 2, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 1, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 1, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 1, 0, 8, 0, 0, 8, 0, 4, 8, 4, 8, 1, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect9[] = {
    0, 2, 0, 2, 1, 0, 8, 0, 0, 8, 0, 0, 2, 0, 2, 1, 0, 8, 0, 0, 8, 0, 2, 6, 2, 6, 2, 0, 8, 0, 0, 8, 0, 2, 6, 2, 6, 2, 0, 8, 0, 0, 8, 0, 2, 6, 2, 6, 2, 0, 8, 0, 0, 8, 0, 2, 6, 2, 6, 2, 0, 8, 0, 0, 8, 0, 6, 8, 6, 8, 1, 0, 8, 0, 0, 8, 0, 6, 8, 6, 8, 1, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect10[] = {
    0, 6, 0, 6, 1, 0, 8, 0, 0, 8, 0, 0, 6, 0, 6, 1, 0, 8, 0, 0, 8, 0, 0, 6, 0, 6, 1, 0, 8, 0, 0, 8, 0, 0, 6, 0, 6, 1, 0, 8, 0, 0, 8, 0, 0, 6, 0, 6, 1, 0, 8, 0, 0, 8, 0, 0, 6, 0, 6, 1, 0, 8, 0, 0, 8, 0, 6, 8, 6, 8, 2, 0, 8, 0, 0, 8, 0, 6, 8, 6, 8, 2, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect11[] = {
    0, 1, 0, 1, 1, 0, 8, 0, 0, 8, 0, 1, 2, 1, 2, 2, 0, 8, 0, 0, 8, 0, 2, 8, 2, 8, 1, 0, 8, 0, 0, 8, 0, 2, 8, 2, 8, 1, 0, 8, 0, 0, 8, 0, 2, 8, 2, 8, 1, 0, 8, 0, 0, 8, 0, 2, 8, 2, 8, 1, 0, 8, 0, 0, 8, 0, 2, 8, 2, 8, 1, 0, 8, 0, 0, 8, 0, 2, 8, 2, 8, 1, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect12[] = {
    0, 3, 0, 3, 1, 0, 5, 0, 0, 8, 0, 0, 3, 0, 3, 1, 0, 5, 0, 0, 8, 0, 0, 3, 0, 3, 1, 0, 5, 0, 0, 8, 0, 3, 5, 3, 8, 0, 0, 5, 0, 0, 8, 0, 3, 5, 3, 8, 0, 0, 5, 0, 0, 8, 0, 5, 8, 3, 8, 0, 5, 8, 2, 0, 8, 0, 5, 8, 3, 8, 0, 5, 8, 2, 0, 8, 0, 5, 8, 3, 8, 0, 5, 8, 2, 0, 8, 0
};

static const Integer kRunExpect13[] = {
    0, 2, 0, 5, 1, 0, 2, 0, 0, 8, 0, 0, 2, 0, 5, 1, 0, 2, 0, 0, 8, 0, 2, 5, 0, 5, 1, 2, 6, 2, 0, 8, 0, 2, 5, 0, 5, 1, 2, 6, 2, 0, 8, 0, 2, 5, 0, 5, 1, 2, 6, 2, 0, 8, 0, 5, 6, 5, 8, 0, 2, 6, 2, 0, 8, 0, 6, 8, 5, 8, 0, 6, 8, 0, 0, 8, 0, 6, 8, 5, 8, 0, 6, 8, 0, 0, 8, 0
};

static const Integer kRunExpect14[] = {
    0, 1, 0, 1, 0, 0, 3, 0, 0, 8, 0, 1, 2, 1, 2, 1, 0, 3, 0, 0, 8, 0, 2, 3, 2, 8, 0, 0, 3, 0, 0, 8, 0, 3, 4, 2, 8, 0, 3, 4, 2, 0, 8, 0, 4, 8, 2, 8, 0, 4, 8, 0, 0, 8, 0, 4, 8, 2, 8, 0, 4, 8, 0, 0, 8, 0, 4, 8, 2, 8, 0, 4, 8, 0, 0, 8, 0, 4, 8, 2, 8, 0, 4, 8, 0, 0, 8, 0
};

static const Integer kRunExpect15[] = {
    0, 8, 0, 8, 1, 0, 8, 2, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 2, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 2, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 2, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 2, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 2, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 2, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 2, 0, 8, 0
};

static const Integer kRunExpect16[] = {
    0, 2, 0, 2, 0, 0, 2, 0, 0, 8, 0, 0, 2, 0, 2, 0, 0, 2, 0, 0, 8, 0, 2, 6, 2, 6, 1, 2, 6, 2, 0, 8, 0, 2, 6, 2, 6, 1, 2, 6, 2, 0, 8, 0, 2, 6, 2, 6, 1, 2, 6, 2, 0, 8, 0, 2, 6, 2, 6, 1, 2, 6, 2, 0, 8, 0, 6, 8, 6, 8, 0, 6, 8, 0, 0, 8, 0, 6, 8, 6, 8, 0, 6, 8, 0, 0, 8, 0
};

static const Integer kRunExpect17[] = {
    0, 1, 0, 1, 1, 0, 7, 0, 0, 8, 0, 1, 7, 1, 8, 0, 0, 7, 0, 0, 8, 0, 1, 7, 1, 8, 0, 0, 7, 0, 0, 8, 0, 1, 7, 1, 8, 0, 0, 7, 0, 0, 8, 0, 1, 7, 1, 8, 0, 0, 7, 0, 0, 8, 0, 1, 7, 1, 8, 0, 0, 7, 0, 0, 8, 0, 1, 7, 1, 8, 0, 0, 7, 0, 0, 8, 0, 7, 8, 1, 8, 0, 7, 8, 2, 0, 8, 0
};

static const Integer kRunExpect18[] = {
    0, 2, 0, 2, 1, 0, 3, 0, 0, 6, 0, 0, 2, 0, 2, 1, 0, 3, 0, 0, 6, 0, 2, 3, 2, 8, 0, 0, 3, 0, 0, 6, 0, 3, 5, 2, 8, 0, 3, 5, 2, 0, 6, 0, 3, 5, 2, 8, 0, 3, 5, 2, 0, 6, 0, 5, 6, 2, 8, 0, 5, 8, 0, 0, 6, 0, 6, 8, 2, 8, 0, 5, 8, 0, 6, 8, 3, 6, 8, 2, 8, 0, 5, 8, 0, 6, 8, 3
};

static const Integer kRunExpect19[] = {
    0, 1, 0, 8, 1, 0, 1, 0, 0, 2, 0, 1, 2, 0, 8, 1, 1, 4, 2, 0, 2, 0, 2, 4, 0, 8, 1, 1, 4, 2, 2, 6, 3, 2, 4, 0, 8, 1, 1, 4, 2, 2, 6, 3, 4, 6, 0, 8, 1, 4, 8, 0, 2, 6, 3, 4, 6, 0, 8, 1, 4, 8, 0, 2, 6, 3, 6, 8, 0, 8, 1, 4, 8, 0, 6, 8, 0, 6, 8, 0, 8, 1, 4, 8, 0, 6, 8, 0
};

static const Integer kRunExpect20[] = {
    0, 2, 0, 2, 0, 0, 4, 0, 0, 6, 0, 0, 2, 0, 2, 0, 0, 4, 0, 0, 6, 0, 2, 3, 2, 3, 1, 0, 4, 0, 0, 6, 0, 3, 4, 3, 8, 0, 0, 4, 0, 0, 6, 0, 4, 5, 3, 8, 0, 4, 5, 2, 0, 6, 0, 5, 6, 3, 8, 0, 5, 8, 0, 0, 6, 0, 6, 7, 3, 8, 0, 5, 8, 0, 6, 7, 3, 7, 8, 3, 8, 0, 5, 8, 0, 7, 8, 0
};

static const Integer kRunExpect21[] = {
    2, 6, 2, 6, 1, 2, 6, 0, 2, 6, 0, 2, 6, 2, 6, 1, 2, 6, 0, 2, 6, 0, 2, 6, 2, 6, 1, 2, 6, 0, 2, 6, 0, 2, 6, 2, 6, 1, 2, 6, 0, 2, 6, 0
};

static const Integer kRunExpect22[] = {
    2, 3, 2, 5, 1, 2, 3, 0, 2, 6, 0, 3, 5, 2, 5, 1, 3, 6, 2, 2, 6, 0, 3, 5, 2, 5, 1, 3, 6, 2, 2, 6, 0, 5, 6, 5, 6, 0, 3, 6, 2, 2, 6, 0
};

static const Integer kRunExpect23[] = {
    2, 4, 2, 6, 0, 2, 4, 0, 2, 6, 0, 2, 4, 2, 6, 0, 2, 4, 0, 2, 6, 0, 4, 6, 2, 6, 0, 4, 6, 2, 2, 6, 0, 4, 6, 2, 6, 0, 4, 6, 2, 2, 6, 0
};

static const Integer kRunExpect24[] = {
    0, 4, 0, 4, 1, 0, 4, 0, 0, 4, 0, 0, 4, 0, 4, 1, 0, 4, 0, 0, 4, 0, 0, 4, 0, 4, 1, 0, 4, 0, 0, 4, 0, 0, 4, 0, 4, 1, 0, 4, 0, 0, 4, 0
};

static const Integer kRunExpect25[] = {
    0, 1, 0, 1, 0, 0, 3, 0, 0, 4, 0, 1, 3, 1, 4, 1, 0, 3, 0, 0, 4, 0, 1, 3, 1, 4, 1, 0, 3, 0, 0, 4, 0, 3, 4, 1, 4, 1, 3, 4, 2, 0, 4, 0
};

static const Integer kRunExpect26[] = {
    0, 2, 0, 2, 1, 0, 4, 0, 0, 4, 0, 0, 2, 0, 2, 1, 0, 4, 0, 0, 4, 0, 2, 4, 2, 4, 0, 0, 4, 0, 0, 4, 0, 2, 4, 2, 4, 0, 0, 4, 0, 0, 4, 0
};

static const Integer kRunExpect27[] = {
    4, 8, 4, 8, 1, 4, 8, 0, 4, 8, 0, 4, 8, 4, 8, 1, 4, 8, 0, 4, 8, 0, 4, 8, 4, 8, 1, 4, 8, 0, 4, 8, 0, 4, 8, 4, 8, 1, 4, 8, 0, 4, 8, 0
};

static const Integer kRunExpect28[] = {
    4, 5, 4, 5, 1, 4, 7, 2, 4, 8, 0, 5, 7, 5, 8, 0, 4, 7, 2, 4, 8, 0, 5, 7, 5, 8, 0, 4, 7, 2, 4, 8, 0, 7, 8, 5, 8, 0, 7, 8, 0, 4, 8, 0
};

static const Integer kRunExpect29[] = {
    4, 6, 4, 8, 0, 4, 6, 2, 4, 7, 0, 4, 6, 4, 8, 0, 4, 6, 2, 4, 7, 0, 6, 7, 4, 8, 0, 6, 8, 0, 4, 7, 0, 7, 8, 4, 8, 0, 6, 8, 0, 7, 8, 3
};

static const Integer kRunExpect30[] = {
    
};

static const Integer kRunExpect31[] = {
    
};

static const Integer kRunExpect32[] = {
    
};

static const Integer kRunExpect33[] = {
    0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0, 0, 8, 0, 8, 1, 0, 8, 0, 0, 8, 0
};

static const Integer kRunExpect34[] = {
    0, 1, 0, 1, 0, 0, 3, 0, 0, 8, 0, 1, 3, 1, 5, 1, 0, 3, 0, 0, 8, 0, 1, 3, 1, 5, 1, 0, 3, 0, 0, 8, 0, 3, 5, 1, 5, 1, 3, 7, 2, 0, 8, 0, 3, 5, 1, 5, 1, 3, 7, 2, 0, 8, 0, 5, 7, 5, 8, 0, 3, 7, 2, 0, 8, 0, 5, 7, 5, 8, 0, 3, 7, 2, 0, 8, 0, 7, 8, 5, 8, 0, 7, 8, 0, 0, 8, 0
};

static const Integer kRunExpect35[] = {
    0, 2, 0, 2, 1, 0, 4, 0, 0, 7, 0, 0, 2, 0, 2, 1, 0, 4, 0, 0, 7, 0, 2, 4, 2, 8, 0, 0, 4, 0, 0, 7, 0, 2, 4, 2, 8, 0, 0, 4, 0, 0, 7, 0, 4, 6, 2, 8, 0, 4, 6, 2, 0, 7, 0, 4, 6, 2, 8, 0, 4, 6, 2, 0, 7, 0, 6, 7, 2, 8, 0, 6, 8, 0, 0, 7, 0, 7, 8, 2, 8, 0, 6, 8, 0, 7, 8, 3
};

static const Integer kRunExpect36[] = {
    5, 7, 5, 7, 1, 5, 7, 0, 5, 7, 0, 5, 7, 5, 7, 1, 5, 7, 0, 5, 7, 0
};

static const Integer kRunExpect37[] = {
    5, 7, 5, 7, 0, 5, 7, 2, 5, 7, 0, 5, 7, 5, 7, 0, 5, 7, 2, 5, 7, 0
};

static const Integer kRunExpect38[] = {
    5, 6, 5, 7, 0, 5, 6, 2, 5, 7, 0, 6, 7, 5, 7, 0, 6, 7, 0, 5, 7, 0
};

static const Integer kRunExpect39[] = {
    0, 2, 0, 2, 1, 0, 2, 0, 0, 2, 0, 0, 2, 0, 2, 1, 0, 2, 0, 0, 2, 0
};

static const Integer kRunExpect40[] = {
    0, 1, 0, 1, 1, 0, 1, 0, 0, 2, 0, 1, 2, 1, 2, 0, 1, 2, 2, 0, 2, 0
};

static const Integer kRunExpect41[] = {
    0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0
};

static const Integer kRunExpect42[] = {
    0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0
};

static const Integer kRunExpect43[] = {
    0, 3, 0, 12, 1, 0, 3, 0, 0, 5, 0, 0, 3, 0, 12, 1, 0, 3, 0, 0, 5, 0, 0, 3, 0, 12, 1, 0, 3, 0, 0, 5, 0, 3, 5, 0, 12, 1, 3, 9, 2, 0, 5, 0, 3, 5, 0, 12, 1, 3, 9, 2, 0, 5, 0, 5, 6, 0, 12, 1, 3, 9, 2, 5, 6, 3, 6, 9, 0, 12, 1, 3, 9, 2, 6, 12, 0, 6, 9, 0, 12, 1, 3, 9, 2, 6, 12, 0, 6, 9, 0, 12, 1, 3, 9, 2, 6, 12, 0, 9, 12, 0, 12, 1, 9, 12, 0, 6, 12, 0, 9, 12, 0, 12, 1, 9, 12, 0, 6, 12, 0, 9, 12, 0, 12, 1, 9, 12, 0, 6, 12, 0
};

static const Integer kRunExpect44[] = {
    3, 9, 3, 9, 2, 3, 9, 0, 3, 9, 0, 3, 9, 3, 9, 2, 3, 9, 0, 3, 9, 0, 3, 9, 3, 9, 2, 3, 9, 0, 3, 9, 0, 3, 9, 3, 9, 2, 3, 9, 0, 3, 9, 0, 3, 9, 3, 9, 2, 3, 9, 0, 3, 9, 0, 3, 9, 3, 9, 2, 3, 9, 0, 3, 9, 0
};

static const RunCase kRunCases[] = {
    { "abcdefgh", -1, -1, 1, { { 0, 0, 8, 1 } }, kRunExpect0, 0x1 },
    { "abcdefgh", -1, -1, 1, { { 0, 0, 4, 1 } }, kRunExpect1, 0x1 },
    { "abcdefgh", -1, -1, 1, { { 0, 4, 8, 1 } }, kRunExpect2, 0x1 },
    { "abcdefgh", -1, -1, 1, { { 0, 2, 6, 1 } }, kRunExpect3, 0x1 },
    { "abcdefgh", -1, -1, 1, { { 0, 2, 3, 1 } }, kRunExpect4, 0x1 },
    { "abcdefgh", -1, -1, 1, { { 0, 7, 8, 1 } }, kRunExpect5, 0x1 },
    { "abcdefgh", -1, -1, 1, { { 0, 0, 1, 1 } }, kRunExpect6, 0x1 },
    { "abcdefgh", -1, -1, 1, { { 0, 1, 7, 1 } }, kRunExpect7, 0x1 },
    { "abcdefgh", -1, -1, 2, { { 0, 0, 8, 1 }, { 0, 0, 4, 2 } }, kRunExpect8, 0x1 },
    { "abcdefgh", -1, -1, 2, { { 0, 0, 8, 1 }, { 0, 2, 6, 2 } }, kRunExpect9, 0x1 },
    { "abcdefgh", -1, -1, 2, { { 0, 0, 8, 1 }, { 0, 6, 8, 2 } }, kRunExpect10, 0x1 },
    { "abcdefgh", -1, -1, 2, { { 0, 0, 8, 1 }, { 0, 1, 2, 2 } }, kRunExpect11, 0x1 },
    { "abcdefgh", -1, -1, 2, { { 0, 0, 3, 1 }, { 1, 5, 8, 2 } }, kRunExpect12, 0x3 },
    { "abcdefgh", -1, -1, 2, { { 0, 0, 5, 1 }, { 1, 2, 6, 2 } }, kRunExpect13, 0x3 },
    { "abcdefgh", -1, -1, 2, { { 0, 1, 2, 1 }, { 1, 3, 4, 2 } }, kRunExpect14, 0x3 },
    { "abcdefgh", -1, -1, 2, { { 0, 0, 8, 1 }, { 1, 0, 8, 2 } }, kRunExpect15, 0x3 },
    { "abcdefgh", -1, -1, 2, { { 0, 2, 6, 1 }, { 1, 2, 6, 2 } }, kRunExpect16, 0x3 },
    { "abcdefgh", -1, -1, 2, { { 0, 0, 1, 1 }, { 1, 7, 8, 2 } }, kRunExpect17, 0x3 },
    { "abcdefgh", -1, -1, 3, { { 0, 0, 2, 1 }, { 1, 3, 5, 2 }, { 2, 6, 8, 3 } }, kRunExpect18, 0x7 },
    { "abcdefgh", -1, -1, 3, { { 0, 0, 8, 1 }, { 1, 1, 4, 2 }, { 2, 2, 6, 3 } }, kRunExpect19, 0x7 },
    { "abcdefgh", -1, -1, 3, { { 0, 2, 3, 1 }, { 1, 4, 5, 2 }, { 2, 6, 7, 3 } }, kRunExpect20, 0x7 },
    { "abcdefgh", 2, 6, 1, { { 0, 0, 8, 1 } }, kRunExpect21, 0x1 },
    { "abcdefgh", 2, 6, 2, { { 0, 1, 5, 1 }, { 1, 3, 7, 2 } }, kRunExpect22, 0x3 },
    { "abcdefgh", 2, 6, 3, { { 0, 0, 2, 1 }, { 1, 4, 6, 2 }, { 2, 7, 8, 3 } }, kRunExpect23, 0x2 },
    { "abcdefgh", 0, 4, 1, { { 0, 0, 8, 1 } }, kRunExpect24, 0x1 },
    { "abcdefgh", 0, 4, 2, { { 0, 1, 5, 1 }, { 1, 3, 7, 2 } }, kRunExpect25, 0x3 },
    { "abcdefgh", 0, 4, 3, { { 0, 0, 2, 1 }, { 1, 4, 6, 2 }, { 2, 7, 8, 3 } }, kRunExpect26, 0x1 },
    { "abcdefgh", 4, 8, 1, { { 0, 0, 8, 1 } }, kRunExpect27, 0x1 },
    { "abcdefgh", 4, 8, 2, { { 0, 1, 5, 1 }, { 1, 3, 7, 2 } }, kRunExpect28, 0x3 },
    { "abcdefgh", 4, 8, 3, { { 0, 0, 2, 1 }, { 1, 4, 6, 2 }, { 2, 7, 8, 3 } }, kRunExpect29, 0x6 },
    { "abcdefgh", 3, 3, 1, { { 0, 0, 8, 1 } }, kRunExpect30, 0x1 },
    { "abcdefgh", 3, 3, 2, { { 0, 1, 5, 1 }, { 1, 3, 7, 2 } }, kRunExpect31, 0x0 },
    { "abcdefgh", 3, 3, 3, { { 0, 0, 2, 1 }, { 1, 4, 6, 2 }, { 2, 7, 8, 3 } }, kRunExpect32, 0x0 },
    { "abcdefgh", 0, 8, 1, { { 0, 0, 8, 1 } }, kRunExpect33, 0x1 },
    { "abcdefgh", 0, 8, 2, { { 0, 1, 5, 1 }, { 1, 3, 7, 2 } }, kRunExpect34, 0x3 },
    { "abcdefgh", 0, 8, 3, { { 0, 0, 2, 1 }, { 1, 4, 6, 2 }, { 2, 7, 8, 3 } }, kRunExpect35, 0x7 },
    { "abcdefgh", 5, 7, 1, { { 0, 0, 8, 1 } }, kRunExpect36, 0x1 },
    { "abcdefgh", 5, 7, 2, { { 0, 1, 5, 1 }, { 1, 3, 7, 2 } }, kRunExpect37, 0x2 },
    { "abcdefgh", 5, 7, 3, { { 0, 0, 2, 1 }, { 1, 4, 6, 2 }, { 2, 7, 8, 3 } }, kRunExpect38, 0x2 },
    { "ab", -1, -1, 1, { { 0, 0, 2, 1 } }, kRunExpect39, 0x1 },
    { "ab", -1, -1, 2, { { 0, 0, 1, 1 }, { 1, 1, 2, 2 } }, kRunExpect40, 0x3 },
    { "a", -1, -1, 1, { { 0, 0, 1, 1 } }, kRunExpect41, 0x1 },
    { "a", -1, -1, 0, {  }, kRunExpect42, 0x0 },
    { "abcdefghijkl", -1, -1, 3, { { 0, 0, 12, 1 }, { 1, 3, 9, 2 }, { 2, 5, 6, 3 } }, kRunExpect43, 0x7 },
    { "abcdefghijkl", 3, 9, 1, { { 0, 2, 10, 2 } }, kRunExpect44, 0x1 },
};

TEST(AttributedStringTest, TheRunsOfTheIteratorAreTheMaximalRanges)
{
    for (Integer c = 0; c < (Integer)(sizeof(kRunCases) / sizeof(kRunCases[0])); ++c) {
        const RunCase& kase = kRunCases[c];
        AutoPtr<IAttributedString> as;
        EXPECT_EQ(NOERROR, CAttributedString::New(String(kase.text), IID_IAttributedString,
                                                  (IInterface**)&as));
        AutoPtr<IInterface> values[3];
        for (Integer j = 0; j < kase.rangeCount; ++j) {
            const AttrRange& r = kase.ranges[j];
            values[j] = BoxValue(r.value);
            EXPECT_EQ(NOERROR, as->AddAttribute(AttributeOf(r.attr), values[j], r.begin, r.end))
                    << kase.text << " " << r.attr << " [" << r.begin << "," << r.end << ")";
        }

        AutoPtr<IAttributedCharacterIterator> it;
        Array<IAttributedCharacterIterator::IAttribute*> attrs = {
            AttributeOf(0), AttributeOf(1), AttributeOf(2)
        };
        if (kase.subBegin < 0) {
            EXPECT_EQ(NOERROR, as->GetIterator(it));
        } else {
            EXPECT_EQ(NOERROR, as->GetIterator(attrs, kase.subBegin, kase.subEnd, it));
        }

        AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
        Integer beginIndex, endIndex;
        EXPECT_EQ(NOERROR, cit->GetBeginIndex(beginIndex));
        EXPECT_EQ(NOERROR, cit->GetEndIndex(endIndex));
        Integer wantedBegin = kase.subBegin < 0 ? 0 : kase.subBegin;
        Integer wantedEnd = kase.subEnd < 0 ? (Integer)strlen(kase.text) : kase.subEnd;
        EXPECT_EQ(wantedBegin, beginIndex) << kase.text;
        EXPECT_EQ(wantedEnd, endIndex) << kase.text;

        for (Integer i = wantedBegin; i < wantedEnd; ++i) {
            EXPECT_EQ(NOERROR, cit->SetIndex(i, nullptr)) << kase.text << " @" << i;
            const Integer* exp = kase.expected + (i - wantedBegin) * 11;
            Integer start, limit;
            EXPECT_EQ(NOERROR, it->GetRunStart(start));
            EXPECT_EQ(exp[0], start) << kase.text << " all start @" << i;
            EXPECT_EQ(NOERROR, it->GetRunLimit(limit));
            EXPECT_EQ(exp[1], limit) << kase.text << " all limit @" << i;
            for (Integer a = 0; a < 3; ++a) {
                EXPECT_EQ(NOERROR, it->GetRunStart(AttributeOf(a), start));
                EXPECT_EQ(exp[2 + a * 3], start)
                        << kase.text << " attr " << a << " start @" << i;
                EXPECT_EQ(NOERROR, it->GetRunLimit(AttributeOf(a), limit));
                EXPECT_EQ(exp[3 + a * 3], limit)
                        << kase.text << " attr " << a << " limit @" << i;
                AutoPtr<IInterface> value;
                EXPECT_EQ(NOERROR, it->GetAttribute(AttributeOf(a), value));
                if (exp[4 + a * 3] == 0) {
                    EXPECT_TRUE(value == nullptr)
                            << kase.text << " attr " << a << " @" << i;
                } else {
                    String wanted(String::Format("v%d", exp[4 + a * 3]));
                    AutoPtr<ICharSequence> cs = ICharSequence::Probe(value);
                    ASSERT_TRUE(cs != nullptr) << kase.text << " attr " << a << " @" << i;
                    String got;
                    EXPECT_EQ(NOERROR, cs->ToString(got));
                    EXPECT_STREQ(wanted.string(), got.string())
                            << kase.text << " attr " << a << " @" << i;
                }
            }
        }

        AutoPtr<ISet> keys;
        EXPECT_EQ(NOERROR, it->GetAllAttributeKeys(keys)) << kase.text;
        ASSERT_TRUE(keys != nullptr) << kase.text;
        Integer keyCount;
        EXPECT_EQ(NOERROR, keys->GetSize(keyCount)) << kase.text;
        Integer wantedKeys = 0;
        for (Integer a = 0; a < 3; ++a) {
            if ((kase.keys & (1 << a)) != 0) {
                wantedKeys++;
                Boolean has;
                EXPECT_EQ(NOERROR, keys->Contains(AttributeOf(a), has)) << kase.text;
                EXPECT_TRUE(has) << kase.text << " key " << a;
            }
        }
        EXPECT_EQ(wantedKeys, keyCount) << kase.text;
    }
}


TEST(AttributedStringTest, AddAttributeRejectsWhatIsNotInsideTheText)
{
    AutoPtr<IAttributedCharacterIterator::IAttribute> language = AttributeOf(0);
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("test"), IID_IAttributedString,
                                              (IInterface**)&as));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, as->AddAttribute(language, BoxValue(1), -1, 2));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, as->AddAttribute(language, BoxValue(1), 0, 5));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, as->AddAttribute(language, BoxValue(1), 3, 2));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, as->AddAttribute(language, BoxValue(1), 5, 5));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, as->AddAttribute(nullptr, BoxValue(1), 0, 2));

    // the whole text is legal, an empty range is a question of taste
    EXPECT_EQ(NOERROR, as->AddAttribute(language, BoxValue(1)));
}

TEST(AttributedStringTest, AddAttributeOverTheWholeTextCoversEveryIndex)
{
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("abcde"), IID_IAttributedString,
                                              (IInterface**)&as));
    EXPECT_EQ(NOERROR, as->AddAttribute(AttributeOf(1), BoxValue(7)));

    AutoPtr<IAttributedCharacterIterator> it;
    EXPECT_EQ(NOERROR, as->GetIterator(it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
    for (Integer i = 0; i < 5; ++i) {
        EXPECT_EQ(NOERROR, cit->SetIndex(i, nullptr));
        Integer start, limit;
        EXPECT_EQ(NOERROR, it->GetRunStart(start));
        EXPECT_EQ(NOERROR, it->GetRunLimit(limit));
        EXPECT_EQ(0, start) << i;
        EXPECT_EQ(5, limit) << i;
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, it->GetAttribute(AttributeOf(1), value));
        ASSERT_TRUE(value != nullptr) << i;
        String got;
        EXPECT_EQ(NOERROR, ICharSequence::Probe(value)->ToString(got));
        EXPECT_STREQ("v7", got.string()) << i;
    }
}

TEST(AttributedStringTest, AddAttributesPutsEveryEntryOfTheMapOnTheRange)
{
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("abcdefgh"), IID_IAttributedString,
                                              (IInterface**)&as));
    AutoPtr<IMap> attrs;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&attrs));
    EXPECT_EQ(NOERROR, attrs->Put(AttributeOf(0), BoxValue(1)));
    EXPECT_EQ(NOERROR, attrs->Put(AttributeOf(2), BoxValue(2)));
    EXPECT_EQ(NOERROR, as->AddAttributes(attrs, 2, 6));

    AutoPtr<IAttributedCharacterIterator> it;
    EXPECT_EQ(NOERROR, as->GetIterator(it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
    for (Integer i = 0; i < 8; ++i) {
        EXPECT_EQ(NOERROR, cit->SetIndex(i, nullptr));
        Boolean inside = i >= 2 && i < 6;
        for (Integer a = 0; a < 3; ++a) {
            AutoPtr<IInterface> value;
            EXPECT_EQ(NOERROR, it->GetAttribute(AttributeOf(a), value));
            Boolean wanted = inside && (a != 1);
            if (!wanted) {
                EXPECT_TRUE(value == nullptr) << i << " " << a;
                continue;
            }
            ASSERT_TRUE(value != nullptr) << i << " " << a;
            String got;
            EXPECT_EQ(NOERROR, ICharSequence::Probe(value)->ToString(got));
            EXPECT_STREQ(a == 0 ? "v1" : "v2", got.string()) << i << " " << a;
        }
    }
}

TEST(AttributedStringTest, GetAttributesHoldsTheValuesOfTheCurrentRun)
{
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("abcdefgh"), IID_IAttributedString,
                                              (IInterface**)&as));
    EXPECT_EQ(NOERROR, as->AddAttribute(AttributeOf(0), BoxValue(1), 0, 4));
    EXPECT_EQ(NOERROR, as->AddAttribute(AttributeOf(1), BoxValue(2), 2, 8));

    AutoPtr<IAttributedCharacterIterator> it;
    EXPECT_EQ(NOERROR, as->GetIterator(it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);

    EXPECT_EQ(NOERROR, cit->SetIndex(0, nullptr));
    AutoPtr<IMap> attrMap;
    EXPECT_EQ(NOERROR, it->GetAttributes(attrMap));
    ASSERT_TRUE(attrMap != nullptr);
    Integer size;
    EXPECT_EQ(NOERROR, attrMap->GetSize(size));
    EXPECT_EQ(1, size);
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, attrMap->Get(AttributeOf(0), value));
    ASSERT_TRUE(value != nullptr);
    String got;
    EXPECT_EQ(NOERROR, ICharSequence::Probe(value)->ToString(got));
    EXPECT_STREQ("v1", got.string());
    value = nullptr;
    EXPECT_EQ(NOERROR, attrMap->Get(AttributeOf(1), value));
    EXPECT_TRUE(value == nullptr);

    EXPECT_EQ(NOERROR, cit->SetIndex(3, nullptr));
    attrMap = nullptr;
    EXPECT_EQ(NOERROR, it->GetAttributes(attrMap));
    ASSERT_TRUE(attrMap != nullptr);
    EXPECT_EQ(NOERROR, attrMap->GetSize(size));
    EXPECT_EQ(2, size);
}

TEST(AttributedStringTest, TheIteratorWalksOverItsRange)
{
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("abcde"), IID_IAttributedString,
                                              (IInterface**)&as));
    AutoPtr<IAttributedCharacterIterator> it;
    EXPECT_EQ(NOERROR, as->GetIterator(it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);

    Char ch;
    Integer index;
    EXPECT_EQ(NOERROR, cit->First(ch));
    EXPECT_EQ(U'a', ch);
    EXPECT_EQ(NOERROR, cit->GetIndex(index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, cit->Next(ch));
    EXPECT_EQ(U'b', ch);
    EXPECT_EQ(NOERROR, cit->Last(ch));
    EXPECT_EQ(U'e', ch);
    EXPECT_EQ(NOERROR, cit->GetIndex(index));
    EXPECT_EQ(4, index);
    EXPECT_EQ(NOERROR, cit->Next(ch));
    EXPECT_EQ(ICharacterIterator::DONE, ch);
    EXPECT_EQ(NOERROR, cit->GetIndex(index));
    EXPECT_EQ(5, index);
    EXPECT_EQ(NOERROR, cit->Current(ch));
    EXPECT_EQ(ICharacterIterator::DONE, ch);
    EXPECT_EQ(NOERROR, cit->Previous(ch));
    EXPECT_EQ(U'e', ch);
    EXPECT_EQ(NOERROR, cit->First(ch));
    EXPECT_EQ(NOERROR, cit->Previous(ch));
    EXPECT_EQ(ICharacterIterator::DONE, ch);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, cit->SetIndex(-1, nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, cit->SetIndex(6, nullptr));
    EXPECT_EQ(NOERROR, cit->SetIndex(3, &ch));
    EXPECT_EQ(U'd', ch);
    EXPECT_EQ(NOERROR, cit->GetIndex(index));
    EXPECT_EQ(3, index);
    EXPECT_EQ(NOERROR, cit->Current(ch));
    EXPECT_EQ(U'd', ch);
}

TEST(AttributedStringTest, TheIteratorWalksOverASubRange)
{
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("abcdefgh"), IID_IAttributedString,
                                              (IInterface**)&as));
    Array<IAttributedCharacterIterator::IAttribute*> attrs = {
        AttributeOf(0), AttributeOf(1), AttributeOf(2)
    };
    AutoPtr<IAttributedCharacterIterator> it;
    EXPECT_EQ(NOERROR, as->GetIterator(attrs, 2, 5, it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);

    Integer beginIndex, endIndex;
    EXPECT_EQ(NOERROR, cit->GetBeginIndex(beginIndex));
    EXPECT_EQ(NOERROR, cit->GetEndIndex(endIndex));
    EXPECT_EQ(2, beginIndex);
    EXPECT_EQ(5, endIndex);

    Char ch;
    EXPECT_EQ(NOERROR, cit->First(ch));
    EXPECT_EQ(U'c', ch);
    EXPECT_EQ(NOERROR, cit->Next(ch));
    EXPECT_EQ(U'd', ch);
    EXPECT_EQ(NOERROR, cit->Next(ch));
    EXPECT_EQ(U'e', ch);
    EXPECT_EQ(NOERROR, cit->Next(ch));
    EXPECT_EQ(ICharacterIterator::DONE, ch);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, cit->SetIndex(1, nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, cit->SetIndex(6, nullptr));
}

TEST(AttributedStringTest, AnEmptyTextHasNothingToWalkOver)
{
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(String(""), IID_IAttributedString,
                                              (IInterface**)&as));
    AutoPtr<IAttributedCharacterIterator> it;
    EXPECT_EQ(NOERROR, as->GetIterator(it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);

    Integer beginIndex, endIndex;
    EXPECT_EQ(NOERROR, cit->GetBeginIndex(beginIndex));
    EXPECT_EQ(NOERROR, cit->GetEndIndex(endIndex));
    EXPECT_EQ(0, beginIndex);
    EXPECT_EQ(0, endIndex);

    Integer start, limit;
    EXPECT_EQ(NOERROR, it->GetRunStart(start));
    EXPECT_EQ(NOERROR, it->GetRunLimit(limit));
    EXPECT_EQ(0, start);
    EXPECT_EQ(0, limit);

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, it->GetAllAttributeKeys(keys));
    ASSERT_TRUE(keys != nullptr);
    Integer size;
    EXPECT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(0, size);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * Where a run begins and ends is where a value was put, not only where it
 * changed: java splits "abcd" at 1 and 3 when the same value is put again over
 * [1,3), even though every place then holds the same value. What each place
 * holds, and the ranges the split makes, are what is asked here.
 */
TEST(AttributedStringTest, NeighboursWithTheSameValueAreOneRun)
{
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("abcd"), IID_IAttributedString,
                                              (IInterface**)&as));
    ASSERT_TRUE(as != nullptr);
    AutoPtr<IAttributedCharacterIterator::IAttribute> mark = AttributeOf(0);

    // One value over the whole text.
    AutoPtr<IInterface> english = BoxValue(1);
    ASSERT_TRUE(english != nullptr);
    ASSERT_EQ(NOERROR, as->AddAttribute(mark, english, 0, 4));

    AutoPtr<IAttributedCharacterIterator> it;
    ASSERT_EQ(NOERROR, as->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    Integer start = -1, limit = -1;
    ASSERT_EQ(NOERROR, it->GetRunStart(start));
    ASSERT_EQ(NOERROR, it->GetRunLimit(limit));
    EXPECT_EQ(0, start);
    EXPECT_EQ(4, limit);

    // The same value put again over the middle: still one run.
    AutoPtr<IMap> adding;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&adding));
    ASSERT_TRUE(adding != nullptr);
    ASSERT_EQ(NOERROR, adding->Put(mark, english));
    ASSERT_EQ(NOERROR, as->AddAttributes(adding, 1, 3));

    // java splits the text where the value was put again even though the value
    // is the same one: the runs of "abcd" are [0,1) and [1,4) afterwards, and
    // what each place holds is still the same value everywhere.
    it = nullptr;
    ASSERT_EQ(NOERROR, as->GetIterator(it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
    ASSERT_TRUE(cit != nullptr);
    ASSERT_EQ(NOERROR, cit->SetIndex(0));
    ASSERT_EQ(NOERROR, it->GetRunStart(start));
    ASSERT_EQ(NOERROR, it->GetRunLimit(limit));
    EXPECT_EQ(0, start);
    EXPECT_EQ(1, limit) << "the run was not split where the value was put again";

    // A value that differs over the middle: three runs, the ends as they were.
    AutoPtr<IInterface> french = BoxValue(2);
    ASSERT_TRUE(french != nullptr);
    AutoPtr<IMap> changing;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&changing));
    ASSERT_TRUE(changing != nullptr);
    ASSERT_EQ(NOERROR, changing->Put(mark, french));
    ASSERT_EQ(NOERROR, as->AddAttributes(changing, 1, 3));

    it = nullptr;
    ASSERT_EQ(NOERROR, as->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    cit = ICharacterIterator::Probe(it);
    ASSERT_TRUE(cit != nullptr);

    // Walking the text, each place answers the value that was put over it.
    Char c = 0;
    ASSERT_EQ(NOERROR, cit->First(c));
    for (Integer i = 0;  i < 4;  i++) {
        AutoPtr<IInterface> value;
        ASSERT_EQ(NOERROR, it->GetAttribute(mark, value));
        AutoPtr<IInterface> wanted = (i == 1 || i == 2) ? french : english;
        EXPECT_EQ(wanted.Get(), value.Get()) << "at place " << i;
        if (i < 3) {
            ASSERT_EQ(NOERROR, cit->Next(c));
        }
    }

    // And the runs are the three ranges the values make.
    ASSERT_EQ(NOERROR, cit->SetIndex(1));
    ASSERT_EQ(NOERROR, it->GetRunStart(mark, start));
    ASSERT_EQ(NOERROR, it->GetRunLimit(mark, limit));
    EXPECT_EQ(1, start);
    EXPECT_EQ(3, limit);

    ASSERT_EQ(NOERROR, cit->SetIndex(3));
    ASSERT_EQ(NOERROR, it->GetRunStart(mark, start));
    ASSERT_EQ(NOERROR, it->GetRunLimit(mark, limit));
    EXPECT_EQ(3, start);
    EXPECT_EQ(4, limit);

    // The whole run of a place is the range of the value it stands in.
    ASSERT_EQ(NOERROR, cit->SetIndex(0));
    ASSERT_EQ(NOERROR, it->GetRunStart(start));
    ASSERT_EQ(NOERROR, it->GetRunLimit(limit));
    EXPECT_EQ(0, start);
    EXPECT_EQ(1, limit);
}

/**
 * A copy of a text is made from an iterator by reading it through, so where the
 * iterator stands when it is handed over makes no difference: a text of three
 * chars copied from an iterator that has been walked to its end comes back whole
 * with its marks.
 *
 * (The reading used to never say where to stand next, so this answered nothing
 * at all for any text that was not empty - known-issues B173.)
 */
TEST(AttributedStringTest, ACopyIsMadeWhateverPlaceTheIteratorStandsAt)
{
    AutoPtr<IAttributedString> source;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("abc"), IID_IAttributedString,
                                              (IInterface**)&source));
    ASSERT_TRUE(source != nullptr);
    AutoPtr<IAttributedCharacterIterator::IAttribute> mark = AttributeOf(0);
    AutoPtr<IInterface> value = BoxValue(1);
    ASSERT_TRUE(value != nullptr);
    ASSERT_EQ(NOERROR, source->AddAttribute(mark, value, 0, 3));

    for (Integer place = 0;  place < 2;  place++) {
        AutoPtr<IAttributedCharacterIterator> it;
        ASSERT_EQ(NOERROR, source->GetIterator(it));
        ASSERT_TRUE(it != nullptr);
        AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
        ASSERT_TRUE(cit != nullptr);
        if (place == 1) {
            // Walked to the end before the copy is asked for.
            Char c = 0;
            ASSERT_EQ(NOERROR, cit->First(c));
            while (c != ICharacterIterator::DONE) {
                ASSERT_EQ(NOERROR, cit->Next(c));
            }
        }

        AutoPtr<IAttributedString> copy;
        ASSERT_EQ(NOERROR, CAttributedString::New(it, IID_IAttributedString,
                                                  (IInterface**)&copy))
                << "a copy was not made (place " << place << ")";
        ASSERT_TRUE(copy != nullptr);

        // What came over is the whole text, read through its own iterator.
        AutoPtr<IAttributedCharacterIterator> copied;
        ASSERT_EQ(NOERROR, copy->GetIterator(copied));
        ASSERT_TRUE(copied != nullptr);
        AutoPtr<ICharacterIterator> walker = ICharacterIterator::Probe(copied);
        ASSERT_TRUE(walker != nullptr);
        Integer begin = -1, end = -1;
        ASSERT_EQ(NOERROR, walker->GetBeginIndex(begin));
        ASSERT_EQ(NOERROR, walker->GetEndIndex(end));
        EXPECT_EQ(0, begin);
        EXPECT_EQ(3, end) << "place " << place;

        // And the mark came over with it.
        ASSERT_EQ(NOERROR, walker->SetIndex(1));
        AutoPtr<IInterface> held;
        ASSERT_EQ(NOERROR, copied->GetAttribute(mark, held));
        EXPECT_EQ(value.Get(), held.Get()) << "the mark did not come over (place " << place << ")";
    }
}

/**
 * A copy of a part of a text: the text between the two places, with the runs
 * that reach into it, cut at its ends - what java's
 * AttributedString(iterator, begin, end) answers.
 *
 * The moment is a mark over "cd" of "abcdef", copied from 1 to 5: the copied
 * text is "bcde" and the mark stands over "cd" in it, which is places 1 to 3.
 */
TEST(AttributedStringTest, ACopyOfAPartKeepsTheRunsThatReachIntoIt)
{
    AutoPtr<IAttributedString> source;
    ASSERT_EQ(NOERROR, CAttributedString::New(String("abcdef"), IID_IAttributedString,
                                              (IInterface**)&source));
    ASSERT_TRUE(source != nullptr);
    AutoPtr<IAttributedCharacterIterator::IAttribute> mark = AttributeOf(0);
    AutoPtr<IInterface> value = BoxValue(1);
    ASSERT_TRUE(value != nullptr);
    ASSERT_EQ(NOERROR, source->AddAttribute(mark, value, 2, 4));

    AutoPtr<IAttributedCharacterIterator> it;
    ASSERT_EQ(NOERROR, source->GetIterator(it));
    ASSERT_TRUE(it != nullptr);

    AutoPtr<IAttributedString> copy;
    ASSERT_EQ(NOERROR, CAttributedString::New(it, 1, 5, IID_IAttributedString,
                                              (IInterface**)&copy));
    ASSERT_TRUE(copy != nullptr);

    AutoPtr<IAttributedCharacterIterator> copied;
    ASSERT_EQ(NOERROR, copy->GetIterator(copied));
    ASSERT_TRUE(copied != nullptr);
    AutoPtr<ICharacterIterator> walker = ICharacterIterator::Probe(copied);
    ASSERT_TRUE(walker != nullptr);

    Integer begin = -1, end = -1;
    ASSERT_EQ(NOERROR, walker->GetBeginIndex(begin));
    ASSERT_EQ(NOERROR, walker->GetEndIndex(end));
    EXPECT_EQ(0, begin);
    EXPECT_EQ(4, end) << "the copy is not the four chars of the part";

    // The four chars are the four of the part, and the mark stands over the
    // middle two of them.
    const Boolean kHolds[] = { false, true, true, false };
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_EQ(NOERROR, walker->SetIndex(i));
        AutoPtr<IInterface> held;
        ASSERT_EQ(NOERROR, copied->GetAttribute(mark, held));
        EXPECT_EQ(kHolds[i], held != nullptr) << "at place " << i;
    }
}

//---- B226: an entry must let its key's or value's refusal out ---------------
//
// AttributeEntry is a private class, but AttributedString hands it out as
// the IMapEntry of the map that GetAttributes answers. java's Map.Entry
// asks key.hashCode()/value.hashCode() and key.toString()/value.toString();
// both answers here went through static helpers that cannot carry a
// refusal, so a refusing value was swallowed into an ordinary hash or text.

namespace {

class RefusingValue226
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingValue226, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(AttributedStringTest, WhatAValueRefusesComesOutOfTheEntry)
{
    String text("abc");
    AutoPtr<IAttributedString> as;
    ASSERT_EQ(NOERROR, CAttributedString::New(text, IID_IAttributedString,
            (IInterface**)&as));
    AutoPtr<IAttributedCharacterIterator::IAttribute> attr;
    ASSERT_EQ(NOERROR, AttributedCharacterIteratorAttributeFactory::GetLANGUAGE(
            (IAttributedCharacterIterator::IAttribute**)&attr));
    AutoPtr<IInterface> value = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingValue226()));
    ASSERT_EQ(NOERROR, as->AddAttribute(attr.Get(), value.Get()));

    AutoPtr<IAttributedCharacterIterator> it;
    ASSERT_EQ(NOERROR, as->GetIterator(it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
    ASSERT_NE(nullptr, cit.Get());
    Char ch;
    cit->First(ch);

    AutoPtr<IMap> attrs;
    ASSERT_EQ(NOERROR, it->GetAttributes(attrs));
    ASSERT_NE(nullptr, attrs.Get());
    // AttributeMap hands the entries out through a copy: while the copy is
    // built, HashSet.add asks the entry's hashCode, and B226 made that
    // answer travel -- so the refusal surfaces right here. java surfaces it
    // from HashSet.add just the same. The entry's ToString is covered by the
    // same family at B222/B223/B229; the Equals refusal is asked in B227's
    // criterion, where the value's hash does not refuse.
    AutoPtr<ISet> entrySet;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            attrs->GetEntrySet(entrySet));
}

//---- B227: entry equality must let the key's or value's refusal out ---------
//
// java's Map.Entry.equals asks other.getKey().equals(getKey()) and then
// other.getValue().equals(getValue()), short-circuiting between them; a
// refusal from either is thrown out. AttributeEntry::Equals asked the
// static Object::Equals helper instead, which cannot carry a refusal.
//
// Two distinct refusing values are needed: one shared instance would be
// matched by the pointer-equality shortcut inside the static helper, and
// its equals would never be asked.

namespace {

class RefusingEquals227
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        str = "V";
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = 1;
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(RefusingEquals227, como::util::AbstractList, IList,
        IIterable);

static ECode FirstEntryOf(
    /* [in] */ IAttributedString* attributed,
    /* [out] */ AutoPtr<IInterface>& entry)
{
    AutoPtr<IAttributedCharacterIterator> it;
    FAIL_RETURN(attributed->GetIterator(it));
    AutoPtr<ICharacterIterator> cit = ICharacterIterator::Probe(it);
    if (nullptr == cit.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Char ch;
    FAIL_RETURN(cit->First(ch));
    AutoPtr<IMap> attrs;
    FAIL_RETURN(it->GetAttributes(attrs));
    if (nullptr == attrs.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<ISet> entrySet;
    FAIL_RETURN(attrs->GetEntrySet(entrySet));
    if (nullptr == entrySet.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<IIterator> entries;
    FAIL_RETURN(entrySet->GetIterator(entries));
    Boolean has = false;
    FAIL_RETURN(entries->HasNext(has));
    if (!has) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return entries->Next(entry);
}

}  // namespace

TEST(AttributedStringTest, WhatAValueRefusesToBeComparedComesOutOfEntryEquals)
{
    String text("abc");
    AutoPtr<IAttributedString> first;
    ASSERT_EQ(NOERROR, CAttributedString::New(text, IID_IAttributedString,
            (IInterface**)&first));
    AutoPtr<IAttributedString> second;
    ASSERT_EQ(NOERROR, CAttributedString::New(text, IID_IAttributedString,
            (IInterface**)&second));

    AutoPtr<IAttributedCharacterIterator::IAttribute> attr;
    ASSERT_EQ(NOERROR, AttributedCharacterIteratorAttributeFactory::GetLANGUAGE(
            (IAttributedCharacterIterator::IAttribute**)&attr));

    // Two distinct instances: one shared instance would be matched by the
    // pointer-equality shortcut and its equals would never be asked.
    AutoPtr<IInterface> value1 = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingEquals227()));
    AutoPtr<IInterface> value2 = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingEquals227()));
    ASSERT_EQ(NOERROR, first->AddAttribute(attr.Get(), value1.Get()));
    ASSERT_EQ(NOERROR, second->AddAttribute(attr.Get(), value2.Get()));

    AutoPtr<IInterface> entry1;
    ASSERT_EQ(NOERROR, FirstEntryOf(first.Get(), entry1));
    AutoPtr<IInterface> entry2;
    ASSERT_EQ(NOERROR, FirstEntryOf(second.Get(), entry2));
    AutoPtr<IObject> asObject = IObject::Probe(entry1);
    ASSERT_NE(nullptr, asObject.Get());
    Boolean same = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            asObject->Equals(entry2.Get(), same));
}

//-------------------------------------------------------------------------
// What java answers for these runs of marks, taken from a program run on the
// JDK: the runs of the text, what stands at each index, and the view of one
// mark. The dump below is the whole of it, line for line.
//-------------------------------------------------------------------------

namespace {

AutoPtr<IAttributedCharacterIterator::IAttribute> TheLANGUAGE()
{
    static AutoPtr<IAttributedCharacterIterator::IAttribute> held;
    if (nullptr == held) {
        AttributedCharacterIteratorAttributeFactory::GetLANGUAGE(&held);
    }
    return held;
}

AutoPtr<IAttributedCharacterIterator::IAttribute> TheREADING()
{
    static AutoPtr<IAttributedCharacterIterator::IAttribute> held;
    if (nullptr == held) {
        AttributedCharacterIteratorAttributeFactory::GetREADING(&held);
    }
    return held;
}

/** What the reading carries at the place it stands on, written the way the
 * answer of java writes it: "A=x", "A=x,B=p", or "-" for nothing. */
String MarksAt(
    /* [in] */ IAttributedCharacterIterator* it)
{
    AutoPtr<IInterface> forA, forB;
    it->GetAttribute(TheLANGUAGE().Get(), forA);
    it->GetAttribute(TheREADING().Get(), forB);
    if (nullptr == forA && nullptr == forB) {
        return String("-");
    }
    String said;
    if (nullptr != forA) {
        said = String("A=") + Object::ToString(forA.Get());
    }
    if (nullptr != forB) {
        said = said + String(nullptr != forA ? "," : "") +
               String("B=") + Object::ToString(forB.Get());
    }
    return said;
}

/** Puts the marks of one of the shapes the cases below are made of into the
 * text. */
void PutTheMarksIn(
    /* [in] */ IAttributedString* as,
    /* [in] */ Integer spec)
{
    if (1 == spec) {
        as->AddAttribute(TheLANGUAGE().Get(), CoreUtils::Box(String("x")), 0, 5);
    }
    else if (2 == spec) {
        as->AddAttribute(TheLANGUAGE().Get(), CoreUtils::Box(String("x")), 0, 10);
        as->AddAttribute(TheREADING().Get(), CoreUtils::Box(String("p")), 2, 4);
    }
    else if (3 == spec) {
        as->AddAttribute(TheLANGUAGE().Get(), CoreUtils::Box(String("x")), 1, 3);
        as->AddAttribute(TheREADING().Get(), CoreUtils::Box(String("q")), 2, 5);
    }
    else if (4 == spec) {
        as->AddAttribute(TheLANGUAGE().Get(), CoreUtils::Box(String("x")), 0, 2);
        as->AddAttribute(TheLANGUAGE().Get(), CoreUtils::Box(String("x")), 2, 5);
    }
    else if (5 == spec) {
        as->AddAttribute(TheLANGUAGE().Get(), CoreUtils::Box(String("x")), 0, 4);
        as->AddAttribute(TheLANGUAGE().Get(), CoreUtils::Box(String("y")), 0, 4);
    }
}

/** The whole answer for one text with the marks of a shape in it, one line at
 * a time. */
void DumpTheRuns(
    /* [in] */ const char* tag,
    /* [in] */ const String& text,
    /* [in] */ Integer spec,
    /* [out] */ String& out)
{
    AutoPtr<IAttributedString> as;
    CAttributedString::New(text, IID_IAttributedString, (IInterface**)&as);
    PutTheMarksIn(as.Get(), spec);
    Integer len = (Integer)text.GetLength();
    out = String::Format("%s|len|%d\n", tag, len);

    AutoPtr<IAttributedCharacterIterator> it;
    as->GetIterator(it);
    AutoPtr<ICharacterIterator> walk = ICharacterIterator::Probe(it);
    Char walked = 0;
    if (0 == len) {
        Integer begin = -1, end = -1;
        walk->GetBeginIndex(begin);
        walk->GetEndIndex(end);
        out = out + String::Format("%s|begin|%d|end|%d\n", tag, begin, end);
        return;
    }

    walk->First(walked);
    while (true) {
        Integer runStart = -1, runLimit = -1;
        it->GetRunStart(runStart);
        it->GetRunLimit(runLimit);
        String marks = MarksAt(it.Get());
        out = out + String::Format("%s|run|%d|%d|%s\n", tag, runStart, runLimit, marks.string());
        Integer end = -1;
        walk->GetEndIndex(end);
        if (runLimit >= end) {
            break;
        }
        walk->SetIndex(runLimit, nullptr);
    }

    for (Integer i = 0; i < len; i++) {
        walk->SetIndex(i, nullptr);
        String marks = MarksAt(it.Get());
        Integer runStart = -1, runLimit = -1, markStart = -1, markLimit = -1;
        it->GetRunStart(runStart);
        it->GetRunLimit(runLimit);
        it->GetRunStart(TheLANGUAGE().Get(), markStart);
        it->GetRunLimit(TheLANGUAGE().Get(), markLimit);
        out = out + String::Format("%s|at|%d|%s|%d|%d|%d|%d\n", tag, i, marks.string(),
                                   runStart, runLimit, markStart, markLimit);
    }

    Array<IAttributedCharacterIterator::IAttribute*> onlyOne(1);
    onlyOne.Set(0, TheLANGUAGE().Get());
    AutoPtr<IAttributedCharacterIterator> view;
    as->GetIterator(onlyOne, view);
    AutoPtr<ICharacterIterator> vwalk = ICharacterIterator::Probe(view);
    vwalk->First(walked);
    while (true) {
        Integer runStart = -1, runLimit = -1;
        view->GetRunStart(runStart);
        view->GetRunLimit(runLimit);
        String marks = MarksAt(view.Get());
        out = out + String::Format("%s|onlyA|%d|%d|%s\n", tag, runStart, runLimit, marks.string());
        Integer end = -1;
        vwalk->GetEndIndex(end);
        if (runLimit >= end) {
            break;
        }
        vwalk->SetIndex(runLimit, nullptr);
    }
}

String DumpOf(
    /* [in] */ const char* tag,
    /* [in] */ const String& text,
    /* [in] */ Integer spec)
{
    String out;
    DumpTheRuns(tag, text, spec, out);
    return out;
}

}  // namespace

/**
 * The runs of marks, what stands at each index, and the view of one mark, for
 * six shapes of text: nothing at all, one mark over half of it, two marks one
 * of which sits inside the other, two kinds of mark that overlap, one mark put
 * in twice so that the neighbouring runs hold the same, and one mark written
 * over by another.
 *
 * What stands in the table is what java answers for the same six, taken from a
 * program run on the JDK.
 */
TEST(AttributedStringTest, WhatJavaAnswersForTheseRunsOfMarks)
{
    static const char* const WHAT_JAVA_ANSWERS[] = {
    "s0|len|0",
    "s0|begin|0|end|0",
    "s1|len|10",
    "s1|run|0|5|A=x",
    "s1|run|5|10|-",
    "s1|at|0|A=x|0|5|0|5",
    "s1|at|1|A=x|0|5|0|5",
    "s1|at|2|A=x|0|5|0|5",
    "s1|at|3|A=x|0|5|0|5",
    "s1|at|4|A=x|0|5|0|5",
    "s1|at|5|-|5|10|5|10",
    "s1|at|6|-|5|10|5|10",
    "s1|at|7|-|5|10|5|10",
    "s1|at|8|-|5|10|5|10",
    "s1|at|9|-|5|10|5|10",
    "s1|onlyA|0|5|A=x",
    "s1|onlyA|5|10|-",
    "s2|len|10",
    "s2|run|0|2|A=x",
    "s2|run|2|4|A=x,B=p",
    "s2|run|4|10|A=x",
    "s2|at|0|A=x|0|2|0|10",
    "s2|at|1|A=x|0|2|0|10",
    "s2|at|2|A=x,B=p|2|4|0|10",
    "s2|at|3|A=x,B=p|2|4|0|10",
    "s2|at|4|A=x|4|10|0|10",
    "s2|at|5|A=x|4|10|0|10",
    "s2|at|6|A=x|4|10|0|10",
    "s2|at|7|A=x|4|10|0|10",
    "s2|at|8|A=x|4|10|0|10",
    "s2|at|9|A=x|4|10|0|10",
    "s2|onlyA|0|2|A=x",
    "s2|onlyA|2|4|A=x,B=p",
    "s2|onlyA|4|10|A=x",
    "s3|len|6",
    "s3|run|0|1|-",
    "s3|run|1|2|A=x",
    "s3|run|2|3|A=x,B=q",
    "s3|run|3|5|B=q",
    "s3|run|5|6|-",
    "s3|at|0|-|0|1|0|1",
    "s3|at|1|A=x|1|2|1|3",
    "s3|at|2|A=x,B=q|2|3|1|3",
    "s3|at|3|B=q|3|5|3|6",
    "s3|at|4|B=q|3|5|3|6",
    "s3|at|5|-|5|6|3|6",
    "s3|onlyA|0|1|-",
    "s3|onlyA|1|2|A=x",
    "s3|onlyA|2|3|A=x,B=q",
    "s3|onlyA|3|5|B=q",
    "s3|onlyA|5|6|-",
    "s4|len|5",
    "s4|run|0|2|A=x",
    "s4|run|2|5|A=x",
    "s4|at|0|A=x|0|2|0|5",
    "s4|at|1|A=x|0|2|0|5",
    "s4|at|2|A=x|2|5|0|5",
    "s4|at|3|A=x|2|5|0|5",
    "s4|at|4|A=x|2|5|0|5",
    "s4|onlyA|0|2|A=x",
    "s4|onlyA|2|5|A=x",
    "s5|len|4",
    "s5|run|0|4|A=y",
    "s5|at|0|A=y|0|4|0|4",
    "s5|at|1|A=y|0|4|0|4",
    "s5|at|2|A=y|0|4|0|4",
    "s5|at|3|A=y|0|4|0|4",
    "s5|onlyA|0|4|A=y"
    };
    const Integer lines = (Integer)(sizeof(WHAT_JAVA_ANSWERS) / sizeof(WHAT_JAVA_ANSWERS[0]));

    struct AShape {
        const char* mTag;
        const char* mText;
        Integer mSpec;
    };
    const AShape shapes[] = {
        {"s0", "", 0},
        {"s1", "0123456789", 1},
        {"s2", "0123456789", 2},
        {"s3", "012345", 3},
        {"s4", "01234", 4},
        {"s5", "0123", 5},
    };

    Integer at = 0;
    for (Integer i = 0; i < 6; i++) {
        String got = DumpOf(shapes[i].mTag, String(shapes[i].mText), shapes[i].mSpec);
        Integer from = 0;
        while (true) {
            Integer to = got.IndexOf("\n", from);
            if (to < 0) {
                break;
            }
            String line = got.Substring(from, to);
            ASSERT_LT(at, lines) << "more lines than java answers";
            EXPECT_STREQ(WHAT_JAVA_ANSWERS[at], line.string()) << "line " << at;
            at++;
            from = to + 1;
        }
    }
    EXPECT_EQ(lines, at) << "every line of what java answers is in the table";
}
