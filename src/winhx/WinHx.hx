package winhx;

import cpp.Callable;
import cpp.ConstCharStar;
import cpp.Pointer;
import cpp.RawPointer;
import cpp.UInt8;
import haxe.io.Bytes;
import winhx.backend.WinHxNative;
import winhx.controls.InfoBar;
import winhx.core.RgbaImage;
import winhx.core.Widget;
import winhx.core.WinHxEvent;
import winhx.core.WindowBackdrop;
import winhx.core.WindowTitleBar;

/** Button outcome returned by `WinHx.showDialog`. */
enum DialogResult
{
  Close;
  Primary;
  Secondary;
}

/** App color theme mode. */
enum WindowTheme
{
  System;
  Light;
  Dark;
}

/**
 * Main app controller for WinHx.
 * Creates the window, switches backdrops and fonts, opens file dialogs, and runs the app loop.
 */
class WinHx
{
  static var handlers:Map<Int, (WinHxEvent, String) -> Void> = new Map();

  /** Called whenever the user drops files onto the window, once per file path. */
  public static var onDropFile:Null<String->Void> = null;
  @:allow(winhx)
  static var onMediaEvent:Null<(WinHxEvent, String) -> Void> = null;

  static var windowId:Int = 0;

  @:allow(winhx)
  static function getNativeCallback():Callable<Int->Int->ConstCharStar->Void>
  {
    return Callable.fromStaticFunction(dispatchNative);
  }

  static function dispatchNative(id:Int, eventType:Int, payload:ConstCharStar):Void
  {
    var str:String = payload != null ? (payload : String) : "";
    var ev:WinHxEvent = eventType;
    if (ev == DropFile)
    {
      if (onDropFile != null) onDropFile(str);
      return;
    }
    switch (ev)
    {
      case MediaButton | MediaSeek | MediaRate | MediaShuffle | MediaRepeat:
        if (onMediaEvent != null) onMediaEvent(ev, str);
        return;
      default:
    }
    var h = handlers.get(id);
    if (h != null) h(ev, str);
  }

  /** Connects a widget handle to its event callback. Controls register themselves automatically. */
  public static function registerHandler(id:Int, fn:(WinHxEvent, String) -> Void):Void
  {
    handlers.set(id, fn);
  }

  public static function unregisterHandler(id:Int):Void
  {
    handlers.remove(id);
  }

  /** Returns the current Windows build number (22000 or higher means Windows 11). */
  public static function getWindowsBuild():Int
  {
    return WinHxNative.getWindowsBuild();
  }

  /** True when running on Windows 11 or newer. */
  public static function isWindows11():Bool
  {
    return WinHxNative.getWindowsBuild() >= 22000;
  }

  /** True if Mica backdrops are available on this PC (requires Windows 11). */
  public static function supportsMica():Bool
  {
    return isWindows11();
  }

  /**
   * Grabs the user's Windows accent color as an ARGB integer.
   * Use 0 for the main color, 1 to 3 for lighter variants, or -1 and -2 for darker ones.
   */
  public static function getAccentColor(shade:Int = 2):Int
  {
    return WinHxNative.getAccentColor(shade);
  }

  /** True if Windows is currently set to Dark Mode. */
  public static function isSystemDark():Bool
  {
    return WinHxNative.isSystemDark() != 0;
  }

  /** Sets the app theme (`System`, `Light`, or `Dark`) and updates active native controls. */
  public static function setTheme(theme:WindowTheme):Void
  {
    var m:Int = switch (theme) { case System: 0; case Light: 1; case Dark: 2; };
    WinHxNative.setTheme(m);
  }

  /** Returns the active theme mode set via `setTheme()`. */
  public static function getTheme():WindowTheme
  {
    return switch (WinHxNative.getTheme())
    {
      case 1: Light;
      case 2: Dark;
      default: System;
    };
  }

