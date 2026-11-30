package winhx.layout;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

/**
 * Box wrapper around a single widget that adds rounded corners, an outline, inner padding and a background.
 * Handy for making cards: put a StackPanel inside and pass it to setChild().
 */
class Border extends Widget
{
  public function new()
  {
    super(WinHxNative.createBorder());
  }

  /** Sets the single widget displayed inside this box. Calling it again replaces the previous child. */
  public function setChild(child:Widget):Border
  {
    WinHxNative.borderSetChild(handle, child.handle);
    return this;
  }

  /** Sets the outline color (ARGB), line thickness, and corner roundness. */
  public function setBorder(borderArgb:Int, thickness:Float = 1.0, cornerRadius:Float = 8.0):Border
  {
    WinHxNative.setBorderStyle(handle, borderArgb, thickness, cornerRadius);
    return this;
  }

  /** Adds inner space between the border edge and its child (left, top, right, bottom). */
  public function setPadding(l:Float, t:Float, r:Float, b:Float):Border
  {
    WinHxNative.setPadding(handle, l, t, r, b);
    return this;
  }
}
