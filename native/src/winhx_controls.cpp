#include "winhx_internal.h"

using namespace winhx::internal;

static std::unordered_map<int, ContentControl> g_navContentHosts;

static void styleNavChromeButton(Control const& ctrl) {
  if (!ctrl) return;
  ctrl.RequestedTheme(ElementTheme::Dark);
  auto fg = makeBrush(0xE8FFFFFF);
  ctrl.Foreground(fg);
  auto res = ctrl.Resources();
  res.Insert(box_value(L"ButtonForeground"), fg);
  res.Insert(box_value(L"ButtonForegroundPointerOver"), makeBrush(0xFFFFFFFF));
  res.Insert(box_value(L"ButtonForegroundPressed"), makeBrush(0xD0FFFFFF));
  res.Insert(box_value(L"NavigationViewButtonForeground"), fg);
  res.Insert(box_value(L"NavigationViewButtonForegroundPointerOver"), makeBrush(0xFFFFFFFF));
  res.Insert(box_value(L"NavigationViewBackButtonForeground"), fg);
  if (auto cc = ctrl.try_as<ContentControl>()) {
    applyForegroundRecursive(cc.Content(), fg);
  }
}

static void walkNavVisualTree(DependencyObject const& root) {
  if (!root) return;
  int count = VisualTreeHelper::GetChildrenCount(root);
  for (int i = 0; i < count; ++i) {
    auto child = VisualTreeHelper::GetChild(root, i);
    if (auto fe = child.try_as<FrameworkElement>()) {
      hstring name = fe.Name();
      if (name == L"TogglePaneButton" || name == L"NavigationViewBackButton") {
        if (auto ctrl = fe.try_as<Control>()) styleNavChromeButton(ctrl);
      } else if (name == L"PaneTitleTextBlock") {
        if (auto tb = fe.try_as<TextBlock>()) {
          tb.RequestedTheme(ElementTheme::Dark);
          tb.Foreground(makeBrush(0xFFFFFFFF));
        }
      }
    }
    walkNavVisualTree(child);
  }
}

namespace winhx::internal {
void fixNavTemplateParts(NavigationView const& nav) {
  if (!nav) return;
  try {
    nav.RequestedTheme(ElementTheme::Dark);
    for (auto const& obj : nav.MenuItems()) {
      if (auto item = obj.try_as<NavigationViewItem>()) {
        item.RequestedTheme(ElementTheme::Dark);
        item.Foreground(makeBrush(0xE8FFFFFF));
      }
    }
    walkNavVisualTree(nav);
  } catch (...) {}
}
} // namespace winhx::internal

int winhx_create_nav_view() {
  NavigationView nav;
  guardDarkTheme(nav);
  nav.PaneDisplayMode(NavigationViewPaneDisplayMode::Left);
  nav.IsBackButtonVisible(NavigationViewBackButtonVisible::Collapsed);
  nav.IsSettingsVisible(false);
  nav.OpenPaneLength(236.0);

  try {
    bool isWin11 = detectWindowsBuild() >= 22000;
    Brush paneBrush = isWin11
      ? makeBrush(0x30181820)
      : makeAcrylicBrush(0xFF1C1C24, 0.78, false);
    auto res = nav.Resources();
    res.Insert(box_value(L"NavigationViewExpandedPaneBackground"), paneBrush);
    res.Insert(box_value(L"NavigationViewDefaultPaneBackground"), paneBrush);
    res.Insert(box_value(L"NavigationViewTopPaneBackground"), paneBrush);

    if (isWin11) {
      nav.Background(makeBrush(0xD0202026));
    } else {
      nav.Background(makeBrush(0xFF1C1C22));
    }
  } catch (...) {
    nav.Background(makeBrush(0xFF18181D));
  }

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
  fi.RequestedTheme(ElementTheme::Dark);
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

} // namespace winhx::internal

int winhx_create_nav_item(const char* tagUtf8, const char* labelUtf8) {
  NavigationViewItem item;
  item.RequestedTheme(ElementTheme::Dark);
  item.Foreground(makeBrush(0xE8FFFFFF));
  item.Tag(box_value(toHstr(tagUtf8)));
  item.Content(box_value(toHstr(labelUtf8)));
  return storeObj(item);
}

