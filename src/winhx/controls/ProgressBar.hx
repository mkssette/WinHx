package winhx.controls;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

class ProgressBar extends Widget
{
  public var value(default, set):Float = 0.0;

  public function new()
  {
    super(WinHxNative.createProgressBar());
  }

  function set_value(v:Float):Float
  {
    value = v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
    WinHxNative.setProgress(handle, value);
    return value;
  }
}
