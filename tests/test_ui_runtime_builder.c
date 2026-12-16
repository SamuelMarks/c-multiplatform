/**
 * @file test_ui_runtime_builder.c
 * @brief Unit tests for ui_runtime_builder.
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
#include "ui_coercion_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
/* clang-format on */

extern int g_malloc_fail_countdown;

extern int g_rtb_mock_registry_fail;
extern int g_rtb_mock_format_fail;
extern int g_rtb_mock_signal_get_fail;
extern int g_rtb_mock_req_val_fail;
extern int g_rtb_mock_pat_val_fail;
extern int g_rtb_mock_min_val_fail;
extern int g_rtb_mock_max_val_fail;
extern ui_error_t ui_test_rtb_mock_format(char *dest, size_t dest_size,
                                          const char *fmt);

struct mock_comp_instance {
  char last_prop_key[64];
  char last_prop_val[64];
  ui_error_t (*attached_cb)(void *user_data);
  void *attached_ud;
};

static int s_mock_factory_fail = 0;
static int s_mock_set_prop_fail = 0;
static int s_mock_get_cva_fail = 0;
static int s_mock_cva_bind_fail = 0;
static int s_mock_attach_event_fail = 0;
static int s_mock_append_child_called = 0;
static int s_mock_append_child_fail = 0;
static struct mock_comp_instance *s_last_mock_inst = NULL;

static ui_error_t
mock_cva_reg_fail(void *instance,
                  ui_error_t (*callback)(union ui_signal_payload, void *),
                  void *ud) {
  if (instance) {
  }
  if (callback) {
  }
  if (ud) {
  }
  return UI_ERROR_UNKNOWN;
}

static ui_error_t mock_factory_child_with_parent(void **out_instance,
                                                 struct ui_dom_node **out_dom) {
  struct mock_comp_instance *inst;
  struct ui_dom_node *dom = NULL;
  ui_error_t rc;

  inst = (struct mock_comp_instance *)malloc(sizeof(struct mock_comp_instance));
  if (!inst) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(inst, 0, sizeof(*inst));
  s_last_mock_inst = inst;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &dom);
  if (rc != UI_ERROR_NONE) {
    free(inst);
    return rc;
  }
  dom->parent = (struct ui_dom_node *)0x1234;
  *out_instance = inst;
  *out_dom = dom;
  return UI_ERROR_NONE;
}

static ui_error_t mock_factory_null_dom(void **out_instance,
                                        struct ui_dom_node **out_dom) {
  struct mock_comp_instance *inst =
      (struct mock_comp_instance *)malloc(sizeof(struct mock_comp_instance));
  if (!inst) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(inst, 0, sizeof(*inst));
  s_last_mock_inst = inst;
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

static ui_error_t mock_factory(void **out_instance,
                               struct ui_dom_node **out_dom) {
  struct mock_comp_instance *inst;
  struct ui_dom_node *dom = NULL;
  ui_error_t rc;

  if (s_mock_factory_fail) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  inst = (struct mock_comp_instance *)malloc(sizeof(struct mock_comp_instance));
  if (!inst) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(inst, 0, sizeof(*inst));
  s_last_mock_inst = inst;

  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &dom);
  if (rc != UI_ERROR_NONE) {
    free(inst);
    return rc;
  }
  *out_instance = inst;
  *out_dom = dom;
  return UI_ERROR_NONE;
}

static ui_error_t mock_set_prop(void *instance, const char *key,
                                const char *val) {
  struct mock_comp_instance *inst = (struct mock_comp_instance *)instance;
  if (s_mock_set_prop_fail) {
    return UI_ERROR_UNKNOWN;
  }
  if (inst && key && val) {
#if defined(_MSC_VER)
    strncpy_s(inst->last_prop_key, sizeof(inst->last_prop_key), key, _TRUNCATE);
#else
    strncpy(inst->last_prop_key, key, sizeof(inst->last_prop_key) - 1);
#endif
    inst->last_prop_key[sizeof(inst->last_prop_key) - 1] = '\0';
#if defined(_MSC_VER)
    strncpy_s(inst->last_prop_val, sizeof(inst->last_prop_val), val, _TRUNCATE);
#else
    strncpy(inst->last_prop_val, val, sizeof(inst->last_prop_val) - 1);
#endif
    inst->last_prop_val[sizeof(inst->last_prop_val) - 1] = '\0';
  }
  return UI_ERROR_NONE;
}

