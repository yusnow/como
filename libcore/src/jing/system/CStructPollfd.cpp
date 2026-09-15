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

#include "jing/system/CStructPollfd.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructPollfd, Object, IStructPollfd);

COMO_OBJECT_IMPL(CStructPollfd);

ECode CStructPollfd::Constructor(
    /* [in] */ como::io::IFileDescriptor* fd,
    /* [in] */ Short events,
    /* [in] */ Short revents)
{
    mFd = fd;
    mEvents = events;
    mRevents = revents;
    return NOERROR;
}

ECode CStructPollfd::GetFd(
    /* [out] */ AutoPtr<como::io::IFileDescriptor>& fd)
{
    fd = mFd;
    return NOERROR;
}

ECode CStructPollfd::SetFd(
    /* [in] */ como::io::IFileDescriptor* fd)
{
    mFd = fd;
    return NOERROR;
}

ECode CStructPollfd::GetEvents(
    /* [out] */ Short* events)
{
    VALIDATE_NOT_NULL(events);
    *events = mEvents;
    return NOERROR;
}

ECode CStructPollfd::SetEvents(
    /* [in] */ Short events)
{
    mEvents = events;
    return NOERROR;
}

ECode CStructPollfd::GetRevents(
    /* [out] */ Short* revents)
{
    VALIDATE_NOT_NULL(revents);
    *revents = mRevents;
    return NOERROR;
}

ECode CStructPollfd::SetRevents(
    /* [in] */ Short revents)
{
    mRevents = revents;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
