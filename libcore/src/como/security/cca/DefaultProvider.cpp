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

#include "como/security/cca/DefaultProvider.h"
#include "como/util/CHashSet.h"
#include "como.util.ISet.h"
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <cstring>

using como::core::E_NULL_POINTER_EXCEPTION;
using como::util::CHashSet;
using como::util::IID_ISet;
using como::util::ISet;

namespace como {
namespace security {
namespace cca {

COMO_INTERFACE_IMPL_1(Sha1PrngSpi, SecureRandomSpi, ISecureRandomSpi);
COMO_INTERFACE_IMPL_1(CryptoProviderService, SyncObject, IProviderService);
COMO_INTERFACE_IMPL_1(CryptoProvider, SyncObject, IProvider);

/* A SHA-1 of the bytes given, written here so that the generator does not
 * depend on a library the build may not carry. It is the compression function
 * of FIPS 180-1, the same one the name of the working says. */
static void Sha1Transform(
    /* [in, out] */ uint32_t state[5],
    /* [in] */ const Byte block[64])
{
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3], e = state[4];
    uint32_t w[80];

    for (Integer i = 0; i < 16; i++) {
        w[i] = ((uint32_t)block[i * 4] << 24) | ((uint32_t)block[i * 4 + 1] << 16) |
               ((uint32_t)block[i * 4 + 2] << 8) | (uint32_t)block[i * 4 + 3];
    }
    for (Integer i = 16; i < 80; i++) {
        uint32_t x = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16];
        w[i] = (x << 1) | (x >> 31);
    }

    for (Integer i = 0; i < 80; i++) {
        uint32_t f, k;
        if (i < 20) {
            f = (b & c) | ((~b) & d);
            k = 0x5A827999;
        }
        else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1;
        }
        else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDC;
        }
        else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6;
        }
        uint32_t t = ((a << 5) | (a >> 27)) + f + e + k + w[i];
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = t;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

static void Sha1Of(
    /* [in] */ const Byte* data,
    /* [in] */ size_t len,
    /* [out] */ Byte digest[20])
{
    uint32_t state[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    size_t whole = len / 64;
    for (size_t i = 0; i < whole; i++) {
        Sha1Transform(state, data + i * 64);
    }
    /* The rest of the last block, the one bit after it, and the length in
     * bits at the end, in however many blocks that takes (one or two). */
    Byte tail[128] = {0};
    size_t left = len - whole * 64;
    if (left > 0) {
        memcpy(tail, data + whole * 64, left);
    }
    tail[left] = 0x80;
    size_t tailLen = (left + 1 + 8 <= 64) ? 64 : 128;
    uint64_t bits = (uint64_t)len * 8;
    for (Integer i = 0; i < 8; i++) {
        tail[tailLen - 1 - i] = (Byte)(bits >> (8 * i));
    }
    for (size_t i = 0; i < tailLen; i += 64) {
        Sha1Transform(state, tail + i);
    }
    for (Integer i = 0; i < 20; i++) {
        digest[i] = (Byte)(state[i / 4] >> (24 - 8 * (i % 4)));
    }
}

/** Reads count bytes from the system's source of entropy, when there is one. */
static Boolean ReadEntropy(
    /* [out] */ Byte* out,
    /* [in] */ Integer count)
{
    int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return false;
    }
    Integer got = 0;
    while (got < count) {
        ssize_t n = read(fd, out + got, (size_t)(count - got));
        if (n <= 0) {
            close(fd);
            return false;
        }
        got += (Integer)n;
    }
    close(fd);
    return true;
}

/** What seeds a generator when the system has no entropy to give: the clock
 * and the process, mixed through the digest so that two runs differ. */
static void SeedFromTheClock(
    /* [out] */ Byte state[20])
{
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    Byte material[24];
    uint64_t secs = (uint64_t)now.tv_sec;
    uint64_t nanos = (uint64_t)now.tv_nsec;
    Integer pid = (Integer)getpid();
    for (Integer i = 0; i < 8; i++) {
        material[i] = (Byte)(secs >> (8 * i));
        material[8 + i] = (Byte)(nanos >> (8 * i));
    }
    material[16] = (Byte)pid;
    material[17] = (Byte)(pid >> 8);
    material[18] = 0;
    material[19] = 0;
    material[20] = 0;
    material[21] = 0;
    material[22] = 0;
    material[23] = 0;
    Sha1Of(material, sizeof(material), state);
}

