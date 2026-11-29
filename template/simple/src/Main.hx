package;

import winhx.WinHx;
import winhx.controls.*;
import winhx.layout.*;

class Main
{
  public static function main():Void
  {
    WinHx.initWindow("My WinHx App", 960, 620, true, true, true, Modern);
    WinHx.setWindowLimits(640, 420, 0, 0);

    var root = new StackPanel(true, 12.0);
    root.setMarginAll(24);

    var title = new TextBlock("My WinHx App");
    title.setFont("Segoe UI", 26, true);

    var status = new TextBlock("Ready.");
    status.setForeground(0xFFB8B8C4);

    var btn = new Button("Click me", () ->
    {
      status.text = "Hello from WinHx!";
    }, Accent);

    root.add(title).add(btn).add(status);

    WinHx.setRoot(root);
    WinHx.run();
  }
}
