#include "winhx_internal.h"

namespace winhx::internal {

WinHxEventCallback g_callback = nullptr;
HWND g_mainHwnd = nullptr;
HWND g_xamlHwnd = nullptr;
DesktopWindowXamlSource g_xamlSource{ nullptr };
FrameworkElement g_rootElem{ nullptr };
int g_rootHandle = 0;
int g_backdropMode = 1;
int g_themeMode = 0;
int g_navHandle = 0;
bool g_extendTitleBar = false;
bool g_navBackVisible = false;
std::vector<int> g_accentButtons;
std::vector<int> g_standardButtons;
std::unordered_map<int, IInspectable> g_objects;
std::unordered_set<int> g_customFontIds;
std::string g_defaultFontFamily;
double g_defaultFontSize = -1.0;
std::string g_tempStr;
static std::unordered_map<std::string, std::string> g_fontCache;

static bool g_initialized = false;
static ULONG_PTR g_gdiplusToken = 0;
static WindowsXamlManager g_xamlManager{ nullptr };
static int g_nextHandle = 1;
static int g_winBuild = 0;
static int g_minW = 0;
static int g_minH = 0;
static int g_maxW = 0;
static int g_maxH = 0;
static bool g_wasMinimized = false;
static bool g_canResize = true;
static bool g_canMaximize = true;
static std::wstring g_windowTitle;
static UIElement g_userRoot{ nullptr };
static Grid g_titleHost{ nullptr };
static Grid g_titleBar{ nullptr };
static StackPanel g_overlayHost{ nullptr };
static Button g_maxBtn{ nullptr };
static FontIcon g_maxGlyph{ nullptr };

int detectWindowsBuild() {
  if (g_winBuild > 0) return g_winBuild;
  typedef LONG (WINAPI *RtlGetVersionFn)(PRTL_OSVERSIONINFOW);
  HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
  if (ntdll) {
    auto fn = reinterpret_cast<RtlGetVersionFn>(GetProcAddress(ntdll, "RtlGetVersion"));
    if (fn) {
      RTL_OSVERSIONINFOW rovi{};
      rovi.dwOSVersionInfoSize = sizeof(rovi);
      if (fn(&rovi) == 0) {
        g_winBuild = (int)rovi.dwBuildNumber;
        return g_winBuild;
      }
    }
  }
  g_winBuild = 19041;
  return g_winBuild;
}

std::wstring toWide(const char* utf8) {
  if (!utf8 || !utf8[0]) return L"";
  int len = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, nullptr, 0);
  if (len <= 1) return L"";
  std::wstring out(len - 1, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8, -1, &out[0], len);
  return out;
}

std::string toUtf8(const std::wstring& wide) {
  if (wide.empty()) return "";
  int len = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
  if (len <= 0) return "";
  std::string out(len, '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), &out[0], len, nullptr, nullptr);
  return out;
}

std::string hstrToUtf8(const hstring& s) {
  if (s.empty()) return "";
  int len = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
  if (len <= 0) return "";
  std::string out(len, '\0');
  WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], len, nullptr, nullptr);
  return out;
}

int storeObj(const IInspectable& obj) {
  if (!obj) return 0;
  applyDefaultFont(obj);
  int id = g_nextHandle++;
  g_objects[id] = obj;
  return id;
}

Color argbColor(unsigned int argb) {
  return ColorHelper::FromArgb(
    (uint8_t)((argb >> 24) & 0xFF),
    (uint8_t)((argb >> 16) & 0xFF),
    (uint8_t)((argb >> 8) & 0xFF),
    (uint8_t)(argb & 0xFF)
  );
}

SolidColorBrush makeBrush(unsigned int argb) {
  return SolidColorBrush(argbColor(argb));
}

void emitEvent(int id, int type, const std::string& payload) {
  if (g_callback) {
    g_callback(id, type, payload.c_str());
  }
}

static void getFrameMetrics(HWND hwnd, int& cx, int& cy) {
  UINT dpi = GetDpiForWindow(hwnd);
  if (dpi == 0) dpi = 96;
  cx = GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
  cy = GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
}

static void syncXamlHostPos(HWND hwnd) {
  if (!hwnd || !g_xamlHwnd) return;
  RECT rc{};
  GetClientRect(hwnd, &rc);
  int w = rc.right - rc.left;
  int h = rc.bottom - rc.top;
  if (w <= 0 || h <= 0) return;
  SetWindowPos(g_xamlHwnd, nullptr, 0, 0, w, h, SWP_SHOWWINDOW | SWP_NOZORDER);
}

static bool g_draggingWindow = false;
static bool g_dragStartedMove = false;
static POINT g_dragStartCursor{};
static POINT g_dragStartWinPos{};

