#include "winhx_internal.h"
#include <SystemMediaTransportControlsInterop.h>
#include <shcore.h>
#include <winrt/Windows.Media.h>
#include <chrono>
#include <mutex>
#include <vector>

using namespace winhx::internal;
using namespace winrt::Windows::Media;
using namespace winrt::Windows::Storage::Streams;

namespace {

struct PendingMediaEvent {
  int type;
  std::string payload;
};

SystemMediaTransportControls g_smtc{ nullptr };
HWND g_mediaHwnd = nullptr;
HWND g_ownedMediaHwnd = nullptr;
std::mutex g_mediaMutex;
std::vector<PendingMediaEvent> g_mediaQueue;
bool g_eventsBound = false;
std::wstring g_appMediaId;

const PROPERTYKEY kAppUserModelIdKey = {
  { 0x9F4C2855, 0x9F79, 0x4B39, { 0xA8, 0xD0, 0xE1, 0xD4, 0x2D, 0xE1, 0xD5, 0xF3 } },
  5
};

std::wstring sanitizeAumidPart(std::wstring const& raw) {
  std::wstring out;
  out.reserve(raw.size());
  for (wchar_t ch : raw) {
    if ((ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z') || (ch >= L'0' && ch <= L'9') || ch == L'_' || ch == L'-' || ch == L'.') {
      out.push_back(ch);
    } else {
      out.push_back(L'_');
    }
  }
  return out;
}

void registerAumidMetadata(std::wstring const& aumid, std::wstring const& displayName, std::wstring const& exePath) {
  std::wstring subKey = L"Software\\Classes\\AppUserModelId\\" + aumid;
  HKEY hKey = nullptr;
  if (RegCreateKeyExW(HKEY_CURRENT_USER, subKey.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, nullptr, &hKey, nullptr) != ERROR_SUCCESS || !hKey) return;

  RegSetValueExW(hKey, L"DisplayName", 0, REG_SZ, reinterpret_cast<const BYTE*>(displayName.c_str()), static_cast<DWORD>((displayName.size() + 1) * sizeof(wchar_t)));
  if (!exePath.empty()) {
    RegSetValueExW(hKey, L"IconUri", 0, REG_SZ, reinterpret_cast<const BYTE*>(exePath.c_str()), static_cast<DWORD>((exePath.size() + 1) * sizeof(wchar_t)));
  }
  DWORD showInSettings = 0;
  RegSetValueExW(hKey, L"ShowInSettings", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&showInSettings), sizeof(showInSettings));
  RegCloseKey(hKey);
}

void registerAppIdentity(HWND target, const char* appTitleUtf8) {
  if (!g_appMediaId.empty()) return;

  std::wstring displayName;
  if (appTitleUtf8 && appTitleUtf8[0]) {
    displayName = toWide(appTitleUtf8);
  } else if (target) {
    wchar_t titleBuf[256]{};
    int len = GetWindowTextW(target, titleBuf, 256);
    if (len > 0) displayName.assign(titleBuf, len);
  }

  wchar_t exeBuf[MAX_PATH * 2]{};
  DWORD exeLen = GetModuleFileNameW(nullptr, exeBuf, MAX_PATH * 2);
  std::wstring exePath = (exeLen > 0 && exeLen < MAX_PATH * 2) ? std::wstring(exeBuf, exeLen) : L"";
  if (displayName.empty() && !exePath.empty()) {
    size_t slash = exePath.find_last_of(L"\\/");
    size_t start = slash == std::wstring::npos ? 0 : slash + 1;
    size_t dot = exePath.find_last_of(L'.');
    displayName = (dot != std::wstring::npos && dot > start) ? exePath.substr(start, dot - start) : exePath.substr(start);
  }
  if (displayName.empty()) displayName = L"WinHx App";

  std::wstring aumid = L"WinHx." + sanitizeAumidPart(displayName);
  g_appMediaId = aumid;

  SetCurrentProcessExplicitAppUserModelID(aumid.c_str());

  if (target) {
    IPropertyStore* winStore = nullptr;
    if (SUCCEEDED(SHGetPropertyStoreForWindow(target, IID_PPV_ARGS(&winStore))) && winStore) {
      PROPVARIANT pv{};
      pv.vt = VT_LPWSTR;
      pv.pwszVal = const_cast<LPWSTR>(aumid.c_str());
      winStore->SetValue(kAppUserModelIdKey, pv);
      winStore->Commit();
      winStore->Release();
    }
  }

  registerAumidMetadata(aumid, displayName, exePath);
}

HWND activeMediaHwnd() {
  return g_mainHwnd ? g_mainHwnd : g_mediaHwnd;
}

void enqueueMediaEvent(int type, std::string payload) {
  {
    std::lock_guard<std::mutex> lock(g_mediaMutex);
    g_mediaQueue.push_back({ type, std::move(payload) });
  }
  HWND target = activeMediaHwnd();
  if (target) PostMessageW(target, WINHX_WM_MEDIA_FLUSH, 0, 0);
}

LRESULT CALLBACK mediaHostWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  if (msg == WINHX_WM_MEDIA_FLUSH) {
    flushMediaEvents();
    return 0;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

BOOL CALLBACK findProcessWindowProc(HWND hwnd, LPARAM lParam) {
  DWORD pid = 0;
  GetWindowThreadProcessId(hwnd, &pid);
  if (pid != GetCurrentProcessId() || !IsWindowVisible(hwnd)) return TRUE;
  *reinterpret_cast<HWND*>(lParam) = hwnd;
  return FALSE;
}

HWND resolveTargetHwnd(const char* appTitleUtf8) {
  if (g_mainHwnd) return g_mainHwnd;

  HWND active = GetActiveWindow();
  if (active) {
    DWORD pid = 0;
    GetWindowThreadProcessId(active, &pid);
    if (pid == GetCurrentProcessId()) return active;
  }

  HWND found = nullptr;
  EnumWindows(findProcessWindowProc, reinterpret_cast<LPARAM>(&found));
  if (found) return found;

  if (g_ownedMediaHwnd) return g_ownedMediaHwnd;

  HINSTANCE hInst = GetModuleHandleW(nullptr);
  const wchar_t* clsName = L"WinHxMediaHostClass";
  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = mediaHostWndProc;
  wc.hInstance = hInst;
  wc.lpszClassName = clsName;
  RegisterClassExW(&wc);

  std::wstring title = (appTitleUtf8 && appTitleUtf8[0]) ? toWide(appTitleUtf8) : L"WinHx Media";
  g_ownedMediaHwnd = CreateWindowExW(
    0, clsName, title.c_str(), WS_OVERLAPPED,
    0, 0, 0, 0, nullptr, nullptr, hInst, nullptr
  );
  return g_ownedMediaHwnd;
}

void bindSmtcEvents() {
  if (!g_smtc || g_eventsBound) return;
  g_eventsBound = true;

  g_smtc.ButtonPressed([](SystemMediaTransportControls const&, SystemMediaTransportControlsButtonPressedEventArgs const& args) {
    enqueueMediaEvent(WINHX_EVT_MEDIA_BUTTON, std::to_string(static_cast<int>(args.Button())));
  });

  g_smtc.PlaybackPositionChangeRequested([](SystemMediaTransportControls const&, PlaybackPositionChangeRequestedEventArgs const& args) {
    int64_t ms = std::chrono::duration_cast<std::chrono::milliseconds>(args.RequestedPlaybackPosition()).count();
    enqueueMediaEvent(WINHX_EVT_MEDIA_SEEK, std::to_string(ms));
  });

  g_smtc.PlaybackRateChangeRequested([](SystemMediaTransportControls const&, PlaybackRateChangeRequestedEventArgs const& args) {
    enqueueMediaEvent(WINHX_EVT_MEDIA_RATE, std::to_string(args.RequestedPlaybackRate()));
  });

  g_smtc.ShuffleEnabledChangeRequested([](SystemMediaTransportControls const&, ShuffleEnabledChangeRequestedEventArgs const& args) {
    enqueueMediaEvent(WINHX_EVT_MEDIA_SHUFFLE, args.RequestedShuffleEnabled() ? "1" : "0");
  });

  g_smtc.AutoRepeatModeChangeRequested([](SystemMediaTransportControls const&, AutoRepeatModeChangeRequestedEventArgs const& args) {
    enqueueMediaEvent(WINHX_EVT_MEDIA_REPEAT, std::to_string(static_cast<int>(args.RequestedAutoRepeatMode())));
  });
}

bool ensureSmtc(const char* appTitleUtf8 = nullptr) {
  if (g_smtc) return true;
  HWND target = resolveTargetHwnd(appTitleUtf8);
  if (!target) return false;
  g_mediaHwnd = target;
  registerAppIdentity(target, appTitleUtf8);

  try {
    auto interop = winrt::get_activation_factory<SystemMediaTransportControls, ISystemMediaTransportControlsInterop>();
    if (!interop) return false;
    HRESULT hr = interop->GetForWindow(target, winrt::guid_of<SystemMediaTransportControls>(), winrt::put_abi(g_smtc));
    if (FAILED(hr) || !g_smtc) return false;
    g_smtc.IsEnabled(true);
    if (!g_appMediaId.empty()) {
      g_smtc.DisplayUpdater().AppMediaId(hstring(g_appMediaId));
    }
    bindSmtcEvents();
    return true;
  } catch (...) {
    g_smtc = nullptr;
    return false;
  }
}

RandomAccessStreamReference createStreamRefFromIStream(IStream* stream) {
  if (!stream) return nullptr;
  LARGE_INTEGER zero{};
  stream->Seek(zero, STREAM_SEEK_SET, nullptr);

  IRandomAccessStream ras{ nullptr };
  HRESULT hr = CreateRandomAccessStreamOverStream(
    stream, BSOS_DEFAULT, winrt::guid_of<IRandomAccessStream>(), winrt::put_abi(ras)
  );
  if (FAILED(hr) || !ras) return nullptr;
  return RandomAccessStreamReference::CreateFromStream(ras);
}

RandomAccessStreamReference createStreamRefFromMemory(const void* data, size_t size) {
  if (!data || size == 0) return nullptr;
  IStream* memStream = nullptr;
  if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &memStream)) || !memStream) return nullptr;

  ULONG written = 0;
  HRESULT hr = memStream->Write(data, static_cast<ULONG>(size), &written);
  RandomAccessStreamReference ref{ nullptr };
  if (SUCCEEDED(hr) && written == size) {
    ref = createStreamRefFromIStream(memStream);
  }
  memStream->Release();
  return ref;
}

