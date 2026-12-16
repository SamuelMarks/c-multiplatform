# cmake/CompilerFlags.cmake
# Target-scoped compiler flags, CRT linkage, sanitizers, coverage, and LTO configuration.
# Supports OpenWatcom (MS-DOS I86/I386), MSVC 2005/2022/2026 (native & Wine),
# AppleClang, LLVM Clang (GNU & clang-cl drivers), GCC (Linux/MinGW/Cygwin), and Emscripten.

include_guard(GLOBAL)

set(_UI_IS_DOS FALSE)
if(CMAKE_SYSTEM_NAME STREQUAL "DOS" OR DOS)
    set(_UI_IS_DOS TRUE)
endif()

set(_UI_IS_WATCOM FALSE)
set(_UI_IS_MSVC_FRONTEND FALSE)
set(_UI_IS_GNU_FRONTEND FALSE)
if(CMAKE_C_COMPILER_ID MATCHES "Watcom")
    set(_UI_IS_WATCOM TRUE)
elseif(MSVC AND NOT CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
    set(_UI_IS_MSVC_FRONTEND TRUE)
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang" OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
    set(_UI_IS_GNU_FRONTEND TRUE)
endif()

# ==============================================================================
# Wine-MSVC Cross-Compilation Workaround (macOS / Linux hosts running cl.exe)
# Prevents mspdbsrv.exe hangs (/Zi, /FS, /Fd) and incremental linking deadlocks.
# ==============================================================================
if(MSVC AND CMAKE_HOST_UNIX)
    set(CMAKE_INCLUDE_SYSTEM_FLAG_C "-I")
    foreach(_lnk_var CMAKE_EXE_LINKER_FLAGS_DEBUG CMAKE_SHARED_LINKER_FLAGS_DEBUG CMAKE_MODULE_LINKER_FLAGS_DEBUG)
        if(DEFINED ${_lnk_var})
            string(REGEX REPLACE "/[dD][eE][bB][uU][gG](:[a-zA-Z]+)?" "/DEBUG:NONE" ${_lnk_var} "${${_lnk_var}}")
            string(REGEX REPLACE "/[iI][nN][cC][rR][eE][mM][eE][nN][tT][aA][lL](:[a-zA-Z]+)?" "/INCREMENTAL:NO" ${_lnk_var} "${${_lnk_var}}")
        endif()
    endforeach()
    foreach(_c_var
        CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELWITHDEBINFO
        CMAKE_CXX_FLAGS CMAKE_CXX_FLAGS_DEBUG CMAKE_CXX_FLAGS_RELWITHDEBINFO)
        if(DEFINED ${_c_var})
            string(REGEX REPLACE "/Z[iI]" "/Z7" ${_c_var} "${${_c_var}}")
            string(REGEX REPLACE "/[fF][sS]" "" ${_c_var} "${${_c_var}}")
        endif()
    endforeach()
    foreach(_rule_var CMAKE_C_COMPILE_OBJECT CMAKE_CXX_COMPILE_OBJECT)
        if(DEFINED ${_rule_var})
            string(REGEX REPLACE " */[fF][sS]" "" ${_rule_var} "${${_rule_var}}")
            string(REGEX REPLACE " */Fd<TARGET_COMPILE_PDB>" "" ${_rule_var} "${${_rule_var}}")
        endif()
    endforeach()
    list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES
        CMAKE_EXE_LINKER_FLAGS_DEBUG
        CMAKE_SHARED_LINKER_FLAGS_DEBUG
        CMAKE_MODULE_LINKER_FLAGS_DEBUG
        CMAKE_C_FLAGS_DEBUG
        CMAKE_CXX_FLAGS_DEBUG
        CMAKE_C_FLAGS_RELWITHDEBINFO
        CMAKE_CXX_FLAGS_RELWITHDEBINFO
    )
    if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
        set(TRY_SYS_LIB OFF CACHE BOOL "Disable host system packages under Wine cross-compile" FORCE)
        set(CMAKE_DISABLE_FIND_PACKAGE_SQLite3 ON CACHE BOOL "" FORCE)
        set(CMAKE_DISABLE_FIND_PACKAGE_CURL ON CACHE BOOL "" FORCE)
        set(CMAKE_DISABLE_FIND_PACKAGE_ZLIB ON CACHE BOOL "" FORCE)
        set(CMAKE_DISABLE_FIND_PACKAGE_Brotli ON CACHE BOOL "" FORCE)
    endif()
