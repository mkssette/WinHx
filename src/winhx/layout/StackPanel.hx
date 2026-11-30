package winhx.layout;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

/**
 * Arranges children one after another in a vertical column or a horizontal row.
 */
class StackPanel extends Widget
{
  /** Set vertical = false for a horizontal row; spacing sets the gap between items in pixels. */
  public function new(vertical:Bool = true, spacing:Float = 8.0)
  {
    super(WinHxNative.createStack(vertical ? 1 : 0, spacing));
  }

  /** Appends a widget to the end of the stack. */
  public function add(child:Widget):StackPanel
  {
    WinHxNative.panelAdd(handle, child.handle);
    return this;
  }

  /** Removes every child widget from this panel. */
  public function clear():Void
  {
    WinHxNative.panelClear(handle);
  }
}
