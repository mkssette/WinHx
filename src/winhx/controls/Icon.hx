package winhx.controls;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

class Icon extends Widget
{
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
