#include <comoobj.h>
#include <comoobjapi.h>
#include <comoreflapi.h>
#include <comorpc.h>
#include <comointfs.h>
#include <MarshalUtils.h>
#include <RuntimeMonitor.h>
#include <como/core/SyncObject.h>
#include <como/core/Thread.h>
#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <unistd.h>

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
    /* [in] */ size_t sizeOfParcel,
    /* [in] */ const ComponentID* cid,
    /* [out] */ Array<Byte>& record,
    /* [out] */ size_t& offsetOfCid)
{
    ComponentID cidWritten;
    memset(&cidWritten, 0, sizeof(ComponentID));
    if (nullptr != cid) {
        memcpy(&cidWritten, cid, sizeof(ComponentID));
    }
    const char* uri = cidWritten.mUri;
    if (nullptr == uri) {
        uri = "";
    }

    offsetOfCid = sizeof(RTM_InvokeMethod) + sizeOfParcel;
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
    rtm->sizeOfParcel = sizeOfParcel;
    rtm->coclassID.mCid = (ComponentID*)offsetOfCid;
    memcpy(p + offsetOfCid, &cidWritten, sizeof(ComponentID));
    strcpy((char*)(p + offsetOfCid + sizeof(ComponentID)), uri);
}

/**
 * A record that is whole: the ComponentID is in it, and the uri it names ends
 * in it. What is asked of the deserializing is answered with the record, and
 * with a ComponentID that lies inside it.
 */
TEST(MonitorRecord, ARecordThatWasWrittenComesBackRead)
{
    ComponentID cidWritten;
    memset(&cidWritten, 0, sizeof(ComponentID));
    cidWritten.mUri = "http://como.component";

    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, &cidWritten, record, offset);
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
    ComponentID cidWritten;
    memset(&cidWritten, 0, sizeof(ComponentID));
    cidWritten.mUri = "http://como.component";

    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, &cidWritten, record, offset);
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
    ComponentID cidWritten;
    memset(&cidWritten, 0, sizeof(ComponentID));
    cidWritten.mUri = "http://como.component";

    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, &cidWritten, record, offset);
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
    ComponentID cidWritten;
    memset(&cidWritten, 0, sizeof(ComponentID));
    cidWritten.mUri = "http://como.component";

    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, &cidWritten, record, offset);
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
    ComponentID cidWritten;
    memset(&cidWritten, 0, sizeof(ComponentID));
    cidWritten.mUri = "http://como.component";

    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, &cidWritten, record, offset);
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

/**
 * A method of a component, and what it takes for the monitor to ask about it:
 * the coclass it belongs to and the interface it is declared in make up the
 * CoclassID and the InterfaceID of the record, and the index is the number the
 * record hands straight to GetMethod() - see DumpRtmInvokeMethod().
 *
 * What is looked for is a method taking two arguments into the call, of which
 * the first can be put into a parcel here and the second takes eight bytes to be
 * read back out of one: a parcel that stopped four bytes too early then holds
 * the second of them neither wholly nor not at all.
 */
struct MethodOfItsComponent
{
    AutoPtr<IMetaCoclass> klass;
    AutoPtr<IMetaInterface> intf;
    AutoPtr<IMetaMethod> method;
    Integer index = 0;
    Parameter asked[2];
};

ECode MethodAskedOfItsComponent(
    /* [in] */ IMetaComponent* component,
    /* [out] */ MethodOfItsComponent& found)
{
    Integer klassNumber = 0;
    FAIL_RETURN(component->GetCoclassNumber(klassNumber));
    Array<IMetaCoclass*> klasses(klassNumber);
    FAIL_RETURN(component->GetAllCoclasses(klasses));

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
                std::vector<Parameter> params;
                if (FAILED(ParametersOfMethod(methods[k], params))) {
                    continue;
                }
                std::vector<Parameter> asked;
                for (const Parameter& param : params) {
                    if ((param.ioAttr == IOAttribute::IN) ||
                                        (param.ioAttr == IOAttribute::IN_OUT)) {
                        asked.push_back(param);
                    }
                }
                if (asked.size() < 2) {
                    continue;
                }
                /**
                 * Of the first nothing is asked here but that its shape is known,
                 * so that what precedes the second in the parcel can be counted
                 * out; the second is what eight bytes are needed for.
                 */
                if ((asked[0].kind == TypeKind::String) ||
                                    ! ValueOfKindCanBeWritten(asked[0].kind)) {
                    continue;
                }
                if ((asked[1].kind != TypeKind::Long) &&
                                        (asked[1].kind != TypeKind::Double)) {
                    continue;
                }

                found.klass = klasses[i];
                found.intf = intfs[j];
                found.method = methods[k];
                found.index = k;
                found.asked[0] = asked[0];
                found.asked[1] = asked[1];
                return NOERROR;
            }
        }
    }
    return E_NOT_FOUND_EXCEPTION;
}

/**
 * The record the monitor writes of a call, asked about afterwards exactly the
 * way anyone asks about it: written into the queue of the calls this process
 * serves, and read back out through the command of the monitor that shows them.
 * What comes back is the text the monitor makes of the record, and every byte of
 * it went through the door everybody else comes in by.
 */