void applyThumbnailRef(RandomAccessStreamReference const& ref) {
  if (!ensureSmtc()) return;
  try {
    g_smtc.DisplayUpdater().Thumbnail(ref);
  } catch (...) {}
}

void populateGenres(winrt::Windows::Foundation::Collections::IVector<hstring> const& list, const char* genresCsvUtf8) {
  if (!list) return;
  list.Clear();
  if (!genresCsvUtf8 || !genresCsvUtf8[0]) return;

  std::string raw(genresCsvUtf8);
  size_t start = 0;
  while (start <= raw.size()) {
    size_t comma = raw.find(',', start);
    std::string item = comma == std::string::npos ? raw.substr(start) : raw.substr(start, comma - start);
    size_t first = item.find_first_not_of(" \t\r\n");
    if (first != std::string::npos) {
      size_t last = item.find_last_not_of(" \t\r\n");
      list.Append(toHstr(item.substr(first, last - first + 1).c_str()));
    }
    if (comma == std::string::npos) break;
    start = comma + 1;
  }
}

winrt::Windows::Foundation::TimeSpan msToTimeSpan(double ms) {
  int64_t ticks = ms > 0.0 ? static_cast<int64_t>(ms * 10000.0) : 0;
  return winrt::Windows::Foundation::TimeSpan{ ticks };
}

} // namespace

