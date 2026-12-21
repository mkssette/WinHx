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
    bool sysDark = bg.R < 128;
    p.systemDark = (g_themeMode == 2) ? true : ((g_themeMode == 1) ? false : sysDark);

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
    return p;
  } catch (...) {}

  unsigned char buf[32]{};
  DWORD sz = sizeof(buf);
  if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent", L"AccentPalette", RRF_RT_REG_BINARY, nullptr, buf, &sz) == ERROR_SUCCESS && sz >= 24) {
    auto rgba = [&](int idx) -> unsigned int {
      const unsigned char* c = buf + idx * 4;
      return (0xFFu << 24) | ((unsigned int)c[0] << 16) | ((unsigned int)c[1] << 8) | (unsigned int)c[2];
    };
    p.light3 = rgba(0);
    p.light2 = rgba(1);
    p.light1 = rgba(2);
    p.accent = rgba(3);
    p.dark1  = rgba(4);
    p.dark2  = rgba(5);
    double lum = 0.299 * buf[4] + 0.587 * buf[5] + 0.114 * buf[6];
    p.onAccentLight2 = lum > 145.0 ? 0xFF0A131A : 0xFFFFFFFF;
  }
  DWORD lightTheme = 0;
  sz = sizeof(lightTheme);
  if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &lightTheme, &sz) == ERROR_SUCCESS) {
    bool sysDark = lightTheme == 0;
    p.systemDark = (g_themeMode == 2) ? true : ((g_themeMode == 1) ? false : sysDark);
  }
  return p;
}

void setResBrush(ResourceDictionary const& res, const wchar_t* key, unsigned int argb) {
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

void applyButtonStateBrushes(Button const& btn, ButtonBrushSet const& s) {
  if (!btn) return;
  try {
    auto res = btn.Resources();
    auto fgBrush = makeBrush(s.fg);
    btn.Background(makeBrush(s.bg));
    btn.Foreground(fgBrush);
    btn.BorderBrush(makeBrush(s.border));

    const struct {
      const wchar_t* key;
      unsigned int val;
    } entries[] = {
      { L"ButtonBackground", s.bg },
      { L"ButtonBackgroundPointerOver", s.bgOver },
      { L"ButtonBackgroundPressed", s.bgPressed },
      { L"ButtonBackgroundDisabled", s.bgDisabled },
      { L"ButtonBorderBrush", s.border },
      { L"ButtonBorderBrushPointerOver", s.borderOver },
      { L"ButtonBorderBrushPressed", s.borderPressed },
      { L"ButtonBorderBrushDisabled", s.borderDisabled },
      { L"ButtonForeground", s.fg },
      { L"ButtonForegroundPointerOver", s.fgOver },
      { L"ButtonForegroundPressed", s.fgPressed },
      { L"ButtonForegroundDisabled", s.fgDisabled },
    };
    for (auto const& e : entries) {
      setResBrush(res, e.key, e.val);
    }
    applyForegroundRecursive(btn.Content(), fgBrush);
  } catch (...) {}
}

void applyStandardButtonBrushes(Button const& btn, bool dark) {
  unsigned int fg = dark ? 0xFFFFFFFFu : 0xE4000000u;
  applyButtonStateBrushes(btn, {
    dark ? 0x0FFFFFFFu : 0xB3FFFFFFu,
    dark ? 0x16FFFFFFu : 0x80F9F9F9u,
    dark ? 0x0AFFFFFFu : 0x4DF3F3F3u,
    dark ? 0x07FFFFFFu : 0x4DF9F9F9u,
    dark ? 0x18FFFFFFu : 0x0F000000u,
    dark ? 0x24FFFFFFu : 0x18000000u,
    dark ? 0x14FFFFFFu : 0x0A000000u,
    dark ? 0x12FFFFFFu : 0x0A000000u,
    fg,
    fg,
    dark ? 0xD0FFFFFFu : 0x9E000000u,
    dark ? 0x5DFFFFFFu : 0x5C000000u
  });
}

void applyButtonBrushes(Button const& btn, unsigned int bg, unsigned int over, unsigned int pressed, unsigned int fg) {
  if (!btn) return;
  bool dark = queryUserAccentPalette().systemDark;
  bool transparentBg = ((bg >> 24) & 0xFF) == 0;
  if (transparentBg) {
    btn.BorderThickness(Thickness{ 0, 0, 0, 0 });
    applyButtonStateBrushes(btn, {
      0x00000000,
      dark ? 0x10FFFFFFu : 0x0A000000u,
      dark ? 0x08FFFFFFu : 0x06000000u,
      0x00000000,
      0x00000000, 0x00000000, 0x00000000, 0x00000000,
      fg,
      fg,
      (0xA8u << 24) | (fg & 0x00FFFFFFu),
      (0x66u << 24) | (fg & 0x00FFFFFFu)
    });
    return;
  }

  unsigned int brd = dark ? 0x1EFFFFFFu : 0x18000000u;
  unsigned int brdOver = dark ? 0x2EFFFFFFu : 0x24000000u;
  unsigned int brdPress = dark ? 0x14FFFFFFu : 0x10000000u;
  unsigned int brdDis = dark ? 0x12FFFFFFu : 0x0E000000u;
  unsigned int disabledBg = (0x55u << 24) | (bg & 0x00FFFFFFu);
  unsigned int disabledFg = (0x88u << 24) | (fg & 0x00FFFFFFu);
  btn.BorderThickness(Thickness{ 1, 1, 1, 1 });
  applyButtonStateBrushes(btn, {
    bg, over, pressed, disabledBg,
    brd, brdOver, brdPress, brdDis,
    fg, fg, fg, disabledFg
  });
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
  if (pal.systemDark) {
    applyButtonBrushes(btn, pal.light2, pal.light3, pal.light1, pal.onAccentLight2);
  } else {
    applyButtonBrushes(btn, pal.dark1, pal.accent, pal.dark2, 0xFFFFFFFF);
  }
}

Brush makeAcrylicBrush(unsigned int tintArgb, double tintOpacity, bool hostBackdrop) {
  try {
    bool useHost = hostBackdrop && detectWindowsBuild() >= 22000;
    unsigned int fallbackArgb = useHost
      ? ((0xE6u << 24) | (tintArgb & 0x00FFFFFFu))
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
  BOOL dark = queryUserAccentPalette().systemDark ? TRUE : FALSE;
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
    bool useMica = (mode == 1 || mode == 3);
    MARGINS margins = useMica ? MARGINS{ -1, -1, -1, -1 } : MARGINS{ 0, 0, 0, 0 };
    DwmExtendFrameIntoClientArea(hwnd, &margins);
    BOOL mica = useMica ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, 1029 /* Win11 21H2 DWMWA_MICA_EFFECT */, &mica, sizeof(mica));
  }
}

