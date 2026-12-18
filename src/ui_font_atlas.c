/**
 * @file ui_font_atlas.c
 * @brief Glyph rasterization and texture atlas packing for loaded fonts.
 */

/* clang-format off */
#include "ui_font_manager_internal.h"
/* clang-format on */

/**
 * @brief Generates a texture atlas for a set of codepoints.
 * @param[in] font The font to use.
 * @param[in] font_size The font size in pixels.
 * @param[in] codepoints Array of codepoints to pack.
 * @param[in] codepoint_count Number of codepoints.
 * @param[out] out_atlas_rgba Pointer to store the allocated RGBA atlas buffer.
 * @param[out] out_width Pointer to store the width of the generated atlas.
 * @param[out] out_height Pointer to store the height of the generated atlas.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_font_generate_atlas(struct ui_font *font, float font_size,
                                  const int *codepoints, int codepoint_count,
                                  unsigned char **out_atlas_rgba,
                                  int *out_width, int *out_height) {
  int atlas_width = 512;
  int atlas_height = 512;
  unsigned char *alpha_pixels;
  unsigned char *rgba_pixels;
  stbtt_pack_context spc;
  stbtt_packedchar *chardata;
  int i;
  ui_error_t rc = UI_ERROR_NONE;
  int pack_success;

  if (!font || !codepoints || codepoint_count <= 0 || !out_atlas_rgba ||
      !out_width || !out_height) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  alpha_pixels = (unsigned char *)C_MULTIPLATFORM_MALLOC(
      (size_t)(atlas_width * atlas_height));
  if (!alpha_pixels) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

  chardata = (stbtt_packedchar *)C_MULTIPLATFORM_MALLOC(
      sizeof(stbtt_packedchar) * (size_t)codepoint_count);
  if (!chardata) {
    C_MULTIPLATFORM_FREE(alpha_pixels);
    return UI_ERROR_OUT_OF_MEMORY;
  }

  pack_success = stbtt_PackBegin(&spc, alpha_pixels, atlas_width, atlas_height,
                                 0, 1, NULL);
  if (!pack_success) {
    rc = UI_ERROR_UNKNOWN;
    goto cleanup;
  }

  stbtt_PackSetOversampling(&spc, 1, 1);

  for (i = 0; i < codepoint_count; ++i) {
    stbtt_pack_range pr;
    pr.font_size = font_size;
    pr.first_unicode_codepoint_in_range = codepoints[i];
    pr.array_of_unicode_codepoints = NULL;
    pr.num_chars = 1;
    pr.chardata_for_range = &chardata[i];

    if (!stbtt_PackFontRanges(&spc, font->data, 0, &pr, 1)) {
      rc = UI_ERROR_UNKNOWN;
      stbtt_PackEnd(&spc);
      goto cleanup;
    }
  }

  stbtt_PackEnd(&spc);

  rgba_pixels = (unsigned char *)C_MULTIPLATFORM_MALLOC(
      (size_t)(atlas_width * atlas_height * 4));
  if (!rgba_pixels) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  for (i = 0; i < atlas_width * atlas_height; ++i) {
    rgba_pixels[i * 4 + 0] = 255;
    rgba_pixels[i * 4 + 1] = 255;
    rgba_pixels[i * 4 + 2] = 255;
    rgba_pixels[i * 4 + 3] = alpha_pixels[i];
  }

  *out_atlas_rgba = rgba_pixels;
  *out_width = atlas_width;
  *out_height = atlas_height;

cleanup:
  C_MULTIPLATFORM_FREE(alpha_pixels);
  C_MULTIPLATFORM_FREE(chardata);
  return rc;
}

/**
 * @brief Frees a generated texture atlas.
 * @param[in,out] atlas_rgba The atlas buffer to free.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_font_free_atlas(unsigned char *atlas_rgba) {
  if (!atlas_rgba) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  C_MULTIPLATFORM_FREE(atlas_rgba);
  return UI_ERROR_NONE;
}
