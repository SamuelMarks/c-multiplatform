# cmake/Tests.cmake
# Declarative, DRY test target registration for c-multiplatform.

include_guard(GLOBAL)

add_library(ui_test_mock_mem OBJECT
    "${C_MULTIPLATFORM_SOURCE_DIR}/tests/ui_test_mock_mem.c"
)
ui_configure_target(ui_test_mock_mem)
target_include_directories(ui_test_mock_mem PRIVATE
    "${C_MULTIPLATFORM_SOURCE_DIR}/include"
    "${C_MULTIPLATFORM_SOURCE_DIR}/tests"
)
target_link_libraries(ui_test_mock_mem PRIVATE cfc::cfc)

function(ui_add_test test_name)
    cmake_parse_arguments(ARG
        "NO_MOCK_MEM;REAL_SDK;MOCK_ALLOC_DEFS"
        ""
        "SOURCES;LIBS;INCLUDES;COMPILE_DEFINITIONS"
        ${ARGN}
    )

    set(_srcs "${C_MULTIPLATFORM_SOURCE_DIR}/tests/${test_name}.c" ${ARG_SOURCES})
    if(NOT ARG_NO_MOCK_MEM)
        list(APPEND _srcs "$<TARGET_OBJECTS:ui_test_mock_mem>")
    endif()

    add_executable(${test_name} ${_srcs})
    ui_configure_target(${test_name})

    if(ARG_REAL_SDK)
        set(_sdk_target c-multiplatform-sdk)
    else()
        set(_sdk_target c-multiplatform-sdk_test)
    endif()

    target_link_libraries(${test_name} PRIVATE
        ${_sdk_target}
        $<BUILD_INTERFACE:ui_test_flags>
        ${ARG_LIBS}
    )
    if(TARGET greatest::greatest)
        target_link_libraries(${test_name} PRIVATE greatest::greatest)
    elseif(TARGET greatest)
        target_link_libraries(${test_name} PRIVATE greatest)
    endif()
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "DOS")
        target_compile_definitions(${test_name} PRIVATE GREATEST_OOM_TRACK_SLOTS=1024)
    endif()

    target_include_directories(${test_name} PRIVATE
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests"
        ${ARG_INCLUDES}
    )
    target_include_directories(${test_name} SYSTEM PRIVATE
        "${C_MULTIPLATFORM_SOURCE_DIR}/vendor/stb"
        "${C_MULTIPLATFORM_SOURCE_DIR}/vendor"
    )

    if(ARG_MOCK_ALLOC_DEFS)
        target_compile_definitions(${test_name} PRIVATE ${UI_MOCK_ALLOC_DEFINITIONS})
    endif()
    if(ARG_COMPILE_DEFINITIONS)
        target_compile_definitions(${test_name} PRIVATE ${ARG_COMPILE_DEFINITIONS})
    endif()

    add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

