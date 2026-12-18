/**
 * @file test_md3_workspace_editors.c
 * @brief Branch coverage, mock dependency fault-injection, and OOM allocation
 * tests for Material 3 media and workspace components.
 */

/* clang-format off */
#include "material3/md3_media_workspace.h"
#include "ui_engine.h"
#include "ui_test_mock_mem.h"
#include "greatest.h"
#include <string.h>
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_md3_media_workspace_mock_fail;
extern int g_malloc_fail_countdown;
#endif

TEST test_md3_media_workspace_branch_coverage(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_icon *icon = NULL;
  struct md3_chat_bubble *bubble = NULL;
  struct md3_timeline *tl = NULL;
  struct md3_file_uploader *uploader = NULL;
  struct md3_video_player *player = NULL;
  struct md3_rich_text_editor *rte = NULL;
  struct md3_section_index *si = NULL;
  struct md3_dockable_layout *layout = NULL;
  int i;
  size_t words = 0;
  size_t chars = 0;
  char buf[64];
  ui_error_t rc;

  /* 1. md3_icon branches */
  rc = md3_icon_create(dummy_engine, &icon);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* md3_icon_set_font_axes bounds */
  rc = md3_icon_set_font_axes(icon, 99, 0, 0, 24.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_set_font_axes(icon, 901, 0, 0, 24.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_set_font_axes(icon, 400, -1, 0, 24.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_set_font_axes(icon, 400, 2, 0, 24.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_set_font_axes(icon, 400, 0, -51, 24.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_set_font_axes(icon, 400, 0, 201, 24.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_set_font_axes(icon, 400, 0, 0, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_icon_set_font_axes(icon, 400, 0, 0, -1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* md3_icon_set_rtl_mirroring 0 */
  rc = md3_icon_set_rtl_mirroring(icon, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, icon->rtl_mirroring);

  /* md3_icon_set_semantic with 0 and non-null */
  rc = md3_icon_set_semantic(icon, 0, "Ignored");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, icon->is_semantic);
  ASSERT_EQ('\0', icon->aria_label[0]);

  /* md3_icon_morph_to with 0.0f and 1.0f */
  rc = md3_icon_morph_to(icon, "M0 0", 0.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, icon->is_morphing);
  rc = md3_icon_morph_to(icon, "M0 0", 1.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, icon->is_morphing);

  /* md3_icon_set_glyph and svg_path with NULL icon->base */
  {
    struct ui_icon_base *saved_base = icon->base;
    icon->base = NULL;
    rc = md3_icon_set_glyph(icon, "test");
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_icon_set_svg_path(icon, "M0 0");
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    /* md3_icon_destroy with NULL base */
    rc = md3_icon_destroy(icon);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    /* restore and destroy base manually */
    rc = ui_icon_base_destroy(saved_base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* 2. md3_chat_bubble branches */
  rc = md3_chat_bubble_create(dummy_engine, MD3_CHAT_INCOMING, &bubble);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(MD3_CHAT_INCOMING, bubble->direction);

  /* NULL checks in set_message */
  rc = md3_chat_bubble_set_message(NULL, "hi", "now", MD3_MSG_SENT);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_chat_bubble_set_message(bubble, NULL, "now", MD3_MSG_SENT);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_chat_bubble_set_message(bubble, "hi", NULL, MD3_MSG_SENT);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* add_reaction bounds */
  rc = md3_chat_bubble_add_reaction(NULL, "👍", 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_chat_bubble_add_reaction(bubble, NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_chat_bubble_add_reaction(bubble, "👍", 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_chat_bubble_add_reaction(bubble, "👍", -1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Fill up reactions to 8, then 9th fails */
  for (i = 0; i < 8; ++i) {
    rc = md3_chat_bubble_add_reaction(bubble, "👍", i + 1);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  rc = md3_chat_bubble_add_reaction(bubble, "👍", 9);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  /* md3_chat_bubble_set_expressive 0 */
  rc = md3_chat_bubble_set_expressive(bubble, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, bubble->is_expressive);

  /* md3_chat_bubble_destroy with NULL base and NULL arena */
  {
    struct ui_chat_bubble_base *saved_base = bubble->base;
    struct ui_arena *saved_arena = bubble->arena;
    bubble->base = NULL;
    bubble->arena = NULL;
    rc = md3_chat_bubble_destroy(bubble);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_chat_bubble_base_destroy(saved_base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_arena_destroy(saved_arena);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* 3. md3_timeline branches */
  rc = md3_timeline_create(dummy_engine, MD3_TIMELINE_VERTICAL, &tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_timeline_set_opposing(tl, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, tl->is_opposing);

  rc = md3_timeline_set_expressive(tl, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, tl->is_expressive);

  /* add_node NULL checks */
  rc = md3_timeline_add_node(NULL, "T", "D", MD3_MARKER_FILLED, MD3_LINE_SOLID);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_timeline_add_node(tl, NULL, "D", MD3_MARKER_FILLED, MD3_LINE_SOLID);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_timeline_add_node(tl, "T", NULL, MD3_MARKER_FILLED, MD3_LINE_SOLID);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Fill up items to 32 */
  for (i = 0; i < 32; ++i) {
    rc = md3_timeline_add_node(tl, "T", "D", MD3_MARKER_FILLED, MD3_LINE_SOLID);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  /* 33rd node is added to base, but item_count cap at 32 is hit */
  rc = md3_timeline_add_node(tl, "T", "D", MD3_MARKER_FILLED, MD3_LINE_SOLID);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(32, tl->item_count);

  /* destroy with NULL base */
  {
    struct ui_timeline_base *saved_base = tl->base;
    tl->base = NULL;
    rc = md3_timeline_add_node(tl, "T", "D", MD3_MARKER_FILLED, MD3_LINE_SOLID);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_timeline_destroy(tl);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_timeline_base_destroy(saved_base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* 4. md3_file_uploader branches */
  rc = md3_file_uploader_create(dummy_engine, &uploader);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_file_uploader_set_max_files(uploader, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_file_uploader_set_max_files(uploader, -5);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_file_uploader_set_allowed_formats(uploader, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', uploader->allowed_formats[0]);

  rc = md3_file_uploader_set_allowed_formats(uploader, ".png,.jpg");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_file_uploader_set_max_files(uploader, 2);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_file_uploader_add_file(uploader, NULL, 100);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_file_uploader_add_file(uploader, "f1.png", 100);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_file_uploader_add_file(uploader, "f2.png", 200);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  /* exceeds max_files */
  rc = md3_file_uploader_add_file(uploader, "f3.png", 300);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  /* Test file count cap at 32 */
  rc = md3_file_uploader_set_max_files(uploader, 50);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  for (i = 2; i < 32; ++i) {
    rc = md3_file_uploader_add_file(uploader, "more.png", 100);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }
  /* 33rd file exceeds 32 limit even though max_files is 50 */
  rc = md3_file_uploader_add_file(uploader, "overflow.png", 100);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);

  /* progress bounds */
  rc = md3_file_uploader_set_file_progress(uploader, -1, 0.5f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_file_uploader_set_file_progress(uploader, 50, 0.5f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_file_uploader_set_file_progress(uploader, 0, -0.1f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_file_uploader_set_file_progress(uploader, 0, 1.1f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_file_uploader_set_drag_over(uploader, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, uploader->is_drag_over);

  rc = md3_file_uploader_set_expressive(uploader, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, uploader->is_expressive);

  rc = md3_file_uploader_destroy(uploader);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 5. md3_video_player branches */
  rc = md3_video_player_create(dummy_engine, &player);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_video_player_seek(player, -1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_video_player_set_volume(player, -0.1f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_video_player_set_volume(player, 1.1f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_video_player_set_playback_speed(player, 0.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_video_player_set_playback_speed(player, -1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_video_player_set_fullscreen(player, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, player->base.is_fullscreen);

  rc = md3_video_player_set_expressive(player, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, player->is_expressive);

  rc = md3_video_player_get_playback_direction(player, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_video_player_destroy(player);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* 6. md3_rich_text_editor branches */
  rc = md3_rich_text_editor_create(dummy_engine, &rte);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_rich_text_editor_set_text(rte, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', rte->text_buffer[0]);

  /* Word count with multiple words and spaces/tabs/newlines */
  rc = md3_rich_text_editor_set_text(rte, "  hello \t world \n test  ");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_rich_text_editor_get_word_count(rte, &words, &chars);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(3, (int)words);

  rc = md3_rich_text_editor_get_word_count(NULL, &words, &chars);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_rich_text_editor_get_word_count(rte, NULL, &chars);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_rich_text_editor_get_word_count(rte, &words, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_rich_text_editor_apply_format(NULL, "b");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_rich_text_editor_apply_format(rte, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_rich_text_editor_set_expressive(rte, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, rte->is_expressive);

  /* undo/redo with NULL base */
  {
    struct ui_rich_text_editor_base *saved_base = rte->base;
    rte->base = NULL;
    rc = md3_rich_text_editor_undo(rte);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_rich_text_editor_redo(rte);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_rich_text_editor_destroy(rte);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_rich_text_editor_base_destroy(saved_base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* 7. md3_section_index branches */
  rc = md3_section_index_create(dummy_engine, &si);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_section_index_set_sections(NULL, NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_section_index_set_sections(si, NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_section_index_get_active_section(si, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_section_index_set_magnifier(si, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, si->show_magnifier);

  rc = md3_section_index_set_rtl(si, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, si->is_rtl);

  rc = md3_section_index_set_expressive(si, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, si->is_expressive);

  /* NULL base */
  {
    struct ui_section_index_base *saved_base = si->base;
    const char *sec[] = {"A", "B"};
    si->base = NULL;
    rc = md3_section_index_set_sections(si, sec, 2);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_section_index_set_active_section(si, 0);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_section_index_destroy(si);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_section_index_base_destroy(saved_base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  /* 8. md3_dockable_layout branches */
  rc = md3_dockable_layout_create(dummy_engine, &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_dockable_layout_serialize(layout, NULL, sizeof(buf));
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_dockable_layout_set_expressive(layout, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, layout->is_expressive);

  /* NULL base */
  {
    struct ui_dockable_layout_base *saved_base = layout->base;
    layout->base = NULL;
    rc = md3_dockable_layout_dock_panel(layout, 1, 0, UI_DOCK_EDGE_LEFT);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_dockable_layout_remove_panel(layout, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_dockable_layout_serialize(layout, buf, sizeof(buf));
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_dockable_layout_destroy(layout);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    rc = ui_dockable_layout_base_destroy(saved_base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  PASS();
}

TEST test_md3_media_workspace_mock_failures(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_icon *icon = NULL;
  struct md3_chat_bubble *bubble = NULL;
  struct md3_timeline *tl = NULL;
  struct md3_file_uploader *uploader = NULL;
  struct md3_video_player *player = NULL;
  struct md3_rich_text_editor *rte = NULL;
  struct md3_section_index *si = NULL;
  struct md3_dockable_layout *layout = NULL;
  const char *sec[] = {"A"};
  ui_error_t rc;

  /* Mock 1: icon base create fails */
  g_md3_media_workspace_mock_fail = 1;
  rc = md3_icon_create(dummy_engine, &icon);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 2: icon base destroy fails */
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_icon_create(dummy_engine, &icon);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 2;
  rc = md3_icon_destroy(icon);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;

  /* Mock 3: icon set glyph fails */
  rc = md3_icon_create(dummy_engine, &icon);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 3;
  rc = md3_icon_set_glyph(icon, "star");
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_icon_destroy(icon);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 4: chat bubble arena create fails */
  g_md3_media_workspace_mock_fail = 4;
  rc = md3_chat_bubble_create(dummy_engine, MD3_CHAT_INCOMING, &bubble);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 5: chat bubble base create fails */
  g_md3_media_workspace_mock_fail = 5;
  rc = md3_chat_bubble_create(dummy_engine, MD3_CHAT_INCOMING, &bubble);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 6: chat bubble base destroy fails */
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_chat_bubble_create(dummy_engine, MD3_CHAT_INCOMING, &bubble);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 6;
  rc = md3_chat_bubble_destroy(bubble);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 7: chat bubble arena destroy fails */
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_chat_bubble_create(dummy_engine, MD3_CHAT_INCOMING, &bubble);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 7;
  rc = md3_chat_bubble_destroy(bubble);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;

  /* Mock 8: timeline base create fails */
  g_md3_media_workspace_mock_fail = 8;
  rc = md3_timeline_create(dummy_engine, MD3_TIMELINE_VERTICAL, &tl);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 9: timeline base destroy fails */
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_timeline_create(dummy_engine, MD3_TIMELINE_VERTICAL, &tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 9;
  rc = md3_timeline_destroy(tl);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;

  /* Mock 10: timeline add node fails */
  rc = md3_timeline_create(dummy_engine, MD3_TIMELINE_VERTICAL, &tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 10;
  rc = md3_timeline_add_node(tl, "T", "D", MD3_MARKER_FILLED, MD3_LINE_SOLID);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_timeline_destroy(tl);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 11: file uploader init fails */
  g_md3_media_workspace_mock_fail = 11;
  rc = md3_file_uploader_create(dummy_engine, &uploader);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 12: file uploader destroy fails */
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_file_uploader_create(dummy_engine, &uploader);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 12;
  rc = md3_file_uploader_destroy(uploader);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;

  /* Mock 13: video player init fails */
  g_md3_media_workspace_mock_fail = 13;
  rc = md3_video_player_create(dummy_engine, &player);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 14: rich text editor base create fails */
  g_md3_media_workspace_mock_fail = 14;
  rc = md3_rich_text_editor_create(dummy_engine, &rte);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 15: rich text editor base destroy fails */
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_rich_text_editor_create(dummy_engine, &rte);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 15;
  rc = md3_rich_text_editor_destroy(rte);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;

  /* Mock 16: section index base create fails */
  g_md3_media_workspace_mock_fail = 16;
  rc = md3_section_index_create(dummy_engine, &si);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 17: section index base destroy fails */
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_section_index_create(dummy_engine, &si);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 17;
  rc = md3_section_index_destroy(si);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;

  /* Mock 18: section index set sections fails */
  rc = md3_section_index_create(dummy_engine, &si);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 18;
  rc = md3_section_index_set_sections(si, sec, 1);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;

  /* Mock 19: section index set active section fails */
  g_md3_media_workspace_mock_fail = 19;
  rc = md3_section_index_set_active_section(si, 0);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_section_index_destroy(si);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Mock 20: dockable layout create fails */
  g_md3_media_workspace_mock_fail = 20;
  rc = md3_dockable_layout_create(dummy_engine, &layout);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);

  /* Mock 21: dockable layout destroy fails */
  g_md3_media_workspace_mock_fail = 0;
  rc = md3_dockable_layout_create(dummy_engine, &layout);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  g_md3_media_workspace_mock_fail = 21;
  rc = md3_dockable_layout_destroy(layout);
  ASSERT_EQ(UI_ERROR_UNKNOWN, rc);
  g_md3_media_workspace_mock_fail = 0;

#endif
  PASS();
}

TEST test_md3_media_workspace_oom_alloc(void) {
#ifdef UI_TEST_MOCK_ALLOC
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_icon *icon = NULL;
  struct md3_chat_bubble *bubble = NULL;
  struct md3_timeline *tl = NULL;
  struct md3_file_uploader *uploader = NULL;
  struct md3_video_player *player = NULL;
  struct md3_rich_text_editor *rte = NULL;
  struct md3_section_index *si = NULL;
  struct md3_dockable_layout *layout = NULL;
  ui_error_t rc;

  /* Icon create OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_icon_create(dummy_engine, &icon);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Chat bubble create OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_chat_bubble_create(dummy_engine, MD3_CHAT_INCOMING, &bubble);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Timeline create OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_timeline_create(dummy_engine, MD3_TIMELINE_VERTICAL, &tl);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* File uploader create OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_file_uploader_create(dummy_engine, &uploader);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Video player create OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_video_player_create(dummy_engine, &player);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Rich text editor create OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_rich_text_editor_create(dummy_engine, &rte);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Section index create OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_section_index_create(dummy_engine, &si);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;

  /* Dockable layout create OOM */
  g_malloc_fail_countdown = 0;
  rc = md3_dockable_layout_create(dummy_engine, &layout);
  ASSERT_EQ(UI_ERROR_OUT_OF_MEMORY, rc);
  g_malloc_fail_countdown = -1;
#endif
  PASS();
}

/** @brief Test suite for Material 3 media/workspace branches, mocks, and OOM.
 */
SUITE(suite_md3_workspace_editors) {
  RUN_TEST(test_md3_media_workspace_branch_coverage);
  RUN_TEST(test_md3_media_workspace_mock_failures);
  RUN_TEST(test_md3_media_workspace_oom_alloc);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Material 3 workspace editor branch and OOM tests.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Zero on success, non-zero on failure.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(suite_md3_workspace_editors);
  GREATEST_MAIN_END();
}
