# Changelog

## 1.1.1 (2026-12-23)

- Updated `--simple` and `--nav` starter templates for WinHx 1.1.
- Fixed `--simple` template root layout (`Grid` + centered `StackPanel`) so the window backdrop renders uniformly without borders

## 1.1.0 (2026-12-21)

- Added `WindowTheme` (`System`, `Light`, `Dark`) via `WinHx.setTheme()` / `WinHx.getTheme()` with live Fluent 2 Light and Dark palettes
- Added `InfoBar` (`InfoSeverity`: `Info`, `Success`, `Warning`, `Error`) with bottom-of-window floating popups (`bar.show()`, `WinHx.notify()`)
- Added `WinHx.showDialog()` (`ContentDialog` + `DialogResult`) with WinUI 3 button styling and optional `logStyle` scrollable monospace view
- Standardized `Button` geometry (`MinHeight` 32px), added optional `?icon:WinSymbol` constructor parameter and `setPadding()`, and unified button state brushes
- Fixed Windows accent propagation across `ProgressBar`, `Slider`, `CheckBox`, `ToggleSwitch`, and `ComboBox` dropdowns, with `AccentPalette` registry fallback
- Fixed `TextBox` selection/memory issues and window dragging hit-testing

## 1.0.1 (2026-12-08)

- Added `MediaControls` (`winhx.media.MediaControls`) for Windows System Media Transport Controls (SMTC): playback status, media buttons, music/video metadata, album art thumbnails (file, `Bytes`, `RgbaImage`), timeline seeking, shuffle, repeat, and playback rate
- Registered explicit process/window AppUserModelID (`HKCU\Software\Classes\AppUserModelId`) for unpackaged Win32 SMTC app identity
- Organized examples under `demos/` (`demos/demo/` and `demos/mini_player/` with `MediaControls` integration)

## 1.0.0 (2026-11-29)

- Initial release with WinUI XAML Islands + Win32 bindings for Haxe `hxcpp`
- Window host, `WindowBackdrop` (`Solid`, `Mica`, `Acrylic`, `TabbedMica`), `WindowTitleBar` (`Classic`, `Modern`), resize/maximize flags and size limits
- Layouts: `StackPanel`, `Grid`, `Border`, `ScrollViewer`
- Controls: `NavView` with subpages & `BreadcrumbBar`, `Button` (`ButtonKind`, custom colors, `setContent`), `Icon` (`WinSymbol`), `TextBlock`, `TextBox`, `CheckBox`, `ToggleSwitch`, `ComboBox`, `Slider`, `ProgressBar`, `Canvas`
- Fluent dark XAML styles for sliders, checkboxes, progress bars, textboxes, scrollbars and combo dropdowns
- Native file/folder dialogs, alerts, clipboard, file drop, custom `.ttf`/`.otf` fonts, card background images and PNG RGBA I/O
- Embedded default flat icon and `haxelib run winhx create` starter templates (`--simple` / `--nav`)
