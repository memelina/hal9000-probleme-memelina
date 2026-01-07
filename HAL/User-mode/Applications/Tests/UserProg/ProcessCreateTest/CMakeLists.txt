cmake_minimum_required(VERSION 3.28.3 FATAL_ERROR)

set(APP_PROCESSCREATTEST_INCLUDES
    ${PROJECT_SOURCE_DIR}/Shared/common
)

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    set(APP_PROCESSCREATTEST_PDB_FLAG
        $<$<COMPILE_LANGUAGE:C>:/Fd:$<TARGET_FILE_DIR:ProcessCreateTest.exe>/ProcessCreateTest.pdb>
    )
endif()

file(GLOB_RECURSE APP_PROCESSCREATTEST_SOURCES src/*.c src/*.yasm)

add_executable(ProcessCreateTest.exe ${APP_PROCESSCREATTEST_SOURCES})
target_include_directories(ProcessCreateTest.exe PUBLIC $<$<COMPILE_LANGUAGE:C>:${APP_PROCESSCREATTEST_INCLUDES}>)
target_compile_options(ProcessCreateTest.exe PRIVATE ${APP_FLAGS} PRIVATE ${APP_PROCESSCREATTEST_PDB_FLAG})
target_compile_definitions(ProcessCreateTest.exe PRIVATE ${GLOBAL_DEFINES} PRIVATE ${MBCS_DEFINE})
target_link_libraries(ProcessCreateTest.exe PRIVATE UsermodeLibrary CommonLibNoLocks CompilerAbstraction)
target_link_options(ProcessCreateTest.exe PRIVATE ${APP_LINK_FLAGS})
