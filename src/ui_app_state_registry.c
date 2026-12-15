/**
 * @file ui_app_state_registry.c
 * @brief Application state registry adapter backed by c-frontend-core
 * (cfc/state_registry.h).
 */

/* clang-format off */
#include <stdlib.h>
#include <string.h>
#include "../include/ui_app_state_registry.h"
#include "ui_internal_mem.h"
/* clang-format on */

/**
 * @struct ui_reg_sig_map
 * @brief Associates a cfc_signal_t stored inside cfc_state_registry_t with its
 * owning ui_signal_t wrapper and tracks auto-created signals.
 */
struct ui_reg_sig_map {
  cfc_signal_t *cfc_sig; /**< Underlying cfc signal registered in cfc_reg. */
  ui_signal_t *ui_sig;   /**< UI signal handle returned by get_signal. */
  int owned_by_reg; /**< Non-zero if auto-created by set_value on heap reg. */
};

/**
 * @struct ui_app_state_registry
 * @brief Thin adapter wrapping cfc_state_registry_t.
 */
struct ui_app_state_registry {
  cfc_state_registry_t *cfc_reg; /**< Underlying c-frontend-core registry. */
  struct ui_arena *arena;        /**< Optional owning arena. */
  cfc_allocator_t alloc;       /**< Effective cfc allocator (arena or heap). */
  struct ui_reg_sig_map *maps; /**< Signal handle mapping array. */
  size_t maps_count;           /**< Active count in maps[]. */
  size_t maps_cap;             /**< Capacity of maps[]. */
};

/** @brief Global singleton UI state registry wrapper. */
static struct ui_app_state_registry *g_global_app_state = NULL;

/**
 * @brief Unregisters a known-present key from `cfc_reg` during replacement or
 * OOM rollback.
 *
 * @param cfc_reg Validated non-NULL `cfc_state_registry_t *`.
 * @param key Known-registered non-empty key string.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_reg_unreg_known_destroy(cfc_state_registry_t *cfc_reg,
                                             const char *key) {
  return ui_error_map_cfc(cfc_state_registry_unregister_signal(cfc_reg, key));
}

/**
 * @brief Populates a `cfc_allocator_t` vtable from a validated non-NULL arena.
 *
 * @param arena Non-NULL arena handle.
 * @param out_alloc Non-NULL output allocator vtable.
 * @return UI_ERROR_NONE.
 */
static ui_error_t ui_reg_arena_vtable_destroy(struct ui_arena *arena,
                                              cfc_allocator_t *out_alloc) {
  return ui_arena_as_cfc_allocator(arena, out_alloc);
}

/**
 * @brief Arena/destroy cleanup releasing cfc_state_registry_t resources and any
 * auto-created heap signals.
 *
 * @param user_data Pointer to struct ui_app_state_registry.
 * @return UI_ERROR_NONE on success.
 */
static ui_error_t ui_app_state_registry_cleanup_destroy(void *user_data) {
  struct ui_app_state_registry *reg = (struct ui_app_state_registry *)user_data;
  ui_error_t rc = UI_ERROR_NONE;
  size_t i;

  if (!reg->cfc_reg) {
    return UI_ERROR_NONE;
  }

  for (i = 0; i < reg->maps_count; ++i) {
    if (reg->maps[i].owned_by_reg) {
      ui_signal_t *owned_sig = reg->maps[i].ui_sig;
      reg->maps[i].ui_sig = NULL;
      rc = ui_error_coalesce_destroy(rc, ui_signal_destroy(owned_sig));
    }
  }
  reg->maps_count = 0;

  if (reg->maps) {
    void *buf = reg->maps;
    reg->maps = NULL;
    reg->maps_cap = 0;
    rc = ui_error_coalesce_cfc_destroy(rc, cfc_alloc_free(&reg->alloc, &buf));
  }

  rc = ui_error_coalesce_cfc_destroy(rc,
                                     cfc_state_registry_destroy(&reg->cfc_reg));
  return rc;
}

