package winhx.core;

import winhx.WinHx;
import winhx.backend.WinHxNative;

/** Horizontal alignment options inside a parent container. */
enum HAlign
{
  Left;
  Center;
  Right;
  Stretch;
}

/** Vertical alignment options inside a parent container. */
enum VAlign
{
  Top;
  Center;
  Bottom;
  Stretch;
}

/**
 * Shared base class for every WinHx control and container.
 * Gives every widget margin, size, alignment, font, color, opacity and visibility methods.
 * Every setter returns the widget itself so you can chain calls together.
 */
class Widget
{
  /** Internal handle pointing to the native Windows control. */
  public final handle:Int;

  public function new(handle:Int)
  {
    this.handle = handle;
  }

  /** Adds outer spacing around the widget (left, top, right, bottom). */
  public function setMargin(l:Float, t:Float, r:Float, b:Float):Widget
  {
    WinHxNative.setMargin(handle, l, t, r, b);
    return this;
  }

  /** Adds the same outer spacing on all four sides. */
  public function setMarginAll(v:Float):Widget
  {
    return setMargin(v, v, v, v);
  }

  /** Sets both width and height. Pass a negative number to keep an axis automatic. */
  public function setSize(w:Float, h:Float):Widget
  {
    WinHxNative.setSize(handle, w, h);
    return this;
  }

  /** Locks the widget width in pixels. */
  public function setWidth(w:Float):Widget
  {
    WinHxNative.setSize(handle, w, -1);
    return this;
  }

  /** Locks the widget height in pixels. */
  public function setHeight(h:Float):Widget
  {
    WinHxNative.setSize(handle, -1, h);
    return this;
  }

  /** Sets how the widget sits horizontally and vertically inside its parent. */
  public function setAlignment(h:HAlign, v:VAlign):Widget
  {
    var hi:Int = switch (h) { case Left: 0; case Center: 1; case Right: 2; case Stretch: 3; };
    var vi:Int = switch (v) { case Top: 0; case Center: 1; case Bottom: 2; case Stretch: 3; };
    WinHxNative.setAlignment(handle, hi, vi);
    return this;
  }

  /**
   * Gives this widget its own font and locks it out of WinHx.setDefaultFont().
   * Pass size <= 0 to keep the current text size.
   */
  public function setFont(family:String, size:Float = -1.0, bold:Bool = false):Widget
  {
    WinHxNative.setFont(handle, family, size, bold ? 1 : 0);
    return this;
  }

  /** Sets text or icon color as an ARGB integer (like 0xFFFFFFFF for solid white). */
  public function setForeground(argb:Int):Widget
  {
    WinHxNative.setForeground(handle, argb);
    return this;
  }

  /** Sets background color as an ARGB integer (top byte is alpha, then red, green, blue). */
  public function setBackground(argb:Int):Widget
  {
    WinHxNative.setBackground(handle, argb);
    return this;
  }

  /** Fills the background with an image (PNG, JPG or BMP), cropped to cover the area cleanly. */
  public function setBackgroundImage(path:String, opacity:Float = 1.0):Widget
  {
    WinHxNative.setBackgroundImage(handle, path, opacity);
    return this;
  }

  /** Gives the widget a frosted acrylic glass background. Blending through the window works on Windows 11. */
  public function setAcrylic(tintArgb:Int = 0xFF1E1E24, tintOpacity:Float = 0.65, hostBackdrop:Bool = true):Widget
  {
    WinHxNative.setAcrylic(handle, tintArgb, tintOpacity, hostBackdrop ? 1 : 0);
    return this;
  }

  /** Sets overall widget transparency from 0.0 (invisible) to 1.0 (solid). */
  public function setOpacity(alpha01:Float):Widget
  {
    WinHxNative.setOpacity(handle, alpha01);
    return this;
  }

  /** Shows or hides the widget. Hidden widgets don't take up layout space. */
  public function setVisible(v:Bool):Widget
  {
    WinHxNative.setVisible(handle, v ? 1 : 0);
    return this;
  }

  /** Enables or grays out user interaction on this widget. */
  public function setEnabled(e:Bool):Widget
  {
    WinHxNative.setEnabled(handle, e ? 1 : 0);
    return this;
  }

  /** Tells a Grid which row and column (starting from 0) should hold this widget. */
  public function setGridCell(row:Int, col:Int, rowSpan:Int = 1, colSpan:Int = 1):Widget
  {
    WinHxNative.gridSetCell(handle, row, col, rowSpan, colSpan);
    return this;
  }

  public function dispose():Void
  {
    WinHx.unregisterHandler(handle);
    WinHxNative.dispose(handle);
  }
}
