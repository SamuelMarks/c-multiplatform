/**
 * @file gif_encoder.c
 * @brief Pure ISO C89 multi-frame GIF89a median-cut quantizer and variable-code
 * LZW bitstream encoder.
 */

/* clang-format off */
#include "gif_encoder.h"
#include "../../src/ui_internal_mem.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/** @brief Number of RGB555 histogram buckets (32 * 32 * 32). */
#define GIF_HIST_BINS 32768
/** @brief Maximum LZW dictionary capacity (12-bit codes 0..4095). */
#define GIF_LZW_MAX_CODES 4096

/**
 * @struct gif_hist_entry
 * @brief Populated RGB555 color cluster accumulating exact 24-bit RGB888 sums.
 */
struct gif_hist_entry {
  unsigned long count; /**< Total pixel occurrences */
  unsigned long sum_r; /**< Accumulated 8-bit red values */
  unsigned long sum_g; /**< Accumulated 8-bit green values */
  unsigned long sum_b; /**< Accumulated 8-bit blue values */
  unsigned char r;     /**< Mean 8-bit red centroid */
  unsigned char g;     /**< Mean 8-bit green centroid */
  unsigned char b;     /**< Mean 8-bit blue centroid */
};

/**
 * @struct gif_box
 * @brief Median-cut bounding sub-box over a slice of `gif_hist_entry` items.
 */
struct gif_box {
  size_t start;         /**< First index in entry array */
  size_t count;         /**< Number of entries in box */
  unsigned long pixels; /**< Total pixel weight */
  unsigned char min_r;  /**< Minimum R8 */
  unsigned char max_r;  /**< Maximum R8 */
  unsigned char min_g;  /**< Minimum G8 */
  unsigned char max_g;  /**< Maximum G8 */
  unsigned char min_b;  /**< Minimum B8 */
  unsigned char max_b;  /**< Maximum B8 */
};

/**
 * @struct gif_quant_workspace
 * @brief Heap-allocated scratch workspace for median-cut quantization.
 */
struct gif_quant_workspace {
  unsigned long bin_counts[GIF_HIST_BINS];      /**< Per-RGB555 count */
  unsigned long bin_sum_r[GIF_HIST_BINS];       /**< Per-RGB555 red sum */
  unsigned long bin_sum_g[GIF_HIST_BINS];       /**< Per-RGB555 green sum */
  unsigned long bin_sum_b[GIF_HIST_BINS];       /**< Per-RGB555 blue sum */
  unsigned char bin_to_pal[GIF_HIST_BINS];      /**< Cached RGB555->palette */
  unsigned char bin_mapped[GIF_HIST_BINS];      /**< Non-zero if mapped */
  struct gif_hist_entry entries[GIF_HIST_BINS]; /**< Compact active bins */
  struct gif_box boxes[256];                    /**< Active median-cut boxes */
};

/**
 * @struct gif_lzw_state
 * @brief Streaming LZW trie + sub-block byte packer.
 */
struct gif_lzw_state {
  short next_table[GIF_LZW_MAX_CODES * 256]; /**< Trie transition `(code,ch)` */
  unsigned char block[256];                  /**< Current GIF data sub-block */
  unsigned int bit_buf;                      /**< Pending LSB-first bit queue */
  int bit_count;                             /**< Valid bits in `bit_buf` */
  int block_len;                             /**< Pending bytes in `block` */
};

/**
 * @struct gif_encoder
 * @brief Internal multi-frame GIF89a writer state.
 */
struct gif_encoder {
  FILE *fp;           /**< Open binary output stream */
  int width;          /**< Logical screen width */
  int height;         /**< Logical screen height */
  int loop_count;     /**< Loop count (`0` = infinite, `< 0` = no loop) */
  int header_written; /**< Non-zero once GIF89a header + GCT emitted */
};

/**
 * @brief Computes the 15-bit RGB555 bucket index for an 8-bit RGB triplet.
 * @param r 8-bit red.
 * @param g 8-bit green.
 * @param b 8-bit blue.
 * @return Bucket index in `[0, 32767]`.
 */
static size_t calc_rgb555_index(unsigned char r, unsigned char g,
                                unsigned char b) {
  return (((size_t)(r >> 3)) << 10) | (((size_t)(g >> 3)) << 5) |
         ((size_t)(b >> 3));
}

