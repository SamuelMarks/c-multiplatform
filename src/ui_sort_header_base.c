/**
 * @file ui_sort_header_base.c
 * @brief ui_sort_header_base.c implementation.
 */
/* clang-format off */
#include "ui_sort_header_base.h"
#include "ui_internal_mem.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
int g_sort_header_mock_fail = 0;

/**
 * @brief test_ui_sort_header_find_state_index_null.
 * @param header Parameter header.
 * @return Return value.
 */
ui_error_t
test_ui_sort_header_find_state_index_null(struct ui_sort_header_base *header);
#endif

/*
 * \file ui_sort_header_base.c
 * \brief Sort header base component implementation.
 */

/**
 * @struct ui_sort_header_base
 * \brief ui_sort_header_base structure.
 * \details Internal state for the sort header base component.
 */
struct ui_sort_header_base {
  int is_multi;                       /**< is_multi */
  struct ui_sort_state *states;       /**< states */
  size_t capacity;                    /**< capacity */
  size_t count;                       /**< count */
  struct ui_signal *direction_signal; /**< direction_signal */
};

/**
 * \brief Creates a new sort header base component.
 * \param out_sort_header Pointer to store the component.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t
ui_sort_header_base_create(struct ui_sort_header_base **out_sort_header) {
  struct ui_sort_header_base *manager = NULL;

  if (!out_sort_header) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  manager = (struct ui_sort_header_base *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_sort_header_base));
  if (!manager) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(manager, 0, sizeof(*manager));

  *out_sort_header = manager;
  return UI_ERROR_NONE;
}

/**
 * \brief Destroys a sort header component.
 * \param sort_header The component to destroy.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t
ui_sort_header_base_destroy(struct ui_sort_header_base *sort_header) {
  if (!sort_header) {
    return UI_ERROR_NONE;
  }

  sort_header->direction_signal = NULL;
  if (sort_header->states) {
    C_MULTIPLATFORM_FREE(sort_header->states);
    sort_header->states = NULL;
  }
  C_MULTIPLATFORM_FREE(sort_header);
  return UI_ERROR_NONE;
}

/**
 * \brief Sets whether multiple columns can be sorted at once.
 * \param sort_header The sort header.
 * \param is_multi 1 to allow multiple, 0 to allow only one.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t
ui_sort_header_base_set_multi_sort(struct ui_sort_header_base *sort_header,
                                   int is_multi) {
  if (!sort_header) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  sort_header->is_multi = is_multi;

  if (!is_multi && sort_header->count > 1) {
    /* Keep only the first (most recently added/modified) state */
    sort_header->count = 1;
  }

  return UI_ERROR_NONE;
}

/**
 * \brief Finds the index of a state by ID.
 * \param sort_header The sort header.
 * \param id The ID to look for.
 * \param out_index Pointer to store the result.
 */
/**
 * @brief find_state_index.
 * @param sort_header Parameter sort_header.
 * @param id Parameter id.
 * @param out_index Parameter out_index.
 * @return Return value.
 */
