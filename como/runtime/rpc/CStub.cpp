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

//=========================================================================
// Copyright (C) 2012 The Elastos Open Source Project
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

#include "comorpc.h"
#include "CStub.h"
#include "registry.h"
#include "reflection/reflHelpers.h"
#include "reflection/CMetaMethod.h"
#include "reflection/CArgumentList.h"
#include "RuntimeMonitor.h"

namespace como {

Integer InterfaceStub::AddRef(
    /* [in] */ HANDLE id)
{
    return 1;
}

Integer InterfaceStub::Release(
    /* [in] */ HANDLE id)
{
    return 1;
}

/**
 * Let go of an array that travelled in a Triple slot; defined below, next to
 * the one place that used to need it. UnmarshalArguments needs it too, for
 * the array it is holding at the moment reading fails: that one has not been
 * given to the list yet, so nothing else gives it back.
 */
static void FreeArraySlot(
    /* [in] */ Triple* t);

ECode InterfaceStub::UnmarshalArguments(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IParcel* argParcel,
    /* [out] */ AutoPtr<IArgumentList>& argList)
{
    ECode ec = method->CreateArgumentList(argList);
    if (FAILED(ec)) {
        return ec;
    }

    Integer iOutParam = 0;
    CArgumentList* cArglist = CArgumentList::From(argList);

    /**
     * Every argument this list is about to be given is one this method's own
     * metadata describes, and it will be asked for in the order and under the
     * kinds the metadata gives - so whether this list has to ask each of them
     * again what it is depends on nothing about this request. It depends on
     * whether the method has been through a whole invocation before, which is
     * the method's own hotness, read here and carried by this list for itself.
     */
    cArglist->mHotCode = CMetaMethod::From(method)->mHotCode;

    CMetaMethod* cMethod = CMetaMethod::From(method);
    Integer N = cMethod->mParameters.GetLength();
    if (N > 0) {
        // Help me to call BuildAllParameters once.
        Integer outArgs;
        method->GetOutArgumentsNumber(outArgs);
    }
    else {
        return NOERROR;
    }

    for (Integer i = 0;  i < N;  i++) {
        IMetaParameter* param = cMethod->mParameters[i];

        AutoPtr<IMetaType> type;
        TypeKind kind;
        IOAttribute ioAttr;

        // just an assignment, needn't to check the return value
        (void)param->GetIOAttribute(ioAttr);
        (void)param->GetType(type);
        (void)type->GetTypeKind(kind);

        if (ioAttr == IOAttribute::IN) {
            switch (kind) {
                case TypeKind::Char: {
                    Char value;
                    ec = argParcel->ReadChar(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadChar error");
                        return ec;
                    }

                    argList->SetInputArgumentOfChar(i, value);
                    break;
                }
                case TypeKind::Byte: {
                    Byte value;
                    ec = argParcel->ReadByte(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadByte error");
                        return ec;
                    }

                    argList->SetInputArgumentOfByte(i, value);
                    break;
                }
                case TypeKind::Short: {
                    Short value;
                    ec = argParcel->ReadShort(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadShort error");
                        return ec;
                    }

                    argList->SetInputArgumentOfShort(i, value);
                    break;
                }
                case TypeKind::Integer: {
                    Integer value;
                    ec = argParcel->ReadInteger(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadInteger error");
                        return ec;
                    }

                    argList->SetInputArgumentOfInteger(i, value);
                    break;
                }
                case TypeKind::Long: {
                    Long value;
                    ec = argParcel->ReadLong(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadLong error");
                        return ec;
                    }

                    argList->SetInputArgumentOfLong(i, value);
                    break;
                }
                case TypeKind::Float: {
                    Float value;
                    ec = argParcel->ReadFloat(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadFloat error");
                        return ec;
                    }

                    argList->SetInputArgumentOfFloat(i, value);
                    break;
                }
                case TypeKind::Double: {
                    Double value;
                    ec = argParcel->ReadDouble(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadDouble error");
                        return ec;
                    }

                    argList->SetInputArgumentOfDouble(i, value);
                    break;
                }
                case TypeKind::Boolean: {
                    Boolean value;
                    ec = argParcel->ReadBoolean(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadBoolean error");
                        return ec;
                    }

                    argList->SetInputArgumentOfBoolean(i, value);
                    break;
                }
                case TypeKind::String: {
                    String* value = new String();
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "new String() error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    ec = argParcel->ReadString(*value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadString error");
                        /**
                         * What the list is given is this String, and what
                         * gives it back is MarshalResults - but the list is
                         * given it only below, so a request that ends here
                         * has a String of its own that nobody knows about.
                         */
                        delete value;
                        return ec;
                    }

                    argList->SetInputArgumentOfString(i, *value);
                    break;
                }
                case TypeKind::ECode: {
                    ECode value;
                    ec = argParcel->ReadECode(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadECode error");
                        return ec;
                    }

                    argList->SetInputArgumentOfECode(i, value);
                    break;
                }
                case TypeKind::Enum: {
                    Integer value;
                    ec = argParcel->ReadEnumeration(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadEnumeration error");
                        return ec;
                    }

                    argList->SetInputArgumentOfEnumeration(i, value);
                    break;
                }
                case TypeKind::Array: {
                    Triple* t = new Triple();
                    if (nullptr == t) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "new Triple() error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    ec = argParcel->ReadArray(t);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadArray error");
                        /**
                         * The slot is this side's own until the list is given
                         * it below. Reading can have got as far as asking for
                         * room for the elements before it failed, so what is
                         * given back here is the slot and what it holds.
                         */
                        FreeArraySlot(t);
                        delete t;
                        return ec;
                    }

                    ec = CheckArrayElementKind(param, *t);
                    if (FAILED(ec)) {
                        FreeArraySlot(t);
                        delete t;
                        return ec;
                    }

                    argList->SetInputArgumentOfArray(i, *t);
                    break;
                }
                case TypeKind::Interface: {
                    AutoPtr<IInterface> value;
                    ec = argParcel->ReadInterface(value);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadInterface error");
                        return ec;
                    }