  /**
   * Starts up WinHx and opens the main window.
   * Call this first before creating any buttons, panels, or other controls.
   */
  public static function initWindow(title:String, width:Int = 1280, height:Int = 760, ?darkMica:Bool, resizable:Bool = true, maximizable:Bool = true, titleBar:WindowTitleBar = Classic):Int
  {
    WinHxNative.init(getNativeCallback());
    var dark:Bool = darkMica ?? isSystemDark();
    windowId = WinHxNative.createWindow(title, width, height, dark ? 1 : 0);
    if (!resizable) WinHxNative.setWindowResizable(0);
    if (!maximizable) WinHxNative.setWindowMaximizable(0);
    if (titleBar == Modern) WinHxNative.setExtendTitleBar(Modern);
    return windowId;
  }

  /** Switches between the regular Windows title bar and the extended modern one. */
  public static function setTitleBar(style:WindowTitleBar):Void
  {
    WinHxNative.setExtendTitleBar(style);
  }

  /**
   * Changes the window background material at any time.
   * Picks Acrylic automatically instead of Mica if running on Windows 10.
   */
  public static function setBackdrop(mode:WindowBackdrop):Void
  {
    var effective:WindowBackdrop = (!supportsMica() && (mode == Mica || mode == TabbedMica)) ? Acrylic : mode;
    var m:Int = switch (effective) { case Solid: 0; case Mica: 1; case Acrylic: 2; case TabbedMica: 3; };
    WinHxNative.setWindowBackdrop(m);
  }

  /** Sets minimum and maximum window sizes in pixels. Leave a side at 0 for no limit. */
  public static function setWindowLimits(minWidth:Int = 0, minHeight:Int = 0, maxWidth:Int = 0, maxHeight:Int = 0):Void
  {
    WinHxNative.setWindowLimits(minWidth, minHeight, maxWidth, maxHeight);
  }

  /** Enables or disables dragging the window edges to resize it. */
  public static function setResizable(resizable:Bool):Void
  {
    WinHxNative.setWindowResizable(resizable ? 1 : 0);
  }

  /** Enables or disables the maximize button and double-click maximize behavior. */
  public static function setMaximizable(maximizable:Bool):Void
  {
    WinHxNative.setWindowMaximizable(maximizable ? 1 : 0);
  }

  /** Locks the window to one exact size and turns off resizing and maximizing. */
  public static function setFixedSize(width:Int, height:Int):Void
  {
    WinHxNative.setWindowLimits(width, height, width, height);
    WinHxNative.setWindowResizable(0);
    WinHxNative.setWindowMaximizable(0);
  }

  /** Places your main layout or NavView directly inside the window. */
  public static function setRoot(widget:Widget):Void
  {
    WinHxNative.setRoot(widget.handle);
  }

  /** Shows the window and keeps the app running until the user closes it. */
  public static function run():Void
  {
    WinHxNative.showWindow(windowId);
    WinHxNative.runLoop();
  }

  /** Processes pending window events once without freezing. Returns false when the window closes. */
  public static function pumpEvents():Bool
  {
    return WinHxNative.pumpEvents() != 0;
  }

  /**
   * Loads a TTF or OTF font file so controls can use it.
   * Pass the returned name into setFont() or setDefaultFont().
   */
  public static function loadFont(path:String, ?familyName:String):String
  {
    var spec:String = (familyName != null && familyName != "") ? '$path#$familyName' : path;
    var res:ConstCharStar = WinHxNative.loadFont(spec);
    return res != null ? (res : String) : spec;
  }

  /** Changes the font across all controls that haven't set their own custom font. */
  public static function setDefaultFont(familyOrPath:String, size:Float = -1.0):Void
  {
    WinHxNative.setDefaultFont(familyOrPath, size);
  }

  /** Opens a file chooser window. Returns the picked path, or an empty string if cancelled. */
  public static function openFile(title:String = "Open File", filterName:String = "All Files", filterPattern:String = "*.*", ?initialDir:String):String
  {
    var res:ConstCharStar = WinHxNative.openFile(title, filterName, filterPattern, initialDir ?? "");
    return res != null ? (res : String) : "";
  }

