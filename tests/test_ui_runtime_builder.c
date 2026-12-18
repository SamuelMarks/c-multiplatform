/**
 * @file test_ui_runtime_builder.c
 * @brief Core unit tests for ui_runtime_builder tree mounting, viewport
 * dimensions, and rollback teardown.
 */

/* clang-format off */
#include "ui_runtime_builder.h"
#include "ui_runtime_schema.h"
#include "ui_component_registry.h"
#include "ui_dynamic_context.h"
#include "ui_app_state_registry.h"
#include "ui_arena.h"
#include "ui_form_builder.h"
#include "ui_form_group.h"
#include "ui_form_control.h"
#include "ui_signal.h"
#include "ui_dom_node.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

struct headless_mock_inst {
  int placeholder;
};

static ui_error_t mock_factory_null_dom(void **out_instance,
                                        struct ui_dom_node **out_dom) {
  struct headless_mock_inst *inst =
      (struct headless_mock_inst *)malloc(sizeof(struct headless_mock_inst));
  if (!inst) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(inst, 0, sizeof(*inst));
  *out_instance = inst;
  *out_dom = NULL;
  return UI_ERROR_NONE;
}

static ui_error_t mock_null_dom_destroy(void *instance) {
  free(instance);
  return UI_ERROR_NONE;
}

static ui_error_t mock_dom_only_factory(void **out_instance,
                                        struct ui_dom_node **out_dom) {
  struct ui_dom_node *dom = NULL;
  ui_error_t rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &dom);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  *out_instance = dom;
  *out_dom = dom;
  return UI_ERROR_NONE;
}

static ui_error_t mock_dom_only_fail_destroy(void *instance) {
  ui_dom_node_destroy((struct ui_dom_node *)instance);
  return UI_ERROR_UNKNOWN;
}