# ==============================================================================
# Standard Core Unit Tests (288 targets)
# ==============================================================================
foreach(_ui_test IN ITEMS
    test_ui_accordion_base
    test_ui_action_sheet_base
    test_ui_adaptive_pane_scaffold_base
    test_ui_alert_base
    test_ui_app_load
    test_ui_app_state_registry
    test_ui_arena
    test_ui_aria
    test_ui_aspect_ratio_base
    test_ui_asset_streamer
    test_ui_atomic
    test_ui_audio_alsa
    test_ui_audio_coreaudio
    test_ui_audio_opensles
    test_ui_audio_sink
    test_ui_audio_wasapi
    test_ui_audio_webaudio
    test_ui_auth
    test_ui_autocomplete_base
    test_ui_av_sync
    test_ui_avatar_base
    test_ui_avatar_group_base
    test_ui_backdrop
    test_ui_badge_base
    test_ui_banner_base
    test_ui_bidi_manager
    test_ui_bottom_app_bar_base
    test_ui_bottom_nav_base
    test_ui_bottom_sheet_base
    test_ui_breadcrumbs_base
    test_ui_breakpoint_observer
    test_ui_button_base
    test_ui_button_group_base
    test_ui_calendar_base
    test_ui_calendar_navigation
    test_ui_camera_base
    test_ui_canonical_layout_base
    test_ui_card_base
    test_ui_carousel_base
    test_ui_chart_base
    test_ui_chat_bubble_base
    test_ui_checkbox_base
    test_ui_chips_base
    test_ui_clipboard
    test_ui_coachmark_base
    test_ui_coercion_utils
    test_ui_color_picker_base
    test_ui_color_quantization
    test_ui_color_space
    test_ui_command_palette_base
    test_ui_component
    test_ui_component_registry
    test_ui_compositor_material_base
    test_ui_computed
    test_ui_concurrency
    test_ui_context_menu_base
    test_ui_css_contain
    test_ui_css_content
    test_ui_css_env
    test_ui_css_forms
    test_ui_css_gcpm
    test_ui_css_highlight_api
    test_ui_css_lists
    test_ui_css_logical
    test_ui_css_motion
    test_ui_css_overflow
    test_ui_css_page
    test_ui_css_page_floats
    test_ui_css_parser_at_rules
    test_ui_css_parser_recovery_oom
    test_ui_css_parser_selectors
    test_ui_css_round_display
    test_ui_css_scroll_anchoring
    test_ui_css_scroll_snap
    test_ui_css_scrollbars
    test_ui_css_spatial_nav
    test_ui_css_speech
    test_ui_css_ui
    test_ui_css_view_transition
    test_ui_cssom_api
    test_ui_cssom_view
    test_ui_cva_bridge
    test_ui_data_source
    test_ui_datagrid_base
    test_ui_date_range_picker_base
    test_ui_datepicker_base
    test_ui_design_system
    test_ui_design_tokens
    test_ui_dialog_base
    test_ui_disclosure_base
    test_ui_divider_base
    test_ui_dockable_layout_base
    test_ui_dom_node
    test_ui_dpi_scaling
    test_ui_drag_drop
    test_ui_drag_drop_targets
    test_ui_dynamic_context
    test_ui_e2e_headful
    test_ui_e2e_headless
    test_ui_effect
    test_ui_effects_shaders
    test_ui_elevation
    test_ui_empty_state_base
    test_ui_engine_core
    test_ui_error
    test_ui_event
    test_ui_execution_context
    test_ui_fab_base
    test_ui_ffi_runtime
    test_ui_file_uploader_base
    test_ui_floating_toolbar_base
    test_ui_focus_manager
    test_ui_focus_ring
    test_ui_focus_trap
    test_ui_font_loading
    test_ui_font_manager
    test_ui_form_array
    test_ui_form_builder
    test_ui_form_control
    test_ui_form_e2e
    test_ui_form_field_base
    test_ui_form_group
    test_ui_form_node
    test_ui_form_oom
    test_ui_form_validators
    test_ui_fs
    test_ui_geometry
    test_ui_geometry_anchor
    test_ui_gesture
    test_ui_grid_list_base
    test_ui_handle_manager
    test_ui_haptics
    test_ui_hotkey_registry
    test_ui_hover_card_base
    test_ui_i18n
    test_ui_icon_base
    test_ui_image_base
    test_ui_image_decoder
    test_ui_image_jpeg
    test_ui_image_png
    test_ui_image_webp
    test_ui_ink_base
    test_ui_input_base
    test_ui_input_mask
    test_ui_intersection_observer
    test_ui_kerning
    test_ui_key_manager
    test_ui_keyboard_responder
    test_ui_label_base
    test_ui_layout_observer
    test_ui_link_base
    test_ui_list_base
    test_ui_listbox_base
    test_ui_listbox_base_oom
    test_ui_live_announcer
    test_ui_loupe_base
    test_ui_map_view_base
    test_ui_masonry_layout_base
    test_ui_media
    test_ui_menu_base
    test_ui_menu_base_oom
    test_ui_menubar_base
    test_ui_meter_base
    test_ui_miller_columns_base
    test_ui_modifier
    test_ui_mutation_observer
    test_ui_nav_rail_base
    test_ui_node_graph_base
    test_ui_os_dialogs
    test_ui_overlay_director
    test_ui_page_control_base
    test_ui_pagination_base
    test_ui_pin_input_base
    test_ui_platform_detector
    test_ui_pool
    test_ui_popover_base
    test_ui_portal
    test_ui_predictive_back
    test_ui_preferences
    test_ui_progress_base
    test_ui_promise
    test_ui_property_grid_base
    test_ui_pull_to_refresh_base
    test_ui_radio_group_base
    test_ui_range_slider_base
    test_ui_rating_base
    test_ui_reactive_graph
    test_ui_reactor
    test_ui_renderer
    test_ui_renderer_coregraphics
    test_ui_renderer_gdiplus
    test_ui_renderer_gl1
    test_ui_renderer_gles2
    test_ui_renderer_gles_fallback
    test_ui_resizable_behavior
    test_ui_ribbon_base
    test_ui_rich_text_base
    test_ui_rich_text_editor_base
    test_ui_ring_buffer
    test_ui_ripple_base
    test_ui_router
    test_ui_runtime_builder
    test_ui_runtime_builder_bindings
    test_ui_runtime_eject
    test_ui_runtime_equivalence
    test_ui_runtime_fuzz
    test_ui_runtime_router
    test_ui_safe_area_manager
    test_ui_scaffold_base
    test_ui_scroll_base
    test_ui_scroll_dispatcher
    test_ui_scroll_field_base
    test_ui_scroll_spy
    test_ui_search_bar_base
    test_ui_section_index_base
    test_ui_segmented_control_base
    test_ui_select_base
    test_ui_select_base_oom
    test_ui_selection_model
    test_ui_sensor_manager
    test_ui_shader_manager
    test_ui_shape_family
    test_ui_share
    test_ui_side_sheet_base
    test_ui_sidenav_base
    test_ui_signal
    test_ui_skeleton_base
    test_ui_slide_toggle_base
    test_ui_slider_base
    test_ui_snackbar_base
    test_ui_sort_header_base
    test_ui_speed_dial_base
    test_ui_spin_button_base
    test_ui_split_button_base
    test_ui_split_pane_base
    test_ui_spring
    test_ui_state_layer
    test_ui_stepper_base
    test_ui_surface_base
    test_ui_svg_elements
    test_ui_svg_paths
    test_ui_swipe_action_base
    test_ui_syntax_surface_base
    test_ui_table_base
    test_ui_tabs_base
    test_ui_test_visual
    test_ui_text_layout
    test_ui_text_layout_hb
    test_ui_text_node_base
    test_ui_textarea_autosize
    test_ui_theme_manager
    test_ui_theme_provider
    test_ui_thread_pool
    test_ui_tick_engine
    test_ui_timeline_base
    test_ui_timepicker_base
    test_ui_timer
    test_ui_titlebar_base
    test_ui_toast_manager_base
    test_ui_toggle_base
    test_ui_tonal_palette
    test_ui_toolbar_base
    test_ui_tooltip_base
    test_ui_top_app_bar_base
    test_ui_transfer_list_base
    test_ui_tray_manager
    test_ui_tree_base
    test_ui_tree_grid_base
    test_ui_types
    test_ui_typography_scale
    test_ui_vibrancy
    test_ui_video_avfoundation
    test_ui_video_decoder
    test_ui_video_ffmpeg
    test_ui_video_mediacodec
    test_ui_video_mf
    test_ui_video_player_base
    test_ui_video_shaders
    test_ui_virtual_keyboard
    test_ui_virtual_scroll_base
    test_ui_web_animation
    test_ui_web_bridge
    test_ui_webview_base
    test_ui_wheel_picker_base
    test_ui_window_backend
    test_ui_window_backend_android
    test_ui_window_backend_ios
    test_ui_window_backend_linux
    test_ui_window_backend_linux_wayland
    test_ui_window_backend_macos
    test_ui_window_backend_web
    test_ui_window_backend_win32
    test_ui_window_controls_base
    test_ui_window_handle_hook
    test_ui_window_manager_base
    test_ui_workflow_engine
)
    ui_add_test(${_ui_test})
