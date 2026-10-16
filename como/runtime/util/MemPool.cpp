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

/*
class CMemPool
+--------------+    m_pMemBlock___      /----------------\
| struct _Unit +--> _Unit 0 <==>  _Unit 1   _Unit 2 ...  _Unit N
+--------------+          m_pFreeMemBlock---^

class CMemPoolSet
+------------------------+
| struct _Unit UnitSize0 | --> CMemPool0
| struct _Unit UnitSize1 | --> CMemPool1
| ...                    | --> ...
| ...                    | --> ...
| struct _Unit UnitSizeN | --> CMemPoolN
+------------------------+
| struct _Unit UnitSize0 | -->Gereral Purpose fix sized <= from g_MemPool
| struct _Unit UnitSize1 | -->Gereral Purpose fix sized <= from g_MemPool
| ...................... |
|                        |
+------------------------+
*/

#include <malloc.h>
#include <stdint.h>
#include "MemPool.h"

namespace como {

/**
 * Constructor of this class. It allocate memory block from system and create
 * a static double linked list to manage all memory unit.
 *
 * Parameters:
 *     [in] ulUnitNum     The number of unit which is a part of memory block.
 *     [in] ulUnitSize The size of unit.
 */
CMemPool::CMemPool()
    : m_pMemBlock(nullptr)
    , shouldFreeMemBlock(false)
    , m_pAllocatedMemBlock(nullptr)
    , m_pFreeMemBlock(nullptr)
    , m_ulBlockSize(0)
    , m_ulUnitSize(0)
{}

CMemPool::CMemPool(void *buffer, size_t ulUnitNum, size_t ulUnitSize)
    : m_pMemBlock(nullptr)
    /**
     * The destructor reads shouldFreeMemBlock to know whether the block is one
     * it has to free, and SetBuffer() does not reach the point where it sets
     * the flag when it fails to allocate one, so it has to be set here.
     */
    , shouldFreeMemBlock(false)
    , m_pAllocatedMemBlock(nullptr)
    , m_pFreeMemBlock(nullptr)
{
    (void)SetBuffer(buffer, ulUnitNum, ulUnitSize);
}

/**
 * Destructor of this class. Its task is to free memory block.
 */
CMemPool::~CMemPool()
{
    if (shouldFreeMemBlock && (nullptr != m_pMemBlock))  {
        ::free(m_pMemBlock);
    }
}

/**
 * GetUnitStride
 */
/**
 * The unit is not simply its size plus its header: it is that rounded up to
 * wherever the header itself may stand. Two pointers and a flag begin a unit,
 * and they begin where a pointer may begin, so a size eight does not divide
 * was putting the header of every unit after the first at an address no
 * pointer may stand on - and the piece handed out right behind it with it.
 *
 * Everything that lays units out or walks them goes through this one answer,
 * so rounding it here rounds the whole of the geometry with it.
 */
size_t CMemPool::GetUnitStride(size_t ulUnitSize)
{
    static const size_t kAlignment = alignof(struct _Unit);
    static const size_t kWidest = SIZE_MAX - sizeof(struct _Unit) - (kAlignment - 1);

    /**
     * The header is added to what a unit is asked for, and that addition can
     * pass the top of size_t: SIZE_MAX wraps to a stride of sizeof(_Unit) and
     * no more. A stride that wrapped is smaller than the header it has to hold,
     * so a pool built out of it stands on a block of a few hundred bytes while
     * m_ulUnitSize still says it can give out anything at all - and Alloc asks
     * only whether what was wanted is more than that, so it hands one of those
     * units to whoever asks for a thousand bytes. A size that cannot be stood
     * for is answered with no stride at all, which is not a pool anybody can
     * be given.
     */
    if (ulUnitSize > kWidest) {
        return 0;
    }

    size_t stride = ulUnitSize + sizeof(struct _Unit);
    return (stride + (kAlignment - 1)) & ~(kAlignment - 1);
}

/**
 * GetBlockSize
 */
size_t CMemPool::GetBlockSize(size_t ulUnitNum, size_t ulUnitSize)
{
    const size_t stride = GetUnitStride(ulUnitSize);

    /**
     * The same for the multiplication: a block that wrapped is smaller than the
     * units it is cut into, and every unit past the ones that fit is a unit
     * standing outside the block.
     */
    if ((0 == stride) || (ulUnitNum > (SIZE_MAX / stride))) {
        return 0;
    }

    return ulUnitNum * stride;
}

/**
 * SetBuffer
 */
bool CMemPool::SetBuffer(void *buffer, size_t ulUnitNum, size_t ulUnitSize)
{
    m_ulBlockSize = GetBlockSize(ulUnitNum, ulUnitSize);
    m_ulUnitSize = ulUnitSize;

    /**
     * A size no unit can be made of is answered with no pool: what would be
     * built is a block whose units are narrower than their own headers, and
     * every Alloc out of it is a piece that is too small for what was asked
     * for. m_pMemBlock is left as it was - nothing - and Alloc either falls
     * back to malloc or, for MUST_USE_MEM_POOL, answers with no memory, which
     * is what a pool that does not exist owes.
     */
    if (0 == GetUnitStride(ulUnitSize)) {
        m_ulBlockSize = 0;
        return false;
    }

    if (nullptr == buffer) {
        m_pMemBlock = ::malloc(m_ulBlockSize);       // Allocate a memory block.
        if (nullptr == m_pMemBlock) {
            return false;
        }

        shouldFreeMemBlock = true;
    }
    else {
        m_pMemBlock = buffer;
        shouldFreeMemBlock = false;
    }

    if (nullptr != m_pMemBlock) {
        // Link all mem unit.

        size_t ul = GetUnitStride(m_ulUnitSize);
        ulUnitNum = m_ulBlockSize / ul;
        for (size_t i = 0u;  i < ulUnitNum;  i++) {
            struct _Unit *pCurUnit = (struct _Unit *)((char *)m_pMemBlock + (i * ul));

            pCurUnit->pPrev = nullptr;
            pCurUnit->pNext = m_pFreeMemBlock;   // Insert the new unit at head.
            pCurUnit->inFreeMemBlockList = false;

            if (nullptr != m_pFreeMemBlock) {
                m_pFreeMemBlock->pPrev = pCurUnit;
            }
            m_pFreeMemBlock = pCurUnit;
        }
    }

    return true;
}

/**
 * Alloc
 * To allocate a memory unit. If memory pool can`t provide proper memory unit,
 * will call system function.
 *
 * Parameters:
 *     [in] ulSize            Memory unit size.
 *     [in] iTryToUseMemPool  Whether use memory pool.
 *
 * Return Values:
 *     Return a pointer to a memory unit.
 */
void *CMemPool::Alloc(size_t ulSize, TryToUseMemPool iTryToUseMemPool)
{
    Mutex::AutoLock lock(m_Lock);

    if ((ulSize > m_ulUnitSize) ||
                    (nullptr == m_pMemBlock) || (nullptr == m_pFreeMemBlock)) {
        if (MUST_USE_MEM_POOL == iTryToUseMemPool) {
            return nullptr;
        }

        return ::malloc(ulSize);
    }

    // Now FreeList isn`t empty
    struct _Unit *pCurUnit = m_pFreeMemBlock;

    m_pFreeMemBlock = pCurUnit->pNext;       // Get a unit from free linkedlist.
    if (nullptr != m_pFreeMemBlock) {
        m_pFreeMemBlock->pPrev = nullptr;
    }

    pCurUnit->pNext = m_pAllocatedMemBlock;

    if (nullptr != m_pAllocatedMemBlock) {
        m_pAllocatedMemBlock->pPrev = pCurUnit;
    }
    m_pAllocatedMemBlock = pCurUnit;
    pCurUnit->inFreeMemBlockList = false;

    return (void *)((char *)pCurUnit + sizeof(struct _Unit));
}

/**
 * To free a memory unit. If the pointer of parameter point to a memory unit,
 * then insert it to "Free linked list". Otherwise, call system function "free".
 *
 * Parameters:
 *     [in] p    point to a memory unit and prepare to free it.
 *
 * Return Values:
 *     none
 */
void CMemPool::Free(void *p)
{
    Mutex::AutoLock lock(m_Lock);

    /**
     * The end itself counts, not what is short of it: the piece cut from the
     * last unit begins at the end of the buffer when it is asked for nothing
     * at all, and such a piece has to be given back the way it was given out.
     * Left open at that end, giving it back fell through to `free()` on an
     * address that was never handed to malloc - one inside the caller's own
     * buffer. The beginning is still not counted: nothing is handed out at the
     * buffer's own address, the header of the first unit stands there.
     */
    if ((m_pMemBlock < p) && (p <= (void *)((char *)m_pMemBlock + m_ulBlockSize))) {
        struct _Unit *pCurUnit = (struct _Unit *)((char *)p - sizeof(struct _Unit));

        if (pCurUnit->inFreeMemBlockList) {
            return;
        }

        m_pAllocatedMemBlock = pCurUnit->pNext;
        if (nullptr != m_pAllocatedMemBlock) {
            m_pAllocatedMemBlock->pPrev = nullptr;
        }

        pCurUnit->pNext = m_pFreeMemBlock;
        if (nullptr != m_pFreeMemBlock) {
            m_pFreeMemBlock->pPrev = pCurUnit;
        }

        // Prevents the memory from being released multiple times.
        pCurUnit->inFreeMemBlockList = true;

        m_pFreeMemBlock = pCurUnit;
    }
    else {
        ::free(p);
    }
}

/**
 * Parameters:
 *     [in] p    point to a memory unit.
 *
 * Return Values:
 *     whether p in this CMemPool
 */
bool CMemPool::CheckExist(void *p)
{
    /**
     * The end itself counts, not what is short of it: the piece cut from the
     * last unit begins at the end of the buffer when it is asked for nothing
     * at all, and such a piece has to be given back the way it was given out.
     * Left open at that end, giving it back fell through to `free()` on an
     * address that was never handed to malloc - one inside the caller's own
     * buffer. The beginning is still not counted: nothing is handed out at the
     * buffer's own address, the header of the first unit stands there.
     */
    if ((m_pMemBlock < p) && (p <= (void *)((char *)m_pMemBlock + m_ulBlockSize))) {
        return true;
    }

    return false;
}

/**
 * CheckFull
 * Determine if the pool is full.
 *
 * Return Values:
 *     Return true if the pool is full.
 */
bool CMemPool::CheckFull()
{
    return (nullptr == m_pMemBlock) || (nullptr == m_pFreeMemBlock);
}

/**
 * (m_MemPoolSet == nullptr) indicates the construction fail.
 * memPoolItems must be ordered by keyword lUnitSize.
 */
CMemPoolSet::CMemPoolSet(MemPoolItem *memPoolItems, size_t num)
    : m_MemPoolSet(nullptr)
    , m_ItemNum(0)
    , g_MemPool(nullptr)
    , m_g_lUnitNum(0)
    , m_g_lUnitSize(0)
    , m_g_MemPoolSet(nullptr)
{
    m_MemPoolSet = (MemPoolItem *)calloc(num, sizeof(MemPoolItem));
    if (nullptr == m_MemPoolSet) {
        // Set m_MemPoolSet to nullptr indicates that the object was not
        // constructed successfully.
        return;
    }

    for (size_t i = 0u;  i < num;  i++) {
        m_MemPoolSet[i].memPool = new CMemPool(nullptr,
                                               memPoolItems[i].lUnitNum,
                                               memPoolItems[i].lUnitSize);
        if (nullptr == m_MemPoolSet[i].memPool) {
            for (size_t j = 0u;  j < i;  j++) {
                delete m_MemPoolSet[j].memPool;
            }
            ::free(m_MemPoolSet);

            // Set m_MemPoolSet to nullptr indicates that the object was not
            // constructed successfully.
            m_MemPoolSet = nullptr;
            return;
        }

        m_MemPoolSet[i].lUnitNum = memPoolItems[i].lUnitNum;
        m_MemPoolSet[i].lUnitSize = memPoolItems[i].lUnitSize;
        m_ItemNum++;
    }
}

/**
 * The general purpose memory pool is created on top of the pools the items
 * describe, so the constructor of the pools is delegated to, and not called
 * as a statement: a statement would only build a pool that is thrown away
 * right away, and leave the pools of this object uninitialized.
 */
CMemPoolSet::CMemPoolSet(MemPoolItem *memPoolItems, size_t num,
                                          size_t g_lUnitNum, size_t g_lUnitSize)
    : CMemPoolSet(memPoolItems, num)
{
    (void)CreateGeneralMemPool(g_lUnitNum, g_lUnitSize);
}

bool CMemPoolSet::CreateGeneralMemPool(size_t lUnitNum, size_t lUnitSize)
{
    if ((0u == lUnitNum ) || (0u == lUnitSize)) {
        return false;
    }

    g_MemPool = new CMemPool(nullptr, lUnitNum, lUnitSize);
    if (nullptr == g_MemPool) {
        return false;
    }

    m_g_lUnitNum = lUnitNum;
    m_g_lUnitSize = lUnitSize;

    m_g_MemPoolSet = (MemPoolItem *)calloc(lUnitNum, sizeof(MemPoolItem));
    if (nullptr == m_g_MemPoolSet) {
        delete g_MemPool;
        g_MemPool = nullptr;
        m_g_lUnitNum = 0;
        m_g_lUnitSize = 0;
        return false;
    }

    for (size_t i = 0u;  i < lUnitNum;  i++) {
        m_g_MemPoolSet[i].memPool = new CMemPool();
        if (nullptr == m_g_MemPoolSet[i].memPool) {
            for (size_t j = 0u;  j < i;  j++) {
                delete m_g_MemPoolSet[j].memPool;
            }
            ::free(m_g_MemPoolSet);
            m_g_MemPoolSet = nullptr;
            delete g_MemPool;
            g_MemPool = nullptr;
            m_g_lUnitNum = 0;
            m_g_lUnitSize = 0;
            return false;
        }
    }

    return true;
}

/**
 * ~CMemPoolSet()
 */
CMemPoolSet::~CMemPoolSet()
{
    for (size_t i = 0u;  i < m_ItemNum;  i++) {
        delete m_MemPoolSet[i].memPool;
    }
    ::free(m_MemPoolSet);
    m_MemPoolSet = nullptr;
    m_ItemNum = 0;

    if (nullptr != m_g_MemPoolSet) {
        for (size_t i = 0u;  i < m_g_lUnitNum;  i++) {
            delete m_g_MemPoolSet[i].memPool;
        }
        ::free(m_g_MemPoolSet);
        m_g_MemPoolSet = nullptr;
    }

    // The general purpose pool owns the memory the pools above were carved
    // out of, so it is the one that is released last.
    if (nullptr != g_MemPool) {
        delete g_MemPool;
        g_MemPool = nullptr;
    }
    m_g_lUnitNum = 0;
    m_g_lUnitSize = 0;
}

/**
 * Alloc
 * To allocate a memory unit.
 *
 * Parameters:
 *     [in] ulSize            Memory unit size.
 *     [in] iTryToUseMemPool  Whether use memory pool.
 *
 * Return Values:
 *     Return a pointer to a memory unit.
 */
void *CMemPoolSet::Alloc(size_t ulSize, TryToUseMemPool iTryToUseMemPool)
{
    void *p;
    size_t i;
    size_t ulElemSize;

    for (i = 0u;  i < m_ItemNum;  i++) {
        if (ulSize <= m_MemPoolSet[i].lUnitSize) {
            p = m_MemPoolSet[i].memPool->Alloc(ulSize, iTryToUseMemPool);
            if (nullptr == p) {
                break;
            }
            else {
                return p;
            }
        }
    }

    if (i < m_ItemNum) {
        ulElemSize = m_MemPoolSet[i].lUnitSize;
    }
    else {
        ulElemSize = ulSize;
    }

    // acquire memory from g_MemPool
    size_t lastUnitSize = UINTMAX_MAX;
    size_t pos = m_g_lUnitNum;
    if (nullptr != g_MemPool) {

/*This algorithm needs to be optimized!
Gereral Purpose, fix sized, from g_MemPool

             +------------------------+
           0 |                        |
             | === === === === ===    |-->SetBuffer, m_ulBlockSize, m_ulUnitSize
             | ......                 |
m_g_lUnitNum |                        |
             +------------------------+
*/
        for (i = 0u;  i < m_g_lUnitNum;  i++) {
            if ((ulSize <= m_g_MemPoolSet[i].lUnitSize) &&
                                (m_g_MemPoolSet[i].lUnitSize < lastUnitSize) &&
                                (! m_g_MemPoolSet[i].memPool->CheckFull())) {
                lastUnitSize = m_g_MemPoolSet[i].lUnitSize;
                pos = i;
            }
        }

        if (pos < m_g_lUnitNum) {
            p = m_g_MemPoolSet[pos].memPool->Alloc(ulSize, iTryToUseMemPool);
            if (nullptr != p) {
                return p;
            }
        }

        // A pool of the general purpose set is carved out of a single unit of
        // the general purpose pool, so it gets as many units as fit in it,
        // and never more than that: the pool must not write past the unit.
        size_t stride = CMemPool::GetUnitStride(ulElemSize);
        if ((0u == stride) || (stride > m_g_lUnitSize)) {
            return nullptr;
        }
        size_t unitNum = m_g_lUnitSize / stride;

        for (i = 0u;  i < m_g_lUnitNum;  i++) {
            CMemPool *tmpPool = m_g_MemPoolSet[i].memPool;
            if (0u == tmpPool->m_ulBlockSize) {
                void *mem = g_MemPool->Alloc(m_g_lUnitSize);
                if (nullptr == mem) {
                    return nullptr;
                }

                tmpPool->SetBuffer(mem, unitNum, ulElemSize);
                m_g_MemPoolSet[i].lUnitNum = unitNum;
                m_g_MemPoolSet[i].lUnitSize = ulElemSize;

                return tmpPool->Alloc(ulSize, iTryToUseMemPool);
            }
        }
    }

    return nullptr;
}

/**
 * To free a memory unit. If the pointer of parameter point to a memory unit,
 * then insert it to "Free linked list". Otherwise, do nothing.
 *
 * Parameters:
 *     [in] p    point to a memory unit and prepare to free it.
 *
 * Return Values:
 *     whether memory P is freed.
 */
bool CMemPoolSet::Free(void *p)
{
    size_t i;

    for (i = 0u;  i < m_ItemNum;  i++) {
        if (m_MemPoolSet[i].memPool->CheckExist(p)) {
            m_MemPoolSet[i].memPool->Free(p);
            return true;
        }
    }

    /**
     * A piece cut out of the general purpose pool is the set's own to give no
     * less than one of the items is: Alloc answers with one when the items have
     * run out, and what Alloc answers with Free has to be able to take back.
     * Left out here, every piece the general purpose pool ever handed out was
     * held until the whole set was destroyed, and the answer Free gave for it -
     * false - was a promise that it was still the caller's to give, which it
     * was not.
     *
     * They are asked after the items because that is the order Alloc asks them
     * in. A pool of them that has not been cut out of anything yet owns no
     * memory, so CheckExist is not asked of it.
     */
    for (i = 0u;  i < m_g_lUnitNum;  i++) {
        CMemPool *pool = m_g_MemPoolSet[i].memPool;
        if ((0u == pool->m_ulBlockSize) || (! pool->CheckExist(p))) {
            continue;
        }

        pool->Free(p);
        return true;
    }

    return false;
}

} // namespace como