int main(void) {
  struct ui_arena *arena = NULL;
  struct ui_component_registry *registry = NULL;
  struct ui_dynamic_context *ctx = NULL;
  struct ui_app_state_registry *app_state = NULL;
  struct ui_dom_node *root_dom = NULL;
  struct ui_form_builder *fbuilder = NULL;
  ui_form_group_t *fgroup = NULL;
  ui_form_control_t *fctrl = NULL;
  struct ui_signal *sig_count = NULL;
  struct ui_signal *sig_dis = NULL;
  union ui_signal_payload payload;
  int vw = 0;
  int vh = 0;
  ui_error_t rc;

  const char *node_json =
      "{\"id\":\"card_container\",\"type\":\"ui_card_base\","
      "\"props\":{\"title\":\"User Profile\"},\"children\":["
      "{\"id\":\"input_email\",\"type\":\"ui_input_base\","
      "\"props\":{\"placeholder\":\"email@domain.com\"},"
      "\"bindings\":{\"bind_cva\":\"user.email\"},"
      "\"validators\":[{\"type\":\"required\"}]},"
      "{\"id\":\"btn_action\",\"type\":\"ui_button_base\","
      "\"props\":{\"text\":\"Save\"},"
      "\"bindings\":{\"bind_disabled\":\"is_saving\"},"
      "\"events\":{\"on_click\":{\"steps\":["
      "{\"stepId\":\"s1\",\"action\":\"mutate_state\",\"target\":\"counter\","
      "\"value\":\"increment\"}"
      "]}}}]}";

  struct ui_runtime_node *ast_root = NULL;

  rc = ui_arena_create(65536, &arena);
  assert(rc == UI_ERROR_NONE);

  rc = ui_component_registry_get_default(&registry);
  assert(rc == UI_ERROR_NONE);

  rc = ui_dynamic_context_create(arena, &ctx);
  assert(rc == UI_ERROR_NONE);

  rc = ui_app_state_registry_create(arena, &app_state);
  assert(rc == UI_ERROR_NONE);

  /* Setup form group "user" with control "email" */
  rc = ui_form_builder_create(arena, &fbuilder);
  assert(rc == UI_ERROR_NONE);
  rc = ui_form_builder_group_start(fbuilder, "user");
  assert(rc == UI_ERROR_NONE);

  payload.ptr_val = (void *)"initial@test.com";
  rc = ui_form_builder_control(fbuilder, "email", payload,
                               UI_SIGNAL_TYPE_POINTER, NULL, NULL);
  assert(rc == UI_ERROR_NONE);
  rc = ui_form_builder_group_end(fbuilder);
  assert(rc == UI_ERROR_NONE);
  rc = ui_form_builder_build(fbuilder, &fgroup);
  assert(rc == UI_ERROR_NONE);
  rc = ui_form_group_get_control(fgroup, "email", &fctrl);
  assert(rc == UI_ERROR_NONE);

  rc = ui_dynamic_context_register_form_group(ctx, "user", fgroup);
  assert(rc == UI_ERROR_NONE);

  /* Setup signals */
  payload.int_val = 0;
  rc = ui_signal_create(arena, payload, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig_count);
  assert(rc == UI_ERROR_NONE);
  rc = ui_dynamic_context_register_signal(ctx, "counter", sig_count);
  assert(rc == UI_ERROR_NONE);

  payload.bool_val = UI_FALSE;
  rc = ui_signal_create(arena, payload, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig_dis);
  assert(rc == UI_ERROR_NONE);
  rc = ui_dynamic_context_register_signal(ctx, "is_saving", sig_dis);
  assert(rc == UI_ERROR_NONE);

  /* Parse AST from json */
  rc = ui_runtime_schema_parse_node(arena, node_json, &ast_root);
  assert(rc == UI_ERROR_NONE);
  assert(ast_root != NULL);

  /* Build DOM tree */
  rc = ui_runtime_build_tree(ast_root, registry, ctx, app_state, NULL, NULL,
                             &root_dom);
  assert(rc == UI_ERROR_NONE);
  assert(root_dom != NULL);
  assert(root_dom->first_child != NULL);

  /* Test preview viewport dimensions API */
  rc = ui_runtime_preview_viewport_set_dimensions(root_dom, 390, 844);
  assert(rc == UI_ERROR_NONE);

  rc = ui_runtime_preview_viewport_get_dimensions(root_dom, &vw, &vh);
  assert(rc == UI_ERROR_NONE);
  assert(vw == 390);
  assert(vh == 844);

  /* Desktop viewport */
  rc = ui_runtime_preview_viewport_set_dimensions(root_dom, 1920, 1080);
  assert(rc == UI_ERROR_NONE);

  rc = ui_runtime_preview_viewport_get_dimensions(root_dom, &vw, &vh);
  assert(rc == UI_ERROR_NONE);
  assert(vw == 1920);
  assert(vh == 1080);

  /* Test validators directly */
  {
    ui_validator_fn vfn = NULL;
    ui_bool_t is_valid = UI_FALSE;
    union ui_signal_payload val;
    int min_limit = 5;
    int max_limit = 10;

    /* Required validator */
    rc = ui_validators_required(&vfn);
    assert(rc == UI_ERROR_NONE && vfn != NULL);
    val.ptr_val = (void *)"hello";
    rc = vfn(NULL, val, NULL, &is_valid);
    assert(rc == UI_ERROR_NONE && is_valid == UI_TRUE);
    val.ptr_val = (void *)"";
    rc = vfn(NULL, val, NULL, &is_valid);
    assert(rc == UI_ERROR_NONE && is_valid == UI_FALSE);

    /* Pattern validator */
    rc = ui_validators_pattern(&vfn);
    assert(rc == UI_ERROR_NONE && vfn != NULL);
    val.ptr_val = (void *)"test@example.com";
    rc = vfn(NULL, val, (void *)"@", &is_valid);
    assert(rc == UI_ERROR_NONE && is_valid == UI_TRUE);
    val.ptr_val = (void *)"invalid_email";
    rc = vfn(NULL, val, (void *)"@", &is_valid);
    assert(rc == UI_ERROR_NONE && is_valid == UI_FALSE);

    /* Min length validator */
    rc = ui_validators_min_length(&vfn);
    assert(rc == UI_ERROR_NONE && vfn != NULL);
    val.ptr_val = (void *)"123456";
    rc = vfn(NULL, val, (void *)&min_limit, &is_valid);
    assert(rc == UI_ERROR_NONE && is_valid == UI_TRUE);
    val.ptr_val = (void *)"123";
    rc = vfn(NULL, val, (void *)&min_limit, &is_valid);
    assert(rc == UI_ERROR_NONE && is_valid == UI_FALSE);

    /* Max length validator */
    rc = ui_validators_max_length(&vfn);
    assert(rc == UI_ERROR_NONE && vfn != NULL);
    val.ptr_val = (void *)"12345";
    rc = vfn(NULL, val, (void *)&max_limit, &is_valid);
    assert(rc == UI_ERROR_NONE && is_valid == UI_TRUE);
    val.ptr_val = (void *)"123456789012345";
    rc = vfn(NULL, val, (void *)&max_limit, &is_valid);
    assert(rc == UI_ERROR_NONE && is_valid == UI_FALSE);
  }

  /* Cleanup */
  rc = ui_dom_node_destroy(root_dom);
  assert(rc == UI_ERROR_NONE);

  rc = ui_dynamic_context_destroy(ctx);
  assert(rc == UI_ERROR_NONE);

  rc = ui_app_state_registry_destroy(app_state);
  assert(rc == UI_ERROR_NONE);

  rc = ui_arena_destroy(arena);
  assert(rc == UI_ERROR_NONE);

  /* Deep/wide > 128-node rollback record expansion + OOM + mid-tree rollback +
   * headless child teardown failure */
  {
    struct ui_runtime_node root_row;
    struct ui_runtime_node child_rows[135];
    struct ui_dom_node *built = NULL;
    int idx;
    int oom_i;

    memset(&root_row, 0, sizeof(root_row));
    root_row.type = (char *)"row";
    memset(child_rows, 0, sizeof(child_rows));
    for (idx = 0; idx < 135; idx++) {
      child_rows[idx].type = (char *)"row";
      if (idx + 1 < 135) {
        child_rows[idx].next_sibling = &child_rows[idx + 1];
      }
    }
    root_row.first_child = &child_rows[0];

    for (oom_i = 0; oom_i < 1200; oom_i++) {
      ui_error_t b_rc;
      built = NULL;
      g_malloc_fail_countdown = oom_i;
      b_rc = ui_runtime_build_tree(&root_row, NULL, NULL, NULL, NULL, NULL,
                                   &built);
      g_malloc_fail_countdown = -1;
      if (b_rc == UI_ERROR_NONE) {
        assert(built != NULL);
        assert(ui_dom_node_destroy(built) == UI_ERROR_NONE);
        break;
      }
    }

    /* Mid-tree rollback with attached button + workflow bridge */
    {
      struct ui_runtime_node mid_root;
      struct ui_runtime_node mid_btn;
      struct ui_runtime_node mid_bad;
      struct ui_runtime_workflow mid_wf;

      memset(&mid_root, 0, sizeof(mid_root));
      memset(&mid_btn, 0, sizeof(mid_btn));
      memset(&mid_bad, 0, sizeof(mid_bad));
      memset(&mid_wf, 0, sizeof(mid_wf));

      mid_wf.event_name = (char *)"on_click";
      mid_btn.type = (char *)"ui_button_base";
      mid_btn.workflows = &mid_wf;
      mid_btn.next_sibling = &mid_bad;
      mid_bad.type = (char *)"nonexistent_bad_widget";
      mid_root.type = (char *)"row";
      mid_root.first_child = &mid_btn;

      built = NULL;
      assert(ui_runtime_build_tree(&mid_root, NULL, NULL, NULL, NULL, NULL,
                                   &built) == UI_ERROR_NOT_FOUND);
      assert(built == NULL);
    }

    /* Headless parent whose orphaned child fails teardown */
    {
      struct ui_component_registry *hl_reg = NULL;
      struct ui_component_vtable vt_hl;
      struct ui_component_vtable vt_ch;
      struct ui_runtime_node hl_parent;
      struct ui_runtime_node hl_child;

      assert(ui_component_registry_create(&hl_reg) == UI_ERROR_NONE);
      memset(&vt_hl, 0, sizeof(vt_hl));
      vt_hl.factory = mock_factory_null_dom;
      vt_hl.destroy = mock_null_dom_destroy;
      assert(ui_component_registry_register(hl_reg, "hl-parent", &vt_hl) ==
             UI_ERROR_NONE);

      memset(&vt_ch, 0, sizeof(vt_ch));
      vt_ch.factory = mock_dom_only_factory;
      vt_ch.destroy = mock_dom_only_fail_destroy;
      assert(ui_component_registry_register(hl_reg, "hl-fail-child", &vt_ch) ==
             UI_ERROR_NONE);

      memset(&hl_parent, 0, sizeof(hl_parent));
      memset(&hl_child, 0, sizeof(hl_child));
      hl_parent.type = (char *)"hl-parent";
      hl_child.type = (char *)"hl-fail-child";
      hl_parent.first_child = &hl_child;

      built = NULL;
      assert(ui_runtime_build_tree(&hl_parent, hl_reg, NULL, NULL, NULL, NULL,
                                   &built) == UI_ERROR_UNKNOWN);
      assert(ui_component_registry_destroy(hl_reg) == UI_ERROR_NONE);
    }

    assert(ui_component_registry_shutdown_default() == UI_ERROR_NONE);
  }

  printf("test_ui_runtime_builder passed\n");
  return 0;
}
