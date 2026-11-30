package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

/**
 * On/off switch control with a header label.
 */
class ToggleSwitch extends Widget
{
  /** True when switched on, false when off. */
  public var checked(get, set):Bool;

  /** Fires when the user flips the switch. */
  public var onChange:Null<Bool->Void> = null;

  public function new(label:String, initial:Bool = false, ?onChange:Bool->Void)
  {
    super(WinHxNative.createToggle(label, initial ? 1 : 0));
    this.onChange = onChange;
    WinHx.registerHandler(handle, (evt, payload) ->
    {
      if (evt == WinHxEvent.Toggle && this.onChange != null) this.onChange(payload == "1");
    });
  }

  function get_checked():Bool return WinHxNative.getToggle(handle) != 0;

  function set_checked(v:Bool):Bool
  {
    WinHxNative.setToggle(handle, v ? 1 : 0);
    return v;
  }
}
