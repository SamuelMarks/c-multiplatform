# cmake/Dependencies.cmake
# Centralized FetchContent & system dependency resolution with zero flag/target leakage.
# Looks first in ../${PROJECT_NAME} with fallback to GitHub master.

include_guard(GLOBAL)

set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "Do not update FetchContent dependencies on reconfigure")
include(FetchContent)

if(NOT UI_SINGLE_THREADED AND NOT WIN32 AND NOT EMSCRIPTEN AND NOT _UI_IS_DOS)
    set(THREADS_PREFER_PTHREAD_FLAG ON)
    find_package(Threads REQUIRED)
endif()

# ==============================================================================
# Normalize incoming FETCHCONTENT_SOURCE_DIR_* cache aliases from CI scripts
# ==============================================================================
foreach(_alias_pair
    "C_FS:CFS"
    "C-STR-SPAN:C_STR_SPAN"
    "CDD-C:CDD_C"
    "C_CDD:CDD_C"
    "CDD_C:C_CDD"
    "C_ABSTRACT_HTTP:C-ABSTRACT-HTTP"
    "C_ORM:C-ORM"
    "C-ORM:C_ORM"
    "C_FRONTEND_CORE:C-FRONTEND-CORE")
    string(REPLACE ":" ";" _pair_list "${_alias_pair}")
    list(GET _pair_list 0 _src_key)
    list(GET _pair_list 1 _dst_key)
    if(NOT "${FETCHCONTENT_SOURCE_DIR_${_src_key}}" STREQUAL ""
       AND "${FETCHCONTENT_SOURCE_DIR_${_dst_key}}" STREQUAL "")
        set(FETCHCONTENT_SOURCE_DIR_${_dst_key} "${FETCHCONTENT_SOURCE_DIR_${_src_key}}" CACHE PATH "" FORCE)
    endif()
endforeach()

# Bind local ../parson if present so c-orm subproject avoids network fetches offline
if("${FETCHCONTENT_SOURCE_DIR_PARSON}" STREQUAL ""
   AND EXISTS "${C_MULTIPLATFORM_SOURCE_DIR}/../parson/CMakeLists.txt")
    get_filename_component(_ui_local_parson "${C_MULTIPLATFORM_SOURCE_DIR}/../parson" ABSOLUTE)
    set(FETCHCONTENT_SOURCE_DIR_PARSON "${_ui_local_parson}" CACHE PATH "Local parson" FORCE)
    unset(_ui_local_parson)
endif()

# ==============================================================================
# Propagate build-matrix settings (CRT, Charset, Threading, LTO, RTC) downstream
# ==============================================================================
if(UI_CRT_STATIC)
    set(_ui_crt_str "Static")
    set(_ui_cah_shared_crt OFF)
else()
    set(_ui_crt_str "Shared")
    set(_ui_cah_shared_crt ON)
endif()

foreach(_crt_bool_var
    C_CDD_STATIC_CRT CDD_USE_STATIC_CRT C_ABSTRACT_HTTP_STATIC_CRT
    CFS_MSVC_CRT_STATIC C_ORM_STATIC_CRT GREATEST_USE_STATIC_CRT)
    set(${_crt_bool_var} ${UI_CRT_STATIC} CACHE BOOL "" FORCE)
endforeach()
set(C_ABSTRACT_HTTP_SHARED_CRT ${_ui_cah_shared_crt} CACHE BOOL "" FORCE)

foreach(_crt_str_var
    CFC_CRT_LINKAGE CFS_CRT_LINKAGE C_FS_CRT_LINKAGE C_STR_SPAN_CRT_LINKAGE
    CDD_CRT_LINKAGE C_CDD_CRT_LINKAGE C_ABSTRACT_HTTP_CRT_LINKAGE
    C89STRINGUTILS_CRT_LINKAGE C_ORM_CRT_LINKAGE)
    set(${_crt_str_var} "${_ui_crt_str}" CACHE STRING "" FORCE)
endforeach()

if(UI_ENABLE_UNICODE)
    set(CFC_CHARSET "UNICODE" CACHE STRING "" FORCE)
    set(CFS_CHARSET "Unicode" CACHE STRING "" FORCE)
    set(C_FS_CHARSET "Unicode" CACHE STRING "" FORCE)
    set(C_ORM_CHARSET "UNICODE" CACHE STRING "" FORCE)
    set(C_CDD_CHARSET "Unicode" CACHE STRING "" FORCE)
    set(C_ABSTRACT_HTTP_CHARSET "Unicode" CACHE STRING "" FORCE)
