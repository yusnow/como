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

#include "como.util.CArrayList.h"
#include "como.util.CLinkedList.h"
#include "como.util.CVector.h"
#include "como.util.IArrayList.h"
#include "como.util.ILinkedList.h"
#include "como.util.IRandomAccess.h"
#include "como.util.IVector.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::util::CArrayList;
using como::util::CLinkedList;
using como::util::CVector;
using como::util::IArrayList;
using como::util::IID_IArrayList;
using como::util::IID_ILinkedList;
using como::util::IID_IVector;
using como::util::ILinkedList;
using como::util::IRandomAccess;
using como::util::IVector;

TEST(RandomAccessTest, TestArrayListIsRandomAccess)
{
    AutoPtr<IArrayList> list;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&list));
    EXPECT_TRUE(list != nullptr);
    EXPECT_NE(nullptr, IRandomAccess::Probe(list.Get()));
}

TEST(RandomAccessTest, TestVectorIsRandomAccess)
{
    AutoPtr<IVector> vector;
    EXPECT_EQ(NOERROR, CVector::New(IID_IVector, (IInterface**)&vector));
    EXPECT_TRUE(vector != nullptr);
    EXPECT_NE(nullptr, IRandomAccess::Probe(vector.Get()));
}

TEST(RandomAccessTest, TestLinkedListIsNotRandomAccess)
{
    AutoPtr<ILinkedList> list;
    EXPECT_EQ(NOERROR, CLinkedList::New(IID_ILinkedList, (IInterface**)&list));
    EXPECT_TRUE(list != nullptr);
    EXPECT_EQ(nullptr, IRandomAccess::Probe(list.Get()));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
