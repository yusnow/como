#include <comoobj.h>
#include <comoobjapi.h>
#include <comoreflapi.h>
#include <comorpc.h>
#include <comointfs.h>
#include <MarshalUtils.h>
#include <RuntimeMonitor.h>
#include <gtest/gtest.h>

#ifdef RPC_OVER_ZeroMQ_SUPPORT
#include <zmq.h>
#endif

#include <cstring>
#include <vector>

using namespace como;

namespace {

/**
 * What one element takes up is asked of the kind of element it is, and some
 * kinds have no size to give: nothing of theirs can be counted out in units of
 * a size nobody knows, least of all by dividing by it.
 */
Boolean SizeOfElementIsKnown(
    /* [in] */ TypeKind kind)
{
    switch (kind) {
        case TypeKind::Char:
        case TypeKind::Byte:
        case TypeKind::Short:
        case TypeKind::Integer:
        case TypeKind::Long:
        case TypeKind::Float:
        case TypeKind::Double:
        case TypeKind::Boolean:
        case TypeKind::HANDLE:
        case TypeKind::ECode:
        case TypeKind::Enum:
            return true;
        default:
            /** String, the three ids, Interface, Triple, Coclass, TypeKind,
             * and whatever else there is no size to be had of. */
            return false;
    }
}

/**
 * Arrays come in arrays, and what stands at the bottom of them is what the
 * elements are made of. Whether that is something whose size is known is what
 * is asked here: the answer is the answer for every element of the array,
 * however many arrays it took to get to it.
 */
ECode ElementKindOfArray(
    /* [in] */ IMetaType* type,
    /* [out] */ TypeKind& elementKind)
{
    AutoPtr<IMetaType> element = type;
    Boolean arrayOfIt = false;
    ECode ec = element->GetTypeKind(elementKind);
    if (FAILED(ec)) {
        return ec;
    }
    arrayOfIt = (elementKind == TypeKind::Array);

    while (arrayOfIt) {
        AutoPtr<IMetaType> inner;
        ec = element->GetElementType(inner);
        if (FAILED(ec)) {
            return ec;
        }
        ec = inner->GetTypeKind(elementKind);
        if (FAILED(ec)) {
            return ec;
        }
        element = inner;
        arrayOfIt = (elementKind == TypeKind::Array);
    }
    return NOERROR;
}

struct ArrayAsked
{
    AutoPtr<IMetaMethod> method;
    Boolean itIsHandedBackOut;    // the array goes out of the call, not in
    String methodName;
    String paramName;
};

/** Every method of a component, held by it and asked about here. */
ECode MethodsOfComponent(
    /* [in] */ IMetaComponent* component,
    /* [out] */ std::vector<IMetaMethod*>& methods)
{
    Integer klassNumber = 0;
    ECode ec = component->GetCoclassNumber(klassNumber);
    if (FAILED(ec)) {
        return ec;
    }
    Array<IMetaCoclass*> klasses(klassNumber);
    ec = component->GetAllCoclasses(klasses);
    if (FAILED(ec)) {
        return ec;
    }

    for (Integer i = 0;  i < klasses.GetLength();  i++) {
        if (nullptr == klasses[i]) {
            continue;
        }
        Integer intfNumber = 0;
        if (FAILED(klasses[i]->GetInterfaceNumber(intfNumber)) ||
                                                        (intfNumber <= 0)) {
            continue;
        }
        Array<IMetaInterface*> intfs(intfNumber);
        if (FAILED(klasses[i]->GetAllInterfaces(intfs))) {
            continue;
        }

        for (Integer j = 0;  j < intfs.GetLength();  j++) {
            if (nullptr == intfs[j]) {
                continue;
            }
            Integer methodNumber = 0;
            if (FAILED(intfs[j]->GetMethodNumber(methodNumber)) ||
                                                        (methodNumber <= 0)) {
                continue;
            }
            Array<IMetaMethod*> someMethods(methodNumber);
            if (FAILED(intfs[j]->GetAllMethods(someMethods))) {
                continue;
            }
            for (Integer k = 0;  k < someMethods.GetLength();  k++) {
                if (nullptr != someMethods[k]) {
                    methods.push_back(someMethods[k]);
                }
            }
        }
    }
    return NOERROR;
}

struct Parameter
{
    String name;
    TypeKind kind = TypeKind::Unknown;
    IOAttribute ioAttr = IOAttribute::IN;
};

ECode ParametersOfMethod(
    /* [in] */ IMetaMethod* method,
    /* [out] */ std::vector<Parameter>& params)
{
    Integer paramNumber = 0;
    ECode ec = method->GetParameterNumber(paramNumber);
    if (FAILED(ec)) {
        return ec;
    }

    for (Integer i = 0;  i < paramNumber;  i++) {
        AutoPtr<IMetaParameter> param;
        if (FAILED(method->GetParameter(i, param))) {
            continue;
        }
        AutoPtr<IMetaType> type;
        Parameter asked;
        if (FAILED(param->GetName(asked.name)) ||
                FAILED(param->GetType(type)) ||
                        FAILED(type->GetTypeKind(asked.kind)) ||
                                FAILED(param->GetIOAttribute(asked.ioAttr))) {
            continue;
        }
        params.push_back(asked);
    }
    return NOERROR;
}

/**
 * Whether a value of this kind is one that can be put into a parcel here, and
 * so asked what comes back of it: an array, an interface and the rest of them
 * take more arranging than a value of their own.
 */
Boolean ValueOfKindCanBeWritten(
    /* [in] */ TypeKind kind)
{
    switch (kind) {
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
            return true;
        default:
            return false;
    }
}

ECode WriteValueOfKind(
    /* [in] */ IParcel* parcel,
    /* [in] */ TypeKind kind)
{
    switch (kind) {
        case TypeKind::Char:
            return parcel->WriteChar((Char)'A');
        case TypeKind::Byte:
            return parcel->WriteByte((Byte)65);
        case TypeKind::Short:
            return parcel->WriteShort((Short)65);
        case TypeKind::Integer:
            return parcel->WriteInteger((Integer)65);
        case TypeKind::Long:
            return parcel->WriteLong((Long)65);
        case TypeKind::Float:
            return parcel->WriteFloat((Float)65);
        case TypeKind::Double:
            return parcel->WriteDouble((Double)65);
        case TypeKind::Boolean:
            return parcel->WriteBoolean((Boolean)true);
        case TypeKind::String:
            return parcel->WriteString(String("Sixty five"));
        case TypeKind::ECode:
            return parcel->WriteECode((ECode)NOERROR);
        case TypeKind::Enum:
            return parcel->WriteEnumeration((Integer)65);
        default:
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
}

/** What a parcel of a call holds in front of the arguments: three of these and
 * one of those, eight bytes apiece (see CProxy::MarshalArguments). */
ECode WriteInFrontOfArguments(
    /* [in] */ IParcel* parcel)
{
    ECode ec = parcel->WriteInteger(0);
    if (FAILED(ec)) {
        return ec;
    }
    ec = parcel->WriteInteger(1);
    if (FAILED(ec)) {
        return ec;
    }
    ec = parcel->WriteInteger(4);
    if (FAILED(ec)) {
        return ec;
    }
    return parcel->WriteLong(2);
}

} // namespace

/**
 * The monitor shows what a call was made with and what it answered, and an
 * array is shown element by element - each one counted out in units of how
 * much the elements of such an array take up. Some kinds of element take up
 * nothing anybody can say: a text has no size the dumper knows, and neither
 * does an interface nor an id, and counting those out is done by dividing by
 * that nothing, which is a trap the whole process dies of before the call has
 * even been answered.
 *
 * So every array the monitor is asked to show is asked of every kind of
 * element there is in the components this side of the executable.
 */
TEST(MonitorMarshal, AnArrayCountedOutToBeShown)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("libcore.so"), component));
    ASSERT_TRUE(component != nullptr);

    Integer klassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(klassNumber));
    Array<IMetaCoclass*> klasses(klassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(klasses));

    std::vector<ArrayAsked> noSizeToCountOut;
    std::vector<ArrayAsked> sizeKnown;

    for (Integer i = 0;  i < klasses.GetLength();  i++) {
        if (nullptr == klasses[i]) {
            continue;
        }
        Integer intfNumber = 0;
        if (FAILED(klasses[i]->GetInterfaceNumber(intfNumber)) ||
                                                        (intfNumber <= 0)) {
            continue;
        }
        Array<IMetaInterface*> intfs(intfNumber);
        if (FAILED(klasses[i]->GetAllInterfaces(intfs))) {
            continue;
        }

        for (Integer j = 0;  j < intfs.GetLength();  j++) {
            if (nullptr == intfs[j]) {
                continue;
            }
            Integer methodNumber = 0;
            if (FAILED(intfs[j]->GetMethodNumber(methodNumber)) ||
                                                        (methodNumber <= 0)) {
                continue;
            }
            Array<IMetaMethod*> methods(methodNumber);
            if (FAILED(intfs[j]->GetAllMethods(methods))) {
                continue;
            }

            for (Integer k = 0;  k < methods.GetLength();  k++) {
                if (nullptr == methods[k]) {
                    continue;
                }
                Integer paramNumber = 0;
                if (FAILED(methods[k]->GetParameterNumber(paramNumber))) {
                    continue;
                }

                for (Integer n = 0;  n < paramNumber;  n++) {
                    AutoPtr<IMetaParameter> param;
                    if (FAILED(methods[k]->GetParameter(n, param))) {
                        continue;
                    }
                    AutoPtr<IMetaType> type;
                    TypeKind kind = TypeKind::Unknown;
                    IOAttribute ioAttr;
                    if (FAILED(param->GetType(type)) ||
                            FAILED(type->GetTypeKind(kind)) ||
                                        FAILED(param->GetIOAttribute(ioAttr))) {
                        continue;
                    }
                    if (kind != TypeKind::Array) {
                        continue;
                    }

                    TypeKind elementKind = TypeKind::Unknown;
                    if (FAILED(ElementKindOfArray(type, elementKind))) {
                        continue;
                    }

                    ArrayAsked asked;
                    asked.method = methods[k];
                    asked.itIsHandedBackOut = (ioAttr == IOAttribute::OUT);
                    (void)methods[k]->GetName(asked.methodName);
                    (void)param->GetName(asked.paramName);

                    if (SizeOfElementIsKnown(elementKind)) {
                        sizeKnown.push_back(asked);
                    }
                    else {
                        noSizeToCountOut.push_back(asked);
                    }
                }
            }
        }
    }

    /** This is what the whole test is about, so it has to be here to be asked
     * about: a nothing that never gets as far as being counted out would look
     * like a test that answers. */
    ASSERT_FALSE(noSizeToCountOut.empty())
              << "no method of libcore.so takes an array of elements whose"
              << " size is not known, so nothing is being asked here";
    EXPECT_FALSE(sizeKnown.empty())
              << "no method of libcore.so takes an array of sized elements -"
              << " the two are counted out the same way at first";

    Integer asked = 0;
    for (const ArrayAsked& array : noSizeToCountOut) {
        // What goes in the parcel hardly matters: what is asked about here is
        // what the monitor makes of showing the argument, and it shows what
        // the array holds before there is anything in it too.
        AutoPtr<IParcel> parcel;
        ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, parcel));
        ASSERT_TRUE(parcel != nullptr);

        String shown;
        ECode ec;
        if (array.itIsHandedBackOut) {
            ec = MarshalUtils::UnUnmarshalResults(array.method, parcel, shown);
        }
        else {
            ec = MarshalUtils::UnMarshalArguments(array.method, parcel, shown);
        }

        EXPECT_EQ(NOERROR, ec)
                  << array.methodName << "(\"" << array.paramName
                  << "\"): an array of elements whose size is not known did"
                  << " not come to be shown, ECode: 0x" << std::hex << ec;
        EXPECT_LT(0, shown.GetByteLength())
                  << array.methodName << "(\"" << array.paramName
                  << "\"): the call was shown as nothing at all";

        if (++asked > 64) {
            break;    // enough of it; they are counted out the same way
        }
    }
}

