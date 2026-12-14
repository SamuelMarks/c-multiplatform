cmake_minimum_required(VERSION 3.15...4.0)
project(compose_material_catalog C)

if(NOT COMMAND ui_add_example)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/CMultiplatformExample.cmake")
        include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/CMultiplatformExample.cmake")
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../c-multiplatform/cmake/CMultiplatformExample.cmake")
        include("${CMAKE_CURRENT_SOURCE_DIR}/../c-multiplatform/cmake/CMultiplatformExample.cmake")
    else()
        include(FetchContent)
        FetchContent_Declare(c_multiplatform GIT_REPOSITORY https://github.com/SamuelMarks/c-multiplatform.git GIT_TAG master)
        FetchContent_MakeAvailable(c_multiplatform)
    endif()
endif()

ui_add_example(compose_material_catalog
    SOURCES
        main.c
        ${UI_SAMPLER_SOURCES}
    INCLUDES
        "${C_MULTIPLATFORM_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/../sampler/include"
)
