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

#ifndef __COMO_TEST_PROPERTY_CDATASERVICE_H__
#define __COMO_TEST_PROPERTY_CDATASERVICE_H__

#include <atomic>
#include <map>
#include <mutex>

#include <comoapi.h>
#include <comoobj.h>
#include "_como_test_property_CDataService.h"

namespace como {
namespace test {
namespace property {

/**
 * The table two language runtimes share.
 *
 * Everything a caller can see is kept here: the numbers, how many calls this
 * object has served, and which object it is. Two callers holding the same
 * interface reference are looking at this - one instance, one table, one
 * counter - which is the whole of what the cross-runtime tests are about.
 *
 * The numbers are guarded by a mutex of the object's own and the call count is
 * atomic, because an IProperty being thread safe says nothing about what it
 * keeps: that is this class's promise to make.
 */
Coclass(CDataService)
    , public Object
    , public IDataService
{
public:
    CDataService();

    ~CDataService();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor();

    ECode SetValue(
        /* [in] */ Integer key,
        /* [in] */ Integer value) override;

    ECode GetValue(
        /* [in] */ Integer key,
        /* [out] */ Integer& value) override;

    ECode Increment(
        /* [in] */ Integer key,
        /* [out] */ Integer& newValue) override;

    ECode GetCallCount(
        /* [out] */ Long& count) override;

    ECode GetObjectIdentity(
        /* [out] */ Long& identity) override;

    ECode GetLiveCount(
        /* [out] */ Integer& count) override;

private:
    /* Every method is a call; this is the one place that counts them. */
    Long NoteCall();

    std::map<Integer, Integer> mValues;
    std::mutex                 mLock;
    std::atomic<Long>          mCalls;
};

}  // namespace property
}  // namespace test
}  // namespace como

#endif  // __COMO_TEST_PROPERTY_CDATASERVICE_H__