ECode WriteAndDumpRecord(
    /* [in] */ MethodOfItsComponent& asked,
    /* [in] */ IParcel* parcel,
    /* [out] */ String& shown)
{
    CoclassID clsId;
    FAIL_RETURN(asked.klass->GetCoclassID(clsId));
    InterfaceID iid;
    FAIL_RETURN(asked.intf->GetInterfaceID(iid));

    FAIL_RETURN(RuntimeMonitor::StartMonitorOnce());
    FAIL_RETURN(RuntimeMonitor::WriteRtmInvokeMethod(1, 2, clsId, iid,
                        RTM_ParamTransDirection::CALL_METHOD, asked.index,
                        parcel, RTM_WhichQueue::InvokeMethodServerQueue));

    MonitorMessage question(sizeof(RTM_Command));
    if (! question.IsWritten()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    question.SayCommandIs(RTM_CommandType::CMD_Server_Dump_InvokeMethod);

    Array<Byte> answered;
    FAIL_RETURN(RuntimeMonitor::RuntimeMonitorMsgProcessor(
                                        question.TheMessage(), answered));
    if (nullptr == answered.GetPayload()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    shown = String((const char*)answered.GetPayload());
    return NOERROR;
}

/**
 * A parcel that stopped in the middle of an argument - thirty-six bytes, which
 * is four short of holding it, and thirty-six is not a multiple of eight, so
 * WriteRtmInvokeMethod() has to put four bytes in front of the ComponentID that
 * goes in behind them. Four bytes no call ever made.
 */
ECode WriteAShortenedParcel(
    /* [in] */ MethodOfItsComponent& asked,
    /* [out] */ AutoPtr<IParcel>& parcel)
{
    constexpr size_t SIZE_SHORTENED = 36;

    AutoPtr<IParcel> whole;
    if (FAILED(CoCreateParcel(RPCType::Local, whole)) || (nullptr == whole)) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    ECode ec = WriteInFrontOfArguments(whole);
    if (FAILED(ec)) {
        return ec;
    }
    ec = WriteValueOfKind(whole, asked.asked[0].kind);
    if (FAILED(ec)) {
        return ec;
    }

    Long dataSize = 0;
    HANDLE data = 0;
    FAIL_RETURN(whole->GetDataSize(dataSize));
    FAIL_RETURN(whole->GetData(data));

    Array<Byte> bytes(SIZE_SHORTENED);
    Byte* p = bytes.GetPayload();
    if (nullptr == p) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    memset(p, 0x41, SIZE_SHORTENED);
    memcpy(p, (Byte*)data, (dataSize < (Long)SIZE_SHORTENED) ? dataSize :
                                                    (Long)SIZE_SHORTENED);

    AutoPtr<IParcel> shortened;
    if (FAILED(CoCreateParcel(RPCType::Local, shortened)) ||
                                                    (nullptr == shortened)) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    FAIL_RETURN(shortened->SetData((HANDLE)p, SIZE_SHORTENED));

    parcel = shortened;
    return NOERROR;
}

AutoPtr<IMetaComponent> ComponentOfLibcore()
{
    AutoPtr<IClassLoader> loader;
    if (FAILED(CoGetBootClassLoader(loader)) || (nullptr == loader)) {
        return nullptr;
    }
    AutoPtr<IMetaComponent> component;
    if (FAILED(loader->LoadComponent(String("libcore.so"), component))) {
        return nullptr;
    }
    return component;
}

/**
 * A call whose parcel stopped four bytes too early is a call whose padding
 * answers for those four bytes: handed over along with the parcel, they give
 * back a value nobody asked with, and what was made with less than it should
 * have been is shown as made with a zero.
 *
 * What is asked of the record is what its parcel holds, and no more than it.
 */
TEST(MonitorDump, AParcelThatStoppedAFewBytesTooEarly)
{
    AutoPtr<IMetaComponent> component = ComponentOfLibcore();
    ASSERT_TRUE(component != nullptr);

    MethodOfItsComponent asked;
    ASSERT_EQ(NOERROR, MethodAskedOfItsComponent(component, asked))
              << "no method of libcore.so takes two arguments into the call of"
              << " which the second is read back out of eight bytes, so"
              << " nothing is being asked";

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, WriteAShortenedParcel(asked, parcel));

    String shown;
    ASSERT_EQ(NOERROR, WriteAndDumpRecord(asked, parcel, shown));

    EXPECT_TRUE(shown.Contains(String("\"") + asked.asked[0].name + "\":"))
              << shown.string();
    EXPECT_FALSE(shown.Contains(String("\"") + asked.asked[0].name + "\":null"))
              << "what was in the parcel was shown as missing: " << shown.string();
    EXPECT_TRUE(shown.Contains(String("\"") + asked.asked[1].name + "\":null"))
              << "what was not wholly in the parcel was shown as something: "
              << shown.string();
}

/**
 * And a parcel that holds the whole call is handed over whole: how much of the
 * record is parcel data is not the record minus what is known about the rest of
 * it, it is written in the record.
 */
TEST(MonitorDump, ARecordThatHoldsTheWholeParcel)
{
    AutoPtr<IMetaComponent> component = ComponentOfLibcore();
    ASSERT_TRUE(component != nullptr);

    MethodOfItsComponent asked;
    ASSERT_EQ(NOERROR, MethodAskedOfItsComponent(component, asked));

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, parcel));
    ASSERT_TRUE(parcel != nullptr);
    ASSERT_EQ(NOERROR, WriteInFrontOfArguments(parcel));
    ASSERT_EQ(NOERROR, WriteValueOfKind(parcel, asked.asked[0].kind));
    ASSERT_EQ(NOERROR, WriteValueOfKind(parcel, asked.asked[1].kind));

    String shown;
    ASSERT_EQ(NOERROR, WriteAndDumpRecord(asked, parcel, shown));

    EXPECT_FALSE(shown.Contains(String("\"") + asked.asked[0].name + "\":null"))
              << "what was in the parcel was shown as missing: " << shown.string();
    EXPECT_FALSE(shown.Contains(String("\"") + asked.asked[1].name + "\":null"))
              << "what was in the parcel was shown as missing: " << shown.string();
}

/**
 * How much parcel data there is is written in the record, and it is written to
 * be had: a size that is not in the record is not believed, and what it names is
 * not handed over.
 */
TEST(MonitorDump, ARecordThatSaysItsParcelIsLongerThanItHolds)
{
    AutoPtr<IMetaComponent> component = ComponentOfLibcore();
    ASSERT_TRUE(component != nullptr);

    MethodOfItsComponent asked;
    ASSERT_EQ(NOERROR, MethodAskedOfItsComponent(component, asked));

    /** The component and the coclass are named for the record the way a call
     * names them, so that what DumpRtmInvokeMethod() asks about first - the
     * metadata of the coclass - is answered before the parcel is looked at. */
    ComponentID cid;
    ASSERT_EQ(NOERROR, component->GetComponentID(cid));
    CoclassID clsId;
    ASSERT_EQ(NOERROR, asked.klass->GetCoclassID(clsId));
    InterfaceID iid;
    ASSERT_EQ(NOERROR, asked.intf->GetInterfaceID(iid));

    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, &cid, record, offset);
    ASSERT_FALSE(record.IsNull());

    RTM_InvokeMethod* rtm = (RTM_InvokeMethod*)record.GetPayload();
    rtm->coclassID.mUuid = clsId.mUuid;
    rtm->interfaceID_mUuid = iid.mUuid;
    ASSERT_NE(nullptr, RuntimeMonitor::DeserializeRtmInvokeMethod(rtm,
                                                            record.GetLength()));

    // the whole record is parcel data, it says, ComponentID and all
    rtm->sizeOfParcel = record.GetLength();

    String shown;
    EXPECT_TRUE(FAILED(RuntimeMonitor::DumpRtmInvokeMethod(rtm, shown)))
              << "a record whose parcel runs past what it holds was shown: "
              << shown.string();
}

/**
 * A record of a call made at `microseconds`, put together the way
 * WriteRtmInvokeMethod() puts one together and read back afterwards. What is
 * named in it - the component, the coclass, the interface - is named after real
 * ones out of libcore.so, so that everything DumpRtmInvokeMethod() asks about
 * first is answered, and what there is left to look at is what it makes of the
 * time.
 */