else()
    set(CFC_CHARSET "ANSI" CACHE STRING "" FORCE)
    set(CFS_CHARSET "ANSI" CACHE STRING "" FORCE)
    set(C_FS_CHARSET "ANSI" CACHE STRING "" FORCE)
    set(C_ORM_CHARSET "ANSI" CACHE STRING "" FORCE)
    set(C_CDD_CHARSET "ANSI" CACHE STRING "" FORCE)
    set(C_ABSTRACT_HTTP_CHARSET "ANSI" CACHE STRING "" FORCE)
endif()

if(UI_SINGLE_THREADED)
    set(CDD_THREADING "OFF" CACHE STRING "" FORCE)
    set(CFC_THREADING "Single-threaded" CACHE STRING "" FORCE)
    set(CFS_THREADING "Single-threaded" CACHE STRING "" FORCE)
    set(C_FS_THREADING "Single-threaded" CACHE STRING "" FORCE)
    set(C_CDD_THREADING "Single-threaded" CACHE STRING "" FORCE)
    set(C_ABSTRACT_HTTP_THREADING "Single-threaded" CACHE STRING "" FORCE)
    set(C_ORM_THREADING OFF CACHE BOOL "" FORCE)
else()
    set(CDD_THREADING "ON" CACHE STRING "" FORCE)
    set(CFC_THREADING "Multi-threaded" CACHE STRING "" FORCE)
    set(CFS_THREADING "Multi-threaded" CACHE STRING "" FORCE)
    set(C_FS_THREADING "Multi-threaded" CACHE STRING "" FORCE)
    set(C_CDD_THREADING "Multi-threaded" CACHE STRING "" FORCE)
    set(C_ABSTRACT_HTTP_THREADING "Multi-threaded" CACHE STRING "" FORCE)
    set(C_ORM_THREADING ON CACHE BOOL "" FORCE)
endif()

foreach(_lto_var
    CFC_LTO CFS_LTO C_FS_LTO C_STR_SPAN_LTO
    C89STRINGUTILS_LTO C_CDD_LTO C_ABSTRACT_HTTP_LTO C_ORM_LTO)
    set(${_lto_var} ${UI_ENABLE_LTO} CACHE BOOL "" FORCE)
endforeach()

if(NOT _UI_RTC_FLAG STREQUAL "")
    string(REGEX REPLACE "^/" "" _ui_rtc_name "${_UI_RTC_FLAG}")
    string(REGEX REPLACE "^RTC" "" _ui_rtc_short "${_ui_rtc_name}")
    set(CFC_MSVC_RTC "${_ui_rtc_name}" CACHE STRING "" FORCE)
    set(CFS_MSVC_RTC "${_ui_rtc_name}" CACHE STRING "" FORCE)
    set(C_FS_MSVC_RTC "${_ui_rtc_name}" CACHE STRING "" FORCE)
    set(C_STR_SPAN_MSVC_RTC "${_ui_rtc_name}" CACHE STRING "" FORCE)
    set(C89STRINGUTILS_MSVC_RTC "${_ui_rtc_name}" CACHE STRING "" FORCE)
    set(C_CDD_MSVC_RTC "${_ui_rtc_name}" CACHE STRING "" FORCE)
    set(C_ABSTRACT_HTTP_MSVC_RTC "${_ui_rtc_name}" CACHE STRING "" FORCE)
    set(C_ORM_MSVC_RTC "${_ui_rtc_short}" CACHE STRING "" FORCE)
    unset(_ui_rtc_name)
    unset(_ui_rtc_short)
else()
    foreach(_rtc_var
        CFC_MSVC_RTC CFS_MSVC_RTC C_FS_MSVC_RTC C_STR_SPAN_MSVC_RTC
        C89STRINGUTILS_MSVC_RTC C_CDD_MSVC_RTC
        C_ABSTRACT_HTTP_MSVC_RTC C_ORM_MSVC_RTC)
        set(${_rtc_var} "OFF" CACHE STRING "" FORCE)
    endforeach()
endif()

# ==============================================================================
# Fetch Dependencies (Local ../${PROJECT_NAME} first, fallback to GitHub master)
# ==============================================================================
option(UI_FORCE_GITHUB_DEPS "Ignore local ../${PROJECT_NAME} directories and fetch from GitHub master" OFF)
mark_as_advanced(UI_FORCE_GITHUB_DEPS)

