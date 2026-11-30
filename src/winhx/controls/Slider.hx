package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

/**
 * Draggable horizontal slider for picking numeric values inside a min/max range.
 */
class Slider extends Widget
{
  /** Current slider number. Setting this moves the thumb. */
  public var value(get, set):Float;

  /** Fires continuously as the user drags the slider. */
  public var onChange:Null<Float->Void> = null;

  public function new(minVal:Float = 0.0, maxVal:Float = 100.0, initial:Float = 0.0, step:Float = 1.0, ?onChange:Float->Void)
  {
    super(WinHxNative.createSlider(minVal, maxVal, initial, step));
    this.onChange = onChange;
    WinHx.registerHandler(handle, (evt, payload) ->
    {
      if (evt == WinHxEvent.SliderChanged && this.onChange != null)
      {
        var v:Float = Std.parseFloat(payload);
        if (!Math.isNaN(v)) this.onChange(v);
      }
    });
  }

  function get_value():Float return WinHxNative.getSlider(handle);

  function set_value(v:Float):Float
  {
    WinHxNative.setSlider(handle, v);
    return v;
  }
}
