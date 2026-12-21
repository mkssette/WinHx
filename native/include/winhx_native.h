#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*WinHxEventCallback)(int controlId, int eventType, const char* payload);

enum WinHxEventType {
  WINHX_EVT_CLICK = 1,
  WINHX_EVT_TOGGLE = 2,
  WINHX_EVT_TEXT_CHANGED = 3,
  WINHX_EVT_COMBO_CHANGED = 4,
  WINHX_EVT_NAV_CHANGED = 5,
  WINHX_EVT_DROP_FILE = 6,
  WINHX_EVT_SLIDER_CHANGED = 7,
  WINHX_EVT_CHECKBOX = 8,
  WINHX_EVT_NAV_BACK = 9,
  WINHX_EVT_MEDIA_BUTTON = 10,
  WINHX_EVT_MEDIA_SEEK = 11,
  WINHX_EVT_MEDIA_RATE = 12,
  WINHX_EVT_MEDIA_SHUFFLE = 13,
  WINHX_EVT_MEDIA_REPEAT = 14,
  WINHX_EVT_DIALOG_RESULT = 15
};

void winhx_init(WinHxEventCallback cb);
int  winhx_get_windows_build();
unsigned int winhx_get_accent_color(int shade);
int  winhx_is_system_dark();
void winhx_set_theme(int mode);
int  winhx_get_theme();
int  winhx_create_window(const char* titleUtf8, int width, int height, int darkMica);
void winhx_set_window_backdrop(int mode);
void winhx_set_window_limits(int minW, int minH, int maxW, int maxH);
void winhx_set_window_resizable(int resizable);
void winhx_set_window_maximizable(int maximizable);
void winhx_set_extend_title_bar(int extend);
void winhx_set_root(int controlId);
void winhx_show_window(int windowId);
int  winhx_pump_events();
void winhx_run_loop();
const char* winhx_load_font(const char* fontPathUtf8);
void winhx_set_default_font(const char* fontFamilyOrPathUtf8, double size);
void winhx_dispose(int id);

int  winhx_create_nav_view();
int  winhx_create_nav_item(const char* tagUtf8, const char* labelUtf8);
void winhx_nav_item_set_icon(int itemId, const char* glyphUtf8);
void winhx_nav_add_item(int navId, int itemId);
void winhx_nav_set_content_transition(int navId, int contentId, int transitionType);
void winhx_nav_set_back_button(int navId, int visibility, int enabled);
void winhx_nav_set_header(int navId, int headerId);
void winhx_nav_select_tag(int navId, const char* tagUtf8);
void winhx_nav_set_pane_width(int navId, double width);

int  winhx_create_grid();
int  winhx_create_stack(int vertical, double spacing);
int  winhx_create_border();
int  winhx_create_scroll_viewer();
int  winhx_create_text_block(const char* textUtf8);
int  winhx_create_icon(const char* glyphUtf8, double size);
void winhx_set_icon_glyph(int id, const char* glyphUtf8);
void winhx_set_content(int controlId, int childId);
int  winhx_create_text_box(const char* textUtf8, const char* placeholderUtf8, int multiline, int readOnly);
int  winhx_create_button(const char* textUtf8, int accent);
int  winhx_create_toggle(const char* labelUtf8, int checked);
int  winhx_create_checkbox(const char* labelUtf8, int checked);
int  winhx_create_combo();
int  winhx_create_progress_bar();
int  winhx_create_slider(double minVal, double maxVal, double val, double step);
int  winhx_create_canvas(double width, double height, unsigned int bgArgb);
int  winhx_create_rect(double x, double y, double w, double h, unsigned int fillArgb);

void winhx_panel_add(int panelId, int childId);
void winhx_panel_clear(int panelId);
void winhx_border_set_child(int borderId, int childId);
void winhx_scroll_set_content(int scrollId, int childId);
void winhx_grid_add_col(int gridId, double px, int star);
void winhx_grid_add_row(int gridId, double px, int star);
void winhx_grid_set_cell(int childId, int row, int col, int rowSpan, int colSpan);

