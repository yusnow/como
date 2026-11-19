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

#include "CDataService.h"

namespace como {
namespace test {
namespace property {

namespace {

/*
 * How many of these objects are alive in the process.
 *
 * It is the only evidence a lifecycle test can have that "the last reference
 * was released" is true rather than hoped for, so it is counted where
 * destructors run: made in the constructor, given back in the destructor.
 */
std::atomic<Integer>& Live()
{
    static std::atomic<Integer> live(0);
    return live;
}

}  // namespace

COMO_INTERFACE_IMPL_1(CDataService, Object, IDataService);
COMO_OBJECT_IMPL(CDataService);

CDataService::CDataService()
    : mCalls(0)
{
    Live().fetch_add(1);
}

CDataService::~CDataService()
{
    Live().fetch_sub(1);
}

ECode CDataService::Constructor()
{
    NoteCall();
    return NOERROR;
}

Long CDataService::NoteCall()
{
    return mCalls.fetch_add(1) + 1;
}

ECode CDataService::SetValue(
    /* [in] */ Integer key,
    /* [in] */ Integer value)
{
    NoteCall();

    std::lock_guard<std::mutex> guard(mLock);
    mValues[key] = value;
    return NOERROR;
}

ECode CDataService::GetValue(
    /* [in] */ Integer key,
    /* [out] */ Integer& value)
{
    NoteCall();

    std::lock_guard<std::mutex> guard(mLock);
    std::map<Integer, Integer>::iterator it = mValues.find(key);
    if (it == mValues.end()) {
        return E_NOT_FOUND_EXCEPTION;
    }

    value = it->second;
    return NOERROR;
}

ECode CDataService::Increment(
    /* [in] */ Integer key,
    /* [out] */ Integer& newValue)
{
    NoteCall();

    std::lock_guard<std::mutex> guard(mLock);
    std::map<Integer, Integer>::iterator it = mValues.find(key);
    if (it == mValues.end()) {
        newValue = 1;
        mValues[key] = 1;
        return NOERROR;
    }

    newValue = it->second + 1;
    it->second = newValue;
    return NOERROR;
}

ECode CDataService::GetCallCount(
    /* [out] */ Long& count)
{
    // This call is one of them, which is what "itself included" means.
    count = NoteCall();
    return NOERROR;
}

ECode CDataService::GetObjectIdentity(
    /* [out] */ Long& identity)
{
    NoteCall();
    identity = (Long)reinterpret_cast<size_t>(this);
    return NOERROR;
}

ECode CDataService::GetLiveCount(
    /* [out] */ Integer& count)
{
    NoteCall();
    count = Live().load();
    return NOERROR;
}

}  // namespace property
}  // namespace test
}  // namespace como
