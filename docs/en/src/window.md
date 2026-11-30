# Window & System

All window setup and desktop utilities live on [`WinHx`](api/winhx/WinHx.html).

## Creating the window

Call `WinHx.initWindow()` before creating any controls:

```haxe
WinHx.initWindow(
  "My App",  // title
  1040, 720, // width, height
  true,      // dark mode (omit or pass null to follow Windows settings)
  true,      // resizable
  true,      // maximizable
  Modern     // Classic or Modern title bar
);
```

- `Classic` keeps the regular Windows title bar.
- `Modern` lets your content sit right up behind the minimize/maximize/close buttons and lets empty header areas drag the window.

You can also switch title bar style at runtime with `WinHx.setTitleBar(Classic)` or `WinHx.setTitleBar(Modern)`.

## Backdrops

Change the window background material at any time:

```haxe
WinHx.setBackdrop(Mica);
WinHx.setBackdrop(Acrylic);
WinHx.setBackdrop(TabbedMica);
WinHx.setBackdrop(Solid);
```

If the user is on Windows 10, `Mica` and `TabbedMica` automatically drop back to `Acrylic`. You can check support beforehand with `WinHx.supportsMica()` or `WinHx.isWindows11()`.

## Size limits and flags

```haxe
WinHx.setWindowLimits(720, 520, 0, 0); // min 720x520, no max limit (0 = unlimited)
WinHx.setResizable(false);
WinHx.setMaximizable(false);

// Or lock everything to one fixed size:
WinHx.setFixedSize(800, 600);
```

## Custom update loop

`WinHx.run()` blocks until the window closes. If you already have your own update loop, call `WinHx.pumpEvents()` once per tick instead — it returns `false` once the user closes the window.
