# Controls

All interactive widgets live in `winhx.controls.*`.

## Button and Icon

[`Button`](api/winhx/controls/Button.html) comes in three styles (`Standard`, `Accent`, `Danger`):

```haxe
var ok = new Button("Apply", () -> applyChanges(), Accent);
var reset = new Button("Reset", () -> resetAll(), Danger);
```

Give any button custom colors with `.setColor(bgArgb, ?fgArgb)`. Hover and pressed colors are generated automatically, and if you leave `fgArgb` out, WinHx picks readable dark or white text for you.

To put an [`Icon`](api/winhx/controls/Icon.html) inside a button, build a horizontal `StackPanel` and pass it to `setContent()`:

```haxe
var row = new StackPanel(false, 6.0);
row.add(new Icon(WinSymbol.Save, 14)).add(new TextBlock("Save"));

var btn = new Button("", onSave, Accent);
btn.setContent(row);
```

You can browse all built-in glyph constants on [`WinSymbol`](api/winhx/controls/WinSymbol.html).

## TextBlock and TextBox

- [`TextBlock`](api/winhx/controls/TextBlock.html): read-only label (`label.text = "Done"`).
- [`TextBox`](api/winhx/controls/TextBox.html): editable text field. Pass `multiline = true` for a tall wrapping box, and `readOnly = true` for copyable log output. Listen for edits with `box.onChange = (txt) -> ...`.

## CheckBox and ToggleSwitch

Both expose `.checked` (`Bool`) and `.onChange`:

```haxe
var check = new CheckBox("Remember folder", true, on -> savePref(on));
var toggle = new ToggleSwitch("Dark mode", true, on -> setDark(on));
```

## ComboBox

[`ComboBox`](api/winhx/controls/ComboBox.html) lets the user pick from an array of strings:

```haxe
var combo = new ComboBox(["Mica", "Acrylic", "Solid"], 0, (idx, value) -> {
  trace('Picked #$idx: $value');
});
```

Call `combo.setItems(newList, 0)` later to swap options cleanly.

## Slider and ProgressBar

- [`Slider`](api/winhx/controls/Slider.html): `new Slider(min, max, initial, step, v -> ...)`
- [`ProgressBar`](api/winhx/controls/ProgressBar.html): set `.value` from `0.0` (empty) to `1.0` (full).
