package winhx.core;

import winhx.backend.WinHxNative;

enum HAlign
{
  Left;
  Center;
  Right;
  Stretch;
}

enum VAlign
{
  Top;
  Center;
  Bottom;
  Stretch;
}

/**
 * Base wrapper for a native Windows.UI.Xaml UIElement handle.
 */
class Widget
{
  public final handle:Int;

  public function new(handle:Int)
  {
    this.handle = handle;
  }

  public function setMargin(l:Float, t:Float, r:Float, b:Float):Widget
  {
    WinHxNative.setMargin(handle, l, t, r, b);
    return this;
  }

  public function setMarginAll(v:Float):Widget
  {
    return setMargin(v, v, v, v);
  }

  public function setSize(w:Float, h:Float):Widget
  {
    WinHxNative.setSize(handle, w, h);
    return this;
  }

  public function setWidth(w:Float):Widget
  {
    WinHxNative.setSize(handle, w, -1);
    return this;
  }

  public function setHeight(h:Float):Widget
  {
    WinHxNative.setSize(handle, -1, h);
    return this;
  }

  public function setAlignment(h:HAlign, v:VAlign):Widget
  {
    var hi:Int = switch (h) { case Left: 0; case Center: 1; case Right: 2; case Stretch: 3; };
    var vi:Int = switch (v) { case Top: 0; case Center: 1; case Bottom: 2; case Stretch: 3; };
    WinHxNative.setAlignment(handle, hi, vi);
    return this;
  }

  public function setFont(family:String, size:Float = -1.0, bold:Bool = false):Widget
  {
    WinHxNative.setFont(handle, family, size, bold ? 1 : 0);
    return this;
  }

  public function setForeground(argb:Int):Widget
  {
    WinHxNative.setForeground(handle, argb);
    return this;
  }

  public function setBackground(argb:Int):Widget
  {
    WinHxNative.setBackground(handle, argb);
    return this;
  }

  public function setBackgroundImage(path:String, opacity:Float = 1.0):Widget
  {
    WinHxNative.setBackgroundImage(handle, path, opacity);
    return this;
  }

  public function setAcrylic(tintArgb:Int = 0xFF1E1E24, tintOpacity:Float = 0.65, hostBackdrop:Bool = true):Widget
  {
    WinHxNative.setAcrylic(handle, tintArgb, tintOpacity, hostBackdrop ? 1 : 0);
    return this;
  }

  public function setOpacity(alpha01:Float):Widget
  {
    WinHxNative.setOpacity(handle, alpha01);
    return this;
  }

  public function setVisible(v:Bool):Widget
  {
    WinHxNative.setVisible(handle, v ? 1 : 0);
    return this;
  }

  public function setEnabled(e:Bool):Widget
  {
    WinHxNative.setEnabled(handle, e ? 1 : 0);
    return this;
  }

  public function setGridCell(row:Int, col:Int, rowSpan:Int = 1, colSpan:Int = 1):Widget
  {
    WinHxNative.gridSetCell(handle, row, col, rowSpan, colSpan);
    return this;
  }
}
