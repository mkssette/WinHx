package winhx.layout;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

class Grid extends Widget
{
  public function new()
  {
    super(WinHxNative.createGrid());
  }

  public function addColumn(px:Float = 0, star:Bool = false):Grid
  {
    WinHxNative.gridAddCol(handle, px, star ? 1 : 0);
    return this;
  }

  public function addRow(px:Float = 0, star:Bool = false):Grid
  {
    WinHxNative.gridAddRow(handle, px, star ? 1 : 0);
    return this;
  }

  public function add(child:Widget):Grid
  {
    WinHxNative.panelAdd(handle, child.handle);
    return this;
  }

  public function clear():Void
  {
    WinHxNative.panelClear(handle);
  }
}
