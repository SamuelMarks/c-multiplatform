/**
 * @file ui_component_registry_core.c
 * @brief Core lifecycle, registration, lookup, and default singleton management
 * for the UI component registry.
 */

/* clang-format off */
#include "ui_component_registry_internal.h"
#include "ui_internal_mem.h"
#include <string.h>
#include <stdlib.h>
/* clang-format on */

/** @brief Shared global default component registry singleton. */
static struct ui_component_registry *g_default_registry = NULL;

ui_error_t
ui_component_registry_create(struct ui_component_registry **out_registry) {
  struct ui_component_registry *reg;

  if (!out_registry) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  reg = (struct ui_component_registry *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_component_registry));
  if (!reg) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  reg->head = NULL;
  *out_registry = reg;
  return UI_ERROR_NONE;
}

ui_error_t
ui_component_registry_destroy(struct ui_component_registry *registry) {
  struct ui_registry_entry *curr;

  if (!registry) {
    return UI_ERROR_NONE;
  }

  curr = registry->head;
  while (curr) {
    struct ui_registry_entry *next = curr->next;
    C_MULTIPLATFORM_FREE(curr->type_name);
    C_MULTIPLATFORM_FREE(curr);
    curr = next;
  }

  C_MULTIPLATFORM_FREE(registry);
  return UI_ERROR_NONE;
}

ui_error_t
ui_component_registry_register(struct ui_component_registry *registry,
                               const char *type_name,
                               const struct ui_component_vtable *vtable) {
  struct ui_registry_entry *curr;
  struct ui_registry_entry *entry;
  size_t name_len;

  if (!registry || !type_name || !vtable) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Check for duplicate and update if present */
  curr = registry->head;
  while (curr) {
    if (strcmp(curr->type_name, type_name) == 0) {
      curr->vtable = *vtable;
      return UI_ERROR_NONE;
    }
    curr = curr->next;
  }

  entry = (struct ui_registry_entry *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_registry_entry));
  if (!entry) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  name_len = strlen(type_name);
  entry->type_name = (char *)C_MULTIPLATFORM_MALLOC(name_len + 1);
  if (!entry->type_name) {
    C_MULTIPLATFORM_FREE(entry);
    return UI_ERROR_OUT_OF_MEMORY;
  }

  if (UI_STRCPY(entry->type_name, name_len + 1, type_name) != 0) {
    C_MULTIPLATFORM_FREE(entry->type_name);
    C_MULTIPLATFORM_FREE(entry);
    return UI_ERROR_UNKNOWN;
  }

  entry->vtable = *vtable;
  entry->next = registry->head;
  registry->head = entry;

  return UI_ERROR_NONE;
}

ui_error_t
ui_component_registry_lookup(const struct ui_component_registry *registry,
                             const char *type_name,
                             const struct ui_component_vtable **out_vtable) {
  const struct ui_registry_entry *curr;

  if (!registry || !type_name || !out_vtable) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  curr = registry->head;
  while (curr) {
    if (strcmp(curr->type_name, type_name) == 0) {
      *out_vtable = &curr->vtable;
      return UI_ERROR_NONE;
    }
    curr = curr->next;
  }

  return UI_ERROR_NOT_FOUND;
}

ui_error_t
ui_component_registry_get_default(struct ui_component_registry **out_registry) {
  ui_error_t rc;

  if (!out_registry) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!g_default_registry) {
    rc = ui_component_registry_create(&g_default_registry);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
    rc = ui_component_registry_register_defaults(g_default_registry);
    if (rc != UI_ERROR_NONE) {
      ui_component_registry_destroy(g_default_registry);
      g_default_registry = NULL;
      return rc;
    }
  }

  *out_registry = g_default_registry;
  return UI_ERROR_NONE;
}

ui_error_t ui_component_registry_shutdown_default(void) {
  ui_error_t rc = ui_component_registry_clear_btn_adapters_destroy();

  if (g_default_registry) {
    rc = ui_error_coalesce_destroy(
        rc, ui_component_registry_destroy(g_default_registry));
    g_default_registry = NULL;
  }
  return rc;
}
