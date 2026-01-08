# MutexTest application
# Tests the mutex synchronization syscalls

cmake_minimum_required(VERSION 3.28.3 FATAL_ERROR)

set(APP_MUTEXTEST_INCLUDES
    ${PROJECT_SOURCE_DIR}/Shared/common
)

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    set(APP_MUTEXTEST_PDB_FLAG
        $<$<COMPILE_LANGUAGE:C>:/Fd:$<TARGET_FILE_DIR:MutexTest.exe>/MutexTest.pdb>
    )
endif()

file(GLOB_RECURSE APP_MUTEXTEST_SOURCES src/*.c src/*.yasm)

add_executable(MutexTest.exe ${APP_MUTEXTEST_SOURCES})
target_include_directories(MutexTest.exe PUBLIC $<$<COMPILE_LANGUAGE:C>:${APP_MUTEXTEST_INCLUDES}>)
target_compile_options(MutexTest.exe PRIVATE ${APP_FLAGS} PRIVATE ${APP_MUTEXTEST_PDB_FLAG})
target_compile_definitions(MutexTest.exe PRIVATE ${GLOBAL_DEFINES} PRIVATE ${MBCS_DEFINE})
target_link_libraries(MutexTest.exe PRIVATE UsermodeLibrary CommonLibNoLocks CompilerAbstraction)
target_link_options(MutexTest.exe PRIVATE ${APP_LINK_FLAGS})