if(UI_FORCE_GITHUB_DEPS)
    foreach(_fc_clear_var
        FETCHCONTENT_SOURCE_DIR_CFS
        FETCHCONTENT_SOURCE_DIR_C_FS
        FETCHCONTENT_SOURCE_DIR_C-STR-SPAN
        FETCHCONTENT_SOURCE_DIR_C_STR_SPAN
        FETCHCONTENT_SOURCE_DIR_PARSON
        FETCHCONTENT_SOURCE_DIR_C89STRINGUTILS
        FETCHCONTENT_SOURCE_DIR_CDD-C
        FETCHCONTENT_SOURCE_DIR_CDD_C
        FETCHCONTENT_SOURCE_DIR_C_CDD
        FETCHCONTENT_SOURCE_DIR_C-ABSTRACT-HTTP
        FETCHCONTENT_SOURCE_DIR_C_ABSTRACT_HTTP
        FETCHCONTENT_SOURCE_DIR_C-ORM
        FETCHCONTENT_SOURCE_DIR_C_ORM
        FETCHCONTENT_SOURCE_DIR_C-FRONTEND-CORE
        FETCHCONTENT_SOURCE_DIR_C_FRONTEND_CORE
        FETCHCONTENT_SOURCE_DIR_GREATEST)
        unset(${_fc_clear_var})
        unset(${_fc_clear_var} CACHE)
    endforeach()
endif()

macro(ui_fetch_dependency fc_name project_dir gh_repo target_name)
    if(NOT TARGET "${target_name}")
        string(TOUPPER "${fc_name}" _ui_fc_upper)
        get_filename_component(_ui_local_dir "${C_MULTIPLATFORM_SOURCE_DIR}/../${project_dir}" ABSOLUTE)
        set(_ui_use_local FALSE)
        if(NOT UI_FORCE_GITHUB_DEPS AND "${FETCHCONTENT_SOURCE_DIR_${_ui_fc_upper}}" STREQUAL "")
            if(EXISTS "${_ui_local_dir}/CMakeLists.txt")
                set(_ui_use_local TRUE)
                if("${project_dir}" STREQUAL "cdd-c")
                    file(READ "${_ui_local_dir}/CMakeLists.txt" _ui_cand_cmake)
                    if(NOT _ui_cand_cmake MATCHES "c_cdd")
                        set(_ui_use_local FALSE)
                    endif()
                    unset(_ui_cand_cmake)
                endif()
            elseif(NOT "${project_dir}" STREQUAL "cdd-c" AND EXISTS "${_ui_local_dir}/include")
                set(_ui_use_local TRUE)
            endif()
        endif()

        set(BUILD_TESTING_${fc_name} OFF CACHE BOOL "" FORCE)
        if(_ui_use_local)
            FetchContent_Declare(
                ${fc_name}
                SOURCE_DIR "${_ui_local_dir}"
            )
        else()
            FetchContent_Declare(
                ${fc_name}
                GIT_REPOSITORY "https://github.com/${gh_repo}.git"
                GIT_TAG        "master"
            )
        endif()
        FetchContent_MakeAvailable(${fc_name})
        unset(_ui_fc_upper)
        unset(_ui_local_dir)
        unset(_ui_use_local)
    endif()
endmacro()

set(_UI_SAVED_BUILD_TESTING "${BUILD_TESTING}")
set(_UI_SAVED_BUILD_SHARED_LIBS "${BUILD_SHARED_LIBS}")
set(_UI_SAVED_IPO "${CMAKE_INTERPROCEDURAL_OPTIMIZATION}")
set(_UI_SAVED_PIC "${CMAKE_POSITION_INDEPENDENT_CODE}")
if(_UI_IS_MSVC_FRONTEND AND NOT _UI_RTC_FLAG STREQUAL "")
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION FALSE)
endif()

foreach(_sub_off_opt
    BUILD_TESTING BUILD_TESTS BUILD_EXAMPLES
    C89STRINGUTILS_BUILD_TESTING C89STRINGUTILS_INSTALL
    C_CDD_BUILD_TESTS C_CDD_BUILD_TESTING C_CDD_INSTALL
    C_ABSTRACT_HTTP_BUILD_TESTING C_ABSTRACT_HTTP_INSTALL
    C_ORM_TESTING C_ORM_BUILD_TESTING C_ORM_BUILD_TESTS C_ORM_ENABLE_TEST_ALLOCATOR
    C_ORM_BUILD_EXAMPLES C_ORM_BUILD_CLI C_ORM_INSTALL
    CFC_INSTALL C_FRONTEND_CORE_BUILD_TESTING
    GREATEST_BUILD_TESTING)
    set(${_sub_off_opt} OFF CACHE BOOL "" FORCE)
