cmake_minimum_required(VERSION 3.28.3 FATAL_ERROR)

set(APP_DISABLESYSCALLSTEST_INCLUDES
    ${PROJECT_SOURCE_DIR}/Shared/common
)

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    set(APP_DISABLESYSCALLSTEST_PDB_FLAG
        $<$<COMPILE_LANGUAGE:C>:/Fd:$<TARGET_FILE_DIR:DisableSyscallsTest.exe>/DisableSyscallsTest.pdb>
    )
endif()

file(GLOB_RECURSE APP_DISABLESYSCALLSTEST_SOURCES src/*.c src/*.yasm)

add_executable(DisableSyscallsTest.exe ${APP_DISABLESYSCALLSTEST_SOURCES})
target_include_directories(DisableSyscallsTest.exe PUBLIC $<$<COMPILE_LANGUAGE:C>:${APP_DISABLESYSCALLSTEST_INCLUDES}>)
target_compile_options(DisableSyscallsTest.exe PRIVATE ${APP_FLAGS} PRIVATE ${APP_DISABLESYSCALLSTEST_PDB_FLAG})
target_compile_definitions(DisableSyscallsTest.exe PRIVATE ${GLOBAL_DEFINES} PRIVATE ${MBCS_DEFINE})
target_link_libraries(DisableSyscallsTest.exe PRIVATE UsermodeLibrary CommonLibNoLocks CompilerAbstraction)
target_link_options(DisableSyscallsTest.exe PRIVATE ${APP_LINK_FLAGS})