                    argList->SetInputArgumentOfInterface(i, value);

                    //@ `REFCOUNT`
                    // MarshalResults/UnmarshalArguments organization is equivalent to an
                    // intermediary. The intermediary holds the reference count of the
                    // object. Because the parameter and result conversion of COMO is not
                    // managed by the C++ scope, the intermediary needs to manage itself.
                    // The correctness of the reference data can be guaranteed only when
                    // the control is handed over to the caller or callee

                    // UnmarshalArguments, IN, parameter
                    REFCOUNT_ADD(value);
                    break;
                }
                case TypeKind::CoclassID:
                case TypeKind::ComponentID:
                case TypeKind::InterfaceID:
                case TypeKind::HANDLE:
                case TypeKind::Triple:
                default: {
                    AutoPtr<IMetaType> type;
                    (void)param->GetType(type);
                    Logger::E("InterfaceStub::UnmarshalArguments",
                                    "Invalid [in] type(%s), param index: %d.\n",
                                    TypeKindHelper::GetTypeName(kind), i);
                    return E_ILLEGAL_ARGUMENT_EXCEPTION;
                }
            }
        }
        else if ((ioAttr == IOAttribute::IN_OUT) || (ioAttr == IOAttribute::OUT)) {
            switch (kind) {
                case TypeKind::Char: {
                    //@ `SMALL_PARAM_BUFFER`
                    //
                    // The [out] parameter whose size is less than Long is
                    // directly stored in GetOutParamBuffer(),
                    // CArgumentList::mOutParameterBuffer
                    //Char* value = new Char;
                    Char* value = (Char*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(Char)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadChar(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadChar error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfChar(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Byte: {
                    // `SMALL_PARAM_BUFFER`
                    //Byte* value = new Byte;
                    Byte* value = (Byte*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(Byte)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadByte(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadByte error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfByte(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Short: {
                    // `SMALL_PARAM_BUFFER`
                    //Short* value = new Short;
                    Short* value = (Short*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(Short)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadShort(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadShort error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfShort(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Integer: {
                    // `SMALL_PARAM_BUFFER`
                    //Integer* value = new Integer;
                    Integer* value = (Integer*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                            "(Integer)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadInteger(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadInteger error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfInteger(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Long: {
                    // `SMALL_PARAM_BUFFER`
                    //Long* value = new Long;
                    Long* value = cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(Long)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadLong(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadLong error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfLong(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Float: {
                    // `SMALL_PARAM_BUFFER`
                    //Float* value = new Float;
                    Float* value = (Float*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(Float)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadFloat(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadFloat error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfFloat(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Double: {
                    // `SMALL_PARAM_BUFFER`
                    //Double* value = new Double;
                    Double* value = (Double*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(Double)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadDouble(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadDouble error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfDouble(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Boolean: {
                    // `SMALL_PARAM_BUFFER`
                    //Boolean* value = new Boolean;
                    Boolean* value = (Boolean*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(Boolean)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadBoolean(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadBoolean error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfBoolean(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::String: {
                    String* value = new String();
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "new String() error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadString(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadString error");
                            // Not given to the list yet: nobody gives it back.
                            delete value;
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfString(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::ECode: {
                    // `SMALL_PARAM_BUFFER`
                    //ECode* value = new ECode;
                    ECode* value = (ECode*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(ECode)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadECode(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadECode error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfECode(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Enum: {
                    // `SMALL_PARAM_BUFFER`
                    //Integer* value = new Integer;
                    Integer* value = (Integer*)cArglist->GetOutParamBuffer(iOutParam++);
                    if (nullptr == value) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                "(Enum)GetOutParamBuffer error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadEnumeration(*value);
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadEnumeration error");
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfEnumeration(i, reinterpret_cast<HANDLE>(value));
                    break;
                }
                case TypeKind::Array: {
                    Triple* t = new Triple();
                    if (nullptr == t) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "new Triple() error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    // An empty array is passed in, even if it is not of type
                    // IN_OUT(ioAttr == IOAttribute::IN_OUT), because the type of
                    // the array element is to be carried
                    ec = argParcel->ReadArray(t);
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "argParcel->ReadArray error");
                        // The slot, and whatever reading got as far as
                        // asking room for, are still this side's own.
                        FreeArraySlot(t);
                        delete t;
                        return ec;
                    }

                    ec = CheckArrayElementKind(param, *t);
                    if (FAILED(ec)) {
                        FreeArraySlot(t);
                        delete t;
                        return ec;
                    }

                    ec = argList->SetOutputArgumentOfArray(i, reinterpret_cast<HANDLE>(t));
                    if (FAILED(ec)) {
                        Logger::E("InterfaceStub::UnmarshalArguments",
                                                    "SetOutputArgumentOfArray error");
                        // Nobody took the slot, so it and what was read into
                        // it are still this side's own.
                        FreeArraySlot(t);
                        delete t;
                        return ec;
                    }
                    break;
                }
                case TypeKind::Interface: {
                    // initialized to nullptr: it is read back - and, being
                    // read as an AutoPtr, released - before ever being set
                    IInterface** intf = new IInterface*(nullptr);
                    if (nullptr == intf) {
                        Logger::E("InterfaceStub::UnmarshalArguments", "new IInterface* error");
                        return E_OUT_OF_MEMORY_ERROR;
                    }

                    //@ `REFCOUNT`
                    // UnmarshalArguments, OUT/IN_OUT, parameter
                    if (ioAttr == IOAttribute::IN_OUT) {
                        ECode ecInOut = argParcel->ReadInterface(*reinterpret_cast<AutoPtr<IInterface>*>(intf));
                        if (FAILED(ecInOut)) {
                            Logger::E("InterfaceStub::UnmarshalArguments",
                                            "argParcel->ReadInterface error");
                            /**
                             * The place for the object was asked for and is
                             * not the list's yet, and reading may have put an
                             * object in it before it failed - that reference
                             * is this side's to give back, and so is the
                             * place itself.
                             */
                            REFCOUNT_RELEASE(*intf);
                            delete intf;
                            return ecInOut;
                        }
                    }
                    argList->SetOutputArgumentOfInterface(i, reinterpret_cast<HANDLE>(intf));
                    break;
                }
                case TypeKind::CoclassID:
                case TypeKind::ComponentID:
                case TypeKind::InterfaceID:
                case TypeKind::HANDLE:
                case TypeKind::Triple:
                default: {
                    AutoPtr<IMetaType> type;
                    (void)param->GetType(type);
                    Logger::E("CStub",
                        "Invalid [in, out] or [out] type(%d), param index: %d.\n", kind, i);
                    return E_ILLEGAL_ARGUMENT_EXCEPTION;
                }
            }
        }
        else if (ioAttr == IOAttribute::OUT_CALLEE) {
            /**
             * What the callee is given for an argument it looks after is
             * where to leave the answer it made, and not a room this side
             * filled: [out, callee] says the room the answer stands in is
             * asked for by the side that answers.
             *
             * So a slot is asked for - one address wide, which is all an
             * answer that travels as an address needs - and it is the
             * address of that slot that is handed to the callee. The callee
             * writes through it what it asked for, and the slot is left
             * holding the address of it; that is what is passed on when the
             * answer is written.
             *
             * This is one pointer more than the [out] case above: there the
             * callee is given the room itself and writes the answer into it.
             * Nothing is read out of the request for these, either - a
             * caller's address is a caller's, and it is not what the answer
             * is written into.
             */
            Long* value = cArglist->GetOutParamBuffer(iOutParam++);
            if (nullptr == value) {
                Logger::E("InterfaceStub::UnmarshalArguments",
                                        "(Long)GetOutParamBuffer error");
                return E_OUT_OF_MEMORY_ERROR;
            }
            /**
             * Nothing stands in the slot yet, and that is put there on
             * purpose: the room this list hands out is handed out again for
             * the next call, and what the last one left in it is not this
             * call's answer. An answer that was never made has to look like
             * one that was never made.
             */
            *value = 0;

            /**
             * Every kind is one this can be asked for, Triple and HANDLE
             * among them: what is being put into the slot is not a value of
             * the kind, but the address of the place the callee leaves what
             * it made - and a slot for an argument that comes out is one
             * address wide whatever the parameter is of. So the address
             * goes in through the setter that asks no kind, and not through
             * one of the seventeen that do: those answer
             * `E_TYPE_MISMATCH_EXCEPTION` to a kind that is not theirs
             * (which is what an array got from the one for integers), and
             * there is none of them for Triple at all.
             */
            ECode ecOut = cArglist->SetOutputArgumentAddress(
                                            i, reinterpret_cast<HANDLE>(value));
            if (FAILED(ecOut)) {
                Logger::E("InterfaceStub::UnmarshalArguments",
                          "SetOutputArgumentAddress [out, callee] error, param index: %d.\n", i);
                return ecOut;
            }
        }
    }

    return NOERROR;
}

/**
 * Let go of an array that travelled in a Triple slot.
 *
 * What an array holds is known at runtime and not from the slot: the slot is
 * a Triple, and a Triple knows how to give back the buffer and nothing about
 * what is in it. An array whose elements hold something of their own - an
 * array of strings, where every element has a buffer of its own - leaves
 * every one of those behind if only the buffer is given back, which is what a
 * service handed such an array on every call grows by, one element at a time.
 */
static void FreeArraySlot(
    /* [in] */ Triple* t)
{
    if (nullptr == t) {
        return;
    }

    switch (t->mType) {
        case TypeKind::String: {
            // Every element is a String and has a buffer of its own: they are
            // let go of one by one before the array's own buffer is. An array
            // looked at as an Array<String> here would take a second
            // reference to the buffer and, not being its only owner, would
            // leave the elements standing.
            String* elements = static_cast<String*>(t->mData);
            if (nullptr != elements) {
                for (Long i = 0;  i < t->mSize;  i++) {
                    elements[i] = String();
                }
            }
            t->FreeData();
            break;
        }
        default:
            t->FreeData();
            break;
    }
}

/**
 * Write the answer, and give back what the call was put together from.
 *
 * It is also called, with no parcel, for a call that is not answered: what
 * UnmarshalArguments made for the call is the stub's own and this is the only
 * place that knows how to let go of each of the things it may have made, so a
 * call the component refuses comes here as well and leaves with its arguments
 * given back and nothing written.
 */
ECode InterfaceStub::MarshalResults(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IArgumentList* argList,
    /* [out] */ AutoPtr<IParcel>& resParcel)
{
    HANDLE addr;

    /**
     * What writing the answer has come to so far.
     *
     * Nothing here stops for a write that failed: the turn of the loop that
     * wrote it is also the turn that lets go of the argument, and there is no
     * other place that does - UnmarshalArguments made them, or the callee did,
     * and this loop is all there is between them and being left behind. Ending
     * it early is what made a service whose answer does not fit grow by every
     * argument after the one it could not write.
     *
     * So the first failure is remembered and the loop goes to the end. Whether
     * anything of the answer got written does not decide anything by itself:
     * the caller hears about the failure and nothing at all is sent, which is
     * what InterfaceStub::Invoke does with it.
     */
    ECode written = NOERROR;
    auto remember = [&written](ECode ec) {
        if (FAILED(ec) && SUCCEEDED(written)) {
            written = ec;
        }
    };

    CMetaMethod* cMethod = CMetaMethod::From(method);
    Integer N = cMethod->mParameters.GetLength();
    if (N > 0) {
        // Help me to call BuildAllParameters once.
        Integer outArgs;
        method->GetOutArgumentsNumber(outArgs);
    }
    else {
        return NOERROR;
    }

    for (Integer i = 0;  i < N;  i++) {
        IMetaParameter* param = cMethod->mParameters[i];

        TypeKind kind;
        IOAttribute ioAttr;

        // just an assignment, needn't to check the return value
        param->GetIOAttribute(ioAttr);
        param->GetTypeKind(kind);

        if (ioAttr == IOAttribute::IN) {
            switch (kind) {
                case TypeKind::Char:
                case TypeKind::Byte:
                case TypeKind::Short:
                case TypeKind::Integer:
                case TypeKind::Long:
                case TypeKind::Float:
                case TypeKind::Double:
                case TypeKind::Boolean:
                case TypeKind::ECode:
                case TypeKind::Enum:
                    break;

                case TypeKind::String: {
                    argList->GetArgumentAddress(i, addr);
                    String* value = reinterpret_cast<String*>(addr);
                    delete value;
                    break;
                }
                case TypeKind::Array: {
                    argList->GetArgumentAddress(i, addr);
                    Triple* t = reinterpret_cast<Triple*>(addr);
                    //In UnmarshalArguments, both the IN and IN-OUT parameters are data obtained via new.
                    FreeArraySlot(t);
                    delete t;
                    break;
                }
                case TypeKind::Interface: {
                    argList->GetArgumentAddress(i, addr);
                    IInterface* intf = reinterpret_cast<IInterface*>(addr);

                    //@ `REFCOUNT`
                    // MarshalResults, IN, parameter
                    REFCOUNT_RELEASE(intf);
                    break;
                }
                case TypeKind::CoclassID:
                case TypeKind::ComponentID:
                case TypeKind::InterfaceID:
                case TypeKind::HANDLE:
                case TypeKind::Triple:
                default:
                    Logger::E("InterfaceStub::MarshalResults",
                                    "Invalid [in] type(%s), param index: %d.\n",
                                    TypeKindHelper::GetTypeName(kind), i);
                    return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
        }
        else if (ioAttr == IOAttribute::OUT || ioAttr == IOAttribute::IN_OUT) {
            switch (kind) {
                case TypeKind::Char: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteChar(*(reinterpret_cast<Char*>(addr))));
                    }
                    break;
                }
                case TypeKind::Byte: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteByte(*(reinterpret_cast<Byte*>(addr))));
                    }
                    break;
                }
                case TypeKind::Short: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteShort(*(reinterpret_cast<Short*>(addr))));
                    }
                    break;
                }
                case TypeKind::Integer: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteInteger(*(reinterpret_cast<Integer*>(addr))));
                    }
                    break;
                }
                case TypeKind::Long: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteLong(*(reinterpret_cast<Long*>(addr))));
                    }
                    break;
                }
                case TypeKind::Float: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteFloat(*(reinterpret_cast<Float*>(addr))));
                    }
                    break;
                }
                case TypeKind::Double: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteDouble(*(reinterpret_cast<Double*>(addr))));
                    }
                    break;
                }
                case TypeKind::Boolean: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteBoolean(*(reinterpret_cast<Boolean*>(addr))));
                    }
                    break;
                }
                case TypeKind::String: {
                    argList->GetArgumentAddress(i, addr);
                    String* value = reinterpret_cast<String*>(addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteString(*value));
                    }
                    delete value;
                    break;
                }
                case TypeKind::ECode: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteECode(*(reinterpret_cast<ECode*>(addr))));
                    }
                    break;
                }
                case TypeKind::Enum: {
                    argList->GetArgumentAddress(i, addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteEnumeration(*(reinterpret_cast<Integer*>(addr))));
                    }
                    break;
                }
                case TypeKind::Array: {
                    argList->GetArgumentAddress(i, addr);
                    Triple* t = reinterpret_cast<Triple*>(addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteArray(*t));
                    }

                    /**
                     * In UnmarshalArguments, both the IN and IN-OUT parameters
                     * are data obtained via new.
                     * The buffer the callee wrote the answer into goes back
                     * before the Triple that was asked for it does: what is
                     * being freed here is the slot, and the elements are the
                     * callee's own work, so letting the slot go without them
                     * is what left a buffer behind on every call that answers
                     * with an array. The [in] case above has always done both.
                     */
                    FreeArraySlot(t);
                    delete t;
                    break;
                }
                case TypeKind::Interface: {
                    argList->GetArgumentAddress(i, addr);
                    IInterface** intf = reinterpret_cast<IInterface**>(addr);
                    if (nullptr != resParcel) {
                        remember(resParcel->WriteInterface(*intf));
                    }

                    /**
                     * @ `REFCOUNT`
                     * MarshalResults, OUT/IN_OUT, parameter
                     *
                     * The reference the answer was put together from is this
                     * side's own, and it is handed back here: the callee left
                     * it in the slot for the sake of marshalling - an object
                     * it made for an [out] parameter, or the object that came
                     * in for an [in, out] one - and the slot is freed right
                     * below, so nothing would ever give it back.
                     *
                     * What has to keep the object alive afterwards already
                     * does: an object that is not parcelable was registered
                     * with the export table and is held by its stub by the
                     * time WriteInterface() returns, and one that is
                     * parcelable has had everything of it written into the
                     * parcel and is not needed on this side any more.
                     *
                     * Adding a reference here instead - which is what this
                     * used to do - leaves the object of every call that
                     * answers with one behind for good: a service that hands
                     * out an object per call grows by that object every call,
                     * and nothing ever takes it away again.
                     */
                    REFCOUNT_RELEASE(*intf);
                    delete intf;
                    break;
                }
                case TypeKind::CoclassID:
                case TypeKind::ComponentID:
                case TypeKind::InterfaceID:
                case TypeKind::HANDLE:
                case TypeKind::Triple:
                default:
                    Logger::E("InterfaceStub::MarshalResults",
                              "Invalid [in, out] or [out] type(%d), param index: %d.\n",
                              kind, i);
                    return E_ILLEGAL_ARGUMENT_EXCEPTION;
            }
        }
        else if (ioAttr == IOAttribute::OUT_CALLEE) {
            /**
             * What the callee was given for this argument is the address of
             * a slot - the place to leave the answer it made - and what
             * goes into the reply is what it left there: the address of the
             * memory the callee asked for, which the callee goes on holding
             * once the call is over. Not what stands at that address: an
             * answer that is handed over as an address is handed over as an
             * address, and it is not read through here. That is the one
             * thing in which this is not the [out] case above, which writes
             * the value and gives the room back.
             *
             * An answer that was never made - a callee that wrote nothing -
             * is written as nothing, and still written: the caller is told
             * so by the pointer it gets, and what follows in the reply
             * stays where the caller will look for it.
             */
            /**
             * No kind is asked about here, and none is refused - Triple and
             * HANDLE among them - because nothing of the kind travels: what
             * is written is one address, whatever the parameter is of. The
             * [in, out] and [out] cases above ask, because there the value
             * itself is written and read back as the kind it was declared.
             */
            argList->GetArgumentAddress(i, addr);
            if (nullptr != resParcel) {
                /**
                 * @ `REFCOUNT`
                 * MarshalResults, OUT_CALLEE
                 *
                 * Nothing is released here, whatever the kind: what the
                 * address points at was asked for by the callee, and
                 * [out, callee] leaves it with the side that made it. The
                 * [out] case above releases, because there what stands in
                 * the slot is this side's own. The slot itself is the
                 * list's, and goes back with the list.
                 */
                Long answer = 0;
                if (0 != addr) {
                    answer = (Long)(*(HANDLE*)addr);
                }
                remember(resParcel->WriteLong(answer));
            }
        }
    }

    return written;
}

