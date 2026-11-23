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

int winhx_png_load(const char* pathUtf8, int* outW, int* outH, unsigned char** outRgba) {
  std::wstring wp = toWide(pathUtf8);
  Gdiplus::Bitmap bmp(wp.c_str());
  if (bmp.GetLastStatus() != Gdiplus::Ok) return 0;

  int w = (int)bmp.GetWidth();
  int h = (int)bmp.GetHeight();
  Gdiplus::Rect rc(0, 0, w, h);
  Gdiplus::BitmapData bd{};
  if (bmp.LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) != Gdiplus::Ok) return 0;

  size_t byteCount = (size_t)w * (size_t)h * 4;
  unsigned char* buf = (unsigned char*)malloc(byteCount);
  const unsigned char* srcBase = (const unsigned char*)bd.Scan0;
  for (int y = 0; y < h; ++y) {
    const unsigned char* row = srcBase + y * bd.Stride;
    unsigned char* dst = buf + (size_t)y * w * 4;
    for (int x = 0; x < w; ++x) {
      dst[x * 4 + 0] = row[x * 4 + 2];
      dst[x * 4 + 1] = row[x * 4 + 1];
      dst[x * 4 + 2] = row[x * 4 + 0];
      dst[x * 4 + 3] = row[x * 4 + 3];
    }
  }
  bmp.UnlockBits(&bd);
  *outW = w;
  *outH = h;
  *outRgba = buf;
  return 1;
}

void winhx_png_free(unsigned char* ptr) {
  if (ptr) free(ptr);
}

int winhx_png_save(const char* pathUtf8, int width, int height, const unsigned char* rgba) {
  CLSID pngClsid{};
  if (!getPngEncoderClsid(&pngClsid)) return 0;

  Gdiplus::Bitmap bmp(width, height, PixelFormat32bppARGB);
  Gdiplus::Rect rc(0, 0, width, height);
  Gdiplus::BitmapData bd{};
  if (bmp.LockBits(&rc, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) != Gdiplus::Ok) return 0;

  unsigned char* dstBase = (unsigned char*)bd.Scan0;
  for (int y = 0; y < height; ++y) {
    unsigned char* dst = dstBase + y * bd.Stride;
    const unsigned char* src = rgba + (size_t)y * width * 4;
    for (int x = 0; x < width; ++x) {
      dst[x * 4 + 0] = src[x * 4 + 2];
      dst[x * 4 + 1] = src[x * 4 + 1];
      dst[x * 4 + 2] = src[x * 4 + 0];
      dst[x * 4 + 3] = src[x * 4 + 3];
    }
  }
  bmp.UnlockBits(&bd);
  return bmp.Save(toWide(pathUtf8).c_str(), &pngClsid, nullptr) == Gdiplus::Ok ? 1 : 0;
}
