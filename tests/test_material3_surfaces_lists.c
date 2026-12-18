/**
 * @file test_material3_surfaces_lists.c
 * @brief Unit tests for Material 3 card, divider, list, carousel, and chip
 * widgets.
 */

/* clang-format off */
#include "greatest.h"
#include "material3/md3_card.h"
#include "material3/md3_carousel.h"
#include "material3/md3_chip.h"
#include "material3/md3_divider.h"
#include "material3/md3_list.h"
#include "ui_error.h"
#include "ui_test_mock_mem.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

TEST test_md3_card_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_card *card = NULL;
  struct ui_card_base *base = NULL;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_card_create(NULL, MD3_CARD_ELEVATED, &card);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_card_create(dummy_engine, (enum md3_card_variant) - 1, &card);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_card_create(dummy_engine, MD3_CARD_VARIANT_COUNT, &card);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_card_create(dummy_engine, MD3_CARD_ELEVATED, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_set_title(NULL, "Headline Card");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_set_subtitle(NULL, "Supporting text");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_set_header(NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_set_content(NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_set_actions(NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_create(dummy_engine, MD3_CARD_ELEVATED, &card);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(card != NULL);

  rc = md3_card_get_base(card, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_get_base(card, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_card_set_title(card, "Headline Card");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("Headline Card", card->title);

  rc = md3_card_set_title(card, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_set_subtitle(card, "Supporting text");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("Supporting text", card->subtitle);

  rc = md3_card_set_subtitle(card, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_card_set_header(card, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_card_set_content(card, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_card_set_actions(card, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  {
    struct md3_card *card2 = NULL;
    rc = md3_card_create(dummy_engine, MD3_CARD_ELEVATED, &card2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(card2 != NULL);
    ui_card_base_destroy(card2->base);
    card2->base = NULL;
    rc = md3_card_destroy(card2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_card_destroy(card);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_divider_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_divider *div = NULL;
  struct ui_divider_base *base = NULL;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_divider_create(NULL, UI_DIVIDER_ORIENTATION_HORIZONTAL, 0, &div);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_divider_create(dummy_engine, (enum ui_divider_orientation) - 1, 0,
                          &div);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_divider_create(dummy_engine, (enum ui_divider_orientation)99, 0,
                          &div);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_divider_create(dummy_engine, UI_DIVIDER_ORIENTATION_HORIZONTAL, 0,
                          NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_divider_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_divider_set_orientation(NULL, UI_DIVIDER_ORIENTATION_VERTICAL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_divider_set_inset(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_divider_get_base(NULL, &base);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  /* Creation with vertical orientation and is_inset = 0 */
  rc = md3_divider_create(dummy_engine, UI_DIVIDER_ORIENTATION_VERTICAL, 0,
                          &div);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(div != NULL);
  ASSERT_EQ(0, div->is_inset);
  ASSERT_EQ(UI_DIVIDER_ORIENTATION_VERTICAL, div->orientation);
  rc = md3_divider_destroy(div);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  /* Creation with horizontal orientation and is_inset = 1 */
  rc = md3_divider_create(dummy_engine, UI_DIVIDER_ORIENTATION_HORIZONTAL, 1,
                          &div);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(div != NULL);
  ASSERT_EQ(1, div->is_inset);

  rc = md3_divider_get_base(div, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_divider_get_base(div, &base);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(base != NULL);

  rc = md3_divider_set_orientation(div, (enum ui_divider_orientation) - 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_divider_set_orientation(div, (enum ui_divider_orientation)99);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_divider_set_orientation(div, UI_DIVIDER_ORIENTATION_VERTICAL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_DIVIDER_ORIENTATION_VERTICAL, div->orientation);

  rc = md3_divider_set_orientation(div, UI_DIVIDER_ORIENTATION_HORIZONTAL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(UI_DIVIDER_ORIENTATION_HORIZONTAL, div->orientation);

  rc = md3_divider_set_inset(div, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, div->is_inset);

  rc = md3_divider_set_inset(div, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, div->is_inset);

  {
    struct md3_divider *div2 = NULL;
    rc = md3_divider_create(dummy_engine, UI_DIVIDER_ORIENTATION_HORIZONTAL, 0,
                            &div2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(div2 != NULL);
    rc = ui_divider_base_destroy(div2->base);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    div2->base = NULL;
    rc = md3_divider_set_orientation(div2, UI_DIVIDER_ORIENTATION_VERTICAL);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_divider_set_inset(div2, 1);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_divider_destroy(div2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_divider_destroy(div);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_list_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_list *list = NULL;
  struct md3_list_item *item = NULL;
  struct md3_list_item *item_alt = NULL;
  struct md3_list_item dummy_item;
  struct ui_component *comp = NULL;
  int selected = 0;
  ui_error_t rc;

  /* Invalid args */
  rc = md3_list_create(NULL, &list);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_create(dummy_engine, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_list_set_segmented(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_list_create(dummy_engine, &list);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(list != NULL);

  rc = md3_list_set_segmented(list, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, list->is_segmented);
  rc = md3_list_set_segmented(list, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, list->is_segmented);

  /* Item lifecycle */
  rc = md3_list_item_create(NULL, MD3_LIST_ITEM_TWO_LINE, &item);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_create(dummy_engine, (enum md3_list_item_lines)0, &item);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_create(dummy_engine, (enum md3_list_item_lines)4, &item);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_create(dummy_engine, MD3_LIST_ITEM_TWO_LINE, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_list_item_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_list_item_create(dummy_engine, MD3_LIST_ITEM_ONE_LINE, &item_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_list_item_destroy(item_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_list_item_create(dummy_engine, MD3_LIST_ITEM_THREE_LINE, &item_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_list_item_destroy(item_alt);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  item_alt = NULL;

  rc = md3_list_item_create(dummy_engine, MD3_LIST_ITEM_TWO_LINE, &item);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(item != NULL);

  rc = md3_list_item_set_headline(NULL, "h");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_set_headline(item, "Headline text");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_list_item_set_headline(item, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', item->headline[0]);

  rc = md3_list_item_set_supporting_text(NULL, "s");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_set_supporting_text(item, "Supporting line text");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_list_item_set_supporting_text(item, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', item->supporting_text[0]);

  rc = md3_list_item_set_trailing_supporting_text(NULL, "t");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_set_trailing_supporting_text(item, "10m ago");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_list_item_set_trailing_supporting_text(item, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ('\0', item->trailing_supporting_text[0]);

  rc = md3_list_item_set_selected(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_set_selected(item, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_list_item_get_selected(NULL, &selected);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_get_selected(item, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_get_selected(item, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, selected);
  rc = md3_list_item_set_selected(item, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_list_item_get_selected(item, &selected);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, selected);

  rc = md3_list_item_get_component(NULL, &comp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_item_get_component(item, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  memset(&dummy_item, 0, sizeof(dummy_item));
  rc = md3_list_item_get_component(&dummy_item, &comp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_list_item_get_component(item, &comp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(comp != NULL);

  rc = md3_list_append_item(NULL, item);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_append_item(list, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_list_append_item(list, &dummy_item);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  {
    struct md3_list dummy_list;
    memset(&dummy_list, 0, sizeof(dummy_list));
    rc = md3_list_append_item(&dummy_list, item);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  }

  rc = md3_list_append_item(list, item);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_list_item_destroy(item);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_list_destroy(list);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

static ui_error_t mock_carousel_create_node(size_t index,
                                            struct ui_dom_node **out_node,
                                            void *user_data) {
  if (index > 1000 || user_data == (void *)1) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return ui_dom_node_create(UI_DOM_NODE_TYPE_ELEMENT, out_node);
}

static ui_error_t mock_carousel_update_node(size_t index,
                                            struct ui_dom_node *node,
                                            void *user_data) {
  if (index > 1000 || !node || user_data == (void *)1) {
    return UI_ERROR_INVALID_ARGUMENT;
  }
  return UI_ERROR_NONE;
}

TEST test_md3_carousel_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_carousel *carousel = NULL;
  struct ui_carousel_config cfg;
  struct ui_component *comp = NULL;
  ui_error_t rc;

  memset(&cfg, 0, sizeof(cfg));
  cfg.orientation = UI_CAROUSEL_ORIENTATION_HORIZONTAL;
  cfg.initial_item_count = 5;
  cfg.item_size = 200.0f;
  cfg.create_node = mock_carousel_create_node;
  cfg.update_node = mock_carousel_update_node;

  /* Invalid arguments */
  rc = md3_carousel_create(NULL, MD3_CAROUSEL_LAYOUT_MULTI_BROWSE, &cfg,
                           &carousel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_carousel_create(dummy_engine, (enum md3_carousel_layout_type) - 1,
                           &cfg, &carousel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_carousel_create(dummy_engine, MD3_CAROUSEL_LAYOUT_COUNT, &cfg,
                           &carousel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_carousel_create(dummy_engine, MD3_CAROUSEL_LAYOUT_MULTI_BROWSE, NULL,
                           &carousel);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_carousel_create(dummy_engine, MD3_CAROUSEL_LAYOUT_MULTI_BROWSE, &cfg,
                           NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_carousel_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_carousel_set_mask_morphing(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_carousel_set_corner_radius(NULL, 32.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_carousel_scroll_to(NULL, 0, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_carousel_get_component(NULL, &comp);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_carousel_create(dummy_engine, MD3_CAROUSEL_LAYOUT_MULTI_BROWSE, &cfg,
                           &carousel);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(carousel != NULL);

  rc = md3_carousel_get_component(carousel, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_carousel_set_corner_radius(carousel, -1.0f);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_carousel_set_mask_morphing(carousel, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, carousel->dynamic_mask_morphing);

  rc = md3_carousel_set_mask_morphing(carousel, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, carousel->dynamic_mask_morphing);

  rc = md3_carousel_set_corner_radius(carousel, 32.0f);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_carousel_scroll_to(carousel, 2, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_carousel_get_component(carousel, &comp);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(comp != NULL);

  {
    struct ui_carousel_base *saved_base = carousel->base;
    carousel->base = NULL;
    rc = md3_carousel_scroll_to(carousel, 0, 0);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    rc = md3_carousel_get_component(carousel, &comp);
    ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
    carousel->base = saved_base;
  }

  rc = md3_carousel_destroy(carousel);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

TEST test_md3_chip_lifecycle(void) {
  struct ui_engine *dummy_engine = (struct ui_engine *)0x1234;
  struct md3_chip *chip = NULL;
  const char *label = NULL;
  size_t count = 0;
  ui_error_t rc;

  /* Invalid arguments */
  rc = md3_chip_create(NULL, MD3_CHIP_FILTER, &chip, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_chip_create(dummy_engine, (enum md3_chip_type) - 1, &chip, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_chip_create(dummy_engine, MD3_CHIP_TYPE_COUNT, &chip, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);
  rc = md3_chip_create(dummy_engine, MD3_CHIP_FILTER, NULL, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_destroy(NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_set_elevated(NULL, 1);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_add(NULL, "First Chip");
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_remove(NULL, 0);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_get_count(NULL, &count);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_get_label(NULL, 0, &label);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_create(dummy_engine, MD3_CHIP_FILTER, &chip, NULL);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT(chip != NULL);

  rc = md3_chip_get_count(chip, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_get_label(chip, 0, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_add(chip, NULL);
  ASSERT_EQ(UI_ERROR_INVALID_ARGUMENT, rc);

  rc = md3_chip_set_elevated(chip, 1);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, chip->elevated);

  rc = md3_chip_set_elevated(chip, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(0, chip->elevated);

  rc = md3_chip_add(chip, "First Chip");
  ASSERT_EQ(UI_ERROR_NONE, rc);
  rc = md3_chip_add(chip, "Second Chip");
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_chip_get_count(chip, &count);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(2, count);

  rc = md3_chip_get_label(chip, 0, &label);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_STR_EQ("First Chip", label);

  rc = md3_chip_get_label(chip, 999, &label);
  ASSERT(rc != UI_ERROR_NONE);

  rc = md3_chip_remove(chip, 999);
  ASSERT(rc != UI_ERROR_NONE);

  rc = md3_chip_remove(chip, 0);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  rc = md3_chip_get_count(chip, &count);
  ASSERT_EQ(UI_ERROR_NONE, rc);
  ASSERT_EQ(1, count);

  {
    struct md3_chip *chip2 = NULL;
    rc = md3_chip_create(dummy_engine, MD3_CHIP_FILTER, &chip2, NULL);
    ASSERT_EQ(UI_ERROR_NONE, rc);
    ASSERT(chip2 != NULL);
    ui_chips_base_destroy(chip2->base);
    chip2->base = NULL;
    rc = md3_chip_destroy(chip2);
    ASSERT_EQ(UI_ERROR_NONE, rc);
  }

  rc = md3_chip_destroy(chip);
  ASSERT_EQ(UI_ERROR_NONE, rc);

  PASS();
}

SUITE(md3_surfaces_lists_suite) {
  RUN_TEST(test_md3_card_lifecycle);
  RUN_TEST(test_md3_divider_lifecycle);
  RUN_TEST(test_md3_list_lifecycle);
  RUN_TEST(test_md3_carousel_lifecycle);
  RUN_TEST(test_md3_chip_lifecycle);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(md3_surfaces_lists_suite);
  GREATEST_MAIN_END();
}
