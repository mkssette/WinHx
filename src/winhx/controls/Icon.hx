package winhx.controls;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

/**
 * Renders a Windows symbol glyph using Segoe Fluent Icons on Win11 and Segoe MDL2 Assets on Win10.
 */
class Icon extends Widget
{
  /** Symbol character shown by the icon. Reassign with another WinSymbol value to swap it at runtime. */
  public var glyph(default, set):String;

  public function new(glyph:WinSymbol, size:Float = 16.0)
  {
    var g:String = glyph;
    super(WinHxNative.createIcon(g, size));
    this.glyph = g;
  }

  function set_glyph(v:String):String
  {
    glyph = v;
    WinHxNative.setIconGlyph(handle, v);
    return v;
  }
}
