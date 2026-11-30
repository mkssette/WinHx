# Layouts

WinHx tiene cuatro contenedores dentro de `winhx.layout.*`.

## StackPanel

[`StackPanel`](../api/winhx/layout/StackPanel.html) apila widgets en línea — de arriba hacia abajo (`true`) o de izquierda a derecha (`false`) — con una separación pareja entre ellos:

```haxe
var row = new StackPanel(false, 8.0);
row.add(new Button("Guardar", onSave, Accent))
   .add(new Button("Cancelar", onCancel));
```

Llama a `row.clear()` cuando necesites vaciarlo para volver a llenarlo.

## Border (tarjetas y cajas)

[`Border`](../api/winhx/layout/Border.html) envuelve **un solo** widget y permite agregar relleno interno, esquinas redondeadas, línea de borde y color de fondo. Para armar una tarjeta estilo Fluent, mete un `StackPanel` vertical dentro de un `Border`:

```haxe
var body = new StackPanel(true, 10.0);
body.add(new TextBlock("General").setFont("Segoe UI", 17, true));

var card = new Border();
card.setBackground(0xCC222229);
card.setBorder(0x2EFFFFFF, 1.0, 8.0);
card.setPadding(16, 14, 16, 14);
card.setChild(body);
```

## Grid

[`Grid`](../api/winhx/layout/Grid.html) acomoda elementos en filas y columnas. Primero defines tus filas y columnas, le indicas a cada hijo su celda con `setGridCell(row, col, rowSpan, colSpan)` y después los agregas:

```haxe
var grid = new Grid();
grid.addColumn(200, false) // columna fija de 200px
    .addColumn(1, true);   // ocupa todo el ancho sobrante
grid.addRow(48, false)
    .addRow(1, true);

sidebar.setGridCell(0, 0, 2, 1); // abarca ambas filas
header.setGridCell(0, 1);
content.setGridCell(1, 1);

grid.add(sidebar).add(header).add(content);
```

Pasa `0, false` en `addColumn` o `addRow` para que esa fila o columna se ajuste al tamaño de sus hijos.

## ScrollViewer

[`ScrollViewer`](../api/winhx/layout/ScrollViewer.html) envuelve un widget alto (normalmente un `StackPanel` vertical) y muestra barra de desplazamiento vertical cuando hace falta:

```haxe
var page = new ScrollViewer();
var content = new StackPanel(true, 10.0);
content.setMargin(24, 8, 24, 24);
page.setContent(content);
```
