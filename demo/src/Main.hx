package;

import winhx.controls.*;
import winhx.layout.*;
import winhx.WinHx;

class Main
{
  public static function main():Void
  {
    WinHx.initWindow("WinHx Demo", 960, 640, true);

    var nav = new NavView();
    nav.addItem("controls", "Controls");
    nav.addItem("colors", "Color Picker");
    nav.addItem("dialogs", "Dialogs & Drop");
    nav.addItem("canvas", "Canvas");

    var pageControls = buildControlsPage();
    var pageColors = buildColorPickerPage();
    var pageDialogs = buildDialogsPage();
    var pageCanvas = buildCanvasPage();

    nav.onSelectionChanged = (tag:String) ->
    {
      switch (tag)
      {
        case "controls": nav.setContent(pageControls);
        case "colors": nav.setContent(pageColors);
        case "dialogs": nav.setContent(pageDialogs);
        case "canvas": nav.setContent(pageCanvas);
        default:
      }
    };

    WinHx.setRoot(nav);
    nav.selectTag("controls");
    WinHx.run();
  }

  static function makeCard(title:String):{card:Border, body:StackPanel}
  {
    var card = new Border();
    card.setBackground(0xCC222229);
    card.setBorder(0x2EFFFFFF, 1.0, 8.0);
    card.setPadding(16, 14, 16, 14);
    card.setMargin(0, 0, 0, 12);

    var body = new StackPanel(true, 10.0);
    var lbl = new TextBlock(title);
    lbl.setFont("Segoe UI", 18, true);
    lbl.setForeground(0xFFFFFFFF);
    body.add(lbl);

    card.setChild(body);
    return {card: card, body: body};
  }

  static function buildControlsPage():ScrollViewer
  {
    var sv = new ScrollViewer();
    var root = new StackPanel(true, 8.0);
    root.setMargin(24, 18, 24, 24);

    var header = new TextBlock("WinHx Controls Demo");
    header.setFont("Segoe UI", 26, true);
    root.add(header);

    var c1 = makeCard("Inputs & Actions");
    var input = new TextBox("", "Type something here...", false, false);
    var status = new TextBlock('${WinHx.isWindows11() ? "Windows 11" : "Windows 10"} (Build ${WinHx.getWindowsBuild()}) | Mica: ${WinHx.supportsMica() ? "Supported" : "Win10 Fallback"} | OS Theme: ${WinHx.isSystemDark() ? "Dark" : "Light"}');
    status.setForeground(0xFFB8B8C4);

    var progress = new ProgressBar();
    progress.value = 0.35;

    var progressPct:Int = 35;
    var opacityPct:Int = 100;
    var sliderLabel = new TextBlock("Progress Slider: 35% | Card Opacity: 100%");
    sliderLabel.setForeground(0xFFB8B8C4);

    var progressSlider = new Slider(0.0, 100.0, 35.0, 1.0, v ->
    {
      progress.value = v * 0.01;
      progressPct = Math.round(v);
      sliderLabel.text = 'Progress Slider: ${progressPct}% | Card Opacity: ${opacityPct}%';
      status.text = 'Slider: ${progressPct}%';
    });

    var opacitySlider = new Slider(25.0, 100.0, 100.0, 1.0, v ->
    {
      c1.card.setOpacity(v * 0.01);
      opacityPct = Math.round(v);
      sliderLabel.text = 'Progress Slider: ${progressPct}% | Card Opacity: ${opacityPct}%';
    });

    var toggle = new ToggleSwitch("Enable Accent Mode", true, on ->
    {
      status.text = 'Toggle is now: ${on ? "ON" : "OFF"}';
    });

    var check = new CheckBox("WinUI CheckBox Option", true, on ->
    {
      status.text = 'CheckBox: ${on ? "Checked" : "Unchecked"}';
    });

    var combo = new ComboBox(["Mica", "Acrylic", "Tabbed Mica", "Solid Dark"], WinHx.supportsMica() ? 0 : 1, (idx, val) ->
    {
      switch (idx)
      {
        case 0: WinHx.setBackdrop(Mica);
        case 1: WinHx.setBackdrop(Acrylic);
        case 2: WinHx.setBackdrop(TabbedMica);
        default: WinHx.setBackdrop(Solid);
      }
      var note:String = (!WinHx.supportsMica() && (idx == 0 || idx == 2)) ? " (Win10 Fallback -> Acrylic)" : "";
      status.text = 'Backdrop: $val$note';
    });

    var fontCombo = new ComboBox(["Segoe UI", "Consolas", "Georgia", "Impact", "Trebuchet MS"], 0, (_, val) ->
    {
      WinHx.setDefaultFont(val);
      status.text = 'Font: $val';
    });

    var row = new StackPanel(false, 8.0);
    row.add(new Button("Step Progress", () ->
    {
      var next:Float = progress.value + 0.15;
      if (next > 1.01) next = 0.0;
      progress.value = next;
      progressSlider.value = next * 100.0;
      status.text = 'Input: "${input.text}" | Progress: ${Math.round(next * 100)}%';
    }, Accent));
    row.add(new Button("Show Alert", () ->
    {
      WinHx.alert("WinHx Demo", 'Text: ${input.text}\nCombo: ${combo.selectedValue}');
    }, Standard));
    row.add(new Button("Danger Reset", () ->
    {
      input.text = "";
      progress.value = 0.0;
      progressSlider.value = 0.0;
      opacitySlider.value = 100.0;
      c1.card.setOpacity(1.0);
      toggle.checked = false;
      check.checked = false;
      status.text = "Reset!";
    }, Danger));

    c1.body.add(input);
    c1.body.add(toggle);
    c1.body.add(check);
    c1.body.add(combo);
    c1.body.add(fontCombo);
    c1.body.add(sliderLabel);
    c1.body.add(progressSlider);
    c1.body.add(opacitySlider);
    c1.body.add(progress);
    c1.body.add(row);
    c1.body.add(status);
    root.add(c1.card);

    sv.setContent(root);
    return sv;
  }