/**
 * And an array whose elements have a size: those come back shown too, and are
 * counted out one element at a time - not one byte at a time, which is where a
 * count that came out wrong would tell on itself.
 */
TEST(MonitorMarshal, AnArrayOfElementsWithASizeComesBackShown)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("libcore.so"), component));
    ASSERT_TRUE(component != nullptr);

    Integer klassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(klassNumber));
    Array<IMetaCoclass*> klasses(klassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(klasses));

    Integer shownCount = 0;

    for (Integer i = 0;  i < klasses.GetLength();  i++) {
        if (nullptr == klasses[i]) {
            continue;
        }
        Integer intfNumber = 0;
        if (FAILED(klasses[i]->GetInterfaceNumber(intfNumber)) ||
                                                        (intfNumber <= 0)) {
            continue;
        }
        Array<IMetaInterface*> intfs(intfNumber);
        if (FAILED(klasses[i]->GetAllInterfaces(intfs))) {
            continue;
        }

        for (Integer j = 0;  j < intfs.GetLength();  j++) {
            if (nullptr == intfs[j]) {
                continue;
            }
            Integer methodNumber = 0;
            if (FAILED(intfs[j]->GetMethodNumber(methodNumber)) ||
                                                        (methodNumber <= 0)) {
                continue;
            }
            Array<IMetaMethod*> methods(methodNumber);
            if (FAILED(intfs[j]->GetAllMethods(methods))) {
                continue;
            }

            for (Integer k = 0;  k < methods.GetLength();  k++) {
                if (nullptr == methods[k]) {
                    continue;
                }
                Integer paramNumber = 0;
                if (FAILED(methods[k]->GetParameterNumber(paramNumber))) {
                    continue;
                }

                for (Integer n = 0;  n < paramNumber;  n++) {
                    AutoPtr<IMetaParameter> param;
                    if (FAILED(methods[k]->GetParameter(n, param))) {
                        continue;
                    }
                    AutoPtr<IMetaType> type;
                    TypeKind kind = TypeKind::Unknown;
                    IOAttribute ioAttr;
                    if (FAILED(param->GetType(type)) ||
                            FAILED(type->GetTypeKind(kind)) ||
                                        FAILED(param->GetIOAttribute(ioAttr))) {
                        continue;
                    }
                    if (kind != TypeKind::Array) {
                        continue;
                    }
                    TypeKind elementKind = TypeKind::Unknown;
                    if (FAILED(ElementKindOfArray(type, elementKind)) ||
                                        ! SizeOfElementIsKnown(elementKind)) {
                        continue;
                    }

                    // Enough bytes behind the request header to be an array of
                    // the size that was said.
                    std::vector<Byte> bytes;
                    for (Integer b = 0;  b < 96;  b++) {
                        bytes.push_back((Byte)0x41);
                    }
                    AutoPtr<IParcel> parcel;
                    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, parcel));
                    ASSERT_TRUE(parcel != nullptr);
                    ASSERT_EQ(NOERROR, parcel->SetData(
                                    reinterpret_cast<HANDLE>(bytes.data()),
                                    (Long)bytes.size()));

                    String shown;
                    String methodName;
                    (void)methods[k]->GetName(methodName);
                    ECode ec;
                    if (ioAttr == IOAttribute::OUT) {
                        ec = MarshalUtils::UnUnmarshalResults(
                                                    methods[k], parcel, shown);
                    }
                    else {
                        ec = MarshalUtils::UnMarshalArguments(
                                                    methods[k], parcel, shown);
                    }

                    EXPECT_EQ(NOERROR, ec)
                              << methodName << ": an array whose elements have"
                              << " a size was not shown, ECode: 0x"
                              << std::hex << ec;
                    EXPECT_LT(0, shown.GetByteLength()) << methodName;

                    shownCount++;
                    if (shownCount > 64) {
                        break;
                    }
                }
                if (shownCount > 64) {
                    break;
                }
            }
            if (shownCount > 64) {
                break;
            }
        }
        if (shownCount > 64) {
            break;
        }
    }

    EXPECT_LT(0, shownCount)
              << "no method of libcore.so takes an array of sized elements,"
              << " so none was asked to be shown";
}