endforeach()

if(UI_USE_HARFBUZZ AND NOT TARGET harfbuzz)
    set(HB_HAVE_FREETYPE OFF CACHE BOOL "Disable FreeType dependency in HarfBuzz" FORCE)
    set(HB_BUILD_TESTS OFF CACHE BOOL "Disable HarfBuzz tests" FORCE)
    set(HB_BUILD_SUBDIR_ALREADY_CONFIGURED ON)
    FetchContent_Declare(
        harfbuzz
        GIT_REPOSITORY https://github.com/harfbuzz/harfbuzz.git
        GIT_TAG        8.3.0
    )
    FetchContent_MakeAvailable(harfbuzz)
endif()

set(BUILD_SHARED_LIBS OFF)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
if(NOT WIN32 AND NOT CYGWIN AND NOT MINGW AND NOT _UI_IS_WATCOM AND NOT _UI_IS_DOS)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

# Only depend on the libraries actually used by c-multiplatform:
# - c89stringutils: used directly by ui_coercion_utils.c, ui_runtime_builder.c, ui_runtime_eject.c
# - cdd-c: used directly by ui_runtime_schema.c and examples/oauth2_sync_flow
# - c-abstract-http: used directly by examples/oauth2_sync_flow and its integration tests
# - c-orm: used directly by ui_form_group, form/datasource tests, and examples/oauth2_sync_flow
# - c-frontend-core: used directly across CDK public headers and implementations
ui_fetch_dependency(c89stringutils c89stringutils offscale/c89stringutils c89stringutils)
ui_fetch_dependency(cdd_c cdd-c SamuelMarks/cdd-c c_cdd)
if(C_MULTIPLATFORM_BUILD_EXAMPLES OR UI_BUILD_TESTING)
    ui_fetch_dependency(c-abstract-http c-abstract-http SamuelMarks/c-abstract-http c-abstract-http)
endif()
ui_fetch_dependency(c-orm c-orm SamuelMarks/c-orm c-orm)

set(CMAKE_POSITION_INDEPENDENT_CODE "${_UI_SAVED_PIC}")
set(BUILD_SHARED_LIBS "${_UI_SAVED_BUILD_SHARED_LIBS}")
set(BUILD_SHARED_LIBS "${_UI_SAVED_BUILD_SHARED_LIBS}" CACHE BOOL "" FORCE)

ui_fetch_dependency(c-frontend-core c-frontend-core SamuelMarks/c-frontend-core c-frontend-core)

