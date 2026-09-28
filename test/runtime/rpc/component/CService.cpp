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

#include <unistd.h>
#include "CService.h"
#include "CTestObject.h"
#include "CParcelableTestObject.h"

namespace como {
namespace test {
namespace rpc {

COMO_INTERFACE_IMPL_1(CService, Object, IService);
COMO_OBJECT_IMPL(CService);

CService::CService()
{}

CService::~CService()
{}

ECode CService::TestMethod1(
    /* [in] */ Integer arg1,
    /* [out] */ Integer& result1)
{
    result1 = arg1;
    return NOERROR;
}

ECode CService::TestMethod2(
    /* [in] */ Integer arg1,
    /* [in] */ Long arg2,
    /* [in] */ Boolean arg3,
    /* [in] */ Char arg4,
    /* [in] */ Short arg5,
    /* [in] */ Double arg6,
    /* [in] */ Float arg7,
    /* [in] */ Integer arg8,
    /* [in] */ Float arg9,
    /* [in] */ Double arg10,
    /* [in] */ Double arg11,
    /* [in] */ Float arg12,
    /* [in] */ Float arg13,
    /* [in] */ Double arg14,
    /* [in] */ Double arg15,
    /* [in] */ Float arg16,
    /* [out] */ Integer& result1,
    /* [out] */ Long& result2,
    /* [out] */ Boolean& result3,
    /* [out] */ Char& result4,
    /* [out] */ Short& result5,
    /* [out] */ Double& result6,
    /* [out] */ Float& result7,
    /* [out] */ Integer& result8,
    /* [out] */ Float& result9,
    /* [out] */ Double& result10,
    /* [out] */ Double& result11,
    /* [out] */ Float& result12,
    /* [out] */ Float& result13,
    /* [out] */ Double& result14,
    /* [out] */ Double& result15,
    /* [out] */ Float& result16)
{
    result1 = arg1;
    result2 = arg2;
    result3 = arg3;
    result4 = arg4;
    result5 = arg5;
    result6 = arg6;
    result7 = arg7;
    result8 = arg8;
    result9 = arg9;
    result10 = arg10;
    result11 = arg11;
    result12 = arg12;
    result13 = arg13;
    result14 = arg14;
    result15 = arg15;
    result16 = arg16;
    return NOERROR;
}

ECode CService::TestMethod3(
    /* [in] */ Integer arg1,
    /* [in] */ const String& arg2,
    /* [out] */ Integer& result1,
    /* [out] */ String& result2)
{
    result1 = arg1;
    result2 = arg2;
    return NOERROR;
}

ECode CService::TestMethod4(
    /* [out] */ AutoPtr<ITestInterface>& obj)
{
    return CTestObject::New(IID_ITestInterface, (IInterface**)&obj);
}

ECode CService::TestMethod5(
    /* [out] */ AutoPtr<ITestInterface>& obj)
{
    return CParcelableTestObject::New(IID_ITestInterface, (IInterface**)&obj);
}

ECode CService::TestMethod6(
    /* [in] */ const Array<Integer>& arg1,
    /* [out] */ Array<Integer>* result1)
{
    if (nullptr == result1) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Long size = arg1.GetLength();
    result1->Alloc(size);
    for (Long i = 0;  i < size;  i++) {
        (*result1)[i] = arg1[size - i - 1];
    }
    return NOERROR;
}

ECode CService::TestMethod7(
    /* [in] */ StressEnum arg1,
    /* [out] */ Integer& result1,
    /* [out] */ String& result2)
{
    static const char* NAMES[] = { "Zero", "One", "Two", "Three" };

    Integer value = (Integer)arg1;
    if ((value < 0) || (value >= (Integer)(sizeof(NAMES) / sizeof(NAMES[0])))) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    result1 = value;
    result2 = NAMES[value];
    return NOERROR;
}

ECode CService::TestMethod9(
    /* [in] */ const Array<String>& arg1,
    /* [out] */ Integer& result1,
    /* [out] */ String& result2)
{
    Long size = arg1.GetLength();
    result1 = (Integer)size;
    result2 = (size > 0) ? arg1[size - 1] : String("");
    return NOERROR;
}

ECode CService::TestMethod10(
    /* [in] */ Integer arg1,
    /* [out] */ Integer& result1)
{
    if ((arg1 > 0) && (arg1 <= 60 * 1000)) {
        usleep((useconds_t)arg1 * 1000);
    }
    result1 = arg1;
    return NOERROR;
}

}
}
}
