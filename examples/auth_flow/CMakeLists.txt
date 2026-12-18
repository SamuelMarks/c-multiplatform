cmake_minimum_required(VERSION 3.15...4.0)
project(c-multiplatform-auth-flow-example C)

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

add_library(auth_flow_core STATIC mock_backend.c views.c i18n_dict.c auth_controller.c)
ui_configure_target(auth_flow_core)
target_include_directories(auth_flow_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(auth_flow_core PUBLIC c-multiplatform-sdk)

ui_add_example(auth_flow_example
    SOURCES main.c
    LIBS auth_flow_core
)

if(UI_BUILD_TESTING OR BUILD_TESTING OR C_MULTIPLATFORM_BUILD_TESTS)
    enable_testing()
    ui_add_example_test(test_auth_flow_mock_backend
        SOURCES tests/test_mock_backend.c
        LIBS auth_flow_core
    )
endif()