/**
 * @brief Computes squared Euclidean RGB distance between two 8-bit colors.
 * @param r0 First red.
 * @param g0 First green.
 * @param b0 First blue.
 * @param r1 Second red.
 * @param g1 Second green.
 * @param b1 Second blue.
 * @return Squared Euclidean distance.
 */
static unsigned long calc_color_dist_sq(unsigned char r0, unsigned char g0,
                                        unsigned char b0, unsigned char r1,
                                        unsigned char g1, unsigned char b1) {
  long dr = (long)r0 - (long)r1;
  long dg = (long)g0 - (long)g1;
  long db = (long)b0 - (long)b1;
  return (unsigned long)(dr * dr + dg * dg + db * db);
}

/**
 * @brief Updates the RGB min/max bounds and total pixel weight of a median-cut
 * box.
 * @param entries Compact histogram entry array.
 * @param box Target box to recompute.
 * @return UI_ERROR_NONE.
 */
static ui_error_t gif_box_update_bounds(const struct gif_hist_entry *entries,
                                        struct gif_box *box) {
  size_t i;
  unsigned char min_r = 255, max_r = 0;
  unsigned char min_g = 255, max_g = 0;
  unsigned char min_b = 255, max_b = 0;
  unsigned long pixels = 0;

  for (i = 0; i < box->count; ++i) {
    const struct gif_hist_entry *e = &entries[box->start + i];
    if (e->r < min_r) {
      min_r = e->r;
    }
    if (e->r > max_r) {
      max_r = e->r;
    }
    if (e->g < min_g) {
      min_g = e->g;
    }
    if (e->g > max_g) {
      max_g = e->g;
    }
    if (e->b < min_b) {
      min_b = e->b;
    }
    if (e->b > max_b) {
      max_b = e->b;
    }
    pixels += e->count;
  }

  box->min_r = min_r;
  box->max_r = max_r;
  box->min_g = min_g;
  box->max_g = max_g;
  box->min_b = min_b;
  box->max_b = max_b;
  box->pixels = pixels;
  return UI_ERROR_NONE;
}

/**
 * @brief Sorts a slice of histogram entries in-place along `axis` (`0=R`,
 * `1=G`, `2=B`) using Shell sort (strict C89, zero recursion).
 * @param entries Entry slice base pointer.
 * @param count Number of entries in slice.
 * @param axis Channel index (`0`, `1`, or `2`).
 * @return UI_ERROR_NONE.
 */
static ui_error_t gif_entries_sort_axis(struct gif_hist_entry *entries,
                                        size_t count, int axis) {
  size_t gap, i, j;
  for (gap = count / 2; gap > 0; gap /= 2) {
    for (i = gap; i < count; ++i) {
      struct gif_hist_entry temp = entries[i];
      unsigned char tv = (axis == 0) ? temp.r : ((axis == 1) ? temp.g : temp.b);
      j = i;
      while (j >= gap) {
        unsigned char jv = (axis == 0) ? entries[j - gap].r
                                       : ((axis == 1) ? entries[j - gap].g
                                                      : entries[j - gap].b);
        if (jv <= tv) {
          break;
        }
        entries[j] = entries[j - gap];
        j -= gap;
      }
      entries[j] = temp;
    }
  }
  return UI_ERROR_NONE;
}

