cmake_minimum_required(VERSION 3.28.3 FATAL_ERROR)

set(APP_GLOBALVARIABLETEST_INCLUDES
    ${PROJECT_SOURCE_DIR}/Shared/common
)

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    set(APP_GLOBALVARIABLETEST_PDB_FLAG
        $<$<COMPILE_LANGUAGE:C>:/Fd:$<TARGET_FILE_DIR:GlobalVariableTest.exe>/GlobalVariableTest.pdb>
    )
endif()

file(GLOB_RECURSE APP_GLOBALVARIABLETEST_SOURCES src/*.c src/*.yasm)

add_executable(GlobalVariableTest.exe ${APP_GLOBALVARIABLETEST_SOURCES})
target_include_directories(GlobalVariableTest.exe PUBLIC $<$<COMPILE_LANGUAGE:C>:${APP_GLOBALVARIABLETEST_INCLUDES}>)
target_compile_options(GlobalVariableTest.exe PRIVATE ${APP_FLAGS} PRIVATE ${APP_GLOBALVARIABLETEST_PDB_FLAG})
target_compile_definitions(GlobalVariableTest.exe PRIVATE ${GLOBAL_DEFINES} PRIVATE ${MBCS_DEFINE})
target_link_libraries(GlobalVariableTest.exe PRIVATE UsermodeLibrary CommonLibNoLocks CompilerAbstraction)
target_link_options(GlobalVariableTest.exe PRIVATE ${APP_LINK_FLAGS})
