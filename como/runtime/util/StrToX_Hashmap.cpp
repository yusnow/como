//=========================================================================
// Copyright (C) 2024 The C++ Component Model(COMO) Open Source Project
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

// Ref: https://gitee.com/tjopenlab/scratch/blob/master/misc/hashmap.c
/**
 * about 0x100000001b3:
 * Fowler–Noll–Vo hash function
 * Ref: https://gitee.com/tjopenlab/como-grammar-manual/blob/master/%E5%BC%80%E5%8F%91COMO%E5%8F%82%E8%80%83%E6%96%87%E6%A1%A3/Fowler%E2%80%93Noll%E2%80%93Vo%20hash%20function%20-%20Wikipedia.pdf
 * The FNV_prime is the 64-bit FNV prime value: 1099511628211 (in hex, 0x100000001b3).
 */

// A compact, single function string-to-string hash map
// Ref: https://old.reddit.com/r/C_Programming/comments/18iwhw0
// Ref: https://nullprogram.com/blog/2023/10/05/
// This is free and unencumbered software released into the public domain.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "StrToX_Hashmap.h"

namespace como {

StrToX_Hashmap::StrToX_Hashmap(void *heap, size_t heaplen)
    : mHeap(heap)
    , mHeaplen(heaplen)
{
    hashmap(0, mHeap, (ptrdiff_t*)&mHeaplen);
}

/**
 * vHashmap
 */
char **StrToX_Hashmap::vHashmap(char *key, bool wantToFind)
{
    if (wantToFind) {
        return hashmap(key, mHeap, (ptrdiff_t*)0);
    }

    return hashmap(key, mHeap, (ptrdiff_t*)&mHeaplen);
}

/**
 * vHashmap_stdstring
 */
char **StrToX_Hashmap::vHashmap_stdstring(std::string *key_stdstring,
                                                 char **pvalue, bool wantToFind)
{
    if (wantToFind) {
        return hashmap_stdstring(key_stdstring, mHeap, (ptrdiff_t*)0, pvalue);
    }

    return hashmap_stdstring(key_stdstring, mHeap, (ptrdiff_t*)&mHeaplen, pvalue);
}


// Initialization: Call with null key. A heap can have only one map at a
// time, and all alloctions will come from this heap. The heap must be
// pointer-aligned and have space for at least two pointers.
//
// Upsert: Pass both a key and heaplen. Returns a pointer to the value
// which you can populate. Stores a copy of the key in the map, and
// updates *heaplen on allocation. Returns null for out-of-memory.
//
// Lookup: Pass null for heaplen, which inhibits allocation. Returns
// null if no such entry exists.
//
// Iterate (insertion order): Pass a null key and heaplen==heap to get
// the first key pointer. Use this key with heaplen==heap to retrieve
// the next key. Returns null from the final key. You _must_ use the
// returned key during iteration, not a copy. Iteration has no internal
// state and can occur concurrently. The return value is a key/value
// tuple and the value is at the second index.
//
// Delete: Lookup and set the value to a gravestone of your choice.

/**
 * hashmap
 */
char **StrToX_Hashmap::hashmap(char *key, void *heap, ptrdiff_t *heaplen)
{
    enum { ARY = 2 }; // 1=slowest+small, 2=faster+larger, 3=fastest+large
    typedef struct node node;
    struct node {
        node *child[1 << ARY];
        node *next;
        char *key;
        char *value;
        /**
         * How much of the key is the key. A key made by MakeKey_X holds a '\0'
         * in the middle - the name, then the '\0', then the bytes of a value -
         * and strcmp stops at the first '\0', so two keys of the same name and
         * of different values were the same key as far as it was concerned.
         * What is compared now is this many bytes plus the tail '\0'.
         */
        ptrdiff_t keylen;
    };
    struct tagMap {
        node  *head;
        node **tail;
    } *map = (struct tagMap *)heap;

    if ((nullptr == key) && (heaplen != heap)) {        // init
        *heaplen &= -sizeof(void *);                    // align high end
        map->head = nullptr;
        map->tail = &map->head;
        return nullptr;
    }
    else if ((nullptr == key) && (heaplen == heap)) {   // first key
        //return map->head ? &map->head->key : nullptr;
        if (nullptr != map->head) {
            return &map->head->key;
        }
        return nullptr;
    }
    else if (heaplen == heap) {                         // next key
        node *next = ((node *)(key - sizeof(node)))->next;
        //return next ? &next->key : nullptr;
        if (nullptr != next) {
            return &next->key;
        }
        return nullptr;
    }

    uint64_t hash = 0x100u;
    ptrdiff_t keylen = 0;
    for (;  '\0' != key[keylen];  hash *= 0x100000001b3u) {
        hash ^= (unsigned char)key[keylen];
        keylen++;
    }

    node **n = &(map->head);
    for (;  *n != nullptr;  hash <<= ARY) {
        if (((*n)->keylen == keylen) &&
                                (0 == memcmp(key, (*n)->key, keylen + 1))) {
            return &(*n)->value;
        }
        n = &(*n)->child[hash >> (64 - ARY)];   // 64 = sizeof(hash) * 8
    }
    if (nullptr == heaplen) {
        return nullptr;                         // lookup failed
    }

    // + 1: the tail '\0' of the key, strcmp() above asks the key to have one
    ptrdiff_t total = sizeof(node) + keylen + 1 + (-(keylen + 1) & (sizeof(void *) - 1));
    if (*heaplen - (ptrdiff_t)sizeof(*map) < total) {
        return nullptr;                         // out of memory
    }

    *n = (node *)((char *)heap + (*heaplen -= total));
    memset(*n, '\0', sizeof(node));

    (*n)->key = (char *)*n + sizeof(node);
    (*n)->keylen = keylen;
    memcpy((*n)->key, key, keylen + 1);

    *map->tail = *n;
    map->tail = &(*n)->next;

    return &(*n)->value;
}

/**
 * hashmap_stdstring
 * A key-value hash cache where `key_stdstring` is a composite entity. The
 * lookup operation is performed using its key portion, and if found, its value
 * portion is returned via parameter pvalue.
 *
 * key_stdstring = std::string(key\0value\0)
 */
char **StrToX_Hashmap::hashmap_stdstring(std::string *key_stdstring, void *heap,
                                              ptrdiff_t *heaplen, char **pvalue)
{
    enum { ARY = 2 }; // 1=slowest+small, 2=faster+larger, 3=fastest+large
    typedef struct node node;
    struct node {
        node *child[1 << ARY];
        node *next;
        char *key;
        /**
         * How much of the key is the key. See the same field in hashmap() above
         * for why strcmp cannot tell two of these apart on its own.
         */
        ptrdiff_t keylen;
    };
    struct tagMap {
        node  *head;
        node **tail;
    } *map = (struct tagMap *)heap;

    if ((nullptr == key_stdstring) && (heaplen != heap)) {       // init
        *heaplen &= -sizeof(void *);                             // align high end
        map->head = nullptr;
        map->tail = &map->head;
        return nullptr;
    }
    else if ((nullptr == key_stdstring) && (heaplen == heap)) {  // first key
        //return map->head ? &map->head->key : nullptr;
        if (nullptr != map->head) {
            return &map->head->key;
        }
        return nullptr;
    }
    else if (heaplen == heap) {                                  // next key
        node *next = ((node *)((char *)key_stdstring - sizeof(node)))->next;
        //return next ? &next->key : nullptr;
        if (nullptr != next) {
            return &next->key;
        }
        return nullptr;
    }

    uint64_t hash = 0x100u;
    const char *key = key_stdstring->c_str();
    /**
     * The whole string, and not what stands before its first '\0': a key made
     * by MakeKey_X has one in the middle - the name, then the '\0', then the
     * bytes of a value - and what tells two such keys apart stands behind it.
     */
    ptrdiff_t keylen = (ptrdiff_t)key_stdstring->size();
    for (ptrdiff_t i = 0;  i < keylen;  hash *= 0x100000001b3u) {
        hash ^= (unsigned char)key[i];
        i++;
    }

    node **n = &map->head;
    for (;  *n != nullptr;  hash <<= ARY) {
        /**
         * The same entry is asked for in two ways, and both have to find it.
         *
         * One is the whole composite key - the name, a '\0', then the bytes of
         * a value - which is what was handed in when the entry was made, and
         * what tells two entries of the same name and of different values
         * apart.
         *
         * The other is the name alone, which is what this table is for: a
         * caller that knows what an entry is called and not what stands behind
         * it looks it up by the name (see the note on key_stdstring at the head
         * of this file). The name of a stored key is what stands before its
         * first '\0'. Comparing whole keys only - which is what this did for a
         * while - made such a lookup answer nothing at all, and a caller that
         * puts what it was answered on the spot fell over on the null.
         */
        if ((((*n)->keylen == keylen) &&
                                (0 == memcmp(key, (*n)->key, keylen + 1))) ||
            ((keylen == (ptrdiff_t)strlen((*n)->key)) &&
                                (0 == memcmp(key, (*n)->key, keylen)))) {
            *pvalue = (*n)->key;
            *pvalue += (*n)->keylen + 1;                // +1 for tail '\0'

            return pvalue;
        }
        n = &(*n)->child[hash >> (64 - ARY)];           // 64 = sizeof(hash) * 8
    }
    if (nullptr == heaplen) {
        return nullptr;                                 // lookup failed
    }

    /**
     * + 1: the tail '\0' of the key. The C string half of this file asks for it
     * (and copies it), and so does everything that reads a key afterwards -
     * strcmp() above, and the strlen() that puts the value just past the key.
     * Leaving it out here put the last character of a key whose length is a
     * multiple of sizeof(void *) - those are given no padding - flush against
     * the end of what was asked for, and a node is taken off the high end of
     * the heap, so what the readers went on into was what stands behind the
     * heap.
     */
    ptrdiff_t total = sizeof(node) + keylen + 1 + (-(keylen + 1) & (sizeof(void *) - 1));
    if (*heaplen - (ptrdiff_t)sizeof(*map) < total) {
        return nullptr;                                 // out of memory
    }

    *n = (node *)((char *)heap + (*heaplen -= total));
    memset(*n, '\0', sizeof(node));

    (*n)->key = (char *)*n + sizeof(node);
    (*n)->keylen = keylen;
    memcpy((*n)->key, key, keylen + 1);

    *map->tail = *n;
    map->tail = &(*n)->next;

    *pvalue = (*n)->key;
    *pvalue += keylen + 1;                      // +1 for tail '\0'

    return pvalue;
}

} // namespace como
