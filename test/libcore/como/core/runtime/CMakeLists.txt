project(RuntimeTest CXX)

set(LIBCORE_COMO_CORE_RUNTIME_SRC_DIR ${LIBCORE_COMO_CORE_SRC_DIR}/runtime)
set(LIBCORE_COMO_CORE_RUNTIME_OBJ_DIR ${LIBCORE_COMO_CORE_OBJ_DIR}/runtime)

include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_COMO_CORE_RUNTIME_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_CORE_RUNTIME_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testRuntime
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testRuntime comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testRuntime libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_CORE_RUNTIME_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testRuntime ${LIBCORE_COMO_CORE_RUNTIME_OBJ_DIR}/testRuntime ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_CORE_RUNTIME_OBJ_DIR}/testRuntime
    DESTINATION ${BIN_DIR}
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
                GROUP_READ GROUP_EXECUTE
                WORLD_READ WORLD_EXECUTE)
