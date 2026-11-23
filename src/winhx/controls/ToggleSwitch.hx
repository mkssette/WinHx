package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

class ToggleSwitch extends Widget
{
  public var checked(get, set):Bool;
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
