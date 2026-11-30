<img src="images/icon.png" alt="WinHx" class="winhx-logo" />

# WinHx

WinHx gives Haxe (`hxcpp`) native Windows desktop UI without shipping extra runtime DLLs. Buttons, text boxes, sliders, navigation sidebars, Mica/Acrylic backdrops, and file dialogs are real Windows controls created directly from your Haxe code.

## Requirements

- Windows 10 (1903 / build 18362 or newer) or Windows 11
- Haxe 4.3+ and `hxcpp`
- Visual Studio / MSVC Build Tools (x64, C++17) with a Windows 10 or Windows 11 SDK

## How an app works

Every WinHx app follows the same four steps:

1. Call `WinHx.initWindow(...)` to create the host window.
2. Build your containers (`StackPanel`, `Grid`, `Border`, `NavView`) and controls.
3. Pass your root widget to `WinHx.setRoot(root)`.
4. Call `WinHx.run()` to show the window and wait until the user closes it.

For the full list of classes and methods, see the [API Reference](api/index.html).
