/**
 * @file test_gif_encoder.c
 * @brief Unit and OOM fault-injection tests for the pure-C89 GIF89a encoder.
 */

/* clang-format off */
#include "gif_encoder.h"
#include "greatest.h"
#include "ui_test_mock_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

SUITE(gif_encoder_suite);

TEST test_gif_quantizer_exact_and_mediancut(void) {
  unsigned char small_rgba[4 * 4];
  unsigned char pal[256 * 3];
  unsigned char idx[4];
  unsigned char *grad_rgba = NULL;
  unsigned char *grad_idx = NULL;
  size_t n = 64 * 64;
  size_t i;
  ui_error_t rc;

  memset(small_rgba, 0, sizeof(small_rgba));
  /* 2 exact UI colors: Fluent Brand (#0F6CBD) and White (#FFFFFF) */
  small_rgba[0] = 15;
  small_rgba[1] = 108;
  small_rgba[2] = 189;
  small_rgba[3] = 255;
  small_rgba[4] = 255;
  small_rgba[5] = 255;
  small_rgba[6] = 255;
  small_rgba[7] = 255;
  small_rgba[8] = 15;
  small_rgba[9] = 108;
  small_rgba[10] = 189;
  small_rgba[11] = 255;
  small_rgba[12] = 255;
  small_rgba[13] = 255;
  small_rgba[14] = 255;
  small_rgba[15] = 255;

  rc = gif_palette_quantize_rgba(NULL, 4, pal, idx);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_palette_quantize_rgba(small_rgba, 0, pal, idx);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_palette_quantize_rgba(small_rgba, 4, NULL, idx);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_palette_quantize_rgba(small_rgba, 4, pal, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  g_malloc_fail_countdown = 0;
  rc = gif_palette_quantize_rgba(small_rgba, 4, pal, idx);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  rc = gif_palette_quantize_rgba(small_rgba, 4, pal, idx);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(idx[0], idx[2]);
  ASSERT_EQ(idx[1], idx[3]);
  ASSERT(idx[0] != idx[1]);
  /* Verify exact 24-bit RGB888 preservation for #0F6CBD */
  ASSERT_EQ(15, pal[idx[0] * 3 + 0]);
  ASSERT_EQ(108, pal[idx[0] * 3 + 1]);
  ASSERT_EQ(189, pal[idx[0] * 3 + 2]);

  /* > 256 distinct RGB555 colors to exercise full 256-box median-cut split */
  grad_rgba = (unsigned char *)malloc(n * 4);
  grad_idx = (unsigned char *)malloc(n);
  ASSERT(grad_rgba != NULL && grad_idx != NULL);

  for (i = 0; i < n; ++i) {
    grad_rgba[i * 4 + 0] = (unsigned char)((i * 7U) & 0xFFU);
    grad_rgba[i * 4 + 1] = (unsigned char)(((i >> 3) * 13U) & 0xFFU);
    grad_rgba[i * 4 + 2] = (unsigned char)(((i >> 5) * 29U) & 0xFFU);
    grad_rgba[i * 4 + 3] = 255;
  }

  rc = gif_palette_quantize_rgba(grad_rgba, n, pal, grad_idx);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  free(grad_rgba);
  free(grad_idx);
  PASS();
}

TEST test_gif_encoder_multiframe_and_oom(void) {
  const char *gif_path = "test_anim_check.gif";
  const char *empty_gif_path = "test_empty_check.gif";
  struct gif_encoder *enc = NULL;
  unsigned char *frame = NULL;
  unsigned char *file_bytes = NULL;
  size_t w = 96, h = 96, i;
  FILE *fp = NULL;
  long fsize = 0;
  int found_netscape = 0;
  int gce_count = 0;
  ui_error_t rc;
  int total_allocs;
  int c;

  rc = gif_encoder_open(NULL, 16, 16, 0, &enc);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_encoder_open(gif_path, 0, 16, 0, &enc);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_encoder_open(gif_path, 16, -1, 0, &enc);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_encoder_open(gif_path, 70000, 16, 0, &enc);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_encoder_open(gif_path, 16, 16, 0, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_encoder_open("/nonexistent_dir_xyz_999/out.gif", 16, 16, 0, &enc);
  ASSERT_EQ(UI_ERROR_IO_FAILED, rc);
  rc = gif_encoder_close(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  g_malloc_fail_countdown = 0;
  rc = gif_encoder_open(gif_path, 16, 16, 0, &enc);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Close immediately without frames */
  rc = gif_encoder_open(empty_gif_path, 8, 8, -1, &enc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = gif_encoder_add_frame(NULL, (const unsigned char *)"1234", 2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_encoder_add_frame(enc, NULL, 2);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_encoder_add_frame(enc, (const unsigned char *)"1234", -1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = gif_encoder_close(enc);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  remove(empty_gif_path);

  /* Record 3 noisy/patterned 96x96 frames (9,216 px -> exercises LZW table
   * clear > 4096 codes + multi-sub-block flushing + NETSCAPE2.0) */
  frame = (unsigned char *)malloc(w * h * 4);
  ASSERT(frame != NULL);

  rc = gif_encoder_open(gif_path, (int)w, (int)h, 0, &enc);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  for (c = 0; c < 3; ++c) {
    for (i = 0; i < w * h; ++i) {
      unsigned int v = (unsigned int)(i * 73U + (size_t)c * 997U + (i >> 3));
      frame[i * 4 + 0] = (unsigned char)(v & 0xFFU);
      frame[i * 4 + 1] = (unsigned char)((v >> 4) & 0xFFU);
      frame[i * 4 + 2] = (unsigned char)((v >> 8) & 0xFFU);
      frame[i * 4 + 3] = 255;
    }
    rc = gif_encoder_add_frame(enc, frame, 2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* OOM sweep on gif_encoder_add_frame */
  g_malloc_fail_countdown = -1;
  g_malloc_called = 0;
  rc = gif_encoder_add_frame(enc, frame, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  total_allocs = g_malloc_called;
  for (c = 0; c < total_allocs; ++c) {
    g_malloc_fail_countdown = c;
    rc = gif_encoder_add_frame(enc, frame, 2);
    ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  }
  g_malloc_fail_countdown = -1;

  rc = gif_encoder_close(enc);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Validate GIF89a header, NETSCAPE2.0 loop block, 4 GCE blocks, and 0x3B
   * trailer */
#if defined(_MSC_VER)
  {
    errno_t ferr = fopen_s(&fp, gif_path, "rb");
    ASSERT_EQ(0, ferr);
  }
#else
  fp = fopen(gif_path, "rb");
#endif
  ASSERT(fp != NULL);
  ASSERT_EQ(0, fseek(fp, 0, SEEK_END));
  fsize = ftell(fp);
  ASSERT(fsize > 800);
  ASSERT_EQ(0, fseek(fp, 0, SEEK_SET));
  file_bytes = (unsigned char *)malloc((size_t)fsize);
  ASSERT(file_bytes != NULL);
  ASSERT_EQ((size_t)fsize, fread(file_bytes, 1, (size_t)fsize, fp));
  fclose(fp);

  ASSERT_EQ(0, memcmp(file_bytes, "GIF89a", 6));
  ASSERT_EQ(0x3B, file_bytes[fsize - 1]);

  for (i = 0; i + 11 < (size_t)fsize; ++i) {
    static const unsigned char expected_gce[8] = {0x21, 0xF9, 0x04, 0x04,
                                                  0x02, 0x00, 0x00, 0x00};
    if (memcmp(&file_bytes[i], "NETSCAPE2.0", 11) == 0) {
      found_netscape = 1;
    }
    if (memcmp(&file_bytes[i], expected_gce, 8) == 0) {
      gce_count++;
    }
  }
  ASSERT_EQ(1, found_netscape);
  ASSERT_EQ(4, gce_count);

  free(file_bytes);
  free(frame);
  remove(gif_path);
  PASS();
}

SUITE(gif_encoder_suite) {
  RUN_TEST(test_gif_quantizer_exact_and_mediancut);
  RUN_TEST(test_gif_encoder_multiframe_and_oom);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(gif_encoder_suite);
  GREATEST_MAIN_END();
}