/**
 * What is shown of a call is what the parcel of it holds, and a parcel may hold
 * less than the call was made with: it is cut short, or it was never written to
 * the end. What is asked of such a one is still asked - and the answer used to
 * be made up out of whatever the stack was holding where the value should have
 * been put, which is a value nobody asked with, shown as if they had.
 *
 * Missing is what it is said to be now, and the rest is shown all the same.
 */
TEST(MonitorMarshal, AParcelThatHoldsLessThanTheCallWasMadeWith)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("libcore.so"), component));
    ASSERT_TRUE(component != nullptr);

    std::vector<IMetaMethod*> methods;
    ASSERT_EQ(NOERROR, MethodsOfComponent(component, methods));

    /** Two arguments going into a call, the first of them one that can be put
     * in a parcel here: one to be there, and one not to be. */
    IMetaMethod* found = nullptr;
    String oneThatIsThere, oneThatIsNot;
    TypeKind kindThatIsThere = TypeKind::Unknown;

    for (IMetaMethod* method : methods) {
        std::vector<Parameter> params;
        if (FAILED(ParametersOfMethod(method, params))) {
            continue;
        }
        std::vector<Parameter> asked;
        for (const Parameter& param : params) {
            if ((param.ioAttr == IOAttribute::IN) ||
                                        (param.ioAttr == IOAttribute::IN_OUT)) {
                asked.push_back(param);
            }
        }
        if ((asked.size() < 2) || ! ValueOfKindCanBeWritten(asked[0].kind)) {
            continue;
        }
        found = method;
        oneThatIsThere = asked[0].name;
        kindThatIsThere = asked[0].kind;
        oneThatIsNot = asked[1].name;
        break;
    }

    ASSERT_TRUE(found != nullptr)
              << "no method of libcore.so takes two arguments of which the"
              << " first can be written here, so nothing is being asked";

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, parcel));
    ASSERT_TRUE(parcel != nullptr);
    ASSERT_EQ(NOERROR, WriteInFrontOfArguments(parcel));
    // one value, and after it nothing at all
    ASSERT_EQ(NOERROR, WriteValueOfKind(parcel, kindThatIsThere));

    String shown;
    EXPECT_EQ(NOERROR, MarshalUtils::UnMarshalArguments(found, parcel, shown));

    EXPECT_TRUE(shown.Contains(String("\"") + oneThatIsThere + "\":"))
              << shown.string();
    EXPECT_FALSE(shown.Contains(String("\"") + oneThatIsThere + "\":null"))
              << "what was in the parcel was shown as missing: " << shown.string();
    EXPECT_TRUE(shown.Contains(String("\"") + oneThatIsNot + "\":null"))
              << "what was not in the parcel was shown as something: "
              << shown.string();
}

