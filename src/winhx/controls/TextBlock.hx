package winhx.controls;

import cpp.ConstCharStar;
import winhx.backend.WinHxNative;
import winhx.core.Widget;

/**
 * Static read-only text label.
 */
class TextBlock extends Widget
{
  /** Text currently shown by the label. Assign a new string to update it. */
  public var text(get, set):String;

  public function new(text:String = "")
  {
    super(WinHxNative.createTextBlock(text));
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
