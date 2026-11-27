package;

import winhx.WinHx;
import winhx.controls.*;
import winhx.core.Widget;
import winhx.layout.*;

class Main
{
  public static function main():Void
  {
    WinHx.initWindow("WinHx Demo", 980, 660, true, true, true);
    WinHx.setWindowLimits(680, 480, 0, 0);

    var nav = new NavView();
    nav.addItem("controls", "Controls", WinSymbol.Settings);
    nav.addItem("icons", "Icons & Window", WinSymbol.FavoriteStarFill);
    nav.addItem("colors", "Color Picker", WinSymbol.Color);
    nav.addItem("dialogs", "Dialogs & Drop", WinSymbol.Folder);
    nav.addItem("canvas", "Canvas", WinSymbol.Pictures);

    var pageControls = buildControlsPage();
    var pageIcons = buildIconsWindowPage();
    var pageColors = buildColorPickerPage();
    var pageDialogs = buildDialogsPage();
    var pageCanvas = buildCanvasPage();

    nav.onSelectionChanged = (tag:String) ->
    {
      switch (tag)
      {
        case "controls": nav.setContent(pageControls);
        case "icons": nav.setContent(pageIcons);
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

  static function makePage(title:String):{sv:ScrollViewer, root:StackPanel}
  {
    var sv = new ScrollViewer();
    var root = new StackPanel(true, 10.0);
    root.setMargin(24, 18, 24, 24);

    var header = new TextBlock(title);
    header.setFont("Segoe UI", 26, true);
    root.add(header);

    sv.setContent(root);
    return {sv: sv, root: root};
  }

  static function makeCard(title:String):{card:Border, body:StackPanel}
  {
    var card = new Border();
    card.setBackground(0xCC222229);
    card.setBorder(0x2EFFFFFF, 1.0, 8.0);
    card.setPadding(16, 14, 16, 14);
    card.setMargin(0, 0, 0, 10);

    var body = new StackPanel(true, 10.0);
    var lbl = new TextBlock(title);
    lbl.setFont("Segoe UI", 17, true);
    lbl.setForeground(0xFFFFFFFF);
    body.add(lbl);

    card.setChild(body);
    return {card: card, body: body};
  }

  static function makeIconButton(sym:WinSymbol, label:String, ?onClick:Void->Void, kind:ButtonKind = Standard):Button
  {
    var btn = new Button("", onClick, kind);
    var content = new StackPanel(false, 6.0);
    content.add(new Icon(sym, 14)).add(new TextBlock(label));
    return btn.setContent(content);
  }

  static function buildControlsPage():ScrollViewer
  {
    var page = makePage("WinHx Controls");

    var c1 = makeCard("Inputs, Sliders & Backdrop");
    var input = new TextBox("", "Type something here...", false, false);
    var sysInfo = '${WinHx.isWindows11() ? "Windows 11" : "Windows 10"} (Build ${WinHx.getWindowsBuild()}) | Mica: ${WinHx.supportsMica() ? "Supported" : "Acrylic Fallback"}';
    var status = new TextBlock(sysInfo);
    status.setForeground(0xFFB8B8C4);

    var progress = new ProgressBar();
    progress.value = 0.35;

    var progressPct:Int = 35;
    var opacityPct:Int = 100;
    var sliderLabel = new TextBlock("Progress: 35% | Card Opacity: 100%");
    sliderLabel.setForeground(0xFFB8B8C4);

    var progressSlider = new Slider(0.0, 100.0, 35.0, 1.0, v ->
    {
      progress.value = v * 0.01;
      progressPct = Math.round(v);
      sliderLabel.text = 'Progress: ${progressPct}% | Card Opacity: ${opacityPct}%';
    });

    var opacitySlider = new Slider(25.0, 100.0, 100.0, 1.0, v ->
    {
      c1.card.setOpacity(v * 0.01);
      opacityPct = Math.round(v);
      sliderLabel.text = 'Progress: ${progressPct}% | Card Opacity: ${opacityPct}%';
    });

    var toggle = new ToggleSwitch("Enable Accent Mode", true, on -> status.text = 'Toggle: ${on ? "ON" : "OFF"}');
    var check = new CheckBox("WinUI CheckBox Option", true, on -> status.text = 'CheckBox: ${on ? "Checked" : "Unchecked"}');

    var combo = new ComboBox(["Mica", "Acrylic", "Tabbed Mica", "Solid Dark"], WinHx.supportsMica() ? 0 : 1, (idx, val) ->
    {
      switch (idx)
      {
        case 0: WinHx.setBackdrop(Mica);
        case 1: WinHx.setBackdrop(Acrylic);
        case 2: WinHx.setBackdrop(TabbedMica);
        default: WinHx.setBackdrop(Solid);
      }
      status.text = 'Backdrop: $val';
    });

    var fontCombo = new ComboBox(["Segoe UI", "Consolas", "Georgia", "Trebuchet MS"], 0, (_, val) ->
    {
      WinHx.setDefaultFont(val);
      status.text = 'Font: $val';
    });

    var row = new StackPanel(false, 8.0);
    row.add(makeIconButton(WinSymbol.PlaySolid, "Step Progress", () ->
    {
      var next:Float = progress.value + 0.15;
      if (next > 1.01) next = 0.0;
      progress.value = next;
      progressSlider.value = next * 100.0;
      status.text = 'Input: "${input.text}" | Progress: ${Math.round(next * 100)}%';
    }, Accent));
    row.add(makeIconButton(WinSymbol.Info, "Show Alert", () ->
    {
      WinHx.alert("WinHx Demo", 'Text: ${input.text}\nBackdrop: ${combo.selectedValue}');
    }));
    row.add(makeIconButton(WinSymbol.Refresh, "Reset", () ->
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

    c1.body.add(input).add(toggle).add(check).add(combo).add(fontCombo)
      .add(sliderLabel).add(progressSlider).add(opacitySlider).add(progress)
      .add(row).add(status);
    page.root.add(c1.card);
    return page.sv;
  }

  static function buildDialogsPage():ScrollViewer
  {
    var page = makePage("Native Dialogs, Clipboard & Drop");
    var c1 = makeCard("Pickers & File Drop");

    var logBox = new TextBox("Drop any file onto this window or click a picker below.", "", true, true);
    logBox.setHeight(220);
    logBox.setBackground(0xE614141A);

    var row = new StackPanel(false, 8.0);
    row.add(makeIconButton(WinSymbol.OpenFile, "Open File", () ->
    {
      var p:String = WinHx.openFile("Pick a file", "All Files", "*.*");
      if (p != "") logBox.text += '\n[File] $p';
    }, Accent));
    row.add(makeIconButton(WinSymbol.Folder, "Open Folder", () ->
    {
      var d:String = WinHx.openFolder("Pick a folder");
      if (d != "") logBox.text += '\n[Dir] $d';
    }));
    row.add(makeIconButton(WinSymbol.Save, "Save File", () ->
    {
      var s:String = WinHx.saveFile("Save as", "Text", "*.txt");
      if (s != "") logBox.text += '\n[Save] $s';
    }));
    row.add(makeIconButton(WinSymbol.Copy, "Copy Log", () -> WinHx.setClipboard(logBox.text)));

    WinHx.onDropFile = (p:String) -> logBox.text += '\n[Dropped] $p';

    c1.body.add(row).add(logBox);
    page.root.add(c1.card);
    return page.sv;
  }

  static function buildCanvasPage():ScrollViewer
  {
    var page = makePage("XAML Canvas & Grid");

    var c1 = makeCard("Vector Rectangles");
    var canvas = new Canvas(460, 220, 0xFF14141A);
    var colors:Array<Int> = [0xFFAF84D4, 0xFF00FFFF, 0xFF12FA05, 0xFFF9393F, WinHx.getAccentColor()];
    for (i in 0...colors.length)
    {
      canvas.addRect(30 + i * 82, 32 + i * 18, 64, 110, colors[i]);
    }
    c1.body.add(canvas);
    page.root.add(c1.card);
    return page.sv;
  }

  static function buildColorPickerPage():ScrollViewer
  {
    var page = makePage("Color Picker & Custom Buttons");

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
    infoCol.add(hexText).add(rgbInfo);
    previewRow.add(swatch).add(infoCol);

    var btnPrimary = new Button("Custom Primary", null, Accent);
    var btnSoft = new Button("Custom Tinted");
    var btnCopy = makeIconButton(WinSymbol.Copy, "Copy Hex");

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
      var hexStr:String = '#${StringTools.hex(argb, 8)}';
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
    actionRow.add(btnPrimary).add(btnSoft).add(btnCopy)
      .add(makeIconButton(WinSymbol.Color, "Windows Accent", () -> applyArgb(WinHx.getAccentColor())));

    pickerCard.body.add(previewRow).add(rLabel).add(sRed).add(gLabel).add(sGreen)
      .add(bLabel).add(sBlue).add(aLabel).add(sAlpha).add(actionRow);
    page.root.add(pickerCard.card);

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
    presetCard.body.add(row1).add(row2);
    page.root.add(presetCard.card);

    updateColorUi();
    return page.sv;
  }

  static function buildIconsWindowPage():ScrollViewer
  {
    var page = makePage("Windows Icons & Window Controls");

    var iconsCard = makeCard("Fluent / MDL2 Icons (WinSymbol)");
    var selectedIcon = new Icon(WinSymbol.PlaySolid, 24);
    var selectedLabel = new TextBlock("Selected: PlaySolid");
    selectedLabel.setForeground(0xFFB8B8C4);
    selectedLabel.setAlignment(Left, Center);

    var previewRow = new StackPanel(false, 10.0);
    previewRow.add(selectedIcon).add(selectedLabel);
    iconsCard.body.add(previewRow);

    var samples:Array<{name:String, sym:WinSymbol}> = [
      {name: "PlaySolid", sym: WinSymbol.PlaySolid},
      {name: "Pause", sym: WinSymbol.Pause},
      {name: "Stop", sym: WinSymbol.Stop},
      {name: "Folder", sym: WinSymbol.Folder},
      {name: "Save", sym: WinSymbol.Save},
      {name: "Settings", sym: WinSymbol.Settings},
      {name: "Search", sym: WinSymbol.Search},
      {name: "Star", sym: WinSymbol.FavoriteStarFill},
      {name: "Heart", sym: WinSymbol.HeartFill},
      {name: "Home", sym: WinSymbol.Home},
      {name: "Refresh", sym: WinSymbol.Refresh},
      {name: "Delete", sym: WinSymbol.Delete}
    ];

    var row1 = new StackPanel(false, 8.0);
    var row2 = new StackPanel(false, 8.0);
    for (i in 0...samples.length)
    {
      var s = samples[i];
      var btn = makeIconButton(s.sym, s.name, () ->
      {
        selectedIcon.glyph = s.sym;
        selectedLabel.text = 'Selected: ${s.name}';
      });
      (i < 6 ? row1 : row2).add(btn);
    }
    iconsCard.body.add(row1).add(row2);
    page.root.add(iconsCard.card);

    var winCard = makeCard("Window Flags & Resolution Limits");
    var winStatus = new TextBlock("Resizable: ON | Maximizable: ON | Limits: 680x480 .. None");
    winStatus.setForeground(0xFFB8B8C4);

    var isResizable = true;
    var isMaximizable = true;
    var limitsText = "680x480 .. None";
    var updateWinStatus = () -> winStatus.text = 'Resizable: ${isResizable ? "ON" : "OFF"} | Maximizable: ${isMaximizable ? "ON" : "OFF"} | Limits: $limitsText';

    var resToggle = new ToggleSwitch("Resizable Window", true, on ->
    {
      isResizable = on;
      WinHx.setResizable(on);
      updateWinStatus();
    });
    var maxToggle = new ToggleSwitch("Maximizable Window", true, on ->
    {
      isMaximizable = on;
      WinHx.setMaximizable(on);
      updateWinStatus();
    });

    var limitRow = new StackPanel(false, 8.0);
    limitRow.add(makeIconButton(WinSymbol.Lock, "Lock 720x480 .. 1200x800", () ->
    {
      WinHx.setWindowLimits(720, 480, 1200, 800);
      limitsText = "720x480 .. 1200x800";
      updateWinStatus();
    }, Accent));
    limitRow.add(makeIconButton(WinSymbol.Unlock, "Clear Limits", () ->
    {
      WinHx.setWindowLimits(0, 0, 0, 0);
      limitsText = "None";
      updateWinStatus();
    }));

    winCard.body.add(resToggle).add(maxToggle).add(limitRow).add(winStatus);
    page.root.add(winCard.card);
    return page.sv;
  }
}
