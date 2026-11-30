package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

/**
 * Standard checkbox with a label next to it.
 */
class CheckBox extends Widget
{
  /** Whether the box is currently ticked. */
  public var checked(get, set):Bool;

  /** Fires when the user checks or unchecks the box. */
  public var onChange:Null<Bool->Void> = null;

  public function new(label:String, initial:Bool = false, ?onChange:Bool->Void)
  {
    super(WinHxNative.createCheckBox(label, initial ? 1 : 0));
    this.onChange = onChange;
    WinHx.registerHandler(handle, (evt, payload) ->
    {
      if (evt == WinHxEvent.CheckBox && this.onChange != null) this.onChange(payload == "1");
    });
  }

  function get_checked():Bool return WinHxNative.getCheckBox(handle) != 0;

  function set_checked(v:Bool):Bool
  {
    WinHxNative.setCheckBox(handle, v ? 1 : 0);
    return v;
  }
}