ECode DumpRecordMadeAt(
    /* [in] */ IMetaComponent* component,
    /* [in] */ MethodOfItsComponent& asked,
    /* [in] */ Long microseconds,
    /* [out] */ String& shown)
{
    ComponentID cid;
    FAIL_RETURN(component->GetComponentID(cid));
    CoclassID clsId;
    FAIL_RETURN(asked.klass->GetCoclassID(clsId));
    InterfaceID iid;
    FAIL_RETURN(asked.intf->GetInterfaceID(iid));

    Array<Byte> record;
    size_t offset = 0;
    BuildRecord(0, &cid, record, offset);
    if (record.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    RTM_InvokeMethod* rtm = (RTM_InvokeMethod*)record.GetPayload();
    rtm->coclassID.mUuid = clsId.mUuid;
    rtm->interfaceID_mUuid = iid.mUuid;
    rtm->time = microseconds;
    if (nullptr == RuntimeMonitor::DeserializeRtmInvokeMethod(rtm,
                                                            record.GetLength())) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return RuntimeMonitor::DumpRtmInvokeMethod(rtm, shown);
}

/**
 * Nineteen characters is what such a date takes, and twenty bytes was all it was
 * ever given: none too many for it, and a year with more figures in it than four
 * is one strftime does not put there. Nor does it put any part of one there, nor
 * say so - it answers 0 and touches not a byte. What is read out afterwards is
 * what this stack was holding, and however much of what stands behind it as
 * well, until a zero byte happens along.
 *
 * Eight thousand years either way is all it takes, and a time that came in with
 * the record is not asked whether it is nearer than that.
 */
TEST(MonitorDump, ATimeTooFarOffToBeWrittenInTwentyBytes)
{
    const Long MICROSECONDS[] = { 1000000000000000000LL,
                                  -1000000000000000000LL,
                                  9000000000000000000LL };
    const char* YEARS[] = { "33658-", "-29719-", "287168-" };

    AutoPtr<IMetaComponent> component = ComponentOfLibcore();
    ASSERT_TRUE(component != nullptr);

    MethodOfItsComponent asked;
    ASSERT_EQ(NOERROR, MethodAskedOfItsComponent(component, asked));

    const size_t NUMBER = sizeof(MICROSECONDS) / sizeof(MICROSECONDS[0]);

    for (size_t i = 0;  i < NUMBER;  i++) {
        String shown;
        ASSERT_EQ(NOERROR, DumpRecordMadeAt(component, asked,
                                                MICROSECONDS[i], shown))
                  << "a call made at " << MICROSECONDS[i]
                  << " was not shown at all";

        EXPECT_TRUE(shown.Contains(String("\"time\":\"") + YEARS[i]))
                  << "a call made at " << MICROSECONDS[i] << " was shown as made"
                  << " at whatever this stack was holding, and not at what is"
                  << " written in the record: " << shown.string();
    }
}

/**
 * And a time that does fit is still said as a date: twenty bytes held a year of
 * four figures exactly, and not one figure beside it.
 */
TEST(MonitorDump, ATimeThatDoesFitInTwentyBytes)
{
    AutoPtr<IMetaComponent> component = ComponentOfLibcore();
    ASSERT_TRUE(component != nullptr);

    MethodOfItsComponent asked;
    ASSERT_EQ(NOERROR, MethodAskedOfItsComponent(component, asked));

    // 2024-10-27 04:33:20 GMT, whatever calendar it is asked about in
    String shown;
    ASSERT_EQ(NOERROR, DumpRecordMadeAt(component, asked, 1730000000000000LL,
                                                                        shown));

    EXPECT_TRUE(shown.Contains("\"time\":\"2024-"))
              << "a date that fits was not said as a date: " << shown.string();
    EXPECT_TRUE(shown.Contains(".000 "))
              << "what stands behind the seconds is not what came in with the"
              << " record: " << shown.string();
}

#endif

/**
 * What is shown of an array has to be the array: all of it, and nothing past
 * it. `mSize` is how many elements the array holds and not how many bytes, and
 * what stands in it is the kind it says it holds - which is the kind that came
 * over the parcel, and is not always the kind the method declares.
 */
namespace {

/**
 * A method that takes one array and nothing else: the first thing in the
 * parcel is then the array, and what is asked about below is what the monitor
 * makes of it.
 */
Boolean FindMethodTaking(
    /* [in] */ TypeKind elementKind,
    /* [out] */ AutoPtr<IMetaMethod>& method,
    /* [out] */ String& methodName)
{
    AutoPtr<IClassLoader> loader;
    if (FAILED(CoGetBootClassLoader(loader)) || (nullptr == loader)) {
        return false;
    }

    AutoPtr<IMetaComponent> component;
    if (FAILED(loader->LoadComponent(String("libcore.so"), component)) ||
                                                    (nullptr == component)) {
        return false;
    }

    Integer klassNumber = 0;
    if (FAILED(component->GetCoclassNumber(klassNumber)) ||
                                                        (klassNumber <= 0)) {
        return false;
    }
    Array<IMetaCoclass*> klasses(klassNumber);
    if (FAILED(component->GetAllCoclasses(klasses))) {
        return false;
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
            Array<IMetaMethod*> methods(methodNumber);
            if (FAILED(intfs[j]->GetAllMethods(methods))) {
                continue;
            }

            for (Integer k = 0;  k < methods.GetLength();  k++) {
                if (nullptr == methods[k]) {
                    continue;
                }
                Integer paramNumber = 0;
                if (FAILED(methods[k]->GetParameterNumber(paramNumber)) ||
                                                        (paramNumber < 1)) {
                    continue;
                }
                AutoPtr<IMetaParameter> param;
                if (FAILED(methods[k]->GetParameter(0, param))) {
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
                if ((kind != TypeKind::Array) ||
                                            (ioAttr != IOAttribute::IN)) {
                    continue;
                }
                TypeKind found = TypeKind::Unknown;
                if (FAILED(ElementKindOfArray(type, found))) {
                    continue;
                }
                if (found != elementKind) {
                    continue;
                }

                method = methods[k];
                (void)methods[k]->GetName(methodName);
                return true;
            }
        }
    }
    return false;
}

/**
 * An array written into a parcel the way the parcel itself writes one, and the
 * parcel asked to start over from the beginning of it.
 */
ECode ParcelHoldingOneArray(
    /* [in] */ TypeKind kind,
    /* [in] */ Long elementNumber,
    /* [out] */ AutoPtr<IParcel>& parcel)
{
    if (FAILED(CoCreateParcel(RPCType::Local, parcel)) ||
                                                    (nullptr == parcel)) {
        return E_RUNTIME_EXCEPTION;
    }

    /**
     * What a parcel of a call holds in front of the arguments: three Integers
     * and a Long, eight bytes apiece, and it is past those that UnMarshalArguments
     * starts asking.
     */
    ECode ec = parcel->WriteInteger(0);
    if (SUCCEEDED(ec)) {
        ec = parcel->WriteInteger(1);
    }
    if (SUCCEEDED(ec)) {
        ec = parcel->WriteInteger(4);
    }
    if (SUCCEEDED(ec)) {
        ec = parcel->WriteLong(2);
    }
    if (FAILED(ec)) {
        return ec;
    }

    /**
     * Doubles are written as Doubles - one does not show 1.0 by filling eight
     * bytes with something - and everything else is filled with the same byte,
     * which is then the byte that comes back.
     */
    if (TypeKind::Double == kind) {
        Array<Double> doubles = Array<Double>::Allocate(elementNumber);
        for (Long i = 0;  i < elementNumber;  i++) {
            doubles[i] = (Double)i + 1.0;
        }
        return parcel->WriteArray(doubles);
    }

    Triple array;
    array.mType = kind;
    array.mSize = elementNumber;
    array.AllocData(elementNumber * sizeof(Long));    // room for the widest
    if (nullptr == array.mData) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    memset(array.mData, 0x41, array.mSize * sizeof(Long));

    ECode ec2 = parcel->WriteArray(array);
    array.FreeData();
    if (FAILED(ec2)) {
        return ec2;
    }
    return parcel->SetDataPosition(0);
}

/**
 * How many times `what` stands in `shown`: an element of eight bytes all of
 * them 0x41 is shown as sixteen of them, so counting them is counting the
 * elements that came to be shown.
 */
Integer TimesStandingIn(
    /* [in] */ const String& shown,
    /* [in] */ const char* what)
{
    if (shown.IsEmpty()) {
        return 0;
    }

    Integer times = 0;
    const char* at = shown.string();
    while (nullptr != (at = strstr(at, what))) {
        times++;
        at += strlen(what);
    }
    return times;
}

} // namespace

/**
 * An array whose elements are eight bytes wide, written into the parcel the
 * way the parcel itself writes one: `mSize` of them, and `mSize` of them is not
 * `mSize` bytes. A walk that goes by bytes up to `mSize` stops after one.
 */
TEST(MonitorMarshal, AnArrayOfDoublesComesBackShownWhole)
{
    AutoPtr<IMetaMethod> method;
    String methodName;
    ASSERT_TRUE(FindMethodTaking(TypeKind::Double, method, methodName))
              << "no method of libcore.so takes an array of Doubles first, so"
              << " none was asked to be shown";

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, ParcelHoldingOneArray(TypeKind::Double, 3, parcel));

    String shown;
    ASSERT_EQ(NOERROR, MarshalUtils::UnMarshalArguments(method, parcel, shown))
              << methodName;

    EXPECT_EQ(3, TimesStandingIn(shown, ".00"))
              << "three Doubles were handed over and this is what was shown of"
              << " them: " << shown.string();
}