endforeach()

# ==============================================================================
# Specialized Core, Media, CSSOM & Internal Tests
# ==============================================================================
ui_add_test(test_ui_reactor_real REAL_SDK)
ui_add_test(test_ui_window_creation_screenshots REAL_SDK NO_MOCK_MEM)
ui_add_test(test_ui_runtime_schema LIBS c_cdd)

ui_add_test(test_ui_css_values
    SOURCES
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_css_values_animation.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_css_values_clip_math.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_css_values_colors_easing.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_css_values_missing_branches.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_css_values_scalar_calc.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_css_values_shape_outside.c"
)

ui_add_test(test_ui_cssom
    SOURCES
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_cascade_coverage.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_declarations.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_declarations_ops.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_memory.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_memory_oom.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_rules.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_rules_eval.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_selectors.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_selectors_dom.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_serialization.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_serialization_layers.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_stylesheets.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_stylesheets_scope.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_cssom_vars.c"
)

if(BUILD_VISUAL_TESTS)
    ui_add_test(test_ui_visual
        SOURCES "${C_MULTIPLATFORM_SOURCE_DIR}/src/ui_test_visual.c"
    )
endif()

ui_add_test(test_ui_layout
    SOURCES
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_layout_boxes_flex.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_layout_css_props_box.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_layout_css_props_align.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_layout_css_props_font.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_layout_extra_coverage.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_layout_main_tests.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_layout_bounds_percentage.c"
        "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_ui_layout_content_invalid.c"
)

