# cmake/PlatformLinkages.cmake
# Target-scoped platform backend discovery, Wayland protocol codegen, and OS library linkages.

include_guard(GLOBAL)

# ==============================================================================
# Linux Display Server Discovery (Wayland / X11) — Zero Global Definitions
# ==============================================================================
function(ui_detect_linux_backends)
    set(_wayland_active FALSE)
    set(_x11_active FALSE)
    set(_gen_srcs "")
    set(_sys_incs "")
    set(_defs "")
    set(_libs "")

    if(UNIX AND NOT APPLE AND NOT CYGWIN AND NOT EMSCRIPTEN AND NOT ANDROID)
        if(UI_ENABLE_WAYLAND)
            find_package(PkgConfig QUIET)
            if(PKG_CONFIG_FOUND)
                pkg_check_modules(WAYLAND QUIET wayland-client wayland-egl egl wayland-cursor xkbcommon)
                find_program(WAYLAND_SCANNER wayland-scanner)
            endif()

            set(_xdg_xml "/usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml")
            if(WAYLAND_FOUND AND WAYLAND_SCANNER AND EXISTS "${_xdg_xml}")
                set(_wayland_active TRUE)
                set(_xdg_hdr_path "${CMAKE_BINARY_DIR}/xdg-shell-client-protocol.h")
                set(_xdg_src_path "${CMAKE_BINARY_DIR}/xdg-shell-protocol.c")
                execute_process(COMMAND "${WAYLAND_SCANNER}" client-header "${_xdg_xml}" "${_xdg_hdr_path}")
                execute_process(COMMAND "${WAYLAND_SCANNER}" private-code "${_xdg_xml}" "${_xdg_src_path}")
                if(EXISTS "${_xdg_hdr_path}")
                    file(READ "${_xdg_hdr_path}" _xdg_hdr)
                    string(REGEX REPLACE ",([ \t\r\n]*})" "\\1" _xdg_hdr "${_xdg_hdr}")
                    file(WRITE "${_xdg_hdr_path}" "${_xdg_hdr}")
                endif()
                list(APPEND _defs "UI_ENABLE_WAYLAND=1" "HAVE_OPENGL")
                list(APPEND _sys_incs "${CMAKE_BINARY_DIR}" ${WAYLAND_INCLUDE_DIRS})
                list(APPEND _gen_srcs "${_xdg_src_path}")
                list(APPEND _libs ${WAYLAND_LIBRARIES} GL)
                set_source_files_properties(
                    "${_xdg_src_path}"
                    "${C_MULTIPLATFORM_SOURCE_DIR}/src/ui_window_backend_linux_wayland.c"
                    PROPERTIES COMPILE_DEFINITIONS "inline=__inline__"
                )
            else()
                message(STATUS "Wayland dependencies not found; falling back to X11")
            endif()
        endif()

        if(NOT _wayland_active)
            find_package(X11 QUIET)
            if(X11_FOUND)
                set(_x11_active TRUE)
                list(APPEND _defs "HAVE_X11" "HAVE_OPENGL")
                list(APPEND _sys_incs ${X11_INCLUDE_DIR})
                list(APPEND _libs GL ${X11_LIBRARIES})
            endif()
        endif()
    endif()

    set(UI_WAYLAND_ACTIVE "${_wayland_active}" CACHE INTERNAL "")
    set(UI_HAVE_X11 "${_x11_active}" CACHE INTERNAL "")
    set(UI_LINUX_GENERATED_SRCS "${_gen_srcs}" CACHE INTERNAL "")
    set(UI_LINUX_SYSTEM_INCLUDES "${_sys_incs}" CACHE INTERNAL "")
    set(UI_LINUX_COMPILE_DEFS "${_defs}" CACHE INTERNAL "")
    set(UI_LINUX_LIBRARIES "${_libs}" CACHE INTERNAL "")
endfunction()

# ==============================================================================
# Target-Scoped OS & Graphics Platform Library Linkage
# ==============================================================================
function(target_link_platform_libraries target_name visibility)
    if(WIN32)
        set(_win_libs ws2_32 user32 gdi32 opengl32 gdiplus ole32)
        if(NOT MSVC OR MSVC_VERSION GREATER_EQUAL 1500)
            list(APPEND _win_libs mfplat mfuuid windowscodecs)
        else()
            # MSVC 2005 (14.00) ships Windows Server 2003 PlatformSDK by default;
            # link Vista+ MediaFoundation / WIC libraries if available in LIB.
            foreach(_opt_win_lib mfplat mfuuid windowscodecs)
                find_library(_UI_WIN32_OPT_${_opt_win_lib} NAMES ${_opt_win_lib})
                if(_UI_WIN32_OPT_${_opt_win_lib})
                    list(APPEND _win_libs "${_UI_WIN32_OPT_${_opt_win_lib}}")
                endif()
            endforeach()
        endif()
        target_link_libraries(${target_name} ${visibility} ${_win_libs})
    elseif(CYGWIN)
        # Do not link ws2_32 on Cygwin so Winsock select() never shadows POSIX select().
        target_link_libraries(${target_name} ${visibility}
            user32 gdi32 opengl32 gdiplus ole32 mfplat mfuuid windowscodecs m
        )
    elseif(APPLE)
        if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
            target_link_libraries(${target_name} ${visibility}
                "-framework UIKit"
                "-framework Foundation"
                "-framework QuartzCore"
                "-framework CoreGraphics"
                "-framework CoreText"
                "-framework AudioToolbox"
                "-framework VideoToolbox"
                "-framework CoreMedia"
                "-framework CoreFoundation"
            )
        else()
            target_link_libraries(${target_name} ${visibility}
                "-framework Cocoa"
                "-framework OpenGL"
                "-framework CoreGraphics"
                "-framework CoreText"
                "-framework AudioToolbox"
                "-framework VideoToolbox"
                "-framework CoreMedia"
                "-framework CoreFoundation"
            )
        endif()
    elseif(EMSCRIPTEN)
        target_link_options(${target_name} ${visibility}
            "-sMIN_WEBGL_VERSION=2"
            "-sMAX_WEBGL_VERSION=2"
        )
    elseif(ANDROID)
        target_link_libraries(${target_name} ${visibility}
            android log EGL GLESv2 OpenSLES m
        )
    elseif(UNIX AND NOT APPLE AND NOT CYGWIN AND NOT EMSCRIPTEN)
        if(DEFINED UI_LINUX_LIBRARIES AND NOT UI_LINUX_LIBRARIES STREQUAL "")
            target_link_libraries(${target_name} ${visibility} ${UI_LINUX_LIBRARIES} m)
        elseif(UI_ENABLE_WAYLAND AND WAYLAND_LIBRARIES)
            target_link_libraries(${target_name} ${visibility} ${WAYLAND_LIBRARIES} GL m)
        elseif(HAVE_X11 AND X11_LIBRARIES)
            target_link_libraries(${target_name} ${visibility} GL ${X11_LIBRARIES} m)
        else()
            target_link_libraries(${target_name} ${visibility} m)
        endif()
    endif()
endfunction()