/**
 * And the answer side of a call, where a parcel holds no answer at all: two
 * statements in front of it and nothing behind them. Every value asked of it is
 * a value it does not have.
 */
TEST(MonitorMarshal, AParcelThatHoldsNoAnswerAtAll)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("libcore.so"), component));
    ASSERT_TRUE(component != nullptr);

    std::vector<IMetaMethod*> methods;
    ASSERT_EQ(NOERROR, MethodsOfComponent(component, methods));

    IMetaMethod* found = nullptr;
    String handedBack;

    for (IMetaMethod* method : methods) {
        std::vector<Parameter> params;
        if (FAILED(ParametersOfMethod(method, params))) {
            continue;
        }
        for (const Parameter& param : params) {
            if ((param.ioAttr == IOAttribute::OUT) ||
                                        (param.ioAttr == IOAttribute::IN_OUT)) {
                found = method;
                handedBack = param.name;
                break;
            }
        }
        if (nullptr != found) {
            break;
        }
    }

    ASSERT_TRUE(found != nullptr)
              << "no method of libcore.so hands a value back, so nothing is"
              << " being asked";

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, parcel));
    ASSERT_TRUE(parcel != nullptr);
    ASSERT_EQ(NOERROR, parcel->WriteInteger(0));
    ASSERT_EQ(NOERROR, parcel->WriteLong(2));

    String shown;
    EXPECT_EQ(NOERROR, MarshalUtils::UnUnmarshalResults(found, parcel, shown));

    EXPECT_TRUE(shown.Contains(String("\"") + handedBack + "\":null"))
              << "a parcel that answered nothing was shown as having answered: "
              << shown.string();
}

