#include "winhx_internal.h"

namespace winhx::internal {

WinHxEventCallback g_callback = nullptr;
HWND g_mainHwnd = nullptr;
HWND g_xamlHwnd = nullptr;
DesktopWindowXamlSource g_xamlSource{ nullptr };
FrameworkElement g_rootElem{ nullptr };
int g_rootHandle = 0;
int g_backdropMode = 1;
int g_navHandle = 0;
std::vector<int> g_accentButtons;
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
  return toUtf8(std::wstring(s.c_str()));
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

static void restoreXamlVisualState(HWND hwnd) {
  applyWindowBackdrop(hwnd, g_backdropMode);
  if (g_rootElem) {
    guardDarkTheme(g_rootElem);
    applyWin11ThemeResources(g_rootElem);
    g_rootElem.InvalidateMeasure();
    g_rootElem.InvalidateArrange();
  }
  if (g_navHandle > 0) {
    if (auto nav = getObj<NavigationView>(g_navHandle)) fixNavTemplateParts(nav);
  }
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
    case WM_ERASEBKGND:
      return 1;

    case WM_SIZE: {
      if (wParam == SIZE_MINIMIZED) {
        g_wasMinimized = true;
        return 0;
      }
      int width = LOWORD(lParam);
      int height = HIWORD(lParam);
      if (g_xamlHwnd && width > 0 && height > 0) {
        SetWindowPos(g_xamlHwnd, nullptr, 0, 0, width, height, SWP_SHOWWINDOW | SWP_NOZORDER);
      }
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

    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace winhx::internal

using namespace winhx::internal;

void winhx_init(WinHxEventCallback cb) {
  g_callback = cb;
  if (g_initialized) return;
  g_initialized = true;

  int build = detectWindowsBuild();
  typedef BOOL (WINAPI *SetDpiCtxFn)(DPI_AWARENESS_CONTEXT);
  HMODULE user32 = GetModuleHandleW(L"user32.dll");
  if (user32) {
    auto fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
    if (fn) fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  }

  try {
    init_apartment(apartment_type::single_threaded);
  } catch (...) {}
  Gdiplus::GdiplusStartupInput gdiInput;
  Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdiInput, nullptr);

  if (build < 18362) {
    MessageBoxW(nullptr, L"This application requires Windows 10 (1903 / build 18362) or Windows 11.", L"Unsupported Windows Version", MB_OK | MB_ICONERROR);
    return;
  }
  try {
    g_xamlManager = WindowsXamlManager::InitializeForCurrentThread();
    if (auto app = Application::Current()) {
      try { app.RequestedTheme(ApplicationTheme::Dark); } catch (...) {}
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

int winhx_create_window(const char* titleUtf8, int width, int height, int darkMica) {
  int build = detectWindowsBuild();
  bool isWin11 = build >= 22000;
  HINSTANCE hInst = GetModuleHandleW(nullptr);
  const wchar_t* clsName = L"WinHxHostWindowClass";

  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = MainWndProc;
  wc.hInstance = hInst;
  wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  wc.hbrBackground = isWin11 ? nullptr : CreateSolidBrush(RGB(24, 24, 29));
  wc.lpszClassName = clsName;
  RegisterClassExW(&wc);

  std::wstring wTitle = toWide(titleUtf8);
  DWORD exStyle = isWin11 ? WS_EX_NOREDIRECTIONBITMAP : 0;
  g_mainHwnd = CreateWindowExW(
    exStyle, clsName, wTitle.c_str(),
    WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT, CW_USEDEFAULT, width, height,
    nullptr, nullptr, hInst, nullptr
  );

  g_backdropMode = darkMica != 0 ? 1 : 0;
  applyWindowBackdrop(g_mainHwnd, g_backdropMode);
  DragAcceptFiles(g_mainHwnd, TRUE);

  try {
    g_xamlSource = DesktopWindowXamlSource();
    auto interop = g_xamlSource.as<IDesktopWindowXamlSourceNative>();
    interop->AttachToWindow(g_mainHwnd);
    interop->get_WindowHandle(&g_xamlHwnd);
  } catch (...) {
    g_xamlHwnd = nullptr;
  }

  RECT rc{};
  GetClientRect(g_mainHwnd, &rc);
  if (g_xamlHwnd) {
    SetWindowPos(g_xamlHwnd, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_SHOWWINDOW);
  }
  return 1;
}

void winhx_set_root(int controlId) {
  g_rootHandle = controlId;
  auto elem = getObj<UIElement>(controlId);
  if (elem && g_xamlSource) {
    try {
      if (auto fe = elem.try_as<FrameworkElement>()) {
        g_rootElem = fe;
        guardDarkTheme(fe);
        applyWin11ThemeResources(fe);
      }
      g_xamlSource.Content(elem);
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
  updateWindowStyleFlag(WS_THICKFRAME, resizable != 0);
}

void winhx_set_window_maximizable(int maximizable) {
  updateWindowStyleFlag(WS_MAXIMIZEBOX, maximizable != 0);
}

int winhx_pump_events() {
  MSG msg{};
  auto interop2 = g_xamlSource ? g_xamlSource.try_as<IDesktopWindowXamlSourceNative2>() : nullptr;
  while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
    if (msg.message == WM_QUIT) return 0;
    BOOL processed = FALSE;
    if (interop2) interop2->PreTranslateMessage(&msg, &processed);
    if (!processed) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
  }
  return 1;
}

void winhx_run_loop() {
  MSG msg{};
  auto interop2 = g_xamlSource ? g_xamlSource.try_as<IDesktopWindowXamlSourceNative2>() : nullptr;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    BOOL processed = FALSE;
    if (interop2) interop2->PreTranslateMessage(&msg, &processed);
    if (!processed) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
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

int winhx_load_xaml(const char* xamlUtf8) {
  try {
    auto obj = XamlReader::Load(toHstr(xamlUtf8));
    return storeObj(obj);
  } catch (...) {
    return 0;
  }
}

int winhx_find_name(int rootId, const char* nameUtf8) {
  auto fe = getObj<FrameworkElement>(rootId);
  if (!fe) return 0;
  return storeObj(fe.FindName(toHstr(nameUtf8)));
}
