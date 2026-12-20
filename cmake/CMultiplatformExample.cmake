# cmake/CMultiplatformExample.cmake
# Reusable helper module for building c-multiplatform examples both in-tree and out-of-tree.

include_guard(GLOBAL)

# Bootstrap c-multiplatform if this module was included directly by a standalone example build
if(NOT TARGET c-multiplatform-cdk)
    set(_ui_repo_root "${CMAKE_CURRENT_LIST_DIR}/..")
    set(_ui_sibling_1 "${CMAKE_CURRENT_SOURCE_DIR}/../c-multiplatform")
    set(_ui_sibling_2 "${CMAKE_CURRENT_SOURCE_DIR}/../../c-multiplatform")

    if(EXISTS "${_ui_repo_root}/CMakeLists.txt" AND EXISTS "${_ui_repo_root}/include/ui_engine.h")
        add_subdirectory("${_ui_repo_root}" "${CMAKE_BINARY_DIR}/c-multiplatform-build")
    elseif(EXISTS "${_ui_sibling_1}/CMakeLists.txt" AND EXISTS "${_ui_sibling_1}/include/ui_engine.h")
        add_subdirectory("${_ui_sibling_1}" "${CMAKE_BINARY_DIR}/c-multiplatform-build")
    elseif(EXISTS "${_ui_sibling_2}/CMakeLists.txt" AND EXISTS "${_ui_sibling_2}/include/ui_engine.h")
        add_subdirectory("${_ui_sibling_2}" "${CMAKE_BINARY_DIR}/c-multiplatform-build")
    else()
        include(FetchContent)
        FetchContent_Declare(
            c_multiplatform
            GIT_REPOSITORY https://github.com/SamuelMarks/c-multiplatform.git
            GIT_TAG        master
        )
        FetchContent_MakeAvailable(c_multiplatform)
    endif()
endif()

function(ui_add_example target_name)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS;INCLUDES;COMPILE_DEFINITIONS" ${ARGN})
    if(NOT ARG_SOURCES)
        set(ARG_SOURCES main.c)
    endif()

    add_executable(${target_name} ${ARG_SOURCES})
    ui_configure_target(${target_name})
    target_link_libraries(${target_name} PRIVATE c-multiplatform-sdk ${ARG_LIBS})

    if(ARG_INCLUDES)
        target_include_directories(${target_name} PRIVATE ${ARG_INCLUDES})
    endif()
    if(ARG_COMPILE_DEFINITIONS)
        target_compile_definitions(${target_name} PRIVATE ${ARG_COMPILE_DEFINITIONS})
    endif()
endfunction()

function(ui_add_example_test target_name)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS;INCLUDES;COMPILE_DEFINITIONS" ${ARGN})
    add_executable(${target_name} ${ARG_SOURCES})
    ui_configure_target(${target_name})
    target_link_libraries(${target_name} PRIVATE
        c-multiplatform-sdk
        $<BUILD_INTERFACE:ui_test_flags>
        ${ARG_LIBS}
    )
    if(TARGET greatest::greatest)
        target_link_libraries(${target_name} PRIVATE greatest::greatest)
    elseif(TARGET greatest)
        target_link_libraries(${target_name} PRIVATE greatest)
    endif()
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "DOS")
        target_compile_definitions(${target_name} PRIVATE GREATEST_OOM_TRACK_SLOTS=1024)
    endif()
    if(ARG_INCLUDES)
        target_include_directories(${target_name} PRIVATE ${ARG_INCLUDES})
    endif()
    if(ARG_COMPILE_DEFINITIONS)
        target_compile_definitions(${target_name} PRIVATE ${ARG_COMPILE_DEFINITIONS})
    endif()
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()