/**
 * And a parcel that does hold the whole of a call: everything asked of it is
 * there, and so nothing of it is said to be missing - which is what the two
 * above would have got wrong had they been made too strict.
 */
TEST(MonitorMarshal, AParcelThatHoldsTheWholeCall)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("libcore.so"), component));
    ASSERT_TRUE(component != nullptr);

    std::vector<IMetaMethod*> methods;
    ASSERT_EQ(NOERROR, MethodsOfComponent(component, methods));

    IMetaMethod* found = nullptr;
    std::vector<Parameter> asked;

    for (IMetaMethod* method : methods) {
        std::vector<Parameter> params;
        if (FAILED(ParametersOfMethod(method, params))) {
            continue;
        }
        std::vector<Parameter> ins;
        Boolean allOfThem = true;
        for (const Parameter& param : params) {
            if ((param.ioAttr == IOAttribute::IN) ||
                                        (param.ioAttr == IOAttribute::IN_OUT)) {
                if (! ValueOfKindCanBeWritten(param.kind)) {
                    allOfThem = false;
                    break;
                }
                ins.push_back(param);
            }
        }
        if (allOfThem && (ins.size() >= 1) && (ins.size() <= 3)) {
            found = method;
            asked = ins;
            break;
        }
    }

    ASSERT_TRUE(found != nullptr)
              << "no method of libcore.so takes arguments that can all be"
              << " written here, so nothing is being asked";

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, parcel));
    ASSERT_TRUE(parcel != nullptr);
    ASSERT_EQ(NOERROR, WriteInFrontOfArguments(parcel));
    for (const Parameter& param : asked) {
        ASSERT_EQ(NOERROR, WriteValueOfKind(parcel, param.kind))
                  << param.name.string();
    }

    String shown;
    EXPECT_EQ(NOERROR, MarshalUtils::UnMarshalArguments(found, parcel, shown));

    for (const Parameter& param : asked) {
        EXPECT_FALSE(shown.Contains(String("\"") + param.name + "\":null"))
                  << param.name.string() << " was in the parcel and was shown"
                  << " as missing: " << shown.string();
    }
}