namespace winhx::internal {

void flushMediaEvents() {
  std::vector<PendingMediaEvent> local;
  {
    std::lock_guard<std::mutex> lock(g_mediaMutex);
    if (g_mediaQueue.empty()) return;
    local.swap(g_mediaQueue);
  }
  for (auto const& evt : local) {
    emitEvent(0, evt.type, evt.payload);
  }
}

} // namespace winhx::internal

int winhx_media_init(WinHxEventCallback cb, const char* appTitleUtf8) {
  if (!g_callback && cb) g_callback = cb;
  try {
    init_apartment(apartment_type::single_threaded);
  } catch (...) {}
  ensureGdiplus();
  return ensureSmtc(appTitleUtf8) ? 1 : 0;
}

void winhx_media_poll() {
  if (g_ownedMediaHwnd) {
    MSG msg{};
    while (PeekMessageW(&msg, g_ownedMediaHwnd, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
  }
  flushMediaEvents();
}

void winhx_media_set_enabled(int enabled) {
  if (!ensureSmtc()) return;
  try {
    g_smtc.IsEnabled(enabled != 0);
  } catch (...) {}
}

void winhx_media_set_status(int status) {
  if (!ensureSmtc()) return;
  int clamped = status < 0 ? 0 : (status > 4 ? 4 : status);
  try {
    g_smtc.PlaybackStatus(static_cast<MediaPlaybackStatus>(clamped));
  } catch (...) {}
}

void winhx_media_set_buttons(int play, int pause, int stop, int next, int previous, int fastForward, int rewind, int record, int channelUp, int channelDown) {
  if (!ensureSmtc()) return;
  try {
    g_smtc.IsPlayEnabled(play != 0);
    g_smtc.IsPauseEnabled(pause != 0);
    g_smtc.IsStopEnabled(stop != 0);
    g_smtc.IsNextEnabled(next != 0);
    g_smtc.IsPreviousEnabled(previous != 0);
    g_smtc.IsFastForwardEnabled(fastForward != 0);
    g_smtc.IsRewindEnabled(rewind != 0);
    g_smtc.IsRecordEnabled(record != 0);
    g_smtc.IsChannelUpEnabled(channelUp != 0);
    g_smtc.IsChannelDownEnabled(channelDown != 0);
  } catch (...) {}
}

void winhx_media_set_playback_type(int type) {
  if (!ensureSmtc()) return;
  int clamped = type < 0 ? 0 : (type > 3 ? 3 : type);
  try {
    g_smtc.DisplayUpdater().Type(static_cast<MediaPlaybackType>(clamped));
  } catch (...) {}
}

void winhx_media_set_music(const char* titleUtf8, const char* artistUtf8, const char* albumTitleUtf8, const char* albumArtistUtf8, unsigned int trackNumber, unsigned int albumTrackCount, const char* genresCsvUtf8) {
  if (!ensureSmtc()) return;
  try {
    auto updater = g_smtc.DisplayUpdater();
    updater.Type(MediaPlaybackType::Music);
    auto props = updater.MusicProperties();
    props.Title(toHstr(titleUtf8 ? titleUtf8 : ""));
    props.Artist(toHstr(artistUtf8 ? artistUtf8 : ""));
    props.AlbumTitle(toHstr(albumTitleUtf8 ? albumTitleUtf8 : ""));
    props.AlbumArtist(toHstr(albumArtistUtf8 ? albumArtistUtf8 : ""));
    props.TrackNumber(trackNumber);
    props.AlbumTrackCount(albumTrackCount);
    populateGenres(props.Genres(), genresCsvUtf8);
  } catch (...) {}
}

void winhx_media_set_video(const char* titleUtf8, const char* subtitleUtf8, const char* genresCsvUtf8) {
  if (!ensureSmtc()) return;
  try {
    auto updater = g_smtc.DisplayUpdater();
    updater.Type(MediaPlaybackType::Video);
    auto props = updater.VideoProperties();
    props.Title(toHstr(titleUtf8 ? titleUtf8 : ""));
    props.Subtitle(toHstr(subtitleUtf8 ? subtitleUtf8 : ""));
    populateGenres(props.Genres(), genresCsvUtf8);
  } catch (...) {}
}

void winhx_media_set_thumbnail_file(const char* pathUtf8) {
  if (!pathUtf8 || !pathUtf8[0]) {
    winhx_media_clear_thumbnail();
    return;
  }
  HANDLE hFile = CreateFileW(toWide(pathUtf8).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (hFile == INVALID_HANDLE_VALUE) return;

  LARGE_INTEGER fileSize{};
  if (!GetFileSizeEx(hFile, &fileSize) || fileSize.QuadPart <= 0 || fileSize.QuadPart > 64 * 1024 * 1024) {
    CloseHandle(hFile);
    return;
  }

  std::vector<uint8_t> buf(static_cast<size_t>(fileSize.QuadPart));
  DWORD readBytes = 0;
  BOOL ok = ReadFile(hFile, buf.data(), static_cast<DWORD>(buf.size()), &readBytes, nullptr);
  CloseHandle(hFile);
  if (!ok || readBytes != buf.size()) return;

  applyThumbnailRef(createStreamRefFromMemory(buf.data(), buf.size()));
}

void winhx_media_set_thumbnail_bytes(const unsigned char* data, int size) {
  if (!data || size <= 0) {
    winhx_media_clear_thumbnail();
    return;
  }
  applyThumbnailRef(createStreamRefFromMemory(data, static_cast<size_t>(size)));
}

void winhx_media_set_thumbnail_rgba(int width, int height, const unsigned char* rgba) {
  if (!rgba || width <= 0 || height <= 0) {
    winhx_media_clear_thumbnail();
    return;
  }
  ensureGdiplus();

  IStream* memStream = nullptr;
  if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &memStream)) || !memStream) return;

  RandomAccessStreamReference ref{ nullptr };
  if (saveRgbaPngToStream(width, height, rgba, memStream)) {
    ref = createStreamRefFromIStream(memStream);
  }
  memStream->Release();
  if (ref) applyThumbnailRef(ref);
}