static int getTitleLeftGuard() {
  if (g_navHandle <= 0) return 0;
  return g_navBackVisible ? 92 : 48;
}

static void updateMaxButtonState() {
  if (g_maxGlyph && g_mainHwnd) {
    g_maxGlyph.Glyph(IsZoomed(g_mainHwnd) ? L"\uE923" : L"\uE922");
  }
  if (g_maxBtn) {
    g_maxBtn.IsEnabled(g_canMaximize);
    g_maxBtn.Opacity(g_canMaximize ? 1.0 : 0.35);
  }
}

static void styleCaptionButton(Button const& btn, bool isClose) {
  bool dark = queryUserAccentPalette().systemDark;
  unsigned int fg = dark ? 0xE8FFFFFF : 0xE4000000;
  unsigned int fgOver = isClose ? 0xFFFFFFFF : (dark ? 0xFFFFFFFF : 0xFF000000);
  unsigned int fgDis = dark ? 0x66FFFFFF : 0x5C000000;
  unsigned int over = isClose ? 0xFFC42B1C : (dark ? 0x18FFFFFF : 0x0F000000);
  unsigned int pressed = isClose ? 0xFFE04A3B : (dark ? 0x0EFFFFFF : 0x0A000000);

  btn.Width(46.0);
  btn.Height(36.0);
  btn.Padding(Thickness{ 0, 0, 0, 0 });
  btn.BorderThickness(Thickness{ 0, 0, 0, 0 });
  btn.HorizontalContentAlignment(HorizontalAlignment::Center);
  btn.VerticalContentAlignment(VerticalAlignment::Center);
  safeCornerRadius(btn, 0);
  applyButtonStateBrushes(btn, {
    0x00000000, over, pressed, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    fg, fgOver, fgOver, fgDis
  });
}

void refreshTitleBarTheme() {
  if (!g_titleBar) return;
  try {
    bool dark = queryUserAccentPalette().systemDark;
    ElementTheme t = targetElementTheme();
    if (g_titleHost) g_titleHost.RequestedTheme(t);
    g_titleBar.RequestedTheme(t);
    if (auto drag = g_titleBar.Children().GetAt(0).try_as<Border>()) {
      if (auto row = drag.Child().try_as<StackPanel>()) {
        uint32_t count = row.Children().Size();
        if (count > 0) {
          if (auto tb = row.Children().GetAt(count - 1).try_as<TextBlock>()) {
            tb.Foreground(makeBrush(dark ? 0xD8FFFFFF : 0xD8000000));
          }
        }
      }
    }
    if (g_titleBar.Children().Size() > 1) {
      if (auto capRow = g_titleBar.Children().GetAt(1).try_as<StackPanel>()) {
        uint32_t n = capRow.Children().Size();
        for (uint32_t i = 0; i < n; ++i) {
          if (auto btn = capRow.Children().GetAt(i).try_as<Button>()) {
            styleCaptionButton(btn, i + 1 == n);
          }
        }
      }
    }
  } catch (...) {}
}

void refreshTitleBarDragBounds() {
  if (!g_titleBar) return;
  try {
    if (auto drag = g_titleBar.Children().GetAt(0).try_as<Border>()) {
      double leftPad = static_cast<double>(getTitleLeftGuard());
      drag.Margin(Thickness{ leftPad, 0, 0, 0 });
      if (auto row = drag.Child().try_as<StackPanel>()) {
        row.Margin(Thickness{ g_navHandle > 0 ? 4.0 : 12.0, 0, 8.0, 0 });
        uint32_t count = row.Children().Size();
        if (count > 0) {
          if (auto tb = row.Children().GetAt(count - 1).try_as<TextBlock>()) {
            tb.Text(hstring(g_windowTitle));
          }
        }
      }
    }
  } catch (...) {}
}