endif()

# ==============================================================================
# Coverage Flag Isolation
# Capture any incoming global --coverage flags (e.g. from CI matrix) and strip
# them from global CMAKE_*_FLAGS so FetchContent dependencies stay uninstrumented.
# ==============================================================================
if("${CMAKE_C_FLAGS};${CMAKE_C_FLAGS_DEBUG}" MATCHES "(--coverage|-fprofile-arcs|-ftest-coverage)")
    set(UI_ENABLE_COVERAGE ON)
endif()
if(ENABLE_COVERAGE)
    set(UI_ENABLE_COVERAGE ON)
endif()
foreach(_cov_var
    CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
    CMAKE_C_FLAGS_RELWITHDEBINFO CMAKE_C_FLAGS_MINSIZEREL
    CMAKE_EXE_LINKER_FLAGS CMAKE_EXE_LINKER_FLAGS_DEBUG
    CMAKE_SHARED_LINKER_FLAGS CMAKE_SHARED_LINKER_FLAGS_DEBUG)
    if(DEFINED ${_cov_var})
        string(REPLACE "--coverage" "" ${_cov_var} "${${_cov_var}}")
        string(REPLACE "-fprofile-arcs" "" ${_cov_var} "${${_cov_var}}")
        string(REPLACE "-ftest-coverage" "" ${_cov_var} "${${_cov_var}}")
    endif()
endforeach()

# ==============================================================================
# MSVC CRT Linkage & Runtime Checks (MSVC 2005, 2022, 2026)
# ==============================================================================
set(_UI_MSVC_RUNTIME_LIBRARY "")
set(_UI_MSVC_DEBUG_FORMAT "")
set(_UI_RTC_FLAG "")

