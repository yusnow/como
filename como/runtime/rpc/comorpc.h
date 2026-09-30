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

#ifndef __COMO_COMORPC_H__
#define __COMO_COMORPC_H__

#include "comointfs.h"
#include "comotypes.h"

namespace como {

constexpr Integer RPC_MAGIC_NUMBER = 0x7a79636f;

EXTERN_C COM_PUBLIC ECode CoCreateParcel(
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IParcel>& parcel);

EXTERN_C COM_PUBLIC ECode CoCreateInterfacePack(
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterfacePack>& ipack);

EXTERN_C COM_PUBLIC ECode CoCreateProxy(
    /* [in] */ IInterfacePack* ipack,
    /* [in] */ RPCType type,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IProxy>& proxy);

EXTERN_C COM_PUBLIC ECode CoCreateStub(
    /* [in] */ IInterface* object,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IStub>& stub);

EXTERN_C COM_PUBLIC ECode CoMarshalInterface(
    /* [in] */ IInterface* object,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterfacePack>& ipack);

EXTERN_C COM_PUBLIC ECode CoUnmarshalInterface(
    /* [in] */ IInterfacePack* ipack,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterface>& object);

EXTERN_C COM_PUBLIC ECode CoUnregisterImportObject(
    /* [in] */ RPCType type,
    /* [in] */ Long channel);

/**
 * Takes an imported object off the registry by the pack it was registered
 * with, which is unlike CoUnregisterImportObject in a way that matters: the
 * pack is the only thing that identifies one registration and not another.
 * An id that is a hash of a proxy answers for whatever proxy happens to sit
 * at the address the hash was taken of, so asking for it to be removed by
 * that can take somebody else's registration off instead of its own.
 */
EXTERN_C COM_PUBLIC ECode CoUnregisterImportObjectByPack(
    /* [in] */ RPCType type,
    /* [in] */ IInterfacePack* ipack);

EXTERN_C COM_PUBLIC ECode CoStopAll();

/**
 * The deadline of the call this thread is making now, in milliseconds: what
 * a channel that can be asked to give up on its own is asked to give up
 * after, so that a call made on the thread that asked for it is bounded in
 * the very same way a call handed to a worker of the pool is.
 *
 * -1 is "nothing was asked for", and every channel then keeps the timeout it
 * has of its own. Set for one call and taken back afterwards - see
 * `CallTimeout` below, which is what sets it.
 */
COM_PUBLIC Integer GetThreadCallTimeoutMs();

/**
 * A deadline of the caller's, held for as long as one call is being made and
 * taken back when it is over, whatever way the call ended.
 *
 * What it is for: a call whose interface declares no timeout is made by the
 * thread that asked for it (see InterfaceProxy::ProxyEntry), because handing
 * it to a worker of the pool costs a wait for a thread to be given it and
 * another to be told the answer is there - two of them for every call, paid
 * by calls that need neither. The worker was what bounded the call: it is
 * waited for until the deadline, and then left to finish on its own. A call
 * made on the caller's own thread has nobody to be waited for, so the
 * deadline is asked of the transport instead, and this is how it gets there.
 */
class COM_PUBLIC CallTimeout
{
public:
    explicit CallTimeout(Integer timeoutMs);
    ~CallTimeout();

private:
    Integer mSaved;
};

/**
 * Whether an array that was read out of a parcel is an array of what the
 * method is written to take.
 *
 * How many elements an array holds, and what kind of element they are, is what
 * the bytes said: a request is written by whoever asks for the call, and a
 * reply by whichever object answered it, and neither of them need be this
 * side. The method the array is given to was written against a declaration -
 * this parameter's - and it reads the elements as the kind that declaration
 * names, one after the other, as many of them as there were said to be.
 *
 * So an array whose bytes name another kind is read as something it is not.
 * One byte to an element where the method reads eight is eight times as many
 * bytes read as the parcel ever held, out of a buffer that was asked for by
 * the one: what is behind it is another argument's, or the object's, or
 * nothing's at all.
 *
 * An array that holds nothing is what it says it holds whatever that is: there
 * is no element to read as another kind.
 */
COM_PUBLIC ECode CheckArrayElementKind(
    /* [in] */ IMetaParameter* param,
    /* [in] */ const Triple& array);

} // namespace como

#endif // __COMO_COMORPC_H__