  /** Opens a folder chooser window. Returns the picked folder path, or an empty string if cancelled. */
  public static function openFolder(title:String = "Select Folder", ?initialDir:String):String
  {
    var res:ConstCharStar = WinHxNative.openFolder(title, initialDir ?? "");
    return res != null ? (res : String) : "";
  }

  /** Opens a save-as dialog. Returns the chosen path, or an empty string if cancelled. */
  public static function saveFile(title:String = "Save File", filterName:String = "All Files", filterPattern:String = "*.*", ?initialDir:String):String
  {
    var res:ConstCharStar = WinHxNative.saveFile(title, filterName, filterPattern, initialDir ?? "");
    return res != null ? (res : String) : "";
  }

  /** Pops up a simple Windows message box with an OK button. */
  public static function alert(title:String, msg:String):Void
  {
    WinHxNative.alert(title, msg);
  }

  /**
   * Shows a modal `ContentDialog`.
   * @param logStyle Renders `message` inside a read-only scrollable monospace box when `content` is `null`.
   */
  public static function showDialog(title:String, message:String = "", ?primaryText:String = "OK", ?secondaryText:String, ?closeText:String, ?content:Widget, ?onResult:DialogResult->Void, logStyle:Bool = false):Void
  {
    var cid:Int = content != null ? content.handle : 0;
    var id:Int = WinHxNative.showDialog(title, message, cid, primaryText ?? "", secondaryText ?? "", closeText ?? "", logStyle ? 1 : 0);
    if (id <= 0 || onResult == null) return;
    registerHandler(id, (ev, payload) ->
    {
      if (ev != DialogResult) return;
      unregisterHandler(id);
      var res:DialogResult = switch (payload)
      {
        case "1": Primary;
        case "2": Secondary;
        default: Close;
      };
      onResult(res);
    });
  }

  /** Creates and displays a floating bottom `InfoBar` popup. */
  public static function notify(severity:InfoSeverity = Info, title:String = "", message:String = "", ?actionLabel:String, ?onAction:Void->Void):InfoBar
  {
    var bar = new InfoBar(severity, title, message);
    if (actionLabel != null && actionLabel != "") bar.setAction(actionLabel, onAction);
    return bar.show();
  }

  /** Copies text straight into the Windows clipboard. */
  public static function setClipboard(text:String):Void
  {
    WinHxNative.clipboardSet(text);
  }

  /** Reads an image file into raw RGBA pixels so you can inspect or edit them, or returns null if loading failed. */
  public static function loadPngRgba(path:String):Null<RgbaImage>
  {
    var w:Int = 0;
    var h:Int = 0;
    var ptr:RawPointer<UInt8> = null;
    var ok:Int = WinHxNative.pngLoad(path, Pointer.addressOf(w).raw, Pointer.addressOf(h).raw, Pointer.addressOf(ptr).raw);
    if (ok == 0 || ptr == null || w <= 0 || h <= 0) return null;

    var len:Int = (w * h) << 2;
    var bytes:Bytes = Bytes.alloc(len);
    var src = Pointer.fromRaw(ptr);
    for (i in 0...len)
    {
      bytes.set(i, src[i]);
    }
    WinHxNative.pngFree(ptr);
    return {width: w, height: h, rgba: bytes};
  }

  /** Saves an RgbaImage out to disk as a PNG file. Returns false if saving failed. */
  public static function savePngRgba(path:String, img:RgbaImage):Bool
  {
    if (img == null || img.width <= 0 || img.height <= 0) return false;
    var data = img.rgba.getData();
    var ptr:RawPointer<UInt8> = Pointer.arrayElem(data, 0).raw;
    return WinHxNative.pngSave(path, img.width, img.height, ptr) != 0;
  }
}
