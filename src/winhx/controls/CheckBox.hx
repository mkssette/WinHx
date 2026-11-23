package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;

class CheckBox extends Widget
{
  public var checked(get, set):Bool;
  public var onChange:Null<Bool->Void> = null;

  public function new(label:String, initial:Bool = false, ?onChange:Bool->Void)
  {
    super(WinHxNative.createCheckBox(label, initial ? 1 : 0));
    this.onChange = onChange;
    WinHx.registerHandler(handle, (evt, payload) ->
    {
      if (evt == WinHx.EVT_CHECKBOX && this.onChange != null) this.onChange(payload == "1");
    });
  }

  function get_checked():Bool return WinHxNative.getCheckBox(handle) != 0;

  function set_checked(v:Bool):Bool
  {
    WinHxNative.setCheckBox(handle, v ? 1 : 0);
    return v;
  }
}
