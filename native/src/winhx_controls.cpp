#include "winhx_internal.h"

using namespace winhx::internal;

static std::unordered_map<int, ContentControl> g_navContentHosts;

static void styleNavChromeButton(Control const& ctrl) {
  if (!ctrl) return;
  bool dark = queryUserAccentPalette().systemDark;
  ctrl.RequestedTheme(targetElementTheme());
  unsigned int fg = dark ? 0xE8FFFFFFu : 0xE4000000u;
  unsigned int fgOver = dark ? 0xFFFFFFFFu : 0xFF000000u;
  unsigned int fgPress = dark ? 0xD0FFFFFFu : 0x9E000000u;
  auto fgBrush = makeBrush(fg);
  ctrl.Foreground(fgBrush);
  auto res = ctrl.Resources();
  setResBrush(res, L"ButtonForeground", fg);
  setResBrush(res, L"ButtonForegroundPointerOver", fgOver);
  setResBrush(res, L"ButtonForegroundPressed", fgPress);
  setResBrush(res, L"NavigationViewButtonForeground", fg);
  setResBrush(res, L"NavigationViewButtonForegroundPointerOver", fgOver);
  setResBrush(res, L"NavigationViewBackButtonForeground", fg);
  if (auto cc = ctrl.try_as<ContentControl>()) {
    applyForegroundRecursive(cc.Content(), fgBrush);
  }
}

static void walkNavVisualTree(DependencyObject const& root) {
  if (!root) return;
  bool dark = queryUserAccentPalette().systemDark;
  int count = VisualTreeHelper::GetChildrenCount(root);
  for (int i = 0; i < count; ++i) {
    auto child = VisualTreeHelper::GetChild(root, i);
    auto fe = child.try_as<FrameworkElement>();
    if (auto sv = child.try_as<SplitView>()) {
      unsigned int paneArgb = (g_backdropMode == 2 && detectWindowsBuild() >= 22000)
        ? 0x00000000u
        : (dark ? 0xFF202020u : 0xFFF3F3F3u);
      if (detectWindowsBuild() < 22000) paneArgb = dark ? 0xFF1C1C24u : 0xFFF3F3F3u;
      sv.PaneBackground(makeBrush(paneArgb));
    }
    if (fe) {
      hstring name = fe.Name();
      if (name == L"TogglePaneButton" || name == L"NavigationViewBackButton") {
        if (auto ctrl = fe.try_as<Control>()) styleNavChromeButton(ctrl);
      } else if (name == L"PaneTitleTextBlock") {
        if (auto tb = fe.try_as<TextBlock>()) {
          tb.RequestedTheme(targetElementTheme());
          tb.Foreground(makeBrush(dark ? 0xFFFFFFFF : 0xE4000000));
        }
      } else if (name == L"ContentGridBorder" && detectWindowsBuild() >= 22000) {
        if (auto br = fe.try_as<Border>()) {
          br.CornerRadius(CornerRadius{ 8, 0, 0, 0 });
          br.BorderThickness(Thickness{ 1, 1, 0, 0 });
        }
      }
    }
    walkNavVisualTree(child);
  }
}

static void styleNavItem(NavigationViewItem const& item, bool dark, AccentPalette const& pal) {
  if (!item) return;
  unsigned int fg = dark ? 0xE8FFFFFFu : 0xE4000000u;
  unsigned int fgPri = dark ? 0xFFFFFFFFu : 0xE4000000u;
  unsigned int fgDis = dark ? 0x5DFFFFFFu : 0x5C000000u;
  unsigned int acc = dark ? pal.light2 : pal.dark1;
  item.RequestedTheme(targetElementTheme());
  auto fgBrush = makeBrush(fg);
  item.Foreground(fgBrush);
  if (auto ic = item.Icon()) ic.Foreground(fgBrush);
  auto res = item.Resources();
  const struct { const wchar_t* key; unsigned int val; } entries[] = {
    { L"NavigationViewSelectionIndicatorForeground", acc },
    { L"NavigationViewItemForeground", fg },
    { L"NavigationViewItemForegroundPointerOver", fgPri },
    { L"NavigationViewItemForegroundPressed", fgPri },
    { L"NavigationViewItemForegroundDisabled", fgDis },
    { L"NavigationViewItemForegroundChecked", fgPri },
    { L"NavigationViewItemForegroundCheckedPointerOver", fgPri },
    { L"NavigationViewItemForegroundCheckedPressed", fgPri },
    { L"NavigationViewItemForegroundSelected", fgPri },
    { L"NavigationViewItemForegroundSelectedUnfocused", fgPri },
    { L"NavigationViewItemForegroundSelectedPointerOver", fgPri },
    { L"NavigationViewItemForegroundSelectedPressed", fgPri },
    { L"NavigationViewItemBackgroundPointerOver", dark ? 0x0CFFFFFFu : 0x0A000000u },
    { L"NavigationViewItemBackgroundPressed", dark ? 0x08FFFFFFu : 0x06000000u },
    { L"NavigationViewItemBackgroundSelected", dark ? 0x0FFFFFFFu : 0x0D000000u },
    { L"NavigationViewItemBackgroundSelectedUnfocused", dark ? 0x0DFFFFFFu : 0x0A000000u },
    { L"NavigationViewItemBackgroundSelectedPointerOver", dark ? 0x16FFFFFFu : 0x12000000u },
  };
  for (auto const& e : entries) setResBrush(res, e.key, e.val);
}

