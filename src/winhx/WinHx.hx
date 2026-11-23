package winhx;

import cpp.Callable;
import cpp.ConstCharStar;
import cpp.Pointer;
import cpp.RawPointer;
import cpp.UInt8;
import haxe.io.Bytes;
import winhx.backend.WinHxNative;
import winhx.core.RgbaImage;
import winhx.core.Widget;
import winhx.core.WindowBackdrop;

/**
 * Core WinHx application host, WinUI XAML Islands event dispatcher, native dialogs, and GDI+ PNG I/O.
 */
class WinHx
{
  public static inline final EVT_CLICK:Int = 1;
  public static inline final EVT_TOGGLE:Int = 2;
  public static inline final EVT_TEXT_CHANGED:Int = 3;
  public static inline final EVT_COMBO_CHANGED:Int = 4;
  public static inline final EVT_NAV_CHANGED:Int = 5;
  public static inline final EVT_DROP_FILE:Int = 6;
  public static inline final EVT_SLIDER_CHANGED:Int = 7;
  public static inline final EVT_CHECKBOX:Int = 8;

  static var handlers:Map<Int, (Int, String) -> Void> = new Map();
  public static var onDropFile:Null<String->Void> = null;
  static var windowId:Int = 0;

  static function dispatchNative(id:Int, eventType:Int, payload:ConstCharStar):Void
  {
    var str:String = payload != null ? (payload : String) : "";
    if (eventType == EVT_DROP_FILE)
    {
      if (onDropFile != null) onDropFile(str);
      return;
    }
    var h = handlers.get(id);
    if (h != null) h(eventType, str);
  }

  public static function registerHandler(id:Int, fn:(Int, String) -> Void):Void
  {
    handlers.set(id, fn);
  }

  public static function getWindowsBuild():Int
  {
    return WinHxNative.getWindowsBuild();
  }

  public static function isWindows11():Bool
  {
    return WinHxNative.getWindowsBuild() >= 22000;
  }

  public static function supportsMica():Bool
  {
    return isWindows11();
  }

  public static function getAccentColor(shade:Int = 2):Int
  {
    return WinHxNative.getAccentColor(shade);
  }

  public static function isSystemDark():Bool
  {
    return WinHxNative.isSystemDark() != 0;
  }

  public static function initWindow(title:String, width:Int = 1280, height:Int = 760, ?darkMica:Bool):Int
  {
    WinHxNative.init(Callable.fromStaticFunction(dispatchNative));
    var dark:Bool = darkMica ?? isSystemDark();
    windowId = WinHxNative.createWindow(title, width, height, dark ? 1 : 0);
    return windowId;
  }

  public static function setBackdrop(mode:WindowBackdrop):Void
  {
    var effective:WindowBackdrop = (!supportsMica() && (mode == Mica || mode == TabbedMica)) ? Acrylic : mode;
    var m:Int = switch (effective) { case Solid: 0; case Mica: 1; case Acrylic: 2; case TabbedMica: 3; };
    WinHxNative.setWindowBackdrop(m);
  }

  public static function setRoot(widget:Widget):Void
  {
    WinHxNative.setRoot(widget.handle);
  }

  public static function run():Void
  {
    WinHxNative.showWindow(windowId);
    WinHxNative.runLoop();
  }

  public static function pumpEvents():Bool
  {
    return WinHxNative.pumpEvents() != 0;
  }

  public static function loadFont(path:String, ?familyName:String):String
  {
    var spec:String = (familyName != null && familyName != "") ? '$path#$familyName' : path;
    var res:ConstCharStar = WinHxNative.loadFont(spec);
    return res != null ? (res : String) : spec;
  }

  public static function setDefaultFont(familyOrPath:String, size:Float = -1.0):Void
  {
    WinHxNative.setDefaultFont(familyOrPath, size);
  }

  public static function openFile(title:String = "Open File", filterName:String = "All Files", filterPattern:String = "*.*", ?initialDir:String):String
  {
    var res:ConstCharStar = WinHxNative.openFile(title, filterName, filterPattern, initialDir ?? "");
    return res != null ? (res : String) : "";
  }

  public static function openFolder(title:String = "Select Folder", ?initialDir:String):String
  {
    var res:ConstCharStar = WinHxNative.openFolder(title, initialDir ?? "");
    return res != null ? (res : String) : "";
  }

  public static function saveFile(title:String = "Save File", filterName:String = "All Files", filterPattern:String = "*.*", ?initialDir:String):String
  {
    var res:ConstCharStar = WinHxNative.saveFile(title, filterName, filterPattern, initialDir ?? "");
    return res != null ? (res : String) : "";
  }

  public static function alert(title:String, msg:String):Void
  {
    WinHxNative.alert(title, msg);
  }

  public static function setClipboard(text:String):Void
  {
    WinHxNative.clipboardSet(text);
  }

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

  public static function savePngRgba(path:String, img:RgbaImage):Bool
  {
    if (img == null || img.width <= 0 || img.height <= 0) return false;
    var data = img.rgba.getData();
    var ptr:RawPointer<UInt8> = Pointer.arrayElem(data, 0).raw;
    return WinHxNative.pngSave(path, img.width, img.height, ptr) != 0;
  }
}
