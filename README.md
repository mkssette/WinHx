![WinHx](assets/png/icon/icon-128.png)

# WinHx

Native Windows UI bindings for Haxe (`hxcpp`) using Win32, C++/WinRT and WinUI XAML Islands (`DesktopWindowXamlSource`), without extra runtime DLLs.

## Requirements

- Windows 10 (1903 / build 18362+) or Windows 11
- Haxe 4.3+ and `hxcpp`
- Visual Studio / MSVC Build Tools (x64, C++17) with Windows 10/11 SDK (`cppwinrt`)

## Install

```sh
haxelib install winhx
```

From Git:

```sh
haxelib git winhx https://github.com/mkssette/WinHx.git
```

Local dev setup:

```sh
haxelib dev winhx D:\path\to\WinHx
```

## New Project

WinHx includes two starter templates via `haxelib run`:

```sh
# bare window (no sidebar)
haxelib run winhx create MyApp

# window with NavView sidebar
haxelib run winhx create MyApp --nav
```

Then build and run:

```sh
cd MyApp
haxe build.hxml
.\export\Main.exe
```

## Quick Example

```haxe
import winhx.WinHx;
import winhx.controls.*;
import winhx.layout.*;

class Main
{
  public static function main():Void
  {
    WinHx.initWindow("My App", 960, 620, true, true, true, Modern);
    WinHx.setWindowLimits(640, 420, 0, 0);

    var root = new StackPanel(true, 12.0);
    root.setMarginAll(24);

    var status = new TextBlock("Ready.");
    var btn = new Button("Click me", () -> status.text = "Hello!", Accent);

    root.add(btn).add(status);
    WinHx.setRoot(root);
    WinHx.run();
  }
}
```

## What's Included

- **Window & system** (`winhx.WinHx`): window setup, `WindowTitleBar` (`Classic` / `Modern`), `WindowBackdrop` (`Mica`, `Acrylic`, `TabbedMica`, `Solid`), size limits (`setWindowLimits`, `setFixedSize`), native open/save/folder dialogs, alerts, clipboard, file drop (`onDropFile`), custom fonts (`loadFont`, `setDefaultFont`), and PNG RGBA load/save.
- **Core** (`winhx.core`): `Widget` (margins, sizing, alignment, fonts, colors, background images, acrylic, opacity, grid cells), `HAlign`, `VAlign`, `NavPage`, `NavTransition`, `NavBackVisibility`, `RgbaImage`, `WinHxEvent`.
- **Layouts** (`winhx.layout`): `StackPanel`, `Grid`, `Border`, `ScrollViewer`.
- **Controls** (`winhx.controls`): `NavView` (subpage stack + `BreadcrumbBar`), `Button` (`Standard`, `Accent`, `Danger`, custom colors, custom child content), `Icon` + `WinSymbol` (Segoe Fluent / MDL2 glyphs), `TextBlock`, `TextBox`, `CheckBox`, `ToggleSwitch`, `ComboBox`, `Slider`, `ProgressBar`, `Canvas`.

Colors use `0xAARRGGBB` ints (`0xFFFFFFFF`, `0x80181820`, etc.).

## Demos

Check `demos/demo/` for an app with controls, subpages, color picker, dialogs, background images, canvas, grid, icons and window flags, and `demos/mini_player/` for an audio player with Windows media controls:

```sh
cd demos/demo
haxe build.hxml
.\export\Main.exe
```

## License

MIT - see [LICENSE](LICENSE).
