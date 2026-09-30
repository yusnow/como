//=========================================================================
// Copyright (C) 2022 The C++ Component Model(COMO) Open Source Project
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

#include <stdlib.h>
#include <string.h>
#include "util/comolog.h"
#include "reflection/reflHelpers.h"
#include "MarshalUtils.h"

namespace como {

static int TypeKindSizeOf(TypeKind typeKind)
{
    switch (typeKind) {
        case TypeKind::Char:
            return sizeof(Char);
        case TypeKind::Byte:
            return sizeof(Byte);
        case TypeKind::Short:
            return sizeof(Short);
        case TypeKind::Integer:
            return sizeof(Integer);
        case TypeKind::Long:
            return sizeof(Long);
        case TypeKind::Float:
            return sizeof(Float);
        case TypeKind::Double:
            return sizeof(Double);
        case TypeKind::Boolean:
            return sizeof(Boolean);
        case TypeKind::HANDLE:
            return sizeof(HANDLE);
        case TypeKind::ECode:
            return sizeof(ECode);
        case TypeKind::Enum:
            return sizeof(Integer);
        /**
         * clang, warning: 10 enumeration values not handled in switch: 'Unknown',
         * 'String', 'CoclassID'... [-Wswitch]
         */
        default:
            ;
    }
    return 0;
}

/* TripleHexDump() output:

"array_var":["
  20 54 68 69 73 20 63 6c 61 73 73 20 69 73 20 75
  73 65 64 20 74 6f 20 63 72 65 61 74 65 20 61 20
  68 65 78 20 64 75 6d 70 20 6f 66 20 61 6e 79 20
"]
*/
static String& TripleHexDump(Triple& triple, String& strBuffer, int elemSize)
{
    /**
     * `mSize` is how many elements the array holds, not how many bytes: what
     * was put into it is `mSize` of them, one `sizeof(kind)` each, and the kind
     * is the one the array says it holds - which is the kind that crossed the
     * parcel, and is not necessarily the kind the method declares. A byte
     * offset walked up to `mSize` therefore stops after a fraction of them - an
     * eighth of an array of Longs, a quarter of one of Integers - and where the
     * two kinds disagree it walks off the end of what was copied in, and reads
     * bytes nobody ever handed over: how many bytes the array has is `mSize`
     * of the kind it is, and the walk goes by the kind it was declared with.
     *
     * So the walk is counted in bytes, up to `mSize` of the kind the array
     * itself says, and one element is asked for with memcpy: the bytes of an
     * array are bytes, and neither the alignment nor the type of a Short, an
     * Integer or a Long is a thing they can be asked to have.
     */
    int unit = TypeKindSizeOf(triple.mType);
    if (0 == unit) {
        /**
         * A kind with no size to give - a String, a nested array - is counted
         * out a byte at a time, the way it always was.
         */
        unit = 1;
    }

    Long bytes = (triple.mSize > 0) ? (triple.mSize * unit) : 0;

    /**
     * A line of them is sixteen bytes worth - sixteen divided by how much one
     * takes. An element too wide for a line to hold one of is counted out just
     * the same: one at a time.
     */
    int perLine = 16 / unit;
    if (perLine <= 0) {
        perLine = 1;
    }

    strBuffer.Reserve(bytes * 4);
    strBuffer = "[\"\n";

    const unsigned char *pc = (const unsigned char *)triple.mData;
    for (Long i = 0;  i + unit <= bytes;  i += unit) {
        if ((i % perLine) == 0) {
            if (i != 0) {
                strBuffer += String("\n");
            }
        }

        switch (triple.mType) {
            case TypeKind::Short: {
                Short value;
                memcpy(&value, &pc[i], sizeof(value));
                strBuffer += String::Format(" %04X", value);
                break;
            }
            case TypeKind::Integer:
            case TypeKind::Enum: {
                Integer value;
                memcpy(&value, &pc[i], sizeof(value));
                strBuffer += String::Format(" %08lX", value);
                break;
            }
            case TypeKind::Long: {
                Long value;
                memcpy(&value, &pc[i], sizeof(value));
                strBuffer += String::Format(" %016llX", value);
                break;
            }
            case TypeKind::Float: {
                Float value;
                memcpy(&value, &pc[i], sizeof(value));
                strBuffer += String::Format(" %10.2f", value);
                break;
            }
            case TypeKind::Double: {
                Double value;
                memcpy(&value, &pc[i], sizeof(value));
                strBuffer += String::Format(" %16.2lf", value);
                break;
            }
            case TypeKind::ECode: {
                ECode value;
                memcpy(&value, &pc[i], sizeof(value));
                strBuffer += String::Format(" %08X", value);
                break;
            }
            case TypeKind::HANDLE: {
                HANDLE value;
                memcpy(&value, &pc[i], sizeof(value));
                strBuffer += String::Format(" %016llX", (Long)value);
                break;
            }
            default:
                /**
                 * A Byte, a Char, a Boolean - one byte each - and every kind
                 * that has no size to give.
                 */
                strBuffer += String::Format(" %02X", pc[i]);
        }
    }

    strBuffer += String("\n\"]\n");

    /**
     * `elemSize` was the size the method declares, and it is the kind the array
     * says that was counted out: it is not asked of again.
     */
    (void)elemSize;

    return strBuffer;
}

#define MakeParamString(str)    ("\"" + paramName + "\":" + str)

/**
 * What is shown of a call is what the parcel of it holds, and nothing else: a
 * value that is not in the parcel is not one that was asked with, and it is
 * shown as `null` here rather than as whatever a place on the stack happened to
 * be holding - which is what a read nobody asked the answer of leaves behind.
 * A display that goes on showing the rest is worth more than one that gives up
 * on the whole call because a byte of it was missing, so a read that failed is
 * not the end of it: it is `null`, and the next value is asked for.
 */
#define SHOWN_WHAT_WAS_NOT_THERE    MakeParamString("null")

/**
 * 1. refer to InterfaceProxy::MarshalArguments in CProxy.cpp
 * 2. After UnMarshalArguments(), the argParcel->GetDataPosition is NOT 0
 * 3. The output data conforms to JSON specification
 */
ECode MarshalUtils::UnMarshalArguments(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IParcel* argParcel,
    /* [out] */ String& strBuffer)
{
    // `8 * 3` corresponds to the four statements in CProxy.cpp
    // The data in parcel is 8-byte aligned
    //
    // inParcel->WriteInteger(RPC_MAGIC_NUMBER);
    // inParcel->WriteInteger(thisObj->mIndex);
    // inParcel->WriteInteger(methodIndex + 4);
    // inParcel->WriteLong(Mac::GetUuid64(uuid64));
    //
    argParcel->SetDataPosition(8 * 3);

    String methodName;
    (void)method->GetName(methodName);
    strBuffer += ("{\"" + methodName + "\":{");

    Integer N = 0;
    FAIL_RETURN(method->GetParameterNumber(N));
    for (Integer i = 0;  i < N;  i++) {
        AutoPtr<IMetaParameter> param;
        FAIL_RETURN(method->GetParameter(i, param));

        String paramName;
        AutoPtr<IMetaType> type;
        TypeKind kind = TypeKind::Unknown;
        IOAttribute ioAttr;

        (void)param->GetName(paramName);
        (void)param->GetType(type);
        (void)param->GetIOAttribute(ioAttr);
        FAIL_RETURN(type->GetTypeKind(kind));

        if ((ioAttr == IOAttribute::IN) || (ioAttr == IOAttribute::IN_OUT))  {
            switch (kind) {
                case TypeKind::Char: {
                    Char value = 0;
                    if (FAILED(argParcel->ReadChar(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    if ('"' != value) {
                        strBuffer += MakeParamString(String::Format("\"%c\"", value));
                    }
                    else {
                        strBuffer += MakeParamString("\"\\\"\"");
                    }
                    break;
                }
                case TypeKind::Byte: {
                    Byte value = 0;
                    if (FAILED(argParcel->ReadByte(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    if ('"' != value)
                        strBuffer += MakeParamString(String::Format("\"%c\"", value));
                    else
                        strBuffer += MakeParamString("\"\\\"\"");
                    break;
                }
                case TypeKind::Short: {
                    Short value = 0;
                    if (FAILED(argParcel->ReadShort(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%d", value));
                    break;
                }
                case TypeKind::Integer: {
                    Integer value = 0;
                    if (FAILED(argParcel->ReadInteger(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%d", value));
                    break;
                }
                case TypeKind::Long: {
                    Long value = 0;
                    if (FAILED(argParcel->ReadLong(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%lld", value));
                    break;
                }
                case TypeKind::Float: {
                    Float value = 0;
                    if (FAILED(argParcel->ReadFloat(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%f", value));
                    break;
                }
                case TypeKind::Double: {
                    Double value = 0;
                    if (FAILED(argParcel->ReadDouble(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%f", value));
                    break;
                }
                case TypeKind::Boolean: {
                    Boolean value = 0;
                    if (FAILED(argParcel->ReadBoolean(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    if (value) {
                        strBuffer += MakeParamString("true");
                    }
                    else {
                        strBuffer += MakeParamString("false");
                    }
                    break;
                }
                case TypeKind::String: {
                    String value = 0;
                    if (FAILED(argParcel->ReadString(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String("\"") +
                                    value.Replace("\"", "\\\"") + String("\""));
                    break;
                }
                case TypeKind::ECode: {
                    ECode value = 0;
                    if (FAILED(argParcel->ReadECode(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("0x%X", value));
                    break;
                }
                case TypeKind::Enum: {
                    Integer value = 0;
                    if (FAILED(argParcel->ReadEnumeration(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%d", value));
                    break;
                }
                case TypeKind::Array: {
                    AutoPtr<IMetaType> arrType, elemType;
                    elemType = type;
                    TypeKind elemKind = kind;
                    while (elemKind == TypeKind::Array) {
                        arrType = elemType;
                        /**
                         * A declaration that does not say what the elements
                         * are cannot be unwrapped any further: there is
                         * nothing to ask the kind of, and asking it of
                         * nothing is a question with no answer to come back
                         * to - the walk would never stop.
                         */
                        if (FAILED(arrType->GetElementType(elemType)) ||
                                                        (nullptr == elemType)) {
                            break;
                        }
                        if (FAILED(elemType->GetTypeKind(elemKind))) {
                            break;
                        }
                    }

                    Triple value;
                    if (FAILED(argParcel->ReadArray(&value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    String strTemp;
                    strBuffer += MakeParamString(TripleHexDump(value, strTemp,
                                                     TypeKindSizeOf(elemKind)));
                    break;
                }
                case TypeKind::Interface: {
                    AutoPtr<IInterface> value;
                    if (FAILED(argParcel->ReadInterface(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    /**
                     * What crossed the parcel is a reference, and
                     * what there is to show of one is that there
                     * was one: it is not left out, for want of it
                     * the rest is not the JSON it says it is.
                     */
                    strBuffer += MakeParamString("\"object\"");
                    break;
                }
                case TypeKind::CoclassID:
                case TypeKind::ComponentID:
                case TypeKind::InterfaceID:
                case TypeKind::HANDLE:
                case TypeKind::Triple:
                default:
                    strBuffer += MakeParamString("null");
            } // switch
        }
        else {
            strBuffer += MakeParamString("null");
        }

        if (i < (N - 1)) {
            strBuffer += ",";
        }
    } //for

    strBuffer += "}}";

    return NOERROR;
}

/**
 * 1. After UnUnmarshalResults(), the resParcel->GetDataPosition is NOT 0
 * 2. The output data conforms to JSON specification
 */
ECode MarshalUtils::UnUnmarshalResults(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IParcel* resParcel,
    /* [out] */ String& strBuffer)
{
    // `8 * 2` corresponds to the two statements in CStub.cpp
    // The data in parcel is 8-byte aligned
    //
    // resParcel->WriteInteger(RPC_MAGIC_NUMBER);
    // resParcel->WriteLong(uuid64);
    //
    resParcel->SetDataPosition(8 * 2);

    String methodName;
    (void)method->GetName(methodName);
    strBuffer += ("{\"" + methodName + "\":{");

    Integer N = 0;
    FAIL_RETURN(method->GetParameterNumber(N));
    for (Integer i = 0;  i < N;  i++) {
        AutoPtr<IMetaParameter> param;
        FAIL_RETURN(method->GetParameter(i, param));

        String paramName;
        AutoPtr<IMetaType> type;
        TypeKind kind = TypeKind::Unknown;
        IOAttribute ioAttr;

        (void)param->GetName(paramName);
        (void)param->GetType(type);
        (void)param->GetIOAttribute(ioAttr);
        FAIL_RETURN(type->GetTypeKind(kind));

        if ((ioAttr == IOAttribute::OUT) || (ioAttr == IOAttribute::IN_OUT)) {
            switch (kind) {
                case TypeKind::Char: {
                    Char value = 0;
                    if (FAILED(resParcel->ReadChar(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    if ('"' != value) {
                        strBuffer += MakeParamString(String::Format("\"%c\"", value));
                    }
                    else {
                        strBuffer += MakeParamString("\"\\\"\"");
                    }
                    break;
                }
                case TypeKind::Byte: {
                    Byte value = 0;
                    if (FAILED(resParcel->ReadByte(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    if ('"' != value) {
                        strBuffer += MakeParamString(String::Format("\"%c\"", value));
                    }
                    else {
                        strBuffer += MakeParamString("\"\\\"\"");
                    }
                    break;
                }
                case TypeKind::Short: {
                    Short value = 0;
                    if (FAILED(resParcel->ReadShort(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%d", value));
                    break;
                }
                case TypeKind::Integer: {
                    Integer value = 0;
                    if (FAILED(resParcel->ReadInteger(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%d", value));
                    break;
                }
                case TypeKind::Long: {
                    Long value = 0;
                    if (FAILED(resParcel->ReadLong(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%lld", value));
                    break;
                }
                case TypeKind::Float: {
                    Float value = 0;
                    if (FAILED(resParcel->ReadFloat(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%f", value));
                    break;
                }
                case TypeKind::Double: {
                    Double value = 0;
                    if (FAILED(resParcel->ReadDouble(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%f", value));
                    break;
                }
                case TypeKind::Boolean: {
                    Boolean value = 0;
                    if (FAILED(resParcel->ReadBoolean(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    if (value) {
                        strBuffer += MakeParamString("true");
                    }
                    else {
                        strBuffer += MakeParamString("false");
                    }
                    break;
                }
                case TypeKind::String: {
                    String value = 0;
                    if (FAILED(resParcel->ReadString(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String("\"") +
                                     value.Replace("\"", "\\\"") + String("\""));
                    break;
                }
                case TypeKind::ECode: {
                    ECode value = 0;
                    if (FAILED(resParcel->ReadECode(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("0x%X", value));
                    break;
                }
                case TypeKind::Enum: {
                    Integer value = 0;
                    if (FAILED(resParcel->ReadEnumeration(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    strBuffer += MakeParamString(String::Format("%d", value));
                    break;
                }
                case TypeKind::Array: {
                    AutoPtr<IMetaType> arrType, elemType;
                    elemType = type;
                    TypeKind elemKind = kind;
                    while (elemKind == TypeKind::Array) {
                        arrType = elemType;
                        // See the same walk above: a declaration that does
                        // not say what the elements are is not unwrapped.
                        if (FAILED(arrType->GetElementType(elemType)) ||
                                                        (nullptr == elemType)) {
                            break;
                        }
                        if (FAILED(elemType->GetTypeKind(elemKind))) {
                            break;
                        }
                    }

                    Triple value;
                    if (FAILED(resParcel->ReadArray(&value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    String strTemp;
                    strBuffer += MakeParamString(TripleHexDump(value, strTemp,
                                                     TypeKindSizeOf(elemKind)));
                    break;
                }
                case TypeKind::Interface: {
                    AutoPtr<IInterface> value;
                    if (FAILED(resParcel->ReadInterface(value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    /**
                     * What crossed the parcel is a reference, and
                     * what there is to show of one is that there
                     * was one: it is not left out, for want of it
                     * the rest is not the JSON it says it is.
                     */
                    strBuffer += MakeParamString("\"object\"");
                    break;
                }
                case TypeKind::CoclassID:
                case TypeKind::ComponentID:
                case TypeKind::InterfaceID:
                case TypeKind::HANDLE:
                case TypeKind::Triple:
                default:
                    strBuffer += MakeParamString("nullptr");
            } // switch
        }
        else if (ioAttr == IOAttribute::OUT_CALLEE) {
            switch (kind) {
                case TypeKind::Array: {
                    AutoPtr<IMetaType> arrType, elemType;
                    elemType = type;
                    TypeKind elemKind = kind;
                    while (elemKind == TypeKind::Array) {
                        arrType = elemType;
                        // See the same walk above: a declaration that does
                        // not say what the elements are is not unwrapped.
                        if (FAILED(arrType->GetElementType(elemType)) ||
                                                        (nullptr == elemType)) {
                            break;
                        }
                        if (FAILED(elemType->GetTypeKind(elemKind))) {
                            break;
                        }
                    }

                    Triple value;
                    if (FAILED(resParcel->ReadArray(&value))) {
                        strBuffer += SHOWN_WHAT_WAS_NOT_THERE;
                        break;
                    }
                    String strTemp;
                    strBuffer += MakeParamString(TripleHexDump(value, strTemp,
                                                     TypeKindSizeOf(elemKind)));
                    break;
                }
                case TypeKind::Char:
                case TypeKind::Byte:
                case TypeKind::Short:
                case TypeKind::Integer:
                case TypeKind::Long:
                case TypeKind::Float:
                case TypeKind::Double:
                case TypeKind::Boolean:
                case TypeKind::String:
                case TypeKind::ECode:
                case TypeKind::Enum:
                case TypeKind::Interface:
                case TypeKind::CoclassID:
                case TypeKind::ComponentID:
                case TypeKind::InterfaceID:
                case TypeKind::Triple:
                default:
                    strBuffer += MakeParamString("null");
            } // switch
        }
        else {
            strBuffer += MakeParamString("null");
        }

        if (i < (N - 1)) {
            strBuffer += ",";
        }
    } // for

    strBuffer += "}}";

    return NOERROR;
}

} // namespace como
