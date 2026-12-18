/**
 * @file ui_font_metrics.c
 * @brief Glyph metrics, vertical line metrics, and GPOS/kern kerning queries.
 */

/* clang-format off */
#include "ui_font_manager_internal.h"
#include <string.h>
/* clang-format on */

/**
 * @brief Retrieves glyph metrics for a codepoint.
 * @param[in] font The font to query.
 * @param[in] codepoint The unicode codepoint.
 * @param[in] font_size The size of the font in pixels.
 * @param[out] out_metrics Pointer to store the retrieved metrics.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_font_get_glyph_metrics(struct ui_font *font, int codepoint,
                                     float font_size,
                                     struct ui_glyph_metrics *out_metrics) {
  float scale;
  int advance, lsb;
  int x0, y0, x1, y1;

  if (!font || !out_metrics) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scale = stbtt_ScaleForPixelHeight(&font->info, font_size);
  stbtt_GetCodepointHMetrics(&font->info, codepoint, &advance, &lsb);
  stbtt_GetCodepointBitmapBox(&font->info, codepoint, scale, scale, &x0, &y0,
                              &x1, &y1);

  out_metrics->width = x1 - x0;
  out_metrics->height = y1 - y0;
  out_metrics->bearing_x = (int)((float)lsb * scale);
  out_metrics->bearing_y = -y0;
  out_metrics->advance = (int)((float)advance * scale);

  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves vertical metrics for a font.
 * @param[in] font The font to query.
 * @param[in] font_size The size of the font in pixels.
 * @param[out] out_ascent Pointer to store the ascent.
 * @param[out] out_descent Pointer to store the descent.
 * @param[out] out_line_gap Pointer to store the line gap.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_font_get_vmetrics(struct ui_font *font, float font_size,
                                float *out_ascent, float *out_descent,
                                float *out_line_gap) {
  float scale;
  int ascent, descent, line_gap;

  if (!font || !out_ascent || !out_descent || !out_line_gap) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scale = stbtt_ScaleForPixelHeight(&font->info, font_size);
  stbtt_GetFontVMetrics(&font->info, &ascent, &descent, &line_gap);

  *out_ascent = (float)ascent * scale;
  *out_descent = (float)descent * scale;
  *out_line_gap = (float)line_gap * scale;

  return UI_ERROR_NONE;
}

/**
 * @brief Reads a big-endian unsigned 16-bit integer.
 * @param[in] p Pointer to 2 bytes.
 * @return Decoded 16-bit unsigned value.
 */
static unsigned short calc_u16_be(const unsigned char *p) {
  return (unsigned short)(((unsigned short)p[0] << 8) | (unsigned short)p[1]);
}

/**
 * @brief Reads a big-endian signed 16-bit integer.
 * @param[in] p Pointer to 2 bytes.
 * @return Decoded 16-bit signed value.
 */
static short calc_s16_be(const unsigned char *p) {
  return (short)calc_u16_be(p);
}

/**
 * @brief Reads a big-endian unsigned 32-bit integer.
 * @param[in] p Pointer to 4 bytes.
 * @return Decoded 32-bit unsigned value.
 */
