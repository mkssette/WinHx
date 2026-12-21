package winhx.backend;

import cpp.Callable;
import cpp.ConstCharStar;
import cpp.RawPointer;
import cpp.UInt8;

@:allow(winhx)
@:buildXml('<include name="${haxelib:winhx}/native/Build.xml" />')
@:include("winhx_native.h")
extern class WinHxNative
{
  @:native("winhx_init")
  static function init(cb:Callable<(Int, Int, ConstCharStar) -> Void>):Void;

  @:native("winhx_get_windows_build")
  static function getWindowsBuild():Int;

  @:native("winhx_get_accent_color")
  static function getAccentColor(shade:Int):cpp.UInt32;

  @:native("winhx_is_system_dark")
  static function isSystemDark():Int;

  @:native("winhx_set_theme")
  static function setTheme(mode:Int):Void;

  @:native("winhx_get_theme")
  static function getTheme():Int;

  @:native("winhx_create_window")
  static function createWindow(title:ConstCharStar, width:Int, height:Int, darkMica:Int):Int;

  @:native("winhx_set_window_backdrop")
  static function setWindowBackdrop(mode:Int):Void;

  @:native("winhx_set_window_limits")
  static function setWindowLimits(minW:Int, minH:Int, maxW:Int, maxH:Int):Void;

  @:native("winhx_set_window_resizable")
  static function setWindowResizable(resizable:Int):Void;

  @:native("winhx_set_window_maximizable")
  static function setWindowMaximizable(maximizable:Int):Void;

  @:native("winhx_set_extend_title_bar")
  static function setExtendTitleBar(extend:Int):Void;

  @:native("winhx_set_root")
  static function setRoot(id:Int):Void;

  @:native("winhx_show_window")
  static function showWindow(windowId:Int):Void;

  @:native("winhx_pump_events")
  static function pumpEvents():Int;

  @:native("winhx_run_loop")
  static function runLoop():Void;

  @:native("winhx_load_font")
  static function loadFont(path:ConstCharStar):ConstCharStar;

  @:native("winhx_set_default_font")
  static function setDefaultFont(familyOrPath:ConstCharStar, size:Float):Void;

  @:native("winhx_dispose")
  static function dispose(id:Int):Void;

  @:native("winhx_create_nav_view")
  static function createNavView():Int;

  @:native("winhx_create_nav_item")
  static function createNavItem(tag:ConstCharStar, label:ConstCharStar):Int;

  @:native("winhx_nav_item_set_icon")
  static function navItemSetIcon(itemId:Int, glyph:ConstCharStar):Void;

  @:native("winhx_nav_add_item")
  static function navAddItem(navId:Int, itemId:Int):Void;

  @:native("winhx_nav_set_content_transition")
  static function navSetContentTransition(navId:Int, contentId:Int, transitionType:Int):Void;

  @:native("winhx_nav_set_back_button")
  static function navSetBackButton(navId:Int, visibility:Int, enabled:Int):Void;

  @:native("winhx_nav_set_header")
  static function navSetHeader(navId:Int, headerId:Int):Void;

  @:native("winhx_nav_select_tag")
  static function navSelectTag(navId:Int, tag:ConstCharStar):Void;

  @:native("winhx_nav_set_pane_width")
  static function navSetPaneWidth(navId:Int, width:Float):Void;

  @:native("winhx_create_grid")
  static function createGrid():Int;

  @:native("winhx_create_stack")
  static function createStack(vertical:Int, spacing:Float):Int;

  @:native("winhx_create_border")
  static function createBorder():Int;

  @:native("winhx_create_scroll_viewer")
  static function createScrollViewer():Int;

  @:native("winhx_create_text_block")
  static function createTextBlock(text:ConstCharStar):Int;

  @:native("winhx_create_icon")
  static function createIcon(glyph:ConstCharStar, size:Float):Int;

  @:native("winhx_set_icon_glyph")
  static function setIconGlyph(id:Int, glyph:ConstCharStar):Void;

  @:native("winhx_set_content")
  static function setContent(controlId:Int, childId:Int):Void;

  @:native("winhx_create_text_box")
  static function createTextBox(text:ConstCharStar, placeholder:ConstCharStar, multiline:Int, readOnly:Int):Int;

  @:native("winhx_create_button")
  static function createButton(text:ConstCharStar, accent:Int):Int;

  @:native("winhx_create_toggle")
  static function createToggle(label:ConstCharStar, checked:Int):Int;

  @:native("winhx_create_checkbox")
  static function createCheckBox(label:ConstCharStar, checked:Int):Int;

  @:native("winhx_create_combo")
  static function createCombo():Int;

  @:native("winhx_create_progress_bar")
  static function createProgressBar():Int;

  @:native("winhx_create_slider")
  static function createSlider(minVal:Float, maxVal:Float, val:Float, step:Float):Int;

  @:native("winhx_create_canvas")
  static function createCanvas(width:Float, height:Float, bgArgb:cpp.UInt32):Int;

  @:native("winhx_create_rect")
  static function createRect(x:Float, y:Float, w:Float, h:Float, fillArgb:cpp.UInt32):Int;

  @:native("winhx_panel_add")
  static function panelAdd(panelId:Int, childId:Int):Void;

  @:native("winhx_panel_clear")
  static function panelClear(panelId:Int):Void;

  @:native("winhx_border_set_child")
  static function borderSetChild(borderId:Int, childId:Int):Void;

  @:native("winhx_scroll_set_content")
  static function scrollSetContent(scrollId:Int, childId:Int):Void;

  @:native("winhx_grid_add_col")
  static function gridAddCol(gridId:Int, px:Float, star:Int):Void;

  @:native("winhx_grid_add_row")
  static function gridAddRow(gridId:Int, px:Float, star:Int):Void;

  @:native("winhx_grid_set_cell")
  static function gridSetCell(childId:Int, row:Int, col:Int, rowSpan:Int, colSpan:Int):Void;

  @:native("winhx_set_text")
  static function setText(id:Int, text:ConstCharStar):Void;

  @:native("winhx_get_text")
  static function getText(id:Int):ConstCharStar;

  @:native("winhx_set_font")
  static function setFont(id:Int, fontFamily:ConstCharStar, size:Float, bold:Int):Void;

  @:native("winhx_set_foreground")
  static function setForeground(id:Int, argb:cpp.UInt32):Void;

  @:native("winhx_set_background")
  static function setBackground(id:Int, argb:cpp.UInt32):Void;

  @:native("winhx_set_background_image")
  static function setBackgroundImage(id:Int, path:ConstCharStar, opacity:Float):Void;

  @:native("winhx_set_button_color")
  static function setButtonColor(id:Int, bgArgb:cpp.UInt32, hasFg:Int, fgArgb:cpp.UInt32):Void;

  @:native("winhx_set_acrylic")
  static function setAcrylic(id:Int, tintArgb:cpp.UInt32, tintOpacity:Float, hostBackdrop:Int):Void;

  @:native("winhx_set_opacity")
  static function setOpacity(id:Int, alpha01:Float):Void;

  @:native("winhx_set_border_style")
  static function setBorderStyle(id:Int, borderArgb:cpp.UInt32, thickness:Float, cornerRadius:Float):Void;

  @:native("winhx_set_padding")
  static function setPadding(id:Int, l:Float, t:Float, r:Float, b:Float):Void;

  @:native("winhx_set_margin")
  static function setMargin(id:Int, l:Float, t:Float, r:Float, b:Float):Void;

  @:native("winhx_set_size")
  static function setSize(id:Int, w:Float, h:Float):Void;

  @:native("winhx_set_alignment")
  static function setAlignment(id:Int, hAlign:Int, vAlign:Int):Void;

  @:native("winhx_set_visible")
  static function setVisible(id:Int, visible:Int):Void;

  @:native("winhx_set_enabled")
  static function setEnabled(id:Int, enabled:Int):Void;

  @:native("winhx_set_toggle")
  static function setToggle(id:Int, checked:Int):Void;

  @:native("winhx_get_toggle")
  static function getToggle(id:Int):Int;

  @:native("winhx_set_checkbox")
  static function setCheckBox(id:Int, checked:Int):Void;

  @:native("winhx_get_checkbox")
  static function getCheckBox(id:Int):Int;

  @:native("winhx_combo_clear")
  static function comboClear(id:Int):Void;

  @:native("winhx_combo_add")
  static function comboAdd(id:Int, item:ConstCharStar):Void;

  @:native("winhx_combo_select")
  static function comboSelect(id:Int, index:Int):Void;

  @:native("winhx_combo_selected")
  static function comboSelected(id:Int):Int;

  @:native("winhx_set_progress")
  static function setProgress(id:Int, value01:Float):Void;

  @:native("winhx_set_slider")
  static function setSlider(id:Int, value:Float):Void;

  @:native("winhx_get_slider")
  static function getSlider(id:Int):Float;

  @:native("winhx_open_file")
  static function openFile(title:ConstCharStar, filterName:ConstCharStar, filterPattern:ConstCharStar, initialDir:ConstCharStar):ConstCharStar;

  @:native("winhx_open_folder")
  static function openFolder(title:ConstCharStar, initialDir:ConstCharStar):ConstCharStar;

  @:native("winhx_save_file")
  static function saveFile(title:ConstCharStar, filterName:ConstCharStar, filterPattern:ConstCharStar, initialDir:ConstCharStar):ConstCharStar;

  @:native("winhx_alert")
  static function alert(title:ConstCharStar, msg:ConstCharStar):Void;

  @:native("winhx_show_dialog")
  static function showDialog(title:ConstCharStar, message:ConstCharStar, contentId:Int, primary:ConstCharStar, secondary:ConstCharStar, close:ConstCharStar, logStyle:Int):Int;

  @:native("winhx_overlay_add")
  static function overlayAdd(id:Int):Void;

  @:native("winhx_overlay_remove")
  static function overlayRemove(id:Int):Void;

  @:native("winhx_clipboard_set")
  static function clipboardSet(text:ConstCharStar):Void;

  @:native("winhx_png_load")
  static function pngLoad(path:ConstCharStar, outW:RawPointer<Int>, outH:RawPointer<Int>, outRgba:RawPointer<RawPointer<UInt8>>):Int;

  @:native("winhx_png_free")
  static function pngFree(ptr:RawPointer<UInt8>):Void;

  @:native("winhx_png_save")
  static function pngSave(path:ConstCharStar, width:Int, height:Int, rgba:RawPointer<UInt8>):Int;

  @:native("winhx_media_init")
  static function mediaInit(cb:Callable<Int->Int->ConstCharStar->Void>, appTitle:ConstCharStar):Int;

  @:native("winhx_media_poll")
  static function mediaPoll():Void;

  @:native("winhx_media_set_enabled")
  static function mediaSetEnabled(enabled:Int):Void;

  @:native("winhx_media_set_status")
  static function mediaSetStatus(status:Int):Void;

  @:native("winhx_media_set_buttons")
  static function mediaSetButtons(play:Int, pause:Int, stop:Int, next:Int, previous:Int, fastForward:Int, rewind:Int, record:Int, channelUp:Int, channelDown:Int):Void;

  @:native("winhx_media_set_playback_type")
  static function mediaSetPlaybackType(type:Int):Void;

  @:native("winhx_media_set_music")
  static function mediaSetMusic(title:ConstCharStar, artist:ConstCharStar, albumTitle:ConstCharStar, albumArtist:ConstCharStar, trackNumber:Int, albumTrackCount:Int, genresCsv:ConstCharStar):Void;

  @:native("winhx_media_set_video")
  static function mediaSetVideo(title:ConstCharStar, subtitle:ConstCharStar, genresCsv:ConstCharStar):Void;

  @:native("winhx_media_set_thumbnail_file")
  static function mediaSetThumbnailFile(path:ConstCharStar):Void;

  @:native("winhx_media_set_thumbnail_bytes")
  static function mediaSetThumbnailBytes(data:RawPointer<UInt8>, size:Int):Void;

  @:native("winhx_media_set_thumbnail_rgba")
  static function mediaSetThumbnailRgba(width:Int, height:Int, rgba:RawPointer<UInt8>):Void;

  @:native("winhx_media_clear_thumbnail")
  static function mediaClearThumbnail():Void;

  @:native("winhx_media_update_display")
  static function mediaUpdateDisplay():Void;

  @:native("winhx_media_clear_display")
  static function mediaClearDisplay():Void;

  @:native("winhx_media_set_timeline")
  static function mediaSetTimeline(positionMs:Float, durationMs:Float, startMs:Float, minSeekMs:Float, maxSeekMs:Float):Void;

  @:native("winhx_media_set_shuffle")
  static function mediaSetShuffle(enabled:Int):Void;

  @:native("winhx_media_set_repeat_mode")
  static function mediaSetRepeatMode(mode:Int):Void;

  @:native("winhx_media_set_playback_rate")
  static function mediaSetPlaybackRate(rate:Float):Void;
}
