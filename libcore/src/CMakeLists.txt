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

set(LIBCORE_SRC_DIR ${LIBCORE_DIR}/src)
set(LIBCORE_OBJ_DIR ${OBJ_DIR}/libcore/src)

add_subdirectory(como)
add_subdirectory(comort)
add_subdirectory(libcore)
add_subdirectory(jing)

include_directories(
    ./
    ../inc
    ../inc/como/core
    ../inc/como/io
    ../inc/como/io/charset
    ../inc/como/math
    ../inc/como/misc
    ../inc/como/net
    ../inc/como/security
    ../inc/como/security/action
    ../inc/como/text
    ../inc/como/util
    ../inc/como/util/calendar
    ../inc/como/util/concurrent
    ../inc/como/util/concurrent/atomic
    ../inc/como/util/concurrent/locks
    ../inc/como/util/regex
    ../inc/como/util/typescript
    ../inc/libcore/icu
    ../inc/libcore/io
    ../inc/libcore/util
    ../inc/jing/system
    ../inc/comort/system
    ${INC_DIR}
    ${LIBCORE_OBJ_DIR})

if("$ENV{COMO_WITH_MATH_BIG_NUMBER}" STREQUAL "bn")
    set(GENERATED_SOURCES_BN
        ${LIBCORE_OBJ_DIR}/_como_math_CBigDecimal.cpp
        ${LIBCORE_OBJ_DIR}/_como_math_CBigInteger.cpp)
else()
    set(GENERATED_SOURCES_BN )
endif()

