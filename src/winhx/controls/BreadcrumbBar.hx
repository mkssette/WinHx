package winhx.controls;

import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.layout.StackPanel;

/**
 * Header trail showing the path to the current page (like Settings > Audio > Output) plus an optional subtitle.
 * Clicking any earlier step fires onItemClick with that step's index so you can jump back.
 */
class BreadcrumbBar extends StackPanel
{
  /** Fires when the user clicks an earlier step in the trail, passing its index starting at 0. */
  public var onItemClick:Null<Int->Void> = null;

  /** Text size of the breadcrumb titles. */
  public var fontSize:Float;

  /** Font family used for the breadcrumb titles. */
  public var fontFamily:String = "";

  /** Whether breadcrumb titles are bold. */
  public var fontBold:Bool = true;

  final trailRow:StackPanel;
  final subtitleText:TextBlock;

  public function new(fontSize:Float = 26.0)
  {
    super(true, 4.0);
    this.fontSize = fontSize;

    trailRow = new StackPanel(false, 4.0);
    add(trailRow);

    subtitleText = new TextBlock("");
    subtitleText.setFont("", 13.5, false);
    subtitleText.setForeground(0xB0FFFFFF);
    subtitleText.setMargin(2, 2, 0, 0);
    subtitleText.setVisible(false);
    add(subtitleText);
  }

  /** Updates the trail with a list of page titles from root to current, and an optional subtitle underneath. */
  public function setItems(titles:Array<String>, ?subtitle:String):BreadcrumbBar
  {
    trailRow.clear();
    if (titles.length == 0)
    {
      subtitleText.setVisible(false);
      return this;
    }

    var lastIdx = titles.length - 1;
    for (i in 0...titles.length)
    {
      if (i > 0)
      {
        var sep = new Icon(WinSymbol.ChevronRight, 14.0);
        sep.setForeground(0x99FFFFFF);
        sep.setAlignment(Left, Center);
        sep.setMargin(4, 3, 4, 0);
        trailRow.add(sep);
      }

      if (i < lastIdx)
      {
        var idx = i;
        var btn = new Button(titles[i], () ->
        {
          if (onItemClick != null) onItemClick(idx);
        });
        btn.setColor(0x00000000, 0xB8FFFFFF);
        btn.setFont(fontFamily, fontSize, fontBold);
        btn.setAlignment(Left, Center);
        WinHxNative.setPadding(btn.handle, 2, 0, 2, 0);
        trailRow.add(btn);
      }
      else
      {
        var current = new TextBlock(titles[i]);
        current.setFont(fontFamily, fontSize, fontBold);
        current.setForeground(0xFFFFFFFF);
        current.setAlignment(Left, Center);
        current.setMargin(2, 0, 0, 0);
        trailRow.add(current);
      }
    }

    var hasSub = subtitle != null && subtitle.length > 0;
    subtitleText.text = hasSub ? subtitle : "";
    subtitleText.setVisible(hasSub);
    return this;
  }
}
