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

#define __IN_COMOTEST__

#include <comosp.h>
#include <comoobj.h>
#include <MemPool.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

using namespace como;

TEST(MemPool, TestMemPool1)
{
    CMemPoolSet::MemPoolItem items[] = {{10, 64, nullptr}, {10, 128, nullptr}, {10, 256, nullptr}};
    CMemPoolSet *memPoolSet = new CMemPoolSet(items, 3);
    EXPECT_NE(memPoolSet, nullptr);

    // std::cout << memPoolSet << std::endl;

    void *p;
    for (int i = 0;  i < 100;  i++) {
        p = memPoolSet->Alloc(28, MUST_USE_MEM_POOL);
        if (i < 20) {
            EXPECT_NE(p, nullptr);
        }

        if ((i % 2) == 0) {
            bool b = memPoolSet->Free(p);
            if (i < 20) {
                EXPECT_EQ(b, true);
            }
        }
    }

    bool b = memPoolSet->Free(p);
    EXPECT_EQ(b, false);
}


// TEST(MemPool, TestMemPool2)
// {
//     CMemPoolSet::MemPoolItem items[] = {{10, 64, nullptr}, {10, 128, nullptr}, {10, 256, nullptr}};
//     CMemPoolSet *memPoolSet = new CMemPoolSet(items, 3);
//     EXPECT_NE(memPoolSet, nullptr);

//     // std::cout << memPoolSet << std::endl;

//     void *p;
//     for (int i = 0;  i < 100;  i++) {
//         p = memPoolSet->Alloc(28, MUST_USE_MEM_POOL);
//         if(i < 10) EXPECT_NE(nullptr, p);
//         else EXPECT_EQ(nullptr, p);
//     }

// }

TEST(MemPool, TestMemPool2)
{
    CMemPoolSet::MemPoolItem items[] = {{10, 64, nullptr}, {10, 128, nullptr}, {10, 256, nullptr}};
    CMemPoolSet *memPoolSet = new CMemPoolSet(items, 3);
    EXPECT_NE(memPoolSet, nullptr);

    // std::cout << memPoolSet << std::endl;

    void *p;
    for (int i = 0;  i < 100;  i++) {
        if (i % 3 == 0)
            p = memPoolSet->Alloc(64, MUST_USE_MEM_POOL);
        else if (i % 3 == 1)
            p = memPoolSet->Alloc(128, MUST_USE_MEM_POOL);
        else
            p = memPoolSet->Alloc(256, MUST_USE_MEM_POOL);

        if (i < 30) {
            EXPECT_NE(nullptr, p);
        }
        else {
            EXPECT_EQ(nullptr, p);
        }
    }

}


TEST(MemPool, TestMemPool3)
{
    CMemPoolSet::MemPoolItem items[] = {{100, 64, nullptr}};
    CMemPoolSet *memPoolSet = new CMemPoolSet(items, 1);
    EXPECT_NE(nullptr, memPoolSet);
    void *p;
    for (int i = 0; i < 150; i++) {
        p = memPoolSet->Alloc(64, MUST_USE_MEM_POOL);
        if (i % 2 == 0) {
            bool b = memPoolSet->Free(p);
            EXPECT_EQ(true, b);
            // b = memPoolSet->Free(p);
            // EXPECT_NE(true, b);
        }
    }

    bool b1 = memPoolSet->m_MemPoolSet[0].memPool->CheckFull();
    EXPECT_EQ(false, b1);

    for(int i = 0; i < 50; i++) {
        p = memPoolSet->Alloc(64, MUST_USE_MEM_POOL);
        if (i < 25) {
            EXPECT_NE(nullptr, p);
        }
        else {
            EXPECT_EQ(nullptr, p);
        }
    }
    b1 = memPoolSet->m_MemPoolSet[0].memPool->CheckFull();
    EXPECT_EQ(true, b1);
}


//=========================================================================
// Where the pieces of a pool may stand
//=========================================================================

/**
 * A pool cuts one buffer into units at a fixed stride: the size it hands out
 * plus the header the unit is kept in. That stride is whatever the size asks
 * for, and nothing about it keeps it a multiple of what the header needs - two
 * pointers and a flag, which is to say eight bytes. So a size that is not a
 * multiple of eight puts the header of every unit after the first at an
 * address no pointer may stand on, and the arithmetic that walks them reads
 * and writes through them rather than complaining.
 *
 * These are asked over every size, not over sizes somebody thought to try,
 * because the sizes that answer for it are the ones eight does not divide.
 * Each piece is also asked to lie inside the buffer it was cut from: nothing
 * has ever forced the last piece to end where the buffer does.
 */