static ui_error_t mock_get_cva(void *instance,
                               struct ui_control_value_accessor *out_cva) {
  if (instance) {
  }
  if (s_mock_get_cva_fail) {
    return UI_ERROR_UNKNOWN;
  }
  if (out_cva) {
    memset(out_cva, 0, sizeof(*out_cva));
    if (s_mock_cva_bind_fail) {
      out_cva->register_on_change = mock_cva_reg_fail;
    }
  }
  return UI_ERROR_NONE;
}

static ui_error_t mock_attach_event(void *instance, const char *event_name,
                                    ui_error_t (*callback)(void *user_data),
                                    void *user_data) {
  struct mock_comp_instance *inst = (struct mock_comp_instance *)instance;
  if (event_name) {
  }
  if (s_mock_attach_event_fail) {
    return UI_ERROR_UNKNOWN;
  }
  if (inst) {
    inst->attached_cb = callback;
    inst->attached_ud = user_data;
  }
  return UI_ERROR_NONE;
}

static ui_error_t mock_append_child(void *instance, struct ui_dom_node *child) {
  if (instance) {
  }
  if (child) {
  }
  s_mock_append_child_called++;
  if (s_mock_append_child_fail) {
    return UI_ERROR_UNKNOWN;
  }
  return UI_ERROR_NONE;
}

