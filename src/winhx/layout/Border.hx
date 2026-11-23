package winhx.layout;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

class Border extends Widget
{
  public function new()
  {
    super(WinHxNative.createBorder());
  }

  public function setChild(child:Widget):Border
  {
    WinHxNative.borderSetChild(handle, child.handle);
    return this;
  }

  public function setBorder(borderArgb:Int, thickness:Float = 1.0, cornerRadius:Float = 8.0):Border
  {
    WinHxNative.setBorderStyle(handle, borderArgb, thickness, cornerRadius);
    return this;
  }

  public function setPadding(l:Float, t:Float, r:Float, b:Float):Border
  {
    WinHxNative.setPadding(handle, l, t, r, b);
    return this;
  }
}