/**
 * An array of Chars: one byte to an element, and here the walk that goes by
 * bytes up to `mSize` is right - which is what makes it the one to ask about
 * alongside the others, so that a walk that was changed is not one that was
 * changed into something that shows less than it did.
 */
TEST(MonitorMarshal, AnArrayOfCharsComesBackShownWhole)
{
    AutoPtr<IMetaMethod> method;
    String methodName;
    ASSERT_TRUE(FindMethodTaking(TypeKind::Char, method, methodName))
              << "no method of libcore.so takes an array of Chars first, so"
              << " none was asked to be shown";

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, ParcelHoldingOneArray(TypeKind::Char, 5, parcel));

    String shown;
    ASSERT_EQ(NOERROR, MarshalUtils::UnMarshalArguments(method, parcel, shown))
              << methodName;

    EXPECT_EQ(5, TimesStandingIn(shown, "41"))
              << "five Chars were handed over and this is what was shown of"
              << " them: " << shown.string();
}

/**
 * And what stands in an array is what was written into it, which is the kind
 * the array says and not the kind the method declares: whoever wrote the parcel
 * is not asked to agree with the metadata. Four Integers where the method
 * declares Doubles, and the walk that goes eight bytes at a time up to four
 * stops after the first of them - three quarters of what was handed over is
 * never shown.
 */
TEST(MonitorMarshal, AnArrayThatCameOverAsNarrowerElementsThanItWasDeclared)
{
    AutoPtr<IMetaMethod> method;
    String methodName;
    ASSERT_TRUE(FindMethodTaking(TypeKind::Double, method, methodName))
              << "no method of libcore.so takes an array of Doubles first, so"
              << " none was asked to be shown";

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, ParcelHoldingOneArray(TypeKind::Integer, 4, parcel));

    String shown;
    ASSERT_EQ(NOERROR, MarshalUtils::UnMarshalArguments(method, parcel, shown))
              << methodName;

    EXPECT_EQ(4, TimesStandingIn(shown, "41414141"))
              << "four Integers were handed over and this is what was shown of"
              << " them: " << shown.string();
}

/**
 * One Integer where the method declares Doubles: four bytes came over, and
 * eight are asked of them. Those four are not alone in the world - nothing
 * beyond them was ever handed over, and a walk that goes past what came over
 * reads bytes that are somebody else's.
 */
TEST(MonitorMarshal, AnArrayOfOneElementDeclaredAsSomethingWider)
{
    AutoPtr<IMetaMethod> method;
    String methodName;
    ASSERT_TRUE(FindMethodTaking(TypeKind::Double, method, methodName))
              << "no method of libcore.so takes an array of Doubles first, so"
              << " none was asked to be shown";

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, ParcelHoldingOneArray(TypeKind::Integer, 1, parcel));

    String shown;
    ASSERT_EQ(NOERROR, MarshalUtils::UnMarshalArguments(method, parcel, shown))
              << methodName;

    EXPECT_EQ(1, TimesStandingIn(shown, "41414141"))
              << "one Integer was handed over and this is what was shown of"
              << " it: " << shown.string();
}

namespace {

/**
 * A monitor has an owner, and the owner is a thread. A thread that goes away
 * takes its NativeThread with it, and what the monitor has to say about who
 * owns it then points at memory that has been given to somebody else.
 *
 * These two threads make that happen on purpose: one takes a monitor and then
 * goes away without giving it back, and the other is left waiting for a
 * monitor that nobody is ever going to hand over - which is exactly the
 * state a monitor can be left in, and the state the monitor has to get the
 * process out of.
 */
class LeavesItsMonitorBehind
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ core::SyncObject* gate,
        /* [in] */ std::atomic<int>* taken,
        /* [in] */ std::atomic<int>* letGo)
    {
        mGate = gate;
        mTaken = taken;
        mLetGo = letGo;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        mGate->Lock();
        mTaken->store(1);
        while (0 == mLetGo->load()) {
            usleep(1000);
        }
        // It goes, and the monitor goes with it: it is never given back.
        return NOERROR;
    }

private:
    core::SyncObject* mGate;
    std::atomic<int>* mTaken;
    std::atomic<int>* mLetGo;
};

/**
 * A thread that is here to be given a number.
 *
 * A thread's number is sixteen bits - all a lock word has room for - and it is
 * handed out again the moment its thread is gone. This one takes whatever it
 * is given and sits on it, which is what makes the next case the case it says
 * it is: a number that has been given to somebody else since.
 */
class SitsOnItsNumber
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ std::atomic<int>* stop)
    {
        mStop = stop;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        while (0 == mStop->load()) {
            usleep(1000);
        }
        return NOERROR;
    }

private:
    std::atomic<int>* mStop;
};

