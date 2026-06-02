#include <pebble.h>

// SDK may not define LECO 60 on older builds — define fallback strings
#ifndef FONT_KEY_LECO_60_NUMBERS_AM_PM
#define FONT_KEY_LECO_60_NUMBERS_AM_PM "RESOURCE_ID_LECO_60_NUMBERS_AM_PM"
#endif
#ifndef FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM
#define FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM "RESOURCE_ID_LECO_60_BOLD_NUMBERS_AM_PM"
#endif

#define KEY_DISPLAY_TEXT     0
#define NUM_FONTS            25
#define MAX_TEXT_LEN         512
#define HEADER_HEIGHT        18
#define TEXT_PADDING         3
#define PERSIST_FONT_INDEX   0
#define PERSIST_DISPLAY_TEXT 1

#define DEFAULT_TEXT "The quick brown fox\njumps over\nthe lazy dog\n0123456789\nAaBbCcDdEeFf"

typedef struct {
  const char *key;
  const char *name;
} FontEntry;

// All system fonts ordered by size, regular/light before bold within same size
static const FontEntry FONTS[NUM_FONTS] = {
  { FONT_KEY_GOTHIC_14,                  "Gothic 14"        },
  { FONT_KEY_GOTHIC_14_BOLD,             "Gothic 14 Bold"   },
  { FONT_KEY_GOTHIC_18,                  "Gothic 18"        },
  { FONT_KEY_GOTHIC_18_BOLD,             "Gothic 18 Bold"   },
  { FONT_KEY_LECO_20_BOLD_NUMBERS,       "LECO 20 Bold"     },
  { FONT_KEY_ROBOTO_CONDENSED_21,        "Roboto 21"        },
  { FONT_KEY_GOTHIC_24,                  "Gothic 24"        },
  { FONT_KEY_GOTHIC_24_BOLD,             "Gothic 24 Bold"   },
  { FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM, "LECO 26 Bold"     },
  { FONT_KEY_GOTHIC_28,                  "Gothic 28"        },
  { FONT_KEY_GOTHIC_28_BOLD,             "Gothic 28 Bold"   },
  { FONT_KEY_LECO_28_LIGHT_NUMBERS,      "LECO 28 Light"    },
  { FONT_KEY_DROID_SERIF_28_BOLD,        "Droid Serif 28"   },
  { FONT_KEY_BITHAM_30_BLACK,            "Bitham 30 Black"  },
  { FONT_KEY_LECO_32_BOLD_NUMBERS,       "LECO 32 Bold"     },
  { FONT_KEY_BITHAM_34_MEDIUM_NUMBERS,   "Bitham 34 Med"    },
  { FONT_KEY_LECO_36_BOLD_NUMBERS,       "LECO 36 Bold"     },
  { FONT_KEY_LECO_38_BOLD_NUMBERS,       "LECO 38 Bold"     },
  { FONT_KEY_BITHAM_42_LIGHT,            "Bitham 42 Light"  },
  { FONT_KEY_BITHAM_42_BOLD,             "Bitham 42 Bold"   },
  { FONT_KEY_BITHAM_42_MEDIUM_NUMBERS,   "Bitham 42 Med"    },
  { FONT_KEY_LECO_42_NUMBERS,            "LECO 42"          },
  { FONT_KEY_ROBOTO_BOLD_SUBSET_49,      "Roboto 49 Bold"   },
  { FONT_KEY_LECO_60_NUMBERS_AM_PM,      "LECO 60"          },
  { FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM, "LECO 60 Bold"     },
};

static Window     *s_window;
static ScrollLayer *s_scroll_layer;
static TextLayer  *s_text_layer;
static TextLayer  *s_header_layer;

static int  s_font_index = 0;
static char s_display_text[MAX_TEXT_LEN];

static void update_display(void) {
  GRect root_bounds = layer_get_bounds(window_get_root_layer(s_window));
  int   screen_w    = root_bounds.size.w;
  int   scroll_h    = root_bounds.size.h - HEADER_HEIGHT;
  int   text_w      = screen_w - TEXT_PADDING * 2;

  // Update header: "n/N Name"
  static char header_buf[32];
  snprintf(header_buf, sizeof(header_buf), "%d/%d %s",
           s_font_index + 1, NUM_FONTS, FONTS[s_font_index].name);
  text_layer_set_text(s_header_layer, header_buf);

  // Apply new font and text
  GFont font = fonts_get_system_font(FONTS[s_font_index].key);
  text_layer_set_font(s_text_layer, font);
  text_layer_set_text(s_text_layer, s_display_text);

  // Measure content height with a tall temporary frame
  layer_set_frame(text_layer_get_layer(s_text_layer),
                  GRect(TEXT_PADDING, 0, text_w, 10000));

  GSize  measured = text_layer_get_content_size(s_text_layer);
  int    content_h = measured.h + TEXT_PADDING * 2;
  if (content_h < scroll_h) content_h = scroll_h;

  // Apply final dimensions
  layer_set_frame(text_layer_get_layer(s_text_layer),
                  GRect(TEXT_PADDING, 0, text_w, content_h));
  scroll_layer_set_content_size(s_scroll_layer, GSize(screen_w, content_h));
  scroll_layer_set_content_offset(s_scroll_layer, GPointZero, false);
}

