package;

import winhx.WinHx;
import winhx.controls.*;
import winhx.core.NavPage;
import winhx.core.Widget;
import winhx.layout.*;

class Main
{
  static var nav:NavView;
  static var pageControls:ScrollViewer;
  static var pageSubpages:ScrollViewer;
  static var pageIcons:ScrollViewer;
  static var pageColors:ScrollViewer;
  static var pageDialogs:ScrollViewer;
  static var pageCanvas:ScrollViewer;
  static var currentTag:String = "controls";
  static var backdropIdx:Int = 0;

  static function showPage(tag:String):Void
  {
    currentTag = tag;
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
  }

  static function buildPages(selectTag:String = "controls"):Void
  {
    pageControls = buildControlsPage();
    pageSubpages = buildSubpagesRoot();
    pageIcons = buildIconsWindowPage();
    pageColors = buildColorPickerPage();
    pageDialogs = buildDialogsPage();
    pageCanvas = buildCanvasPage();
    nav.selectTag(selectTag);
    showPage(selectTag);
  }

  public static function main():Void
  {
    WinHx.initWindow("WinHx Demo", 1040, 720, true, true, true, Modern);
    WinHx.setWindowLimits(720, 520, 0, 0);
    backdropIdx = WinHx.supportsMica() ? 0 : 1;

    nav = new NavView();
    nav.addItem("controls", "Controls", WinSymbol.Settings);
    nav.addItem("subpages", "Subpages", WinSymbol.OpenInNewWindow);
    nav.addItem("icons", "Icons & Window", WinSymbol.FavoriteStarFill);
    nav.addItem("colors", "Color Picker", WinSymbol.Color);
    nav.addItem("dialogs", "Dialogs & Media", WinSymbol.Folder);
    nav.addItem("canvas", "Canvas & Grid", WinSymbol.Pictures);

    nav.onSelectionChanged = (tag:String) -> showPage(tag);

    WinHx.setRoot(nav);
    buildPages("controls");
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
    var dark = WinHx.isSystemDark();
    var card = new Border();
    card.setBackground(dark ? 0xCC222229 : 0xB3FFFFFF);
    card.setBorder(dark ? 0x2EFFFFFF : 0x14000000, 1.0, 8.0);
    card.setPadding(16, 14, 16, 14);
    card.setMargin(0, 0, 0, 10);

    var body = new StackPanel(true, 10.0);
    var lbl = new TextBlock(title);
    lbl.setFont("Segoe UI", 17, true);
    lbl.setForeground(dark ? 0xFFFFFFFF : 0xE4000000);
    body.add(lbl);

    card.setChild(body);
    return {card: card, body: body};
  }

  static function mutedColor():Int
  {
    return WinHx.isSystemDark() ? 0xFFB8B8C4 : 0x9E000000;
  }

  static function surfaceColor():Int
  {
    return WinHx.isSystemDark() ? 0xFF14141A : 0xFFF3F3F6;
  }

  static function makeLogBox(initialText:String, height:Float):TextBox
  {
    var box = new TextBox(initialText, "", true, true);
    box.setHeight(height);
    box.setFont("Cascadia Mono, Consolas, Courier New", 12.5, false);
    box.setBackground(surfaceColor());
    return box;
  }