namespace winhx::internal {
void fixNavTemplateParts(NavigationView const& nav) {
  if (!nav) return;
  try {
    bool isWin11 = detectWindowsBuild() >= 22000;
    AccentPalette pal = queryUserAccentPalette();
    bool dark = pal.systemDark;
    ElementTheme t = targetElementTheme();
    nav.RequestedTheme(t);
    auto res = nav.Resources();
    unsigned int paneArgb = isWin11
      ? (g_backdropMode == 2 ? 0x00000000u : (dark ? 0xFF202020u : 0xFFF3F3F3u))
      : (dark ? 0xFF1C1C24u : 0xFFF3F3F3u);
    if (isWin11) {
      setResBrush(res, L"NavigationViewExpandedPaneBackground", paneArgb);
      setResBrush(res, L"NavigationViewDefaultPaneBackground", paneArgb);
      setResBrush(res, L"NavigationViewTopPaneBackground", paneArgb);
      setResBrush(res, L"NavigationViewContentBackground", g_backdropMode == 2 ? (dark ? 0x55282828u : 0x80FFFFFFu) : (dark ? 0xFF272727u : 0xFFF9F9F9u));
      setResBrush(res, L"NavigationViewContentGridBorderBrush", dark ? 0x14FFFFFFu : 0x0F000000u);
    } else {
      Brush paneBrush = makeAcrylicBrush(paneArgb, 0.78, false);
      res.Insert(box_value(L"NavigationViewExpandedPaneBackground"), paneBrush);
      res.Insert(box_value(L"NavigationViewDefaultPaneBackground"), paneBrush);
      res.Insert(box_value(L"NavigationViewTopPaneBackground"), paneBrush);
    }
    for (auto const& obj : nav.MenuItems()) {
      if (auto item = obj.try_as<NavigationViewItem>()) {
        styleNavItem(item, dark, pal);
      }
    }
    walkNavVisualTree(nav);
  } catch (...) {}
}
} // namespace winhx::internal

int winhx_create_nav_view() {
  NavigationView nav;
  applySystemTheme(nav);
  nav.PaneDisplayMode(NavigationViewPaneDisplayMode::Left);
  nav.IsBackButtonVisible(NavigationViewBackButtonVisible::Collapsed);
  nav.IsSettingsVisible(false);
  nav.OpenPaneLength(236.0);

  bool isWin11 = detectWindowsBuild() >= 22000;
  bool dark = queryUserAccentPalette().systemDark;
  nav.Background(makeBrush(isWin11 ? 0x00000000 : (dark ? 0xFF1C1C22 : 0xFFF3F3F3)));
  fixNavTemplateParts(nav);

  int id = storeObj(nav);
  g_navHandle = id;
  nav.SelectionChanged([id](auto&&, NavigationViewSelectionChangedEventArgs const& args) {
    if (auto item = args.SelectedItem().try_as<NavigationViewItem>()) {
      if (auto tagObj = item.Tag()) {
        std::string tag = hstrToUtf8(unbox_value<hstring>(tagObj));
        emitEvent(id, WINHX_EVT_NAV_CHANGED, tag);
      }
    }
  });
  nav.BackRequested([id](auto&&, NavigationViewBackRequestedEventArgs const&) {
    emitEvent(id, WINHX_EVT_NAV_BACK);
  });
  nav.Loaded([id](auto&&, auto&&) {
    if (auto n = getObj<NavigationView>(id)) fixNavTemplateParts(n);
  });
  return id;
}

