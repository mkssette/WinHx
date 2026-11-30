# Styling, Colors & Fonts

Every control and layout extends [`Widget`](api/winhx/core/Widget.html), so they all share the same spacing, alignment, size, color, and font methods. Every setter returns `this`, so you can chain calls together.

```haxe
var title = new TextBlock("Settings");
title.setFont("Segoe UI", 22, true)
     .setForeground(0xFFFFFFFF)
     .setMargin(0, 0, 0, 12);
```

## Colors

Colors are standard 32-bit integers written as `0xAARRGGBB`:
- `AA` = alpha (`FF` solid, `00` transparent)
- `RR` = red
- `GG` = green
- `BB` = blue

For example, `0xFF1E1E24` is solid dark gray and `0x80FFFFFF` is half-transparent white.

To match the user's Windows accent color, call `WinHx.getAccentColor(shade)`:
- `0`: base accent color
- `1`, `2`, `3`: lighter shades
- `-1`, `-2`: darker shades

## Glass & image backgrounds

Any `Border` or panel can use frosted acrylic glass or an image background:

```haxe
card.setAcrylic(0xFF1E1E24, 0.65, true);
card.setBackgroundImage("assets/banner.png", 0.75);
```

## Fonts

Set one font across the whole app:

```haxe
WinHx.setDefaultFont("Consolas");
```

Or load a `.ttf` / `.otf` file from disk first:

```haxe
var mono = WinHx.loadFont("assets/fonts/JetBrainsMono.ttf", "JetBrains Mono");
WinHx.setDefaultFont(mono, 14);
```

If a specific widget calls `.setFont(...)` directly, it keeps its own font and ignores later `WinHx.setDefaultFont()` changes.
