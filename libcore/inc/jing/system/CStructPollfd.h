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

#ifndef JING_SYSTEM_CSTRUCTPOLLFD_H_
#define JING_SYSTEM_CSTRUCTPOLLFD_H_

#include "jing.system.IStructPollfd.h"
#include "_jing_system_CStructPollfd.h"
#include "como.io.IFileDescriptor.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructPollfd), public Object, public IStructPollfd {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
        /* [in] */ como::io::IFileDescriptor* fd,
        /* [in] */ Short events,
        /* [in] */ Short revents);

    ECode GetFd(
        /* [out] */ AutoPtr<como::io::IFileDescriptor>& fd) override;

    ECode SetFd(
        /* [in] */ como::io::IFileDescriptor* fd) override;

    ECode GetEvents(
        /* [out] */ Short* events) override;

    ECode SetEvents(
        /* [in] */ Short events) override;

    ECode GetRevents(
        /* [out] */ Short* revents) override;

    ECode SetRevents(
        /* [in] */ Short revents) override;

private:
    /** The file descriptor to poll. */
    AutoPtr<como::io::IFileDescriptor> mFd;

    /** The events we're interested in. */
    Short mEvents;

    /** The events that actually occurred. */
    Short mRevents;
};

}  // namespace system
}  // namespace jing

#endif  // JING_SYSTEM_CSTRUCTPOLLFD_H_