void winhx_media_clear_thumbnail() {
  applyThumbnailRef(nullptr);
}

void winhx_media_update_display() {
  if (!ensureSmtc()) return;
  try {
    g_smtc.DisplayUpdater().Update();
  } catch (...) {}
}

void winhx_media_clear_display() {
  if (!ensureSmtc()) return;
  try {
    auto updater = g_smtc.DisplayUpdater();
    updater.ClearAll();
    updater.Update();
  } catch (...) {}
}

void winhx_media_set_timeline(double positionMs, double durationMs, double startMs, double minSeekMs, double maxSeekMs) {
  if (!ensureSmtc()) return;
  try {
    SystemMediaTransportControlsTimelineProperties timeline;
    timeline.StartTime(msToTimeSpan(startMs));
    timeline.EndTime(msToTimeSpan(durationMs));
    timeline.MinSeekTime(msToTimeSpan(minSeekMs));
    timeline.MaxSeekTime(msToTimeSpan(maxSeekMs));
    timeline.Position(msToTimeSpan(positionMs));
    g_smtc.UpdateTimelineProperties(timeline);
  } catch (...) {}
}

void winhx_media_set_shuffle(int enabled) {
  if (!ensureSmtc()) return;
  try {
    g_smtc.ShuffleEnabled(enabled != 0);
  } catch (...) {}
}

void winhx_media_set_repeat_mode(int mode) {
  if (!ensureSmtc()) return;
  int clamped = mode < 0 ? 0 : (mode > 2 ? 2 : mode);
  try {
    g_smtc.AutoRepeatMode(static_cast<MediaPlaybackAutoRepeatMode>(clamped));
  } catch (...) {}
}

void winhx_media_set_playback_rate(double rate) {
  if (!ensureSmtc()) return;
  try {
    g_smtc.PlaybackRate(rate);
  } catch (...) {}
}
