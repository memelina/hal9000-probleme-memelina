cmake_minimum_required(VERSION 3.28.3 FATAL_ERROR)

set(APP_SWAPBASIC_INCLUDES
    ${PROJECT_SOURCE_DIR}/Shared/common
)

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    set(APP_SWAPBASIC_PDB_FLAG
        $<$<COMPILE_LANGUAGE:C>:/Fd:$<TARGET_FILE_DIR:SwapBasic.exe>/SwapBasic.pdb>
    )
endif()

file(GLOB_RECURSE APP_SWAPBASIC_SOURCES src/*.c src/*.yasm)

add_executable(SwapBasic.exe ${APP_SWAPBASIC_SOURCES})
target_include_directories(SwapBasic.exe PUBLIC $<$<COMPILE_LANGUAGE:C>:${APP_SWAPBASIC_INCLUDES}>)
target_compile_options(SwapBasic.exe PRIVATE ${APP_FLAGS} PRIVATE ${APP_SWAPBASIC_PDB_FLAG})
target_compile_definitions(SwapBasic.exe PRIVATE ${GLOBAL_DEFINES} PRIVATE ${MBCS_DEFINE})
target_link_libraries(SwapBasic.exe PRIVATE UsermodeLibrary CommonLibNoLocks CompilerAbstraction)
target_link_options(SwapBasic.exe PRIVATE ${APP_LINK_FLAGS})

install(TARGETS SwapBasic.exe DESTINATION apps/SwapBasic)
install(FILES $<TARGET_FILE_DIR:SwapBasic.exe>/SwapBasic.pdb DESTINATION apps/SwapBasic OPTIONAL)
