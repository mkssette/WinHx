#include "winhx_internal.h"

namespace winhx::internal {

static inline unsigned int colorToArgb(Color c) {
  return ((unsigned int)c.A << 24) | ((unsigned int)c.R << 16) | ((unsigned int)c.G << 8) | (unsigned int)c.B;
}

AccentPalette queryUserAccentPalette() {
  AccentPalette p{ 0xFF0078D4, 0xFF47B3E6, 0xFF60CDFF, 0xFF88DCFF, 0xFF005A9E, 0xFF004275, 0xFF0A131A, true };
  try {
    Windows::UI::ViewManagement::UISettings ui;
    auto bg = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::Background);
    p.systemDark = bg.R < 128;

    auto cAcc = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::Accent);
    auto cL1  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentLight1);
    auto cL2  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentLight2);
    auto cL3  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentLight3);
    auto cD1  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentDark1);
    auto cD2  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentDark2);

    p.accent = colorToArgb(cAcc);
    p.light1 = colorToArgb(cL1);
    p.light2 = colorToArgb(cL2);
    p.light3 = colorToArgb(cL3);
    p.dark1  = colorToArgb(cD1);
    p.dark2  = colorToArgb(cD2);

    double lum = 0.299 * cL2.R + 0.587 * cL2.G + 0.114 * cL2.B;
    p.onAccentLight2 = lum > 145.0 ? 0xFF0A131A : 0xFFFFFFFF;
  } catch (...) {}
  return p;
}

static void setResBrush(ResourceDictionary const& res, const wchar_t* key, unsigned int argb) {
  try {
    auto k = box_value(key);
    if (res.HasKey(k)) {
      if (auto sb = res.Lookup(k).try_as<SolidColorBrush>()) {
        sb.Color(argbColor(argb));
        return;
      }
    }
    res.Insert(k, makeBrush(argb));
  } catch (...) {}
}

static unsigned int shiftChannel(unsigned int argb, int delta) {
  auto clampByte = [](int v) -> unsigned int {
    return v < 0 ? 0u : (v > 255 ? 255u : static_cast<unsigned int>(v));
  };
  unsigned int a = (argb >> 24) & 0xFF;
  unsigned int r = clampByte(static_cast<int>((argb >> 16) & 0xFF) + delta);
  unsigned int g = clampByte(static_cast<int>((argb >> 8) & 0xFF) + delta);
  unsigned int b = clampByte(static_cast<int>(argb & 0xFF) + delta);
  return (a << 24) | (r << 16) | (g << 8) | b;
}

void applyForegroundRecursive(IInspectable const& obj, Brush const& brush) {
  if (!obj || !brush) return;
  if (auto tb = obj.try_as<TextBlock>()) { tb.Foreground(brush); return; }
  if (auto ic = obj.try_as<IconElement>()) { ic.Foreground(brush); return; }
  if (auto p = obj.try_as<Panel>()) {
    for (auto const& child : p.Children()) applyForegroundRecursive(child, brush);
    return;
  }
  if (auto b = obj.try_as<Border>()) { applyForegroundRecursive(b.Child(), brush); return; }
  if (auto cc = obj.try_as<ContentControl>()) { applyForegroundRecursive(cc.Content(), brush); return; }
  if (auto vb = obj.try_as<Viewbox>()) { applyForegroundRecursive(vb.Child(), brush); }
}

static void applyButtonBrushes(Button const& btn, unsigned int bg, unsigned int over, unsigned int pressed, unsigned int fg) {
  if (!btn) return;
  try {
    auto res = btn.Resources();
    auto fgBrush = makeBrush(fg);
    bool transparentBg = ((bg >> 24) & 0xFF) == 0;
    btn.Background(makeBrush(bg));
    btn.Foreground(fgBrush);
    if (transparentBg) {
      btn.BorderThickness(Thickness{ 0, 0, 0, 0 });
      btn.BorderBrush(makeBrush(0x00000000));
      setResBrush(res, L"ButtonBackground", 0x00000000);
      setResBrush(res, L"ButtonBackgroundPointerOver", 0x10FFFFFF);
      setResBrush(res, L"ButtonBackgroundPressed", 0x08FFFFFF);
      setResBrush(res, L"ButtonForeground", fg);
      setResBrush(res, L"ButtonForegroundPointerOver", 0xFFFFFFFF);
      setResBrush(res, L"ButtonForegroundPressed", 0x99FFFFFF);
      setResBrush(res, L"ButtonBorderBrush", 0x00000000);
      setResBrush(res, L"ButtonBorderBrushPointerOver", 0x00000000);
      setResBrush(res, L"ButtonBorderBrushPressed", 0x00000000);
    } else {
      unsigned int disabledBg = (0x55u << 24) | (bg & 0x00FFFFFFu);
      unsigned int disabledFg = (0x88u << 24) | (fg & 0x00FFFFFFu);
      btn.BorderBrush(makeBrush(0x28FFFFFF));
      setResBrush(res, L"ButtonBackground", bg);
      setResBrush(res, L"ButtonBackgroundPointerOver", over);
      setResBrush(res, L"ButtonBackgroundPressed", pressed);
      setResBrush(res, L"ButtonBackgroundDisabled", disabledBg);
      setResBrush(res, L"ButtonForeground", fg);
      setResBrush(res, L"ButtonForegroundPointerOver", fg);
      setResBrush(res, L"ButtonForegroundPressed", fg);
      setResBrush(res, L"ButtonForegroundDisabled", disabledFg);
      setResBrush(res, L"ButtonBorderBrush", 0x30FFFFFF);
      setResBrush(res, L"ButtonBorderBrushPointerOver", 0x44FFFFFF);
      setResBrush(res, L"ButtonBorderBrushDisabled", 0x18FFFFFF);
    }
    applyForegroundRecursive(btn.Content(), fgBrush);
  } catch (...) {}
}