static void buildTitleBarOverlay() {
  if (!g_titleBar) {
    g_titleBar = Grid();
    g_titleBar.RequestedTheme(targetElementTheme());
    g_titleBar.Height(38.0);
    g_titleBar.VerticalAlignment(VerticalAlignment::Top);

    ColumnDefinition c0;
    c0.Width(GridLength{ 1.0, GridUnitType::Star });
    ColumnDefinition c1;
    c1.Width(GridLength{ 0.0, GridUnitType::Auto });
    g_titleBar.ColumnDefinitions().Append(c0);
    g_titleBar.ColumnDefinitions().Append(c1);

    Border dragStrip;
    dragStrip.Background(makeBrush(0x01000000));
    dragStrip.VerticalAlignment(VerticalAlignment::Stretch);
    dragStrip.HorizontalAlignment(HorizontalAlignment::Stretch);
    Grid::SetColumn(dragStrip, 0);

    StackPanel titleRow;
    titleRow.Orientation(Orientation::Horizontal);
    titleRow.Spacing(8.0);
    titleRow.VerticalAlignment(VerticalAlignment::Center);
    titleRow.IsHitTestVisible(false);

    if (auto iconSrc = loadEmbeddedPngImage(107)) {
      Image appIcon;
      appIcon.Width(16.0);
      appIcon.Height(16.0);
      appIcon.VerticalAlignment(VerticalAlignment::Center);
      appIcon.Source(iconSrc);
      titleRow.Children().Append(appIcon);
    }

    TextBlock titleTb;
    titleTb.RequestedTheme(targetElementTheme());
    titleTb.FontSize(12.0);
    applyDefaultFont(titleTb);
    titleTb.Foreground(makeBrush(queryUserAccentPalette().systemDark ? 0xD8FFFFFF : 0xD8000000));
    titleTb.VerticalAlignment(VerticalAlignment::Center);
    titleTb.Text(hstring(g_windowTitle));
    titleRow.Children().Append(titleTb);
    dragStrip.Child(titleRow);

    dragStrip.PointerPressed([](IInspectable const& sender, PointerRoutedEventArgs const& args) {
      if (!g_mainHwnd || !args.GetCurrentPoint(nullptr).Properties().IsLeftButtonPressed()) return;
      g_draggingWindow = true;
      g_dragStartedMove = false;
      GetCursorPos(&g_dragStartCursor);
      RECT wr{};
      GetWindowRect(g_mainHwnd, &wr);
      g_dragStartWinPos = { wr.left, wr.top };
      if (auto elem = sender.try_as<UIElement>()) elem.CapturePointer(args.Pointer());
      args.Handled(true);
    });
    dragStrip.PointerMoved([](IInspectable const&, PointerRoutedEventArgs const& args) {
      if (!g_draggingWindow || !g_mainHwnd) return;
      if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0) {
        g_draggingWindow = false;
        g_dragStartedMove = false;
        return;
      }
      POINT cur{};
      GetCursorPos(&cur);
      int dx = cur.x - g_dragStartCursor.x;
      int dy = cur.y - g_dragStartCursor.y;
      if (!g_dragStartedMove) {
        if (abs(dx) < 3 && abs(dy) < 3) return;
        g_dragStartedMove = true;
        if (IsZoomed(g_mainHwnd) && g_canMaximize) {
          WINDOWPLACEMENT wp{ sizeof(wp) };
          GetWindowPlacement(g_mainHwnd, &wp);
          int rw = wp.rcNormalPosition.right - wp.rcNormalPosition.left;
          int rh = wp.rcNormalPosition.bottom - wp.rcNormalPosition.top;
          ShowWindow(g_mainHwnd, SW_RESTORE);
          int nx = cur.x - (rw >> 1);
          int ny = cur.y - 16;
          SetWindowPos(g_mainHwnd, nullptr, nx, ny, rw, rh, SWP_NOZORDER | SWP_NOACTIVATE);
          g_dragStartCursor = cur;
          g_dragStartWinPos = { nx, ny };
          return;
        }
      }
      SetWindowPos(g_mainHwnd, nullptr, g_dragStartWinPos.x + dx, g_dragStartWinPos.y + dy, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
      args.Handled(true);
    });
    dragStrip.PointerReleased([](IInspectable const& sender, PointerRoutedEventArgs const&) {
      g_draggingWindow = false;
      g_dragStartedMove = false;
      if (auto elem = sender.try_as<UIElement>()) elem.ReleasePointerCaptures();
    });
    dragStrip.PointerCaptureLost([](IInspectable const&, PointerRoutedEventArgs const&) {
      g_draggingWindow = false;
      g_dragStartedMove = false;
    });
    dragStrip.DoubleTapped([](IInspectable const&, DoubleTappedRoutedEventArgs const&) {
      if (g_mainHwnd && g_canMaximize) {
        ShowWindow(g_mainHwnd, IsZoomed(g_mainHwnd) ? SW_RESTORE : SW_MAXIMIZE);
      }
    });
    dragStrip.RightTapped([](IInspectable const&, RightTappedRoutedEventArgs const&) {
      if (!g_mainHwnd) return;
      POINT pt{};
      GetCursorPos(&pt);
      if (HMENU hMenu = GetSystemMenu(g_mainHwnd, FALSE)) {
        UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, g_mainHwnd, nullptr);
        if (cmd != 0) PostMessageW(g_mainHwnd, WM_SYSCOMMAND, cmd, 0);
      }
    });

    StackPanel capRow;
    capRow.Orientation(Orientation::Horizontal);
    capRow.VerticalAlignment(VerticalAlignment::Top);
    Grid::SetColumn(capRow, 1);

    Button minBtn;
    minBtn.Content(makeWinFontIcon(toUtf8(L"\uE921").c_str(), 10.0));
    styleCaptionButton(minBtn, false);
    minBtn.Click([](auto&&, auto&&) {
      if (g_mainHwnd) ShowWindow(g_mainHwnd, SW_MINIMIZE);
    });

    Button maxBtn;
    g_maxGlyph = makeWinFontIcon(toUtf8(L"\uE922").c_str(), 10.0);
    maxBtn.Content(g_maxGlyph);
    styleCaptionButton(maxBtn, false);
    maxBtn.Click([](auto&&, auto&&) {
      if (g_mainHwnd && g_canMaximize) {
        ShowWindow(g_mainHwnd, IsZoomed(g_mainHwnd) ? SW_RESTORE : SW_MAXIMIZE);
      }
    });
    g_maxBtn = maxBtn;

    Button closeBtn;
    closeBtn.Content(makeWinFontIcon(toUtf8(L"\uE8BB").c_str(), 10.0));
    styleCaptionButton(closeBtn, true);
    closeBtn.Click([](auto&&, auto&&) {
      if (g_mainHwnd) PostMessageW(g_mainHwnd, WM_CLOSE, 0, 0);
    });

    capRow.Children().Append(minBtn);
    capRow.Children().Append(maxBtn);
    capRow.Children().Append(closeBtn);

    g_titleBar.Children().Append(dragStrip);
    g_titleBar.Children().Append(capRow);
  }

  refreshTitleBarDragBounds();
  updateMaxButtonState();
}

