package winhx.controls;

import winhx.backend.WinHxNative;
import winhx.core.Widget;
import winhx.layout.StackPanel;

class BreadcrumbBar extends StackPanel
{
  public var onItemClick:Null<Int->Void> = null;
  public var fontSize:Float;
  public var fontFamily:String = "";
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
