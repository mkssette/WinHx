# Primeros pasos

## Instalación

Instala desde Haxelib:

```sh
haxelib install winhx
```

O directo desde GitHub:

```sh
haxelib git winhx https://github.com/mkssette/WinHx.git
```

## Crear un proyecto nuevo

WinHx trae dos plantillas listas para empezar:

```sh
# ventana limpia (ideal para utilidades chicas)
haxelib run winhx create MyApp

# ventana con barra lateral (NavView)
haxelib run winhx create MyApp --nav
```

Compila y ejecuta:

```sh
cd MyApp
haxe build.hxml
.\export\Main.exe
```

## Ejemplo mínimo

Pon esto en `src/Main.hx` para probar una ventana con un botón y una etiqueta:

```haxe
import winhx.WinHx;
import winhx.controls.*;
import winhx.layout.*;

class Main
{
  public static function main():Void
  {
    WinHx.initWindow("Mi App", 960, 620, true, true, true, Modern);
    WinHx.setWindowLimits(640, 420, 0, 0);

    var root = new StackPanel(true, 12.0);
    root.setMarginAll(24);

    var status = new TextBlock("Listo.");
    var btn = new Button("Haz clic", () -> status.text = "¡Hola!", Accent);

    root.add(btn).add(status);
    WinHx.setRoot(root);
    WinHx.run();
  }
}
```
