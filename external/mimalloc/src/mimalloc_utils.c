#include <pthread.h>
#include "mimalloc.h"
#include "mimalloc-internal.h"

/*
todo list:
0. Remove debug output  done 2022.5.3
1. Huge Obj compatibility
2. Exclude the effects of some mimalloc technical features
3. Make multi-thread allocation and free safe
4. stat print of management info compatibility done 2022.5.3 unsafe
5. printf interferes with mimalloc heap management; fprintf+sderr does not. No effect on the main flow; find the cause
6. Hook up como tests
7. Change Chinese comments to English
*/

FSCP_MEM_AREA_INFO* como_MimallocUtils_gFscpMemAreasInfo = NULL;  //Safety-partition info array provided for external use
int como_MimallocUtils_numFscpMemArea = 0;                        //Current number of safety-partition memory areas

FSCP_INTERNAL_SEGMENT fscp_segments[FSCP_MEM_AREA_MAX];      //Safety-partition segment structure used internally
static mi_heap_t* heapsFscpMemAreaArray[FSCP_MEM_AREA_MAX];  //heap array
static bool InitFscpMemAreas = false;
pthread_mutex_t miOptionAreaLock;  // Lock for concurrent memory allocation from multiple threads

// @brief: Internal function. Check and process safety memory partitions before use
// @param: external safety-partition info array MemAreasInfo, safety-partition count numAreas
// @ret: true if the check passes, otherwise false
bool _checkMemAreasInfo(void* MemAreasInfo, int numAreas) {
    if (numAreas <= 0 || numAreas > FSCP_MEM_AREA_MAX) {
        _mi_error_message(ERANGE, "numArea out of range\n");
        return false;
    }
    if (MemAreasInfo == NULL) {
        _mi_error_message(EFAULT, "Illegal MemAreasInfo\n");
        return false;
    }

    for (int i = 0; i < numAreas; i++) {
        FSCP_MEM_AREA_INFO* nowArea = (FSCP_MEM_AREA_INFO*)(MemAreasInfo) + i;
        if (nowArea->allocated != 0) {
            _mi_error_message(EFAULT, "Illegal MemAreasInfo, allocated != 0\n");
            return false;
        }
        if ((uintptr_t)nowArea->base % MI_SEGMENT_SIZE != 0) {
            _mi_error_message(EFAULT, "Illegal MemAreasInfo, base address error\n");
            return false;
        }
        if (nowArea->mem_size % MI_SEGMENT_SIZE != 0) {
            _mi_error_message(EFAULT, "Illegal MemAreasInfo, memory size error\n");
            return false;
        }
        if (nowArea->mem_size / MI_SEGMENT_SIZE > FSCP_MEM_BLOCK_MAX) {
            _mi_error_message(EFAULT, "Illegal MemAreasInfo, memory size error\n");
            return false;
        }
    }

    return true;
}

// @brief: Internal function. Convert external memory-partition info into the internal memory-partition data structure
// @param: external safety-partition info array MemAreasInfo, safety-partition count numAreas
// @ret: void
void _divideMemAreasInfo(void* MemAreasInfo, int numAreas) {
    //Initialize
    for (int i = 0; i < FSCP_MEM_AREA_MAX; i++) {
        fscp_segments[i].areaNum = -1;
        fscp_segments[i].blockNum = 0;
    }

    //Set internal structure data
    for (int i = 0; i < numAreas; i++) {
        FSCP_MEM_AREA_INFO* nowArea = (FSCP_MEM_AREA_INFO*)(MemAreasInfo) + i;
        fscp_segments[i].areaNum = i;
        fscp_segments[i].blockNum = nowArea->mem_size / MI_SEGMENT_SIZE;
        for (int j = 0; j < fscp_segments[i].blockNum; j++) {
            fscp_segments[i].memBaseState[j] = false;  //Not yet allocated out
            fscp_segments[i].memBase[j] = (void*)((uintptr_t)(nowArea->base) + j * MI_SEGMENT_SIZE);
        }
    }
}