TEST(MemPool, EveryPieceStandsWhereAPointerCanStandAndInsideItsOwnBuffer)
{
    // Every size up to forty, then every eighth past it: what eight does not
    // divide is where this answers, but a caller asks with the size it wants,
    // which is not always a small one.
    for (size_t unitSize = 0;  unitSize <= 520;
                    unitSize = (unitSize < 40) ? (unitSize + 1) : (unitSize + 8)) {
        for (size_t unitNum = 1;  unitNum <= 8;  unitNum++) {
            const size_t need = CMemPool::GetBlockSize(unitNum, unitSize);
            if (0 == need) {
                continue;
            }

            std::vector<char> area(need + 32);
            char* const block = area.data() + 16;

            CMemPool pool(block, unitNum, unitSize);

            std::vector<void*> handed;
            for (size_t i = 0;  i < unitNum + 2;  i++) {
                void* p = pool.Alloc(unitSize, MUST_USE_MEM_POOL);
                if (nullptr == p) {
                    continue;                    // full: a legal answer
                }

                std::string where = "unitSize ";
                where += std::to_string((unsigned long)unitSize);
                where += ", unitNum ";
                where += std::to_string((unsigned long)unitNum);
                where += ", piece ";
                where += std::to_string((unsigned long)i);

                // What stands before every piece is the unit's own header, so
                // the piece itself begins where a pointer may begin.
                EXPECT_EQ(0u, (uintptr_t)p % 8u)
                        << where << ": begins " << ((uintptr_t)p % 8u)
                        << " bytes past an eight byte boundary";

                EXPECT_TRUE(((char*)p >= block) &&
                            (((char*)p + unitSize) <= (block + need)))
                        << where << ": reaches past the end of the buffer it "
                        << "was cut from";

                handed.push_back(p);
            }

            for (size_t i = 0;  i < handed.size();  i++) {
                pool.Free(handed[i]);
            }
        }
    }
}

/**
 * And giving them all back has to leave the pool able to hand them out again,
 * whatever their size was. `CheckFull()` is what a caller asks before taking
 * one more, so it is what this asks.
 */
TEST(MemPool, WhatIsGivenBackCanBeAskedForAgain)
{
    for (size_t unitSize = 1;  unitSize <= 40;  unitSize++) {
        const size_t unitNum = 4;
        const size_t need = CMemPool::GetBlockSize(unitNum, unitSize);

        std::vector<char> area(need + 32);
        char* const block = area.data() + 16;

        CMemPool pool(block, unitNum, unitSize);

        std::vector<void*> handed;
        while (! pool.CheckFull()) {
            void* p = pool.Alloc(unitSize, MUST_USE_MEM_POOL);
            if (nullptr == p) {
                break;
            }
            handed.push_back(p);
        }

        std::string where = "unitSize ";
        where += std::to_string((unsigned long)unitSize);

        EXPECT_EQ(unitNum, handed.size())
                << where << ": a pool of four units handed out "
                << handed.size() << " pieces";

        for (size_t i = 0;  i < handed.size();  i++) {
            pool.Free(handed[i]);
        }
        EXPECT_FALSE(pool.CheckFull())
                << where << ": the pieces are back but the pool says it is "
                << "still empty";
    }
}

/**
 * A set with a general purpose pool in it keeps answering after its own items
 * have run out: Alloc cuts new pools out of the general pool's units and hands
 * pieces out of those. What is handed out that way has to be takeable back, for
 * the same reason a piece of an item does - a caller asks Free whether it may
 * give the piece back and has nothing else to go on, and a piece that cannot be
 * given back is held until the set itself is destroyed.
 *
 * It used to answer false for every one of them, which is how they came to be
 * held: see CMemPoolSet::Free.
 */
TEST(MemPool, WhatAGeneralPurposePoolHandsOutCanBeGivenBack)
{
    CMemPoolSet::MemPoolItem items[] = {
        { 2,  64, nullptr },
        { 2, 128, nullptr },
    };
    // Two units of 512: enough for two or three pools carved out of them, and
    // not enough to hand out pieces forever.
    CMemPoolSet set(items, 2, 2, 512);

    std::vector<void*> handed;
    for (Integer i = 0;  i < 12;  i++) {
        void* p = set.Alloc(64, MUST_USE_MEM_POOL);
        if (nullptr == p) {
            break;
        }
        handed.push_back(p);
    }
    ASSERT_LE(4u, handed.size())
            << "the general purpose pool handed nothing out, so nothing is "
            << "asked of Free here";

    for (size_t i = 0;  i < handed.size();  i++) {
        EXPECT_TRUE(set.Free(handed[i]))
                << "piece " << i << " of " << handed.size()
                << " could not be given back";
    }

    // And having been given back, they can be asked for again.
    Integer again = 0;
    while (nullptr != set.Alloc(64, MUST_USE_MEM_POOL)) {
        again++;
        if (again > 64) {
            break;                  // it must not hand pieces out forever
        }
    }
    EXPECT_LE(handed.size(), (size_t)again + 1)
            << "the pieces came back but fewer could be asked for than before";
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
