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

// CDateFormatField stands for one part of a written date: the year, the month,
// the hour and so on. The parts are the ones the working of dates keeps to
// itself - this coclass is written so that no caller may name one of its own,
// and a caller asking for one is given nothing at all.
#include "como.text.CDateFormatField.h"
#include "como.text.IDateFormatField.h"
#include "como.text.IFormatField.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::text::CDateFormatField;
using como::text::IDateFormatField;
using como::text::IFormatField;
using como::text::IID_IDateFormatField;
using como::text::IID_IFormatField;

TEST(DateFormatFieldTest, TheCoclassMakesNothingForACaller)
{
    AutoPtr<IDateFormatField> field;
    CDateFormatField::New(IID_IDateFormatField, (IInterface**)&field);

    // A part of a date is not made by a caller, so nothing at all comes back
    EXPECT_TRUE(field == nullptr);
}

TEST(DateFormatFieldTest, InterfacesAreProbeable)
{
    AutoPtr<IDateFormatField> field;
    CDateFormatField::New(IID_IDateFormatField, (IInterface**)&field);

    EXPECT_TRUE(IDateFormatField::Probe(field) == nullptr);
    EXPECT_TRUE(IFormatField::Probe(field) == nullptr);
    EXPECT_TRUE(IDateFormatField::Probe(nullptr) == nullptr);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
