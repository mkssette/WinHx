package;

import winhx.WinHx;
import winhx.controls.*;
import winhx.core.NavPage;
import winhx.core.Widget;
import winhx.layout.*;

class Main
{
  static var nav:NavView;

  public static function main():Void
  {
    WinHx.initWindow("WinHx Demo", 1040, 720, true, true, true, Modern);
    WinHx.setWindowLimits(720, 520, 0, 0);

    nav = new NavView();
    nav.addItem("controls", "Controls", WinSymbol.Settings);
    nav.addItem("subpages", "Subpages", WinSymbol.OpenInNewWindow);
    nav.addItem("icons", "Icons & Window", WinSymbol.FavoriteStarFill);
    nav.addItem("colors", "Color Picker", WinSymbol.Color);
    nav.addItem("dialogs", "Dialogs & Media", WinSymbol.Folder);
    nav.addItem("canvas", "Canvas & Grid", WinSymbol.Pictures);

    var pageControls = buildControlsPage();
    var pageSubpages = buildSubpagesRoot();
    var pageIcons = buildIconsWindowPage();
    var pageColors = buildColorPickerPage();
    var pageDialogs = buildDialogsPage();
    var pageCanvas = buildCanvasPage();

    nav.onSelectionChanged = (tag:String) ->
    {
      switch (tag)
      {
        case "controls":
          nav.setRootPage("WinHx Controls", pageControls, "Inputs, toggles, backdrops, sliders and default font", tag);
        case "subpages":
          nav.setRootPage("Subpages & Breadcrumbs", pageSubpages, "Navigation stack, transitions, Back button and BreadcrumbBar", tag);
        case "icons":
          nav.setRootPage("Icons & Window", pageIcons, "WinSymbol Fluent icons, resize flags and window limits", tag);
        case "colors":
          nav.setRootPage("Color Picker", pageColors, "RGBA mixer and custom button tinting", tag);
        case "dialogs":
          nav.setRootPage("Dialogs & Media", pageDialogs, "Native file pickers, clipboard, drag-and-drop and background image", tag);
        case "canvas":
          nav.setRootPage("Canvas & Grid", pageCanvas, "Vector rectangles on Canvas and responsive Grid cells", tag);
        default:
      }
    };

    WinHx.setRoot(nav);
    nav.selectTag("controls");
    WinHx.run();
  }