set(GENERATED_SOURCES
    ${LIBCORE_OBJ_DIR}/_como_core_CArray.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CArrayHolder.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CBoolean.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CByte.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CChar.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CCharacter.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CClass.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CConstructor.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CDouble.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CField.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CFloat.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CInteger.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CLong.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CMath.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CMethod.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CModifier.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CPackage.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CRuntime.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CRuntimePermission.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CShort.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CStackTrace.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CStackTraceElement.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CString.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CStringBuffer.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CStringBuilder.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CSystem.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CThread.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CThreadGroup.cpp
    ${LIBCORE_OBJ_DIR}/_como_core_CThreadLocal.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CBufferedInputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CBufferedReader.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CBufferedOutputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CBufferedWriter.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CByteBufferFactory.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CCharBufferFactory.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CDataInputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CDataOutputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CByteArrayInputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CCharArrayWriter.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CLineNumberReader.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CLineNumberInputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPipedInputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPipedOutputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPipedReader.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPipedWriter.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPushbackReader.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CRandomAccessFile.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CFileReader.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CFileWriter.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CByteArrayOutputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CCharArrayReader.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CDirectByteBuffer.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CFile.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CFileChannel.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CFileDescriptor.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CSocketChannel.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CServerSocketChannel.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CDatagramChannel.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPipe.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CSelector.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CFileInputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CFileOutputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CInputStreamReader.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_COutputStreamWriter.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPrintStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPrintWriter.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CPushbackInputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CStringReader.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CSequenceInputStream.cpp
    ${LIBCORE_OBJ_DIR}/_como_io_CStringWriter.cpp
    ${GENERATED_SOURCES_BN}
    ${LIBCORE_OBJ_DIR}/_como_math_CMathContext.cpp
    ${LIBCORE_OBJ_DIR}/_como_misc_CFDBigInteger.cpp
    ${LIBCORE_OBJ_DIR}/_como_net_CInetAddress.cpp
    ${LIBCORE_OBJ_DIR}/_como_net_CInetSocketAddress.cpp
    ${LIBCORE_OBJ_DIR}/_como_net_CURI.cpp
    ${LIBCORE_OBJ_DIR}/_como_security_CPermissions.cpp
    ${LIBCORE_OBJ_DIR}/_como_security_CSecureRandom.cpp
    ${LIBCORE_OBJ_DIR}/_como_security_action_CGetPropertyAction.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CAttributedCharacterIteratorAttribute.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CAttributedString.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CChoiceFormat.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CDateFormatField.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CDateFormatSymbols.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CDecimalFormat.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CDecimalFormatSymbols.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CFieldPosition.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CMessageFormat.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CParsePosition.cpp
    ${LIBCORE_OBJ_DIR}/_como_text_CSimpleDateFormat.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CArrayDeque.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CArrayList.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CBitSet.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CDate.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CFormatter.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CGregorianCalendar.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CHashMap.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CHashSet.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CHashtable.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CLinkedHashMap.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CLinkedHashSet.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CLinkedList.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CLocale.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CLocaleBuilder.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CObservable.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CPriorityQueue.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CProperties.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CPropertyPermission.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CRandom.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CSimpleEntry.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CSimpleImmutableEntry.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CSimpleTimeZone.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStack.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdString.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVector.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorBoolean.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorByte.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorChar.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorDouble.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorFloat.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorHANDLE.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorInteger.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorInterface.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorLong.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStdVectorShort.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStringJoiner.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CStringTokenizer.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CTreeMap.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CTreeSet.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CUUID.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CVector.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_calendar_CEra.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_calendar_CGregorian.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_calendar_CJulianCalendar.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_calendar_CLocalGregorianCalendar.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CConcurrentLinkedDeque.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CLinkedTransferQueue.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CConcurrentLinkedQueue.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CConcurrentHashMap.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicBoolean.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicInteger.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicLong.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicIntegerArray.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicLongArray.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicReference.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicReferenceArray.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicStampedReference.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CAtomicMarkableReference.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CDoubleAdder.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_atomic_CLongAdder.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CTimeUnit.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CSemaphore.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CPriorityBlockingQueue.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CSynchronousQueue.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CArrayBlockingQueue.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CLinkedBlockingQueue.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CLinkedBlockingDeque.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CPhaser.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CThreadPoolExecutor.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CExecutors.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CAbortPolicy.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CCallerRunsPolicy.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CDiscardPolicy.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CDiscardOldestPolicy.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CCopyOnWriteArrayList.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CCopyOnWriteArraySet.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CConcurrentSkipListMap.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CConcurrentSkipListSet.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CThreadFactory.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_CProperty.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CDelayed.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CFutureTask.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CCountDownLatch.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CCyclicBarrier.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CExchanger.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_CDelayQueue.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_locks_CReentrantLock.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_locks_CReentrantReadWriteLock.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_concurrent_locks_CStampedLock.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_typescript_CArrayBuffer.cpp
    ${LIBCORE_OBJ_DIR}/_como_util_typescript_CDataView.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_icu_CICU.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_icu_CLocaleData.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_icu_CTimeZoneNames.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_io_CBufferIterator.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_io_CIoBridge.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_io_CLibcore.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_io_CMemoryMappedFile.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_io_COs.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_io_CReporter.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_io_CSocketOptions.cpp
    ${LIBCORE_OBJ_DIR}/_libcore_util_CZoneInfoWallTime.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructAddrinfo.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructCapUserData.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructCapUserHeader.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructFlock.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructGroupReq.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructGroupSourceReq.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructIfaddrs.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructLinger.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructPasswd.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructPollfd.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructStat.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructStatVfs.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructTimeval.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructUcred.cpp
    ${LIBCORE_OBJ_DIR}/_jing_system_CStructUtsname.cpp
    ${LIBCORE_OBJ_DIR}/_comort_system_CBlockGuard.cpp
    ${LIBCORE_OBJ_DIR}/_comort_system_CCloseGuard.cpp
    ${LIBCORE_OBJ_DIR}/_comort_system_CPathClassLoader.cpp
    ${LIBCORE_OBJ_DIR}/_comort_system_CSocketTagger.cpp
    ${LIBCORE_OBJ_DIR}/libcorePub.cpp
    ${LIBCORE_OBJ_DIR}/MetadataWrapper.cpp)

add_custom_target(build_libcore
    DEPENDS
        deploy_libcore_headers
        ${GENERATED_SOURCES})

if("$ENV{COMO_WITH_ICU}" STREQUAL "icu")
    set(COMO_WITH_ICU_libcore_icu "libcore_icu")
else()
    set(COMO_WITH_ICU_libcore_icu "")
endif()

set(LIBCORE_LINK_LIBS
    -Wl,--whole-archive
    como_core
    como_io
    como_io_ch
    como_io_charset
    como_math
    como_misc
    como_net
    como_security
    como_text
    como_util
    como_util_calendar
    como_util_concurrent
    como_util_locale
    como_util_regex
    como_util_typescript
    comort_system
    ${COMO_WITH_ICU_libcore_icu}
    libcore_io
    libcore_math
    libcore_util
    jing_system
    -Wl,--no-whole-archive)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcrypto.so)

add_library(libcore
    SHARED
    ${GENERATED_SOURCES})

if("$ENV{COMO_WITH_MATH_BIG_NUMBER}" STREQUAL "bn")
    set(MATH_BIG_NUMBER_LIB
        ${EXTERNAL_DIR}/boringssl/lib/$ENV{ARCH}/libcrypto.so)
else()
    set(MATH_BIG_NUMBER_LIB )
endif()