static ui_error_t find_state_index(struct ui_sort_header_base *sort_header,
                                   void *id, int *out_index) {
  size_t i;

#ifdef UI_TEST_MOCK_ALLOC
  if (g_sort_header_mock_fail) {
    return UI_ERROR_UNKNOWN;
  }
#endif

  if (!sort_header || !out_index) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_index = -1;
  for (i = 0; i < sort_header->count; ++i) {
    if (sort_header->states[i].id == id) {
      *out_index = (int)i;
      return UI_ERROR_NONE;
    }
  }
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
ui_error_t
test_ui_sort_header_find_state_index_null(struct ui_sort_header_base *header) {
  if (!header) {
    return find_state_index(NULL, NULL, NULL);
  }
  return find_state_index(header, (void *)1, NULL);
}
#endif

/**
 * \brief Removes a state at a given index.
 * \param sort_header The sort header.
 * \param index The index to remove.
 * \return UI_ERROR_NONE on success.
 */
/**
 * @brief remove_state_at.
 * @param sort_header Parameter sort_header.
 * @param index Parameter index.
 * @return Return value.
 */
static ui_error_t remove_state_at(struct ui_sort_header_base *sort_header,
                                  int index) {
  size_t i;

  for (i = (size_t)index; i < sort_header->count - 1; ++i) {
    sort_header->states[i] = sort_header->states[i + 1];
  }
  sort_header->count--;

  return UI_ERROR_NONE;
}

/**
 * \brief Inserts or updates a sort state.
 * \param sort_header The sort header.
 * \param id The ID of the item.
 * \param direction The sort direction.
 * \return UI_ERROR_NONE on success.
 */
static ui_error_t
/**
 * @brief insert_or_update_state.
 * @param sort_header Parameter sort_header.
 * @param id Parameter id.
 * @param direction Parameter direction.
 * @return Return value.
 */
insert_or_update_state(struct ui_sort_header_base *sort_header, void *id,
                       enum ui_sort_direction direction) {
  int existing_index;
  ui_error_t rc_find;

  if (direction == UI_SORT_NONE) {
    rc_find = find_state_index(sort_header, id, &existing_index);
    if (rc_find != UI_ERROR_NONE) {
      return rc_find;
    }
    if (existing_index >= 0) {
      return remove_state_at(sort_header, existing_index);
    }
    return UI_ERROR_NONE;
  }

  if (!sort_header->is_multi) {
    sort_header->count = 0; /* Clear previous */
  } else {
    rc_find = find_state_index(sort_header, id, &existing_index);
    if (rc_find != UI_ERROR_NONE) {
      return rc_find;
    }
    if (existing_index >= 0) {
      sort_header->states[existing_index].direction = direction;
      return UI_ERROR_NONE;
    }
  }

  /* Need to append */
  if (sort_header->count >= sort_header->capacity) {
    size_t new_cap = sort_header->capacity == 0 ? 4 : sort_header->capacity * 2;
    struct ui_sort_state *new_states =
        (struct ui_sort_state *)C_MULTIPLATFORM_REALLOC(
            sort_header->states,
            (size_t)new_cap * sizeof(struct ui_sort_state));
    if (!new_states) {
      return UI_ERROR_OUT_OF_MEMORY;
    }
    sort_header->states = new_states;
    sort_header->capacity = new_cap;
  }

  sort_header->states[sort_header->count].id = id;
  sort_header->states[sort_header->count].direction = direction;
  sort_header->count++;

  return UI_ERROR_NONE;
}

/**
 * \brief Toggles the sort direction for a given column ID.
 * \param sort_header The sort header.
 * \param id The column ID.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_sort_header_base_toggle(struct ui_sort_header_base *sort_header,
                                      void *id) {
  int index;
  enum ui_sort_direction current_dir = UI_SORT_NONE;
  enum ui_sort_direction next_dir;
  ui_error_t rc;

  if (!sort_header) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  rc = find_state_index(sort_header, id, &index);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  if (index >= 0) {
    current_dir = sort_header->states[index].direction;
  }

  switch (current_dir) {
  case UI_SORT_NONE:
    next_dir = UI_SORT_ASCENDING;
    break;
  case UI_SORT_ASCENDING:
    next_dir = UI_SORT_DESCENDING;
    break;
  case UI_SORT_DESCENDING:
  default:
    next_dir = UI_SORT_NONE;
    break;
  }

  return insert_or_update_state(sort_header, id, next_dir);
}

/**
 * \brief Sets the sort direction for a given column ID.
 * \param sort_header The sort header.
 * \param id The column ID.
 * \param direction The sort direction.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t
ui_sort_header_base_set_direction(struct ui_sort_header_base *sort_header,
                                  void *id, enum ui_sort_direction direction) {
  if (!sort_header) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  return insert_or_update_state(sort_header, id, direction);
}

/**
 * \brief Gets the current sort direction for a given column ID.
 * \param sort_header The sort header.
 * \param id The column ID.
 * \param out_direction Pointer to store the direction.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t
ui_sort_header_base_get_direction(const struct ui_sort_header_base *sort_header,
                                  void *id,
                                  enum ui_sort_direction *out_direction) {
  size_t i;

  if (!sort_header || !out_direction) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  *out_direction = UI_SORT_NONE;
  for (i = 0; i < sort_header->count; ++i) {
    if (sort_header->states[i].id == id) {
      *out_direction = sort_header->states[i].direction;
      break;
    }
  }

  return UI_ERROR_NONE;
}

/**
 * \brief Gets all active sorts.
 * \param sort_header The sort header.
 * \param out_states Array to store the states.
 * \param capacity The maximum number of states to retrieve.
 * \param out_count Pointer to store the number of active states retrieved.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_sort_header_base_get_active_sorts(
    const struct ui_sort_header_base *sort_header,
    struct ui_sort_state *out_states, size_t capacity, size_t *out_count) {
  size_t i;
  size_t copy_count;

  if (!sort_header || (!out_states && capacity > 0) || !out_count) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  copy_count = capacity < sort_header->count ? capacity : sort_header->count;
  *out_count = copy_count;

  for (i = 0; i < copy_count; ++i) {
    out_states[i] = sort_header->states[i];
  }

  return UI_ERROR_NONE;
}

/**
 * \brief Clears all active sorts.
 * \param sort_header The sort header.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t ui_sort_header_base_clear(struct ui_sort_header_base *sort_header) {
  if (!sort_header) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  sort_header->count = 0;
  return UI_ERROR_NONE;
}

/**
 * \brief Binds the direction state to a signal.
 * \param widget The sort header component.
 * \param signal The signal to bind.
 * \return UI_ERROR_NONE on success.
 */
ui_error_t
ui_sort_header_base_bind_direction(struct ui_sort_header_base *widget,
                                   struct ui_signal *signal) {
  if (!widget) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  widget->direction_signal = signal;
  return UI_ERROR_NONE;
}