static void ensureOverlayHost() {
  if (g_overlayHost) return;
  g_overlayHost = StackPanel();
  g_overlayHost.Orientation(Orientation::Vertical);
  g_overlayHost.Spacing(8.0);
  g_overlayHost.VerticalAlignment(VerticalAlignment::Bottom);
  g_overlayHost.HorizontalAlignment(HorizontalAlignment::Stretch);
  g_overlayHost.MaxWidth(760.0);
  g_overlayHost.Margin(Thickness{ 24.0, 0.0, 24.0, 20.0 });
  try {
    TransitionCollection tc;
    EntranceThemeTransition ett;
    ett.FromHorizontalOffset(0.0);
    ett.FromVerticalOffset(24.0);
    tc.Append(ett);
    g_overlayHost.ChildrenTransitions(tc);
  } catch (...) {}
}

static void applyRootLayout() {
  if (!g_xamlSource || !g_userRoot) return;
  try {
    if (!g_titleHost) g_titleHost = Grid();
    g_titleHost.Children().Clear();
    ensureOverlayHost();
    if (auto fe = g_userRoot.try_as<FrameworkElement>()) {
      Thickness m = fe.Margin();
      m.Top = g_extendTitleBar ? (g_navHandle > 0 ? 0.0 : 38.0) : 0.0;
      fe.Margin(m);
      applySystemTheme(fe);
    }
    g_titleHost.Children().Append(g_userRoot);
    g_titleHost.Children().Append(g_overlayHost);
    if (g_extendTitleBar) {
      buildTitleBarOverlay();
      g_titleHost.Children().Append(g_titleBar);
    }
    g_rootElem = g_titleHost;
    applySystemTheme(g_titleHost, true);
    applyWin11ThemeResources(g_titleHost);
    g_xamlSource.Content(g_titleHost);
    updateNavTitleBarLayout();
    syncXamlHostPos(g_mainHwnd);
    invalidateVisualHost();
  } catch (...) {}
}