class WaitsForAMonitor
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ core::SyncObject* gate,
        /* [in] */ std::atomic<int>* gotIt,
        /* [out] */ Long* waitedMs,
        /* [out] */ ECode* ec)
    {
        mGate = gate;
        mGotIt = gotIt;
        mWaitedMs = waitedMs;
        mEc = ec;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        /**
         * A reference of its own, kept until it is through with the gate.
         *
         * This thread may be handed the monitor, or it may be left waiting for
         * it - and a case that comes to its end while a thread of its own is
         * still waiting has nothing to wait for. What it must not do is let go
         * of the gate underneath that thread: the thread is inside Lock(),
         * asking the monitor, and would go on asking it of memory that has
         * been given back. So the gate outlives the case.
         */
        AutoPtr<core::SyncObject> gate = mGate;

        std::chrono::steady_clock::time_point before =
                std::chrono::steady_clock::now();
        *mEc = gate->Lock();
        std::chrono::steady_clock::time_point after =
                std::chrono::steady_clock::now();
        *mWaitedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                after - before).count();
        if (NOERROR == *mEc) {
            gate->Unlock();
        }
        mGotIt->store(1);
        return NOERROR;
    }

private:
    core::SyncObject* mGate;
    std::atomic<int>* mGotIt;
    Long* mWaitedMs;
    ECode* mEc;
};

/**
 * How long the wait has to be before a monitor is asked whether the thread
 * that owns it is still among the living. Asking the owner itself - its id,
 * its state, its name - is asking memory that has been given away.
 */
const Long kHowLongAMonitorIsWaitedForBeforeItIsAskedAbout = 30000;

} // namespace

/**
 * A monitor is handed over when nobody can hand it back.
 *
 * The owner is gone, and so is everything it could have been asked. Whoever
 * comes next has to be given the monitor on the strength of what was written
 * down while the owner was still there, and not by asking the owner.
 */
TEST(MonitorOwner, AMonitorLeftBehindByAThreadThatIsGoneIsGivenToTheNextCaller)
{
    AutoPtr<core::SyncObject> gate = new core::SyncObject();

    std::atomic<int> taken(0);
    std::atomic<int> letGo(0);
    std::atomic<int> gotIt(0);
    Long waitedMs = 0;
    ECode lockEc = E_RUNTIME_EXCEPTION;

    AutoPtr<LeavesItsMonitorBehind> owner = new LeavesItsMonitorBehind();
    ASSERT_EQ(NOERROR, owner->Constructor(gate, &taken, &letGo));
    ASSERT_EQ(NOERROR, owner->Start());

    for (int i = 0;  i < 2000 && 0 == taken.load();  i++) {
        usleep(1000);
    }
    ASSERT_EQ(1, taken.load()) << "the monitor was never taken by the thread"
                               << " that was to leave it behind";

    AutoPtr<WaitsForAMonitor> waiter = new WaitsForAMonitor();
    ASSERT_EQ(NOERROR, waiter->Constructor(gate, &gotIt, &waitedMs, &lockEc));
    ASSERT_EQ(NOERROR, waiter->Start());

    // Let the waiter settle into its wait before the owner goes away: the
    // monitor is only given over to a thread that is already waiting for it.
    usleep(500000);

    letGo.store(1);
    ASSERT_EQ(NOERROR, owner->Join());

    for (int i = 0;
            i < kHowLongAMonitorIsWaitedForBeforeItIsAskedAbout &&
                    0 == gotIt.load();
            i++) {
        usleep(1000);
    }
    ASSERT_EQ(1, gotIt.load()) << "the waiter was still waiting for a monitor"
                               << " whose owner had gone away";
    ASSERT_EQ(NOERROR, waiter->Join());

    EXPECT_EQ(NOERROR, lockEc);

    /**
     * Nothing here hands the monitor over but the giving over of a monitor
     * whose owner is gone: the owner never gave it back, and a monitor is
     * only asked whether its owner is still there after a wait long enough
     * to be suspicious. A waiter that got it sooner was told by something
     * else, and this case then is not the case it says it is.
     */
    EXPECT_GE(waitedMs, 2500) << "the monitor came back after " << waitedMs
                              << " ms, which is sooner than a monitor is ever"
                              << " asked about its owner";
}

/**
 * A monitor left behind by a thread whose number has since been given away.
 *
 * The number is all a lock word has room for, so it is given to the next
 * thread the moment its owner is gone. A monitor that asks only "is there a
 * thread by this number?" is answered yes - by a thread that has nothing to
 * do with it - and waits for the rest of the process' life. What it has to
 * ask is whether the thread it wrote down is still here, and that is a
 * different question: the number and how many times it had been given out
 * before this thread was given it, which no two holders of a number share.
 */
TEST(MonitorOwner, AMonitorLeftBehindByAThreadWhoseNumberHasBeenGivenAway)
{
    AutoPtr<core::SyncObject> gate = new core::SyncObject();

    std::atomic<int> taken(0);
    std::atomic<int> letGo(0);
    std::atomic<int> gotIt(0);
    std::atomic<int> stop(0);
    Long waitedMs = 0;
    ECode lockEc = E_RUNTIME_EXCEPTION;

    AutoPtr<LeavesItsMonitorBehind> owner = new LeavesItsMonitorBehind();
    ASSERT_EQ(NOERROR, owner->Constructor(gate, &taken, &letGo));
    ASSERT_EQ(NOERROR, owner->Start());

    for (int i = 0;  i < 2000 && 0 == taken.load();  i++) {
        usleep(1000);
    }
    ASSERT_EQ(1, taken.load()) << "the monitor was never taken by the thread"
                               << " that was to leave it behind";

    AutoPtr<WaitsForAMonitor> waiter = new WaitsForAMonitor();
    ASSERT_EQ(NOERROR, waiter->Constructor(gate, &gotIt, &waitedMs, &lockEc));
    ASSERT_EQ(NOERROR, waiter->Start());

    usleep(500000);

    letGo.store(1);
    ASSERT_EQ(NOERROR, owner->Join());

    /**
     * Threads that come after the owner, to be given its number: one at a
     * time, and every one of them here to stay until the case is over. The
     * first of them is given the number that has just been handed back - it
     * is the smallest one going - and whoever holds it is the answer an
     * unwary monitor would take for the owner.
     */
    AutoPtr<SitsOnItsNumber> sitting[8];
    for (int i = 0;  i < 8;  i++) {
        sitting[i] = new SitsOnItsNumber();
        ASSERT_EQ(NOERROR, sitting[i]->Constructor(&stop));
        ASSERT_EQ(NOERROR, sitting[i]->Start());
        // Started before the next is made, so that each is given a number of
        // its own and they cannot all be handed the same one.
        usleep(20000);
    }

    for (int i = 0;
            i < kHowLongAMonitorIsWaitedForBeforeItIsAskedAbout &&
                    0 == gotIt.load();
            i++) {
        usleep(1000);
    }

    stop.store(1);
    for (int i = 0;  i < 8;  i++) {
        sitting[i]->Join();
    }

    ASSERT_EQ(1, gotIt.load()) << "the waiter was still waiting for a monitor"
                               << " whose owner was gone, and whose number had"
                               << " been given to somebody else since";
    ASSERT_EQ(NOERROR, waiter->Join());

    EXPECT_EQ(NOERROR, lockEc);
    EXPECT_GE(waitedMs, 2500) << "the monitor came back after " << waitedMs
                              << " ms, which is sooner than a monitor is ever"
                              << " asked about its owner";
}

