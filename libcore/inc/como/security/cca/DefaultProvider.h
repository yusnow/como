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

#ifndef COMO_SECURITY_CCA_DEFAULTPROVIDER_H_
#define COMO_SECURITY_CCA_DEFAULTPROVIDER_H_

#include "como/core/SyncObject.h"
#include "como.security.IProvider.h"
#include "como.security.ISecureRandomSpi.h"
#include "como.util.ISet.h"
#include "como/security/SecureRandomSpi.h"
#include "como/security/cca/ProviderList.h"

using como::core::SyncObject;
using como::security::SecureRandomSpi;
using como::util::ISet;

namespace como {
namespace security {
namespace cca {

class ProviderList;

/**
 * The one working the platform itself supplies, the counterpart of the
 * "SHA1PRNG" working Android's own supplier offers, see libcore/luni
 * java/security/SecureRandom.java and
 * com/android/org/conscrypt/OpenSSLRandom (Android answers it from
 * OpenSSL, this tree from a SHA-1 based generator of its own).
 *
 * What the contract of a SecureRandom needs and this answers: a seed that
 * is set replaces what the generator was working through, so that two of
 * them seeded alike run alike and a seeded one starts over; the bytes
 * handed out are the generator's own, advancing with every run; a seed
 * asked for is taken from the system's source of entropy rather than from
 * the generator, so that it is not guessable from what was handed out.
 */
class COM_PUBLIC Sha1PrngSpi
    : public SecureRandomSpi
{
public:
    COMO_INTERFACE_DECL();

    Sha1PrngSpi();

protected:
    ECode EngineSetSeed(
        /* [in] */ const Array<Byte>& seed) override;

    ECode EngineNextBytes(
        /* [out] */ Array<Byte>& bytes) override;

    ECode EngineGenerateSeed(
        /* [in] */ Integer numBytes,
        /* [out, callee] */ Array<Byte>** seed) override;

private:
    /** What the generator is working through, twenty bytes of it. */
    Byte mState[20];
};

/**
 * The offer of one working: the kind it is ("CSecureRandom", what
 * ISecureRandom is made by) and the name it is known by ("SHA1PRNG").
 */
class COM_PUBLIC CryptoProviderService
    : public SyncObject
    , public IProviderService
{
public:
    COMO_INTERFACE_DECL();

    ECode GetAlgorithm(
        /* [out] */ String& algorithm) override;

    ECode GetType(
        /* [out] */ String& type) override;

    ECode NewInstance(
        /* [out] */ AutoPtr<IInterface>& instance) override;
};

/**
 * The supplier that offers that working, the platform's own. Its name is
 * the one a caller names it with when asking for it by supplier.
 */
class COM_PUBLIC CryptoProvider
    : public SyncObject
    , public IProvider
{
public:
    COMO_INTERFACE_DECL();

    CryptoProvider();

    ECode GetName(
        /* [out] */ String& name) override;

    ECode GetServices(
        /* [out] */ AutoPtr<ISet>& services) override;

private:
    AutoPtr<ISet> mServices;
};

/**
 * Fills the roll given with the platform's own supplier, when the roll is
 * still empty. Called when the roll is made, which is the place java puts
 * the platform's suppliers in as well.
 */
void RegisterTheDefaultProvider(
    /* [in] */ ProviderList* roll);

}  // namespace cca
}  // namespace security
}  // namespace como

#endif  // COMO_SECURITY_CCA_DEFAULTPROVIDER_H_
