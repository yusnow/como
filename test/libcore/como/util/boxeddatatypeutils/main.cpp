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

#include "como/util/BoxedDataTypeUtils.h"
#include "como.core.CBoolean.h"
#include "como.core.CByte.h"
#include "como.core.CChar.h"
#include "como.core.CDouble.h"
#include "como.core.CFloat.h"
#include "como.core.CInteger.h"
#include "como.core.CLong.h"
#include "como.core.CShort.h"
#include "como.core.CString.h"
#include "como.core.IBoolean.h"
#include "como.core.IByte.h"
#include "como.core.IChar.h"
#include "como.core.ICharSequence.h"
#include "como.core.IDouble.h"
#include "como.core.IFloat.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.core.IShort.h"
#include "como.util.CTreeMap.h"
#include "como.util.ITreeMap.h"
#include <gtest/gtest.h>

using namespace como;
using namespace como::util;
using como::core::CBoolean;
using como::core::CByte;
using como::core::CChar;
using como::core::CDouble;
using como::core::CFloat;
using como::core::CInteger;
using como::core::CLong;
using como::core::CShort;
using como::core::CString;
using como::core::IBoolean;
using como::core::IByte;
using como::core::IChar;
using como::core::ICharSequence;
using como::core::IDouble;
using como::core::IFloat;
using como::core::IInteger;
using como::core::ILong;
using como::core::IShort;
using como::core::IID_IBoolean;
using como::core::IID_IByte;
using como::core::IID_IChar;
using como::core::IID_ICharSequence;
using como::core::IID_IDouble;
using como::core::IID_IFloat;
using como::core::IID_IInteger;
using como::core::IID_ILong;
using como::core::IID_IShort;
using como::util::BoxedDataTypeUtils;
using como::util::CTreeMap;
using como::util::IID_ITreeMap;
using como::util::ITreeMap;

TEST(BoxedDataTypeUtilsTest, TestNull)
{
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(nullptr) == TypeKind::Unknown);
}

TEST(BoxedDataTypeUtilsTest, TestBoolean)
{
    AutoPtr<IBoolean> box;
    ASSERT_EQ(NOERROR, CBoolean::New(true, IID_IBoolean, (IInterface**)&box));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(box) == TypeKind::Boolean);
}

TEST(BoxedDataTypeUtilsTest, TestByte)
{
    AutoPtr<IByte> box;
    ASSERT_EQ(NOERROR, CByte::New((Byte)127, IID_IByte, (IInterface**)&box));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(box) == TypeKind::Byte);
}

TEST(BoxedDataTypeUtilsTest, TestChar)
{
    AutoPtr<IChar> box;
    ASSERT_EQ(NOERROR, CChar::New((Char)'A', IID_IChar, (IInterface**)&box));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(box) == TypeKind::Char);
}

TEST(BoxedDataTypeUtilsTest, TestShort)
{
    AutoPtr<IShort> box;
    ASSERT_EQ(NOERROR, CShort::New((Short)1000, IID_IShort, (IInterface**)&box));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(box) == TypeKind::Short);
}

TEST(BoxedDataTypeUtilsTest, TestInteger)
{
    AutoPtr<IInteger> box;
    ASSERT_EQ(NOERROR, CInteger::New(42, IID_IInteger, (IInterface**)&box));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(box) == TypeKind::Integer);
}

TEST(BoxedDataTypeUtilsTest, TestLong)
{
    AutoPtr<ILong> box;
    ASSERT_EQ(NOERROR, CLong::New((Long)123456789, IID_ILong, (IInterface**)&box));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(box) == TypeKind::Long);
}

TEST(BoxedDataTypeUtilsTest, TestFloat)
{
    AutoPtr<IFloat> box;
    ASSERT_EQ(NOERROR, CFloat::New((Float)3.14, IID_IFloat, (IInterface**)&box));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(box) == TypeKind::Float);
}

TEST(BoxedDataTypeUtilsTest, TestDouble)
{
    AutoPtr<IDouble> box;
    ASSERT_EQ(NOERROR, CDouble::New((Double)2.71828, IID_IDouble, (IInterface**)&box));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(box) == TypeKind::Double);
}

TEST(BoxedDataTypeUtilsTest, TestString)
{
    AutoPtr<ICharSequence> seq;
    ASSERT_EQ(NOERROR, CString::New(String("Hello COMO"), IID_ICharSequence,
        (IInterface**)&seq));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(seq) == TypeKind::String);
}

TEST(BoxedDataTypeUtilsTest, TestNonBoxObject)
{
    AutoPtr<ITreeMap> map;
    ASSERT_EQ(NOERROR, CTreeMap::New(IID_ITreeMap, (IInterface**)&map));
    EXPECT_TRUE(BoxedDataTypeUtils::GetBoxTypeKind(map) == TypeKind::Unknown);
}
