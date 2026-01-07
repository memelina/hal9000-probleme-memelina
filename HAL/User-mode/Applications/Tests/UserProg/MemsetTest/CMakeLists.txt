cmake_minimum_required(VERSION 3.28.3 FATAL_ERROR)

set(APP_MEMSETTEST_INCLUDES
    ${PROJECT_SOURCE_DIR}/Shared/common
)

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    set(APP_MEMSETTEST_PDB_FLAG
        $<$<COMPILE_LANGUAGE:C>:/Fd:$<TARGET_FILE_DIR:MemsetTest.exe>/MemsetTest.pdb>
    )
endif()

file(GLOB_RECURSE APP_MEMSETTEST_SOURCES src/*.c src/*.yasm)

add_executable(MemsetTest.exe ${APP_MEMSETTEST_SOURCES})
target_include_directories(MemsetTest.exe PUBLIC $<$<COMPILE_LANGUAGE:C>:${APP_MEMSETTEST_INCLUDES}>)
target_compile_options(MemsetTest.exe PRIVATE ${APP_FLAGS} PRIVATE ${APP_MEMSETTEST_PDB_FLAG})
target_compile_definitions(MemsetTest.exe PRIVATE ${GLOBAL_DEFINES} PRIVATE ${MBCS_DEFINE})
target_link_libraries(MemsetTest.exe PRIVATE UsermodeLibrary CommonLibNoLocks CompilerAbstraction)
target_link_options(MemsetTest.exe PRIVATE ${APP_LINK_FLAGS})