static bool loadEmbeddedResource(int resId, const void** outPtr, DWORD* outSize) {
  HMODULE hMod = GetModuleHandleW(nullptr);
  HRSRC hRes = FindResourceW(hMod, MAKEINTRESOURCEW(resId), MAKEINTRESOURCEW(10));
  if (!hRes) return false;
  HGLOBAL hData = LoadResource(hMod, hRes);
  if (!hData) return false;
  DWORD size = SizeofResource(hMod, hRes);
  const void* ptr = LockResource(hData);
  if (!ptr || size == 0) return false;
  *outPtr = ptr;
  *outSize = size;
  return true;
}

static std::wstring loadEmbeddedXaml(int resId) {
  const void* ptr = nullptr;
  DWORD size = 0;
  if (!loadEmbeddedResource(resId, &ptr, &size)) return L"";
  const char* ch = static_cast<const char*>(ptr);
  std::string utf8(ch, ch + size);
  if (utf8.size() >= 3 && (unsigned char)utf8[0] == 0xEF && (unsigned char)utf8[1] == 0xBB && (unsigned char)utf8[2] == 0xBF) {
    utf8.erase(0, 3);
  }
  return toWide(utf8.c_str());
}

static std::unordered_map<int, IInspectable> s_xamlCache;

void clearXamlCache() {
  s_xamlCache.clear();
}

template<typename T>
static T loadCachedXaml(int resId) {
  auto it = s_xamlCache.find(resId);
  if (it != s_xamlCache.end()) return it->second.try_as<T>();
  std::wstring xaml = loadEmbeddedXaml(resId);
  if (xaml.empty()) return T{ nullptr };
  try {
    auto obj = XamlReader::Load(hstring(xaml));
    s_xamlCache[resId] = obj;
    return obj.try_as<T>();
  } catch (...) {
    return T{ nullptr };
  }
}

