package winhx.layout;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

class StackPanel extends Widget
{
  public function new(vertical:Bool = true, spacing:Float = 8.0)
  {
    super(WinHxNative.createStack(vertical ? 1 : 0, spacing));
  }

  public function add(child:Widget):StackPanel
  {
    WinHxNative.panelAdd(handle, child.handle);
    return this;
  }

  public function clear():Void
  {
    WinHxNative.panelClear(handle);
  }
}