static void applyAutoButtonColor(Button const& btn, unsigned int bgArgb, bool hasFg, unsigned int fgArgb) {
  unsigned int over = shiftChannel(bgArgb, 22);
  unsigned int pressed = shiftChannel(bgArgb, -24);
  unsigned int fg = fgArgb;
  if (!hasFg) {
    unsigned int r = (bgArgb >> 16) & 0xFF;
    unsigned int g = (bgArgb >> 8) & 0xFF;
    unsigned int b = bgArgb & 0xFF;
    double lum = 0.299 * r + 0.587 * g + 0.114 * b;
    fg = lum > 145.0 ? 0xFF0A131A : 0xFFFFFFFF;
  }
  applyButtonBrushes(btn, bgArgb, over, pressed, fg);
}

void applyAccentButtonBrushes(Button const& btn, AccentPalette const& pal) {
  applyButtonBrushes(btn, pal.light2, pal.light3, pal.light1, pal.onAccentLight2);
}

Brush makeAcrylicBrush(unsigned int tintArgb, double tintOpacity, bool hostBackdrop) {
  try {
    bool useHost = hostBackdrop && detectWindowsBuild() >= 22000;
    unsigned int fallbackArgb = useHost
      ? ((0x66u << 24) | (tintArgb & 0x00FFFFFFu))
      : tintArgb;
    AcrylicBrush ab;
    ab.BackgroundSource(useHost ? AcrylicBackgroundSource::HostBackdrop : AcrylicBackgroundSource::Backdrop);
    ab.TintColor(argbColor(tintArgb));
    ab.TintOpacity(tintOpacity);
    ab.FallbackColor(argbColor(fallbackArgb));
    return ab;
  } catch (...) {
    return makeBrush(tintArgb);
  }
}

void applyWindowBackdrop(HWND hwnd, int mode) {
  int build = detectWindowsBuild();
  BOOL dark = TRUE;
  if (build >= 19041) {
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
  } else if (build >= 17763) {
    DwmSetWindowAttribute(hwnd, 19 /* Win10 1809/1903 dark mode */, &dark, sizeof(dark));
  }

  if (build >= 22621) {
    MARGINS margins = mode > 0 ? MARGINS{ -1, -1, -1, -1 } : MARGINS{ 0, 0, 0, 0 };
    DwmExtendFrameIntoClientArea(hwnd, &margins);
    int backdrop = mode == 1 ? 2 : (mode == 2 ? 3 : (mode == 3 ? 4 : 1));
    DwmSetWindowAttribute(hwnd, 38 /* DWMWA_SYSTEMBACKDROP_TYPE */, &backdrop, sizeof(backdrop));
  } else if (build >= 22000) {
    MARGINS margins = mode > 0 ? MARGINS{ -1, -1, -1, -1 } : MARGINS{ 0, 0, 0, 0 };
    DwmExtendFrameIntoClientArea(hwnd, &margins);
    BOOL mica = mode > 0 ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, 1029 /* Win11 21H2 DWMWA_MICA_EFFECT */, &mica, sizeof(mica));
  }
}

static std::wstring loadEmbeddedXaml(int resId) {
  HMODULE hMod = GetModuleHandleW(nullptr);
  HRSRC hRes = FindResourceW(hMod, MAKEINTRESOURCEW(resId), MAKEINTRESOURCEW(10));
  if (!hRes) return L"";
  HGLOBAL hData = LoadResource(hMod, hRes);
  if (!hData) return L"";
  DWORD size = SizeofResource(hMod, hRes);
  const char* ptr = static_cast<const char*>(LockResource(hData));
  if (!ptr || size == 0) return L"";
  std::string utf8(ptr, ptr + size);
  if (utf8.size() >= 3 && (unsigned char)utf8[0] == 0xEF && (unsigned char)utf8[1] == 0xBB && (unsigned char)utf8[2] == 0xBF) {
    utf8.erase(0, 3);
  }
  return toWide(utf8.c_str());
}

static void applyControlTemplate(Control const& ctrl, int resId) {
  if (!ctrl) return;
  try {
    std::wstring xaml = loadEmbeddedXaml(resId);
    if (xaml.empty()) return;
    if (auto tmpl = XamlReader::Load(hstring(xaml)).try_as<ControlTemplate>()) {
      ctrl.Template(tmpl);
    }
  } catch (...) {}
}

void applyWin11SliderTemplate(Slider const& sl) {
  applyControlTemplate(sl, 101);
}

void applyWin11ProgressTemplate(ProgressBar const& pb) {
  applyControlTemplate(pb, 102);
}

void applyWin11CheckBoxTemplate(CheckBox const& cb) {
  applyControlTemplate(cb, 103);
}

static Style s_win11ScrollBarStyle{ nullptr };

static Style getWin11ScrollBarStyle() {
  if (s_win11ScrollBarStyle) return s_win11ScrollBarStyle;
  try {
    std::wstring xaml = loadEmbeddedXaml(105);
    if (!xaml.empty()) {
      s_win11ScrollBarStyle = XamlReader::Load(hstring(xaml)).try_as<Style>();
    }
  } catch (...) {}
  return s_win11ScrollBarStyle;
}