ui_error_t gif_palette_quantize_rgba(const unsigned char *rgba,
                                     size_t pixel_count,
                                     unsigned char *out_palette,
                                     unsigned char *out_indices) {
  struct gif_quant_workspace *ws;
  size_t i, active_count = 0, box_count = 0, pal_used = 0;
  ui_error_t rc;

  if (!rgba || pixel_count == 0 || !out_palette || !out_indices) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  ws = (struct gif_quant_workspace *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct gif_quant_workspace));
  if (!ws) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  memset(ws, 0, sizeof(struct gif_quant_workspace));
  memset(out_palette, 0, 256 * 3);

  for (i = 0; i < pixel_count; ++i) {
    unsigned char r = rgba[i * 4 + 0];
    unsigned char g = rgba[i * 4 + 1];
    unsigned char b = rgba[i * 4 + 2];
    size_t idx = calc_rgb555_index(r, g, b);
    ws->bin_counts[idx] += 1UL;
    ws->bin_sum_r[idx] += (unsigned long)r;
    ws->bin_sum_g[idx] += (unsigned long)g;
    ws->bin_sum_b[idx] += (unsigned long)b;
  }

  for (i = 0; i < GIF_HIST_BINS; ++i) {
    if (ws->bin_counts[i] > 0) {
      unsigned long c = ws->bin_counts[i];
      struct gif_hist_entry *e = &ws->entries[active_count++];
      e->count = c;
      e->sum_r = ws->bin_sum_r[i];
      e->sum_g = ws->bin_sum_g[i];
      e->sum_b = ws->bin_sum_b[i];
      e->r = (unsigned char)((e->sum_r + c / 2UL) / c);
      e->g = (unsigned char)((e->sum_g + c / 2UL) / c);
      e->b = (unsigned char)((e->sum_b + c / 2UL) / c);
    }
  }

  if (active_count <= 256) {
    pal_used = active_count;
    for (i = 0; i < active_count; ++i) {
      out_palette[i * 3 + 0] = ws->entries[i].r;
      out_palette[i * 3 + 1] = ws->entries[i].g;
      out_palette[i * 3 + 2] = ws->entries[i].b;
    }
  } else {
    ws->boxes[0].start = 0;
    ws->boxes[0].count = active_count;
    rc = gif_box_update_bounds(ws->entries, &ws->boxes[0]);
    if (rc != UI_ERROR_NONE) {
      C_MULTIPLATFORM_FREE(ws);
      return rc;
    }
    box_count = 1;

    while (box_count < 256) {
      size_t best_idx = 0;
      unsigned long best_score = 0;
      int found_splittable = 0;

      for (i = 0; i < box_count; ++i) {
        if (ws->boxes[i].count > 1) {
          unsigned int dr =
              (unsigned int)(ws->boxes[i].max_r - ws->boxes[i].min_r);
          unsigned int dg =
              (unsigned int)(ws->boxes[i].max_g - ws->boxes[i].min_g);
          unsigned int db =
              (unsigned int)(ws->boxes[i].max_b - ws->boxes[i].min_b);
          unsigned int span = dr;
          unsigned long score;
          if (dg > span) {
            span = dg;
          }
          if (db > span) {
            span = db;
          }
          score =
              (unsigned long)(span + 1U) * (1UL + (ws->boxes[i].pixels >> 4));
          if (!found_splittable || score > best_score) {
            best_score = score;
            best_idx = i;
            found_splittable = 1;
          }
        }
      }

      if (!found_splittable) {
        break;
      }

      {
        struct gif_box *b = &ws->boxes[best_idx];
        unsigned int dr = (unsigned int)(b->max_r - b->min_r);
        unsigned int dg = (unsigned int)(b->max_g - b->min_g);
        unsigned int db = (unsigned int)(b->max_b - b->min_b);
        int axis = (dg >= dr && dg >= db) ? 1 : ((dr >= db) ? 0 : 2);
        unsigned long half_pixels = b->pixels / 2UL;
        unsigned long acc = 0;
        size_t split_offset = 1;

        rc = gif_entries_sort_axis(&ws->entries[b->start], b->count, axis);
        if (rc != UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(ws);
          return rc;
        }

        for (i = 0; i + 1 < b->count; ++i) {
          acc += ws->entries[b->start + i].count;
          if (acc >= half_pixels) {
            split_offset = i + 1;
            break;
          }
        }

        ws->boxes[box_count].start = b->start + split_offset;
        ws->boxes[box_count].count = b->count - split_offset;
        b->count = split_offset;

        rc = gif_box_update_bounds(ws->entries, b);
        if (rc != UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(ws);
          return rc;
        }
        rc = gif_box_update_bounds(ws->entries, &ws->boxes[box_count]);
        if (rc != UI_ERROR_NONE) {
          C_MULTIPLATFORM_FREE(ws);
          return rc;
        }
        box_count++;
      }
    }

    pal_used = box_count;
    for (i = 0; i < box_count; ++i) {
      size_t k;
      const struct gif_hist_entry *e0 = &ws->entries[ws->boxes[i].start];
      unsigned long tot = e0->count;
      unsigned long sr = e0->sum_r;
      unsigned long sg = e0->sum_g;
      unsigned long sb = e0->sum_b;
      for (k = 1; k < ws->boxes[i].count; ++k) {
        const struct gif_hist_entry *e = &ws->entries[ws->boxes[i].start + k];
        tot += e->count;
        sr += e->sum_r;
        sg += e->sum_g;
        sb += e->sum_b;
      }
      out_palette[i * 3 + 0] = (unsigned char)((sr + tot / 2UL) / tot);
      out_palette[i * 3 + 1] = (unsigned char)((sg + tot / 2UL) / tot);
      out_palette[i * 3 + 2] = (unsigned char)((sb + tot / 2UL) / tot);
    }
  }

  for (i = 0; i < pixel_count; ++i) {
    unsigned char r = rgba[i * 4 + 0];
    unsigned char g = rgba[i * 4 + 1];
    unsigned char b = rgba[i * 4 + 2];
    size_t bin = calc_rgb555_index(r, g, b);

    if (!ws->bin_mapped[bin]) {
      size_t p, best_p = 0;
      unsigned long best_d = 0xFFFFFFFFUL;
      for (p = 0; p < pal_used; ++p) {
        unsigned long d =
            calc_color_dist_sq(r, g, b, out_palette[p * 3 + 0],
                               out_palette[p * 3 + 1], out_palette[p * 3 + 2]);
        if (d < best_d) {
          best_d = d;
          best_p = p;
          if (d == 0) {
            break;
          }
        }
      }
      ws->bin_to_pal[bin] = (unsigned char)best_p;
      ws->bin_mapped[bin] = 1;
    }
    out_indices[i] = ws->bin_to_pal[bin];
  }

  C_MULTIPLATFORM_FREE(ws);
  return UI_ERROR_NONE;
}

