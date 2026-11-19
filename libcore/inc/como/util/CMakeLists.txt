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

add_custom_target(deploy_libcore_util_headers)
add_dependencies(deploy_libcore_util_headers comort)

MKDIR(deploy_libcore_util_headers ${INC_DIR}/como/util)
MKDIR(deploy_libcore_util_headers ${INC_DIR}/como/util/calendar)
MKDIR(deploy_libcore_util_headers ${INC_DIR}/como/util/concurrent/locks)
MKDIR(deploy_libcore_util_headers ${INC_DIR}/como/util/regex)
MKDIR(deploy_libcore_util_headers ${INC_DIR}/como/util/typescript)

COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/AbstractCollection.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/ElementEquals.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/Random.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/AbstractList.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/AbstractMap.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/AbstractSet.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/HashMap.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/IdentityHashMap.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/TimerTask.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/Scanner.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/ResourceBundle.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/Timer.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/LinkedHashMap.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/Arrays.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/ServiceLoader.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/Base64.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/XMLUtils.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/CalendarFactory.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/EmptyArray.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/LocaleFactory.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/TimeZoneFactory.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/BoxedDataTypeUtils.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/Observable.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/Objects.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/Currency.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/UUIDFactory.h ${INC_DIR}/como/util)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/calendar/CalendarSystemFactory.h ${INC_DIR}/como/util/calendar)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/calendar/CalendarUtils.h ${INC_DIR}/como/util/calendar)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/concurrent/locks/LockSupport.h ${INC_DIR}/como/util/concurrent/locks)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/regex/PatternFactory.h ${INC_DIR}/como/util/regex)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/regex/Matcher.h ${INC_DIR}/como/util/regex)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/typescript/COMODataView.h ${INC_DIR}/como/util/typescript)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/typescript/Float16.h ${INC_DIR}/como/util/typescript)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/typescript/Unsigned.h ${INC_DIR}/como/util/typescript)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/typescript/ArrayBuffer.h ${INC_DIR}/como/util/typescript)
COPY(deploy_libcore_util_headers ${LIBCORE_COMO_INC_DIR}/util/typescript/DataView.h ${INC_DIR}/como/util/typescript)
