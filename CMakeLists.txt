cmake_minimum_required(VERSION 3.15...4.0)

foreach(_ui_pol CMP0069 CMP0077 CMP0091 CMP0092 CMP0135 CMP0141)
    if(POLICY ${_ui_pol})
        cmake_policy(SET ${_ui_pol} NEW)
    endif()
endforeach()

# Disable vcpkg applocal post-build dependency copying to prevent file-lock race
# conditions across concurrent test executables (MSB3073 / exit code 32).
set(VCPKG_APPLOCAL_DEPS OFF CACHE BOOL "" FORCE)
set(X_VCPKG_APPLOCAL_DEPS_SERIALIZED ON CACHE BOOL "" FORCE)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND DEFINED ENV{VCPKG_ROOT} AND EXISTS "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "Vcpkg toolchain file")
elseif(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND UI_USE_VCPKG AND EXISTS "$ENV{HOME}/repos/vcpkg/scripts/buildsystems/vcpkg.cmake")
    set(CMAKE_TOOLCHAIN_FILE "$ENV{HOME}/repos/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "Vcpkg toolchain file")
endif()

if((CMAKE_SYSTEM_NAME STREQUAL "Windows" OR CMAKE_SYSTEM_NAME STREQUAL "DOS")
   AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "")
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
endif()

if(CMAKE_HOST_UNIX AND (
   (DEFINED CMAKE_C_COMPILER AND CMAKE_C_COMPILER MATCHES "(^|[/\\\\])cl(\\.exe)?$") OR
   (DEFINED CMAKE_CXX_COMPILER AND CMAKE_CXX_COMPILER MATCHES "(^|[/\\\\])cl(\\.exe)?$")))
    # Pre-project() safeguard so CMake compiler identification under Wine avoids mspdbsrv.exe
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "Embedded" CACHE STRING "")
    set(CMAKE_EXE_LINKER_FLAGS_DEBUG "/DEBUG:NONE /INCREMENTAL:NO" CACHE STRING "")
    set(CMAKE_SHARED_LINKER_FLAGS_DEBUG "/DEBUG:NONE /INCREMENTAL:NO" CACHE STRING "")
    set(CMAKE_MODULE_LINKER_FLAGS_DEBUG "/DEBUG:NONE /INCREMENTAL:NO" CACHE STRING "")
    list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES
        CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
        CMAKE_EXE_LINKER_FLAGS_DEBUG
        CMAKE_SHARED_LINKER_FLAGS_DEBUG
        CMAKE_MODULE_LINKER_FLAGS_DEBUG
    )
endif()

project(c-multiplatform-engine C)