/**
 * A record of a call, put together the way WriteRtmInvokeMethod() puts one
 * together: the header, then the parcel data, and behind it - with whatever
 * padding it takes for a ComponentID to be read out of that place - the
 * ComponentID of the coclass and the uri it names. What stands in
 * coclassID.mCid is how far into the record the ComponentID is, which is what
 * is written, and what DeserializeRtmInvokeMethod() turns back into a pointer.
 */
void BuildRecord(
    /* [in] */ size_t parcelSize,
    /* [in] */ const char* uri,
    /* [out] */ Array<Byte>& record,
    /* [out] */ size_t& offsetOfCid)
{
    ComponentID cid;
    memset(&cid, 0, sizeof(ComponentID));

    offsetOfCid = sizeof(RTM_InvokeMethod) + parcelSize;
    offsetOfCid = (offsetOfCid + alignof(ComponentID) - 1) &
                                            ~(alignof(ComponentID) - 1);

    size_t len = offsetOfCid + sizeof(ComponentID) + strlen(uri) + 1;
    record = Array<Byte>(len);
    Byte* p = record.GetPayload();
    if (nullptr == p) {
        return;
    }
    memset(p, 0, len);

    RTM_InvokeMethod* rtm = (RTM_InvokeMethod*)p;
    rtm->length = len;
    rtm->coclassID.mCid = (ComponentID*)offsetOfCid;
    memcpy(p + offsetOfCid, &cid, sizeof(ComponentID));
    strcpy((char*)(p + offsetOfCid + sizeof(ComponentID)), uri);
}

/**
 * A record that is whole: the ComponentID is in it, and the uri it names ends
 * in it. What is asked of the deserializing is answered with the record, and
 * with a ComponentID that lies inside it.
 */
TEST(MonitorRecord, ARecordThatWasWrittenComesBackRead)
{
    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, "http://como.component", record, offset);
    ASSERT_FALSE(record.IsNull());

    RTM_InvokeMethod* rtm = (RTM_InvokeMethod*)record.GetPayload();
    RTM_InvokeMethod* read = RuntimeMonitor::DeserializeRtmInvokeMethod(rtm,
                                                            record.GetLength());
    ASSERT_NE(nullptr, read);
    EXPECT_EQ((HANDLE)rtm + offset, (HANDLE)read->coclassID.mCid);
    EXPECT_STREQ("http://como.component", read->coclassID.mCid->mUri);
}

/**
 * A record that ends in the middle of the ComponentID. The mUri of it is not
 * read out of the record, it is written into it - eight bytes at offset 16 of
 * it - and those eight bytes are not in a record that stops at eight.
 *
 * What is asked of the deserializing is to say so, and to write nothing: not
 * into the bytes it was given, and not past them.
 */
TEST(MonitorRecord, AComponentIDThatDoesNotFitInTheRecord)
{
    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, "http://como.component", record, offset);
    ASSERT_FALSE(record.IsNull());

    size_t cutShort = offset + 8;
    Array<Byte> bytes(cutShort);
    ASSERT_FALSE(bytes.IsNull());
    Byte* p = bytes.GetPayload();
    memcpy(p, record.GetPayload(), cutShort);

    RTM_InvokeMethod* rtm = (RTM_InvokeMethod*)p;
    rtm->length = cutShort;

    EXPECT_EQ(nullptr, RuntimeMonitor::DeserializeRtmInvokeMethod(rtm, cutShort));
}

