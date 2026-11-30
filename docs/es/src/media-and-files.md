# Archivos, Canvas e imágenes

## Diálogos de archivo y carpeta

Abre selectores nativos de Windows desde `WinHx` — devuelven la ruta elegida o `""` si se cancela:

```haxe
var file = WinHx.openFile("Elige una imagen", "Imágenes", "*.png;*.jpg");
var dir = WinHx.openFolder("Elige carpeta de salida");
var dest = WinHx.saveFile("Guardar log", "Texto", "*.txt");
```

También tienes alertas rápidas (`WinHx.alert("Título", "Mensaje")`) y copia al portapapeles (`WinHx.setClipboard(text)`).

## Arrastrar y soltar (Drag and drop)

Asigna `WinHx.onDropFile` para recibir archivos arrastrados desde el Explorador sobre la ventana:

```haxe
WinHx.onDropFile = (path:String) -> {
  log.text += '\nSoltado: $path';
};
```

## Dibujar con Canvas

[`Canvas`](../api/winhx/controls/Canvas.html) es un área de tamaño fijo donde colocas rectángulos sólidos por coordenadas `(x, y, width, height)`:

```haxe
var canvas = new Canvas(420, 180, 0xFF14141A);
canvas.addRect(20, 20, 80, 100, 0xFF3B82F6);
```

Llama a `canvas.clear()` antes de volver a dibujar otra gráfica o cuadro.

## Leer y guardar píxeles PNG

Cuando necesitas acceder directo a los bytes RGBA en Haxe:

```haxe
var img = WinHx.loadPngRgba("entrada.png");
if (img != null)
{
  // img.width, img.height, img.rgba (4 bytes por píxel: R, G, B, A)
  WinHx.savePngRgba("salida.png", img);
}
```