// SELECT: advance to next font
static void select_click_handler(ClickRecognizerRef recognizer, void *context) {
  s_font_index = (s_font_index + 1) % NUM_FONTS;
  persist_write_int(PERSIST_FONT_INDEX, s_font_index);
  update_display();
}

// Called by ScrollLayer after it subscribes UP/DOWN; we add SELECT here
static void scroll_click_config_provider(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click_handler);
}

static void inbox_received_callback(DictionaryIterator *iterator, void *context) {
  Tuple *t = dict_find(iterator, KEY_DISPLAY_TEXT);
  if (t && t->type == TUPLE_CSTRING) {
    strncpy(s_display_text, t->value->cstring, MAX_TEXT_LEN - 1);
    s_display_text[MAX_TEXT_LEN - 1] = '\0';
    persist_write_string(PERSIST_DISPLAY_TEXT, s_display_text);
    update_display();
  }
}

static void window_load(Window *window) {
  Layer *root   = window_get_root_layer(window);
  GRect  bounds = layer_get_bounds(root);

  // Header bar (font name + index)
  s_header_layer = text_layer_create(GRect(0, 0, bounds.size.w, HEADER_HEIGHT));
  text_layer_set_background_color(s_header_layer, GColorBlack);
  text_layer_set_text_color(s_header_layer, GColorWhite);
  text_layer_set_text_alignment(s_header_layer, GTextAlignmentCenter);
  text_layer_set_font(s_header_layer,
                      fonts_get_system_font(FONT_KEY_GOTHIC_14));
  layer_add_child(root, text_layer_get_layer(s_header_layer));

  // Scroll layer occupies the area below the header
  GRect scroll_rect = GRect(0, HEADER_HEIGHT, bounds.size.w,
                             bounds.size.h - HEADER_HEIGHT);
  s_scroll_layer = scroll_layer_create(scroll_rect);
  // Let scroll layer own UP/DOWN; our callback adds SELECT
  const ScrollLayerCallbacks scroll_cbs = {
    .click_config_provider = scroll_click_config_provider,
  };
  scroll_layer_set_callbacks(s_scroll_layer, scroll_cbs);
  scroll_layer_set_click_config_onto_window(s_scroll_layer, window);
  layer_add_child(root, scroll_layer_get_layer(s_scroll_layer));

  // Text layer lives inside the scroll layer
  s_text_layer = text_layer_create(
      GRect(TEXT_PADDING, 0, bounds.size.w - TEXT_PADDING * 2, bounds.size.h));
  text_layer_set_overflow_mode(s_text_layer, GTextOverflowModeWordWrap);
  text_layer_set_background_color(s_text_layer, GColorClear);
  text_layer_set_text_color(s_text_layer, GColorBlack);
  scroll_layer_add_child(s_scroll_layer, text_layer_get_layer(s_text_layer));

  // Restore persisted state
  if (persist_exists(PERSIST_FONT_INDEX)) {
    int idx = persist_read_int(PERSIST_FONT_INDEX);
    s_font_index = (idx >= 0 && idx < NUM_FONTS) ? idx : 0;
  }
  if (persist_exists(PERSIST_DISPLAY_TEXT)) {
    persist_read_string(PERSIST_DISPLAY_TEXT, s_display_text,
                        sizeof(s_display_text));
  } else {
    strncpy(s_display_text, DEFAULT_TEXT, sizeof(s_display_text) - 1);
    s_display_text[sizeof(s_display_text) - 1] = '\0';
  }

  update_display();
}

static void window_unload(Window *window) {
  text_layer_destroy(s_header_layer);
  text_layer_destroy(s_text_layer);
  scroll_layer_destroy(s_scroll_layer);
}

static void init(void) {
  app_message_register_inbox_received(inbox_received_callback);
  app_message_open(app_message_inbox_size_maximum(),
                   app_message_outbox_size_maximum());

  s_window = window_create();
  window_set_background_color(s_window, GColorWhite);
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
}

static void deinit(void) {
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