void winhx_nav_item_set_icon(int itemId, const char* glyphUtf8) {
  if (auto item = getObj<NavigationViewItem>(itemId)) {
    item.Icon(makeWinFontIcon(glyphUtf8, 0));
  }
}

void winhx_nav_add_item(int navId, int itemId) {
  if (auto nav = getObj<NavigationView>(navId)) {
    if (auto item = getObj<NavigationViewItemBase>(itemId)) nav.MenuItems().Append(item);
  }
}

void winhx_nav_set_content(int navId, int contentId) {
  winhx_nav_set_content_transition(navId, contentId, 3);
}

void winhx_nav_set_content_transition(int navId, int contentId, int transitionType) {
  auto nav = getObj<NavigationView>(navId);
  auto elem = getObj<UIElement>(contentId);
  if (!nav || !elem) return;
  try {
    if (auto fe = elem.try_as<FrameworkElement>()) {
      guardDarkTheme(fe);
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
      guardDarkTheme(host);
      host.Foreground(makeBrush(0xFFFFFFFF));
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
    if (auto fe = elem.try_as<FrameworkElement>()) guardDarkTheme(fe);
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
  g.RequestedTheme(ElementTheme::Dark);
  return storeObj(g);
}

int winhx_create_stack(int vertical, double spacing) {
  StackPanel sp;
  sp.RequestedTheme(ElementTheme::Dark);
  sp.Orientation(vertical ? Orientation::Vertical : Orientation::Horizontal);
  try { sp.Spacing(spacing); } catch (...) {}
  return storeObj(sp);
}

int winhx_create_border() {
  Border b;
  b.RequestedTheme(ElementTheme::Dark);
  return storeObj(b);
}

int winhx_create_scroll_viewer() {
  ScrollViewer sv;
  sv.RequestedTheme(ElementTheme::Dark);
  sv.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
  sv.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
  return storeObj(sv);
}

int winhx_create_text_block(const char* textUtf8) {
  TextBlock tb;
  tb.RequestedTheme(ElementTheme::Dark);
  tb.Text(toHstr(textUtf8));
  tb.Foreground(makeBrush(0xFFFFFFFF));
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

int winhx_create_text_box(const char* textUtf8, const char* placeholderUtf8, int multiline, int readOnly) {
  TextBox tb;
  tb.RequestedTheme(ElementTheme::Dark);
  tb.Background(makeBrush(0x10FFFFFF));
  tb.BorderBrush(makeBrush(0x24FFFFFF));
  tb.Foreground(makeBrush(0xFFFFFFFF));
  tb.BorderThickness(Thickness{ 1, 1, 1, 1 });
  tb.Padding(Thickness{ 10, 6, 10, 6 });
  tb.Text(toHstr(textUtf8));
  tb.PlaceholderText(toHstr(placeholderUtf8));
  safeCornerRadius(tb, 4);
  tb.AcceptsReturn(multiline != 0);
  tb.IsReadOnly(readOnly != 0);
  tb.TextWrapping(multiline ? TextWrapping::Wrap : TextWrapping::NoWrap);
  if (multiline) ScrollViewer::SetVerticalScrollBarVisibility(tb, ScrollBarVisibility::Auto);
  try {
    AccentPalette pal = queryUserAccentPalette();
    auto res = tb.Resources();
    res.Insert(box_value(L"TextControlBackground"), makeBrush(0x10FFFFFF));
    res.Insert(box_value(L"TextControlBackgroundPointerOver"), makeBrush(0x18FFFFFF));
    res.Insert(box_value(L"TextControlBackgroundFocused"), makeBrush(0xE614141A));
    res.Insert(box_value(L"TextControlBackgroundDisabled"), makeBrush(0x08FFFFFF));
    res.Insert(box_value(L"TextControlForeground"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"TextControlForegroundPointerOver"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"TextControlForegroundFocused"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"TextControlForegroundDisabled"), makeBrush(0x66FFFFFF));
    res.Insert(box_value(L"TextControlBorderBrush"), makeBrush(0x24FFFFFF));
    res.Insert(box_value(L"TextControlBorderBrushPointerOver"), makeBrush(0x38FFFFFF));
    res.Insert(box_value(L"TextControlBorderBrushFocused"), makeBrush(pal.light2));
    res.Insert(box_value(L"TextControlBorderBrushDisabled"), makeBrush(0x14FFFFFF));
    res.Insert(box_value(L"TextControlBottomLine"), makeBrush(0x72FFFFFF));
    res.Insert(box_value(L"SystemControlForegroundChromeBlackHighBrush"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"SystemControlBackgroundChromeWhiteBrush"), makeBrush(0xE614141A));
  } catch (...) {}
  applyWin11TextBoxTemplate(tb);
  int id = storeObj(tb);
  tb.TextChanged([id](auto&&, auto&&) {
    if (auto box = getObj<TextBox>(id)) emitEvent(id, WINHX_EVT_TEXT_CHANGED, hstrToUtf8(box.Text()));
  });
  return id;
}

int winhx_create_button(const char* textUtf8, int accent) {
  Button btn;
  btn.RequestedTheme(ElementTheme::Dark);
  btn.Content(box_value(toHstr(textUtf8)));
  safeCornerRadius(btn, 4);
  btn.BorderThickness(Thickness{ 1, 1, 1, 1 });
  btn.Padding(Thickness{ 12, 6, 12, 6 });
  btn.HorizontalContentAlignment(HorizontalAlignment::Center);
  btn.VerticalContentAlignment(VerticalAlignment::Center);
  if (accent == 1) {
    applyAccentButtonBrushes(btn, queryUserAccentPalette());
  } else if (accent == 2) {
    auto res = btn.Resources();
    btn.Background(makeBrush(0xFFD13438));
    btn.Foreground(makeBrush(0xFFFFFFFF));
    btn.BorderBrush(makeBrush(0x28FFFFFF));
    res.Insert(box_value(L"ButtonBackground"), makeBrush(0xFFD13438));
    res.Insert(box_value(L"ButtonBackgroundPointerOver"), makeBrush(0xFFE04B4F));
    res.Insert(box_value(L"ButtonBackgroundPressed"), makeBrush(0xFFB0262A));
    res.Insert(box_value(L"ButtonBackgroundDisabled"), makeBrush(0x55D13438));
    res.Insert(box_value(L"ButtonForeground"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"ButtonForegroundPointerOver"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"ButtonForegroundDisabled"), makeBrush(0x88FFFFFF));
    res.Insert(box_value(L"ButtonBorderBrush"), makeBrush(0x28FFFFFF));
  } else {
    auto res = btn.Resources();
    btn.Background(makeBrush(0x12FFFFFF));
    btn.Foreground(makeBrush(0xFFFFFFFF));
    btn.BorderBrush(makeBrush(0x22FFFFFF));
    res.Insert(box_value(L"ButtonBackground"), makeBrush(0x12FFFFFF));
    res.Insert(box_value(L"ButtonBackgroundPointerOver"), makeBrush(0x1BFFFFFF));
    res.Insert(box_value(L"ButtonBackgroundPressed"), makeBrush(0x0CFFFFFF));
    res.Insert(box_value(L"ButtonBackgroundDisabled"), makeBrush(0x08FFFFFF));
    res.Insert(box_value(L"ButtonForeground"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"ButtonForegroundPointerOver"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"ButtonForegroundPressed"), makeBrush(0xD0FFFFFF));
    res.Insert(box_value(L"ButtonForegroundDisabled"), makeBrush(0x5DFFFFFF));
    res.Insert(box_value(L"ButtonBorderBrush"), makeBrush(0x22FFFFFF));
    res.Insert(box_value(L"ButtonBorderBrushPointerOver"), makeBrush(0x36FFFFFF));
    res.Insert(box_value(L"ButtonBorderBrushPressed"), makeBrush(0x18FFFFFF));
    res.Insert(box_value(L"ButtonBorderBrushDisabled"), makeBrush(0x14FFFFFF));
  }
  int id = storeObj(btn);
  if (accent == 1) g_accentButtons.push_back(id);
  btn.Click([id](auto&&, auto&&) { emitEvent(id, WINHX_EVT_CLICK); });
  return id;
}

int winhx_create_toggle(const char* labelUtf8, int checked) {
  ToggleSwitch ts;
  ts.RequestedTheme(ElementTheme::Dark);
  ts.Background(makeBrush(0x00000000));
  ts.Foreground(makeBrush(0xFFFFFFFF));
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
  cb.RequestedTheme(ElementTheme::Dark);
  cb.Background(makeBrush(0x00000000));
  cb.BorderBrush(makeBrush(0x00000000));
  cb.Foreground(makeBrush(0xFFFFFFFF));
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
    br.Background(makeBrush(0xFF282830));
    br.BorderBrush(makeBrush(0x30FFFFFF));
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
  cb.RequestedTheme(ElementTheme::Dark);
  cb.Background(makeBrush(0x12FFFFFF));
  cb.BorderBrush(makeBrush(0x22FFFFFF));
  cb.BorderThickness(Thickness{ 1, 1, 1, 1 });
  cb.Foreground(makeBrush(0xFFFFFFFF));
  safeCornerRadius(cb, 4);
  applyWin11ComboBoxStyle(cb);
  try {
    AccentPalette pal = queryUserAccentPalette();
    auto res = cb.Resources();
    res.Insert(box_value(L"ComboBoxBackground"), makeBrush(0x12FFFFFF));
    res.Insert(box_value(L"ComboBoxBackgroundPointerOver"), makeBrush(0x1BFFFFFF));
    res.Insert(box_value(L"ComboBoxBackgroundPressed"), makeBrush(0x0CFFFFFF));
    res.Insert(box_value(L"ComboBoxBackgroundFocused"), makeBrush(0x18FFFFFF));
    res.Insert(box_value(L"ComboBoxBackgroundDisabled"), makeBrush(0x08FFFFFF));
    res.Insert(box_value(L"ComboBoxBorderBrush"), makeBrush(0x22FFFFFF));
    res.Insert(box_value(L"ComboBoxBorderBrushPointerOver"), makeBrush(0x36FFFFFF));
    res.Insert(box_value(L"ComboBoxBorderBrushFocused"), makeBrush(pal.light2));
    res.Insert(box_value(L"ComboBoxBorderBrushDisabled"), makeBrush(0x14FFFFFF));
    res.Insert(box_value(L"ComboBoxForeground"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"ComboBoxForegroundFocused"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"ComboBoxForegroundDisabled"), makeBrush(0x66FFFFFF));
    res.Insert(box_value(L"ComboBoxDropDownBackground"), makeBrush(0xFF282830));
    res.Insert(box_value(L"ComboBoxDropDownBorderBrush"), makeBrush(0x30FFFFFF));
    res.Insert(box_value(L"ComboBoxItemPillFill"), makeBrush(pal.light2));
  } catch (...) {}
  int id = storeObj(cb);
  cb.DropDownOpened([id](auto&&, auto&&) {
    auto c = getObj<ComboBox>(id);
    if (!c) return;
    try {
      if (auto xr = c.XamlRoot()) {
        for (auto const& popup : VisualTreeHelper::GetOpenPopupsForXamlRoot(xr)) {
          popup.RequestedTheme(ElementTheme::Dark);
          applyWin11ThemeResources(popup);
          if (auto child = popup.Child().try_as<FrameworkElement>()) {
            child.RequestedTheme(ElementTheme::Dark);
            applyWin11ThemeResources(child);
            stylePopupBorderTree(child);
          }
        }
      }
      uint32_t n = c.Items().Size();
      for (uint32_t i = 0; i < n; ++i) {
        if (auto item = c.ContainerFromIndex((int32_t)i).try_as<ComboBoxItem>()) {
          item.RequestedTheme(ElementTheme::Dark);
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
  pb.RequestedTheme(ElementTheme::Dark);
  pb.Minimum(0.0);
  pb.Maximum(100.0);
  pb.Value(0.0);
  pb.Height(4.0);
  safeCornerRadius(pb, 2);
  AccentPalette pal = queryUserAccentPalette();
  pb.Background(makeBrush(0x38FFFFFF));
  pb.Foreground(makeBrush(pal.light2));
  applyWin11ProgressTemplate(pb);
  return storeObj(pb);
}

int winhx_create_slider(double minVal, double maxVal, double val, double step) {
  Slider sl;
  sl.RequestedTheme(ElementTheme::Dark);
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
