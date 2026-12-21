package winhx.controls;

import winhx.WinHx;
import winhx.backend.WinHxNative;
import winhx.layout.Border;
import winhx.layout.Grid;
import winhx.layout.StackPanel;

/** Visual severity level for an `InfoBar`. */
enum InfoSeverity
{
  Info;
  Success;
  Warning;
  Error;
}

/** Inline or floating status banner with severity icon, optional action button, and close button. */
class InfoBar extends Border
{
  public var onClose:Null<Void->Void> = null;
  public var severity(default, set):InfoSeverity = Info;
  public var title(default, set):String = "";
  public var message(default, set):String = "";
  public var isOpen(default, set):Bool = true;

  final grid:Grid;
  final badge:Border;
  final badgeIcon:Icon;
  final textCol:StackPanel;
  final titleBlock:TextBlock;
  final messageBlock:TextBlock;
  final actionBtn:Button;
  final closeBtn:Button;
  var onActionCb:Null<Void->Void> = null;
  var floating:Bool = false;

  public function new(severity:InfoSeverity = Info, title:String = "", message:String = "", closable:Bool = true)
  {
    super();
    setPadding(14, 12, 12, 12);

    grid = new Grid();
    grid.addColumn(0, false);
    grid.addColumn(1, true);
    grid.addColumn(0, false);
    grid.addColumn(0, false);

    badgeIcon = new Icon(WinSymbol.Info, 10.0);
    badgeIcon.setAlignment(Center, Center);
    badge = new Border();
    badge.setSize(18, 18);
    badge.setAlignment(Left, Top);
    badge.setMargin(0, 2, 12, 0);
    badge.setChild(badgeIcon);
    badge.setGridCell(0, 0);

    titleBlock = new TextBlock("");
    titleBlock.setFont("", 14.0, true);
    messageBlock = new TextBlock("");
    messageBlock.setFont("", 13.5, false);

    textCol = new StackPanel(true, 2.0);
    textCol.setAlignment(Stretch, Center);
    textCol.add(titleBlock).add(messageBlock);
    textCol.setGridCell(0, 1);

    actionBtn = new Button("", () ->
    {
      if (onActionCb != null) onActionCb();
    });
    actionBtn.setAlignment(Center, Center);
    actionBtn.setMargin(12, 0, 0, 0);
    actionBtn.setVisible(false);
    actionBtn.setGridCell(0, 2);

    closeBtn = new Button("", () -> close(), Standard, WinSymbol.Cancel);
    closeBtn.setSize(30, 30);
    closeBtn.setAlignment(Right, Top);
    closeBtn.setMargin(8, -2, 0, 0);
    closeBtn.setPadding(0, 0, 0, 0);
    closeBtn.setVisible(closable);
    closeBtn.setGridCell(0, 3);

    grid.add(badge).add(textCol).add(actionBtn).add(closeBtn);
    setChild(grid);

    setTitle(title);
    setMessage(message);
    setSeverity(severity);
  }

  /** Updates the severity icon and colors. */
  public function setSeverity(severity:InfoSeverity):InfoBar
  {
    this.severity = severity;
    return this;
  }

  function set_severity(value:InfoSeverity):InfoSeverity
  {
    severity = value;
    var dark:Bool = WinHx.isSystemDark();
    var bg:Int;
    var br:Int;
    var badgeBg:Int;
    var sym:WinSymbol;

    switch (value)
    {
      case Success:
        bg = dark ? 0xFF293827 : 0xFFDFF6DD;
        br = dark ? 0x286CCB5F : 0x220F7B0F;
        badgeBg = dark ? 0xFF6CCB5F : 0xFF0F7B0F;
        sym = WinSymbol.Accept;
      case Warning:
        bg = dark ? 0xFF433519 : 0xFFFFF4CE;
        br = dark ? 0x2AFCE100 : 0x289D5D00;
        badgeBg = dark ? 0xFFFCE100 : 0xFF9D5D00;
        sym = WinSymbol.Warning;
      case Error:
        bg = dark ? 0xFF442726 : 0xFFFDE7E9;
        br = dark ? 0x2AFF99A4 : 0x26C42B1C;
        badgeBg = dark ? 0xFFFF99A4 : 0xFFC42B1C;
        sym = WinSymbol.Cancel;
      case Info:
        bg = dark ? 0xFF272727 : 0xFFF4F4F4;
        br = dark ? 0x1FFFFFFF : 0x14000000;
        badgeBg = dark ? 0xFF60CDFF : 0xFF0078D4;
        sym = WinSymbol.Info;
    }

    setBackground(bg);
    setBorder(br, 1.0, 4.0);
    badge.setBackground(badgeBg);
    badge.setBorder(badgeBg, 0.0, 9.0);
    badgeIcon.glyph = sym;
    badgeIcon.setForeground(dark ? 0xFF000000 : 0xFFFFFFFF);
    titleBlock.setForeground(dark ? 0xFFFFFFFF : 0xE4000000);
    messageBlock.setForeground(dark ? 0xD8FFFFFF : 0xC8000000);
    closeBtn.setColor(0x00000000, dark ? 0xCCFFFFFF : 0xCC000000);
    return value;
  }

  /** Sets the bold header text; hides the header when empty. */
  public function setTitle(title:String):InfoBar
  {
    this.title = title;
    return this;
  }

  function set_title(value:String):String
  {
    title = value ?? "";
    titleBlock.text = title;
    titleBlock.setVisible(title != "");
    return title;
  }

  /** Sets the body text; hides the body line when empty. */
  public function setMessage(message:String):InfoBar
  {
    this.message = message;
    return this;
  }

  function set_message(value:String):String
  {
    message = value ?? "";
    messageBlock.text = message;
    messageBlock.setVisible(message != "");
    return message;
  }

  /** Shows or hides the action button; pass `null` or `""` to hide it. */
  public function setAction(?label:String, ?onAction:Void->Void):InfoBar
  {
    onActionCb = onAction;
    if (label == null || label == "")
    {
      actionBtn.setVisible(false);
    }
    else
    {
      actionBtn.label = label;
      actionBtn.setVisible(true);
    }
    return this;
  }

  /** Shows or hides the dismiss (`X`) button. */
  public function setClosable(closable:Bool):InfoBar
  {
    closeBtn.setVisible(closable);
    return this;
  }

  /** Attaches the bar to the window's bottom overlay host and opens it. */
  public function show():InfoBar
  {
    floating = true;
    WinHxNative.overlayAdd(handle);
    return open();
  }

  /** Shows the bar in place without attaching it to the overlay host. */
  public function open():InfoBar
  {
    isOpen = true;
    return this;
  }

  /** Hides the bar, detaches it from the overlay host if floating, and invokes `onClose`. */
  public function close():InfoBar
  {
    isOpen = false;
    if (floating)
    {
      floating = false;
      WinHxNative.overlayRemove(handle);
    }
    if (onClose != null) onClose();
    return this;
  }

  function set_isOpen(value:Bool):Bool
  {
    isOpen = value;
    setVisible(value);
    return value;
  }

  override public function dispose():Void
  {
    if (floating)
    {
      floating = false;
      WinHxNative.overlayRemove(handle);
    }
    badgeIcon.dispose();
    badge.dispose();
    titleBlock.dispose();
    messageBlock.dispose();
    textCol.dispose();
    actionBtn.dispose();
    closeBtn.dispose();
    grid.dispose();
    super.dispose();
  }
}
