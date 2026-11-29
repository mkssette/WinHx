#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <windows.ui.xaml.hosting.desktopwindowxamlsource.h>
#include <dwmapi.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <unknwn.h>

#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <winrt/Windows.UI.Text.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Interop.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.Media.Animation.h>
#include <winrt/Windows.UI.Xaml.Media.Imaging.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>
#include <winrt/Windows.UI.Xaml.Markup.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "winhx_native.h"

namespace winhx::internal {

using winrt::Windows::Foundation::IInspectable;
using namespace winrt;
using namespace Windows::UI;
using namespace Windows::UI::Text;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Xaml::Controls::Primitives;
using namespace Windows::UI::Xaml::Input;
using namespace Windows::UI::Xaml::Media;
using namespace Windows::UI::Xaml::Media::Animation;
using namespace Windows::UI::Xaml::Shapes;
using namespace Windows::UI::Xaml::Markup;
using namespace Windows::UI::Xaml::Hosting;

extern WinHxEventCallback g_callback;
extern HWND g_mainHwnd;
extern HWND g_xamlHwnd;
extern DesktopWindowXamlSource g_xamlSource;
extern FrameworkElement g_rootElem;
extern int g_rootHandle;
extern int g_backdropMode;
extern int g_navHandle;
extern bool g_extendTitleBar;
extern bool g_navBackVisible;
extern std::vector<int> g_accentButtons;
extern std::unordered_map<int, IInspectable> g_objects;
extern std::unordered_set<int> g_customFontIds;
extern std::string g_defaultFontFamily;
extern double g_defaultFontSize;
extern std::string g_tempStr;

struct AccentPalette {
  unsigned int accent;
  unsigned int light1;
  unsigned int light2;
  unsigned int light3;
  unsigned int dark1;
  unsigned int dark2;
  unsigned int onAccentLight2;
  bool systemDark;
};

int detectWindowsBuild();
AccentPalette queryUserAccentPalette();
void applyAccentButtonBrushes(Button const& btn, AccentPalette const& pal);
void refreshThemePalette();
std::wstring toWide(const char* utf8);
std::string toUtf8(const std::wstring& wide);
std::string hstrToUtf8(const hstring& s);
inline hstring toHstr(const char* utf8) { return hstring(toWide(utf8)); }

int storeObj(const IInspectable& obj);

template<typename T>
inline T getObj(int id) {
  auto it = g_objects.find(id);
  if (it == g_objects.end()) return T{ nullptr };
  return it->second.try_as<T>();
}

template<typename TCtrl>
inline void safeCornerRadius(TCtrl const& ctrl, double r) {
  try { ctrl.CornerRadius(CornerRadius{ r, r, r, r }); } catch (...) {}
}

Color argbColor(unsigned int argb);
SolidColorBrush makeBrush(unsigned int argb);
void applyForegroundRecursive(IInspectable const& obj, Brush const& brush);
Brush makeAcrylicBrush(unsigned int tintArgb, double tintOpacity, bool hostBackdrop);
void emitEvent(int id, int type, const std::string& payload = "");
void applyWindowBackdrop(HWND hwnd, int mode);
void applyWin11ThemeResources(FrameworkElement const& fe);
void guardDarkTheme(FrameworkElement const& fe);
void fixNavTemplateParts(NavigationView const& nav);
void updateNavTitleBarLayout();
void refreshTitleBarDragBounds();
void invalidateVisualHost();
FontIcon makeWinFontIcon(const char* glyphUtf8, double size);
Imaging::WriteableBitmap loadEmbeddedPngImage(int resId);
void applyWin11SliderTemplate(Slider const& sl);
void applyWin11ProgressTemplate(ProgressBar const& pb);
void applyWin11CheckBoxTemplate(CheckBox const& cb);
void applyWin11TextBoxTemplate(TextBox const& tb);
void applyWin11ComboBoxStyle(ComboBox const& cb);
std::string resolveFontFamily(const char* fontSpecUtf8);
void applyDefaultFont(IInspectable const& obj);

} // namespace winhx::internal
