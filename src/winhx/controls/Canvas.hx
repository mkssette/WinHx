package winhx.controls;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

/**
 * Fixed-size drawing box where rectangles are placed by exact x/y coordinates.
 */
class Canvas extends Widget
{
  public function new(w:Float, h:Float, bgArgb:Int = 0xFF14141A)
  {
    super(WinHxNative.createCanvas(w, h, bgArgb));
  }

  /** Draws a solid colored rectangle at (x, y) with the given size. */
  public function addRect(x:Float, y:Float, w:Float, h:Float, fillArgb:Int):Widget
  {
    var r = new Widget(WinHxNative.createRect(x, y, w, h, fillArgb));
    WinHxNative.panelAdd(handle, r.handle);
    return r;
  }

  /** Wipes everything currently drawn on the canvas. */
  public function clear():Void
  {
    WinHxNative.panelClear(handle);
  }
}
