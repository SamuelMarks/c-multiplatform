/**
 * @file sampler_preferences.c
 * @brief Implementation of user preferences storage for Compose Material
 * Catalog.
 */

/* clang-format off */
#include "sampler/sampler_preferences.h"
#include "ui_internal_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @struct sampler_preferences
 * @brief In-memory and optional file-backed user preferences store.
 */
struct sampler_preferences {
  char *file_path;            /**< Optional backing file path, or NULL. */
  char favorite_route[256];   /**< Pinned favorite route string. */
  int has_favorite_route;     /**< Non-zero if favorite_route is set. */
  struct sampler_theme theme; /**< Persisted runtime theme settings. */
  int has_theme;              /**< Non-zero if custom theme is saved. */
};

/**
 * @brief Persists user preferences to disk if file-backed.
 *
 * @param prefs Preferences structure to write.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
static sampler_error_t sampler_preferences_write_file_internal(
    const struct sampler_preferences *prefs) {
  FILE *fp = NULL;
  char theme_buf[256];
  size_t written = 0;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (prefs == NULL || prefs->file_path == NULL) {
    return SAMPLER_SUCCESS;
  }

#if defined(_MSC_VER)
  if (fopen_s(&fp, prefs->file_path, "w") != 0 || fp == NULL) {
    return SAMPLER_ERROR_STORAGE_FAILURE;
  }
#else
  fp = fopen(prefs->file_path, "w");
  if (fp == NULL) {
    return SAMPLER_ERROR_STORAGE_FAILURE;
  }
#endif

  if (prefs->has_favorite_route) {
    fprintf(fp, "favorite_route=%s\x0a", prefs->favorite_route);
  }

  if (prefs->has_theme) {
    rc = sampler_theme_serialize(&prefs->theme, theme_buf, sizeof(theme_buf),
                                 &written);
    if (rc != SAMPLER_SUCCESS) {
      goto cleanup;
    }
    fprintf(fp, "theme=%s\x0a", theme_buf);
  }

cleanup:
  if (fp != NULL) {
    fclose(fp);
  }
  return rc;
}

/**
 * @brief Loads persisted user preferences from disk if the file exists.
 *
 * @param prefs Preferences structure to populate.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
static sampler_error_t
sampler_preferences_read_file_internal(struct sampler_preferences *prefs) {
  FILE *fp = NULL;
  char line[512];
  size_t len = 0;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (prefs == NULL || prefs->file_path == NULL) {
    return SAMPLER_SUCCESS;
  }

#if defined(_MSC_VER)
  if (fopen_s(&fp, prefs->file_path, "r") != 0 || fp == NULL) {
    return SAMPLER_SUCCESS; /* file doesn't exist yet, not fatal */
  }
#else
  fp = fopen(prefs->file_path, "r");
  if (fp == NULL) {
    return SAMPLER_SUCCESS;
  }
#endif

  while (fgets(line, (int)sizeof(line), fp) != NULL) {
    len = strlen(line);
    while (len > 0 && (line[len - 1] == '\x0d' || line[len - 1] == '\x0a')) {
      line[len - 1] = '\0';
      len--;
    }

    if (strncmp(line, "favorite_route=", 15) == 0) {
#if defined(_MSC_VER)
      strncpy_s(prefs->favorite_route, sizeof(prefs->favorite_route), line + 15,
                _TRUNCATE);
#else
      strncpy(prefs->favorite_route, line + 15,
              sizeof(prefs->favorite_route) - 1);
      prefs->favorite_route[sizeof(prefs->favorite_route) - 1] = '\0';
#endif
      prefs->has_favorite_route = 1;
    } else if (strncmp(line, "theme=", 6) == 0) {
      rc = sampler_theme_deserialize(line + 6, &prefs->theme);
      if (rc != SAMPLER_SUCCESS) {
        goto cleanup;
      }
      prefs->has_theme = 1;
    }
  }

cleanup:
  if (fp != NULL) {
    fclose(fp);
  }
  return rc;
}

/**
 * @brief Creates an in-memory preferences store with default theme settings.
 *
 * @param out_prefs Pointer receiving the allocated preferences handle.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_preferences_create_in_memory(struct sampler_preferences **out_prefs) {
  struct sampler_preferences *prefs = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;

  if (out_prefs == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  prefs = (struct sampler_preferences *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct sampler_preferences));
  if (prefs == NULL) {
    return SAMPLER_ERROR_OUT_OF_MEMORY;
  }

  memset(prefs, 0, sizeof(*prefs));
  rc = sampler_theme_init_default(&prefs->theme);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  *out_prefs = prefs;
  prefs = NULL;

cleanup:
  if (prefs != NULL) {
    C_MULTIPLATFORM_FREE(prefs);
  }
  return rc;
}

/**
 * @brief Creates a file-backed preferences store, loading existing settings if
 * present.
 *
 * @param file_path Path to the backing preferences file.
 * @param out_prefs Pointer receiving the allocated preferences handle.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_preferences_create_file(const char *file_path,
                                struct sampler_preferences **out_prefs) {
  struct sampler_preferences *prefs = NULL;
  sampler_error_t rc = SAMPLER_SUCCESS;
  size_t path_len = 0;

  if (file_path == NULL || out_prefs == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  rc = sampler_preferences_create_in_memory(&prefs);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  path_len = strlen(file_path);
  prefs->file_path = (char *)C_MULTIPLATFORM_MALLOC(path_len + 1);
  if (prefs->file_path == NULL) {
    rc = SAMPLER_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

#if defined(_MSC_VER)
  strcpy_s(prefs->file_path, path_len + 1, file_path);
#else
  strcpy(prefs->file_path, file_path);
#endif

  rc = sampler_preferences_read_file_internal(prefs);
  if (rc != SAMPLER_SUCCESS) {
    goto cleanup;
  }

  *out_prefs = prefs;
  prefs = NULL;

cleanup:
  if (prefs != NULL) {
    rc =
        sampler_error_coalesce_destroy(rc, sampler_preferences_destroy(&prefs));
  }
  return rc;
}

/**
 * @brief Destroys a preferences store and frees all owned memory.
 *
 * @param prefs Pointer to preferences pointer (set to NULL on completion).
 * @return SAMPLER_SUCCESS on success, or SAMPLER_ERROR_NULL_POINTER.
 */
