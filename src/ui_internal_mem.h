/**
 * @file ui_internal_mem.h
 * @brief ui_internal_mem.h implementation.
 */
#ifndef UI_INTERNAL_MEM_H
#define UI_INTERNAL_MEM_H

/* clang-format off */
#include <stdlib.h>
#include <string.h>
#include "../include/ui_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief ui_mock_malloc.
 * @param size Parameter size.
 * @return Return value.
 */
extern void *ui_mock_malloc(size_t size);
/**
 * @brief ui_mock_realloc.
 * @param ptr Parameter ptr.
 * @param size Parameter size.
 * @return Return value.
 */
extern void *ui_mock_realloc(void *ptr, size_t size);
/**
 * @brief ui_mock_free.
 * @param ptr Parameter ptr.
 */
extern void ui_mock_free(void *ptr);
/**
 * @brief ui_mock_strdup.
 * @param src Parameter src.
 * @return Return value.
 */
extern char *ui_mock_strdup(const char *src);

/** @def C_MULTIPLATFORM_MALLOC
 * @brief Platform malloc
 */
#ifndef C_MULTIPLATFORM_MALLOC
#define C_MULTIPLATFORM_MALLOC malloc
#endif

/** @def C_MULTIPLATFORM_FREE
 * @brief Platform free
 */
#ifndef C_MULTIPLATFORM_FREE
#define C_MULTIPLATFORM_FREE free
#endif

/** @def C_MULTIPLATFORM_REALLOC
 * @brief Platform realloc
 */
#ifndef C_MULTIPLATFORM_REALLOC
#define C_MULTIPLATFORM_REALLOC realloc
#endif

/** @def C_MULTIPLATFORM_CALLOC
 * @brief Platform calloc
 */
#ifndef C_MULTIPLATFORM_CALLOC
#define C_MULTIPLATFORM_CALLOC calloc
#endif

/** @def C_MULTIPLATFORM_STRDUP
 * @brief Platform strdup
 */
#ifndef C_MULTIPLATFORM_STRDUP
#if defined(_MSC_VER)
#define C_MULTIPLATFORM_STRDUP _strdup
#else
/**
 * @brief Standard string duplication function.
 * @param s String to duplicate.
 * @return Newly allocated duplicate string.
 */
char *strdup(const char *s);
#define C_MULTIPLATFORM_STRDUP strdup
#endif
#endif

#ifdef UI_TEST_MOCK_ALLOC
extern int g_mock_strcpy_fail;
/**
 * @brief Checks whether fault injection should fail the current UI_STRCPY call.
 * @return UI_ERROR_NONE when allowed, or UI_ERROR_OUT_OF_MEMORY when faulted.
 */
extern ui_error_t ui_mock_strcpy_check(void);
#if defined(_MSC_VER)
/** @def UI_STRCPY
 * @brief Safe strcpy wrapper
 */
#define UI_STRCPY(dest, destsz, src)                                           \
  (ui_mock_strcpy_check() != UI_ERROR_NONE                                     \
       ? -1                                                                    \
       : strcpy_s((dest), (destsz), (src)))
/** @def UI_STRNCPY
 * @brief Safe strncpy wrapper
 */
#define UI_STRNCPY(dest, destsz, src, count)                                   \
  strncpy_s((dest), (destsz), (src), (count))
/** @def UI_STRCAT
 * @brief Safe strcat wrapper
 */
#define UI_STRCAT(dest, destsz, src) strcat_s((dest), (destsz), (src))
#else
/** @def UI_STRCPY
 * @brief Safe strcpy wrapper
 */
#define UI_STRCPY(dest, destsz, src)                                           \
  (ui_mock_strcpy_check() != UI_ERROR_NONE                                     \
       ? -1                                                                    \
       : (strcpy((dest), (src)) == (dest) ? 0 : -1))
/** @def UI_STRNCPY
 * @brief Safe strncpy wrapper
 */
#define UI_STRNCPY(dest, destsz, src, count) strncpy((dest), (src), (count))
/** @def UI_STRCAT
 * @brief Safe strcat wrapper
 */
#define UI_STRCAT(dest, destsz, src) (strcat((dest), (src)) == (dest) ? 0 : -1)
#endif
#else
#if defined(_MSC_VER)
/** @def UI_STRCPY
 * @brief Safe strcpy wrapper
 */
#define UI_STRCPY(dest, destsz, src) strcpy_s((dest), (destsz), (src))
/** @def UI_STRNCPY
 * @brief Safe strncpy wrapper
 */
#define UI_STRNCPY(dest, destsz, src, count)                                   \
  strncpy_s((dest), (destsz), (src), (count))
/** @def UI_STRCAT
 * @brief Safe strcat wrapper
 */
#define UI_STRCAT(dest, destsz, src) strcat_s((dest), (destsz), (src))
#else
/** @def UI_STRCPY
 * @brief Safe strcpy wrapper
 */
#define UI_STRCPY(dest, destsz, src) (strcpy((dest), (src)) == (dest) ? 0 : -1)
/** @def UI_STRNCPY
 * @brief Safe strncpy wrapper
 */
#define UI_STRNCPY(dest, destsz, src, count) strncpy((dest), (src), (count))
/** @def UI_STRCAT
 * @brief Safe strcat wrapper
 */
#define UI_STRCAT(dest, destsz, src) (strcat((dest), (src)) == (dest) ? 0 : -1)
#endif
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* UI_INTERNAL_MEM_H */