if(_UI_IS_MSVC_FRONTEND)
    foreach(_flag_var
        CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
        CMAKE_C_FLAGS_MINSIZEREL CMAKE_C_FLAGS_RELWITHDEBINFO
        CMAKE_CXX_FLAGS CMAKE_CXX_FLAGS_DEBUG CMAKE_CXX_FLAGS_RELEASE
        CMAKE_CXX_FLAGS_MINSIZEREL CMAKE_CXX_FLAGS_RELWITHDEBINFO)
        if(DEFINED ${_flag_var})
            string(REGEX REPLACE "[/-]W[0-4]" "" ${_flag_var} "${${_flag_var}}")
            string(REGEX REPLACE "[/-]M[TD]d?" "" ${_flag_var} "${${_flag_var}}")
        endif()
    endforeach()

    if(UI_CRT_STATIC)
        if(DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "^MultiThreaded(Debug)?$")
            set(_UI_MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
        else()
            set(_UI_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        endif()
    else()
        if(DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "^MultiThreaded(Debug)?DLL$")
            set(_UI_MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
        else()
            set(_UI_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
        endif()
    endif()
    set(CMAKE_MSVC_RUNTIME_LIBRARY "${_UI_MSVC_RUNTIME_LIBRARY}")

    if(CMAKE_HOST_UNIX AND POLICY CMP0141)
        if(DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT AND NOT CMAKE_MSVC_DEBUG_INFORMATION_FORMAT STREQUAL "")
            set(_UI_MSVC_DEBUG_FORMAT "${CMAKE_MSVC_DEBUG_INFORMATION_FORMAT}")
        else()
            set(_UI_MSVC_DEBUG_FORMAT "Embedded")
        endif()
    endif()

    set(_ui_effective_rtc "")
    if(DEFINED CDD_MSVC_RTC AND NOT CDD_MSVC_RTC STREQUAL "" AND NOT CDD_MSVC_RTC STREQUAL "OFF")
        set(_ui_effective_rtc "${CDD_MSVC_RTC}")
    elseif(UI_MSVC_RUNTIME_CHECKS AND NOT UI_MSVC_RUNTIME_CHECKS STREQUAL "OFF")
        if(UI_MSVC_RUNTIME_CHECKS STREQUAL "ON" OR UI_MSVC_RUNTIME_CHECKS STREQUAL "TRUE" OR UI_MSVC_RUNTIME_CHECKS STREQUAL "1")
            set(_ui_effective_rtc "RTC1")
        else()
            set(_ui_effective_rtc "${UI_MSVC_RUNTIME_CHECKS}")
        endif()
    endif()

    if(NOT _ui_effective_rtc STREQUAL "")
        string(REGEX REPLACE "^/" "" _ui_rtc_clean "${_ui_effective_rtc}")
        if(_ui_rtc_clean MATCHES "^(1|s|u)$")
            set(_UI_RTC_FLAG "/RTC${_ui_rtc_clean}")
        else()
            set(_UI_RTC_FLAG "/${_ui_rtc_clean}")
        endif()
        foreach(_flag_var
            CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
            CMAKE_C_FLAGS_RELWITHDEBINFO CMAKE_C_FLAGS_MINSIZEREL)
            if(DEFINED ${_flag_var})
                string(REGEX REPLACE "[/-]RTC[1csu]+" "" ${_flag_var} "${${_flag_var}}")
                string(REGEX REPLACE "[/-]O(1|2|x|b1|b2)" "" ${_flag_var} "${${_flag_var}}")
                string(REPLACE "/GL" "" ${_flag_var} "${${_flag_var}}")
            endif()
        endforeach()
    endif()
endif()

# ==============================================================================
# OpenWatcom MS-DOS Debug Linker Hygiene
# ==============================================================================
if(_UI_IS_WATCOM AND _UI_IS_DOS AND UI_IS_TOP_LEVEL)
    foreach(_link_var CMAKE_EXE_LINKER_FLAGS CMAKE_EXE_LINKER_FLAGS_DEBUG CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO)
        if(DEFINED ${_link_var})
            string(REGEX REPLACE "debug all" "" ${_link_var} "${${_link_var}}")
        endif()
    endforeach()
endif()

# ==============================================================================
# Emscripten Executable Suffix & WASM Export Metadata
# ==============================================================================
if(EMSCRIPTEN)
    if(UI_BUILD_TESTING)
        set(CMAKE_EXECUTABLE_SUFFIX ".js")
    else()
        set(CMAKE_EXECUTABLE_SUFFIX ".html")
    endif()
    set(UI_WASM_EXPORTED_FUNCS "_main,_malloc,_free,_ui_engine_tick,_ui_web_bridge_dispatch_event,_ui_web_bridge_dispatch_resize,_ui_web_bridge_dispatch_key")
    set(UI_WASM_RUNTIME_METHODS "ccall,cwrap,UTF8ToString,stringToUTF8,setValue,getValue")
endif()

# ==============================================================================
# Link-Time Optimization (IPO / LTO) Detection
# ==============================================================================
set(_UI_IPO_SUPPORTED FALSE)
if(UI_ENABLE_LTO
   AND _UI_RTC_FLAG STREQUAL ""
   AND NOT _UI_IS_WATCOM
   AND NOT _UI_IS_DOS
   AND NOT (APPLE AND CMAKE_C_COMPILER_ID STREQUAL "GNU"))
    include(CheckIPOSupported)
    check_ipo_supported(RESULT _UI_IPO_SUPPORTED OUTPUT _UI_IPO_ERR)
    if(NOT _UI_IPO_SUPPORTED)
        message(WARNING "IPO/LTO requested but not supported by active toolchain: ${_UI_IPO_ERR}")
    endif()
endif()

# ==============================================================================
# Target-Scoped INTERFACE Flag Libraries
# ==============================================================================
add_library(ui_build_flags INTERFACE)

if(_UI_IS_MSVC_FRONTEND)
    target_compile_options(ui_build_flags INTERFACE "/W4" "/WX" "/Gy")
    if(CMAKE_HOST_UNIX)
        target_compile_options(ui_build_flags INTERFACE "/Z7")
        target_link_options(ui_build_flags INTERFACE "/DEBUG:NONE" "/INCREMENTAL:NO" "/MANIFEST:NO")
    endif()
    if(NOT _UI_RTC_FLAG STREQUAL "")
        target_compile_options(ui_build_flags INTERFACE "/Od" "/Ob0" "${_UI_RTC_FLAG}")
    endif()
    if(UI_ENABLE_ASAN)
        if(NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER_EQUAL 1928)
            target_compile_options(ui_build_flags INTERFACE "/fsanitize=address")
        else()
            message(WARNING "UI_ENABLE_ASAN is not supported on MSVC < 19.28 (MSVC 2005); skipping /fsanitize=address.")
        endif()
    endif()
elseif(_UI_IS_GNU_FRONTEND)
    if(NOT EMSCRIPTEN)
        target_compile_options(ui_build_flags INTERFACE "-ansi")
    endif()
    target_compile_options(ui_build_flags INTERFACE
        "-pedantic"
        "-Wall"
        "-Wextra"
        "-Werror"
        "-Wformat=2"
        "-Wshadow"
        "-Wwrite-strings"
        "-Wstrict-prototypes"
        "-Wmissing-prototypes"
        "-Wold-style-definition"
        "$<$<C_COMPILER_ID:Clang,AppleClang>:-Wredundant-decls>"
        "-Wnested-externs"
        "-Wdeclaration-after-statement"
        "-Wvla"
        "-Winit-self"
        "-Wpointer-arith"
    )
    if(UI_ENABLE_ASAN)
        if(APPLE)
            target_compile_definitions(ui_build_flags INTERFACE _DARWIN_C_SOURCE _POSIX_C_SOURCE=200809L)
        endif()
        target_compile_options(ui_build_flags INTERFACE "-fsanitize=address" "-fno-omit-frame-pointer")
        target_link_options(ui_build_flags INTERFACE "-fsanitize=address")
    endif()
    if(EMSCRIPTEN)
        target_compile_options(ui_build_flags INTERFACE
            "$<$<CONFIG:Debug>:-O0;-gsource-map>"
            "$<$<NOT:$<CONFIG:Debug>>:-O3;-flto>"
        )
        target_link_options(ui_build_flags INTERFACE
            "$<$<CONFIG:Debug>:-O0;-gsource-map;--source-map-base;http://localhost:8080/>"
            "$<$<NOT:$<CONFIG:Debug>>:-O3;-flto>"
            "SHELL:-s STACK_SIZE=1048576"
            "SHELL:-s ALLOW_MEMORY_GROWTH=1"
            "SHELL:-s MAXIMUM_MEMORY=4GB"
            "SHELL:-s ERROR_ON_UNDEFINED_SYMBOLS=0"
        )
        if(NOT UI_SINGLE_THREADED)
            target_compile_options(ui_build_flags INTERFACE "-pthread")
            target_link_options(ui_build_flags INTERFACE "-pthread" "SHELL:-s PTHREAD_POOL_SIZE=16")
        endif()
    endif()
elseif(_UI_IS_WATCOM)
    target_compile_options(ui_build_flags INTERFACE "-w4" "-we" "-d0")
    if(_UI_IS_DOS)
        get_filename_component(_ui_ow_cc_name "${CMAKE_C_COMPILER}" NAME)
        if(_ui_ow_cc_name MATCHES "^wcl(\\.exe)?$")
            if(NOT "${CMAKE_C_FLAGS};${CMAKE_C_FLAGS_INIT}" MATCHES "(^| )-m[smlchf]( |$)")
                target_compile_options(ui_build_flags INTERFACE "-ml" "-zm" "-zc" "-zt=128")
            endif()
            if(NOT "${CMAKE_EXE_LINKER_FLAGS};${CMAKE_EXE_LINKER_FLAGS_INIT}" MATCHES "stack=")
                target_link_options(ui_build_flags INTERFACE "SHELL:option stack=16384")
            endif()
        endif()
    endif()
endif()

if(UI_ENABLE_UNICODE)
    target_compile_definitions(ui_build_flags INTERFACE UNICODE _UNICODE)
elseif(WIN32 OR MSVC)
    target_compile_definitions(ui_build_flags INTERFACE _MBCS)
endif()

if(MINGW)
    target_compile_definitions(ui_build_flags INTERFACE __USE_MINGW_ANSI_STDIO=1)
endif()

if(UI_IS_TOP_LEVEL AND _UI_IS_GNU_FRONTEND AND UI_ENABLE_COVERAGE)
    add_library(ui_coverage_flags INTERFACE)
    target_compile_options(ui_coverage_flags INTERFACE "--coverage")
    target_link_options(ui_coverage_flags INTERFACE "--coverage")
endif()

add_library(ui_test_flags INTERFACE)
if(_UI_IS_MSVC_FRONTEND)
    target_compile_options(ui_test_flags INTERFACE "/UNDEBUG")
elseif(_UI_IS_GNU_FRONTEND)
    target_compile_options(ui_test_flags INTERFACE "-UNDEBUG")
elseif(_UI_IS_WATCOM)
    target_compile_options(ui_test_flags INTERFACE "-uNDEBUG")
endif()

# ==============================================================================
# Helper: Apply standard per-target properties and private build flags
# ==============================================================================
function(ui_configure_target target_name)
    get_target_property(_tgt_type ${target_name} TYPE)
    if(_tgt_type STREQUAL "INTERFACE_LIBRARY")
        return()
    endif()

    if("c_std_90" IN_LIST CMAKE_C_COMPILE_FEATURES AND NOT _UI_IS_WATCOM)
        set_target_properties(${target_name} PROPERTIES
            C_STANDARD 90
            C_STANDARD_REQUIRED ON
        )
        if(EMSCRIPTEN)
            set_property(TARGET ${target_name} PROPERTY C_EXTENSIONS ON)
        else()
            set_property(TARGET ${target_name} PROPERTY C_EXTENSIONS OFF)
        endif()
    endif()

    if(_tgt_type MATCHES "_LIBRARY$" AND NOT WIN32 AND NOT CYGWIN AND NOT _UI_IS_DOS)
        set_property(TARGET ${target_name} PROPERTY POSITION_INDEPENDENT_CODE ON)
    endif()

    if(_UI_IS_MSVC_FRONTEND)
        if(NOT _UI_MSVC_RUNTIME_LIBRARY STREQUAL "")
            set_property(TARGET ${target_name} PROPERTY MSVC_RUNTIME_LIBRARY "${_UI_MSVC_RUNTIME_LIBRARY}")
        endif()
        if(NOT _UI_MSVC_DEBUG_FORMAT STREQUAL "")
            set_property(TARGET ${target_name} PROPERTY MSVC_DEBUG_INFORMATION_FORMAT "${_UI_MSVC_DEBUG_FORMAT}")
        endif()
    endif()

    set_property(TARGET ${target_name} PROPERTY INTERPROCEDURAL_OPTIMIZATION ${_UI_IPO_SUPPORTED})

    if(NOT _tgt_type STREQUAL "OBJECT_LIBRARY")
        set_target_properties(${target_name} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
            ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
        )
    endif()

    if(CMAKE_SYSTEM_NAME STREQUAL "iOS" AND _tgt_type STREQUAL "EXECUTABLE")
        set_target_properties(${target_name} PROPERTIES
            MACOSX_BUNDLE ON
            MACOSX_BUNDLE_INFO_PLIST "${C_MULTIPLATFORM_SOURCE_DIR}/cmake/Info.plist.in"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.example.uiengine.${target_name}"
            XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
        )
    endif()

    target_link_libraries(${target_name} PRIVATE $<BUILD_INTERFACE:ui_build_flags>)
    if(TARGET ui_coverage_flags)
        target_link_libraries(${target_name} PRIVATE $<BUILD_INTERFACE:ui_coverage_flags>)
    endif()
endfunction()
