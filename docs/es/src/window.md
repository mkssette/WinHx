# Ventana y sistema

Todo lo de la ventana y utilidades de escritorio vive en [`WinHx`](../api/winhx/WinHx.html).

## Crear la ventana

Llama a `WinHx.initWindow()` **antes** de instanciar cualquier control:

```haxe
WinHx.initWindow(
  "Mi App",  // título
  1040, 720, // ancho, alto
  true,      // modo oscuro (si lo omites o pasas null, sigue el tema de Windows)
  true,      // redimensionable
  true,      // se puede maximizar
  Modern     // barra Classic o Modern
);
```

- `Classic` deja la barra de título normal de Windows.
- `Modern` sube tu interfaz hasta detrás de los botones de minimizar/maximizar/cerrar y deja arrastrar la ventana desde las zonas vacías de arriba.

Puedes cambiar de estilo en caliente con `WinHx.setTitleBar(Classic)` o `WinHx.setTitleBar(Modern)`.

## Fondos (Backdrops)

Cambia el material detrás de la ventana en cualquier momento:

```haxe
WinHx.setBackdrop(Mica);
WinHx.setBackdrop(Acrylic);
WinHx.setBackdrop(TabbedMica);
WinHx.setBackdrop(Solid);
```

En Windows 10, `Mica` y `TabbedMica` bajan automático a `Acrylic`. Puedes revisarlo antes con `WinHx.supportsMica()` o `WinHx.isWindows11()`.

## Límites de tamaño y flags

```haxe
WinHx.setWindowLimits(720, 520, 0, 0); // mínimo 720x520, sin máximo (0 = sin límite)
WinHx.setResizable(false);
WinHx.setMaximizable(false);

// O bloquear todo a un tamaño fijo:
WinHx.setFixedSize(800, 600);
```

## Bucle propio

`WinHx.run()` bloquea el hilo hasta que se cierra la ventana. Si ya manejas tu propio loop, llama a `WinHx.pumpEvents()` en cada vuelta: devuelve `false` cuando el usuario cierra la ventana.