static void run_builder_edge_and_mock_tests(void) {
  struct ui_arena *arena = NULL;
  struct ui_component_registry *custom_reg = NULL;
  struct ui_dynamic_context *ctx = NULL;
  struct ui_app_state_registry *app_state = NULL;
  struct ui_component_vtable vt;
  struct ui_component_vtable vt_no_append;
  struct ui_runtime_node node;
  struct ui_runtime_node child_node;
  struct ui_runtime_prop prop;
  struct ui_runtime_binding b_cva;
  struct ui_runtime_binding b_text;
  struct ui_runtime_binding b_dis;
  struct ui_runtime_binding b_vis;
  struct ui_runtime_validator_def v_req, v_pat, v_pat_null, v_min, v_max;
  struct ui_runtime_workflow wf;
  struct ui_form_builder *fb = NULL;
  ui_form_group_t *fg = NULL;
  struct ui_signal *sig_str = NULL;
  struct ui_signal *sig_int = NULL;
  struct ui_signal *sig_true = NULL;
  struct ui_signal *sig_false = NULL;
  union ui_signal_payload p;
  struct ui_dom_node *dom = NULL;
  struct ui_dom_node *test_dom = NULL;
  int w = 0, h = 0;
  ui_error_t rc;

  rc = ui_arena_create(65536, &arena);
  assert(rc == UI_ERROR_NONE);
  rc = ui_dynamic_context_create(arena, &ctx);
  assert(rc == UI_ERROR_NONE);
  rc = ui_app_state_registry_create(arena, &app_state);
  assert(rc == UI_ERROR_NONE);

  /* Setup form group and control for CVA testing */
  rc = ui_form_builder_create(arena, &fb);
  assert(rc == UI_ERROR_NONE);
  rc = ui_form_builder_group_start(fb, "profile");
  assert(rc == UI_ERROR_NONE);
  p.ptr_val = (void *)"val";
  rc = ui_form_builder_control(fb, "field", p, UI_SIGNAL_TYPE_POINTER, NULL,
                               NULL);
  assert(rc == UI_ERROR_NONE);
  rc = ui_form_builder_group_end(fb);
  assert(rc == UI_ERROR_NONE);
  rc = ui_form_builder_build(fb, &fg);
  assert(rc == UI_ERROR_NONE);
  rc = ui_dynamic_context_register_form_group(ctx, "profile", fg);
  assert(rc == UI_ERROR_NONE);

  /* Setup signals for text, disabled, visibility testing */
  p.ptr_val = (void *)"hello_string";
  rc = ui_signal_create(arena, p, UI_SIGNAL_TYPE_POINTER, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig_str);
  assert(rc == UI_ERROR_NONE);
  rc = ui_dynamic_context_register_signal(ctx, "sig_str", sig_str);
  assert(rc == UI_ERROR_NONE);

  p.int_val = 12345;
  p.ptr_val = NULL;
  rc = ui_signal_create(arena, p, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig_int);
  assert(rc == UI_ERROR_NONE);
  rc = ui_dynamic_context_register_signal(ctx, "sig_int", sig_int);
  assert(rc == UI_ERROR_NONE);

  p.bool_val = UI_TRUE;
  rc = ui_signal_create(arena, p, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig_true);
  assert(rc == UI_ERROR_NONE);
  rc = ui_dynamic_context_register_signal(ctx, "sig_true", sig_true);
  assert(rc == UI_ERROR_NONE);

  p.bool_val = UI_FALSE;
  rc = ui_signal_create(arena, p, UI_SIGNAL_TYPE_BOOL, NULL, NULL,
                        UI_SIGNAL_MODE_SINGLE_THREADED, &sig_false);
  assert(rc == UI_ERROR_NONE);
  rc = ui_dynamic_context_register_signal(ctx, "sig_false", sig_false);
  assert(rc == UI_ERROR_NONE);

  /* Register mock widget in custom registry */
  rc = ui_component_registry_create(&custom_reg);
  assert(rc == UI_ERROR_NONE);

  memset(&vt, 0, sizeof(vt));
  vt.factory = mock_factory;
  vt.set_prop = mock_set_prop;
  vt.get_cva = mock_get_cva;
  vt.attach_event = mock_attach_event;
  vt.append_child = mock_append_child;
  rc = ui_component_registry_register(custom_reg, "mock-widget", &vt);
  assert(rc == UI_ERROR_NONE);

  memset(&vt_no_append, 0, sizeof(vt_no_append));
  vt_no_append.factory = mock_factory;
  vt_no_append.set_prop = mock_set_prop;
  rc = ui_component_registry_register(custom_reg, "mock-widget-no-append",
                                      &vt_no_append);
  assert(rc == UI_ERROR_NONE);

  {
    struct ui_component_vtable vt_child_parent;
    memset(&vt_child_parent, 0, sizeof(vt_child_parent));
    vt_child_parent.factory = mock_factory_child_with_parent;
    rc = ui_component_registry_register(custom_reg, "child-with-parent",
                                        &vt_child_parent);
    assert(rc == UI_ERROR_NONE);
  }

  /* Base node setup */
  memset(&node, 0, sizeof(node));
  node.type = (char *)"mock-widget";
  node.id = (char *)"my_mock";

  /* 1. NULL parameter checks */
  rc =
      ui_runtime_build_tree(NULL, custom_reg, ctx, app_state, NULL, NULL, &dom);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             NULL);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);

  /* 2. Passing registry == NULL (uses default registry) */
  rc = ui_runtime_build_tree(&node, NULL, ctx, app_state, NULL, NULL, &dom);
  /* "mock-widget" is not in default registry, returns NOT_FOUND */
  assert(rc == UI_ERROR_NOT_FOUND);

  /* 3. Unknown type */
  node.type = (char *)"non_existent_widget_type";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NOT_FOUND);
  node.type = (char *)"mock-widget";

  /* 4. Factory failure */
  s_mock_factory_fail = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_OUT_OF_MEMORY);
  s_mock_factory_fail = 0;

  /* 5. Node with id == NULL */
  node.id = NULL;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);
  node.id = (char *)"my_mock";

  /* 6. Static property: success & failure */
  memset(&prop, 0, sizeof(prop));
  prop.key = (char *)"custom_key";
  prop.val = (char *)"custom_val";
  node.props = &prop;

  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  s_mock_set_prop_fail = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_UNKNOWN);
  s_mock_set_prop_fail = 0;
  node.props = NULL;

  /* 7. Dynamic binding CVA: success, get_cva fail, resolve fail, and validators
   */
  memset(&b_cva, 0, sizeof(b_cva));
  b_cva.type = UI_RUNTIME_BINDING_CVA;
  b_cva.source_path = (char *)"profile.field";
  node.bindings = &b_cva;

  /* Setup all 4 validator types */
  memset(&v_req, 0, sizeof(v_req));
  memset(&v_pat, 0, sizeof(v_pat));
  memset(&v_pat_null, 0, sizeof(v_pat_null));
  memset(&v_min, 0, sizeof(v_min));
  memset(&v_max, 0, sizeof(v_max));

  v_req.type = UI_RUNTIME_VALIDATOR_REQUIRED;
  v_req.next = &v_pat;
  v_pat.type = UI_RUNTIME_VALIDATOR_PATTERN;
  v_pat.param = (char *)"^[0-9]+$";
  v_pat.next = &v_pat_null;
  v_pat_null.type = UI_RUNTIME_VALIDATOR_PATTERN;
  v_pat_null.param = NULL;
  v_pat_null.next = &v_min;
  v_min.type = UI_RUNTIME_VALIDATOR_MIN_LENGTH;
  v_min.int_param = 2;
  v_min.next = &v_max;
  v_max.type = UI_RUNTIME_VALIDATOR_MAX_LENGTH;
  v_max.int_param = 100;
  node.validators = &v_req;

  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);
  node.validators = NULL;

  /* get_cva fail */
  s_mock_get_cva_fail = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_UNKNOWN);
  s_mock_get_cva_fail = 0;

  /* resolve_form_control fail */
  b_cva.source_path = (char *)"nonexistent.field";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc != UI_ERROR_NONE);
  node.bindings = NULL;

  /* 8. Text binding: string, int, missing */
  memset(&b_text, 0, sizeof(b_text));
  b_text.type = UI_RUNTIME_BINDING_TEXT;

  b_text.source_path = (char *)"sig_str";
  node.bindings = &b_text;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  b_text.source_path = (char *)"sig_int";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  b_text.source_path = (char *)"missing_signal";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc != UI_ERROR_NONE);
  node.bindings = NULL;

  /* 9. Disabled binding: true, false, missing */
  memset(&b_dis, 0, sizeof(b_dis));
  b_dis.type = UI_RUNTIME_BINDING_DISABLED;

  b_dis.source_path = (char *)"sig_true";
  node.bindings = &b_dis;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  b_dis.source_path = (char *)"sig_false";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  b_dis.source_path = (char *)"missing_signal";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc != UI_ERROR_NONE);
  node.bindings = NULL;

  /* 10. Visibility binding: true, false, missing */
  memset(&b_vis, 0, sizeof(b_vis));
  b_vis.type = UI_RUNTIME_BINDING_VISIBILITY;

  b_vis.source_path = (char *)"sig_true";
  node.bindings = &b_vis;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  b_vis.source_path = (char *)"sig_false";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  b_vis.source_path = (char *)"missing_signal";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc != UI_ERROR_NONE);
  node.bindings = NULL;

  /* 11. Workflow events: success, attach_event fail, OOM */
  memset(&wf, 0, sizeof(wf));
  wf.event_name = (char *)"on_click";
  node.workflows = &wf;

  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  assert(s_last_mock_inst != NULL);
  assert(s_last_mock_inst->attached_cb != NULL);

  /* Trigger bridge callback */
  rc = s_last_mock_inst->attached_cb(s_last_mock_inst->attached_ud);
  assert(rc == UI_ERROR_NONE);
  rc = s_last_mock_inst->attached_cb(NULL);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  {
    void *dummy_bridge = NULL;
    void *ptr_bridge = &dummy_bridge;
    rc = s_last_mock_inst->attached_cb(ptr_bridge);
    assert(rc == UI_ERROR_INVALID_ARGUMENT);
  }
  ui_dom_node_destroy(dom);

  /* attach_event failure */
  s_mock_attach_event_fail = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_UNKNOWN);
  s_mock_attach_event_fail = 0;

  /* OOM allocating bridge */
  node.id = NULL;
  g_malloc_fail_countdown = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;
  node.id = (char *)"my_mock";
  node.workflows = NULL;

  /* Additional branch coverage tests */

  /* Component with no factory */
  {
    struct ui_component_vtable vt_no_fac;
    memset(&vt_no_fac, 0, sizeof(vt_no_fac));
    rc = ui_component_registry_register(custom_reg, "no-factory", &vt_no_fac);
    assert(rc == UI_ERROR_NONE);
    node.type = (char *)"no-factory";
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_NOT_FOUND);
    node.type = (char *)"mock-widget";
  }

  /* Component with null dom_root from factory */
  {
    struct ui_component_vtable vt_null_dom;
    memset(&vt_null_dom, 0, sizeof(vt_null_dom));
    vt_null_dom.factory = mock_factory_null_dom;
    rc = ui_component_registry_register(custom_reg, "null-dom-widget",
                                        &vt_null_dom);
    assert(rc == UI_ERROR_NONE);
    node.type = (char *)"null-dom-widget";
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_NONE);
    assert(dom == NULL);
    node.type = (char *)"mock-widget";
  }

  /* id attribute setting OOM */
  g_malloc_fail_countdown = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc != UI_ERROR_NONE);
  g_malloc_fail_countdown = -1;

  /* vtable with set_prop == NULL */
  {
    struct ui_component_vtable vt_no_prop;
    memset(&vt_no_prop, 0, sizeof(vt_no_prop));
    vt_no_prop.factory = mock_factory;
    rc = ui_component_registry_register(custom_reg, "no-prop-widget",
                                        &vt_no_prop);
    assert(rc == UI_ERROR_NONE);
    node.type = (char *)"no-prop-widget";
    node.props = &prop;
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_NONE);
    ui_dom_node_destroy(dom);
    node.props = NULL;
    node.type = (char *)"mock-widget";
  }

  /* CVA with get_cva == NULL */
  {
    node.type = (char *)"no-prop-widget";
    node.bindings = &b_cva;
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_NONE);
    ui_dom_node_destroy(dom);
    node.type = (char *)"mock-widget";
    node.bindings = NULL;
  }

  /* CVA with ctx == NULL */
  node.bindings = &b_cva;
  rc = ui_runtime_build_tree(&node, custom_reg, NULL, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);
  node.bindings = NULL;

  /* CVA bind failure */
  b_cva.source_path = (char *)"profile.field";
  s_mock_cva_bind_fail = 1;
  node.bindings = &b_cva;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_UNKNOWN);
  s_mock_cva_bind_fail = 0;
  node.bindings = NULL;

  /* Validator failures when ctrl->arena is NULL */
  {
    ui_form_control_t *ctrl_ptr = NULL;
    struct ui_arena *saved_arena;
    rc = ui_dynamic_context_resolve_form_control(ctx, "profile.field",
                                                 &ctrl_ptr);
    assert(rc == UI_ERROR_NONE);

    saved_arena = *(struct ui_arena **)ctrl_ptr;

    node.bindings = &b_cva;

    node.validators = &v_req;
    v_req.next = NULL;
    *(struct ui_arena **)ctrl_ptr = NULL;
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_INVALID_ARGUMENT);
    *(struct ui_arena **)ctrl_ptr = saved_arena;

    node.validators = &v_pat;
    v_pat.next = NULL;
    *(struct ui_arena **)ctrl_ptr = NULL;
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_INVALID_ARGUMENT);
    *(struct ui_arena **)ctrl_ptr = saved_arena;

    node.validators = &v_min;
    v_min.next = NULL;
    *(struct ui_arena **)ctrl_ptr = NULL;
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_INVALID_ARGUMENT);
    *(struct ui_arena **)ctrl_ptr = saved_arena;

    node.validators = &v_max;
    v_max.next = NULL;
    *(struct ui_arena **)ctrl_ptr = NULL;
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_INVALID_ARGUMENT);
    *(struct ui_arena **)ctrl_ptr = saved_arena;

    node.validators = NULL;
    node.bindings = NULL;
  }

  /* Text binding with ctx == NULL */
  node.bindings = &b_text;
  b_text.source_path = (char *)"sig_str";
  rc = ui_runtime_build_tree(&node, custom_reg, NULL, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  /* Text binding with set_prop == NULL */
  node.type = (char *)"no-prop-widget";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);
  node.type = (char *)"mock-widget";

  /* Text binding set_prop failure (both string and int) */
  s_mock_set_prop_fail = 1;
  b_text.source_path = (char *)"sig_str";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_UNKNOWN);
  b_text.source_path = (char *)"sig_int";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_UNKNOWN);
  s_mock_set_prop_fail = 0;
  node.bindings = NULL;

  /* Disabled binding with ctx == NULL */
  node.bindings = &b_dis;
  b_dis.source_path = (char *)"sig_true";
  rc = ui_runtime_build_tree(&node, custom_reg, NULL, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  /* Disabled binding with set_prop == NULL */
  node.type = (char *)"no-prop-widget";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);
  node.type = (char *)"mock-widget";

  /* Disabled binding set_prop failure */
  s_mock_set_prop_fail = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_UNKNOWN);
  s_mock_set_prop_fail = 0;
  node.bindings = NULL;

  /* Visibility binding with ctx == NULL */
  node.bindings = &b_vis;
  b_vis.source_path = (char *)"sig_false";
  rc = ui_runtime_build_tree(&node, custom_reg, NULL, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  /* Visibility binding with dom_root == NULL */
  node.type = (char *)"null-dom-widget";
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  assert(dom == NULL);
  node.type = (char *)"mock-widget";

  /* Visibility binding set_attribute failure */
  node.id = NULL;
  g_malloc_fail_countdown = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;
  node.id = (char *)"my_mock";
  node.bindings = NULL;

  /* Workflow with attach_event == NULL */
  node.type = (char *)"no-prop-widget";
  node.workflows = &wf;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);
  node.type = (char *)"mock-widget";
  node.workflows = NULL;

  /* Children: child_dom == NULL */
  memset(&child_node, 0, sizeof(child_node));
  child_node.type = (char *)"null-dom-widget";
  node.first_child = &child_node;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);
  node.first_child = NULL;

  /* Children: vtable->append_child success & failure */
  memset(&child_node, 0, sizeof(child_node));
  child_node.type = (char *)"mock-widget";
  node.type = (char *)"mock-widget";
  node.first_child = &child_node;
  s_mock_append_child_called = 0;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  assert(s_mock_append_child_called > 0);
  ui_dom_node_destroy(dom);

  s_mock_append_child_fail = 1;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_UNKNOWN);
  s_mock_append_child_fail = 0;
  node.first_child = NULL;

  /* Children: parent dom_root == NULL without append_child */
  node.type = (char *)"null-dom-widget";
  child_node.type = (char *)"mock-widget";
  node.first_child = &child_node;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  assert(dom == NULL);
  node.type = (char *)"mock-widget";
  node.first_child = NULL;

  /* Children: parent dom_root != NULL without append_child (calls
   * ui_dom_node_append_child) */
  node.type = (char *)"mock-widget-no-append";
  child_node.type = (char *)"mock-widget";
  node.first_child = &child_node;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NONE);
  ui_dom_node_destroy(dom);

  /* Children: ui_dom_node_append_child failure when child already has parent */
  memset(&child_node, 0, sizeof(child_node));
  child_node.type = (char *)"child-with-parent";
  node.first_child = &child_node;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  node.first_child = NULL;
  node.type = (char *)"mock-widget";

  /* Children: child node build error */
  child_node.type = (char *)"non_existent_child_type";
  node.first_child = &child_node;
  rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                             &dom);
  assert(rc == UI_ERROR_NOT_FOUND);
  node.first_child = NULL;

  /* Rollback after custom vtable->append_child (was_attached == 1 with
   * dom_root->parent == NULL) and rollback of headless widget without vtable
   * destroy (vtable->destroy == NULL with dom_root == NULL) */
  {
    struct ui_runtime_node sib_bad;
    memset(&child_node, 0, sizeof(child_node));
    memset(&sib_bad, 0, sizeof(sib_bad));
    child_node.type = (char *)"mock-widget";
    child_node.next_sibling = &sib_bad;
    sib_bad.type = (char *)"non_existent_child_type";
    node.type = (char *)"mock-widget";
    node.first_child = &child_node;
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_NOT_FOUND);

    node.type = (char *)"null-dom-widget";
    node.first_child = &sib_bad;
    s_last_mock_inst = NULL;
    rc = ui_runtime_build_tree(&node, custom_reg, ctx, app_state, NULL, NULL,
                               &dom);
    assert(rc == UI_ERROR_NOT_FOUND);
    if (s_last_mock_inst) {
      free(s_last_mock_inst);
      s_last_mock_inst = NULL;
    }
    node.type = (char *)"mock-widget";
    node.first_child = NULL;
  }

  /* 13. Preview viewport edge cases */
  rc = ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &test_dom);
  assert(rc == UI_ERROR_NONE);

  /* Viewport dimension setting OOM */
  g_malloc_fail_countdown = 0;
  rc = ui_runtime_preview_viewport_set_dimensions(test_dom, 100, 100);
  assert(rc == UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = 1;
  rc = ui_runtime_preview_viewport_set_dimensions(test_dom, 100, 100);
  assert(rc == UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = 3;
  rc = ui_runtime_preview_viewport_set_dimensions(test_dom, 100, 100);
  assert(rc == UI_ERROR_OUT_OF_MEMORY);
  g_malloc_fail_countdown = -1;

  rc = ui_runtime_preview_viewport_set_dimensions(NULL, 100, 100);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  rc = ui_runtime_preview_viewport_set_dimensions(test_dom, 0, 100);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  rc = ui_runtime_preview_viewport_set_dimensions(test_dom, -1, 100);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  rc = ui_runtime_preview_viewport_set_dimensions(test_dom, 100, 0);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  rc = ui_runtime_preview_viewport_set_dimensions(test_dom, 100, -1);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);

  rc = ui_runtime_preview_viewport_get_dimensions(NULL, &w, &h);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  rc = ui_runtime_preview_viewport_get_dimensions(test_dom, NULL, &h);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);
  rc = ui_runtime_preview_viewport_get_dimensions(test_dom, &w, NULL);
  assert(rc == UI_ERROR_INVALID_ARGUMENT);

  /* Missing attributes */
  rc = ui_runtime_preview_viewport_get_dimensions(test_dom, &w, &h);
  assert(rc == UI_ERROR_NOT_FOUND);

  rc = ui_dom_node_set_attribute(test_dom, "data-viewport-width", "500");
  assert(rc == UI_ERROR_NONE);
  rc = ui_runtime_preview_viewport_get_dimensions(test_dom, &w, &h);
  assert(rc == UI_ERROR_NOT_FOUND);

  /* Non-numeric values */
  rc = ui_dom_node_set_attribute(test_dom, "data-viewport-height", "invalid");
  assert(rc == UI_ERROR_NONE);
  rc = ui_runtime_preview_viewport_get_dimensions(test_dom, &w, &h);
  assert(rc != UI_ERROR_NONE);

  rc = ui_dom_node_set_attribute(test_dom, "data-viewport-width", "invalid");
  assert(rc == UI_ERROR_NONE);
  rc = ui_runtime_preview_viewport_get_dimensions(test_dom, &w, &h);
  assert(rc != UI_ERROR_NONE);

  ui_dom_node_destroy(test_dom);

  ui_dynamic_context_destroy(ctx);
  ui_app_state_registry_destroy(app_state);
  ui_component_registry_destroy(custom_reg);
  ui_arena_destroy(arena);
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

  /* Test mock failures */
  {
    struct ui_arena *mock_arena = NULL;
    struct ui_runtime_node *node = NULL;
    struct ui_dom_node *out_dom = NULL;
    struct ui_runtime_validator_def val_req;
    struct ui_runtime_validator_def val_pat;
    struct ui_runtime_validator_def val_min;
    struct ui_runtime_validator_def val_max;
    struct ui_runtime_binding bind_cva;
    struct ui_runtime_binding bind_text;
    struct ui_runtime_binding bind_dis;
    struct ui_runtime_binding bind_vis;
    struct ui_dynamic_context *mock_ctx = NULL;
    struct ui_app_state_registry *mock_app = NULL;
    struct ui_form_builder *fb = NULL;
    ui_form_group_t *fg = NULL;
    struct ui_signal *sig_val = NULL;
    union ui_signal_payload sp;
    struct ui_dom_node *vp_dom = NULL;

    assert(ui_arena_create(32768, &mock_arena) == UI_ERROR_NONE);
    assert(ui_dynamic_context_create(mock_arena, &mock_ctx) == UI_ERROR_NONE);
    assert(ui_app_state_registry_create(mock_arena, &mock_app) ==
           UI_ERROR_NONE);

    /* 1. ui_component_registry_get_default failure when registry == NULL */
    if (ui_arena_alloc(mock_arena, sizeof(struct ui_runtime_node), 8,
                       (void **)&node) != UI_ERROR_NONE) {
      node = NULL;
    }
    memset(node, 0, sizeof(struct ui_runtime_node));
    node->type = (char *)"ui_button_base";

    g_rtb_mock_registry_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_registry_fail = 0;

    /* Setup CVA node with validators */
    assert(ui_form_builder_create(mock_arena, &fb) == UI_ERROR_NONE);
    assert(ui_form_builder_group_start(fb, "u") == UI_ERROR_NONE);
    sp.ptr_val = (void *)"abc";
    assert(ui_form_builder_control(fb, "c", sp, UI_SIGNAL_TYPE_POINTER, NULL,
                                   NULL) == UI_ERROR_NONE);
    assert(ui_form_builder_group_end(fb) == UI_ERROR_NONE);
    assert(ui_form_builder_build(fb, &fg) == UI_ERROR_NONE);
    assert(ui_dynamic_context_register_form_group(mock_ctx, "u", fg) ==
           UI_ERROR_NONE);

    memset(&bind_cva, 0, sizeof(bind_cva));
    bind_cva.type = UI_RUNTIME_BINDING_CVA;
    bind_cva.source_path = (char *)"u.c";

    memset(&val_req, 0, sizeof(val_req));
    val_req.type = UI_RUNTIME_VALIDATOR_REQUIRED;

    memset(&val_pat, 0, sizeof(val_pat));
    val_pat.type = UI_RUNTIME_VALIDATOR_PATTERN;
    val_pat.param = (char *)"[0-9]+";

    memset(&val_min, 0, sizeof(val_min));
    val_min.type = UI_RUNTIME_VALIDATOR_MIN_LENGTH;
    val_min.int_param = 3;

    memset(&val_max, 0, sizeof(val_max));
    val_max.type = UI_RUNTIME_VALIDATOR_MAX_LENGTH;
    val_max.int_param = 10;

    node->type = (char *)"ui_input_base";
    node->bindings = &bind_cva;

    /* Fail required validator getter */
    node->validators = &val_req;
    g_rtb_mock_req_val_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_req_val_fail = 0;

    /* Fail pattern validator getter */
    node->validators = &val_pat;
    g_rtb_mock_pat_val_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_pat_val_fail = 0;

    /* Fail min_length validator getter */
    node->validators = &val_min;
    g_rtb_mock_min_val_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_min_val_fail = 0;

    /* Fail max_length validator getter */
    node->validators = &val_max;
    g_rtb_mock_max_val_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_max_val_fail = 0;

    node->validators = NULL;

    /* Test signal get fail for BINDING_TEXT */
    sp.int_val = 42;
    assert(ui_signal_create(mock_arena, sp, UI_SIGNAL_TYPE_INT32, NULL, NULL,
                            UI_SIGNAL_MODE_SINGLE_THREADED,
                            &sig_val) == UI_ERROR_NONE);
    assert(ui_dynamic_context_register_signal(mock_ctx, "sig42", sig_val) ==
           UI_ERROR_NONE);

    memset(&bind_text, 0, sizeof(bind_text));
    bind_text.type = UI_RUNTIME_BINDING_TEXT;
    bind_text.source_path = (char *)"sig42";
    node->type = (char *)"ui_button_base";
    node->bindings = &bind_text;

    g_rtb_mock_signal_get_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_signal_get_fail = 0;

    /* Test format fail for BINDING_TEXT */
    sp.ptr_val = NULL;
    sp.int_val = 0;
    assert(ui_signal_set(sig_val, sp) == UI_ERROR_NONE);
    g_rtb_mock_format_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_format_fail = 0;

    /* Test signal get fail for BINDING_DISABLED */
    memset(&bind_dis, 0, sizeof(bind_dis));
    bind_dis.type = UI_RUNTIME_BINDING_DISABLED;
    bind_dis.source_path = (char *)"sig42";
    node->bindings = &bind_dis;

    g_rtb_mock_signal_get_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_signal_get_fail = 0;

    /* Test signal get fail for BINDING_VISIBILITY */
    memset(&bind_vis, 0, sizeof(bind_vis));
    bind_vis.type = UI_RUNTIME_BINDING_VISIBILITY;
    bind_vis.source_path = (char *)"sig42";
    node->bindings = &bind_vis;

    g_rtb_mock_signal_get_fail = 1;
    assert(ui_runtime_build_tree(node, NULL, mock_ctx, mock_app, NULL, NULL,
                                 &out_dom) == UI_ERROR_UNKNOWN);
    g_rtb_mock_signal_get_fail = 0;

    /* Test viewport dimension mock format failures */
    assert(ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, &vp_dom) ==
           UI_ERROR_NONE);

    /* Call 1 fail: style_buf */
    g_rtb_mock_format_fail = 1;
    assert(ui_runtime_preview_viewport_set_dimensions(vp_dom, 100, 100) ==
           UI_ERROR_UNKNOWN);
    g_rtb_mock_format_fail = 0;

    /* Call 2 fail: w_buf */
    g_rtb_mock_format_fail = 2;
    assert(ui_runtime_preview_viewport_set_dimensions(vp_dom, 100, 100) ==
           UI_ERROR_UNKNOWN);
    g_rtb_mock_format_fail = 0;

    /* Call 3 fail: h_buf */
    g_rtb_mock_format_fail = 3;
    assert(ui_runtime_preview_viewport_set_dimensions(vp_dom, 100, 100) ==
           UI_ERROR_UNKNOWN);
    g_rtb_mock_format_fail = 0;

    /* Exercise mock_rtb_format invalid arguments and bounds */
    {
      char small_buf[2];
      assert(ui_test_rtb_mock_format(NULL, 10, "test") ==
             UI_ERROR_INVALID_ARGUMENT);
      assert(ui_test_rtb_mock_format(small_buf, 0, "test") ==
             UI_ERROR_INVALID_ARGUMENT);
      assert(ui_test_rtb_mock_format(small_buf, sizeof(small_buf), NULL) ==
             UI_ERROR_INVALID_ARGUMENT);
      assert(ui_test_rtb_mock_format(small_buf, sizeof(small_buf),
                                     "too_long_string") ==
             UI_ERROR_OUT_OF_BOUNDS);
    }

    ui_dom_node_destroy(vp_dom);
    ui_dynamic_context_destroy(mock_ctx);
    ui_app_state_registry_destroy(mock_app);
    ui_arena_destroy(mock_arena);
  }

  run_builder_edge_and_mock_tests();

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