static FontIcon makeWinFontIconImpl(const char* glyphUtf8, double size) {
  FontIcon fi;
  fi.RequestedTheme(targetElementTheme());
  const wchar_t* fontName = detectWindowsBuild() >= 22000 ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets";
  fi.FontFamily(FontFamily(fontName));
  if (size > 0) fi.FontSize(size);
  fi.Glyph(toHstr(glyphUtf8));
  return fi;
}

namespace winhx::internal {

FontIcon makeWinFontIcon(const char* glyphUtf8, double size) {
  return makeWinFontIconImpl(glyphUtf8, size);
}

void updateNavTitleBarLayout() {
  if (g_navHandle <= 0) return;
  auto nav = getObj<NavigationView>(g_navHandle);
  if (!nav) return;
  bool hasHeader = nav.Header() != nullptr;
  if (hasHeader) {
    if (auto hfe = nav.Header().try_as<FrameworkElement>()) {
      Thickness m = hfe.Margin();
      m.Top = g_extendTitleBar ? 38.0 : 12.0;
      hfe.Margin(m);
    }
  }
  auto it = g_navContentHosts.find(g_navHandle);
  if (it != g_navContentHosts.end() && it->second) {
    it->second.Padding(Thickness{ 0, (!hasHeader && g_extendTitleBar) ? 36.0 : 0.0, 0, 0 });
  }
}

void clearNavContentHosts() {
  g_navContentHosts.clear();
}

void eraseNavContentHost(int navId) {
  g_navContentHosts.erase(navId);
}

} // namespace winhx::internal

int winhx_create_nav_item(const char* tagUtf8, const char* labelUtf8) {
  NavigationViewItem item;
  item.RequestedTheme(targetElementTheme());
  item.Tag(box_value(toHstr(tagUtf8)));
  item.Content(box_value(toHstr(labelUtf8)));
  AccentPalette pal = queryUserAccentPalette();
  styleNavItem(item, pal.systemDark, pal);
  return storeObj(item);
}

void winhx_nav_item_set_icon(int itemId, const char* glyphUtf8) {
  if (auto item = getObj<NavigationViewItem>(itemId)) {
    item.Icon(makeWinFontIcon(glyphUtf8, 0));
    AccentPalette pal = queryUserAccentPalette();
    styleNavItem(item, pal.systemDark, pal);
  }
}

void winhx_nav_add_item(int navId, int itemId) {
  if (auto nav = getObj<NavigationView>(navId)) {
    if (auto item = getObj<NavigationViewItemBase>(itemId)) nav.MenuItems().Append(item);
  }
}

void winhx_nav_set_content_transition(int navId, int contentId, int transitionType) {
  auto nav = getObj<NavigationView>(navId);
  auto elem = getObj<UIElement>(contentId);
  if (!nav || !elem) return;
  try {
    if (auto fe = elem.try_as<FrameworkElement>()) {
      applySystemTheme(fe);
    }
    if (transitionType == 0) {
      auto it = g_navContentHosts.find(navId);
      if (it != g_navContentHosts.end()) {
        it->second.Content(nullptr);
        g_navContentHosts.erase(it);
      }
      nav.Content(elem);
      return;
    }

    auto it = g_navContentHosts.find(navId);
    ContentControl host{ nullptr };
    if (it != g_navContentHosts.end()) {
      host = it->second;
    } else {
      host = ContentControl();
      applySystemTheme(host);
      host.HorizontalContentAlignment(HorizontalAlignment::Stretch);
      host.VerticalContentAlignment(VerticalAlignment::Stretch);
      host.IsTabStop(false);
      g_navContentHosts[navId] = host;
    }

    TransitionCollection transitions;
    EntranceThemeTransition ett;
    if (transitionType == 1) {
      ett.FromHorizontalOffset(56.0);
      ett.FromVerticalOffset(0.0);
    } else if (transitionType == 2) {
      ett.FromHorizontalOffset(-44.0);
      ett.FromVerticalOffset(0.0);
    } else {
      ett.FromHorizontalOffset(0.0);
      ett.FromVerticalOffset(28.0);
    }
    transitions.Append(ett);
    host.ContentTransitions(transitions);

    if (nav.Content() != host) nav.Content(host);
    if (host.Content() != elem) host.Content(elem);
    updateNavTitleBarLayout();
  } catch (...) {}
}