ui_add_test(test_ui_layout_internal)
ui_add_test(test_ui_cssom_internal)

# ==============================================================================
# Design System Unit Tests (Material 3, Material 2, Cupertino)
# ==============================================================================
if(UI_ENABLE_DESIGN_SYSTEM_M3)
    foreach(_ui_test IN ITEMS
        test_material3_a11y
        test_material3_action_widgets
        test_material3_adaptive
        test_material3_bidi
        test_material3_buttons
        test_material3_color_hct
        test_material3_cva
        test_material3_date_time_pickers
        test_material3_fab_menu
        test_material3_floating_toolbar
        test_material3_init
        test_material3_inputs_indicators
        test_material3_nav_overlays
        test_material3_oom_controls
        test_material3_oom_suites
        test_material3_overlay_menus
        test_material3_selection_controls
        test_material3_shape_morph
        test_material3_spring_physics
        test_material3_state_delegation
        test_material3_surfaces_lists
        test_material3_tokens
        test_material3_top_app_bar
        test_material3_visual_catalog
        test_md3_containment_display
        test_md3_containment_flow
        test_md3_media_widgets
        test_md3_paginator_sort
        test_md3_panes_docking
        test_md3_scaffold_nav
        test_md3_table
        test_md3_transfer_list
        test_md3_tree_grid
        test_md3_workspace_editors
    )
        ui_add_test(${_ui_test})
    endforeach()
endif()

if(UI_ENABLE_DESIGN_SYSTEM_M2)
    foreach(_ui_test IN ITEMS
        test_material2_bottom_navigation
        test_material2_button
        test_material2_card
        test_material2_elevation
        test_material2_fab
        test_material2_navigation_drawer
        test_material2_overlays
        test_material2_selection_controls
        test_material2_shape
        test_material2_text_field
        test_material2_theme
        test_material2_theme_card
        test_material2_top_app_bar
    )
        ui_add_test(${_ui_test})
    endforeach()
endif()

if(UI_ENABLE_DESIGN_SYSTEM_CUPERTINO)
    foreach(_ui_test IN ITEMS
        test_cupertino_a11y
        test_cupertino_activity_rings
        test_cupertino_activity_view
        test_cupertino_alert
        test_cupertino_apple_pay
        test_cupertino_badge
        test_cupertino_bidi
        test_cupertino_biometrics
        test_cupertino_button
        test_cupertino_checkbox
        test_cupertino_collection_view
        test_cupertino_color_well
        test_cupertino_content_unavailable
        test_cupertino_context_menu
        test_cupertino_control_center
        test_cupertino_date_picker
        test_cupertino_desktop_text_selection_toolbar
        test_cupertino_dock_tile
        test_cupertino_dynamic_island
        test_cupertino_form
        test_cupertino_fullscreen_dialog
        test_cupertino_gesture
        test_cupertino_haptics
        test_cupertino_indicator
        test_cupertino_init
        test_cupertino_list_section
        test_cupertino_list_tile
        test_cupertino_live_activity
        test_cupertino_magnifier
        test_cupertino_material
        test_cupertino_menu_bar
        test_cupertino_menu_bar_extra
        test_cupertino_menu_button
        test_cupertino_nav_bar
        test_cupertino_page_control
        test_cupertino_page_scaffold
        test_cupertino_photo_picker
        test_cupertino_popover
        test_cupertino_popup_surface
        test_cupertino_quick_look
        test_cupertino_radio
        test_cupertino_refresh
        test_cupertino_scrollbar
        test_cupertino_search_bar
        test_cupertino_segmented_control
        test_cupertino_sf_symbols
        test_cupertino_shareplay
        test_cupertino_sheet
        test_cupertino_slider
        test_cupertino_spatial_ornament
        test_cupertino_spell_check_toolbar
        test_cupertino_split_view
        test_cupertino_spring
        test_cupertino_squircle
        test_cupertino_status_bar
        test_cupertino_stepper
        test_cupertino_switch
        test_cupertino_tab_bar
        test_cupertino_tab_scaffold
        test_cupertino_tab_view
        test_cupertino_table_view
        test_cupertino_text_field
        test_cupertino_text_selection_toolbar
        test_cupertino_tokens
        test_cupertino_toolbar
        test_cupertino_typography
        test_cupertino_wheel
    )
        ui_add_test(${_ui_test})
    endforeach()