if(UI_BUILD_TESTING AND NOT TARGET greatest)
    get_filename_component(_ui_local_greatest "${C_MULTIPLATFORM_SOURCE_DIR}/../greatest" ABSOLUTE)
    if("${FETCHCONTENT_SOURCE_DIR_GREATEST}" STREQUAL "${_ui_local_greatest}")
        unset(FETCHCONTENT_SOURCE_DIR_GREATEST)
        unset(FETCHCONTENT_SOURCE_DIR_GREATEST CACHE)
    endif()
    if(NOT EXISTS "${CMAKE_BINARY_DIR}/_deps/greatest-src/greatest.h")
        file(REMOVE_RECURSE
            "${CMAKE_BINARY_DIR}/_deps/greatest-src"
            "${CMAKE_BINARY_DIR}/_deps/greatest-tmp"
            "${CMAKE_BINARY_DIR}/_deps/greatest-subbuild"
            "${CMAKE_BINARY_DIR}/_deps/greatest-build"
            "${CMAKE_BINARY_DIR}/CMakeFiles/fc-stamp/greatest"
            "${CMAKE_BINARY_DIR}/CMakeFiles/fc-tmp/greatest"
        )
        unset(greatest_SOURCE_DIR CACHE)
        unset(greatest_BINARY_DIR CACHE)
    elseif(EXISTS "${_ui_local_greatest}/.git" AND
           EXISTS "${CMAKE_BINARY_DIR}/_deps/greatest-src/.git" AND
           EXISTS "${CMAKE_BINARY_DIR}/CMakeFiles/fc-stamp/greatest/update.stamp")
        find_package(Git QUIET)
        if(GIT_FOUND)
            execute_process(
                COMMAND "${GIT_EXECUTABLE}" -C "${_ui_local_greatest}" rev-parse refs/remotes/origin/master
                RESULT_VARIABLE _ui_gr_rem_rc
                OUTPUT_VARIABLE _ui_gr_rem_sha
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )
            execute_process(
                COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_BINARY_DIR}/_deps/greatest-src" rev-parse HEAD
                RESULT_VARIABLE _ui_gr_loc_rc
                OUTPUT_VARIABLE _ui_gr_loc_sha
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )
            if(_ui_gr_rem_rc EQUAL 0 AND _ui_gr_loc_rc EQUAL 0 AND
               NOT "${_ui_gr_rem_sha}" STREQUAL "" AND
               NOT "${_ui_gr_rem_sha}" STREQUAL "${_ui_gr_loc_sha}")
                file(REMOVE "${CMAKE_BINARY_DIR}/CMakeFiles/fc-stamp/greatest/update.stamp")
            endif()
            unset(_ui_gr_rem_rc)
            unset(_ui_gr_rem_sha)
            unset(_ui_gr_loc_rc)
            unset(_ui_gr_loc_sha)
        endif()
    endif()
    unset(_ui_local_greatest)
    set(_ui_saved_fc_disc "${FETCHCONTENT_UPDATES_DISCONNECTED}")
    set(FETCHCONTENT_UPDATES_DISCONNECTED OFF)
    set(FETCHCONTENT_UPDATES_DISCONNECTED_GREATEST OFF CACHE BOOL "" FORCE)
    set(BUILD_TESTING_greatest OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        greatest
        GIT_REPOSITORY "https://github.com/SamuelMarks/greatest.git"
        GIT_TAG        "master"
    )
    FetchContent_MakeAvailable(greatest)
    set(FETCHCONTENT_UPDATES_DISCONNECTED "${_ui_saved_fc_disc}")
    unset(_ui_saved_fc_disc)
endif()

# Restore top-level settings after subprojects finish configuring
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION "${_UI_SAVED_IPO}")
set(BUILD_SHARED_LIBS "${_UI_SAVED_BUILD_SHARED_LIBS}")
set(BUILD_SHARED_LIBS "${_UI_SAVED_BUILD_SHARED_LIBS}" CACHE BOOL "" FORCE)
set(BUILD_TESTING "${_UI_SAVED_BUILD_TESTING}" CACHE BOOL "Enable testing for main project" FORCE)
if(_UI_IS_MSVC_FRONTEND AND NOT _UI_MSVC_RUNTIME_LIBRARY STREQUAL "")
    set(CMAKE_MSVC_RUNTIME_LIBRARY "${_UI_MSVC_RUNTIME_LIBRARY}")
endif()

# ==============================================================================
# Post-FetchContent Dependency Target Hygiene
# ==============================================================================
if(TARGET c-frontend-core AND DEFINED c-frontend-core_SOURCE_DIR)
    target_include_directories(c-frontend-core PUBLIC
        "$<BUILD_INTERFACE:${c-frontend-core_SOURCE_DIR}/include>"
    )
endif()

function(ui_strip_werror_flags target_name prop_name)
    if(NOT TARGET "${target_name}")
        return()
    endif()
    get_target_property(_opts "${target_name}" "${prop_name}")
    if(NOT _opts)
        return()
    endif()
    set(_rm_tokens -Werror /WX -WX ${ARGN})
    list(REMOVE_ITEM _opts ${_rm_tokens})
    foreach(_tok IN LISTS _rm_tokens)
        string(REPLACE "+" "\\+" _tok_re "${_tok}")
        string(REGEX REPLACE "\\$<\\$<BOOL:(TRUE|FALSE)>:${_tok_re}>" "" _opts "${_opts}")
        string(REGEX REPLACE "(:|;)${_tok_re}(;|>)" "\\1\\2" _opts "${_opts}")
        string(REGEX REPLACE "(:|;)${_tok_re}(;|>)" "\\1\\2" _opts "${_opts}")
    endforeach()
    string(REGEX REPLACE ":;" ":" _opts "${_opts}")
    string(REGEX REPLACE ";>" ">" _opts "${_opts}")
    string(REGEX REPLACE ";+" ";" _opts "${_opts}")
    set_property(TARGET "${target_name}" PROPERTY "${prop_name}" "${_opts}")
