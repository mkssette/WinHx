package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

class Button extends Widget
{
  public var label(default, set):String;
  public var onClick:Null<Void->Void> = null;

  public function new(label:String, ?onClick:Void->Void, kind:ButtonKind = Standard)
  {
    var acc:Int = switch (kind) { case Standard: 0; case Accent: 1; case Danger: 2; };
    super(WinHxNative.createButton(label, acc));
    this.label = label;
    this.onClick = onClick;
    WinHx.registerHandler(handle, (evt, _) ->
    {
      if (evt == WinHxEvent.Click && this.onClick != null) this.onClick();
    });
  }

  public function setContent(child:Widget):Button
  {
    WinHxNative.setContent(handle, child.handle);
    return this;
  }

  public function setColor(bgArgb:Int, ?fgArgb:Int):Button
  {
    WinHxNative.setButtonColor(handle, bgArgb, fgArgb != null ? 1 : 0, fgArgb ?? 0);
    return this;
  }

  function set_label(v:String):String
  {
    label = v;
    WinHxNative.setText(handle, v);
    return v;
  }
}