void invalidateVisualHost() {
  if (g_rootElem) {
    applySystemTheme(g_rootElem);
    applyWin11ThemeResources(g_rootElem);
    g_rootElem.InvalidateMeasure();
    g_rootElem.InvalidateArrange();
    g_rootElem.UpdateLayout();
  }
  if (g_navHandle > 0) {
    if (auto nav = getObj<NavigationView>(g_navHandle)) fixNavTemplateParts(nav);
  }
  if (g_xamlHwnd) {
    InvalidateRect(g_xamlHwnd, nullptr, TRUE);
    UpdateWindow(g_xamlHwnd);
  }
  if (g_mainHwnd) {
    RedrawWindow(g_mainHwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    DwmFlush();
  }
}

static void restoreXamlVisualState(HWND hwnd) {
  applyWindowBackdrop(hwnd, g_backdropMode);
  invalidateVisualHost();
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
    case WM_ERASEBKGND:
      return 1;

    case WM_NCCALCSIZE:
      if (wParam == TRUE && g_extendTitleBar) {
        auto* p = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
        int cx = 0, cy = 0;
        getFrameMetrics(hwnd, cx, cy);
        p->rgrc[0].left += cx;
        p->rgrc[0].right -= cx;
        p->rgrc[0].bottom -= cy;
        p->rgrc[0].top += IsZoomed(hwnd) ? cy : 1;
        return 0;
      }
      break;

    case WM_NCACTIVATE:
      if (g_extendTitleBar) {
        return DefWindowProcW(hwnd, msg, wParam, -1);
      }
      break;

    case WM_NCHITTEST: {
      LRESULT dwmRes = 0;
      if (DwmDefWindowProc(hwnd, msg, wParam, lParam, &dwmRes)) return dwmRes;
      if (g_extendTitleBar) {
        POINT pt{ (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam) };
        if (g_canResize && !IsZoomed(hwnd)) {
          RECT wr{};
          GetWindowRect(hwnd, &wr);
          int cx = 0, cy = 0;
          getFrameMetrics(hwnd, cx, cy);
          bool onLeft = pt.x >= wr.left && pt.x < wr.left + cx;
          bool onRight = pt.x <= wr.right && pt.x >= wr.right - cx;
          bool onTop = pt.y >= wr.top && pt.y < wr.top + cy;
          bool onBottom = pt.y <= wr.bottom && pt.y >= wr.bottom - cy;
          if (onTop && onLeft) return HTTOPLEFT;
          if (onTop && onRight) return HTTOPRIGHT;
          if (onBottom && onLeft) return HTBOTTOMLEFT;
          if (onBottom && onRight) return HTBOTTOMRIGHT;
          if (onTop) return HTTOP;
          if (onBottom) return HTBOTTOM;
          if (onLeft) return HTLEFT;
          if (onRight) return HTRIGHT;
        }
        POINT clientPt = pt;
        ScreenToClient(hwnd, &clientPt);
        RECT cr{};
        GetClientRect(hwnd, &cr);
        int cw = cr.right - cr.left;
        int leftGuard = getTitleLeftGuard();
        if (clientPt.y >= 0 && clientPt.y < 38 && clientPt.x >= leftGuard && clientPt.x < (cw - 138)) {
          return HTCAPTION;
        }
      }
      break;
    }

    case WM_SIZE: {
      if (wParam == SIZE_MINIMIZED) {
        g_wasMinimized = true;
        return 0;
      }
      int width = LOWORD(lParam);
      int height = HIWORD(lParam);
      if (g_xamlHwnd && width > 0 && height > 0) {
        syncXamlHostPos(hwnd);
      }
      updateMaxButtonState();
      if (g_wasMinimized && width > 0 && height > 0) {
        g_wasMinimized = false;
        restoreXamlVisualState(hwnd);
      }
      return 0;
    }

    case WM_GETMINMAXINFO: {
      MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
      if (g_minW > 0) mmi->ptMinTrackSize.x = g_minW;
      if (g_minH > 0) mmi->ptMinTrackSize.y = g_minH;
      if (g_maxW > 0) mmi->ptMaxTrackSize.x = g_maxW;
      if (g_maxH > 0) mmi->ptMaxTrackSize.y = g_maxH;
      return 0;
    }

    case WM_DROPFILES: {
      HDROP hDrop = (HDROP)wParam;
      UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
      for (UINT i = 0; i < count; ++i) {
        UINT chars = DragQueryFileW(hDrop, i, nullptr, 0);
        if (chars > 0) {
          std::wstring path(chars, L'\0');
          DragQueryFileW(hDrop, i, &path[0], chars + 1);
          emitEvent(0, WINHX_EVT_DROP_FILE, toUtf8(path));
        }
      }
      DragFinish(hDrop);
      return 0;
    }

    case WM_SETTINGCHANGE:
      if (lParam && lstrcmpW(reinterpret_cast<const wchar_t*>(lParam), L"ImmersiveColorSet") == 0) {
        refreshThemePalette();
      }
      break;

    case WM_DWMCOLORIZATIONCOLORCHANGED:
      refreshThemePalette();
      break;

    case WINHX_WM_MEDIA_FLUSH:
      flushMediaEvents();
      return 0;

    case WM_DESTROY:
      g_objects.clear();
      g_customFontIds.clear();
      g_accentButtons.clear();
      g_standardButtons.clear();
      clearNavContentHosts();
      clearXamlCache();
      g_userRoot = nullptr;
      g_rootElem = nullptr;
      g_titleHost = nullptr;
      g_titleBar = nullptr;
      if (g_overlayHost) {
        try { g_overlayHost.Children().Clear(); } catch (...) {}
        g_overlayHost = nullptr;
      }
      g_maxBtn = nullptr;
      g_maxGlyph = nullptr;
      if (g_xamlSource) {
        try { g_xamlSource.Close(); } catch (...) {}
        g_xamlSource = nullptr;
      }
      if (g_xamlManager) {
        try { g_xamlManager.Close(); } catch (...) {}
        g_xamlManager = nullptr;
      }
      if (g_gdiplusToken != 0) {
        Gdiplus::GdiplusShutdown(g_gdiplusToken);
        g_gdiplusToken = 0;
      }
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ensureGdiplus() {
  if (g_gdiplusToken != 0) return;
  Gdiplus::GdiplusStartupInput gdiInput;
  Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdiInput, nullptr);
}

} // namespace winhx::internal

