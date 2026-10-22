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

#ifndef COMORT_SYSTEM_CSOCKETTAGGER_H_
#define COMORT_SYSTEM_CSOCKETTAGGER_H_

#include "como.io.IFileDescriptor.h"
#include "como.net.IDatagramSocket.h"
#include "como.net.ISocket.h"
#include "comort.system.ISocketTagger.h"
#include "_comort_system_CSocketTagger.h"
#include <comoobj.h>

using como::io::IFileDescriptor;
using como::net::IDatagramSocket;
using como::net::ISocket;

namespace comort {
namespace system {

/**
 * The tagger a caller asks to mark a socket, the counterpart of
 * dalvik.system.SocketTagger, see libcore/luni dalvik/system/SocketTagger.java.
 *
 * There is one tagger for the whole program, and this answers for it rather
 * than being one of its own: what is marked, and what a mark is worth, stays
 * the business of whichever tagger the program has stated.
 */
Coclass(CSocketTagger), public Object, public ISocketTagger {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Tag(
        /* [in] */ IFileDescriptor* socketDescriptor) override;

    ECode Tag(
        /* [in] */ IDatagramSocket* socket) override;

    ECode Tag(
        /* [in] */ ISocket* socket) override;

    ECode Untag(
        /* [in] */ IFileDescriptor* socketDescriptor) override;

    ECode Untag(
        /* [in] */ IDatagramSocket* socket) override;

    ECode Untag(
        /* [in] */ ISocket* socket) override;
};

}  // namespace system
}  // namespace comort

#endif  // COMORT_SYSTEM_CSOCKETTAGGER_H_