/**
 * @brief Writes exact bytes to `fp`, returning `UI_ERROR_IO_FAILED` on short
 * write.
 * @param fp Output file pointer.
 * @param data Source byte buffer.
 * @param len Byte count.
 * @return UI_ERROR_NONE on success, or UI_ERROR_IO_FAILED.
 */
static ui_error_t gif_write_bytes(FILE *fp, const unsigned char *data,
                                  size_t len) {
  if (fwrite(data, 1, len, fp) != len) {
    return UI_ERROR_IO_FAILED;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Flushes the active LZW sub-block (`1..255` bytes) to disk.
 * @param fp Output file pointer.
 * @param st Active LZW state.
 * @return UI_ERROR_NONE on success, or UI_ERROR_IO_FAILED.
 */
static ui_error_t gif_lzw_flush_block(FILE *fp, struct gif_lzw_state *st) {
  unsigned char hdr;
  size_t len;
  ui_error_t rc;

  if (st->block_len <= 0) {
    return UI_ERROR_NONE;
  }
  len = (size_t)st->block_len;
  hdr = (unsigned char)st->block_len;
  st->block_len = 0;
  rc = gif_write_bytes(fp, &hdr, 1);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return gif_write_bytes(fp, st->block, len);
}

/**
 * @brief Appends a variable-width (`code_size` bits) LZW code LSB-first.
 * @param fp Output file pointer.
 * @param st Active LZW state.
 * @param code LZW code value.
 * @param code_size Width in bits (`9..12`).
 * @return UI_ERROR_NONE on success, or UI_ERROR_IO_FAILED.
 */
static ui_error_t gif_lzw_put_code(FILE *fp, struct gif_lzw_state *st, int code,
                                   int code_size) {
  ui_error_t rc;

  st->bit_buf |= ((unsigned int)code << st->bit_count);
  st->bit_count += code_size;

  while (st->bit_count >= 8) {
    st->block[st->block_len++] = (unsigned char)(st->bit_buf & 0xFFU);
    st->bit_buf >>= 8;
    st->bit_count -= 8;
    if (st->block_len == 255) {
      rc = gif_lzw_flush_block(fp, st);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
    }
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Compresses `pixel_count` 8-bit palette indices using GIF LZW.
 * @param fp Output file pointer.
 * @param indices Palette index array.
 * @param pixel_count Number of pixels.
 * @return UI_ERROR_NONE on success, UI_ERROR_OUT_OF_MEMORY, or
 * UI_ERROR_IO_FAILED.
 */
static ui_error_t gif_lzw_encode_indices(FILE *fp, struct gif_lzw_state *st,
                                         const unsigned char *indices,
                                         size_t pixel_count) {
  unsigned char min_code_byte = 8;
  unsigned char term_byte = 0;
  int clear_code = 256;
  int eoi_code = 257;
  int next_code = 258;
  int code_size = 9;
  int prefix;
  size_t i;
  ui_error_t rc;

  memset(st->next_table, 0xFF, sizeof(st->next_table));
  st->bit_buf = 0;
  st->bit_count = 0;
  st->block_len = 0;

  rc = gif_write_bytes(fp, &min_code_byte, 1);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = gif_lzw_put_code(fp, st, clear_code, code_size);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  prefix = (int)indices[0];
  for (i = 1; i < pixel_count; ++i) {
    int sym = (int)indices[i];
    int slot = prefix * 256 + sym;
    short cand = st->next_table[slot];

    if (cand >= 0) {
      prefix = (int)cand;
    } else {
      rc = gif_lzw_put_code(fp, st, prefix, code_size);
      if (rc != UI_ERROR_NONE) {
        return rc;
      }
      if (next_code < GIF_LZW_MAX_CODES) {
        st->next_table[slot] = (short)next_code;
        if (next_code == (1 << code_size) && code_size < 12) {
          code_size++;
        }
        next_code++;
      } else {
        rc = gif_lzw_put_code(fp, st, clear_code, code_size);
        if (rc != UI_ERROR_NONE) {
          return rc;
        }
        memset(st->next_table, 0xFF, sizeof(st->next_table));
        code_size = 9;
        next_code = 258;
      }
      prefix = sym;
    }
  }

  rc = gif_lzw_put_code(fp, st, prefix, code_size);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  rc = gif_lzw_put_code(fp, st, eoi_code, code_size);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }

  if (st->bit_count > 0) {
    st->block[st->block_len++] = (unsigned char)(st->bit_buf & 0xFFU);
    st->bit_buf = 0;
    st->bit_count = 0;
  }
  rc = gif_lzw_flush_block(fp, st);
  if (rc != UI_ERROR_NONE) {
    return rc;
  }
  return gif_write_bytes(fp, &term_byte, 1);
}

ui_error_t gif_encoder_open(const char *filepath, int width, int height,
                            int loop_count, struct gif_encoder **out_encoder) {
  struct gif_encoder *enc;
  FILE *fp = NULL;
#if defined(_MSC_VER)
  errno_t err;
#endif

  if (!filepath || !out_encoder || width <= 0 || width > 65535 || height <= 0 ||
      height > 65535) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  enc =
      (struct gif_encoder *)C_MULTIPLATFORM_MALLOC(sizeof(struct gif_encoder));
  if (!enc) {
    return UI_ERROR_OUT_OF_MEMORY;
  }

#if defined(_MSC_VER)
  err = fopen_s(&fp, filepath, "wb");
  if (err != 0 || !fp) {
    C_MULTIPLATFORM_FREE(enc);
    return UI_ERROR_IO_FAILED;
  }
#else
  fp = fopen(filepath, "wb");
  if (!fp) {
    C_MULTIPLATFORM_FREE(enc);
    return UI_ERROR_IO_FAILED;
  }
#endif

  enc->fp = fp;
  enc->width = width;
  enc->height = height;
  enc->loop_count = loop_count;
  enc->header_written = 0;
  *out_encoder = enc;
  return UI_ERROR_NONE;
}

ui_error_t gif_encoder_add_frame(struct gif_encoder *enc,
                                 const unsigned char *rgba_pixels,
                                 int delay_cs) {
  size_t pixel_count;
  unsigned char palette[256 * 3];
  unsigned char *indices = NULL;
  struct gif_lzw_state *lzw_st = NULL;
  unsigned char gce[8];
  unsigned char img_desc[10];
  int use_delay;
  ui_error_t rc;

  if (!enc || !enc->fp || !rgba_pixels || delay_cs < 0) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  use_delay = (delay_cs > 65535) ? 65535 : delay_cs;
  pixel_count = (size_t)enc->width * (size_t)enc->height;

  indices = (unsigned char *)C_MULTIPLATFORM_MALLOC(pixel_count);
  if (!indices) {
    return UI_ERROR_OUT_OF_MEMORY;
  }
  lzw_st = (struct gif_lzw_state *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct gif_lzw_state));
  if (!lzw_st) {
    C_MULTIPLATFORM_FREE(indices);
    return UI_ERROR_OUT_OF_MEMORY;
  }

  rc = gif_palette_quantize_rgba(rgba_pixels, pixel_count, palette, indices);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  if (!enc->header_written) {
    unsigned char hdr[13];
    memcpy(hdr, "GIF89a", 6);
    hdr[6] = (unsigned char)(enc->width & 0xFF);
    hdr[7] = (unsigned char)((enc->width >> 8) & 0xFF);
    hdr[8] = (unsigned char)(enc->height & 0xFF);
    hdr[9] = (unsigned char)((enc->height >> 8) & 0xFF);
    hdr[10] = 0xF7; /* GCT present, 8-bit color resolution, 256 entries */
    hdr[11] = 0x00;
    hdr[12] = 0x00;

    rc = gif_write_bytes(enc->fp, hdr, sizeof(hdr));
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }
    rc = gif_write_bytes(enc->fp, palette, sizeof(palette));
    if (rc != UI_ERROR_NONE) {
      goto cleanup;
    }

    if (enc->loop_count >= 0) {
      unsigned char netscape[19];
      unsigned int lc =
          (enc->loop_count > 65535) ? 65535U : (unsigned int)enc->loop_count;
      netscape[0] = 0x21;
      netscape[1] = 0xFF;
      netscape[2] = 0x0B;
      memcpy(&netscape[3], "NETSCAPE2.0", 11);
      netscape[14] = 0x03;
      netscape[15] = 0x01;
      netscape[16] = (unsigned char)(lc & 0xFFU);
      netscape[17] = (unsigned char)((lc >> 8) & 0xFFU);
      netscape[18] = 0x00;

      rc = gif_write_bytes(enc->fp, netscape, sizeof(netscape));
      if (rc != UI_ERROR_NONE) {
        goto cleanup;
      }
    }
    enc->header_written = 1;
  }

  /* Graphic Control Extension (disposal 1: do not dispose) */
  gce[0] = 0x21;
  gce[1] = 0xF9;
  gce[2] = 0x04;
  gce[3] = 0x04;
  gce[4] = (unsigned char)(use_delay & 0xFF);
  gce[5] = (unsigned char)((use_delay >> 8) & 0xFF);
  gce[6] = 0x00;
  gce[7] = 0x00;
  rc = gif_write_bytes(enc->fp, gce, sizeof(gce));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  /* Image Descriptor with per-frame 256-entry Local Color Table */
  img_desc[0] = 0x2C;
  img_desc[1] = 0x00;
  img_desc[2] = 0x00;
  img_desc[3] = 0x00;
  img_desc[4] = 0x00;
  img_desc[5] = (unsigned char)(enc->width & 0xFF);
  img_desc[6] = (unsigned char)((enc->width >> 8) & 0xFF);
  img_desc[7] = (unsigned char)(enc->height & 0xFF);
  img_desc[8] = (unsigned char)((enc->height >> 8) & 0xFF);
  img_desc[9] = 0x87;
  rc = gif_write_bytes(enc->fp, img_desc, sizeof(img_desc));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }
  rc = gif_write_bytes(enc->fp, palette, sizeof(palette));
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

  rc = gif_lzw_encode_indices(enc->fp, lzw_st, indices, pixel_count);
  if (rc != UI_ERROR_NONE) {
    goto cleanup;
  }

cleanup:
  C_MULTIPLATFORM_FREE(lzw_st);
  C_MULTIPLATFORM_FREE(indices);
  return rc;
}

