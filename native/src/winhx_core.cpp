#include "winhx_internal.h"

namespace winhx::internal {

WinHxEventCallback g_callback = nullptr;
HWND g_mainHwnd = nullptr;
HWND g_xamlHwnd = nullptr;
DesktopWindowXamlSource g_xamlSource{ nullptr };
FrameworkElement g_rootElem{ nullptr };
int g_navHandle = 0;
std::vector<int> g_accentButtons;
std::unordered_map<int, IInspectable> g_objects;
std::string g_tempStr;

static bool g_initialized = false;
static ULONG_PTR g_gdiplusToken = 0;
static WindowsXamlManager g_xamlManager{ nullptr };
static int g_nextHandle = 1;
static int g_winBuild = 0;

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

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
    case WM_ERASEBKGND:
      return 1;

    case WM_SIZE:
      if (g_xamlHwnd) {
        SetWindowPos(g_xamlHwnd, nullptr, 0, 0, LOWORD(lParam), HIWORD(lParam), SWP_SHOWWINDOW | SWP_NOZORDER);
      }
      return 0;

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

  applyWindowBackdrop(g_mainHwnd, darkMica != 0 ? 1 : 0);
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
  auto elem = getObj<UIElement>(controlId);
  if (elem && g_xamlSource) {
    try {
      if (auto fe = elem.try_as<FrameworkElement>()) {
        g_rootElem = fe;
        fe.RequestedTheme(ElementTheme::Dark);
        applyWin11ThemeResources(fe);
      }
      g_xamlSource.Content(elem);
    } catch (...) {}
  }
}

void winhx_show_window(int /*windowId*/) {
  if (g_mainHwnd) {
    ShowWindow(g_mainHwnd, SW_SHOW);
    UpdateWindow(g_mainHwnd);
  }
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

void winhx_load_font(const char* fontPathUtf8) {
  std::wstring wp = toWide(fontPathUtf8);
  AddFontResourceExW(wp.c_str(), FR_PRIVATE, nullptr);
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
