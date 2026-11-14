set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_VERSION 1)

# The compiler. gcc unless $COMO_CC names another one (clang, for the
# cross-check of the same sources against a second front end): the two are
# looked for with the same flags, so a difference between their builds is a
# difference in what the code says, not in how it is built.
if("$ENV{COMO_CC}" STREQUAL "")
    set(CMAKE_C_COMPILER /usr/bin/gcc)
    set(CMAKE_CXX_COMPILER /usr/bin/g++)
else()
    set(CMAKE_C_COMPILER "$ENV{COMO_CC}")
    set(CMAKE_CXX_COMPILER "$ENV{COMO_CXX}")
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE NEVER)

set(CMAKE_SHARED_LIBRARY_PREFIX_CXX "" CACHE STRING "" FORCE)
set(CMAKE_STATIC_LIBRARY_PREFIX_CXX "" CACHE STRING "" FORCE)

if("$ENV{COMO_FUNCTION_SAFETY}" STREQUAL "enable")
    set(FUNCTION_SAFETY_C_FLAGS "-DCOMO_FUNCTION_SAFETY=$ENV{COMO_FUNCTION_SAFETY}")
else()
    set(FUNCTION_SAFETY_C_FLAGS "")
endif()

if("$ENV{ARCH}" MATCHES "(x64)|(aarch64)")
    #! -DARM_FP_SUPPORT, Architecture-related options
    set(COMMON_C_FLAGS_
        "-fPIC -ffunction-sections -fdata-sections ${FUNCTION_SAFETY_C_FLAGS} -DARM_FP_SUPPORT")
elseif("$ENV{ARCH}" MATCHES "(riscv64)")
    set(COMMON_C_FLAGS_
        "-fPIC -ffunction-sections -fdata-sections ${FUNCTION_SAFETY_C_FLAGS}")
elseif("$ENV{ARCH}" MATCHES "(x32)")
    set(COMMON_C_FLAGS_
        "-m32 -fPIC -ffunction-sections -fdata-sections ${FUNCTION_SAFETY_C_FLAGS}")
elseif("$ENV{ARCH}" MATCHES "(aarch32)|(riscv32)")
    set(COMMON_C_FLAGS_
        "-fPIC -ffunction-sections -fdata-sections ${FUNCTION_SAFETY_C_FLAGS}")
else()
    set(COMMON_C_FLAGS_
        "-fPIC -ffunction-sections -fdata-sections ${FUNCTION_SAFETY_C_FLAGS}")
endif()

set(COMMON_CXX_FLAGS
    "${COMMON_C_FLAGS_} -fno-exceptions -fno-rtti -std=gnu++11")

set(COMMON_C_FLAGS
    "${COMMON_C_FLAGS_} -std=gnu11")

set(COMMON_SHARED_LINKER_FLAGS
    "-shared -fPIC ${CMAKE_SHARED_LINKER_FLAGS} -Wl,--gc-sections -Wl,--no-undefined,--no-undefined-version -Wl,--hash-style=gnu")

set(COMMON_EXE_LINKER_FLAGS
    "-Bdynamic -pie ${CMAKE_EXE_LINKER_FLAGS} -Wl,--gc-sections -Wl,-z,nocopyreloc")

# The optimization level. A release build has always really been -O3:
# CMAKE_<LANG>_FLAGS_RELEASE brings an -O3 of its own and a compiler takes the
# last optimization flag it is given, so the -Os that used to stand here was
# never used. The level is named once now, and the flags of the build type keep
# only -DNDEBUG, so what a build was made at is what its flags say.
#
# $COMO_OPT names another level (-O2, -O3, -Os). -O2 and -O3 are where an
# optimizer is allowed to assume what the language leaves undefined, so a build
# at one of them is how a use of undefined behaviour that only shows up once the
# code is optimized gets found. Each level has a directory of its own (see
# build/envsetup.sh).
if("$ENV{COMO_OPT}" STREQUAL "")
    if("$ENV{VERSION}" STREQUAL "rls")
        set(COMO_OPT_FLAG "-O3")
    else()
        set(COMO_OPT_FLAG "-O0")
    endif()
