# Controles

Todos los controles interactivos viven en `winhx.controls.*`.

## Button e Icon

[`Button`](../api/winhx/controls/Button.html) trae tres estilos listos (`Standard`, `Accent`, `Danger`):

```haxe
var ok = new Button("Aplicar", () -> applyChanges(), Accent);
var reset = new Button("Restablecer", () -> resetAll(), Danger);
```

Puedes darle cualquier color con `.setColor(bgArgb, ?fgArgb)`. Los tonos de hover y clic se calculan solos, y si omites `fgArgb`, WinHx elige texto blanco o negro según el brillo del fondo.

Para meter un [`Icon`](../api/winhx/controls/Icon.html) dentro de un botón, arma un `StackPanel` horizontal y pásalo con `setContent()`:

```haxe
var row = new StackPanel(false, 6.0);
row.add(new Icon(WinSymbol.Save, 14)).add(new TextBlock("Guardar"));

var btn = new Button("", onSave, Accent);
btn.setContent(row);
```

La lista completa de símbolos incluidos está en [`WinSymbol`](../api/winhx/controls/WinSymbol.html).

## TextBlock y TextBox

- [`TextBlock`](../api/winhx/controls/TextBlock.html): etiqueta de solo lectura (`label.text = "Listo"`).
- [`TextBox`](../api/winhx/controls/TextBox.html): campo de texto editable. Pasa `multiline = true` para cajas altas de varias líneas, y `readOnly = true` para logs copiables. Escucha cambios con `box.onChange = (txt) -> ...`.

## CheckBox y ToggleSwitch

Ambos tienen `.checked` (`Bool`) y `.onChange`:

```haxe
var check = new CheckBox("Recordar carpeta", true, on -> savePref(on));
var toggle = new ToggleSwitch("Modo oscuro", true, on -> setDark(on));
```

## ComboBox

[`ComboBox`](../api/winhx/controls/ComboBox.html) muestra un menú desplegable a partir de un arreglo de textos:

```haxe
var combo = new ComboBox(["Mica", "Acrylic", "Solid"], 0, (idx, value) -> {
  trace('Elegido #$idx: $value');
});
```

Llama a `combo.setItems(newList, 0)` después si quieres cambiar sus opciones.

## Slider y ProgressBar

- [`Slider`](../api/winhx/controls/Slider.html): `new Slider(min, max, initial, step, v -> ...)`
- [`ProgressBar`](../api/winhx/controls/ProgressBar.html): asigna `.value` entre `0.0` (vacío) y `1.0` (lleno).