void winhx_nav_set_back_button(int navId, int visibility, int enabled) {
  auto nav = getObj<NavigationView>(navId);
  if (!nav) return;
  NavigationViewBackButtonVisible vis = NavigationViewBackButtonVisible::Collapsed;
  if (visibility == 1) vis = NavigationViewBackButtonVisible::Visible;
  else if (visibility == 2) vis = NavigationViewBackButtonVisible::Auto;
  nav.IsBackButtonVisible(vis);
  nav.IsBackEnabled(enabled != 0);
  g_navBackVisible = (visibility == 1 || (visibility == 2 && enabled != 0));
  refreshTitleBarDragBounds();
  fixNavTemplateParts(nav);
}

void winhx_nav_set_header(int navId, int headerId) {
  auto nav = getObj<NavigationView>(navId);
  if (!nav) return;
  if (headerId <= 0) {
    nav.Header(nullptr);
    nav.AlwaysShowHeader(false);
    updateNavTitleBarLayout();
    fixNavTemplateParts(nav);
    return;
  }
  if (auto elem = getObj<UIElement>(headerId)) {
    if (auto fe = elem.try_as<FrameworkElement>()) applySystemTheme(fe);
    nav.Header(elem);
    nav.AlwaysShowHeader(true);
    updateNavTitleBarLayout();
    fixNavTemplateParts(nav);
  }
}

void winhx_nav_select_tag(int navId, const char* tagUtf8) {
  auto nav = getObj<NavigationView>(navId);
  if (!nav) return;
  try {
    hstring target = toHstr(tagUtf8);
    for (auto const& obj : nav.MenuItems()) {
      if (auto item = obj.try_as<NavigationViewItem>()) {
        if (item.Tag() && unbox_value<hstring>(item.Tag()) == target) {
          nav.SelectedItem(item);
          break;
        }
      }
    }
  } catch (...) {}
}

void winhx_nav_set_pane_width(int navId, double width) {
  if (auto nav = getObj<NavigationView>(navId)) nav.OpenPaneLength(width);
}

int winhx_create_grid() {
  Grid g;
  g.RequestedTheme(targetElementTheme());
  return storeObj(g);
}

int winhx_create_stack(int vertical, double spacing) {
  StackPanel sp;
  sp.RequestedTheme(targetElementTheme());
  sp.Orientation(vertical ? Orientation::Vertical : Orientation::Horizontal);
  try { sp.Spacing(spacing); } catch (...) {}
  return storeObj(sp);
}

int winhx_create_border() {
  Border b;
  b.RequestedTheme(targetElementTheme());
  return storeObj(b);
}

int winhx_create_scroll_viewer() {
  ScrollViewer sv;
  sv.RequestedTheme(targetElementTheme());
  sv.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
  sv.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
  return storeObj(sv);
}

int winhx_create_text_block(const char* textUtf8) {
  TextBlock tb;
  tb.RequestedTheme(targetElementTheme());
  tb.Text(toHstr(textUtf8));
  tb.TextWrapping(TextWrapping::Wrap);
  return storeObj(tb);
}

int winhx_create_icon(const char* glyphUtf8, double size) {
  return storeObj(makeWinFontIcon(glyphUtf8, size > 0 ? size : 16.0));
}

void winhx_set_icon_glyph(int id, const char* glyphUtf8) {
  if (auto fi = getObj<FontIcon>(id)) {
    fi.Glyph(toHstr(glyphUtf8));
  }
}

void winhx_set_content(int controlId, int childId) {
  auto child = getObj<UIElement>(childId);
  if (!child) return;
  if (auto btn = getObj<Button>(controlId)) {
    if (child.try_as<IconElement>()) {
      btn.Padding(Thickness{ 8, 6, 8, 6 });
    }
    btn.HorizontalContentAlignment(HorizontalAlignment::Center);
    btn.VerticalContentAlignment(VerticalAlignment::Center);
    btn.Content(child);
    if (btn.ReadLocalValue(Control::ForegroundProperty()) != DependencyProperty::UnsetValue()) {
      applyForegroundRecursive(child, btn.Foreground());
    }
    return;
  }
  if (auto cc = getObj<ContentControl>(controlId)) {
    cc.Content(child);
  }
}

