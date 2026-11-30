package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;

/**
 * Clickable button supporting built-in styles, custom colors, and custom child layouts (like icons + text).
 */
class Button extends Widget
{
  /** Text displayed on the button. Setting this updates the label right away. */
  public var label(default, set):String;

  /** Function called whenever the button is clicked. */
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

  /** Swaps the plain text label for any widget (for example a horizontal StackPanel with an Icon and TextBlock). */
  public function setContent(child:Widget):Button
  {
    WinHxNative.setContent(handle, child.handle);
    return this;
  }

  /**
   * Gives the button a custom ARGB background color.
   * Hover and pressed shades are calculated automatically; pass fgArgb to force a text color instead of auto contrast.
   */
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