void winhx_set_text(int id, const char* textUtf8);
const char* winhx_get_text(int id);
void winhx_set_font(int id, const char* fontFamilyUtf8, double size, int bold);
void winhx_set_foreground(int id, unsigned int argb);
void winhx_set_background(int id, unsigned int argb);
void winhx_set_background_image(int id, const char* pathUtf8, double opacity);
void winhx_set_button_color(int id, unsigned int bgArgb, int hasFg, unsigned int fgArgb);
void winhx_set_acrylic(int id, unsigned int tintArgb, double tintOpacity, int hostBackdrop);
void winhx_set_opacity(int id, double alpha01);
void winhx_set_border_style(int id, unsigned int borderArgb, double thickness, double cornerRadius);
void winhx_set_padding(int id, double l, double t, double r, double b);
void winhx_set_margin(int id, double l, double t, double r, double b);
void winhx_set_size(int id, double w, double h);
void winhx_set_alignment(int id, int hAlign, int vAlign);
void winhx_set_visible(int id, int visible);
void winhx_set_enabled(int id, int enabled);
void winhx_set_toggle(int id, int checked);
int  winhx_get_toggle(int id);
void winhx_set_checkbox(int id, int checked);
int  winhx_get_checkbox(int id);
void winhx_combo_clear(int id);
void winhx_combo_add(int id, const char* itemUtf8);
void winhx_combo_select(int id, int index);
int  winhx_combo_selected(int id);
void winhx_set_progress(int id, double value01);
void winhx_set_slider(int id, double value);
double winhx_get_slider(int id);

const char* winhx_open_file(const char* titleUtf8, const char* filterNameUtf8, const char* filterPatternUtf8, const char* initialDirUtf8);
const char* winhx_open_folder(const char* titleUtf8, const char* initialDirUtf8);
const char* winhx_save_file(const char* titleUtf8, const char* filterNameUtf8, const char* filterPatternUtf8, const char* initialDirUtf8);
void winhx_alert(const char* titleUtf8, const char* msgUtf8);
int  winhx_show_dialog(const char* titleUtf8, const char* messageUtf8, int contentId, const char* primaryUtf8, const char* secondaryUtf8, const char* closeUtf8, int logStyle);
void winhx_overlay_add(int id);
void winhx_overlay_remove(int id);
void winhx_clipboard_set(const char* textUtf8);

int  winhx_png_load(const char* pathUtf8, int* outW, int* outH, unsigned char** outRgba);
void winhx_png_free(unsigned char* ptr);
int  winhx_png_save(const char* pathUtf8, int width, int height, const unsigned char* rgba);

int  winhx_media_init(WinHxEventCallback cb, const char* appTitleUtf8);
void winhx_media_poll();
void winhx_media_set_enabled(int enabled);
void winhx_media_set_status(int status);
void winhx_media_set_buttons(int play, int pause, int stop, int next, int previous, int fastForward, int rewind, int record, int channelUp, int channelDown);
void winhx_media_set_playback_type(int type);
void winhx_media_set_music(const char* titleUtf8, const char* artistUtf8, const char* albumTitleUtf8, const char* albumArtistUtf8, unsigned int trackNumber, unsigned int albumTrackCount, const char* genresCsvUtf8);
void winhx_media_set_video(const char* titleUtf8, const char* subtitleUtf8, const char* genresCsvUtf8);
void winhx_media_set_thumbnail_file(const char* pathUtf8);
void winhx_media_set_thumbnail_bytes(const unsigned char* data, int size);
void winhx_media_set_thumbnail_rgba(int width, int height, const unsigned char* rgba);
void winhx_media_clear_thumbnail();
void winhx_media_update_display();
void winhx_media_clear_display();
void winhx_media_set_timeline(double positionMs, double durationMs, double startMs, double minSeekMs, double maxSeekMs);
void winhx_media_set_shuffle(int enabled);
void winhx_media_set_repeat_mode(int mode);
void winhx_media_set_playback_rate(double rate);

#ifdef __cplusplus
}
#endif