#ifdef RPC_OVER_ZeroMQ_SUPPORT
// What is read here is read out of the ZeroMQ side's queue, through the
// command that side answers: without it there is no queue and no command
// to ask, so this whole question goes with it.
/**
 * What is read out of one of the two queues the records of calls are written
 * into, asked through the command that reads one record at a time. Nothing is
 * written into the queue here: it is only read, which is also how it is asked
 * whether anything is standing in it (a record is what comes back, and an
 * answer with nothing in it is an empty queue).
 */
ECode OneRecordOutOfTheServerQueue(
    /* [out] */ Array<Byte>& answered)
{
    MonitorMessage message(sizeof(RTM_Command));
    if (! message.IsWritten()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    message.SayCommandIs(RTM_CommandType::CMD_Server_InvokeMethod);

    return RuntimeMonitor::RuntimeMonitorMsgProcessor(message.TheMessage(),
                                                      answered);
}

/**
 * A queue that has run out of room gives up the records standing in it, one at
 * a time, until there is room for the one being written - and what it gives up
 * is a whole record, given up from the end records are read from.
 *
 * Whether that is what happened is asked of what is left in the queue: a
 * record read out of it is a whole one. Its first eight bytes say how long it
 * is, and it is that long, and the ComponentID standing behind its parcel data
 * is one that can be read out of it. Given up from the wrong end instead - by
 * moving the write pointer, which is what lwrb_advance() does - the queue
 * answers "how much stands in it" with the bytes that were never written, and
 * the first eight of those are then read as the length of a record: a length
 * of eight bytes of whatever stood there, which is what an allocation of it is
 * asked for, and what no record ever is.
 */
TEST(MonitorQueue, WhatIsLeftInAQueueThatRanOutOfRoomIsWholeRecords)
{
    ASSERT_EQ(NOERROR, RuntimeMonitor::StartMonitorOnce())
              << "the monitor did not start, so there is no queue to write"
              << " into";

    /** Nothing of the queue is anybody's until records are put in it here, so
     * whatever a case before this one left standing in it is read out first. */
    Array<Byte> leftOver;
    while (SUCCEEDED(OneRecordOutOfTheServerQueue(leftOver)) &&
                                    (nullptr != leftOver.GetPayload())) {
        leftOver = Array<Byte>::Null();
    }

    ComponentID cid;
    memset(&cid, 0, sizeof(ComponentID));
    cid.mUuid = CoclassID::Null.mUuid;
    cid.mUri = "http://como.org/component/test/reflection/RPCTestUnit.so";

    CoclassID clsId;
    memset(&clsId, 0, sizeof(CoclassID));
    clsId.mCid = &cid;

    InterfaceID iid;
    memset(&iid, 0, sizeof(InterfaceID));

    /**
     * A record is the header, then the parcel of the call, then the
     * ComponentID - so a parcel holding this much makes a record of roughly
     * this much plus the rest of it, and a few dozen of them are more than
     * the queue holds (RTM_INVOKEMETHOD_QUEUE_SIZE is 16 KB). That is the
     * whole point of this case: the queue has to run out of room, which no
     * amount of small records written by a test that makes one call does.
     */
    char parcelData[1024];
    memset(parcelData, 'x', sizeof(parcelData));
    parcelData[sizeof(parcelData) - 1] = '\0';
    String inTheParcel(parcelData, (Integer)sizeof(parcelData));

    AutoPtr<IParcel> parcel;
    ASSERT_EQ(NOERROR, CoCreateParcel(RPCType::Local, parcel));
    ASSERT_TRUE(parcel != nullptr);
    ASSERT_EQ(NOERROR, parcel->WriteString(inTheParcel));

    const int WRITTEN = 40;
    for (int i = 0;  i < WRITTEN;  i++) {
        EXPECT_EQ(NOERROR, RuntimeMonitor::WriteRtmInvokeMethod(1000 + i,
                                    2000, clsId, iid,
                                    RTM_ParamTransDirection::CALL_METHOD, 4,
                                    parcel,
                                    RTM_WhichQueue::InvokeMethodServerQueue))
                  << "record " << i << " was not written into the queue";
    }

    int read = 0;
    while (read <= WRITTEN) {
        Array<Byte> answered;
        ASSERT_EQ(NOERROR, OneRecordOutOfTheServerQueue(answered))
                  << "reading the queue out after " << read
                  << " record(s) was answered with a failure";
        if (nullptr == answered.GetPayload()) {
            break;      // the queue is empty, which is where reading ends
        }

        RTM_InvokeMethod* rtm = reinterpret_cast<RTM_InvokeMethod*>(
                                                    answered.GetPayload());
        EXPECT_EQ((Long)answered.GetLength(), rtm->length)
                  << "record " << read << " says it is " << rtm->length
                  << " byte(s) long and " << answered.GetLength()
                  << " byte(s) were given up for it";
        EXPECT_NE(nullptr, RuntimeMonitor::DeserializeRtmInvokeMethod(rtm,
                                                    answered.GetLength()))
                  << "record " << read << " of " << answered.GetLength()
                  << " byte(s) holds no ComponentID that can be read";
        read++;
    }

    EXPECT_LT(0, read) << "nothing at all was read out of a queue that"
                       << " records were written into";
    EXPECT_GT(WRITTEN, read) << "every record written into the queue was still"
                             << " in it, so it never ran out of room and this"
                             << " case asked nothing";
}
#endif

namespace {

/**
 * What a monitor answers a thread that unlocks it without owning it.
 *
 * This is como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION, which libcore
 * declares in its Exceptions.cdl: it is compiled into libcore and is not
 * handed out in a header a test of this kind is given, so the number stands
 * here on its own.
 */
const ECode kNotTheOwnersMonitor = 0x80010100;

/**
 * How long a thread is given to come back from unlocking a monitor that is
 * not its own, in milliseconds.
 *
 * Coming back is not what is in question here - it is what a thread does -
 * and a case that has to wait this long has already been told what it asked.
 */
const int kHowLongAnUnlockIsWaitedFor = 10000;

/**
 * How many times a monitor is taken by its own owner here.
 *
 * A monitor nobody has contended for is a thin lock: sixteen bits of a thread
 * and, beside them, twelve bits of how many times over its owner has taken
 * it. Taking it more times than those twelve bits can say - four thousand and
 * ninety-six is one too many - is more than a thin lock can be asked to
 * remember, and the monitor is then written out in full, with a lock of its
 * own and an owner standing in it. That is the monitor this case is about:
 * the kind that is asked who owns it, which a thin lock never is.
 *
 * Waiting for somebody else to contend for the monitor would also do it, but
 * only after a thread has spun for a while, and how long that is is not a
 * thing a case can wait for and know.
 */
const int kHowManyTimesAMonitorIsTaken = 5000;

/**
 * A thread that takes a monitor, makes it a full one, and holds it until it
 * is told to let go.
 *
 * It is the thread the monitor belongs to while the case is being made, and
 * it gives the monitor back in the end - as many times as it took it - like
 * any thread that owns one.
 */
class HoldsAMonitor
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ core::SyncObject* gate,
        /* [in] */ std::atomic<int>* taken,
        /* [in] */ std::atomic<int>* writtenOut,
        /* [in] */ std::atomic<int>* letGo)
    {
        mGate = gate;
        mTaken = taken;
        mWrittenOut = writtenOut;
        mLetGo = letGo;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        for (int i = 0;  i <= kHowManyTimesAMonitorIsTaken;  i++) {
            mGate->Lock();
        }
        mTaken->store(1);

        /**
         * Only the owner knows for certain when the monitor stopped being a
         * thin lock: it is the one that took it too many times, and it is
         * back from the taking of it.
         */
        mWrittenOut->store(1);

        while (0 == mLetGo->load()) {
            usleep(1000);
        }
        for (int i = 0;  i <= kHowManyTimesAMonitorIsTaken;  i++) {
            mGate->Unlock();
        }
        return NOERROR;
    }

private:
    core::SyncObject* mGate;
    std::atomic<int>* mTaken;
    std::atomic<int>* mWrittenOut;
    std::atomic<int>* mLetGo;
};

