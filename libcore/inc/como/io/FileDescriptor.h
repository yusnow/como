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

#ifndef COMO_IO_FILEDESCRIPTOR_H_
#define COMO_IO_FILEDESCRIPTOR_H_

#include "como/core/SyncObject.h"
#include "como.io.IFileDescriptor.h"
#include <comosp.h>

using como::core::SyncObject;

namespace como {
namespace io {

class COM_PUBLIC FileDescriptor
    : public SyncObject
    , public IFileDescriptor
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ Integer descriptor);

    static AutoPtr<IFileDescriptor> GetIN();

    static AutoPtr<IFileDescriptor> GetOUT();

    static AutoPtr<IFileDescriptor> GetERR();

    ECode Valid(
        /* [out] */ Boolean& valid) override;

    ECode Sync() override;

    ECode GetInt(
        /* [out] */ Integer& fd) override;

    ECode SetInt(
        /* [in] */ Integer fd) override;

    ECode IsSocket(
        /* [out] */ Boolean& socket) override;

private:
    static AutoPtr<IFileDescriptor> DupFd(
        /* [in] */ Integer fd);

private:
    Integer mDescriptor;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_FILEDESCRIPTOR_H_
