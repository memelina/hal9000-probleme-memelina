cmake_minimum_required(VERSION 3.28.3 FATAL_ERROR)

set(APP_ZEROPAGE_INCLUDES
    ${PROJECT_SOURCE_DIR}/Shared/common
)

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    set(APP_ZEROPAGE_PDB_FLAG
        $<$<COMPILE_LANGUAGE:C>:/Fd:$<TARGET_FILE_DIR:ZeroPage.exe>/ZeroPage.pdb>
    )
endif()

file(GLOB_RECURSE APP_ZEROPAGE_SOURCES src/*.c src/*.yasm)

add_executable(ZeroPage.exe ${APP_ZEROPAGE_SOURCES})
target_include_directories(ZeroPage.exe PUBLIC $<$<COMPILE_LANGUAGE:C>:${APP_ZEROPAGE_INCLUDES}>)
target_compile_options(ZeroPage.exe PRIVATE ${APP_FLAGS} PRIVATE ${APP_ZEROPAGE_PDB_FLAG})
target_compile_definitions(ZeroPage.exe PRIVATE ${GLOBAL_DEFINES} PRIVATE ${MBCS_DEFINE})
target_link_libraries(ZeroPage.exe PRIVATE UsermodeLibrary CommonLibNoLocks CompilerAbstraction)
target_link_options(ZeroPage.exe PRIVATE ${APP_LINK_FLAGS})

install(TARGETS ZeroPage.exe DESTINATION apps/ZeroPage)
install(FILES $<TARGET_FILE_DIR:ZeroPage.exe>/ZeroPage.pdb DESTINATION apps/ZeroPage OPTIONAL)
