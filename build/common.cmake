SET(CMAKE_ALLOW_LOOSE_LOOP_CONSTRUCTS ON)

macro(COPY target file dest)
    # A header is put where the compiles of the tree look for it when the tree
    # is configured, as well as after the target is built: with the copy below
    # alone, a build that runs several jobs at a time compiles something that
    # needs the header before the library handing it out has been linked, and
    # then stops on a header it cannot find. A file that is not there yet - one
    # that gets generated while building - is left to the copy below.
    if ("${dest}" MATCHES "^${INC_DIR}")
        file(MAKE_DIRECTORY "${dest}")
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${file}" "${dest}"
            RESULT_VARIABLE fileNotThereYet
            ERROR_QUIET)
    endif()

    add_custom_command(
        TARGET ${target}
        POST_BUILD
        COMMAND
            "${CMAKE_COMMAND}"
            -E copy_if_different ${file} ${dest})
endmacro()

macro(MKDIR target dir)
    add_custom_command(
        TARGET ${target}
        POST_BUILD
        COMMAND
            "${CMAKE_COMMAND}"
            -E make_directory ${dir})
endmacro()

macro(IMPORT_LIBRARY target)
    add_library(${target} UNKNOWN IMPORTED)
    set_property(TARGET ${target} PROPERTY IMPORTED_LOCATION ${BIN_DIR}/${target})
    set_property(TARGET ${target} PROPERTY IMPORTED_SONAME ${target})
endmacro()

macro(IMPORT_ANY_LIBRARY dir target)
    add_library(${target} UNKNOWN IMPORTED)
    set_property(TARGET ${target} PROPERTY IMPORTED_LOCATION ${dir}/${target})
    set_property(TARGET ${target} PROPERTY IMPORTED_SONAME ${target})
endmacro()

macro(IMPORT_GTEST)
    # The two libraries external/googletest builds, named by their targets rather
    # than by the files they end up in: a file named by its place in the build
    # tree is one make has no rule for, so a job scheduled before the library is
    # built stops on "No rule to make target ... lib/gtest.a". Naming the targets
    # lets the build put them in front of whoever links them.
    include_directories(${EXTERNAL_DIR}/googletest/include)
if("$ENV{PLATFORM}" STREQUAL "linux")
    set(GTEST_LIBS gtest gtest_main pthread)
elseif("$ENV{PLATFORM}" STREQUAL "openEuler")
    set(GTEST_LIBS gtest gtest_main pthread)
elseif("$ENV{PLATFORM}" STREQUAL "android")
    set(GTEST_LIBS gtest gtest_main)
endif()
endmacro()

if (NOT CMAKE_BUILD_TYPE)
    message(STATUS "No build type selected (options are: Debug Release), default to Release.")
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type (default Release)" FORCE)
endif()