namespace winhx::internal {
TextBox makeTextBoxControl(const char* textUtf8, const char* placeholderUtf8, bool multiline, bool readOnly, bool logStyle) {
  TextBox tb;
  tb.RequestedTheme(targetElementTheme());
  tb.BorderThickness(Thickness{ 1, 1, 1, 1 });
  tb.Padding(logStyle ? Thickness{ 10, 8, 10, 8 } : Thickness{ 10, 6, 10, 6 });
  tb.Text(toHstr(textUtf8));
  tb.PlaceholderText(toHstr(placeholderUtf8));
  safeCornerRadius(tb, 4);
  tb.AcceptsReturn(multiline);
  tb.IsReadOnly(readOnly);
  tb.TextWrapping(multiline ? TextWrapping::Wrap : TextWrapping::NoWrap);
  if (multiline) ScrollViewer::SetVerticalScrollBarVisibility(tb, ScrollBarVisibility::Auto);
  if (logStyle) {
    unsigned int bg = queryUserAccentPalette().systemDark ? 0xFF14141A : 0xFFF3F3F6;
    tb.FontFamily(FontFamily(L"Cascadia Mono, Consolas, Courier New"));
    tb.FontSize(12.5);
    tb.Background(makeBrush(bg));
    auto res = tb.Resources();
    setResBrush(res, L"TextControlBackground", bg);
    setResBrush(res, L"TextControlBackgroundPointerOver", bg);
    setResBrush(res, L"TextControlBackgroundFocused", bg);
  } else {
    bool dark = queryUserAccentPalette().systemDark;
    tb.Background(makeBrush(dark ? 0x0FFFFFFF : 0xCCFFFFFF));
    tb.BorderBrush(makeBrush(dark ? 0x18FFFFFF : 0x14000000));
    tb.Foreground(makeBrush(dark ? 0xFFFFFFFF : 0xE4000000));
    try { tb.PlaceholderForeground(makeBrush(dark ? 0x88FFFFFF : 0x7A000000)); } catch (...) {}
  }
  try {
    tb.SelectionHighlightColor(makeBrush(queryUserAccentPalette().accent));
    tb.SelectionFlyout(nullptr);
  } catch (...) {}
  applyWin11TextBoxTemplate(tb);
  return tb;
}
} // namespace winhx::internal

int winhx_create_text_box(const char* textUtf8, const char* placeholderUtf8, int multiline, int readOnly) {
  TextBox tb = makeTextBoxControl(textUtf8, placeholderUtf8, multiline != 0, readOnly != 0, false);
  int id = storeObj(tb);
  tb.TextChanged([id](auto&&, auto&&) {
    if (auto box = getObj<TextBox>(id)) emitEvent(id, WINHX_EVT_TEXT_CHANGED, hstrToUtf8(box.Text()));
  });
  return id;
}

int winhx_create_button(const char* textUtf8, int accent) {
  Button btn;
  btn.RequestedTheme(targetElementTheme());
  btn.Content(box_value(toHstr(textUtf8)));
  safeCornerRadius(btn, 4);
  btn.MinHeight(32.0);
  btn.BorderThickness(Thickness{ 1, 1, 1, 1 });
  btn.Padding(Thickness{ 12, 6, 12, 6 });
  btn.HorizontalContentAlignment(HorizontalAlignment::Center);
  btn.VerticalContentAlignment(VerticalAlignment::Center);
  if (accent == 1) {
    applyAccentButtonBrushes(btn, queryUserAccentPalette());
  } else if (accent == 2) {
    applyButtonBrushes(btn, 0xFFD13438, 0xFFE04B4F, 0xFFB0262A, 0xFFFFFFFF);
  } else {
    applyStandardButtonBrushes(btn, queryUserAccentPalette().systemDark);
  }
  int id = storeObj(btn);
  if (accent == 1) g_accentButtons.push_back(id);
  else if (accent == 0) g_standardButtons.push_back(id);
  btn.Click([id](auto&&, auto&&) { emitEvent(id, WINHX_EVT_CLICK); });
  return id;
}

