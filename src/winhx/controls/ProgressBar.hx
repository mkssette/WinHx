package winhx.controls;

import winhx.backend.WinHxNative;
import winhx.core.Widget;

/**
 * Horizontal progress bar. Set value from 0.0 (empty) to 1.0 (full).
 */
class ProgressBar extends Widget
{
  /** Fill amount clamped between 0.0 and 1.0. */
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
