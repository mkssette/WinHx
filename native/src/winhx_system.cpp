#include "winhx_internal.h"
#include <vector>
#include <cstring>

using namespace winhx::internal;

static bool getPngEncoderClsid(CLSID* outClsid) {
  UINT num = 0, size = 0;
  Gdiplus::GetImageEncodersSize(&num, &size);
  if (size == 0) return false;
  std::vector<uint8_t> buf(size);
  auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
  Gdiplus::GetImageEncoders(num, size, info);
  for (UINT i = 0; i < num; ++i) {
    if (wcscmp(info[i].MimeType, L"image/png") == 0) {
      *outClsid = info[i].Clsid;
      return true;
    }
  }
  return false;
}

static std::string runFileDialog(bool save, bool folder, const char* titleUtf8, const char* filterNameUtf8, const char* filterPatUtf8, const char* initialDirUtf8) {
  std::string result;
  IFileDialog* pfd = nullptr;
  HRESULT hr = save
    ? CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd))
    : CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd));
  if (FAILED(hr) || !pfd) return result;

  DWORD opts = 0;
  pfd->GetOptions(&opts);
  opts |= FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR;
  if (folder) opts |= FOS_PICKFOLDERS;
  pfd->SetOptions(opts);

  if (titleUtf8 && titleUtf8[0]) pfd->SetTitle(toWide(titleUtf8).c_str());

  std::wstring wName = toWide(filterNameUtf8);
  std::wstring wPat = toWide(filterPatUtf8);
  if (!folder && !wPat.empty()) {
    COMDLG_FILTERSPEC spec[1] = { { wName.empty() ? L"Files" : wName.c_str(), wPat.c_str() } };
    pfd->SetFileTypes(1, spec);
  }

  if (initialDirUtf8 && initialDirUtf8[0]) {
    IShellItem* dirItem = nullptr;
    if (SUCCEEDED(SHCreateItemFromParsingName(toWide(initialDirUtf8).c_str(), nullptr, IID_PPV_ARGS(&dirItem)))) {
      pfd->SetFolder(dirItem);
      dirItem->Release();
    }
  }

  if (SUCCEEDED(pfd->Show(g_mainHwnd))) {
    IShellItem* item = nullptr;
    if (SUCCEEDED(pfd->GetResult(&item))) {
      PWSTR path = nullptr;
      if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) {
        result = toUtf8(path);
        CoTaskMemFree(path);
      }
      item->Release();
    }
  }
  pfd->Release();
  return result;
}

const char* winhx_open_file(const char* titleUtf8, const char* filterNameUtf8, const char* filterPatternUtf8, const char* initialDirUtf8) {
  g_tempStr = runFileDialog(false, false, titleUtf8, filterNameUtf8, filterPatternUtf8, initialDirUtf8);
  return g_tempStr.c_str();
}

const char* winhx_open_folder(const char* titleUtf8, const char* initialDirUtf8) {
  g_tempStr = runFileDialog(false, true, titleUtf8, nullptr, nullptr, initialDirUtf8);
  return g_tempStr.c_str();
}

const char* winhx_save_file(const char* titleUtf8, const char* filterNameUtf8, const char* filterPatternUtf8, const char* initialDirUtf8) {
  g_tempStr = runFileDialog(true, false, titleUtf8, filterNameUtf8, filterPatternUtf8, initialDirUtf8);
  return g_tempStr.c_str();
}

void winhx_alert(const char* titleUtf8, const char* msgUtf8) {
  MessageBoxW(g_mainHwnd, toWide(msgUtf8).c_str(), toWide(titleUtf8).c_str(), MB_OK | MB_ICONINFORMATION);
}

static bool s_dialogOpen = false;