int winhx_create_toggle(const char* labelUtf8, int checked) {
  ToggleSwitch ts;
  ts.RequestedTheme(targetElementTheme());
  ts.Background(makeBrush(0x00000000));
  ts.Foreground(makeBrush(queryUserAccentPalette().systemDark ? 0xFFFFFFFFu : 0xE4000000u));
  ts.OnContent(box_value(toHstr(labelUtf8)));
  ts.OffContent(box_value(toHstr(labelUtf8)));
  ts.IsOn(checked != 0);
  int id = storeObj(ts);
  ts.Toggled([id](auto&&, auto&&) {
    if (auto t = getObj<ToggleSwitch>(id)) emitEvent(id, WINHX_EVT_TOGGLE, t.IsOn() ? "1" : "0");
  });
  return id;
}

int winhx_create_checkbox(const char* labelUtf8, int checked) {
  CheckBox cb;
  cb.RequestedTheme(targetElementTheme());
  cb.Background(makeBrush(0x00000000));
  cb.BorderBrush(makeBrush(0x00000000));
  cb.Foreground(makeBrush(queryUserAccentPalette().systemDark ? 0xFFFFFFFFu : 0xE4000000u));
  cb.MinWidth(0);
  cb.Padding(Thickness{ 8, 0, 0, 0 });
  cb.Content(box_value(toHstr(labelUtf8)));
  applyWin11CheckBoxTemplate(cb);
  cb.IsChecked(checked != 0);
  int id = storeObj(cb);
  cb.Checked([id](auto&&, auto&&) { emitEvent(id, WINHX_EVT_CHECKBOX, "1"); });
  cb.Unchecked([id](auto&&, auto&&) { emitEvent(id, WINHX_EVT_CHECKBOX, "0"); });
  return id;
}

static void stylePopupBorderTree(DependencyObject const& root) {
  if (!root) return;
  if (auto br = root.try_as<Border>()) {
    bool dark = queryUserAccentPalette().systemDark;
    br.Background(makeBrush(dark ? 0xFF2C2C2C : 0xFFF9F9F9));
    br.BorderBrush(makeBrush(dark ? 0x1FFFFFFF : 0x14000000));
    br.BorderThickness(Thickness{ 1, 1, 1, 1 });
    br.CornerRadius(CornerRadius{ 8, 8, 8, 8 });
    br.Padding(Thickness{ 0, 4, 0, 4 });
    return;
  }
  int count = VisualTreeHelper::GetChildrenCount(root);
  for (int i = 0; i < count; ++i) {
    stylePopupBorderTree(VisualTreeHelper::GetChild(root, i));
  }
}

