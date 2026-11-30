# Getting Started

## Install

Install from Haxelib:

```sh
haxelib install winhx
```

Or install straight from Git:

```sh
haxelib git winhx https://github.com/mkssette/WinHx.git
```

## Create a project

WinHx comes with two project templates:

```sh
# bare window (good for small tools)
haxelib run winhx create MyApp

# window with a left sidebar (NavView)
haxelib run winhx create MyApp --nav
```

Then build and run:

```sh
cd MyApp
haxe build.hxml
.\export\Main.exe
```

## Minimal example

Put this in `src/Main.hx` to test a working window with a button and a label:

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