set(C_MULTIPLATFORM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
if(DEFINED PROJECT_IS_TOP_LEVEL)
    set(UI_IS_TOP_LEVEL "${PROJECT_IS_TOP_LEVEL}")
elseif(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(UI_IS_TOP_LEVEL TRUE)
else()
    set(UI_IS_TOP_LEVEL FALSE)
endif()

# ==============================================================================
# Build Options & CI Matrix Synchronization
# ==============================================================================
option(C_MULTIPLATFORM_BUILD_EXAMPLES "Build the example catalog and applications" ${UI_IS_TOP_LEVEL})
option(C_MULTIPLATFORM_BUILD_TOOLS "Build screenshot and developer CLI tools" ${UI_IS_TOP_LEVEL})
option(UI_CRT_STATIC "Use Static CRT linkage (/MT, /MTd)" OFF)
option(UI_ENABLE_UNICODE "Enable UNICODE charset" ON)
option(UI_SINGLE_THREADED "Disable Multi-threading" OFF)
option(UI_ENABLE_LTO "Enable Link-Time Optimization" OFF)
option(UI_ENABLE_WAYLAND "Enable Wayland Support on Linux" ON)
option(UI_USE_HARFBUZZ "Enable HarfBuzz integration for complex text shaping" OFF)
option(UI_SHARED_LIB "Build as Shared Library" OFF)
set(UI_MSVC_RUNTIME_CHECKS "OFF" CACHE STRING "Enable MSVC /RTC1, /RTCs, /RTCu (or ON/OFF)")
set_property(CACHE UI_MSVC_RUNTIME_CHECKS PROPERTY STRINGS "OFF" "ON" "RTC1" "RTCs" "RTCu")
option(UI_ENABLE_DESIGN_SYSTEM_M3 "Enable Material Design 3 system" ON)
option(UI_ENABLE_DESIGN_SYSTEM_M3_EXPRESSIVE "Enable Material 3 Expressive system" ON)
option(UI_ENABLE_DESIGN_SYSTEM_M2 "Enable Material Design 2 system" ON)
option(UI_ENABLE_DESIGN_SYSTEM_CUPERTINO "Enable Cupertino (Apple HIG) design system" ON)
option(UI_ENABLE_DESIGN_SYSTEM_FLUENT2 "Enable Microsoft Fluent 2 design system" ON)
option(BUILD_VISUAL_TESTS "Build and run visual fuzzy-match tests" ON)
option(UI_ENABLE_ASAN "Enable AddressSanitizer (ASAN)" OFF)
option(UI_ENABLE_COVERAGE "Enable code coverage instrumentation (GCC/Clang)" OFF)

if(DEFINED BUILD_SHARED_LIBS)
    set(UI_SHARED_LIB ${BUILD_SHARED_LIBS})
else()
    set(BUILD_SHARED_LIBS ${UI_SHARED_LIB})
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "DOS" OR DOS)
    set(UI_SHARED_LIB OFF)
    set(BUILD_SHARED_LIBS OFF)
    set(UI_ENABLE_UNICODE OFF)
    set(UI_SINGLE_THREADED ON)
    set(UI_ENABLE_WAYLAND OFF)
endif()

if(EMSCRIPTEN)
    set(UI_SINGLE_THREADED ON)
endif()

if(DEFINED CDD_CHARSET AND NOT CDD_CHARSET STREQUAL "")
    string(TOUPPER "${CDD_CHARSET}" _ui_cdd_charset)
    if(_ui_cdd_charset STREQUAL "UNICODE")
        set(UI_ENABLE_UNICODE ON)
    elseif(_ui_cdd_charset STREQUAL "ANSI" OR _ui_cdd_charset STREQUAL "MBCS")
        set(UI_ENABLE_UNICODE OFF)
    endif()
endif()

if(DEFINED CDD_THREADING AND NOT CDD_THREADING STREQUAL "" AND NOT EMSCRIPTEN AND NOT (CMAKE_SYSTEM_NAME STREQUAL "DOS" OR DOS))
    string(TOUPPER "${CDD_THREADING}" _ui_cdd_threading)
    if(_ui_cdd_threading MATCHES "^(OFF|FALSE|0|SINGLE|SINGLE-THREADED|SINGLETHREADED)$")
        set(UI_SINGLE_THREADED ON)
    else()
        set(UI_SINGLE_THREADED OFF)
    endif()
endif()

if(CMAKE_INTERPROCEDURAL_OPTIMIZATION)
    set(UI_ENABLE_LTO ON)
endif()

if(DEFINED CDD_CRT_LINKAGE AND NOT CDD_CRT_LINKAGE STREQUAL "")
    string(TOUPPER "${CDD_CRT_LINKAGE}" _ui_cdd_crt)
    if(_ui_cdd_crt STREQUAL "STATIC")
        set(UI_CRT_STATIC ON)
    elseif(_ui_cdd_crt STREQUAL "SHARED")
        set(UI_CRT_STATIC OFF)
    endif()
elseif(DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND NOT CMAKE_MSVC_RUNTIME_LIBRARY STREQUAL "")
    if(CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "DLL")
        set(UI_CRT_STATIC OFF)
    elseif(CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "MultiThreaded")
        set(UI_CRT_STATIC ON)
    endif()
endif()

# Acknowledge auto-derived CI test variables without unused-CLI warnings
foreach(_ui_test_alias
    C_MULTIPLATFORM_BUILD_TESTING C_MULTIPLATFORM_TESTING c_multiplatform_TESTING
    C_MULTIPLATFORM_ENGINE_BUILD_TESTING C_MULTIPLATFORM_ENGINE_TESTING c_multiplatform_engine_TESTING)
    if(DEFINED ${_ui_test_alias})
        set(_ui_unused_test_alias "${${_ui_test_alias}}")
    endif()
endforeach()
unset(_ui_unused_test_alias)

if(UI_IS_TOP_LEVEL)
    include(CTest)
endif()

set(UI_BUILD_TESTING FALSE)
if((UI_IS_TOP_LEVEL AND BUILD_TESTING) OR C_MULTIPLATFORM_BUILD_TESTS)
    set(UI_BUILD_TESTING TRUE)
endif()

# ==============================================================================
# Modular Build Configuration, Platform Backends, Dependencies & Source Lists
# ==============================================================================
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/CompilerFlags.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/PlatformLinkages.cmake")
ui_detect_linux_backends()
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Dependencies.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Sources.cmake")

# ==============================================================================
# SDK Library Suite Definition (Production & OOM Mock-Allocator Test Variants)
# ==============================================================================
set(UI_MOCK_ALLOC_DEFINITIONS
    C_MULTIPLATFORM_MALLOC=ui_mock_malloc
    C_MULTIPLATFORM_FREE=ui_mock_free
    C_MULTIPLATFORM_REALLOC=ui_mock_realloc
    C_MULTIPLATFORM_STRDUP=ui_mock_strdup
    UI_TEST_MOCK_ALLOC=1
)

function(ui_define_sdk_suite suffix lib_type is_mock)
    set(_cdk_tgt "c-multiplatform-cdk${suffix}")
    add_library(${_cdk_tgt} ${lib_type} ${UI_CDK_SOURCES} ${UI_LINUX_GENERATED_SRCS})
    ui_configure_target(${_cdk_tgt})

    target_include_directories(${_cdk_tgt}
        PUBLIC
            "$<BUILD_INTERFACE:${C_MULTIPLATFORM_SOURCE_DIR}/include>"
            "$<INSTALL_INTERFACE:include>"
        PRIVATE
            "${C_MULTIPLATFORM_SOURCE_DIR}/src"
    )
    target_include_directories(${_cdk_tgt} SYSTEM PRIVATE
        "${C_MULTIPLATFORM_SOURCE_DIR}/vendor/stb"
        ${UI_LINUX_SYSTEM_INCLUDES}
    )

    if(UI_SINGLE_THREADED)
        target_compile_definitions(${_cdk_tgt} PUBLIC UI_SINGLE_THREADED)
    endif()
    if(UI_LINUX_COMPILE_DEFS)
        target_compile_definitions(${_cdk_tgt} PUBLIC ${UI_LINUX_COMPILE_DEFS})
    endif()
    if(UI_ENABLE_DESIGN_SYSTEM_M3)
        target_compile_definitions(${_cdk_tgt} PUBLIC UI_HAS_DESIGN_SYSTEM_M3)
    endif()
    if(UI_ENABLE_DESIGN_SYSTEM_M3_EXPRESSIVE)
        target_compile_definitions(${_cdk_tgt} PUBLIC UI_HAS_DESIGN_SYSTEM_M3_EXPRESSIVE)
    endif()
    if(UI_ENABLE_DESIGN_SYSTEM_M2)
        target_compile_definitions(${_cdk_tgt} PUBLIC UI_HAS_DESIGN_SYSTEM_M2)
    endif()
    if(UI_ENABLE_DESIGN_SYSTEM_CUPERTINO)
        target_compile_definitions(${_cdk_tgt} PUBLIC UI_HAS_DESIGN_SYSTEM_CUPERTINO)
    endif()
    if(UI_ENABLE_DESIGN_SYSTEM_FLUENT2)
        target_compile_definitions(${_cdk_tgt} PUBLIC UI_HAS_DESIGN_SYSTEM_FLUENT2)
    endif()
    if(is_mock)
        target_compile_definitions(${_cdk_tgt} PUBLIC ${UI_MOCK_ALLOC_DEFINITIONS})
    endif()
    if(lib_type STREQUAL "SHARED")
        target_compile_definitions(${_cdk_tgt}
            PRIVATE C_MULTIPLATFORM_BUILD_SHARED
            INTERFACE C_MULTIPLATFORM_USE_SHARED
        )
    endif()

    target_link_libraries(${_cdk_tgt}
        PUBLIC cfc::cfc
        PRIVATE
            c89stringutils
            c-orm
            c_cdd
            $<$<TARGET_EXISTS:Threads::Threads>:Threads::Threads>
            $<$<TARGET_EXISTS:harfbuzz>:harfbuzz>
    )
    target_link_platform_libraries(${_cdk_tgt} PUBLIC)

    if(EMSCRIPTEN)
        target_link_options(${_cdk_tgt} PUBLIC
            "SHELL:-s EXPORTED_FUNCTIONS=${UI_WASM_EXPORTED_FUNCS}"
            "SHELL:-s EXPORTED_RUNTIME_METHODS=${UI_WASM_RUNTIME_METHODS}"
        )
    endif()

    foreach(_ds_spec
        "material2:UI_ENABLE_DESIGN_SYSTEM_M2:UI_M2_SOURCES"
        "material3:UI_ENABLE_DESIGN_SYSTEM_M3:UI_M3_SOURCES"
        "cupertino:UI_ENABLE_DESIGN_SYSTEM_CUPERTINO:UI_CUPERTINO_SOURCES"
        "fluent2:UI_ENABLE_DESIGN_SYSTEM_FLUENT2:UI_FLUENT2_SOURCES")
        string(REPLACE ":" ";" _ds_parts "${_ds_spec}")
        list(GET _ds_parts 0 _ds_short)
        list(GET _ds_parts 1 _ds_opt)
        list(GET _ds_parts 2 _ds_srcs)
        set(_ds_tgt "c-multiplatform-${_ds_short}${suffix}")

        if(${_ds_opt})
            add_library(${_ds_tgt} ${lib_type} ${${_ds_srcs}})
            ui_configure_target(${_ds_tgt})
            target_include_directories(${_ds_tgt} PRIVATE "${C_MULTIPLATFORM_SOURCE_DIR}/src")
            target_link_libraries(${_ds_tgt} PUBLIC ${_cdk_tgt})
            if(lib_type STREQUAL "SHARED")
                target_compile_definitions(${_ds_tgt}
                    PRIVATE C_MULTIPLATFORM_BUILD_SHARED
                    INTERFACE C_MULTIPLATFORM_USE_SHARED
                )
            endif()
        else()
            add_library(${_ds_tgt} INTERFACE)
            target_link_libraries(${_ds_tgt} INTERFACE ${_cdk_tgt})
        endif()
    endforeach()

    add_library(c-multiplatform-sdk${suffix} INTERFACE)
    target_link_libraries(c-multiplatform-sdk${suffix} INTERFACE
        ${_cdk_tgt}
        c-multiplatform-material2${suffix}
        c-multiplatform-material3${suffix}
        c-multiplatform-cupertino${suffix}
        c-multiplatform-fluent2${suffix}
    )

    if(suffix STREQUAL "")
        add_library(c-multiplatform::cdk ALIAS c-multiplatform-cdk)
        add_library(c-multiplatform::material2 ALIAS c-multiplatform-material2)
        add_library(c-multiplatform::material3 ALIAS c-multiplatform-material3)
        add_library(c-multiplatform::cupertino ALIAS c-multiplatform-cupertino)
        add_library(c-multiplatform::fluent2 ALIAS c-multiplatform-fluent2)
        add_library(c-multiplatform::sdk ALIAS c-multiplatform-sdk)
    endif()
endfunction()

if(UI_SHARED_LIB)
    set(_UI_PROD_LIB_TYPE SHARED)
else()
    set(_UI_PROD_LIB_TYPE STATIC)
endif()

ui_define_sdk_suite("" "${_UI_PROD_LIB_TYPE}" FALSE)

if(UI_BUILD_TESTING)
    ui_define_sdk_suite("_test" "STATIC" TRUE)
    add_dependencies(c-multiplatform-cdk_test c-multiplatform-cdk)
endif()

# ==============================================================================
# Developer CLI Tools (screenshot_tool, screenshot_material3)
# ==============================================================================
if(C_MULTIPLATFORM_BUILD_TOOLS)
    function(ui_add_tool tool_name)
        cmake_parse_arguments(ARG "" "" "SOURCES;INCLUDES" ${ARGN})
        add_executable(${tool_name} ${ARG_SOURCES})
        ui_configure_target(${tool_name})
        target_include_directories(${tool_name} PRIVATE ${ARG_INCLUDES})
        target_include_directories(${tool_name} SYSTEM PRIVATE "${C_MULTIPLATFORM_SOURCE_DIR}/vendor")
        target_link_libraries(${tool_name} PRIVATE c-multiplatform-sdk)
    endfunction()

    if(UI_ENABLE_DESIGN_SYSTEM_M3 AND UI_ENABLE_DESIGN_SYSTEM_CUPERTINO AND UI_ENABLE_DESIGN_SYSTEM_FLUENT2)
        ui_add_tool(screenshot_tool
            SOURCES
                tools/screenshot_tool/main.c
                tools/screenshot_tool/gif_encoder.c
                tools/screenshot_tool/native_window_capture.c
                tools/screenshot_tool/web_dom_capture.c
                tools/screenshot_tool/scenes_platform_showcase.c
                tools/screenshot_tool/scenes_widget_anim.c
                tools/screenshot_tool/scenes_widget_static.c
                tools/screenshot_tool/scenes_physics_telemetry.c
                tools/screenshot_tool/rasterizer_canvas.c
                tools/screenshot_tool/rasterizer_shapes.c
                tools/screenshot_tool/rasterizer_text.c
                tools/screenshot_tool/rasterizer_io.c
                tools/screenshot_tool/design_system_registry.c
                tools/screenshot_tool/ds_material3.c
                tools/screenshot_tool/ds_cupertino_controls.c
                tools/screenshot_tool/ds_cupertino_surfaces.c
                tools/screenshot_tool/ds_fluent2_controls.c
                tools/screenshot_tool/ds_fluent2_surfaces.c
                tools/screenshot_material3/render_common.c
                tools/screenshot_material3/render_actions_inputs.c
                tools/screenshot_material3/render_surfaces_nav.c
                tools/screenshot_material3/render_data_workspace.c
            INCLUDES
                tools/screenshot_tool
                tools/screenshot_material3
        )
    endif()

    if(UI_ENABLE_DESIGN_SYSTEM_M3)
        ui_add_tool(screenshot_material3
            SOURCES
                tools/screenshot_material3/main.c
                tools/screenshot_tool/rasterizer_canvas.c
                tools/screenshot_tool/rasterizer_shapes.c
                tools/screenshot_tool/rasterizer_text.c
                tools/screenshot_tool/rasterizer_io.c
                tools/screenshot_material3/render_common.c
                tools/screenshot_material3/render_actions_inputs.c
                tools/screenshot_material3/render_surfaces_nav.c
                tools/screenshot_material3/render_data_workspace.c
            INCLUDES
                tools/screenshot_tool
                tools/screenshot_material3
        )
    endif()
endif()

# ==============================================================================
# Examples & Test Suite
# ==============================================================================
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/CMultiplatformExample.cmake")

if(C_MULTIPLATFORM_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(UI_BUILD_TESTING)
    enable_testing()
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Tests.cmake")
endif()