sampler_error_t
sampler_preferences_destroy(struct sampler_preferences **prefs) {
  if (prefs == NULL || *prefs == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  if ((*prefs)->file_path != NULL) {
    C_MULTIPLATFORM_FREE((*prefs)->file_path);
    (*prefs)->file_path = NULL;
  }

  C_MULTIPLATFORM_FREE(*prefs);
  *prefs = NULL;
  return SAMPLER_SUCCESS;
}

/**
 * @brief Saves a pinned favorite route to preferences.
 *
 * @param prefs Preferences store.
 * @param route Route string to save.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_preferences_save_favorite_route(struct sampler_preferences *prefs,
                                        const char *route) {
  sampler_error_t rc;

  if (prefs == NULL || route == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

#if defined(_MSC_VER)
  strncpy_s(prefs->favorite_route, sizeof(prefs->favorite_route), route,
            _TRUNCATE);
#else
  strncpy(prefs->favorite_route, route, sizeof(prefs->favorite_route) - 1);
  prefs->favorite_route[sizeof(prefs->favorite_route) - 1] = '\0';
#endif
  prefs->has_favorite_route = 1;

  rc = sampler_preferences_write_file_internal(prefs);
  if (rc != SAMPLER_SUCCESS) {
    return rc;
  }

  return SAMPLER_SUCCESS;
}

/**
 * @brief Retrieves the currently pinned favorite route if set.
 *
 * @param prefs Preferences store.
 * @param out_route Output buffer receiving the route string.
 * @param max_len Capacity of out_route in bytes.
 * @param out_has_route Output flag set to 1 if a route is saved, else 0.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_preferences_get_favorite_route(const struct sampler_preferences *prefs,
                                       char *out_route, size_t max_len,
                                       int *out_has_route) {
  if (prefs == NULL || out_route == NULL || out_has_route == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }
  if (max_len == 0) {
    return SAMPLER_ERROR_OUT_OF_BOUNDS;
  }

  if (prefs->has_favorite_route) {
#if defined(_MSC_VER)
    strncpy_s(out_route, max_len, prefs->favorite_route, _TRUNCATE);
#else
    strncpy(out_route, prefs->favorite_route, max_len - 1);
    out_route[max_len - 1] = '\0';
#endif
    *out_has_route = 1;
  } else {
    out_route[0] = '\0';
    *out_has_route = 0;
  }

  return SAMPLER_SUCCESS;
}

/**
 * @brief Clears any saved favorite route from preferences.
 *
 * @param prefs Preferences store.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_preferences_clear_favorite_route(struct sampler_preferences *prefs) {
  if (prefs == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  prefs->favorite_route[0] = '\0';
  prefs->has_favorite_route = 0;

  return sampler_preferences_write_file_internal(prefs);
}

/**
 * @brief Saves theme settings to preferences.
 *
 * @param prefs Preferences store.
 * @param theme Theme settings to persist.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_preferences_save_theme(struct sampler_preferences *prefs,
                               const struct sampler_theme *theme) {
  sampler_error_t rc;

  if (prefs == NULL || theme == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  rc = sampler_theme_copy(theme, &prefs->theme);
  if (rc != SAMPLER_SUCCESS) {
    return rc;
  }
  prefs->has_theme = 1;

  rc = sampler_preferences_write_file_internal(prefs);
  if (rc != SAMPLER_SUCCESS) {
    return rc;
  }

  return SAMPLER_SUCCESS;
}

/**
 * @brief Retrieves saved theme settings (or default theme if none saved).
 *
 * @param prefs Preferences store.
 * @param out_theme Output theme structure.
 * @param out_has_theme Output flag set to 1 if custom theme was saved, else 0.
 * @return SAMPLER_SUCCESS on success, or an error code.
 */
sampler_error_t
sampler_preferences_get_theme(const struct sampler_preferences *prefs,
                              struct sampler_theme *out_theme,
                              int *out_has_theme) {
  sampler_error_t rc;

  if (prefs == NULL || out_theme == NULL || out_has_theme == NULL) {
    return SAMPLER_ERROR_NULL_POINTER;
  }

  if (prefs->has_theme) {
    rc = sampler_theme_copy(&prefs->theme, out_theme);
    if (rc != SAMPLER_SUCCESS) {
      return rc;
    }
    *out_has_theme = 1;
  } else {
    rc = sampler_theme_init_default(out_theme);
    if (rc != SAMPLER_SUCCESS) {
      return rc;
    }
    *out_has_theme = 0;
  }

  return SAMPLER_SUCCESS;
}