// @brief: Initialize the functional-safety memory partitions
// @param: external safety-partition info array MemAreasInfo, safety-partition count numAreas, allocation function pointer mimalloc, free function pointer mifree
// @ret: returns 0 if initialization succeeds, otherwise -1
// @note: Initialize this first. Initialize it on the main thread. Do not initialize it from multiple threads
int mi_setupFscpMemAreas(void* MemAreasInfo, int numAreas, COMO_MALLOC mimalloc, FREE_MEM_FUNCTION mifree) {
    pthread_mutex_init(&miOptionAreaLock, NULL);
    mi_option_enable(mi_option_fscp);  //Enable mi_option_fscp: the flag the internal implementation uses to distinguish this path
    if (!_checkMemAreasInfo(MemAreasInfo, numAreas)) {
        mimalloc = NULL;
        mifree = NULL;
        return -1;
    }

    como_MimallocUtils_gFscpMemAreasInfo = (FSCP_MEM_AREA_INFO*)MemAreasInfo;
    como_MimallocUtils_numFscpMemArea = numAreas;

    _divideMemAreasInfo(MemAreasInfo, numAreas);

    for (int i = 0; i < numAreas; i++) {
        mi_option_set(mi_option_fscp_numArea, i);
        // The heap structures obtained here are all memory allocated by the system default allocator
        mi_heap_t* newFscpHeap = mi_heap_fscp_new(i);
        if (NULL == newFscpHeap) {
            return -1;
        }
        heapsFscpMemAreaArray[i] = newFscpHeap;
        fscp_segments[i].heapBelongTo = newFscpHeap;
    }

    mimalloc = mi_area_malloc;
    mifree = mi_area_free;
    if (NULL == mimalloc || NULL == mifree) {
        return -1;
    }

    InitFscpMemAreas = true;
    return 0;
}

// @brief: Allocate memory in a specific memory partition
// @param: partition index iMemArea (starting from 0), requested size (large-object allocation, 2MiB, is not supported yet)
// @ret: returns the address on success, otherwise NULL
// @note: Allocation from multiple threads is intended to be supported (not supported yet; mimalloc may intercept it, and some asserts need to be removed)
void* mi_area_malloc(short iMemArea, size_t size) {
    if (InitFscpMemAreas == false) {
        _mi_error_message(ERANGE, "FSCP not initialized\n");
        return NULL;
    }
    if (iMemArea >= como_MimallocUtils_numFscpMemArea || iMemArea < 0) {
        _mi_error_message(ERANGE, "iMemArea out of range\n");
        return NULL;
    }
    if (size > MI_LARGE_OBJ_SIZE_MAX || 0 == size) {
        _mi_error_message(ERANGE, "size out of range\n");
        return NULL;
    }

    pthread_mutex_lock(&miOptionAreaLock);

    mi_option_set(mi_option_fscp_numArea, iMemArea);
    mi_heap_t* nowHeapArea = heapsFscpMemAreaArray[iMemArea];
    void* ret = mi_heap_malloc(nowHeapArea, size);

    pthread_mutex_unlock(&miOptionAreaLock);
    return ret;
}

void mi_area_free(short iMemArea, const void* ptr) {
    if (iMemArea >= como_MimallocUtils_numFscpMemArea || iMemArea < 0) {
        _mi_error_message(ERANGE, "iMemArea out of range\n");
        return;
    }
    mi_free((void*)ptr);
}

void mi_area_info(short iMemArea) {
    //unsafe now
    if (iMemArea >= como_MimallocUtils_numFscpMemArea || iMemArea < 0) {
        _mi_error_message(ERANGE, "iMemArea out of range\n");
        return;
    }
    mi_areaHeap_stats_print(NULL, heapsFscpMemAreaArray[iMemArea]);
}
