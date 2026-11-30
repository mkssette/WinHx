# Changelog

## 1.0.0 (2026-11-29)

- Initial release with WinUI XAML Islands + Win32 bindings for Haxe `hxcpp`
- Window host, `WindowBackdrop` (`Solid`, `Mica`, `Acrylic`, `TabbedMica`), `WindowTitleBar` (`Classic`, `Modern`), resize/maximize flags and size limits
- Layouts: `StackPanel`, `Grid`, `Border`, `ScrollViewer`
- Controls: `NavView` with subpages & `BreadcrumbBar`, `Button` (`ButtonKind`, custom colors, `setContent`), `Icon` (`WinSymbol`), `TextBlock`, `TextBox`, `CheckBox`, `ToggleSwitch`, `ComboBox`, `Slider`, `ProgressBar`, `Canvas`
- Fluent dark XAML styles for sliders, checkboxes, progress bars, textboxes, scrollbars and combo dropdowns
- Native file/folder dialogs, alerts, clipboard, file drop, custom `.ttf`/`.otf` fonts, card background images and PNG RGBA I/O
- Embedded default flat icon and `haxelib run winhx create` starter templates (`--simple` / `--nav`)
