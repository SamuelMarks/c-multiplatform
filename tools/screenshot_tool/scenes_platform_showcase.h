/**
 * @file scenes_platform_showcase.h
 * @brief Flagship multi-platform workspace window screenshots and live runtime
 * design-system hot-swap animations (Material 3 -> Cupertino -> Fluent 2).
 */

#ifndef SCREENSHOT_TOOL_SCENES_PLATFORM_SHOWCASE_H
#define SCREENSHOT_TOOL_SCENES_PLATFORM_SHOWCASE_H

/* clang-format off */
#include "native_window_capture.h"
#include "ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Renders the active host OS native window showcase (`<os>_light.png` or
 * `<os>_dark.png`) and the live runtime design-system hot-swap animation
 * (`live_design_system_switch_{light,dark}.gif` + `.webp`) into
 * `<output_base>/platforms/`.
 *
 * @param sess Active native OS window capture session.
 * @param output_dir Target `platforms` directory.
 * @param platform_tag Host platform slug (`"macos"`, `"linux"`, `"windows"`),
 * or NULL to auto-detect from host OS macros.
 * @param is_dark Non-zero for Dark mode, `0` for Light mode.
 * @param include_switch_anim Non-zero to also record the live design-system
 * hot-swap animation.
 * @return UI_ERROR_NONE on success, or an error code.
 */
ui_error_t scenes_render_platform_showcase(struct native_capture_session *sess,
                                           const char *output_dir,
                                           const char *platform_tag,
                                           int is_dark,
                                           int include_switch_anim);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* SCREENSHOT_TOOL_SCENES_PLATFORM_SHOWCASE_H */