ECode InterfaceStub::Invoke(
    /* [in] */ IParcel* argParcel,
    /* [out] */ AutoPtr<IParcel>& resParcel)
{
    Integer methodIndex;
    /**
     * What is read is the place of the method in the interface. Read it
     * failed, and the number it was read into is then whatever was in it
     * before - which is not a place, and is not an answer to give either.
     */
    {
        ECode readEc = argParcel->ReadInteger(methodIndex);
        if (FAILED(readEc)) {
            Logger::E("CStub", "MethodIndex could not be read out of the"
                                                        " parcel.");
            return readEc;
        }
    }
    /**
     * How many methods there are, and what each one is, were asked of the
     * metadata when this stub was made: neither has changed since, and a
     * request is not the place to ask about either again.
     */
    if ((methodIndex < 0) || (methodIndex >= mMethodNumber)) {
        Logger::E("CStub", "MethodIndex %d is invalid.", methodIndex);
        return E_RUNTIME_EXCEPTION;
    }

    IMetaMethod* mm = mMethods[methodIndex];
    if (nullptr == mm) {
        Logger::E("CStub", "MethodIndex %d has no method behind it.", methodIndex);
        return E_RUNTIME_EXCEPTION;
    }
    ECode ec = NOERROR;

    Long uuid64;
    {
        ECode readEc = argParcel->ReadLong(uuid64);
        if (FAILED(readEc)) {
            Logger::E("CStub", "The clock could not be read out of the parcel.");
            return readEc;
        }
    }

    if (Logger::GetLevel() <= Logger::DEBUG) {
        Logger::D("CStub", "Object of %s Invoke Method: %s",
                              mTargetInfo.string(),
                              CMetaMethod::From(mm)->GetMethodInfo().string());
    }

    AutoPtr<IArgumentList> argList;
    ec = UnmarshalArguments(mm, argParcel, argList);
    if (FAILED(ec)) {
        Logger::E("CStub", "Invoke UnmarshalArguments failed with ec is 0x%X.", ec);

        // What it had read out of the parcel before it failed is given back the
        // same way. What it had not got to is still nothing: the slots of the
        // list start out empty and stay empty until something is put in them.
        if (nullptr != argList) {
            AutoPtr<IParcel> noParcel;
            ECode freed = MarshalResults(mm, argList, noParcel);
            if (FAILED(freed)) {
                Logger::E("CStub", "Invoke free the arguments failed with ec is 0x%X.", freed);
            }
        }
        return ec;
    }

    /**
     * Nothing of that has gone wrong, so from here this method is hot: see
     * CMetaMethod::mHotCode.
     */
    CMetaMethod::From(mm)->mHotCode = 1;

    // RuntimeMonitor
    if (mOwner->mMonitorInvokeMethod) {
        Long serverObjectId;
        mOwner->mChannel->GetServerObjectId(serverObjectId);
        ec = RuntimeMonitor::WriteRtmInvokeMethod(uuid64, serverObjectId,
                              mOwner->mCid, mIid,
                              RTM_ParamTransDirection::CALL_METHOD,
                              methodIndex, argParcel,
                              RTM_WhichQueue::InvokeMethodServerQueue);
    }

    ECode ret = mm->Invoke(mObject, argList);
    if (SUCCEEDED(ret)) {
        ECode headEc = resParcel->WriteInteger(RPC_MAGIC_NUMBER);
        if (SUCCEEDED(headEc)) {
            headEc = resParcel->WriteLong(uuid64);
        }
        if (FAILED(headEc)) {
            /**
             * A caller asked to make sense of an answer whose head is not
             * there is asked to make sense of whatever follows it as if it
             * were the result - which is how a byte the writer did not manage
             * becomes an argument the reader believes in. Nothing of the kind
             * is sent: what the caller hears is that the answer could not be
             * put together.
             *
             * What was read out of the request for this call is still this
             * side's own, and MarshalResults is still what gives it back, so
             * it is asked to do that with no parcel - the way a call the
             * component refuses has it given back below.
             */
            Logger::E("CStub", "The head of the answer could not be written,"
                                                    " ec is 0x%X.", headEc);

            AutoPtr<IParcel> noParcel;
            ec = MarshalResults(mm, argList, noParcel);
            if (FAILED(ec)) {
                Logger::E("CStub", "Invoke free the arguments failed with ec is 0x%X.", ec);
            }
            argList = nullptr;
            resParcel = nullptr;
            return headEc;
        }

        ec = MarshalResults(mm, argList, resParcel);
        if (FAILED(ec)) {
            Logger::E("CStub", "MarshalResults failed with ec is 0x%X.", ec);
            argList = nullptr;
            resParcel = nullptr;
            return ec;
        }

        // RuntimeMonitor
        if (mOwner->mMonitorInvokeMethod) {
            Long serverObjectId;
            mOwner->mChannel->GetServerObjectId(serverObjectId);

            // Not in the main running path, discard its return value.
            ec = RuntimeMonitor::WriteRtmInvokeMethod(uuid64, serverObjectId,
                                  mOwner->mCid, mIid,
                                  RTM_ParamTransDirection::RETURN_FROM_METHOD,
                                  methodIndex, resParcel,
                                  RTM_WhichQueue::InvokeMethodServerQueue);
        }
    }
    else {
        /**
         * A call the component refuses still owns what was read out of the
         * parcel for it, and MarshalResults is what gives that back - so it is
         * asked to do that here too, with no parcel for it to write into: it
         * frees the arguments and writes nothing.
         *
         * Only letting go of the list, which is what this used to do, left
         * every argument of every refused call behind. A peer that asks for
         * something the service does not do - a wrong ordinal, a name that is
         * not there - is then enough to make the service grow without end,
         * which is a way for one caller that is answered with a failure to
         * take the service away from all of them.
         */
        AutoPtr<IParcel> noParcel;
        ec = MarshalResults(mm, argList, noParcel);
        if (FAILED(ec)) {
            Logger::E("CStub", "Invoke free the arguments failed with ec is 0x%X.", ec);
        }
        argList = nullptr;
        resParcel = nullptr;
    }

    return ret;
}

