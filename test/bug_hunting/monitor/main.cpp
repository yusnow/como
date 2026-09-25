#include <comoobj.h>
#include <comoobjapi.h>
#include <comoreflapi.h>
#include <comorpc.h>
#include <comointfs.h>
#include <MarshalUtils.h>
#include <gtest/gtest.h>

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

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
