cmake_minimum_required(VERSION 3.28.3 FATAL_ERROR)

set(APP_PAGEREPLACEMENT_INCLUDES
    ${PROJECT_SOURCE_DIR}/Shared/common
)

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    set(APP_PAGEREPLACEMENT_PDB_FLAG
        $<$<COMPILE_LANGUAGE:C>:/Fd:$<TARGET_FILE_DIR:PageReplacement.exe>/PageReplacement.pdb>
    )
endif()

file(GLOB_RECURSE APP_PAGEREPLACEMENT_SOURCES src/*.c src/*.yasm)

add_executable(PageReplacement.exe ${APP_PAGEREPLACEMENT_SOURCES})
target_include_directories(PageReplacement.exe PUBLIC $<$<COMPILE_LANGUAGE:C>:${APP_PAGEREPLACEMENT_INCLUDES}>)
target_compile_options(PageReplacement.exe PRIVATE ${APP_FLAGS} PRIVATE ${APP_PAGEREPLACEMENT_PDB_FLAG})
target_compile_definitions(PageReplacement.exe PRIVATE ${GLOBAL_DEFINES} PRIVATE ${MBCS_DEFINE})
target_link_libraries(PageReplacement.exe PRIVATE UsermodeLibrary CommonLibNoLocks CompilerAbstraction)
target_link_options(PageReplacement.exe PRIVATE ${APP_LINK_FLAGS})

install(TARGETS PageReplacement.exe DESTINATION apps/PageReplacement)
install(FILES $<TARGET_FILE_DIR:PageReplacement.exe>/PageReplacement.pdb DESTINATION apps/PageReplacement OPTIONAL)