//----------------------------------------------------------------------

const CoclassID CID_CStub =
        {{0x52068014,0xe347,0x453f,0x87a9,{0x0b,0xec,0xfb,0x69,0xd8,0xed}}, &CID_COMORuntime};

COMO_OBJECT_IMPL(CStub);

Integer CStub::AddRef(
    /* [in] */ HANDLE id)
{
    return Object::AddRef(id);
}

Integer CStub::Release(
    /* [in] */ HANDLE id)
{
    return Object::Release(id);
}

IInterface* CStub::Probe(
    /* [in] */ const InterfaceID& iid)
{
    if (iid == IID_IInterface) {
        return (IInterface*)(IStub*)this;
    }
    else if (iid == IID_IStub) {
        return (IStub*)this;
    }
    return Object::Probe(iid);
}

ECode CStub::GetInterfaceID(
    /* [in] */ IInterface* object,
    /* [out] */ InterfaceID& iid)
{
    if (object == (IInterface*)(IStub*)this) {
        iid = IID_IStub;
        return NOERROR;
    }
    return Object::GetInterfaceID(object, iid);
}

CStub::~CStub()
{
    if (mInterfaces.IsNull()) {
        return;
    }

    for (Long i = 0;  i < mInterfaces.GetLength();  i++) {
        /**
         * An InterfaceStub is not reference counted, see its AddRef() and
         * Release(), so delete is what gives it back. The array starts out
         * zeroed, so the places CreateObject() did not get to before it gave
         * up are nullptr and are left alone.
         */
        delete mInterfaces[i];
        mInterfaces[i] = nullptr;
    }
}