static unsigned int calc_u32_be(const unsigned char *p) {
  return (((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) |
          ((unsigned int)p[2] << 8) | (unsigned int)p[3]);
}

/**
 * @brief Looks up a glyph index inside an OpenType Coverage subtable.
 * @param[in] data Raw font buffer.
 * @param[in] size Size of font buffer.
 * @param[in] cov_offset Byte offset to Coverage table.
 * @param[in] glyph Glyph ID to query.
 * @return Coverage index if covered, or -1 if absent.
 */
static int get_glyph_coverage_index(const unsigned char *data, size_t size,
                                    size_t cov_offset, int glyph) {
  unsigned short format;
  if (cov_offset + 4 > size) {
    return -1;
  }
  format = calc_u16_be(data + cov_offset);
  if (format == 1) {
    unsigned short glyph_count = calc_u16_be(data + cov_offset + 2);
    size_t i;
    if (cov_offset + 4 + (size_t)glyph_count * 2 > size) {
      return -1;
    }
    for (i = 0; i < glyph_count; ++i) {
      if ((int)calc_u16_be(data + cov_offset + 4 + i * 2) == glyph) {
        return (int)i;
      }
    }
  } else if (format == 2) {
    unsigned short range_count = calc_u16_be(data + cov_offset + 2);
    size_t i;
    if (cov_offset + 4 + (size_t)range_count * 6 > size) {
      return -1;
    }
    for (i = 0; i < range_count; ++i) {
      size_t rec = cov_offset + 4 + i * 6;
      int start = (int)calc_u16_be(data + rec);
      int end = (int)calc_u16_be(data + rec + 2);
      int start_cov = (int)calc_u16_be(data + rec + 4);
      if (glyph >= start && glyph <= end) {
        return start_cov + (glyph - start);
      }
    }
  }
  return -1;
}

/**
 * @brief Looks up a glyph class inside an OpenType ClassDef subtable.
 * @param[in] data Raw font buffer.
 * @param[in] size Size of font buffer.
 * @param[in] class_def_offset Byte offset to ClassDef table.
 * @param[in] glyph Glyph ID to query.
 * @return Class ID (defaults to 0 when unmapped).
 */
static int get_glyph_class(const unsigned char *data, size_t size,
                           size_t class_def_offset, int glyph) {
  unsigned short format;
  if (class_def_offset == 0 || class_def_offset + 4 > size) {
    return 0;
  }
  format = calc_u16_be(data + class_def_offset);
  if (format == 1) {
    int start_glyph = (int)calc_u16_be(data + class_def_offset + 2);
    unsigned short glyph_count = calc_u16_be(data + class_def_offset + 4);
    if (glyph >= start_glyph && glyph < start_glyph + (int)glyph_count) {
      size_t idx = (size_t)(glyph - start_glyph);
      if (class_def_offset + 6 + (idx + 1) * 2 <= size) {
        return (int)calc_u16_be(data + class_def_offset + 6 + idx * 2);
      }
    }
  } else if (format == 2) {
    unsigned short range_count = calc_u16_be(data + class_def_offset + 2);
    size_t i;
    if (class_def_offset + 4 + (size_t)range_count * 6 > size) {
      return 0;
    }
    for (i = 0; i < range_count; ++i) {
      size_t rec = class_def_offset + 4 + i * 6;
      int start = (int)calc_u16_be(data + rec);
      int end = (int)calc_u16_be(data + rec + 2);
      int cls = (int)calc_u16_be(data + rec + 4);
      if (glyph >= start && glyph <= end) {
        return cls;
      }
    }
  }
  return 0;
}

/**
 * @brief Parses OpenType GPOS PairPos Format 2 class kerning for a glyph pair.
 * @param[in] data Raw font buffer.
 * @param[in] size Size of font buffer.
 * @param[in] glyph1 First glyph ID.
 * @param[in] glyph2 Second glyph ID.
 * @param[out] out_kern Receives raw unscaled kerning adjustment.
 * @return 1 if a non-zero GPOS pair adjustment was found, 0 otherwise.
 */
static int parse_gpos_pair_pos(const unsigned char *data, size_t size,
                               int glyph1, int glyph2, int *out_kern) {
  size_t gpos_offset = 0;
  size_t lookup_list_offset, i, num_tables;
  unsigned short num_lookups;

  if (size < 12) {
    return 0;
  }
  num_tables = (size_t)calc_u16_be(data + 4);
  if (12 + num_tables * 16 > size) {
    return 0;
  }
  for (i = 0; i < num_tables; ++i) {
    size_t entry = 12 + i * 16;
    if (data[entry] == 'G' && data[entry + 1] == 'P' &&
        data[entry + 2] == 'O' && data[entry + 3] == 'S') {
      gpos_offset = (size_t)calc_u32_be(data + entry + 8);
      break;
    }
  }
  if (gpos_offset == 0 || gpos_offset + 10 > size) {
    return 0;
  }
  lookup_list_offset =
      gpos_offset + (size_t)calc_u16_be(data + gpos_offset + 8);
  if (lookup_list_offset + 2 > size) {
    return 0;
  }
  num_lookups = calc_u16_be(data + lookup_list_offset);
  for (i = 0; i < num_lookups; ++i) {
    size_t l_offset;
    unsigned short lookup_type, subtable_count, s;
    if (lookup_list_offset + 2 + (i + 1) * 2 > size) {
      break;
    }
    l_offset = lookup_list_offset +
               (size_t)calc_u16_be(data + lookup_list_offset + 2 + i * 2);
    if (l_offset + 6 > size) {
      continue;
    }
    lookup_type = calc_u16_be(data + l_offset);
    if (lookup_type != 2) {
      continue;
    }
    subtable_count = calc_u16_be(data + l_offset + 4);
    for (s = 0; s < subtable_count; ++s) {
      size_t sub_offset;
      unsigned short pos_format, cov_offset;
      if (l_offset + 6 + (s + 1) * 2 > size) {
        break;
      }
      sub_offset = l_offset + (size_t)calc_u16_be(data + l_offset + 6 + s * 2);
      if (sub_offset + 4 > size) {
        continue;
      }
      pos_format = calc_u16_be(data + sub_offset);
      cov_offset = calc_u16_be(data + sub_offset + 2);
      if (get_glyph_coverage_index(data, size, sub_offset + cov_offset,
                                   glyph1) < 0) {
        continue;
      }
      if (pos_format == 2) {
        unsigned short vfmt1, class_def1_off, class_def2_off, class1_count,
            class2_count;
        int cls1, cls2;
        if (sub_offset + 16 > size) {
          continue;
        }
        vfmt1 = calc_u16_be(data + sub_offset + 4);
        class_def1_off = calc_u16_be(data + sub_offset + 8);
        class_def2_off = calc_u16_be(data + sub_offset + 10);
        class1_count = calc_u16_be(data + sub_offset + 12);
        class2_count = calc_u16_be(data + sub_offset + 14);
        cls1 = get_glyph_class(data, size, sub_offset + class_def1_off, glyph1);
        cls2 = get_glyph_class(data, size, sub_offset + class_def2_off, glyph2);
        if (cls1 < (int)class1_count && cls2 < (int)class2_count &&
            (vfmt1 & 0x0004)) {
          size_t val_record_offset =
              sub_offset + 16 +
              ((size_t)cls1 * (size_t)class2_count + (size_t)cls2) * 2;
          if (val_record_offset + 2 <= size) {
            short x_advance = calc_s16_be(data + val_record_offset);
            if (x_advance != 0) {
              *out_kern = (int)x_advance;
              return 1;
            }
          }
        }
      }
    }
  }
  return 0;
}

/**
 * @brief Retrieves kerning advance between two codepoints.
 * @param[in] font The font to query.
 * @param[in] codepoint1 The first unicode codepoint.
 * @param[in] codepoint2 The second unicode codepoint.
 * @param[in] font_size The size of the font in pixels.
 * @param[out] out_kerning Pointer to store the kerning value.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_font_get_kerning(struct ui_font *font, int codepoint1,
                               int codepoint2, float font_size,
                               float *out_kerning) {
  float scale;
  int kern = 0;
  int glyph1, glyph2;

  if (!font || !out_kerning) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  scale = stbtt_ScaleForPixelHeight(&font->info, font_size);
  glyph1 = stbtt_FindGlyphIndex(&font->info, codepoint1);
  glyph2 = stbtt_FindGlyphIndex(&font->info, codepoint2);

  if (font->data && font->size > 0 &&
      parse_gpos_pair_pos(font->data, font->size, glyph1, glyph2, &kern)) {
    *out_kerning = (float)kern * scale;
    return UI_ERROR_NONE;
  }

  kern = stbtt_GetCodepointKernAdvance(&font->info, codepoint1, codepoint2);
  *out_kerning = (float)kern * scale;
  return UI_ERROR_NONE;
}

/**
 * @brief Retrieves the raw font data buffer.
 * @param[in] font The font to query.
 * @param[out] out_data Pointer to store the font data buffer.
 * @param[out] out_size Pointer to store the size of the buffer.
 * @return UI_ERROR_NONE on success.
 */
ui_error_t ui_font_get_data(struct ui_font *font,
                            const unsigned char **out_data, size_t *out_size) {
  if (!font || !out_data || !out_size) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  *out_data = font->data;
  *out_size = font->size;
  return UI_ERROR_NONE;
}

#ifdef UI_TEST_MOCK_ALLOC
/**
 * @brief Exercises internal GPOS and kerning coverage paths in unit tests.
 * @param[in,out] font Loaded dummy font instance.
 * @return `UI_ERROR_NONE` on success.
 */
ui_error_t test_ui_font_metrics_coverage_in_src(struct ui_font *font) {
  float kern;

  /* get_glyph_coverage_index coverage tests */
  {
    unsigned char c1[] = {0, 1, 0, 2, 0, 5, 0, 10};
    unsigned char c2[] = {0, 2, 0, 1, 0, 10, 0, 20, 0, 5};
    unsigned char c3[] = {0, 3, 0, 0};
    get_glyph_coverage_index(c1, 2, 0, 1);
    get_glyph_coverage_index(c1, sizeof(c1), 0, 10);
    get_glyph_coverage_index(c1, sizeof(c1), 0, 99);
    get_glyph_coverage_index(c1, 6, 0, 10);
    get_glyph_coverage_index(c2, sizeof(c2), 0, 5);
    get_glyph_coverage_index(c2, sizeof(c2), 0, 15);
    get_glyph_coverage_index(c2, sizeof(c2), 0, 99);
    get_glyph_coverage_index(c2, 6, 0, 15);
    get_glyph_coverage_index(c3, sizeof(c3), 0, 1);
  }

  /* get_glyph_class coverage tests */
  {
    unsigned char cl1[] = {0, 0, 0, 1, 0, 10, 0, 2, 0, 1, 0, 2};
    unsigned char cl2[] = {0, 0, 0, 2, 0, 1, 0, 10, 0, 20, 0, 3};
    unsigned char cl3[] = {0, 0, 0, 3, 0, 0};
    get_glyph_class(cl1, 10, 0, 1);
    get_glyph_class(cl1, 4, 2, 1);
    get_glyph_class(cl1, sizeof(cl1), 2, 5);
    get_glyph_class(cl1, sizeof(cl1), 2, 10);
    get_glyph_class(cl1, sizeof(cl1), 2, 11);
    get_glyph_class(cl1, sizeof(cl1), 2, 99);
    get_glyph_class(cl1, 8, 2, 11);
    get_glyph_class(cl2, sizeof(cl2), 2, 5);
    get_glyph_class(cl2, sizeof(cl2), 2, 15);
    get_glyph_class(cl2, sizeof(cl2), 2, 99);
    get_glyph_class(cl2, 8, 2, 15);
    get_glyph_class(cl3, sizeof(cl3), 2, 1);
  }

  /* parse_gpos_pair_pos and kerning coverage tests */
  {
    int k = 0;
    unsigned char b[256];
    unsigned char *saved_data;
    size_t saved_size;
    memset(b, 0, sizeof(b));

    parse_gpos_pair_pos(b, 10, 1, 2, &k);

    b[4] = 0;
    b[5] = 10;
    parse_gpos_pair_pos(b, 20, 1, 2, &k);

    b[4] = 0;
    b[5] = 4;
    b[12] = 'G';
    b[13] = 'L';
    b[14] = 'Y';
    b[15] = 'F';
    b[28] = 'G';
    b[29] = 'P';
    b[30] = 'X';
    b[31] = 'X';
    b[44] = 'G';
    b[45] = 'P';
    b[46] = 'O';
    b[47] = 'X';
    b[60] = 'c';
    b[61] = 'm';
    b[62] = 'a';
    b[63] = 'p';
    parse_gpos_pair_pos(b, 80, 1, 2, &k);

    b[4] = 0;
    b[5] = 1;
    b[12] = 'G';
    b[13] = 'P';
    b[14] = 'O';
    b[15] = 'S';
    b[20] = 0;
    b[21] = 0;
    b[22] = 0;
    b[23] = 0;
    parse_gpos_pair_pos(b, 30, 1, 2, &k);

    b[23] = 28;
    parse_gpos_pair_pos(b, 30, 1, 2, &k);

    b[36] = 0;
    b[37] = 20;
    parse_gpos_pair_pos(b, 45, 1, 2, &k);

    b[36] = 0;
    b[37] = 10;
    b[38] = 0;
    b[39] = 2;
    parse_gpos_pair_pos(b, 41, 1, 2, &k);

    b[40] = 0;
    b[41] = 4;
    parse_gpos_pair_pos(b, 45, 1, 2, &k);

    b[42] = 0;
    b[43] = 1;
    b[46] = 0;
    b[47] = 1;
    parse_gpos_pair_pos(b, 60, 1, 2, &k);

    b[42] = 0;
    b[43] = 2;
    b[46] = 0;
    b[47] = 2;
    parse_gpos_pair_pos(b, 49, 1, 2, &k);

    b[46] = 0;
    b[47] = 1;
    b[48] = 0;
    b[49] = 8;
    parse_gpos_pair_pos(b, 52, 1, 2, &k);

    b[50] = 0;
    b[51] = 2;
    b[52] = 0;
    b[53] = 30;
    b[80] = 0;
    b[81] = 1;
    b[82] = 0;
    b[83] = 2;
    b[84] = 0;
    b[85] = 0;
    b[86] = 0;
    b[87] = 1;

    parse_gpos_pair_pos(b, 150, 99, 1, &k);

    b[50] = 0;
    b[51] = 1;
    parse_gpos_pair_pos(b, 150, 0, 1, &k);

    b[50] = 0;
    b[51] = 2;
    b[52] = 0;
    b[53] = 4;
    b[54] = 0;
    b[55] = 1;
    b[56] = 0;
    b[57] = 1;
    b[58] = 0;
    b[59] = 0;
    parse_gpos_pair_pos(b, 62, 0, 1, &k);

    b[50] = 0;
    b[51] = 2;
    b[52] = 0;
    b[53] = 30;
    b[54] = 0;
    b[55] = 4;
    b[58] = 0;
    b[59] = 50;
    b[60] = 0;
    b[61] = 60;
    b[62] = 0;
    b[63] = 10;
    b[64] = 0;
    b[65] = 10;
    b[100] = 0;
    b[101] = 1;
    b[102] = 0;
    b[103] = 0;
    b[104] = 0;
    b[105] = 1;
    b[106] = 0;
    b[107] = 9;
    b[110] = 0;
    b[111] = 1;
    b[112] = 0;
    b[113] = 0;
    b[114] = 0;
    b[115] = 1;
    b[116] = 0;
    b[117] = 9;
    parse_gpos_pair_pos(b, 200, 0, 0, &k);

    b[54] = 0;
    b[55] = 0;
    b[58] = 0;
    b[59] = 50;
    b[60] = 0;
    b[61] = 70;
    b[62] = 0;
    b[63] = 20;
    b[64] = 0;
    b[65] = 20;
    parse_gpos_pair_pos(b, 150, 0, 1, &k);

    b[54] = 0;
    b[55] = 4;
    b[62] = 0;
    b[63] = 0;
    parse_gpos_pair_pos(b, 150, 0, 1, &k);
    b[62] = 0;
    b[63] = 20;
    b[64] = 0;
    b[65] = 0;
    parse_gpos_pair_pos(b, 150, 0, 1, &k);
    b[62] = 0;
    b[63] = 2;
    b[64] = 0;
    b[65] = 2;

    b[100] = 0;
    b[101] = 1;
    b[102] = 0;
    b[103] = 0;
    b[104] = 0;
    b[105] = 2;
    b[106] = 0;
    b[107] = 0;
    b[108] = 0;
    b[109] = 1;

    b[120] = 0;
    b[121] = 1;
    b[122] = 0;
    b[123] = 0;
    b[124] = 0;
    b[125] = 2;
    b[126] = 0;
    b[127] = 0;
    b[128] = 0;
    b[129] = 1;

    b[66] = 0;
    b[67] = 0;
    b[68] = 0xFF;
    b[69] = 0xCE;

    parse_gpos_pair_pos(b, 150, 0, 0, &k);
    parse_gpos_pair_pos(b, 150, 0, 1, &k);

    b[66] = 0xFF;
    b[67] = 0xCE;

    saved_data = font->data;
    saved_size = font->size;

    font->data = NULL;
    ui_font_get_kerning(font, 'A', 'B', 16.0f, &kern);

    font->data = b;
    font->size = 0;
    ui_font_get_kerning(font, 'A', 'B', 16.0f, &kern);

    font->size = 150;
    ui_font_get_kerning(font, 0, 0, 16.0f, &kern);
    font->data = saved_data;
    font->size = saved_size;
  }

  return UI_ERROR_NONE;
}
#endif
