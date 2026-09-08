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

#include "CMethodIdTester.h"

#include <cstdio>

namespace como {
namespace test {
namespace reflection {

COMO_INTERFACE_IMPL_1(CMethodIdTester, Object, IMethodIdTest);
COMO_OBJECT_IMPL(CMethodIdTester);

CMethodIdTester::CMethodIdTester()
{
    printf("==== call CMethodIdTester() ====\n");
}

CMethodIdTester::~CMethodIdTester()
{
    printf("==== call ~CMethodIdTester() ====\n");
}

ECode CMethodIdTester::Constructor()
{
    printf("==== call CMethodIdTester::Constructor() ====\n");
    return NOERROR;
}

ECode CMethodIdTester::Constructor(
    /* [in] */ Integer init)
{
    printf("==== call CMethodIdTester::Constructor(init:%d) ====\n", init);
    return NOERROR;
}

ECode CMethodIdTester::Add(
    /* [in] */ Integer x,
    /* [in] */ Integer y,
    /* [out] */ Integer& sum)
{
    printf("==== call CMethodIdTester::Add(x:%d y:%d sum addr:%p) ====\n", x, y, &sum);
    sum = x + y;
    return NOERROR;
}

ECode CMethodIdTester::Add(
    /* [in] */ Double x,
    /* [in] */ Double y,
    /* [out] */ Double& sum)
{
    printf("==== call CMethodIdTester::Add(x:%f y:%f sum addr:%p) ====\n", x, y, &sum);
    sum = x + y;
    return NOERROR;
}

}
}
}
