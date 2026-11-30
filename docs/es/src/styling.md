# Estilos, colores y fuentes

Todos los controles y contenedores heredan de [`Widget`](../api/winhx/core/Widget.html), así que todos comparten los mismos métodos de márgenes, tamaño, alineación, color y fuente. Cada setter devuelve `this` para que puedas encadenarlos:

```haxe
var title = new TextBlock("Ajustes");
title.setFont("Segoe UI", 22, true)
     .setForeground(0xFFFFFFFF)
     .setMargin(0, 0, 0, 12);
```

## Colores

Los colores son enteros de 32 bits en formato `0xAARRGGBB`:
- `AA` = alfa (`FF` sólido, `00` transparente)
- `RR` = rojo
- `GG` = verde
- `BB` = azul

Por ejemplo, `0xFF1E1E24` es gris oscuro sólido y `0x80FFFFFF` es blanco a media transparencia.

Para usar el color de acento de Windows del usuario, llama a `WinHx.getAccentColor(shade)`:
- `0`: color base
- `1`, `2`, `3`: tonos más claros
- `-1`, `-2`: tonos más oscuros

## Vidrio esmerilado e imágenes de fondo

Cualquier `Border` o panel puede usar vidrio acrylic o una imagen de fondo:

```haxe
card.setAcrylic(0xFF1E1E24, 0.65, true);
card.setBackgroundImage("assets/banner.png", 0.75);
```

## Fuentes

Cambia la fuente en toda la app:

```haxe
WinHx.setDefaultFont("Consolas");
```

O carga primero un archivo `.ttf` / `.otf` desde disco:

```haxe
var mono = WinHx.loadFont("assets/fonts/JetBrainsMono.ttf", "JetBrains Mono");
WinHx.setDefaultFont(mono, 14);
```

Si un widget en específico llama directo a `.setFont(...)`, conserva su propia fuente e ignora cambios posteriores de `WinHx.setDefaultFont()`.
