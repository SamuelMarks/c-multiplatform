/**
 * @file fluent2_surfaces.h
 * @brief Microsoft Fluent 2 containment, navigation, dialog/flyout, status, and
 * tabular data components layered over Headless CDK primitives.
 */

#ifndef FLUENT2_FLUENT2_SURFACES_H
#define FLUENT2_FLUENT2_SURFACES_H

/* clang-format off */
#include "ui_badge_base.h"
#include "ui_banner_base.h"
#include "ui_calendar_base.h"
#include "ui_card_base.h"
#include "ui_datagrid_base.h"
#include "ui_datepicker_base.h"
#include "ui_dialog_base.h"
#include "ui_engine.h"
#include "ui_error.h"
#include "ui_input_base.h"
#include "ui_popover_base.h"
#include "ui_progress_base.h"
#include "ui_sidenav_base.h"
#include "ui_tabs_base.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @enum fluent2_card_appearance
 * @brief Fluent 2 card surface appearances.
 */
enum fluent2_card_appearance {
  FLUENT2_CARD_ACRYLIC = 0,     /**< Translucent Acrylic elevated surface */
  FLUENT2_CARD_FILLED,          /**< Solid NeutralBackground1 card */
  FLUENT2_CARD_OUTLINE,         /**< Bordered flat surface card */
  FLUENT2_CARD_APPEARANCE_COUNT /**< Sentinel appearance count */
};

/**
 * @enum fluent2_severity
 * @brief Fluent 2 InfoBar and status badge severities.
 */
enum fluent2_severity {
  FLUENT2_SEVERITY_INFO = 0, /**< Informational neutral status */
  FLUENT2_SEVERITY_SUCCESS,  /**< Positive green status */
  FLUENT2_SEVERITY_WARNING,  /**< Caution amber status */
  FLUENT2_SEVERITY_ERROR,    /**< Critical danger red status */
  FLUENT2_SEVERITY_COUNT     /**< Sentinel severity count */
};

/** @brief Opaque Fluent 2 surface card wrapping `ui_card_base`. */
struct fluent2_card;
/** @brief Opaque Fluent 2 modal dialog wrapping `ui_dialog_base`. */
struct fluent2_dialog;
/** @brief Opaque Fluent 2 contextual flyout wrapping `ui_popover_base`. */
struct fluent2_flyout;
/** @brief Opaque Fluent 2 severity InfoBar wrapping `ui_banner_base`. */
struct fluent2_info_bar;
/** @brief Opaque Fluent 2 numeric/status badge wrapping `ui_badge_base`. */
struct fluent2_badge;
/** @brief Opaque Fluent 2 progress ring wrapping `ui_progress_base`. */
struct fluent2_progress_ring;
/** @brief Opaque Fluent 2 horizontal/vertical TabList wrapping `ui_tabs_base`.
 */
struct fluent2_tab_list;
/** @brief Opaque Fluent 2 NavigationView wrapping `ui_sidenav_base`. */
struct fluent2_nav_view;
/** @brief Opaque Fluent 2 DataGrid wrapping `ui_datagrid_base`. */
struct fluent2_datagrid;
/** @brief Opaque Fluent 2 DatePicker wrapping `ui_datepicker_base`. */
struct fluent2_datepicker;

