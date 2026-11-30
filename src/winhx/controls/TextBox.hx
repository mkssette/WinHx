package winhx.controls;

import cpp.ConstCharStar;
import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

/**
 * Editable text input field (single-line or multi-line). Can also work as a read-only log box.
 */
class TextBox extends Widget
{
  /** Current text inside the box. */
  public var text(get, set):String;

  /** Fires whenever the text changes, passing the full updated string. */
  public var onChange:Null<String->Void> = null;

  /** Pass multiline = true for a tall wrapping box, or readOnly = true for copyable logs. */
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
