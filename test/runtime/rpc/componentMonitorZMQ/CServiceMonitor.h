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

#ifndef __COMO_TEST_RPC_CSERVICEMONITOR_H__
#define __COMO_TEST_RPC_CSERVICEMONITOR_H__

#include <comoobj.h>
#include "_como_test_rpc_CServiceMonitor.h"

namespace como {
namespace test {
namespace rpc {

/**
 * The coclass of this one says it is to be watched (const Long monitor in
 * ServiceMonitor.cdl). Nothing of that is said here: it is said of the coclass,
 * and it is the runtime that asks the coclass about it.
 */
Coclass(CServiceMonitor)
    , public Object
    , public IServiceMonitor
{
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode TestMethod1(
        /* [in] */ Integer arg1,
        /* [out] */ Integer& result1) override;

    ECode GetValue(
        /* [out] */ Integer& value) override;
};

} // namespace rpc
} // namespace test
} // namespace como

#endif // __COMO_TEST_RPC_CSERVICEMONITOR_H__
