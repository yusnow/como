#=========================================================================
# Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#=========================================================================

set(LIBCORE_COMO_UTIL_SRC_DIR ${LIBCORE_COMO_SRC_DIR}/util)
set(LIBCORE_COMO_UTIL_OBJ_DIR ${LIBCORE_COMO_OBJ_DIR}/util)

add_subdirectory(abstractqueue)
add_subdirectory(arraydeque)
add_subdirectory(arraylist)
add_subdirectory(arrays)
add_subdirectory(base64)
add_subdirectory(bitset)
add_subdirectory(calendar)
add_subdirectory(collections)
add_subdirectory(currency)
add_subdirectory(dataview)
add_subdirectory(date)
add_subdirectory(formatter)
add_subdirectory(gregoriancalendar)
add_subdirectory(hashmap)
add_subdirectory(hashtable)
add_subdirectory(hashset)
add_subdirectory(identityhashmap)
add_subdirectory(japanesecalendar)
add_subdirectory(linkedhashmap)
add_subdirectory(linkedhashset)
add_subdirectory(linkedlist)
add_subdirectory(locale)
add_subdirectory(localebuilder)
add_subdirectory(serviceloader)
add_subdirectory(objects)
add_subdirectory(observable)
add_subdirectory(random)
add_subdirectory(randomaccess)
add_subdirectory(regex)
add_subdirectory(priorityqueue)
add_subdirectory(properties)
add_subdirectory(property)
add_subdirectory(simpleentry)
add_subdirectory(simpleimmutableentry)
add_subdirectory(simpletimezone)
add_subdirectory(stack)
add_subdirectory(stdstring)
add_subdirectory(stdvector)
add_subdirectory(stringjoiner)
add_subdirectory(stringtokenizer)
add_subdirectory(timezone)
add_subdirectory(treeset)
add_subdirectory(treemap)
add_subdirectory(uuid)
add_subdirectory(boxeddatatypeutils)
add_subdirectory(vector)
add_subdirectory(timer)
add_subdirectory(scanner)

add_subdirectory(concurrent)