if($ENV{PLATFORM} STREQUAL "linux")

    #
    # CMake can find ICU header files, but cannot find ICU libraries on openEuler.
    # -------------------------
    find_path(ICU_INCLUDE_DIR unicode/uversion.h
        PATHS /usr/include
    )

    find_library(ICU_UC_LIB icuuc
        PATHS /usr/lib64 /usr/lib /usr/lib64/icu
    )

    find_library(ICU_I18N_LIB icui18n
        PATHS /usr/lib64 /usr/lib /usr/lib64/icu
    )

    find_library(ICU_DATA_LIB icudata
        PATHS /usr/lib64 /usr/lib /usr/lib64/icu
    )

    add_library(ICU::uc UNKNOWN IMPORTED)
    add_library(ICU::i18n UNKNOWN IMPORTED)
    add_library(ICU::data UNKNOWN IMPORTED)

    set_target_properties(ICU::uc PROPERTIES
      IMPORTED_LOCATION "${ICU_UC_LIB}"
      INTERFACE_INCLUDE_DIRECTORIES "${ICU_INCLUDE_DIR}"
    )

    set_target_properties(ICU::i18n PROPERTIES
      IMPORTED_LOCATION "${ICU_I18N_LIB}"
      INTERFACE_INCLUDE_DIRECTORIES "${ICU_INCLUDE_DIR}"
    )

    set_target_properties(ICU::data PROPERTIES
      IMPORTED_LOCATION "${ICU_DATA_LIB}"
      INTERFACE_INCLUDE_DIRECTORIES "${ICU_INCLUDE_DIR}"
    )

    target_link_libraries(libcore
        ICU::uc
        ICU::i18n
        ICU::data
    )
    # -------------------------

    target_link_libraries(libcore
        ${LIBCORE_LINK_LIBS}
        comort.so
        ${MATH_BIG_NUMBER_LIB}
        dl
        pthread
        unwind
        icuuc
        icui18n
    #   ${EXTERNAL_DIR}/fdlibm53/lib/libm.a)
        $ENV{OUT_PATH}/external/fdlibm/libfdlibm.a)
    # fdlibm is named by its place in the build tree rather than by target, so
    # make sees a file it has no rule for; the library that writes it has to
    # be built first, or a build running several jobs at a time stops on
    # "No rule to make target ... libfdlibm.a".
    add_dependencies(libcore deploy_boringssl_libraries fdlibm)
elseif($ENV{PLATFORM} STREQUAL "openEuler")
    target_link_libraries(libcore
        ${LIBCORE_LINK_LIBS}
        comort.so
        ${MATH_BIG_NUMBER_LIB}
        dl
        pthread
        ${EXTERNAL_DIR}/../prebuilt/libunwind/build/src/.libs/libunwind.so
        ${EXTERNAL_DIR}/../prebuilt/icu4c/como_export/lib/libicuuc.so
        ${EXTERNAL_DIR}/../prebuilt/icu4c/como_export/lib/libicui18n.so
    #   ${EXTERNAL_DIR}/fdlibm53/lib/libm.a)
        $ENV{OUT_PATH}/external/fdlibm/libfdlibm.a)
    # fdlibm is named by its place in the build tree rather than by target, so
    # make sees a file it has no rule for; the library that writes it has to
    # be built first, or a build running several jobs at a time stops on
    # "No rule to make target ... libfdlibm.a".
    add_dependencies(libcore deploy_boringssl_libraries fdlibm)
elseif($ENV{PLATFORM} STREQUAL "android")
    target_link_libraries(libcore
        ${LIBCORE_LINK_LIBS}
        comort.so
        m
        dl
        cutils
        crypto
        icuuc
        icui18n
        fdlibm.a)
endif()

# Regenerate the component metadata whenever one of the interface definition
# files changes. Every one of them counts: libcore.cdl includes como/core.cdl,
# como/util.cdl and the rest, and those include the per-type files below them,
# so the glob has to reach all the way down - and CONFIGURE_DEPENDS so that a
# file added to the tree is one of them without somebody reconfiguring first.
file(GLOB_RECURSE LIBCORE_CDL_SOURCES CONFIGURE_DEPENDS "${LIBCORE_DIR}/cdl/*.cdl")

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-component
        -split
        -d ${LIBCORE_OBJ_DIR}
        -i "${LIBCORE_DIR}/cdl/"
        -c "${LIBCORE_DIR}/src/libcore.cdl"
    DEPENDS
        ${LIBCORE_CDL_SOURCES}
        "${LIBCORE_DIR}/src/libcore.cdl"
        "$ENV{CDLC}")

MKDIR(libcore ${INC_DIR}/core)

COPY(libcore ${LIBCORE_OBJ_DIR}/libcore.so ${BIN_DIR})