static void styleDialogTree(DependencyObject const& root, bool hasPrimary, AccentPalette const& pal) {
  if (!root) return;
  int count = VisualTreeHelper::GetChildrenCount(root);
  for (int i = 0; i < count; ++i) {
    auto child = VisualTreeHelper::GetChild(root, i);
    if (auto fe = child.try_as<FrameworkElement>()) {
      hstring name = fe.Name();
      if (name == L"CommandSpace") {
        if (auto g = child.try_as<Grid>()) {
          try { g.ColumnSpacing(8.0); } catch (...) {}
        }
      } else if (name == L"PrimaryButton" || name == L"SecondaryButton" || name == L"CloseButton") {
        if (auto btn = child.try_as<Button>()) {
          safeCornerRadius(btn, 4);
          btn.MinHeight(32.0);
          btn.BorderThickness(Thickness{ 1, 1, 1, 1 });
          btn.Padding(Thickness{ 12, 6, 12, 6 });
          btn.Margin(Thickness{ 0, 0, 0, 0 });
          if (hasPrimary && name == L"PrimaryButton") {
            applyAccentButtonBrushes(btn, pal);
          } else {
            applyStandardButtonBrushes(btn, pal.systemDark);
          }
        }
      }
    }
    styleDialogTree(child, hasPrimary, pal);
  }
}

int winhx_show_dialog(const char* titleUtf8, const char* messageUtf8, int contentId, const char* primaryUtf8, const char* secondaryUtf8, const char* closeUtf8, int logStyle) {
  if (s_dialogOpen || !g_rootElem) return 0;
  try {
    auto xr = g_rootElem.XamlRoot();
    if (!xr) return 0;

    ContentDialog dlg;
    dlg.XamlRoot(xr);
    dlg.RequestedTheme(targetElementTheme());
    safeCornerRadius(dlg, 8);
    if (titleUtf8 && titleUtf8[0]) dlg.Title(box_value(toHstr(titleUtf8)));

    if (contentId > 0) {
      if (auto elem = getObj<UIElement>(contentId)) dlg.Content(elem);
    } else if (messageUtf8 && messageUtf8[0]) {
      if (logStyle != 0) {
        TextBox logBox = makeTextBoxControl(messageUtf8, "", true, true, true);
        logBox.MinWidth(420.0);
        logBox.MaxHeight(320.0);
        dlg.Content(logBox);
      } else {
        TextBlock body;
        body.RequestedTheme(targetElementTheme());
        body.Text(toHstr(messageUtf8));
        body.TextWrapping(TextWrapping::Wrap);
        applyDefaultFont(body);
        dlg.Content(body);
      }
    }

    bool hasPrimary = primaryUtf8 && primaryUtf8[0];
    if (hasPrimary) {
      dlg.PrimaryButtonText(toHstr(primaryUtf8));
      dlg.DefaultButton(ContentDialogButton::Primary);
    }
    if (secondaryUtf8 && secondaryUtf8[0]) dlg.SecondaryButtonText(toHstr(secondaryUtf8));
    if (closeUtf8 && closeUtf8[0]) dlg.CloseButtonText(toHstr(closeUtf8));

    dlg.Opened([hasPrimary](ContentDialog const& sender, auto&&) {
      styleDialogTree(sender, hasPrimary, queryUserAccentPalette());
    });

    int id = storeObj(dlg);
    s_dialogOpen = true;
    dlg.ShowAsync().Completed([id](auto const& op, winrt::Windows::Foundation::AsyncStatus status) {
      s_dialogOpen = false;
      const char* code = "0";
      if (status == winrt::Windows::Foundation::AsyncStatus::Completed) {
        try {
          auto res = op.GetResults();
          if (res == ContentDialogResult::Primary) code = "1";
          else if (res == ContentDialogResult::Secondary) code = "2";
        } catch (...) {}
      }
      g_objects.erase(id);
      emitEvent(id, WINHX_EVT_DIALOG_RESULT, code);
    });
    return id;
  } catch (...) {
    s_dialogOpen = false;
    return 0;
  }
}