  static function buildControlsPage():ScrollViewer
  {
    var page = makePage();
    var c1 = makeCard("Inputs, Sliders & Backdrop");

    var input = new TextBox("", "Type something here...", false, false);
    var sysInfo = '${WinHx.isWindows11() ? "Windows 11" : "Windows 10"} (Build ${WinHx.getWindowsBuild()}) | Mica: ${WinHx.supportsMica() ? "Supported" : "Acrylic Fallback"}';
    var status = new TextBlock(sysInfo);
    status.setForeground(mutedColor());

    var progress = new ProgressBar();
    progress.value = 0.35;

    var progressPct:Int = 35;
    var opacityPct:Int = 100;
    var sliderLabel = new TextBlock("Progress: 35% | Card Opacity: 100%");
    sliderLabel.setForeground(mutedColor());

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

    var combo = new ComboBox(["Mica", "Acrylic", "Tabbed Mica", "Solid"], backdropIdx, (idx, val) ->
    {
      backdropIdx = idx;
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

    var themeIdx:Int = switch (WinHx.getTheme()) { case Light: 1; case Dark: 2; default: 0; };
    var themeCombo = new ComboBox(["Theme: System", "Theme: Light", "Theme: Dark"], themeIdx, (idx, _) ->
    {
      WinHx.setTheme(switch (idx) { case 1: Light; case 2: Dark; default: System; });
      buildPages("controls");
    });

    var row = new StackPanel(false, 8.0);
    row.add(new Button("Step Progress", () ->
    {
      var next:Float = progress.value + 0.15;
      if (next > 1.01) next = 0.0;
      progress.value = next;
      progressSlider.value = next * 100.0;
      status.text = 'Input: "${input.text}" | Progress: ${Math.round(next * 100)}%';
    }, Accent, WinSymbol.PlaySolid));
    row.add(new Button("Show Alert", () ->
    {
      WinHx.alert("WinHx Demo", 'Text: ${input.text}\nBackdrop: ${combo.selectedValue}');
    }, Standard, WinSymbol.Info));
    row.add(new Button("Reset", () ->
    {
      input.text = "";
      progress.value = 0.0;
      progressSlider.value = 0.0;
      opacitySlider.value = 100.0;
      c1.card.setOpacity(1.0);
      toggle.checked = false;
      check.checked = false;
      status.text = "Reset!";
    }, Danger, WinSymbol.Refresh));

    c1.body.add(input).add(toggle).add(check).add(combo).add(fontCombo).add(themeCombo)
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
    var eventLog = makeLogBox("Navigate into subpages or click Breadcrumb items above.", 150);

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
      desc.setForeground(mutedColor());

      var actions = new StackPanel(false, 8.0);
      actions.add(new Button('Push Level ${level + 1}', () -> pushLevel(level + 1), Accent, WinSymbol.Forward));
      actions.add(new Button("Go Back", () -> nav.goBack(), Standard, WinSymbol.Back));
      actions.add(new Button("Pop to Root", () -> nav.popToRoot(), Danger, WinSymbol.Home));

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
    btnRow.add(new Button("Open Level 2 Subpage", () -> pushLevel(2), Accent, WinSymbol.Forward));
    btnRow.add(new Button("Clear Log", () -> eventLog.text = "Log cleared.", Standard, WinSymbol.Clear));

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
    var logBox = makeLogBox("Drop any file onto this window or click a picker below.", 170);

    var row = new StackPanel(false, 8.0);
    row.add(new Button("Open File", () ->
    {
      var p:String = WinHx.openFile("Pick a file", "All Files", "*.*");
      if (p != "") logBox.text += '\n[File] $p';
    }, Accent, WinSymbol.OpenFile));
    row.add(new Button("Open Folder", () ->
    {
      var d:String = WinHx.openFolder("Pick a folder");
      if (d != "") logBox.text += '\n[Dir] $d';
    }, Standard, WinSymbol.Folder));
    row.add(new Button("Save File", () ->
    {
      var s:String = WinHx.saveFile("Save as", "Text", "*.txt");
      if (s != "") logBox.text += '\n[Save] $s';
    }, Standard, WinSymbol.Save));
    row.add(new Button("Copy Log", () -> WinHx.setClipboard(logBox.text), Standard, WinSymbol.Copy));

    WinHx.onDropFile = (p:String) -> logBox.text += '\n[Dropped] $p';

    c1.body.add(row).add(logBox);
    page.root.add(c1.card);

    var c2 = makeCard("Card Background Image (setBackgroundImage)");
    var previewCard = new Border();
    previewCard.setBackground(surfaceColor());
    previewCard.setBorder(WinHx.isSystemDark() ? 0x38FFFFFF : 0x22000000, 1.0, 8.0);
    previewCard.setHeight(150);
    previewCard.setPadding(16, 16, 16, 16);

    var previewLabel = new TextBlock("Pick a PNG/JPG image to preview ImageBrush background scaling.");
    previewLabel.setForeground(WinHx.isSystemDark() ? 0xFFFFFFFF : 0xE4000000);
    previewLabel.setAlignment(Center, Center);
    previewCard.setChild(previewLabel);

    var currentImage:String = "";
    var imageOpacity:Float = 0.65;
    var opacityLbl = new TextBlock("Image Opacity: 65%");
    opacityLbl.setForeground(mutedColor());

    var opacitySlider = new Slider(10.0, 100.0, 65.0, 1.0, v ->
    {
      imageOpacity = v * 0.01;
      opacityLbl.text = 'Image Opacity: ${Math.round(v)}%';
      if (currentImage != "") previewCard.setBackgroundImage(currentImage, imageOpacity);
    });

    var bgRow = new StackPanel(false, 8.0);
    bgRow.add(new Button("Choose Image", () ->
    {
      var img:String = WinHx.openFile("Pick Background Image", "Images", "*.png;*.jpg;*.jpeg;*.bmp");
      if (img == "") return;
      currentImage = img;
      previewCard.setBackgroundImage(currentImage, imageOpacity);
      previewLabel.text = img;
    }, Accent, WinSymbol.Photo));
    bgRow.add(new Button("Clear Image", () ->
    {
      currentImage = "";
      previewCard.setBackground(surfaceColor());
      previewLabel.text = "Pick a PNG/JPG image to preview ImageBrush background scaling.";
    }, Standard, WinSymbol.Clear));

    c2.body.add(bgRow).add(opacityLbl).add(opacitySlider).add(previewCard);
    page.root.add(c2.card);

    var c3 = makeCard("InfoBars & ContentDialog");
    var barStatus = new InfoBar(Info, "Ready", "Bottom popup notification.");
    barStatus.setAction("Done", () -> barStatus.close());

    var infoBtns = new StackPanel(false, 8.0);
    infoBtns.add(new Button("Info", () -> barStatus.setSeverity(Info).setTitle("Information").setMessage("Bottom InfoBar popup.").show()));
    infoBtns.add(new Button("Success", () -> barStatus.setSeverity(Success).setTitle("Success").setMessage("Operation completed.").show()));
    infoBtns.add(new Button("Warning", () -> barStatus.setSeverity(Warning).setTitle("Warning").setMessage("Check your configuration.").show()));
    infoBtns.add(new Button("Error", () -> barStatus.setSeverity(Error).setTitle("Error").setMessage("Failed to connect to service.").show()));
    infoBtns.add(new Button("Open Dialog", () ->
    {
      WinHx.showDialog("Confirm Action", "Apply changes and notify via bottom InfoBar?", "Apply", "Don't Save", "Cancel", null, res ->
      {
        switch (res)
        {
          case Primary:
            barStatus.setSeverity(Success).setTitle("Confirmed").setMessage("Dialog returned Primary.").show();
          case Secondary:
            barStatus.setSeverity(Warning).setTitle("Skipped").setMessage("Dialog returned Secondary.").show();
          case Close:
            barStatus.setSeverity(Info).setTitle("Cancelled").setMessage("Dialog was closed.").show();
        }
      });
    }, Accent));
    infoBtns.add(new Button("Log Dialog", () ->
    {
      WinHx.showDialog("Runtime Log", logBox.text, "Copy Log", null, "Close", null, res ->
      {
        if (res == Primary)
        {
          WinHx.setClipboard(logBox.text);
          barStatus.setSeverity(Success).setTitle("Copied").setMessage("Log copied to clipboard.").show();
        }
      }, true);
    }));

    c3.body.add(infoBtns);
    page.root.add(c3.card);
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
    canvasRow.add(new Button("Shuffle Bars", () ->
    {
      stepOffset++;
      drawBars(stepOffset);
    }, Accent, WinSymbol.Refresh));
    canvasRow.add(new Button("Clear Canvas", () -> canvas.clear(), Standard, WinSymbol.Clear));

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
      b.setBorder(WinHx.isSystemDark() ? 0x33FFFFFF : 0x22000000, 1.0, 6.0);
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
    swatch.setBorder(WinHx.isSystemDark() ? 0x44FFFFFF : 0x24000000, 1.0, 8.0);

    var hexText = new TextBlock("");
    hexText.setFont("Consolas", 18, true);
    var rgbInfo = new TextBlock("");
    rgbInfo.setForeground(mutedColor());
    var infoCol = new StackPanel(true, 4.0);
    infoCol.add(hexText).add(rgbInfo);
    previewRow.add(swatch).add(infoCol);

    var btnPrimary = new Button("Custom Primary", null, Accent);
    var btnSoft = new Button("Custom Tinted");
    var btnCopy = new Button("Copy Hex", null, Standard, WinSymbol.Copy);

    var rLabel = new TextBlock("");
    var gLabel = new TextBlock("");
    var bLabel = new TextBlock("");
    var aLabel = new TextBlock("");
    var dark = WinHx.isSystemDark();
    rLabel.setForeground(dark ? 0xFFFF8888 : 0xFFC42B1C);
    gLabel.setForeground(dark ? 0xFF88FF9E : 0xFF0F7B0F);
    bLabel.setForeground(dark ? 0xFF88C8FF : 0xFF005A9E);
    aLabel.setForeground(dark ? 0xFFD0D0DC : 0xFF5A5A64);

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
      btnSoft.setColor(softBg, WinHx.isSystemDark() ? 0xFFFFFFFF : 0xE4000000);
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
      .add(new Button("Windows Accent", () -> applyArgb(WinHx.getAccentColor(0)), Standard, WinSymbol.Color));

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
    selectedLabel.setForeground(mutedColor());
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
      var btn = new Button(s.name, () ->
      {
        selectedIcon.glyph = s.sym;
        selectedLabel.text = 'Selected: ${s.name}';
      }, Standard, s.sym);
      (i < 6 ? row1 : row2).add(btn);
    }
    iconsCard.body.add(row1).add(row2);
    page.root.add(iconsCard.card);

    var winCard = makeCard("Window Flags & Resolution Limits");
    var winStatus = new TextBlock("Resizable: ON | Maximizable: ON | Limits: 720x520 .. None");
    winStatus.setForeground(mutedColor());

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
    limitRow.add(new Button("Lock 720x480 .. 1200x800", () ->
    {
      WinHx.setWindowLimits(720, 480, 1200, 800);
      limitsText = "720x480 .. 1200x800";
      updateWinStatus();
    }, Accent, WinSymbol.Lock));
    limitRow.add(new Button("Fixed 1040x720", () ->
    {
      WinHx.setFixedSize(1040, 720);
      isResizable = false;
      isMaximizable = false;
      resToggle.checked = false;
      maxToggle.checked = false;
      limitsText = "Fixed 1040x720";
      updateWinStatus();
    }, Standard, WinSymbol.Pin));
    limitRow.add(new Button("Restore Defaults", () ->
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
    }, Standard, WinSymbol.Unlock));

    winCard.body.add(resToggle).add(maxToggle).add(titleBarCombo).add(limitRow).add(winStatus);
    page.root.add(winCard.card);
    return page.sv;
  }
}