using namespace winhx::internal;

void winhx_init(WinHxEventCallback cb) {
  g_callback = cb;
  if (g_initialized) return;
  g_initialized = true;

  int build = detectWindowsBuild();
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  if (build >= 22000 && g_defaultFontFamily.empty()) {
    g_defaultFontFamily = "Segoe UI Variable Text";
  }

  try {
    init_apartment(apartment_type::single_threaded);
  } catch (...) {}
  ensureGdiplus();

  if (build < 18362) {
    MessageBoxW(nullptr, L"This application requires Windows 10 (1903 / build 18362) or Windows 11.", L"Unsupported Windows Version", MB_OK | MB_ICONERROR);
    return;
  }
  try {
    g_xamlManager = WindowsXamlManager::InitializeForCurrentThread();
    applyWin11ThemeResources(nullptr);
    if (auto app = Application::Current()) {
      try {
        app.RequestedTheme(queryUserAccentPalette().systemDark ? ApplicationTheme::Dark : ApplicationTheme::Light);
      } catch (...) {}
    }
  } catch (winrt::hresult_error const& e) {
    wchar_t buf[512];
    wsprintfW(buf, L"Failed to initialize Windows XAML Islands runtime (Build %d, HRESULT 0x%08X).\n%s", build, (unsigned int)e.code(), e.message().c_str());
    MessageBoxW(nullptr, buf, L"WinUI Initialization Error", MB_OK | MB_ICONERROR);
  } catch (...) {
    MessageBoxW(nullptr, L"Failed to initialize Windows XAML Islands runtime.", L"WinUI Initialization Error", MB_OK | MB_ICONERROR);
  }
}

int winhx_get_windows_build() {
  return detectWindowsBuild();
}

struct __declspec(uuid("06636c29-5a17-458d-8ea2-2422d997a922")) IXamlSourceTransparency : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE get_IsBackgroundTransparent(BOOL* isBackgroundTransparent) = 0;
  virtual HRESULT STDMETHODCALLTYPE put_IsBackgroundTransparent(BOOL isBackgroundTransparent) = 0;
};

int winhx_create_window(const char* titleUtf8, int width, int height, int darkMica) {
  int build = detectWindowsBuild();
  bool isWin11 = build >= 22000;
  HINSTANCE hInst = GetModuleHandleW(nullptr);
  const wchar_t* clsName = L"WinHxHostWindowClass";

  HICON hBigIcon = reinterpret_cast<HICON>(LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR | LR_SHARED));
  HICON hSmIcon = reinterpret_cast<HICON>(LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR | LR_SHARED));

  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = MainWndProc;
  wc.hInstance = hInst;
  wc.hIcon = hBigIcon;
  wc.hIconSm = hSmIcon;
  wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  wc.hbrBackground = nullptr;
  wc.lpszClassName = clsName;
  RegisterClassExW(&wc);

  std::wstring wTitle = toWide(titleUtf8);
  g_windowTitle = wTitle;
  DWORD exStyle = isWin11 ? WS_EX_NOREDIRECTIONBITMAP : 0;
  g_mainHwnd = CreateWindowExW(
    exStyle, clsName, wTitle.c_str(),
    WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT, CW_USEDEFAULT, width, height,
    nullptr, nullptr, hInst, nullptr
  );

  if (hBigIcon) SendMessageW(g_mainHwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hBigIcon));
  if (hSmIcon) SendMessageW(g_mainHwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(hSmIcon));

  g_backdropMode = darkMica != 0 ? 1 : 0;
  applyWindowBackdrop(g_mainHwnd, g_backdropMode);
  DragAcceptFiles(g_mainHwnd, TRUE);

  try {
    g_xamlSource = DesktopWindowXamlSource();
    if (auto xst = g_xamlSource.try_as<IXamlSourceTransparency>()) {
      xst->put_IsBackgroundTransparent(TRUE);
    }
    auto interop = g_xamlSource.as<IDesktopWindowXamlSourceNative>();
    interop->AttachToWindow(g_mainHwnd);
    interop->get_WindowHandle(&g_xamlHwnd);
  } catch (...) {
    g_xamlHwnd = nullptr;
  }

  syncXamlHostPos(g_mainHwnd);
  return 1;
}