Sha1PrngSpi::Sha1PrngSpi()
{
    Byte entropy[20];
    if (ReadEntropy(entropy, sizeof(entropy))) {
        // Twenty bytes of entropy and twenty of clock: the clock side writes
        // a whole digest, so the room for it is a whole digest (the first
        // cut gave it twelve bytes and the aubsan tree said so at once).
        Byte material[40];
        memcpy(material, entropy, 20);
        SeedFromTheClock(material + 20);
        Sha1Of(material, sizeof(material), mState);
    }
    else {
        SeedFromTheClock(mState);
    }
}

ECode Sha1PrngSpi::EngineSetSeed(
    /* [in] */ const Array<Byte>& seed)
{
    if (!seed.IsNull() && seed.GetLength() > 0) {
        // A seed that is set replaces what the generator was working
        // through rather than being added to it, so that two of them
        // seeded alike run alike and a seeded one starts over.
        Sha1Of(seed.GetPayload(), (size_t)seed.GetLength(), mState);
    }
    return NOERROR;
}

ECode Sha1PrngSpi::EngineNextBytes(
    /* [out] */ Array<Byte>& bytes)
{
    Integer count = bytes.GetLength();
    Integer done = 0;
    while (done < count) {
        Sha1Of(mState, sizeof(mState), mState);
        Integer run = count - done;
        if (run > 20) {
            run = 20;
        }
        memcpy(bytes.GetPayload() + done, mState, (size_t)run);
        done += run;
    }
    return NOERROR;
}

ECode Sha1PrngSpi::EngineGenerateSeed(
    /* [in] */ Integer numBytes,
    /* [out, callee] */ Array<Byte>** seed)
{
    if (nullptr == seed) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *seed = nullptr;
    if (numBytes < 0) {
        numBytes = 0;
    }
    // A seed longer than this is refused rather than attempted: java answers
    // OutOfMemoryError when the row cannot be made, and a row of gigabytes
    // would be an allocation this tree cannot carry out - answering it by
    // trying to make it is what a caller that asked for INT_MAX bytes would
    // see as no answer at all (bug_hunting/libcoreargs said so at once).
    constexpr Integer MAX_SEED_BYTES = 1 << 24;
    if (numBytes > MAX_SEED_BYTES) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Array<Byte>* made = new Array<Byte>(numBytes);
    if (nullptr == made || made->IsNull()) {
        delete made;
        return E_OUT_OF_MEMORY_ERROR;
    }
    if (numBytes > 0 && !ReadEntropy(made->GetPayload(), numBytes)) {
        // No system source: what the generator is working through, mixed
        // with the clock, is the best seed there is.
        Byte material[40];
        memcpy(material, mState, 20);
        SeedFromTheClock(material + 20);
        Sha1Of(material, sizeof(material), mState);
        for (Integer i = 0; i < numBytes; i++) {
            (*made)[i] = mState[i % 20];
        }
    }
    *seed = made;
    return NOERROR;
}

ECode CryptoProviderService::GetAlgorithm(
    /* [out] */ String& algorithm)
{
    algorithm = "SHA1PRNG";
    return NOERROR;
}

ECode CryptoProviderService::GetType(
    /* [out] */ String& type)
{
    type = "CSecureRandom";
    return NOERROR;
}

ECode CryptoProviderService::NewInstance(
    /* [out] */ AutoPtr<IInterface>& instance)
{
    // One working of the caller's own, the way java's
    // Provider.Service.newInstance() hands out a new one every time.
    AutoPtr<Sha1PrngSpi> made = new Sha1PrngSpi();
    instance = (ISecureRandomSpi*)made.Get();
    return NOERROR;
}

CryptoProvider::CryptoProvider()
{
    AutoPtr<ISet> services;
    if (SUCCEEDED(CHashSet::New(IID_ISet, (IInterface**)&services)) &&
            services != nullptr) {
        AutoPtr<CryptoProviderService> service = new CryptoProviderService();
        Boolean added = false;
        if (FAILED(services->Add((IInterface*)(IProviderService*)service.Get(), &added))) {
            services = nullptr;
        }
    }
    mServices = services;
}

ECode CryptoProvider::GetName(
    /* [out] */ String& name)
{
    // The name a caller names this supplier with. java's own are "SUN" and
    // "AndroidOpenSSL"; this tree answers its own.
    name = "COMO";
    return NOERROR;
}

ECode CryptoProvider::GetServices(
    /* [out] */ AutoPtr<ISet>& services)
{
    services = mServices;
    return NOERROR;
}

void RegisterTheDefaultProvider(
    /* [in] */ ProviderList* roll)
{
    if (nullptr == roll) {
        return;
    }
    AutoPtr<CryptoProvider> provider = new CryptoProvider();
    Boolean added = false;
    roll->InsertProviderAt(provider.Get(), roll->Size(), added);
}

}  // namespace cca
}  // namespace security
}  // namespace como
