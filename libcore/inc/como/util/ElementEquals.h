#ifndef _COMO_UTIL_ELEMENTEQUALS_H_
#define _COMO_UTIL_ELEMENTEQUALS_H_

#include <comosp.h>
#include <comoobj.h>

namespace como {
namespace util {

/**
 * What java writes as `a == null ? b == null : a.equals(b)`: the element's
 * own Equals is asked through its virtual, and what it refuses comes out of
 * here, instead of the refusal being read as "not the same" (B199). Two of
 * the same identity are the same, and a thing that is not an object of the
 * runtime at all keeps the answer the static helper gives.
 */
inline ECode ElementEquals(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b,
    /* [out] */ Boolean& same)
{
    if (nullptr == a) {
        same = (nullptr == b);
        return NOERROR;
    }
    if (IInterface::Probe(a) == IInterface::Probe(b)) {
        same = true;
        return NOERROR;
    }
    AutoPtr<IObject> object = IObject::Probe(a);
    if (nullptr == object.Get()) {
        same = false;
        return NOERROR;
    }
    return object->Equals(b, same);
}

/**
 * The element's own hash, asked through its virtual; what it refuses comes
 * out of here (B199). A thing that is not an object of the runtime keeps the
 * address the static helper falls back to.
 */
inline ECode ElementHashCode(
    /* [in] */ IInterface* e,
    /* [out] */ Long& hash)
{
    AutoPtr<IObject> object = IObject::Probe(e);
    if (nullptr == object.Get()) {
        hash = (Long)(uintptr_t)IInterface::Probe(e);
        return NOERROR;
    }
    return object->GetHashCode(hash);
}

}
}

#endif // _COMO_UTIL_ELEMENTEQUALS_H_