void winhx_set_root(int controlId) {
  g_rootHandle = controlId;
  auto elem = getObj<UIElement>(controlId);
  if (elem && g_xamlSource) {
    g_userRoot = elem;
    applyRootLayout();
    try {
      if (g_navHandle > 0) {
        if (auto nav = getObj<NavigationView>(g_navHandle)) fixNavTemplateParts(nav);
        winhx_set_window_backdrop(g_backdropMode);
      } else {
        bool hasBg = false;
        if (auto p = elem.try_as<Panel>()) hasBg = p.Background() != nullptr;
        else if (auto br = elem.try_as<Border>()) hasBg = br.Background() != nullptr;
        else if (auto ctrl = elem.try_as<Control>()) hasBg = ctrl.Background() != nullptr;
        if (!hasBg) winhx_set_window_backdrop(g_backdropMode);
      }
    } catch (...) {}
  }
}

void winhx_show_window(int /*windowId*/) {
  if (g_mainHwnd) {
    ShowWindow(g_mainHwnd, SW_SHOW);
    UpdateWindow(g_mainHwnd);
  }
}

void winhx_set_window_limits(int minW, int minH, int maxW, int maxH) {
  g_minW = minW;
  g_minH = minH;
  g_maxW = maxW;
  g_maxH = maxH;
}

