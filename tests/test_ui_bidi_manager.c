/**
 * @file test_ui_bidi_manager.c
 * @brief Unit tests for `ui_bidi_manager` including CSS logical layout
 * direction resolution, root DOM node synchronization, reactive
 * `cfc_i18n_get_rtl_signal` binding, key normalization, and OOM coverage.
 */

/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "ui_bidi_manager.h"
#include "ui_css_logical.h"
#include "ui_dom_node.h"
#include "ui_error.h"
#include "ui_event.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
#endif

TEST test_bidi_state_and_css_logical(void) {
  enum ui_bidi_direction dir = UI_BIDI_DIR_RTL;
  enum ui_css_direction css_dir = UI_CSS_DIRECTION_RTL;
  enum ui_css_physical_edge phys_edge = UI_CSS_PHYSICAL_EDGE_TOP;

  ASSERT_EQ(UI_ERROR_NONE, ui_memory_bind_cfc_allocator());
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_bind_root_node(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_set_direction(UI_BIDI_DIR_LTR));

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_bidi_get_direction(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_bidi_get_css_direction(NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_bidi_set_direction((enum ui_bidi_direction)99));

  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&dir));
  ASSERT_EQ(UI_BIDI_DIR_LTR, dir);
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_css_direction(&css_dir));
  ASSERT_EQ(UI_CSS_DIRECTION_LTR, css_dir);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_css_logical_to_physical_edge(UI_CSS_LOGICAL_EDGE_INLINE_START,
                                            UI_CSS_WRITING_MODE_HORIZONTAL_TB,
                                            css_dir, &phys_edge));
  ASSERT_EQ(UI_CSS_PHYSICAL_EDGE_LEFT, phys_edge);

  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_set_direction(UI_BIDI_DIR_RTL));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&dir));
  ASSERT_EQ(UI_BIDI_DIR_RTL, dir);
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_css_direction(&css_dir));
  ASSERT_EQ(UI_CSS_DIRECTION_RTL, css_dir);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_css_logical_to_physical_edge(UI_CSS_LOGICAL_EDGE_INLINE_START,
                                            UI_CSS_WRITING_MODE_HORIZONTAL_TB,
                                            css_dir, &phys_edge));
  ASSERT_EQ(UI_CSS_PHYSICAL_EDGE_RIGHT, phys_edge);

  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_set_direction(UI_BIDI_DIR_LTR));
  PASS();
}

TEST test_bidi_root_dom_and_rtl_signal(void) {
  struct ui_dom_node *root = NULL;
  const char *attr_val = NULL;
  cfc_signal_t *rtl_sig = NULL;
  cfc_signal_t *bad_sig = NULL;
  cfc_effect_t *eff = NULL;
  cfc_signal_payload_u pay;
  enum ui_bidi_direction dir = UI_BIDI_DIR_LTR;

  ASSERT_EQ(UI_ERROR_NONE, ui_memory_bind_cfc_allocator());
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_set_direction(UI_BIDI_DIR_LTR));
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &root));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_bind_root_node(root));

  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_get_attribute(root, "dir", &attr_val));
  ASSERT_STR_EQ("ltr", attr_val);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_dom_node_get_attribute(root, "direction", &attr_val));
  ASSERT_STR_EQ("ltr", attr_val);

  memset(&pay, 0, sizeof(pay));
  pay.i32_val = 0;
  ASSERT_EQ(CFC_OK,
            cfc_signal_create(pay, CFC_SIGNAL_TYPE_INT32, NULL, &bad_sig));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, ui_bidi_connect_rtl_signal(NULL, &eff));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_bidi_connect_rtl_signal(bad_sig, NULL));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_bidi_connect_rtl_signal(bad_sig, &eff));
  ASSERT_EQ(CFC_OK, cfc_signal_destroy(&bad_sig));

  memset(&pay, 0, sizeof(pay));
  pay.bool_val = CFC_FALSE;
  ASSERT_EQ(CFC_OK,
            cfc_signal_create(pay, CFC_SIGNAL_TYPE_BOOL, NULL, &rtl_sig));

#ifdef UI_TEST_MOCK_ALLOC
  g_malloc_fail_countdown = 0;
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_bidi_connect_rtl_signal(rtl_sig, &eff));
  g_malloc_fail_countdown = -1;