endif()

if(UI_ENABLE_DESIGN_SYSTEM_FLUENT2)
    foreach(_ui_test IN ITEMS
        test_fluent2_controls
        test_fluent2_surfaces_motion
    )
        ui_add_test(${_ui_test})
    endforeach()
endif()

# ==============================================================================
# Screenshot Tool & Example Integration Tests
# ==============================================================================
if(UI_ENABLE_DESIGN_SYSTEM_M3 AND UI_ENABLE_DESIGN_SYSTEM_CUPERTINO AND UI_ENABLE_DESIGN_SYSTEM_FLUENT2)
    ui_add_test(test_screenshot_tool
        REAL_SDK
        MOCK_ALLOC_DEFS
        SOURCES
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/gif_encoder.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/native_window_capture.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/web_dom_capture.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/scenes_physics_telemetry.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/rasterizer_canvas.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/rasterizer_shapes.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/rasterizer_text.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/rasterizer_io.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/design_system_registry.c"
        INCLUDES
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool"
    )

    ui_add_test(test_screenshot_rasterizer
        REAL_SDK
        MOCK_ALLOC_DEFS
        SOURCES
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/rasterizer_canvas.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/rasterizer_shapes.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/rasterizer_text.c"
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/rasterizer_io.c"
        INCLUDES
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool"
    )

    ui_add_test(test_gif_encoder
        REAL_SDK
        MOCK_ALLOC_DEFS
        SOURCES
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool/gif_encoder.c"
        INCLUDES
            "${C_MULTIPLATFORM_SOURCE_DIR}/tools/screenshot_tool"
    )
endif()

if(TARGET screenshot_tool)
    add_test(NAME test_cli_screenshot_tool COMMAND screenshot_tool --help)
endif()
if(TARGET screenshot_material3)
    add_test(NAME test_cli_screenshot_material3 COMMAND screenshot_material3 --help)
endif()

foreach(_ui_ex basic window_basic responsive_mosaic)
    ui_add_test(test_example_${_ui_ex}
        INCLUDES "${C_MULTIPLATFORM_SOURCE_DIR}/examples/${_ui_ex}"
        COMPILE_DEFINITIONS CI_TEST_RUN=1
    )
endforeach()

ui_add_test(test_example_unstyled_components
    SOURCES ${UI_UNSTYLED_CORE_SOURCES}
    INCLUDES "${C_MULTIPLATFORM_SOURCE_DIR}/examples/unstyled_components"
    COMPILE_DEFINITIONS CI_TEST_RUN=1
)

ui_add_test(test_example_auth_flow
    SOURCES ${UI_AUTH_FLOW_CORE_SOURCES}
    INCLUDES "${C_MULTIPLATFORM_SOURCE_DIR}/examples/auth_flow"
    COMPILE_DEFINITIONS CI_TEST_RUN=1
)

ui_add_test(test_example_oauth2_sync_flow
    SOURCES ${UI_OAUTH2_CORE_SOURCES}
    INCLUDES "${C_MULTIPLATFORM_SOURCE_DIR}/examples/oauth2_sync_flow"
    COMPILE_DEFINITIONS CI_TEST_RUN=1
    LIBS c_cdd c-abstract-http c-orm
)

if(UI_ENABLE_DESIGN_SYSTEM_M2 AND UI_ENABLE_DESIGN_SYSTEM_M3)
    ui_add_test(test_compose_material_catalog
        REAL_SDK
        MOCK_ALLOC_DEFS
        SOURCES
            "${C_MULTIPLATFORM_SOURCE_DIR}/tests/test_sampler_home.c"
            ${UI_SAMPLER_SOURCES}
        INCLUDES
            "${C_MULTIPLATFORM_SOURCE_DIR}/src"
            "${C_MULTIPLATFORM_SOURCE_DIR}/examples/sampler/include"
    )
endif()
