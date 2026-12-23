package;

import winhx.WinHx;
import winhx.controls.*;
import winhx.layout.*;

class Main
{
  public static function main():Void
  {
    WinHx.initWindow("My WinHx App", 1040, 680, null, true, true, Modern);
    WinHx.setWindowLimits(720, 480, 0, 0);

    var nav = new NavView();
    nav.addItem("home", "Home", WinSymbol.Home);
    nav.addItem("settings", "Settings", WinSymbol.Settings);

    var homePage = new StackPanel(true, 12.0);
    homePage.setMargin(24, 8, 24, 24);
    var status = new TextBlock("Ready.");
    status.setForeground(WinHx.isSystemDark() ? 0xFFB8B8C4 : 0x9E000000);
    homePage.add(new Button("Say Hello", () ->
    {
      status.text = "Hello from WinHx!";
      WinHx.notify(Success, "My WinHx App", "Hello from WinHx!");
    }, Accent, WinSymbol.PlaySolid));
    homePage.add(status);

    var settingsPage = new StackPanel(true, 12.0);
    settingsPage.setMargin(24, 8, 24, 24);
    settingsPage.add(new ComboBox(["Theme: System", "Theme: Light", "Theme: Dark"], 0, (idx, _) ->
    {
      WinHx.setTheme(switch (idx) { case 1: Light; case 2: Dark; default: System; });
    }));

    nav.onSelectionChanged = (tag:String) ->
    {
      switch (tag)
      {
        case "home":
          nav.setRootPage("Home", homePage, "Welcome", tag);
        case "settings":
          nav.setRootPage("Settings", settingsPage, "App preferences", tag);
        default:
      }
    };

    WinHx.setRoot(nav);
    nav.selectTag("home");
    WinHx.run();
  }
}
