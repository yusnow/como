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

#include "comort/system/CSocketTagger.h"
#include "comort/system/SocketTagger.h"
#include <comolog.h>

namespace comort {
namespace system {

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(CSocketTagger, Object, ISocketTagger);

COMO_OBJECT_IMPL(CSocketTagger);

ECode CSocketTagger::Tag(
    /* [in] */ IFileDescriptor* socketDescriptor)
{
    AutoPtr<ISocketTagger> tagger = SocketTagger::Get();
    if (nullptr == tagger) {
        Logger::E("CSocketTagger", "tagger == null");
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return tagger->Tag(socketDescriptor);
}

ECode CSocketTagger::Tag(
    /* [in] */ IDatagramSocket* socket)
{
    AutoPtr<ISocketTagger> tagger = SocketTagger::Get();
    if (nullptr == tagger) {
        Logger::E("CSocketTagger", "tagger == null");
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return tagger->Tag(socket);
}

ECode CSocketTagger::Tag(
    /* [in] */ ISocket* socket)
{
    AutoPtr<ISocketTagger> tagger = SocketTagger::Get();
    if (nullptr == tagger) {
        Logger::E("CSocketTagger", "tagger == null");
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return tagger->Tag(socket);
}

ECode CSocketTagger::Untag(
    /* [in] */ IFileDescriptor* socketDescriptor)
{
    AutoPtr<ISocketTagger> tagger = SocketTagger::Get();
    if (nullptr == tagger) {
        Logger::E("CSocketTagger", "tagger == null");
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return tagger->Untag(socketDescriptor);
}

ECode CSocketTagger::Untag(
    /* [in] */ IDatagramSocket* socket)
{
    AutoPtr<ISocketTagger> tagger = SocketTagger::Get();
    if (nullptr == tagger) {
        Logger::E("CSocketTagger", "tagger == null");
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return tagger->Untag(socket);
}

ECode CSocketTagger::Untag(
    /* [in] */ ISocket* socket)
{
    AutoPtr<ISocketTagger> tagger = SocketTagger::Get();
    if (nullptr == tagger) {
        Logger::E("CSocketTagger", "tagger == null");
        return como::E_OUT_OF_MEMORY_ERROR;
    }

    return tagger->Untag(socket);
}

}  // namespace system
}  // namespace comort
