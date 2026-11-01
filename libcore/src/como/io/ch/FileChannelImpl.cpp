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

#include "como/io/CFileChannel.h"
#include "como/io/ch/FileChannelImpl.h"

using como::io::CFileChannel;
using como::io::channels::IID_IFileChannel;

namespace como {
namespace io {
namespace ch {

AutoPtr<IFileChannel> FileChannelImpl::Open(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const String& path,
    /* [in] */ Boolean readable,
    /* [in] */ Boolean writable,
    /* [in] */ IInterface* parent)
{
    return Open(fd, path, readable, writable, false, parent);
}

AutoPtr<IFileChannel> FileChannelImpl::Open(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ const String& path,
    /* [in] */ Boolean readable,
    /* [in] */ Boolean writable,
    /* [in] */ Boolean append,
    /* [in] */ IInterface* parent)
{
    if (nullptr == fd) {
        return nullptr;
    }
    AutoPtr<IFileChannel> channel;
    CFileChannel::New(fd, readable, writable, append,
                      IID_IFileChannel, (IInterface**)&channel);
    return channel;
}

}  // namespace ch
}  // namespace io
}  // namespace como
