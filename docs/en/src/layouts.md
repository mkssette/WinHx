# Layouts

WinHx has four layout containers in `winhx.layout.*`.

## StackPanel

[`StackPanel`](api/winhx/layout/StackPanel.html) stacks children in a line — top-to-bottom (`true`) or left-to-right (`false`) — with a uniform gap between them:

```haxe
var row = new StackPanel(false, 8.0);
row.add(new Button("Save", onSave, Accent))
   .add(new Button("Cancel", onCancel));
```

Call `row.clear()` to remove all children when rebuilding a list.

## Border (cards and boxes)

[`Border`](api/winhx/layout/Border.html) holds **one** child widget and lets you add padding, rounded corners, a border line, and a background color. To make a Fluent card, put a vertical `StackPanel` inside a `Border`:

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

[`Grid`](api/winhx/layout/Grid.html) arranges children in rows and columns. Define your tracks first, tell each widget which cell it belongs to with `setGridCell(row, col, rowSpan, colSpan)`, then add them:

```haxe
var grid = new Grid();
grid.addColumn(200, false) // fixed 200px left column
    .addColumn(1, true);   // fills all leftover width
grid.addRow(48, false)
    .addRow(1, true);

sidebar.setGridCell(0, 0, 2, 1); // spans both rows
header.setGridCell(0, 1);
content.setGridCell(1, 1);

grid.add(sidebar).add(header).add(content);
```

Pass `0, false` to `addColumn` or `addRow` to auto-fit that track to its content.

## ScrollViewer

[`ScrollViewer`](api/winhx/layout/ScrollViewer.html) wraps one tall child (usually a vertical `StackPanel`) and adds a vertical scrollbar automatically when needed:

```haxe
var page = new ScrollViewer();
var content = new StackPanel(true, 10.0);
content.setMargin(24, 8, 24, 24);
page.setContent(content);
```