else()
    set(COMO_OPT_FLAG "$ENV{COMO_OPT}")
endif()

set(CMAKE_C_FLAGS_RELEASE "-DNDEBUG" CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS_RELEASE "-DNDEBUG" CACHE STRING "" FORCE)
if("$ENV{VERSION}" STREQUAL "rls")
    set(CMAKE_C_FLAGS
        "${COMMON_C_FLAGS} -fvisibility=hidden ${COMO_OPT_FLAG}" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS
        "${COMMON_CXX_FLAGS} -fvisibility=hidden ${COMO_OPT_FLAG}" CACHE STRING "" FORCE)
    set(CMAKE_SHARED_LINKER_FLAGS
        "${COMMON_SHARED_LINKER_FLAGS} -Wl,--strip-all" CACHE STRING "" FORCE)
    set(CMAKE_EXE_LINKER_FLAGS
        "${COMMON_EXE_LINKER_FLAGS} -Wl,--strip-all" CACHE STRING "" FORCE)
else()
    set(CMAKE_C_FLAGS
        "${COMMON_C_FLAGS} ${COMO_OPT_FLAG} -g -D __DEBUG__" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS
        "${COMMON_CXX_FLAGS} ${COMO_OPT_FLAG} -g -D __DEBUG__" CACHE STRING "" FORCE)
    set(CMAKE_SHARED_LINKER_FLAGS
        "${COMMON_SHARED_LINKER_FLAGS}" CACHE STRING "" FORCE)
    set(CMAKE_EXE_LINKER_FLAGS
        "${COMMON_EXE_LINKER_FLAGS}" CACHE STRING "" FORCE)
endif()

# Sanitizers. $COMO_SANITIZE names the sanitizers to compile in, one of
# "address", "thread" and "undefined", or several of them separated by commas
# ("address,undefined"); anything else, or nothing at all, builds without them.
# Every binary gets them: a library built with them and one built without them
# do not agree about memory.
if("$ENV{COMO_SANITIZE}" MATCHES "address|thread|undefined")
    set(SANITIZER_C_FLAGS
        "-fsanitize=$ENV{COMO_SANITIZE} -fno-omit-frame-pointer -g")
    set(SANITIZER_LINK_FLAGS "-fsanitize=$ENV{COMO_SANITIZE}")

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${SANITIZER_C_FLAGS}" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS
        "${CMAKE_CXX_FLAGS} ${SANITIZER_C_FLAGS}" CACHE STRING "" FORCE)
    set(CMAKE_SHARED_LINKER_FLAGS
        "${CMAKE_SHARED_LINKER_FLAGS} ${SANITIZER_LINK_FLAGS}" CACHE STRING "" FORCE)
    set(CMAKE_EXE_LINKER_FLAGS
        "${CMAKE_EXE_LINKER_FLAGS} ${SANITIZER_LINK_FLAGS}" CACHE STRING "" FORCE)
endif()

# Coverage. $COMO_COVERAGE is anything at all, or nothing, and nothing builds
# without it. Where a line is counted it is counted for every binary: a library
# counted and one not counted do not answer the same question. The counters
# want the code as it was written, so this one is a dbg build.
if(NOT "$ENV{COMO_COVERAGE}" STREQUAL "")
    set(COVERAGE_C_FLAGS "--coverage -g -O0")
    set(COVERAGE_LINK_FLAGS "--coverage")

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${COVERAGE_C_FLAGS}" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS
        "${CMAKE_CXX_FLAGS} ${COVERAGE_C_FLAGS}" CACHE STRING "" FORCE)
    set(CMAKE_SHARED_LINKER_FLAGS
        "${CMAKE_SHARED_LINKER_FLAGS} ${COVERAGE_LINK_FLAGS}" CACHE STRING "" FORCE)
    set(CMAKE_EXE_LINKER_FLAGS
        "${CMAKE_EXE_LINKER_FLAGS} ${COVERAGE_LINK_FLAGS}" CACHE STRING "" FORCE)
endif()