/**
 * A thread that unlocks a monitor that is not its own.
 *
 * Nothing here is a mistake the runtime has to put right: the monitor keeps
 * its owner and the thread is answered. What is asked of the runtime is that
 * it says so and comes back - the answer is put together from what the
 * monitor has written down, and a monitor is asked for it while the monitor's
 * own lock is already being held.
 */
class UnlocksWhatIsNotItsOwn
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ core::SyncObject* gate,
        /* [in] */ std::atomic<int>* cameBack,
        /* [out] */ ECode* ec)
    {
        mGate = gate;
        mCameBack = cameBack;
        mEc = ec;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        *mEc = mGate->Unlock();
        mCameBack->store(1);
        return NOERROR;
    }

private:
    core::SyncObject* mGate;
    std::atomic<int>* mCameBack;
    ECode* mEc;
};

} // namespace

/**
 * A thread that unlocks a monitor it does not own is answered, and comes back.
 *
 * Saying who owns a monitor is asked of the monitor itself, and it is asked
 * while the monitor's own lock is already held: unlocking takes that lock,
 * finds the monitor is not this thread's, and only then puts together the
 * answer that names the owner. A monitor asked for its lock a second time is
 * a thread waiting for itself - and it waits holding the thread list as well,
 * which is the lock every thread has to pass through to come to its end, so
 * the whole process stops behind it. The lock is not one a thread may ask for
 * twice, so what is already held has to be said, not asked for again.
 *
 * This case hangs - rather than fails - where that is not so, and it is the
 * last case of this binary for that reason: nothing is joined when the thread
 * does not come back, because no thread here can come to its end once the
 * thread list is held for good.
 */
TEST(MonitorOwner, AThreadThatUnlocksWhatIsNotItsOwnIsAnsweredAndComesBack)
{
    AutoPtr<core::SyncObject> gate = new core::SyncObject();

    std::atomic<int> taken(0);
    std::atomic<int> writtenOut(0);
    std::atomic<int> letGo(0);
    std::atomic<int> cameBack(0);
    ECode unlockEc = NOERROR;

    AutoPtr<HoldsAMonitor> owner = new HoldsAMonitor();
    ASSERT_EQ(NOERROR, owner->Constructor(gate, &taken, &writtenOut, &letGo));
    ASSERT_EQ(NOERROR, owner->Start());

    for (int i = 0;  i < 2000 && 0 == writtenOut.load();  i++) {
        usleep(1000);
    }
    ASSERT_EQ(1, taken.load()) << "the monitor was never taken by the thread"
                               << " that was to own it";
    ASSERT_EQ(1, writtenOut.load()) << "the monitor was never taken by its"
                                    << " owner more times than a thin lock"
                                    << " can count, so it was never written"
                                    << " out in full";

    AutoPtr<UnlocksWhatIsNotItsOwn> unlocker = new UnlocksWhatIsNotItsOwn();
    ASSERT_EQ(NOERROR, unlocker->Constructor(gate, &cameBack, &unlockEc));
    ASSERT_EQ(NOERROR, unlocker->Start());

    for (int i = 0;
            i < kHowLongAnUnlockIsWaitedFor && 0 == cameBack.load();
            i++) {
        usleep(1000);
    }

    if (0 == cameBack.load()) {
        FAIL() << "a thread that unlocked a monitor it did not own never came"
               << " back from it: it is waiting for a lock it is already"
               << " holding";
        return;
    }

    ASSERT_EQ(NOERROR, unlocker->Join());
    EXPECT_EQ(kNotTheOwnersMonitor, unlockEc)
              << "a monitor answered " << std::hex << unlockEc
              << " to a thread that unlocked it without owning it, and what"
              << " it has to answer is that the state of the monitor does not"
              << " allow it";

    // The monitor is still the owner's, and is given back in the usual way.
    letGo.store(1);
    ASSERT_EQ(NOERROR, owner->Join());
}

/**
 * How long a thread is given to come by a monitor whose owner is leaving.
 *
 * A monitor asks after three seconds, and a quarter of a second at a time
 * after that; fifteen seconds is room enough for that and for a machine
 * that is busy with other things.
 */
const int kHowLongALeavingOwnerIsWaitedFor = 15000;

/**
 * A thread that takes a monitor, makes it a full one, and leaves without
 * giving it back.
 *
 * It takes it more times than a thin lock can count, so that what is left
 * behind is a monitor written out in full - the kind with an owner standing
 * in it, and the only kind that is ever asked whether its owner is still
 * one of the living.
 */
class TakesAFullMonitorAndLeaves
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ core::SyncObject* gate,
        /* [in] */ std::atomic<int>* taken,
        /* [in] */ std::atomic<int>* letGo)
    {
        mGate = gate;
        mTaken = taken;
        mLetGo = letGo;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        for (int i = 0;  i <= kHowManyTimesAMonitorIsTaken;  i++) {
            mGate->Lock();
        }
        mTaken->store(1);

        while (0 == mLetGo->load()) {
            usleep(1000);
        }
        // It goes, and the monitor goes with it: it is never given back.
        return NOERROR;
    }

private:
    core::SyncObject* mGate;
    std::atomic<int>* mTaken;
    std::atomic<int>* mLetGo;
};

/**
 * A monitor left by a thread that is on its way out is given to the next
 * caller.
 *
 * A thread that is leaving has finished what it was asked to do: it is not
 * coming back to unlock what it holds, and a monitor that waits for it is
 * waiting for something that cannot happen. What makes this worse than one
 * thread waiting is that leaving is itself done under a monitor - a thread
 * takes itself out of its group on the way, and that group is a monitor of
 * its own - so a thread held in the leaving is also, at the same time, the
 * holder of a monitor somebody else is waiting for. The two wait for each
 * other, and nothing that has to pass the thread list can come to an end
 * either, because the thread that is leaving is standing in it.
 *
 * This case stands a thread in the leaving: the group it belongs to is held
 * here, so it comes to the end of what it was asked to do, goes on to take
 * itself apart, and stays there. It is still in the thread list - taking
 * itself out of the list is what it cannot get to - and it still holds the
 * monitor. Asking the thread list, then, finds it; the question is whether
 * that is an answer of "it is still here" or an answer of "it is going".
 */
