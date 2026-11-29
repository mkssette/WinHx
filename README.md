<p align="center">
  <img src="assets/png/flat/icon-128.png" alt="WinHx" width="112" />
</p>

<h1 align="center">WinHx</h1>

<p align="center">
  Native Windows desktop UI bindings for Haxe (<code>hxcpp</code>), built on <strong>Win32</strong>, <strong>C++/WinRT</strong>, and <strong>WinUI XAML Islands</strong> (<code>DesktopWindowXamlSource</code>) with zero external UI DLLs.
</p>

## Features

- **Native WinUI Controls**: `Button`, `TextBlock`, `TextBox`, `CheckBox`, `ToggleSwitch`, `ComboBox`, `Slider`, `ProgressBar`, `Canvas`, `Icon` (`WinSymbol`), `NavView`, and `BreadcrumbBar`.
- **Fluent Dark Styling**: Custom dark Win11-style XAML templates for sliders, checkboxes, progress bars, text boxes, scrollbars, and combo dropdowns.
- **Window & TitleBar Modes**: `WindowTitleBar.Classic` or `WindowTitleBar.Modern` (client-extended drag strip, app icon, and Fluent caption buttons), plus `WindowBackdrop` (`Mica`, `Acrylic`, `TabbedMica`, `Solid`).
- **Navigation Stack**: Multi-level `NavView` subpages (`setRootPage`, `pushSubpage`, `goBack`, `popToRoot`) with animated transitions (`NavTransition`), Back button visibility (`NavBackVisibility`), and clickable `BreadcrumbBar`.
- **Window Management**: Min/max size limits (`setWindowLimits`, `setFixedSize`), resizable/maximizable toggles, per-monitor DPI v2 awareness, and default flat window/executable icon embedding.
- **Utilities**: Native file/folder pickers, alerts, clipboard access, drag-and-drop (`onDropFile`), custom font loading (`.ttf`/`.otf`), card/panel image backgrounds (`setBackgroundImage`), and GDI+ PNG RGBA pixel I/O.
- **CLI Templates**: Built-in `haxelib run winhx create` scaffolding (`--simple` or `--nav`).

## Requirements

- **OS**: Windows 10 (version 1903 / build `18362`+) or Windows 11.
- **Haxe**: Haxe 4.x (`4.3+` recommended).
- **Target**: `hxcpp` on Windows x64 (`MSVC` / Visual Studio Build Tools with C++17 and Windows 10/11 SDK including `cppwinrt`).

## Installation

Install from Haxelib (or directly from Git / local path):

```sh
haxelib install winhx
```

Or track the Git repository:

```sh
haxelib git winhx https://github.com/mkssette/WinHx.git
```

Or link a local clone for development:

```sh
haxelib dev winhx D:\path\to\WinHx
```

## Quick Start

Scaffold a minimal project using the built-in Haxelib runner:

```sh
# Minimal window without NavigationView (default)
haxelib run winhx create MyApp

# Starter app with NavigationView, WinSymbol icons & BreadcrumbBar
haxelib run winhx create MyApp --nav
```

Build and run the generated project:

```sh
cd MyApp
haxe build.hxml
.\export\Main.exe
```

### Minimal Example (`--simple`)

```haxe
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

    var status = new TextBlock("Ready.");
    var btn = new Button("Click me", () -> status.text = "Hello from WinHx!", Accent);

    root.add(btn).add(status);
    WinHx.setRoot(root);
    WinHx.run();
  }
}
```

### Navigation & Subpages (`NavView`)

```haxe
var nav = new NavView();
nav.addItem("home", "Home", WinSymbol.Home);

var home = new StackPanel(true, 10.0);
home.setMargin(24, 8, 24, 24);
home.add(new Button("Open Details", () ->
{
  var detail = new StackPanel(true, 10.0);
  detail.setMargin(24, 8, 24, 24);
  detail.add(new Button("Back", () -> nav.goBack()));
  nav.pushSubpage("Details", detail, "Nested subpage");
}, Accent));

nav.onSelectionChanged = (tag:String) ->
{
  if (tag == "home") nav.setRootPage("Home", home, "Main view", tag);
};

WinHx.setRoot(nav);
nav.selectTag("home");
WinHx.run();
```

## API Overview

| Package | Types | Purpose |
| :--- | :--- | :--- |
| `winhx` | `WinHx` | Window lifecycle, backdrops, titlebar mode, fonts, dialogs, clipboard, drop events, PNG I/O. |
| `winhx.core` | `Widget`, `HAlign`, `VAlign`, `WindowBackdrop`, `WindowTitleBar`, `NavPage`, `NavTransition`, `NavBackVisibility`, `WinHxEvent`, `RgbaImage` | Base UI element styling, enums, navigation types, and RGBA image payload. |
| `winhx.layout` | `StackPanel`, `Grid`, `Border`, `ScrollViewer` | Container and layout panels. |
| `winhx.controls` | `NavView`, `BreadcrumbBar`, `Button`, `ButtonKind`, `Icon`, `WinSymbol`, `TextBlock`, `TextBox`, `CheckBox`, `ToggleSwitch`, `ComboBox`, `Slider`, `ProgressBar`, `Canvas` | Interactive WinUI controls and Fluent icon glyphs. |
| `winhx.cli` | `Run` | `haxelib run winhx` template generator. |

### Colors & Custom Fonts

- Colors use **32-bit ARGB** integers (`0xAARRGGBB`), e.g. `0xFFFFFFFF` (opaque white), `0x80181820` (translucent dark).
- `WinHx.loadFont(path, ?familyName)` accepts `.ttf`/`.otf` paths relative to the executable (using `ms-appx:///`) or full paths (`file:///` + `AddFontResourceExW`).
- `WinHx.setDefaultFont(familyOrPath, size)` applies globally to all controls that do not override `.setFont(...)` individually.

## Demo Application

A showcase app covering all controls, subpages, custom colors, file dialogs, background images, icons, and window flags is included in `demo/`:

```sh
cd demo
haxe build.hxml
.\export\Main.exe
```

## License

MIT License — see [LICENSE](LICENSE).