static void updateWindowStyleFlag(LONG flag, bool enabled) {
  if (!g_mainHwnd) return;
  LONG style = GetWindowLongW(g_mainHwnd, GWL_STYLE);
  style = enabled ? (style | flag) : (style & ~flag);
  SetWindowLongW(g_mainHwnd, GWL_STYLE, style);
  SetWindowPos(g_mainHwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

void winhx_set_window_resizable(int resizable) {
  g_canResize = (resizable != 0);
  updateWindowStyleFlag(WS_THICKFRAME, g_canResize);
  syncXamlHostPos(g_mainHwnd);
}

void winhx_set_window_maximizable(int maximizable) {
  g_canMaximize = (maximizable != 0);
  updateWindowStyleFlag(WS_MAXIMIZEBOX, g_canMaximize);
  updateMaxButtonState();
}

void winhx_set_extend_title_bar(int extend) {
  g_extendTitleBar = (extend != 0);
  if (g_mainHwnd) {
    SetWindowPos(g_mainHwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
  }
  applyRootLayout();
}

static void dispatchXamlMessage(IDesktopWindowXamlSourceNative2* interop2, MSG& msg) {
  BOOL processed = FALSE;
  if (interop2) interop2->PreTranslateMessage(&msg, &processed);
  if (!processed) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
}

int winhx_pump_events() {
  MSG msg{};
  auto interop2 = g_xamlSource ? g_xamlSource.try_as<IDesktopWindowXamlSourceNative2>() : nullptr;
  while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
    if (msg.message == WM_QUIT) return 0;
    dispatchXamlMessage(interop2.get(), msg);
  }
  flushMediaEvents();
  return 1;
}

void winhx_run_loop() {
  MSG msg{};
  auto interop2 = g_xamlSource ? g_xamlSource.try_as<IDesktopWindowXamlSourceNative2>() : nullptr;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    dispatchXamlMessage(interop2.get(), msg);
    flushMediaEvents();
  }
}

namespace winhx::internal {

static bool hasFontFileExt(std::wstring const& s) {
  if (s.size() < 4) return false;
  std::wstring ext = s.substr(s.size() - 4);
  for (auto& ch : ext) {
    if (ch >= L'A' && ch <= L'Z') ch = (wchar_t)(ch + 32);
  }
  return ext == L".ttf" || ext == L".otf" || ext == L".ttc" || ext == L".fon";
}

static std::wstring normalizeFullPath(std::wstring const& path) {
  wchar_t buf[MAX_PATH * 2]{};
  DWORD len = GetFullPathNameW(path.c_str(), MAX_PATH * 2, buf, nullptr);
  std::wstring res = (len > 0 && len < MAX_PATH * 2) ? std::wstring(buf) : path;
  for (auto& ch : res) {
    if (ch == L'\\') ch = L'/';
  }
  return res;
}

static std::wstring getExeDirForward() {
  wchar_t buf[MAX_PATH * 2]{};
  DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH * 2);
  if (len == 0 || len >= MAX_PATH * 2) return L"";
  std::wstring p(buf);
  for (auto& ch : p) {
    if (ch == L'\\') ch = L'/';
  }
  size_t slash = p.find_last_of(L'/');
  return slash == std::wstring::npos ? L"" : p.substr(0, slash);
}

static std::wstring buildXamlFontFamilySpec(std::wstring const& absPath, std::wstring const& famPart) {
  AddFontResourceExW(absPath.c_str(), FR_PRIVATE, nullptr);
  std::wstring fileUri = L"file:///" + absPath + L"#" + famPart;
  std::wstring exeDir = getExeDirForward();
  if (!exeDir.empty() && absPath.size() > exeDir.size() + 1) {
    std::wstring prefix = exeDir + L"/";
    if (_wcsnicmp(absPath.c_str(), prefix.c_str(), prefix.size()) == 0) {
      std::wstring rel = absPath.substr(prefix.size());
      return L"ms-appx:///" + rel + L"#" + famPart + L", " + rel + L"#" + famPart + L", " + fileUri + L", " + famPart;
    }
  }
  return fileUri + L", " + famPart;
}

std::string resolveFontFamily(const char* fontSpecUtf8) {
  if (!fontSpecUtf8 || !fontSpecUtf8[0]) return "";
  std::string key(fontSpecUtf8);
  auto it = g_fontCache.find(key);
  if (it != g_fontCache.end()) return it->second;

  std::wstring wide = toWide(fontSpecUtf8);
  size_t hashPos = wide.find(L'#');
  if (hashPos != std::wstring::npos) {
    std::wstring pathPart = wide.substr(0, hashPos);
    std::wstring famPart = wide.substr(hashPos + 1);
    std::wstring absPath = normalizeFullPath(pathPart);
    std::string resolved = toUtf8(buildXamlFontFamilySpec(absPath, famPart));
    g_fontCache[key] = resolved;
    return resolved;
  }

  if (hasFontFileExt(wide)) {
    std::wstring absPath = normalizeFullPath(wide);

    std::wstring famName;
    Gdiplus::PrivateFontCollection pfc;
    if (pfc.AddFontFile(absPath.c_str()) == Gdiplus::Ok) {
      int count = pfc.GetFamilyCount();
      if (count > 0) {
        std::vector<Gdiplus::FontFamily> fams(count);
        int found = 0;
        if (pfc.GetFamilies(count, fams.data(), &found) == Gdiplus::Ok && found > 0) {
          WCHAR nameBuf[LF_FACESIZE]{};
          if (fams[0].GetFamilyName(nameBuf) == Gdiplus::Ok && nameBuf[0]) {
            famName = nameBuf;
          }
        }
      }
    }
    if (famName.empty()) {
      size_t slash = absPath.find_last_of(L'/');
      size_t start = slash == std::wstring::npos ? 0 : slash + 1;
      size_t dot = absPath.find_last_of(L'.');
      famName = (dot != std::wstring::npos && dot > start) ? absPath.substr(start, dot - start) : absPath.substr(start);
    }

    std::string resolved = toUtf8(buildXamlFontFamilySpec(absPath, famName));
    g_fontCache[key] = resolved;
    return resolved;
  }

  return key;
}

} // namespace winhx::internal

const char* winhx_load_font(const char* fontPathUtf8) {
  g_tempStr = resolveFontFamily(fontPathUtf8);
  return g_tempStr.c_str();
}

void winhx_overlay_add(int id) {
  auto elem = getObj<UIElement>(id);
  if (!elem) return;
  try {
    ensureOverlayHost();
    uint32_t idx = 0;
    if (!g_overlayHost.Children().IndexOf(elem, idx)) {
      g_overlayHost.Children().Append(elem);
    }
  } catch (...) {}
}

void winhx_overlay_remove(int id) {
  if (!g_overlayHost) return;
  auto elem = getObj<UIElement>(id);
  if (!elem) return;
  try {
    uint32_t idx = 0;
    if (g_overlayHost.Children().IndexOf(elem, idx)) {
      g_overlayHost.Children().RemoveAt(idx);
    }
  } catch (...) {}
}

void winhx_dispose(int id) {
  if (id <= 0) return;
  winhx_overlay_remove(id);
  g_objects.erase(id);
  g_customFontIds.erase(id);
  for (size_t i = 0; i < g_accentButtons.size();) {
    if (g_accentButtons[i] == id) {
      g_accentButtons[i] = g_accentButtons.back();
      g_accentButtons.pop_back();
    } else {
      ++i;
    }
  }
  eraseNavContentHost(id);
}
