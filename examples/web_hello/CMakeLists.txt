cmake_minimum_required(VERSION 3.15...4.0)
project(c-multiplatform-web-hello C)

if(EMSCRIPTEN)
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

    ui_add_example(web_hello SOURCES main.c)

    add_custom_command(TARGET web_hello POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${C_MULTIPLATFORM_SOURCE_DIR}/web/index.html"
            "$<TARGET_FILE_DIR:web_hello>/index.html"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:web_hello>"
            "$<TARGET_FILE_DIR:web_hello>/c-multiplatform-engine.js"
    )
endif()