void CStub::OnLastStrongRef(
    /* [in] */ const void* id)
{
    Object::OnLastStrongRef(id);
}

ECode CStub::Match(
    /* [in] */ IInterfacePack* ipack,
    /* [out] */ Boolean& matched)
{
    return mChannel->Match(ipack, matched);
}

ECode CStub::Invoke(
    /* [in] */ IParcel* argParcel,
    /* [out] */ AutoPtr<IParcel>& resParcel)
{
    Integer magic;
    {
        ECode readEc = argParcel->ReadInteger(magic);
        if (FAILED(readEc)) {
            Logger::E("CStub", "Magic number could not be read out of the"
                                                        " parcel.");
            return readEc;
        }
    }
    if (magic != RPC_MAGIC_NUMBER) {
        Logger::E("CStub", "Magic number 0x%X is invalid.", magic);
        return E_RUNTIME_EXCEPTION;
    }

    Integer interfaceIndex;
    {
        ECode readEc = argParcel->ReadInteger(interfaceIndex);
        if (FAILED(readEc)) {
            Logger::E("CStub", "InterfaceIndex could not be read out of the"
                                                        " parcel.");
            return readEc;
        }
    }
    if ((interfaceIndex < 0) || (interfaceIndex >= mInterfaces.GetLength())) {
        Logger::E("CStub", "InterfaceIndex %d is invalid.", interfaceIndex);
        return E_RUNTIME_EXCEPTION;
    }

    return mInterfaces[interfaceIndex]->Invoke(argParcel, resParcel);
}

