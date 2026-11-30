# Files, Canvas & Images

## File and folder dialogs

Open native Windows pickers from `WinHx` — each returns the chosen path, or `""` if the user cancelled:

```haxe
var file = WinHx.openFile("Pick an image", "Images", "*.png;*.jpg");
var dir = WinHx.openFolder("Choose output folder");
var dest = WinHx.saveFile("Export log", "Text files", "*.txt");
```

You can also show simple popups (`WinHx.alert("Title", "Message")`) and copy text to the clipboard (`WinHx.setClipboard(text)`).

## Drag and drop

Assign `WinHx.onDropFile` to react when files are dragged onto the window from Explorer:

```haxe
WinHx.onDropFile = (path:String) -> {
  log.text += '\nDropped: $path';
};
```

## Drawing with Canvas

[`Canvas`](api/winhx/controls/Canvas.html) is a fixed-size area where you place solid rectangles by `(x, y, width, height)`:

```haxe
var canvas = new Canvas(420, 180, 0xFF14141A);
canvas.addRect(20, 20, 80, 100, 0xFF3B82F6);
```

Call `canvas.clear()` before redrawing new frames or charts.

## Reading and writing PNG pixel data

When you need raw RGBA bytes in Haxe:

```haxe
var img = WinHx.loadPngRgba("input.png");
if (img != null)
{
  // img.width, img.height, img.rgba (4 bytes per pixel: R, G, B, A)
  WinHx.savePngRgba("output.png", img);
}
```
