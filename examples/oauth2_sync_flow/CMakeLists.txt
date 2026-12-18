cmake_minimum_required(VERSION 3.15...4.0)
project(c-multiplatform-oauth2-sync-flow-example C)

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

if(NOT TARGET oauth2_sync_flow_example)
    add_library(oauth2_sync_flow_core STATIC
        oauth2_types.c
        offline_store.c
        offline_store_sync.c
        oauth2_client.c
        app_state.c
        ui_dl_list.c
        views.c
        oauth2_controller.c
    )
    ui_configure_target(oauth2_sync_flow_core)
    target_include_directories(oauth2_sync_flow_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(oauth2_sync_flow_core PUBLIC
        c-multiplatform-sdk
        c_cdd
        c-abstract-http
        c-orm
    )

    ui_add_example(oauth2_sync_flow_example
        SOURCES main.c
        LIBS oauth2_sync_flow_core
    )

    if(UI_BUILD_TESTING OR BUILD_TESTING OR C_MULTIPLATFORM_BUILD_TESTS)
        enable_testing()
        foreach(_oauth_test_pair
            "test_oauth2_types:tests/test_oauth2_types.c"
            "test_offline_store:tests/test_offline_store.c"
            "test_oauth2_client:tests/test_oauth2_client.c"
            "test_app_state:tests/test_app_state.c"
            "test_ui_dl_list:tests/test_ui_dl_list.c"
            "test_oauth2_views:tests/test_views.c"
            "test_oauth2_e2e:tests/test_oauth2_e2e.c")
            string(REPLACE ":" ";" _oauth_parts "${_oauth_test_pair}")
            list(GET _oauth_parts 0 _oauth_tgt)
            list(GET _oauth_parts 1 _oauth_src)
            ui_add_example_test(${_oauth_tgt}
                SOURCES ${_oauth_src}
                LIBS oauth2_sync_flow_core
            )
        endforeach()
    endif()
endif()