int winhx_create_combo() {
  ComboBox cb;
  bool dark = queryUserAccentPalette().systemDark;
  cb.RequestedTheme(targetElementTheme());
  cb.Background(makeBrush(dark ? 0x0FFFFFFF : 0xCCFFFFFF));
  cb.BorderBrush(makeBrush(dark ? 0x18FFFFFF : 0x14000000));
  cb.Foreground(makeBrush(dark ? 0xFFFFFFFF : 0xE4000000));
  cb.BorderThickness(Thickness{ 1, 1, 1, 1 });
  safeCornerRadius(cb, 4);
  applyWin11ComboBoxStyle(cb);
  int id = storeObj(cb);
  cb.DropDownOpened([id](auto&&, auto&&) {
    auto c = getObj<ComboBox>(id);
    if (!c) return;
    try {
      ElementTheme t = targetElementTheme();
      AccentPalette pal = queryUserAccentPalette();
      bool dark = pal.systemDark;
      unsigned int fgPri = dark ? 0xFFFFFFFFu : 0xE4000000u;
      unsigned int fgDis = dark ? 0x5DFFFFFFu : 0x5C000000u;
      unsigned int acc = dark ? pal.light2 : pal.dark1;
      auto fgBrush = makeBrush(fgPri);
      auto applyComboItemRes = [&](ResourceDictionary const& r) {
        const struct { const wchar_t* key; unsigned int val; } entries[] = {
          { L"ComboBoxItemForeground", fgPri },
          { L"ComboBoxItemForegroundPointerOver", fgPri },
          { L"ComboBoxItemForegroundPressed", dark ? 0xD8FFFFFFu : 0x9E000000u },
          { L"ComboBoxItemForegroundDisabled", fgDis },
          { L"ComboBoxItemForegroundSelected", fgPri },
          { L"ComboBoxItemForegroundSelectedUnfocused", fgPri },
          { L"ComboBoxItemForegroundSelectedPointerOver", fgPri },
          { L"ComboBoxItemForegroundSelectedPressed", dark ? 0xE6FFFFFFu : 0x9E000000u },
          { L"ComboBoxItemBackgroundPointerOver", dark ? 0x14FFFFFFu : 0x0A000000u },
          { L"ComboBoxItemBackgroundPressed", dark ? 0x0CFFFFFFu : 0x06000000u },
          { L"ComboBoxItemBackgroundSelected", dark ? 0x1CFFFFFFu : 0x0D000000u },
          { L"ComboBoxItemBackgroundSelectedUnfocused", dark ? 0x1AFFFFFFu : 0x0A000000u },
          { L"ComboBoxItemBackgroundSelectedPointerOver", dark ? 0x24FFFFFFu : 0x12000000u },
          { L"ComboBoxItemBackgroundSelectedPressed", dark ? 0x14FFFFFFu : 0x08000000u },
          { L"ComboBoxItemPillFill", acc },
        };
        for (auto const& e : entries) setResBrush(r, e.key, e.val);
      };
      if (auto xr = c.XamlRoot()) {
        for (auto const& popup : VisualTreeHelper::GetOpenPopupsForXamlRoot(xr)) {
          popup.RequestedTheme(t);
          if (auto child = popup.Child().try_as<FrameworkElement>()) {
            child.RequestedTheme(t);
            applyComboItemRes(child.Resources());
            stylePopupBorderTree(child);
          }
        }
      }
      uint32_t n = c.Items().Size();
      for (uint32_t i = 0; i < n; ++i) {
        if (auto item = c.ContainerFromIndex((int32_t)i).try_as<ComboBoxItem>()) {
          item.RequestedTheme(t);
          item.Foreground(fgBrush);
          applyComboItemRes(item.Resources());
          item.FontFamily(c.FontFamily());
          item.FontSize(c.FontSize());
        }
      }
    } catch (...) {}
  });
  cb.SelectionChanged([id](auto&&, auto&&) {
    if (auto c = getObj<ComboBox>(id)) emitEvent(id, WINHX_EVT_COMBO_CHANGED, std::to_string(c.SelectedIndex()));
  });
  return id;
}

int winhx_create_progress_bar() {
  ProgressBar pb;
  AccentPalette pal = queryUserAccentPalette();
  pb.RequestedTheme(targetElementTheme());
  pb.Foreground(makeBrush(pal.systemDark ? pal.light2 : pal.dark1));
  pb.Background(makeBrush(pal.systemDark ? 0x2EFFFFFFu : 0x22000000u));
  pb.Minimum(0.0);
  pb.Maximum(100.0);
  pb.Value(0.0);
  pb.Height(4.0);
  safeCornerRadius(pb, 2);
  applyWin11ProgressTemplate(pb);
  return storeObj(pb);
}

int winhx_create_slider(double minVal, double maxVal, double val, double step) {
  Slider sl;
  AccentPalette pal = queryUserAccentPalette();
  unsigned int acc = pal.systemDark ? pal.light2 : pal.dark1;
  sl.RequestedTheme(targetElementTheme());
  sl.Foreground(makeBrush(acc));
  setResBrush(sl.Resources(), L"SliderTrackValueFill", acc);
  setResBrush(sl.Resources(), L"SliderThumbBackground", acc);
  sl.Minimum(minVal);
  sl.Maximum(maxVal);
  sl.Value(val);
  if (step > 0) sl.StepFrequency(step);
  safeCornerRadius(sl, 4);
  applyWin11SliderTemplate(sl);
  int id = storeObj(sl);
  sl.ValueChanged([id](auto&&, RangeBaseValueChangedEventArgs const& args) {
    emitEvent(id, WINHX_EVT_SLIDER_CHANGED, std::to_string(args.NewValue()));
  });
  return id;
}

int winhx_create_canvas(double width, double height, unsigned int bgArgb) {
  Canvas c;
  c.Width(width);
  c.Height(height);
  c.Background(makeBrush(bgArgb));
  return storeObj(c);
}

int winhx_create_rect(double x, double y, double w, double h, unsigned int fillArgb) {
  Shapes::Rectangle r;
  r.Width(w);
  r.Height(h);
  r.Fill(makeBrush(fillArgb));
  Canvas::SetLeft(r, x);
  Canvas::SetTop(r, y);
  return storeObj(r);
}

void winhx_panel_add(int panelId, int childId) {
  if (auto p = getObj<Panel>(panelId)) {
    if (auto c = getObj<UIElement>(childId)) p.Children().Append(c);
  }
}