  static function buildDialogsPage():ScrollViewer
  {
    var sv = new ScrollViewer();
    var root = new StackPanel(true, 8.0);
    root.setMargin(24, 18, 24, 24);

    var header = new TextBlock("Native Dialogs, Clipboard & Drag-Drop");
    header.setFont("Segoe UI", 26, true);
    root.add(header);

    var c1 = makeCard("Pickers & File Drop");
    var logBox = new TextBox("Drop any file onto this window or click a picker below.", "", true, true);
    logBox.setHeight(200);
    logBox.setBackground(0xE614141A);

    var row = new StackPanel(false, 8.0);
    row.add(new Button("Open File", () ->
    {
      var p:String = WinHx.openFile("Pick a file", "All Files", "*.*");
      if (p != "") logBox.text += '\n[File] $p';
    }, Accent));
    row.add(new Button("Open Folder", () ->
    {
      var d:String = WinHx.openFolder("Pick a folder");
      if (d != "") logBox.text += '\n[Dir] $d';
    }, Standard));
    row.add(new Button("Save File", () ->
    {
      var s:String = WinHx.saveFile("Save as", "Text", "*.txt");
      if (s != "") logBox.text += '\n[Save] $s';
    }, Standard));
    row.add(new Button("Copy Log", () -> WinHx.setClipboard(logBox.text), Standard));

    WinHx.onDropFile = (p:String) ->
    {
      logBox.text += '\n[Dropped] $p';
    };

    c1.body.add(row);
    c1.body.add(logBox);
    root.add(c1.card);

    sv.setContent(root);
    return sv;
  }

  static function buildCanvasPage():ScrollViewer
  {
    var sv = new ScrollViewer();
    var root = new StackPanel(true, 8.0);
    root.setMargin(24, 18, 24, 24);

    var header = new TextBlock("XAML Canvas Demo");
    header.setFont("Segoe UI", 26, true);
    root.add(header);

    var c1 = makeCard("Vector Rectangles");
    var canvas = new Canvas(460, 260, 0xFF14141A);
    var colors:Array<Int> = [0xFFAF84D4, 0xFF00FFFF, 0xFF12FA05, 0xFFF9393F, WinHx.getAccentColor()];
    for (i in 0...colors.length)
    {
      canvas.addRect(30 + i * 82, 40 + i * 24, 64, 120, colors[i]);
    }
    c1.body.add(canvas);
    root.add(c1.card);

    sv.setContent(root);
    return sv;
  }

