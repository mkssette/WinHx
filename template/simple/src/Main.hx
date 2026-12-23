package;

import winhx.WinHx;
import winhx.controls.*;
import winhx.layout.*;

class Main
{
  public static function main():Void
  {
    WinHx.initWindow("My WinHx App", 560, 360, null, true, true, Modern);
    WinHx.setWindowLimits(420, 280, 0, 0);

    var dark = WinHx.isSystemDark();

    var root = new Grid();

    var panel = new StackPanel(true, 14.0);
    panel.setAlignment(Center, Center);

    var title = new TextBlock("My WinHx App");
    title.setFont("", 24, true);

    var status = new TextBlock("Ready.");
    status.setForeground(dark ? 0xFFB8B8C4 : 0x9E000000);

    var clicks = 0;
    var btn = new Button("Click me", () ->
    {
      clicks++;
      status.text = 'Clicked $clicks time' + (clicks == 1 ? "." : "s.");
    }, Accent, WinSymbol.PlaySolid);

    panel.add(title).add(status).add(btn);
    root.add(panel);

    WinHx.setRoot(root);
    WinHx.run();
  }
}
