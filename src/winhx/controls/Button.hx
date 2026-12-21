package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.core.WinHxEvent;
import winhx.layout.StackPanel;

/**
 * Clickable button supporting built-in styles, custom colors, and custom child layouts (like icons + text).
 */
class Button extends Widget
{
  /** Text displayed on the button. Setting this updates the label right away. */
  public var label(default, set):String;

  /** Function called whenever the button is clicked. */
  public var onClick:Null<Void->Void> = null;

  var iconChild:Null<Icon> = null;
  var labelBlock:Null<TextBlock> = null;
  var iconRow:Null<StackPanel> = null;

  /** Creates a button; pass `icon` for an icon-only (`label == ""`) or icon+label layout. */
  public function new(label:String, ?onClick:Void->Void, kind:ButtonKind = Standard, ?icon:WinSymbol)
  {
    var acc:Int = switch (kind) { case Standard: 0; case Accent: 1; case Danger: 2; };
    super(WinHxNative.createButton(icon == null ? label : "", acc));
    if (icon != null)
    {
      iconChild = new Icon(icon, label == "" ? 12.0 : 14.0);
      iconChild.setAlignment(label == "" ? Center : Left, Center);
      if (label == "")
      {
        setContent(iconChild);
      }
      else
      {
        labelBlock = new TextBlock(label);
        labelBlock.setAlignment(Left, Center);
        iconRow = new StackPanel(false, 6.0);
        iconRow.add(iconChild).add(labelBlock);
        setContent(iconRow);
      }
    }
    this.label = label;
    this.onClick = onClick;
    WinHx.registerHandler(handle, (evt, _) ->
    {
      if (evt == WinHxEvent.Click && this.onClick != null) this.onClick();
    });
  }

  /** Sets inner padding in DIPs. */
  public function setPadding(left:Float, top:Float, right:Float, bottom:Float):Button
  {
    WinHxNative.setPadding(handle, left, top, right, bottom);
    return this;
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
    if (labelBlock != null) labelBlock.text = v;
    else if (iconChild == null) WinHxNative.setText(handle, v);
    return v;
  }

  override public function dispose():Void
  {
    if (iconChild != null) iconChild.dispose();
    if (labelBlock != null) labelBlock.dispose();
    if (iconRow != null) iconRow.dispose();
    super.dispose();
  }
}
