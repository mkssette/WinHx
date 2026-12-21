# Changelog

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
