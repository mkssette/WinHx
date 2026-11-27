#include "winhx_internal.h"

using namespace winhx::internal;

int winhx_create_nav_view() {
  NavigationView nav;
  nav.RequestedTheme(ElementTheme::Dark);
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
  return id;
}

static FontIcon makeWinFontIcon(const char* glyphUtf8, double size) {
  FontIcon fi;
  fi.RequestedTheme(ElementTheme::Dark);
  const wchar_t* fontName = detectWindowsBuild() >= 22000 ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets";
  fi.FontFamily(FontFamily(fontName));
  if (size > 0) fi.FontSize(size);
  fi.Glyph(toHstr(glyphUtf8));
  return fi;
}

int winhx_create_nav_item(const char* tagUtf8, const char* labelUtf8) {
  NavigationViewItem item;
  item.RequestedTheme(ElementTheme::Dark);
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
  if (auto nav = getObj<NavigationView>(navId)) {
    if (auto elem = getObj<UIElement>(contentId)) {
      try { nav.Content(elem); } catch (...) {}
    }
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
  return storeObj(g);
}

int winhx_create_stack(int vertical, double spacing) {
  StackPanel sp;
  sp.Orientation(vertical ? Orientation::Vertical : Orientation::Horizontal);
  try { sp.Spacing(spacing); } catch (...) {}
  return storeObj(sp);
}

int winhx_create_border() {
  Border b;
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
    res.Insert(box_value(L"ButtonForeground"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"ButtonForegroundPointerOver"), makeBrush(0xFFFFFFFF));
    res.Insert(box_value(L"ButtonBorderBrush"), makeBrush(0x28FFFFFF));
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

int winhx_create_combo() {
  ComboBox cb;
  cb.RequestedTheme(ElementTheme::Dark);
  cb.Foreground(makeBrush(0xFFFFFFFF));
  safeCornerRadius(cb, 4);
  int id = storeObj(cb);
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
