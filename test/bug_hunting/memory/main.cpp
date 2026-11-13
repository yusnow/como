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

/**
 * The block of memory a buffer is built over: libcore::io::Memory, which is
 * what ByteBuffer's reads and writes come down to (peek/poke of one value, and
 * the bulk forms).
 *
 * It says of itself, at the top of its own source, that it uses packed
 * structures for access to unaligned data "on targets with alignment
 * restrictions". The single-value forms do (GetUnaligned/PutUnaligned). The
 * bulk forms taken when no byte swap is wanted do not: they hand the address to
 * Array::Copy, which walks it as an array of the element type. An address that
 * is not a multiple of the element's size is then read - and written - through
 * a misaligned pointer, which is undefined behaviour: it happens to work on
 * x86, and does not on targets that refuse it.
 *
 * Nothing of this is reachable from the public face yet (ByteBuffer has no
 * bulk get/put in its cdl), which is why it has never shown up. These cases
 * call the bulk forms directly, so that the day they are wired up they are
 * known to be sound.
 */
#include <libcore/io/Memory.h>
#include <comotypes.h>
#include <gtest/gtest.h>

#include <cstring>

using namespace como;
using libcore::io::Memory;

namespace {

/** Bytes 1, 2, 3, ... so that every element read out of them is knowable. */
Array<Byte> SomeBytes(
    /* [in] */ Integer count)
{
    Array<Byte> bytes(count);
    for (Integer i = 0; i < count; i++) {
        Byte one = (Byte)(i + 1);
        bytes.Set(i, one);
    }
    return bytes;
}

/** What the same bytes are when taken as elements of that size, by memcpy. */
template<typename T>
void WhatTheBytesAre(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer from,
    /* [in] */ Integer count,
    /* [out] */ Array<T>& answer)
{
    answer = Array<T>(count);
    memcpy(answer.GetPayload(), bytes.GetPayload() + from, count * sizeof(T));
}

} // namespace

TEST(MemoryAtAnOddAddress, DoublesReadFromOneAreTheBytesThere)
{
    Array<Byte> bytes = SomeBytes(32);
    Array<Double> want;
    WhatTheBytesAre(bytes, 1, 2, want);

    Array<Double> got(2);
    Memory::PeekDoubleArray(reinterpret_cast<HANDLE>(bytes.GetPayload() + 1),
            got, 0, 2, false);

    EXPECT_EQ(want[0], got[0]);
    EXPECT_EQ(want[1], got[1]);
}

TEST(MemoryAtAnOddAddress, LongsReadFromOneAreTheBytesThere)
{
    Array<Byte> bytes = SomeBytes(32);
    Array<Long> want;
    WhatTheBytesAre(bytes, 3, 2, want);

    Array<Long> got(2);
    Memory::PeekLongArray(reinterpret_cast<HANDLE>(bytes.GetPayload() + 3),
            got, 0, 2, false);

    EXPECT_EQ(want[0], got[0]);
    EXPECT_EQ(want[1], got[1]);
}

TEST(MemoryAtAnOddAddress, IntegersReadFromOneAreTheBytesThere)
{
    Array<Byte> bytes = SomeBytes(32);
    Array<Integer> want;
    WhatTheBytesAre(bytes, 5, 3, want);

    Array<Integer> got(3);
    Memory::PeekIntegerArray(reinterpret_cast<HANDLE>(bytes.GetPayload() + 5),
            got, 0, 3, false);

    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(want[i], got[i]);
    }
}

TEST(MemoryAtAnOddAddress, ShortsReadFromOneAreTheBytesThere)
{
    Array<Byte> bytes = SomeBytes(32);
    Array<Short> want;
    WhatTheBytesAre(bytes, 7, 4, want);

    Array<Short> got(4);
    Memory::PeekShortArray(reinterpret_cast<HANDLE>(bytes.GetPayload() + 7),
            got, 0, 4, false);

    for (Integer i = 0; i < 4; i++) {
        EXPECT_EQ(want[i], got[i]);
    }
}

TEST(MemoryAtAnOddAddress, DoublesWrittenToAnOddAddressAreTheBytesWritten)
{
    Array<Byte> bytes = SomeBytes(32);
    Array<Double> values(2);
    values.Set(0, 1.5);
    values.Set(1, -2.25);

    Memory::PokeDoubleArray(reinterpret_cast<HANDLE>(bytes.GetPayload() + 1),
            values, 0, 2, false);

    Array<Double> want;
    WhatTheBytesAre(bytes, 1, 2, want);
    EXPECT_EQ(1.5, want[0]);
    EXPECT_EQ(-2.25, want[1]);
}

TEST(MemoryAtAnOddAddress, ALongWrittenOneAtATimeComesBackAsTheSameLong)
{
    Array<Byte> bytes = SomeBytes(32);
    Long value = 0x0102030405060708ll;

    Memory::PokeLong(reinterpret_cast<HANDLE>(bytes.GetPayload() + 3), value, false);

    Long got = Memory::PeekLong(reinterpret_cast<HANDLE>(bytes.GetPayload() + 3), false);
    EXPECT_EQ(value, got);
}