  static function buildColorPickerPage():ScrollViewer
  {
    var sv = new ScrollViewer();
    var root = new StackPanel(true, 8.0);
    root.setMargin(24, 18, 24, 24);

    var header = new TextBlock("Color Picker & Custom Buttons");
    header.setFont("Segoe UI", 26, true);
    root.add(header);

    var initial:Int = WinHx.getAccentColor();
    var chA:Int = (initial >>> 24) & 0xFF;
    var chR:Int = (initial >>> 16) & 0xFF;
    var chG:Int = (initial >>> 8) & 0xFF;
    var chB:Int = initial & 0xFF;

    var pickerCard = makeCard("RGB + Alpha Mixer");
    var previewRow = new StackPanel(false, 12.0);
    var swatch = new Border();
    swatch.setSize(110, 64);
    swatch.setBorder(0x44FFFFFF, 1.0, 8.0);

    var hexText = new TextBlock("");
    hexText.setFont("Consolas", 18, true);
    var rgbInfo = new TextBlock("");
    rgbInfo.setForeground(0xFFB8B8C4);
    var infoCol = new StackPanel(true, 4.0);
    infoCol.add(hexText);
    infoCol.add(rgbInfo);
    previewRow.add(swatch);
    previewRow.add(infoCol);

    var btnPrimary = new Button("Custom Primary", null, Accent);
    var btnSoft = new Button("Custom Tinted", null, Standard);
    var btnCopy = new Button("Copy Hex", null, Standard);

    var rLabel = new TextBlock("");
    var gLabel = new TextBlock("");
    var bLabel = new TextBlock("");
    var aLabel = new TextBlock("");
    rLabel.setForeground(0xFFFF8888);
    gLabel.setForeground(0xFF88FF9E);
    bLabel.setForeground(0xFF88C8FF);
    aLabel.setForeground(0xFFD0D0DC);

    var currentArgb = () -> ((chA & 0xFF) << 24) | ((chR & 0xFF) << 16) | ((chG & 0xFF) << 8) | (chB & 0xFF);
    var updateColorUi = () ->
    {
      var argb:Int = currentArgb();
      var softBg:Int = (0x55 << 24) | (argb & 0x00FFFFFF);
      var hexStr:String = '#${StringTools.hex(chA, 2)}${StringTools.hex(chR, 2)}${StringTools.hex(chG, 2)}${StringTools.hex(chB, 2)}';
      swatch.setBackground(argb);
      hexText.text = hexStr;
      rgbInfo.text = 'R: $chR  G: $chG  B: $chB  A: $chA';
      rLabel.text = 'Red: $chR';
      gLabel.text = 'Green: $chG';
      bLabel.text = 'Blue: $chB';
      aLabel.text = 'Alpha: $chA';
      btnPrimary.setColor(argb);
      btnSoft.setColor(softBg, 0xFFFFFFFF);
    };

    btnPrimary.onClick = () -> WinHx.alert("Custom Color", 'Selected ${hexText.text}');
    btnSoft.onClick = () -> WinHx.setClipboard(hexText.text);
    btnCopy.onClick = () -> WinHx.setClipboard(hexText.text);

    var sRed = new Slider(0.0, 255.0, chR, 1.0, v -> { chR = Math.round(v); updateColorUi(); });
    var sGreen = new Slider(0.0, 255.0, chG, 1.0, v -> { chG = Math.round(v); updateColorUi(); });
    var sBlue = new Slider(0.0, 255.0, chB, 1.0, v -> { chB = Math.round(v); updateColorUi(); });
    var sAlpha = new Slider(40.0, 255.0, chA, 1.0, v -> { chA = Math.round(v); updateColorUi(); });

    var applyArgb = (c:Int) ->
    {
      chA = (c >>> 24) & 0xFF;
      chR = (c >>> 16) & 0xFF;
      chG = (c >>> 8) & 0xFF;
      chB = c & 0xFF;
      sAlpha.value = chA;
      sRed.value = chR;
      sGreen.value = chG;
      sBlue.value = chB;
      updateColorUi();
    };

    var actionRow = new StackPanel(false, 8.0);
    actionRow.add(btnPrimary);
    actionRow.add(btnSoft);
    actionRow.add(btnCopy);
    actionRow.add(new Button("Windows Accent", () -> applyArgb(WinHx.getAccentColor()), Standard));

    pickerCard.body.add(previewRow);
    pickerCard.body.add(rLabel);
    pickerCard.body.add(sRed);
    pickerCard.body.add(gLabel);
    pickerCard.body.add(sGreen);
    pickerCard.body.add(bLabel);
    pickerCard.body.add(sBlue);
    pickerCard.body.add(aLabel);
    pickerCard.body.add(sAlpha);
    pickerCard.body.add(actionRow);
    root.add(pickerCard.card);

    var presetCard = makeCard("Custom Colored Button Presets");
    var presets:Array<{name:String, color:Int}> = [
      {name: "Crimson", color: 0xFFD13438},
      {name: "Amber", color: 0xFFF7B500},
      {name: "Emerald", color: 0xFF10893E},
      {name: "Teal", color: 0xFF00B7C3},
      {name: "Cobalt", color: 0xFF0078D4},
      {name: "Violet", color: 0xFF8E52F5},
      {name: "Magenta", color: 0xFFE3008C},
      {name: "Coral", color: 0xFFFF6B4A}
    ];
    var row1 = new StackPanel(false, 8.0);
    var row2 = new StackPanel(false, 8.0);
    for (i in 0...presets.length)
    {
      var p = presets[i];
      var b = new Button(p.name, () -> applyArgb(p.color));
      b.setColor(p.color);
      (i < 4 ? row1 : row2).add(b);
    }
    presetCard.body.add(row1);
    presetCard.body.add(row2);
    root.add(presetCard.card);

    updateColorUi();
    sv.setContent(root);
    return sv;
  }
}