TEST(MonitorOwner, AMonitorLeftByAThreadThatIsLeavingIsGivenToTheNextCaller)
{
    AutoPtr<core::SyncObject> gate = new core::SyncObject();

    /**
     * The group this thread belongs to: the monitor that every thread of
     * this process is held by on its way out.
     */
    AutoPtr<core::IThread> here;
    ASSERT_EQ(NOERROR, core::Thread::GetCurrentThread(&here));
    AutoPtr<core::IThreadGroup> itsGroup;
    ASSERT_EQ(NOERROR, here->GetThreadGroup(itsGroup));
    AutoPtr<core::SyncObject> group = core::SyncObject::From(itsGroup);
    ASSERT_TRUE(nullptr != group.Get()) << "the group a thread belongs to is"
                                        << " not a monitor of its own";

    std::atomic<int> taken(0);
    std::atomic<int> letGo(0);
    std::atomic<int> gotIt(0);
    Long waitedMs = -1;
    ECode waitEc = NOERROR;

    AutoPtr<TakesAFullMonitorAndLeaves> leaver = new TakesAFullMonitorAndLeaves();
    ASSERT_EQ(NOERROR, leaver->Constructor(gate, &taken, &letGo));
    ASSERT_EQ(NOERROR, leaver->Start());

    for (int i = 0;  i < 2000 && 0 == taken.load();  i++) {
        usleep(1000);
    }
    ASSERT_EQ(1, taken.load()) << "the monitor was never taken by the thread"
                               << " that was to leave it behind";

    AutoPtr<WaitsForAMonitor> waiter = new WaitsForAMonitor();
    ASSERT_EQ(NOERROR, waiter->Constructor(gate, &gotIt, &waitedMs, &waitEc));
    ASSERT_EQ(NOERROR, waiter->Start());

    /**
     * A quarter of a second for the waiter to come to the monitor and settle
     * down to wait for it: from the moment the group is held, no thread can
     * be brought into being either, and this one has to be well past that.
     */
    usleep(250000);

    // From here, no thread of this process can finish leaving.
    ASSERT_EQ(NOERROR, group->Lock());

    letGo.store(1);

    for (int i = 0;
            i < kHowLongALeavingOwnerIsWaitedFor && 0 == gotIt.load();
            i++) {
        usleep(1000);
    }

    // Let go of the group: the thread that is leaving can now be on its way.
    ASSERT_EQ(NOERROR, group->Unlock());

    if (0 == gotIt.load()) {
        FAIL() << "a monitor left by a thread that is on its way out was"
               << " never given over: the thread that waited for it waited"
               << " the whole " << kHowLongALeavingOwnerIsWaitedFor
               << " ms, and the two of them hold each other for as long as"
               << " the process lasts";
        return;
    }

    ASSERT_EQ(NOERROR, waiter->Join());
    EXPECT_EQ(NOERROR, waitEc);
    EXPECT_GE(waitedMs, 2500)
              << "the monitor was given over before it was ever asked after:"
              << " what this case is about is the question asked of a thread"
              << " list that still has the owner standing in it";
    ASSERT_EQ(NOERROR, leaver->Join());
}

/**
 * Where the runtime monitor is running it takes every log line for itself, see
 * RuntimeMonitor::StartRuntimeMonitor() and Logger::SetLoggerWriteLog(): what is
 * written goes into a buffer that only a monitor client can read, and is lost
 * when that buffer wraps. That is what the line of a call is for, and it is not
 * what an error is for - a service that cannot do what it was asked said nothing
 * about it anywhere its own log could show it, and the failures of a long run
 * were invisible because of it.
 */
static std::atomic<int> sLinesGivenToTheMonitor(0);

static int TakeALineForTheMonitor(
    /* [in] */ const char* log,
    /* [in] */ size_t size)
{
    (void)log;
    (void)size;
    sLinesGivenToTheMonitor.fetch_add(1);
    return NOERROR;
}

static String ReadWhatWasWritten(
    /* [in] */ const char* path)
{
    FILE* file = fopen(path, "r");
    if (nullptr == file) {
        return String();
    }

    std::string text;
    char buffer[1024];
    size_t got;
    while ((got = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        text.append(buffer, got);
    }
    fclose(file);

    return String(text.c_str());
}

TEST(MonitorLogs, AnErrorLineIsWrittenWhereItsOwnLogCanShowIt)
{
    int savedLevel = Logger::GetLevel();
    Logger::SetLevel(Logger::DEBUG);

    /**
     * What the terminal is is taken away for the length of this case: the line
     * is written where stdout goes, and where that is has to be somewhere it can
     * be read back from.
     */
    int savedOut = dup(STDOUT_FILENO);
    ASSERT_NE(-1, savedOut);

    char path[] = "/tmp/comoLogLineXXXXXX";
    int fd = mkstemp(path);
    ASSERT_NE(-1, fd);
    ASSERT_NE(-1, dup2(fd, STDOUT_FILENO));

    sLinesGivenToTheMonitor = 0;
    Logger::SetLoggerWriteLog(TakeALineForTheMonitor);

    const char* WHAT_WAS_SAID = "an error that has to be seen anyway";
    Logger::E("MonitorLogs", "%s", WHAT_WAS_SAID);
    fflush(stdout);

    Logger::SetLoggerWriteLog(nullptr);
    ASSERT_NE(-1, dup2(savedOut, STDOUT_FILENO));
    close(savedOut);
    close(fd);

    String written = ReadWhatWasWritten(path);
    unlink(path);
    Logger::SetLevel(savedLevel);

    /**
     * The monitor still gets its own copy: what is being asked here is not
     * whether the line is taken away from it, but whether that is the only place
     * it goes.
     */
    EXPECT_EQ(1, sLinesGivenToTheMonitor.load());
    EXPECT_NE(-1, written.IndexOf(String(WHAT_WAS_SAID)));
}

TEST(MonitorLogs, AnErrorLineIsWrittenWhenNobodyIsListeningToo)
{
    int savedLevel = Logger::GetLevel();
    Logger::SetLevel(Logger::DEBUG);

    int savedOut = dup(STDOUT_FILENO);
    ASSERT_NE(-1, savedOut);

    char path[] = "/tmp/comoLogLineXXXXXX";
    int fd = mkstemp(path);
    ASSERT_NE(-1, fd);
    ASSERT_NE(-1, dup2(fd, STDOUT_FILENO));

    Logger::SetLoggerWriteLog(nullptr);

    const char* WHAT_WAS_SAID = "an error with no monitor within earshot";
    Logger::E("MonitorLogs", "%s", WHAT_WAS_SAID);
    fflush(stdout);

    ASSERT_NE(-1, dup2(savedOut, STDOUT_FILENO));
    close(savedOut);
    close(fd);

    String written = ReadWhatWasWritten(path);
    unlink(path);
    Logger::SetLevel(savedLevel);

    EXPECT_NE(-1, written.IndexOf(String(WHAT_WAS_SAID)));
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