  static function makePage():{sv:ScrollViewer, root:StackPanel}
  {
    var sv = new ScrollViewer();
    var root = new StackPanel(true, 10.0);
    root.setMargin(24, 8, 24, 24);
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

  static function accentInkColor(argb:Int):Int
  {
    var r:Int = (argb >>> 16) & 0xFF;
    var g:Int = (argb >>> 8) & 0xFF;
    var b:Int = argb & 0xFF;
    var lum:Float = 0.299 * r + 0.587 * g + 0.114 * b;
    return lum > 145.0 ? 0xFF0A131A : 0xFFFFFFFF;
  }

  static function makeIconButton(sym:WinSymbol, label:String, ?onClick:Void->Void, kind:ButtonKind = Standard):Button
  {
    var btn = new Button("", onClick, kind);
    var content = new StackPanel(false, 6.0);
    var icon = new Icon(sym, 14);
    icon.setAlignment(Left, Center);
    var text = new TextBlock(label);
    text.setAlignment(Left, Center);
    if (kind == Accent)
    {
      text.setForeground(accentInkColor(WinHx.getAccentColor(2)));
    }
    content.add(icon).add(text);
    return btn.setContent(content);
  }

  static function buildControlsPage():ScrollViewer
  {
    var page = makePage();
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

  static function buildSubpagesRoot():ScrollViewer
  {
    var page = makePage();
    var c1 = makeCard("Subpage Navigation & Transitions");

    var transitionMode:NavTransition = NavTransition.DrillIn;
    var eventLog = new TextBox("Navigate into subpages or click Breadcrumb items above.", "", true, true);
    eventLog.setHeight(150);
    eventLog.setBackground(0xE614141A);

    var appendLog = (msg:String) ->
    {
      eventLog.text += '\n$msg';
    };

    nav.onNavigated = (p:NavPage) ->
    {
      appendLog('[onNavigated] "${p.title}" (depth=${nav.depth}, canGoBack=${nav.canGoBack})');
    };

    var transCombo = new ComboBox(["DrillIn (Slide Right)", "Entrance (Slide Up)", "None (Instant)"], 0, (idx, _) ->
    {
      transitionMode = switch (idx)
      {
        case 0: NavTransition.DrillIn;
        case 1: NavTransition.Entrance;
        default: NavTransition.None;
      };
    });

    var backVisCombo = new ComboBox(["Back Button: Auto", "Back Button: Visible", "Back Button: Collapsed"], 0, (idx, _) ->
    {
      nav.backButtonMode = switch (idx)
      {
        case 0: NavBackVisibility.Auto;
        case 1: NavBackVisibility.Visible;
        default: NavBackVisibility.Collapsed;
      };
      nav.setBackButton(nav.backButtonMode, nav.canGoBack);
    });

    var breadcrumbToggle = new ToggleSwitch("Auto BreadcrumbBar Header", true, on ->
    {
      nav.autoBreadcrumb = on;
    });

    function pushLevel(level:Int):Void
    {
      var sub = makePage();
      var card = makeCard('Nested Subpage Level $level');
      var desc = new TextBlock('This is subpage level $level. Click any parent segment in the BreadcrumbBar or the top-left Back button.');
      desc.setForeground(0xFFB8B8C4);

      var actions = new StackPanel(false, 8.0);
      actions.add(makeIconButton(WinSymbol.Forward, 'Push Level ${level + 1}', () -> pushLevel(level + 1), Accent));
      actions.add(makeIconButton(WinSymbol.Back, "Go Back", () -> nav.goBack()));
      actions.add(makeIconButton(WinSymbol.Home, "Pop to Root", () -> nav.popToRoot(), Danger));

      card.body.add(desc).add(actions);
      sub.root.add(card.card);

      nav.pushSubpage(
        'Level $level',
        sub.sv,
        'Nested route depth $level (${transitionMode == NavTransition.DrillIn ? "DrillIn" : transitionMode == NavTransition.Entrance ? "Entrance" : "None"})',
        'level_$level',
        transitionMode,
        () -> appendLog('[onEnter] Level $level'),
        () -> appendLog('[onLeave] Level $level')
      );
    }

    var btnRow = new StackPanel(false, 8.0);
    btnRow.add(makeIconButton(WinSymbol.Forward, "Open Level 2 Subpage", () -> pushLevel(2), Accent));
    btnRow.add(makeIconButton(WinSymbol.Clear, "Clear Log", () -> eventLog.text = "Log cleared."));

    c1.body.add(transCombo).add(backVisCombo).add(breadcrumbToggle).add(btnRow);
    page.root.add(c1.card);

    var c2 = makeCard("Lifecycle & Navigation Events");
    c2.body.add(eventLog);
    page.root.add(c2.card);
    return page.sv;
  }

  static function buildDialogsPage():ScrollViewer
  {
    var page = makePage();

    var c1 = makeCard("Pickers & File Drop");
    var logBox = new TextBox("Drop any file onto this window or click a picker below.", "", true, true);
    logBox.setHeight(170);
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

    var c2 = makeCard("Card Background Image (setBackgroundImage)");
    var previewCard = new Border();
    previewCard.setBackground(0xFF14141A);
    previewCard.setBorder(0x38FFFFFF, 1.0, 8.0);
    previewCard.setHeight(150);
    previewCard.setPadding(16, 16, 16, 16);

    var previewLabel = new TextBlock("Pick a PNG/JPG image to preview ImageBrush background scaling.");
    previewLabel.setForeground(0xFFFFFFFF);
    previewLabel.setAlignment(Center, Center);
    previewCard.setChild(previewLabel);

    var currentImage:String = "";
    var imageOpacity:Float = 0.65;
    var opacityLbl = new TextBlock("Image Opacity: 65%");
    opacityLbl.setForeground(0xFFB8B8C4);

    var opacitySlider = new Slider(10.0, 100.0, 65.0, 1.0, v ->
    {
      imageOpacity = v * 0.01;
      opacityLbl.text = 'Image Opacity: ${Math.round(v)}%';
      if (currentImage != "") previewCard.setBackgroundImage(currentImage, imageOpacity);
    });

    var bgRow = new StackPanel(false, 8.0);
    bgRow.add(makeIconButton(WinSymbol.Photo, "Choose Image", () ->
    {
      var img:String = WinHx.openFile("Pick Background Image", "Images", "*.png;*.jpg;*.jpeg;*.bmp");
      if (img == "") return;
      currentImage = img;
      previewCard.setBackgroundImage(currentImage, imageOpacity);
      previewLabel.text = img;
    }, Accent));
    bgRow.add(makeIconButton(WinSymbol.Clear, "Clear Image", () ->
    {
      currentImage = "";
      previewCard.setBackground(0xFF14141A);
      previewLabel.text = "Pick a PNG/JPG image to preview ImageBrush background scaling.";
    }));

    c2.body.add(bgRow).add(opacityLbl).add(opacitySlider).add(previewCard);
    page.root.add(c2.card);
    return page.sv;
  }

  static function buildCanvasPage():ScrollViewer
  {
    var page = makePage();

    var c1 = makeCard("Vector Canvas");
    var canvas = new Canvas(480, 190, 0xFF14141A);
    var drawBars = (offset:Int) ->
    {
      canvas.clear();
      var colors:Array<Int> = [0xFFAF84D4, 0xFF00FFFF, 0xFF12FA05, 0xFFF9393F, WinHx.getAccentColor()];
      for (i in 0...colors.length)
      {
        var yShift:Int = ((i + offset) % 4) * 16;
        canvas.addRect(28 + i * 86, 24 + yShift, 64, 110, colors[i]);
      }
    };
    drawBars(0);

    var stepOffset:Int = 0;
    var canvasRow = new StackPanel(false, 8.0);
    canvasRow.add(makeIconButton(WinSymbol.Refresh, "Shuffle Bars", () ->
    {
      stepOffset++;
      drawBars(stepOffset);
    }, Accent));
    canvasRow.add(makeIconButton(WinSymbol.Clear, "Clear Canvas", () -> canvas.clear()));

    c1.body.add(canvas).add(canvasRow);
    page.root.add(c1.card);

    var c2 = makeCard("Responsive Grid Layout (RowSpan & ColSpan)");
    var grid = new Grid();
    grid.addColumn(1, true).addColumn(1, true).addColumn(1, true);
    grid.addRow(48, false).addRow(48, false);

    function makeTile(label:String, bg:Int):Border
    {
      var b = new Border();
      b.setBackground(bg);
      b.setBorder(0x33FFFFFF, 1.0, 6.0);
      b.setMarginAll(3);
      var tb = new TextBlock(label);
      tb.setAlignment(Center, Center);
      b.setChild(tb);
      return b;
    }

    var tSidebar = makeTile("RowSpan 2", 0x554080FF).setGridCell(0, 0, 2, 1);
    var tHeader = makeTile("ColSpan 2", 0x5522AA66).setGridCell(0, 1, 1, 2);
    var tCellA = makeTile("(1, 1)", 0x55AA4488).setGridCell(1, 1);
    var tCellB = makeTile("(1, 2)", 0x55DD8822).setGridCell(1, 2);

    grid.add(tSidebar).add(tHeader).add(tCellA).add(tCellB);
    c2.body.add(grid);
    page.root.add(c2.card);

    return page.sv;
  }

  static function buildColorPickerPage():ScrollViewer
  {
    var page = makePage();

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
    var page = makePage();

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
    var winStatus = new TextBlock("Resizable: ON | Maximizable: ON | Limits: 720x520 .. None");
    winStatus.setForeground(0xFFB8B8C4);

    var isResizable = true;
    var isMaximizable = true;
    var limitsText = "720x520 .. None";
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
    var titleBarCombo = new ComboBox(["TitleBar: Modern (Integrated)", "TitleBar: Classic (Win32)"], 0, (idx, _) ->
    {
      WinHx.setTitleBar(idx == 0 ? Modern : Classic);
    });

    var limitRow = new StackPanel(false, 8.0);
    limitRow.add(makeIconButton(WinSymbol.Lock, "Lock 720x480 .. 1200x800", () ->
    {
      WinHx.setWindowLimits(720, 480, 1200, 800);
      limitsText = "720x480 .. 1200x800";
      updateWinStatus();
    }, Accent));
    limitRow.add(makeIconButton(WinSymbol.Pin, "Fixed 1040x720", () ->
    {
      WinHx.setFixedSize(1040, 720);
      isResizable = false;
      isMaximizable = false;
      resToggle.checked = false;
      maxToggle.checked = false;
      limitsText = "Fixed 1040x720";
      updateWinStatus();
    }));
    limitRow.add(makeIconButton(WinSymbol.Unlock, "Restore Defaults", () ->
    {
      WinHx.setWindowLimits(720, 520, 0, 0);
      WinHx.setResizable(true);
      WinHx.setMaximizable(true);
      isResizable = true;
      isMaximizable = true;
      resToggle.checked = true;
      maxToggle.checked = true;
      limitsText = "720x520 .. None";
      updateWinStatus();
    }));

    winCard.body.add(resToggle).add(maxToggle).add(titleBarCombo).add(limitRow).add(winStatus);
    page.root.add(winCard.card);
    return page.sv;
  }
}