/**
 * @brief Records or updates a (cfc_sig -> ui_sig) mapping entry in reg->maps.
 *
 * @param reg Non-NULL registry.
 * @param cfc_sig Non-NULL cfc signal handle.
 * @param ui_sig Non-NULL UI signal handle.
 * @param owned_by_reg Non-zero when auto-created by set_value on a heap reg.
 * @return UI_ERROR_NONE on success, or UI_ERROR_OUT_OF_MEMORY.
 */
static ui_error_t ui_reg_record_map(struct ui_app_state_registry *reg,
                                    cfc_signal_t *cfc_sig, ui_signal_t *ui_sig,
                                    int owned_by_reg) {
  size_t i;
  size_t new_cap;
  void *new_arr = NULL;
  cfc_error_e cfc_rc;

  for (i = 0; i < reg->maps_count; ++i) {
    if (reg->maps[i].cfc_sig == cfc_sig) {
      reg->maps[i].ui_sig = ui_sig;
      return UI_ERROR_NONE;
    }
  }

  if (reg->maps_count == reg->maps_cap) {
    new_cap = (reg->maps_cap == 0) ? 8 : (reg->maps_cap * 2);
    cfc_rc =
        cfc_alloc_realloc(&reg->alloc, reg->maps,
                          new_cap * sizeof(struct ui_reg_sig_map), &new_arr);
    if (cfc_rc != CFC_OK) {
      return ui_error_map_cfc(cfc_rc);
    }
    reg->maps = (struct ui_reg_sig_map *)new_arr;
    reg->maps_cap = new_cap;
  }

  reg->maps[reg->maps_count].cfc_sig = cfc_sig;
  reg->maps[reg->maps_count].ui_sig = ui_sig;
  reg->maps[reg->maps_count].owned_by_reg = owned_by_reg;
  reg->maps_count += 1;
  return UI_ERROR_NONE;
}

/**
 * @brief Internal registration helper supporting owned_by_reg tagging.
 *
 * @param registry Non-NULL registry.
 * @param key Non-empty key string.
 * @param signal Non-NULL UI signal.
 * @param owned_by_reg Non-zero when auto-created on heap registry.
 * @return UI_ERROR_NONE on success, or an error code.
 */