AutoPtr<IObject> CStub::GetTarget()
{
    return mTarget;
}

AutoPtr<IRPCChannel> CStub::GetChannel()
{
    return mChannel;
}

CoclassID CStub::GetTargetCoclassID()
{
    return mCid;
}

ECode CStub::CreateObject(
    /* [in] */ IInterface* object,
    /* [in] */ IRPCChannel* channel,
    /* [out] */ AutoPtr<IStub>& stub)
{
    stub = nullptr;

    IObject* obj = IObject::Probe(object);
    if (nullptr == obj) {
        Logger::E("CStub", "Object does not have \"IObject\" interface.");
        return E_INTERFACE_NOT_FOUND_EXCEPTION;
    }

    // refer to `ServerObjectId`
    Long hash;
    obj->GetHashCode(hash);
    channel->SetServerObjectId(hash);

    AutoPtr<IMetaCoclass> mc;
    obj->GetCoclass(mc);
    if (nullptr == mc) {
        Logger::E("CStub", "Fail to get object's Coclass.");
        return E_NOT_FOUND_EXCEPTION;
    }

    CoclassID cid;
    mc->GetCoclassID(cid);
    Logger::D("CStub", "Object's CoclassID is %s", DumpUUID(cid.mUuid).string());

    AutoPtr<CStub> stubObj = new CStub();
    if (nullptr == stubObj) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    stubObj->mTarget = obj;
    stubObj->mCid = cid;
    stubObj->mTargetMetadata = mc;
    stubObj->mChannel = channel;

    Long lvalue;
    ECode ec = reflHelpers::coclassGetConstantLong(mc, String("monitor"), lvalue);
    if (FAILED(ec)) {
        // If it is an error such as the definition cannot be found, it is normal
        if (E_TYPE_MISMATCH_EXCEPTION == ec) {
            Logger::E("CStub", "Wrong monitor datatype");
        }
        stubObj->mMonitorInvokeMethod = false;
    }
    else {
        stubObj->mMonitorInvokeMethod = true;

        /**
         * A coclass that asks to be watched is watched from its first call, and
         * not from the first command anybody happens to send: what the calls
         * are written into is made by StartRuntimeMonitor(), and until it has
         * been made there is nothing to write them into - every call of this
         * coclass is then written into nothing and lost, however plainly the
         * coclass asked for it. It is started here, where the coclass is what
         * asked, and it is started once: what is in the queues is shared by
         * every stub and proxy of the process.
         */
        ECode ecStart = RuntimeMonitor::StartMonitorOnce();
        if (FAILED(ecStart)) {
            Logger::E("CStub", "StartMonitorOnce failed with ec is 0x%X",
                                                                    ecStart);
        }
    }

    Integer interfaceNumber;
    mc->GetInterfaceNumber(interfaceNumber);
    Array<IMetaInterface*> interfaces(interfaceNumber);
    if (interfaces.IsNull()) {
        Logger::E("CStub", "GetAllInterfaces failed, Array is NULL");
        return E_OUT_OF_MEMORY_ERROR;
    }

    ec = mc->GetAllInterfaces(interfaces);
    if (FAILED(ec)) {
        Logger::E("CStub", "GetAllInterfaces failed with ec is 0x%X", ec);
        return ec;
    }

    stubObj->mInterfaces = Array<InterfaceStub*>(interfaceNumber);
    if (stubObj->mInterfaces.IsNull()) {
        Logger::E("CStub", "Array<InterfaceStub*> is NULL");
        return E_OUT_OF_MEMORY_ERROR;
    }

    for (Integer i = 0;  i < interfaceNumber;  i++) {
        AutoPtr<InterfaceStub> istub = new InterfaceStub();
        if (nullptr == istub) {
            /**
             * Nothing to roll back by hand: the InterfaceStubs that were made
             * so far are in stubObj->mInterfaces, which is zeroed past this
             * point, and ~CStub() gives back whatever is in it when stubObj
             * goes out of scope at the return below.
             */
            return E_OUT_OF_MEMORY_ERROR;
        }

        istub->mOwner = stubObj;
        istub->mTargetMetadata = interfaces[i];
        istub->mTargetMetadata->GetInterfaceID(istub->mIid);
        istub->mObject = object->Probe(istub->mIid);

        /**
         * And here, once, what the object says about itself. It used to be
         * said again - eight or nine allocations' worth of it - before every
         * single call this stub ever took.
         */
        {
            String ns;
            String name;
            AutoPtr<IMetaCoclass> klass;
            AutoPtr<IObject> obj = IObject::Probe(istub->mObject);
            if ((nullptr != obj) && SUCCEEDED(obj->GetCoclass(klass)) &&
                                                  (nullptr != klass) &&
                    SUCCEEDED(klass->GetNamespace(ns)) &&
                                        SUCCEEDED(klass->GetName(name))) {
                istub->mTargetInfo = ns + "::" + name;
            }
        }

        if (nullptr == istub->mObject) {
            String name, ns;
            (void)interfaces[i]->GetNamespace(ns);
            (void)interfaces[i]->GetName(name);
            Logger::E("CStub", "Object does not have \"%s::%s\" interface.",
                                                    ns.string(), name.string());
            // see above: ~CStub() gives back what was made so far
            return E_INTERFACE_NOT_FOUND_EXCEPTION;
        }

        /**
         * And here, once, the methods of this interface. A request names one
         * by its place in the interface, and asking the metadata what that
         * place is was done on every request - see InterfaceStub::mMethods.
         */
        {
            ec = interfaces[i]->GetMethodNumber(istub->mMethodNumber);
            if (FAILED(ec)) {
                Logger::E("CStub", "GetMethodNumber failed with ec is 0x%X", ec);
                // see above: ~CStub() gives back what was made so far
                return ec;
            }

            Array<IMetaMethod*> methods(istub->mMethodNumber);
            if (methods.IsNull()) {
                Logger::E("CStub", "Array<IMetaMethod*> is NULL");
                return E_OUT_OF_MEMORY_ERROR;
            }

            ec = interfaces[i]->GetAllMethods(methods);
            if (FAILED(ec)) {
                Logger::E("CStub", "GetAllMethods failed with ec is 0x%X", ec);
                return ec;
            }

            istub->mMethods = methods;
        }

        stubObj->mInterfaces[i] = istub;

        {
            String name, ns, uuidStr;
            (void)interfaces[i]->GetNamespace(ns);
            (void)interfaces[i]->GetName(name);
            uuidStr = DumpUUID(istub->mIid.mUuid);
            Logger::D("CStub", "Object has \"%s::%s\" [%s] interface.",
                                    ns.string(), name.string(), uuidStr.string());
        }
    }

    /**
     * Although the argument to StartListening is bare pointer (variable IStub*
     * stubObj), but it (variable channel->) remembers the stubObj through a
     * smart pointer (AutoPtr) before returning back.
     */
    ec = channel->StartListening(stubObj);
    if (FAILED(ec)) {
        Logger::E("CStub", "Channel start listening failed with ec is 0x%X", ec);
        return ec;
    }

    stub = stubObj;
    return NOERROR;
}

} // namespace como