/**
 * @brief Creates a Fluent 2 surface card.
 * @param engine Non-NULL UI engine handle.
 * @param appearance Visual appearance variant.
 * @param out_card Receives allocated Fluent 2 card.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_card_create(
    struct ui_engine *engine, enum fluent2_card_appearance appearance,
    struct fluent2_card **out_card);

/**
 * @brief Destroys a Fluent 2 surface card.
 * @param card Card handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_card_destroy(struct fluent2_card *card);

/**
 * @brief Sets headline title and subtitle on a Fluent 2 card.
 * @param card Card handle.
 * @param title Headline string.
 * @param subtitle Subtitle string.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_card_set_header_text(
    struct fluent2_card *card, const char *title, const char *subtitle);

/**
 * @brief Queries appearance variant of a Fluent 2 card.
 * @param card Card handle.
 * @param out_appearance Receives card appearance enum.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_card_get_appearance(const struct fluent2_card *card,
                            enum fluent2_card_appearance *out_appearance);

/**
 * @brief Creates a Fluent 2 modal ContentDialog.
 * @param engine Non-NULL UI engine handle.
 * @param out_dialog Receives allocated Fluent 2 dialog.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_dialog_create(
    struct ui_engine *engine, struct fluent2_dialog **out_dialog);

/**
 * @brief Destroys a Fluent 2 modal ContentDialog.
 * @param dialog Dialog handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_dialog_destroy(struct fluent2_dialog *dialog);

/**
 * @brief Retrieves underlying `ui_dialog_base` primitive.
 * @param dialog Dialog handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_dialog_get_base(
    struct fluent2_dialog *dialog, struct ui_dialog_base **out_base);

/**
 * @brief Creates a Fluent 2 anchored Acrylic Flyout.
 * @param engine Non-NULL UI engine handle.
 * @param out_flyout Receives allocated Fluent 2 flyout.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_flyout_create(
    struct ui_engine *engine, struct fluent2_flyout **out_flyout);

/**
 * @brief Destroys a Fluent 2 Flyout.
 * @param flyout Flyout handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_flyout_destroy(struct fluent2_flyout *flyout);

/**
 * @brief Retrieves underlying `ui_popover_base` primitive.
 * @param flyout Flyout handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_flyout_get_base(
    struct fluent2_flyout *flyout, struct ui_popover_base **out_base);

/**
 * @brief Creates a Fluent 2 severity InfoBar.
 * @param engine Non-NULL UI engine handle.
 * @param severity Status severity enum.
 * @param message Message body text.
 * @param out_bar Receives allocated InfoBar.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_info_bar_create(
    struct ui_engine *engine, enum fluent2_severity severity,
    const char *message, struct fluent2_info_bar **out_bar);

/**
 * @brief Destroys a Fluent 2 InfoBar.
 * @param bar InfoBar handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_info_bar_destroy(struct fluent2_info_bar *bar);

/**
 * @brief Queries severity level of a Fluent 2 InfoBar.
 * @param bar InfoBar handle.
 * @param out_severity Receives severity enum.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_info_bar_get_severity(
    const struct fluent2_info_bar *bar, enum fluent2_severity *out_severity);

/**
 * @brief Creates a Fluent 2 numeric or text badge.
 * @param engine Non-NULL UI engine handle.
 * @param severity Status severity enum.
 * @param out_badge Receives allocated badge.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_badge_create(struct ui_engine *engine, enum fluent2_severity severity,
                     struct fluent2_badge **out_badge);

/**
 * @brief Destroys a Fluent 2 badge.
 * @param badge Badge handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_badge_destroy(struct fluent2_badge *badge);

/**
 * @brief Sets numeric count on a Fluent 2 badge.
 * @param badge Badge handle.
 * @param count Current count.
 * @param max_count Overflow threshold (e.g. 99 for `"99+"`).
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_badge_set_count(struct fluent2_badge *badge, int count, int max_count);

/**
 * @brief Creates a Fluent 2 ProgressRing spinner.
 * @param engine Non-NULL UI engine handle.
 * @param out_ring Receives allocated ProgressRing.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_progress_ring_create(
    struct ui_engine *engine, struct fluent2_progress_ring **out_ring);

/**
 * @brief Destroys a Fluent 2 ProgressRing.
 * @param ring ProgressRing handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_progress_ring_destroy(struct fluent2_progress_ring *ring);

/**
 * @brief Configures determinate `[0..100]` or indeterminate state on a Fluent 2
 * ProgressRing.
 * @param ring ProgressRing handle.
 * @param is_indeterminate Non-zero for continuous orbital spinner.
 * @param percent Value in `[0, 100]` when determinate.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_progress_ring_set_state(
    struct fluent2_progress_ring *ring, int is_indeterminate, float percent);

/**
 * @brief Queries normalized progress `[0.0, 1.0]` and indeterminate flag.
 * @param ring ProgressRing handle.
 * @param out_indeterminate Receives 1 if indeterminate, else 0.
 * @param out_normalized Receives normalized fraction `[0.0, 1.0]`.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_progress_ring_get_state(const struct fluent2_progress_ring *ring,
                                int *out_indeterminate, float *out_normalized);

/**
 * @brief Creates a Fluent 2 TabList with animated brand indicator pill.
 * @param engine Non-NULL UI engine handle.
 * @param out_tabs Receives allocated TabList.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_tab_list_create(
    struct ui_engine *engine, struct fluent2_tab_list **out_tabs);

/**
 * @brief Destroys a Fluent 2 TabList.
 * @param tabs TabList handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_tab_list_destroy(struct fluent2_tab_list *tabs);

/**
 * @brief Retrieves underlying `ui_tabs_base` primitive.
 * @param tabs TabList handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_tab_list_get_base(
    struct fluent2_tab_list *tabs, struct ui_tabs_base **out_base);

/**
 * @brief Creates a Fluent 2 side NavigationView container.
 * @param engine Non-NULL UI engine handle.
 * @param out_nav Receives allocated NavigationView.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_nav_view_create(
    struct ui_engine *engine, struct fluent2_nav_view **out_nav);

/**
 * @brief Destroys a Fluent 2 NavigationView.
 * @param nav NavigationView handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_nav_view_destroy(struct fluent2_nav_view *nav);

/**
 * @brief Retrieves underlying `ui_sidenav_base` primitive.
 * @param nav NavigationView handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_nav_view_get_base(
    struct fluent2_nav_view *nav, struct ui_sidenav_base **out_base);

/**
 * @brief Creates a Fluent 2 tabular DataGrid.
 * @param engine Non-NULL UI engine handle.
 * @param out_grid Receives allocated DataGrid.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_datagrid_create(
    struct ui_engine *engine, struct fluent2_datagrid **out_grid);

/**
 * @brief Destroys a Fluent 2 DataGrid.
 * @param grid DataGrid handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_datagrid_destroy(struct fluent2_datagrid *grid);

/**
 * @brief Retrieves underlying `ui_datagrid_base` primitive.
 * @param grid DataGrid handle.
 * @param out_base Receives borrowed base handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_datagrid_get_base(
    struct fluent2_datagrid *grid, struct ui_datagrid_base **out_base);

/**
 * @brief Creates a self-contained Fluent 2 DatePicker owning its input, flyout
 * popover, calendar, and datepicker coordinator.
 * @param engine Non-NULL UI engine handle.
 * @param out_picker Receives allocated Fluent 2 DatePicker.
 * @param out_cva Optional pointer receiving populated CVA struct.
 * @return UI_ERROR_NONE on success, or error code.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_datepicker_create(
    struct ui_engine *engine, struct fluent2_datepicker **out_picker,
    struct ui_control_value_accessor *out_cva);

/**
 * @brief Destroys a Fluent 2 DatePicker and its owned sub-primitives.
 * @param picker DatePicker handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t
fluent2_datepicker_destroy(struct fluent2_datepicker *picker);

/**
 * @brief Retrieves the underlying `ui_calendar_base` inside a Fluent 2
 * DatePicker.
 * @param picker DatePicker handle.
 * @param out_calendar Receives borrowed calendar handle.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
extern C_MULTIPLATFORM_EXPORT ui_error_t fluent2_datepicker_get_calendar(
    struct fluent2_datepicker *picker, struct ui_calendar_base **out_calendar);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FLUENT2_FLUENT2_SURFACES_H */