void winhx_clipboard_set(const char* textUtf8) {
  std::wstring w = toWide(textUtf8);
  if (!OpenClipboard(g_mainHwnd)) return;
  EmptyClipboard();
  size_t bytes = (w.size() + 1) * sizeof(wchar_t);
  HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
  if (hMem) {
    void* ptr = GlobalLock(hMem);
    if (ptr) {
      memcpy(ptr, w.c_str(), bytes);
      GlobalUnlock(hMem);
      SetClipboardData(CF_UNICODETEXT, hMem);
    } else {
      GlobalFree(hMem);
    }
  }
  CloseClipboard();
}

static void copySwapRgbaBgra(const uint8_t* srcBase, int srcStride, uint8_t* dstBase, int dstStride, int w, int h) {
  for (int y = 0; y < h; ++y) {
    const uint8_t* src = srcBase + (size_t)y * srcStride;
    uint8_t* dst = dstBase + (size_t)y * dstStride;
    for (int x = 0; x < w; ++x) {
      dst[x * 4 + 0] = src[x * 4 + 2];
      dst[x * 4 + 1] = src[x * 4 + 1];
      dst[x * 4 + 2] = src[x * 4 + 0];
      dst[x * 4 + 3] = src[x * 4 + 3];
    }
  }
}

int winhx_png_load(const char* pathUtf8, int* outW, int* outH, unsigned char** outRgba) {
  std::wstring wp = toWide(pathUtf8);
  Gdiplus::Bitmap bmp(wp.c_str());
  if (bmp.GetLastStatus() != Gdiplus::Ok) return 0;

  int w = (int)bmp.GetWidth();
  int h = (int)bmp.GetHeight();
  Gdiplus::Rect rc(0, 0, w, h);
  Gdiplus::BitmapData bd{};
  if (bmp.LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) != Gdiplus::Ok) return 0;

  unsigned char* buf = (unsigned char*)malloc((size_t)w * (size_t)h * 4);
  if (!buf) {
    bmp.UnlockBits(&bd);
    return 0;
  }
  copySwapRgbaBgra((const uint8_t*)bd.Scan0, bd.Stride, buf, w * 4, w, h);
  bmp.UnlockBits(&bd);
  *outW = w;
  *outH = h;
  *outRgba = buf;
  return 1;
}

void winhx_png_free(unsigned char* ptr) {
  if (ptr) free(ptr);
}

static bool preparePngBitmap(Gdiplus::Bitmap& bmp, int width, int height, const unsigned char* rgba, CLSID* outClsid) {
  if (!rgba || width <= 0 || height <= 0 || !getPngEncoderClsid(outClsid)) return false;
  Gdiplus::Rect rc(0, 0, width, height);
  Gdiplus::BitmapData bd{};
  if (bmp.LockBits(&rc, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) != Gdiplus::Ok) return false;
  copySwapRgbaBgra(rgba, width * 4, (uint8_t*)bd.Scan0, bd.Stride, width, height);
  bmp.UnlockBits(&bd);
  return true;
}

namespace winhx::internal {
bool saveRgbaPngToStream(int width, int height, const unsigned char* rgba, IStream* stream) {
  if (!stream) return false;
  CLSID pngClsid{};
  Gdiplus::Bitmap bmp(width, height, PixelFormat32bppARGB);
  if (!preparePngBitmap(bmp, width, height, rgba, &pngClsid)) return false;
  return bmp.Save(stream, &pngClsid, nullptr) == Gdiplus::Ok;
}
}

int winhx_png_save(const char* pathUtf8, int width, int height, const unsigned char* rgba) {
  CLSID pngClsid{};
  Gdiplus::Bitmap bmp(width, height, PixelFormat32bppARGB);
  if (!preparePngBitmap(bmp, width, height, rgba, &pngClsid)) return 0;
  return bmp.Save(toWide(pathUtf8).c_str(), &pngClsid, nullptr) == Gdiplus::Ok ? 1 : 0;
}
