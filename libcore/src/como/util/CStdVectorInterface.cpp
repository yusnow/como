//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#include "como/util/CStdVectorInterface.h"

#include "como.util.IBinaryOperator.h"
#include "como.util.IFunction.h"
#include "como.util.IPredicate.h"

namespace como {
namespace util {

COMO_INTERFACE_IMPL_2(CStdVectorInterface, SyncObject, IStdVector, IStdVectorInterface);
COMO_OBJECT_IMPL(CStdVectorInterface);

ECode CStdVectorInterface::Constructor()
{
    return NOERROR;
}

STDVECTOR_BASE_IMPL(CStdVectorInterface, como::TypeKind::Interface)

/*
 * The element methods below are implemented by hand instead of expanding
 * the STDVECTOR_TYPE_IMPL macro, because an interface element owns the
 * lifetime of the referred object. Following the reflection helpers, every
 * input IInterface* is taken over by an AutoPtr<IInterface> immediately,
 * so the container keeps the object alive; every output element is
 * returned through an AutoPtr<IInterface>& reference.
 */

ECode CStdVectorInterface::GetAt(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& element)
{
    ECode ec = CheckGetIndex(index);
    if (FAILED(ec)) {
        return ec;
    }
    element = mVector[static_cast<size_t>(index)];
    return NOERROR;
}

ECode CStdVectorInterface::SetAt(
    /* [in] */ Integer index,
    /* [in] */ IInterface* element)
{
    ECode ec = CheckSetIndex(index);
    if (FAILED(ec)) {
        return ec;
    }
    mVector[static_cast<size_t>(index)] = AutoPtr<IInterface>(element);
    return NOERROR;
}

ECode CStdVectorInterface::GetFront(
    /* [out] */ AutoPtr<IInterface>& element)
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    element = mVector.front();
    return NOERROR;
}

ECode CStdVectorInterface::GetBack(
    /* [out] */ AutoPtr<IInterface>& element)
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    element = mVector.back();
    return NOERROR;
}

ECode CStdVectorInterface::PushBack(
    /* [in] */ IInterface* element)
{
    mVector.push_back(AutoPtr<IInterface>(element));
    return NOERROR;
}

ECode CStdVectorInterface::PopBack()
{
    if (mVector.empty()) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    mVector.pop_back();
    return NOERROR;
}

ECode CStdVectorInterface::Insert(
    /* [in] */ Integer index,
    /* [in] */ IInterface* element)
{
    ECode ec = CheckInsertIndex(index);
    if (FAILED(ec)) {
        return ec;
    }
    mVector.insert(mVector.begin() + index, AutoPtr<IInterface>(element));
    return NOERROR;
}

ECode CStdVectorInterface::Erase(
    /* [in] */ Integer index)
{
    ECode ec = CheckGetIndex(index);
    if (FAILED(ec)) {
        return ec;
    }
    mVector.erase(mVector.begin() + index);
    return NOERROR;
}

ECode CStdVectorInterface::Resize(
    /* [in] */ Integer size,
    /* [in] */ IInterface* element)
{
    if (size < 0) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (BeyondWhatAnybodyCanHold<decltype(mVector)::value_type>(size)) {
        return como::E_OUT_OF_MEMORY_ERROR;
    }
    mVector.resize(static_cast<size_t>(size), AutoPtr<IInterface>(element));
    return NOERROR;
}

ECode CStdVectorInterface::Filter(
    /* [in] */ IInterface* predicate,
    /* [out] */ AutoPtr<IStdVectorInterface>& result)
{
    AutoPtr<IPredicate> pred = IPredicate::Probe(predicate);
    if (nullptr == pred) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<CStdVectorInterface> filtered = new CStdVectorInterface();
    for (AutoPtr<IInterface>& element : mVector) {
        Boolean matched = false;
        ECode ec = pred->Test(element.Get(), matched);
        if (FAILED(ec)) {
            return ec;
        }
        if (matched) {
            filtered->mVector.push_back(element);
        }
    }
    result = filtered;
    return NOERROR;
}

ECode CStdVectorInterface::Map(
    /* [in] */ IInterface* mapper,
    /* [out] */ AutoPtr<IStdVectorInterface>& result)
{
    AutoPtr<IFunction> fn = IFunction::Probe(mapper);
    if (nullptr == fn) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<CStdVectorInterface> mapped = new CStdVectorInterface();
    for (AutoPtr<IInterface>& element : mVector) {
        AutoPtr<IInterface> output;
        ECode ec = fn->Call(element.Get(), output);
        if (FAILED(ec)) {
            return ec;
        }
        mapped->mVector.push_back(output);
    }
    result = mapped;
    return NOERROR;
}

ECode CStdVectorInterface::Reduce(
    /* [in] */ IInterface* reducer,
    /* [in] */ IInterface* identity,
    /* [out] */ AutoPtr<IInterface>& result)
{
    AutoPtr<IBinaryOperator> op = IBinaryOperator::Probe(reducer);
    if (nullptr == op) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<IInterface> accumulator = identity;
    for (AutoPtr<IInterface>& element : mVector) {
        AutoPtr<IInterface> next;
        ECode ec = op->Apply(accumulator.Get(), element.Get(), next);
        if (FAILED(ec)) {
            return ec;
        }
        accumulator = next;
    }
    result = accumulator;
    return NOERROR;
}

}  // namespace util
}  // namespace como