#endif

  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_connect_rtl_signal(rtl_sig, &eff));
  ASSERT(eff != NULL);

  /* Reactive transition to RTL updates global bidi + root DOM CSS direction */
  pay.bool_val = CFC_TRUE;
  ASSERT_EQ(CFC_OK, cfc_signal_set(rtl_sig, pay));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&dir));
  ASSERT_EQ(UI_BIDI_DIR_RTL, dir);
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_get_attribute(root, "dir", &attr_val));
  ASSERT_STR_EQ("rtl", attr_val);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_dom_node_get_attribute(root, "direction", &attr_val));
  ASSERT_STR_EQ("rtl", attr_val);

#ifdef UI_TEST_MOCK_ALLOC
  /* OOM on root_node attribute update percolates cleanly through bind,
   * set_direction, and reactive rtl_signal effect callback */
  {
    struct ui_dom_node *fresh = NULL;
    ASSERT_EQ(UI_ERROR_NONE,
              ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &fresh));
    g_malloc_fail_countdown = 0;
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_bidi_bind_root_node(fresh));
    g_malloc_fail_countdown = 3;
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_bidi_bind_root_node(fresh));
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_bidi_bind_root_node(root));
    ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(fresh));

    g_malloc_fail_countdown = 0;
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, ui_bidi_set_direction(UI_BIDI_DIR_LTR));
    g_malloc_fail_countdown = -1;
    ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&dir));
    ASSERT_EQ(UI_BIDI_DIR_RTL, dir);

    pay.bool_val = CFC_FALSE;
    g_malloc_fail_countdown = 1;
    ASSERT_EQ(CFC_ERR_NOMEM, cfc_signal_set(rtl_sig, pay));
    g_malloc_fail_countdown = -1;

    /* Also exercise NULL userdata inside effect callback via cfc_effect_create
     * error rollback */
    {
      cfc_effect_t *tmp_eff = NULL;
      pay.bool_val = CFC_TRUE;
      ASSERT_EQ(CFC_OK, cfc_signal_set(rtl_sig, pay));
      g_malloc_fail_countdown = 1;
      ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY,
                ui_bidi_connect_rtl_signal(rtl_sig, &tmp_eff));
      g_malloc_fail_countdown = -1;
    }
  }
#endif

  pay.bool_val = CFC_FALSE;
  ASSERT_EQ(CFC_OK, cfc_signal_set(rtl_sig, pay));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_get_direction(&dir));
  ASSERT_EQ(UI_BIDI_DIR_LTR, dir);

  ASSERT_EQ(CFC_OK, cfc_effect_destroy(&eff));
  ASSERT_EQ(CFC_OK, cfc_signal_destroy(&rtl_sig));
  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_bind_root_node(NULL));
  ASSERT_EQ(UI_ERROR_NONE, ui_dom_node_destroy(root));
  PASS();
}

TEST test_key_normalization(void) {
  enum ui_key_code tmp_key = UI_KEY_UNKNOWN;

  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT,
            ui_bidi_normalize_horizontal_key(UI_KEY_LEFT, NULL));

  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_set_direction(UI_BIDI_DIR_LTR));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_bidi_normalize_horizontal_key(UI_KEY_LEFT, &tmp_key));
  ASSERT_EQ(UI_KEY_LEFT, tmp_key);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_bidi_normalize_horizontal_key(UI_KEY_RIGHT, &tmp_key));
  ASSERT_EQ(UI_KEY_RIGHT, tmp_key);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_bidi_normalize_horizontal_key(UI_KEY_UP, &tmp_key));
  ASSERT_EQ(UI_KEY_UP, tmp_key);

  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_set_direction(UI_BIDI_DIR_RTL));
  ASSERT_EQ(UI_ERROR_NONE,
            ui_bidi_normalize_horizontal_key(UI_KEY_LEFT, &tmp_key));
  ASSERT_EQ(UI_KEY_RIGHT, tmp_key);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_bidi_normalize_horizontal_key(UI_KEY_RIGHT, &tmp_key));
  ASSERT_EQ(UI_KEY_LEFT, tmp_key);
  ASSERT_EQ(UI_ERROR_NONE,
            ui_bidi_normalize_horizontal_key(UI_KEY_UP, &tmp_key));
  ASSERT_EQ(UI_KEY_UP, tmp_key);

  ASSERT_EQ(UI_ERROR_NONE, ui_bidi_set_direction(UI_BIDI_DIR_LTR));
  PASS();
}

SUITE(ui_bidi_manager_suite) {
  RUN_TEST(test_bidi_state_and_css_logical);
  RUN_TEST(test_bidi_root_dom_and_rtl_signal);
  RUN_TEST(test_key_normalization);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(ui_bidi_manager_suite);
  GREATEST_MAIN_END();
}
