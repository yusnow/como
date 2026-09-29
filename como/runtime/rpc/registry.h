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

#ifndef __COMO_REGISTRY_H__
#define __COMO_REGISTRY_H__

#include "comointfs.h"

namespace como {

extern ECode RegisterExportObject(
    /* [in] */ RPCType type,
    /* [in] */ IObject* object,
    /* [in] */ IStub* stub,
    /* [in] */ Long value);

extern ECode UnregisterExportObject(
    /* [in] */ RPCType type,
    /* [in] */ IObject* object);

extern ECode UnregisterExportObjectById(
    /* [in] */ RPCType type,
    /* [in] */ Long id);

extern ECode FindExportObject(
    /* [in] */ RPCType type,
    /* [in] */ IObject* object,
    /* [out] */ AutoPtr<IStub>& stub);

extern ECode FindExportObject(
    /* [in] */ RPCType type,
    /* [in] */ IInterfacePack* ipack,
    /* [out] */ AutoPtr<IStub>& stub);

extern ECode RegisterImportObject(
    /* [in] */ RPCType type,
    /* [in] */ IInterfacePack* ipack,
    /* [in] */ IObject* object,
    /* [in] */ Long value);

extern ECode UnregisterImportObject(
    /* [in] */ RPCType type,
    /* [in] */ IInterfacePack* ipack);

extern ECode FindImportObject(
    /* [in] */ RPCType type,
    /* [in] */ IInterfacePack* ipack,
    /* [out] */ AutoPtr<IObject>& object);

extern ECode UnregisterImportObjectById(
    /* [in] */ RPCType type,
    /* [in] */ Long id);

/**
 * What is put on the export table as a service is put there to stay until the
 * process that put it there is done with it, and not until the first caller
 * lets go of it: a service is asked for by name by every client that comes
 * along, and a client that is finished with it says so with Object_Release /
 * ReleasePeer. Taking the service off the table when that happens leaves every
 * client that comes after unable to resolve the name, while the service itself
 * is still up and still answering the callers it already has.
 *
 * So which ids on the table are services is written down here, and taken off
 * the table by whoever put them on - not by a caller letting go.
 */
extern void MarkExportObjectAsService(
    /* [in] */ RPCType type,
    /* [in] */ Long id);

extern Boolean IsExportObjectService(
    /* [in] */ RPCType type,
    /* [in] */ Long id);

extern ECode WalkExportObject(
    /* [in] */ RPCType type,
    /* [out] */ String& strBuffer);

extern ECode WalkImportObject(
    /* [in] */ RPCType type,
    /* [out] */ String& strBuffer);

} // namespace como

#endif // __COMO_REGISTRY_H__