ui_error_t gif_encoder_close(struct gif_encoder *enc) {
  unsigned char trailer = 0x3B;
  ui_error_t rc = UI_ERROR_NONE;

  if (!enc) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  if (enc->fp) {
    if (!enc->header_written) {
      unsigned char hdr[13];
      unsigned char empty_pal[256 * 3];
      memset(empty_pal, 0, sizeof(empty_pal));
      memcpy(hdr, "GIF89a", 6);
      hdr[6] = (unsigned char)(enc->width & 0xFF);
      hdr[7] = (unsigned char)((enc->width >> 8) & 0xFF);
      hdr[8] = (unsigned char)(enc->height & 0xFF);
      hdr[9] = (unsigned char)((enc->height >> 8) & 0xFF);
      hdr[10] = 0xF7;
      hdr[11] = 0x00;
      hdr[12] = 0x00;
      rc = gif_write_bytes(enc->fp, hdr, sizeof(hdr));
      if (rc != UI_ERROR_NONE) {
        goto close_fp;
      }
      rc = gif_write_bytes(enc->fp, empty_pal, sizeof(empty_pal));
      if (rc != UI_ERROR_NONE) {
        goto close_fp;
      }
    }
    rc = gif_write_bytes(enc->fp, &trailer, 1);
    if (rc != UI_ERROR_NONE) {
      goto close_fp;
    }
  close_fp:
    if (fclose(enc->fp) != 0 && rc == UI_ERROR_NONE) {
      rc = UI_ERROR_IO_FAILED;
    }
    enc->fp = NULL;
  }

  C_MULTIPLATFORM_FREE(enc);
  return rc;
}