/**
 * And how long the record is is what the record says, not what was handed over:
 * fewer bytes than it claims were given, and a ComponentID inside them is not a
 * ComponentID in the bytes there are.
 */
TEST(MonitorRecord, ARecordThatClaimsMoreThanWasHandedOver)
{
    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, "http://como.component", record, offset);
    ASSERT_FALSE(record.IsNull());

    size_t room = sizeof(RTM_InvokeMethod) + 32;
    Array<Byte> bytes(room);
    ASSERT_FALSE(bytes.IsNull());
    Byte* p = bytes.GetPayload();
    memset(p, 0x5A, room);
    // the header is all that was handed over
    memcpy(p, record.GetPayload(), sizeof(RTM_InvokeMethod));

    EXPECT_EQ(nullptr, RuntimeMonitor::DeserializeRtmInvokeMethod(
                                (RTM_InvokeMethod*)p, sizeof(RTM_InvokeMethod)));

    for (size_t i = sizeof(RTM_InvokeMethod);  i < room;  i++) {
        EXPECT_EQ((Byte)0x5A, p[i])
                  << "written into the bytes that were not handed over, at "
                  << i;
    }
}

/**
 * Where the ComponentID is said to be is a number that came in with the record,
 * and it may point into the header itself: turning that into a pointer writes
 * the mUri of it over the header, which is not what a record holds there.
 */
TEST(MonitorRecord, AComponentIDThatLiesInsideTheHeader)
{
    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, "http://como.component", record, offset);
    ASSERT_FALSE(record.IsNull());

    RTM_InvokeMethod* rtm = (RTM_InvokeMethod*)record.GetPayload();
    rtm->coclassID.mCid = (ComponentID*)16;    // 16: inside the header
    rtm->uuid64 = 0x1234;

    EXPECT_EQ(nullptr, RuntimeMonitor::DeserializeRtmInvokeMethod(rtm,
                                                            record.GetLength()));
    EXPECT_EQ(0x1234, rtm->uuid64)
              << "the header was written over: " << rtm->uuid64;
}

/**
 * What the ComponentID names is read as a string afterwards, and a string that
 * does not end inside the record is not one that is in it: the uri of this one
 * is cut off before its end.
 */
TEST(MonitorRecord, AUriThatDoesNotEndInsideTheRecord)
{
    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, "http://como.component", record, offset);
    ASSERT_FALSE(record.IsNull());

    // the ComponentID is whole, and the uri behind it is not: two bytes of it,
    // and no end
    size_t cutShort = offset + sizeof(ComponentID) + 2;
    Array<Byte> bytes(cutShort);
    ASSERT_FALSE(bytes.IsNull());
    Byte* p = bytes.GetPayload();
    memcpy(p, record.GetPayload(), cutShort);

    RTM_InvokeMethod* rtm = (RTM_InvokeMethod*)p;
    rtm->length = cutShort;

    EXPECT_EQ(nullptr, RuntimeMonitor::DeserializeRtmInvokeMethod(rtm, cutShort));
}

#ifdef RPC_OVER_ZeroMQ_SUPPORT

namespace {

/** A command of the monitor is a message: only these bytes, and not one more. */
class MonitorMessage
{
public:
    explicit MonitorMessage(
        /* [in] */ size_t size)
    {
        if (zmq_msg_init_size(&mMessage, size) != 0) {
            mThere = false;
            return;
        }
        mThere = true;
        mSize = size;

        /** Nothing in it ends anything until it is made to, which is what a
         * message off a socket is like too: whoever wrote it says how far it
         * goes, and no further. */
        if (size > 0) {
            memset(zmq_msg_data(&mMessage), 0x41, size);
        }
    }

    ~MonitorMessage()
    {
        if (mThere) {
            zmq_msg_close(&mMessage);
        }
    }

    Boolean IsWritten()
    {
        return mThere;
    }

    zmq_msg_t& TheMessage()
    {
        return mMessage;
    }

    /** Twelve bytes of this are what stands in front of what it says. */
    void SayCommandIs(
        /* [in] */ RTM_CommandType command)
    {
        if (mSize < sizeof(RTM_Command)) {
            return;
        }
        RTM_Command* said = reinterpret_cast<RTM_Command*>(
                                                    zmq_msg_data(&mMessage));
        said->length = (Long)mSize;
        said->command = command;
        said->param = 0;
    }