void applyWin11TextBoxTemplate(TextBox const& tb) {
  applyControlTemplate(tb, 104);
}

static Style s_win11ComboBoxItemStyle{ nullptr };

void applyWin11ComboBoxStyle(ComboBox const& cb) {
  if (!cb) return;
  try {
    if (!s_win11ComboBoxItemStyle) {
      std::wstring xaml = loadEmbeddedXaml(106);
      if (!xaml.empty()) {
        s_win11ComboBoxItemStyle = XamlReader::Load(hstring(xaml)).try_as<Style>();
      }
    }
    if (s_win11ComboBoxItemStyle) {
      cb.ItemContainerStyle(s_win11ComboBoxItemStyle);
    }
  } catch (...) {}
}

static void populateThemeDictionary(ResourceDictionary const& res, AccentPalette const& pal) {
  if (!res) return;
  auto setBrush = [&](const wchar_t* key, unsigned int argb) {
    setResBrush(res, key, argb);
  };

  try {
    res.Insert(box_value(L"SystemAccentColor"), box_value(argbColor(pal.accent)));
    res.Insert(box_value(L"SystemAccentColorLight1"), box_value(argbColor(pal.light1)));
    res.Insert(box_value(L"SystemAccentColorLight2"), box_value(argbColor(pal.light2)));
    res.Insert(box_value(L"SystemAccentColorLight3"), box_value(argbColor(pal.light3)));
    res.Insert(box_value(L"SystemAccentColorDark1"), box_value(argbColor(pal.dark1)));
    res.Insert(box_value(L"SystemAccentColorDark2"), box_value(argbColor(pal.dark2)));

    res.Insert(box_value(L"SystemBaseHighColor"), box_value(argbColor(0xFFFFFFFF)));
    res.Insert(box_value(L"SystemBaseMediumHighColor"), box_value(argbColor(0xCCFFFFFF)));
    res.Insert(box_value(L"SystemBaseMediumColor"), box_value(argbColor(0x99FFFFFF)));
    res.Insert(box_value(L"SystemBaseMediumLowColor"), box_value(argbColor(0x66FFFFFF)));
    res.Insert(box_value(L"SystemBaseLowColor"), box_value(argbColor(0x33FFFFFF)));
    res.Insert(box_value(L"SystemAltHighColor"), box_value(argbColor(0xFF000000)));
    res.Insert(box_value(L"SystemAltMediumHighColor"), box_value(argbColor(0xCC000000)));
    res.Insert(box_value(L"SystemAltMediumColor"), box_value(argbColor(0x99000000)));
    res.Insert(box_value(L"SystemAltMediumLowColor"), box_value(argbColor(0x66000000)));
    res.Insert(box_value(L"SystemAltLowColor"), box_value(argbColor(0x33000000)));
    res.Insert(box_value(L"SystemChromeMediumColor"), box_value(argbColor(0xFF1F1F26)));
    res.Insert(box_value(L"SystemChromeLowColor"), box_value(argbColor(0xFF17171D)));
    res.Insert(box_value(L"SystemListLowColor"), box_value(argbColor(0x19FFFFFF)));
    res.Insert(box_value(L"SystemListMediumColor"), box_value(argbColor(0x33FFFFFF)));
  } catch (...) {}

  setBrush(L"DefaultTextForegroundThemeBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlForegroundBaseHighBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlForegroundBaseMediumHighBrush", 0xD0FFFFFF);
  setBrush(L"SystemControlForegroundBaseMediumBrush", 0xB8FFFFFF);
  setBrush(L"SystemControlForegroundBaseMediumLowBrush", 0x88FFFFFF);
  setBrush(L"SystemControlHighlightBaseHighBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlHighlightAltBaseHighBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlPageTextBaseHighBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlPageTextBaseMediumBrush", 0xB8FFFFFF);
  setBrush(L"TextFillColorPrimaryBrush", 0xFFFFFFFF);
  setBrush(L"TextFillColorSecondaryBrush", 0xB8FFFFFF);
  setBrush(L"TextControlForeground", 0xFFFFFFFF);
  setBrush(L"TextControlForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"TextControlForegroundFocused", 0xFFFFFFFF);
  setBrush(L"TextControlForegroundDisabled", 0x66FFFFFF);
  setBrush(L"TextControlPlaceholderForeground", 0x88FFFFFF);
  setBrush(L"TextControlPlaceholderForegroundPointerOver", 0x99FFFFFF);
  setBrush(L"TextControlPlaceholderForegroundFocused", 0x77FFFFFF);
  setBrush(L"TextControlPlaceholderForegroundDisabled", 0x55FFFFFF);

  setBrush(L"ButtonBackground", 0x12FFFFFF);
  setBrush(L"ButtonBackgroundPointerOver", 0x1BFFFFFF);
  setBrush(L"ButtonBackgroundPressed", 0x0CFFFFFF);
  setBrush(L"ButtonBackgroundDisabled", 0x08FFFFFF);
  setBrush(L"ButtonBorderBrush", 0x22FFFFFF);
  setBrush(L"ButtonBorderBrushPointerOver", 0x36FFFFFF);
  setBrush(L"ButtonBorderBrushPressed", 0x18FFFFFF);
  setBrush(L"ButtonForeground", 0xFFFFFFFF);
  setBrush(L"ButtonForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"ButtonForegroundPressed", 0xD0FFFFFF);
  setBrush(L"ButtonForegroundDisabled", 0x5DFFFFFF);

  setBrush(L"TextControlBackground", 0x10FFFFFF);
  setBrush(L"TextControlBackgroundPointerOver", 0x18FFFFFF);
  setBrush(L"TextControlBackgroundFocused", 0xE614141A);
  setBrush(L"TextControlBackgroundDisabled", 0x08FFFFFF);
  setBrush(L"SystemControlBackgroundChromeWhiteBrush", 0xE614141A);
  setBrush(L"SystemControlForegroundChromeBlackHighBrush", 0xFFFFFFFF);
  setBrush(L"TextControlBorderBrush", 0x24FFFFFF);
  setBrush(L"TextControlBorderBrushPointerOver", 0x38FFFFFF);
  setBrush(L"TextControlBorderBrushFocused", pal.light2);
  setBrush(L"TextControlBorderBrushDisabled", 0x14FFFFFF);
  setBrush(L"TextControlBottomLine", 0x72FFFFFF);
  setBrush(L"TextControlButtonForeground", 0xCCFFFFFF);
  setBrush(L"TextControlButtonForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"TextControlButtonForegroundPressed", 0xAAFFFFFF);

  setBrush(L"ComboBoxForeground", 0xFFFFFFFF);
  setBrush(L"ComboBoxForegroundFocused", 0xFFFFFFFF);
  setBrush(L"ComboBoxForegroundFocusedPressed", 0xFFFFFFFF);
  setBrush(L"ComboBoxForegroundDisabled", 0x66FFFFFF);
  setBrush(L"ComboBoxPlaceHolderForeground", 0x88FFFFFF);
  setBrush(L"ComboBoxPlaceHolderForegroundFocusedPressed", 0x88FFFFFF);
  setBrush(L"ComboBoxDropDownForeground", 0xFFFFFFFF);
  setBrush(L"ComboBoxDropDownGlyphForeground", 0xD0FFFFFF);
  setBrush(L"ComboBoxDropDownGlyphForegroundFocused", 0xFFFFFFFF);
  setBrush(L"ComboBoxDropDownGlyphForegroundFocusedPressed", 0xFFFFFFFF);
  setBrush(L"ComboBoxBackground", 0x12FFFFFF);
  setBrush(L"ComboBoxBackgroundPointerOver", 0x1BFFFFFF);
  setBrush(L"ComboBoxBackgroundPressed", 0x0CFFFFFF);
  setBrush(L"ComboBoxBackgroundFocused", 0x18FFFFFF);
  setBrush(L"ComboBoxBackgroundDisabled", 0x08FFFFFF);
  setBrush(L"ComboBoxBorderBrush", 0x22FFFFFF);
  setBrush(L"ComboBoxBorderBrushPointerOver", 0x36FFFFFF);
  setBrush(L"ComboBoxBorderBrushFocused", pal.light2);
  setBrush(L"ComboBoxBorderBrushDisabled", 0x14FFFFFF);
  setBrush(L"ComboBoxDropDownBackground", 0xFF2B2B33);
  setBrush(L"ComboBoxDropDownBorderBrush", 0x28FFFFFF);
  setBrush(L"ComboBoxItemForeground", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundPressed", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundSelected", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundSelectedUnfocused", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundSelectedPointerOver", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundSelectedPressed", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemBackgroundPointerOver", 0x14FFFFFF);
  setBrush(L"ComboBoxItemBackgroundSelected", 0x22FFFFFF);
  setBrush(L"ComboBoxItemBackgroundSelectedUnfocused", 0x1AFFFFFF);
  setBrush(L"ComboBoxItemBackgroundSelectedPointerOver", 0x2CFFFFFF);
  setBrush(L"ComboBoxItemPillFill", pal.light2);

  setBrush(L"NavigationViewSelectionIndicatorForeground", pal.light2);
  setBrush(L"NavigationViewButtonForeground", 0xE8FFFFFF);
  setBrush(L"NavigationViewButtonForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"NavigationViewButtonForegroundPressed", 0xD0FFFFFF);
  setBrush(L"NavigationViewButtonForegroundDisabled", 0x66FFFFFF);
  setBrush(L"NavigationViewButtonBackground", 0x00000000);
  setBrush(L"NavigationViewButtonBackgroundPointerOver", 0x10FFFFFF);
  setBrush(L"NavigationViewButtonBackgroundPressed", 0x08FFFFFF);
  setBrush(L"NavigationViewBackButtonForeground", 0xE8FFFFFF);
  setBrush(L"NavigationViewBackButtonBackground", 0x00000000);
  setBrush(L"NavigationViewBackButtonBackgroundPointerOver", 0x10FFFFFF);
  setBrush(L"NavigationViewBackButtonBackgroundPressed", 0x08FFFFFF);
  setBrush(L"PaneToggleButtonForeground", 0xE8FFFFFF);
  setBrush(L"PaneToggleButtonForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"PaneToggleButtonForegroundPressed", 0xD0FFFFFF);
  setBrush(L"AppBarButtonForeground", 0xE8FFFFFF);
  setBrush(L"AppBarButtonForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"AppBarButtonForegroundPressed", 0xD0FFFFFF);
  setBrush(L"NavigationViewItemForeground", 0xE8FFFFFF);
  setBrush(L"NavigationViewItemForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundPressed", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundDisabled", 0x66FFFFFF);
  setBrush(L"NavigationViewItemForegroundChecked", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundCheckedPointerOver", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundCheckedPressed", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundSelected", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundSelectedUnfocused", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundSelectedPointerOver", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundSelectedPressed", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemBackgroundPointerOver", 0x10FFFFFF);
  setBrush(L"NavigationViewItemBackgroundPressed", 0x0AFFFFFF);
  setBrush(L"NavigationViewItemBackgroundSelected", 0x16FFFFFF);
  setBrush(L"NavigationViewItemBackgroundSelectedUnfocused", 0x14FFFFFF);
  setBrush(L"NavigationViewItemBackgroundSelectedPointerOver", 0x1EFFFFFF);

  setBrush(L"ToggleSwitchContentForeground", 0xFFFFFFFF);
  setBrush(L"ToggleSwitchContentForegroundDisabled", 0x66FFFFFF);
  setBrush(L"ToggleSwitchHeaderForeground", 0xFFFFFFFF);
  setBrush(L"ToggleSwitchFillOn", pal.light2);
  setBrush(L"ToggleSwitchFillOnPointerOver", pal.light3);
  setBrush(L"ToggleSwitchFillOnPressed", pal.light1);
  setBrush(L"ToggleSwitchKnobFillOn", pal.onAccentLight2);
  setBrush(L"ToggleSwitchKnobFillOnPointerOver", pal.onAccentLight2);
  setBrush(L"ToggleSwitchKnobFillOnPressed", pal.onAccentLight2);
  setBrush(L"ToggleSwitchFillOff", 0x00000000);
  setBrush(L"ToggleSwitchFillOffPointerOver", 0x12FFFFFF);
  setBrush(L"ToggleSwitchFillOffPressed", 0x1CFFFFFF);
  setBrush(L"ToggleSwitchStrokeOff", 0x8FFFFFFF);
  setBrush(L"ToggleSwitchStrokeOffPointerOver", 0xB8FFFFFF);
  setBrush(L"ToggleSwitchStrokeOffPressed", 0xCCFFFFFF);
  setBrush(L"ToggleSwitchKnobFillOff", 0xCCFFFFFF);
  setBrush(L"ToggleSwitchKnobFillOffPointerOver", 0xFFFFFFFF);
  setBrush(L"ToggleSwitchKnobFillOffPressed", 0xFFFFFFFF);
  setBrush(L"ToggleSwitchContainerBackground", 0x00000000);
  setBrush(L"ToggleSwitchContainerBackgroundPointerOver", 0x00000000);
  setBrush(L"ToggleSwitchContainerBackgroundPressed", 0x00000000);
  setBrush(L"ToggleSwitchContainerBackgroundDisabled", 0x00000000);

  setBrush(L"CheckBoxBackgroundUnchecked", 0x00000000);
  setBrush(L"CheckBoxBackgroundUncheckedPointerOver", 0x00000000);
  setBrush(L"CheckBoxBackgroundUncheckedPressed", 0x00000000);
  setBrush(L"CheckBoxBackgroundUncheckedDisabled", 0x00000000);
  setBrush(L"CheckBoxBackgroundChecked", 0x00000000);
  setBrush(L"CheckBoxBackgroundCheckedPointerOver", 0x00000000);
  setBrush(L"CheckBoxBackgroundCheckedPressed", 0x00000000);
  setBrush(L"CheckBoxBackgroundCheckedDisabled", 0x00000000);
  setBrush(L"CheckBoxForeground", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundPressed", 0xE0FFFFFF);
  setBrush(L"CheckBoxForegroundUnchecked", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundUncheckedPointerOver", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundUncheckedPressed", 0xE0FFFFFF);
  setBrush(L"CheckBoxForegroundChecked", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundCheckedPointerOver", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundCheckedPressed", 0xE0FFFFFF);
  setBrush(L"CheckBoxCheckBackgroundFillUnchecked", 0x00000000);
  setBrush(L"CheckBoxCheckBackgroundFillUncheckedPointerOver", 0x12FFFFFF);
  setBrush(L"CheckBoxCheckBackgroundFillUncheckedPressed", 0x1CFFFFFF);
  setBrush(L"CheckBoxCheckBackgroundStrokeUnchecked", 0x8FFFFFFF);
  setBrush(L"CheckBoxCheckBackgroundStrokeUncheckedPointerOver", 0xB8FFFFFF);
  setBrush(L"CheckBoxCheckBackgroundStrokeUncheckedPressed", 0xCCFFFFFF);
  setBrush(L"CheckBoxCheckBackgroundFillChecked", pal.light2);
  setBrush(L"CheckBoxCheckBackgroundFillCheckedPointerOver", pal.light3);
  setBrush(L"CheckBoxCheckBackgroundFillCheckedPressed", pal.light1);
  setBrush(L"CheckBoxCheckBackgroundStrokeChecked", pal.light2);
  setBrush(L"CheckBoxCheckBackgroundStrokeCheckedPointerOver", pal.light3);
  setBrush(L"CheckBoxCheckBackgroundStrokeCheckedPressed", pal.light1);
  setBrush(L"CheckBoxCheckGlyphForegroundChecked", pal.onAccentLight2);
  setBrush(L"CheckBoxCheckGlyphForegroundCheckedPointerOver", pal.onAccentLight2);
  setBrush(L"CheckBoxCheckGlyphForegroundCheckedPressed", pal.onAccentLight2);

  setBrush(L"SliderTrackValueFill", pal.light2);
  setBrush(L"SliderTrackValueFillPointerOver", pal.light3);
  setBrush(L"SliderTrackValueFillPressed", pal.light1);
  setBrush(L"SliderTrackValueFillDisabled", 0x40FFFFFF);
  setBrush(L"SliderThumbBackground", pal.light2);
  setBrush(L"SliderThumbBackgroundPointerOver", pal.light3);
  setBrush(L"SliderThumbBackgroundPressed", pal.light1);
  setBrush(L"SliderThumbBackgroundDisabled", 0xFF77777E);
  setBrush(L"SliderTrackFill", 0x55FFFFFF);
  setBrush(L"SliderTrackFillPointerOver", 0x77FFFFFF);
  setBrush(L"SliderTrackFillPressed", 0x44FFFFFF);
  setBrush(L"SliderTrackFillDisabled", 0x22FFFFFF);
  setBrush(L"ProgressBarForeground", pal.light2);
  setBrush(L"ProgressBarBackground", 0x38FFFFFF);

  setBrush(L"ScrollBarTrackFill", 0x16FFFFFF);
  setBrush(L"ScrollBarTrackFillPointerOver", 0x1EFFFFFF);
  setBrush(L"ScrollBarThumbFill", 0x6EFFFFFF);
  setBrush(L"ScrollBarThumbFillPointerOver", 0x9EFFFFFF);
  setBrush(L"ScrollBarThumbFillPressed", 0xCCFFFFFF);
  setBrush(L"ScrollBarButtonArrowForeground", 0x99FFFFFF);
  setBrush(L"ScrollBarButtonArrowForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"ScrollBarButtonArrowForegroundPressed", 0xCCFFFFFF);
  setBrush(L"ScrollBarButtonArrowForegroundDisabled", 0x44FFFFFF);

  if (auto sbStyle = getWin11ScrollBarStyle()) {
    try {
      res.Insert(box_value(winrt::xaml_typename<Primitives::ScrollBar>()), sbStyle);
    } catch (...) {}
  }

  if (!g_defaultFontFamily.empty()) {
    try {
      res.Insert(box_value(L"ContentControlThemeFontFamily"), FontFamily(toHstr(g_defaultFontFamily.c_str())));
    } catch (...) {}
  }
}

void applyDefaultFont(IInspectable const& obj) {
  if (!obj || (g_defaultFontFamily.empty() && g_defaultFontSize <= 0)) return;
  try {
    if (auto tb = obj.try_as<TextBlock>()) {
      if (!g_defaultFontFamily.empty()) tb.FontFamily(FontFamily(toHstr(g_defaultFontFamily.c_str())));
      if (g_defaultFontSize > 0) tb.FontSize(g_defaultFontSize);
      return;
    }
    if (auto ctrl = obj.try_as<Control>()) {
      if (!g_defaultFontFamily.empty()) ctrl.FontFamily(FontFamily(toHstr(g_defaultFontFamily.c_str())));
      if (g_defaultFontSize > 0) ctrl.FontSize(g_defaultFontSize);
    }
  } catch (...) {}
}

static ResourceDictionary getOrCreateThemeDict(ResourceDictionary const& rootRes, const wchar_t* themeKey) {
  auto themes = rootRes.ThemeDictionaries();
  auto key = box_value(themeKey);
  if (themes.HasKey(key)) {
    if (auto existing = themes.Lookup(key).try_as<ResourceDictionary>()) {
      return existing;
    }
  }
  ResourceDictionary dict;
  themes.Insert(key, dict);
  return dict;
}

static void ensureMergedDarkDict(ResourceDictionary const& res, AccentPalette const& pal) {
  auto merged = res.MergedDictionaries();
  auto marker = box_value(L"__WinHxDarkOverrides");
  for (auto const& d : merged) {
    if (d && d.HasKey(marker)) {
      populateThemeDictionary(d, pal);
      return;
    }
  }
  ResourceDictionary dict;
  dict.Insert(marker, box_value(true));
  populateThemeDictionary(dict, pal);
  merged.Append(dict);
}

static void applyThemeToResourceDict(ResourceDictionary const& res, AccentPalette const& pal) {
  if (!res) return;
  populateThemeDictionary(res, pal);
  populateThemeDictionary(getOrCreateThemeDict(res, L"Dark"), pal);
  populateThemeDictionary(getOrCreateThemeDict(res, L"Light"), pal);
  populateThemeDictionary(getOrCreateThemeDict(res, L"Default"), pal);
  populateThemeDictionary(getOrCreateThemeDict(res, L"HighContrast"), pal);
  ensureMergedDarkDict(res, pal);
}

void guardDarkTheme(FrameworkElement const& fe) {
  if (!fe) return;
  try {
    fe.RequestedTheme(ElementTheme::Dark);
    static std::unordered_set<void*> s_guarded;
    void* key = winrt::get_abi(fe);
    if (!s_guarded.insert(key).second) return;

    fe.ActualThemeChanged([](FrameworkElement const& sender, IInspectable const&) {
      if (sender.ActualTheme() != ElementTheme::Dark) {
        sender.RequestedTheme(ElementTheme::Dark);
        if (g_rootElem) applyWin11ThemeResources(g_rootElem);
      }
      if (g_navHandle > 0) {
        if (auto nav = getObj<NavigationView>(g_navHandle)) fixNavTemplateParts(nav);
      }
    });
  } catch (...) {}
}

void applyWin11ThemeResources(FrameworkElement const& fe) {
  if (!fe) return;
  try {
    AccentPalette pal = queryUserAccentPalette();
    applyThemeToResourceDict(fe.Resources(), pal);
    if (auto app = Application::Current()) {
      applyThemeToResourceDict(app.Resources(), pal);
    }
  } catch (...) {}
}

void refreshThemePalette() {
  if (g_rootElem) applyWin11ThemeResources(g_rootElem);
  AccentPalette pal = queryUserAccentPalette();
  for (int id : g_accentButtons) {
    if (auto btn = getObj<Button>(id)) applyAccentButtonBrushes(btn, pal);
  }
}

static Imaging::WriteableBitmap bitmapToWriteableBitmap(Gdiplus::Bitmap& bmp) {
  if (bmp.GetLastStatus() != Gdiplus::Ok) return nullptr;
  UINT w = bmp.GetWidth();
  UINT h = bmp.GetHeight();
  if (w == 0 || h == 0) return nullptr;

  Gdiplus::Rect rect(0, 0, (INT)w, (INT)h);
  Gdiplus::BitmapData bd{};
  if (bmp.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &bd) != Gdiplus::Ok) return nullptr;

  Imaging::WriteableBitmap wb((int32_t)w, (int32_t)h);
  uint8_t* dst = nullptr;
  auto buf = wb.PixelBuffer();
  if (auto acc = buf.try_as<winrt::impl::IBufferByteAccess>()) {
    acc->Buffer(&dst);
  }
  if (!dst) {
    bmp.UnlockBits(&bd);
    return nullptr;
  }
  const uint8_t* src = static_cast<const uint8_t*>(bd.Scan0);
  UINT rowBytes = w * 4;
  for (UINT y = 0; y < h; ++y) {
    memcpy(dst + y * rowBytes, src + y * bd.Stride, rowBytes);
  }
  bmp.UnlockBits(&bd);
  wb.Invalidate();
  return wb;
}

Imaging::WriteableBitmap loadEmbeddedPngImage(int resId) {
  HMODULE hMod = GetModuleHandleW(nullptr);
  HRSRC hRes = FindResourceW(hMod, MAKEINTRESOURCEW(resId), MAKEINTRESOURCEW(10));
  if (!hRes) return nullptr;
  HGLOBAL hData = LoadResource(hMod, hRes);
  if (!hData) return nullptr;
  DWORD size = SizeofResource(hMod, hRes);
  const void* ptr = LockResource(hData);
  if (!ptr || size == 0) return nullptr;

  HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, size);
  if (!hMem) return nullptr;
  void* memPtr = GlobalLock(hMem);
  if (!memPtr) {
    GlobalFree(hMem);
    return nullptr;
  }
  memcpy(memPtr, ptr, size);
  GlobalUnlock(hMem);

  IStream* stream = nullptr;
  Imaging::WriteableBitmap wb{ nullptr };
  if (SUCCEEDED(CreateStreamOnHGlobal(hMem, TRUE, &stream)) && stream) {
    Gdiplus::Bitmap bmp(stream);
    wb = bitmapToWriteableBitmap(bmp);
    stream->Release();
  } else {
    GlobalFree(hMem);
  }
  return wb;
}

}

using namespace winhx::internal;

unsigned int winhx_get_accent_color(int shade) {
  AccentPalette pal = queryUserAccentPalette();
  switch (shade) {
    case 0: return pal.accent;
    case 1: return pal.light1;
    case 3: return pal.light3;
    case -1: return pal.dark1;
    case -2: return pal.dark2;
    default: return pal.light2;
  }
}

int winhx_is_system_dark() {
  return queryUserAccentPalette().systemDark ? 1 : 0;
}

void winhx_set_window_backdrop(int mode) {
  g_backdropMode = mode;
  bool isWin11 = detectWindowsBuild() >= 22000;
  if (g_mainHwnd) applyWindowBackdrop(g_mainHwnd, mode);

  int targetId = g_navHandle > 0 ? g_navHandle : g_rootHandle;
  if (targetId <= 0) return;

  if (!isWin11) {
    if (mode == 2) {
      winhx_set_acrylic(targetId, 0xFF16161C, 0.78, 0);
    } else {
      winhx_set_background(targetId, 0xFF1C1C22);
    }
    return;
  }

  if (mode == 2) {
    winhx_set_acrylic(targetId, 0xFF16161C, 0.58, 1);
  } else if (mode == 0) {
    winhx_set_background(targetId, 0xFF1C1C22);
  } else {
    winhx_set_background(targetId, detectWindowsBuild() >= 22621 ? 0x45181820 : 0xD0202026);
  }
  invalidateVisualHost();
  if (g_mainHwnd) {
    SetWindowPos(g_mainHwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  }
}

void winhx_set_default_font(const char* fontFamilyOrPathUtf8, double size) {
  g_defaultFontFamily = resolveFontFamily(fontFamilyOrPathUtf8);
  if (size > 0) g_defaultFontSize = size;

  if (!g_defaultFontFamily.empty()) {
    try {
      FontFamily ff(toHstr(g_defaultFontFamily.c_str()));
      if (g_rootElem) g_rootElem.Resources().Insert(box_value(L"ContentControlThemeFontFamily"), ff);
      if (auto app = Application::Current()) app.Resources().Insert(box_value(L"ContentControlThemeFontFamily"), ff);
    } catch (...) {}
  }

  for (auto const& kv : g_objects) {
    if (g_customFontIds.find(kv.first) == g_customFontIds.end()) {
      applyDefaultFont(kv.second);
    }
  }
  invalidateVisualHost();
}

void winhx_set_font(int id, const char* fontFamilyUtf8, double size, int bold) {
  std::string resolved = resolveFontFamily(fontFamilyUtf8);
  FontFamily ff = resolved.empty() ? FontFamily{ nullptr } : FontFamily(toHstr(resolved.c_str()));
  FontWeight fw = bold ? FontWeights::SemiBold() : FontWeights::Normal();
  if (!resolved.empty()) g_customFontIds.insert(id);
  if (auto tb = getObj<TextBlock>(id)) {
    if (ff) tb.FontFamily(ff);
    if (size > 0) tb.FontSize(size);
    tb.FontWeight(fw);
    return;
  }
  if (auto ctrl = getObj<Control>(id)) {
    if (ff) ctrl.FontFamily(ff);
    if (size > 0) ctrl.FontSize(size);
    ctrl.FontWeight(fw);
  }
}

void winhx_set_foreground(int id, unsigned int argb) {
  auto brush = makeBrush(argb);
  if (auto tb = getObj<TextBlock>(id)) { tb.Foreground(brush); return; }
  if (auto ic = getObj<IconElement>(id)) { ic.Foreground(brush); return; }
  if (auto ctrl = getObj<Control>(id)) { ctrl.Foreground(brush); return; }
}

void winhx_set_background(int id, unsigned int argb) {
  if (auto btn = getObj<Button>(id)) { applyAutoButtonColor(btn, argb, false, 0); return; }
  auto brush = makeBrush(argb);
  if (auto p = getObj<Panel>(id)) { p.Background(brush); return; }
  if (auto b = getObj<Border>(id)) { b.Background(brush); return; }
  if (auto ctrl = getObj<Control>(id)) { ctrl.Background(brush); return; }
}

void winhx_set_background_image(int id, const char* pathUtf8, double opacity) {
  std::wstring wp = toWide(pathUtf8);
  if (wp.empty()) return;
  try {
    Gdiplus::Bitmap bmp(wp.c_str());
    Imaging::WriteableBitmap wb = bitmapToWriteableBitmap(bmp);
    if (!wb) return;

    ImageBrush ib;
    ib.ImageSource(wb);
    ib.Stretch(Stretch::UniformToFill);
    ib.Opacity(opacity);

    if (auto p = getObj<Panel>(id)) { p.Background(ib); return; }
    if (auto b = getObj<Border>(id)) { b.Background(ib); return; }
    if (auto ctrl = getObj<Control>(id)) { ctrl.Background(ib); }
  } catch (...) {}
}

void winhx_set_button_color(int id, unsigned int bgArgb, int hasFg, unsigned int fgArgb) {
  if (auto btn = getObj<Button>(id)) {
    applyAutoButtonColor(btn, bgArgb, hasFg != 0, fgArgb);
  }
}

void winhx_set_acrylic(int id, unsigned int tintArgb, double tintOpacity, int hostBackdrop) {
  Brush b = makeAcrylicBrush(tintArgb, tintOpacity, hostBackdrop != 0);
  if (auto p = getObj<Panel>(id)) { p.Background(b); return; }
  if (auto br = getObj<Border>(id)) { br.Background(b); return; }
  if (auto ctrl = getObj<Control>(id)) { ctrl.Background(b); return; }
}

void winhx_set_opacity(int id, double alpha01) {
  if (auto elem = getObj<UIElement>(id)) elem.Opacity(alpha01);
}

void winhx_set_border_style(int id, unsigned int borderArgb, double thickness, double cornerRadius) {
  if (auto b = getObj<Border>(id)) {
    b.BorderBrush(makeBrush(borderArgb));
    b.BorderThickness(Thickness{ thickness, thickness, thickness, thickness });
    b.CornerRadius(CornerRadius{ cornerRadius, cornerRadius, cornerRadius, cornerRadius });
  }
}

void winhx_set_padding(int id, double l, double t, double r, double b) {
  Thickness th{ l, t, r, b };
  if (auto br = getObj<Border>(id)) { br.Padding(th); return; }
  if (auto ctrl = getObj<Control>(id)) { ctrl.Padding(th); return; }
}

void winhx_set_margin(int id, double l, double t, double r, double b) {
  if (auto fe = getObj<FrameworkElement>(id)) fe.Margin(Thickness{ l, t, r, b });
}

void winhx_set_size(int id, double w, double h) {
  if (auto btn = getObj<Button>(id)) {
    if (w >= 0) btn.MinWidth(w);
    if (h >= 0) btn.MinHeight(h);
    return;
  }
  if (auto fe = getObj<FrameworkElement>(id)) {
    if (w >= 0) fe.Width(w);
    if (h >= 0) fe.Height(h);
  }
}

void winhx_set_alignment(int id, int hAlign, int vAlign) {
  if (auto fe = getObj<FrameworkElement>(id)) {
    fe.HorizontalAlignment(static_cast<HorizontalAlignment>(hAlign));
    fe.VerticalAlignment(static_cast<VerticalAlignment>(vAlign));
  }
}

void winhx_set_visible(int id, int visible) {
  if (auto elem = getObj<UIElement>(id)) elem.Visibility(visible ? Visibility::Visible : Visibility::Collapsed);
}

void winhx_set_enabled(int id, int enabled) {
  if (auto ctrl = getObj<Control>(id)) ctrl.IsEnabled(enabled != 0);
}
