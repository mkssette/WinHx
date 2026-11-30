<img src="images/icon.png" alt="WinHx" class="winhx-logo" />

# WinHx

WinHx te da interfaces nativas de Windows para Haxe (`hxcpp`) sin tener que repartir DLLs extra con tu programa. Los botones, cajas de texto, sliders, barras laterales, fondos Mica/Acrylic y diálogos de archivo son controles reales de Windows creados directo desde Haxe.

## Requisitos

- Windows 10 (1903 / build 18362 o superior) o Windows 11
- Haxe 4.3+ y `hxcpp`
- Visual Studio / MSVC Build Tools (x64, C++17) con SDK de Windows 10 u 11

## Cómo funciona una app

Casi cualquier programa en WinHx sigue los mismos cuatro pasos:

1. Llama a `WinHx.initWindow(...)` para abrir la ventana principal.
2. Arma tus contenedores (`StackPanel`, `Grid`, `Border`, `NavView`) y controles.
3. Mete tu vista raíz con `WinHx.setRoot(root)`.
4. Llama a `WinHx.run()` para mostrar la ventana y mantenerla abierta hasta que el usuario la cierre.

Si buscas la lista exacta de métodos y parámetros, entra a la [Referencia API](../api/index.html).