    /** Text that is asked for by name, ending inside this message. */
    void SayTextIs(
        /* [in] */ const char* text)
    {
        size_t len = strlen(text) + 1;
        if (mSize < sizeof(RTM_Command) + len) {
            return;
        }
        memcpy(reinterpret_cast<Byte*>(zmq_msg_data(&mMessage)) +
                                                sizeof(RTM_Command), text, len);
    }

private:
    zmq_msg_t mMessage;
    size_t mSize = 0;
    Boolean mThere = false;
};

} // namespace

/**
 * A command of the monitor says what it wants in twelve bytes: what it wants
 * stands in front of what else there is in the message, and there is nothing
 * to say about either of them unless those twelve are there. A message that
 * does not hold them is a message nobody wrote, and it is read here as one
 * that did anyway - the bytes behind it are what the command is then taken to
 * be.
 */
TEST(MonitorCommand, AMessageTooShortToBeACommand)
{
    // Twelve bytes is not much, but it is a twelfth part of nothing at all.
    const size_t SIZES[] = { 0, 1, 2, 4, 8, 9, 10, 11 };

    for (size_t size : SIZES) {
        MonitorMessage message(size);
        ASSERT_TRUE(message.IsWritten()) << "no message of " << size
                                         << " byte(s) could be made";
        message.SayCommandIs(RTM_CommandType::CMD_BY_STRING);

        Array<Byte> answered;
        ECode ec = RuntimeMonitor::RuntimeMonitorMsgProcessor(
                                                message.TheMessage(), answered);

        /** What is not a command is not obeyed, and it is not answered either:
         * nothing in it says what it wanted. */
        EXPECT_TRUE(FAILED(ec))
                  << "a message of " << size << " byte(s) was taken as a"
                  << " command of the monitor, ECode: 0x" << std::hex << ec;
        if (FAILED(ec)) {
            continue;
        }
        EXPECT_TRUE(nullptr == answered.GetPayload())
                  << "a message of " << size << " byte(s) was answered out of"
                  << " bytes behind it";
    }
}

/**
 * And a message that does hold those twelve, and no more than them: what a
 * command says is text standing behind them, and text ends at a zero byte of
 * its own. Where those bytes run out before it does, looking for the end of it
 * goes out of the message and keeps going, and what comes back is whatever was
 * standing there in the heap beside it - said back to whoever asked, however
 * far from themselves it was.
 */
TEST(MonitorCommand, ACommandWhoseTextEndsOutsideTheMessage)
{
    const size_t SIZES[] = { 0, 1, 4, 8 };

    for (size_t more : SIZES) {
        MonitorMessage message(sizeof(RTM_Command) + more);
        ASSERT_TRUE(message.IsWritten()) << "no message could be made";
        message.SayCommandIs(RTM_CommandType::CMD_BY_STRING);

        Array<Byte> answered;
        ECode ec = RuntimeMonitor::RuntimeMonitorMsgProcessor(
                                                message.TheMessage(), answered);

        EXPECT_TRUE(FAILED(ec))
                  << "a command asking by name ended outside its own message"
                  << " and was answered all the same, ECode: 0x"
                  << std::hex << ec;
    }
}

/**
 * And a command that is whole: twelve bytes in front, the text behind them
 * ending within the message, nothing else asked of anyone. Such a one is
 * answered, which is the whole point of asking it.
 */
TEST(MonitorCommand, ACommandThatIsWhole)
{
    const char* TEXT = "Hello = world\n";

    MonitorMessage message(sizeof(RTM_Command) + strlen(TEXT) + 1);
    ASSERT_TRUE(message.IsWritten()) << "no message could be made";
    message.SayCommandIs(RTM_CommandType::CMD_BY_STRING);
    message.SayTextIs(TEXT);

    Array<Byte> answered;
    ECode ec = RuntimeMonitor::RuntimeMonitorMsgProcessor(
                                                message.TheMessage(), answered);

    EXPECT_EQ(NOERROR, ec)
              << "a command that was answered by nothing at all, ECode: 0x"
              << std::hex << ec;
    EXPECT_TRUE(nullptr != answered.GetPayload())
              << "a command that was obeyed and answered with nothing";
    EXPECT_LT(0, answered.GetLength())
              << "a command obeyed without a word said back";
}

#endif

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
