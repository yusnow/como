project(CharacterTest CXX)

set(LIBCORE_COMO_CORE_CHARACTER_SRC_DIR ${LIBCORE_COMO_CORE_SRC_DIR}/character)
set(LIBCORE_COMO_CORE_CHARACTER_OBJ_DIR ${LIBCORE_COMO_CORE_OBJ_DIR}/character)

include_directories(
    ./
    ${INC_DIR}
    ${LIBCORE_COMO_CORE_CHARACTER_OBJ_DIR})

set(SOURCES
    main.cpp)

set(GENERATED_SOURCES
    ${LIBCORE_COMO_CORE_CHARACTER_OBJ_DIR}/libcore.cpp)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libcore.so)
IMPORT_GTEST()

add_executable(testCharacter
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testCharacter comort.so libcore.so ${GTEST_LIBS})
add_dependencies(testCharacter libtest)

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-client
        -split
        -d ${LIBCORE_COMO_CORE_CHARACTER_OBJ_DIR}
        -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS
        "${BIN_DIR}/libcore.so"
        "$ENV{CDLC}")

COPY(testCharacter ${LIBCORE_COMO_CORE_CHARACTER_OBJ_DIR}/testCharacter ${BIN_DIR})

install(FILES
    ${LIBCORE_COMO_CORE_CHARACTER_OBJ_DIR}/testCharacter
    DESTINATION ${BIN_DIR}
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
                GROUP_READ GROUP_EXECUTE
                WORLD_READ WORLD_EXECUTE)
