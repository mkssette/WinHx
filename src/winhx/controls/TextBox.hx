package winhx.controls;

import cpp.ConstCharStar;
import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

class TextBox extends Widget
{
  public var text(get, set):String;
  public var onChange:Null<String->Void> = null;

  public function new(text:String = "", placeholder:String = "", multiline:Bool = false, readOnly:Bool = false)
  {
    super(WinHxNative.createTextBox(text, placeholder, multiline ? 1 : 0, readOnly ? 1 : 0));
    WinHx.registerHandler(handle, (evt, payload) ->
    {
      if (evt == WinHxEvent.TextChanged && onChange != null) onChange(payload);
    });
  }

  function get_text():String
  {
    var res:ConstCharStar = WinHxNative.getText(handle);
    return res != null ? (res : String) : "";
  }

  function set_text(v:String):String
  {
    WinHxNative.setText(handle, v ?? "");
    return v ?? "";
  }
}