void winhx_panel_clear(int panelId) {
  if (auto p = getObj<Panel>(panelId)) p.Children().Clear();
}

void winhx_border_set_child(int borderId, int childId) {
  if (auto b = getObj<Border>(borderId)) {
    if (auto c = getObj<UIElement>(childId)) b.Child(c);
  }
}

void winhx_scroll_set_content(int scrollId, int childId) {
  if (auto sv = getObj<ScrollViewer>(scrollId)) {
    if (auto c = getObj<UIElement>(childId)) sv.Content(c);
  }
}

void winhx_grid_add_col(int gridId, double px, int star) {
  if (auto g = getObj<Grid>(gridId)) {
    ColumnDefinition cd;
    cd.Width(GridLength{ px, star ? GridUnitType::Star : (px <= 0 ? GridUnitType::Auto : GridUnitType::Pixel) });
    g.ColumnDefinitions().Append(cd);
  }
}

void winhx_grid_add_row(int gridId, double px, int star) {
  if (auto g = getObj<Grid>(gridId)) {
    RowDefinition rd;
    rd.Height(GridLength{ px, star ? GridUnitType::Star : (px <= 0 ? GridUnitType::Auto : GridUnitType::Pixel) });
    g.RowDefinitions().Append(rd);
  }
}

void winhx_grid_set_cell(int childId, int row, int col, int rowSpan, int colSpan) {
  if (auto fe = getObj<FrameworkElement>(childId)) {
    Grid::SetRow(fe, row);
    Grid::SetColumn(fe, col);
    if (rowSpan > 1) Grid::SetRowSpan(fe, rowSpan);
    if (colSpan > 1) Grid::SetColumnSpan(fe, colSpan);
  }
}

void winhx_set_text(int id, const char* textUtf8) {
  hstring hs = toHstr(textUtf8);
  if (auto tb = getObj<TextBlock>(id)) { tb.Text(hs); return; }
  if (auto box = getObj<TextBox>(id)) { box.Text(hs); return; }
  if (auto btn = getObj<Button>(id)) { btn.Content(box_value(hs)); return; }
  if (auto cb = getObj<CheckBox>(id)) { cb.Content(box_value(hs)); return; }
}

const char* winhx_get_text(int id) {
  if (auto box = getObj<TextBox>(id)) {
    g_tempStr = hstrToUtf8(box.Text());
    return g_tempStr.c_str();
  }
  if (auto tb = getObj<TextBlock>(id)) {
    g_tempStr = hstrToUtf8(tb.Text());
    return g_tempStr.c_str();
  }
  return "";
}

void winhx_set_toggle(int id, int checked) {
  if (auto ts = getObj<ToggleSwitch>(id)) ts.IsOn(checked != 0);
}

int winhx_get_toggle(int id) {
  auto ts = getObj<ToggleSwitch>(id);
  return (ts && ts.IsOn()) ? 1 : 0;
}

void winhx_set_checkbox(int id, int checked) {
  if (auto cb = getObj<CheckBox>(id)) cb.IsChecked(checked != 0);
}

int winhx_get_checkbox(int id) {
  auto cb = getObj<CheckBox>(id);
  if (!cb) return 0;
  auto v = cb.IsChecked();
  return (v && v.Value()) ? 1 : 0;
}

void winhx_combo_clear(int id) {
  if (auto cb = getObj<ComboBox>(id)) cb.Items().Clear();
}

void winhx_combo_add(int id, const char* itemUtf8) {
  if (auto cb = getObj<ComboBox>(id)) cb.Items().Append(box_value(toHstr(itemUtf8)));
}

void winhx_combo_select(int id, int index) {
  if (auto cb = getObj<ComboBox>(id)) cb.SelectedIndex(index);
}

int winhx_combo_selected(int id) {
  auto cb = getObj<ComboBox>(id);
  return cb ? cb.SelectedIndex() : -1;
}

void winhx_set_progress(int id, double value01) {
  if (auto pb = getObj<ProgressBar>(id)) pb.Value(value01 * 100.0);
}

void winhx_set_slider(int id, double value) {
  if (auto sl = getObj<Slider>(id)) sl.Value(value);
}

double winhx_get_slider(int id) {
  auto sl = getObj<Slider>(id);
  return sl ? sl.Value() : 0.0;
}