endfunction()

foreach(_sub_exe cdd-c cdd-c-transform c_orm_standalone_fixtures c_orm_legacy_cdd_db c-orm-cli)
    if(TARGET ${_sub_exe})
        set_target_properties(${_sub_exe} PROPERTIES EXCLUDE_FROM_ALL TRUE)
    endif()
endforeach()

foreach(_dep_tgt
    cfs
    c_str_span
    parson
    c89stringutils
    c_cdd
    c-abstract-http
    c-orm
    c-orm-async
    c-frontend-core
    greatest
    sqlite3
    libcurl)
    if(TARGET ${_dep_tgt})
        get_target_property(_is_alias ${_dep_tgt} ALIASED_TARGET)
        if(NOT _is_alias)
            set_property(TARGET ${_dep_tgt} PROPERTY INTERFACE_COMPILE_OPTIONS "")
            set_property(TARGET ${_dep_tgt} PROPERTY INTERFACE_LINK_OPTIONS "")

            get_target_property(_iface_libs ${_dep_tgt} INTERFACE_LINK_LIBRARIES)
            if(_iface_libs)
                list(FILTER _iface_libs EXCLUDE REGEX "_(compiler|internal|build|lib)_flags$")
                set_property(TARGET ${_dep_tgt} PROPERTY INTERFACE_LINK_LIBRARIES "${_iface_libs}")
            endif()

            if(NOT _dep_tgt STREQUAL "c-frontend-core")
                get_target_property(_dep_incs ${_dep_tgt} INTERFACE_INCLUDE_DIRECTORIES)
                if(_dep_incs)
                    set_target_properties(${_dep_tgt} PROPERTIES
                        INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_dep_incs}"
                    )
                endif()
            endif()

            get_target_property(_dep_type ${_dep_tgt} TYPE)
            get_target_property(_dep_imp ${_dep_tgt} IMPORTED)
            if(NOT _dep_imp AND NOT _dep_type STREQUAL "INTERFACE_LIBRARY")
                ui_strip_werror_flags(${_dep_tgt} COMPILE_OPTIONS)
                if(WIN32)
                    set_target_properties(${_dep_tgt} PROPERTIES
                        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
                        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
                        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
                    )
                endif()
                if(_UI_IS_MSVC_FRONTEND AND NOT _UI_MSVC_RUNTIME_LIBRARY STREQUAL "")
                    set_property(TARGET ${_dep_tgt} PROPERTY MSVC_RUNTIME_LIBRARY "${_UI_MSVC_RUNTIME_LIBRARY}")
                endif()
            endif()
        endif()
    endif()
endforeach()

foreach(_flag_tgt
    cfs_build_flags
    c_str_span_compiler_flags
    c89stringutils_compiler_flags
    c_cdd_internal_flags
    c_cdd_compiler_flags
    cdd_c_compiler_flags
    cah_build_flags
    cah_lib_flags
    c_orm_build_flags
    c_orm_compiler_flags
    cfc_build_flags)
    ui_strip_werror_flags(${_flag_tgt} INTERFACE_COMPILE_OPTIONS -Wcast-qual)
endforeach()

if(APPLE AND CMAKE_C_COMPILER_ID STREQUAL "GNU" AND TARGET c-abstract-http)
    set_target_properties(c-abstract-http PROPERTIES C_EXTENSIONS ON)
endif()

# Acknowledge optional CI cross-project cache variables to prevent unused-CLI warnings
foreach(_ui_ci_var
    CDD_DEPS
    CMAKE_CXX_COMPILER
    FETCHCONTENT_SOURCE_DIR_CFS
    FETCHCONTENT_SOURCE_DIR_C_FS
    FETCHCONTENT_SOURCE_DIR_C-STR-SPAN
    FETCHCONTENT_SOURCE_DIR_C_STR_SPAN
    FETCHCONTENT_SOURCE_DIR_PARSON
    FETCHCONTENT_SOURCE_DIR_AUTO_WIN_MSVC
    FETCHCONTENT_SOURCE_DIR_AUTO-WIN-MSVC)
    if(DEFINED ${_ui_ci_var})
        set(_ui_ci_unused "${${_ui_ci_var}}")
    endif()
endforeach()
unset(_ui_ci_unused)