static void applyControlTemplate(Control const& ctrl, int resId) {
  if (!ctrl) return;
  if (auto tmpl = loadCachedXaml<ControlTemplate>(resId)) {
    try { ctrl.Template(tmpl); } catch (...) {}
  }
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

void applyWin11TextBoxTemplate(TextBox const& tb) {
  applyControlTemplate(tb, 104);
}

void applyWin11ComboBoxStyle(ComboBox const& cb) {
  if (!cb) return;
  if (auto style = loadCachedXaml<Style>(106)) {
    try { cb.ItemContainerStyle(style); } catch (...) {}
  }
}

static void populateThemeDictionary(ResourceDictionary const& res, AccentPalette const& pal, bool dark) {
  if (!res) return;
  auto setBrush = [&](const wchar_t* key, unsigned int argb) {
    setResBrush(res, key, argb);
  };

  unsigned int acc = dark ? pal.light2 : pal.dark1;
  unsigned int accOver = dark ? pal.light3 : pal.accent;
  unsigned int accPress = dark ? pal.light1 : pal.dark2;
  unsigned int onAcc = dark ? pal.onAccentLight2 : 0xFFFFFFFF;

  try {
    res.Insert(box_value(L"ControlCornerRadius"), box_value(CornerRadius{ 4, 4, 4, 4 }));
    res.Insert(box_value(L"OverlayCornerRadius"), box_value(CornerRadius{ 8, 8, 8, 8 }));
    res.Insert(box_value(L"SystemAccentColor"), box_value(argbColor(pal.accent)));
    res.Insert(box_value(L"SystemAccentColorLight1"), box_value(argbColor(pal.light1)));
    res.Insert(box_value(L"SystemAccentColorLight2"), box_value(argbColor(pal.light2)));
    res.Insert(box_value(L"SystemAccentColorLight3"), box_value(argbColor(pal.light3)));
    res.Insert(box_value(L"SystemAccentColorDark1"), box_value(argbColor(pal.dark1)));
    res.Insert(box_value(L"SystemAccentColorDark2"), box_value(argbColor(pal.dark2)));

    res.Insert(box_value(L"SystemBaseHighColor"), box_value(argbColor(dark ? 0xFFFFFFFF : 0xFF000000)));
    res.Insert(box_value(L"SystemBaseMediumHighColor"), box_value(argbColor(dark ? 0xCCFFFFFF : 0xCC000000)));
    res.Insert(box_value(L"SystemBaseMediumColor"), box_value(argbColor(dark ? 0x99FFFFFF : 0x99000000)));
    res.Insert(box_value(L"SystemBaseMediumLowColor"), box_value(argbColor(dark ? 0x66FFFFFF : 0x66000000)));
    res.Insert(box_value(L"SystemBaseLowColor"), box_value(argbColor(dark ? 0x33FFFFFF : 0x33000000)));
    res.Insert(box_value(L"SystemAltHighColor"), box_value(argbColor(dark ? 0xFF000000 : 0xFFFFFFFF)));
    res.Insert(box_value(L"SystemAltMediumHighColor"), box_value(argbColor(dark ? 0xCC000000 : 0xCCFFFFFF)));
    res.Insert(box_value(L"SystemAltMediumColor"), box_value(argbColor(dark ? 0x99000000 : 0x99FFFFFF)));
    res.Insert(box_value(L"SystemAltMediumLowColor"), box_value(argbColor(dark ? 0x66000000 : 0x66FFFFFF)));
    res.Insert(box_value(L"SystemAltLowColor"), box_value(argbColor(dark ? 0x33000000 : 0x33FFFFFF)));
    res.Insert(box_value(L"SystemChromeMediumColor"), box_value(argbColor(dark ? 0xFF1F1F26 : 0xFFF3F3F3)));
    res.Insert(box_value(L"SystemChromeLowColor"), box_value(argbColor(dark ? 0xFF17171D : 0xFFF9F9F9)));
    res.Insert(box_value(L"SystemListLowColor"), box_value(argbColor(dark ? 0x19FFFFFF : 0x19000000)));
    res.Insert(box_value(L"SystemListMediumColor"), box_value(argbColor(dark ? 0x33FFFFFF : 0x33000000)));
  } catch (...) {}

  unsigned int fgPri = dark ? 0xFFFFFFFF : 0xE4000000;
  unsigned int fgSec = dark ? 0xB8FFFFFF : 0x9E000000;
  unsigned int fgDis = dark ? 0x5DFFFFFF : 0x5C000000;
  unsigned int fgPlace = dark ? 0x88FFFFFF : 0x7A000000;

  setBrush(L"SystemControlHighlightAccentBrush", acc);
  setBrush(L"SystemControlBackgroundAccentBrush", acc);
  setBrush(L"SystemControlForegroundAccentBrush", acc);
  setBrush(L"SystemControlHighlightAltAccentBrush", acc);
  setBrush(L"DefaultTextForegroundThemeBrush", fgPri);
  setBrush(L"SystemControlForegroundBaseHighBrush", fgPri);
  setBrush(L"SystemControlForegroundBaseMediumHighBrush", dark ? 0xD0FFFFFF : 0xC8000000);
  setBrush(L"SystemControlForegroundBaseMediumBrush", fgSec);
  setBrush(L"SystemControlForegroundBaseMediumLowBrush", fgPlace);
  setBrush(L"SystemControlHighlightBaseHighBrush", fgPri);
  setBrush(L"SystemControlHighlightAltBaseHighBrush", fgPri);
  setBrush(L"SystemControlPageTextBaseHighBrush", fgPri);
  setBrush(L"SystemControlPageTextBaseMediumBrush", fgSec);
  setBrush(L"TextFillColorPrimaryBrush", fgPri);
  setBrush(L"TextFillColorSecondaryBrush", fgSec);
  setBrush(L"TextControlForeground", fgPri);
  setBrush(L"TextControlForegroundPointerOver", fgPri);
  setBrush(L"TextControlForegroundFocused", fgPri);
  setBrush(L"TextControlForegroundDisabled", fgDis);
  setBrush(L"TextControlPlaceholderForeground", fgPlace);
  setBrush(L"TextControlPlaceholderForegroundPointerOver", dark ? 0x99FFFFFF : 0x8F000000);
  setBrush(L"TextControlPlaceholderForegroundFocused", dark ? 0x77FFFFFF : 0x70000000);
  setBrush(L"TextControlPlaceholderForegroundDisabled", fgDis);

  setBrush(L"ButtonBackground", dark ? 0x0FFFFFFF : 0xB3FFFFFF);
  setBrush(L"ButtonBackgroundPointerOver", dark ? 0x16FFFFFF : 0x80F9F9F9);
  setBrush(L"ButtonBackgroundPressed", dark ? 0x0AFFFFFF : 0x4DF3F3F3);
  setBrush(L"ButtonBackgroundDisabled", dark ? 0x07FFFFFF : 0x4DF9F9F9);
  setBrush(L"ButtonBorderBrush", dark ? 0x18FFFFFF : 0x0F000000);
  setBrush(L"ButtonBorderBrushPointerOver", dark ? 0x24FFFFFF : 0x18000000);
  setBrush(L"ButtonBorderBrushPressed", dark ? 0x14FFFFFF : 0x0A000000);
  setBrush(L"ButtonForeground", fgPri);
  setBrush(L"ButtonForegroundPointerOver", fgPri);
  setBrush(L"ButtonForegroundPressed", dark ? 0xD0FFFFFF : 0x9E000000);
  setBrush(L"ButtonForegroundDisabled", fgDis);

  setBrush(L"TextControlBackground", dark ? 0x0EFFFFFF : 0xB3FFFFFF);
  setBrush(L"TextControlBackgroundPointerOver", dark ? 0x16FFFFFF : 0x80F9F9F9);
  setBrush(L"TextControlBackgroundFocused", dark ? 0xFF1F1F1F : 0xFFFFFFFF);
  setBrush(L"TextControlBackgroundDisabled", dark ? 0x07FFFFFF : 0x4DF9F9F9);
  setBrush(L"SystemControlBackgroundChromeWhiteBrush", dark ? 0xFF1F1F1F : 0xFFFFFFFF);
  setBrush(L"SystemControlForegroundChromeBlackHighBrush", fgPri);
  setBrush(L"TextControlBorderBrush", dark ? 0x18FFFFFF : 0x0F000000);
  setBrush(L"TextControlBorderBrushPointerOver", dark ? 0x24FFFFFF : 0x18000000);
  setBrush(L"TextControlBorderBrushFocused", acc);
  setBrush(L"TextControlBorderBrushDisabled", dark ? 0x12FFFFFF : 0x0A000000);
  setBrush(L"TextControlBottomLine", dark ? 0x8AFFFFFF : 0x72000000);
  setBrush(L"TextControlButtonForeground", dark ? 0xCCFFFFFF : 0x9E000000);
  setBrush(L"TextControlButtonForegroundPointerOver", fgPri);
  setBrush(L"TextControlButtonForegroundPressed", fgSec);
  setBrush(L"TextSelectionHighlightColorThemeBrush", pal.accent);

  setBrush(L"ComboBoxForeground", fgPri);
  setBrush(L"ComboBoxForegroundFocused", fgPri);
  setBrush(L"ComboBoxForegroundFocusedPressed", fgPri);
  setBrush(L"ComboBoxForegroundDisabled", fgDis);
  setBrush(L"ComboBoxPlaceHolderForeground", fgPlace);
  setBrush(L"ComboBoxPlaceHolderForegroundFocusedPressed", fgPlace);
  setBrush(L"ComboBoxDropDownForeground", fgPri);
  setBrush(L"ComboBoxDropDownGlyphForeground", dark ? 0xD0FFFFFF : 0x9E000000);
  setBrush(L"ComboBoxDropDownGlyphForegroundFocused", fgPri);
  setBrush(L"ComboBoxDropDownGlyphForegroundFocusedPressed", fgPri);
  setBrush(L"ComboBoxBackground", dark ? 0x0FFFFFFF : 0xB3FFFFFF);
  setBrush(L"ComboBoxBackgroundPointerOver", dark ? 0x16FFFFFF : 0x80F9F9F9);
  setBrush(L"ComboBoxBackgroundPressed", dark ? 0x0AFFFFFF : 0x4DF3F3F3);
  setBrush(L"ComboBoxBackgroundFocused", dark ? 0x16FFFFFF : 0xFFFFFFFF);
  setBrush(L"ComboBoxBackgroundDisabled", dark ? 0x07FFFFFF : 0x4DF9F9F9);
  setBrush(L"ComboBoxBorderBrush", dark ? 0x18FFFFFF : 0x0F000000);
  setBrush(L"ComboBoxBorderBrushPointerOver", dark ? 0x24FFFFFF : 0x18000000);
  setBrush(L"ComboBoxBorderBrushFocused", acc);
  setBrush(L"ComboBoxBorderBrushDisabled", dark ? 0x12FFFFFF : 0x0A000000);
  setBrush(L"ComboBoxDropDownBackground", dark ? 0xFF2C2C2C : 0xFFF9F9F9);
  setBrush(L"ComboBoxDropDownBorderBrush", dark ? 0x1FFFFFFF : 0x14000000);
  setBrush(L"ComboBoxItemForeground", fgPri);
  setBrush(L"ComboBoxItemForegroundPointerOver", fgPri);
  setBrush(L"ComboBoxItemForegroundPressed", dark ? 0xD8FFFFFF : 0x9E000000);
  setBrush(L"ComboBoxItemForegroundDisabled", fgDis);
  setBrush(L"ComboBoxItemForegroundSelected", fgPri);
  setBrush(L"ComboBoxItemForegroundSelectedUnfocused", fgPri);
  setBrush(L"ComboBoxItemForegroundSelectedPointerOver", fgPri);
  setBrush(L"ComboBoxItemForegroundSelectedPressed", dark ? 0xE6FFFFFF : 0x9E000000);
  setBrush(L"ComboBoxItemBackgroundPointerOver", dark ? 0x14FFFFFF : 0x0A000000);
  setBrush(L"ComboBoxItemBackgroundPressed", dark ? 0x0CFFFFFF : 0x06000000);
  setBrush(L"ComboBoxItemBackgroundSelected", dark ? 0x1CFFFFFF : 0x0D000000);
  setBrush(L"ComboBoxItemBackgroundSelectedUnfocused", dark ? 0x1AFFFFFF : 0x0A000000);
  setBrush(L"ComboBoxItemBackgroundSelectedDisabled", dark ? 0x10FFFFFF : 0x06000000);
  setBrush(L"ComboBoxItemBackgroundSelectedPointerOver", dark ? 0x24FFFFFF : 0x12000000);
  setBrush(L"ComboBoxItemBackgroundSelectedPressed", dark ? 0x14FFFFFF : 0x08000000);
  setBrush(L"ComboBoxItemPillFill", acc);

  setBrush(L"NavigationViewSelectionIndicatorForeground", acc);
  setBrush(L"NavigationViewButtonForeground", dark ? 0xE8FFFFFF : fgPri);
  setBrush(L"NavigationViewButtonForegroundPointerOver", fgPri);
  setBrush(L"NavigationViewButtonForegroundPressed", fgSec);
  setBrush(L"NavigationViewButtonForegroundDisabled", fgDis);
  setBrush(L"NavigationViewButtonBackground", 0x00000000);
  setBrush(L"NavigationViewButtonBackgroundPointerOver", dark ? 0x10FFFFFF : 0x0A000000);
  setBrush(L"NavigationViewButtonBackgroundPressed", dark ? 0x08FFFFFF : 0x06000000);
  setBrush(L"NavigationViewBackButtonForeground", dark ? 0xE8FFFFFF : fgPri);
  setBrush(L"NavigationViewBackButtonBackground", 0x00000000);
  setBrush(L"NavigationViewBackButtonBackgroundPointerOver", dark ? 0x10FFFFFF : 0x0A000000);
  setBrush(L"NavigationViewBackButtonBackgroundPressed", dark ? 0x08FFFFFF : 0x06000000);
  setBrush(L"PaneToggleButtonForeground", dark ? 0xE8FFFFFF : fgPri);
  setBrush(L"PaneToggleButtonForegroundPointerOver", fgPri);
  setBrush(L"PaneToggleButtonForegroundPressed", fgSec);
  setBrush(L"AppBarButtonForeground", dark ? 0xE8FFFFFF : fgPri);
  setBrush(L"AppBarButtonForegroundPointerOver", fgPri);
  setBrush(L"AppBarButtonForegroundPressed", fgSec);
  setBrush(L"NavigationViewItemForeground", dark ? 0xE8FFFFFF : fgPri);
  setBrush(L"NavigationViewItemForegroundPointerOver", fgPri);
  setBrush(L"NavigationViewItemForegroundPressed", fgPri);
  setBrush(L"NavigationViewItemForegroundDisabled", fgDis);
  setBrush(L"NavigationViewItemForegroundChecked", fgPri);
  setBrush(L"NavigationViewItemForegroundCheckedPointerOver", fgPri);
  setBrush(L"NavigationViewItemForegroundCheckedPressed", fgPri);
  setBrush(L"NavigationViewItemForegroundSelected", fgPri);
  setBrush(L"NavigationViewItemForegroundSelectedUnfocused", fgPri);
  setBrush(L"NavigationViewItemForegroundSelectedPointerOver", fgPri);
  setBrush(L"NavigationViewItemForegroundSelectedPressed", fgPri);
  setBrush(L"NavigationViewContentBackground", dark ? 0x4C282828 : 0x80FFFFFF);
  setBrush(L"NavigationViewContentGridBorderBrush", dark ? 0x14FFFFFF : 0x0F000000);
  setBrush(L"NavigationViewItemBackgroundPointerOver", dark ? 0x0CFFFFFF : 0x0A000000);
  setBrush(L"NavigationViewItemBackgroundPressed", dark ? 0x08FFFFFF : 0x06000000);
  setBrush(L"NavigationViewItemBackgroundSelected", dark ? 0x0FFFFFFF : 0x0D000000);
  setBrush(L"NavigationViewItemBackgroundSelectedUnfocused", dark ? 0x0DFFFFFF : 0x0A000000);
  setBrush(L"NavigationViewItemBackgroundSelectedPointerOver", dark ? 0x16FFFFFF : 0x12000000);

  setBrush(L"ToggleSwitchContentForeground", fgPri);
  setBrush(L"ToggleSwitchContentForegroundDisabled", fgDis);
  setBrush(L"ToggleSwitchHeaderForeground", fgPri);
  setBrush(L"ToggleSwitchFillOn", acc);
  setBrush(L"ToggleSwitchFillOnPointerOver", accOver);
  setBrush(L"ToggleSwitchFillOnPressed", accPress);
  setBrush(L"ToggleSwitchKnobFillOn", onAcc);
  setBrush(L"ToggleSwitchKnobFillOnPointerOver", onAcc);
  setBrush(L"ToggleSwitchContentForeground", fgPri);
  setBrush(L"ToggleSwitchContentForegroundPointerOver", fgPri);
  setBrush(L"ToggleSwitchContentForegroundPressed", fgSec);
  setBrush(L"ToggleSwitchContentForegroundDisabled", fgDis);
  setBrush(L"ToggleSwitchKnobFillOnPressed", onAcc);
  setBrush(L"ToggleSwitchFillOff", 0x00000000);
  setBrush(L"ToggleSwitchFillOffPointerOver", dark ? 0x12FFFFFF : 0x0A000000);
  setBrush(L"ToggleSwitchFillOffPressed", dark ? 0x1CFFFFFF : 0x12000000);
  setBrush(L"ToggleSwitchStrokeOff", dark ? 0x8FFFFFFF : 0x8A000000);
  setBrush(L"ToggleSwitchStrokeOffPointerOver", dark ? 0xB8FFFFFF : 0xB0000000);
  setBrush(L"ToggleSwitchStrokeOffPressed", dark ? 0xCCFFFFFF : 0xC8000000);
  setBrush(L"ToggleSwitchKnobFillOff", dark ? 0xCCFFFFFF : 0x9E000000);
  setBrush(L"ToggleSwitchKnobFillOffPointerOver", fgPri);
  setBrush(L"ToggleSwitchKnobFillOffPressed", fgPri);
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
  setBrush(L"CheckBoxForeground", fgPri);
  setBrush(L"CheckBoxForegroundPointerOver", fgPri);
  setBrush(L"CheckBoxForegroundPressed", fgSec);
  setBrush(L"CheckBoxForegroundUnchecked", fgPri);
  setBrush(L"CheckBoxForegroundUncheckedPointerOver", fgPri);
  setBrush(L"CheckBoxForegroundUncheckedPressed", fgSec);
  setBrush(L"CheckBoxForegroundChecked", fgPri);
  setBrush(L"CheckBoxForegroundCheckedPointerOver", fgPri);
  setBrush(L"CheckBoxForegroundCheckedPressed", fgSec);
  setBrush(L"CheckBoxCheckBackgroundFillUnchecked", 0x00000000);
  setBrush(L"CheckBoxCheckBackgroundFillUncheckedPointerOver", dark ? 0x12FFFFFF : 0x0A000000);
  setBrush(L"CheckBoxCheckBackgroundFillUncheckedPressed", dark ? 0x1CFFFFFF : 0x12000000);
  setBrush(L"CheckBoxCheckBackgroundStrokeUnchecked", dark ? 0x8FFFFFFF : 0x8A000000);
  setBrush(L"CheckBoxCheckBackgroundStrokeUncheckedPointerOver", dark ? 0xB8FFFFFF : 0xB0000000);
  setBrush(L"CheckBoxCheckBackgroundStrokeUncheckedPressed", dark ? 0xCCFFFFFF : 0xC8000000);
  setBrush(L"CheckBoxCheckBackgroundFillChecked", acc);
  setBrush(L"CheckBoxCheckBackgroundFillCheckedPointerOver", accOver);
  setBrush(L"CheckBoxCheckBackgroundFillCheckedPressed", accPress);
  setBrush(L"CheckBoxCheckBackgroundStrokeChecked", acc);
  setBrush(L"CheckBoxCheckBackgroundStrokeCheckedPointerOver", accOver);
  setBrush(L"CheckBoxCheckBackgroundStrokeCheckedPressed", accPress);
  setBrush(L"CheckBoxCheckGlyphForegroundChecked", onAcc);
  setBrush(L"CheckBoxCheckGlyphForegroundCheckedPointerOver", onAcc);
  setBrush(L"CheckBoxCheckGlyphForegroundCheckedPressed", onAcc);

  setBrush(L"SliderTrackValueFill", acc);
  setBrush(L"SliderTrackValueFillPointerOver", accOver);
  setBrush(L"SliderTrackValueFillPressed", accPress);
  setBrush(L"SliderTrackValueFillDisabled", dark ? 0x40FFFFFF : 0x38000000);
  setBrush(L"SliderThumbBackground", acc);
  setBrush(L"SliderThumbBackgroundPointerOver", accOver);
  setBrush(L"SliderThumbBackgroundPressed", accPress);
  setBrush(L"SliderThumbBackgroundDisabled", dark ? 0xFF77777E : 0xFFA0A0A0);
  setBrush(L"SliderThumbOuterBackground", dark ? 0xFF454545 : 0xFFFFFFFF);
  setBrush(L"SliderThumbOuterBorderBrush", dark ? 0x28FFFFFF : 0x22000000);
  setBrush(L"SliderTrackFill", dark ? 0x55FFFFFF : 0x48000000);
  setBrush(L"SliderTrackFillPointerOver", dark ? 0x77FFFFFF : 0x66000000);
  setBrush(L"SliderTrackFillPressed", dark ? 0x44FFFFFF : 0x38000000);
  setBrush(L"SliderTrackFillDisabled", dark ? 0x22FFFFFF : 0x1A000000);
  setBrush(L"ProgressBarForeground", acc);
  setBrush(L"ProgressBarBackground", dark ? 0x2EFFFFFF : 0x22000000);

  setBrush(L"ScrollBarTrackFill", dark ? 0x16FFFFFF : 0x0C000000);
  setBrush(L"ScrollBarTrackFillPointerOver", dark ? 0x1EFFFFFF : 0x14000000);
  setBrush(L"ScrollBarThumbFill", dark ? 0x6EFFFFFF : 0x5A000000);
  setBrush(L"ScrollBarThumbFillPointerOver", dark ? 0x9EFFFFFF : 0x88000000);
  setBrush(L"ScrollBarThumbFillPressed", dark ? 0xCCFFFFFF : 0xAA000000);
  setBrush(L"ScrollBarButtonArrowForeground", dark ? 0x99FFFFFF : 0x78000000);
  setBrush(L"ScrollBarButtonArrowForegroundPointerOver", fgPri);
  setBrush(L"ScrollBarButtonArrowForegroundPressed", fgSec);
  setBrush(L"ScrollBarButtonArrowForegroundDisabled", fgDis);

  setBrush(L"ContentDialogBackground", dark ? 0xFF2B2B2B : 0xFFFFFFFF);
  setBrush(L"ContentDialogTopOverlay", dark ? 0xFF202020 : 0xFFF3F3F3);
  setBrush(L"ContentDialogBorderBrush", dark ? 0x24FFFFFF : 0x1A000000);
  setBrush(L"ContentDialogSeparatorBorderBrush", dark ? 0x14FFFFFF : 0x0F000000);
  setBrush(L"ContentDialogSmokeFill", dark ? 0x7A000000 : 0x4D000000);

  if (auto sbStyle = loadCachedXaml<Style>(105)) {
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

static bool isTransparencyEnabled() {
  DWORD val = 1;
  DWORD sz = sizeof(val);
  if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", RRF_RT_REG_DWORD, nullptr, &val, &sz) == ERROR_SUCCESS) {
    return val != 0;
  }
  return true;
}

static void applyThemeToResourceDict(ResourceDictionary const& res, AccentPalette const& pal) {
  if (!res) return;
  populateThemeDictionary(res, pal, pal.systemDark);
  populateThemeDictionary(getOrCreateThemeDict(res, L"Dark"), pal, pal.systemDark);
  populateThemeDictionary(getOrCreateThemeDict(res, L"Light"), pal, pal.systemDark);
}

ElementTheme targetElementTheme() {
  return queryUserAccentPalette().systemDark ? ElementTheme::Dark : ElementTheme::Light;
}

void applySystemTheme(FrameworkElement const& fe, bool trackChanges) {
  if (!fe) return;
  try {
    ElementTheme t = targetElementTheme();
    fe.RequestedTheme(t);
    if (!trackChanges) return;

    fe.ActualThemeChanged([](FrameworkElement const& sender, IInspectable const&) {
      ElementTheme target = targetElementTheme();
      if (sender.ActualTheme() != target) {
        sender.RequestedTheme(target);
        if (g_rootElem) applyWin11ThemeResources(g_rootElem);
      }
      if (g_navHandle > 0) {
        if (auto nav = getObj<NavigationView>(g_navHandle)) fixNavTemplateParts(nav);
      }
    });
  } catch (...) {}
}

void applyWin11ThemeResources(FrameworkElement const& fe) {
  try {
    AccentPalette pal = queryUserAccentPalette();
    if (auto app = Application::Current()) {
      applyThemeToResourceDict(app.Resources(), pal);
      return;
    }
    if (fe) applyThemeToResourceDict(fe.Resources(), pal);
  } catch (...) {}
}

void refreshThemePalette() {
  ElementTheme t = targetElementTheme();
  AccentPalette pal = queryUserAccentPalette();
  auto fgBrush = makeBrush(pal.systemDark ? 0xFFFFFFFFu : 0xE4000000u);
  auto ctrlBg = makeBrush(pal.systemDark ? 0x0FFFFFFFu : 0xCCFFFFFFu);
  auto ctrlBorder = makeBrush(pal.systemDark ? 0x18FFFFFFu : 0x14000000u);
  auto placeBrush = makeBrush(pal.systemDark ? 0x88FFFFFFu : 0x7A000000u);
  if (g_rootElem) {
    g_rootElem.RequestedTheme(t);
    applyWin11ThemeResources(g_rootElem);
  }
  for (auto const& kv : g_objects) {
    if (auto fe = kv.second.try_as<FrameworkElement>()) {
      fe.RequestedTheme(t);
    }
    if (auto cb = kv.second.try_as<CheckBox>()) cb.Foreground(fgBrush);
    else if (auto ts = kv.second.try_as<ToggleSwitch>()) ts.Foreground(fgBrush);
    else if (auto tb = kv.second.try_as<TextBox>()) {
      tb.Foreground(fgBrush);
      tb.Background(ctrlBg);
      tb.BorderBrush(ctrlBorder);
      try {
        tb.PlaceholderForeground(placeBrush);
        tb.SelectionHighlightColor(makeBrush(pal.accent));
      } catch (...) {}
    } else if (auto cmb = kv.second.try_as<ComboBox>()) {
      cmb.Foreground(fgBrush);
      cmb.Background(ctrlBg);
      cmb.BorderBrush(ctrlBorder);
    } else if (auto pb = kv.second.try_as<ProgressBar>()) {
      pb.Foreground(makeBrush(pal.systemDark ? pal.light2 : pal.dark1));
      pb.Background(makeBrush(pal.systemDark ? 0x2EFFFFFFu : 0x22000000u));
    } else if (auto sl = kv.second.try_as<Slider>()) {
      unsigned int acc = pal.systemDark ? pal.light2 : pal.dark1;
      sl.Foreground(makeBrush(acc));
      setResBrush(sl.Resources(), L"SliderTrackValueFill", acc);
      setResBrush(sl.Resources(), L"SliderThumbBackground", acc);
    }
  }
  for (int id : g_accentButtons) {
    if (auto btn = getObj<Button>(id)) applyAccentButtonBrushes(btn, pal);
  }
  for (int id : g_standardButtons) {
    if (auto btn = getObj<Button>(id)) applyStandardButtonBrushes(btn, pal.systemDark);
  }
  if (g_navHandle > 0) {
    if (auto nav = getObj<NavigationView>(g_navHandle)) fixNavTemplateParts(nav);
  }
  refreshTitleBarTheme();
  winhx_set_window_backdrop(g_backdropMode);
  invalidateVisualHost();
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
  const void* ptr = nullptr;
  DWORD size = 0;
  if (!loadEmbeddedResource(resId, &ptr, &size)) return nullptr;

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

void winhx_set_theme(int mode) {
  int clamped = (mode == 1 || mode == 2) ? mode : 0;
  if (g_themeMode == clamped) return;
  g_themeMode = clamped;
  if (auto app = Application::Current()) {
    try {
      app.RequestedTheme(queryUserAccentPalette().systemDark ? ApplicationTheme::Dark : ApplicationTheme::Light);
    } catch (...) {}
  }
  refreshThemePalette();
}

int winhx_get_theme() {
  return g_themeMode;
}

void winhx_set_window_backdrop(int mode) {
  g_backdropMode = mode;
  int build = detectWindowsBuild();
  bool isWin11 = build >= 22000;
  bool dark = queryUserAccentPalette().systemDark;
  if (g_mainHwnd) applyWindowBackdrop(g_mainHwnd, mode);

  int targetId = g_navHandle > 0 ? g_navHandle : g_rootHandle;
  if (targetId <= 0) return;

  unsigned int solidBg = dark ? 0xFF202020 : 0xFFF3F3F3;
  unsigned int acrylicTint = dark ? 0xFF16161C : 0xFFF3F3F3;

  if (!isWin11) {
    if (mode == 2) {
      winhx_set_acrylic(targetId, acrylicTint, 0.78, 0);
    } else {
      winhx_set_background(targetId, solidBg);
    }
    return;
  }

  if (mode == 0 || !isTransparencyEnabled()) {
    winhx_set_background(targetId, solidBg);
  } else if (mode == 2) {
    winhx_set_acrylic(targetId, acrylicTint, dark ? 0.58 : 0.68, 1);
  } else {
    winhx_set_background(targetId, solidBg);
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
