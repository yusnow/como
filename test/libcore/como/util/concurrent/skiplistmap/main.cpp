#include <comosp.h>
#include <como/util/ElementEquals.h>
#include <como/util/AbstractList.h>
#include "como.util.concurrent.CConcurrentSkipListMap.h"
#include "como.util.concurrent.IConcurrentSkipListMap.h"
#include "como.util.CArrayList.h"
#include "como.util.IList.h"
#include <test/gtest.h>
#include "como.core.CInteger.h"
#include <como/core/CoreUtils.h>
#include <como/core/SyncObject.h>
#include <como/core/SyncObject.h>
#include <como/core/Thread.h>

using namespace como;
using como::util::concurrent::IID_IConcurrentSkipListMap;
using como::core::CoreUtils;
using como::util::concurrent::CConcurrentSkipListMap;
using como::util::concurrent::IConcurrentSkipListMap;
using como::core::IID_IIterable;
using namespace como::util;

namespace {



/** A list value whose equals refuses, whatever it is asked about. */
class RefusingListValue210
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingListValue210, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(ConcurrentSkipListMapTest, WhatTheValueRefusesComesOutOfContainsValue)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(IID_IConcurrentSkipListMap,
            (IInterface**)&map));
    AutoPtr<IInterface> k = CoreUtils::Box(1);
    AutoPtr<IInterface> v = CoreUtils::Box(97);
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(k.Get(), v.Get(), gone));

    AutoPtr<IInterface> named = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingListValue210()));
    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->ContainsValue(named.Get(), there));
}

TEST(ConcurrentSkipListMapTest, WhatTheListValueRefusesComesOutOfContainsValue)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(IID_IConcurrentSkipListMap,
            (IInterface**)&map));
    AutoPtr<IInterface> k = CoreUtils::Box(1);
    AutoPtr<IInterface> in = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingListValue210()));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(k.Get(), in.Get(), gone));

    AutoPtr<IInterface> named = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingListValue210()));
    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->ContainsValue(named.Get(), there));
}

TEST(ConcurrentSkipListMapTest, PutGetRemoveKeepTheOrderAndTheValues)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(IID_IConcurrentSkipListMap,
            (IInterface**)&map));
    for (Integer i = 5; i >= 1; i--) {
        AutoPtr<IInterface> key = CoreUtils::Box(i);
        AutoPtr<IInterface> value = CoreUtils::Box(i * 10);
        AutoPtr<IInterface> gone;
        ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), gone));
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(5, size);

    // The smallest key answers first; the one held already answers its old
    // value when put again.
    AutoPtr<IInterface> first;
    ASSERT_EQ(NOERROR, map->FirstKey(first));
    Boolean firstIsOne = false;
    ASSERT_EQ(NOERROR, IObject::Probe(first.Get())->Equals(CoreUtils::Box(1),
            firstIsOne));
    EXPECT_TRUE(firstIsOne) << "the smallest key answers first";

    AutoPtr<IInterface> out;
    ASSERT_EQ(NOERROR, map->Get(CoreUtils::Box(3), out));
    EXPECT_NE(nullptr, out.Get()) << "the value of the middle key";

    // Removing the middle keeps the rest.
    AutoPtr<IInterface> prev;
    ASSERT_EQ(NOERROR, map->Remove(CoreUtils::Box(3), prev));
    EXPECT_NE(nullptr, prev.Get());
    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(4, size);
    Boolean there = true;
    ASSERT_EQ(NOERROR, map->ContainsKey(CoreUtils::Box(2), there));
    EXPECT_TRUE(there);
    ASSERT_EQ(NOERROR, map->ContainsKey(CoreUtils::Box(3), there));
    EXPECT_FALSE(there);
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