static ui_error_t
ui_reg_register_internal(struct ui_app_state_registry *registry,
                         const char *key, struct ui_signal *signal,
                         int owned_by_reg) {
  cfc_signal_t *cfc_sig = NULL;
  ui_error_t rc;
  cfc_error_e cfc_rc;

  rc = ui_signal_get_cfc(signal, &cfc_sig);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  cfc_rc = cfc_state_registry_register_signal(registry->cfc_reg, key, cfc_sig);
  if (cfc_rc != CFC_OK) {
    cfc_error_e rereg_rc;
    if (cfc_rc != CFC_ERR_CONFLICT) {
      return ui_error_map_cfc(cfc_rc);
    }
    ui_reg_unreg_known_destroy(registry->cfc_reg, key);
    rereg_rc =
        cfc_state_registry_register_signal(registry->cfc_reg, key, cfc_sig);
    if (rereg_rc != CFC_OK) {
      return ui_error_map_cfc(rereg_rc);
    }
  }

  rc = ui_reg_record_map(registry, cfc_sig, signal, owned_by_reg);
  if (rc != UI_ERROR_NONE) {
    ui_reg_unreg_known_destroy(registry->cfc_reg, key);
    return rc;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Creates a new application state registry backed by
 * `cfc_state_registry_t`.
 *
 * @param arena Memory arena to allocate from (or NULL for default heap).
 * @param out_registry Non-NULL output pointer receiving allocated registry.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t
ui_app_state_registry_create(struct ui_arena *arena,
                             struct ui_app_state_registry **out_registry) {
  struct ui_app_state_registry *reg = NULL;
  ui_error_t rc = UI_ERROR_NONE;

  if (!out_registry) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_registry = NULL;

  if (arena) {
    void *raw = NULL;
    rc = ui_arena_alloc(arena, sizeof(struct ui_app_state_registry),
                        sizeof(void *), &raw);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    reg = (struct ui_app_state_registry *)raw;
    memset(reg, 0, sizeof(*reg));
    reg->arena = arena;
    ui_reg_arena_vtable_destroy(arena, &reg->alloc);
  } else {
    reg = (struct ui_app_state_registry *)C_MULTIPLATFORM_MALLOC(
        sizeof(struct ui_app_state_registry));
    if (!reg) {
      rc = UI_ERROR_OUT_OF_MEMORY;
      goto cleanup;
    }
    memset(reg, 0, sizeof(*reg));
    reg->alloc = g_ui_cfc_allocator;
  }

  rc = ui_error_map_cfc(cfc_state_registry_create(
      &reg->alloc, CFC_SYNC_MULTI_THREADED, &reg->cfc_reg));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (arena) {
    rc = ui_arena_register_cleanup(arena, ui_app_state_registry_cleanup_destroy,
                                   reg);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
  }

  *out_registry = reg;
  reg = NULL;

cleanup:
  if (reg != NULL) {
    if (reg->cfc_reg != NULL) {
      rc = ui_error_coalesce_cfc_destroy(
          rc, cfc_state_registry_destroy(&reg->cfc_reg));
    }
    if (!arena) {
      C_MULTIPLATFORM_FREE(reg);
    }
  }
  return rc;
}

/**
 * @brief Destroys an application state registry.
 *
 * @param registry Registry to destroy (NULL is a safe no-op).
 * @return UI_ERROR_NONE on success.
 */
ui_error_t
ui_app_state_registry_destroy(struct ui_app_state_registry *registry) {
  struct ui_arena *arena;
  ui_error_t rc;

  if (!registry) {
    return UI_ERROR_NONE;
  }

  arena = registry->arena;
  rc = ui_app_state_registry_cleanup_destroy(registry);
  if (!arena) {
    C_MULTIPLATFORM_FREE(registry);
  }
  return rc;
}

/**
 * @brief Registers a signal under a string key (replacing any existing signal).
 *
 * @param registry Non-NULL registry.
 * @param key Non-empty state key identifier.
 * @param signal Non-NULL UI signal to register.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t
ui_app_state_registry_register_signal(struct ui_app_state_registry *registry,
                                      const char *key,
                                      struct ui_signal *signal) {
  if (!registry || !key || key[0] == '\0' || !signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_reg_register_internal(registry, key, signal, 0);
}

/**
 * @brief Unregisters a previously registered signal key from the registry.
 *
 * @param registry Non-NULL registry.
 * @param key Non-empty state key identifier to remove.
 * @return UI_ERROR_NONE on success, UI_ERROR_NOT_FOUND, or error code.
 */
ui_error_t
ui_app_state_registry_unregister_signal(struct ui_app_state_registry *registry,
                                        const char *key) {
  if (!registry || !key || key[0] == '\0') {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_error_map_cfc(
      cfc_state_registry_unregister_signal(registry->cfc_reg, key));
}

/**
 * @brief Looks up a registered signal by key.
 *
 * @param registry Non-NULL registry.
 * @param key Non-empty state key identifier.
 * @param out_signal Non-NULL output pointer receiving found signal.
 * @return UI_ERROR_NONE on success, or UI_ERROR_NOT_FOUND if absent.
 */
ui_error_t
ui_app_state_registry_get_signal(const struct ui_app_state_registry *registry,
                                 const char *key,
                                 struct ui_signal **out_signal) {
  cfc_signal_t *cfc_sig = NULL;
  cfc_error_e cfc_rc;
  size_t i;

  if (!registry || !key || key[0] == '\0' || !out_signal) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_signal = NULL;

  cfc_rc = cfc_state_registry_get_signal(registry->cfc_reg, key, &cfc_sig);
  if (cfc_rc != CFC_OK) {
    return ui_error_map_cfc(cfc_rc);
  }

  for (i = 0; i < registry->maps_count; ++i) {
    if (registry->maps[i].cfc_sig == cfc_sig) {
      *out_signal = registry->maps[i].ui_sig;
      return UI_ERROR_NONE;
    }
  }
  return UI_ERROR_NOT_FOUND;
}

/**
 * @brief Sets the value of a registered signal (auto-creating a POINTER signal
 * if `key` is not yet registered).
 *
 * @param registry Non-NULL registry.
 * @param key Non-empty state key identifier.
 * @param payload New payload value.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t
ui_app_state_registry_set_value(struct ui_app_state_registry *registry,
                                const char *key,
                                union ui_signal_payload payload) {
  struct ui_signal *sig = NULL;
  struct ui_signal *created_sig = NULL;
  ui_error_t lookup_rc = UI_ERROR_NONE;
  ui_error_t rc = UI_ERROR_NONE;

  lookup_rc = ui_app_state_registry_get_signal(registry, key, &sig);
  if (lookup_rc != UI_ERROR_NONE) {
    if (lookup_rc != UI_ERROR_NOT_FOUND) {
      return lookup_rc;
    }
    rc =
        ui_signal_create(registry->arena, payload, UI_SIGNAL_TYPE_POINTER, NULL,
                         NULL, UI_SIGNAL_MODE_SINGLE_THREADED, &created_sig);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = ui_reg_register_internal(registry, key, created_sig,
                                  registry->arena ? 0 : 1);
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    created_sig = NULL;
    goto cleanup;
  }

  rc = ui_signal_set(sig, payload);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

cleanup:
  if (created_sig != NULL) {
    rc = ui_error_coalesce_destroy(rc, ui_signal_destroy(created_sig));
  }
  return rc;
}

/**
 * @brief Retrieves the current value of a registered signal in the registry.
 *
 * @param registry Non-NULL registry.
 * @param key Non-empty state key identifier.
 * @param out_payload Non-NULL output pointer receiving signal payload.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t
ui_app_state_registry_get_value(const struct ui_app_state_registry *registry,
                                const char *key,
                                union ui_signal_payload *out_payload) {
  struct ui_signal *sig = NULL;
  ui_error_t rc;

  if (!out_payload) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = ui_app_state_registry_get_signal(registry, key, &sig);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  return ui_signal_get(sig, out_payload);
}

/**
 * @brief Retrieves the underlying `cfc_state_registry_t` handle.
 *
 * @param registry Non-NULL UI state registry.
 * @param out_cfc_reg Non-NULL output pointer receiving `cfc_state_registry_t`.
 * @return UI_ERROR_NONE on success, or UI_ERROR_INVALID_ARGUMENT.
 */
ui_error_t
ui_app_state_registry_get_cfc(const struct ui_app_state_registry *registry,
                              cfc_state_registry_t **out_cfc_reg) {
  if (!registry || !out_cfc_reg || !registry->cfc_reg) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_cfc_reg = registry->cfc_reg;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the global singleton application state registry.
 *
 * @param out_registry Non-NULL output pointer receiving global registry.
 * @return UI_ERROR_NONE on success, or error code.
 */
ui_error_t
ui_app_state_registry_get_global(struct ui_app_state_registry **out_registry) {
  ui_error_t rc;

  if (!out_registry) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  if (!g_global_app_state) {
    rc = ui_app_state_registry_create(NULL, &g_global_app_state);
    if (rc != UI_ERROR_NONE) {
      return rc;
    }
  }

  *out_registry = g_global_app_state;
  return UI_ERROR_NONE;
}

/**
 * @brief Shuts down and destroys the global singleton state registry.
 *
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_app_state_registry_shutdown_global(void) {
  struct ui_app_state_registry *inst;

  if (!g_global_app_state) {
    return UI_ERROR_NONE;
  }
  inst = g_global_app_state;
  g_global_app_state = NULL;
  return ui_app_state_registry_destroy(inst);
}
